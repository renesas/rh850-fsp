/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/
#ifndef PMIC_RAA271084_REG_MAP_H
#define PMIC_RAA271084_REG_MAP_H

#include "rm_pmic_raa27108x_reg_map.h"

/* DEV_ID_LO_BYTE */
#define PMIC_RAA271084_DEV_ID_LO_BYTE                                          PMIC_RAA27108X_DEV_ID_LO_BYTE             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DEV_ID_LO_BYTE_ID_LO_BYTE_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_DEV_ID_LO_BYTE_ID_LO_BYTE_POS                                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DEV_ID_LO_BYTE_ID_LO_BYTE_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_DEV_ID_LO_BYTE_ID_LO_BYTE_MSK                                                                         /* PRQA S 1534 # Advisory R-2.5 */

/* DEV_ID_HI_BYTE */
#define PMIC_RAA271084_DEV_ID_HI_BYTE                                          PMIC_RAA27108X_DEV_ID_HI_BYTE             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DEV_ID_HI_BYTE_ID_HI_BYTE_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_DEV_ID_HI_BYTE_ID_HI_BYTE_POS                                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DEV_ID_HI_BYTE_ID_HI_BYTE_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_DEV_ID_HI_BYTE_ID_HI_BYTE_MSK                                                                         /* PRQA S 1534 # Advisory R-2.5 */

/* DEV_REV_LO_BYTE */
#define PMIC_RAA271084_DEV_REV_LO_BYTE                                         PMIC_RAA27108X_DEV_REV_LO_BYTE            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DEV_REV_LO_BYTE_REV_LO_BYTE_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_DEV_REV_LO_BYTE_REV_LO_BYTE_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DEV_REV_LO_BYTE_REV_LO_BYTE_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_DEV_REV_LO_BYTE_REV_LO_BYTE_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */

/* DEV_REV_HI_BYTE */
#define PMIC_RAA271084_DEV_REV_HI_BYTE                                         PMIC_RAA27108X_DEV_REV_HI_BYTE            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DEV_REV_HI_BYTE_REV_HI_BYTE_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_DEV_REV_HI_BYTE_REV_HI_BYTE_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DEV_REV_HI_BYTE_REV_HI_BYTE_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_DEV_REV_HI_BYTE_REV_HI_BYTE_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */

/* SEQ_STATUS */
#define PMIC_RAA271084_SEQ_STATUS                                              PMIC_RAA27108X_SEQ_STATUS                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SEQ_STATUS_LDO4_ENABLED_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SEQ_STATUS_LDO4_ENABLED_POS                                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SEQ_STATUS_LDO4_ENABLED_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SEQ_STATUS_LDO4_ENABLED_MSK                                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SEQ_STATUS_LDO3_ENABLED_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SEQ_STATUS_LDO3_ENABLED_POS                                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SEQ_STATUS_LDO3_ENABLED_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SEQ_STATUS_LDO3_ENABLED_MSK                                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SEQ_STATUS_LDO2_ENABLED_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SEQ_STATUS_LDO2_ENABLED_POS                                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SEQ_STATUS_LDO2_ENABLED_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SEQ_STATUS_LDO2_ENABLED_MSK                                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SEQ_STATUS_LDO1_ENABLED_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SEQ_STATUS_LDO1_ENABLED_POS                                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SEQ_STATUS_LDO1_ENABLED_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SEQ_STATUS_LDO1_ENABLED_MSK                                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SEQ_STATUS_DCDC2_ENABLED_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SEQ_STATUS_DCDC2_ENABLED_POS                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SEQ_STATUS_DCDC2_ENABLED_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SEQ_STATUS_DCDC2_ENABLED_MSK                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SEQ_STATUS_DCDC1_ENABLED_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SEQ_STATUS_DCDC1_ENABLED_POS                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SEQ_STATUS_DCDC1_ENABLED_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SEQ_STATUS_DCDC1_ENABLED_MSK                                                                          /* PRQA S 1534 # Advisory R-2.5 */

/* PG_STATUS */
#define PMIC_RAA271084_PG_STATUS                                               PMIC_RAA27108X_PG_STATUS                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PG_STATUS_LDO0_PG_POS                                   PMIC_RAA27108X_PG_STATUS_LDO0_PG_POS      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PG_STATUS_LDO0_PG_MSK                                   PMIC_RAA27108X_PG_STATUS_LDO0_PG_MSK      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PG_STATUS_LDO4_PG_POS                                   PMIC_RAA27108X_PG_STATUS_LDO4_PG_POS      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PG_STATUS_LDO4_PG_MSK                                   PMIC_RAA27108X_PG_STATUS_LDO4_PG_MSK      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PG_STATUS_LDO3_PG_POS                                   PMIC_RAA27108X_PG_STATUS_LDO3_PG_POS      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PG_STATUS_LDO3_PG_MSK                                   PMIC_RAA27108X_PG_STATUS_LDO3_PG_MSK      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PG_STATUS_LDO2_PG_POS                                   PMIC_RAA27108X_PG_STATUS_LDO2_PG_POS      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PG_STATUS_LDO2_PG_MSK                                   PMIC_RAA27108X_PG_STATUS_LDO2_PG_MSK      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PG_STATUS_LDO1_PG_POS                                   PMIC_RAA27108X_PG_STATUS_LDO1_PG_POS      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PG_STATUS_LDO1_PG_MSK                                   PMIC_RAA27108X_PG_STATUS_LDO1_PG_MSK      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PG_STATUS_DCDC2_PG_POS                                  PMIC_RAA27108X_PG_STATUS_DCDC2_PG_POS     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PG_STATUS_DCDC2_PG_MSK                                  PMIC_RAA27108X_PG_STATUS_DCDC2_PG_MSK     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PG_STATUS_DCDC1_PG_POS                                  PMIC_RAA27108X_PG_STATUS_DCDC1_PG_POS     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PG_STATUS_DCDC1_PG_MSK                                  PMIC_RAA27108X_PG_STATUS_DCDC1_PG_MSK     /* PRQA S 1534 # Advisory R-2.5 */

/* DCDC_STATE */
#define PMIC_RAA271084_DCDC_STATE                                              PMIC_RAA27108X_DCDC_STATE                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DCDC_STATE_DCDC2_STATE_POS                              PMIC_RAA27108X_DCDC_STATE_DCDC2_STATE_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DCDC_STATE_DCDC2_STATE_MSK                              PMIC_RAA27108X_DCDC_STATE_DCDC2_STATE_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DCDC_STATE_DCDC1_STATE_POS                              PMIC_RAA27108X_DCDC_STATE_DCDC1_STATE_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DCDC_STATE_DCDC1_STATE_MSK                              PMIC_RAA27108X_DCDC_STATE_DCDC1_STATE_MSK /* PRQA S 1534 # Advisory R-2.5 */

/* LDO_STATE */
#define PMIC_RAA271084_LDO_STATE                                               PMIC_RAA27108X_LDO_STATE                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_STATE_LDO4_STATE_POS                                PMIC_RAA27108X_LDO_STATE_LDO4_STATE_POS   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_STATE_LDO4_STATE_MSK                                PMIC_RAA27108X_LDO_STATE_LDO4_STATE_MSK   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_STATE_LDO3_STATE_POS                                PMIC_RAA27108X_LDO_STATE_LDO3_STATE_POS   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_STATE_LDO3_STATE_MSK                                PMIC_RAA27108X_LDO_STATE_LDO3_STATE_MSK   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_STATE_LDO2_STATE_POS                                PMIC_RAA27108X_LDO_STATE_LDO2_STATE_POS   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_STATE_LDO2_STATE_MSK                                PMIC_RAA27108X_LDO_STATE_LDO2_STATE_MSK   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_STATE_LDO1_STATE_POS                                PMIC_RAA27108X_LDO_STATE_LDO1_STATE_POS   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_STATE_LDO1_STATE_MSK                                PMIC_RAA27108X_LDO_STATE_LDO1_STATE_MSK   /* PRQA S 1534 # Advisory R-2.5 */

/* CONTROLLER_STATE */
#define PMIC_RAA271084_CONTROLLER_STATE                                        PMIC_RAA27108X_CONTROLLER_STATE           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_CONTROLLER_STATE_SEQUENCER_STATE_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_CONTROLLER_STATE_SEQUENCER_STATE_POS
#define PMIC_RAA271084_CONTROLLER_STATE_SEQUENCER_STATE_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_CONTROLLER_STATE_SEQUENCER_STATE_MSK
#define PMIC_RAA271084_CONTROLLER_STATE_INIT_STATE_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_CONTROLLER_STATE_INIT_STATE_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_CONTROLLER_STATE_INIT_STATE_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_CONTROLLER_STATE_INIT_STATE_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */

/* FUSA_STATE */
#define PMIC_RAA271084_FUSA_STATE                                              PMIC_RAA27108X_FUSA_STATE                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FUSA_STATE_FUSA_EN_POS                                  PMIC_RAA27108X_FUSA_STATE_FUSA_EN_POS     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FUSA_STATE_FUSA_EN_MSK                                  PMIC_RAA27108X_FUSA_STATE_FUSA_EN_MSK     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FUSA_STATE_FUSA_STATE_POS                               PMIC_RAA27108X_FUSA_STATE_FUSA_STATE_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FUSA_STATE_FUSA_STATE_MSK                               PMIC_RAA27108X_FUSA_STATE_FUSA_STATE_MSK  /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SEQ_CTRL */
#define PMIC_RAA271084_OPT_SEQ_CTRL                                            PMIC_RAA27108X_OPT_SEQ_CTRL               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SEQ_CTRL_OPT_EN_DS_SLOT_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SEQ_CTRL_OPT_EN_DS_SLOT_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SEQ_CTRL_OPT_EN_DS_SLOT_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SEQ_CTRL_OPT_EN_DS_SLOT_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SLOT_TIME */
#define PMIC_RAA271084_OPT_SLOT_TIME                                           PMIC_RAA27108X_OPT_SLOT_TIME              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SLOT_TIME_OPT_SLOT3_TIME_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SLOT_TIME_OPT_SLOT3_TIME_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SLOT_TIME_OPT_SLOT3_TIME_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SLOT_TIME_OPT_SLOT3_TIME_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SLOT_TIME_OPT_SLOT2_TIME_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SLOT_TIME_OPT_SLOT2_TIME_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SLOT_TIME_OPT_SLOT2_TIME_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SLOT_TIME_OPT_SLOT2_TIME_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SLOT_TIME_OPT_SLOT1_TIME_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SLOT_TIME_OPT_SLOT1_TIME_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SLOT_TIME_OPT_SLOT1_TIME_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SLOT_TIME_OPT_SLOT1_TIME_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SLOT_DCDC */
#define PMIC_RAA271084_OPT_SLOT_DCDC                                           PMIC_RAA27108X_OPT_SLOT_DCDC              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SLOT_DCDC_OPT_SLOT_DCDC2_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SLOT_DCDC_OPT_SLOT_DCDC2_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SLOT_DCDC_OPT_SLOT_DCDC2_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SLOT_DCDC_OPT_SLOT_DCDC2_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SLOT_LDO */
#define PMIC_RAA271084_OPT_SLOT_LDO                                            PMIC_RAA27108X_OPT_SLOT_LDO               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SLOT_LDO_OPT_SLOT_LDO4_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SLOT_LDO_OPT_SLOT_LDO4_POS                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SLOT_LDO_OPT_SLOT_LDO4_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SLOT_LDO_OPT_SLOT_LDO4_MSK                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SLOT_LDO_OPT_SLOT_LDO3_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SLOT_LDO_OPT_SLOT_LDO3_POS                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SLOT_LDO_OPT_SLOT_LDO3_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SLOT_LDO_OPT_SLOT_LDO3_MSK                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SLOT_LDO_OPT_SLOT_LDO2_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SLOT_LDO_OPT_SLOT_LDO2_POS                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SLOT_LDO_OPT_SLOT_LDO2_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SLOT_LDO_OPT_SLOT_LDO2_MSK                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SLOT_LDO_OPT_SLOT_LDO1_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SLOT_LDO_OPT_SLOT_LDO1_POS                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SLOT_LDO_OPT_SLOT_LDO1_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SLOT_LDO_OPT_SLOT_LDO1_MSK                                                                        /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_HP */
#define PMIC_RAA271084_OPT_HP                                                  PMIC_RAA27108X_OPT_HP                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_HP_OPT_HP_LDO4_DIS_POS                              PMIC_RAA27108X_OPT_HP_OPT_HP_LDO4_DIS_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_HP_OPT_HP_LDO4_DIS_MSK                              PMIC_RAA27108X_OPT_HP_OPT_HP_LDO4_DIS_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_HP_OPT_HP_LDO3_DIS_POS                              PMIC_RAA27108X_OPT_HP_OPT_HP_LDO3_DIS_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_HP_OPT_HP_LDO3_DIS_MSK                              PMIC_RAA27108X_OPT_HP_OPT_HP_LDO3_DIS_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_HP_OPT_HP_LDO2_DIS_POS                              PMIC_RAA27108X_OPT_HP_OPT_HP_LDO2_DIS_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_HP_OPT_HP_LDO2_DIS_MSK                              PMIC_RAA27108X_OPT_HP_OPT_HP_LDO2_DIS_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_HP_OPT_HP_LDO1_DIS_POS                              PMIC_RAA27108X_OPT_HP_OPT_HP_LDO1_DIS_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_HP_OPT_HP_LDO1_DIS_MSK                              PMIC_RAA27108X_OPT_HP_OPT_HP_LDO1_DIS_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_HP_OPT_HP_DCDC2_DIS_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_HP_OPT_HP_DCDC2_DIS_POS                                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_HP_OPT_HP_DCDC2_DIS_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_HP_OPT_HP_DCDC2_DIS_MSK                                                                           /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_DS */
#define PMIC_RAA271084_OPT_DS                                                  PMIC_RAA27108X_OPT_DS                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DS_OPT_DS_LDO4_DIS_POS                              PMIC_RAA27108X_OPT_DS_OPT_DS_LDO4_DIS_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DS_OPT_DS_LDO4_DIS_MSK                              PMIC_RAA27108X_OPT_DS_OPT_DS_LDO4_DIS_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DS_OPT_DS_LDO3_DIS_POS                              PMIC_RAA27108X_OPT_DS_OPT_DS_LDO3_DIS_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DS_OPT_DS_LDO3_DIS_MSK                              PMIC_RAA27108X_OPT_DS_OPT_DS_LDO3_DIS_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DS_OPT_DS_LDO2_DIS_POS                              PMIC_RAA27108X_OPT_DS_OPT_DS_LDO2_DIS_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DS_OPT_DS_LDO2_DIS_MSK                              PMIC_RAA27108X_OPT_DS_OPT_DS_LDO2_DIS_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DS_OPT_DS_LDO1_DIS_POS                              PMIC_RAA27108X_OPT_DS_OPT_DS_LDO1_DIS_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DS_OPT_DS_LDO1_DIS_MSK                              PMIC_RAA27108X_OPT_DS_OPT_DS_LDO1_DIS_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DS_OPT_DS_DCDC2_EN_POS                              PMIC_RAA27108X_OPT_DS_OPT_DS_DCDC2_EN_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DS_OPT_DS_DCDC2_EN_MSK                              PMIC_RAA27108X_OPT_DS_OPT_DS_DCDC2_EN_MSK /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_TOFF_TIME */
#define PMIC_RAA271084_OPT_TOFF_TIME                                           PMIC_RAA27108X_OPT_TOFF_TIME              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO4_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO4_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO4_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO4_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO3_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO3_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO3_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO3_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO2_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO2_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO2_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO2_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO1_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO1_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO1_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_LDO1_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_TOFF_TIME_OPT_TOFF_DLY_DCDC2_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_DCDC2_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_TOFF_TIME_OPT_TOFF_DLY_DCDC2_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_TOFF_TIME_OPT_TOFF_DLY_DCDC2_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */

/* DCDC_CTRL */
#define PMIC_RAA271084_DCDC_CTRL                                               PMIC_RAA27108X_DCDC_CTRL                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DCDC_CTRL_DCDC2_STOP_POS                                PMIC_RAA27108X_DCDC_CTRL_DCDC2_STOP_POS   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DCDC_CTRL_DCDC2_STOP_MSK                                PMIC_RAA27108X_DCDC_CTRL_DCDC2_STOP_MSK   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DCDC_CTRL_DCDC2_START_POS                               PMIC_RAA27108X_DCDC_CTRL_DCDC2_START_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DCDC_CTRL_DCDC2_START_MSK                               PMIC_RAA27108X_DCDC_CTRL_DCDC2_START_MSK  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DCDC_CTRL_DCDC1_STOP_POS                                PMIC_RAA27108X_DCDC_CTRL_DCDC1_STOP_POS   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DCDC_CTRL_DCDC1_STOP_MSK                                PMIC_RAA27108X_DCDC_CTRL_DCDC1_STOP_MSK   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DCDC_CTRL_DCDC1_START_POS                               PMIC_RAA27108X_DCDC_CTRL_DCDC1_START_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DCDC_CTRL_DCDC1_START_MSK                               PMIC_RAA27108X_DCDC_CTRL_DCDC1_START_MSK  /* PRQA S 1534 # Advisory R-2.5 */

/* LDO_CTRL */
#define PMIC_RAA271084_LDO_CTRL                                                PMIC_RAA27108X_LDO_CTRL                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_CTRL_LDO4_STOP_POS                                  PMIC_RAA27108X_LDO_CTRL_LDO4_STOP_POS     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_CTRL_LDO4_STOP_MSK                                  PMIC_RAA27108X_LDO_CTRL_LDO4_STOP_MSK     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_CTRL_LDO4_START_POS                                 PMIC_RAA27108X_LDO_CTRL_LDO4_START_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_CTRL_LDO4_START_MSK                                 PMIC_RAA27108X_LDO_CTRL_LDO4_START_MSK    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_CTRL_LDO3_STOP_POS                                  PMIC_RAA27108X_LDO_CTRL_LDO3_STOP_POS     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_CTRL_LDO3_STOP_MSK                                  PMIC_RAA27108X_LDO_CTRL_LDO3_STOP_MSK     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_CTRL_LDO3_START_POS                                 PMIC_RAA27108X_LDO_CTRL_LDO3_START_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_CTRL_LDO3_START_MSK                                 PMIC_RAA27108X_LDO_CTRL_LDO3_START_MSK    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_CTRL_LDO2_STOP_POS                                  PMIC_RAA27108X_LDO_CTRL_LDO2_STOP_POS     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_CTRL_LDO2_STOP_MSK                                  PMIC_RAA27108X_LDO_CTRL_LDO2_STOP_MSK     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_CTRL_LDO2_START_POS                                 PMIC_RAA27108X_LDO_CTRL_LDO2_START_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_CTRL_LDO2_START_MSK                                 PMIC_RAA27108X_LDO_CTRL_LDO2_START_MSK    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_CTRL_LDO1_STOP_POS                                  PMIC_RAA27108X_LDO_CTRL_LDO1_STOP_POS     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_CTRL_LDO1_STOP_MSK                                  PMIC_RAA27108X_LDO_CTRL_LDO1_STOP_MSK     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_CTRL_LDO1_START_POS                                 PMIC_RAA27108X_LDO_CTRL_LDO1_START_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_LDO_CTRL_LDO1_START_MSK                                 PMIC_RAA27108X_LDO_CTRL_LDO1_START_MSK    /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_ERRB_CTRL1 */
#define PMIC_RAA271084_OPT_ERRB_CTRL1                                          PMIC_RAA27108X_OPT_ERRB_CTRL1             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_ERRB_CTRL1_OPT_ERRB_MODE_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_MODE_POS
#define PMIC_RAA271084_OPT_ERRB_CTRL1_OPT_ERRB_MODE_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_MODE_MSK
#define PMIC_RAA271084_OPT_ERRB_CTRL1_OPT_ERRB_PER1_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_PER1_POS
#define PMIC_RAA271084_OPT_ERRB_CTRL1_OPT_ERRB_PER1_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_ERRB_CTRL1_OPT_ERRB_PER1_MSK

