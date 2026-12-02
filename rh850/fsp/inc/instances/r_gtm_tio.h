/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_TIO
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */
#ifndef R_GTM_TIO_H
#define R_GTM_TIO_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_gtm_tio_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "TIO" in ASCII, used to determine if instance is open. */
#define GTM_TIO_OPEN                    (0x0054494FU)
#define GTM_TIO_CLOSE                   (0x00000000U)

#define GTM_TIO_CHANNELS_PER_GROUP      (8U)
#define GTM_TIO_GROUP_COUNT_MAX         (1U)
#define GTM_TIO_QUAD_COUNT_PER_GROUP    (2U)

/* Shared GTM ISR context is available only if both macros are true. */
#define GTM_TIO_ISR_MAX_ENTRIES         (240U)                                                                         // 24 channels per instance (divided equally into 3 groups), up to 10 instances.

/* Device-specific TIO cluster index span and validity masks. */
#if (1U == BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE)                                                                        /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */

 #define GTM_TIO_CLS_COUNT              (1U)                                                                           ///< Highest CLS index is 0.
 #define GTM_TIO_VALID_CLS_MASK         ((1U << 0U))
 #define GTM_TIO_VALID_CLS_IRQ_MASK     ((1U << 0U))                                                                   /* PRQA S 1534 # Advisory R-2.5 */

#elif (2U == BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE)                                                                      /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */

 #define GTM_TIO_CLS_COUNT              (3U)                                                                           ///< Highest CLS index is 2.
 #define GTM_TIO_VALID_CLS_MASK         ((1U << 1U) | (1U << 2U))
 #define GTM_TIO_VALID_CLS_IRQ_MASK     ((1U << 1U) | (1U << 2U))                                                      /* PRQA S 1534 # Advisory R-2.5 */

#elif (4U == BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE)                                                                      /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */

 #define GTM_TIO_CLS_COUNT              (5U)                                                                           ///< Highest CLS index is 4.
 #define GTM_TIO_VALID_CLS_MASK         ((1U << 1U) | (1U << 2U) | (1U << 3U) | (1U << 4U))
 #define GTM_TIO_VALID_CLS_IRQ_MASK     ((1U << 1U) | (1U << 2U) | (1U << 3U) | (1U << 4U))                            /* PRQA S 1534 # Advisory R-2.5 */

#elif (5U == BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE)                                                                      /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */

 #define GTM_TIO_CLS_COUNT              (7U)                                                                           ///< Highest CLS index is 6.
 #define GTM_TIO_VALID_CLS_MASK         ((1U << 1U) | (1U << 2U) | (1U << 3U) | (1U << 4U) | (1U << 6U))
 #define GTM_TIO_VALID_CLS_IRQ_MASK     ((1U << 1U) | (1U << 2U) | (1U << 3U) | (1U << 4U) | (1U << 6U))               /* PRQA S 1534 # Advisory R-2.5 */

#elif (8U == BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE)                                                                      /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */

 #define GTM_TIO_CLS_COUNT              (10U)                                                                          ///< Highest CLS index is 9.
 #define GTM_TIO_VALID_CLS_MASK         ((1U << 1U) | (1U << 2U) | (1U << 3U) | (1U << 4U) | (1U << 6U) | (1U << 7U) | \
                                         (1U << 8U) | (1U << 9U))
 #define GTM_TIO_VALID_CLS_IRQ_MASK     ((1U << 1U) | (1U << 2U) | (1U << 3U) | (1U << 4U) | (1U << 6U) | (1U << 7U) | /* PRQA S 1534 # Advisory R-2.5 */ \
                                         (1U << 8U) | (1U << 9U))
#endif

/* True if the CLS index implements TIO on this device. */
#define GTM_TIO_CLS_IS_VALID(cls)    ((((uint32_t) (cls) < (uint32_t) GTM_TIO_CLS_COUNT) && /* PRQA S 3472 # Advisory D-4.9 */ \
                                       (((((uint32_t) GTM_TIO_VALID_CLS_MASK) >> ((uint32_t) (cls) & 31U)) & 1U) !=            \
                                        0U)))

/* Bit offset for select source of RS_CLKEN[g][6:6] and RS_CLKEN[g][7:7] for channels [g]*8 .. [g]*8+7*/
#define GTM_TIO_SEL_RSEL_CTRL1_CLKEN6_SHIFT       (24U)
#define GTM_TIO_SEL_RSEL_CTRL1_CLKEN7_SHIFT       (28U)

/* Bit offset for SEL_TB1_[g] / SEL_TB2_[g] of TIO[i]_RSEL_CTRL2 register within each Group g = 0..2. */
#define GTM_TIO_RSEL_CTRL2_SEL_TB1_OFFSET         (4U)
#define GTM_TIO_RSEL_CTRL2_SEL_TB2_OFFSET         (8U)

#define GTM_TIO_IRQ_NOTIFY_VALID_MASK             (0X3FU)                                                     ///< Valid bits: Basic = 0x1F (S_RE,S_FE,O_RE,O_FE,UPDATE); Plus adds PL_EVT (0x3F).

/* TIO[i]_G[g]_ISEL[q]_CTRL1 bit-field definitions */
#define GTM_TIO_ISEL_CTRL1_LUT2_WIDTH             (4U)                                                        ///< Width of LUT2_k field (4 bits).
#define GTM_TIO_ISEL_CTRL1_LUT2_MASK              (0xFU)                                                      ///< Mask for one LUT2_k field.
#define GTM_TIO_ISEL_CTRL1_OUT_SEL_BASE_SHIFT     (16U)                                                       ///< OUT_SEL0 at bit 16.
#define GTM_TIO_ISEL_CTRL1_WRITE_EN_BASE_SHIFT    (24U)                                                       ///< WRITE_EN0 at bit 24.

/* LUT2_k shift: k=0 to 0, k=1 to 4, k=2 to 8, k=3 to 12 */
#define GTM_TIO_ISEL_CTRL1_LUT2_SHIFT(k)             ((uint32_t) (k) * GTM_TIO_ISEL_CTRL1_LUT2_WIDTH)         /* PRQA S 3472 # Advisory D-4.9 */

/* OUT_SEL_k shift: k=0 to 16, k=1 to 17, k=2 to 18, k=3 to 19 */
#define GTM_TIO_ISEL_CTRL1_OUT_SEL_SHIFT(k)          (GTM_TIO_ISEL_CTRL1_OUT_SEL_BASE_SHIFT + (uint32_t) (k)) /* PRQA S 3472 # Advisory D-4.9 */

/* WRITE_EN_k shift: k=0 to 24, k=1 to 25, k=2 to 26, k=3 to 27 */
#define GTM_TIO_ISEL_CTRL1_WRITE_EN_SHIFT(k)         (GTM_TIO_ISEL_CTRL1_WRITE_EN_BASE_SHIFT + (uint32_t) (k))

/* Field masks */
#define GTM_TIO_ISEL_CTRL1_LUT2_FIELD_MASK(k)        ((uint32_t) GTM_TIO_ISEL_CTRL1_LUT2_MASK <<               /* PRQA S 3472 # Advisory D-4.9 */ \
                                                      GTM_TIO_ISEL_CTRL1_LUT2_SHIFT(k))
#define GTM_TIO_ISEL_CTRL1_OUT_SEL_FIELD_MASK(k)     ((uint32_t) 0x1U << GTM_TIO_ISEL_CTRL1_OUT_SEL_SHIFT(k))  /* PRQA S 3472 # Advisory D-4.9 */
#define GTM_TIO_ISEL_CTRL1_WRITE_EN_FIELD_MASK(k)    ((uint32_t) 0x1U << GTM_TIO_ISEL_CTRL1_WRITE_EN_SHIFT(k)) /* PRQA S 3472 # Advisory D-4.9 */

/* TIO[i]_G[g]_ISEL[q]_CTRL2 bit-field definitions */
#define GTM_TIO_ISEL_CTRL2_LUT3_SHIFT          (0U)                                                            ///< LUT3[7:0].
#define GTM_TIO_ISEL_CTRL2_LUT3_MASK           (0xFFU)
#define GTM_TIO_ISEL_CTRL2_QOUT_SEL_SHIFT      (16U)                                                           ///< QOUT_SEL[17:16].
#define GTM_TIO_ISEL_CTRL2_QOUT_SEL_MASK       (0x3U)
#define GTM_TIO_ISEL_CTRL2_LUT3IN_SEL_SHIFT    (20U)                                                           ///< LUT3IN_SEL[22:20].
#define GTM_TIO_ISEL_CTRL2_LUT3IN_SEL_MASK     (0x7U)

/* Combined write mask for CTRL2 */
#define GTM_TIO_ISEL_CTRL2_WRITE_MASK                                                     \
    (((uint32_t) GTM_TIO_ISEL_CTRL2_LUT3_MASK << GTM_TIO_ISEL_CTRL2_LUT3_SHIFT) |         \
     ((uint32_t) GTM_TIO_ISEL_CTRL2_QOUT_SEL_MASK << GTM_TIO_ISEL_CTRL2_QOUT_SEL_SHIFT) | \
     ((uint32_t) GTM_TIO_ISEL_CTRL2_LUT3IN_SEL_MASK << GTM_TIO_ISEL_CTRL2_LUT3IN_SEL_SHIFT))

/* Build CTRL2 value from components */
#define GTM_TIO_ISEL_CTRL2_VALUE(lut3, qout_sel, lut3in_mask) /* PRQA S 3472 # Advisory D-4.9 */         \
    ((((uint32_t) (lut3) & GTM_TIO_ISEL_CTRL2_LUT3_MASK) << GTM_TIO_ISEL_CTRL2_LUT3_SHIFT) |             \
     (((uint32_t) (qout_sel) & GTM_TIO_ISEL_CTRL2_QOUT_SEL_MASK) << GTM_TIO_ISEL_CTRL2_QOUT_SEL_SHIFT) | \
     (((uint32_t) (lut3in_mask) & GTM_TIO_ISEL_CTRL2_LUT3IN_SEL_MASK) << GTM_TIO_ISEL_CTRL2_LUT3IN_SEL_SHIFT))

/* TIO[i]_G[g]_CH[c]_IRQ_FORCINT bit definitions */
#define GTM_TIO_IRQ_FORCINT_BIT(intr_source)                     ((uint32_t) 1U << (uint32_t) (intr_source)) /* PRQA S 3472 # Advisory D-4.9 */

/* GTM global register file write-protection control (GTM0_CTRL.RF_PROT). */

#define GTM_TIO_GLOBAL_WRITE_PROTECT_DISABLE    (0U)                                                         ///< Disable write-protection.

#define GTM_TIO_PACK_LUT3IN_MASK(sel0, sel1, sel2)                                                           /* PRQA S 3472 # Advisory D-4.9 */ \
    ((uint8_t) ((((uint8_t) (sel0) & 0x1U) << 0U) |                                                                                             \
                (((uint8_t) (sel1) & 0x1U) << 1U) |                                                                                             \
                (((uint8_t) (sel2) & 0x1U) << 2U)))

/* ISR context table: fixed 3 groups x 8 channels = 24 slots per CLS,
 * matching max TIO topology (spec [1]). Layout is independent of
 * GTM_TIO_GROUP_COUNT_MAX for forward compatibility.
 */
