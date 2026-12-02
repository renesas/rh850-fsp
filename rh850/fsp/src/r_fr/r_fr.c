/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "r_fr.h"                      /* PRQA S 0380 # DP_MSR_D-1.1_UC1 & DP_MSR_D-1.1_UC2 */
#include "bsp_api.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "FLXA" in ASCII, used to determine if the module is open */
#define FR_OPEN                                        (0x464C5841U)
#define FR_CLOSED                                      (0x00000000U)

#define FR_UNIT_1                                      (1U)        /* PRQA S 1534 # Advisory R-2.5 */

/** FLEXRAY Count Limited */
#define FR_COUNT_TIMEOUT_MAX                           0x0000FFFFU /* PRQA S 1534 # Advisory R-2.5 */

/** Protocol communication limit of configuration (Follow revision 2.1 of the FlexRay protocol) */
#define FR_NEMC_MAX                                    12U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_PATTERN_MIN                          2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_WAKEUP_PATTERN_MAX                          63U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_SYMBOL_RX_WINDOW_MIN                 76U         /* PRQA S 1534 # Advisory R-2.5 */
#define FR_WAKEUP_SYMBOL_RX_WINDOW_MAX                 301U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_COLD_START_ATTEMPTS_MIN                     2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_COLD_START_ATTEMPTS_MAX                     31U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_ALLOW_PASSIVE_TO_ACTIVE_MAX                 31U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MAX_WITHOUT_CLOCK_CORRECTION_PASSIVE_MIN    1U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MAX_WITHOUT_CLOCK_CORRECTION_PASSIVE_MAX    15U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_CLUSTER_DRIFT_DAMPING_MAX                   20U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_ACCEPTED_STARTUP_RANGE_MAX                  1875U       /* PRQA S 1534 # Advisory R-2.5 */

#define FR_NUMBER_STATIC_SLOT_MIN                      2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_NUMBER_STATIC_SLOT_MAX                      1023U       /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MICRO_PER_MACRO_MIN                         40U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MINISLOT_LENGTH_MIN                         2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MINISLOT_LENGTH_MAX                         63U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_STATIC_ACTION_POINT_MIN                     1U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_STATIC_ACTION_POINT_MAX                     63U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_DYNAMIC_ACTION_POINT_MIN                    1U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_DYNAMIC_ACTION_POINT_MAX                    63U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_TSS_TRANSMITTER_2_5_MIN              3U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_WAKEUP_TSS_TRANSMITTER_2_5_MAX              5U          /* PRQA S 1534 # Advisory R-2.5 */

#define FR_CAS_RX_LOW_MAX_2_5_MIN                      67U         /* PRQA S 1534 # Advisory R-2.5 */
#define FR_CAS_RX_LOW_MAX_2_5_MAX                      73U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_SYMBOL_TX_LOW_2_5_VALUE              15U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_SYMBOL_TX_IDLE_2_5_VALUE             45U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_SYMBOL_RX_IDLE_2_5_VALUE             14U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_SYMBOL_RX_LOW_2_5_MIN                11U         /* PRQA S 1534 # Advisory R-2.5 */
#define FR_WAKEUP_SYMBOL_RX_LOW_2_5_MAX                14U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_LATEST_TX_2_5_MAX                           3967U       /* PRQA S 1534 # Advisory R-2.5 */

#define FR_LISTEN_TIMEOUT_2_5_MIN                      2088U       /* PRQA S 1534 # Advisory R-2.5 */
#define FR_LISTEN_TIMEOUT_2_5_MAX                      641924U     /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MICRO_PER_CYCLE_2_5_MIN                     1040U       /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MICRO_PER_CYCLE_2_5_MAX                     320000U     /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MACRO_PER_CYCLE_2_5_MIN                     20U         /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MACRO_PER_CYCLE_2_5_MAX                     8000U       /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MACRO_INITIAL_OFFSET_CHANNEL_A_2_5_MIN      2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MACRO_INITIAL_OFFSET_CHANNEL_A_2_5_MAX      66U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MACRO_INITIAL_OFFSET_CHANNEL_B_2_5_MIN      2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MACRO_INITIAL_OFFSET_CHANNEL_B_2_5_MAX      66U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MICRO_INITIAL_OFFSET_CHANNEL_A_2_5_MAX      111U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MICRO_INITIAL_OFFSET_CHANNEL_B_2_5_MAX      111U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_NETWORK_IDLE_TIME_2_5_MIN                   2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_NETWORK_IDLE_TIME_2_5_MAX                   420U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_DECODING_CORRECTION_2_5_MIN                 24U         /* PRQA S 1534 # Advisory R-2.5 */
#define FR_DECODING_CORRECTION_2_5_MAX                 63U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_DELAY_COMPENSATION_CHANNEL_A_2_5_MAX        50U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_DELAY_COMPENSATION_CHANNEL_B_2_5_MAX        50U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MAX_DRIFT_2_5_MIN                           4U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MAX_DRIFT_2_5_MAX                           962U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_STATIC_SLOT_LENGTH_2_5_MIN                  9U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_STATIC_SLOT_LENGTH_2_5_MAX                  658U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_NUMBER_MINISLOT_2_5_MAX                     3977U       /* PRQA S 1534 # Advisory R-2.5 */

#define FR_DYNAMIC_SLOT_IDLE_PHASE_2_5_MAX             2U          /* PRQA S 1534 # Advisory R-2.5 */

#define FR_RATE_CORRECTION_OUT_2_5_MIN                 4U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_RATE_CORRECTION_OUT_2_5_MAX                 962U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_OFFSET_CORRECTION_OUT_2_5_MIN               13U         /* PRQA S 1534 # Advisory R-2.5 */
#define FR_OFFSET_CORRECTION_OUT_2_5_MAX               7683U       /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_TSS_TRANSMITTER_5_MIN                4U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_WAKEUP_TSS_TRANSMITTER_5_MAX                8U          /* PRQA S 1534 # Advisory R-2.5 */

#define FR_CAS_RX_LOW_MAX_5_MIN                        69U         /* PRQA S 1534 # Advisory R-2.5 */
#define FR_CAS_RX_LOW_MAX_5_MAX                        81U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_SYMBOL_TX_LOW_5_VALUE                30U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_SYMBOL_TX_IDLE_5_VALUE               90U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_SYMBOL_RX_IDLE_5_VALUE               29U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_SYMBOL_RX_LOW_5_MIN                  23U         /* PRQA S 1534 # Advisory R-2.5 */
#define FR_WAKEUP_SYMBOL_RX_LOW_5_MAX                  29U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_LATEST_TX_5_MAX                             7967U       /* PRQA S 1534 # Advisory R-2.5 */

#define FR_LISTEN_TIMEOUT_5_MIN                        1284U       /* PRQA S 1534 # Advisory R-2.5 */
#define FR_LISTEN_TIMEOUT_5_MAX                        1283846U    /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MICRO_PER_CYCLE_5_MIN                       640U        /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MICRO_PER_CYCLE_5_MAX                       640000U     /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MACRO_PER_CYCLE_5_MIN                       14U         /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MACRO_PER_CYCLE_5_MAX                       16000U      /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MACRO_INITIAL_OFFSET_CHANNEL_A_5_MIN        2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MACRO_INITIAL_OFFSET_CHANNEL_A_5_MAX        68U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MACRO_INITIAL_OFFSET_CHANNEL_B_5_MIN        2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MACRO_INITIAL_OFFSET_CHANNEL_B_5_MAX        68U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MICRO_INITIAL_OFFSET_CHANNEL_A_5_MAX        185U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MICRO_INITIAL_OFFSET_CHANNEL_B_5_MAX        185U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_NETWORK_IDLE_TIME_5_MIN                     2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_NETWORK_IDLE_TIME_5_MAX                     805U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_DECODING_CORRECTION_5_MIN                   14U         /* PRQA S 1534 # Advisory R-2.5 */
#define FR_DECODING_CORRECTION_5_MAX                   87U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_DELAY_COMPENSATION_CHANNEL_A_5_MAX          100U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_DELAY_COMPENSATION_CHANNEL_B_5_MAX          100U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MAX_DRIFT_5_MIN                             2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MAX_DRIFT_5_MAX                             1923U       /* PRQA S 1534 # Advisory R-2.5 */

#define FR_STATIC_SLOT_LENGTH_5_MIN                    6U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_STATIC_SLOT_LENGTH_5_MAX                    661U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_NUMBER_MINISLOT_5_MAX                       7977U       /* PRQA S 1534 # Advisory R-2.5 */

#define FR_DYNAMIC_SLOT_IDLE_PHASE_5_MAX               2U          /* PRQA S 1534 # Advisory R-2.5 */

#define FR_RATE_CORRECTION_OUT_5_MIN                   2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_RATE_CORRECTION_OUT_5_MAX                   1923U       /* PRQA S 1534 # Advisory R-2.5 */

#define FR_OFFSET_CORRECTION_OUT_5_MIN                 13U         /* PRQA S 1534 # Advisory R-2.5 */
#define FR_OFFSET_CORRECTION_OUT_5_MAX                 15366U      /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_TSS_TRANSMITTER_10_MIN               6U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_WAKEUP_TSS_TRANSMITTER_10_MAX               15U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_CAS_RX_LOW_MAX_10_MIN                       73U         /* PRQA S 1534 # Advisory R-2.5 */
#define FR_CAS_RX_LOW_MAX_10_MAX                       99U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_SYMBOL_TX_LOW_10_VALUE               60U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_SYMBOL_TX_IDLE_10_VALUE              180U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_SYMBOL_RX_IDLE_10_VALUE              59U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_WAKEUP_SYMBOL_RX_LOW_10_MIN                 46U         /* PRQA S 1534 # Advisory R-2.5 */
#define FR_WAKEUP_SYMBOL_RX_LOW_10_MAX                 59U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_LATEST_TX_10_MAX                            7980U       /* PRQA S 1534 # Advisory R-2.5 */

#define FR_LISTEN_TIMEOUT_10_MIN                       1316U       /* PRQA S 1534 # Advisory R-2.5 */
#define FR_LISTEN_TIMEOUT_10_MAX                       1283846U    /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MICRO_PER_CYCLE_10_MIN                      656U        /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MICRO_PER_CYCLE_10_MAX                      640000U     /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MACRO_PER_CYCLE_10_MIN                      10U         /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MACRO_PER_CYCLE_10_MAX                      16000U      /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MACRO_INITIAL_OFFSET_CHANNEL_A_10_MIN       2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MACRO_INITIAL_OFFSET_CHANNEL_A_10_MAX       68U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MACRO_INITIAL_OFFSET_CHANNEL_B_10_MIN       2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MACRO_INITIAL_OFFSET_CHANNEL_B_10_MAX       68U         /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MICRO_INITIAL_OFFSET_CHANNEL_A_10_MAX       239U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MICRO_INITIAL_OFFSET_CHANNEL_B_10_MAX       239U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_NETWORK_IDLE_TIME_10_MIN                    2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_NETWORK_IDLE_TIME_10_MAX                    805U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_DECODING_CORRECTION_10_MIN                  18U         /* PRQA S 1534 # Advisory R-2.5 */
#define FR_DECODING_CORRECTION_10_MAX                  143U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_DELAY_COMPENSATION_CHANNEL_A_10_MAX         200U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_DELAY_COMPENSATION_CHANNEL_B_10_MAX         200U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_MAX_DRIFT_10_MIN                            2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MAX_DRIFT_10_MAX                            1923U       /* PRQA S 1534 # Advisory R-2.5 */

#define FR_STATIC_SLOT_LENGTH_10_MIN                   4U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_STATIC_SLOT_LENGTH_10_MAX                   397U        /* PRQA S 1534 # Advisory R-2.5 */

#define FR_NUMBER_MINISLOT_10_MAX                      7986U       /* PRQA S 1534 # Advisory R-2.5 */

#define FR_DYNAMIC_SLOT_IDLE_PHASE_10_MAX              1U          /* PRQA S 1534 # Advisory R-2.5 */

#define FR_RATE_CORRECTION_OUT_10_MIN                  2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_RATE_CORRECTION_OUT_10_MAX                  1923U       /* PRQA S 1534 # Advisory R-2.5 */

#define FR_OFFSET_CORRECTION_OUT_10_MIN                13U         /* PRQA S 1534 # Advisory R-2.5 */
#define FR_OFFSET_CORRECTION_OUT_10_MAX                15366U      /* PRQA S 1534 # Advisory R-2.5 */

/** FLEXRAY Message Ram and Buffer */
#define FR_MSG_RAM_SIZE_BYTE                           8192U       /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MSG_BUFF_NOT_ASSIGN_AREA                    128U
#define FR_MSG_BUFF_ALL_ASSIGN_AREA                    0U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MSG_BUFF_MAX_AREA                           127U        /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MSG_BUFF_SIZE_DOUBLE_BYTE                   128U        /* PRQA S 1534 # Advisory R-2.5 */
#define FR_MSG_BUFF_NUMBER_MAX                         128U        /* PRQA S 1534 # Advisory R-2.5 */
#define FR_DATA_POINTER_MAX                            2047U

/** Timer absolute configuration limit for configuration */
#define FR_TIMER_ABS_CYCLE_CODE_MAX                    127U        /* PRQA S 1534 # Advisory R-2.5 */
#define FR_TIMER_ABS_MACRO_OFFSET_MAX                  32767U      /* PRQA S 1534 # Advisory R-2.5 */

/** Timer relative configuration limit for configuration */
#define FR_TIMER_REL_MACRO_OFFSET_MIN_SINGLE           1U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_TIMER_REL_MACRO_OFFSET_MIN_CON              2U          /* PRQA S 1534 # Advisory R-2.5 */
#define FR_TIMER_REL_MACRO_OFFSET_MAX                  16383U      /* PRQA S 1534 # Advisory R-2.5 */

/** Frame header configuration limit for configuration */
#define FR_FRAME_ID_MAX                                2047U       /* PRQA S 1534 # Advisory R-2.5 */
#define FR_FRAME_CYCLE_CODE_MAX                        127U        /* PRQA S 1534 # Advisory R-2.5 */
/* PRQA S 1534 ++ # Advisory R-2.5 */
#define FR_FRAME_PAYLOAD_LENGTH_MAX                    127U        ///< In double byte

/* PRQA S 1534 -- */
/** FIFO configuration limit for configuration */
#define FR_FIFO_FRAME_ID_MASK_MAX                      2047U       /* PRQA S 1534 # Advisory R-2.5 */
#define FR_FIFO_CRITICAL_LEVEL_IT_MAX                  128U        /* PRQA S 1534 # Advisory R-2.5 */

/** Calculate the corresponding register number for Message Buffer ID */
#define FR_REGNUMBER_OFFSET(MSGNUM)    (uint8_t) ((uint32_t) (MSGNUM) >> 5U)

/** Calculate the corresponding bit mask for Message buffer ID */
#define FR_BITNUMBER_MASK(MSGNUM)      ((uint32_t) 1U << (((uint32_t) (MSGNUM) &(uint32_t) 31U))) /* PRQA S 3472 # Advisory D-4.9 */

#define FR_FRDA_RESET                            0xFFFFFFFFU

#define FR_FRAES_ERR_MASK                        (R_FLXA0_FRAES_IAE_Msk | R_FLXA0_FRAES_MAE_Msk)  /* PRQA S 1534 # Advisory R-2.5 */
#define FR_FRAES_RESET                           0x00000F00U                                      /* PRQA S 1534 # Advisory R-2.5 */

#define FR_FRSIR_FLAG_RESET                      0xFFFFFFFFU
#define FR_FREIR_FLAG_RESET                      0xFFFFFFFFU

#define FR_SYNC_BIT_SHIFT                        19U
#define FR_STARTUP_BIT_SHIFT                     18U
#define FR_FRAME_ID_SHIFT                        7U
#define FR_HEADER_DATA_SHIFT                     1U
#define FR_HEADER_SHIFT                          11U
#define FR_HEADER_DATA_MASK                      0x80000000U
#define FR_CRC_REG_DATA_SHIFT                    1U

#define FR_HEADER_LENGTH                         20U
#define FR_HCRC_REG_SHIFT                        21U
#define FR_HCRC_REG                              (0x1AUL << FR_HCRC_REG_SHIFT)

#define FR_CRC_POLY_SHIFT                        21U
#define FR_CRC_POLYNOMIAL                        (0x385UL << FR_CRC_POLY_SHIFT)

#define FR_FRIBCM_STXRH_CLEAR                    2U

/** FREIR.EDA, FREIR.EDB, FREIR.LTVA, FREIR.LTVB */
#define FR_FREIR_ED_LTV_MASK                     0x03030000U

/** Read data and header section */
#define FR_FROBCM_READ_MASK                      0x00000003U

#define FR_FRMBS_SLOT_ERROR_MASK                 0x000000FCU
#define FR_FRMBS_VFR_MASK                        0x00000003U

/** Mask value to set POC command */
#define FR_FRSUCC1_CMD_RESET_MASK                0xFFFFFFF0U

/** Key value to unlock */
#define FR_FRLCK_KEY_FIRST                       0x000000CEU
#define FR_FRLCK_KEY_SECOND                      0x00000031U

/** Disable interrupt */
#define FR_DISABLE_STATUS_IRQ                    0xFFFFFFFFU
#define FR_DISABLE_ERROR_IRQ                     0xFFFFFFFFU
#define FR_DISABLE_LINE_IRQ                      0x00000000U

#define FR_CMD_ERROR_MASK                        (R_FLXA0_FREIR_CCL_Msk | R_FLXA0_FREIR_CNA_Msk)

/* Transfer */
#define FR_NUMBER_INPUT_QUEUE_TABLE_MAX          128U /* PRQA S 1534 # Advisory R-2.5 */
#define FR_NUMBER_FIFO_TABLE_MAX                 31U  /* PRQA S 1534 # Advisory R-2.5 */
#define FR_DATA_SECTION_LENGTH_INPUT_TRANSFER    63UL

#define FR_FIRST_16_BIT_MASK                     0x0000FFFFU
#define FR_LAST_16_BIT_MASK                      0xFFFF0000U

#define FR_CONDITION_USER_INPUT_TRANSFER         ((1U << R_FLXA0_FRITS_ITS_Pos) | (0U << R_FLXA0_FRITS_IQH_Pos) | \
                                                  (0U << R_FLXA0_FRITS_UIRP_Pos))

/* ========================================================  FRWRHS4  ======================================================== */
#define R_FLXA0_FRWRHS4_DSL_Pos                  (16UL)       /*!< DSL (Bit 16)                                          */
#define R_FLXA0_FRWRHS4_DSL_Msk                  (0x3F0000UL) /*!< DSL (Bitfield-Mask: 0x3f)                             */
#define R_FLXA0_FRWRHS4_INV_Pos                  (11UL)       /*!< INV (Bit 11)                                          */ /* PRQA S 1534 # Advisory R-2.5 */
#define R_FLXA0_FRWRHS4_INV_Msk                  (0x800UL)    /*!< INV (Bitfield-Mask: 0x01)                             */ /* PRQA S 1534 # Advisory R-2.5 */
#define R_FLXA0_FRWRHS4_STR_Pos                  (10UL)       /*!< STR (Bit 10)                                          */
#define R_FLXA0_FRWRHS4_STR_Msk                  (0x400UL)    /*!< STR (Bitfield-Mask: 0x01)                             */
#define R_FLXA0_FRWRHS4_LDS_Pos                  (9UL)        /*!< LDS (Bit 9)                                           */
#define R_FLXA0_FRWRHS4_LDS_Msk                  (0x200UL)    /*!< LDS (Bitfield-Mask: 0x01)                             */
#define R_FLXA0_FRWRHS4_LHS_Pos                  (8UL)        /*!< LHS (Bit 8)                                           */ /* PRQA S 1534 # Advisory R-2.5 */
#define R_FLXA0_FRWRHS4_LHS_Msk                  (0x100UL)    /*!< LHS (Bitfield-Mask: 0x01)                             */ /* PRQA S 1534 # Advisory R-2.5 */
#define R_FLXA0_FRWRHS4_IMBNR_Pos                (0UL)        /*!< IMBNR (Bit 0)                                         */
#define R_FLXA0_FRWRHS4_IMBNR_Msk                (0x7FUL)     /*!< IMBNR (Bitfield-Mask: 0x7f)                           */

/***********************************************************************************************************************
 * Private function prototypes
 ***********************************************************************************************************************/

#if FR_CFG_PARAM_CHECKING_ENABLE
static fsp_err_t r_fr_para_prtc_mhdc_nemc_check(fr_cc_cfg_t * p_cc_cfg);
static fsp_err_t r_fr_para_succ_check(fr_cc_cfg_t * p_cc_cfg);
static fsp_err_t r_fr_para_gtu_check(fr_gtu_cfg_t * p_gtu_cfg, fr_baudrate_t baudrate);
static fsp_err_t r_fr_para_abs_timer_check(fr_abs_timer_cfg_t * p_timer_cfg);
static fsp_err_t r_fr_para_rel_timer_check(fr_rel_timer_cfg_t * p_timer_cfg);
static fsp_err_t r_fr_para_wakeup_channel_check(fr_node_channel_t node_channel, fr_wakeup_channel_t wakeup_channel);
static fsp_err_t r_fr_buff_config_check(fr_msg_ram_cfg_t * p_msg_ram_cfg,
                                        uint16_t           number_static_slots,
                                        uint8_t            payload_length_static,
                                        fr_node_channel_t  node_channel);
static fsp_err_t r_fr_message_buff_sync_frame_check(fr_msg_ram_cfg_t * p_msg_ram_cfg, fr_node_channel_t node_channel);
static fsp_err_t r_fr_fifo_config_check(fr_fifo_cfg_t * p_fifo_cfg, bool enable_crit_int);
static fsp_err_t r_fr_buffer_direction_check(fr_frame_header_t const * p_frame_header,
                                             fr_buffer_direction_t     buffer_direction);
static fsp_err_t r_fr_input_transfer_config_check(fr_input_transfer_cfg_t const * p_input_transfer_cfg);
static fsp_err_t r_fr_output_transfer_config_check(fr_output_transfer_cfg_t const * p_output_transfer_cfg,
                                                   uint8_t                          number_fifo_buff);

#endif

static void r_fr_operation_enable(fr_instance_ctrl_t * p_ctrl);
static void r_fr_operation_disable(fr_instance_ctrl_t * p_ctrl);

static fsp_err_t r_fr_chi_cmd_write(fr_instance_ctrl_t * p_ctrl, const uint32_t chi_cmd);
static uint32_t  r_fr_poc_status_get(fr_instance_ctrl_t * p_ctrl); /* PRQA S 1710 # Advisory D-4.5 */
static fsp_err_t r_fr_cc_to_config_state_switch(fr_instance_ctrl_t * p_ctrl);
static void      r_fr_sequence_unlock(fr_instance_ctrl_t * p_ctrl);

static void r_fr_communication_controller_init(fr_instance_ctrl_t * p_ctrl, fr_cc_cfg_t * const p_cc_cfg);
static void r_fr_gtu_init(fr_instance_ctrl_t * p_ctrl, fr_gtu_cfg_t * p_gtu_cfg);

static fsp_err_t r_fr_buff_cfg(volatile R_FLXA0_Type * p_fr_reg,
                               fr_msg_ram_cfg_t      * p_msg_ram_cfg,
                               fr_sec_buff_t           sec_buff,
                               uint16_t                number_static_slots);
static void r_fr_first_dyn_buff_msg_cfg_get(uint8_t           * p_first_dyn_buff,
                                            fr_frame_header_t * p_frame_header,
                                            uint16_t            number_static_slots,
                                            uint8_t             number_sta_dyn_buff);
static fsp_err_t r_fr_sec_buff_check(fr_frame_header_t * p_frame_header,
                                     uint8_t             index_1st_dyn_buff,
                                     fr_sec_buff_t       sec_buff,
                                     uint8_t             number_sta_dyn_buff);
static void r_fr_sta_dyn_header_cfg(volatile R_FLXA0_Type * p_fr_reg, fr_frame_header_t * p_frame_header);
static void r_fr_fifo_header_cfg(volatile R_FLXA0_Type * p_fr_reg,
                                 uint16_t                data_pointer,
                                 uint8_t                 payload_length,
                                 uint8_t                 msg_buffer);
static uint16_t r_fr_calculate_header_crc(volatile R_FLXA0_Type * p_fr_reg, fr_frame_header_t * p_frame_header);
static void     r_fr_header_section_transmit(volatile R_FLXA0_Type * p_fr_reg, fr_frame_header_t * p_frame_header);
static void     r_fr_data_section_transmit(fr_instance_ctrl_t * p_ctrl, uint8_t message_buffer);
static void     r_fr_data_struct_pointer_cfg(fr_input_transfer_cfg_t const * p_input_transfer_cfg,
                                             bool                            load_header,
                                             uint8_t                         index);
static void r_fr_input_transfer_load_data(fr_input_transfer_cfg_t const * p_input_transfer_cfg,
                                          fr_infor_t                    * p_info,
                                          uint8_t                         index,
                                          fr_byte_align_t                 byte_align);
static void r_fr_output_buffer_req_send(fr_instance_ctrl_t * p_ctrl, uint8_t message_buffer);
static void r_fr_output_buffer_infor_get(fr_instance_ctrl_t * p_ctrl,
                                         fr_infor_t         * p_info,
                                         uint8_t              data_length_cfg,
                                         fr_byte_align_t      byte_align);
static inline void r_fr_output_transfer_infor_get(fr_infor_t                                * p_info,
                                                  volatile fr_output_transfer_header_data_t * p_transfer_str,
                                                  fr_byte_align_t                             byte_align);

static void r_fr_abs_timer_cfg(fr_instance_ctrl_t * p_ctrl, fr_abs_timer_cfg_t * p_timer_cfg);
static void r_fr_abs_timer_enable(fr_instance_ctrl_t * p_ctrl, fr_abs_timer_cfg_t * p_timer_cfg);
static void r_fr_abs_timer_disable(fr_instance_ctrl_t * p_ctrl, fr_abs_timer_cfg_t * p_timer_cfg);

static fsp_err_t r_fr_wakeup_channel_re_cfg(fr_instance_ctrl_t * p_ctrl, fr_wakeup_channel_t wakeup_channel);

static inline void r_fr_entry_input_queue_table_cfg(volatile fr_input_pointer_table_t        * p_pointer_table,
                                                    volatile fr_input_transfer_header_data_t * p_transfer_str,
                                                    fr_frame_header_t                        * p_frame_header);
static fsp_err_t r_fr_input_queue_table_cfg(fr_instance_ctrl_t * p_ctrl, fr_extended_cfg_t const * p_extend);
static void      r_fr_input_transfer_activate(fr_instance_ctrl_t            * p_ctrl,
                                              fr_input_transfer_cfg_t const * p_input_transfer_cfg);
static fsp_err_t r_fr_output_transfer_cfg(fr_instance_ctrl_t * p_ctrl, fr_extended_cfg_t const * p_extend);
static void      r_fr_output_transfer_activate(fr_instance_ctrl_t * p_ctrl);
static void      r_fr_transfer_deactivate(fr_instance_ctrl_t * p_ctrl);

static void        r_fr_module_interrupt_enable(fr_instance_ctrl_t * p_ctrl, fr_cfg_t const * p_cfg);
static void        r_fr_interrupt_enable(volatile R_FLXA0_Type * p_fr_reg, fr_irq_control_cfg_t * p_irq_control_cfg);
static inline void r_fr_status_interrupt_enable(volatile R_FLXA0_Type * p_fr_reg,
                                                fr_status_irq_cfg_t   * p_status_irq_cfg);
static inline void r_fr_error_interrupt_enable(volatile R_FLXA0_Type * p_fr_reg, fr_error_irq_cfg_t * p_error_irq_cfg);
static inline void r_fr_input_transfer_interrupt_enable(volatile R_FLXA0_Type       * p_fr_reg,
                                                        fr_input_transfer_irq_cfg_t * p_transfer_irq_cfg);
static inline void r_fr_output_transfer_interrupt_enable(volatile R_FLXA0_Type        * p_fr_reg,
                                                         fr_output_transfer_irq_cfg_t * p_transfer_irq_cfg);

static void r_fr_module_interrupt_disable(fr_cfg_t const * p_cfg);
static void r_fr_interrupt_disable(fr_instance_ctrl_t * p_ctrl);

static void        r_fr_call_callback(fr_instance_ctrl_t * p_ctrl, fr_callback_args_t * p_args);
static inline void r_fr_line_status_channel(volatile R_FLXA0_Type * p_fr_reg,
                                            uint32_t              * p_status,
                                            fr_line_sel_t           line_sel,
                                            uint32_t                frsir,
                                            uint32_t                frsies);
static inline void r_fr_line_status_timer(volatile R_FLXA0_Type * p_fr_reg,
                                          uint32_t              * p_status,
                                          fr_line_sel_t           line_sel,
                                          uint32_t                frsir,
                                          uint32_t                frsies);
static inline void r_fr_line_status_buffer(volatile R_FLXA0_Type * p_fr_reg,
                                           uint32_t              * p_status,
                                           fr_line_sel_t           line_sel,
                                           uint32_t                frsir,
                                           uint32_t                frsies);
static inline void r_fr_line_status_fifo(volatile R_FLXA0_Type * p_fr_reg,
                                         uint32_t              * p_status,
                                         fr_line_sel_t           line_sel,
                                         uint32_t                frsir,
                                         uint32_t                frsies);
static inline void r_fr_line_status_timing(volatile R_FLXA0_Type * p_fr_reg,
                                           uint32_t              * p_status,
                                           fr_line_sel_t           line_sel,
                                           uint32_t                frsir,
                                           uint32_t                frsies);
static inline void r_fr_line_status_network(volatile R_FLXA0_Type * p_fr_reg,
                                            uint32_t              * p_status,
                                            fr_line_sel_t           line_sel,
                                            uint32_t                frsir,
                                            uint32_t                frsies);
static inline void r_fr_line_status(fr_instance_ctrl_t * p_ctrl, fr_callback_args_t * p_args, fr_line_sel_t line_sel);
static inline void r_fr_line_error_channel(volatile R_FLXA0_Type * p_fr_reg,
                                           uint32_t              * p_error,
                                           fr_line_sel_t           line_sel,
                                           uint32_t                freir,
                                           uint32_t                freies);
static inline void r_fr_line_error_buffer(volatile R_FLXA0_Type * p_fr_reg,
                                          uint32_t              * p_error,
                                          fr_line_sel_t           line_sel,
                                          uint32_t                freir,
                                          uint32_t                freies);
static inline void r_fr_line_error_fifo(volatile R_FLXA0_Type * p_fr_reg,
                                        uint32_t              * p_error,
                                        fr_line_sel_t           line_sel,
                                        uint32_t                freir,
                                        uint32_t                freies);
static inline void r_fr_line_error_sync(volatile R_FLXA0_Type * p_fr_reg,
                                        uint32_t              * p_error,
                                        fr_line_sel_t           line_sel,
                                        uint32_t                freir,
                                        uint32_t                freies);
static inline void r_fr_line_error_cmd(volatile R_FLXA0_Type * p_fr_reg,
                                       uint32_t              * p_error,
                                       fr_line_sel_t           line_sel,
                                       uint32_t                freir,
                                       uint32_t                freies);
static inline void r_fr_line_error_poc(volatile R_FLXA0_Type * p_fr_reg,
                                       uint32_t              * p_error,
                                       fr_line_sel_t           line_sel,
                                       uint32_t                freir,
                                       uint32_t                freies);
static inline void r_fr_line_error(fr_instance_ctrl_t * p_ctrl, fr_callback_args_t * p_args, fr_line_sel_t line_sel);
static inline void r_fr_line_interrupt(void);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

BSP_INTERRUPT_ATTRIBUTE void fr_line_0_isr(void);              /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC2 */
BSP_INTERRUPT_ATTRIBUTE void fr_line_1_isr(void);              /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC2 */
BSP_INTERRUPT_ATTRIBUTE void fr_timer_0_isr(void);             /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC2 */
BSP_INTERRUPT_ATTRIBUTE void fr_timer_1_isr(void);             /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC2 */
BSP_INTERRUPT_ATTRIBUTE void fr_timer_2_isr(void);             /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC2 */
BSP_INTERRUPT_ATTRIBUTE void fr_fifo_data_available_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC2 */
BSP_INTERRUPT_ATTRIBUTE void fr_fifo_trans_warning_isr(void);  /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC2 */
BSP_INTERRUPT_ATTRIBUTE void fr_out_trans_warning_isr(void);   /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC2 */
BSP_INTERRUPT_ATTRIBUTE void fr_out_trans_done_isr(void);      /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC2 */
BSP_INTERRUPT_ATTRIBUTE void fr_input_queue_full_isr(void);    /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC2 */
BSP_INTERRUPT_ATTRIBUTE void fr_input_queue_empty_isr(void);   /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC2 */

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/** FlexRay Implementation of FlexRay interface */
fr_api_t const g_fr_on_fr =                                  /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                    = R_FR_Open,                    /* PRQA S 3635 # Advisory R-17.12 */
    .close                   = R_FR_Close,                   /* PRQA S 3635 # Advisory R-17.12 */
    .pocsStatusGet           = R_FR_POCStatusGet,            /* PRQA S 3635 # Advisory R-17.12 */
    .wupSend                 = R_FR_WUPSend,                 /* PRQA S 3635 # Advisory R-17.12 */
    .communicationStart      = R_FR_CommunicationStart,      /* PRQA S 3635 # Advisory R-17.12 */
    .communicationActiveWait = R_FR_CommunicationActiveWait, /* PRQA S 3635 # Advisory R-17.12 */
    .write                   = R_FR_Write,                   /* PRQA S 3635 # Advisory R-17.12 */
    .read                    = R_FR_Read,                    /* PRQA S 3635 # Advisory R-17.12 */
    .transmissionCheck       = R_FR_TransmissionCheck,       /* PRQA S 3635 # Advisory R-17.12 */
    .transmissionCancel      = R_FR_TransmissionCancel,      /* PRQA S 3635 # Advisory R-17.12 */
    .timerAbsoluteStart      = R_FR_TimerAbsoluteStart,      /* PRQA S 3635 # Advisory R-17.12 */
    .timerAbsoluteStop       = R_FR_TimerAbsoluteStop,       /* PRQA S 3635 # Advisory R-17.12 */
    .timerRelativeStart      = R_FR_TimerRelativeStart,      /* PRQA S 3635 # Advisory R-17.12 */
    .timerRelativeStop       = R_FR_TimerRelativeStop,       /* PRQA S 3635 # Advisory R-17.12 */
    .timerStopWatchStart     = R_FR_TimerStopWatchStart,     /* PRQA S 3635 # Advisory R-17.12 */
    .timerStopWatchStatusGet = R_FR_TimerStopWatchStatusGet, /* PRQA S 3635 # Advisory R-17.12 */
    .timerStopWatchStop      = R_FR_TimerStopWatchStop,      /* PRQA S 3635 # Advisory R-17.12 */
    .globalTimeGet           = R_FR_GlobalTimeGet,           /* PRQA S 3635 # Advisory R-17.12 */
    .inputQueueTableHalt     = R_FR_InputQueueTableHalt,     /* PRQA S 3635 # Advisory R-17.12 */
    .nmVectorGet             = R_FR_NMVectorGet,             /* PRQA S 3635 # Advisory R-17.12 */
    .messageBufferReConfig   = R_FR_MessageBufferReConfig,   /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet             = R_FR_CallbackSet,             /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup FR
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/***************************************************************************************************************//**
 * Open and cfg the FLEXRAY module.
 *
 * @retval FSP_SUCCESS                      Module opened successfully.
 * @retval FSP_ERR_OVERFLOW                 Configuration over limitation module.
 * @retval FSP_ERR_ALREADY_OPEN             Driver already open.
 * @retval FSP_ERR_ASSERTION                A required pointer was NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT         Configuration invalid.
 * @retval FSP_ERR_ABORTED                  Direction Buffer is disabled.
 * @retval FSP_ERR_RAM_OVERRUN              Message buffer is overrun.
 * @retval FSP_ERR_INVALID_HW_CONDITION     State CC isn't READY.
 * @retval FSP_ERR_CMD_NOT_ACCEPTED         Write command unsuccessful.
 *
 * @note Data section of FIFO Buffer is allocated at the end of the message RAM so static and dynamic buffer
 * must not be allocated in this area.
 *****************************************************************************************************************/