/* OPT_VMONB_CTRL1 */
#define PMIC_RAA271084_OPT_VMONB_CTRL1                                         PMIC_RAA27108X_OPT_VMONB_CTRL1            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_VMONB_CTRL1_OPT_VMONB_RSTB_WAIT_POS                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_VMONB_CTRL1_OPT_VMONB_RSTB_WAIT_POS
#define PMIC_RAA271084_OPT_VMONB_CTRL1_OPT_VMONB_RSTB_WAIT_MSK                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_VMONB_CTRL1_OPT_VMONB_RSTB_WAIT_MSK
#define PMIC_RAA271084_OPT_VMONB_CTRL1_OPT_VMONB_PER1_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_VMONB_CTRL1_OPT_VMONB_PER1_POS
#define PMIC_RAA271084_OPT_VMONB_CTRL1_OPT_VMONB_PER1_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_VMONB_CTRL1_OPT_VMONB_PER1_MSK

/* AMUX_SEL */
#define PMIC_RAA271084_AMUX_SEL                                                PMIC_RAA27108X_AMUX_SEL                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_AMUX_SEL_AMUX_OD_SEL_POS                                PMIC_RAA27108X_AMUX_SEL_AMUX_OD_SEL_POS   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_AMUX_SEL_AMUX_OD_SEL_MSK                                PMIC_RAA27108X_AMUX_SEL_AMUX_OD_SEL_MSK   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_AMUX_SEL_AMUX_SEL_POS                                   PMIC_RAA27108X_AMUX_SEL_AMUX_SEL_POS      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_AMUX_SEL_AMUX_SEL_MSK                                   PMIC_RAA27108X_AMUX_SEL_AMUX_SEL_MSK      /* PRQA S 1534 # Advisory R-2.5 */

/* ERRB_CTRL2 */
#define PMIC_RAA271084_ERRB_CTRL2                                              PMIC_RAA27108X_ERRB_CTRL2                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_ERRB_CTRL2_ERRB_PER_USED_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_ERRB_CTRL2_ERRB_PER_USED_POS
#define PMIC_RAA271084_ERRB_CTRL2_ERRB_PER_USED_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_ERRB_CTRL2_ERRB_PER_USED_MSK
#define PMIC_RAA271084_ERRB_CTRL2_ERRB_PER2_POS                                PMIC_RAA27108X_ERRB_CTRL2_ERRB_PER2_POS   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_ERRB_CTRL2_ERRB_PER2_MSK                                PMIC_RAA27108X_ERRB_CTRL2_ERRB_PER2_MSK   /* PRQA S 1534 # Advisory R-2.5 */

/* VMONB_CTRL2 */
#define PMIC_RAA271084_VMONB_CTRL2                                             PMIC_RAA27108X_VMONB_CTRL2                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_VMONB_CTRL2_VMONB_PER_USED_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_VMONB_CTRL2_VMONB_PER_USED_POS                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_VMONB_CTRL2_VMONB_PER_USED_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_VMONB_CTRL2_VMONB_PER_USED_MSK                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_VMONB_CTRL2_VMONB_PER2_POS                              PMIC_RAA27108X_VMONB_CTRL2_VMONB_PER2_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_VMONB_CTRL2_VMONB_PER2_MSK                              PMIC_RAA27108X_VMONB_CTRL2_VMONB_PER2_MSK /* PRQA S 1534 # Advisory R-2.5 */

/* WAKE_PIN_CTRL */
#define PMIC_RAA271084_WAKE_PIN_CTRL                                           PMIC_RAA27108X_WAKE_PIN_CTRL              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WAKE_PIN_CTRL_WAKE2_IN_LATCHED_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE2_IN_LATCHED_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WAKE_PIN_CTRL_WAKE2_IN_LATCHED_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE2_IN_LATCHED_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WAKE_PIN_CTRL_WAKE2_MODE_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE2_MODE_POS                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WAKE_PIN_CTRL_WAKE2_MODE_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE2_MODE_MSK                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WAKE_PIN_CTRL_WAKE2_IN_POS                              PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE2_IN_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WAKE_PIN_CTRL_WAKE2_IN_MSK                              PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE2_IN_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WAKE_PIN_CTRL_WAKE1_IN_LATCHED_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE1_IN_LATCHED_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WAKE_PIN_CTRL_WAKE1_IN_LATCHED_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE1_IN_LATCHED_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WAKE_PIN_CTRL_WAKE1_MODE_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE1_MODE_POS                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WAKE_PIN_CTRL_WAKE1_MODE_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE1_MODE_MSK                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WAKE_PIN_CTRL_WAKE1_IN_POS                              PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE1_IN_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WAKE_PIN_CTRL_WAKE1_IN_MSK                              PMIC_RAA27108X_WAKE_PIN_CTRL_WAKE1_IN_MSK /* PRQA S 1534 # Advisory R-2.5 */

/* PWR_PIN_CTRL */
#define PMIC_RAA271084_PWR_PIN_CTRL                                            PMIC_RAA27108X_PWR_PIN_CTRL               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PWR_PIN_CTRL_PSTBYB_IN_LATCHED_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_PWR_PIN_CTRL_PSTBYB_IN_LATCHED_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PWR_PIN_CTRL_PSTBYB_IN_LATCHED_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_PWR_PIN_CTRL_PSTBYB_IN_LATCHED_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PWR_PIN_CTRL_PSTBYB_MODE_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_PWR_PIN_CTRL_PSTBYB_MODE_POS                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PWR_PIN_CTRL_PSTBYB_MODE_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_PWR_PIN_CTRL_PSTBYB_MODE_MSK                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PWR_PIN_CTRL_PSTBYB_IN_POS                              PMIC_RAA27108X_PWR_PIN_CTRL_PSTBYB_IN_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PWR_PIN_CTRL_PSTBYB_IN_MSK                              PMIC_RAA27108X_PWR_PIN_CTRL_PSTBYB_IN_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PWR_PIN_CTRL_PWRCTRLB_IN_LATCHED_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_PWR_PIN_CTRL_PWRCTRLB_IN_LATCHED_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PWR_PIN_CTRL_PWRCTRLB_IN_LATCHED_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_PWR_PIN_CTRL_PWRCTRLB_IN_LATCHED_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PWR_PIN_CTRL_PWRCTRLB_MODE_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_PWR_PIN_CTRL_PWRCTRLB_MODE_POS                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PWR_PIN_CTRL_PWRCTRLB_MODE_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_PWR_PIN_CTRL_PWRCTRLB_MODE_MSK                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PWR_PIN_CTRL_PWRCTRLB_IN_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_PWR_PIN_CTRL_PWRCTRLB_IN_POS                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PWR_PIN_CTRL_PWRCTRLB_IN_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_PWR_PIN_CTRL_PWRCTRLB_IN_MSK                                                                          /* PRQA S 1534 # Advisory R-2.5 */

/* INTB_PIN_CTRL */
#define PMIC_RAA271084_INTB_PIN_CTRL                                           PMIC_RAA27108X_INTB_PIN_CTRL              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_PIN_CTRL_INTB_TEST_DATA_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_PIN_CTRL_INTB_TEST_DATA_POS
#define PMIC_RAA271084_INTB_PIN_CTRL_INTB_TEST_DATA_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_PIN_CTRL_INTB_TEST_DATA_MSK
#define PMIC_RAA271084_INTB_PIN_CTRL_INTB_TEST_EN_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_PIN_CTRL_INTB_TEST_EN_POS
#define PMIC_RAA271084_INTB_PIN_CTRL_INTB_TEST_EN_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_PIN_CTRL_INTB_TEST_EN_MSK
#define PMIC_RAA271084_INTB_PIN_CTRL_INTB_SENSED_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_PIN_CTRL_INTB_SENSED_POS                                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_PIN_CTRL_INTB_SENSED_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_PIN_CTRL_INTB_SENSED_MSK                                                                         /* PRQA S 1534 # Advisory R-2.5 */

/* VMONOUT_PIN_CTRL */
#define PMIC_RAA271084_VMONOUT_PIN_CTRL                                        PMIC_RAA27108X_VMONOUT_PIN_CTRL           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_VMONOUT_PIN_CTRL_VMONOUT_IN_LATCHED_POS                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_VMONOUT_PIN_CTRL_VMONOUT_IN_LATCHED_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_VMONOUT_PIN_CTRL_VMONOUT_IN_LATCHED_MSK                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_VMONOUT_PIN_CTRL_VMONOUT_IN_LATCHED_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_VMONOUT_PIN_CTRL_VMONOUT_MODE_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_VMONOUT_PIN_CTRL_VMONOUT_MODE_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_VMONOUT_PIN_CTRL_VMONOUT_MODE_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_VMONOUT_PIN_CTRL_VMONOUT_MODE_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_VMONOUT_PIN_CTRL_VMONOUT_IN_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_VMONOUT_PIN_CTRL_VMONOUT_IN_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_VMONOUT_PIN_CTRL_VMONOUT_IN_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_VMONOUT_PIN_CTRL_VMONOUT_IN_MSK

/* ERRB_PIN_CTRL */
#define PMIC_RAA271084_ERRB_PIN_CTRL                                           PMIC_RAA27108X_ERRB_PIN_CTRL              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_ERRB_PIN_CTRL_ERRB_IN_LATCHED_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_ERRB_PIN_CTRL_ERRB_IN_LATCHED_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_ERRB_PIN_CTRL_ERRB_IN_LATCHED_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_ERRB_PIN_CTRL_ERRB_IN_LATCHED_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_ERRB_PIN_CTRL_ERRB_MODE_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_ERRB_PIN_CTRL_ERRB_MODE_POS                                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_ERRB_PIN_CTRL_ERRB_MODE_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_ERRB_PIN_CTRL_ERRB_MODE_MSK                                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_ERRB_PIN_CTRL_ERRB_IN_POS                               PMIC_RAA27108X_ERRB_PIN_CTRL_ERRB_IN_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_ERRB_PIN_CTRL_ERRB_IN_MSK                               PMIC_RAA27108X_ERRB_PIN_CTRL_ERRB_IN_MSK  /* PRQA S 1534 # Advisory R-2.5 */

/* RSTB_PIN_CTRL */
#define PMIC_RAA271084_RSTB_PIN_CTRL                                           PMIC_RAA27108X_RSTB_PIN_CTRL              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_RSTB_PIN_CTRL_RSTB_TEST_DATA_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_TEST_DATA_POS
#define PMIC_RAA271084_RSTB_PIN_CTRL_RSTB_TEST_DATA_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_TEST_DATA_MSK
#define PMIC_RAA271084_RSTB_PIN_CTRL_RSTB_TEST_EN_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_TEST_EN_POS
#define PMIC_RAA271084_RSTB_PIN_CTRL_RSTB_TEST_EN_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_TEST_EN_MSK
#define PMIC_RAA271084_RSTB_PIN_CTRL_RSTB_SENSED_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_SENSED_POS                                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_RSTB_PIN_CTRL_RSTB_SENSED_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_RSTB_PIN_CTRL_RSTB_SENSED_MSK                                                                         /* PRQA S 1534 # Advisory R-2.5 */

/* SSPB_PIN_CTRL */
#define PMIC_RAA271084_SSPB_PIN_CTRL                                           PMIC_RAA27108X_SSPB_PIN_CTRL              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SSPB_PIN_CTRL_SSPB_TEST_DATA_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_TEST_DATA_POS
#define PMIC_RAA271084_SSPB_PIN_CTRL_SSPB_TEST_DATA_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_TEST_DATA_MSK
#define PMIC_RAA271084_SSPB_PIN_CTRL_SSPB_TEST_EN_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_TEST_EN_POS
#define PMIC_RAA271084_SSPB_PIN_CTRL_SSPB_TEST_EN_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_TEST_EN_MSK
#define PMIC_RAA271084_SSPB_PIN_CTRL_SSPB_SENSED_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_SENSED_POS
#define PMIC_RAA271084_SSPB_PIN_CTRL_SSPB_SENSED_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SSPB_PIN_CTRL_SSPB_SENSED_MSK

/* WDENB_PIN_CTRL */
#define PMIC_RAA271084_WDENB_PIN_CTRL                                          PMIC_RAA27108X_WDENB_PIN_CTRL             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDENB_PIN_CTRL_WDENB_DATA_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_DATA_POS                                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDENB_PIN_CTRL_WDENB_DATA_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_DATA_MSK
#define PMIC_RAA271084_WDENB_PIN_CTRL_WDENB_SEL_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_SEL_POS                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDENB_PIN_CTRL_WDENB_SEL_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_SEL_MSK
#define PMIC_RAA271084_WDENB_PIN_CTRL_WDENB_OD_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_OD_POS                                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDENB_PIN_CTRL_WDENB_OD_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_OD_MSK
#define PMIC_RAA271084_WDENB_PIN_CTRL_WDENB_IN_LATCHED_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_IN_LATCHED_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDENB_PIN_CTRL_WDENB_IN_LATCHED_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_IN_LATCHED_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDENB_PIN_CTRL_WDENB_MODE_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_MODE_POS                                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDENB_PIN_CTRL_WDENB_MODE_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_MODE_MSK                                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDENB_PIN_CTRL_WDENB_IN_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_IN_POS                                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDENB_PIN_CTRL_WDENB_IN_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDENB_PIN_CTRL_WDENB_IN_MSK                                                                           /* PRQA S 1534 # Advisory R-2.5 */

/* PWR_MODE_CTRL */
#define PMIC_RAA271084_PWR_MODE_CTRL                                           0X048u                                    /* PRQA S 1534 # Advisory R-2.5 */