#define GTM_TIO_ISR_GROUPS_RESERVED_PER_CLS     (3U)                         ///< Groups reserved per CLS in ISR table.
#define GTM_TIO_ISR_SLOTS_PER_GROUP             (GTM_TIO_CHANNELS_PER_GROUP) ///< ISR slots per group (= 8).
#define GTM_TIO_ISR_SLOTS_PER_CLS \
    (GTM_TIO_ISR_GROUPS_RESERVED_PER_CLS * GTM_TIO_ISR_SLOTS_PER_GROUP)      ///< ISR slots per CLS (= 24).

/* GTM_TIO_ISR_CTX_INDEX(cls, group, local_c):
 *   Compute index into gp_gtm_tio_isr_context[].
 *   Note: local_c MUST be hw_reg_cache.c (0..7), NOT hw_reg_cache.channel.
 */
#define GTM_TIO_ISR_CTX_INDEX(cls, group, local_c)                           /* PRQA S 3472 # Advisory D-4.9 */ \
    (((uint32_t) (cls) * GTM_TIO_ISR_SLOTS_PER_CLS) +                                                           \
     ((uint32_t) (group) * GTM_TIO_ISR_SLOTS_PER_GROUP) +                                                       \
     ((uint32_t) (local_c)))

/* GTM_TIO_ATOMIC_MASK(ch):
 *   Atomic one-bit mask for TIO multi-channel S/C/I registers (write-one set/clear/toggle).
 *   Use this mask with TIO_S* / TIO_C* / TIO_I* registers to avoid RMW and race in multi-core.
 */
#define GTM_TIO_ATOMIC_MASK(ch)                       ((uint32_t) 1U << (uint32_t) (ch)) /* PRQA S 3472 # Advisory D-4.9 */

/* TIOplus functionality available. */
#define GTM_TIO_PLUS_FUNCTIONALITY_AVAILABLE    (1U)

/* Width of bit field MODE in TIO[i]_G[g]_OP_USAGE register. */
#define GTM_TIO_OP_USAGE_MODE_WIDTH             (3U)

/* GTM_TIO_OP_USAGE_MODE_SHIFT(ch):
 *   Returns the starting bit position of the MODE field for channel (ch)
 *   in the TIO[i]_G[g]_OP_USAGE register.
 *
 *   Each MODE field occupies 3 bits:
 *     MODE0 -> bits [2:0]
 *     MODE1 -> bits [5:3]
 *     ...
 *     MODE7 -> bits [23:21]
 */
#define GTM_TIO_OP_USAGE_MODE_SHIFT(ch)    ((uint32_t) (ch) * (uint32_t) GTM_TIO_OP_USAGE_MODE_WIDTH) /* PRQA S 3472 # Advisory D-4.9 */

/* GTM_TIO_OP_USAGE_MODE_MASK(ch):
 *   Returns the 3-bit mask for the MODE field corresponding to channel (ch)
 *   in the TIO[i]_G[g]_OP_USAGE register.
 *
 *   This mask is typically used to clear or isolate MODE[c]
 *   before writing a new value.
 */
#define GTM_TIO_OP_USAGE_MODE_MASK(ch)     ((uint32_t) 0x7U << GTM_TIO_OP_USAGE_MODE_SHIFT(ch))       /* PRQA S 3472 # Advisory D-4.9 */

/* GTM_TIO_OP_USAGE_WRITE_EN(ch):
 *   Enable writing of corresponding bit field MODE in TIO[i]_G[g]_OP_USAGE register.
 *   WRITE_EN0 in bit 24, WRITE_EN1 in bit 25,.. , WRITE_EN7 in bit 31.
 */
#define GTM_TIO_OP_USAGE_WRITE_EN(ch)      ((uint32_t) 1U << ((uint32_t) (ch) + 24U))                 /* PRQA S 3472 # Advisory D-4.9 */

/* GTM_TIO_S_RESOURCE_CNT_COND_OFFSET:
 *   Bit position of the CNT_COND field in the S resource - Counter.
 *   CNT_COND occupies bits [26 : 24] in TIO[i]_G[g]_CH[c]_SINST_COUNT /
 *                                       TIO[i]_G[g]_CH[c]_SINST_COUNT12 register.
 *
 *   CMD bitfield layout in TIO[i]_G[g]_CH[c]_SINST:
 *      CNT_COND = CMD[2:0]
 */
#define GTM_TIO_S_RESOURCE_CNT_COND_OFFSET          (0U)

/* GTM_TIO_S_RESOURCE_CNT_ITERATIONS_OFFSET:
 *   Bit position of the CNT_ITERATIONS field in the S resource - Counter.
 *   CNT_ITERATIONS occupies bits [28 : 27] in TIO[i]_G[g]_CH[c]_SINST_COUNT /
 *                                             TIO[i]_G[g]_CH[c]_SINST_COUNT12 register.
 *
 *   CMD bitfield layout in TIO[i]_G[g]_CH[c]_SINST:
 *      CNT_ITERATIONS = CMD[4:3]
 */
#define GTM_TIO_S_RESOURCE_CNT_ITERATIONS_OFFSET    (3U)

/* GTM_TIO_S_RESOURCE_CMD_ACTIVE_OFFSET:
 *   Bit position of the CMD_ACTIVE field in the S resource - Counter.
 *   CMD_ACTIVE occupies bit [29] in TIO[i]_G[g]_CH[c]_SINST_COUNT /
 *                                   TIO[i]_G[g]_CH[c]_SINST_COUNT12 register.
 *
 *   CMD bitfield layout in TIO[i]_G[g]_CH[c]_SINST:
 *      CMD_ACTIVE = CMD[5]
 */
#define GTM_TIO_S_RESOURCE_CMD_ACTIVE_OFFSET        (5U)

/* GTM_TIO_WRITE_SINST_CMD(cnt_cond, cnt_iterations, cmd_active):
 *   Builds the S resource - Command value by packing:
 *     - CNT_COND       into bits [26 : 24]
 *     - CNT_ITERATIONS into bits [28 : 27]
 *     - CMD_ACTIVE     into bit  [29]
 *
 *   The input values are masked to their valid bit widths before shifting:
 *     - cnt_cond       : 3 bits
 *     - cnt_iterations : 2 bits
 *     - cmd_active     : 1 bit
 */
#define GTM_TIO_WRITE_SINST_CMD(cnt_cond, cnt_iterations, cmd_active) /* PRQA S 3472 # Advisory D-4.9 */ \
    ((((uint32_t) (cmd_active) & 0x1U) << GTM_TIO_S_RESOURCE_CMD_ACTIVE_OFFSET) |                        \
     (((uint32_t) (cnt_iterations) & 0x3U) << GTM_TIO_S_RESOURCE_CNT_ITERATIONS_OFFSET) |                \
     (((uint32_t) (cnt_cond) & 0x7U) << GTM_TIO_S_RESOURCE_CNT_COND_OFFSET))

/* GTM_TIO_S_RESOURCE_OPA_OFFSET:
 *   Bit position of the OPA field in the S resource - Counter.
 *   OPA occupies bits [11 : 0] in the TIO[i]_G[g]_CH[c]_SINST_COUNT12 register.
 */
#define GTM_TIO_S_RESOURCE_OPA_OFFSET    (0U)

/* GTM_TIO_S_RESOURCE_OPB_OFFSET:
 *   Bit position of the OPB field in the S resource - Counter.
 *   OPB occupies bits [23 : 12] in the TIO[i]_G[g]_CH[c]_SINST_COUNT12 register.
 */
#define GTM_TIO_S_RESOURCE_OPB_OFFSET    (12U)

/* GTM_TIO_WRITE_SINST_COUNT12_OP(opa, opb):
 *   Builds the S resource - Operand value by packing:
 *     - OPA into bits [11 : 0]
 *     - OPB into bits [23 : 12]
 *
 *   The input values are masked to their valid bit widths before shifting:
 *     - opa : 12 bits
 *     - opb : 12 bits
 */
#define GTM_TIO_WRITE_SINST_COUNT12_OP(opa, opb) /* PRQA S 3472 # Advisory D-4.9 */ \
    ((((uint32_t) (opb) & 0xFFFU) << GTM_TIO_S_RESOURCE_OPB_OFFSET) |               \
     (((uint32_t) (opa) & 0xFFFU) << GTM_TIO_S_RESOURCE_OPA_OFFSET))

/* GTM_TIO_O_RESOURCE_SHIFT_LEN_OFFSET:
 *   Bit position of the SHIFT_LEN field in the O resource - Shift left / Shift right.
 *   SHIFT_LEN occupies bits [28 : 24] in the TIO[i]_G[g]_CH[c]_OINST_SHIFT register.
 *
 *   CMD bitfield layout in TIO[i]_G[g]_CH[c]_OINST:
 *      SHIFT_LEN = CMD[4:0]
 */
#define GTM_TIO_O_RESOURCE_SHIFT_LEN_OFFSET     (0U)

/* GTM_TIO_O_RESOURCE_CMD_ACTIVE_OFFSET:
 *   Bit position of the CMD_ACTIVE field in the O resource - Shift left / Shift right.
 *   CMD_ACTIVE occupies bit [29] in the TIO[i]_G[g]_CH[c]_OINST_SHIFT register.
 *
 *   CMD bitfield layout in TIO[i]_G[g]_CH[c]_OINST:
 *      CMD_ACTIVE = CMD[5]
 */
#define GTM_TIO_O_RESOURCE_CMD_ACTIVE_OFFSET    (5U)

/* GTM_TIO_WRITE_OINST_SHIFT_CMD(shift_len, cmd_active):
 *   Builds the O resource - Command value by packing:
 *     - SHIFT_LEN  into bits [28 : 24]
 *     - CMD_ACTIVE into bit  [29]
 *
 *   The input values are masked to their valid bit widths before shifting:
 *     - shift_len  : 5 bits
 *     - cmd_active : 1 bit
 */
#define GTM_TIO_WRITE_OINST_SHIFT_CMD(shift_len, cmd_active) /* PRQA S 3472 # Advisory D-4.9 */ \
    ((((uint32_t) (cmd_active) & 0x1U) << GTM_TIO_O_RESOURCE_CMD_ACTIVE_OFFSET) |               \
     (((uint32_t) (shift_len) & 0x1FU) << GTM_TIO_O_RESOURCE_SHIFT_LEN_OFFSET))

/* GTM_TIO_O_RESOURCE_O_ACTION_OFFSET:
 *   Bit position of the O_ACTION field in the O resource - Capture / Compare (3 types).
 *   O_ACTION occupies bits [25 : 24] in the TIO[i]_G[g]_CH[c]_OINST_CAP /
 *                                           TIO[i]_G[g]_CH[c]_OINST_COMP /
 *                                           TIO[i]_G[g]_CH[c]_OINST_COMP12 register.
 *
 *   CMD bitfield layout in TIO[i]_G[g]_CH[c]_OINST:
 *      O_ACTION = CMD[1:0]
 */
#define GTM_TIO_O_RESOURCE_O_ACTION_OFFSET         (0U)

/* GTM_TIO_O_RESOURCE_SEL_TB_OFFSET:
 *   Bit position of the SEL_TB field in the O resource - Capture / Compare (3 types).
 *   SEL_TB occupies bits [27 : 26] in the TIO[i]_G[g]_CH[c]_OINST_CAP /
 *                                         TIO[i]_G[g]_CH[c]_OINST_COMP /
 *                                         TIO[i]_G[g]_CH[c]_OINST_COMP12 register.
 *
 *   CMD bitfield layout in TIO[i]_G[g]_CH[c]_OINST:
 *      SEL_TB = CMD[3:2]
 */
#define GTM_TIO_O_RESOURCE_SEL_TB_OFFSET           (2U)