fsp_err_t R_FR_Open (fr_ctrl_t * const p_api_ctrl, fr_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t         err       = FSP_SUCCESS;
    volatile uint32_t state_poc = 0U;

#if FR_CFG_PARAM_CHECKING_ENABLE

    /* Check NULL pointer */
    FSP_ASSERT(p_api_ctrl);

    fr_instance_ctrl_t * p_ctrl = (fr_instance_ctrl_t *) p_api_ctrl;                  /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(p_cfg);

    fr_extended_cfg_t const * p_extend = (fr_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(p_cfg->p_extend);
    FSP_ASSERT(NULL != p_cfg->p_callback);
    FSP_ASSERT(p_extend->p_irq_control_cfg);
    FSP_ASSERT(p_extend->p_cc_cfg);
    FSP_ASSERT(p_extend->p_msg_ram_cfg);
    FSP_ASSERT(p_extend->p_msg_ram_cfg->p_static_dynamic_header);

    /* Check that the module is not open */
    FSP_ERROR_RETURN(p_ctrl->open != FR_OPEN, FSP_ERR_ALREADY_OPEN);
    FSP_ERROR_RETURN(p_cfg->unit < BSP_FEATURE_FLXA_MAX_UNIT, FSP_ERR_ABORTED);

    /* Check parameter in prtc and mhdc register */
    err = r_fr_para_prtc_mhdc_nemc_check(p_extend->p_cc_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Check parameter in succ register */
    err = r_fr_para_succ_check(p_extend->p_cc_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Check parameter in gtu register */
    err = r_fr_para_gtu_check(&p_extend->p_cc_cfg->gtu_cfg, p_extend->p_cc_cfg->prtc1_cfg.baudrate);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Check parameter for wakeup channel */
    err = r_fr_para_wakeup_channel_check(p_extend->p_cc_cfg->succ1_cfg.node_channel,
                                         p_extend->p_cc_cfg->succ1_cfg.wakeup_channel);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Check parameter for message buffer */
    err = r_fr_buff_config_check(p_extend->p_msg_ram_cfg,
                                 p_extend->p_cc_cfg->gtu_cfg.gtuc07_cfg.number_static_slots,
                                 p_extend->p_cc_cfg->mhdc_cfg.payload_length_static,
                                 p_extend->p_cc_cfg->succ1_cfg.node_channel);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    FSP_ERROR_RETURN(
        (p_extend->p_msg_ram_cfg->number_static_dynamic_buff + p_extend->p_msg_ram_cfg->number_fifo_buff) <= FR_MSG_BUFF_NUMBER_MAX,
        FSP_ERR_OVERFLOW);

    if (FR_NODE_COLDSTART == p_cfg->node_type)
    {
        err = r_fr_message_buff_sync_frame_check(p_extend->p_msg_ram_cfg, p_extend->p_cc_cfg->succ1_cfg.node_channel);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    err = r_fr_fifo_config_check(&p_extend->p_msg_ram_cfg->fifo_cfg,
                                 p_extend->p_irq_control_cfg->status_irq_cfg.receive_fifo_critical_level.enable);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Check parameter for transfer */
    err = r_fr_input_transfer_config_check(&p_extend->input_transfer_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    err = r_fr_output_transfer_config_check(&p_extend->output_transfer_cfg, p_extend->p_msg_ram_cfg->number_fifo_buff);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#else
    fr_instance_ctrl_t      * p_ctrl   = (fr_instance_ctrl_t *) p_api_ctrl;           /* PRQA S 0316 # Advisory R-11.5 */
    fr_extended_cfg_t const * p_extend = (fr_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Initialize the control block */
    p_ctrl->p_cfg = p_cfg;

    if (0U == p_ctrl->p_cfg->unit)
    {
        volatile R_FLXA0_Type * p_fr_reg = R_FLXA0; /* PRQA S 0306 # Advisory R-11.4 */
        p_ctrl->p_fr_reg = p_fr_reg;
    }

#if  (2U == BSP_FEATURE_FLXA_MAX_UNIT)
    else
    {
        volatile R_FLXA0_Type * p_fr_reg = R_FLXA1; /* PRQA S 0306 # Advisory R-11.4 */
        p_ctrl->p_fr_reg = p_fr_reg;
    }
#endif

    /* Set callback and context pointers, if configure */
    p_ctrl->p_callback        = p_cfg->p_callback;
    p_ctrl->p_context         = p_cfg->p_context;
    p_ctrl->p_callback_memory = NULL;

    /* Cache pointer to static/dynamic frame header */
    p_ctrl->p_static_dynamic_header = p_extend->p_msg_ram_cfg->p_static_dynamic_header;

    /* Cache pointer to input pointer table */
    p_ctrl->p_input_pointer_table = p_extend->input_transfer_cfg.p_pointer_table;

    /* Cache pointer to input transfer header data buffer */
    p_ctrl->p_input_transfer_str = p_extend->input_transfer_cfg.p_transfer_str;

    /* Cache pointer to input transfer data section buffer */
    p_ctrl->p_input_data_section = p_extend->input_transfer_cfg.p_data_section;

    /* Enable FLEXRAY Module */
    r_fr_operation_enable(p_ctrl);

    /* Change CC to CONFIG State */
    err = r_fr_cc_to_config_state_switch(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Byte align cfg */
    p_ctrl->p_fr_reg->FROC_b.BEC = (uint32_t) p_extend->byte_align & 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable module interrupts */
    r_fr_module_interrupt_enable(p_ctrl, p_cfg);

    /* Configuration Error and Status Interrupt */
    r_fr_interrupt_enable(p_ctrl->p_fr_reg, p_extend->p_irq_control_cfg);

    /* Configuration CC */
    r_fr_communication_controller_init(p_ctrl, p_extend->p_cc_cfg);

    /* Configuration Message Buffer */
    err = r_fr_buff_cfg(p_ctrl->p_fr_reg,
                        p_extend->p_msg_ram_cfg,
                        p_extend->p_msg_ram_cfg->sec_buff,
                        p_extend->p_cc_cfg->gtu_cfg.gtuc07_cfg.number_static_slots);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Execute the unlock driver */
    r_fr_sequence_unlock(p_ctrl);

    /* Command READY: CONFIG to READY state */
    err = r_fr_chi_cmd_write(p_ctrl, (uint32_t) FR_CHI_CMD_READY);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Command FR_CHI_CMD_RESET_STATUS_INDICATORS to reset FRCCSV.CSNI, FRCCSV.CSAI, and FRCCSV.WSV */
    err = r_fr_chi_cmd_write(p_ctrl, (uint32_t) FR_CHI_CMD_RESET_STATUS_INDICATORS);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    state_poc = r_fr_poc_status_get(p_ctrl);
    FSP_ERROR_RETURN(FR_POC_READY_STATE == state_poc, FSP_ERR_INVALID_HW_CONDITION);

    if (true == p_extend->input_transfer_cfg.enable)
    {
        err = r_fr_input_queue_table_cfg(p_ctrl, p_extend);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

        r_fr_input_transfer_interrupt_enable(p_ctrl->p_fr_reg, &p_extend->p_irq_control_cfg->input_transfer_irg_cfg);
        r_fr_input_transfer_activate(p_ctrl, &p_extend->input_transfer_cfg);
    }

    if (true == p_extend->output_transfer_cfg.enable)
    {
        err = r_fr_output_transfer_cfg(p_ctrl, p_extend);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

        r_fr_output_transfer_interrupt_enable(p_ctrl->p_fr_reg, &p_extend->p_irq_control_cfg->output_transfer_irg_cfg);
        r_fr_output_transfer_activate(p_ctrl);
    }

    /* Clear All flag status and error */
    p_ctrl->p_fr_reg->FRSIR = FR_FRSIR_FLAG_RESET; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_fr_reg->FREIR = FR_FREIR_FLAG_RESET; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set driver to open */
    p_ctrl->open = FR_OPEN;

    return err;
}

/***************************************************************************************************************//**
 * Get the POC status for the FLEXRAY module.
 *
 * @retval FSP_SUCCESS                          POC status read successfully.
 * @retval FSP_ERR_NOT_OPEN                     Unit block not open.
 * @retval FSP_ERR_ASSERTION                    Null pointer presented.
 **********************************************************************************************************************/
fsp_err_t R_FR_POCStatusGet (fr_ctrl_t * const p_api_ctrl, fr_poc_status_t * p_poc_status) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fr_instance_ctrl_t const * p_ctrl   = (fr_instance_ctrl_t const *) p_api_ctrl;         /* PRQA S 0316 # Advisory R-11.5 */
    volatile uint32_t          data_reg = 0U;
    volatile uint32_t          status   = 0U;

#if FR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_poc_status);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    data_reg = p_ctrl->p_fr_reg->FRCCSV; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Confirmation of POC Status Indicator */
    p_poc_status->state = ((data_reg & R_FLXA0_FRCCSV_POCS_Msk) >> R_FLXA0_FRCCSV_POCS_Pos);

    /* Confirmation of Wakeup Status Indicator */
    status = ((data_reg & R_FLXA0_FRCCSV_WSV_Msk) >> R_FLXA0_FRCCSV_WSV_Pos);
    p_poc_status->wakeup_status = (fr_wakeup_status_t) (status); /* PRQA S 4342 # Advisory R-10.5 */

    /* Confirmation of Freeze Status Indicator */
    status               = ((data_reg & R_FLXA0_FRCCSV_FSI_Msk) >> R_FLXA0_FRCCSV_FSI_Pos);
    p_poc_status->freeze = (0U != status);

    /* Confirmation of Halt Request */
    status = ((data_reg & R_FLXA0_FRCCSV_HRQ_Msk) >> R_FLXA0_FRCCSV_HRQ_Pos);
    p_poc_status->chi_halt_request = (0U != status);

    /* Confirmation of Coldstart Noise Indicator */
    status = ((data_reg & R_FLXA0_FRCCSV_CSNI_Msk) >> R_FLXA0_FRCCSV_CSNI_Pos);
    p_poc_status->coldstart_noise = (0U != status);

    /* Confirmation of Slot Mode */
    status = ((data_reg & R_FLXA0_FRCCSV_SLM_Msk) >> R_FLXA0_FRCCSV_SLM_Pos);
    p_poc_status->slot_mode = (fr_slotmode_t) (status);   /* PRQA S 4342 # Advisory R-10.5 */

    /* Confirmation of Error Mode */
    data_reg = p_ctrl->p_fr_reg->FRCCEV;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    status = ((data_reg & R_FLXA0_FRCCEV_ERRM_Msk) >> R_FLXA0_FRCCEV_ERRM_Pos);
    p_poc_status->error_mode = (fr_errormode_t) (status); /* PRQA S 4342 # Advisory R-10.5 */

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Send WUP for the FLEXRAY module.
 *
 * @retval FSP_SUCCESS                          Wakeup pattern sent successfully.
 * @retval FSP_ERR_NOT_OPEN                     Unit block not open.
 * @retval FSP_ERR_ASSERTION                    Null pointer presented.
 * @retval FSP_ERR_INVALID_HW_CONDITION         State CC is Normal Active-Normal Passive.
 * @retval FSP_ERR_CMD_NOT_ACCEPTED             Write command unsuccessful.
 * @retval FSP_ERR_ABORTED                      Channel wakeup isn't suitable for node.
 *
 * @note If the wakeup channel does not match the initial configuration, the Communication Controller (CC) transitions
 *       the Protocol Operation Control(POC) state from READY to CONFIG in order to re-config the wakeup channel.
 **********************************************************************************************************************/
fsp_err_t R_FR_WUPSend (fr_ctrl_t * const p_api_ctrl, fr_wakeup_channel_t wakeup_channel) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t                 err    = FSP_SUCCESS;
    fr_instance_ctrl_t      * p_ctrl = (fr_instance_ctrl_t *) p_api_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */
    fr_extended_cfg_t const * p_extend;
    volatile uint32_t         state_poc = 0U;

#if FR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);

    p_extend = (fr_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_extend);

    /* Check parameter for wakeup channel */
    err = r_fr_para_wakeup_channel_check(p_extend->p_cc_cfg->succ1_cfg.node_channel, wakeup_channel);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#else
    p_extend = (fr_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Check channel request send WUP match the initial configuration */
    if (wakeup_channel == p_extend->p_cc_cfg->succ1_cfg.wakeup_channel)
    {
        /* Check Status of POC */
        state_poc = r_fr_poc_status_get(p_ctrl);
        FSP_ERROR_RETURN(FR_POC_READY_STATE == state_poc, FSP_ERR_INVALID_HW_CONDITION);
    }
    else
    {
        /* Reconfiguration Channel send WUP */
        err = r_fr_wakeup_channel_re_cfg(p_ctrl, wakeup_channel);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

        p_extend->p_cc_cfg->succ1_cfg.wakeup_channel = wakeup_channel;
    }

    /* Wakeup Node and system */
    err = r_fr_chi_cmd_write(p_ctrl, (uint32_t) FR_CHI_CMD_WAKEUP);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    return err;
}

/***************************************************************************************************************//**
 * Start of communication with the FLEXRAY module.
 *
 * @retval FSP_SUCCESS                          Communication started successfully.
 * @retval FSP_ERR_INVALID_HW_CONDITION         Start of communication unsuccessfully.
 * @retval FSP_ERR_NOT_OPEN                     Control block not open.
 * @retval FSP_ERR_ASSERTION                    Null pointer presented.
 * @retval FSP_ERR_CMD_NOT_ACCEPTED             Write command unsuccessful.
 *****************************************************************************************************************/
fsp_err_t R_FR_CommunicationStart (fr_ctrl_t * const p_api_ctrl)        /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t            err       = FSP_SUCCESS;
    fr_instance_ctrl_t * p_ctrl    = (fr_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    volatile uint32_t    state_poc = 0U;

#if FR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    state_poc = r_fr_poc_status_get(p_ctrl);
    if (FR_POC_READY_STATE != state_poc) /* PRQA S 3415 # DP_MSR_R-13.5_UC1 */
    {
        return FSP_ERR_INVALID_HW_CONDITION;
    }

    if (FR_NODE_COLDSTART == p_ctrl->p_cfg->node_type)
    {
        /* Allow coldstart (clear CSI) */
        err = r_fr_chi_cmd_write(p_ctrl, (uint32_t) FR_CHI_CMD_ALLOW_COLDSTART);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    /* Start communication */
    err = r_fr_chi_cmd_write(p_ctrl, (uint32_t) FR_CHI_CMD_RUN);

    return err;
}

/***************************************************************************************************************//**
 * Wait active of communication with the FLEXRAY module.
 *
 * @retval FSP_SUCCESS                      Activate Communication successfully.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Activate Communication unsuccessfully.
 * @retval FSP_ERR_NOT_OPEN                 Control block not open.
 * @retval FSP_ERR_ASSERTION                Null pointer presented.
 * @retval FSP_ERR_CMD_NOT_ACCEPTED         Write command unsuccessful.
 *****************************************************************************************************************/
fsp_err_t R_FR_CommunicationActiveWait (fr_ctrl_t * const p_api_ctrl)   /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t            err       = FSP_SUCCESS;
    fr_instance_ctrl_t * p_ctrl    = (fr_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    volatile uint32_t    state_poc = 0U;

#if FR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);

    fr_extended_cfg_t const * p_extend = (fr_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;       /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_extend);
#else
    fr_extended_cfg_t const * p_extend = (fr_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;       /* PRQA S 0316 # Advisory R-11.5 */
#endif

    state_poc = r_fr_poc_status_get(p_ctrl);
    if (!((FR_POC_NORMAL_ACTIVE_STATE == state_poc) || (FR_POC_NORMAL_PASSIVE_STATE == state_poc))) /* PRQA S 3415 # DP_MSR_R-13.5_UC1 */
    {
        return FSP_ERR_INVALID_HW_CONDITION;
    }

    /* Clear Flag Sync Frame Below */
    p_ctrl->p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_SFBM_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (FR_TRANSMISSION_SLOT_MODE_ALL == p_extend->p_cc_cfg->succ1_cfg.transmission_slot_mode)
    {
        err = r_fr_chi_cmd_write(p_ctrl, (uint32_t) FR_CHI_CMD_ALL_SLOTS);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Close the FLEXRAY module.
 *
 * @retval FSP_SUCCESS                  Channel closed successfully.
 * @retval FSP_ERR_NOT_OPEN             Control block not open.
 * @retval FSP_ERR_ASSERTION            Null pointer presented.
 * @retval FSP_ERR_CMD_NOT_ACCEPTED     Write command unsuccessful.
 *****************************************************************************************************************/
fsp_err_t R_FR_Close (fr_ctrl_t * const p_api_ctrl)                  /* PRQA S 1505 # Advisory R-8.7 */
{
    fr_instance_ctrl_t * p_ctrl = (fr_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t            err    = FSP_SUCCESS;

#if FR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Disable module interrupts */
    r_fr_module_interrupt_disable((fr_cfg_t const *) p_ctrl->p_cfg);

    /* Disable Error and Status Interrupt */
    r_fr_interrupt_disable(p_ctrl);

    /* Disable Timer */
    p_ctrl->p_fr_reg->FROC_b.T0IE  = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_fr_reg->FROC_b.T1IE  = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_fr_reg->FROC_b.T2IE  = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_fr_reg->FRT0C_b.T0RC = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_fr_reg->FRT1C_b.T1RC = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_fr_reg->FRT2C_b.T2RC = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Deactivation handler transfer */
    r_fr_transfer_deactivate(p_ctrl);

    /* Abort Communication */
    err = r_fr_chi_cmd_write(p_ctrl, (uint32_t) FR_CHI_CMD_FREEZE);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* HALT State -> DEFAULT CONFIG State */
    err = r_fr_chi_cmd_write(p_ctrl, (uint32_t) FR_CHI_CMD_CONFIG);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Clear Status for message ram */
    err = r_fr_chi_cmd_write(p_ctrl, (uint32_t) FR_CHI_CMD_CLEAR_RAMS);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Disable FLEXRAY Module */
    r_fr_operation_disable(p_ctrl);

    /* Set driver to closed */
    p_ctrl->open = FR_CLOSED;

    return err;
}

/***************************************************************************************************************//**
 * Write data to the FlexRay transmit buffer
 *
 * @retval FSP_SUCCESS                          Data written successfully, ready for transmission
 * @retval FSP_ERR_TRANSMIT_VIOLATION_CHANNELS  Transmission violation detected on channel(s)
 * @retval FSP_ERR_ABORTED                      Buffer not configured as tx buffer/queue table/not configured/lock
 * @retval FSP_ERR_NOT_OPEN                     FlexRay instance not opened/initialized
 * @retval FSP_ERR_ASSERTION                    NULL pointer parameter
 * @retval FSP_ERR_OVERFLOW                     Buffer Requested over limited configuration.
 *****************************************************************************************************************/
fsp_err_t R_FR_Write (fr_ctrl_t * const p_api_ctrl, fr_frame_index_t frame_index, fr_infor_t * p_info) /* PRQA S 1505 # Advisory R-8.7 */
{
    fr_instance_ctrl_t      * p_ctrl   = (fr_instance_ctrl_t *) p_api_ctrl;                            /* PRQA S 0316 # Advisory R-11.5 */
    volatile uint32_t         data_reg = 0U;
    fr_extended_cfg_t const * p_extend;
    fr_frame_header_t       * p_frame = NULL;
    uint8_t index          = 0U;
    uint8_t data_length_32 = 0U;

#if FR_CFG_PARAM_CHECKING_ENABLE
    fsp_err_t err = FSP_SUCCESS;

    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_info);

    p_extend = (fr_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_extend);

    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);

    /* FIFO buffer is only received buffer */
    FSP_ERROR_RETURN(frame_index != FR_FRAME_INDEX_FIFO, FSP_ERR_ABORTED);

    /* Check configuration for frame index */
    if (FR_FRAME_INDEX_TX_QUEUE_TABLE != frame_index)
    {
        FSP_ERROR_RETURN((uint32_t) frame_index < p_extend->p_msg_ram_cfg->number_static_dynamic_buff, FSP_ERR_ABORTED);
        p_frame = &p_ctrl->p_static_dynamic_header[frame_index];

        err = r_fr_buffer_direction_check(p_frame, FR_BUFFER_DIRECTION_TRANSMIT);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }
    else
    {
        /* Shall not use input transfer when input transfer is not configured */
        FSP_ERROR_RETURN(true == p_extend->input_transfer_cfg.enable, FSP_ERR_ABORTED);
    }

    /* Shall not use user input transfer when user input transfer is not configured */
    FSP_ERROR_RETURN(!((false == p_extend->input_transfer_cfg.enable) &&
                       (false == p_extend->input_transfer_cfg.enable_user_transfer) && (true == p_info->user_transfer)),
                     FSP_ERR_ABORTED);
    FSP_ERROR_RETURN(!((true == p_extend->input_transfer_cfg.enable) &&
                       (false == p_extend->input_transfer_cfg.enable_user_transfer) && (true == p_info->user_transfer)),
                     FSP_ERR_ABORTED);
#else
    p_extend = (fr_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    if (FR_FRAME_INDEX_TX_QUEUE_TABLE != frame_index)
    {
        p_frame = &p_ctrl->p_static_dynamic_header[frame_index];
    }
#endif

    /* When all buffers are locked, Don't re-load header section */
    FSP_ERROR_RETURN(!((FR_SEC_BUFF_ALL_LOCK == p_extend->p_msg_ram_cfg->sec_buff) && (true == p_info->load_header)),
                     FSP_ERR_ABORTED);
    FSP_ERROR_RETURN(!((FR_SEC_BUFF_ALL_LOCK_LIMIT_TX == p_extend->p_msg_ram_cfg->sec_buff) &&
                       (true == p_info->load_header)),
                     FSP_ERR_ABORTED);

    /* Use input transfer to write header and data */
    if (FR_FRAME_INDEX_TX_QUEUE_TABLE == frame_index)
    {
        data_reg = p_ctrl->p_fr_reg->FRITS; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Check condition to use input transfer */
        FSP_ERROR_RETURN(R_FLXA0_FRITS_ITS_Msk == (data_reg & R_FLXA0_FRITS_ITS_Msk), FSP_ERR_ABORTED);
        FSP_ERROR_RETURN(R_FLXA0_FRITS_IQFP_Msk != (data_reg & R_FLXA0_FRITS_IQFP_Msk), FSP_ERR_OVERFLOW);

        index = (uint8_t) ((data_reg & R_FLXA0_FRITS_IPIDX_Msk) >> R_FLXA0_FRITS_IPIDX_Pos);

        uint32_t input_msg_buffer = p_ctrl->p_input_pointer_table[index].FRWRHS4_b.msg_buffer; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        uint32_t fdb_value        = p_ctrl->p_fr_reg->FRMRC_b.FDB;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* When static buffers are locked, and FIFO is locked, Don't re-load header section */
        FSP_ERROR_RETURN(!((FR_SEC_BUFF_STATIC_FIFO_LOCK_LIMIT_TX == p_extend->p_msg_ram_cfg->sec_buff) &&
                           (true == p_info->load_header) &&
                           (input_msg_buffer <
                            fdb_value)),
                         FSP_ERR_ABORTED);

        /* Load Header */
        r_fr_data_struct_pointer_cfg(&p_extend->input_transfer_cfg, p_info->load_header, index);

        /* Load Data */
        r_fr_input_transfer_load_data(&p_extend->input_transfer_cfg, p_info, index, p_extend->byte_align);

        p_ctrl->p_fr_reg->FRIQC = p_ctrl->p_input_pointer_table[index].FRWRHS4_b.msg_buffer;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        p_info->frame_id = p_ctrl->p_input_transfer_str[index].FRWRHS1_b.frame_id;                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_info->channel  =
            (fr_channel_filter_t) (p_ctrl->p_input_transfer_str[index].FRWRHS1_b.channel_filter); /* PRQA S 4342,0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_info->cycle_code = p_ctrl->p_input_transfer_str[index].FRWRHS1_b.cycle_code;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_info->header_crc = p_ctrl->p_input_transfer_str[index].FRWRHS2_b.header_crc;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* When static buffers are locked, and FIFO is locked, Don't re-load header section */
        FSP_ERROR_RETURN(!((FR_SEC_BUFF_STATIC_FIFO_LOCK_LIMIT_TX == p_extend->p_msg_ram_cfg->sec_buff) && /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                           (true == p_info->load_header) && (p_frame->msg_buffer < p_ctrl->p_fr_reg->FRMRC_b.FDB)),
                         FSP_ERR_ABORTED);

        if (false == p_info->user_transfer)
        {
            /* Check Error Detected */
            FSP_ERROR_RETURN(0U == (p_ctrl->p_fr_reg->FREIR & FR_FREIR_ED_LTV_MASK), /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                             FSP_ERR_TRANSMIT_VIOLATION_CHANNELS);

            /* Update Input buffer */
            data_length_32 = (uint8_t) (((uint32_t) p_frame->payload_length + 1U) >> 1U);

            /* 1. Add Padding pattern in case of an odd payload length (PLC = 1, 3, 5, so on). */
            if (1U == (p_frame->payload_length & 1U))
            {
                p_info->data[data_length_32 - 1U] =
                    (FR_BYTE_ALIGN_LITTLE_ENDIAN == p_extend->byte_align) ?
                    (p_info->data[data_length_32 - 1U] & FR_FIRST_16_BIT_MASK) :
                    (p_info->data[data_length_32 - 1U] & FR_LAST_16_BIT_MASK);
            }

            for (uint8_t reg_idx = 0; reg_idx < data_length_32; reg_idx++)
            {
                p_ctrl->p_fr_reg->FRWRDS[reg_idx].FRWRDS = p_info->data[reg_idx]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            /* Load Header */
            if (true == p_info->load_header)
            {
                r_fr_header_section_transmit(p_ctrl->p_fr_reg, p_frame);
            }

            /* Load Data */
            r_fr_data_section_transmit(p_ctrl, p_frame->msg_buffer);
        }
        else
        {
            /* Check condition to use user input transfer */
            FSP_ERROR_RETURN(FR_CONDITION_USER_INPUT_TRANSFER == /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                             (p_ctrl->p_fr_reg->FRITS & FR_CONDITION_USER_INPUT_TRANSFER),
                             FSP_ERR_ABORTED);

            index = p_extend->input_transfer_cfg.number_entry_queue_table - 1U;
            p_ctrl->p_input_pointer_table[index].FRWRHS4 = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Configure data structure pointer when only data partition or header + data partition */
            r_fr_data_struct_pointer_cfg(&p_extend->input_transfer_cfg, p_info->load_header, index);

            data_length_32 = (p_frame->payload_length >> 1U) + (p_frame->payload_length & 1U);

            /* 1. Add Padding pattern in case of an odd payload length (PLC = 1, 3, 5, so on). */
            if (1U == (p_frame->payload_length & 1U))
            {
                p_info->data[data_length_32 - 1U] =
                    (FR_BYTE_ALIGN_LITTLE_ENDIAN == p_extend->byte_align) ?
                    (p_info->data[data_length_32 - 1U] & FR_FIRST_16_BIT_MASK) :
                    (p_info->data[data_length_32 - 1U] & FR_LAST_16_BIT_MASK);
            }

            for (uint8_t data_idx = 0; data_idx < data_length_32; data_idx++)
            {
                p_ctrl->p_input_data_section[index].data[data_idx] = p_info->data[data_idx];
            }

            /* Configure header partition when use user input transfer */
            r_fr_entry_input_queue_table_cfg(&p_ctrl->p_input_pointer_table[index],
                                             &p_ctrl->p_input_transfer_str[index],
                                             p_frame);

            p_ctrl->p_fr_reg->FRUIR = index; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* Get information for write data */
        p_info->frame_id       = p_frame->frame_id;
        p_info->payload_length = p_frame->payload_length;
        p_info->channel        = p_frame->channel_filter;
        p_info->cycle_code     = p_frame->cycle_code;
        p_info->header_crc     = p_frame->header_crc;
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Check the status of transmission of the FLEXRAY channel.
 *
 * @retval FSP_SUCCESS                  Buffer transmitted.
 * @retval FSP_ERR_NOT_TRANSMITTED      Buffer not transmitted.
 * @retval FSP_ERR_ABORTED              Buffer not configured as transmit buffer or not configured.
 * @retval FSP_ERR_INVALID_ARGUMENT     Argument invalid.
 * @retval FSP_ERR_NOT_OPEN             Control block not open.
 * @retval FSP_ERR_ASSERTION            Null pointer presented.
 *****************************************************************************************************************/
fsp_err_t R_FR_TransmissionCheck (fr_ctrl_t * const p_api_ctrl, fr_frame_index_t frame_index) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fr_instance_ctrl_t const * p_ctrl;
    fr_frame_header_t const  * p_frame;
    uint32_t tx_rq_data       = 0U;
    uint8_t  tx_rq_reg_number = 0U;
    uint32_t tx_rq_bit_mask   = 0U;

#if FR_CFG_PARAM_CHECKING_ENABLE
    fr_extended_cfg_t const * p_extend;
    fsp_err_t                 err = FSP_SUCCESS;
    p_ctrl = (fr_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);

    FSP_ERROR_RETURN((FR_FRAME_INDEX_FIFO != frame_index) && (FR_FRAME_INDEX_TX_QUEUE_TABLE != frame_index),
                     FSP_ERR_INVALID_ARGUMENT);

    p_extend = (fr_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_extend);

    FSP_ERROR_RETURN((uint32_t) frame_index < p_extend->p_msg_ram_cfg->number_static_dynamic_buff, FSP_ERR_ABORTED);
    p_frame = &p_ctrl->p_static_dynamic_header[frame_index];

    err = r_fr_buffer_direction_check(p_frame, FR_BUFFER_DIRECTION_TRANSMIT);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#else
    p_ctrl  = (fr_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    p_frame = &p_ctrl->p_static_dynamic_header[frame_index];
#endif

    /* Calculate the Message buffer register number and bit number */
    tx_rq_reg_number = FR_REGNUMBER_OFFSET(p_frame->msg_buffer);
    tx_rq_bit_mask   = FR_BITNUMBER_MASK(p_frame->msg_buffer);      /* PRQA S 3469 # Advisory D-4.9 */

    tx_rq_data = p_ctrl->p_fr_reg->FRTXRQ[tx_rq_reg_number].FRTXRQ; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (0x0U == (tx_rq_data & tx_rq_bit_mask))
    {
        FSP_ERROR_RETURN(FR_TRANSMISSION_MODE_CONTINUOUS != p_frame->transmission_mode, FSP_ERR_NOT_TRANSMITTED);
    }
    else                               /* Transmission request present */
    {
        FSP_ERROR_RETURN(FR_TRANSMISSION_MODE_SINGLE_SHOT != p_frame->transmission_mode, FSP_ERR_NOT_TRANSMITTED);
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Cancel transmission request of the FLEXRAY channel.
 *
 * @retval FSP_SUCCESS                  Buffer transmission cancel.
 * @retval FSP_ERR_NOT_TRANSMITTED      Buffer not transmitted.
 * @retval FSP_ERR_ABORTED              Buffer not configured as transmit buffer or not configured.
 * @retval FSP_ERR_INVALID_ARGUMENT     Argument invalid.
 * @retval FSP_ERR_NOT_OPEN             Control block not open.
 * @retval FSP_ERR_ASSERTION            Null pointer presented.
 *****************************************************************************************************************/
fsp_err_t R_FR_TransmissionCancel (fr_ctrl_t * const p_api_ctrl, fr_frame_index_t frame_index) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fr_instance_ctrl_t const * p_ctrl;
    fr_frame_header_t const  * p_frame;
    uint32_t tx_rq_data       = 0U;
    uint8_t  tx_rq_reg_number = 0U;
    uint32_t tx_rq_bit_mask   = 0U;

#if FR_CFG_PARAM_CHECKING_ENABLE
    fr_extended_cfg_t const * p_extend;
    fsp_err_t                 err = FSP_SUCCESS;
    p_ctrl = (fr_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);

    FSP_ERROR_RETURN((FR_FRAME_INDEX_FIFO != frame_index) && (FR_FRAME_INDEX_TX_QUEUE_TABLE != frame_index),
                     FSP_ERR_INVALID_ARGUMENT);

    p_extend = (fr_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_extend);

    FSP_ERROR_RETURN((uint32_t) frame_index < p_extend->p_msg_ram_cfg->number_static_dynamic_buff, FSP_ERR_ABORTED);
    p_frame = &p_ctrl->p_static_dynamic_header[frame_index];

    err = r_fr_buffer_direction_check(p_frame, FR_BUFFER_DIRECTION_TRANSMIT);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#else
    p_ctrl  = (fr_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    p_frame = &p_ctrl->p_static_dynamic_header[frame_index];
#endif

    /* Get address of Transmission Request register corresponding with message buffer */
    tx_rq_reg_number = FR_REGNUMBER_OFFSET(p_frame->msg_buffer);
    tx_rq_bit_mask   = FR_BITNUMBER_MASK(p_frame->msg_buffer);      /* PRQA S 3469 # Advisory D-4.9 */

    tx_rq_data = p_ctrl->p_fr_reg->FRTXRQ[tx_rq_reg_number].FRTXRQ; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check whether transmission request is present */
    FSP_ERROR_RETURN(0U != (tx_rq_data & tx_rq_bit_mask), FSP_ERR_NOT_TRANSMITTED);

    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_fr_reg->FRIBCR_b.IBSYH, 0U);                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_ctrl->p_fr_reg->FRIBCM        = FR_FRIBCM_STXRH_CLEAR;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_fr_reg->FRIBCR_b.IBRH = p_frame->msg_buffer & R_FLXA0_FRIBCR_IBRH_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Read data from the FlexRay receive buffer
 *
 * @retval      FSP_SUCCESS                     Data read successfully
 * @retval      FSP_ERR_BUFFER_EMPTY            No data available in receive buffer
 * @retval      FSP_ERR_RECEIVE_MESSAGE_BUFFER  Receive error on Channel A and/or B
 * @retval      FSP_ERR_ABORTED                 Buffer not configured as receive or not configured
 * @retval      FSP_ERR_NOT_OPEN                FlexRay instance not opened/initialized
 * @retval      FSP_ERR_ASSERTION               NULL pointer parameter
 *****************************************************************************************************************/
fsp_err_t R_FR_Read (fr_ctrl_t * const p_api_ctrl, fr_frame_index_t frame_index, fr_infor_t * p_info) /* PRQA S 1505 # Advisory R-8.7 */
{
    fr_instance_ctrl_t * p_ctrl = (fr_instance_ctrl_t *) p_api_ctrl;                                  /* PRQA S 0316 # Advisory R-11.5 */
    volatile fr_output_transfer_header_data_t * p_transfer_str;
    fr_frame_header_t const * p_frame;
    fr_extended_cfg_t const * p_extend;

    uint32_t data             = 0U;
    uint32_t bit_mask         = 0U;
    uint32_t status_flags     = 0U;
    uint32_t valid_frame_flag = 0U;
    uint8_t  reg_number       = 0U;
    uint8_t  msg_buffer       = 0U;
    uint8_t  data_length_cfg  = 0U;
    uint8_t  get_index        = 0U;

#if FR_CFG_PARAM_CHECKING_ENABLE
    fsp_err_t err = FSP_SUCCESS;

    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_info);

    p_extend = (fr_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_extend);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);

    if (FR_FRAME_INDEX_FIFO != frame_index)
    {
        FSP_ERROR_RETURN((uint32_t) frame_index < p_extend->p_msg_ram_cfg->number_static_dynamic_buff, FSP_ERR_ABORTED);
        p_frame = &p_ctrl->p_static_dynamic_header[frame_index];

        err = r_fr_buffer_direction_check(p_frame, FR_BUFFER_DIRECTION_RECEIVE);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

#else
    p_extend = (fr_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    if (FR_FRAME_INDEX_FIFO != frame_index)
    {
        p_frame = &p_ctrl->p_static_dynamic_header[frame_index];
    }
#endif

    if (false == p_extend->output_transfer_cfg.enable)
    {
        if (FR_FRAME_INDEX_FIFO == frame_index)
        {
            FSP_ERROR_RETURN(1U == p_ctrl->p_fr_reg->FRFSR_b.RFNE, FSP_ERR_BUFFER_EMPTY); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Get first FIFO buffer */
            msg_buffer = p_ctrl->p_fr_reg->FRMRC_b.FFB;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Get data length configuration */
            data_length_cfg = p_extend->p_msg_ram_cfg->fifo_cfg.payload_length;
        }
        else
        {
            /* Read Data from New data register */
            reg_number = FR_REGNUMBER_OFFSET(p_frame->msg_buffer);
            bit_mask   = FR_BITNUMBER_MASK(p_frame->msg_buffer);      /* PRQA S 3469 # Advisory D-4.9 */
            data       = p_ctrl->p_fr_reg->FRNDAT[reg_number].FRNDAT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            FSP_ERROR_RETURN(bit_mask == (data & bit_mask), FSP_ERR_BUFFER_EMPTY);

            /* Get message buffer in static - dynamic buffer */
            msg_buffer = p_frame->msg_buffer;

            /* Get data length configuration */
            data_length_cfg = p_frame->payload_length;
        }

        /* Request send data + header to output buffer */
        r_fr_output_buffer_req_send(p_ctrl, msg_buffer);

        /* Check status buffer */
        status_flags     = (p_ctrl->p_fr_reg->FRMBS & FR_FRMBS_SLOT_ERROR_MASK) >> 2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        valid_frame_flag = (p_ctrl->p_fr_reg->FRMBS & FR_FRMBS_VFR_MASK);             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        FSP_ERROR_RETURN((0U == status_flags) && (0U != valid_frame_flag), FSP_ERR_RECEIVE_MESSAGE_BUFFER);

        /* Get information buffer */
        r_fr_output_buffer_infor_get(p_ctrl, p_info, data_length_cfg, p_extend->byte_align);
    }
    else
    {
        /* Check condition to use output transfer */
        FSP_ERROR_RETURN(1U == p_ctrl->p_fr_reg->FROTS_b.OTS, FSP_ERR_ABORTED); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (FR_FRAME_INDEX_FIFO == frame_index)
        {
            /* Check status buffer */
            FSP_ERROR_RETURN(0U != p_ctrl->p_fr_reg->FROTS_b.FFL, FSP_ERR_BUFFER_EMPTY); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            get_index = p_ctrl->p_fr_reg->FROTS_b.FGIDX;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            p_transfer_str = &p_extend->output_transfer_cfg.p_fifo_pointer_table->p_transfer_str[get_index];

            r_fr_output_transfer_infor_get(p_info, p_transfer_str, p_extend->byte_align);

            p_ctrl->p_fr_reg->FROTS = (uint32_t) R_FLXA0_FROTS_FDA_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            if (true == p_info->user_transfer)
            {
                /* Check condition to use user output transfer */
                FSP_ERROR_RETURN(0U == p_ctrl->p_fr_reg->FROTS_b.UORP, FSP_ERR_ABORTED);                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                reg_number = FR_REGNUMBER_OFFSET(p_frame->msg_buffer);
                bit_mask   = FR_BITNUMBER_MASK(p_frame->msg_buffer);                                        /* PRQA S 3469 # Advisory D-4.9 */

                p_ctrl->p_fr_reg->FRUOR  = p_frame->msg_buffer;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_ctrl->p_fr_reg->FRUOR |= R_FLXA0_FRUOR_URDS_Msk;                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Check status buffer and clear status */
                FSP_HARDWARE_REGISTER_WAIT((p_ctrl->p_fr_reg->FRDA[reg_number].FRDA & bit_mask), bit_mask); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_ctrl->p_fr_reg->FRDA[reg_number].FRDA = bit_mask;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                reg_number = FR_REGNUMBER_OFFSET(p_frame->msg_buffer);
                bit_mask   = FR_BITNUMBER_MASK(p_frame->msg_buffer);  /* PRQA S 3469 # Advisory D-4.9 */
                data       = p_ctrl->p_fr_reg->FRDA[reg_number].FRDA; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Check status buffer */
                FSP_ERROR_RETURN(bit_mask == (data & bit_mask), FSP_ERR_BUFFER_EMPTY);
                p_ctrl->p_fr_reg->FRDA[reg_number].FRDA = bit_mask;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            p_transfer_str = &p_extend->output_transfer_cfg.p_pointer_table->p_transfer_str[p_frame->msg_buffer];

            /* Check status buffer */
            status_flags     = (p_transfer_str->FRMBS & FR_FRMBS_SLOT_ERROR_MASK) >> 2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            valid_frame_flag = (p_transfer_str->FRMBS & FR_FRMBS_VFR_MASK);             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            FSP_ERROR_RETURN((0U == status_flags) && (0U != valid_frame_flag), FSP_ERR_RECEIVE_MESSAGE_BUFFER);

            /* Get information buffer */
            r_fr_output_transfer_infor_get(p_info, p_transfer_str, p_extend->byte_align);
        }
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Start FLEXRAY Timer Absolute.
 *
 * @retval FSP_SUCCESS                      Operation succeeded.
 * @retval FSP_ERR_INVALID_HW_CONDITION     State CC isn't Normal Active-Normal Passive.
 * @retval FSP_ERR_NOT_OPEN                 Control block not open.
 * @retval FSP_ERR_ASSERTION                Null pointer presented.
 * @retval FSP_ERR_INVALID_ARGUMENT         Argument invalid.
 *****************************************************************************************************************/
fsp_err_t R_FR_TimerAbsoluteStart (fr_ctrl_t * const p_api_ctrl, fr_abs_timer_cfg_t * p_timer_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fr_instance_ctrl_t * p_ctrl        = (fr_instance_ctrl_t *) p_api_ctrl;                        /* PRQA S 0316 # Advisory R-11.5 */
    volatile uint32_t    state_poc     = 0U;
    bool                 timer_running = false;

#if FR_CFG_PARAM_CHECKING_ENABLE
    fsp_err_t err = FSP_SUCCESS;

    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_timer_cfg);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);

    err = r_fr_para_abs_timer_check(p_timer_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#endif

    state_poc = r_fr_poc_status_get(p_ctrl);
    FSP_ERROR_RETURN((FR_POC_NORMAL_ACTIVE_STATE == state_poc) || (FR_POC_NORMAL_PASSIVE_STATE == state_poc), /* PRQA S 3415 # DP_MSR_R-13.5_UC1 */
                     FSP_ERR_INVALID_HW_CONDITION);

    /* Check only the absolute timer selected by p_timer_cfg */
    if (FR_ABS_TIMER_0 == p_timer_cfg->timer)
    {
        timer_running = (R_FLXA0_FRT0C_T0RC_Msk == (p_ctrl->p_fr_reg->FRT0C & R_FLXA0_FRT0C_T0RC_Msk)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else                                                                                                /* Timer 2 */
    {
        timer_running = (R_FLXA0_FRT2C_T2RC_Msk == (p_ctrl->p_fr_reg->FRT2C & R_FLXA0_FRT2C_T2RC_Msk)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Stop the selected timer before reconfiguring it */
    if (timer_running)
    {
        r_fr_abs_timer_disable(p_ctrl, p_timer_cfg);
    }

    r_fr_abs_timer_cfg(p_ctrl, p_timer_cfg);

    r_fr_abs_timer_enable(p_ctrl, p_timer_cfg);

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Stop FLEXRAY Timer Absolute.
 *
 * @retval FSP_SUCCESS               Operation succeeded.
 * @retval FSP_ERR_NOT_OPEN          Control block not open.
 * @retval FSP_ERR_ASSERTION         Null pointer presented.
 *****************************************************************************************************************/
fsp_err_t R_FR_TimerAbsoluteStop (fr_ctrl_t * const p_api_ctrl, fr_abs_timer_cfg_t * p_timer_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fr_instance_ctrl_t * p_ctrl = (fr_instance_ctrl_t *) p_api_ctrl;                              /* PRQA S 0316 # Advisory R-11.5 */

#if FR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_timer_cfg);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    r_fr_abs_timer_disable(p_ctrl, p_timer_cfg);

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Start FLEXRAY Timer Relative.
 *
 * @retval FSP_SUCCESS                      Operation succeeded.
 * @retval FSP_ERR_INVALID_HW_CONDITION     State CC isn't Normal Active-Normal Passive.
 * @retval FSP_ERR_NOT_OPEN                 Control block not open.
 * @retval FSP_ERR_ASSERTION                Null pointer presented.
 * @retval FSP_ERR_INVALID_ARGUMENT         Argument invalid.
 *****************************************************************************************************************/
fsp_err_t R_FR_TimerRelativeStart (fr_ctrl_t * const p_api_ctrl, fr_rel_timer_cfg_t * p_timer_cfg) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fr_instance_ctrl_t * p_ctrl    = (fr_instance_ctrl_t *) p_api_ctrl;                            /* PRQA S 0316 # Advisory R-11.5 */
    volatile uint32_t    state_poc = 0U;

#if FR_CFG_PARAM_CHECKING_ENABLE
    fsp_err_t err = FSP_SUCCESS;

    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_timer_cfg);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);

    err = r_fr_para_rel_timer_check(p_timer_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#endif

    state_poc = r_fr_poc_status_get(p_ctrl);
    FSP_ERROR_RETURN((FR_POC_NORMAL_ACTIVE_STATE == state_poc) || (FR_POC_NORMAL_PASSIVE_STATE == state_poc),           /* PRQA S 3415 # DP_MSR_R-13.5_UC1 */
                     FSP_ERR_INVALID_HW_CONDITION);

    if (R_FLXA0_FRT1C_T1RC_Msk == (p_ctrl->p_fr_reg->FRT1C & R_FLXA0_FRT1C_T1RC_Msk))                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_ctrl->p_fr_reg->FROC_b.T1IE  = 0U;                                                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ctrl->p_fr_reg->FRT1C_b.T1RC = 0U;                                                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    p_ctrl->p_fr_reg->FRT1C_b.T1MC = p_timer_cfg->macro_count & (R_FLXA0_FRT1C_T1MC_Msk >> R_FLXA0_FRT1C_T1MC_Pos);     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_fr_reg->FRT1C_b.T1MS = (uint32_t) p_timer_cfg->mode & (R_FLXA0_FRT1C_T1MS_Msk >> R_FLXA0_FRT1C_T1MS_Pos); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable IRQ timer */
    if (p_timer_cfg->use_timer_isr)
    {
        p_ctrl->p_fr_reg->FROC_b.T1IE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Start absolute timer */
    p_ctrl->p_fr_reg->FRT1C_b.T1RC = 1U;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Stop FLEXRAY Timer Relative.
 *
 * @retval FSP_SUCCESS               Operation succeeded.
 * @retval FSP_ERR_NOT_OPEN          Control block not open.
 * @retval FSP_ERR_ASSERTION         Null pointer presented.
 *****************************************************************************************************************/
fsp_err_t R_FR_TimerRelativeStop (fr_ctrl_t * const p_api_ctrl)                  /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fr_instance_ctrl_t const * p_ctrl = (fr_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if FR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_ctrl->p_fr_reg->FROC_b.T1IE  = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_fr_reg->FRT1C_b.T1RC = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Start FLEXRAY Stop Watch Timer.
 *
 * @retval FSP_SUCCESS               Operation succeeded.
 * @retval FSP_ERR_ABORTED           Buffer not configured or locked.
 * @retval FSP_ERR_NOT_OPEN          Control block not open.
 * @retval FSP_ERR_ASSERTION         Null pointer presented.
 *****************************************************************************************************************/
fsp_err_t R_FR_TimerStopWatchStart (fr_ctrl_t * const p_api_ctrl, fr_stop_watch_timer_cfg_t * p_timer_cfg) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fr_instance_ctrl_t const * p_ctrl = (fr_instance_ctrl_t const *) p_api_ctrl;                           /* PRQA S 0316 # Advisory R-11.5 */

#if FR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_timer_cfg);
    FSP_ERROR_RETURN(!((0U == p_timer_cfg->interrupt) && (FR_TYPE_STPWT_HARDWARE == p_timer_cfg->type)),
                     FSP_ERR_ABORTED);
    FSP_ERROR_RETURN(!((FR_TYPE_STPWT_HARDWARE == p_timer_cfg->type) && (1U == p_ctrl->p_fr_reg->FRSTPW1_b.SSWT)), /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                     FSP_ERR_ABORTED);
    FSP_ERROR_RETURN(!((FR_TYPE_STPWT_SOFTWARE == p_timer_cfg->type) && (1U == p_ctrl->p_fr_reg->FRSTPW1_b.ESWT)), /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                     FSP_ERR_ABORTED);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (FR_TYPE_STPWT_HARDWARE == p_timer_cfg->type)
    {
        p_ctrl->p_fr_reg->FRSTPW1 = (((uint32_t) p_timer_cfg->interrupt << R_FLXA0_FRSTPW1_EETP_Pos) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                     (((uint32_t) p_timer_cfg->edge << R_FLXA0_FRSTPW1_EDGE_Pos) &
                                      R_FLXA0_FRSTPW1_EDGE_Msk) |
                                     (((uint32_t) p_timer_cfg->mode << R_FLXA0_FRSTPW1_SWMS_Pos) &
                                      R_FLXA0_FRSTPW1_SWMS_Msk) |
                                     ((1U << R_FLXA0_FRSTPW1_ESWT_Pos) & R_FLXA0_FRSTPW1_ESWT_Msk));
    }
    else
    {
        p_ctrl->p_fr_reg->FRSTPW1 = ((1U << R_FLXA0_FRSTPW1_SSWT_Pos) & R_FLXA0_FRSTPW1_SSWT_Msk); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Get Status of FLEXRAY Stop Watch Timer.
 *
 * @retval FSP_SUCCESS               Operation succeeded.
 * @retval FSP_ERR_NOT_OPEN          Control block not open.
 * @retval FSP_ERR_ASSERTION         Null pointer presented.
 *****************************************************************************************************************/
fsp_err_t R_FR_TimerStopWatchStatusGet (fr_ctrl_t * const p_api_ctrl, fr_stop_watch_timer_sts_t * p_timer_sts) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fr_instance_ctrl_t const * p_ctrl = (fr_instance_ctrl_t const *) p_api_ctrl;                               /* PRQA S 0316 # Advisory R-11.5 */

#if FR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_timer_sts);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_timer_sts->cycle_counter  = p_ctrl->p_fr_reg->FRSTPW1_b.SCCV;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_timer_sts->macro_tick     = p_ctrl->p_fr_reg->FRSTPW1_b.SMTV;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_timer_sts->slot_counter_a = p_ctrl->p_fr_reg->FRSTPW2_b.SSCVA; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_timer_sts->slot_counter_b = p_ctrl->p_fr_reg->FRSTPW2_b.SSCVB; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Stop FLEXRAY Stop Watch Timer.
 *
 * @retval FSP_SUCCESS               Operation succeeded.
 * @retval FSP_ERR_NOT_OPEN          Control block not open.
 * @retval FSP_ERR_ASSERTION         Null pointer presented.
 *****************************************************************************************************************/
fsp_err_t R_FR_TimerStopWatchStop (fr_ctrl_t * const p_api_ctrl)                 /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fr_instance_ctrl_t const * p_ctrl = (fr_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if FR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_ctrl->p_fr_reg->FRSTPW1_b.ESWT = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_fr_reg->FRSTPW1_b.SSWT = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Get Global Time
 *
 * @retval FSP_SUCCESS                      Operation succeeded.
 * @retval FSP_ERR_NOT_OPEN                 Control block not open.
 * @retval FSP_ERR_ASSERTION                Null pointer presented.
 * @retval FSP_ERR_INVALID_HW_CONDITION     State CC isn't Normal Active-Normal Passive.
 *****************************************************************************************************************/
fsp_err_t R_FR_GlobalTimeGet (fr_ctrl_t * const p_api_ctrl, uint8_t * p_cycle, uint16_t * p_macro_tick) /* PRQA S 1505 # Advisory R-8.7 */
{
    fr_instance_ctrl_t * p_ctrl    = (fr_instance_ctrl_t *) p_api_ctrl;                                 /* PRQA S 0316 # Advisory R-11.5 */
    volatile uint32_t    state_poc = 0U;

#if FR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_cycle);
    FSP_ASSERT(NULL != p_macro_tick);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    state_poc = r_fr_poc_status_get(p_ctrl);
    FSP_ERROR_RETURN((FR_POC_NORMAL_ACTIVE_STATE == state_poc) || (FR_POC_NORMAL_PASSIVE_STATE == state_poc), /* PRQA S 3415 # DP_MSR_R-13.5_UC1 */
                     FSP_ERR_INVALID_HW_CONDITION);

    *p_cycle      = p_ctrl->p_fr_reg->FRMTCCV_b.CCV;                                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    *p_macro_tick = p_ctrl->p_fr_reg->FRMTCCV_b.MTV;                                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Halt Input transfer.
 *
 * @retval FSP_SUCCESS                      Input transfer halted successfully.
 * @retval FSP_ERR_ABORTED                  Buffer not configured as transmit buffer/queue table/user transfer
 * @retval FSP_ERR_INVALID_ARGUMENT         Argument invalid.
 * @retval FSP_ERR_NOT_OPEN                 Control block not open.
 * @retval FSP_ERR_ASSERTION                Null pointer presented.
 *****************************************************************************************************************/
fsp_err_t R_FR_InputQueueTableHalt (fr_ctrl_t * const p_api_ctrl, fr_frame_index_t frame_index) /* PRQA S 3673, 1503, 1505 # Advisory R-8.13, DP_MSR_R-2.1_UC1, Advisory R-8.7 */
{
    fr_instance_ctrl_t const * p_ctrl;
    fsp_err_t err        = FSP_SUCCESS;
    uint8_t   reg_number = 0U;
    uint32_t  data       = 0U;
    uint32_t  bit_mask   = 0U;
    uint32_t  queue_max  = 0U;
    uint32_t  get_index  = 0U;
    uint32_t  put_index  = 0U;

#if FR_CFG_PARAM_CHECKING_ENABLE
    fr_extended_cfg_t const * p_extend;
    p_ctrl = (fr_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((FR_FRAME_INDEX_FIFO != frame_index) && (FR_FRAME_INDEX_TX_QUEUE_TABLE != frame_index),
                     FSP_ERR_INVALID_ARGUMENT);

    p_extend = (fr_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_extend);

    FSP_ERROR_RETURN((uint32_t) frame_index < p_extend->p_msg_ram_cfg->number_static_dynamic_buff, FSP_ERR_ABORTED);

    err = r_fr_buffer_direction_check(&p_ctrl->p_static_dynamic_header[frame_index], FR_BUFFER_DIRECTION_TRANSMIT);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    FSP_ERROR_RETURN(true == p_ctrl->p_static_dynamic_header[frame_index].queue_table_enable, FSP_ERR_ABORTED);
#else
    p_ctrl = (fr_instance_ctrl_t const *) p_api_ctrl;                                        /* PRQA S 0316 # Advisory R-11.5 */
#endif

    FSP_ERROR_RETURN(1U == p_ctrl->p_fr_reg->FRITS_b.ITS, FSP_ERR_ABORTED);                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Request halt input transfer */
    p_ctrl->p_fr_reg->FRITC_b.IQHR = 1U;                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_fr_reg->FRITS_b.IQH, 1U);                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    reg_number = FR_REGNUMBER_OFFSET(p_ctrl->p_static_dynamic_header[frame_index].msg_buffer);
    bit_mask   = FR_BITNUMBER_MASK(p_ctrl->p_static_dynamic_header[frame_index].msg_buffer); /* PRQA S 3469 # Advisory D-4.9 */
    data       = p_ctrl->p_fr_reg->FRDA[reg_number].FRDA;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (bit_mask == (data & bit_mask))
    {
        /* Set Return Value as FSP_ERR_ABORTED */
        err = FSP_ERR_ABORTED;

        /* Get the get index */
        get_index = p_ctrl->p_fr_reg->FRITS_b.IGIDX; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Get the put index */
        put_index = p_ctrl->p_fr_reg->FRITS_b.IPIDX; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Get the Input queue table max value */
        queue_max = p_ctrl->p_fr_reg->FRITC_b.ITM;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        do
        {
            /* Check whether the message buffer is same */
            if (p_ctrl->p_static_dynamic_header[frame_index].msg_buffer ==
                p_ctrl->p_input_pointer_table[get_index].FRWRHS4_b.msg_buffer)                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            {
                /* Check entry is NOT yet invalidated before invalidating */
                if (0U == p_ctrl->p_input_pointer_table[get_index].FRWRHS4_b.invalidate_entry) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                {
                    p_ctrl->p_input_pointer_table[get_index].FRWRHS4_b.invalidate_entry = 1U;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    err = FSP_SUCCESS;
                }
                else
                {
                    /* Already invalidated or transferred - abort and exit loop */
                    err = FSP_ERR_ABORTED;
                    break;
                }
            }
            else
            {
                get_index = ((get_index + 1U) % (queue_max + 1U));
            }
        } while ((get_index != put_index) && (FSP_SUCCESS != err));
    }

    /* Input queue run request */
    p_ctrl->p_fr_reg->FRITC_b.IQHR = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/***************************************************************************************************************//**
 * Get network management vector.
 *
 * @retval FSP_SUCCESS              Network management vector read successfully.
 * @retval FSP_ERR_NOT_OPEN         Control block not open.
 * @retval FSP_ERR_ASSERTION        Null pointer presented.
 *****************************************************************************************************************/
fsp_err_t R_FR_NMVectorGet (fr_ctrl_t * const p_api_ctrl, uint8_t * p_nm_vector) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    fr_instance_ctrl_t const * p_ctrl;
    fr_extended_cfg_t const  * p_extend;
    volatile uint32_t          data_reg = 0U;

#if FR_CFG_PARAM_CHECKING_ENABLE
    p_ctrl = (fr_instance_ctrl_t const *) p_api_ctrl;               /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(p_nm_vector);

    p_extend = (fr_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_extend);

    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#else
    p_ctrl   = (fr_instance_ctrl_t const *) p_api_ctrl;             /* PRQA S 0316 # Advisory R-11.5 */
    p_extend = (fr_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    for (uint8_t nm_idx = 0U; nm_idx < p_extend->p_cc_cfg->nm_vector_length; nm_idx += 4U)
    {
        data_reg = p_ctrl->p_fr_reg->FRNMV[nm_idx >> 2].FRNMV; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if ((nm_idx + 0U) < p_extend->p_cc_cfg->nm_vector_length)
        {
            p_nm_vector[nm_idx + 0U] = (uint8_t) (data_reg);
        }

        if ((nm_idx + 1U) < p_extend->p_cc_cfg->nm_vector_length)
        {
            p_nm_vector[nm_idx + 1U] = (uint8_t) (data_reg >> 8U);
        }

        if ((nm_idx + 2U) < p_extend->p_cc_cfg->nm_vector_length)
        {
            p_nm_vector[nm_idx + 2U] = (uint8_t) (data_reg >> 16U);
        }

        if ((nm_idx + 3U) < p_extend->p_cc_cfg->nm_vector_length)
        {
            p_nm_vector[nm_idx + 3U] = (uint8_t) (data_reg >> 24U);
        }
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Re-Config specified Message Buffer in Message RAM while Communication Controller (CC) is in
 * NORMAL_ACTIVE or NORMAL_PASSIVE.
 *
 * @retval FSP_SUCCESS                      Message buffer reconfigured successfully.
 * @retval FSP_ERR_NOT_OPEN                 Control block not open.
 * @retval FSP_ERR_ASSERTION                Null pointer presented.
 * @retval FSP_ERR_INVALID_ARGUMENT         Argument invalid.
 * @retval FSP_ERR_ABORTED                  Buffer not configured or locked.
 * @retval FSP_ERR_RAM_OVERRUN              Message buffer is overrun.
 *
 * @note frame_index shall not be FR_FRAME_INDEX_TX_QUEUE_TABLE/FR_FRAME_INDEX_FIFO.
 *****************************************************************************************************************/
fsp_err_t R_FR_MessageBufferReConfig (fr_ctrl_t * const   p_api_ctrl, /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                      fr_frame_index_t    frame_index,
                                      uint16_t            frame_id,
                                      fr_channel_filter_t channel,
                                      uint8_t             cycle_code,
                                      uint8_t             payload_length)
{
    fr_instance_ctrl_t * p_ctrl = (fr_instance_ctrl_t *) p_api_ctrl; /* PRQA S 3678,0316 # Advisory R-8.13, Advisory R-11.5 */

#if FR_CFG_PARAM_CHECKING_ENABLE
    uint16_t data_pointer_next_buff;

    FSP_ASSERT(p_ctrl);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);

    FSP_ERROR_RETURN((FR_FRAME_INDEX_TX_QUEUE_TABLE != frame_index), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((FR_FRAME_INDEX_FIFO != frame_index), FSP_ERR_ABORTED);

    fr_extended_cfg_t const * p_extend = (fr_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_extend);

    FSP_ERROR_RETURN((uint32_t) frame_index < p_extend->p_msg_ram_cfg->number_static_dynamic_buff, FSP_ERR_ABORTED);
    fr_frame_header_t const * p_frame = &p_ctrl->p_static_dynamic_header[frame_index];

    FSP_ERROR_RETURN(!(FR_FRAME_INDEX_0 == frame_index), FSP_ERR_ABORTED);
    FSP_ERROR_RETURN(!((FR_FRAME_INDEX_1 == frame_index) &&
                       (FR_SYNC_FRAME_PAYLOAD_DUAL == p_extend->p_msg_ram_cfg->sync_frame_payload)),
                     FSP_ERR_ABORTED);

    FSP_ERROR_RETURN(frame_id <= FR_FRAME_ID_MAX, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(cycle_code <= FR_FRAME_CYCLE_CODE_MAX, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(payload_length <= FR_FRAME_PAYLOAD_LENGTH_MAX, FSP_ERR_INVALID_ARGUMENT);

    FSP_ERROR_RETURN(!(FR_SEC_BUFF_ALL_LOCK == p_extend->p_msg_ram_cfg->sec_buff), FSP_ERR_ABORTED);
    FSP_ERROR_RETURN(!(FR_SEC_BUFF_ALL_LOCK_LIMIT_TX == p_extend->p_msg_ram_cfg->sec_buff), FSP_ERR_ABORTED);
    FSP_ERROR_RETURN(!((FR_SEC_BUFF_STATIC_FIFO_LOCK_LIMIT_TX == p_extend->p_msg_ram_cfg->sec_buff) && /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                       (p_frame->msg_buffer < p_ctrl->p_fr_reg->FRMRC_b.FDB)),
                     FSP_ERR_ABORTED);

    /* Dynamic Segment */
    if (frame_id > p_extend->p_cc_cfg->gtu_cfg.gtuc07_cfg.number_static_slots)
    {
        FSP_ERROR_RETURN(FR_CHANNEL_FILTER_AB != channel, FSP_ERR_INVALID_ARGUMENT);
    }

    /* Check overrun in RAM */
    if (((uint16_t) (p_extend->p_msg_ram_cfg->number_static_dynamic_buff - 1U)) == frame_id)         /* PRQA S 4391 # DP_MSR_R-10.8 */
    {
        data_pointer_next_buff = (uint16_t) (FR_DATA_POINTER_MAX -
                                             (uint16_t) (p_extend->p_msg_ram_cfg->number_fifo_buff * /* PRQA S 4391 # DP_MSR_R-10.8 */
                                                         ((p_extend->p_msg_ram_cfg->fifo_cfg.payload_length >> 1U) +
                                                          (p_extend->p_msg_ram_cfg->fifo_cfg.payload_length & 1U))));
        FSP_ERROR_RETURN(data_pointer_next_buff >=                                                   /* PRQA S 4391 # DP_MSR_R-10.8 */
                         (p_frame->data_pointer + (uint16_t) (payload_length >> 1U) + (uint16_t) (payload_length & 1U)),
                         FSP_ERR_RAM_OVERRUN);
    }
    else
    {
        data_pointer_next_buff = p_ctrl->p_static_dynamic_header[(uint32_t) frame_index + 1U].data_pointer;
        FSP_ERROR_RETURN(data_pointer_next_buff >= /* PRQA S 4391 # DP_MSR_R-10.8 */
                         (p_frame->data_pointer + (uint16_t) (payload_length >> 1U) + (uint16_t) (payload_length & 1U)),
                         FSP_ERR_RAM_OVERRUN);
    }

    /* Confirmation payload length for static segment */
    if (frame_id <= p_extend->p_cc_cfg->gtu_cfg.gtuc07_cfg.number_static_slots)
    {
        FSP_ERROR_RETURN(payload_length == p_extend->p_cc_cfg->mhdc_cfg.payload_length_static,
                         FSP_ERR_INVALID_ARGUMENT);
    }

#else
    fr_extended_cfg_t const * p_extend = (fr_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    p_ctrl->p_static_dynamic_header[frame_index].frame_id       = frame_id;
    p_ctrl->p_static_dynamic_header[frame_index].channel_filter = channel;
    p_ctrl->p_static_dynamic_header[frame_index].cycle_code     = cycle_code;
    p_ctrl->p_static_dynamic_header[frame_index].payload_length = payload_length;

    r_fr_sta_dyn_header_cfg(p_ctrl->p_fr_reg, &p_ctrl->p_static_dynamic_header[frame_index]);

    if (true == p_ctrl->p_static_dynamic_header[frame_index].queue_table_enable)
    {
        for (uint8_t queue_table_idx = 0U;
             queue_table_idx < p_extend->input_transfer_cfg.number_entry_queue_table;
             queue_table_idx++)
        {
            if (p_ctrl->p_static_dynamic_header[frame_index].msg_buffer !=
                p_ctrl->p_input_pointer_table[queue_table_idx].FRWRHS4_b.msg_buffer) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            {
                continue;
            }

            r_fr_entry_input_queue_table_cfg(&p_ctrl->p_input_pointer_table[queue_table_idx],
                                             &p_ctrl->p_input_transfer_str[queue_table_idx],
                                             &p_ctrl->p_static_dynamic_header[frame_index]);
        }
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref fr_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 *****************************************************************************************************************/
fsp_err_t R_FR_CallbackSet (fr_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                            void (                   * p_callback)(fr_callback_args_t * p_args),
                            void const * const         p_context,
                            fr_callback_args_t * const p_callback_memory)
{
    fr_instance_ctrl_t * p_ctrl = (fr_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if FR_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(FR_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup FR)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

#if FR_CFG_PARAM_CHECKING_ENABLE

/***************************************************************************************************************//**
 * Check parameter for FRPRTC1-FRPRTC2-FRMHDC-FRNEMC Register
 *
 * @param[in]   p_cc_cfg                    Pointer to FLEXRAY CC control configuration structure
 *
 * @retval      FSP_SUCCESS                 Parameter valid.
 * @retval      FSP_ERR_INVALID_ARGUMENT    Parameter invalid.
 *****************************************************************************************************************/
static fsp_err_t r_fr_para_prtc_mhdc_nemc_check (fr_cc_cfg_t * p_cc_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    FSP_ERROR_RETURN(p_cc_cfg->nm_vector_length <= FR_NEMC_MAX, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((p_cc_cfg->prtc1_cfg.wakeup_pattern >= FR_WAKEUP_PATTERN_MIN) &&
                     (p_cc_cfg->prtc1_cfg.wakeup_pattern <= FR_WAKEUP_PATTERN_MAX),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((p_cc_cfg->prtc1_cfg.wakeup_symbol_rx_window >= FR_WAKEUP_SYMBOL_RX_WINDOW_MIN) &&
                     (p_cc_cfg->prtc1_cfg.wakeup_symbol_rx_window <= FR_WAKEUP_SYMBOL_RX_WINDOW_MAX),
                     FSP_ERR_INVALID_ARGUMENT);

    FSP_ERROR_RETURN(p_cc_cfg->mhdc_cfg.payload_length_static <= FR_FRAME_PAYLOAD_LENGTH_MAX, FSP_ERR_INVALID_ARGUMENT);

    if (FR_BAUDRATE_2_5M == p_cc_cfg->prtc1_cfg.baudrate)
    {
        FSP_ERROR_RETURN((p_cc_cfg->prtc1_cfg.tss_transmitter >= FR_WAKEUP_TSS_TRANSMITTER_2_5_MIN) &&
                         (p_cc_cfg->prtc1_cfg.tss_transmitter <= FR_WAKEUP_TSS_TRANSMITTER_2_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_cc_cfg->prtc1_cfg.cas_rx_low_max >= FR_CAS_RX_LOW_MAX_2_5_MIN) &&
                         (p_cc_cfg->prtc1_cfg.cas_rx_low_max <= FR_CAS_RX_LOW_MAX_2_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(FR_WAKEUP_SYMBOL_TX_LOW_2_5_VALUE == p_cc_cfg->prtc2_cfg.wakeup_symbol_tx_low,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(FR_WAKEUP_SYMBOL_TX_IDLE_2_5_VALUE == p_cc_cfg->prtc2_cfg.wakeup_symbol_tx_idle,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(FR_WAKEUP_SYMBOL_RX_IDLE_2_5_VALUE == p_cc_cfg->prtc2_cfg.wakeup_symbol_rx_idle,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_cc_cfg->prtc2_cfg.wakeup_symbol_rx_low >= FR_WAKEUP_SYMBOL_RX_LOW_2_5_MIN) &&
                         (p_cc_cfg->prtc2_cfg.wakeup_symbol_rx_low <= FR_WAKEUP_SYMBOL_RX_LOW_2_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_cc_cfg->mhdc_cfg.latest_tx <= FR_LATEST_TX_2_5_MAX, FSP_ERR_INVALID_ARGUMENT);
    }
    else if (FR_BAUDRATE_5M == p_cc_cfg->prtc1_cfg.baudrate)
    {
        FSP_ERROR_RETURN((p_cc_cfg->prtc1_cfg.tss_transmitter >= FR_WAKEUP_TSS_TRANSMITTER_5_MIN) &&
                         (p_cc_cfg->prtc1_cfg.tss_transmitter <= FR_WAKEUP_TSS_TRANSMITTER_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_cc_cfg->prtc1_cfg.cas_rx_low_max >= FR_CAS_RX_LOW_MAX_5_MIN) &&
                         (p_cc_cfg->prtc1_cfg.cas_rx_low_max <= FR_CAS_RX_LOW_MAX_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(FR_WAKEUP_SYMBOL_TX_LOW_5_VALUE == p_cc_cfg->prtc2_cfg.wakeup_symbol_tx_low,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(FR_WAKEUP_SYMBOL_TX_IDLE_5_VALUE == p_cc_cfg->prtc2_cfg.wakeup_symbol_tx_idle,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(FR_WAKEUP_SYMBOL_RX_IDLE_5_VALUE == p_cc_cfg->prtc2_cfg.wakeup_symbol_rx_idle,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_cc_cfg->prtc2_cfg.wakeup_symbol_rx_low >= FR_WAKEUP_SYMBOL_RX_LOW_5_MIN) &&
                         (p_cc_cfg->prtc2_cfg.wakeup_symbol_rx_low <= FR_WAKEUP_SYMBOL_RX_LOW_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_cc_cfg->mhdc_cfg.latest_tx <= FR_LATEST_TX_5_MAX, FSP_ERR_INVALID_ARGUMENT);
    }
    else                               /* FR_BAUDRATE_10M */
    {
        FSP_ERROR_RETURN((p_cc_cfg->prtc1_cfg.tss_transmitter >= FR_WAKEUP_TSS_TRANSMITTER_10_MIN) &&
                         (p_cc_cfg->prtc1_cfg.tss_transmitter <= FR_WAKEUP_TSS_TRANSMITTER_10_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_cc_cfg->prtc1_cfg.cas_rx_low_max >= FR_CAS_RX_LOW_MAX_10_MIN) &&
                         (p_cc_cfg->prtc1_cfg.cas_rx_low_max <= FR_CAS_RX_LOW_MAX_10_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(FR_WAKEUP_SYMBOL_TX_LOW_10_VALUE == p_cc_cfg->prtc2_cfg.wakeup_symbol_tx_low,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(FR_WAKEUP_SYMBOL_TX_IDLE_10_VALUE == p_cc_cfg->prtc2_cfg.wakeup_symbol_tx_idle,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(FR_WAKEUP_SYMBOL_RX_IDLE_10_VALUE == p_cc_cfg->prtc2_cfg.wakeup_symbol_rx_idle,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_cc_cfg->prtc2_cfg.wakeup_symbol_rx_low >= FR_WAKEUP_SYMBOL_RX_LOW_10_MIN) &&
                         (p_cc_cfg->prtc2_cfg.wakeup_symbol_rx_low <= FR_WAKEUP_SYMBOL_RX_LOW_10_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_cc_cfg->mhdc_cfg.latest_tx <= FR_LATEST_TX_10_MAX, FSP_ERR_INVALID_ARGUMENT);
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Check parameter for FRSUCC1-FRSUCC2-FRSUCC3 Register
 *
 * @param[in]   p_cc_cfg               Pointer to FLEXRAY CC control configuration structure
 *
 * @retval      FSP_SUCCESS                 Parameter valid.
 * @retval      FSP_ERR_INVALID_ARGUMENT    Parameter invalid.
 ******************************************************************************************************************/
static fsp_err_t r_fr_para_succ_check (fr_cc_cfg_t * p_cc_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    FSP_ERROR_RETURN(p_cc_cfg->succ1_cfg.key_slot_used_for_startup == p_cc_cfg->succ1_cfg.key_slot_used_for_sync,
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((p_cc_cfg->succ1_cfg.coldstart_attempts >= FR_COLD_START_ATTEMPTS_MIN) &&
                     (p_cc_cfg->succ1_cfg.coldstart_attempts <= FR_COLD_START_ATTEMPTS_MAX),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(p_cc_cfg->succ1_cfg.allow_passive_to_active <= FR_ALLOW_PASSIVE_TO_ACTIVE_MAX,
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((p_cc_cfg->succ3_cfg.max_without_clock_correction_passive >=
                      FR_MAX_WITHOUT_CLOCK_CORRECTION_PASSIVE_MIN) &&
                     (p_cc_cfg->succ3_cfg.max_without_clock_correction_passive <=
                      FR_MAX_WITHOUT_CLOCK_CORRECTION_PASSIVE_MAX),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(
        p_cc_cfg->succ3_cfg.max_without_clock_correction_fatal <= p_cc_cfg->succ3_cfg.max_without_clock_correction_passive,
        FSP_ERR_INVALID_ARGUMENT);

    if (FR_BAUDRATE_2_5M == p_cc_cfg->prtc1_cfg.baudrate)
    {
        FSP_ERROR_RETURN((p_cc_cfg->succ2_cfg.listen_timeout >= FR_LISTEN_TIMEOUT_2_5_MIN) &&
                         (p_cc_cfg->succ2_cfg.listen_timeout <= FR_LISTEN_TIMEOUT_2_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
    }
    else if (FR_BAUDRATE_5M == p_cc_cfg->prtc1_cfg.baudrate)
    {
        FSP_ERROR_RETURN((p_cc_cfg->succ2_cfg.listen_timeout >= FR_LISTEN_TIMEOUT_5_MIN) &&
                         (p_cc_cfg->succ2_cfg.listen_timeout <= FR_LISTEN_TIMEOUT_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
    }
    else                               /* FR_BAUDRATE_10M */
    {
        FSP_ERROR_RETURN((p_cc_cfg->succ2_cfg.listen_timeout >= FR_LISTEN_TIMEOUT_10_MIN) &&
                         (p_cc_cfg->succ2_cfg.listen_timeout <= FR_LISTEN_TIMEOUT_10_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Check parameter for FRGTUC1 to FRGTUC10 Registers
 *
 * @param[in]   p_gtu_cfg       Pointer to FLEXRAY CC control global timing configuration structure
 * @param[in]   baudrate        Baudrate selection (10 MBit/s, 5 MBit/s, or 2.5 MBit/s)
 *
 * @retval      FSP_SUCCESS                 Parameter valid.
 * @retval      FSP_ERR_INVALID_ARGUMENT    Parameter invalid.
 ******************************************************************************************************************/
static fsp_err_t r_fr_para_gtu_check (fr_gtu_cfg_t * p_gtu_cfg, fr_baudrate_t baudrate) /* PRQA S 3673 # Advisory R-8.13 */
{
    uint32_t network_idle_time = 0U;                                                    /* gdNIT */
    network_idle_time = (uint32_t) p_gtu_cfg->gtuc02_cfg.macro_per_cycle -
                        (uint32_t) p_gtu_cfg->gtuc04_cfg.network_idle_time_start - 1U;

    FSP_ERROR_RETURN(FR_MICRO_PER_MACRO_MIN <=
                     (p_gtu_cfg->gtuc01_cfg.micro_per_cycle / p_gtu_cfg->gtuc02_cfg.macro_per_cycle),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(p_gtu_cfg->gtuc04_cfg.network_idle_time_start ==
                     (p_gtu_cfg->gtuc04_cfg.offset_correction_start - 1U),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(p_gtu_cfg->gtuc05_cfg.cluster_drift_damping <= FR_CLUSTER_DRIFT_DAMPING_MAX,
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(p_gtu_cfg->gtuc06_cfg.accepted_startup_range <= FR_ACCEPTED_STARTUP_RANGE_MAX,
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((p_gtu_cfg->gtuc07_cfg.number_static_slots >= FR_NUMBER_STATIC_SLOT_MIN) &&
                     (p_gtu_cfg->gtuc07_cfg.number_static_slots <= FR_NUMBER_STATIC_SLOT_MAX),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((p_gtu_cfg->gtuc08_cfg.minislot_length >= FR_MINISLOT_LENGTH_MIN) &&
                     (p_gtu_cfg->gtuc08_cfg.minislot_length <= FR_MINISLOT_LENGTH_MAX),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((p_gtu_cfg->gtuc09_cfg.static_action_point >= FR_STATIC_ACTION_POINT_MIN) &&
                     (p_gtu_cfg->gtuc09_cfg.static_action_point <= FR_STATIC_ACTION_POINT_MAX),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((p_gtu_cfg->gtuc09_cfg.dynamic_action_point >= FR_DYNAMIC_ACTION_POINT_MIN) &&
                     (p_gtu_cfg->gtuc09_cfg.dynamic_action_point <= FR_DYNAMIC_ACTION_POINT_MAX),
                     FSP_ERR_INVALID_ARGUMENT);

    if (FR_BAUDRATE_2_5M == baudrate)
    {
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc01_cfg.micro_per_cycle >= FR_MICRO_PER_CYCLE_2_5_MIN) &&
                         (p_gtu_cfg->gtuc01_cfg.micro_per_cycle <= FR_MICRO_PER_CYCLE_2_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc02_cfg.macro_per_cycle >= FR_MACRO_PER_CYCLE_2_5_MIN) &&
                         (p_gtu_cfg->gtuc02_cfg.macro_per_cycle <= FR_MACRO_PER_CYCLE_2_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc03_cfg.macro_initial_offset_a >= FR_MACRO_INITIAL_OFFSET_CHANNEL_A_2_5_MIN) &&
                         (p_gtu_cfg->gtuc03_cfg.macro_initial_offset_a <= FR_MACRO_INITIAL_OFFSET_CHANNEL_A_2_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc03_cfg.macro_initial_offset_b >= FR_MACRO_INITIAL_OFFSET_CHANNEL_B_2_5_MIN) &&
                         (p_gtu_cfg->gtuc03_cfg.macro_initial_offset_b <= FR_MACRO_INITIAL_OFFSET_CHANNEL_B_2_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc03_cfg.micro_initial_offset_a <= FR_MICRO_INITIAL_OFFSET_CHANNEL_A_2_5_MAX,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc03_cfg.micro_initial_offset_b <= FR_MICRO_INITIAL_OFFSET_CHANNEL_B_2_5_MAX,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((network_idle_time >= FR_NETWORK_IDLE_TIME_2_5_MIN) &&
                         (network_idle_time <= FR_NETWORK_IDLE_TIME_2_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc05_cfg.decoding_correction >= FR_DECODING_CORRECTION_2_5_MIN) &&
                         (p_gtu_cfg->gtuc05_cfg.decoding_correction <= FR_DECODING_CORRECTION_2_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc05_cfg.delay_compensation_a <= FR_DELAY_COMPENSATION_CHANNEL_A_2_5_MAX,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc05_cfg.delay_compensation_b <= FR_DELAY_COMPENSATION_CHANNEL_B_2_5_MAX,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc06_cfg.max_drift >= FR_MAX_DRIFT_2_5_MIN) &&
                         (p_gtu_cfg->gtuc06_cfg.max_drift <= FR_MAX_DRIFT_2_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc07_cfg.static_slot_length >= FR_STATIC_SLOT_LENGTH_2_5_MIN) &&
                         (p_gtu_cfg->gtuc07_cfg.static_slot_length <= FR_STATIC_SLOT_LENGTH_2_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc08_cfg.number_minislots <= FR_NUMBER_MINISLOT_2_5_MAX,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc09_cfg.dynamic_slot_idle_phase <= FR_DYNAMIC_SLOT_IDLE_PHASE_2_5_MAX,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc10_cfg.rate_correction_out >= FR_RATE_CORRECTION_OUT_2_5_MIN) &&
                         (p_gtu_cfg->gtuc10_cfg.rate_correction_out <= FR_RATE_CORRECTION_OUT_2_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc10_cfg.offset_correction_out >= FR_OFFSET_CORRECTION_OUT_2_5_MIN) &&
                         (p_gtu_cfg->gtuc10_cfg.offset_correction_out <= FR_OFFSET_CORRECTION_OUT_2_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
    }
    else if (FR_BAUDRATE_5M == baudrate)
    {
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc01_cfg.micro_per_cycle >= FR_MICRO_PER_CYCLE_5_MIN) &&
                         (p_gtu_cfg->gtuc01_cfg.micro_per_cycle <= FR_MICRO_PER_CYCLE_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc02_cfg.macro_per_cycle >= FR_MACRO_PER_CYCLE_5_MIN) &&
                         (p_gtu_cfg->gtuc02_cfg.macro_per_cycle <= FR_MACRO_PER_CYCLE_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc03_cfg.macro_initial_offset_a >= FR_MACRO_INITIAL_OFFSET_CHANNEL_A_5_MIN) &&
                         (p_gtu_cfg->gtuc03_cfg.macro_initial_offset_a <= FR_MACRO_INITIAL_OFFSET_CHANNEL_A_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc03_cfg.macro_initial_offset_b >= FR_MACRO_INITIAL_OFFSET_CHANNEL_B_5_MIN) &&
                         (p_gtu_cfg->gtuc03_cfg.macro_initial_offset_b <= FR_MACRO_INITIAL_OFFSET_CHANNEL_B_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc03_cfg.micro_initial_offset_a <= FR_MICRO_INITIAL_OFFSET_CHANNEL_A_5_MAX,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc03_cfg.micro_initial_offset_b <= FR_MICRO_INITIAL_OFFSET_CHANNEL_B_5_MAX,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((network_idle_time >= FR_NETWORK_IDLE_TIME_5_MIN) &&
                         (network_idle_time <= FR_NETWORK_IDLE_TIME_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc05_cfg.decoding_correction >= FR_DECODING_CORRECTION_5_MIN) &&
                         (p_gtu_cfg->gtuc05_cfg.decoding_correction <= FR_DECODING_CORRECTION_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc05_cfg.delay_compensation_a <= FR_DELAY_COMPENSATION_CHANNEL_A_5_MAX,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc05_cfg.delay_compensation_b <= FR_DELAY_COMPENSATION_CHANNEL_B_5_MAX,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc06_cfg.max_drift >= FR_MAX_DRIFT_5_MIN) &&
                         (p_gtu_cfg->gtuc06_cfg.max_drift <= FR_MAX_DRIFT_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc07_cfg.static_slot_length >= FR_STATIC_SLOT_LENGTH_5_MIN) &&
                         (p_gtu_cfg->gtuc07_cfg.static_slot_length <= FR_STATIC_SLOT_LENGTH_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc08_cfg.number_minislots <= FR_NUMBER_MINISLOT_5_MAX, FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc09_cfg.dynamic_slot_idle_phase <= FR_DYNAMIC_SLOT_IDLE_PHASE_5_MAX,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc10_cfg.rate_correction_out >= FR_RATE_CORRECTION_OUT_5_MIN) &&
                         (p_gtu_cfg->gtuc10_cfg.rate_correction_out <= FR_RATE_CORRECTION_OUT_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc10_cfg.offset_correction_out >= FR_OFFSET_CORRECTION_OUT_5_MIN) &&
                         (p_gtu_cfg->gtuc10_cfg.offset_correction_out <= FR_OFFSET_CORRECTION_OUT_5_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
    }
    else                               /* FR_BAUDRATE_10M */
    {
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc01_cfg.micro_per_cycle >= FR_MICRO_PER_CYCLE_10_MIN) &&
                         (p_gtu_cfg->gtuc01_cfg.micro_per_cycle <= FR_MICRO_PER_CYCLE_10_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc02_cfg.macro_per_cycle >= FR_MACRO_PER_CYCLE_10_MIN) &&
                         (p_gtu_cfg->gtuc02_cfg.macro_per_cycle <= FR_MACRO_PER_CYCLE_10_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc03_cfg.macro_initial_offset_a >= FR_MACRO_INITIAL_OFFSET_CHANNEL_A_10_MIN) &&
                         (p_gtu_cfg->gtuc03_cfg.macro_initial_offset_a <= FR_MACRO_INITIAL_OFFSET_CHANNEL_A_10_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc03_cfg.macro_initial_offset_b >= FR_MACRO_INITIAL_OFFSET_CHANNEL_B_10_MIN) &&
                         (p_gtu_cfg->gtuc03_cfg.macro_initial_offset_b <= FR_MACRO_INITIAL_OFFSET_CHANNEL_B_10_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc03_cfg.micro_initial_offset_a <= FR_MICRO_INITIAL_OFFSET_CHANNEL_A_10_MAX,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc03_cfg.micro_initial_offset_b <= FR_MICRO_INITIAL_OFFSET_CHANNEL_B_10_MAX,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((network_idle_time >= FR_NETWORK_IDLE_TIME_10_MIN) &&
                         (network_idle_time <= FR_NETWORK_IDLE_TIME_10_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc05_cfg.decoding_correction >= FR_DECODING_CORRECTION_10_MIN) &&
                         (p_gtu_cfg->gtuc05_cfg.decoding_correction <= FR_DECODING_CORRECTION_10_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc05_cfg.delay_compensation_a <= FR_DELAY_COMPENSATION_CHANNEL_A_10_MAX,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc05_cfg.delay_compensation_b <= FR_DELAY_COMPENSATION_CHANNEL_B_10_MAX,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc06_cfg.max_drift >= FR_MAX_DRIFT_10_MIN) &&
                         (p_gtu_cfg->gtuc06_cfg.max_drift <= FR_MAX_DRIFT_10_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc07_cfg.static_slot_length >= FR_STATIC_SLOT_LENGTH_10_MIN) &&
                         (p_gtu_cfg->gtuc07_cfg.static_slot_length <= FR_STATIC_SLOT_LENGTH_10_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc08_cfg.number_minislots <= FR_NUMBER_MINISLOT_10_MAX, FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_gtu_cfg->gtuc09_cfg.dynamic_slot_idle_phase <= FR_DYNAMIC_SLOT_IDLE_PHASE_10_MAX,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc10_cfg.rate_correction_out >= FR_RATE_CORRECTION_OUT_10_MIN) &&
                         (p_gtu_cfg->gtuc10_cfg.rate_correction_out <= FR_RATE_CORRECTION_OUT_10_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((p_gtu_cfg->gtuc10_cfg.offset_correction_out >= FR_OFFSET_CORRECTION_OUT_10_MIN) &&
                         (p_gtu_cfg->gtuc10_cfg.offset_correction_out <= FR_OFFSET_CORRECTION_OUT_10_MAX),
                         FSP_ERR_INVALID_ARGUMENT);
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Check parameter configuration for absolute timer
 *
 * @param[in]   p_timer_cfg                 Pointer to FLEXRAY absolute timer configuration structure.
 *
 * @retval      FSP_SUCCESS                 Parameter valid.
 * @retval      FSP_ERR_INVALID_ARGUMENT    Parameter invalid.
 *******************************************************************************************************************/
static fsp_err_t r_fr_para_abs_timer_check (fr_abs_timer_cfg_t * p_timer_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    FSP_ERROR_RETURN(p_timer_cfg->cycle_code <= FR_TIMER_ABS_CYCLE_CODE_MAX, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(p_timer_cfg->macro_offset <= FR_TIMER_ABS_MACRO_OFFSET_MAX, FSP_ERR_INVALID_ARGUMENT);

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Check parameter configuration for relative timer
 *
 * @param[in]   p_timer_cfg                 Pointer to FLEXRAY relative timer configuration structure.
 *
 * @retval      FSP_SUCCESS                 Parameter valid.
 * @retval      FSP_ERR_INVALID_ARGUMENT    Parameter invalid.
 *******************************************************************************************************************/
static fsp_err_t r_fr_para_rel_timer_check (fr_rel_timer_cfg_t * p_timer_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    FSP_ERROR_RETURN(p_timer_cfg->macro_count <= FR_TIMER_REL_MACRO_OFFSET_MAX, FSP_ERR_INVALID_ARGUMENT);

    if (FR_TIMER_MODE_CONTINUOUS == p_timer_cfg->mode)
    {
        FSP_ERROR_RETURN(p_timer_cfg->macro_count >= FR_TIMER_REL_MACRO_OFFSET_MIN_CON, FSP_ERR_INVALID_ARGUMENT);
    }
    else                               /* FR_TIMER_MODE_SINGLE_SHOT */
    {
        FSP_ERROR_RETURN(p_timer_cfg->macro_count >= FR_TIMER_REL_MACRO_OFFSET_MIN_SINGLE, FSP_ERR_INVALID_ARGUMENT);
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Check configuration of wake up channel
 *
 * @param[in]   node_channel                Channels connected to the node
 * @param[in]   wakeup_channel      Channel used by the node to send wakeup pattern
 *
 * @retval      FSP_SUCCESS                 Parameter valid.
 * @retval      FSP_ERR_ABORTED             channel wakeup isn't suitable for node.
 *******************************************************************************************************************/
static fsp_err_t r_fr_para_wakeup_channel_check (fr_node_channel_t node_channel, fr_wakeup_channel_t wakeup_channel)
{
    bool valid_filter = false;

    switch (wakeup_channel)
    {
        case FR_WAKEUP_CHANNEL_A:
        {
            valid_filter = (FR_NODE_CHANNEL_AB == node_channel) || (FR_NODE_CHANNEL_A == node_channel);
            break;
        }

        case FR_WAKEUP_CHANNEL_B:
        {
            valid_filter = (FR_NODE_CHANNEL_AB == node_channel) || (FR_NODE_CHANNEL_B == node_channel);
            break;
        }

        default:
        {
            valid_filter = false;
            break;
        }
    }

    FSP_ERROR_RETURN(valid_filter, FSP_ERR_ABORTED);

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Check configuration of message buffer
 *
 * @param[in]   p_msg_ram_cfg               Pointer to FLEXRAY message buffer configuration structure.
 * @param[in]   number_static_slots         Number of static slots in the static segment.
 * @param[in]   payload_length_static       Payload length of a static frame (in double bytes).
 * @param[in]   node_channel                Channels connected to the node
 *
 * @retval      FSP_SUCCESS                 Parameter valid.
 * @retval      FSP_ERR_INVALID_ARGUMENT    Parameter invalid.
 * @retval      FSP_ERR_ABORTED             Direction Buffer is disabled / Channel filter isn't suitable for node.
 * @retval      FSP_ERR_RAM_OVERRUN         Message buffer is overrun.
 * @retval      FSP_ERR_OVERFLOW            Overflow hardware limitation.
 *******************************************************************************************************************/
static fsp_err_t r_fr_buff_config_check (fr_msg_ram_cfg_t * p_msg_ram_cfg, /* PRQA S 3673 # Advisory R-8.13 */
                                         uint16_t           number_static_slots,
                                         uint8_t            payload_length_static,
                                         fr_node_channel_t  node_channel)
{
    bool     exist_dynamic_buff     = false;
    uint8_t  count_receive_buff     = 0U;
    uint16_t data_pointer_fifo_last = (uint16_t) (FR_DATA_POINTER_MAX -
                                                  (uint16_t) (p_msg_ram_cfg->number_fifo_buff * /* PRQA S 4391 # DP_MSR_R-10.8 */
                                                              ((p_msg_ram_cfg->fifo_cfg.payload_length >> 1U) +
                                                               (p_msg_ram_cfg->fifo_cfg.payload_length & 1U))));
    uint32_t size_message_ram_usage =
        ((uint32_t) p_msg_ram_cfg->number_static_dynamic_buff + (uint32_t) p_msg_ram_cfg->number_fifo_buff) *
        4U;
    bool valid_filter;

    for (uint8_t buff_idx = 0U; buff_idx < p_msg_ram_cfg->number_static_dynamic_buff; buff_idx++)
    {
        /* Confirmation cycle code filter */
        FSP_ERROR_RETURN(p_msg_ram_cfg->p_static_dynamic_header[buff_idx].cycle_code <= FR_FRAME_CYCLE_CODE_MAX,
                         FSP_ERR_INVALID_ARGUMENT);

        /* Confirmation frame id */
        FSP_ERROR_RETURN(p_msg_ram_cfg->p_static_dynamic_header[buff_idx].frame_id <= FR_FRAME_ID_MAX,
                         FSP_ERR_INVALID_ARGUMENT);

        /* Dynamic segment */
        if (p_msg_ram_cfg->p_static_dynamic_header[buff_idx].frame_id > number_static_slots)
        {
            exist_dynamic_buff = true;

            /* Confirmation channel filter */
            FSP_ERROR_RETURN(p_msg_ram_cfg->p_static_dynamic_header[buff_idx].channel_filter != FR_CHANNEL_FILTER_AB,
                             FSP_ERR_INVALID_ARGUMENT);

            /* Confirmation payload length data */
            FSP_ERROR_RETURN(
                p_msg_ram_cfg->p_static_dynamic_header[buff_idx].payload_length <= FR_MSG_BUFF_SIZE_DOUBLE_BYTE,
                FSP_ERR_OVERFLOW);
        }
        else                           /* Static segment */
        {
            /* Confirmation payload length data */
            FSP_ERROR_RETURN(p_msg_ram_cfg->p_static_dynamic_header[buff_idx].payload_length == payload_length_static,
                             FSP_ERR_INVALID_ARGUMENT);

            /* Confirmation direction of static buffers in Static and Dynamic Buffer */
            if (true == exist_dynamic_buff)
            {
                FSP_ERROR_RETURN(!((FR_SEC_BUFF_STATIC_FIFO_LOCK_LIMIT_TX == p_msg_ram_cfg->sec_buff) &&
                                   (FR_BUFFER_DIRECTION_TRANSMIT ==
                                    p_msg_ram_cfg->p_static_dynamic_header[buff_idx].buffer_direction)),
                                 FSP_ERR_ABORTED);
                FSP_ERROR_RETURN(!((FR_SEC_BUFF_ALL_LOCK_LIMIT_TX == p_msg_ram_cfg->sec_buff) &&
                                   (FR_BUFFER_DIRECTION_TRANSMIT ==
                                    p_msg_ram_cfg->p_static_dynamic_header[buff_idx].buffer_direction)),
                                 FSP_ERR_ABORTED);
            }
        }

        /* Compare between channel filter of each buffer and channel which FR module connected */
        valid_filter = false;

        switch (p_msg_ram_cfg->p_static_dynamic_header[buff_idx].channel_filter)
        {
            case FR_CHANNEL_FILTER_A:
            {
                valid_filter = (FR_NODE_CHANNEL_AB == node_channel) || (FR_NODE_CHANNEL_A == node_channel);
                break;
            }

            case FR_CHANNEL_FILTER_B:
            {
                valid_filter = (FR_NODE_CHANNEL_AB == node_channel) || (FR_NODE_CHANNEL_B == node_channel);
                break;
            }

            case FR_CHANNEL_FILTER_AB:
            {
                valid_filter = (FR_NODE_CHANNEL_AB == node_channel);
                break;
            }

            case FR_CHANNEL_FILTER_NONE_OP:
            {
                valid_filter = true;
                break;
            }

            default:
            {
                valid_filter = false;
                break;
            }
        }

        FSP_ERROR_RETURN(valid_filter, FSP_ERR_ABORTED);

        /* Count receive buffers */
        if (FR_BUFFER_DIRECTION_RECEIVE == p_msg_ram_cfg->p_static_dynamic_header[buff_idx].buffer_direction)
        {
            count_receive_buff++;
        }

        /* Confirmation data pointer for static and dynamic buffers */
        if (0U == buff_idx)
        {
            FSP_ERROR_RETURN((uint32_t) p_msg_ram_cfg->p_static_dynamic_header[buff_idx].data_pointer >=
                             (4U * (uint32_t) p_msg_ram_cfg->number_static_dynamic_buff),
                             FSP_ERR_RAM_OVERRUN);
        }
        else
        {
            FSP_ERROR_RETURN(p_msg_ram_cfg->p_static_dynamic_header[buff_idx].data_pointer >= /* PRQA S 4391 # DP_MSR_R-10.8 */
                             (p_msg_ram_cfg->p_static_dynamic_header[buff_idx - 1U].data_pointer +
                              (uint16_t) (p_msg_ram_cfg->p_static_dynamic_header[buff_idx - 1U].payload_length >> 1U) +
                              (uint16_t) (p_msg_ram_cfg->p_static_dynamic_header[buff_idx - 1U].payload_length & 1U)),
                             FSP_ERR_RAM_OVERRUN);
        }

        /* Calculate size of message ram usage */
        size_message_ram_usage = size_message_ram_usage +
                                 (uint32_t) (p_msg_ram_cfg->p_static_dynamic_header[buff_idx].payload_length << 1U); /* PRQA S 4391 # DP_MSR_R-10.8 */
    }

    /* Calculate size of message ram usage */
    size_message_ram_usage = size_message_ram_usage +
                             ((uint32_t) p_msg_ram_cfg->number_fifo_buff *
                              ((uint32_t) p_msg_ram_cfg->fifo_cfg.payload_length << 1U));

    FSP_ERROR_RETURN(count_receive_buff > 0U, FSP_ERR_INVALID_ARGUMENT);

    /* Confirmation data pointer for FIFO buffers */
    FSP_ERROR_RETURN(data_pointer_fifo_last >= /* PRQA S 4391 # DP_MSR_R-10.8 */
                     (p_msg_ram_cfg->p_static_dynamic_header[p_msg_ram_cfg->number_static_dynamic_buff -
                                                             1U].data_pointer +
                      (uint16_t) (p_msg_ram_cfg->p_static_dynamic_header[p_msg_ram_cfg->number_static_dynamic_buff -
                                                                         1U].
                                  payload_length
                                  >>
                                  1U) +
                      (uint16_t) (p_msg_ram_cfg->p_static_dynamic_header[p_msg_ram_cfg->number_static_dynamic_buff -
                                                                         1U].
                                  payload_length
                                  &
                                  1U)),
                     FSP_ERR_RAM_OVERRUN);

    /* Confirmation size of message ram usage */
    FSP_ERROR_RETURN(size_message_ram_usage <= FR_MSG_RAM_SIZE_BYTE, FSP_ERR_OVERFLOW);

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Check sync frame configuration for message buffer.
 *
 * @param[in]   p_msg_ram_cfg               Pointer to FLEXRAY message buffer configuration structure.
 * @param[in]   node_channel                Channels connected to the node.
 *
 * @retval      FSP_SUCCESS                 Parameter valid.
 * @retval      FSP_ERR_INVALID_ARGUMENT    Parameter invalid.
 *******************************************************************************************************************/
static fsp_err_t r_fr_message_buff_sync_frame_check (fr_msg_ram_cfg_t * p_msg_ram_cfg, fr_node_channel_t node_channel) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Confirmation direction of buffer 0 */
    FSP_ERROR_RETURN(FR_BUFFER_DIRECTION_TRANSMIT == p_msg_ram_cfg->p_static_dynamic_header[0].buffer_direction,
                     FSP_ERR_INVALID_ARGUMENT);

    /* Confirmation channel filter of buffer 0 */
    FSP_ERROR_RETURN(FR_CHANNEL_FILTER_NONE_OP != p_msg_ram_cfg->p_static_dynamic_header[0].channel_filter,
                     FSP_ERR_INVALID_ARGUMENT);

    if (FR_SYNC_FRAME_PAYLOAD_DUAL == p_msg_ram_cfg->sync_frame_payload)
    {
        /* Confirmation channel connected of node configuration */
        FSP_ERROR_RETURN(FR_NODE_CHANNEL_AB == node_channel, FSP_ERR_INVALID_ARGUMENT);

        /* Confirmation direction of buffer 1 */
        FSP_ERROR_RETURN(FR_BUFFER_DIRECTION_TRANSMIT == p_msg_ram_cfg->p_static_dynamic_header[1].buffer_direction,
                         FSP_ERR_INVALID_ARGUMENT);

        /* Confirmation channel filter of buffer 1 */
        FSP_ERROR_RETURN(FR_CHANNEL_FILTER_NONE_OP != p_msg_ram_cfg->p_static_dynamic_header[1].channel_filter,
                         FSP_ERR_INVALID_ARGUMENT);

        /* Confirmation channel filter of buffer 1 and buffer 0 must be configured same */
        FSP_ERROR_RETURN(
            p_msg_ram_cfg->p_static_dynamic_header[0].channel_filter != p_msg_ram_cfg->p_static_dynamic_header[1].channel_filter,
            FSP_ERR_INVALID_ARGUMENT);

        /* Confirmation channel filter of buffer 1 and buffer 0 mustn't be configured FR_CHANNEL_FILTER_AB */
        FSP_ERROR_RETURN(FR_CHANNEL_FILTER_AB != p_msg_ram_cfg->p_static_dynamic_header[0].channel_filter,
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(FR_CHANNEL_FILTER_AB != p_msg_ram_cfg->p_static_dynamic_header[1].channel_filter,
                         FSP_ERR_INVALID_ARGUMENT);

        /* Confirmation frame id of buffer 1 and buffer 0 must be configured same */
        FSP_ERROR_RETURN(
            p_msg_ram_cfg->p_static_dynamic_header[0].frame_id == p_msg_ram_cfg->p_static_dynamic_header[1].frame_id,
            FSP_ERR_INVALID_ARGUMENT);
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Check FIFO configuration parameters.
 *
 * @param[in]   p_fifo_cfg                  Pointer to FLEXRAY FIFO buffer configuration structure.
 * @param[in]   enable_crit_int             Critical interrupt enable flag.
 *
 * @retval      FSP_SUCCESS                 FIFO configuration is valid.
 * @retval      FSP_ERR_INVALID_ARGUMENT    FIFO configuration contains invalid parameters.
 * @retval      FSP_ERR_ABORTED             FIFO configuration conflicts with critical interrupt setting.
 *******************************************************************************************************************/
static fsp_err_t r_fr_fifo_config_check (fr_fifo_cfg_t * p_fifo_cfg, bool enable_crit_int) /* PRQA S 3673 # Advisory R-8.13 */
{
    FSP_ERROR_RETURN(p_fifo_cfg->cycle_code <= FR_FRAME_CYCLE_CODE_MAX, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(p_fifo_cfg->frame_id <= FR_FRAME_ID_MAX, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(p_fifo_cfg->frame_id_mask <= FR_FIFO_FRAME_ID_MASK_MAX, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(p_fifo_cfg->payload_length <= FR_FRAME_PAYLOAD_LENGTH_MAX, FSP_ERR_INVALID_ARGUMENT);

    if (true == enable_crit_int)
    {
        FSP_ERROR_RETURN(p_fifo_cfg->critical_level <= FR_FIFO_CRITICAL_LEVEL_IT_MAX, FSP_ERR_ABORTED);
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Check message buffer direction against frame header configuration.
 *
 * @param[in]   p_frame_header      Pointer to FLEXRAY frame header control structure.
 * @param[in]   buffer_direction    Type of message buffer is TX/RX.
 *
 * @retval      FSP_SUCCESS         Parameter valid.
 * @retval      FSP_ERR_ABORTED     Parameter abort.
 *******************************************************************************************************************/
static fsp_err_t r_fr_buffer_direction_check (fr_frame_header_t const * p_frame_header,
                                              fr_buffer_direction_t     buffer_direction)
{
    FSP_ERROR_RETURN(p_frame_header->buffer_direction == buffer_direction, FSP_ERR_ABORTED);

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Check parameter for configuration of input transfer.
 *
 * @param[in]   p_input_transfer_cfg        Pointer to FLEXRAY specific input transfer configuration structure
 *
 * @retval      FSP_SUCCESS                 Parameters are valid.
 * @retval      FSP_ERR_OVERFLOW            Parameter value exceeds hardware limitations.
 * @retval      FSP_ERR_ASSERTION           A required pointer was NULL.
 *****************************************************************************************************************/
static fsp_err_t r_fr_input_transfer_config_check (fr_input_transfer_cfg_t const * p_input_transfer_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    FSP_ERROR_RETURN(true == p_input_transfer_cfg->enable, FSP_SUCCESS);
    FSP_ERROR_RETURN(p_input_transfer_cfg->number_entry_queue_table <= FR_NUMBER_INPUT_QUEUE_TABLE_MAX,
                     FSP_ERR_OVERFLOW);

    FSP_ASSERT(p_input_transfer_cfg->p_pointer_table);
    FSP_ASSERT(p_input_transfer_cfg->p_transfer_str);
    FSP_ASSERT(p_input_transfer_cfg->p_data_section);

    for (uint8_t queue_table_idx = 0U;
         queue_table_idx < p_input_transfer_cfg->number_entry_queue_table;
         queue_table_idx++)
    {
        FSP_ASSERT(p_input_transfer_cfg->p_transfer_str[queue_table_idx].p_data_section);
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Check parameter for configuration of output transfer.
 *
 * @param[in]   p_output_transfer_cfg   Pointer to FLEXRAY specific output transfer configuration structure.
 * @param[in]   number_fifo_buff        Number of FIFO buffer configuration.
 *
 * @retval      FSP_SUCCESS             Parameters are valid.
 * @retval      FSP_ERR_OVERFLOW        Parameter value exceeds hardware limitations.
 * @retval      FSP_ERR_ABORTED         Parameter abort.
 * @retval      FSP_ERR_ASSERTION       A required pointer was NULL.
 *****************************************************************************************************************/
static fsp_err_t r_fr_output_transfer_config_check (fr_output_transfer_cfg_t const * p_output_transfer_cfg,
                                                    uint8_t                          number_fifo_buff)
{
    FSP_ERROR_RETURN(true == p_output_transfer_cfg->enable, FSP_SUCCESS);

    FSP_ERROR_RETURN(p_output_transfer_cfg->number_entry_fifo_table <= FR_NUMBER_FIFO_TABLE_MAX, FSP_ERR_OVERFLOW);
    FSP_ERROR_RETURN(((p_output_transfer_cfg->number_entry_fifo_table > 0U) && (number_fifo_buff > 0U)) ||
                     (0U == number_fifo_buff),
                     FSP_ERR_ABORTED);

    FSP_ASSERT(p_output_transfer_cfg->p_pointer_table);

    if (p_output_transfer_cfg->number_entry_fifo_table > 0U)
    {
        FSP_ASSERT(p_output_transfer_cfg->p_fifo_pointer_table);
    }

    return FSP_SUCCESS;
}

#endif

/***************************************************************************************************************//**
 * Enable the FlexRay module for operation
 *
 * @param[in]   p_ctrl              Pointer to FLEXRAY instance control block
 **********************************************************************************************************************/
static void r_fr_operation_enable (fr_instance_ctrl_t * p_ctrl)      /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Check if CC Operation status is disable */
    if (0U == (p_ctrl->p_fr_reg->FROS & R_FLXA0_FROS_OS_Msk))        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Reset OEP bit in FROC register to set OE bit is unprotected */
        p_ctrl->p_fr_reg->FROC_b.OEP = 0U;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Set OE bit to set FlexRay module as Operation Enabled */
        p_ctrl->p_fr_reg->FROC_b.OE = 1U;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_fr_reg->FROS_b.OS, 1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Set OEP bit in FROC register to set OE bit is protected */
        p_ctrl->p_fr_reg->FROC_b.OEP = 1U;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/***************************************************************************************************************//**
 * Disable the FlexRay module for operation
 *
 * @param[in]   p_ctrl              Pointer to FLEXRAY instance control block
 **********************************************************************************************************************/
static void r_fr_operation_disable (fr_instance_ctrl_t * p_ctrl)               /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Check if CC Operation status is enable */
    if (R_FLXA0_FROS_OS_Msk == (p_ctrl->p_fr_reg->FROS & R_FLXA0_FROS_OS_Msk)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Reset OEP bit in FROC register to set OE bit is unprotected */
        p_ctrl->p_fr_reg->FROC_b.OEP = 0U;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Set OE bit to set FlexRay module as Operation Disabled */
        p_ctrl->p_fr_reg->FROC_b.OE = 0U;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_fr_reg->FROS_b.OS, 0U);           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Set OEP bit in FROC register to set OE bit is protected */
        p_ctrl->p_fr_reg->FROC_b.OEP = 1U;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/***************************************************************************************************************//**
 * Write command to change mode operation
 *
 * @param[in]   p_ctrl                      Pointer to FLEXRAY instance control block
 * @param[in]   chi_cmd                     CHI Command
 *
 * @retval      FSP_SUCCESS                 Write command successful.
 * @retval      FSP_ERR_CMD_NOT_ACCEPTED    Write command unsuccessful.
 **********************************************************************************************************************/
static fsp_err_t r_fr_chi_cmd_write (fr_instance_ctrl_t * p_ctrl, const uint32_t chi_cmd) /* PRQA S 3673 # Advisory R-8.13 */
{
    volatile uint32_t data_reg = 0U;

    /* Check whether POC is busy and FLXAnFRSUCC1.CMD locked or not */
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_fr_reg->FRSUCC1_b.PBSY, 0U);                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check CHI Command */
    FSP_ERROR_RETURN((uint32_t) FR_CHI_CMD_NOT_ACCEPTED != chi_cmd, FSP_ERR_CMD_NOT_ACCEPTED); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    /* Writing into FlexRay SUC Configuration Register */
    data_reg = p_ctrl->p_fr_reg->FRSUCC1;                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    data_reg = (data_reg & FR_FRSUCC1_CMD_RESET_MASK) | chi_cmd;
    p_ctrl->p_fr_reg->FRSUCC1 = data_reg;                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Get status of POC
 *
 * @param[in]   p_ctrl      Pointer to FLEXRAY instance control block
 *
 * @retval                  Status POC
 **********************************************************************************************************************/
static uint32_t r_fr_poc_status_get (fr_instance_ctrl_t * p_ctrl) /* PRQA S 3673, 1710 # Advisory R-8.13, Advisory D-4.5 */
{
    volatile uint32_t data_reg = 0U;

    /* Read POC status from FlexRay CC Status Vector Register */
    data_reg = p_ctrl->p_fr_reg->FRCCSV & R_FLXA0_FRCCSV_POCS_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return data_reg;
}

/***************************************************************************************************************//**
 * Change CC State to CONFIG_STATE
 *
 * @param[in]   p_ctrl                      Pointer to FLEXRAY instance control block
 *
 * @retval      FSP_SUCCESS                 Change CC state successful.
 * @retval      FSP_ERR_CMD_NOT_ACCEPTED    Change CC state unsuccessful.
 **********************************************************************************************************************/
static fsp_err_t r_fr_cc_to_config_state_switch (fr_instance_ctrl_t * p_ctrl)
{
    fsp_err_t         err       = FSP_SUCCESS;
    volatile uint32_t state_poc = 0U;

    state_poc = r_fr_poc_status_get(p_ctrl);

    if (state_poc != FR_POC_CONFIG_STATE)
    {
/* PRQA S 3415 ++ # DP_MSR_R-13.5_UC1 */
        /* Check whether POC is in NORMAL_ACTIVE, NORMAL_PASSIVE, WAKEUP or STARTUP States. */
        if ((FR_POC_NORMAL_ACTIVE_STATE == state_poc) || (FR_POC_NORMAL_PASSIVE_STATE == state_poc) ||
            (FR_POC_WAKEUP_STATE == (state_poc & FR_POC_WAKEUP_STATE)) ||
            (FR_POC_STARTUP_STATE == (state_poc & FR_POC_STARTUP_STATE)))
        {
/* PRQA S 3415 -- */
            /* Command READY: NORMAL_ACTIVE, NORMAL_PASSIVE, WAKEUP, STARTUP to READY state */
            err = r_fr_chi_cmd_write(p_ctrl, (uint32_t) FR_CHI_CMD_READY);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
        }
        /* Check if CC is in HALT state */
        else if (FR_POC_HALT_STATE == state_poc)
        {
            /* Command CONFIG: HALT to DEFAULT_CONFIG State */
            err = r_fr_chi_cmd_write(p_ctrl, (uint32_t) FR_CHI_CMD_CONFIG);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
        }
        else
        {
            /* Do nothing. */
        }

        /* Command CONFIG: DEFAULT_CONFIG to CONFIG State */
        err = r_fr_chi_cmd_write(p_ctrl, (uint32_t) FR_CHI_CMD_CONFIG);
    }

    return err;
}

/***************************************************************************************************************//**
 * Configuration parameter for CC.
 *
 * @param[in]   p_ctrl      Pointer to FLEXRAY instance control block
 * @param[in]   p_cc_cfg    Pointer to FLEXRAY configuration cc control structure
 **********************************************************************************************************************/
static void r_fr_communication_controller_init (fr_instance_ctrl_t * p_ctrl, fr_cc_cfg_t * const p_cc_cfg)
{
    /* Writing into FlexRay SUC Configuration Register 2 (FRSUCC2) */
    /* Configure the listen timeout parameters for startup and wakeup phases */
    p_ctrl->p_fr_reg->FRSUCC2 =        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                (((p_cc_cfg->succ2_cfg.listen_timeout << R_FLXA0_FRSUCC2_LT_Pos) &
                                  R_FLXA0_FRSUCC2_LT_Msk) |
                                 (((uint32_t) p_cc_cfg->succ2_cfg.listen_noise << R_FLXA0_FRSUCC2_LTN_Pos) &
                                  R_FLXA0_FRSUCC2_LTN_Msk));

    /* Writing into FlexRay SUC Configuration Register 3 (FRSUCC3) */
    /* Configure the clock correction failure thresholds for POC state transitions */
    p_ctrl->p_fr_reg->FRSUCC3 =        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((((uint32_t) p_cc_cfg->succ3_cfg.max_without_clock_correction_passive <<
                                   R_FLXA0_FRSUCC3_WCP_Pos) &
                                  R_FLXA0_FRSUCC3_WCP_Msk) |
                                 (((uint32_t) p_cc_cfg->succ3_cfg.max_without_clock_correction_fatal <<
                                   R_FLXA0_FRSUCC3_WCF_Pos) &
                                  R_FLXA0_FRSUCC3_WCF_Msk));

    /* Writing into FlexRay NEM Configuration Register (FRNEMC) */
    /* Configure the Network Management vector length for the cluster */
    p_ctrl->p_fr_reg->FRNEMC = p_cc_cfg->nm_vector_length & R_FLXA0_FRNEMC_NML_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Writing into FlexRay PRT Configuration Register 1 (FRPRTC1)
     * Writing into FlexRay PRT Configuration Register 2 (FRPRTC2) */

    /* 1. Configure the Transmission Start Sequence (TSS) length
     * 2. Configure the Collision Avoidance Symbol (CAS) acceptance window upper limit
     * 3. Configure the strobe point position for sampling
     * 4. Configure the FlexRay communication baudrate
     * 5. Configure the wakeup symbol reception and detection parameters
     * 6. Configure the wakeup symbol and pattern transmission parameters */
    if (FR_STROBE_POSITION_5 != p_cc_cfg->prtc1_cfg.strobe_position)
    {
        p_cc_cfg->prtc1_cfg.strobe_position = FR_STROBE_POSITION_5;
    }

    p_ctrl->p_fr_reg->FRPRTC1 =        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((((uint32_t) p_cc_cfg->prtc1_cfg.tss_transmitter << R_FLXA0_FRPRTC1_TSST_Pos) &
                                  R_FLXA0_FRPRTC1_TSST_Msk) |
                                 (((uint32_t) p_cc_cfg->prtc1_cfg.cas_rx_low_max << R_FLXA0_FRPRTC1_CASM_Pos) &
                                  R_FLXA0_FRPRTC1_CASM_Msk) |
                                 (((uint32_t) p_cc_cfg->prtc1_cfg.strobe_position << R_FLXA0_FRPRTC1_SPP_Pos) &
                                  R_FLXA0_FRPRTC1_SPP_Msk) |
                                 (((uint32_t) p_cc_cfg->prtc1_cfg.baudrate << R_FLXA0_FRPRTC1_BRP_Pos) &
                                  R_FLXA0_FRPRTC1_BRP_Msk) |
                                 (((uint32_t) p_cc_cfg->prtc1_cfg.wakeup_symbol_rx_window << R_FLXA0_FRPRTC1_RXW_Pos) &
                                  R_FLXA0_FRPRTC1_RXW_Msk) |
                                 (((uint32_t) p_cc_cfg->prtc1_cfg.wakeup_pattern << R_FLXA0_FRPRTC1_RWP_Pos) &
                                  R_FLXA0_FRPRTC1_RWP_Msk));

    p_ctrl->p_fr_reg->FRPRTC2 =        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((((uint32_t) p_cc_cfg->prtc2_cfg.wakeup_symbol_rx_idle << R_FLXA0_FRPRTC2_RXI_Pos) &
                                  R_FLXA0_FRPRTC2_RXI_Msk) |
                                 (((uint32_t) p_cc_cfg->prtc2_cfg.wakeup_symbol_rx_low << R_FLXA0_FRPRTC2_RXL_Pos) &
                                  R_FLXA0_FRPRTC2_RXL_Msk) |
                                 (((uint32_t) p_cc_cfg->prtc2_cfg.wakeup_symbol_tx_idle << R_FLXA0_FRPRTC2_TXI_Pos) &
                                  R_FLXA0_FRPRTC2_TXI_Msk) |
                                 (((uint32_t) p_cc_cfg->prtc2_cfg.wakeup_symbol_tx_low << R_FLXA0_FRPRTC2_TXL_Pos) &
                                  R_FLXA0_FRPRTC2_TXL_Msk));

    /* Writing into FlexRay MHD Configuration Register (FRMHDC) */
    /* Configure the static segment and dynamic segment transmission parameters */
    p_ctrl->p_fr_reg->FRMHDC =         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                               ((((uint32_t) p_cc_cfg->mhdc_cfg.payload_length_static << R_FLXA0_FRMHDC_SFDL_Pos) &
                                 R_FLXA0_FRMHDC_SFDL_Msk) |
                                (((uint32_t) p_cc_cfg->mhdc_cfg.latest_tx << R_FLXA0_FRMHDC_SLT_Pos) &
                                 R_FLXA0_FRMHDC_SLT_Msk));

    /* Writing into FlexRay GTU Configuration Register */
    r_fr_gtu_init(p_ctrl, &p_cc_cfg->gtu_cfg);

    /* Writing into FlexRay SUC Configuration Register 1 (FRSUCC1) */

    /* 1. Configuration Transmit frames for coldstart node or non-coldstart node
     * 2. Configuration number of times coldstart node permitted to attempt to start the cluster
     * 3. Configure the Communication Controller state transition from passive to active
     * 4. Configure the wakeup channel for sending wakeup pattern
     * 5. Configure the transmission slot mode for the node
     * 6. Configure the Communication Controller behavior on clock synchronization errors
     * 7. Configure the channels enabled for Media Access Test Symbol (MTS) transmission
     * 8. Configure the channels to which the node is connected */
    p_ctrl->p_fr_reg->FRSUCC1 |=       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                 ((((uint32_t) (p_cc_cfg->succ1_cfg.key_slot_used_for_startup ? 1U : 0U) <<
                                    R_FLXA0_FRSUCC1_TXST_Pos) &
                                   R_FLXA0_FRSUCC1_TXST_Msk) |
                                  (((uint32_t) (p_cc_cfg->succ1_cfg.key_slot_used_for_sync ? 1U : 0U) <<
                                    R_FLXA0_FRSUCC1_TXSY_Pos) &
                                   R_FLXA0_FRSUCC1_TXSY_Msk) |
                                  (((uint32_t) p_cc_cfg->succ1_cfg.coldstart_attempts << R_FLXA0_FRSUCC1_CSA_Pos) &
                                   R_FLXA0_FRSUCC1_CSA_Msk) |
                                  (((uint32_t) p_cc_cfg->succ1_cfg.allow_passive_to_active << R_FLXA0_FRSUCC1_PTA_Pos) &
                                   R_FLXA0_FRSUCC1_PTA_Msk) |
                                  (((uint32_t) p_cc_cfg->succ1_cfg.wakeup_channel << R_FLXA0_FRSUCC1_WUCS_Pos) &
                                   R_FLXA0_FRSUCC1_WUCS_Msk) |
                                  (((uint32_t) p_cc_cfg->succ1_cfg.transmission_slot_mode << R_FLXA0_FRSUCC1_TSM_Pos) &
                                   R_FLXA0_FRSUCC1_TSM_Msk) |
                                  (((uint32_t) (p_cc_cfg->succ1_cfg.allow_halt_due_to_clock ? 1U : 0U) <<
                                    R_FLXA0_FRSUCC1_HCSE_Pos) &
                                   R_FLXA0_FRSUCC1_HCSE_Msk) |
                                  (((uint32_t) (p_cc_cfg->succ1_cfg.channel_a_symbol_transmitted ? 1U : 0U) <<
                                    R_FLXA0_FRSUCC1_MTSA_Pos) &
                                   R_FLXA0_FRSUCC1_MTSA_Msk) |
                                  (((uint32_t) (p_cc_cfg->succ1_cfg.channel_b_symbol_transmitted ? 1U : 0U) <<
                                    R_FLXA0_FRSUCC1_MTSB_Pos) &
                                   R_FLXA0_FRSUCC1_MTSB_Msk) |
                                  ((uint32_t) p_cc_cfg->succ1_cfg.node_channel << R_FLXA0_FRSUCC1_CCHA_Pos));
}

/***************************************************************************************************************//**
 * Configure the FlexRay global timing parameters
 *
 * @param[in]   p_ctrl      Pointer to FLEXRAY instance control block
 * @param[in]   p_gtu_cfg   Pointer to FLEXRAY global timing configuration structure
 ******************************************************************************************************************/
static void r_fr_gtu_init (fr_instance_ctrl_t * p_ctrl, fr_gtu_cfg_t * p_gtu_cfg)                   /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Configure the FlexRay communication cycle duration in microticks */
    p_ctrl->p_fr_reg->FRGTUC1 = (p_gtu_cfg->gtuc01_cfg.micro_per_cycle << R_FLXA0_FRGTUC1_UT_Pos) & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                R_FLXA0_FRGTUC1_UT_Msk;

    /* 1. Configure the FlexRay communication cycle duration in macroticks
     * 2. Configure the maximum number of sync frames in the cluster */
    p_ctrl->p_fr_reg->FRGTUC2 =                                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((((uint32_t) p_gtu_cfg->gtuc02_cfg.macro_per_cycle << R_FLXA0_FRGTUC2_MPC_Pos) &
                                  R_FLXA0_FRGTUC2_MPC_Msk) |
                                 (((uint32_t) p_gtu_cfg->gtuc02_cfg.max_sync_frame << R_FLXA0_FRGTUC2_SNM_Pos) &
                                  R_FLXA0_FRGTUC2_SNM_Msk));

    /* Configure the initial offset for Channel A - Channel B transmission timing */
    p_ctrl->p_fr_reg->FRGTUC3 =        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((((uint32_t) p_gtu_cfg->gtuc03_cfg.micro_initial_offset_a <<
                                   R_FLXA0_FRGTUC3_UIOA_Pos) &
                                  R_FLXA0_FRGTUC3_UIOA_Msk) |
                                 (((uint32_t) p_gtu_cfg->gtuc03_cfg.macro_initial_offset_a <<
                                   R_FLXA0_FRGTUC3_MIOA_Pos) &
                                  R_FLXA0_FRGTUC3_MIOA_Msk) |
                                 (((uint32_t) p_gtu_cfg->gtuc03_cfg.micro_initial_offset_b <<
                                   R_FLXA0_FRGTUC3_UIOB_Pos) &
                                  R_FLXA0_FRGTUC3_UIOB_Msk) |
                                 (((uint32_t) p_gtu_cfg->gtuc03_cfg.macro_initial_offset_b <<
                                   R_FLXA0_FRGTUC3_MIOB_Pos) &
                                  R_FLXA0_FRGTUC3_MIOB_Msk));

    /* 1. Configure the network idle time at communication cycle start
     * 2. Configure the offset correction start point in the NIT */
    p_ctrl->p_fr_reg->FRGTUC4 =        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((((uint32_t) p_gtu_cfg->gtuc04_cfg.network_idle_time_start <<
                                   R_FLXA0_FRGTUC4_NIT_Pos) &
                                  R_FLXA0_FRGTUC4_NIT_Msk) |
                                 (((uint32_t) p_gtu_cfg->gtuc04_cfg.offset_correction_start <<
                                   R_FLXA0_FRGTUC4_OCS_Pos) &
                                  R_FLXA0_FRGTUC4_OCS_Msk));

    /* 1. Configure the reception delay compensation for Channel A - Channel B
     * 2. Configure the decoding correction for time reference point calculation
     * 3. Configure the clock synchronization drift parameters
     * 4. Configure the accepted startup range for clock deviation during integration */
    p_ctrl->p_fr_reg->FRGTUC5 =        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((((uint32_t) p_gtu_cfg->gtuc05_cfg.delay_compensation_a << R_FLXA0_FRGTUC5_DCA_Pos) &
                                  R_FLXA0_FRGTUC5_DCA_Msk) |
                                 (((uint32_t) p_gtu_cfg->gtuc05_cfg.delay_compensation_b << R_FLXA0_FRGTUC5_DCB_Pos) &
                                  R_FLXA0_FRGTUC5_DCB_Msk) |
                                 (((uint32_t) p_gtu_cfg->gtuc05_cfg.decoding_correction << R_FLXA0_FRGTUC5_DEC_Pos) &
                                  R_FLXA0_FRGTUC5_DEC_Msk) |
                                 (((uint32_t) p_gtu_cfg->gtuc05_cfg.cluster_drift_damping << R_FLXA0_FRGTUC5_CDD_Pos) &
                                  R_FLXA0_FRGTUC5_CDD_Msk));
    p_ctrl->p_fr_reg->FRGTUC6 =        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((((uint32_t) p_gtu_cfg->gtuc06_cfg.max_drift << R_FLXA0_FRGTUC6_MOD_Pos) &
                                  R_FLXA0_FRGTUC6_MOD_Msk) |
                                 (((uint32_t) p_gtu_cfg->gtuc06_cfg.accepted_startup_range << R_FLXA0_FRGTUC6_ASR_Pos) &
                                  R_FLXA0_FRGTUC6_ASR_Msk));

    /* Configure the static segment parameters */
    p_ctrl->p_fr_reg->FRGTUC7 =        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((((uint32_t) p_gtu_cfg->gtuc07_cfg.static_slot_length << R_FLXA0_FRGTUC7_SSL_Pos) &
                                  R_FLXA0_FRGTUC7_SSL_Msk) |
                                 (((uint32_t) p_gtu_cfg->gtuc07_cfg.number_static_slots << R_FLXA0_FRGTUC7_NSS_Pos) &
                                  R_FLXA0_FRGTUC7_NSS_Msk));

    /* 1. Configure the dynamic segment parameters
     * 2. Configure the action point offsets for static and dynamic segment */
    p_ctrl->p_fr_reg->FRGTUC8 =        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((((uint32_t) p_gtu_cfg->gtuc08_cfg.minislot_length << R_FLXA0_FRGTUC8_MSL_Pos) &
                                  R_FLXA0_FRGTUC8_MSL_Msk) |
                                 (((uint32_t) p_gtu_cfg->gtuc08_cfg.number_minislots << R_FLXA0_FRGTUC8_NMS_Pos) &
                                  R_FLXA0_FRGTUC8_NMS_Msk));
    p_ctrl->p_fr_reg->FRGTUC9 =        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((((uint32_t) p_gtu_cfg->gtuc09_cfg.dynamic_slot_idle_phase <<
                                   R_FLXA0_FRGTUC9_DSI_Pos) &
                                  R_FLXA0_FRGTUC9_DSI_Msk) |
                                 (((uint32_t) p_gtu_cfg->gtuc09_cfg.static_action_point << R_FLXA0_FRGTUC9_APO_Pos) &
                                  R_FLXA0_FRGTUC9_APO_Msk) |
                                 (((uint32_t) p_gtu_cfg->gtuc09_cfg.dynamic_action_point << R_FLXA0_FRGTUC9_MAPO_Pos) &
                                  R_FLXA0_FRGTUC9_MAPO_Msk));

    /* Configure the maximum permissible correction values for clock synchronization */
    p_ctrl->p_fr_reg->FRGTUC10 =       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                 ((((uint32_t) p_gtu_cfg->gtuc10_cfg.offset_correction_out <<
                                    R_FLXA0_FRGTUC10_MOC_Pos) &
                                   R_FLXA0_FRGTUC10_MOC_Msk) |
                                  (((uint32_t) p_gtu_cfg->gtuc10_cfg.rate_correction_out << R_FLXA0_FRGTUC10_MRC_Pos) &
                                   R_FLXA0_FRGTUC10_MRC_Msk));

    /* 1. Configure the external clock correction control settings
     * 2. Configure the external clock correction values requested by host */
    p_ctrl->p_fr_reg->FRGTUC11 =       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                 ((((uint32_t) p_gtu_cfg->gtuc11_cfg.external_offset << R_FLXA0_FRGTUC11_EOCC_Pos) &
                                   R_FLXA0_FRGTUC11_EOCC_Msk) |
                                  (((uint32_t) p_gtu_cfg->gtuc11_cfg.external_rate << R_FLXA0_FRGTUC11_ERCC_Pos) &
                                   R_FLXA0_FRGTUC11_ERCC_Msk) |
                                  (((uint32_t) p_gtu_cfg->gtuc11_cfg.external_offset_correction <<
                                    R_FLXA0_FRGTUC11_EOC_Pos) &
                                   R_FLXA0_FRGTUC11_EOC_Msk) |
                                  (((uint32_t) p_gtu_cfg->gtuc11_cfg.external_rate_correction <<
                                    R_FLXA0_FRGTUC11_ERC_Pos) &
                                   R_FLXA0_FRGTUC11_ERC_Msk));
}

/***************************************************************************************************************//**
 * Configure the FlexRay message RAM and header of message buffer
 *
 * @param[in]   p_fr_reg                Pointer to FLEXRAY base register for this unit
 * @param[in]   p_msg_ram_cfg           Pointer to FLEXRAY message RAM configuration structure
 * @param[in]   sec_buff                Configuration Secure Buffer
 * @param[in]   number_static_slots     Number of static slots in the static segment
 *****************************************************************************************************************/
static fsp_err_t r_fr_buff_cfg (volatile R_FLXA0_Type * p_fr_reg,
                                fr_msg_ram_cfg_t      * p_msg_ram_cfg, /* PRQA S 3673 # Advisory R-8.13 */
                                fr_sec_buff_t           sec_buff,
                                uint16_t                number_static_slots)
{
    uint8_t   first_dyn_buff    = FR_MSG_BUFF_NOT_ASSIGN_AREA;
    uint8_t   fifo_msg_num      = FR_MSG_BUFF_NOT_ASSIGN_AREA;
    uint16_t  data_pointer_fifo = 0U;
    fsp_err_t err               = FSP_SUCCESS;

    /* Get first dynamic buffer and cfg message number */
    r_fr_first_dyn_buff_msg_cfg_get(&first_dyn_buff,
                                    p_msg_ram_cfg->p_static_dynamic_header,
                                    number_static_slots,
                                    p_msg_ram_cfg->number_static_dynamic_buff);
    err = r_fr_sec_buff_check(p_msg_ram_cfg->p_static_dynamic_header,
                              first_dyn_buff,
                              sec_buff,
                              p_msg_ram_cfg->number_static_dynamic_buff);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    /* Configuration FIFO Buffer */
    if (p_msg_ram_cfg->number_fifo_buff > 0U)
    {
        fifo_msg_num = p_msg_ram_cfg->number_static_dynamic_buff;

        p_fr_reg->FRFRF =              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                          ((((uint32_t) p_msg_ram_cfg->fifo_cfg.channel_filter << R_FLXA0_FRFRF_CH_Pos) &
                            R_FLXA0_FRFRF_CH_Msk) |
                           (((uint32_t) p_msg_ram_cfg->fifo_cfg.frame_id << R_FLXA0_FRFRF_FID_Pos) &
                            R_FLXA0_FRFRF_FID_Msk) |
                           (((uint32_t) p_msg_ram_cfg->fifo_cfg.cycle_code << R_FLXA0_FRFRF_CYF_Pos) &
                            R_FLXA0_FRFRF_CYF_Msk) |
                           (((uint32_t) (p_msg_ram_cfg->fifo_cfg.reject_static_segment ? 1U : 0U) <<
                             R_FLXA0_FRFRF_RSS_Pos) &
                            R_FLXA0_FRFRF_RSS_Msk) |
                           (((uint32_t) (p_msg_ram_cfg->fifo_cfg.reject_null_frame ? 1U : 0U) <<
                             R_FLXA0_FRFRF_RNF_Pos) &
                            R_FLXA0_FRFRF_RNF_Msk));

        p_fr_reg->FRFRFM =             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                           (((uint32_t) p_msg_ram_cfg->fifo_cfg.frame_id_mask << R_FLXA0_FRFRFM_MFID_Pos) &
                            R_FLXA0_FRFRFM_MFID_Msk);

        p_fr_reg->FRFCL =              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                          (((uint32_t) p_msg_ram_cfg->fifo_cfg.critical_level << R_FLXA0_FRFCL_CL_Pos) &
                           R_FLXA0_FRFCL_CL_Msk);
    }

    p_fr_reg->FRMRC = ((((uint32_t) first_dyn_buff << R_FLXA0_FRMRC_FDB_Pos) & R_FLXA0_FRMRC_FDB_Msk) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                       (((uint32_t) fifo_msg_num << R_FLXA0_FRMRC_FFB_Pos) & R_FLXA0_FRMRC_FFB_Msk) |
                       (((uint32_t) ((uint32_t) p_msg_ram_cfg->number_static_dynamic_buff +
                                     (uint32_t) p_msg_ram_cfg->number_fifo_buff - 1U) <<
                         R_FLXA0_FRMRC_LCB_Pos) & R_FLXA0_FRMRC_LCB_Msk) |
                       (((uint32_t) p_msg_ram_cfg->sec_buff << R_FLXA0_FRMRC_SEC_Pos) & R_FLXA0_FRMRC_SEC_Msk) |
                       (((uint32_t) p_msg_ram_cfg->sync_frame_payload << R_FLXA0_FRMRC_SPLM_Pos) &
                        R_FLXA0_FRMRC_SPLM_Msk));

    for (uint8_t buff_idx = 0U; buff_idx < p_msg_ram_cfg->number_static_dynamic_buff; buff_idx++)
    {
        /* cfg header */
        r_fr_sta_dyn_header_cfg(p_fr_reg, &p_msg_ram_cfg->p_static_dynamic_header[buff_idx]);
    }

    /* Configuration Header Buffer of Message Buffer FIFO */
    if (p_msg_ram_cfg->number_fifo_buff > 0U)
    {
        data_pointer_fifo =
            (uint16_t) (FR_DATA_POINTER_MAX - ((uint32_t) p_msg_ram_cfg->fifo_cfg.payload_length >> 1U) -
                        ((uint32_t) p_msg_ram_cfg->fifo_cfg.payload_length & 1U));
        r_fr_fifo_header_cfg(p_fr_reg, data_pointer_fifo, p_msg_ram_cfg->fifo_cfg.payload_length, fifo_msg_num);

        for (uint8_t fifo_idx = 1U; fifo_idx < p_msg_ram_cfg->number_fifo_buff; fifo_idx++)
        {
            fifo_msg_num++;
            data_pointer_fifo =
                (uint16_t) (data_pointer_fifo - ((uint32_t) p_msg_ram_cfg->fifo_cfg.payload_length >> 1U) -
                            ((uint32_t) p_msg_ram_cfg->fifo_cfg.payload_length & 1U));

            /* cfg header */
            r_fr_fifo_header_cfg(p_fr_reg, data_pointer_fifo, p_msg_ram_cfg->fifo_cfg.payload_length, fifo_msg_num);
        }
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Configure message buffer number and get first dynamic buffer index.
 *
 * @param[out]  p_first_dyn_buff            Pointer to store the first dynamic buffer index.
 * @param[in]   p_frame_header              Pointer to array of FLEXRAY frame header structures.
 * @param[in]   number_static_slots         Number of static slots in the FLEXRAY cycle.
 * @param[in]   number_sta_dyn_buff         Total number of static and dynamic buffers.
 *******************************************************************************************************************/
static void r_fr_first_dyn_buff_msg_cfg_get (uint8_t           * p_first_dyn_buff,
                                             fr_frame_header_t * p_frame_header,
                                             uint16_t            number_static_slots,
                                             uint8_t             number_sta_dyn_buff)
{
    for (uint8_t buff_idx = 0U; buff_idx < number_sta_dyn_buff; buff_idx++)
    {
        /* cfg message number */
        p_frame_header[buff_idx].msg_buffer = buff_idx;

        /* Get first dynamic buffer */
        if ((p_frame_header[buff_idx].frame_id > number_static_slots) &&
            (*p_first_dyn_buff > p_frame_header[buff_idx].msg_buffer))
        {
            *p_first_dyn_buff = p_frame_header[buff_idx].msg_buffer;
        }
    }
}

/***************************************************************************************************************//**
 * Check secure buffer configuration for dynamic message buffers.
 *
 * @param[in]   p_frame_header              Pointer to array of FLEXRAY frame header structures.
 * @param[in]   index_1st_dyn_buff          Index of the first dynamic buffer.
 * @param[in]   sec_buff                    Secure buffer configuration.
 * @param[in]   number_sta_dyn_buff         Total number of static and dynamic buffers.
 *
 * @retval      FSP_SUCCESS                 Parameter valid.
 * @retval      FSP_ERR_ABORTED             Dynamic buffer direction is not configured as transmit.
 *******************************************************************************************************************/
static fsp_err_t r_fr_sec_buff_check (fr_frame_header_t * p_frame_header, /* PRQA S 3673 # Advisory R-8.13 */
                                      uint8_t             index_1st_dyn_buff,
                                      fr_sec_buff_t       sec_buff,
                                      uint8_t             number_sta_dyn_buff)
{
    if ((FR_SEC_BUFF_STATIC_FIFO_LOCK_LIMIT_TX == sec_buff) || (FR_SEC_BUFF_ALL_LOCK_LIMIT_TX == sec_buff))
    {
        for (uint8_t buff_idx = index_1st_dyn_buff; buff_idx < number_sta_dyn_buff; buff_idx++)
        {
            FSP_ERROR_RETURN(FR_BUFFER_DIRECTION_RECEIVE == p_frame_header[buff_idx].buffer_direction, FSP_ERR_ABORTED); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
        }
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Configuration Static and Dynamic Header Partition.
 *
 * @param[in]   p_fr_reg                Pointer to FLEXRAY base register for this unit
 * @param[in]   p_frame_header          Pointer to FLEXRAY frame header control structure
 *****************************************************************************************************************/
static void r_fr_sta_dyn_header_cfg (volatile R_FLXA0_Type * p_fr_reg, fr_frame_header_t * p_frame_header)
{
    p_fr_reg->FRWRHS1 = ((((uint32_t) p_frame_header->frame_id << R_FLXA0_FRWRHS1_FID_Pos) & R_FLXA0_FRWRHS1_FID_Msk) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                         (((uint32_t) p_frame_header->cycle_code << R_FLXA0_FRWRHS1_CYC_Pos) &
                          R_FLXA0_FRWRHS1_CYC_Msk) |
                         (((uint32_t) p_frame_header->channel_filter << R_FLXA0_FRWRHS1_CH_Pos) &
                          R_FLXA0_FRWRHS1_CH_Msk) |
                         (((uint32_t) (p_frame_header->ppit ? 1U : 0U) << R_FLXA0_FRWRHS1_PPIT_Pos) &
                          R_FLXA0_FRWRHS1_PPIT_Msk) |
                         (((uint32_t) p_frame_header->transmission_mode << R_FLXA0_FRWRHS1_TXM_Pos) &
                          R_FLXA0_FRWRHS1_TXM_Msk) |
                         (((uint32_t) p_frame_header->buffer_direction << R_FLXA0_FRWRHS1_CFG_Pos) &
                          R_FLXA0_FRWRHS1_CFG_Msk) |
                         (((uint32_t) (p_frame_header->msg_buffer_interrupt ? 1U : 0U) << R_FLXA0_FRWRHS1_MBI_Pos) &
                          R_FLXA0_FRWRHS1_MBI_Msk));

    /* Calculate header CRC */
    if (FR_BUFFER_DIRECTION_TRANSMIT == p_frame_header->buffer_direction)
    {
        p_frame_header->header_crc = r_fr_calculate_header_crc(p_fr_reg, p_frame_header);
    }
    else
    {
        p_frame_header->header_crc = 0U;
    }

    p_fr_reg->FRWRHS2 =                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        ((((uint32_t) p_frame_header->payload_length << R_FLXA0_FRWRHS2_PLC_Pos) &
                          R_FLXA0_FRWRHS2_PLC_Msk) |
                         (((uint32_t) p_frame_header->header_crc << R_FLXA0_FRWRHS2_CRC_Pos) &
                          R_FLXA0_FRWRHS2_CRC_Msk));

    /* Data point setting */
    p_fr_reg->FRWRHS3 = p_frame_header->data_pointer & R_FLXA0_FRWRHS3_DP_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Ensure nothing is pending */
    FSP_HARDWARE_REGISTER_WAIT(p_fr_reg->FRIBCR_b.IBSYH, 0U);                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Load Header Section Host */
    p_fr_reg->FRIBCM = (uint32_t) R_FLXA0_FRIBCM_LHSH_Msk;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get the value of the message buffer configure and load the value in the FRIBCR register */
    p_fr_reg->FRIBCR = p_frame_header->msg_buffer & R_FLXA0_FRIBCR_IBRH_Msk;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait for completion on host registers */
    FSP_HARDWARE_REGISTER_WAIT(p_fr_reg->FRIBCR_b.IBSYH, 0U);                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait for completion on shadow registers */
    FSP_HARDWARE_REGISTER_WAIT(p_fr_reg->FRIBCR_b.IBSYS, 0U);                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/***************************************************************************************************************//**
 * Configuration FIFO Header Partition.
 *
 * @param[in]   p_fr_reg            Pointer to FLEXRAY base register for this unit
 * @param[in]   data_pointer        Pointer to the first 32-bit word of the data section .
 * @param[in]   payload_length      Length of data section of buffer.
 * @param[in]   msg_buffer          Number message buffer.
 *****************************************************************************************************************/
static void r_fr_fifo_header_cfg (volatile R_FLXA0_Type * p_fr_reg,
                                  uint16_t                data_pointer,
                                  uint8_t                 payload_length,
                                  uint8_t                 msg_buffer)
{
    p_fr_reg->FRWRHS1 = 0U;                                                                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_fr_reg->FRWRHS2 = ((((uint32_t) payload_length << R_FLXA0_FRWRHS2_PLC_Pos) & R_FLXA0_FRWRHS2_PLC_Msk) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                         ((0U << R_FLXA0_FRWRHS2_CRC_Pos) & R_FLXA0_FRWRHS2_CRC_Msk));

    /* Data point setting */
    p_fr_reg->FRWRHS3 = data_pointer & R_FLXA0_FRWRHS3_DP_Msk;                                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Ensure nothing is pending */
    FSP_HARDWARE_REGISTER_WAIT(p_fr_reg->FRIBCR_b.IBSYH, 0U);                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Load Header Section Host */
    p_fr_reg->FRIBCM = (uint32_t) R_FLXA0_FRIBCM_LHSH_Msk;                                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get the value of the message buffer configure and load the value in the FRIBCR register */
    p_fr_reg->FRIBCR = msg_buffer & R_FLXA0_FRIBCR_IBRH_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait for completion on host registers */
    FSP_HARDWARE_REGISTER_WAIT(p_fr_reg->FRIBCR_b.IBSYH, 0U);                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait for completion on shadow registers */
    FSP_HARDWARE_REGISTER_WAIT(p_fr_reg->FRIBCR_b.IBSYS, 0U);                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/***************************************************************************************************************//**
 * Calculation header CRC value.
 *
 * @param[in]   p_fr_reg                Pointer to FLEXRAY base register for this unit
 * @param[in]   p_frame_header          Pointer to FLEXRAY frame header control structure
 *
 * @retval                              Value Calculate Header CRC
 *****************************************************************************************************************/
static uint16_t r_fr_calculate_header_crc (volatile R_FLXA0_Type * p_fr_reg,                                  /* PRQA S 3673 # Advisory R-8.13 */
                                           fr_frame_header_t     * p_frame_header)                            /* PRQA S 3673 # Advisory R-8.13 */
{
    uint32_t header_crc_value     = 0U;
    uint32_t sync_bit             = 0U;
    uint32_t startup_bit          = 0U;
    uint32_t header_crc_reg_value = (uint32_t) FR_HCRC_REG;
    uint8_t  header_length        = FR_HEADER_LENGTH;
    uint8_t  payload_length       = p_frame_header->payload_length;
    uint8_t  crc_next             = 0U;

    /* Sync Frame for cold start node */
    if ((uint32_t) FR_SYNC_FRAME_PAYLOAD_SINGLE == p_fr_reg->FRMRC_b.SPLM) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        if (0U == p_frame_header->msg_buffer)
        {
            sync_bit    = 1U;
            startup_bit = 1U;
        }
    }
    else                               /* FR_SYNC_FRAME_PAYLOAD_DUAL */
    {
        if ((0U == p_frame_header->msg_buffer) || (1U == p_frame_header->msg_buffer))
        {
            sync_bit    = 1U;
            startup_bit = 1U;
        }
    }

    /* Calculate the header value for the frame */
    header_crc_value = (sync_bit << FR_SYNC_BIT_SHIFT);
    header_crc_value = header_crc_value | (startup_bit << FR_STARTUP_BIT_SHIFT);
    header_crc_value = header_crc_value | ((uint32_t) p_frame_header->frame_id << FR_FRAME_ID_SHIFT);
    header_crc_value = header_crc_value | payload_length;

    header_crc_value = header_crc_value << FR_HEADER_SHIFT;

    /* Calculate the header CRC value for the frame */
    while (header_length > 0U)
    {
        header_crc_value = header_crc_value << FR_HEADER_DATA_SHIFT;
        if (0U != ((header_crc_value ^ header_crc_reg_value) & FR_HEADER_DATA_MASK))
        {
            crc_next = 1U;
        }
        else
        {
            crc_next = 0U;
        }

        header_crc_reg_value = header_crc_reg_value << FR_CRC_REG_DATA_SHIFT;

        if (1U == crc_next)
        {
            header_crc_reg_value = header_crc_reg_value ^ FR_CRC_POLYNOMIAL;
        }

        header_length = header_length - 1U;
    }

    header_crc_reg_value = header_crc_reg_value >> FR_HCRC_REG_SHIFT;

    return (uint16_t) header_crc_reg_value;
}

/***************************************************************************************************************//**
 * Load header section for message buffer transmission
 *
 * @param[in]   p_fr_reg            Pointer to FLEXRAY base register for this unit
 * @param[in]   p_frame_header      Pointer to FLEXRAY frame header control structure
 *****************************************************************************************************************/
static void r_fr_header_section_transmit (volatile R_FLXA0_Type * p_fr_reg, fr_frame_header_t * p_frame_header)         /* PRQA S 3673 # Advisory R-8.13 */
{
    p_fr_reg->FRWRHS1 = ((((uint32_t) p_frame_header->frame_id << R_FLXA0_FRWRHS1_FID_Pos) & R_FLXA0_FRWRHS1_FID_Msk) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                         (((uint32_t) p_frame_header->cycle_code << R_FLXA0_FRWRHS1_CYC_Pos) &
                          R_FLXA0_FRWRHS1_CYC_Msk) |
                         (((uint32_t) p_frame_header->channel_filter << R_FLXA0_FRWRHS1_CH_Pos) &
                          R_FLXA0_FRWRHS1_CH_Msk) |
                         (((uint32_t) (p_frame_header->ppit ? 1U : 0U) << R_FLXA0_FRWRHS1_PPIT_Pos) &
                          R_FLXA0_FRWRHS1_PPIT_Msk) |
                         (((uint32_t) p_frame_header->transmission_mode << R_FLXA0_FRWRHS1_TXM_Pos) &
                          R_FLXA0_FRWRHS1_TXM_Msk) |
                         (((uint32_t) p_frame_header->buffer_direction << R_FLXA0_FRWRHS1_CFG_Pos) &
                          R_FLXA0_FRWRHS1_CFG_Msk) |
                         (((uint32_t) (p_frame_header->msg_buffer_interrupt ? 1U : 0U) << R_FLXA0_FRWRHS1_MBI_Pos) &
                          R_FLXA0_FRWRHS1_MBI_Msk));

    p_fr_reg->FRWRHS2 =                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        ((((uint32_t) p_frame_header->payload_length << R_FLXA0_FRWRHS2_PLC_Pos) &
                          R_FLXA0_FRWRHS2_PLC_Msk) |
                         (((uint32_t) p_frame_header->header_crc << R_FLXA0_FRWRHS2_CRC_Pos) &
                          R_FLXA0_FRWRHS2_CRC_Msk));

    /* Data point setting */
    p_fr_reg->FRWRHS3 = p_frame_header->data_pointer & R_FLXA0_FRWRHS3_DP_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Ensure nothing is pending */
    FSP_HARDWARE_REGISTER_WAIT(p_fr_reg->FRIBCR_b.IBSYH, 0U);                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Load Header Section Host */
    p_fr_reg->FRIBCM = (uint32_t) R_FLXA0_FRIBCM_LHSH_Msk;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get the value of the message buffer configure and load the value in the FRIBCR register */
    p_fr_reg->FRIBCR = p_frame_header->msg_buffer & R_FLXA0_FRIBCR_IBRH_Msk;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait for completion on host registers */
    FSP_HARDWARE_REGISTER_WAIT(p_fr_reg->FRIBCR_b.IBSYH, 0U);                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait for completion on shadow registers */
    FSP_HARDWARE_REGISTER_WAIT(p_fr_reg->FRIBCR_b.IBSYS, 0U);                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/***************************************************************************************************************//**
 * Configure data structure pointers for input transfer.
 *
 * @param[in,out]   p_input_transfer_cfg    Pointer to FLEXRAY input transfer configuration structure.
 * @param[in]       load_header             Enable/Disable load header.
 * @param[in]       index                   Index of the buffer to configure.
 *******************************************************************************************************************/
static void r_fr_data_struct_pointer_cfg (fr_input_transfer_cfg_t const * p_input_transfer_cfg,
                                          bool                            load_header,
                                          uint8_t                         index)
{
    /*
     * 1. Set value for bit load header
     *      - 0: Only load data section.
     *      - 1: Load header section + data section.
     * 2. Config value pointer input pointer table:
     *      - Load Header + Data: value is input data structure (data section + header section).
     *      - Load Data: value is input data section.
     */
    p_input_transfer_cfg->p_pointer_table[index].FRWRHS4_b.load_header_section = (load_header) ? 1U : 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_input_transfer_cfg->p_pointer_table[index].p_transfer_str =
        load_header ?
        (volatile void *) &p_input_transfer_cfg->p_transfer_str[index] :
        (volatile void *) &p_input_transfer_cfg->p_data_section[index];
}

/***************************************************************************************************************//**
 * Load data section when using input transfer.
 *
 * @param[in]       p_input_transfer_cfg    Pointer to FLEXRAY input transfer configuration structure.
 * @param[out]      p_info                  Pointer to store the retrieved input transfer information.
 * @param[in]       index                   Index of the buffer to retrieve information from.
 * @param[in]       byte_align              Byte alignment for data section and NMV.
 *******************************************************************************************************************/
static void r_fr_input_transfer_load_data (fr_input_transfer_cfg_t const * p_input_transfer_cfg,
                                           fr_infor_t                    * p_info,
                                           uint8_t                         index,
                                           fr_byte_align_t                 byte_align)
{
    uint8_t payload_length = p_input_transfer_cfg->p_transfer_str[index].FRWRHS2_b.payload_length; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint8_t data_length_32 = (uint8_t) (((uint32_t) payload_length + 1U) >> 1U);

    p_info->payload_length = payload_length;

    /*
     * 1. Add Padding pattern in case of an odd payload length (PLC = 1, 3, 5, so on).
     * 2. Copy data section for array transfer.
     */
    if ((payload_length & 1U) != 0U)
    {
        p_info->data[data_length_32 - 1U] =
            (FR_BYTE_ALIGN_LITTLE_ENDIAN == byte_align) ?
            (p_info->data[data_length_32 - 1U] & FR_FIRST_16_BIT_MASK) :
            (p_info->data[data_length_32 - 1U] & FR_LAST_16_BIT_MASK);
    }

    for (uint8_t data_idx = 0U; data_idx < data_length_32; data_idx++)
    {
        p_input_transfer_cfg->p_data_section[index].data[data_idx] = p_info->data[data_idx];
    }
}

/***************************************************************************************************************//**
 * Load data section for message buffer transmission
 *
 * @param[in]   p_ctrl              Pointer to FLEXRAY instance control block
 * @param[in]   message_buffer      Number of message buffer in message RAM
 *****************************************************************************************************************/
static void r_fr_data_section_transmit (fr_instance_ctrl_t * p_ctrl, uint8_t message_buffer) /* PRQA S 3673 # Advisory R-8.13 */
{
    volatile uint32_t data_reg = 0U;

    /* Ensure nothing is pending */
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_fr_reg->FRIBCR_b.IBSYH, 0U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Load Data Section Host */
    data_reg = (uint32_t) R_FLXA0_FRIBCM_STXRH_Msk;
    data_reg = data_reg | R_FLXA0_FRIBCM_LDSH_Msk;

    /* Write the value of the header into FlexRay Input Buffer Command Mask Register and mirror address */
    p_ctrl->p_fr_reg->FRIBCM = data_reg;                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Write the value of the header into FlexRay Input Buffer Command Request Register and mirror address */
    p_ctrl->p_fr_reg->FRIBCR_b.IBRH = message_buffer & R_FLXA0_FRIBCR_IBRH_Msk;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait for completion on host registers */
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_fr_reg->FRIBCR_b.IBSYH, 0U);                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/***************************************************************************************************************//**
 * Request data from receive message buffer
 *
 * @param[in]   p_ctrl              Pointer to FLEXRAY instance control block
 * @param[in]   message_buffer      Number of message buffer in message RAM
 *****************************************************************************************************************/
static void r_fr_output_buffer_req_send (fr_instance_ctrl_t * p_ctrl, uint8_t message_buffer) /* PRQA S 3673 # Advisory R-8.13 */
{
    volatile uint32_t data_reg = 0U;

    /* Selects Message Buffer to Shadow Buffer transfer */
    p_ctrl->p_fr_reg->FROBCM = FR_FROBCM_READ_MASK;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait if the Output Buffer is busy servicing the earlier request */
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_fr_reg->FROBCR_b.OBSYS, 0U);  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    data_reg                 = ((1UL << R_FLXA0_FROBCR_REQ_Pos) | (message_buffer & R_FLXA0_FROBCR_OBRS_Msk));
    p_ctrl->p_fr_reg->FROBCR = data_reg;                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait for completion on shadow registers */
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_fr_reg->FROBCR_b.OBSYS, 0U);  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    data_reg                 = ((1UL << R_FLXA0_FROBCR_VIEW_Pos) | (message_buffer & R_FLXA0_FROBCR_OBRS_Msk));
    p_ctrl->p_fr_reg->FROBCR = data_reg;                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/***************************************************************************************************************//**
 * Get output buffer information from FLEXRAY instance control.
 *
 * @param[in]       p_ctrl                  Pointer to FLEXRAY instance control structure.
 * @param[out]      p_info                  Pointer to store the retrieved output buffer information.
 * @param[in]       data_length_cfg         Configured data length of the output buffer in bytes.
 * @param[in]       byte_align              Byte alignment for data section and NMV.
 *******************************************************************************************************************/
static void r_fr_output_buffer_infor_get (fr_instance_ctrl_t * p_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                          fr_infor_t         * p_info,
                                          uint8_t              data_length_cfg,
                                          fr_byte_align_t      byte_align)
{
    uint8_t           data_length_32 = 0U;
    uint32_t          channel_val;
    volatile uint32_t data_reg = 0U;
    data_reg = p_ctrl->p_fr_reg->FRRDHS1;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_info->frame_id   = (uint16_t) ((data_reg & R_FLXA0_FRRDHS1_FID_Msk) >> R_FLXA0_FRRDHS1_FID_Pos);
    channel_val        = (data_reg & R_FLXA0_FRRDHS1_CH_Msk) >> R_FLXA0_FRRDHS1_CH_Pos;
    p_info->channel    = (fr_channel_filter_t) channel_val; /* PRQA S 4342 # Advisory R-10.5 */
    p_info->cycle_code = (uint8_t) ((data_reg & R_FLXA0_FRRDHS1_CYC_Msk) >> R_FLXA0_FRRDHS1_CYC_Pos);
    p_info->ppit       = (0U != ((data_reg & R_FLXA0_FRRDHS1_PPIT_Msk) >> R_FLXA0_FRRDHS1_PPIT_Pos));

    data_reg = p_ctrl->p_fr_reg->FRRDHS2;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_info->payload_length = (uint8_t) ((data_reg & R_FLXA0_FRRDHS2_PLR_Msk) >> R_FLXA0_FRRDHS2_PLR_Pos);
    p_info->header_crc     = (uint16_t) ((data_reg & R_FLXA0_FRRDHS2_CRC_Msk) >> R_FLXA0_FRRDHS2_CRC_Pos);

    if (p_info->payload_length < data_length_cfg)
    {
        data_length_32 = (uint8_t) (((uint32_t) p_info->payload_length + 1U) >> 1U);

        /* Read data section */
        for (uint8_t reg_idx = 0U; reg_idx < data_length_32; reg_idx++)
        {
            p_info->data[reg_idx] = p_ctrl->p_fr_reg->FRRDDS[reg_idx].FRRDDS; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        if (1U == (p_info->payload_length & 1U))
        {
            p_info->data[data_length_32 - 1U] =
                (FR_BYTE_ALIGN_LITTLE_ENDIAN == byte_align) ?
                (p_info->data[data_length_32 - 1U] & FR_FIRST_16_BIT_MASK) :
                (p_info->data[data_length_32 - 1U] & FR_LAST_16_BIT_MASK);
        }
    }
    else
    {
        data_length_32 = (uint8_t) ((data_length_cfg + 1U) >> 1U);

        /* Read data section */
        for (uint8_t reg_idx = 0U; reg_idx < data_length_32; reg_idx++)
        {
            p_info->data[reg_idx] = p_ctrl->p_fr_reg->FRRDDS[reg_idx].FRRDDS; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        if (1U == (data_length_cfg & 1U))
        {
            p_info->data[data_length_32 - 1U] =
                (FR_BYTE_ALIGN_LITTLE_ENDIAN == byte_align) ?
                (p_info->data[data_length_32 - 1U] & FR_FIRST_16_BIT_MASK) :
                (p_info->data[data_length_32 - 1U] & FR_LAST_16_BIT_MASK);
        }
    }
}

/***************************************************************************************************************//**
 * Get output transfer information from transfer header data structure.
 *
 * @param[out]      p_info                  Pointer to store the retrieved output transfer information.
 * @param[in]       p_transfer_str          Pointer to volatile FLEXRAY output transfer header data structure.
 * @param[in]       byte_align              Byte alignment for data section and NMV.
 *******************************************************************************************************************/
static inline void r_fr_output_transfer_infor_get (fr_infor_t                                * p_info,
                                                   volatile fr_output_transfer_header_data_t * p_transfer_str, /* PRQA S 3673 # Advisory R-8.13 */
                                                   fr_byte_align_t                             byte_align)
{
    uint8_t  data_length_32 = 0U;
    uint32_t channel_val;
    volatile fr_output_transfer_data_t * p_data_section;    /* PRQA S 3678 # Advisory R-8.13 */
    volatile uint32_t data_reg = 0U;

    data_reg = p_transfer_str->FRRDHS1;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_info->frame_id   = (uint16_t) ((data_reg & R_FLXA0_FRRDHS1_FID_Msk) >> R_FLXA0_FRRDHS1_FID_Pos);
    channel_val        = (data_reg & R_FLXA0_FRRDHS1_CH_Msk) >> R_FLXA0_FRRDHS1_CH_Pos;
    p_info->channel    = (fr_channel_filter_t) channel_val; /* PRQA S 4342 # Advisory R-10.5 */
    p_info->cycle_code = (uint8_t) ((data_reg & R_FLXA0_FRRDHS1_CYC_Msk) >> R_FLXA0_FRRDHS1_CYC_Pos);
    p_info->ppit       = (0U != ((data_reg & R_FLXA0_FRRDHS1_PPIT_Msk) >> R_FLXA0_FRRDHS1_PPIT_Pos));

    data_reg = p_transfer_str->FRRDHS2;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_info->payload_length = (uint8_t) ((data_reg & R_FLXA0_FRRDHS2_PLR_Msk) >> R_FLXA0_FRRDHS2_PLR_Pos);
    p_info->header_crc     = (uint16_t) ((data_reg & R_FLXA0_FRRDHS2_CRC_Msk) >> R_FLXA0_FRRDHS2_CRC_Pos);

    data_length_32 = (uint8_t) (((uint32_t) p_info->payload_length + 1U) >> 1U);

    p_data_section = p_transfer_str->p_data_section;

    /* Read data received */
    for (uint8_t data_idx = 0; data_idx < data_length_32; data_idx++)
    {
        p_info->data[data_idx] = p_data_section->data[data_idx];
    }

    if (1U == (p_info->payload_length & 1U))
    {
        p_info->data[data_length_32 - 1U] =
            (FR_BYTE_ALIGN_LITTLE_ENDIAN == byte_align) ?
            (p_info->data[data_length_32 - 1U] & FR_FIRST_16_BIT_MASK) :
            (p_info->data[data_length_32 - 1U] & FR_LAST_16_BIT_MASK);
    }
}

/***************************************************************************************************************//**
 * Configuration parameter for Absolute Timer.
 *
 * @param[in]   p_ctrl          Pointer to FLEXRAY instance control block
 * @param[in]   p_timer_cfg     Pointer to FLEXRAY absolute timer configuration structure
 *****************************************************************************************************************/
static void r_fr_abs_timer_cfg (fr_instance_ctrl_t * p_ctrl, fr_abs_timer_cfg_t * p_timer_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Timer 0 */
    if (FR_ABS_TIMER_0 == p_timer_cfg->timer)
    {
        p_ctrl->p_fr_reg->FRT0C =      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                  ((((uint32_t) p_timer_cfg->macro_offset << R_FLXA0_FRT0C_T0MO_Pos) &
                                    R_FLXA0_FRT0C_T0MO_Msk) |
                                   (((uint32_t) p_timer_cfg->cycle_code << R_FLXA0_FRT0C_T0CC_Pos) &
                                    R_FLXA0_FRT0C_T0CC_Msk) |
                                   (((uint32_t) p_timer_cfg->mode << R_FLXA0_FRT0C_T0MS_Pos) & R_FLXA0_FRT0C_T0MS_Msk));
    }
    else                               /* Timer 2 */
    {
        p_ctrl->p_fr_reg->FRT2C =      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                  ((((uint32_t) p_timer_cfg->macro_offset << R_FLXA0_FRT2C_T2MO_Pos) &
                                    R_FLXA0_FRT2C_T2MO_Msk) |
                                   (((uint32_t) p_timer_cfg->cycle_code << R_FLXA0_FRT2C_T2CC_Pos) &
                                    R_FLXA0_FRT2C_T2CC_Msk) |
                                   (((uint32_t) p_timer_cfg->mode << R_FLXA0_FRT2C_T2MS_Pos) & R_FLXA0_FRT2C_T2MS_Msk));
    }
}

/***************************************************************************************************************//**
 * Enable Absolute Timer.
 *
 * @param[in]   p_ctrl          Pointer to FLEXRAY instance control block.
 * @param[in]   p_timer_cfg     Pointer to FLEXRAY absolute timer configuration structure.
 *****************************************************************************************************************/
static void r_fr_abs_timer_enable (fr_instance_ctrl_t * p_ctrl, fr_abs_timer_cfg_t * p_timer_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Timer 0 */
    if (FR_ABS_TIMER_0 == p_timer_cfg->timer)
    {
        /* Enable IRQ timer */
        if (p_timer_cfg->use_timer_isr)
        {
            p_ctrl->p_fr_reg->FROC_b.T0IE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* Start absolute timer */
        p_ctrl->p_fr_reg->FRT0C_b.T0RC = 1U;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else                                        /* Timer 2 */
    {
        /* Enable IRQ timer */
        if (p_timer_cfg->use_timer_isr)
        {
            p_ctrl->p_fr_reg->FROC_b.T2IE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* Start absolute timer */
        p_ctrl->p_fr_reg->FRT2C_b.T2RC = 1U;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/***************************************************************************************************************//**
 * Disable Absolute Timer.
 *
 * @param[in]   p_ctrl          Pointer to FLEXRAY instance control block.
 * @param[in]   p_timer_cfg     Pointer to FLEXRAY absolute timer configuration structure.
 *****************************************************************************************************************/
static void r_fr_abs_timer_disable (fr_instance_ctrl_t * p_ctrl, fr_abs_timer_cfg_t * p_timer_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Timer 0 */
    if (FR_ABS_TIMER_0 == p_timer_cfg->timer)
    {
        p_ctrl->p_fr_reg->FROC_b.T0IE  = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ctrl->p_fr_reg->FRT0C_b.T0RC = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else                                     /* Timer 2 */
    {
        p_ctrl->p_fr_reg->FROC_b.T2IE  = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ctrl->p_fr_reg->FRT2C_b.T2RC = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/***************************************************************************************************************//**
 * Unlock driver to change to READY state.
 *
 * @param[in]   p_ctrl          Pointer to FLEXRAY instance control block.
 *****************************************************************************************************************/
static void r_fr_sequence_unlock (fr_instance_ctrl_t * p_ctrl)               /* PRQA S 3673 # Advisory R-8.13 */
{
    p_ctrl->p_fr_reg->FRLCK = (FR_FRLCK_KEY_FIRST & R_FLXA0_FRLCK_CLK_Msk);  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_fr_reg->FRLCK = (FR_FRLCK_KEY_SECOND & R_FLXA0_FRLCK_CLK_Msk); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/***************************************************************************************************************//**
 * Re-Configure the wakeup channel for the node
 *
 * @param[in]   p_ctrl                  Pointer to FLEXRAY instance control block
 * @param[in]   wakeup_channel          Wakeup channel configuration
 *
 * @retval      FSP_SUCCESS                 Re-configuration successful
 * @retval      FSP_ERR_CMD_NOT_ACCEPTED    Re-configuration unsuccessful
 *****************************************************************************************************************/
static fsp_err_t r_fr_wakeup_channel_re_cfg (fr_instance_ctrl_t * p_ctrl, fr_wakeup_channel_t wakeup_channel)
{
    fsp_err_t err = FSP_SUCCESS;

    err = r_fr_chi_cmd_write(p_ctrl, (uint32_t) FR_CHI_CMD_CONFIG);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);                    /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

    /* Re-cfg wake up channel */
    p_ctrl->p_fr_reg->FRSUCC1_b.WUCS = (uint32_t) wakeup_channel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Execute the unlock driver */
    r_fr_sequence_unlock(p_ctrl);

    /* Command READY: CONFIG to READY state */
    err = r_fr_chi_cmd_write(p_ctrl, (uint32_t) FR_CHI_CMD_READY);

    return err;
}

/***************************************************************************************************************//**
 * Configuration Input Queue Table
 *
 * @param[in]   p_pointer_table     Pointer to FLEXRAY input pointer table configuration structure
 * @param[in]   p_transfer_str      Pointer to FLEXRAY input transfer configuration structure
 * @param[in]   p_frame_header      Pointer to FLEXRAY frame header configuration structure
 *****************************************************************************************************************/
static inline void r_fr_entry_input_queue_table_cfg (volatile fr_input_pointer_table_t        * p_pointer_table,
                                                     volatile fr_input_transfer_header_data_t * p_transfer_str,
                                                     fr_frame_header_t                        * p_frame_header) /* PRQA S 3673 # Advisory R-8.13 */
{
    p_pointer_table->FRWRHS4 |=                                                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                ((((uint32_t) p_frame_header->msg_buffer << R_FLXA0_FRWRHS4_IMBNR_Pos) &
                                  R_FLXA0_FRWRHS4_IMBNR_Msk) |
                                 ((1UL << R_FLXA0_FRWRHS4_LDS_Pos) & R_FLXA0_FRWRHS4_LDS_Msk) |
                                 ((1UL << R_FLXA0_FRWRHS4_STR_Pos) & R_FLXA0_FRWRHS4_STR_Msk) |
                                 ((FR_DATA_SECTION_LENGTH_INPUT_TRANSFER << R_FLXA0_FRWRHS4_DSL_Pos) &
                                  R_FLXA0_FRWRHS4_DSL_Msk));

    p_transfer_str->FRWRHS1 =          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                              ((((uint32_t) p_frame_header->frame_id << R_FLXA0_FRWRHS1_FID_Pos) &
                                R_FLXA0_FRWRHS1_FID_Msk) |
                               (((uint32_t) p_frame_header->cycle_code << R_FLXA0_FRWRHS1_CYC_Pos) &
                                R_FLXA0_FRWRHS1_CYC_Msk) |
                               (((uint32_t) p_frame_header->channel_filter << R_FLXA0_FRWRHS1_CH_Pos) &
                                R_FLXA0_FRWRHS1_CH_Msk) |
                               (((uint32_t) (p_frame_header->ppit ? 1U : 0U) << R_FLXA0_FRWRHS1_PPIT_Pos) &
                                R_FLXA0_FRWRHS1_PPIT_Msk) |
                               (((uint32_t) p_frame_header->transmission_mode << R_FLXA0_FRWRHS1_TXM_Pos) &
                                R_FLXA0_FRWRHS1_TXM_Msk) |
                               (((uint32_t) p_frame_header->buffer_direction << R_FLXA0_FRWRHS1_CFG_Pos) &
                                R_FLXA0_FRWRHS1_CFG_Msk) |
                               (((uint32_t) (p_frame_header->msg_buffer_interrupt ? 1U : 0U) <<
                                 R_FLXA0_FRWRHS1_MBI_Pos) &
                                R_FLXA0_FRWRHS1_MBI_Msk));

    p_transfer_str->FRWRHS2 =          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                              ((((uint32_t) p_frame_header->payload_length << R_FLXA0_FRWRHS2_PLC_Pos) &
                                R_FLXA0_FRWRHS2_PLC_Msk) |
                               (((uint32_t) p_frame_header->header_crc << R_FLXA0_FRWRHS2_CRC_Pos) &
                                R_FLXA0_FRWRHS2_CRC_Msk));

    p_transfer_str->FRWRHS3 = p_frame_header->data_pointer & R_FLXA0_FRWRHS3_DP_Msk;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/***************************************************************************************************************//**
 * Configuration Input Queue Table
 *
 * @param[in]   p_ctrl              Pointer to FLEXRAY instance control block
 * @param[in]   p_extend            Pointer to FLEXRAY extend configuration structure
 *
 * @retval      FSP_SUCCESS         Configuration successful
 * @retval      FSP_ERR_ABORTED     Input Transfer is enabled
 *****************************************************************************************************************/
static fsp_err_t r_fr_input_queue_table_cfg (fr_instance_ctrl_t * p_ctrl, fr_extended_cfg_t const * p_extend) /* PRQA S 3673 # Advisory R-8.13 */
{
    uint8_t number_entry_queue_table = 0U;
    volatile fr_input_pointer_table_t        * p_pointer_table;
    volatile fr_input_transfer_header_data_t * p_transfer_str;
    fr_frame_header_t * p_frame_header;

    FSP_ERROR_RETURN(0U == p_ctrl->p_fr_reg->FRITS_b.ITS, FSP_ERR_ABORTED); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    for (uint8_t buff_idx = 0U; buff_idx < p_extend->p_msg_ram_cfg->number_static_dynamic_buff; buff_idx++)
    {
        p_frame_header = &p_ctrl->p_static_dynamic_header[buff_idx];

        /* Configuration Table Pointer and Data Structure Pointer */
        if ((true == p_frame_header->queue_table_enable) &&
            (FR_BUFFER_DIRECTION_TRANSMIT == p_frame_header->buffer_direction))
        {
            /* Check number of entry in queue table before writing */
            FSP_ERROR_RETURN(number_entry_queue_table < p_extend->input_transfer_cfg.number_entry_queue_table,
                             FSP_ERR_OVERFLOW);

            p_pointer_table = &p_ctrl->p_input_pointer_table[number_entry_queue_table];
            p_transfer_str  = &p_ctrl->p_input_transfer_str[number_entry_queue_table];

            r_fr_entry_input_queue_table_cfg(p_pointer_table, p_transfer_str, p_frame_header);

            number_entry_queue_table++;
        }
    }

    /* Check number of entry in queue table */
    if (p_extend->input_transfer_cfg.enable_user_transfer)
    {
        FSP_ERROR_RETURN(number_entry_queue_table == (p_extend->input_transfer_cfg.number_entry_queue_table - 1U),
                         FSP_ERR_ABORTED);
    }
    else
    {
        FSP_ERROR_RETURN(number_entry_queue_table == p_extend->input_transfer_cfg.number_entry_queue_table,
                         FSP_ERR_ABORTED);
    }

    /* Configuration number of entry in queue table */
    if (0U == number_entry_queue_table)
    {
        p_ctrl->p_fr_reg->FRITC_b.ITM = 0U;                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_ctrl->p_fr_reg->FRITC_b.ITM = ((uint32_t) number_entry_queue_table - 1U) & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                        (R_FLXA0_FRITC_ITM_Msk >> R_FLXA0_FRITC_ITM_Pos);
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Activation the Input transfer
 *
 * @param[in]   p_ctrl                  Pointer to FLEXRAY instance control block
 * @param[in]   p_input_transfer_cfg    Pointer to FLEXRAY specific input transfer configuration structure
 *****************************************************************************************************************/
static void r_fr_input_transfer_activate (fr_instance_ctrl_t            * p_ctrl,               /* PRQA S 3673 # Advisory R-8.13 */
                                          fr_input_transfer_cfg_t const * p_input_transfer_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    volatile uint32_t data_reg = 0U;

    /* Configuration Input Pointer Table Base Address */
    p_ctrl->p_fr_reg->FRIBA = (uint32_t) p_input_transfer_cfg->p_pointer_table;                             /* PRQA S 0330,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_fr_reg->FRIBCR_b.IBSYS, 0U);                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check for Input queue run request */
    data_reg = p_ctrl->p_fr_reg->FRITS;                                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    if (R_FLXA0_FRITS_IQH_Msk == (data_reg & R_FLXA0_FRITS_IQH_Msk))
    {
        p_ctrl->p_fr_reg->FRITC_b.IQHR = 0U;                                                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /*  Initialize the put and get index pointers */
    p_ctrl->p_fr_reg->FRITC_b.ITE = 1U;                                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_fr_reg->FRITS_b.ITS, 1U);                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/***************************************************************************************************************//**
 * Configuration Output Transfer
 *
 * @param[in]   p_ctrl              Pointer to FLEXRAY instance control block
 * @param[in]   p_extend            Pointer to FLEXRAY extend configuration structure
 *
 * @retval      FSP_SUCCESS         Configuration successful
 * @retval      FSP_ERR_ABORTED     Output Transfer is enabled
 *****************************************************************************************************************/
static fsp_err_t r_fr_output_transfer_cfg (fr_instance_ctrl_t * p_ctrl, fr_extended_cfg_t const * p_extend) /* PRQA S 3673 # Advisory R-8.13 */
{
    FSP_ERROR_RETURN(0U == p_ctrl->p_fr_reg->FROTS_b.OTS, FSP_ERR_ABORTED);                                 /* PRQA S 3432,0662 # DP_MSR_R-20.7_UC1, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configuration Output Pointer Table Base Address */
    p_ctrl->p_fr_reg->FROBA = (uint32_t) p_extend->output_transfer_cfg.p_pointer_table;                     /* PRQA S 0330,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (p_extend->output_transfer_cfg.number_entry_fifo_table > 0U)
    {
        /* Configuration FIFO Pointer Table Base Address */
        p_ctrl->p_fr_reg->FRFBA = (uint32_t) p_extend->output_transfer_cfg.p_fifo_pointer_table;                  /* PRQA S 0330,0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Configuration number of entry in FIFO table */
        p_ctrl->p_fr_reg->FROTC_b.FTM = ((uint32_t) p_extend->output_transfer_cfg.number_entry_fifo_table - 1U) & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                        (R_FLXA0_FROTC_FTM_Msk >> R_FLXA0_FROTC_FTM_Pos);
    }

    return FSP_SUCCESS;
}

/***************************************************************************************************************//**
 * Activation the Output transfer
 *
 * @param[in]   p_ctrl                  Pointer to FLEXRAY instance control block
 *****************************************************************************************************************/
static void r_fr_output_transfer_activate (fr_instance_ctrl_t * p_ctrl)             /* PRQA S 3673 # Advisory R-8.13 */
{
    for (uint8_t reg_idx = 0U; reg_idx < 4U; reg_idx++)
    {
        p_ctrl->p_fr_reg->FRDA[reg_idx].FRDA = FR_FRDA_RESET;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Wait until Transfer between OBF Shadow and Message RAM completed */
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_fr_reg->FROBCR_b.OBSYS, 0U);               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable Output Transfer */
    p_ctrl->p_fr_reg->FROTC_b.OTE = 1U;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_fr_reg->FROTS_b.OTS, 1U);                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/***************************************************************************************************************//**
 * Deactivation the input/output transfer
 *
 * @param[in]   p_ctrl              Pointer to FLEXRAY instance control block
 *****************************************************************************************************************/
static void r_fr_transfer_deactivate (fr_instance_ctrl_t * p_ctrl)                  /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Input Transfer */
    if (R_FLXA0_FRITS_ITS_Msk == (p_ctrl->p_fr_reg->FRITS & R_FLXA0_FRITS_ITS_Msk)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_ctrl->p_fr_reg->FRITC_b.ITE = 0U;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Wait until Input transfer is disabled */
        FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_fr_reg->FRITS_b.ITS, 0U);              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Output Transfer */
    if (R_FLXA0_FROTS_OTS_Msk == (p_ctrl->p_fr_reg->FROTS & R_FLXA0_FROTS_OTS_Msk)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_ctrl->p_fr_reg->FROTC_b.OTE = 0U;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Wait until Output Transfer is disabled */
        FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_fr_reg->FROTS_b.OTS, 0U);              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/***************************************************************************************************************//**
 * Enables the FlexRay module interrupts from BSP
 *
 * @param[in]   p_ctrl Pointer to FLEXRAY instance control block
 * @param[in]   p_cfg  Pointer to FLEXRAY specific configuration structure
 *****************************************************************************************************************/
static void r_fr_module_interrupt_enable (fr_instance_ctrl_t * p_ctrl, fr_cfg_t const * p_cfg)
{
    if ((int32_t) p_cfg->line_0_irq >= 0)
    {
        R_BSP_IrqCfgEnable(p_cfg->line_0_irq, p_cfg->line_0_ipl, p_ctrl);
    }

    if ((int32_t) p_cfg->line_1_irq >= 0)
    {
        R_BSP_IrqCfgEnable(p_cfg->line_1_irq, p_cfg->line_1_ipl, p_ctrl);
    }

    if ((int32_t) p_cfg->timer_0_irq >= 0)
    {
        R_BSP_IrqCfgEnable(p_cfg->timer_0_irq, p_cfg->timer_0_ipl, p_ctrl);
    }

    if ((int32_t) p_cfg->timer_1_irq >= 0)
    {
        R_BSP_IrqCfgEnable(p_cfg->timer_1_irq, p_cfg->timer_1_ipl, p_ctrl);
    }

    if ((int32_t) p_cfg->timer_2_irq >= 0)
    {
        R_BSP_IrqCfgEnable(p_cfg->timer_2_irq, p_cfg->timer_2_ipl, p_ctrl);
    }

    if ((int32_t) p_cfg->fifo_data_available_irq >= 0)
    {
        R_BSP_IrqCfgEnable(p_cfg->fifo_data_available_irq, p_cfg->fifo_data_available_ipl, p_ctrl);
    }

    if ((int32_t) p_cfg->fifo_trans_warning_irq >= 0)
    {
        R_BSP_IrqCfgEnable(p_cfg->fifo_trans_warning_irq, p_cfg->fifo_trans_warning_ipl, p_ctrl);
    }

    if ((int32_t) p_cfg->out_trans_warning_irq >= 0)
    {
        R_BSP_IrqCfgEnable(p_cfg->out_trans_warning_irq, p_cfg->out_trans_warning_ipl, p_ctrl);
    }

    if ((int32_t) p_cfg->out_trans_done_irq >= 0)
    {
        R_BSP_IrqCfgEnable(p_cfg->out_trans_done_irq, p_cfg->out_trans_done_ipl, p_ctrl);
    }

    if ((int32_t) p_cfg->input_queue_full_irq >= 0)
    {
        R_BSP_IrqCfgEnable(p_cfg->input_queue_full_irq, p_cfg->input_queue_full_ipl, p_ctrl);
    }

    if ((int32_t) p_cfg->input_queue_empty_irq >= 0)
    {
        R_BSP_IrqCfgEnable(p_cfg->input_queue_empty_irq, p_cfg->input_queue_empty_ipl, p_ctrl);
    }

#if (BSP_FEATURE_DEVICE_HAS_INTSEL_IRQ)                                                 /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    fr_extended_cfg_t const * p_extend = ((fr_extended_cfg_t const *) p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    if (FR_UNIT_1 == p_ctrl->p_cfg->unit)
    {
        R_BSP_IntSel_CfgEnable(p_extend->intsel_line_0_cfg);
        R_BSP_IntSel_CfgEnable(p_extend->intsel_line_1_cfg);
        R_BSP_IntSel_CfgEnable(p_extend->intsel_timer_0_cfg);
        R_BSP_IntSel_CfgEnable(p_extend->intsel_timer_1_cfg);
        R_BSP_IntSel_CfgEnable(p_extend->intsel_timer_2_cfg);
        R_BSP_IntSel_CfgEnable(p_extend->intsel_fda_cfg);
        R_BSP_IntSel_CfgEnable(p_extend->intsel_fw_cfg);
        R_BSP_IntSel_CfgEnable(p_extend->intsel_ow_cfg);
        R_BSP_IntSel_CfgEnable(p_extend->intsel_ot_cfg);
        R_BSP_IntSel_CfgEnable(p_extend->intsel_iqf_cfg);
        R_BSP_IntSel_CfgEnable(p_extend->intsel_iqe_cfg);
    }
#endif
}

/***************************************************************************************************************//**
 * Enable the error, status, line and transfer interrupts for FlexRay module
 *
 * @param[in]   p_fr_reg            Pointer to FLEXRAY base register for this unit
 * @param[in]   p_irq_control_cfg   Pointer to FLEXRAY interrupt configuration structure
 *****************************************************************************************************************/
static void r_fr_interrupt_enable (volatile R_FLXA0_Type * p_fr_reg, fr_irq_control_cfg_t * p_irq_control_cfg)
{
    /* Configure the status interrupts for FlexRay module */
    r_fr_status_interrupt_enable(p_fr_reg, &p_irq_control_cfg->status_irq_cfg);

    /* Configure the error interrupts for FlexRay module */
    r_fr_error_interrupt_enable(p_fr_reg, &p_irq_control_cfg->error_irq_cfg);

    /* Configure the line interrupts for FlexRay module */
    p_fr_reg->FRILE =                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                      ((((uint32_t) (p_irq_control_cfg->global_line_irq_cfg.line_0 ? 1U : 0U) <<
                         R_FLXA0_FRILE_EINT0_Pos) &
                        R_FLXA0_FRILE_EINT0_Msk) |
                       (((uint32_t) (p_irq_control_cfg->global_line_irq_cfg.line_1 ? 1U : 0U) <<
                         R_FLXA0_FRILE_EINT1_Pos) &
                        R_FLXA0_FRILE_EINT1_Msk));
}

/***************************************************************************************************************//**
 * Configure the status interrupts for FlexRay module
 *
 * @param[in]   p_fr_reg            Pointer to FLEXRAY base register for this unit
 * @param[in]   p_status_irq_cfg    Pointer to FLEXRAY status interrupt configuration structure
 *****************************************************************************************************************/
static inline void r_fr_status_interrupt_enable (volatile R_FLXA0_Type * p_fr_reg,
                                                 fr_status_irq_cfg_t   * p_status_irq_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
/* Writing into FlexRay Status Interrupt Line Select Register (FRSILS) */
    p_fr_reg->FRSILS =                                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                       ((((uint32_t) p_status_irq_cfg->wakeup_status.line << R_FLXA0_FRSILS_WSTL_Pos) &
                         R_FLXA0_FRSILS_WSTL_Msk) |
                        (((uint32_t) p_status_irq_cfg->collision_avoidance_symbol.line << R_FLXA0_FRSILS_CASL_Pos) &
                         R_FLXA0_FRSILS_CASL_Msk) |
                        (((uint32_t) p_status_irq_cfg->cycle_start.line << R_FLXA0_FRSILS_CYCSL_Pos) &
                         R_FLXA0_FRSILS_CYCSL_Msk) |
                        (((uint32_t) p_status_irq_cfg->transmit.line << R_FLXA0_FRSILS_TXIL_Pos) &
                         R_FLXA0_FRSILS_TXIL_Msk) |
                        (((uint32_t) p_status_irq_cfg->receive.line << R_FLXA0_FRSILS_RXIL_Pos) &
                         R_FLXA0_FRSILS_RXIL_Msk) |
                        (((uint32_t) p_status_irq_cfg->receive_fifo_not_empty.line << R_FLXA0_FRSILS_RFNEL_Pos) &
                         R_FLXA0_FRSILS_RFNEL_Msk) |
                        (((uint32_t) p_status_irq_cfg->receive_fifo_critical_level.line << R_FLXA0_FRSILS_RFCLL_Pos) &
                         R_FLXA0_FRSILS_RFCLL_Msk) |
                        (((uint32_t) p_status_irq_cfg->nm_vector_change.line << R_FLXA0_FRSILS_NMVCL_Pos) &
                         R_FLXA0_FRSILS_NMVCL_Msk) |
                        (((uint32_t) p_status_irq_cfg->timer_interrupt_0.line << R_FLXA0_FRSILS_TI0L_Pos) &
                         R_FLXA0_FRSILS_TI0L_Msk) |
                        (((uint32_t) p_status_irq_cfg->timer_interrupt_1.line << R_FLXA0_FRSILS_TI1L_Pos) &
                         R_FLXA0_FRSILS_TI1L_Msk) |
                        (((uint32_t) p_status_irq_cfg->transfer_input_buff_complete.line << R_FLXA0_FRSILS_TIBCL_Pos) &
                         R_FLXA0_FRSILS_TIBCL_Msk) |
                        (((uint32_t) p_status_irq_cfg->transfer_output_buff_complete.line << R_FLXA0_FRSILS_TOBCL_Pos) &
                         R_FLXA0_FRSILS_TOBCL_Msk) |
                        (((uint32_t) p_status_irq_cfg->stop_watch_event.line << R_FLXA0_FRSILS_SWEL_Pos) &
                         R_FLXA0_FRSILS_SWEL_Msk) |
                        (((uint32_t) p_status_irq_cfg->startup_complete_success.line << R_FLXA0_FRSILS_SUCSL_Pos) &
                         R_FLXA0_FRSILS_SUCSL_Msk) |
                        (((uint32_t) p_status_irq_cfg->message_buffer.line << R_FLXA0_FRSILS_MBSIL_Pos) &
                         R_FLXA0_FRSILS_MBSIL_Msk) |
                        (((uint32_t) p_status_irq_cfg->start_of_dynamic_segment.line << R_FLXA0_FRSILS_SDSL_Pos) &
                         R_FLXA0_FRSILS_SDSL_Msk) |
                        (((uint32_t) p_status_irq_cfg->wakeup_pattern_channel_a.line << R_FLXA0_FRSILS_WUPAL_Pos) &
                         R_FLXA0_FRSILS_WUPAL_Msk) |
                        (((uint32_t) p_status_irq_cfg->media_access_symbol_channel_a.line << R_FLXA0_FRSILS_MTSAL_Pos) &
                         R_FLXA0_FRSILS_MTSAL_Msk) |
                        (((uint32_t) p_status_irq_cfg->wakeup_pattern_channel_b.line << R_FLXA0_FRSILS_WUPBL_Pos) &
                         R_FLXA0_FRSILS_WUPBL_Msk) |
                        (((uint32_t) p_status_irq_cfg->media_access_symbol_channel_b.line << R_FLXA0_FRSILS_MTSBL_Pos) &
                         R_FLXA0_FRSILS_MTSBL_Msk));

    /* Writing into FlexRay Status Interrupt Enable Set Register (FRSIES) */
    p_fr_reg->FRSIES =                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                       ((((uint32_t) (p_status_irq_cfg->wakeup_status.enable ? 1U : 0U) << R_FLXA0_FRSIES_WSTE_Pos) &
                         R_FLXA0_FRSIES_WSTE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->collision_avoidance_symbol.enable ? 1U : 0U) <<
                          R_FLXA0_FRSIES_CASE_Pos) &
                         R_FLXA0_FRSIES_CASE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->cycle_start.enable ? 1U : 0U) << R_FLXA0_FRSIES_CYCSE_Pos) &
                         R_FLXA0_FRSIES_CYCSE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->transmit.enable ? 1U : 0U) << R_FLXA0_FRSIES_TXIE_Pos) &
                         R_FLXA0_FRSIES_TXIE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->receive.enable ? 1U : 0U) << R_FLXA0_FRSIES_RXIE_Pos) &
                         R_FLXA0_FRSIES_RXIE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->receive_fifo_not_empty.enable ? 1U : 0U) <<
                          R_FLXA0_FRSIES_RFNEE_Pos) &
                         R_FLXA0_FRSIES_RFNEE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->receive_fifo_critical_level.enable ? 1U : 0U) <<
                          R_FLXA0_FRSIES_RFCLE_Pos) &
                         R_FLXA0_FRSIES_RFCLE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->nm_vector_change.enable ? 1U : 0U) <<
                          R_FLXA0_FRSIES_NMVCE_Pos) &
                         R_FLXA0_FRSIES_NMVCE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->timer_interrupt_0.enable ? 1U : 0U) <<
                          R_FLXA0_FRSIES_TI0E_Pos) &
                         R_FLXA0_FRSIES_TI0E_Msk) |
                        (((uint32_t) (p_status_irq_cfg->timer_interrupt_1.enable ? 1U : 0U) <<
                          R_FLXA0_FRSIES_TI1E_Pos) &
                         R_FLXA0_FRSIES_TI1E_Msk) |
                        (((uint32_t) (p_status_irq_cfg->transfer_input_buff_complete.enable ? 1U : 0U) <<
                          R_FLXA0_FRSIES_TIBCE_Pos) &
                         R_FLXA0_FRSIES_TIBCE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->transfer_output_buff_complete.enable ? 1U : 0U) <<
                          R_FLXA0_FRSIES_TOBCE_Pos) &
                         R_FLXA0_FRSIES_TOBCE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->stop_watch_event.enable ? 1U : 0U) << R_FLXA0_FRSIES_SWEE_Pos) &
                         R_FLXA0_FRSIES_SWEE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->startup_complete_success.enable ? 1U : 0U) <<
                          R_FLXA0_FRSIES_SUCSE_Pos) &
                         R_FLXA0_FRSIES_SUCSE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->message_buffer.enable ? 1U : 0U) << R_FLXA0_FRSIES_MBSIE_Pos) &
                         R_FLXA0_FRSIES_MBSIE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->start_of_dynamic_segment.enable ? 1U : 0U) <<
                          R_FLXA0_FRSIES_SDSE_Pos) &
                         R_FLXA0_FRSIES_SDSE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->wakeup_pattern_channel_a.enable ? 1U : 0U) <<
                          R_FLXA0_FRSIES_WUPAE_Pos) &
                         R_FLXA0_FRSIES_WUPAE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->media_access_symbol_channel_a.enable ? 1U : 0U) <<
                          R_FLXA0_FRSIES_MTSAE_Pos) &
                         R_FLXA0_FRSIES_MTSAE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->wakeup_pattern_channel_b.enable ? 1U : 0U) <<
                          R_FLXA0_FRSIES_WUPBE_Pos) &
                         R_FLXA0_FRSIES_WUPBE_Msk) |
                        (((uint32_t) (p_status_irq_cfg->media_access_symbol_channel_b.enable ? 1U : 0U) <<
                          R_FLXA0_FRSIES_MTSBE_Pos) &
                         R_FLXA0_FRSIES_MTSBE_Msk));
}

/***************************************************************************************************************//**
 * Configure the error interrupts for FlexRay module
 *
 * @param[in]   p_fr_reg            Pointer to FLEXRAY base register for this unit
 * @param[in]   p_error_irq_cfg     Pointer to FLEXRAY error interrupt configuration structure
 *****************************************************************************************************************/
static inline void r_fr_error_interrupt_enable (volatile R_FLXA0_Type * p_fr_reg, fr_error_irq_cfg_t * p_error_irq_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
/* Writing into FlexRay Error Interrupt Line Select Register (FREILS) */
    p_fr_reg->FREILS =                                                                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                       ((((uint32_t) p_error_irq_cfg->poc_error_mode.line << R_FLXA0_FREILS_PEMCL_Pos) &
                         R_FLXA0_FREILS_PEMCL_Msk) |
                        (((uint32_t) p_error_irq_cfg->cmd_error.line << R_FLXA0_FREILS_CNAL_Pos) &
                         R_FLXA0_FREILS_CNAL_Msk) |
                        (((uint32_t) p_error_irq_cfg->cmd_error.line << R_FLXA0_FREILS_CCLL_Pos) &
                         R_FLXA0_FREILS_CCLL_Msk) |
                        (((uint32_t) p_error_irq_cfg->sync_frames_below_minimum.line << R_FLXA0_FREILS_SFBML_Pos) &
                         R_FLXA0_FREILS_SFBML_Msk) |
                        (((uint32_t) p_error_irq_cfg->sync_frames_overflow.line << R_FLXA0_FREILS_SFOL_Pos) &
                         R_FLXA0_FREILS_SFOL_Msk) |
                        (((uint32_t) p_error_irq_cfg->clock_correction_failed.line << R_FLXA0_FREILS_CCFL_Pos) &
                         R_FLXA0_FREILS_CCFL_Msk) |
                        (((uint32_t) p_error_irq_cfg->access_control.line << R_FLXA0_FREILS_AERRL_Pos) &
                         R_FLXA0_FREILS_AERRL_Msk) |
                        (((uint32_t) p_error_irq_cfg->empty_fifo_access.line << R_FLXA0_FREILS_EFAL_Pos) &
                         R_FLXA0_FREILS_EFAL_Msk) |
                        (((uint32_t) p_error_irq_cfg->receive_fifo_overrun.line << R_FLXA0_FREILS_RFOL_Pos) &
                         R_FLXA0_FREILS_RFOL_Msk) |
                        (((uint32_t) p_error_irq_cfg->illegal_input_buffer_access.line << R_FLXA0_FREILS_IIBAL_Pos) &
                         R_FLXA0_FREILS_IIBAL_Msk) |
                        (((uint32_t) p_error_irq_cfg->illegal_output_buffer_access.line << R_FLXA0_FREILS_IOBAL_Pos) &
                         R_FLXA0_FREILS_IOBAL_Msk) |
                        (((uint32_t) p_error_irq_cfg->msg_handle_constraints_flag.line << R_FLXA0_FREILS_MHFL_Pos) &
                         R_FLXA0_FREILS_MHFL_Msk) |
                        (((uint32_t) p_error_irq_cfg->error_detect_channel_a.line << R_FLXA0_FREILS_EDAL_Pos) &
                         R_FLXA0_FREILS_EDAL_Msk) |
                        (((uint32_t) p_error_irq_cfg->latest_tx_violation_channel_a.line << R_FLXA0_FREILS_LTVAL_Pos) &
                         R_FLXA0_FREILS_LTVAL_Msk) |
                        (((uint32_t) p_error_irq_cfg->tx_across_boundary_channel_a.line << R_FLXA0_FREILS_TABAL_Pos) &
                         R_FLXA0_FREILS_TABAL_Msk) |
                        (((uint32_t) p_error_irq_cfg->error_detect_channel_b.line << R_FLXA0_FREILS_EDBL_Pos) &
                         R_FLXA0_FREILS_EDBL_Msk) |
                        (((uint32_t) p_error_irq_cfg->latest_tx_violation_channel_b.line << R_FLXA0_FREILS_LTVBL_Pos) &
                         R_FLXA0_FREILS_LTVBL_Msk) |
                        (((uint32_t) p_error_irq_cfg->tx_across_boundary_channel_b.line << R_FLXA0_FREILS_TABBL_Pos) &
                         R_FLXA0_FREILS_TABBL_Msk));

    /* Writing into FlexRay Error Interrupt Enable Set Register (FREIES) */
    p_fr_reg->FREIES =                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                       ((((uint32_t) (p_error_irq_cfg->poc_error_mode.enable ? 1U : 0U) << R_FLXA0_FREIES_PEMCE_Pos) &
                         R_FLXA0_FREIES_PEMCE_Msk) |
                        (((uint32_t) (p_error_irq_cfg->cmd_error.enable ? 1U : 0U) << R_FLXA0_FREIES_CNAE_Pos) &
                         R_FLXA0_FREIES_CNAE_Msk) |
                        (((uint32_t) (p_error_irq_cfg->cmd_error.enable ? 1U : 0U) << R_FLXA0_FREIES_CCLE_Pos) &
                         R_FLXA0_FREIES_CCLE_Msk) |
                        (((uint32_t) (p_error_irq_cfg->sync_frames_below_minimum.enable ? 1U : 0U) <<
                          R_FLXA0_FREIES_SFBME_Pos) &
                         R_FLXA0_FREIES_SFBME_Msk) |
                        (((uint32_t) (p_error_irq_cfg->sync_frames_overflow.enable ? 1U : 0U) <<
                          R_FLXA0_FREIES_SFOE_Pos) &
                         R_FLXA0_FREIES_SFOE_Msk) |
                        (((uint32_t) (p_error_irq_cfg->clock_correction_failed.enable ? 1U : 0U) <<
                          R_FLXA0_FREIES_CCFE_Pos) &
                         R_FLXA0_FREIES_CCFE_Msk) |
                        (((uint32_t) (p_error_irq_cfg->access_control.enable ? 1U : 0U) << R_FLXA0_FREIES_AERRE_Pos) &
                         R_FLXA0_FREIES_AERRE_Msk) |
                        (((uint32_t) (p_error_irq_cfg->empty_fifo_access.enable ? 1U : 0U) << R_FLXA0_FREIES_EFAE_Pos) &
                         R_FLXA0_FREIES_EFAE_Msk) |
                        (((uint32_t) (p_error_irq_cfg->receive_fifo_overrun.enable ? 1U : 0U) <<
                          R_FLXA0_FREIES_RFOE_Pos) &
                         R_FLXA0_FREIES_RFOE_Msk) |
                        (((uint32_t) (p_error_irq_cfg->illegal_input_buffer_access.enable ? 1U : 0U) <<
                          R_FLXA0_FREIES_IIBAE_Pos) &
                         R_FLXA0_FREIES_IIBAE_Msk) |
                        (((uint32_t) (p_error_irq_cfg->illegal_output_buffer_access.enable ? 1U : 0U) <<
                          R_FLXA0_FREIES_IOBAE_Pos) &
                         R_FLXA0_FREIES_IOBAE_Msk) |
                        (((uint32_t) (p_error_irq_cfg->msg_handle_constraints_flag.enable ? 1U : 0U) <<
                          R_FLXA0_FREIES_MHFE_Pos) &
                         R_FLXA0_FREIES_MHFE_Msk) |
                        (((uint32_t) (p_error_irq_cfg->error_detect_channel_a.enable ? 1U : 0U) <<
                          R_FLXA0_FREIES_EDAE_Pos) &
                         R_FLXA0_FREIES_EDAE_Msk) |
                        (((uint32_t) (p_error_irq_cfg->latest_tx_violation_channel_a.enable ? 1U : 0U) <<
                          R_FLXA0_FREIES_LTVAE_Pos) &
                         R_FLXA0_FREIES_LTVAE_Msk) |
                        (((uint32_t) (p_error_irq_cfg->tx_across_boundary_channel_a.enable ? 1U : 0U) <<
                          R_FLXA0_FREIES_TABAE_Pos) &
                         R_FLXA0_FREIES_TABAE_Msk) |
                        (((uint32_t) (p_error_irq_cfg->error_detect_channel_b.enable ? 1U : 0U) <<
                          R_FLXA0_FREIES_EDBE_Pos) &
                         R_FLXA0_FREIES_EDBE_Msk) |
                        (((uint32_t) (p_error_irq_cfg->latest_tx_violation_channel_b.enable ? 1U : 0U) <<
                          R_FLXA0_FREIES_LTVBE_Pos) &
                         R_FLXA0_FREIES_LTVBE_Msk) |
                        (((uint32_t) (p_error_irq_cfg->tx_across_boundary_channel_b.enable ? 1U : 0U) <<
                          R_FLXA0_FREIES_TABBE_Pos) &
                         R_FLXA0_FREIES_TABBE_Msk));
}

/***************************************************************************************************************//**
 * Configure the input transfer interrupts for FlexRay module
 *
 * @param[in]   p_fr_reg                Pointer to FLEXRAY base register for this unit
 * @param[in]   p_transfer_irq_cfg      Pointer to FLEXRAY input transfer interrupt configuration structure
 *****************************************************************************************************************/
static inline void r_fr_input_transfer_interrupt_enable (volatile R_FLXA0_Type       * p_fr_reg,
                                                         fr_input_transfer_irq_cfg_t * p_transfer_irq_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    p_fr_reg->FRITC |=                                                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                       ((((uint32_t) (p_transfer_irq_cfg->queue_empty ? 1U : 0U) << R_FLXA0_FRITC_IQEIE_Pos) &
                         R_FLXA0_FRITC_IQEIE_Msk) |
                        (((uint32_t) (p_transfer_irq_cfg->queue_full ? 1U : 0U) << R_FLXA0_FRITC_IQFIE_Pos) &
                         R_FLXA0_FRITC_IQFIE_Msk));
}

/***************************************************************************************************************//**
 * Configure the output transfer interrupts for FlexRay module
 *
 * @param[in]   p_fr_reg                Pointer to FLEXRAY base register for this unit
 * @param[in]   p_transfer_irq_cfg      Pointer to FLEXRAY output transfer interrupt configuration structure
 *****************************************************************************************************************/
static inline void r_fr_output_transfer_interrupt_enable (volatile R_FLXA0_Type        * p_fr_reg,
                                                          fr_output_transfer_irq_cfg_t * p_transfer_irq_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    p_fr_reg->FROTC |=                                                                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                       ((((uint32_t) (p_transfer_irq_cfg->transfer ? 1U : 0U) << R_FLXA0_FROTC_OIE_Pos) &
                         R_FLXA0_FROTC_OIE_Msk) |
                        (((uint32_t) (p_transfer_irq_cfg->transfer_warning ? 1U : 0U) << R_FLXA0_FROTC_OWIE_Pos) &
                         R_FLXA0_FROTC_OWIE_Msk) |
                        (((uint32_t) (p_transfer_irq_cfg->fifo_transfer ? 1U : 0U) << R_FLXA0_FROTC_FIE_Pos) &
                         R_FLXA0_FROTC_FIE_Msk) |
                        (((uint32_t) (p_transfer_irq_cfg->fifo_transfer_warning ? 1U : 0U) << R_FLXA0_FROTC_FWIE_Pos) &
                         R_FLXA0_FROTC_FWIE_Msk));
}

/***************************************************************************************************************//**
 * Disables the FlexRay module interrupts from BSP
 *
 * @param[in]   p_cfg  Pointer to FLEXRAY specific configuration structure
 *****************************************************************************************************************/
static void r_fr_module_interrupt_disable (fr_cfg_t const * p_cfg)
{
    if ((int32_t) p_cfg->line_0_irq >= 0)
    {
        R_BSP_IrqDisable(p_cfg->line_0_irq);
    }

    if ((int32_t) p_cfg->line_1_irq >= 0)
    {
        R_BSP_IrqDisable(p_cfg->line_1_irq);
    }

    if ((int32_t) p_cfg->timer_0_irq >= 0)
    {
        R_BSP_IrqDisable(p_cfg->timer_0_irq);
    }

    if ((int32_t) p_cfg->timer_1_irq >= 0)
    {
        R_BSP_IrqDisable(p_cfg->timer_1_irq);
    }

    if ((int32_t) p_cfg->timer_2_irq >= 0)
    {
        R_BSP_IrqDisable(p_cfg->timer_2_irq);
    }

    if ((int32_t) p_cfg->fifo_data_available_irq >= 0)
    {
        R_BSP_IrqDisable(p_cfg->fifo_data_available_irq);
    }

    if ((int32_t) p_cfg->fifo_trans_warning_irq >= 0)
    {
        R_BSP_IrqDisable(p_cfg->fifo_trans_warning_irq);
    }

    if ((int32_t) p_cfg->out_trans_warning_irq >= 0)
    {
        R_BSP_IrqDisable(p_cfg->out_trans_warning_irq);
    }

    if ((int32_t) p_cfg->out_trans_done_irq >= 0)
    {
        R_BSP_IrqDisable(p_cfg->out_trans_done_irq);
    }

    if ((int32_t) p_cfg->input_queue_full_irq >= 0)
    {
        R_BSP_IrqDisable(p_cfg->input_queue_full_irq);
    }

    if ((int32_t) p_cfg->input_queue_empty_irq >= 0)
    {
        R_BSP_IrqDisable(p_cfg->input_queue_empty_irq);
    }

#if (BSP_FEATURE_DEVICE_HAS_INTSEL_IRQ)                                                 /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    fr_extended_cfg_t const * p_extend = ((fr_extended_cfg_t const *) p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    if (FR_UNIT_1 == p_cfg->unit)
    {
        R_BSP_IntSel_CfgDisable(p_extend->intsel_line_0_cfg);
        R_BSP_IntSel_CfgDisable(p_extend->intsel_line_1_cfg);
        R_BSP_IntSel_CfgDisable(p_extend->intsel_timer_0_cfg);
        R_BSP_IntSel_CfgDisable(p_extend->intsel_timer_1_cfg);
        R_BSP_IntSel_CfgDisable(p_extend->intsel_timer_2_cfg);
        R_BSP_IntSel_CfgDisable(p_extend->intsel_fda_cfg);
        R_BSP_IntSel_CfgDisable(p_extend->intsel_fw_cfg);
        R_BSP_IntSel_CfgDisable(p_extend->intsel_ow_cfg);
        R_BSP_IntSel_CfgDisable(p_extend->intsel_ot_cfg);
        R_BSP_IntSel_CfgDisable(p_extend->intsel_iqf_cfg);
        R_BSP_IntSel_CfgDisable(p_extend->intsel_iqe_cfg);
    }
#endif
}

/***************************************************************************************************************//**
 * Disable the error, status, line and transfer interrupts for FlexRay module
 *
 * @param[in]   p_ctrl      Pointer to FLEXRAY instance control block
 *****************************************************************************************************************/
static inline void r_fr_interrupt_disable (fr_instance_ctrl_t * p_ctrl)                   /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Disable the status interrupts for FlexRay module */
    p_ctrl->p_fr_reg->FRSIES = FR_DISABLE_STATUS_IRQ;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable the error interrupts for FlexRay module */
    p_ctrl->p_fr_reg->FREIER = FR_DISABLE_ERROR_IRQ;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable the line interrupts for FlexRay module */
    p_ctrl->p_fr_reg->FRILE = FR_DISABLE_LINE_IRQ;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable the input transfer interrupts for FlexRay module */
    p_ctrl->p_fr_reg->FRITC_b.IQEIE = 0U;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_fr_reg->FRITC_b.IQFIE = 0U;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable the output transfer interrupts for FlexRay module */
    p_ctrl->p_fr_reg->FROTC_b.OIE  = 0U;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_fr_reg->FROTC_b.OWIE = 0U;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_fr_reg->FROTC_b.FIE  = 0U;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_fr_reg->FROTC_b.FWIE = 0U;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/***************************************************************************************************************//**
 * Calls user callback
 *
 * @param[in]     p_ctrl     Pointer to FLEXRAY instance control block
 * @param[in]     p_args     Pointer to arguments on stack
 *****************************************************************************************************************/
static void r_fr_call_callback (fr_instance_ctrl_t * p_ctrl, fr_callback_args_t * p_args) /* PRQA S 3673 # Advisory R-8.13 */
{
    fr_callback_args_t args;

    /* Store callback arguments in memory provided by user if available. */
    fr_callback_args_t * p_args_memory = p_ctrl->p_callback_memory;
    if (NULL == p_args_memory)
    {
        /* Use provided args struct on stack */
        p_args_memory = p_args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args_memory;

        /* Copy the stacked args to callback memory */
        *p_args_memory = *p_args;
    }

    if (NULL != p_ctrl->p_callback)
    {
        p_ctrl->p_callback(p_args_memory);
    }

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = args;
    }
}

/***************************************************************************************************************//**
 * Handling the status from channel A/B of line interrupts
 *
 * @param[in]     p_fr_reg      Pointer to FLEXRAY base register for this unit
 * @param[out]    p_status      Pointer to status of FLEXRAY module
 * @param[in]     line_sel      Line interrupt select to handle the operation
 * @param[in]     frsir         Value of FlexRay Status Interrupt Register
 * @param[in]     frsies        Value of FlexRay Status Interrupt Enable Set Register
 *****************************************************************************************************************/
static inline void r_fr_line_status_channel (volatile R_FLXA0_Type * p_fr_reg,
                                             uint32_t              * p_status,
                                             fr_line_sel_t           line_sel,
                                             uint32_t                frsir,
                                             uint32_t                frsies)
{
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_WUPA_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_WUPAL_Msk) >> R_FLXA0_FRSILS_WUPAL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_WUPA_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_WAKEUP_PATTERN_CHANNEL_A;
    }

    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_MTSA_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_MTSAL_Msk) >> R_FLXA0_FRSILS_MTSAL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_MTSA_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_MTS_RECEIVED_CHANNEL_A;
    }

    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_WUPB_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_WUPBL_Msk) >> R_FLXA0_FRSILS_WUPBL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_WUPB_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_WAKEUP_PATTERN_CHANNEL_B;
    }

    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_MTSB_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_MTSBL_Msk) >> R_FLXA0_FRSILS_MTSBL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_MTSB_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_MTS_RECEIVED_CHANNEL_B;
    }
}

/***************************************************************************************************************//**
 * Handling the status from timer of line interrupts
 *
 * @param[in]     p_fr_reg      Pointer to FLEXRAY base register for this unit
 * @param[out]    p_status      Pointer to status of FLEXRAY module
 * @param[in]     line_sel      Line interrupt select to handle the operation
 * @param[in]     frsir         Value of FlexRay Status Interrupt Register
 * @param[in]     frsies        Value of FlexRay Status Interrupt Enable Set Register
 *****************************************************************************************************************/
static inline void r_fr_line_status_timer (volatile R_FLXA0_Type * p_fr_reg,
                                           uint32_t              * p_status,
                                           fr_line_sel_t           line_sel,
                                           uint32_t                frsir,
                                           uint32_t                frsies)
{
    /* Check Timer Interrupt 0 Flag */
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_TI0_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_TI0L_Msk) >> R_FLXA0_FRSILS_TI0L_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_TI0_Msk;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_TIMER_0_EXECUTION;
    }

    /* Check Timer Interrupt 1 Flag */
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_TI1_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_TI1L_Msk) >> R_FLXA0_FRSILS_TI1L_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_TI1_Msk;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_TIMER_1_EXECUTION;
    }

    /* Check Stop Watch Event Flag */
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_SWE_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_SWEL_Msk) >> R_FLXA0_FRSILS_SWEL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_SWE_Msk;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_STOP_WATCH_EVENT;
    }
}

/***************************************************************************************************************//**
 * Handling the status from message buffer of line interrupts
 *
 * @param[in]     p_fr_reg      Pointer to FLEXRAY base register for this unit
 * @param[out]    p_status      Pointer to status of FLEXRAY module
 * @param[in]     line_sel      Line interrupt select to handle the operation
 * @param[in]     frsir         Value of FlexRay Status Interrupt Register
 * @param[in]     frsies        Value of FlexRay Status Interrupt Enable Set Register
 *****************************************************************************************************************/
static inline void r_fr_line_status_buffer (volatile R_FLXA0_Type * p_fr_reg,
                                            uint32_t              * p_status,
                                            fr_line_sel_t           line_sel,
                                            uint32_t                frsir,
                                            uint32_t                frsies)
{
    /* Check Transmit Flag (At least one frame was transmitted from a transmit buffer with MBI = 1) */
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_TXI_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_TXIL_Msk) >> R_FLXA0_FRSILS_TXIL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_TXI_Msk;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_TRANSMIT;
    }

    /* Check Receive Flag (At least one ND flag of a receive buffer with MBI = 1 has been set to 1) */
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_RXI_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_RXIL_Msk) >> R_FLXA0_FRSILS_RXIL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_RXI_Msk;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_RECEIVE;
    }

    /* Check Transfer between Input Buffer and Message RAM completed */
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_TIBC_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_TIBCL_Msk) >> R_FLXA0_FRSILS_TIBCL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_TIBC_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_TRANSFER_INPUT_BUFFER_COMPLETED;
    }

    /* Check Transfer between Message RAM and Output Buffer completed */
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_TOBC_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_TOBCL_Msk) >> R_FLXA0_FRSILS_TOBCL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_TOBC_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_TRANSFER_OUTPUT_BUFFER_COMPLETED;
    }

    /* Check Message Buffer Status of at least one message buffer with MBI = 1 has changed */
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_MBSI_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_MBSIL_Msk) >> R_FLXA0_FRSILS_MBSIL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_MBSI_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_MESSAGE_BUFFER_STATUS;
    }
}

/***************************************************************************************************************//**
 * Handling the status FIFO function of line interrupts
 *
 * @param[in]     p_fr_reg      Pointer to FLEXRAY base register for this unit
 * @param[out]    p_status      Pointer to status of FLEXRAY module
 * @param[in]     line_sel      Line interrupt select to handle the operation
 * @param[in]     frsir         Value of FlexRay Status Interrupt Register
 * @param[in]     frsies        Value of FlexRay Status Interrupt Enable Set Register
 *****************************************************************************************************************/
static inline void r_fr_line_status_fifo (volatile R_FLXA0_Type * p_fr_reg,
                                          uint32_t              * p_status,
                                          fr_line_sel_t           line_sel,
                                          uint32_t                frsir,
                                          uint32_t                frsies)
{
    /* Check Receive FIFO Not Empty Flag */
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_RFNE_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_RFNEL_Msk) >> R_FLXA0_FRSILS_RFNEL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_RFNE_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_RECEIVE_FIFO_NOT_EMPTY;
    }

    /* Check Receive FIFO Critical Level Flag */
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_RFCL_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_RFCLL_Msk) >> R_FLXA0_FRSILS_RFCLL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_RFCL_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_RECEIVE_FIFO_CRITICAL_LEVEL;
    }
}

/***************************************************************************************************************//**
 * Handling the status for timing communication of line interrupts
 *
 * @param[in]     p_fr_reg      Pointer to FLEXRAY base register for this unit
 * @param[out]    p_status      Pointer to status of FLEXRAY module
 * @param[in]     line_sel      Line interrupt select to handle the operation
 * @param[in]     frsir         Value of FlexRay Status Interrupt Register
 * @param[in]     frsies        Value of FlexRay Status Interrupt Enable Set Register
 *****************************************************************************************************************/
static inline void r_fr_line_status_timing (volatile R_FLXA0_Type * p_fr_reg,
                                            uint32_t              * p_status,
                                            fr_line_sel_t           line_sel,
                                            uint32_t                frsir,
                                            uint32_t                frsies)
{
    /* Check Cycle Start Flag */
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_CYCS_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_CYCSL_Msk) >> R_FLXA0_FRSILS_CYCSL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_CYCS_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_CYCLE_START;
    }

    /* Check Start of Dynamic Segment  Flag */
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_SDS_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_SDSL_Msk) >> R_FLXA0_FRSILS_SDSL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_SDS_Msk;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_START_OF_DYNAMIC_SEGMENT;
    }

    /* Check Startup Completed Successfully Flag */
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_SUCS_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_SUCSL_Msk) >> R_FLXA0_FRSILS_SUCSL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_SUCS_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_STARTUP_COMPLETED_SUCCESSFULLY;
    }

    /* Check status of Wakeup Status Flag */
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_WST_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_WSTL_Msk) >> R_FLXA0_FRSILS_WSTL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_WST_Msk;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_WAKE_UP;
    }

    /* Check Collision Avoidance Symbol Flag */
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_CAS_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_CASL_Msk) >> R_FLXA0_FRSILS_CASL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_CAS_Msk;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_COLLISION_AVOIDANCE_SYMBOL;
    }
}

/***************************************************************************************************************//**
 * Handling the status network management of line interrupts
 *
 * @param[in]     p_fr_reg      Pointer to FLEXRAY base register for this unit
 * @param[out]    p_status      Pointer to status of FLEXRAY module
 * @param[in]     line_sel      Line interrupt select to handle the operation
 * @param[in]     frsir         Value of FlexRay Status Interrupt Register
 * @param[in]     frsies        Value of FlexRay Status Interrupt Enable Set Register
 *****************************************************************************************************************/
static inline void r_fr_line_status_network (volatile R_FLXA0_Type * p_fr_reg,
                                             uint32_t              * p_status,
                                             fr_line_sel_t           line_sel,
                                             uint32_t                frsir,
                                             uint32_t                frsies)
{
    /* Check Network Management Vector Changed Flag */
    if ((0U != ((frsir & frsies) & R_FLXA0_FRSIR_NMVC_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FRSILS & R_FLXA0_FRSILS_NMVCL_Msk) >> R_FLXA0_FRSILS_NMVCL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FRSIR = (uint32_t) R_FLXA0_FRSIR_NMVC_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_status      |= (uint32_t) FR_STATUS_NM_VECTOR_CHANGED;
    }
}

/***************************************************************************************************************//**
 * Handling the status of line interrupts
 *
 * @param[in]     p_ctrl        Pointer to FLEXRAY instance control block
 * @param[out]    p_args        Pointer to arguments on stack
 * @param[in]     line_sel      Line interrupt select to handle the operation
 *****************************************************************************************************************/
static inline void r_fr_line_status (fr_instance_ctrl_t * p_ctrl, fr_callback_args_t * p_args, fr_line_sel_t line_sel) /* PRQA S 3673 # Advisory R-8.13 */
{
    uint32_t frsir  = p_ctrl->p_fr_reg->FRSIR;                                                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t frsies = p_ctrl->p_fr_reg->FRSIES;                                                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    r_fr_line_status_channel(p_ctrl->p_fr_reg, &p_args->status, line_sel, frsir, frsies);
    r_fr_line_status_timer(p_ctrl->p_fr_reg, &p_args->status, line_sel, frsir, frsies);
    r_fr_line_status_buffer(p_ctrl->p_fr_reg, &p_args->status, line_sel, frsir, frsies);
    r_fr_line_status_fifo(p_ctrl->p_fr_reg, &p_args->status, line_sel, frsir, frsies);
    r_fr_line_status_timing(p_ctrl->p_fr_reg, &p_args->status, line_sel, frsir, frsies);
    r_fr_line_status_network(p_ctrl->p_fr_reg, &p_args->status, line_sel, frsir, frsies);
}

/***************************************************************************************************************//**
 * Handling the error from channel A/B of line interrupts
 *
 * @param[in]     p_fr_reg      Pointer to FLEXRAY base register for this unit
 * @param[out]    p_error       Pointer to error of FLEXRAY module
 * @param[in]     line_sel      Line interrupt select to handle the operation
 * @param[in]     freir         Value of FlexRay Error Interrupt Register
 * @param[in]     freies        Value of FlexRay Error Interrupt Enable Set Register
 *****************************************************************************************************************/
static inline void r_fr_line_error_channel (volatile R_FLXA0_Type * p_fr_reg,
                                            uint32_t              * p_error,
                                            fr_line_sel_t           line_sel,
                                            uint32_t                freir,
                                            uint32_t                freies)
{
    /* Check Error Detected on Channel A Flag */
    if ((0U != ((freir & freies) & R_FLXA0_FREIR_EDA_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_EDAL_Msk) >> R_FLXA0_FREILS_EDAL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_EDA_Msk;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_error       |= (uint32_t) FR_ERROR_DETECTED_ON_CHANNEL_A;
    }

    /* Check Latest Transmit Violation Channel A Flag */
    if ((0U != ((freir & freies) & R_FLXA0_FREIR_LTVA_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_LTVAL_Msk) >> R_FLXA0_FREILS_LTVAL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_LTVA_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_error       |= (uint32_t) FR_ERROR_LATEST_TRANSMISSION_VIOLATION_CHANNEL_A;
    }

    /* Check Transmission Across Boundary Channel A Flag */
    if ((0U != ((freir & freies) & R_FLXA0_FREIR_TABA_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_TABAL_Msk) >> R_FLXA0_FREILS_TABAL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_TABA_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_error       |= (uint32_t) FR_ERROR_TRANSMISSION_ACROSS_BOUNDARY_CHANNEL_A;
    }

    /* Check Error Detected on Channel B Flag */
    if ((0U != ((freir & freies) & R_FLXA0_FREIR_EDB_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_EDBL_Msk) >> R_FLXA0_FREILS_EDBL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_EDB_Msk;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_error       |= (uint32_t) FR_ERROR_DETECTED_ON_CHANNEL_B;
    }

    /* Check Latest Transmit Violation Channel B Flag */
    if ((0U != ((freir & freies) & R_FLXA0_FREIR_LTVB_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_LTVBL_Msk) >> R_FLXA0_FREILS_LTVBL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_LTVB_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_error       |= (uint32_t) FR_ERROR_LATEST_TRANSMISSION_VIOLATION_CHANNEL_B;
    }

    /* Check Transmission Across Boundary Channel B Flag */
    if ((0U != ((freir & freies) & R_FLXA0_FREIR_TABB_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_TABBL_Msk) >> R_FLXA0_FREILS_TABBL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_TABB_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_error       |= (uint32_t) FR_ERROR_TRANSMISSION_ACROSS_BOUNDARY_CHANNEL_B;
    }
}

/***************************************************************************************************************//**
 * Handling the error message buffer of line interrupts
 *
 * @param[in]     p_fr_reg      Pointer to FLEXRAY base register for this unit
 * @param[out]    p_error       Pointer to error of FLEXRAY module
 * @param[in]     line_sel      Line interrupt select to handle the operation
 * @param[in]     freir         Value of FlexRay Error Interrupt Register
 * @param[in]     freies        Value of FlexRay Error Interrupt Enable Set Register
 *****************************************************************************************************************/
static inline void r_fr_line_error_buffer (volatile R_FLXA0_Type * p_fr_reg,
                                           uint32_t              * p_error,
                                           fr_line_sel_t           line_sel,
                                           uint32_t                freir,
                                           uint32_t                freies)
{
    /* Check Illegal Input Buffer Access Flag */
    if ((0U != ((freir & freies) & R_FLXA0_FREIR_IIBA_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_IIBAL_Msk) >> R_FLXA0_FREILS_IIBAL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_IIBA_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_error       |= (uint32_t) FR_ERROR_ILLEGAL_INPUT_BUFFER_ACCESS;
    }

    /* Check Illegal Output buffer Access Flag */
    if ((0U != ((freir & freies) & R_FLXA0_FREIR_IOBA_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_IOBAL_Msk) >> R_FLXA0_FREILS_IOBAL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_IOBA_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_error       |= (uint32_t) FR_ERROR_ILLEGAL_OUTPUT_BUFFER_ACCESS;
    }

    /* Check Message Handler Constraints Flag */
    if ((0U != ((freir & freies) & R_FLXA0_FREIR_MHF_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_MHFL_Msk) >> R_FLXA0_FREILS_MHFL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_MHF_Msk;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_error       |= (uint32_t) FR_ERROR_MESSAGE_HANDLER_CONSTRAINT;
    }

    /* Check Access Error Flag */
    if ((0U != ((freir & freies) & R_FLXA0_FREIR_AERR_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_AERRL_Msk) >> R_FLXA0_FREILS_AERRL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_AERR_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_error       |= (uint32_t) FR_ERROR_ACCESS_ERROR;
    }
}

/***************************************************************************************************************//**
 * Handling the error FIFO function of line interrupts
 *
 * @param[in]     p_fr_reg      Pointer to FLEXRAY base register for this unit
 * @param[out]    p_error       Pointer to error of FLEXRAY module
 * @param[in]     line_sel      Line interrupt select to handle the operation
 * @param[in]     freir         Value of FlexRay Error Interrupt Register
 * @param[in]     freies        Value of FlexRay Error Interrupt Enable Set Register
 *****************************************************************************************************************/
static inline void r_fr_line_error_fifo (volatile R_FLXA0_Type * p_fr_reg,
                                         uint32_t              * p_error,
                                         fr_line_sel_t           line_sel,
                                         uint32_t                freir,
                                         uint32_t                freies)
{
    /* Check Receive FIFO Overrun Flag */
    if ((0U != ((freir & freies) & R_FLXA0_FREIR_RFO_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_RFOL_Msk) >> R_FLXA0_FREILS_RFOL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_RFO_Msk;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_error       |= (uint32_t) FR_ERROR_RECEIVE_FIFO_OVERRUN;
    }

    /* Check Empty FIFO Access Flag */
    if ((0U != ((freir & freies) & R_FLXA0_FREIR_EFA_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_EFAL_Msk) >> R_FLXA0_FREILS_EFAL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_EFA_Msk;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_error       |= (uint32_t) FR_ERROR_EMPTY_FIFO_ACCESS;
    }
}

/***************************************************************************************************************//**
 * Handling the error Synchronize Network of line interrupts
 *
 * @param[in]     p_fr_reg      Pointer to FLEXRAY base register for this unit
 * @param[out]    p_error       Pointer to error of FLEXRAY module
 * @param[in]     line_sel      Line interrupt select to handle the operation
 * @param[in]     freir         Value of FlexRay Error Interrupt Register
 * @param[in]     freies        Value of FlexRay Error Interrupt Enable Set Register
 *****************************************************************************************************************/
static inline void r_fr_line_error_sync (volatile R_FLXA0_Type * p_fr_reg,
                                         uint32_t              * p_error,
                                         fr_line_sel_t           line_sel,
                                         uint32_t                freir,
                                         uint32_t                freies)
{
    /* Check Sync Frames Below Minimum Flag */
    if ((0U != ((freir & freies) & R_FLXA0_FREIR_SFBM_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_SFBML_Msk) >> R_FLXA0_FREILS_SFBML_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_SFBM_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if ((0U != (p_fr_reg->FREIR & R_FLXA0_FREIR_CCF_Msk)) &&                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            ((0U != (p_fr_reg->FRSFS & R_FLXA0_FRSFS_MOCS_Msk)) ||                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
             (0U != (p_fr_reg->FRSFS & R_FLXA0_FRSFS_MRCS_Msk))))                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            *p_error |= (uint32_t) FR_ERROR_SYNC_FRAME_BELOW;
        }
    }

    /* Check Sync Frame Overflow Flag */
    if ((0U != ((freir & freies) & R_FLXA0_FREIR_SFO_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_SFOL_Msk) >> R_FLXA0_FREILS_SFOL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_SFO_Msk;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_error       |= (uint32_t) FR_ERROR_SYNC_FRAME_OVERFLOW;
    }
}

/***************************************************************************************************************//**
 * Handling the error send CHI Command of line interrupts
 *
 * @param[in]     p_fr_reg      Pointer to FLEXRAY base register for this unit
 * @param[out]    p_error       Pointer to error of FLEXRAY module
 * @param[in]     line_sel      Line interrupt select to handle the operation
 * @param[in]     freir         Value of FlexRay Error Interrupt Register
 * @param[in]     freies        Value of FlexRay Error Interrupt Enable Set Register
 *****************************************************************************************************************/
static inline void r_fr_line_error_cmd (volatile R_FLXA0_Type * p_fr_reg,
                                        uint32_t              * p_error,
                                        fr_line_sel_t           line_sel,
                                        uint32_t                freir,
                                        uint32_t                freies)
{
    /* Check Error Command */
    if ((0U != ((freir & freies) & FR_CMD_ERROR_MASK)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_CNAL_Msk) >> R_FLXA0_FREILS_CNAL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = FR_CMD_ERROR_MASK;                                                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_error       |= (uint32_t) FR_ERROR_COMMAND;
    }
}

/***************************************************************************************************************//**
 * Handling the error POC of line interrupts
 *
 * @param[in]     p_fr_reg      Pointer to FLEXRAY base register for this unit
 * @param[out]    p_error       Pointer to error of FLEXRAY module
 * @param[in]     line_sel      Line interrupt select to handle the operation
 * @param[in]     freir         Value of FlexRay Error Interrupt Register
 * @param[in]     freies        Value of FlexRay Error Interrupt Enable Set Register
 *****************************************************************************************************************/
static inline void r_fr_line_error_poc (volatile R_FLXA0_Type * p_fr_reg,
                                        uint32_t              * p_error,
                                        fr_line_sel_t           line_sel,
                                        uint32_t                freir,
                                        uint32_t                freies)
{
    /* Check POC Error Mode Changed Flag */
    if ((0U != ((freir & freies) & R_FLXA0_FREIR_PEMC_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_PEMCL_Msk) >> R_FLXA0_FREILS_PEMCL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_PEMC_Msk;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_error       |= (uint32_t) FR_ERROR_POC_ERROR_MODE_CHANGED;
    }

    /* Check Clock Correction Failure Flag */
    if ((0U != ((freir & freies) & R_FLXA0_FREIR_CCF_Msk)) &&
        ((uint32_t) line_sel == ((p_fr_reg->FREILS & R_FLXA0_FREILS_CCFL_Msk) >> R_FLXA0_FREILS_CCFL_Pos))) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_fr_reg->FREIR = (uint32_t) R_FLXA0_FREIR_CCF_Msk;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        *p_error       |= (uint32_t) FR_ERROR_CLOCK_CORRECTION_FAILURE;
    }
}

/***************************************************************************************************************//**
 * Handling the error of line interrupts
 *
 * @param[in]     p_ctrl        Pointer to FLEXRAY instance control block
 * @param[out]    p_args        Pointer to arguments on stack
 * @param[in]     line_sel      Line interrupt select to handle the operation
 *****************************************************************************************************************/
static inline void r_fr_line_error (fr_instance_ctrl_t * p_ctrl, fr_callback_args_t * p_args, fr_line_sel_t line_sel) /* PRQA S 3673 # Advisory R-8.13 */
{
    uint32_t freir  = p_ctrl->p_fr_reg->FREIR;                                                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t freies = p_ctrl->p_fr_reg->FREIES;                                                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    r_fr_line_error_channel(p_ctrl->p_fr_reg, &p_args->error, line_sel, freir, freies);
    r_fr_line_error_buffer(p_ctrl->p_fr_reg, &p_args->error, line_sel, freir, freies);
    r_fr_line_error_fifo(p_ctrl->p_fr_reg, &p_args->error, line_sel, freir, freies);
    r_fr_line_error_sync(p_ctrl->p_fr_reg, &p_args->error, line_sel, freir, freies);
    r_fr_line_error_cmd(p_ctrl->p_fr_reg, &p_args->error, line_sel, freir, freies);
    r_fr_line_error_poc(p_ctrl->p_fr_reg, &p_args->error, line_sel, freir, freies);
}

/***************************************************************************************************************//**
 * Execution line 0 isr and line 1 isr.
 *****************************************************************************************************************/
static inline void r_fr_line_interrupt (void)
{
    /* Get IRQ and context */
    IRQn_Type            irq      = R_FSP_CurrentIrqGet();
    fr_instance_ctrl_t * p_ctrl   = (fr_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    fr_callback_args_t   args     = {0};
    fr_line_sel_t        line_sel = FR_LINE_SEL_LINE_0;

    /* Get Line interrupt */
    if (irq == p_ctrl->p_cfg->line_1_irq)
    {
        line_sel = FR_LINE_SEL_LINE_1;
    }

    /* FlexRay Status Flag */
    r_fr_line_status(p_ctrl, &args, line_sel);

    /* FlexRay Error Flag */
    r_fr_line_error(p_ctrl, &args, line_sel);

    /* Set remaining arguments and call callback */
    args.p_context = p_ctrl->p_context;
    args.unit      = p_ctrl->p_cfg->unit;
    r_fr_call_callback(p_ctrl, &args);
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/

/***************************************************************************************************************//**
 * Line 0 ISR.
 *
 * Saves context if RTOS is used, clears interrupts, calls common error function, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void fr_line_0_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE
    /* Execution status and error flag */
    r_fr_line_interrupt();

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/***************************************************************************************************************//**
 * Line 1 ISR.
 *
 * Saves context if RTOS is used, clears interrupts, calls common error function, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void fr_line_1_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE
    /* Execution status and error flag */
    r_fr_line_interrupt();

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/***************************************************************************************************************//**
 * Timer 0 ISR.
 *
 * Saves context if RTOS is used, clears interrupts, calls common error function, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void fr_timer_0_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get IRQ and context */
    IRQn_Type            irq    = R_FSP_CurrentIrqGet();
    fr_instance_ctrl_t * p_ctrl = (fr_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    fr_callback_args_t   args   = {0};

    p_ctrl->p_fr_reg->FROS = (uint32_t) R_FLXA0_FROS_T0IS_Msk;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    args.status           |= (uint32_t) FR_STATUS_TIMER_0_EXECUTION;

    /* Set remaining arguments and call callback */
    args.p_context = p_ctrl->p_context;
    args.unit      = p_ctrl->p_cfg->unit;
    r_fr_call_callback(p_ctrl, &args);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/***************************************************************************************************************//**
 * Timer 1 ISR.
 *
 * Saves context if RTOS is used, clears interrupts, calls common error function, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void fr_timer_1_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get IRQ and context */
    IRQn_Type            irq    = R_FSP_CurrentIrqGet();
    fr_instance_ctrl_t * p_ctrl = (fr_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    fr_callback_args_t   args   = {0};

    p_ctrl->p_fr_reg->FROS = (uint32_t) R_FLXA0_FROS_T1IS_Msk;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    args.status           |= (uint32_t) FR_STATUS_TIMER_1_EXECUTION;

    /* Set remaining arguments and call callback */
    args.p_context = p_ctrl->p_context;
    args.unit      = p_ctrl->p_cfg->unit;
    r_fr_call_callback(p_ctrl, &args);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/***************************************************************************************************************//**
 * Timer 2 ISR.
 *
 * Saves context if RTOS is used, clears interrupts, calls common error function, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void fr_timer_2_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get IRQ and context */
    IRQn_Type            irq    = R_FSP_CurrentIrqGet();
    fr_instance_ctrl_t * p_ctrl = (fr_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    fr_callback_args_t   args   = {0};

    p_ctrl->p_fr_reg->FROS = (uint32_t) R_FLXA0_FROS_T2IS_Msk;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    args.status           |= (uint32_t) FR_STATUS_TIMER_2_EXECUTION;

    /* Set remaining arguments and call callback */
    args.p_context = p_ctrl->p_context;
    args.unit      = p_ctrl->p_cfg->unit;
    r_fr_call_callback(p_ctrl, &args);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/***************************************************************************************************************//**
 * FIFO Data Available ISR.
 *
 * Saves context if RTOS is used, clears interrupts, calls common error function, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void fr_fifo_data_available_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get IRQ and context */
    IRQn_Type            irq    = R_FSP_CurrentIrqGet();
    fr_instance_ctrl_t * p_ctrl = (fr_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    fr_callback_args_t   args   = {0};

    p_ctrl->p_fr_reg->FROTS = (uint32_t) R_FLXA0_FROTS_FIS_Msk;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    args.status            |= (uint32_t) FR_STATUS_FIFO_TRANSFER;

    /* Set remaining arguments and call callback */
    args.p_context = p_ctrl->p_context;
    args.unit      = p_ctrl->p_cfg->unit;
    r_fr_call_callback(p_ctrl, &args);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/***************************************************************************************************************//**
 * Output Transfer Done ISR.
 *
 * Saves context if RTOS is used, clears interrupts, calls common error function, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void fr_fifo_trans_warning_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get IRQ and context */
    IRQn_Type            irq    = R_FSP_CurrentIrqGet();
    fr_instance_ctrl_t * p_ctrl = (fr_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    fr_callback_args_t   args   = {0};

    p_ctrl->p_fr_reg->FROTS = (uint32_t) R_FLXA0_FROTS_FWIS_Msk;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    args.error             |= (uint32_t) FR_ERROR_FIFO_TRANSFER_OVERWRITE;

    /* Set remaining arguments and call callback */
    args.p_context = p_ctrl->p_context;
    args.unit      = p_ctrl->p_cfg->unit;
    r_fr_call_callback(p_ctrl, &args);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/***************************************************************************************************************//**
 * Output Transfer Warning ISR.
 *
 * Saves context if RTOS is used, clears interrupts, calls common error function, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void fr_out_trans_warning_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get IRQ and context */
    IRQn_Type            irq    = R_FSP_CurrentIrqGet();
    fr_instance_ctrl_t * p_ctrl = (fr_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    fr_callback_args_t   args   = {0};

    p_ctrl->p_fr_reg->FROTS = (uint32_t) R_FLXA0_FROTS_OWIS_Msk;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    args.error             |= (uint32_t) FR_ERROR_OUTPUT_TRANSFER_OVERWRITE;

    /* Set remaining arguments and call callback */
    args.p_context = p_ctrl->p_context;
    args.unit      = p_ctrl->p_cfg->unit;
    r_fr_call_callback(p_ctrl, &args);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/***************************************************************************************************************//**
 * Output Transfer Done ISR.
 *
 * Saves context if RTOS is used, clears interrupts, calls common error function, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void fr_out_trans_done_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get IRQ and context */
    IRQn_Type            irq    = R_FSP_CurrentIrqGet();
    fr_instance_ctrl_t * p_ctrl = (fr_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    fr_callback_args_t   args   = {0};

    p_ctrl->p_fr_reg->FROTS = (uint32_t) R_FLXA0_FROTS_OTIS_Msk;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    args.status            |= (uint32_t) FR_STATUS_OUTPUT_TRANSFER;

    /* Set remaining arguments and call callback */
    args.p_context = p_ctrl->p_context;
    args.unit      = p_ctrl->p_cfg->unit;
    r_fr_call_callback(p_ctrl, &args);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/***************************************************************************************************************//**
 * Input Queue Full ISR.
 *
 * Saves context if RTOS is used, clears interrupts, calls common error function, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void fr_input_queue_full_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get IRQ and context */
    IRQn_Type            irq    = R_FSP_CurrentIrqGet();
    fr_instance_ctrl_t * p_ctrl = (fr_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    fr_callback_args_t   args   = {0};

    p_ctrl->p_fr_reg->FRITS = (uint32_t) R_FLXA0_FRITS_IQFIS_Msk;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    args.status            |= (uint32_t) FR_STATUS_INPUT_QUEUE_FULL;

    /* Set remaining arguments and call callback */
    args.p_context = p_ctrl->p_context;
    args.unit      = p_ctrl->p_cfg->unit;
    r_fr_call_callback(p_ctrl, &args);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/***************************************************************************************************************//**
 * Input Queue Empty ISR.
 *
 * Saves context if RTOS is used, clears interrupts, calls common error function, and restores context if RTOS is used.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void fr_input_queue_empty_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Get IRQ and context */
    IRQn_Type            irq    = R_FSP_CurrentIrqGet();
    fr_instance_ctrl_t * p_ctrl = (fr_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    fr_callback_args_t   args   = {0};

    p_ctrl->p_fr_reg->FRITS = (uint32_t) R_FLXA0_FRITS_IQEIS_Msk;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    args.status            |= (uint32_t) FR_STATUS_INPUT_QUEUE_EMPTY;

    /* Set remaining arguments and call callback */
    args.p_context = p_ctrl->p_context;
    args.unit      = p_ctrl->p_cfg->unit;
    r_fr_call_callback(p_ctrl, &args);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}