/* Bits 7:1 are Reserved: no WAKE2_CTRL field. */
#define PMIC_RAA271084_PWR_MODE_CTRL_PMIC_OFF_POS                              0u                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PWR_MODE_CTRL_PMIC_OFF_MSK                              0x01u                                     /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_CTRL1 */
#define PMIC_RAA271084_EOT_CTRL1                                               PMIC_RAA27108X_EOT_CTRL1                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL1_CD_SPEEDUP_POS                                PMIC_RAA27108X_EOT_CTRL1_CD_SPEEDUP_POS   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL1_CD_SPEEDUP_MSK                                PMIC_RAA27108X_EOT_CTRL1_CD_SPEEDUP_MSK   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL1_CD_STOP_POS                                   PMIC_RAA27108X_EOT_CTRL1_CD_STOP_POS      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL1_CD_STOP_MSK                                   PMIC_RAA27108X_EOT_CTRL1_CD_STOP_MSK      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL1_CD_SET_POS                                    PMIC_RAA27108X_EOT_CTRL1_CD_SET_POS       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL1_CD_SET_MSK                                    PMIC_RAA27108X_EOT_CTRL1_CD_SET_MSK       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL1_CD_ENABLE_POS                                 PMIC_RAA27108X_EOT_CTRL1_CD_ENABLE_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL1_CD_ENABLE_MSK                                 PMIC_RAA27108X_EOT_CTRL1_CD_ENABLE_MSK    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL1_EOT_SPEEDUP_POS                               PMIC_RAA27108X_EOT_CTRL1_EOT_SPEEDUP_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL1_EOT_SPEEDUP_MSK                               PMIC_RAA27108X_EOT_CTRL1_EOT_SPEEDUP_MSK  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL1_EOT_STOP_POS                                  PMIC_RAA27108X_EOT_CTRL1_EOT_STOP_POS     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL1_EOT_STOP_MSK                                  PMIC_RAA27108X_EOT_CTRL1_EOT_STOP_MSK     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL1_EOT_RST_POS                                   PMIC_RAA27108X_EOT_CTRL1_EOT_RST_POS      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL1_EOT_RST_MSK                                   PMIC_RAA27108X_EOT_CTRL1_EOT_RST_MSK      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL1_EOT_ENABLE_POS                                PMIC_RAA27108X_EOT_CTRL1_EOT_ENABLE_POS   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL1_EOT_ENABLE_MSK                                PMIC_RAA27108X_EOT_CTRL1_EOT_ENABLE_MSK   /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_CTRL2 */
#define PMIC_RAA271084_EOT_CTRL2                                               PMIC_RAA27108X_EOT_CTRL2                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL2_CD_RUNNING_POS                                PMIC_RAA27108X_EOT_CTRL2_CD_RUNNING_POS   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL2_CD_RUNNING_MSK                                PMIC_RAA27108X_EOT_CTRL2_CD_RUNNING_MSK   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL2_CD_ALARM_EN_POS                               PMIC_RAA27108X_EOT_CTRL2_CD_ALARM_EN_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL2_CD_ALARM_EN_MSK                               PMIC_RAA27108X_EOT_CTRL2_CD_ALARM_EN_MSK  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL2_EOT_RUNNING_POS                               PMIC_RAA27108X_EOT_CTRL2_EOT_RUNNING_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL2_EOT_RUNNING_MSK                               PMIC_RAA27108X_EOT_CTRL2_EOT_RUNNING_MSK  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL2_OVF_ALARM_EN_POS                              PMIC_RAA27108X_EOT_CTRL2_OVF_ALARM_EN_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL2_OVF_ALARM_EN_MSK                              PMIC_RAA27108X_EOT_CTRL2_OVF_ALARM_EN_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL2_PD_ALARM_EN_POS                               PMIC_RAA27108X_EOT_CTRL2_PD_ALARM_EN_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL2_PD_ALARM_EN_MSK                               PMIC_RAA27108X_EOT_CTRL2_PD_ALARM_EN_MSK  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL2_WU_ALARM_EN_POS                               PMIC_RAA27108X_EOT_CTRL2_WU_ALARM_EN_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL2_WU_ALARM_EN_MSK                               PMIC_RAA27108X_EOT_CTRL2_WU_ALARM_EN_MSK  /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_CTRL3 */
#define PMIC_RAA271084_EOT_CTRL3                                               PMIC_RAA27108X_EOT_CTRL3                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL3_EOT_CD_CTRL_POS                               PMIC_RAA27108X_EOT_CTRL3_EOT_CD_CTRL_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL3_EOT_CD_CTRL_MSK                               PMIC_RAA27108X_EOT_CTRL3_EOT_CD_CTRL_MSK  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL3_EOT_PD_CTRL_POS                               PMIC_RAA27108X_EOT_CTRL3_EOT_PD_CTRL_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL3_EOT_PD_CTRL_MSK                               PMIC_RAA27108X_EOT_CTRL3_EOT_PD_CTRL_MSK  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL3_EOT_WU_CTRL_POS                               PMIC_RAA27108X_EOT_CTRL3_EOT_WU_CTRL_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CTRL3_EOT_WU_CTRL_MSK                               PMIC_RAA27108X_EOT_CTRL3_EOT_WU_CTRL_MSK  /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_PD0 */
#define PMIC_RAA271084_EOT_PD0                                                 PMIC_RAA27108X_EOT_PD0                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_PD0_EOT_PD0_POS                                     PMIC_RAA27108X_EOT_PD0_EOT_PD0_POS        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_PD0_EOT_PD0_MSK                                     PMIC_RAA27108X_EOT_PD0_EOT_PD0_MSK        /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_PD1 */
#define PMIC_RAA271084_EOT_PD1                                                 PMIC_RAA27108X_EOT_PD1                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_PD1_EOT_PD1_POS                                     PMIC_RAA27108X_EOT_PD1_EOT_PD1_POS        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_PD1_EOT_PD1_MSK                                     PMIC_RAA27108X_EOT_PD1_EOT_PD1_MSK        /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_WU0 */
#define PMIC_RAA271084_EOT_WU0                                                 PMIC_RAA27108X_EOT_WU0                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_WU0_EOT_WU0_POS                                     PMIC_RAA27108X_EOT_WU0_EOT_WU0_POS        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_WU0_EOT_WU0_MSK                                     PMIC_RAA27108X_EOT_WU0_EOT_WU0_MSK        /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_WU1 */
#define PMIC_RAA271084_EOT_WU1                                                 PMIC_RAA27108X_EOT_WU1                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_WU1_EOT_WU1_POS                                     PMIC_RAA27108X_EOT_WU1_EOT_WU1_POS        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_WU1_EOT_WU1_MSK                                     PMIC_RAA27108X_EOT_WU1_EOT_WU1_MSK        /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_WU2 */
#define PMIC_RAA271084_EOT_WU2                                                 PMIC_RAA27108X_EOT_WU2                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_WU2_EOT_WU2_POS                                     PMIC_RAA27108X_EOT_WU2_EOT_WU2_POS        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_WU2_EOT_WU2_MSK                                     PMIC_RAA27108X_EOT_WU2_EOT_WU2_MSK        /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_TMR0 */
#define PMIC_RAA271084_EOT_TMR0                                                PMIC_RAA27108X_EOT_TMR0                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_TMR0_EOT_TMR0_POS                                   PMIC_RAA27108X_EOT_TMR0_EOT_TMR0_POS      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_TMR0_EOT_TMR0_MSK                                   PMIC_RAA27108X_EOT_TMR0_EOT_TMR0_MSK      /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_TMR1 */
#define PMIC_RAA271084_EOT_TMR1                                                PMIC_RAA27108X_EOT_TMR1                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_TMR1_EOT_TMR1_POS                                   PMIC_RAA27108X_EOT_TMR1_EOT_TMR1_POS      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_TMR1_EOT_TMR1_MSK                                   PMIC_RAA27108X_EOT_TMR1_EOT_TMR1_MSK      /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_TMR2 */
#define PMIC_RAA271084_EOT_TMR2                                                PMIC_RAA27108X_EOT_TMR2                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_TMR2_EOT_TMR2_POS                                   PMIC_RAA27108X_EOT_TMR2_EOT_TMR2_POS      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_TMR2_EOT_TMR2_MSK                                   PMIC_RAA27108X_EOT_TMR2_EOT_TMR2_MSK      /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_CD */
#define PMIC_RAA271084_EOT_CD                                                  PMIC_RAA27108X_EOT_CD                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CD_EOT_CD_POS                                       PMIC_RAA27108X_EOT_CD_EOT_CD_POS          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_CD_EOT_CD_MSK                                       PMIC_RAA27108X_EOT_CD_EOT_CD_MSK          /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_PDDB0 */
#define PMIC_RAA271084_EOT_PDDB0                                               PMIC_RAA27108X_EOT_PDDB0                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_PDDB0_EOT_PDDB0_POS                                 PMIC_RAA27108X_EOT_PDDB0_EOT_PDDB0_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_PDDB0_EOT_PDDB0_MSK                                 PMIC_RAA27108X_EOT_PDDB0_EOT_PDDB0_MSK    /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_WUDB0 */
#define PMIC_RAA271084_EOT_WUDB0                                               PMIC_RAA27108X_EOT_WUDB0                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_WUDB0_EOT_WUDB0_POS                                 PMIC_RAA27108X_EOT_WUDB0_EOT_WUDB0_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_WUDB0_EOT_WUDB0_MSK                                 PMIC_RAA27108X_EOT_WUDB0_EOT_WUDB0_MSK    /* PRQA S 1534 # Advisory R-2.5 */

/* EOT_WUDB1 */
#define PMIC_RAA271084_EOT_WUDB1                                               PMIC_RAA27108X_EOT_WUDB1                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_WUDB1_EOT_WUDB1_POS                                 PMIC_RAA27108X_EOT_WUDB1_EOT_WUDB1_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_EOT_WUDB1_EOT_WUDB1_MSK                                 PMIC_RAA27108X_EOT_WUDB1_EOT_WUDB1_MSK    /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_CTRL1 */
#define PMIC_RAA271084_WDT_CTRL1                                               PMIC_RAA27108X_WDT_CTRL1                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CTRL1_WDT_RUNNING_POS                               PMIC_RAA27108X_WDT_CTRL1_WDT_RUNNING_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CTRL1_WDT_RUNNING_MSK                               PMIC_RAA27108X_WDT_CTRL1_WDT_RUNNING_MSK  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CTRL1_WDT_START_POS                                 PMIC_RAA27108X_WDT_CTRL1_WDT_START_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CTRL1_WDT_START_MSK                                 PMIC_RAA27108X_WDT_CTRL1_WDT_START_MSK    /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_CTRL2 */
#define PMIC_RAA271084_WDT_CTRL2                                               PMIC_RAA27108X_WDT_CTRL2                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CTRL2_WDT_STOP_POS                                  PMIC_RAA27108X_WDT_CTRL2_WDT_STOP_POS     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CTRL2_WDT_STOP_MSK                                  PMIC_RAA27108X_WDT_CTRL2_WDT_STOP_MSK     /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_WDT_CONFIG1 */
#define PMIC_RAA271084_OPT_WDT_CONFIG1                                         PMIC_RAA27108X_OPT_WDT_CONFIG1            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WDT_CONFIG1_OPT_USE_SST_KICK_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_USE_SST_KICK_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WDT_CONFIG1_OPT_USE_SST_KICK_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_USE_SST_KICK_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WDT_CONFIG1_OPT_WDT_SST_TIMEOUT_POS                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_WDT_SST_TIMEOUT_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WDT_CONFIG1_OPT_WDT_SST_TIMEOUT_MSK                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_WDT_SST_TIMEOUT_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WDT_CONFIG1_OPT_SST_RESP_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_SST_RESP_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WDT_CONFIG1_OPT_SST_RESP_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_SST_RESP_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WDT_CONFIG1_OPT_SST_WDENB_CTRL_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_SST_WDENB_CTRL_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WDT_CONFIG1_OPT_SST_WDENB_CTRL_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_SST_WDENB_CTRL_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WDT_CONFIG1_OPT_WDT_WDENB_CTRL_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_WDT_WDENB_CTRL_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WDT_CONFIG1_OPT_WDT_WDENB_CTRL_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WDT_CONFIG1_OPT_WDT_WDENB_CTRL_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_CONFIG2 */
#define PMIC_RAA271084_WDT_CONFIG2                                             0X083u                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CONFIG2_WDT_PIN_KICK_EDGE_POS                       5u                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CONFIG2_WDT_PIN_KICK_EDGE_MSK                       0x60u                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CONFIG2_WDT_PIN_KICK_CTRL_POS                       4u                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CONFIG2_WDT_PIN_KICK_CTRL_MSK                       0x10u                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CONFIG2_WDT_TOACC_FAULT_RESP_POS                    2u                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CONFIG2_WDT_TOACC_FAULT_RESP_MSK                    0x0Cu                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CONFIG2_WDT_ACC_FAULT_RESP_POS                      0u                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CONFIG2_WDT_ACC_FAULT_RESP_MSK                      0x03u                                     /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_CONFIG3 */
#define PMIC_RAA271084_WDT_CONFIG3                                             PMIC_RAA27108X_WDT_CONFIG3                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CONFIG3_WDT_DIS_LFSR_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDT_CONFIG3_WDT_DIS_LFSR_POS                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CONFIG3_WDT_DIS_LFSR_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDT_CONFIG3_WDT_DIS_LFSR_MSK
#define PMIC_RAA271084_WDT_CONFIG3_WDT_ANS_IDX_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDT_CONFIG3_WDT_ANS_IDX_POS
#define PMIC_RAA271084_WDT_CONFIG3_WDT_ANS_IDX_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDT_CONFIG3_WDT_ANS_IDX_MSK
#define PMIC_RAA271084_WDT_CONFIG3_WDT_MODE_POS                                PMIC_RAA27108X_WDT_CONFIG3_WDT_MODE_POS   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_CONFIG3_WDT_MODE_MSK                                PMIC_RAA27108X_WDT_CONFIG3_WDT_MODE_MSK   /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_SST */
#define PMIC_RAA271084_WDT_SST                                                 PMIC_RAA27108X_WDT_SST                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_SST_SST_RUNNING_POS                                 PMIC_RAA27108X_WDT_SST_SST_RUNNING_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_SST_SST_RUNNING_MSK                                 PMIC_RAA27108X_WDT_SST_SST_RUNNING_MSK    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_SST_EXIT_SST_POS                                    PMIC_RAA27108X_WDT_SST_EXIT_SST_POS       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_SST_EXIT_SST_MSK                                    PMIC_RAA27108X_WDT_SST_EXIT_SST_MSK       /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_KICK_REG */
#define PMIC_RAA271084_WDT_KICK_REG                                            PMIC_RAA27108X_WDT_KICK_REG               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_KICK_REG_WDT_KICK_REG_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDT_KICK_REG_WDT_KICK_REG_POS                                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_KICK_REG_WDT_KICK_REG_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDT_KICK_REG_WDT_KICK_REG_MSK                                                                         /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_LFSR */
#define PMIC_RAA271084_WDT_LFSR                                                PMIC_RAA27108X_WDT_LFSR                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_LFSR_WDT_LFSR_POS                                   PMIC_RAA27108X_WDT_LFSR_WDT_LFSR_POS      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_LFSR_WDT_LFSR_MSK                                   PMIC_RAA27108X_WDT_LFSR_WDT_LFSR_MSK      /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_ACC_THRESH */
#define PMIC_RAA271084_WDT_ACC_THRESH                                          PMIC_RAA27108X_WDT_ACC_THRESH             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_ACC_THRESH_WDT_ACC_THRESH_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDT_ACC_THRESH_WDT_ACC_THRESH_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_ACC_THRESH_WDT_ACC_THRESH_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDT_ACC_THRESH_WDT_ACC_THRESH_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_ACC */
#define PMIC_RAA271084_WDT_ACC                                                 PMIC_RAA27108X_WDT_ACC                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_ACC_WDT_ACC_POS                                     PMIC_RAA27108X_WDT_ACC_WDT_ACC_POS        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_ACC_WDT_ACC_MSK                                     PMIC_RAA27108X_WDT_ACC_WDT_ACC_MSK        /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_ACC_CLEAR */
#define PMIC_RAA271084_WDT_ACC_CLEAR                                           PMIC_RAA27108X_WDT_ACC_CLEAR              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_ACC_CLEAR_WDT_ACC_CLEAR_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDT_ACC_CLEAR_WDT_ACC_CLEAR_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_ACC_CLEAR_WDT_ACC_CLEAR_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDT_ACC_CLEAR_WDT_ACC_CLEAR_MSK

/* WDT_TOACC_THRESH */
#define PMIC_RAA271084_WDT_TOACC_THRESH                                        PMIC_RAA27108X_WDT_TOACC_THRESH           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_TOACC_THRESH_WDT_TOACC_THRESH_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDT_TOACC_THRESH_WDT_TOACC_THRESH_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_TOACC_THRESH_WDT_TOACC_THRESH_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDT_TOACC_THRESH_WDT_TOACC_THRESH_MSK

/* WDT_TOACC */
#define PMIC_RAA271084_WDT_TOACC                                               PMIC_RAA27108X_WDT_TOACC                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_TOACC_WDT_TOACC_POS                                 PMIC_RAA27108X_WDT_TOACC_WDT_TOACC_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_TOACC_WDT_TOACC_MSK                                 PMIC_RAA27108X_WDT_TOACC_WDT_TOACC_MSK    /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_TOACC_CLEAR */
#define PMIC_RAA271084_WDT_TOACC_CLEAR                                         PMIC_RAA27108X_WDT_TOACC_CLEAR            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_TOACC_CLEAR_WDT_TOACC_CLEAR_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDT_TOACC_CLEAR_WDT_TOACC_CLEAR_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_TOACC_CLEAR_WDT_TOACC_CLEAR_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_WDT_TOACC_CLEAR_WDT_TOACC_CLEAR_MSK

/* WDT_TICK */
#define PMIC_RAA271084_WDT_TICK                                                PMIC_RAA27108X_WDT_TICK                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_TICK_WDT_ULTICK_POS                                 PMIC_RAA27108X_WDT_TICK_WDT_ULTICK_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_TICK_WDT_ULTICK_MSK                                 PMIC_RAA27108X_WDT_TICK_WDT_ULTICK_MSK    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_TICK_WDT_LLTICK_POS                                 PMIC_RAA27108X_WDT_TICK_WDT_LLTICK_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_TICK_WDT_LLTICK_MSK                                 PMIC_RAA27108X_WDT_TICK_WDT_LLTICK_MSK    /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_LLCNT */
#define PMIC_RAA271084_WDT_LLCNT                                               PMIC_RAA27108X_WDT_LLCNT                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_LLCNT_WDT_LLCNT_POS                                 PMIC_RAA27108X_WDT_LLCNT_WDT_LLCNT_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_LLCNT_WDT_LLCNT_MSK                                 PMIC_RAA27108X_WDT_LLCNT_WDT_LLCNT_MSK    /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_ULCNT */
#define PMIC_RAA271084_WDT_ULCNT                                               PMIC_RAA27108X_WDT_ULCNT                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_ULCNT_WDT_ULCNT_POS                                 PMIC_RAA27108X_WDT_ULCNT_WDT_ULCNT_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_ULCNT_WDT_ULCNT_MSK                                 PMIC_RAA27108X_WDT_ULCNT_WDT_ULCNT_MSK    /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_TOTICK */
#define PMIC_RAA271084_WDT_TOTICK                                              PMIC_RAA27108X_WDT_TOTICK                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_TOTICK_WDT_TOTICK_POS                               PMIC_RAA27108X_WDT_TOTICK_WDT_TOTICK_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_TOTICK_WDT_TOTICK_MSK                               PMIC_RAA27108X_WDT_TOTICK_WDT_TOTICK_MSK  /* PRQA S 1534 # Advisory R-2.5 */