/* GTM_TIO_O_RESOURCE_CMD_ACTIVE_CC_OFFSET:
 *   Bit position of the CMD_ACTIVE_CC field in the O resource - Capture / Compare (3 types).
 *   CMD_ACTIVE_CC occupies bits [29 : 28] in the TIO[i]_G[g]_CH[c]_OINST_CAP /
 *                                                TIO[i]_G[g]_CH[c]_OINST_COMP /
 *                                                TIO[i]_G[g]_CH[c]_OINST_COMP12 register.
 *
 *   CMD bitfield layout in TIO[i]_G[g]_CH[c]_OINST:
 *      CMD_ACTIVE_CC = CMD[5:4]
 */
#define GTM_TIO_O_RESOURCE_CMD_ACTIVE_CC_OFFSET    (4U)

/* GTM_TIO_WRITE_OINST_CAP_COMP_COMP12_CMD(o_action, sel_tb, cmd_active_cc):
 *   Builds the O resource - Command value by packing:
 *     - O_ACTION      into bits [25 : 24]
 *     - SEL_TB        into bits [27 : 26]
 *     - CMD_ACTIVE_CC into bits [29 : 28]
 *
 *   The input values are masked to their valid bit widths before shifting:
 *     - o_action      : 2 bits
 *     - sel_tb        : 2 bits
 *     - cmd_active_cc : 2 bits
 */
#define GTM_TIO_WRITE_OINST_CAP_COMP_COMP12_CMD(o_action, sel_tb, cmd_active_cc) /* PRQA S 3472 # Advisory D-4.9 */ \
    ((((uint32_t) (cmd_active_cc) & 0x3U) << GTM_TIO_O_RESOURCE_CMD_ACTIVE_CC_OFFSET) |                             \
     (((uint32_t) (sel_tb) & 0x3U) << GTM_TIO_O_RESOURCE_SEL_TB_OFFSET) |                                           \
     (((uint32_t) (o_action) & 0x3U) << GTM_TIO_O_RESOURCE_O_ACTION_OFFSET))

/* GTM_TIO_O_RESOURCE_OPA_OFFSET:
 *   Bit position of the OPA field in the O resource - Compare (3 types).
 *   OPA occupies bits [11 : 0] in the TIO[i]_G[g]_CH[c]_OINST_COMP12 register.
 */
#define GTM_TIO_O_RESOURCE_OPA_OFFSET    (0U)

/* GTM_TIO_O_RESOURCE_OPB_OFFSET:
 *   Bit position of the OPB field in the O resource - Compare (3 types).
 *   OPB occupies bits [23 : 12] in the TIO[i]_G[g]_CH[c]_OINST_COMP12 register.
 */
#define GTM_TIO_O_RESOURCE_OPB_OFFSET    (12U)

/* GTM_TIO_WRITE_OINST_COMP12_OP(opa, opb):
 *   Builds the O resource - Operand value by packing:
 *     - OPA into bits [11 : 0]
 *     - OPB into bits [23 : 12]
 *
 *   The input values are masked to their valid bit widths before shifting:
 *     - opa : 12 bits
 *     - opb : 12 bits
 */
#define GTM_TIO_WRITE_OINST_COMP12_OP(opa, opb) /* PRQA S 3472 # Advisory D-4.9 */ \
    ((((uint32_t) (opb) & 0xFFFU) << GTM_TIO_O_RESOURCE_OPB_OFFSET) |              \
     (((uint32_t) (opa) & 0xFFFU) << GTM_TIO_O_RESOURCE_OPA_OFFSET))

/* TIO interrupt cause bit masks. These values map directly to TIO_G_CH_IRQ_NOTIFY bits. */
#define GTM_TIO_INTERRUPT_CAUSE_NONE          (0x00U) ///< No interrupt cause.
#define GTM_TIO_INTERRUPT_CAUSE_S_RE          (0x01U) ///< Rising edge detected on S[c].
#define GTM_TIO_INTERRUPT_CAUSE_S_FE          (0x02U) ///< Falling edge detected on S[c].
#define GTM_TIO_INTERRUPT_CAUSE_O_RE          (0x04U) ///< Rising edge detected on O[c].
#define GTM_TIO_INTERRUPT_CAUSE_O_FE          (0x08U) ///< Falling edge detected on O[c].
#define GTM_TIO_INTERRUPT_CAUSE_UPDATE        (0x10U) ///< Channel update event.
#define GTM_TIO_INTERRUPT_CAUSE_PL_EVT        (0x20U) ///< TIO Plus PL event.
#define GTM_TIO_INTERRUPT_CAUSE_MASK_BASIC    (0x1FU) ///< All valid interrupt causes for basic TIO.
#define GTM_TIO_INTERRUPT_CAUSE_MASK_PLUS     (0x3FU) ///< All valid interrupt causes for TIO Plus.

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
typedef volatile R_GTM0_TIO_Type            gtm_tio_p_reg;
typedef volatile R_GTM0_TIO_CLS_Type        gtm_tio_p_cls;
typedef volatile R_GTM0_TIO_CLS_G_Type      gtm_tio_p_cls_g;
typedef volatile R_GTM0_TIO_CLS_G_CH_Type   gtm_tio_p_cls_ch;
typedef volatile R_GTM0_TIO_CLS_G_ISEL_Type gtm_tio_p_cls_isel;

/** GTM TIO hardware layout cache (derived from cfg at Open).
 *  This structure stores decoded indices and cached register block pointers to make
 *  register access in later APIs simpler and consistent.
 */
typedef struct st_gtm_tio_hw_reg_cache     /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t              cluster_index;    ///< TIO cluster index.
    uint8_t              channel;          ///< Global channel index (0..23) used by timer_cfg_t::channel.
    uint8_t              group;            ///< Group index inside a CLS: group = channel / GTM_TIO_CHANNELS_PER_GROUP.
    uint8_t              c;                ///< Local channel index inside a group: c = channel % GTM_TIO_CHANNELS_PER_GROUP (0..7).
    uint8_t              q;                ///< Quad index inside a group: q = c / 4 (0..1 for 8 channels).
    uint8_t              k;                ///< Index inside a quad: k = c % 4 (0..3).
    uint32_t             tio_plus;         ///< The state of bit field TIO_PLUS in TIO[i]_HW_CONF register.
    gtm_tio_p_reg      * p_reg;            ///< Base pointer: R_GTM0_TIO register block.
    gtm_tio_p_cls      * p_cls;            ///< Cached pointer to CLS register block: &p_reg->CLS[cls].
    gtm_tio_p_cls_g    * p_g;              ///< Cached pointer to group register block: &p_cls->G[group].
    gtm_tio_p_cls_ch   * p_ch;             ///< Cached pointer to channel register block: &p_g->CH[c].
    gtm_tio_p_cls_isel * p_isel;           ///< Cached pointer to ISEL quad block: &p_g->ISEL[q].
} gtm_tio_hw_reg_cache_t;

/** TIO Interrupt type. */
typedef enum e_gtm_tio_intr_type           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_INTR_TYPE_TRG_S_RE_IRQ   = 0U, ///< Interrupt of rising edge S[c]
    GTM_TIO_INTR_TYPE_TRG_S_FE_IRQ   = 1U, ///< Interrupt of falling edge S[c]
    GTM_TIO_INTR_TYPE_TRG_O_RE_IRQ   = 2U, ///< Interrupt of rising edge O[c]
    GTM_TIO_INTR_TYPE_TRG_O_FE_IRQ   = 3U, ///< Interrupt of falling edge O[c]
    GTM_TIO_INTR_TYPE_TRG_UPDATE_IRQ = 4U, ///< Interrupt for update of channel [c]
    GTM_TIO_INTR_TYPE_TRG_PL_EVT_IRQ = 5U, ///< Interrupt PL_EVT of channel [c]
} gtm_tio_intr_type_t;

/** Per-quad shared configuration state.. */
typedef struct st_gtm_tio_quad_state       /* PRQA S 1536 # Advisory R-2.4 */
{
    bool    configured;                    ///< Quad CTRL2 has been configured (Latched  valid).
    uint8_t ref_count;                     ///< Number of opened channels in this (cls, group, q).
    uint8_t qout_sel;                      ///< Latched CTRL2.QOUT_SEL (0..3).
    uint8_t lut3;                          ///< Latched CTRL2.LUT3 (8-bit truth table).
    uint8_t lut3in_mask;                   ///< Latched CTRL2.LUT3IN_SEL[2:0] packed mask.
    bool    lut2_k3_configured;            ///< LUT2OUT[u+3:u+3] has been configured for QOUT_SEL=LUT2OUT.
    uint8_t lut2_k3;                       ///< Latched CTRL1.LUT2_3 (4-bit truth table value).
} gtm_tio_quad_state_t;

/** Per group shared configure state. */
typedef struct st_gtm_tio_group_state      /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t  ref_count;                    ///< Number of opened channels in this (cls,group).
    uint32_t fupd_common_mask;             ///< Bit mask of channels for multi force update.
    uint32_t endis_common_mask;            ///< Bit mask of channels for enable channel.
    uint32_t opened_mask;                  ///< Bit mask of channels that have been opened..
    uint32_t started_mask;                 ///< Bit mask of channels currently enabled (ENDIS=1).
} gtm_tio_group_state_t;

/* Inputs:
 *   I0 = SYNC_OUT[c]
 *   I1 = O_OUT[c-1] (or 0 for c=0)
 *   Truth table bits (b3..b0):
 *   b0 = F(0,0), b1 = F(0,1), b2 = F(1,0), b3 = F(1,1)
 */

/** TIO LUT2 Mode. */
typedef enum e_gtm_tio_lut2_mode                                    /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_LUT2_MODE_CONST_0 = 0x0U,                               ///< (0000): LUT2OUT[c] = 0.
    GTM_TIO_LUT2_MODE_NOR     = 0x1U,                               ///< (0001): LUT2OUT[c] = ~(SYNC_OUT[c] | O_OUT[c-1]).
    GTM_TIO_LUT2_MODE_NOT_SYNC_OUT_AND_OOUT_PREV = 0x2U,            ///< (0010): LUT2OUT[c] = ~SYNC_OUT[c] &  O_OUT[c-1].
    GTM_TIO_LUT2_MODE_NOT_SYNC_OUT               = 0x3U,            ///< (0011): LUT2OUT[c] = ~SYNC_OUT[c].
    GTM_TIO_LUT2_MODE_SYNC_OUT_AND_NOT_OOUT_PREV = 0x4U,            ///< (0100): LUT2OUT[c] =  SYNC_OUT[c] & ~O_OUT[c-1].
    GTM_TIO_LUT2_MODE_NOT_OOUT_PREV              = 0x5U,            ///< (0101): LUT2OUT[c] = ~O_OUT[c-1].
    GTM_TIO_LUT2_MODE_XOR                     = 0x6U,               ///< (0110): LUT2OUT[c] =  SYNC_OUT[c] ^  O_OUT[c-1].
    GTM_TIO_LUT2_MODE_NAND                    = 0x7U,               ///< (0111): LUT2OUT[c] = ~(SYNC_OUT[c] & O_OUT[c-1]).
    GTM_TIO_LUT2_MODE_AND                     = 0x8U,               ///< (1000): LUT2OUT[c] =  SYNC_OUT[c] &  O_OUT[c-1].
    GTM_TIO_LUT2_MODE_XNOR                    = 0x9U,               ///< (1001): LUT2OUT[c] = ~(SYNC_OUT[c] ^ O_OUT[c-1]).
    GTM_TIO_LUT2_MODE_PASS_OOUT_PREV          = 0xAU,               ///< (1010): LUT2OUT[c] =  O_OUT[c-1].
    GTM_TIO_LUT2_MODE_SYNC_OUT_IMPL_OOUT_PREV = 0xBU,               ///< (1011): LUT2OUT[c] = ~SYNC_OUT[c] | O_OUT[c-1].
    GTM_TIO_LUT2_MODE_PASS_SYNC_OUT           = 0xCU,               ///< (1100): LUT2OUT[c] =  SYNC_OUT[c].
    GTM_TIO_LUT2_MODE_OOUT_PREV_IMPL_SYNC_OUT = 0xDU,               ///< (1101): LUT2OUT[c] = ~O_OUT[c-1] | SYNC_OUT[c].
    GTM_TIO_LUT2_MODE_OR      = 0xEU,                               ///< (1110): LUT2OUT[c] =  SYNC_OUT[c] | O_OUT[c-1].
    GTM_TIO_LUT2_MODE_CONST_1 = 0xFU,                               ///< (1111): LUT2OUT[c] = 1.
} gtm_tio_lut2_mode_t;

/** TIO Select signal for ISEL_OUT[c] where c =[q]*4+[k] */
typedef enum e_gtm_tio_out_sel                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_OUT_SEL_2_BIT_LOOKUP_TABLE = 0U,                        ///< Use 2-bit lookup table for channel c=[q]*4+[k]
    GTM_TIO_OUT_SEL_3_BIT_LOOKUP_TABLE = 1U,                        ///< Use 3-bit lookup table for channel c=[q]*4+[k]
} gtm_tio_out_sel_t;

/** Select source for ISEL_QOUT[q] signal in quad = [q]. */
typedef enum e_gtm_tio_qout_sel                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_QOUT_SEL_LUT3OUT          = 0U,                         ///< Use signal LUT3OUT.
    GTM_TIO_QOUT_SEL_ISEL_QOUT_PREV_Q = 1U,                         ///< Use signal ISEL_QOUT_PREV[q].
    GTM_TIO_QOUT_SEL_ISEL_QOUT_NEXT_Q = 2U,                         ///< Use signal ISEL_QOUT_NEXT[q].
    GTM_TIO_QOUT_SEL_LUT2OUT          = 3U,                         ///< Use signal LUT2OUT[[q]*4+3:[q]*4+3].
} gtm_tio_qout_sel_t;

/** TIO LUT3 preset mode.
 *  INPUT0, INPUT1 and INPUT2 are the three LUT3 inputs of the current quad.
 *
 *  Quad note:
 *  - channels 0..3 use quad 0 LUT3 inputs
 *  - channels 4..7 use quad 1 LUT3 inputs
 */
typedef enum e_gtm_tio_lut3_mode                                    /* PRQA S 1536 # Advisory R-2.4 */
{
    /* Constant output. */
    GTM_TIO_LUT3_MODE_ALWAYS_LOW  = 0x00U,                          ///< Output is always low.
    GTM_TIO_LUT3_MODE_ALWAYS_HIGH = 0xFFU,                          ///< Output is always high.

    /* Follow one input directly. */
    GTM_TIO_LUT3_MODE_INPUT0 = 0xAAU,                               ///< Output follows INPUT0.
    GTM_TIO_LUT3_MODE_INPUT1 = 0xCCU,                               ///< Output follows INPUT1.
    GTM_TIO_LUT3_MODE_INPUT2 = 0xF0U,                               ///< Output follows INPUT2.

    GTM_TIO_LUT3_MODE_NOT_INPUT0 = 0x55U,                           ///< Output follows inverted INPUT0.
    GTM_TIO_LUT3_MODE_NOT_INPUT1 = 0x33U,                           ///< Output follows inverted INPUT1.
    GTM_TIO_LUT3_MODE_NOT_INPUT2 = 0x0FU,                           ///< Output follows inverted INPUT2.

    /* Common 3-input logic. */
    GTM_TIO_LUT3_MODE_ALL_INPUTS_HIGH     = 0x80U,                  ///< Output is high only when INPUT0, INPUT1 and INPUT2 are all high.
    GTM_TIO_LUT3_MODE_ANY_INPUT_HIGH      = 0xFEU,                  ///< Output is high when any of INPUT0, INPUT1 or INPUT2 is high.
    GTM_TIO_LUT3_MODE_ODD_PARITY          = 0x96U,                  ///< Output is high when an odd number of inputs are high.
    GTM_TIO_LUT3_MODE_EVEN_PARITY         = 0x69U,                  ///< Output is high when an even number of inputs are high.
    GTM_TIO_LUT3_MODE_NOT_ALL_INPUTS_HIGH = 0x7FU,                  ///< Output is high unless all three inputs are high.
    GTM_TIO_LUT3_MODE_ALL_INPUTS_LOW      = 0x01U,                  ///< Output is high only when INPUT0, INPUT1 and INPUT2 are all low.

    /* Decision / voting logic. */
    GTM_TIO_LUT3_MODE_MAJORITY_HIGH    = 0xE8U,                     ///< Output is high when at least two inputs are high.
    GTM_TIO_LUT3_MODE_EXACTLY_ONE_HIGH = 0x16U,                     ///< Output is high when exactly one input is high.
    GTM_TIO_LUT3_MODE_EXACTLY_TWO_HIGH = 0x68U,                     ///< Output is high when exactly two inputs are high.

    /* Selection / mux logic. */
    GTM_TIO_LUT3_MODE_SELECT_BY_INPUT2     = 0xCAU,                 ///< Output = INPUT1 when INPUT2 is high, otherwise INPUT0.
    GTM_TIO_LUT3_MODE_SELECT_BY_INPUT2_ALT = 0xACU,                 ///< Output = INPUT0 when INPUT2 is high, otherwise INPUT1.

    /* Pairwise logic using INPUT0 and INPUT1 (INPUT2 ignored). */
    GTM_TIO_LUT3_MODE_INPUT0_AND_INPUT1     = 0x88U,                ///< Output = INPUT0 AND INPUT1. INPUT2 is ignored.
    GTM_TIO_LUT3_MODE_INPUT0_OR_INPUT1      = 0xEEU,                ///< Output = INPUT0 OR INPUT1. INPUT2 is ignored.
    GTM_TIO_LUT3_MODE_INPUT0_XOR_INPUT1     = 0x66U,                ///< Output = INPUT0 XOR INPUT1. INPUT2 is ignored.
    GTM_TIO_LUT3_MODE_INPUT0_XNOR_INPUT1    = 0x99U,                ///< Output = INPUT0 XNOR INPUT1. INPUT2 is ignored.
    GTM_TIO_LUT3_MODE_INPUT0_NAND_INPUT1    = 0x77U,                ///< Output = NOT (INPUT0 AND INPUT1). INPUT2 is ignored.
    GTM_TIO_LUT3_MODE_INPUT0_NOR_INPUT1     = 0x11U,                ///< Output = NOT (INPUT0 OR INPUT1). INPUT2 is ignored.
    GTM_TIO_LUT3_MODE_INPUT0_AND_NOT_INPUT1 = 0x22U,                ///< Output = INPUT0 AND NOT INPUT1. INPUT2 is ignored.
    GTM_TIO_LUT3_MODE_NOT_INPUT0_AND_INPUT1 = 0x44U,                ///< Output = NOT INPUT0 AND INPUT1. INPUT2 is ignored.
    GTM_TIO_LUT3_MODE_INPUT0_IMPLIES_INPUT1 = 0xDDU,                ///< Output = (NOT INPUT0) OR INPUT1. INPUT2 is ignored.
    GTM_TIO_LUT3_MODE_INPUT1_IMPLIES_INPUT0 = 0xBBU,                ///< Output = (NOT INPUT1) OR INPUT0. INPUT2 is ignored.

    /* Pairwise logic using INPUT0 and INPUT2 (INPUT1 ignored) */
    GTM_TIO_LUT3_MODE_INPUT0_AND_INPUT2     = 0xA0U,                ///< Output = INPUT0 AND INPUT2. INPUT1 is ignored.
    GTM_TIO_LUT3_MODE_INPUT0_OR_INPUT2      = 0xFAU,                ///< Output = INPUT0 OR INPUT2. INPUT1 is ignored.
    GTM_TIO_LUT3_MODE_INPUT0_XOR_INPUT2     = 0x5AU,                ///< Output = INPUT0 XOR INPUT2. INPUT1 is ignored.
    GTM_TIO_LUT3_MODE_INPUT0_XNOR_INPUT2    = 0xA5U,                ///< Output = INPUT0 XNOR INPUT2. INPUT1 is ignored.
    GTM_TIO_LUT3_MODE_INPUT0_NAND_INPUT2    = 0x5FU,                ///< Output = NOT (INPUT0 AND INPUT2). INPUT1 is ignored.
    GTM_TIO_LUT3_MODE_INPUT0_NOR_INPUT2     = 0x05U,                ///< Output = NOT (INPUT0 OR INPUT2). INPUT1 is ignored.
    GTM_TIO_LUT3_MODE_INPUT0_AND_NOT_INPUT2 = 0x0AU,                ///< Output = INPUT0 AND NOT INPUT2. INPUT1 is ignored.
    GTM_TIO_LUT3_MODE_NOT_INPUT0_AND_INPUT2 = 0x50U,                ///< Output = NOT INPUT0 AND INPUT2. INPUT1 is ignored.
    GTM_TIO_LUT3_MODE_INPUT0_IMPLIES_INPUT2 = 0xF5U,                ///< Output = (NOT INPUT0) OR INPUT2. INPUT1 is ignored.
    GTM_TIO_LUT3_MODE_INPUT2_IMPLIES_INPUT0 = 0xAFU,                ///< Output = (NOT INPUT2) OR INPUT0. INPUT1 is ignored.

    /* Pairwise logic using INPUT1 and INPUT2 (INPUT0 ignored). */
    GTM_TIO_LUT3_MODE_INPUT1_AND_INPUT2     = 0xC0U,                ///< Output = INPUT1 AND INPUT2. INPUT0 is ignored.
    GTM_TIO_LUT3_MODE_INPUT1_OR_INPUT2      = 0xFCU,                ///< Output = INPUT1 OR INPUT2. INPUT0 is ignored.
    GTM_TIO_LUT3_MODE_INPUT1_XOR_INPUT2     = 0x3CU,                ///< Output = INPUT1 XOR INPUT2. INPUT0 is ignored.
    GTM_TIO_LUT3_MODE_INPUT1_XNOR_INPUT2    = 0xC3U,                ///< Output = INPUT1 XNOR INPUT2. INPUT0 is ignored.
    GTM_TIO_LUT3_MODE_INPUT1_NAND_INPUT2    = 0x3FU,                ///< Output = NOT (INPUT1 AND INPUT2). INPUT0 is ignored.
    GTM_TIO_LUT3_MODE_INPUT1_NOR_INPUT2     = 0x03U,                ///< Output = NOT (INPUT1 OR INPUT2). INPUT0 is ignored.
    GTM_TIO_LUT3_MODE_INPUT1_AND_NOT_INPUT2 = 0x0CU,                ///< Output = INPUT1 AND NOT INPUT2. INPUT0 is ignored.
    GTM_TIO_LUT3_MODE_NOT_INPUT1_AND_INPUT2 = 0x30U,                ///< Output = NOT INPUT1 AND INPUT2. INPUT0 is ignored.
    GTM_TIO_LUT3_MODE_INPUT1_IMPLIES_INPUT2 = 0xF3U,                ///< Output = (NOT INPUT1) OR INPUT2. INPUT0 is ignored.
    GTM_TIO_LUT3_MODE_INPUT2_IMPLIES_INPUT1 = 0xCFU                 ///< Output = (NOT INPUT2) OR INPUT1. INPUT0 is ignored.
} gtm_tio_lut3_mode_t;