/* WDT_TOCNT */
#define PMIC_RAA271084_WDT_TOCNT                                               PMIC_RAA27108X_WDT_TOCNT                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_TOCNT_WDT_TOCNT_POS                                 PMIC_RAA27108X_WDT_TOCNT_WDT_TOCNT_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_WDT_TOCNT_WDT_TOCNT_MSK                                 PMIC_RAA27108X_WDT_TOCNT_WDT_TOCNT_MSK    /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_STATUS_1 */
#define PMIC_RAA271084_FAULT_STATUS_1                                          PMIC_RAA27108X_FAULT_STATUS_1             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_1_FB2_SEVERE_OV_FAULT_RECORD_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_1_FB2_SEVERE_OV_FAULT_RECORD_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_1_FB2_SEVERE_OV_FAULT_RECORD_MSK                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_1_FB2_SEVERE_OV_FAULT_RECORD_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_1_FB2_SEVERE_UV_FAULT_RECORD_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_1_FB2_SEVERE_UV_FAULT_RECORD_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_1_FB2_SEVERE_UV_FAULT_RECORD_MSK                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_1_FB2_SEVERE_UV_FAULT_RECORD_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_1_FB2_WARN_OV_FAULT_RECORD_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_1_FB2_WARN_OV_FAULT_RECORD_POS                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_1_FB2_WARN_OV_FAULT_RECORD_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_1_FB2_WARN_OV_FAULT_RECORD_MSK                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_1_FB2_WARN_UV_FAULT_RECORD_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_1_FB2_WARN_UV_FAULT_RECORD_POS                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_1_FB2_WARN_UV_FAULT_RECORD_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_1_FB2_WARN_UV_FAULT_RECORD_MSK                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_1_FB1_SEVERE_OV_FAULT_RECORD_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_1_FB1_SEVERE_OV_FAULT_RECORD_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_1_FB1_SEVERE_OV_FAULT_RECORD_MSK                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_1_FB1_SEVERE_OV_FAULT_RECORD_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_1_FB1_SEVERE_UV_FAULT_RECORD_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_1_FB1_SEVERE_UV_FAULT_RECORD_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_1_FB1_SEVERE_UV_FAULT_RECORD_MSK                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_1_FB1_SEVERE_UV_FAULT_RECORD_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_1_FB1_WARN_OV_FAULT_RECORD_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_1_FB1_WARN_OV_FAULT_RECORD_POS                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_1_FB1_WARN_OV_FAULT_RECORD_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_1_FB1_WARN_OV_FAULT_RECORD_MSK                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_1_FB1_WARN_UV_FAULT_RECORD_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_1_FB1_WARN_UV_FAULT_RECORD_POS                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_1_FB1_WARN_UV_FAULT_RECORD_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_1_FB1_WARN_UV_FAULT_RECORD_MSK                                                           /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_STATUS_2 */
#define PMIC_RAA271084_FAULT_STATUS_2                                          PMIC_RAA27108X_FAULT_STATUS_2             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_2_LDO2_SEVERE_OV_FAULT_RECORD_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_2_LDO2_SEVERE_OV_FAULT_RECORD_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_2_LDO2_SEVERE_OV_FAULT_RECORD_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_2_LDO2_SEVERE_OV_FAULT_RECORD_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_2_LDO2_SEVERE_UV_FAULT_RECORD_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_2_LDO2_SEVERE_UV_FAULT_RECORD_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_2_LDO2_SEVERE_UV_FAULT_RECORD_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_2_LDO2_SEVERE_UV_FAULT_RECORD_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_2_LDO2_WARN_OV_FAULT_RECORD_POS                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_2_LDO2_WARN_OV_FAULT_RECORD_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_2_LDO2_WARN_OV_FAULT_RECORD_MSK                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_2_LDO2_WARN_OV_FAULT_RECORD_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_2_LDO2_WARN_UV_FAULT_RECORD_POS                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_2_LDO2_WARN_UV_FAULT_RECORD_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_2_LDO2_WARN_UV_FAULT_RECORD_MSK                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_2_LDO2_WARN_UV_FAULT_RECORD_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_2_LDO1_SEVERE_OV_FAULT_RECORD_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_2_LDO1_SEVERE_OV_FAULT_RECORD_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_2_LDO1_SEVERE_OV_FAULT_RECORD_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_2_LDO1_SEVERE_OV_FAULT_RECORD_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_2_LDO1_SEVERE_UV_FAULT_RECORD_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_2_LDO1_SEVERE_UV_FAULT_RECORD_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_2_LDO1_SEVERE_UV_FAULT_RECORD_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_2_LDO1_SEVERE_UV_FAULT_RECORD_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_2_LDO1_WARN_OV_FAULT_RECORD_POS                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_2_LDO1_WARN_OV_FAULT_RECORD_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_2_LDO1_WARN_OV_FAULT_RECORD_MSK                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_2_LDO1_WARN_OV_FAULT_RECORD_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_2_LDO1_WARN_UV_FAULT_RECORD_POS                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_2_LDO1_WARN_UV_FAULT_RECORD_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_2_LDO1_WARN_UV_FAULT_RECORD_MSK                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_2_LDO1_WARN_UV_FAULT_RECORD_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_STATUS_3 */
#define PMIC_RAA271084_FAULT_STATUS_3                                          PMIC_RAA27108X_FAULT_STATUS_3             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_3_LDO4_SEVERE_OV_FAULT_RECORD_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_3_LDO4_SEVERE_OV_FAULT_RECORD_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_3_LDO4_SEVERE_OV_FAULT_RECORD_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_3_LDO4_SEVERE_OV_FAULT_RECORD_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_3_LDO4_SEVERE_UV_FAULT_RECORD_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_3_LDO4_SEVERE_UV_FAULT_RECORD_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_3_LDO4_SEVERE_UV_FAULT_RECORD_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_3_LDO4_SEVERE_UV_FAULT_RECORD_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_3_LDO4_WARN_OV_FAULT_RECORD_POS                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_3_LDO4_WARN_OV_FAULT_RECORD_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_3_LDO4_WARN_OV_FAULT_RECORD_MSK                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_3_LDO4_WARN_OV_FAULT_RECORD_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_3_LDO4_WARN_UV_FAULT_RECORD_POS                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_3_LDO4_WARN_UV_FAULT_RECORD_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_3_LDO4_WARN_UV_FAULT_RECORD_MSK                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_3_LDO4_WARN_UV_FAULT_RECORD_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_3_LDO3_SEVERE_OV_FAULT_RECORD_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_3_LDO3_SEVERE_OV_FAULT_RECORD_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_3_LDO3_SEVERE_OV_FAULT_RECORD_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_3_LDO3_SEVERE_OV_FAULT_RECORD_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_3_LDO3_SEVERE_UV_FAULT_RECORD_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_3_LDO3_SEVERE_UV_FAULT_RECORD_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_3_LDO3_SEVERE_UV_FAULT_RECORD_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_3_LDO3_SEVERE_UV_FAULT_RECORD_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_3_LDO3_WARN_OV_FAULT_RECORD_POS                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_3_LDO3_WARN_OV_FAULT_RECORD_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_3_LDO3_WARN_OV_FAULT_RECORD_MSK                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_3_LDO3_WARN_OV_FAULT_RECORD_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_3_LDO3_WARN_UV_FAULT_RECORD_POS                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_3_LDO3_WARN_UV_FAULT_RECORD_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_3_LDO3_WARN_UV_FAULT_RECORD_MSK                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_3_LDO3_WARN_UV_FAULT_RECORD_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_STATUS_4 */
#define PMIC_RAA271084_FAULT_STATUS_4                                          PMIC_RAA27108X_FAULT_STATUS_4             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_4_CLK_OVER_FREQ_FAULT_RECORD_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_4_CLK_OVER_FREQ_FAULT_RECORD_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_4_CLK_OVER_FREQ_FAULT_RECORD_MSK                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_4_CLK_OVER_FREQ_FAULT_RECORD_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_4_CLK_UNDER_FREQ_FAULT_RECORD_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_4_CLK_UNDER_FREQ_FAULT_RECORD_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_4_CLK_UNDER_FREQ_FAULT_RECORD_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_4_CLK_UNDER_FREQ_FAULT_RECORD_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_4_VMONB_FAULT_RECORD_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_4_VMONB_FAULT_RECORD_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_4_VMONB_FAULT_RECORD_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_4_VMONB_FAULT_RECORD_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_4_ERRB_FAULT_RECORD_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_4_ERRB_FAULT_RECORD_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_4_ERRB_FAULT_RECORD_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_4_ERRB_FAULT_RECORD_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_4_COREMON_SEVERE_OV_FAULT_RECORD_POS                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_4_COREMON_SEVERE_OV_FAULT_RECORD_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_4_COREMON_SEVERE_OV_FAULT_RECORD_MSK                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_4_COREMON_SEVERE_OV_FAULT_RECORD_MSK
#define PMIC_RAA271084_FAULT_STATUS_4_COREMON_SEVERE_UV_FAULT_RECORD_POS                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_4_COREMON_SEVERE_UV_FAULT_RECORD_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_4_COREMON_SEVERE_UV_FAULT_RECORD_MSK                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_4_COREMON_SEVERE_UV_FAULT_RECORD_MSK
#define PMIC_RAA271084_FAULT_STATUS_4_COREMON_WARN_OV_FAULT_RECORD_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_4_COREMON_WARN_OV_FAULT_RECORD_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_4_COREMON_WARN_OV_FAULT_RECORD_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_4_COREMON_WARN_OV_FAULT_RECORD_MSK
#define PMIC_RAA271084_FAULT_STATUS_4_COREMON_WARN_UV_FAULT_RECORD_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_4_COREMON_WARN_UV_FAULT_RECORD_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_4_COREMON_WARN_UV_FAULT_RECORD_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_4_COREMON_WARN_UV_FAULT_RECORD_MSK

/* FAULT_STATUS_5 */
#define PMIC_RAA271084_FAULT_STATUS_5                                          PMIC_RAA27108X_FAULT_STATUS_5             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_5_LDO0_SEVERE_OV_FAULT_RECORD_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_5_LDO0_SEVERE_OV_FAULT_RECORD_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_5_LDO0_SEVERE_OV_FAULT_RECORD_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_5_LDO0_SEVERE_OV_FAULT_RECORD_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_5_LDO0_SEVERE_UV_FAULT_RECORD_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_5_LDO0_SEVERE_UV_FAULT_RECORD_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_5_LDO0_SEVERE_UV_FAULT_RECORD_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_5_LDO0_SEVERE_UV_FAULT_RECORD_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_5_LDO0_WARN_OV_FAULT_RECORD_POS                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_5_LDO0_WARN_OV_FAULT_RECORD_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_5_LDO0_WARN_OV_FAULT_RECORD_MSK                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_5_LDO0_WARN_OV_FAULT_RECORD_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_5_LDO0_WARN_UV_FAULT_RECORD_POS                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_5_LDO0_WARN_UV_FAULT_RECORD_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_5_LDO0_WARN_UV_FAULT_RECORD_MSK                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_5_LDO0_WARN_UV_FAULT_RECORD_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_5_DGND_FAULT_RECORD_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_5_DGND_FAULT_RECORD_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_5_DGND_FAULT_RECORD_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_5_DGND_FAULT_RECORD_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_5_AGND_FAULT_RECORD_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_5_AGND_FAULT_RECORD_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_5_AGND_FAULT_RECORD_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_5_AGND_FAULT_RECORD_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_5_VBG_OV_FAULT_RECORD_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_5_VBG_OV_FAULT_RECORD_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_5_VBG_OV_FAULT_RECORD_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_5_VBG_OV_FAULT_RECORD_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_5_VBG_UV_FAULT_RECORD_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_5_VBG_UV_FAULT_RECORD_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_5_VBG_UV_FAULT_RECORD_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_5_VBG_UV_FAULT_RECORD_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_STATUS_6 */
#define PMIC_RAA271084_FAULT_STATUS_6                                          PMIC_RAA27108X_FAULT_STATUS_6             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_6_EOT_CD_ALRM_RECORD_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_6_EOT_CD_ALRM_RECORD_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_6_EOT_CD_ALRM_RECORD_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_6_EOT_CD_ALRM_RECORD_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_6_EOT_OVF_ALRM_RECORD_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_6_EOT_OVF_ALRM_RECORD_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_6_EOT_OVF_ALRM_RECORD_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_6_EOT_OVF_ALRM_RECORD_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_6_EOT_PD_ALRM_RECORD_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_6_EOT_PD_ALRM_RECORD_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_6_EOT_PD_ALRM_RECORD_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_6_EOT_PD_ALRM_RECORD_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_6_EOT_WU_ALRM_RECORD_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_6_EOT_WU_ALRM_RECORD_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_6_EOT_WU_ALRM_RECORD_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_6_EOT_WU_ALRM_RECORD_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_6_DCDC2_OC2_FAULT_RECORD_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_6_DCDC2_OC2_FAULT_RECORD_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_6_DCDC2_OC2_FAULT_RECORD_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_6_DCDC2_OC2_FAULT_RECORD_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_6_CRC_RECHECK_FAULT_RECORD_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_6_CRC_RECHECK_FAULT_RECORD_POS                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_6_CRC_RECHECK_FAULT_RECORD_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_6_CRC_RECHECK_FAULT_RECORD_MSK                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_6_SPI_CRC_FAULT_RECORD_POS                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_6_SPI_CRC_FAULT_RECORD_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_6_SPI_CRC_FAULT_RECORD_MSK                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_6_SPI_CRC_FAULT_RECORD_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_6_SPI_WRITE_FAULT_RECORD_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_6_SPI_WRITE_FAULT_RECORD_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_6_SPI_WRITE_FAULT_RECORD_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_6_SPI_WRITE_FAULT_RECORD_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_STATUS_7 */
#define PMIC_RAA271084_FAULT_STATUS_7                                          PMIC_RAA27108X_FAULT_STATUS_7             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_7_RW_REG_FAULT_RECORD_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_7_RW_REG_FAULT_RECORD_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_7_RW_REG_FAULT_RECORD_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_7_RW_REG_FAULT_RECORD_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_7_REG1_BUCKBOOST_MODE_RECORD_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_7_REG1_BUCKBOOST_MODE_RECORD_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_7_REG1_BUCKBOOST_MODE_RECORD_MSK                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_7_REG1_BUCKBOOST_MODE_RECORD_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_7_VBAT_BELOW_2P5V_FAULT_RECORD_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_7_VBAT_BELOW_2P5V_FAULT_RECORD_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_7_VBAT_BELOW_2P5V_FAULT_RECORD_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_7_VBAT_BELOW_2P5V_FAULT_RECORD_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_7_DCDC1_OC1_FAULT_RECORD_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_7_DCDC1_OC1_FAULT_RECORD_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_7_DCDC1_OC1_FAULT_RECORD_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_7_DCDC1_OC1_FAULT_RECORD_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_7_SSPB_PIN_FAULT_RECORD_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_7_SSPB_PIN_FAULT_RECORD_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_7_SSPB_PIN_FAULT_RECORD_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_7_SSPB_PIN_FAULT_RECORD_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_7_RSTB_PIN_FAULT_RECORD_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_7_RSTB_PIN_FAULT_RECORD_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_7_RSTB_PIN_FAULT_RECORD_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_7_RSTB_PIN_FAULT_RECORD_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_7_TSD_FUSA_FAULT_RECORD_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_7_TSD_FUSA_FAULT_RECORD_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_7_TSD_FUSA_FAULT_RECORD_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_7_TSD_FUSA_FAULT_RECORD_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_7_TSD_LDO34_FAULT_RECORD_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_7_TSD_LDO34_FAULT_RECORD_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_7_TSD_LDO34_FAULT_RECORD_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_7_TSD_LDO34_FAULT_RECORD_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_STATUS_8 */
#define PMIC_RAA271084_FAULT_STATUS_8                                          PMIC_RAA27108X_FAULT_STATUS_8             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_8_WDT_SST_FAULT_RECORD_POS                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_8_WDT_SST_FAULT_RECORD_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_8_WDT_SST_FAULT_RECORD_MSK                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_8_WDT_SST_FAULT_RECORD_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_8_WDT_TOACC_FAULT_RECORD_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_8_WDT_TOACC_FAULT_RECORD_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_8_WDT_TOACC_FAULT_RECORD_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_8_WDT_TOACC_FAULT_RECORD_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_8_WDT_TO_FAULT_RECORD_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_8_WDT_TO_FAULT_RECORD_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_8_WDT_TO_FAULT_RECORD_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_8_WDT_TO_FAULT_RECORD_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_8_WDT_ACC_FAULT_RECORD_POS                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_8_WDT_ACC_FAULT_RECORD_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_8_WDT_ACC_FAULT_RECORD_MSK                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_8_WDT_ACC_FAULT_RECORD_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_8_WDT_ANS_FAULT_RECORD_POS                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_8_WDT_ANS_FAULT_RECORD_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_8_WDT_ANS_FAULT_RECORD_MSK                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_8_WDT_ANS_FAULT_RECORD_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_8_WDT_LATE_FAULT_RECORD_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_8_WDT_LATE_FAULT_RECORD_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_8_WDT_LATE_FAULT_RECORD_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_8_WDT_LATE_FAULT_RECORD_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_8_WDT_EARLY_FAULT_RECORD_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_8_WDT_EARLY_FAULT_RECORD_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_8_WDT_EARLY_FAULT_RECORD_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_8_WDT_EARLY_FAULT_RECORD_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_STATUS_9 */
#define PMIC_RAA271084_FAULT_STATUS_9                                          PMIC_RAA27108X_FAULT_STATUS_9             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_9_VDDIO_OK_FAULT_RECORD_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_9_VDDIO_OK_FAULT_RECORD_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_9_VDDIO_OK_FAULT_RECORD_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_9_VDDIO_OK_FAULT_RECORD_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_9_DCDC1_OC2_FAULT_RECORD_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_9_DCDC1_OC2_FAULT_RECORD_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_9_DCDC1_OC2_FAULT_RECORD_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_9_DCDC1_OC2_FAULT_RECORD_MSK
#define PMIC_RAA271084_FAULT_STATUS_9_MANUAL_FAULT_RECORD_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_9_MANUAL_FAULT_RECORD_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_9_MANUAL_FAULT_RECORD_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_9_MANUAL_FAULT_RECORD_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_9_FUSA_HKOK_FAULT_RECORD_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_9_FUSA_HKOK_FAULT_RECORD_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_STATUS_9_FUSA_HKOK_FAULT_RECORD_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_STATUS_9_FUSA_HKOK_FAULT_RECORD_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_RESP1 */
#define PMIC_RAA271084_OPT_FLT_RESP1                                           0X120u                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP1_OPT_VBAT_BELOW_2P5V_FLT_RESP_POS          7u                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP1_OPT_VBAT_BELOW_2P5V_FLT_RESP_MSK          0x80u                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP1_OPT_REG_CHK_FLT_RESP_POS                  5u                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP1_OPT_REG_CHK_FLT_RESP_MSK                  0x60u                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP1_OPT_SYSCLK_RESP_POS                       4u                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP1_OPT_SYSCLK_RESP_MSK                       0x10u                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP1_OPT_ERRB_RESP_POS                         2u                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP1_OPT_ERRB_RESP_MSK                         0x0Cu                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP1_OPT_VMONB_RESP_POS                        0u                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP1_OPT_VMONB_RESP_MSK                        0x03u                                     /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_RESP2 */
#define PMIC_RAA271084_OPT_FLT_RESP2                                           PMIC_RAA27108X_OPT_FLT_RESP2              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP2_OPT_VDDIO_FLT_RESP_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP2_OPT_VDDIO_FLT_RESP_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP2_OPT_VDDIO_FLT_RESP_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP2_OPT_VDDIO_FLT_RESP_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP2_OPT_DCDC1_OC2_RESP_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP2_OPT_DCDC1_OC2_RESP_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP2_OPT_DCDC1_OC2_RESP_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP2_OPT_DCDC1_OC2_RESP_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP2_OPT_DCDC1_SEV_UVOV_RESP_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP2_OPT_DCDC1_SEV_UVOV_RESP_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP2_OPT_DCDC1_SEV_UVOV_RESP_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP2_OPT_DCDC1_SEV_UVOV_RESP_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP2_OPT_DCDC1_WARN_UVOV_RESP_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP2_OPT_DCDC1_WARN_UVOV_RESP_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP2_OPT_DCDC1_WARN_UVOV_RESP_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP2_OPT_DCDC1_WARN_UVOV_RESP_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_RESP3 */
#define PMIC_RAA271084_OPT_FLT_RESP3                                           PMIC_RAA27108X_OPT_FLT_RESP3              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP3_OPT_DCDC2_SEV_UVOV_RESP_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP3_OPT_DCDC2_SEV_UVOV_RESP_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP3_OPT_DCDC2_SEV_UVOV_RESP_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP3_OPT_DCDC2_SEV_UVOV_RESP_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP3_OPT_DCDC2_WARN_UVOV_RESP_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP3_OPT_DCDC2_WARN_UVOV_RESP_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP3_OPT_DCDC2_WARN_UVOV_RESP_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP3_OPT_DCDC2_WARN_UVOV_RESP_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_RESP4 */
#define PMIC_RAA271084_OPT_FLT_RESP4                                           PMIC_RAA27108X_OPT_FLT_RESP4              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP4_OPT_LDO2_SEV_UVOV_RESP_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO2_SEV_UVOV_RESP_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP4_OPT_LDO2_SEV_UVOV_RESP_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO2_SEV_UVOV_RESP_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP4_OPT_LDO2_WARN_UVOV_RESP_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO2_WARN_UVOV_RESP_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP4_OPT_LDO2_WARN_UVOV_RESP_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO2_WARN_UVOV_RESP_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP4_OPT_LDO1_SEV_UVOV_RESP_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO1_SEV_UVOV_RESP_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP4_OPT_LDO1_SEV_UVOV_RESP_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO1_SEV_UVOV_RESP_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP4_OPT_LDO1_WARN_UVOV_RESP_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO1_WARN_UVOV_RESP_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP4_OPT_LDO1_WARN_UVOV_RESP_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP4_OPT_LDO1_WARN_UVOV_RESP_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_RESP5 */
#define PMIC_RAA271084_OPT_FLT_RESP5                                           PMIC_RAA27108X_OPT_FLT_RESP5              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP5_OPT_LDO4_SEV_UVOV_RESP_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO4_SEV_UVOV_RESP_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP5_OPT_LDO4_SEV_UVOV_RESP_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO4_SEV_UVOV_RESP_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP5_OPT_LDO4_WARN_UVOV_RESP_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO4_WARN_UVOV_RESP_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP5_OPT_LDO4_WARN_UVOV_RESP_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO4_WARN_UVOV_RESP_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP5_OPT_LDO3_SEV_UVOV_RESP_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO3_SEV_UVOV_RESP_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP5_OPT_LDO3_SEV_UVOV_RESP_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO3_SEV_UVOV_RESP_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP5_OPT_LDO3_WARN_UVOV_RESP_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO3_WARN_UVOV_RESP_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP5_OPT_LDO3_WARN_UVOV_RESP_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP5_OPT_LDO3_WARN_UVOV_RESP_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_RESP6 */
#define PMIC_RAA271084_OPT_FLT_RESP6                                           PMIC_RAA27108X_OPT_FLT_RESP6              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP6_OPT_TSD_FUSA_RESP_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP6_OPT_TSD_FUSA_RESP_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP6_OPT_TSD_FUSA_RESP_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP6_OPT_TSD_FUSA_RESP_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP6_OPT_DCDC2_OC2_RESP_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP6_OPT_DCDC2_OC2_RESP_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP6_OPT_DCDC2_OC2_RESP_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP6_OPT_DCDC2_OC2_RESP_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP6_OPT_ARCH_MON_FLT_RESP_POS                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP6_OPT_ARCH_MON_FLT_RESP_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP6_OPT_ARCH_MON_FLT_RESP_MSK                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP6_OPT_ARCH_MON_FLT_RESP_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_RESP7 */
#define PMIC_RAA271084_OPT_FLT_RESP7                                           PMIC_RAA27108X_OPT_FLT_RESP7              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP7_OPT_COREMON_SEV_UV_RESP_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_SEV_UV_RESP_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP7_OPT_COREMON_SEV_UV_RESP_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_SEV_UV_RESP_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP7_OPT_COREMON_SEV_OV_RESP_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_SEV_OV_RESP_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP7_OPT_COREMON_SEV_OV_RESP_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_SEV_OV_RESP_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP7_OPT_COREMON_UV_RESP_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_UV_RESP_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP7_OPT_COREMON_UV_RESP_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_UV_RESP_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP7_OPT_COREMON_OV_RESP_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_OV_RESP_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP7_OPT_COREMON_OV_RESP_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP7_OPT_COREMON_OV_RESP_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_RESP8 */
#define PMIC_RAA271084_OPT_FLT_RESP8                                           PMIC_RAA27108X_OPT_FLT_RESP8              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP8_OPT_LDO0_SEV_UVOV_RESP_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP8_OPT_LDO0_SEV_UVOV_RESP_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP8_OPT_LDO0_SEV_UVOV_RESP_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP8_OPT_LDO0_SEV_UVOV_RESP_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP8_OPT_LDO0_WARN_UVOV_RESP_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP8_OPT_LDO0_WARN_UVOV_RESP_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP8_OPT_LDO0_WARN_UVOV_RESP_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP8_OPT_LDO0_WARN_UVOV_RESP_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP8_OPT_SSPB_FLT_RESP_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP8_OPT_SSPB_FLT_RESP_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP8_OPT_SSPB_FLT_RESP_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP8_OPT_SSPB_FLT_RESP_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP8_OPT_RSTB_FLT_RESP_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP8_OPT_RSTB_FLT_RESP_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_RESP8_OPT_RSTB_FLT_RESP_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_RESP8_OPT_RSTB_FLT_RESP_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_SHDN1 */
#define PMIC_RAA271084_OPT_FLT_SHDN1                                           PMIC_RAA27108X_OPT_FLT_SHDN1              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN1_OPT_LDO4_TSD_SHDN_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_LDO4_TSD_SHDN_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN1_OPT_LDO4_TSD_SHDN_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_LDO4_TSD_SHDN_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN1_OPT_LDO3_TSD_SHDN_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_LDO3_TSD_SHDN_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN1_OPT_LDO3_TSD_SHDN_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_LDO3_TSD_SHDN_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN1_OPT_DCDC2_SEV_UVOV_SHDN_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_DCDC2_SEV_UVOV_SHDN_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN1_OPT_DCDC2_SEV_UVOV_SHDN_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_DCDC2_SEV_UVOV_SHDN_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN1_OPT_DCDC2_WARN_UVOV_SHDN_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_DCDC2_WARN_UVOV_SHDN_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN1_OPT_DCDC2_WARN_UVOV_SHDN_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN1_OPT_DCDC2_WARN_UVOV_SHDN_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FLT_SHDN2 */
#define PMIC_RAA271084_OPT_FLT_SHDN2                                           PMIC_RAA27108X_OPT_FLT_SHDN2              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN2_OPT_LDO4_SEV_UVOV_SHDN_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO4_SEV_UVOV_SHDN_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN2_OPT_LDO4_SEV_UVOV_SHDN_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO4_SEV_UVOV_SHDN_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN2_OPT_LDO4_WARN_UVOV_SHDN_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO4_WARN_UVOV_SHDN_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN2_OPT_LDO4_WARN_UVOV_SHDN_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO4_WARN_UVOV_SHDN_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN2_OPT_LDO3_SEV_UVOV_SHDN_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO3_SEV_UVOV_SHDN_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN2_OPT_LDO3_SEV_UVOV_SHDN_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO3_SEV_UVOV_SHDN_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN2_OPT_LDO3_WARN_UVOV_SHDN_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO3_WARN_UVOV_SHDN_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN2_OPT_LDO3_WARN_UVOV_SHDN_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO3_WARN_UVOV_SHDN_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN2_OPT_LDO2_SEV_UVOV_SHDN_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO2_SEV_UVOV_SHDN_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN2_OPT_LDO2_SEV_UVOV_SHDN_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO2_SEV_UVOV_SHDN_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN2_OPT_LDO2_WARN_UVOV_SHDN_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO2_WARN_UVOV_SHDN_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN2_OPT_LDO2_WARN_UVOV_SHDN_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO2_WARN_UVOV_SHDN_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN2_OPT_LDO1_SEV_UVOV_SHDN_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO1_SEV_UVOV_SHDN_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN2_OPT_LDO1_SEV_UVOV_SHDN_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO1_SEV_UVOV_SHDN_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN2_OPT_LDO1_WARN_UVOV_SHDN_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO1_WARN_UVOV_SHDN_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FLT_SHDN2_OPT_LDO1_WARN_UVOV_SHDN_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FLT_SHDN2_OPT_LDO1_WARN_UVOV_SHDN_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */

/* FAULT_RESP9 */
#define PMIC_RAA271084_FAULT_RESP9                                             PMIC_RAA27108X_FAULT_RESP9                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_RESP9_MANUAL_FAULT_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_RESP9_MANUAL_FAULT_POS                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_RESP9_MANUAL_FAULT_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_RESP9_MANUAL_FAULT_MSK                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_RESP9_MANUAL_FAULT_RESP_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_RESP9_MANUAL_FAULT_RESP_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_FAULT_RESP9_MANUAL_FAULT_RESP_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_FAULT_RESP9_MANUAL_FAULT_RESP_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_INTB_MASK1 */
#define PMIC_RAA271084_OPT_INTB_MASK1                                          PMIC_RAA27108X_OPT_INTB_MASK1             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK1_OPT_INTB_MASK_DCDC1_OC2_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_DCDC1_OC2_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK1_OPT_INTB_MASK_DCDC1_OC2_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_DCDC1_OC2_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK1_OPT_INTB_MASK_TSD34_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_TSD34_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK1_OPT_INTB_MASK_TSD34_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_TSD34_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK1_OPT_INTB_MASK_TSD_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_TSD_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK1_OPT_INTB_MASK_TSD_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_TSD_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK1_OPT_INTB_MASK_SYS_OSC_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_SYS_OSC_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK1_OPT_INTB_MASK_SYS_OSC_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_SYS_OSC_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK1_OPT_INTB_SPI_FAULT_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_SPI_FAULT_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK1_OPT_INTB_SPI_FAULT_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_SPI_FAULT_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK1_OPT_INTB_MASK_DCDC1_OC1_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_DCDC1_OC1_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK1_OPT_INTB_MASK_DCDC1_OC1_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_DCDC1_OC1_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK1_OPT_INTB_MASK_VBAT_BELOW_2P5V_POS                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_VBAT_BELOW_2P5V_POS                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK1_OPT_INTB_MASK_VBAT_BELOW_2P5V_MSK                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_VBAT_BELOW_2P5V_MSK                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK1_OPT_INTB_MASK_REG_FAULT_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_REG_FAULT_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK1_OPT_INTB_MASK_REG_FAULT_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK1_OPT_INTB_MASK_REG_FAULT_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_INTB_MASK2 */
#define PMIC_RAA271084_OPT_INTB_MASK2                                          PMIC_RAA27108X_OPT_INTB_MASK2             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK2_OPT_INTB_MASK_VDDIO_FAULT_POS                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_VDDIO_FAULT_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK2_OPT_INTB_MASK_VDDIO_FAULT_MSK                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_VDDIO_FAULT_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK2_OPT_INTB_MASK_SST_FAULT_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_SST_FAULT_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK2_OPT_INTB_MASK_SST_FAULT_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_SST_FAULT_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK2_OPT_INTB_MASK_REG1_BUCKBOOST_MODE_POS                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_REG1_BUCKBOOST_MODE_POS                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK2_OPT_INTB_MASK_REG1_BUCKBOOST_MODE_MSK                                              /* PRQA S 0791, 0793, 1534 # Required R-5.4, Required R-1.1, Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_REG1_BUCKBOOST_MODE_MSK                                                  /* PRQA S 0791, 0793, 1534 # Required R-5.4, Required R-1.1, Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK2_OPT_INTB_MASK_PIN_FAULT_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_PIN_FAULT_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK2_OPT_INTB_MASK_PIN_FAULT_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_PIN_FAULT_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK2_OPT_INTB_MASK_FB2_UVOV_SEV_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_FB2_UVOV_SEV_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK2_OPT_INTB_MASK_FB2_UVOV_SEV_MSK                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_FB2_UVOV_SEV_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK2_OPT_INTB_MASK_FB2_UVOV_WARN_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_FB2_UVOV_WARN_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK2_OPT_INTB_MASK_FB2_UVOV_WARN_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_FB2_UVOV_WARN_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK2_OPT_INTB_MASK_FB1_UVOV_SEV_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_FB1_UVOV_SEV_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK2_OPT_INTB_MASK_FB1_UVOV_SEV_MSK                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_FB1_UVOV_SEV_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK2_OPT_INTB_MASK_FB1_UVOV_WARN_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_FB1_UVOV_WARN_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK2_OPT_INTB_MASK_FB1_UVOV_WARN_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK2_OPT_INTB_MASK_FB1_UVOV_WARN_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_INTB_MASK3 */
#define PMIC_RAA271084_OPT_INTB_MASK3                                          PMIC_RAA27108X_OPT_INTB_MASK3             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK3_OPT_INTB_MASK_LDO4_UVOV_SEV_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO4_UVOV_SEV_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK3_OPT_INTB_MASK_LDO4_UVOV_SEV_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO4_UVOV_SEV_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK3_OPT_INTB_MASK_LDO4_UVOV_WARN_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO4_UVOV_WARN_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK3_OPT_INTB_MASK_LDO4_UVOV_WARN_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO4_UVOV_WARN_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK3_OPT_INTB_MASK_LDO3_UVOV_SEV_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO3_UVOV_SEV_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK3_OPT_INTB_MASK_LDO3_UVOV_SEV_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO3_UVOV_SEV_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK3_OPT_INTB_MASK_LDO3_UVOV_WARN_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO3_UVOV_WARN_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK3_OPT_INTB_MASK_LDO3_UVOV_WARN_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO3_UVOV_WARN_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK3_OPT_INTB_MASK_LDO2_UVOV_SEV_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO2_UVOV_SEV_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK3_OPT_INTB_MASK_LDO2_UVOV_SEV_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO2_UVOV_SEV_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK3_OPT_INTB_MASK_LDO2_UVOV_WARN_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO2_UVOV_WARN_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK3_OPT_INTB_MASK_LDO2_UVOV_WARN_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO2_UVOV_WARN_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK3_OPT_INTB_MASK_LDO1_UVOV_SEV_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO1_UVOV_SEV_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK3_OPT_INTB_MASK_LDO1_UVOV_SEV_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO1_UVOV_SEV_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK3_OPT_INTB_MASK_LDO1_UVOV_WARN_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO1_UVOV_WARN_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK3_OPT_INTB_MASK_LDO1_UVOV_WARN_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK3_OPT_INTB_MASK_LDO1_UVOV_WARN_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_INTB_MASK4 */
#define PMIC_RAA271084_OPT_INTB_MASK4                                          PMIC_RAA27108X_OPT_INTB_MASK4             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK4_OPT_INTB_MASK_COREM_UVOV_SEV_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_COREM_UVOV_SEV_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK4_OPT_INTB_MASK_COREM_UVOV_SEV_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_COREM_UVOV_SEV_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK4_OPT_INTB_MASK_COREM_UVOV_WARN_POS                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_COREM_UVOV_WARN_POS                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK4_OPT_INTB_MASK_COREM_UVOV_WARN_MSK                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_COREM_UVOV_WARN_MSK                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK4_OPT_INTB_ERRB_FAULT_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_ERRB_FAULT_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK4_OPT_INTB_ERRB_FAULT_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_ERRB_FAULT_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK4_OPT_INTB_VMONB_FAULT_POS                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_VMONB_FAULT_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK4_OPT_INTB_VMONB_FAULT_MSK                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_VMONB_FAULT_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK4_OPT_INTB_MASK_LDO0_UVOV_SEV_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_LDO0_UVOV_SEV_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK4_OPT_INTB_MASK_LDO0_UVOV_SEV_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_LDO0_UVOV_SEV_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK4_OPT_INTB_MASK_LDO0_UVOV_WARN_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_LDO0_UVOV_WARN_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK4_OPT_INTB_MASK_LDO0_UVOV_WARN_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_LDO0_UVOV_WARN_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK4_OPT_INTB_MASK_DCDC2_OC_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_DCDC2_OC_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK4_OPT_INTB_MASK_DCDC2_OC_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_DCDC2_OC_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK4_OPT_INTB_MASK_ARCHMON_FAULT_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_ARCHMON_FAULT_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_INTB_MASK4_OPT_INTB_MASK_ARCHMON_FAULT_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_INTB_MASK4_OPT_INTB_MASK_ARCHMON_FAULT_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */

/* INTB_MASK5 */
#define PMIC_RAA271084_INTB_MASK5                                              PMIC_RAA27108X_INTB_MASK5                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK5_INTB_MASK_CD_ZERO_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK5_INTB_MASK_CD_ZERO_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK5_INTB_MASK_CD_ZERO_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK5_INTB_MASK_CD_ZERO_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK5_INTB_MASK_EOT_OVF_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK5_INTB_MASK_EOT_OVF_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK5_INTB_MASK_EOT_OVF_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK5_INTB_MASK_EOT_OVF_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK5_INTB_MASK_EOT_PD_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK5_INTB_MASK_EOT_PD_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK5_INTB_MASK_EOT_PD_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK5_INTB_MASK_EOT_PD_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK5_INTB_MASK_EOT_WU_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK5_INTB_MASK_EOT_WU_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK5_INTB_MASK_EOT_WU_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK5_INTB_MASK_EOT_WU_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK5_INTB_MASK_TOACC_FAULT_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK5_INTB_MASK_TOACC_FAULT_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK5_INTB_MASK_TOACC_FAULT_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK5_INTB_MASK_TOACC_FAULT_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK5_INTB_MASK_TO_FAULT_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK5_INTB_MASK_TO_FAULT_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK5_INTB_MASK_TO_FAULT_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK5_INTB_MASK_TO_FAULT_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK5_INTB_MASK_ACC_FAULT_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK5_INTB_MASK_ACC_FAULT_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK5_INTB_MASK_ACC_FAULT_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK5_INTB_MASK_ACC_FAULT_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK5_INTB_MASK_WDT_FAULT_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK5_INTB_MASK_WDT_FAULT_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK5_INTB_MASK_WDT_FAULT_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK5_INTB_MASK_WDT_FAULT_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */

/* INTB_MASK6 */
#define PMIC_RAA271084_INTB_MASK6                                              PMIC_RAA27108X_INTB_MASK6                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK6_INTB_MASK_MANUAL_FAULT_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK6_INTB_MASK_MANUAL_FAULT_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_INTB_MASK6_INTB_MASK_MANUAL_FAULT_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_INTB_MASK6_INTB_MASK_MANUAL_FAULT_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SSPB_MASK1 */
#define PMIC_RAA271084_OPT_SSPB_MASK1                                          PMIC_RAA27108X_OPT_SSPB_MASK1             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK1_OPT_SSPB_MASK_REG_FAULT_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_REG_FAULT_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK1_OPT_SSPB_MASK_REG_FAULT_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_REG_FAULT_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK1_OPT_SSPB_MASK_TSD34_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_TSD34_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK1_OPT_SSPB_MASK_TSD34_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_TSD34_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK1_OPT_SSPB_MASK_TSD_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_TSD_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK1_OPT_SSPB_MASK_TSD_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_TSD_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK1_OPT_SSPB_MASK_SYS_OSC_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_SYS_OSC_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK1_OPT_SSPB_MASK_SYS_OSC_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_SYS_OSC_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB2_UVOV_SEV_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB2_UVOV_SEV_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB2_UVOV_SEV_MSK                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB2_UVOV_SEV_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB2_UVOV_WARN_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB2_UVOV_WARN_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB2_UVOV_WARN_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB2_UVOV_WARN_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB1_UVOV_SEV_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB1_UVOV_SEV_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB1_UVOV_SEV_MSK                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB1_UVOV_SEV_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB1_UVOV_WARN_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB1_UVOV_WARN_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB1_UVOV_WARN_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK1_OPT_SSPB_MASK_FB1_UVOV_WARN_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SSPB_MASK2 */
#define PMIC_RAA271084_OPT_SSPB_MASK2                                          PMIC_RAA27108X_OPT_SSPB_MASK2             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO4_UVOV_SEV_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO4_UVOV_SEV_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO4_UVOV_SEV_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO4_UVOV_SEV_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO4_UVOV_WARN_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO4_UVOV_WARN_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO4_UVOV_WARN_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO4_UVOV_WARN_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO3_UVOV_SEV_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO3_UVOV_SEV_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO3_UVOV_SEV_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO3_UVOV_SEV_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO3_UVOV_WARN_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO3_UVOV_WARN_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO3_UVOV_WARN_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO3_UVOV_WARN_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO2_UVOV_SEV_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO2_UVOV_SEV_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO2_UVOV_SEV_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO2_UVOV_SEV_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO2_UVOV_WARN_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO2_UVOV_WARN_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO2_UVOV_WARN_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO2_UVOV_WARN_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO1_UVOV_SEV_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO1_UVOV_SEV_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO1_UVOV_SEV_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO1_UVOV_SEV_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO1_UVOV_WARN_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO1_UVOV_WARN_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO1_UVOV_WARN_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK2_OPT_SSPB_MASK_LDO1_UVOV_WARN_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SSPB_MASK3 */
#define PMIC_RAA271084_OPT_SSPB_MASK3                                          PMIC_RAA27108X_OPT_SSPB_MASK3             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK3_OPT_SSPB_MASK_COREM_UVOV_SEV_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_COREM_UVOV_SEV_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK3_OPT_SSPB_MASK_COREM_UVOV_SEV_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_COREM_UVOV_SEV_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK3_OPT_SSPB_MASK_COREM_UVOV_WARN_POS                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_COREM_UVOV_WARN_POS                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK3_OPT_SSPB_MASK_COREM_UVOV_WARN_MSK                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_COREM_UVOV_WARN_MSK                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK3_OPT_SSPB_ERRB_FAULT_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_ERRB_FAULT_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK3_OPT_SSPB_ERRB_FAULT_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_ERRB_FAULT_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK3_OPT_SSPB_VMONB_FAULT_POS                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_VMONB_FAULT_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK3_OPT_SSPB_VMONB_FAULT_MSK                                                           /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_VMONB_FAULT_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK3_OPT_SSPB_MASK_LDO0_UVOV_SEV_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_LDO0_UVOV_SEV_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK3_OPT_SSPB_MASK_LDO0_UVOV_SEV_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_LDO0_UVOV_SEV_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK3_OPT_SSPB_MASK_LDO0_UVOV_WARN_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_LDO0_UVOV_WARN_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK3_OPT_SSPB_MASK_LDO0_UVOV_WARN_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_LDO0_UVOV_WARN_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK3_OPT_SSPB_MASK_DCDC2_OC2_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_DCDC2_OC2_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK3_OPT_SSPB_MASK_DCDC2_OC2_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_DCDC2_OC2_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK3_OPT_SSPB_MASK_ARCHMON_FAULT_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_ARCHMON_FAULT_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK3_OPT_SSPB_MASK_ARCHMON_FAULT_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK3_OPT_SSPB_MASK_ARCHMON_FAULT_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */

/* SSPB_MASK4 */
#define PMIC_RAA271084_SSPB_MASK4                                              PMIC_RAA27108X_SSPB_MASK4                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SSPB_MASK4_SSPB_MASK_TOACC_FAULT_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SSPB_MASK4_SSPB_MASK_TOACC_FAULT_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SSPB_MASK4_SSPB_MASK_TOACC_FAULT_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SSPB_MASK4_SSPB_MASK_TOACC_FAULT_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SSPB_MASK4_SSPB_MASK_TO_FAULT_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SSPB_MASK4_SSPB_MASK_TO_FAULT_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SSPB_MASK4_SSPB_MASK_TO_FAULT_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SSPB_MASK4_SSPB_MASK_TO_FAULT_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SSPB_MASK4_SSPB_MASK_ACC_FAULT_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SSPB_MASK4_SSPB_MASK_ACC_FAULT_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SSPB_MASK4_SSPB_MASK_ACC_FAULT_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SSPB_MASK4_SSPB_MASK_ACC_FAULT_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SSPB_MASK4_SSPB_MASK_WDT_FAULT_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SSPB_MASK4_SSPB_MASK_WDT_FAULT_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SSPB_MASK4_SSPB_MASK_WDT_FAULT_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SSPB_MASK4_SSPB_MASK_WDT_FAULT_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */

/* SSPB_CTRL */
#define PMIC_RAA271084_SSPB_CTRL                                               PMIC_RAA27108X_SSPB_CTRL                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SSPB_CTRL_FORCE_SSPB_OFF_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SSPB_CTRL_FORCE_SSPB_OFF_POS                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SSPB_CTRL_FORCE_SSPB_OFF_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SSPB_CTRL_FORCE_SSPB_OFF_MSK                                                                          /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SSPB_MASK5 */
#define PMIC_RAA271084_OPT_SSPB_MASK5                                          PMIC_RAA27108X_OPT_SSPB_MASK5             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK5_OPT_SSPB_MASK_VDDIO_FAULT_POS                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK5_OPT_SSPB_MASK_VDDIO_FAULT_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK5_OPT_SSPB_MASK_VDDIO_FAULT_MSK                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK5_OPT_SSPB_MASK_VDDIO_FAULT_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK5_OPT_SSPB_MASK_DCDC1_OC2_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK5_OPT_SSPB_MASK_DCDC1_OC2_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SSPB_MASK5_OPT_SSPB_MASK_DCDC1_OC2_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SSPB_MASK5_OPT_SSPB_MASK_DCDC1_OC2_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_VOUT */
#define PMIC_RAA271084_OPT_VOUT                                                PMIC_RAA27108X_OPT_VOUT                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_VOUT_OPT_LDO4_VOUT_POS                              PMIC_RAA27108X_OPT_VOUT_OPT_LDO4_VOUT_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_VOUT_OPT_LDO4_VOUT_MSK                              PMIC_RAA27108X_OPT_VOUT_OPT_LDO4_VOUT_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_VOUT_OPT_LDO3_VOUT_POS                              PMIC_RAA27108X_OPT_VOUT_OPT_LDO3_VOUT_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_VOUT_OPT_LDO3_VOUT_MSK                              PMIC_RAA27108X_OPT_VOUT_OPT_LDO3_VOUT_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_VOUT_OPT_LDO2_VOUT_POS                              PMIC_RAA27108X_OPT_VOUT_OPT_LDO2_VOUT_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_VOUT_OPT_LDO2_VOUT_MSK                              PMIC_RAA27108X_OPT_VOUT_OPT_LDO2_VOUT_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_VOUT_OPT_LDO1_VOUT_POS                              PMIC_RAA27108X_OPT_VOUT_OPT_LDO1_VOUT_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_VOUT_OPT_LDO1_VOUT_MSK                              PMIC_RAA27108X_OPT_VOUT_OPT_LDO1_VOUT_MSK /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FB1_THRESH */
#define PMIC_RAA271084_OPT_FB1_THRESH                                          PMIC_RAA27108X_OPT_FB1_THRESH             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FB1_THRESH_OPT_DCDC1_WARN_OV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FB1_THRESH_OPT_DCDC1_WARN_OV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FB1_THRESH_OPT_DCDC1_WARN_OV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FB1_THRESH_OPT_DCDC1_WARN_OV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FB1_THRESH_OPT_DCDC1_WARN_UV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FB1_THRESH_OPT_DCDC1_WARN_UV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FB1_THRESH_OPT_DCDC1_WARN_UV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FB1_THRESH_OPT_DCDC1_WARN_UV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FB1_THRESH_OPT_DCDC1_SEV_OV_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FB1_THRESH_OPT_DCDC1_SEV_OV_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FB1_THRESH_OPT_DCDC1_SEV_OV_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FB1_THRESH_OPT_DCDC1_SEV_OV_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FB1_THRESH_OPT_DCDC1_SEV_UV_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FB1_THRESH_OPT_DCDC1_SEV_UV_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FB1_THRESH_OPT_DCDC1_SEV_UV_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FB1_THRESH_OPT_DCDC1_SEV_UV_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FB2_THRESH */
#define PMIC_RAA271084_OPT_FB2_THRESH                                          PMIC_RAA27108X_OPT_FB2_THRESH             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FB2_THRESH_OPT_DCDC2_WARN_OV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FB2_THRESH_OPT_DCDC2_WARN_OV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FB2_THRESH_OPT_DCDC2_WARN_OV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FB2_THRESH_OPT_DCDC2_WARN_OV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FB2_THRESH_OPT_DCDC2_WARN_UV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FB2_THRESH_OPT_DCDC2_WARN_UV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FB2_THRESH_OPT_DCDC2_WARN_UV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FB2_THRESH_OPT_DCDC2_WARN_UV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FB2_THRESH_OPT_DCDC2_SEV_OV_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FB2_THRESH_OPT_DCDC2_SEV_OV_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FB2_THRESH_OPT_DCDC2_SEV_OV_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FB2_THRESH_OPT_DCDC2_SEV_OV_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FB2_THRESH_OPT_DCDC2_SEV_UV_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FB2_THRESH_OPT_DCDC2_SEV_UV_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FB2_THRESH_OPT_DCDC2_SEV_UV_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FB2_THRESH_OPT_DCDC2_SEV_UV_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_LDO1_THRESH */
#define PMIC_RAA271084_OPT_LDO1_THRESH                                         PMIC_RAA27108X_OPT_LDO1_THRESH            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO1_THRESH_OPT_LDO1_WARN_OV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO1_THRESH_OPT_LDO1_WARN_OV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO1_THRESH_OPT_LDO1_WARN_OV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO1_THRESH_OPT_LDO1_WARN_OV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO1_THRESH_OPT_LDO1_WARN_UV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO1_THRESH_OPT_LDO1_WARN_UV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO1_THRESH_OPT_LDO1_WARN_UV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO1_THRESH_OPT_LDO1_WARN_UV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO1_THRESH_OPT_LDO1_SEV_OV_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO1_THRESH_OPT_LDO1_SEV_OV_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO1_THRESH_OPT_LDO1_SEV_OV_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO1_THRESH_OPT_LDO1_SEV_OV_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO1_THRESH_OPT_LDO1_SEV_UV_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO1_THRESH_OPT_LDO1_SEV_UV_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO1_THRESH_OPT_LDO1_SEV_UV_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO1_THRESH_OPT_LDO1_SEV_UV_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_LDO2_THRESH */
#define PMIC_RAA271084_OPT_LDO2_THRESH                                         PMIC_RAA27108X_OPT_LDO2_THRESH            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO2_THRESH_OPT_LDO2_WARN_OV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO2_THRESH_OPT_LDO2_WARN_OV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO2_THRESH_OPT_LDO2_WARN_OV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO2_THRESH_OPT_LDO2_WARN_OV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO2_THRESH_OPT_LDO2_WARN_UV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO2_THRESH_OPT_LDO2_WARN_UV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO2_THRESH_OPT_LDO2_WARN_UV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO2_THRESH_OPT_LDO2_WARN_UV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO2_THRESH_OPT_LDO2_SEV_OV_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO2_THRESH_OPT_LDO2_SEV_OV_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO2_THRESH_OPT_LDO2_SEV_OV_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO2_THRESH_OPT_LDO2_SEV_OV_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO2_THRESH_OPT_LDO2_SEV_UV_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO2_THRESH_OPT_LDO2_SEV_UV_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO2_THRESH_OPT_LDO2_SEV_UV_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO2_THRESH_OPT_LDO2_SEV_UV_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_LDO3_THRESH */
#define PMIC_RAA271084_OPT_LDO3_THRESH                                         PMIC_RAA27108X_OPT_LDO3_THRESH            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO3_THRESH_OPT_LDO3_WARN_OV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO3_THRESH_OPT_LDO3_WARN_OV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO3_THRESH_OPT_LDO3_WARN_OV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO3_THRESH_OPT_LDO3_WARN_OV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO3_THRESH_OPT_LDO3_WARN_UV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO3_THRESH_OPT_LDO3_WARN_UV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO3_THRESH_OPT_LDO3_WARN_UV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO3_THRESH_OPT_LDO3_WARN_UV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO3_THRESH_OPT_LDO3_SEV_OV_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO3_THRESH_OPT_LDO3_SEV_OV_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO3_THRESH_OPT_LDO3_SEV_OV_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO3_THRESH_OPT_LDO3_SEV_OV_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO3_THRESH_OPT_LDO3_SEV_UV_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO3_THRESH_OPT_LDO3_SEV_UV_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO3_THRESH_OPT_LDO3_SEV_UV_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO3_THRESH_OPT_LDO3_SEV_UV_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_LDO4_THRESH */
#define PMIC_RAA271084_OPT_LDO4_THRESH                                         PMIC_RAA27108X_OPT_LDO4_THRESH            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO4_THRESH_OPT_LDO4_WARN_OV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO4_THRESH_OPT_LDO4_WARN_OV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO4_THRESH_OPT_LDO4_WARN_OV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO4_THRESH_OPT_LDO4_WARN_OV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO4_THRESH_OPT_LDO4_WARN_UV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO4_THRESH_OPT_LDO4_WARN_UV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO4_THRESH_OPT_LDO4_WARN_UV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO4_THRESH_OPT_LDO4_WARN_UV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO4_THRESH_OPT_LDO4_SEV_OV_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO4_THRESH_OPT_LDO4_SEV_OV_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO4_THRESH_OPT_LDO4_SEV_OV_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO4_THRESH_OPT_LDO4_SEV_OV_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO4_THRESH_OPT_LDO4_SEV_UV_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO4_THRESH_OPT_LDO4_SEV_UV_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO4_THRESH_OPT_LDO4_SEV_UV_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO4_THRESH_OPT_LDO4_SEV_UV_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_COREMON_THRESH */
#define PMIC_RAA271084_OPT_COREMON_THRESH                                      PMIC_RAA27108X_OPT_COREMON_THRESH         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_COREMON_THRESH_OPT_COREMON_WARN_OV_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_COREMON_THRESH_OPT_COREMON_WARN_OV_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_COREMON_THRESH_OPT_COREMON_WARN_OV_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_COREMON_THRESH_OPT_COREMON_WARN_OV_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_COREMON_THRESH_OPT_COREMON_WARN_UV_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_COREMON_THRESH_OPT_COREMON_WARN_UV_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_COREMON_THRESH_OPT_COREMON_WARN_UV_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_COREMON_THRESH_OPT_COREMON_WARN_UV_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_COREMON_THRESH_OPT_COREMON_SEV_OV_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_COREMON_THRESH_OPT_COREMON_SEV_OV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_COREMON_THRESH_OPT_COREMON_SEV_OV_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_COREMON_THRESH_OPT_COREMON_SEV_OV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_COREMON_THRESH_OPT_COREMON_SEV_UV_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_COREMON_THRESH_OPT_COREMON_SEV_UV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_COREMON_THRESH_OPT_COREMON_SEV_UV_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_COREMON_THRESH_OPT_COREMON_SEV_UV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_LDO0_THRESH */
#define PMIC_RAA271084_OPT_LDO0_THRESH                                         PMIC_RAA27108X_OPT_LDO0_THRESH            /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO0_THRESH_OPT_LDO0_WARN_OV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO0_THRESH_OPT_LDO0_WARN_OV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO0_THRESH_OPT_LDO0_WARN_OV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO0_THRESH_OPT_LDO0_WARN_OV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO0_THRESH_OPT_LDO0_WARN_UV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO0_THRESH_OPT_LDO0_WARN_UV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO0_THRESH_OPT_LDO0_WARN_UV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO0_THRESH_OPT_LDO0_WARN_UV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO0_THRESH_OPT_LDO0_SEV_OV_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO0_THRESH_OPT_LDO0_SEV_OV_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO0_THRESH_OPT_LDO0_SEV_OV_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO0_THRESH_OPT_LDO0_SEV_OV_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO0_THRESH_OPT_LDO0_SEV_UV_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO0_THRESH_OPT_LDO0_SEV_UV_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_LDO0_THRESH_OPT_LDO0_SEV_UV_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_LDO0_THRESH_OPT_LDO0_SEV_UV_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FAULT_DLY1 */
#define PMIC_RAA271084_OPT_FAULT_DLY1                                          PMIC_RAA27108X_OPT_FAULT_DLY1             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY1_OPT_DCDC2_SEV_OVUV_DLY_FILT_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY1_OPT_DCDC2_SEV_OVUV_DLY_FILT_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY1_OPT_DCDC2_SEV_OVUV_DLY_FILT_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY1_OPT_DCDC2_SEV_OVUV_DLY_FILT_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY1_OPT_DCDC2_WARN_OVUV_DLY_FILT_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY1_OPT_DCDC2_WARN_OVUV_DLY_FILT_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY1_OPT_DCDC2_WARN_OVUV_DLY_FILT_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY1_OPT_DCDC2_WARN_OVUV_DLY_FILT_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY1_OPT_DCDC1_SEV_OVUV_DLY_FILT_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY1_OPT_DCDC1_SEV_OVUV_DLY_FILT_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY1_OPT_DCDC1_SEV_OVUV_DLY_FILT_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY1_OPT_DCDC1_SEV_OVUV_DLY_FILT_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY1_OPT_DCDC1_WARN_OVUV_DLY_FILT_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY1_OPT_DCDC1_WARN_OVUV_DLY_FILT_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY1_OPT_DCDC1_WARN_OVUV_DLY_FILT_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY1_OPT_DCDC1_WARN_OVUV_DLY_FILT_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FAULT_DLY2 */
#define PMIC_RAA271084_OPT_FAULT_DLY2                                          PMIC_RAA27108X_OPT_FAULT_DLY2             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY2_OPT_LDO2_SEV_OVUV_DLY_FILT_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY2_OPT_LDO2_SEV_OVUV_DLY_FILT_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY2_OPT_LDO2_SEV_OVUV_DLY_FILT_MSK                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY2_OPT_LDO2_SEV_OVUV_DLY_FILT_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY2_OPT_LDO2_WARN_OVUV_DLY_FILT_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY2_OPT_LDO2_WARN_OVUV_DLY_FILT_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY2_OPT_LDO2_WARN_OVUV_DLY_FILT_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY2_OPT_LDO2_WARN_OVUV_DLY_FILT_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY2_OPT_LDO1_SEV_OVUV_DLY_FILT_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY2_OPT_LDO1_SEV_OVUV_DLY_FILT_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY2_OPT_LDO1_SEV_OVUV_DLY_FILT_MSK                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY2_OPT_LDO1_SEV_OVUV_DLY_FILT_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY2_OPT_LDO1_WARN_OVUV_DLY_FILT_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY2_OPT_LDO1_WARN_OVUV_DLY_FILT_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY2_OPT_LDO1_WARN_OVUV_DLY_FILT_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY2_OPT_LDO1_WARN_OVUV_DLY_FILT_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FAULT_DLY3 */
#define PMIC_RAA271084_OPT_FAULT_DLY3                                          PMIC_RAA27108X_OPT_FAULT_DLY3             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY3_OPT_LDO4_SEV_OVUV_DLY_FILT_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY3_OPT_LDO4_SEV_OVUV_DLY_FILT_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY3_OPT_LDO4_SEV_OVUV_DLY_FILT_MSK                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY3_OPT_LDO4_SEV_OVUV_DLY_FILT_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY3_OPT_LDO4_WARN_OVUV_DLY_FILT_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY3_OPT_LDO4_WARN_OVUV_DLY_FILT_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY3_OPT_LDO4_WARN_OVUV_DLY_FILT_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY3_OPT_LDO4_WARN_OVUV_DLY_FILT_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY3_OPT_LDO3_SEV_OVUV_DLY_FILT_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY3_OPT_LDO3_SEV_OVUV_DLY_FILT_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY3_OPT_LDO3_SEV_OVUV_DLY_FILT_MSK                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY3_OPT_LDO3_SEV_OVUV_DLY_FILT_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY3_OPT_LDO3_WARN_OVUV_DLY_FILT_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY3_OPT_LDO3_WARN_OVUV_DLY_FILT_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY3_OPT_LDO3_WARN_OVUV_DLY_FILT_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY3_OPT_LDO3_WARN_OVUV_DLY_FILT_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FAULT_DLY4 */
#define PMIC_RAA271084_OPT_FAULT_DLY4                                          PMIC_RAA27108X_OPT_FAULT_DLY4             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY4_OPT_COREMON_SEV_UV_DLY_FILT_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY4_OPT_COREMON_SEV_UV_DLY_FILT_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY4_OPT_COREMON_SEV_UV_DLY_FILT_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY4_OPT_COREMON_SEV_UV_DLY_FILT_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY4_OPT_COREMON_WARN_UV_DLY_FILT_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY4_OPT_COREMON_WARN_UV_DLY_FILT_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY4_OPT_COREMON_WARN_UV_DLY_FILT_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY4_OPT_COREMON_WARN_UV_DLY_FILT_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY4_OPT_COREMON_SEV_OV_DLY_FILT_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY4_OPT_COREMON_SEV_OV_DLY_FILT_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY4_OPT_COREMON_SEV_OV_DLY_FILT_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY4_OPT_COREMON_SEV_OV_DLY_FILT_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY4_OPT_COREMON_WARN_OV_DLY_FILT_POS                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY4_OPT_COREMON_WARN_OV_DLY_FILT_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY4_OPT_COREMON_WARN_OV_DLY_FILT_MSK                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY4_OPT_COREMON_WARN_OV_DLY_FILT_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_FAULT_DLY5 */
#define PMIC_RAA271084_OPT_FAULT_DLY5                                          PMIC_RAA27108X_OPT_FAULT_DLY5             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY5_OPT_LDO0_SEV_OVUV_DLY_FILT_POS                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY5_OPT_LDO0_SEV_OVUV_DLY_FILT_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY5_OPT_LDO0_SEV_OVUV_DLY_FILT_MSK                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY5_OPT_LDO0_SEV_OVUV_DLY_FILT_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY5_OPT_LDO0_WARN_OVUV_DLY_FILT_POS                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY5_OPT_LDO0_WARN_OVUV_DLY_FILT_POS                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY5_OPT_LDO0_WARN_OVUV_DLY_FILT_MSK                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY5_OPT_LDO0_WARN_OVUV_DLY_FILT_MSK                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY5_OPT_ARCH_MON_DLY_FILT_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY5_OPT_ARCH_MON_DLY_FILT_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY5_OPT_ARCH_MON_DLY_FILT_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY5_OPT_ARCH_MON_DLY_FILT_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY5_OPT_TSD_FUSA_DLY_FILT_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY5_OPT_TSD_FUSA_DLY_FILT_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_FAULT_DLY5_OPT_TSD_FUSA_DLY_FILT_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_FAULT_DLY5_OPT_TSD_FUSA_DLY_FILT_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_DEV_MODE1 */
#define PMIC_RAA271084_OPT_DEV_MODE1                                           PMIC_RAA27108X_OPT_DEV_MODE1              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE1_OPT_PSTBY0_IN_DS_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE1_OPT_PSTBY0_IN_DS_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE1_OPT_PSTBY0_IN_DS_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE1_OPT_PSTBY0_IN_DS_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE1_OPT_EN_SEC_ACC_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE1_OPT_EN_SEC_ACC_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE1_OPT_EN_SEC_ACC_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE1_OPT_EN_SEC_ACC_MSK
#define PMIC_RAA271084_OPT_DEV_MODE1_OPT_LDO4_MODE_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO4_MODE_POS
#define PMIC_RAA271084_OPT_DEV_MODE1_OPT_LDO4_MODE_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO4_MODE_MSK
#define PMIC_RAA271084_OPT_DEV_MODE1_OPT_LDO3_MODE_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO3_MODE_POS
#define PMIC_RAA271084_OPT_DEV_MODE1_OPT_LDO3_MODE_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE1_OPT_LDO3_MODE_MSK
#define PMIC_RAA271084_OPT_DEV_MODE1_OPT_SPI_HIZ_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_HIZ_POS                                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE1_OPT_SPI_HIZ_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_HIZ_MSK                                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE1_OPT_SSPB_INV_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SSPB_INV_POS                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE1_OPT_SSPB_INV_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SSPB_INV_MSK                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE1_OPT_SPI_CRC_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_CRC_POS                                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE1_OPT_SPI_CRC_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE1_OPT_SPI_CRC_MSK