/** Select source for LUT3_IN[k] signal in quad = [q] */
typedef enum e_gtm_tio_lut3in_sel                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_LUT3IN_SEL_LUT2OUT      = 0U,                           ///< Use signal LUT2OUT[q*4+k:q*4+k].
    GTM_TIO_LUT3IN_SEL_LUT2OUT_PREV = 1U,                           ///< Use signal LUT2OUT_PREV[k:k].
} gtm_tio_lut3in_sel_t;

/** Select source of RS_CLKEN[g][6:6] for channels [g]*8 .. [g]*8+7, with g = 1..2. */
typedef enum e_gtm_tio_sel_clken6                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_SEL_CLKEN6_CCM_CLK_RES_6 = 0U,                          ///< Use CCM[i]_CLK_RES[6:6] as RS_CLKEN[g][6:6].
    GTM_TIO_SEL_CLKEN6_TRIG_OUT      = 1U,                          ///< Use local TRIG_OUT[g*8+6] signal as RS_CLKEN[g][6:6].
} gtm_tio_sel_clken6_t;

/** Select source of RS_CLKEN[g][7:7] for channels [g]*8 .. [g]*8+7, with g = 1..2. */
typedef enum e_gtm_tio_sel_clken7                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_SEL_CLKEN7_CCM_CLK_RES_7 = 0U,                          ///< Use CCM[i]_CLK_RES[7:7] resolution as RS_CLKEN[g][7:7].
    GTM_TIO_SEL_CLKEN7_TRIG_OUT      = 1U,                          ///< Use local TRIG_OUT[g*8+7] signal as RS_CLKEN[g][7:7].
} gtm_tio_sel_clken7_t;

/** Select update source of channel [c]. */
typedef enum e_gtm_tio_update_src                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_UPDATE_SRC_RS_CLKEN_0 = 0U,                             ///< Select RS_CLKEN[g][0].
    GTM_TIO_UPDATE_SRC_RS_CLKEN_1 = 1U,                             ///< Select RS_CLKEN[g][1].
    GTM_TIO_UPDATE_SRC_RS_CLKEN_2 = 2U,                             ///< Select RS_CLKEN[g][2].
    GTM_TIO_UPDATE_SRC_RS_CLKEN_3 = 3U,                             ///< Select RS_CLKEN[g][3].
    GTM_TIO_UPDATE_SRC_RS_CLKEN_4 = 4U,                             ///< Select RS_CLKEN[g][4].
    GTM_TIO_UPDATE_SRC_RS_CLKEN_5 = 5U,                             ///< Select RS_CLKEN[g][5].
    GTM_TIO_UPDATE_SRC_RS_CLKEN_6 = 6U,                             ///< Select RS_CLKEN[g][6]. (May be sourced from local TRIG_OUT[g*8+6] via Resource Selection)
    GTM_TIO_UPDATE_SRC_RS_CLKEN_7 = 7U,                             ///< Select RS_CLKEN[g][7]. (May be sourced from local TRIG_OUT[g*8+7] via Resource Selection)

    GTM_TIO_UPDATE_SRC_TRIG_OUT = 8U,                               ///< Select TRIG_OUT[c]. Pulse width depends on Trigger Output Control configuration.

    GTM_TIO_UPDATE_SRC_TRIG_OUT_PREV = 9U,                          ///< Select TRIG_OUT_PREV[c] = TRIG_OUT[c-1:c-1] (delayed by 1 TIO system clock).
    ///< For (group 0 and channel 0 (g=0 and c=0)), this input is tied to '0' (no update will occur).

    /* 10..11: TIO Plus only (TIO_PLUS == 1). */
    GTM_TIO_UPDATE_SRC_PL_EVT           = 10U,                      ///< (TIO Plus) Select PL_EVT[c]. Not available when TIO_PLUS == 0.
    GTM_TIO_UPDATE_SRC_PL_TRIG_OUT_PREV = 11U,                      ///< (TIO Plus) Select PL_TRIG_OUT[c-1]. For first channel, behaves like tied-to-0.

    GTM_TIO_UPDATE_SRC_OFF    = 14U,                                ///< Input tied to '0' (no update will occur).
    GTM_TIO_UPDATE_SRC_SYSCLK = 15U,                                ///< Input tied to '1' (update on GTM/TIO system clock selected).
} gtm_tio_update_src_t;

/** TIO Trigger output source enable (edge detect enables). */
typedef enum e_gtm_tio_trigger_output_source                        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_TRIGGER_OUTPUT_SOURCE_DISABLED = 0U,                    ///< Source disabled.
    GTM_TIO_TRIGGER_OUTPUT_SOURCE_ENABLED  = 1U,                    ///< Source enabled.
} gtm_tio_trigger_output_source_t;

/** Channel processing behavior for one TIO channel. */
typedef enum e_gtm_tio_channel_processing_mode                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_CHANNEL_PROCESSING_MODE_HOLD_STATE                = 0U, ///< Keep the current sampled state and use it as output.
    GTM_TIO_CHANNEL_PROCESSING_MODE_SAMPLE_TO_OUTPUT          = 1U, ///< Sample the selected input and drive the same state to output.
    GTM_TIO_CHANNEL_PROCESSING_MODE_SAMPLE_TO_OUTPUT_INVERTED = 2U, ///< Sample the selected input and drive the inverted state to output.
    GTM_TIO_CHANNEL_PROCESSING_MODE_FEEDBACK_OUTPUT_TO_STATE  = 3U, ///< Update the sampled state from the current output state.
    GTM_TIO_CHANNEL_PROCESSING_MODE_OUTPUT_HOLD_SELF          = 4U, ///< Keep the current output state on each update event.
    GTM_TIO_CHANNEL_PROCESSING_MODE_OUTPUT_TOGGLE_SELF        = 5U, ///< Toggle the output state on each update event.
} gtm_tio_channel_processing_mode_t;

/** TIO signal level. */
typedef enum e_gtm_tio_signal_level                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_SIGNAL_LEVEL_LOW  = 0U,                                 ///< Signal level low.
    GTM_TIO_SIGNAL_LEVEL_HIGH = 1U,                                 ///< Signal level high.
} gtm_tio_signal_level_t;

/* Specifies for TIO Plus (TIO_PL). */

/** Select source of RS_TB1[g] for channels 0..7 (g=0) / channels 8..15 (g=1) / channels 16..23 (g=2)
 *  based on the setting of bit field TIO[i]_RSEL_CTRL2.SEL_TB1_[g].
 */
typedef enum e_gtm_tio_plus_sel_tb1                    /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_SEL_TB1_CCM_TBU_TS1 = 0U,             ///< Use global CCM[i]_TBU_TS1 (with Group g=0) / RS_TB1[0] (g=1) / RS_TB1[1] (g=2) as selected time base for RS_TB1[g].
    GTM_TIO_PLUS_SEL_TB1_SINST_OP    = 1U,             ///< Use local TIO[i]_G[g]_CH[1]_SINST.OP (with Group g = 0..2) as selected time base for RS_TB1[g].
} gtm_tio_plus_sel_tb1_t;

/** Select source of RS_TB2[g] for channels 0..7 (g=0) / channels 8..15 (g=1) / channels 16..23 (g=2)
 *  based on the setting of bit field TIO[i]_RSEL_CTRL2.SEL_TB2_[g].
 */
typedef enum e_gtm_tio_plus_sel_tb2                    /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_SEL_TB2_CCM_TBU_TS2 = 0U,             ///< Use global CCM[i]_TBU_TS2 (with Group g=0) / RS_TB2[0] (g=1) / RS_TB2[1] (g=2) as selected time base for RS_TB2[g].
    GTM_TIO_PLUS_SEL_TB2_SINST_OP    = 1U,             ///< Use local TIO[i]_G[g]_CH[5]_SINST.OP (with Group g = 0..2) as selected time base for RS_TB2[g].
} gtm_tio_plus_sel_tb2_t;

/** Select TIO[i] basic update source of channel [c].
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_CTRL.PL_TRIG_OUT_UPD_EN.
 */
typedef enum e_gtm_tio_plus_pl_trig_out_upd_en         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_PL_TRIG_OUT_UPD_EN_PL_UPDATE   = 0U,  ///< Use PL_UPDATE[c:c] as update source.
    GTM_TIO_PLUS_PL_TRIG_OUT_UPD_EN_PL_TRIG_OUT = 1U,  ///< Use PL_TRIG_OUT[c:c] as update source.
} gtm_tio_plus_pl_trig_out_upd_en_t;

/** Select mode of operation for S resource channel [c].
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_CTRL.PL_S_MODE.
 */
typedef enum e_gtm_tio_plus_pl_s_mode                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_PL_S_MODE_START_BUFFER         = 0U,  ///< S resource operating as start buffer.
    GTM_TIO_PLUS_PL_S_MODE_CONTINUE_BUFFER      = 1U,  ///< S resource operating as continue buffer.
    GTM_TIO_PLUS_PL_S_MODE_COUNTER_ENABLE_STOP  = 2U,  ///< S resource operating as counter ; enable stop on PL_TRIG_OUT[c:c].
    GTM_TIO_PLUS_PL_S_MODE_COUNTER_DISABLE_STOP = 3U,  ///< S resource operating as counter ; disable stop on PL_TRIG_OUT[c:c].
} gtm_tio_plus_pl_s_mode_t;

/** Select mode of operation for O resource channel [c].
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_CTRL.PL_O_MODE.
 */
typedef enum e_gtm_tio_plus_pl_o_mode                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_PL_O_MODE_START_BUFFER    = 0U,       ///< O resource operating as start buffer.
    GTM_TIO_PLUS_PL_O_MODE_CONTINUE_BUFFER = 1U,       ///< O resource operating as continuous buffer.
    GTM_TIO_PLUS_PL_O_MODE_SHIFT_LEFT      = 2U,       ///< O resource operating as shift left.
    GTM_TIO_PLUS_PL_O_MODE_SHIFT_RIGHT     = 3U,       ///< O resource operating as shift right.
    GTM_TIO_PLUS_PL_O_MODE_COMPARE_1       = 4U,       ///< O resource operating as compare (greater than or equal) ; signal capture disabled.
    GTM_TIO_PLUS_PL_O_MODE_COMPARE_2       = 5U,       ///< O resource operating as compare (greater than or equal) ; signal capture enabled.
    GTM_TIO_PLUS_PL_O_MODE_COMPARE_3       = 6U,       ///< O resource operating as compare (equal) ; signal capture disabled.
    GTM_TIO_PLUS_PL_O_MODE_CAPTURE         = 7U,       ///< O resource operating as capture ; signal capture enabled.
} gtm_tio_plus_pl_o_mode_t;

/** Operand usage of S/O resource.
 *  Specifies setting of bit field TIO[i]_G[g]_OP_USAGE.MODE[c].
 */