/* OPT_DEV_MODE2 */
#define PMIC_RAA271084_OPT_DEV_MODE2                                           PMIC_RAA27108X_OPT_DEV_MODE2              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE2_OPT_WAIT_VTR_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE2_OPT_WAIT_VTR_POS                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE2_OPT_WAIT_VTR_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE2_OPT_WAIT_VTR_MSK                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE2_OPT_INTB_OD_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE2_OPT_INTB_OD_POS                                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE2_OPT_INTB_OD_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE2_OPT_INTB_OD_MSK                                                                         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE2_OPT_RSTB_DLY_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE2_OPT_RSTB_DLY_POS                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE2_OPT_RSTB_DLY_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE2_OPT_RSTB_DLY_MSK                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE2_OPT_DCDC2_SS_RATE_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE2_OPT_DCDC2_SS_RATE_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE2_OPT_DCDC2_SS_RATE_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE2_OPT_DCDC2_SS_RATE_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE2_OPT_DCDC1_SS_RATE_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE2_OPT_DCDC1_SS_RATE_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE2_OPT_DCDC1_SS_RATE_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE2_OPT_DCDC1_SS_RATE_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_DEV_MODE3 */
#define PMIC_RAA271084_OPT_DEV_MODE3                                           PMIC_RAA27108X_OPT_DEV_MODE3              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE3_OPT_LDO4_SS_RATE_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE3_OPT_LDO4_SS_RATE_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE3_OPT_LDO4_SS_RATE_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE3_OPT_LDO4_SS_RATE_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE3_OPT_LDO3_SS_RATE_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE3_OPT_LDO3_SS_RATE_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE3_OPT_LDO3_SS_RATE_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE3_OPT_LDO3_SS_RATE_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE3_OPT_LDO2_SS_RATE_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE3_OPT_LDO2_SS_RATE_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE3_OPT_LDO2_SS_RATE_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE3_OPT_LDO2_SS_RATE_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE3_OPT_LDO1_SS_RATE_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE3_OPT_LDO1_SS_RATE_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_DEV_MODE3_OPT_LDO1_SS_RATE_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_DEV_MODE3_OPT_LDO1_SS_RATE_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */

/* SEL_DEV_MODE1 */
#define PMIC_RAA271084_SEL_DEV_MODE1                                           PMIC_RAA27108X_SEL_DEV_MODE1              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SEL_DEV_MODE1_SEL_FREQ_REG2_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SEL_DEV_MODE1_SEL_FREQ_REG2_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SEL_DEV_MODE1_SEL_FREQ_REG2_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SEL_DEV_MODE1_SEL_FREQ_REG2_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SEL_DEV_MODE1_SEL_FREQ_REG1_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SEL_DEV_MODE1_SEL_FREQ_REG1_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SEL_DEV_MODE1_SEL_FREQ_REG1_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SEL_DEV_MODE1_SEL_FREQ_REG1_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_WAIT_DISCHG1 */
#define PMIC_RAA271084_OPT_WAIT_DISCHG1                                        PMIC_RAA27108X_OPT_WAIT_DISCHG1           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WAIT_DISCHG1_OPT_DCDC2_WAIT_DISCG_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WAIT_DISCHG1_OPT_DCDC2_WAIT_DISCG_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WAIT_DISCHG1_OPT_DCDC2_WAIT_DISCG_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WAIT_DISCHG1_OPT_DCDC2_WAIT_DISCG_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WAIT_DISCHG1_OPT_DCDC1_WAIT_DISCG_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WAIT_DISCHG1_OPT_DCDC1_WAIT_DISCG_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WAIT_DISCHG1_OPT_DCDC1_WAIT_DISCG_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WAIT_DISCHG1_OPT_DCDC1_WAIT_DISCG_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_WAIT_DISCHG2 */
#define PMIC_RAA271084_OPT_WAIT_DISCHG2                                        PMIC_RAA27108X_OPT_WAIT_DISCHG2           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WAIT_DISCHG2_OPT_LDO4_WAIT_DISCG_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WAIT_DISCHG2_OPT_LDO4_WAIT_DISCG_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WAIT_DISCHG2_OPT_LDO4_WAIT_DISCG_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WAIT_DISCHG2_OPT_LDO4_WAIT_DISCG_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WAIT_DISCHG2_OPT_LDO3_WAIT_DISCG_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WAIT_DISCHG2_OPT_LDO3_WAIT_DISCG_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WAIT_DISCHG2_OPT_LDO3_WAIT_DISCG_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WAIT_DISCHG2_OPT_LDO3_WAIT_DISCG_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WAIT_DISCHG2_OPT_LDO2_WAIT_DISCG_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WAIT_DISCHG2_OPT_LDO2_WAIT_DISCG_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WAIT_DISCHG2_OPT_LDO2_WAIT_DISCG_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WAIT_DISCHG2_OPT_LDO2_WAIT_DISCG_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WAIT_DISCHG2_OPT_LDO1_WAIT_DISCG_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WAIT_DISCHG2_OPT_LDO1_WAIT_DISCG_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WAIT_DISCHG2_OPT_LDO1_WAIT_DISCG_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WAIT_DISCHG2_OPT_LDO1_WAIT_DISCG_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_PD_CTRL */
#define PMIC_RAA271084_OPT_PD_CTRL                                             PMIC_RAA27108X_OPT_PD_CTRL                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PD_CTRL_OPT_DIS_PD_LDO4_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO4_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PD_CTRL_OPT_DIS_PD_LDO4_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO4_MSK
#define PMIC_RAA271084_OPT_PD_CTRL_OPT_DIS_PD_LDO3_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO3_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PD_CTRL_OPT_DIS_PD_LDO3_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO3_MSK
#define PMIC_RAA271084_OPT_PD_CTRL_OPT_DIS_PD_LDO2_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO2_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PD_CTRL_OPT_DIS_PD_LDO2_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO2_MSK
#define PMIC_RAA271084_OPT_PD_CTRL_OPT_DIS_PD_LDO1_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO1_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PD_CTRL_OPT_DIS_PD_LDO1_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_LDO1_MSK
#define PMIC_RAA271084_OPT_PD_CTRL_OPT_DIS_PD_DCDC2_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_DCDC2_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PD_CTRL_OPT_DIS_PD_DCDC2_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_DCDC2_MSK
#define PMIC_RAA271084_OPT_PD_CTRL_OPT_DIS_PD_DCDC1_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_DCDC1_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PD_CTRL_OPT_DIS_PD_DCDC1_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PD_CTRL_OPT_DIS_PD_DCDC1_MSK

/* OPT_STATE_CTRL */
#define PMIC_RAA271084_OPT_STATE_CTRL                                          PMIC_RAA27108X_OPT_STATE_CTRL             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_STATE_CTRL_OPT_FLT_HIC_CNT_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_STATE_CTRL_OPT_FLT_HIC_CNT_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_STATE_CTRL_OPT_FLT_HIC_CNT_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_STATE_CTRL_OPT_FLT_HIC_CNT_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_STATE_CTRL_OPT_DS_EXIT_BIST_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_STATE_CTRL_OPT_DS_EXIT_BIST_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_STATE_CTRL_OPT_DS_EXIT_BIST_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_STATE_CTRL_OPT_DS_EXIT_BIST_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_STATE_CTRL_OPT_FAULTED_RELEASE_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_STATE_CTRL_OPT_FAULTED_RELEASE_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_STATE_CTRL_OPT_FAULTED_RELEASE_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_STATE_CTRL_OPT_FAULTED_RELEASE_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_SS */
#define PMIC_RAA271084_OPT_SS                                                  PMIC_RAA27108X_OPT_SS                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SS_OPT_SPREAD_SPECTRUM_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SS_OPT_SPREAD_SPECTRUM_POS                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_SS_OPT_SPREAD_SPECTRUM_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_SS_OPT_SPREAD_SPECTRUM_MSK

/* OPT_WDENB_CTRL */
#define PMIC_RAA271084_OPT_WDENB_CTRL                                          PMIC_RAA27108X_OPT_WDENB_CTRL             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_WDENB_CTRL_OPT_WDENB_OE_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WDENB_CTRL_OPT_WDENB_OE_POS
#define PMIC_RAA271084_OPT_WDENB_CTRL_OPT_WDENB_OE_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_WDENB_CTRL_OPT_WDENB_OE_MSK

/* COREMON_CTRL */
#define PMIC_RAA271084_COREMON_CTRL                                            PMIC_RAA27108X_COREMON_CTRL               /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_COREMON_CTRL_COREMON_SEV_OV_EN_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_COREMON_CTRL_COREMON_SEV_OV_EN_POS
#define PMIC_RAA271084_COREMON_CTRL_COREMON_SEV_OV_EN_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_COREMON_CTRL_COREMON_SEV_OV_EN_MSK
#define PMIC_RAA271084_COREMON_CTRL_COREMON_SEV_UV_EN_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_COREMON_CTRL_COREMON_SEV_UV_EN_POS
#define PMIC_RAA271084_COREMON_CTRL_COREMON_SEV_UV_EN_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_COREMON_CTRL_COREMON_SEV_UV_EN_MSK
#define PMIC_RAA271084_COREMON_CTRL_COREMON_WARN_OV_EN_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_COREMON_CTRL_COREMON_WARN_OV_EN_POS
#define PMIC_RAA271084_COREMON_CTRL_COREMON_WARN_OV_EN_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_COREMON_CTRL_COREMON_WARN_OV_EN_MSK
#define PMIC_RAA271084_COREMON_CTRL_COREMON_WARN_UV_EN_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_COREMON_CTRL_COREMON_WARN_UV_EN_POS
#define PMIC_RAA271084_COREMON_CTRL_COREMON_WARN_UV_EN_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_COREMON_CTRL_COREMON_WARN_UV_EN_MSK

/* OPT_PG_CTRL */
#define PMIC_RAA271084_OPT_PG_CTRL                                             PMIC_RAA27108X_OPT_PG_CTRL                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PG_CTRL_OPT_PG_MON_LDO4_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO4_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PG_CTRL_OPT_PG_MON_LDO4_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO4_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PG_CTRL_OPT_PG_MON_LDO3_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO3_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PG_CTRL_OPT_PG_MON_LDO3_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO3_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PG_CTRL_OPT_PG_MON_LDO2_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO2_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PG_CTRL_OPT_PG_MON_LDO2_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO2_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PG_CTRL_OPT_PG_MON_LDO1_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO1_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PG_CTRL_OPT_PG_MON_LDO1_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO1_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PG_CTRL_OPT_PG_MON_DCDC2_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_DCDC2_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PG_CTRL_OPT_PG_MON_DCDC2_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_DCDC2_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PG_CTRL_OPT_PG_MON_DCDC1_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_DCDC1_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PG_CTRL_OPT_PG_MON_DCDC1_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_DCDC1_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PG_CTRL_OPT_PG_MON_LDO0_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO0_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_PG_CTRL_OPT_PG_MON_LDO0_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_PG_CTRL_OPT_PG_MON_LDO0_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_AMUX_BUF_OFFSET */
#define PMIC_RAA271084_OPT_AMUX_BUF_OFFSET                                     PMIC_RAA27108X_OPT_AMUX_BUF_OFFSET        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_AMUX_BUF_OFFSET_OPT_AMUX_BUF_OFFSET_POS                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_AMUX_BUF_OFFSET_OPT_AMUX_BUF_OFFSET_POS                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_AMUX_BUF_OFFSET_OPT_AMUX_BUF_OFFSET_MSK                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_AMUX_BUF_OFFSET_OPT_AMUX_BUF_OFFSET_MSK                                                           /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_CALIB_OSC32K */
#define PMIC_RAA271084_OPT_CALIB_OSC32K                                        PMIC_RAA27108X_OPT_CALIB_OSC32K           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_CALIB_OSC32K_OPT_CALIB_OSC32K_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_CALIB_OSC32K_OPT_CALIB_OSC32K_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_CALIB_OSC32K_OPT_CALIB_OSC32K_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_CALIB_OSC32K_OPT_CALIB_OSC32K_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */

/* OPT_VDDIO */
#define PMIC_RAA271084_OPT_VDDIO                                               PMIC_RAA27108X_OPT_VDDIO                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_VDDIO_OPT_VDDIO_SEL_POS                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_VDDIO_OPT_VDDIO_SEL_POS                                                                           /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_OPT_VDDIO_OPT_VDDIO_SEL_MSK                                                                       /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_OPT_VDDIO_OPT_VDDIO_SEL_MSK                                                                           /* PRQA S 1534 # Advisory R-2.5 */

/* DATA_STORE */
#define PMIC_RAA271084_DATA_STORE                                              PMIC_RAA27108X_DATA_STORE                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DATA_STORE_DATA_BYTE_POS                                PMIC_RAA27108X_DATA_STORE_DATA_BYTE_POS   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_DATA_STORE_DATA_BYTE_MSK                                PMIC_RAA27108X_DATA_STORE_DATA_BYTE_MSK   /* PRQA S 1534 # Advisory R-2.5 */

/* HOST_MSGCNT */
#define PMIC_RAA271084_HOST_MSGCNT                                             PMIC_RAA27108X_HOST_MSGCNT                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_HOST_MSGCNT_MSG_CNT_POS                                 PMIC_RAA27108X_HOST_MSGCNT_MSG_CNT_POS    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_HOST_MSGCNT_MSG_CNT_MSK                                 PMIC_RAA27108X_HOST_MSGCNT_MSG_CNT_MSK    /* PRQA S 1534 # Advisory R-2.5 */

/* SECURE_KEY */
#define PMIC_RAA271084_SECURE_KEY                                              PMIC_RAA27108X_SECURE_KEY                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SECURE_KEY_KEY_POS                                      PMIC_RAA27108X_SECURE_KEY_KEY_POS         /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SECURE_KEY_KEY_MSK                                      PMIC_RAA27108X_SECURE_KEY_KEY_MSK         /* PRQA S 1534 # Advisory R-2.5 */

/* BIST_DIAG_1 */
#define PMIC_RAA271084_BIST_DIAG_1                                             PMIC_RAA27108X_BIST_DIAG_1                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_1_BIST_STAT_FB2_SEV_UV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB2_SEV_UV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_1_BIST_STAT_FB2_SEV_UV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB2_SEV_UV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_1_BIST_STAT_FB2_SEV_OV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB2_SEV_OV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_1_BIST_STAT_FB2_SEV_OV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB2_SEV_OV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_1_BIST_STAT_FB2_WARN_UV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB2_WARN_UV_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_1_BIST_STAT_FB2_WARN_UV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB2_WARN_UV_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_1_BIST_STAT_FB2_WARN_OV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB2_WARN_OV_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_1_BIST_STAT_FB2_WARN_OV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB2_WARN_OV_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_1_BIST_STAT_FB1_SEV_UV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB1_SEV_UV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_1_BIST_STAT_FB1_SEV_UV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB1_SEV_UV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_1_BIST_STAT_FB1_SEV_OV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB1_SEV_OV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_1_BIST_STAT_FB1_SEV_OV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB1_SEV_OV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_1_BIST_STAT_FB1_WARN_UV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB1_WARN_UV_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_1_BIST_STAT_FB1_WARN_UV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB1_WARN_UV_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_1_BIST_STAT_FB1_WARN_OV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB1_WARN_OV_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_1_BIST_STAT_FB1_WARN_OV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_1_BIST_STAT_FB1_WARN_OV_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */

/* BIST_DIAG_2 */
#define PMIC_RAA271084_BIST_DIAG_2                                             PMIC_RAA27108X_BIST_DIAG_2                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_2_BIST_STAT_LDO2_SEV_UV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO2_SEV_UV_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_2_BIST_STAT_LDO2_SEV_UV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO2_SEV_UV_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_2_BIST_STAT_LDO2_SEV_OV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO2_SEV_OV_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_2_BIST_STAT_LDO2_SEV_OV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO2_SEV_OV_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_2_BIST_STAT_LDO2_WARN_UV_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO2_WARN_UV_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_2_BIST_STAT_LDO2_WARN_UV_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO2_WARN_UV_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_2_BIST_STAT_LDO2_WARN_OV_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO2_WARN_OV_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_2_BIST_STAT_LDO2_WARN_OV_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO2_WARN_OV_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_2_BIST_STAT_LDO1_SEV_UV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO1_SEV_UV_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_2_BIST_STAT_LDO1_SEV_UV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO1_SEV_UV_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_2_BIST_STAT_LDO1_SEV_OV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO1_SEV_OV_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_2_BIST_STAT_LDO1_SEV_OV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO1_SEV_OV_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_2_BIST_STAT_LDO1_WARN_UV_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO1_WARN_UV_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_2_BIST_STAT_LDO1_WARN_UV_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO1_WARN_UV_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_2_BIST_STAT_LDO1_WARN_OV_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO1_WARN_OV_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_2_BIST_STAT_LDO1_WARN_OV_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_2_BIST_STAT_LDO1_WARN_OV_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */

/* BIST_DIAG_3 */
#define PMIC_RAA271084_BIST_DIAG_3                                             PMIC_RAA27108X_BIST_DIAG_3                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_3_BIST_STAT_LDO4_SEV_UV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO4_SEV_UV_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_3_BIST_STAT_LDO4_SEV_UV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO4_SEV_UV_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_3_BIST_STAT_LDO4_SEV_OV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO4_SEV_OV_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_3_BIST_STAT_LDO4_SEV_OV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO4_SEV_OV_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_3_BIST_STAT_LDO4_WARN_UV_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO4_WARN_UV_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_3_BIST_STAT_LDO4_WARN_UV_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO4_WARN_UV_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_3_BIST_STAT_LDO4_WARN_OV_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO4_WARN_OV_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_3_BIST_STAT_LDO4_WARN_OV_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO4_WARN_OV_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_3_BIST_STAT_LDO3_SEV_UV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO3_SEV_UV_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_3_BIST_STAT_LDO3_SEV_UV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO3_SEV_UV_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_3_BIST_STAT_LDO3_SEV_OV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO3_SEV_OV_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_3_BIST_STAT_LDO3_SEV_OV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO3_SEV_OV_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_3_BIST_STAT_LDO3_WARN_UV_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO3_WARN_UV_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_3_BIST_STAT_LDO3_WARN_UV_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO3_WARN_UV_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_3_BIST_STAT_LDO3_WARN_OV_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO3_WARN_OV_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_3_BIST_STAT_LDO3_WARN_OV_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_3_BIST_STAT_LDO3_WARN_OV_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */

/* BIST_DIAG_4 */
#define PMIC_RAA271084_BIST_DIAG_4                                             PMIC_RAA27108X_BIST_DIAG_4                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_4_BIST_STAT_LDO0_SEV_UV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_LDO0_SEV_UV_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_4_BIST_STAT_LDO0_SEV_UV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_LDO0_SEV_UV_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_4_BIST_STAT_LDO0_SEV_OV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_LDO0_SEV_OV_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_4_BIST_STAT_LDO0_SEV_OV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_LDO0_SEV_OV_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_4_BIST_STAT_LDO0_WARN_UV_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_LDO0_WARN_UV_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_4_BIST_STAT_LDO0_WARN_UV_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_LDO0_WARN_UV_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_4_BIST_STAT_LDO0_WARN_OV_POS                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_LDO0_WARN_OV_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_4_BIST_STAT_LDO0_WARN_OV_MSK                                                            /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_LDO0_WARN_OV_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_4_BIST_STAT_COREMON_SEV_UV_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_COREMON_SEV_UV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_4_BIST_STAT_COREMON_SEV_UV_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_COREMON_SEV_UV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_4_BIST_STAT_COREMON_SEV_OV_POS                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_COREMON_SEV_OV_POS                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_4_BIST_STAT_COREMON_SEV_OV_MSK                                                          /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_COREMON_SEV_OV_MSK                                                              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_4_BIST_STAT_COREMON_WARN_UV_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_COREMON_WARN_UV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_4_BIST_STAT_COREMON_WARN_UV_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_COREMON_WARN_UV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_4_BIST_STAT_COREMON_WARN_OV_POS                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_COREMON_WARN_OV_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_4_BIST_STAT_COREMON_WARN_OV_MSK                                                         /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_4_BIST_STAT_COREMON_WARN_OV_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */

/* BIST_DIAG_5 */
#define PMIC_RAA271084_BIST_DIAG_5                                             PMIC_RAA27108X_BIST_DIAG_5                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_5_BIST_STAT_TSD_FUSA_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_TSD_FUSA_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_5_BIST_STAT_TSD_FUSA_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_TSD_FUSA_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_5_BIST_STAT_TSD_REG_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_TSD_REG_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_5_BIST_STAT_TSD_REG_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_TSD_REG_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_5_BIST_STAT_SYS_CLK_UNF_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_SYS_CLK_UNF_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_5_BIST_STAT_SYS_CLK_UNF_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_SYS_CLK_UNF_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_5_BIST_STAT_SYS_CLK_OVF_POS                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_SYS_CLK_OVF_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_5_BIST_STAT_SYS_CLK_OVF_MSK                                                             /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_SYS_CLK_OVF_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_5_BIST_STAT_VBG_UV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_VBG_UV_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_5_BIST_STAT_VBG_UV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_VBG_UV_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_5_BIST_STAT_VBG_OV_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_VBG_OV_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_5_BIST_STAT_VBG_OV_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_VBG_OV_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_5_BIST_STAT_DGND_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_DGND_POS                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_5_BIST_STAT_DGND_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_DGND_MSK                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_5_BIST_STAT_AGND_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_AGND_POS                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_5_BIST_STAT_AGND_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_5_BIST_STAT_AGND_MSK                                                                        /* PRQA S 1534 # Advisory R-2.5 */

/* BIST_DIAG_6 */
#define PMIC_RAA271084_BIST_DIAG_6                                             PMIC_RAA27108X_BIST_DIAG_6                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_6_BIST_STAT_AZ_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_AZ_POS                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_6_BIST_STAT_AZ_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_AZ_MSK                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_6_BIST_STAT_FUSA_HKOK_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_FUSA_HKOK_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_6_BIST_STAT_FUSA_HKOK_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_FUSA_HKOK_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_6_BIST_STAT_FUSE_INIT_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_FUSE_INIT_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_6_BIST_STAT_FUSE_INIT_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_FUSE_INIT_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_6_BIST_STAT_SSPB_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_SSPB_POS                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_6_BIST_STAT_SSPB_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_SSPB_MSK                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_6_BIST_STAT_RSTB_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_RSTB_POS                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_6_BIST_STAT_RSTB_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_RSTB_MSK                                                                        /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_6_BIST_STAT_TSD_LDO34_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_TSD_LDO34_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_6_BIST_STAT_TSD_LDO34_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_6_BIST_STAT_TSD_LDO34_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */

/* BIST_DIAG_7 */
#define PMIC_RAA271084_BIST_DIAG_7                                             PMIC_RAA27108X_BIST_DIAG_7                /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_7_LBIST_PASSED_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_7_LBIST_PASSED_POS                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_7_LBIST_PASSED_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_7_LBIST_PASSED_MSK                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_7_LBIST_DONE_POS                              PMIC_RAA27108X_BIST_DIAG_7_LBIST_DONE_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_7_LBIST_DONE_MSK                              PMIC_RAA27108X_BIST_DIAG_7_LBIST_DONE_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_7_CLEAR_LBIST_STATUS_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_7_CLEAR_LBIST_STATUS_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_7_CLEAR_LBIST_STATUS_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_7_CLEAR_LBIST_STATUS_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_7_ABIST_PASSED_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_7_ABIST_PASSED_POS                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_7_ABIST_PASSED_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_7_ABIST_PASSED_MSK                                                                          /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_7_ABIST_DONE_POS                              PMIC_RAA27108X_BIST_DIAG_7_ABIST_DONE_POS /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_7_ABIST_DONE_MSK                              PMIC_RAA27108X_BIST_DIAG_7_ABIST_DONE_MSK /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_7_CLEAR_ABIST_STATUS_POS                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_7_CLEAR_ABIST_STATUS_POS                                                                    /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_BIST_DIAG_7_CLEAR_ABIST_STATUS_MSK                                                                /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_BIST_DIAG_7_CLEAR_ABIST_STATUS_MSK                                                                    /* PRQA S 1534 # Advisory R-2.5 */

/* SLOT_MON_DCDC */
#define PMIC_RAA271084_SLOT_MON_DCDC                                           PMIC_RAA27108X_SLOT_MON_DCDC              /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SLOT_MON_DCDC_MON_DCDC2_SLOT_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SLOT_MON_DCDC_MON_DCDC2_SLOT_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SLOT_MON_DCDC_MON_DCDC2_SLOT_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SLOT_MON_DCDC_MON_DCDC2_SLOT_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SLOT_MON_DCDC_MON_DCDC1_SLOT_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SLOT_MON_DCDC_MON_DCDC1_SLOT_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SLOT_MON_DCDC_MON_DCDC1_SLOT_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SLOT_MON_DCDC_MON_DCDC1_SLOT_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */

/* SLOT_MON_LDO12 */
#define PMIC_RAA271084_SLOT_MON_LDO12                                          PMIC_RAA27108X_SLOT_MON_LDO12             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SLOT_MON_LDO12_MON_LDO2_SLOT_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SLOT_MON_LDO12_MON_LDO2_SLOT_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SLOT_MON_LDO12_MON_LDO2_SLOT_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SLOT_MON_LDO12_MON_LDO2_SLOT_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SLOT_MON_LDO12_MON_LDO1_SLOT_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SLOT_MON_LDO12_MON_LDO1_SLOT_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SLOT_MON_LDO12_MON_LDO1_SLOT_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SLOT_MON_LDO12_MON_LDO1_SLOT_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */

/* SLOT_MON_LDO34 */
#define PMIC_RAA271084_SLOT_MON_LDO34                                          PMIC_RAA27108X_SLOT_MON_LDO34             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SLOT_MON_LDO34_MON_LDO4_SLOT_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SLOT_MON_LDO34_MON_LDO4_SLOT_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SLOT_MON_LDO34_MON_LDO4_SLOT_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SLOT_MON_LDO34_MON_LDO4_SLOT_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SLOT_MON_LDO34_MON_LDO3_SLOT_POS                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SLOT_MON_LDO34_MON_LDO3_SLOT_POS                                                                      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SLOT_MON_LDO34_MON_LDO3_SLOT_MSK                                                                  /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_SLOT_MON_LDO34_MON_LDO3_SLOT_MSK                                                                      /* PRQA S 1534 # Advisory R-2.5 */

/* MON_SLOT1_TIME */
#define PMIC_RAA271084_MON_SLOT1_TIME                                          PMIC_RAA27108X_MON_SLOT1_TIME             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_MON_SLOT1_TIME_MON_SLOT1_TIME_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_MON_SLOT1_TIME_MON_SLOT1_TIME_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_MON_SLOT1_TIME_MON_SLOT1_TIME_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_MON_SLOT1_TIME_MON_SLOT1_TIME_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */

/* MON_SLOT2_TIME */
#define PMIC_RAA271084_MON_SLOT2_TIME                                          PMIC_RAA27108X_MON_SLOT2_TIME             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_MON_SLOT2_TIME_MON_SLOT2_TIME_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_MON_SLOT2_TIME_MON_SLOT2_TIME_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_MON_SLOT2_TIME_MON_SLOT2_TIME_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_MON_SLOT2_TIME_MON_SLOT2_TIME_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */

/* MON_SLOT3_TIME */
#define PMIC_RAA271084_MON_SLOT3_TIME                                          PMIC_RAA27108X_MON_SLOT3_TIME             /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_MON_SLOT3_TIME_MON_SLOT3_TIME_POS                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_MON_SLOT3_TIME_MON_SLOT3_TIME_POS                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_MON_SLOT3_TIME_MON_SLOT3_TIME_MSK                                                                 /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_MON_SLOT3_TIME_MON_SLOT3_TIME_MSK                                                                     /* PRQA S 1534 # Advisory R-2.5 */

/* MON_TEST */
#define PMIC_RAA271084_MON_TEST                                                PMIC_RAA27108X_MON_TEST                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_MON_TEST_PARITY_REGS_FORCE_FAIL_POS                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_MON_TEST_PARITY_REGS_FORCE_FAIL_POS                                                                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_MON_TEST_PARITY_REGS_FORCE_FAIL_MSK                                                               /* PRQA S 1534 # Advisory R-2.5 */ \
    PMIC_RAA27108X_MON_TEST_PARITY_REGS_FORCE_FAIL_MSK                                                                   /* PRQA S 1534 # Advisory R-2.5 */

/* SOFT_RESET */
#define PMIC_RAA271084_SOFT_RESET                                              PMIC_RAA27108X_SOFT_RESET                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SOFT_RESET_SOFT_RESET_POS                               PMIC_RAA27108X_SOFT_RESET_SOFT_RESET_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_SOFT_RESET_SOFT_RESET_MSK                               PMIC_RAA27108X_SOFT_RESET_SOFT_RESET_MSK  /* PRQA S 1534 # Advisory R-2.5 */

/* HARD_RESET */
#define PMIC_RAA271084_HARD_RESET                                              PMIC_RAA27108X_HARD_RESET                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_HARD_RESET_HARD_RESET_POS                               PMIC_RAA27108X_HARD_RESET_HARD_RESET_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_HARD_RESET_HARD_RESET_MSK                               PMIC_RAA27108X_HARD_RESET_HARD_RESET_MSK  /* PRQA S 1534 # Advisory R-2.5 */

/* PMIC_RESET */
#define PMIC_RAA271084_PMIC_RESET                                              PMIC_RAA27108X_PMIC_RESET                 /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PMIC_RESET_PMIC_RESET_POS                               PMIC_RAA27108X_PMIC_RESET_PMIC_RESET_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_PMIC_RESET_PMIC_RESET_MSK                               PMIC_RAA27108X_PMIC_RESET_PMIC_RESET_MSK  /* PRQA S 1534 # Advisory R-2.5 */

/* RSTB_CNT */
#define PMIC_RAA271084_RSTB_CNT                                                PMIC_RAA27108X_RSTB_CNT                   /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_RSTB_CNT_RSTB_CNT_CLR_POS                               PMIC_RAA27108X_RSTB_CNT_RSTB_CNT_CLR_POS  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_RSTB_CNT_RSTB_CNT_CLR_MSK                               PMIC_RAA27108X_RSTB_CNT_RSTB_CNT_CLR_MSK  /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_RSTB_CNT_RSTB_CNT_POS                                   PMIC_RAA27108X_RSTB_CNT_RSTB_CNT_POS      /* PRQA S 1534 # Advisory R-2.5 */
#define PMIC_RAA271084_RSTB_CNT_RSTB_CNT_MSK                                   PMIC_RAA27108X_RSTB_CNT_RSTB_CNT_MSK      /* PRQA S 1534 # Advisory R-2.5 */

#endif                                                                                                                   /* PMIC_RAA271084_REG_MAP_H */