typedef enum e_gtm_tio_plus_op_usage_mode              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_OP_USAGE_MODE_0 = 0U,                 ///< Count TIO[i]_G[g]_CH[c]_SINST_COUNT12.OPA and TIO[i]_G[g]_CH[c]_SINST_COUNT12.OPB ; compare TIO[i]_G[g]_CH[c]_OINST_COMP12.OPA.
    GTM_TIO_PLUS_OP_USAGE_MODE_1 = 1U,                 ///< Count TIO[i]_G[g]_CH[c]_SINST_COUNT12.OPA and TIO[i]_G[g]_CH[c]_SINST_COUNT12.OPB ; compare TIO[i]_G[g]_CH[c]_OINST_COMP12.OPB.
    GTM_TIO_PLUS_OP_USAGE_MODE_2 = 2U,                 ///< Count TIO[i]_G[g]_CH[c]_SINST_COUNT12.OPA ; compare TIO[i]_G[g]_CH[c]_OINST_COMP12.OPA.
    GTM_TIO_PLUS_OP_USAGE_MODE_3 = 3U,                 ///< Count TIO[i]_G[g]_CH[c]_SINST_COUNT12.OPB ; compare TIO[i]_G[g]_CH[c]_OINST_COMP12.OPB.
    GTM_TIO_PLUS_OP_USAGE_MODE_4 = 4U,                 ///< Count TIO[i]_G[g]_CH[c]_SINST.OP ; compare TIO[i]_G[g]_CH[c]_OINST_COMP12.OPA.
    GTM_TIO_PLUS_OP_USAGE_MODE_5 = 5U,                 ///< Count TIO[i]_G[g]_CH[c]_SINST.OP ; compare TIO[i]_G[g]_CH[c]_OINST_COMP12.OPB.
    GTM_TIO_PLUS_OP_USAGE_MODE_6 = 6U,                 ///< Count TIO[i]_G[g]_CH[c]_SINST.OP ; compare TIO[i]_G[g]_CH[c]_OINST_COMP.OP.
    GTM_TIO_PLUS_OP_USAGE_MODE_7 = 7U,                 ///< Count TIO[i]_G[g]_CH[c]_SINST_COUNT12.OPA and TIO[i]_G[g]_CH[c]_SINST_COUNT12.OPB ; compare TIO[i]_G[g]_CH[c]_OINST_COMP.OP.
} gtm_tio_plus_op_usage_mode_t;

/** Command [26 : 24] for the S resource function (counter operation).
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_SINST_COUNT.CNT_COND /
 *                                 TIO[i]_G[g]_CH[c]_SINST_COUNT12.CNT_COND.
 */
typedef enum e_gtm_tio_plus_s_resource_cnt_cond        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_S_RESOURCE_CNT_COND_0 = 0U,           ///< Increment on update resolution if signal is low; decrement on update resolution if signal is high.
    GTM_TIO_PLUS_S_RESOURCE_CNT_COND_1 = 1U,           ///< Increment on update resolution if signal is low.
    GTM_TIO_PLUS_S_RESOURCE_CNT_COND_2 = 2U,           ///< Increment on update resolution if signal is high.
    GTM_TIO_PLUS_S_RESOURCE_CNT_COND_3 = 3U,           ///< Increment on update resolution.
    GTM_TIO_PLUS_S_RESOURCE_CNT_COND_5 = 5U,           ///< Increment on each falling edge.
    GTM_TIO_PLUS_S_RESOURCE_CNT_COND_6 = 6U,           ///< Increment on each rising edge.
    GTM_TIO_PLUS_S_RESOURCE_CNT_COND_7 = 7U,           ///< Increment on any edge.
} gtm_tio_plus_s_resource_cnt_cond_t;

/** Number of activations for the S resource function (counter operation).
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_SINST_COUNT.CNT_ITERATIONS /
 *                                 TIO[i]_G[g]_CH[c]_SINST_COUNT12.CNT_ITERATIONS.
 */
typedef enum e_gtm_tio_plus_s_resource_cnt_iterations  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_S_RESOURCE_CNT_ITERATIONS_0 = 0U,     ///< No further activation.
    GTM_TIO_PLUS_S_RESOURCE_CNT_ITERATIONS_1 = 1U,     ///< One activation.
    GTM_TIO_PLUS_S_RESOURCE_CNT_ITERATIONS_2 = 2U,     ///< Two activations.
    GTM_TIO_PLUS_S_RESOURCE_CNT_ITERATIONS_3 = 3U,     ///< Continuous operation.
} gtm_tio_plus_s_resource_cnt_iterations_t;

/** Counter active for the S resource function (counter operation).
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_SINST_COUNT.CMD_ACTIVE /
 *                                 TIO[i]_G[g]_CH[c]_SINST_COUNT12.CMD_ACTIVE.
 */
typedef enum e_gtm_tio_plus_s_resource_cmd_active      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_S_RESOURCE_CMD_ACTIVE_0 = 0U,         ///< Counting disabled.
    GTM_TIO_PLUS_S_RESOURCE_CMD_ACTIVE_1 = 1U,         ///< Counting enabled.
} gtm_tio_plus_s_resource_cmd_active_t;

/** Enable data capture for the S/O resource function.
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_SINST.DATA_PUSH_EN /
 *                                 TIO[i]_G[g]_CH[c]_OINST.DATA_PUSH_EN.
 */
typedef enum e_gtm_tio_plus_resource_data_push_en      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_RESOURCE_DATA_PUSH_EN_0 = 0U,         ///< Data capture disabled / serve first.
    GTM_TIO_PLUS_RESOURCE_DATA_PUSH_EN_1 = 1U,         ///< Data capture enabled / serve last.
} gtm_tio_plus_resource_data_push_en_t;

/** Enable instruction fetch for the S/O resource function.
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_SINST.INSTR_PULL_EN /
 *                                 TIO[i]_G[g]_CH[c]_OINST.INSTR_PULL_EN.
 */
typedef enum e_gtm_tio_plus_resource_instr_pull_en     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_RESOURCE_INSTR_PULL_EN_0 = 0U,        ///< Instruction fetch disabled.
    GTM_TIO_PLUS_RESOURCE_INSTR_PULL_EN_1 = 1U,        ///< Instruction fetch enabled.
} gtm_tio_plus_resource_instr_pull_en_t;

/** Shift operation active for the O resource function (shift operation).
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_OINST_SHIFT.CMD_ACTIVE.
 */
typedef enum e_gtm_tio_plus_o_resource_cmd_active      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_O_RESOURCE_CMD_ACTIVE_0 = 0U,         ///< Shift operation enabled.
    GTM_TIO_PLUS_O_RESOURCE_CMD_ACTIVE_1 = 1U,         ///< Shift operation disabled.
} gtm_tio_plus_o_resource_cmd_active_t;

/** Action on compare / Action on trigger for the O resource function (compareaction operation / capture operation).
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_OINST_CAP.O_ACTION /
 *                                 TIO[i]_G[g]_CH[c]_OINST_COMP.O_ACTION /
 *                                 TIO[i]_G[g]_CH[c]_OINST_COMP12.O_ACTION.
 */
typedef enum e_gtm_tio_plus_o_resource_o_action        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_O_RESOURCE_O_ACTION_0 = 0U,           ///< Compareaction operation / capture operation: Set TIO[i]_O[g*8+c : g*8+c] = 0. Value of O at capture is signal level low; value of S at capture is signal level low.
    GTM_TIO_PLUS_O_RESOURCE_O_ACTION_1 = 1U,           ///< Compareaction operation / capture operation: Set TIO[i]_O[g*8+c : g*8+c] = 1. Value of O at capture is signal level high; value of S at capture is signal level low.
    GTM_TIO_PLUS_O_RESOURCE_O_ACTION_2 = 2U,           ///< Compareaction operation / capture operation: Hold TIO[i]_O[g*8+c : g*8+c]. Value of O at capture is signal level low; value of S at capture is signal level high.
    GTM_TIO_PLUS_O_RESOURCE_O_ACTION_3 = 3U,           ///< Compareaction operation / capture operation: Invert TIO[i]_O[g*8+c : g*8+c]. Value of O at capture is signal level high; value of S at capture is signal level high.
} gtm_tio_plus_o_resource_o_action_t;

/** TB source selection for the O resource function (compareaction operation / capture operation).
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_OINST_CAP.SEL_TB /
 *                                 TIO[i]_G[g]_CH[c]_OINST_COMP.SEL_TB /
 *                                 TIO[i]_G[g]_CH[c]_OINST_COMP12.SEL_TB.
 */
typedef enum e_gtm_tio_plus_o_resource_sel_tb          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_O_RESOURCE_SEL_TB_0 = 0U,             ///< Compareaction operation / capture operation: RS_TB0[g] selected.
    GTM_TIO_PLUS_O_RESOURCE_SEL_TB_1 = 1U,             ///< Compareaction operation / capture operation: RS_TB1[g] selected.
    GTM_TIO_PLUS_O_RESOURCE_SEL_TB_2 = 2U,             ///< Compareaction operation / capture operation: RS_TB2[g] selected.
    GTM_TIO_PLUS_O_RESOURCE_SEL_TB_3 = 3U,             ///< Compareaction operation / capture operation: TIO[i]_G[g]_CH[c]_SINST.OP of channel c selected.
} gtm_tio_plus_o_resource_sel_tb_t;

/** Compare / capture function in use for the O resource function (compareaction operation / capture operation).
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_OINST_CAP.CMD_ACTIVE_CC /
 *                                 TIO[i]_G[g]_CH[c]_OINST_COMP.CMD_ACTIVE_CC /
 *                                 TIO[i]_G[g]_CH[c]_OINST_COMP12.CMD_ACTIVE_CC.
 */
typedef enum e_gtm_tio_plus_o_resource_cmd_active_cc   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_O_RESOURCE_CMD_ACTIVE_CC_0 = 0U,      ///< Compareaction operation: No compare operation active. Capture operation: Stopped.
    GTM_TIO_PLUS_O_RESOURCE_CMD_ACTIVE_CC_1 = 1U,      ///< Compareaction operation: Dual compare operation active. Capture operation: Prohibited.
    GTM_TIO_PLUS_O_RESOURCE_CMD_ACTIVE_CC_2 = 2U,      ///< Compareaction operation: Single compare operation active. Capture operation: Capture.
    GTM_TIO_PLUS_O_RESOURCE_CMD_ACTIVE_CC_3 = 3U,      ///< Compareaction operation: Single compare operation active. Capture operation: Prohibited.
} gtm_tio_plus_o_resource_cmd_active_cc_t;

/** Enable/Disable change of TIO[i]_O.CH[x], bit x = [g] * 8 + [c].
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_CTRL.PL_ODIS.
 */
typedef enum e_gtm_tio_plus_pl_odis                    /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_PL_ODIS_ENABLED  = 0U,                ///< O resource change of TIO[i]_O.CH[g*8+c] enabled.
    GTM_TIO_PLUS_PL_ODIS_DISABLED = 1U,                ///< O resource change of TIO[i]_O.CH[g*8+c] disabled.
} gtm_tio_plus_pl_odis_t;

/** Select input source for O resource channel [c].
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_CTRL.PL_SEL_IN.
 */
typedef enum e_gtm_tio_plus_pl_sel_in                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_PL_SEL_IN_O_RESOURCE = 0U,            ///< Use TIO[i]_O.CH[g*8+c] as input source.
    GTM_TIO_PLUS_PL_SEL_IN_S_RESOURCE = 1U,            ///< Use TIO[i]_S.CH[g*8+c] as input source.
} gtm_tio_plus_pl_sel_in_t;

/** Enable/Disable circular buffer functionality in channel [c].
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_CTRL.PL_CYCLIC_BUFF.
 */
typedef enum e_gtm_tio_plus_pl_cyclic_buff             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_PL_CYCLIC_BUFF_DISABLED = 0U,         ///< Circular buffer not in use.
    GTM_TIO_PLUS_PL_CYCLIC_BUFF_ENABLED  = 1U,         ///< Circular buffer enabled.
} gtm_tio_plus_pl_cyclic_buff_t;

/** Enable/Disable S buffer freeze in channel [c].
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_CTRL.PL_FREEZE_S_EN.
 */
typedef enum e_gtm_tio_plus_pl_freeze_s_en             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_PL_FREEZE_S_EN_DISABLED = 0U,         ///< S buffer freeze disabled.
    GTM_TIO_PLUS_PL_FREEZE_S_EN_ENABLED  = 1U,         ///< S buffer freeze enabled.
} gtm_tio_plus_pl_freeze_s_en_t;

/** Enable/Disable O buffer freeze in channel [c].
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_CTRL.PL_FREEZE_O_EN.
 */
typedef enum e_gtm_tio_plus_pl_freeze_o_en             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_PL_FREEZE_O_EN_DISABLED = 0U,         ///< O buffer freeze disabled.
    GTM_TIO_PLUS_PL_FREEZE_O_EN_ENABLED  = 1U,         ///< O buffer freeze enabled.
} gtm_tio_plus_pl_freeze_o_en_t;

/** Enable/Disable usage of TRIG_OUT[c:c] in instruction of S resource channel [c].
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_CTRL.PL_S_TRIG_OUT_EN.
 */
typedef enum e_gtm_tio_plus_pl_s_trig_out_en           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_PL_S_TRIG_OUT_EN_DISABLED = 0U,       ///< TRIG_OUT[c:c] signal disabled.
    GTM_TIO_PLUS_PL_S_TRIG_OUT_EN_ENABLED  = 1U,       ///< TRIG_OUT[c:c] signal enabled.
} gtm_tio_plus_pl_s_trig_out_en_t;

/** Enable/Disable usage of TRIG_OUT[c:c] in instruction of O resource channel [c].
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_CTRL.PL_O_TRIG_OUT_EN.
 */
typedef enum e_gtm_tio_plus_pl_o_trig_out_en           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_PL_O_TRIG_OUT_EN_DISABLED = 0U,       ///< TRIG_OUT[c:c] signal disabled.
    GTM_TIO_PLUS_PL_O_TRIG_OUT_EN_ENABLED  = 1U,       ///< TRIG_OUT[c:c] signal enabled.
} gtm_tio_plus_pl_o_trig_out_en_t;

/** Enable/Disable usage of TRIG_OUT[c:c] as init trigger of cyclic buffer functionality in channel [c].
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_CTRL.PL_CYCLIC_INIT_TRIG_EN.
 */
typedef enum e_gtm_tio_plus_pl_cyclic_init_trig_en     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_PL_CYCLIC_INIT_TRIG_EN_DISABLED = 0U, ///< TRIG_OUT[c:c] signal disabled.
    GTM_TIO_PLUS_PL_CYCLIC_INIT_TRIG_EN_ENABLED  = 1U, ///< TRIG_OUT[c:c] signal enabled.
} gtm_tio_plus_pl_cyclic_init_trig_en_t;

/** Dual compare enable/disable in channel [c].
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_CTRL2.DUAL_CMP_EN.
 */
typedef enum e_gtm_tio_plus_dual_cmp_en                /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_DUAL_CMP_EN_DISABLED = 0U,            ///< Dual compare disabled (Single compare).
    GTM_TIO_PLUS_DUAL_CMP_EN_ENABLED  = 1U,            ///< Dual compare enabled.
} gtm_tio_plus_dual_cmp_en_t;

/** Specifies whether the O resource in channel [c] is master or slave in dual compare.
 *  Specifies setting of bit field TIO[i]_G[g]_CH[c]_CTRL2.DUAL_CMP_MST_EN.
 */
typedef enum e_gtm_tio_plus_dual_cmp_mst_en            /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_PLUS_DUAL_CMP_MST_EN_DISABLED = 0U,        ///< Dual compare master disabled (Slave).
    GTM_TIO_PLUS_DUAL_CMP_MST_EN_ENABLED  = 1U,        ///< Dual compare master enabled.
} gtm_tio_plus_dual_cmp_mst_en_t;

/* End of Specifies for TIO Plus (TIO_PL). */

/** TIO interrupt mode selection. */
typedef enum e_gtm_tio_irq_mode                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_IRQ_MODE_LEVEL        = 0U,                                 ///< Level mode.
    GTM_TIO_IRQ_MODE_PULSE        = 1U,                                 ///< Pulse mode.
    GTM_TIO_IRQ_MODE_PULSE_NOTIFY = 2U,                                 ///< Pulse-Notify mode.
    GTM_TIO_IRQ_MODE_SINGLE_PULSE = 3U                                  ///< Single-Pulse mode.
} gtm_tio_irq_mode_t;

/** Interrupt enable request. */
typedef enum e_gtm_tio_irq_request                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_IRQ_REQUEST_DISABLED = 0U,                                  ///< Disable interrupt.
    GTM_TIO_IRQ_REQUEST_ENABLED  = 1U,                                  ///< Enable interrupt.
} gtm_tio_irq_request_t;

/** TIO interrupt cause summary (single-label classification).
 *  Use for quick branching. The driver prefers EDGE over UPDATE/PL in 'latest'.
 */
typedef enum e_gtm_tio_interrupt_cause_summary                          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIO_INTERRUPT_CAUSE_SUMMARY_NONE   = 0U,                        ///< No cause.
    GTM_TIO_INTERRUPT_CAUSE_SUMMARY_S_EDGE = 1U,                        ///< Any S edge present.
    GTM_TIO_INTERRUPT_CAUSE_SUMMARY_O_EDGE = 2U,                        ///< Any O edge present (and no S edge).
    GTM_TIO_INTERRUPT_CAUSE_SUMMARY_UPDATE = 3U,                        ///< Update-only (no edges, no PL).
    GTM_TIO_INTERRUPT_CAUSE_SUMMARY_PL_EVT = 4U,                        ///< PL event (TIO Plus only).
    GTM_TIO_INTERRUPT_CAUSE_SUMMARY_MULTI  = 0x80U,                     ///< Mixed types (edges + update/pl, or both S & O).
} gtm_tio_interrupt_cause_summary_t;

/** TIO interrupt status returned by R_GTM_TIO_InterruptCauseGet().
 *  These fields are SW-latched by the ISR; no live HW registers are read here.
 */
typedef struct st_gtm_tio_interrupt_status                              /* PRQA S 1536, 3630 # Advisory R-2.4, Advisory D-4.8 */
{
    uint32_t latest;                                                    ///< Most recent single dispatcher cause.
    uint32_t accumulated;                                               ///< Sticky OR of causes since open or last clear.
    bool     s_rising_edge;                                             ///< S rising edge present in 'latest'.
    bool     s_falling_edge;                                            ///< S falling edge present in 'latest'.
    bool     o_rising_edge;                                             ///< O rising edge present in 'latest'.
    bool     o_falling_edge;                                            ///< O falling edge present in 'latest'.
    bool     update;                                                    ///< UPDATE present in 'latest'.
    bool     pl_evt;                                                    ///< PL event present in 'latest' (TIO Plus only).
    bool     has_s_edge;                                                ///< (s_rising_edge || s_falling_edge).
    bool     has_o_edge;                                                ///< (o_rising_edge || o_falling_edge).
    bool     has_any_edge;                                              ///< (has_s_edge || has_o_edge).
    bool     is_update_only;                                            ///< (update && !has_any_edge && !pl_evt).
    bool     is_edge_only;                                              ///< (has_any_edge && !update && !pl_evt).
    bool     is_multi;                                                  ///< True when accumulated contains multiple cause bits.
    gtm_tio_interrupt_cause_summary_t summary;                          ///< Summary label.
} gtm_tio_interrupt_status_t;

/** The TIO Plus (TIO_PL) configuration. */
typedef struct st_gtm_tio_plus_cfg                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    /* TIO_PL Resource Selection. */
    gtm_tio_plus_sel_tb1_t sel_tb1;                                     ///< Select source of RS_TB1[g] for channels [g]*8 .. [g]*8+7.
    gtm_tio_plus_sel_tb2_t sel_tb2;                                     ///< Select source of RS_TB2[g] for channels [g]*8 .. [g]*8+7.

    /* TIO_PL Resolution Selection. */
    gtm_tio_plus_pl_trig_out_upd_en_t pl_trig_out_upd_en;               ///< Select TIO[i] basic update source of channel [c].

    /* TIO_PL Trigger Output Control. */
    gtm_tio_trigger_output_source_t trig_out_en_pl_evt;                 ///< TIO[i] channel [c] Trigger Output source: PL_EVT[c] enable.
    gtm_tio_trigger_output_source_t trig_out_en_prev_pl_trig;           ///< TIO[i] channel [c] Trigger Output source: PL_TRIG_OUT[c-1:c-1] enable.

    gtm_tio_trigger_output_source_t pl_trig_out_en_s_re;                ///< TIO[i] channel [c] PL_TRIG_OUT source: Rising edge S[c] enable.
    gtm_tio_trigger_output_source_t pl_trig_out_en_s_fe;                ///< TIO[i] channel [c] PL_TRIG_OUT source: Falling edge S[c] enable.
    gtm_tio_trigger_output_source_t pl_trig_out_en_o_re;                ///< TIO[i] channel [c] PL_TRIG_OUT source: Rising edge O[c] enable.
    gtm_tio_trigger_output_source_t pl_trig_out_en_o_fe;                ///< TIO[i] channel [c] PL_TRIG_OUT source: Falling edge O[c] enable.
    gtm_tio_trigger_output_source_t pl_trig_out_en_prev_trig;           ///< TIO[i] channel [c] PL_TRIG_OUT source: TRIG_OUT[c]-1 enable.
    gtm_tio_trigger_output_source_t pl_trig_out_en_pl_evt;              ///< TIO[i] channel [c] PL_TRIG_OUT source: PL_EVT[c] enable.
    gtm_tio_trigger_output_source_t pl_trig_out_en_prev_pl_trig;        ///< TIO[i] channel [c] PL_TRIG_OUT source: PL_TRIG_OUT[c]-1 enable.

    /* TIO_PL Processing. */
    /*** Mode of Operation. ***/
    gtm_tio_plus_pl_s_mode_t     pl_s_mode;                             ///< Select mode of operation for S resource channel [c].
    gtm_tio_plus_pl_o_mode_t     pl_o_mode;                             ///< Select mode of operation for O resource channel [c].
    gtm_tio_plus_op_usage_mode_t op_usage_mode;                         ///< Operand usage of S/O resource.

    /*** Instructions Setting. ***/
    /***** S Resource Instructions. *****/
    uint32_t s_resource_op;                                             ///< Operand [23 : 0] for the S resource function. It can be split into Operand A [11:0] and Operand B [23:12], depending on the setting of TIO[i]_G[g]_OP_USAGE.MODE[c].
    uint32_t s_resource_opa;                                            ///< Operand A [11 : 0] for the S resource function (counter operation). Applied when TIO[i]_G[g]_CH[c]_CTRL.PL_S_MODE = 0b1- and !(TIO[i]_G[g]_OP_USAGE.MODE[c] = 0b10- or 0b1-0).
    uint32_t s_resource_opb;                                            ///< Operand B [23 : 12] for the S resource function (counter operation). Applied when TIO[i]_G[g]_CH[c]_CTRL.PL_S_MODE = 0b1- and !(TIO[i]_G[g]_OP_USAGE.MODE[c] = 0b10- or 0b1-0).
    uint32_t s_resource_cmd;                                            ///< Command [29 : 24] for the S resource function (buffer operation).
    gtm_tio_plus_s_resource_cnt_cond_t       s_resource_cnt_cond;       ///< Command [26 : 24] for the S resource function.
    gtm_tio_plus_s_resource_cnt_iterations_t s_resource_cnt_iterations; ///< Number of activations for the S resource function.
    gtm_tio_plus_s_resource_cmd_active_t     s_resource_cmd_active;     ///< Counter active for the S resource function.
    gtm_tio_plus_resource_data_push_en_t     s_resource_data_push_en;   ///< Enable data capture for the S resource function.
    gtm_tio_plus_resource_instr_pull_en_t    s_resource_instr_pull_en;  ///< Enable instruction fetch for the S resource function.

    /***** O Resource Instructions. *****/
    uint32_t o_resource_op;                                             ///< Operand [23 : 0] for the O resource function (capture operation: value of TB at capture). It can be split into Operand A [11:0] and Operand B [23:12], depending on the setting of TIO[i]_G[g]_OP_USAGE.MODE[c].
    uint32_t o_resource_opa;                                            ///< Operand A [11 : 0] for the O resource function (compareaction operation). Applied when (TIO[i]_G[g]_CH[c]_CTRL.PL_O_MODE = 0b10- or 0b110) and !(TIO[i]_G[g]_OP_USAGE.MODE[c] = 0b11-).
    uint32_t o_resource_opb;                                            ///< Operand B [23 : 12] for the O resource function (compareaction operation). Applied when (TIO[i]_G[g]_CH[c]_CTRL.PL_O_MODE = 0b10- or 0b110) and !(TIO[i]_G[g]_OP_USAGE.MODE[c] = 0b11-).
    uint32_t o_resource_cmd;                                            ///< Command [29 : 24] for the O resource function (buffer operation).
    uint32_t o_resource_shift_len;                                      ///< Number of bits to shift [1, ..., 31] for the O resource function (shift operation). A shift length of 0 is not allowed.
    gtm_tio_plus_o_resource_cmd_active_t    o_resource_cmd_active;      ///< Shift operation active for the O resource function (shift operation).
    gtm_tio_plus_o_resource_o_action_t      o_resource_o_action;        ///< Action on trigger for the O resource function (compareaction operation / capture operation).
    gtm_tio_plus_o_resource_sel_tb_t        o_resource_sel_tb;          ///< Source selection for the O resource function (compareaction operation / capture operation).
    gtm_tio_plus_o_resource_cmd_active_cc_t o_resource_cmd_active_cc;   ///< Compare / capture function in use for the O resource function (compareaction operation / capture operation).
    gtm_tio_plus_resource_data_push_en_t    o_resource_data_push_en;    ///< Enable data capture for the O resource function.
    gtm_tio_plus_resource_instr_pull_en_t   o_resource_instr_pull_en;   ///< Enable instruction fetch for the O resource function.

    /***** Common. *****/
    gtm_tio_plus_pl_odis_t                pl_odis;                      ///< Enable/Disable change of TIO[i]_O.CH[x] bit x = [g] * 8 + [c].
    gtm_tio_plus_pl_sel_in_t              pl_sel_in;                    ///< Select input source for O resource channel [c].
    gtm_tio_plus_pl_cyclic_buff_t         pl_cyclic_buff;               ///< Enable/Disable circular buffer functionality in channel [c].
    gtm_tio_plus_pl_freeze_s_en_t         pl_freeze_s_en;               ///< Enable/Disable S buffer freeze in channel [c].
    gtm_tio_plus_pl_freeze_o_en_t         pl_freeze_o_en;               ///< Enable/Disable O buffer freeze in channel [c].
    gtm_tio_plus_pl_s_trig_out_en_t       pl_s_trig_out_en;             ///< Enable/Disable usage of TRIG_OUT[c:c] in instruction of S resource channel [c].
    gtm_tio_plus_pl_o_trig_out_en_t       pl_o_trig_out_en;             ///< Enable/Disable usage of TRIG_OUT[c:c] in instruction of O resource channel [c].
    gtm_tio_plus_pl_cyclic_init_trig_en_t pl_cyclic_init_trig_en;       ///< Enable/Disable usage of TRIG_OUT[c:c] as init trigger of cyclic buffer functionality in channel [c].
    gtm_tio_plus_dual_cmp_en_t            dual_cmp_en;                  ///< Dual compare enable/disable in channel [c].
    gtm_tio_plus_dual_cmp_mst_en_t        dual_cmp_mst_en;              ///< Specifies whether the O resource in channel [c] is master or slave in dual compare.
} gtm_tio_plus_cfg_t;

/** The TIO quad configuration. */
typedef struct st_gtm_tio_quad_cfg                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_tio_qout_sel_t   qout_sel;                                      ///< CTRL2.QOUT_SEL: source for ISEL_QOUT[q].
    gtm_tio_lut3_mode_t  lut3_mode;                                     ///< CTRL2.LUT3: 8-bit truth table for LUT3OUT.
    gtm_tio_lut3in_sel_t lut3in_sel[3];                                 ///< CTRL2.LUT3IN_SEL[2:0]: lut3in_sel[0]=SEL0, [1]=SEL1, [2]=SEL2.
    gtm_tio_lut2_mode_t  qout_lut2_mode_k3;                             ///< LUT2OUT[u+3:u+3] truth table used when CTRL2.QOUT_SEL == GTM_TIO_QOUT_SEL_LUT2OUT
} gtm_tio_quad_cfg_t;

/** Optional TIO extension data structure. */
typedef struct st_gtm_tio_extended_cfg                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t             gtm_tio_instance;                               ///< TIO instance.
    gtm_tio_lut2_mode_t gtm_tio_lut2_mode;                              ///< 2-bit lookup table function for channel c=[q]*4+[k].
    gtm_tio_out_sel_t   gtm_tio_out_sel;                                ///< Select signal for ISEL_OUT of the channel.
    gtm_tio_quad_cfg_t  gtm_tio_quad;                                   ///< Shared quad configuration.

    gtm_tio_sel_clken6_t gtm_tio_sel_clken6;                            ///< Select source of RS_CLKEN[g][6:6] for channels [g]*8 .. [g]*8+7.
    gtm_tio_sel_clken7_t gtm_tio_sel_clken7;                            ///< Select source of RS_CLKEN[g][7:7] for channels [g]*8 .. [g]*8+7.

    gtm_tio_update_src_t gtm_tio_update_src;                            ///< Select update source of channel [c].
    bool                 gtm_tio_fupd_multi_enable;                     ///< Participate in multi-channel ForceUpdate mask.
    bool                 gtm_tio_endis_multi_enable;                    ///< Participate in multi-channel enable/disable mask.
    bool                 gtm_tio_gate_out_on_start;                     ///< Open trigger output gate when Start is called.

    gtm_tio_channel_processing_mode_t gtm_tio_channel_processing_mode;  ///< Channel processing preset for input/output behavior.
    gtm_tio_trigger_output_source_t   gtm_tio_trig_out_en_s_re;         ///< Enable trigger output on rising sampled state edge.
    gtm_tio_trigger_output_source_t   gtm_tio_trig_out_en_s_fe;         ///< Enable trigger output on falling sampled state edge.
    gtm_tio_trigger_output_source_t   gtm_tio_trig_out_en_o_re;         ///< Enable trigger output on rising output edge.
    gtm_tio_trigger_output_source_t   gtm_tio_trig_out_en_o_fe;         ///< Enable trigger output on falling output edge.
    gtm_tio_trigger_output_source_t   gtm_tio_trig_out_en_prev_trig;    ///< Enable trigger output from previous trigger chain.

    gtm_tio_signal_level_t gtm_tio_signal_sampling;                     ///< Initial sampled state level used during preload.
    gtm_tio_signal_level_t gtm_tio_output;                              ///< Initial output state level used during preload.

    gtm_tio_irq_mode_t    gtm_tio_irq_mode;                             ///< Interrupt mode.
    gtm_tio_irq_request_t gtm_tio_s_re_irq_en;                          ///< Enable interrupt on rising sampled state edge.
    gtm_tio_irq_request_t gtm_tio_s_fe_irq_en;                          ///< Enable interrupt on falling sampled state edge.
    gtm_tio_irq_request_t gtm_tio_o_re_irq_en;                          ///< Enable interrupt on rising output edge.
    gtm_tio_irq_request_t gtm_tio_o_fe_irq_en;                          ///< Enable interrupt on falling output edge.
    gtm_tio_irq_request_t gtm_tio_update_irq_en;                        ///< Enable interrupt on update event.
    gtm_tio_irq_request_t gtm_tio_pl_evt_irq_en;                        ///< Enable interrupt on PL event.

    gtm_tio_plus_cfg_t gtm_tio_plus_cfg;                                ///< TIO Plus configuration.
} gtm_tio_extended_cfg_t;

/** Channel control block. DO NOT INITIALIZE.  Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_gtm_tio_instance_ctrl                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t               open;                                        ///< Whether or not channel is open.
    const timer_cfg_t    * p_cfg;                                       ///< Pointer to initial configurations.
    gtm_tio_hw_reg_cache_t hw_reg_cache;                                ///< Cached indices and register pointers for this instance.
    uint32_t               period;                                      ///< Current timer period (counts).
    void (* p_callback)(timer_callback_args_t * p_arg);                 ///< Pointer to callback.
    timer_callback_args_t * p_callback_memory;                          ///< Pointer to pre-allocated callback argument.
    void const            * p_context;                                  ///< Pointer to context to be passed into callback function.
    uint32_t                interrupt_cause_latest;                     ///< Latest ISR snapshot. Bitmask of gtm_tio_interrupt_cause_t.
    uint32_t                interrupt_cause_accumulated;                ///< Sticky OR of causes seen so far. Bitmask of gtm_tio_interrupt_cause_t.
} gtm_tio_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/
extern void * gp_gtm_tio_isr_context[GTM_TIO_ISR_MAX_ENTRIES];

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_timer_on_gtm_tio;

/** @endcond */

fsp_err_t R_GTM_TIO_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_GTM_TIO_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TIO_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TIO_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TIO_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TIO_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TIO_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TIO_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period_counts);
fsp_err_t R_GTM_TIO_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_GTM_TIO_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                    uint32_t const              compare_match_value,
                                    timer_compare_match_t const match_channel);
fsp_err_t R_GTM_TIO_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_GTM_TIO_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_GTM_TIO_CallbackSet(timer_ctrl_t * const          p_ctrl,
                                void (                      * p_callback)(timer_callback_args_t * p_arg),
                                void * const                  p_context,
                                timer_callback_args_t * const p_callback_memory);
fsp_err_t R_GTM_TIO_ForceUpdate(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TIO_GeneratePseudoIntr(timer_ctrl_t const * p_ctrl, gtm_tio_intr_type_t intr_source);
fsp_err_t R_GTM_TIO_InterruptCauseGet(timer_ctrl_t * const               p_ctrl,
                                      gtm_tio_interrupt_status_t * const p_status,
                                      bool                               clear_accumulated);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */

FSP_FOOTER

#endif                                 /* R_GTM_TIO_H */

/*******************************************************************************************************************//**
 * @} (end defgroup GTM_TIO)
 **********************************************************************************************************************/
