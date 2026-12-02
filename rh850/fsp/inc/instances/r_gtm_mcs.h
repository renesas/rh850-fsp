/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_MCS
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef R_GTM_MCS_H
#define R_GTM_MCS_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_gtm_mcs_api.h"
#include "r_gtm_mcs_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "MCS" in ASCII, used to determine if instance is open. */
#define GTM_MCS_OPEN                     (0x004d4353U)
#define GTM_MCS_CLOSE                    (0x00000000U)

#define GTM_MCS_INSTANCE_0               (0U)
#define GTM_MCS_INSTANCE_1               (1U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_INSTANCE_2               (2U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_INSTANCE_3               (3U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_INSTANCE_4               (4U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_INSTANCE_5               (5U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_INSTANCE_6               (6U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_INSTANCE_7               (7U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_INSTANCE_8               (8U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_INSTANCE_9               (9U)  /* PRQA S 1534 # Advisory R-2.5 */

#define GTM_MCS_TRIGGER_BIT_0            (0U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_1            (1U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_2            (2U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_3            (3U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_4            (4U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_5            (5U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_6            (6U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_7            (7U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_8            (8U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_9            (9U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_10           (10U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_11           (11U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_12           (12U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_13           (13U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_14           (14U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_15           (15U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_16           (16U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_17           (17U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_18           (18U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_19           (19U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_20           (20U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_21           (21U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_22           (22U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MCS_TRIGGER_BIT_23           (23U) /* PRQA S 1534 # Advisory R-2.5 */

#define GTM_MCS_RESET_ALL_CHANNEL        (0xFFU)

#define GTM_MCS_NUMBER_REGISTER          (8U)  // Number of general-purpose registers (R0..R7) per MCS channel.

#define GTM_MCS_BIT_CLEAR                (0U)
#define GTM_MCS_BIT_SET                  (1U)

#define GTM_MCS_IRQ_EN_CLEAR_ALL         (0x00000000U)

#define GTM_MCS_IRQ_NOTIFY_CLEAR_ALL     ((uint32_t) GTM_MCS_MCS_IRQ | (uint32_t) GTM_MCS_STK_ERR_IRQ | \
                                          (uint32_t) GTM_MCS_ERR_IRQ)

#define GTM_MCS_ISR_MAX_ENTRIES          (10U) // up to 10 instances.

#define GTM_MCS_ALIGN_4_BYTE             (0x3U)
#define GTM_MCS_INSTR_SIZE_IN_BYTE       (4U)
#if BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE
 #define GTM_MCS_MAX_MEM_SIZE_IN_BYTE    (0x3000U)
#else
 #define GTM_MCS_MAX_MEM_SIZE_IN_BYTE    (0x10000U) /* PRQA S 1534 # Advisory R-2.5 */
#endif

#define GTM_MCS_RAM_RESET_TIMEOUT        (0x4000U)

/* Implemented bits of MCSn_CHm_IRQ_EN and MCSn_CHm_EIRQ_EN. */
#if BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE
 #define GTM_MCS_IRQ_EN_VALID_MASK       ((uint32_t) GTM_MCS_MCS_IRQ | (uint32_t) GTM_MCS_STK_ERR_IRQ | \
                                          (uint32_t) GTM_MCS_ERR_IRQ)
#else
 #define GTM_MCS_IRQ_EN_VALID_MASK       ((uint32_t) GTM_MCS_MCS_IRQ | (uint32_t) GTM_MCS_ERR_IRQ)            /* PRQA S 1534 # Advisory R-2.5 */
#endif

/* Validity checks for the values which are written into the MCS register bit fields. */
#define GTM_MCS_IS_VALID_SCD_MODE(mode)       ((uint32_t) GTM_MCS_SCD_MODE_MULTI_PRIO >= (uint32_t) (mode))   /* PRQA S 3472 # Advisory D-4.9 */
#define GTM_MCS_IS_VALID_TIM_FOUT(sel)        ((uint32_t) GTM_MCS_TIM_FOUT_ENABLE >= (uint32_t) (sel))        /* PRQA S 3472 # Advisory D-4.9 */
#define GTM_MCS_IS_VALID_XOREG(sel)           ((uint32_t) GTM_MCS_XOREG_ENABLED >= (uint32_t) (sel))          /* PRQA S 1534, 3472 # Advisory R-2.5, Advisory D-4.9 */
#define GTM_MCS_IS_VALID_HVD(sel)             ((uint32_t) GTM_MCS_HVD_ENABLED >= (uint32_t) (sel))            /* PRQA S 3472, 1534 # Advisory D-4.9, Advisory R-2.5 */
#define GTM_MCS_IS_VALID_AEIM_ERR(sel)        ((uint32_t) GTM_MCS_AEIM_ERR_HALT >= (uint32_t) (sel))          /* PRQA S 3472 # Advisory D-4.9 */
#define GTM_MCS_IS_VALID_IRQ_MODE(mode)       ((uint32_t) GTM_MCS_IRQ_MODE_SINGLE_PULSE >= (uint32_t) (mode)) /* PRQA S 3472 # Advisory D-4.9 */
#define GTM_MCS_IS_VALID_HBP_SCOPE(scope)     ((uint32_t) GTM_MCS_HBP_SCOPE_HLT_SYS >= (uint32_t) (scope))    /* PRQA S 3472, 1534 # Advisory D-4.9, Advisory R-2.5 */
#define GTM_MCS_IS_VALID_HBP_TYPE(type)       ((uint32_t) GTM_MCS_HBP_TYPE_DPAT_RW >= (uint32_t) (type))      /* PRQA S 3472, 1534 # Advisory D-4.9, Advisory R-2.5 */
#define GTM_MCS_IS_VALID_HBP_LOGICAL(sel)     ((uint32_t) GTM_MCS_HBP_LOGICAL_ENABLED >= (uint32_t) (sel))    /* PRQA S 3472, 1534 # Advisory D-4.9, Advisory R-2.5 */
#define GTM_MCS_IS_VALID_HBP_IRQ_TYPE(sel)    ((uint32_t) GTM_MCS_HBP_IRQ_ENABLED >= (uint32_t) (sel))        /* PRQA S 3472, 1534 # Advisory D-4.9, Advisory R-2.5 */

/* An interrupt enable value is valid if it only contains implemented bits. */
#define GTM_MCS_IS_VALID_IRQ_EN(en)           (GTM_MCS_IRQ_EN_VALID_MASK ==                                   /* PRQA S 3472 # Advisory D-4.9 */ \
                                               (GTM_MCS_IRQ_EN_VALID_MASK | (uint32_t) (en)))

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** MCS channel general-purpose register selection. */
typedef enum e_gtm_mcs_register        /* PRQA S 1536 # Advisory R-2.4 */
{
    /* PRQA S 1710 ++ # Advisory D-4.5 */
    GTM_MCS_REGISTER_R0 = 0U,          ///< General-purpose register R0.
    GTM_MCS_REGISTER_R1 = 1U,          ///< General-purpose register R1.
    GTM_MCS_REGISTER_R2 = 2U,          ///< General-purpose register R2.
    GTM_MCS_REGISTER_R3 = 3U,          ///< General-purpose register R3.
    GTM_MCS_REGISTER_R4 = 4U,          ///< General-purpose register R4.
    GTM_MCS_REGISTER_R5 = 5U,          ///< General-purpose register R5.
    GTM_MCS_REGISTER_R6 = 6U,          ///< General-purpose register R6.
    GTM_MCS_REGISTER_R7 = 7U,          ///< General-purpose register R7.

    /* PRQA S 1710 -- */
} gtm_mcs_register_t;

/** MCS share interrupt selection. */
typedef enum e_gtm_mcs_sint            /* PRQA S 1536 # Advisory R-2.4 */
{
    /* PRQA S 1710 ++ # Advisory D-4.5 */
    GTM_MCS_SHARE_INTERRUPT_0 = 0U,    ///< MCS share interrupt 0.
    GTM_MCS_SHARE_INTERRUPT_1 = 1U,    ///< MCS share interrupt 1.
    GTM_MCS_SHARE_INTERRUPT_2 = 2U,    ///< MCS share interrupt 2.
    GTM_MCS_SHARE_INTERRUPT_3 = 3U,    ///< MCS share interrupt 3.
    GTM_MCS_SHARE_INTERRUPT_4 = 4U,    ///< MCS share interrupt 4.
    GTM_MCS_SHARE_INTERRUPT_5 = 5U,    ///< MCS share interrupt 5.
    GTM_MCS_SHARE_INTERRUPT_6 = 6U,    ///< MCS share interrupt 6.
    GTM_MCS_SHARE_INTERRUPT_7 = 7U,    ///< MCS share interrupt 7.

    /* PRQA S 1710 -- */
} gtm_mcs_sint_t;

/** MCS hardware break point unit selection. */
typedef enum e_gtm_mcs_hbp_unit        /* PRQA S 1536 # Advisory R-2.4 */
{
    /* PRQA S 1710 ++ # Advisory D-4.5 */
    GTM_MCS_HBP_UNIT_0 = 0U,           ///< MCS hardware break point unit 0.
    GTM_MCS_HBP_UNIT_1 = 1U,           ///< MCS hardware break point unit 1.

    /* PRQA S 1710 -- */
} gtm_mcs_hbp_unit_t;

/** IRQ mode selection. */
typedef enum e_gtm_mcs_irq_mode         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MCS_IRQ_MODE_LEVEL        = 0U, ///< Level mode.
    GTM_MCS_IRQ_MODE_PULSE        = 1U, ///< Pulse mode.
    GTM_MCS_IRQ_MODE_PULSE_NOTIFY = 2U, ///< Pulse-Notify mode.
    GTM_MCS_IRQ_MODE_SINGLE_PULSE = 3U, ///< Single-Pulse mode.
} gtm_mcs_irq_mode_t;

/** MCS channel functional interrupt types. */
typedef enum e_gtm_mcs_irq_type         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MCS_MCS_IRQ     = 1U,           ///< Interrupt occurs when detecting a trigger from program.
    GTM_MCS_STK_ERR_IRQ = 2U,           ///< Interrupt occurs when detecting an overflow/underflow of stack pointer counter.
    GTM_MCS_ERR_IRQ     = 4U,           ///< Interrupt occurs when detecting an error from error source identifier.
} gtm_mcs_irq_type_t;

/** MCS channel external interrupt trigger sources. */
typedef enum e_gtm_mcs_ext_irq          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MCS_EXT_IRQ_DISABLED = 0U,

    /* PRQA S 1710 ++ # Advisory D-4.5 */
    GTM_MCS_EXT_IRQ_IRQ0        = 1U,  ///< External pin IRQ0.
    GTM_MCS_EXT_IRQ_IRQ1        = 2U,  ///< External pin IRQ1.
    GTM_MCS_EXT_IRQ_IRQ2        = 3U,  ///< External pin IRQ2.
    GTM_MCS_EXT_IRQ_IRQ3        = 4U,  ///< External pin IRQ3.
    GTM_MCS_EXT_IRQ_IRQ4        = 5U,  ///< External pin IRQ4.
    GTM_MCS_EXT_IRQ_IRQ5        = 6U,  ///< External pin IRQ5.
    GTM_MCS_EXT_IRQ_IRQ6        = 7U,  ///< External pin IRQ6.
    GTM_MCS_EXT_IRQ_IRQ7        = 8U,  ///< External pin IRQ7.
    GTM_MCS_EXT_IRQ_MSPI0       = 16U, ///< MSPI0 transmit status, receive status, and frame count end interrupt.
    GTM_MCS_EXT_IRQ_MSPI1       = 17U, ///< MSPI1 transmit status, receive status, and frame count end interrupt.
    GTM_MCS_EXT_IRQ_MSPI2       = 18U, ///< MSPI2 transmit status, receive status, and frame count end interrupt.
    GTM_MCS_EXT_IRQ_MSPI3       = 19U, ///< MSPI3 transmit status, receive status, and frame count end interrupt.
    GTM_MCS_EXT_IRQ_MSPI4       = 20U, ///< MSPI4 transmit status, receive status, and frame count end interrupt.
    GTM_MCS_EXT_IRQ_MSPI5       = 21U, ///< MSPI5 transmit status, receive status, and frame count end interrupt.
    GTM_MCS_EXT_IRQ_MSPI6       = 22U, ///< MSPI6 transmit status, receive status, and frame count end interrupt.
    GTM_MCS_EXT_IRQ_MSPI7       = 23U, ///< MSPI7 transmit status, receive status, and frame count end interrupt.
    GTM_MCS_EXT_IRQ_MSPI8       = 24U, ///< MSPI8 transmit status, receive status, and frame count end interrupt.
    GTM_MCS_EXT_IRQ_MSPI9       = 25U, ///< MSPI9 transmit status, receive status, and frame count end interrupt.
    GTM_MCS_EXT_IRQ_RSCANFD_CH0 = 32U, ///< RS-CANFD CH0 transmit and transmit/receive FIFO receive completion interrupt.
    GTM_MCS_EXT_IRQ_RSCANFD_CH1 = 33U, ///< RS-CANFD CH1 transmit and transmit/receive FIFO receive completion interrupt.
    GTM_MCS_EXT_IRQ_RSCANFD_CH2 = 34U, ///< RS-CANFD CH2 transmit and transmit/receive FIFO receive completion interrupt.
    GTM_MCS_EXT_IRQ_RSCANFD_CH3 = 35U, ///< RS-CANFD CH3 transmit and transmit/receive FIFO receive completion interrupt.
    GTM_MCS_EXT_IRQ_RSCANFD_CH4 = 36U, ///< RS-CANFD CH4 transmit and transmit/receive FIFO receive completion interrupt.
    GTM_MCS_EXT_IRQ_RSCANFD_CH5 = 37U, ///< RS-CANFD CH5 transmit and transmit/receive FIFO receive completion interrupt.
    GTM_MCS_EXT_IRQ_RSCANFD_CH6 = 38U, ///< RS-CANFD CH6 transmit and transmit/receive FIFO receive completion interrupt.
    GTM_MCS_EXT_IRQ_RSCANFD_CH7 = 39U, ///< RS-CANFD CH7 transmit and transmit/receive FIFO receive completion interrupt.
    GTM_MCS_EXT_IRQ_RSCANFD_CH8 = 40U, ///< RS-CANFD CH8 transmit and transmit/receive FIFO receive completion interrupt.
    GTM_MCS_EXT_IRQ_RSCANFD_CH9 = 41U, ///< RS-CANFD CH9 transmit and transmit/receive FIFO receive completion interrupt.
    GTM_MCS_EXT_IRQ_DFP_IRQ0    = 64U, ///< DFP interrupt output 0.
    GTM_MCS_EXT_IRQ_DFP_IRQ1    = 65U, ///< DFP interrupt output 1.
    GTM_MCS_EXT_IRQ_DFP_IRQ2    = 66U, ///< DFP interrupt output 2.
    GTM_MCS_EXT_IRQ_DFP_IRQ3    = 67U, ///< DFP interrupt output 3.
    GTM_MCS_EXT_IRQ_DFP_IRQ4    = 68U, ///< DFP interrupt output 4.
    GTM_MCS_EXT_IRQ_DFP_IRQ5    = 69U, ///< DFP interrupt output 5.
    GTM_MCS_EXT_IRQ_DFP_IRQ6    = 70U, ///< DFP interrupt output 6.
    GTM_MCS_EXT_IRQ_DFP_IRQ7    = 71U, ///< DFP interrupt output 7.
    GTM_MCS_EXT_IRQ_DFP_IRQ8    = 72U, ///< DFP interrupt output 8.
    GTM_MCS_EXT_IRQ_DFP_IRQ9    = 73U, ///< DFP interrupt output 9.
    GTM_MCS_EXT_IRQ_DFP_IRQ10   = 74U, ///< DFP interrupt output 10.
    GTM_MCS_EXT_IRQ_DFP_IRQ11   = 75U, ///< DFP interrupt output 11.
    GTM_MCS_EXT_IRQ_DFP_IRQ12   = 76U, ///< DFP interrupt output 12.
    GTM_MCS_EXT_IRQ_DFP_IRQ13   = 77U, ///< DFP interrupt output 13.
    GTM_MCS_EXT_IRQ_DFP_IRQ14   = 78U, ///< DFP interrupt output 14.
    GTM_MCS_EXT_IRQ_DFP_IRQ15   = 79U, ///< DFP interrupt output 15.
    GTM_MCS_EXT_IRQ_XCAN0       = 0U,  ///< XCAN0 functional relevant.
    GTM_MCS_EXT_IRQ_XCAN1       = 0U,  ///< XCAN1 functional relevant.

    /* PRQA S 1710 -- */
} gtm_mcs_ext_irq_t;

/** MCS hardware break point interrupt types. */
typedef enum e_gtm_mcs_hbp_irq_type                                       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MCS_HBP_IRQ_DISABLED = 0U,                                        ///< Hardware break point interrupt is disabled.
    GTM_MCS_HBP_IRQ_ENABLED  = 1U,                                        ///< Hardware break point interrupt is enabled.
} gtm_mcs_hbp_irq_type_t;

/** Register Write-Protection of MCS channel. */
typedef enum e_gtm_mcs_wprot                                              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MCS_WPROT_NOT_ACTIVATED = 0U,                                     ///< No register write-protection activated.
    GTM_MCS_WPROT_INVALID_PRED  = 1U,                                     ///< Predecessor MCS channel cannot write to its RSy registers.
    GTM_MCS_WPROT_INVALID_CURR  = 2U,                                     ///< Current MCS channel cannot write to its Ry registers.
} gtm_mcs_wprot_t;

/** MCS hardware break point scope. */
typedef enum e_gtm_mcs_hbp_scope                                          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MCS_HBP_SCOPE_NO_HLT  = 0U,                                       ///< No halt, only IRQ.
    GTM_MCS_HBP_SCOPE_HLT_CH  = 1U,                                       ///< Halt corresponding MCS channel.
    GTM_MCS_HBP_SCOPE_HLT_SYS = 2U,                                       ///< Halt entire system.
} gtm_mcs_hbp_scope_t;

/** MCS hardware break point type. */
typedef enum e_gtm_mcs_hbp_type                                           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MCS_HBP_TYPE_INSTR   = 0U,                                        ///< Instruction break point matching on configurable address range.
    GTM_MCS_HBP_TYPE_DADR_R  = 1U,                                        ///< Data read access break point matching on configurable address range.
    GTM_MCS_HBP_TYPE_DADR_W  = 2U,                                        ///< Data read access break point matching on configurable address range.
    GTM_MCS_HBP_TYPE_DADR_RW = 3U,                                        ///< Data read access break point matching on configurable address range.
    GTM_MCS_HBP_TYPE_DPAT_R  = 4U,                                        ///< Data read access break point matching on configurable data pattern.
    GTM_MCS_HBP_TYPE_DPAT_W  = 5U,                                        ///< Data read access break point matching on configurable data pattern.
    GTM_MCS_HBP_TYPE_DPAT_RW = 6U,                                        ///< Data read access break point matching on configurable data pattern.
} gtm_mcs_hbp_type_t;

/** MCS hardware break point logical. */
typedef enum e_gtm_mcs_hbp_logical                                        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MCS_HBP_LOGICAL_DISABLED = 0U,                                    ///< Hardware break point logical is disabled.
    GTM_MCS_HBP_LOGICAL_ENABLED  = 1U,                                    ///< Hardware break point logical is enabled.
} gtm_mcs_hbp_logical_t;

/** MCS hardware break point status. */
typedef struct st_gtm_mcs_hbp_status                                      /* PRQA S 3630, 1536 # Advisory D-4.8, Advisory R-2.4 */
{
    uint8_t  en_ch[BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL];                   ///< Current status of channels which are enabled.
    uint16_t udata;                                                       ///< Upper data of hardware break point unit.
    uint16_t ldata;                                                       ///< Lower data of hardware break point unit.
    uint8_t  halt_ch[BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL];                 ///< Current status of channels which are halted.
} gtm_mcs_hbp_status_t;

/** MCS optional extended configuration structure. */
typedef struct st_gtm_mcs_extended_cfg                                    /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_mcs_wprot_t    ch_reg_wprot[BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL];  ///< Register write protection of the corresponding MCS channel.
    gtm_mcs_irq_mode_t ch_irq_mode[BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL];   ///< IRQ mode of the corresponding MCS channel.
    uint8_t            ch_irq_en[BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL];     ///< IRQ type of the corresponding MCS channel.
    uint8_t            ch_eirq_en[BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL];    ///< EIRQ type of the corresponding MCS channel.
    gtm_mcs_ext_irq_t  ch_ext_irq_en[BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL]; ///< Trigger for external interrupt of the corresponding MCS channel.

#if (0U < BSP_FEATURE_GTM_MCS_NUMBER_SINT)
    gtm_mcs_irq_mode_t sint_irq_mode;                                     ///< IRQ mode for share interrupt of MCS instance.
    uint8_t            sint_irq_en;                                       ///< Share interrupt source.
#endif /* (BSP_FEATURE_GTM_MCS_NUMBER_SINT) */ /* PRQA S 2053 # Advisory D-4.4 */

#if (0U < BSP_FEATURE_GTM_MCS_NUMBER_HBP)
    gtm_mcs_hbp_scope_t    hbp_scope[BSP_FEATURE_GTM_MCS_NUMBER_HBP];     ///< Define scope of the corresponding MCS hardware break point unit.
    gtm_mcs_hbp_type_t     hbp_type[BSP_FEATURE_GTM_MCS_NUMBER_HBP];      ///< Define type of the corresponding MCS hardware break point unit.
    gtm_mcs_hbp_logical_t  hbp_andconj[BSP_FEATURE_GTM_MCS_NUMBER_HBP];   ///< Logical AND conjunction of the corresponding MCS hardware break point unit.
    gtm_mcs_hbp_logical_t  hbp_negation[BSP_FEATURE_GTM_MCS_NUMBER_HBP];  ///< Logical NOT of the corresponding MCS hardware break point unit.
    uint32_t               hbp_data[BSP_FEATURE_GTM_MCS_NUMBER_HBP];      ///< Define pattern or address of the corresponding MCS hardware break point unit.
    gtm_mcs_irq_mode_t     hbp_irq_mode[BSP_FEATURE_GTM_MCS_NUMBER_HBP];  ///< IRQ mode of the corresponding MCS hardware break point unit.
    gtm_mcs_hbp_irq_type_t hbp_irq_en[BSP_FEATURE_GTM_MCS_NUMBER_HBP];    ///< IRQ type of the corresponding MCS hardware break point unit.
#endif /* (BSP_FEATURE_GTM_MCS_NUMBER_HBP) */ /* PRQA S 2053 # Advisory D-4.4 */
} gtm_mcs_extended_cfg_t;

/** MCS instance control block. DO NOT INITIALIZE. Initialization occurs when @ref gtm_mcs_api_t::open is called. */
typedef struct st_gtm_mcs_instance_ctrl                   /* PRQA S 3630, 1536 # Advisory D-4.8, Advisory R-2.4 */
{
    uint32_t               open;                          ///< Whether instance is open or not .
    R_GTM0_Type          * p_gtm_arch;                    ///< Pointer of GTM ARCH register block.
    R_GTM0_MCS0_Type     * p_reg;                         ///< Pointer of GTM MCS register block.
    R_GTM0_MCS0_MEM_Type * p_ram;                         ///< Pointer of GTM MCS_MEM register block.
    R_GTM0_ICM_Type      * p_gtm_icm;                     ///< Pointer of GTM ICM register block.
    R_GTM0_1_Type        * p_gtm_intsel;                  ///< Pointer of GTM Interrupt Selection Control register block.
    const gtm_mcs_cfg_t  * p_cfg;                         ///< Pointer of the configuration structure.

    void (* p_callback)(gtm_mcs_callback_args_t * p_arg); ///< Pointer of callback function.

    void * p_context;                                     ///< Pointer of context to be passed into callback function.
    gtm_mcs_callback_args_t * p_callback_memory;          ///< Pointer of optional callback argument memory.
} gtm_mcs_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/
extern void * gp_gtm_mcs_isr_context[GTM_MCS_ISR_MAX_ENTRIES];

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const gtm_mcs_api_t g_gtm_mcs_on_gtm_mcs;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_Open(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_cfg_t const * const p_cfg);
fsp_err_t R_GTM_MCS_Close(gtm_mcs_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_MCS_CallbackSet(gtm_mcs_ctrl_t * const          p_ctrl,
                                void (                        * p_callback)(gtm_mcs_callback_args_t * p_args),
                                void * const                    p_context,
                                gtm_mcs_callback_args_t * const p_callback_memory);
fsp_err_t R_GTM_MCS_RamReset(gtm_mcs_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_MCS_ProgramLoad(gtm_mcs_ctrl_t * const p_ctrl,
                                uint32_t * const       p_program,
                                uint32_t               offset,
                                uint32_t               size);
fsp_err_t R_GTM_MCS_ProgramVerify(gtm_mcs_ctrl_t * const p_ctrl,
                                  uint32_t * const       p_program,
                                  uint32_t               offset,
                                  uint32_t               size);
fsp_err_t R_GTM_MCS_StatusGet(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_status_t * const p_status);
fsp_err_t R_GTM_MCS_TriggerSet(gtm_mcs_ctrl_t * const p_ctrl, uint32_t trigger_bit);
fsp_err_t R_GTM_MCS_TriggerClear(gtm_mcs_ctrl_t * const p_ctrl, uint32_t trigger_bit);
fsp_err_t R_GTM_MCS_ChannelEnable(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel);
fsp_err_t R_GTM_MCS_ChannelDisable(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel);
fsp_err_t R_GTM_MCS_ChannelReset(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel);
fsp_err_t R_GTM_MCS_ChannelAruCancel(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel);
fsp_err_t R_GTM_MCS_ChannelWaitCancel(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel);
fsp_err_t R_GTM_MCS_ChannelErrClear(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel);
fsp_err_t R_GTM_MCS_ChannelIrqEnable(gtm_mcs_ctrl_t * const p_ctrl,
                                     gtm_mcs_channel_t      channel,
                                     gtm_mcs_irq_type_t     irq_type);
fsp_err_t R_GTM_MCS_ChannelIrqDisable(gtm_mcs_ctrl_t * const p_ctrl,
                                      gtm_mcs_channel_t      channel,
                                      gtm_mcs_irq_type_t     irq_type);
fsp_err_t R_GTM_MCS_ChannelEirqEnable(gtm_mcs_ctrl_t * const p_ctrl,
                                      gtm_mcs_channel_t      channel,
                                      gtm_mcs_irq_type_t     eirq_type);
fsp_err_t R_GTM_MCS_ChannelEirqDisable(gtm_mcs_ctrl_t * const p_ctrl,
                                       gtm_mcs_channel_t      channel,
                                       gtm_mcs_irq_type_t     eirq_type);
fsp_err_t R_GTM_MCS_ChannelPsdIrqGenerate(gtm_mcs_ctrl_t * const p_ctrl,
                                          gtm_mcs_channel_t      channel,
                                          gtm_mcs_irq_type_t     irq_type);
fsp_err_t R_GTM_MCS_ChannelIrqClear(gtm_mcs_ctrl_t * const p_ctrl,
                                    gtm_mcs_channel_t      channel,
                                    gtm_mcs_irq_type_t     irq_type);
fsp_err_t R_GTM_MCS_ChannelRegRead(gtm_mcs_ctrl_t * const p_ctrl,
                                   gtm_mcs_channel_t      channel,
                                   gtm_mcs_register_t     reg_id,
                                   uint32_t * const       p_value);
fsp_err_t R_GTM_MCS_ChannelRegWrite(gtm_mcs_ctrl_t * const p_ctrl,
                                    gtm_mcs_channel_t      channel,
                                    gtm_mcs_register_t     reg_id,
                                    uint32_t               value);
fsp_err_t R_GTM_MCS_ChannelPcGet(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel, uint32_t * const p_pc);
fsp_err_t R_GTM_MCS_ChannelPcSet(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel, uint32_t pc);

fsp_err_t R_GTM_MCS_SintIrqEnable(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_sint_t sint);
fsp_err_t R_GTM_MCS_SintIrqDisable(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_sint_t sint);
fsp_err_t R_GTM_MCS_SintPsdIrqGenerate(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_sint_t sint);
fsp_err_t R_GTM_MCS_SintIrqClear(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_sint_t sint);

fsp_err_t R_GTM_MCS_HbpPatternCfg(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_hbp_unit_t unit, uint16_t udata,
                                  uint16_t ldata);
fsp_err_t R_GTM_MCS_HbpChannelEnable(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_hbp_unit_t unit, gtm_mcs_channel_t channel);
fsp_err_t R_GTM_MCS_HbpChannelDisable(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_hbp_unit_t unit,
                                      gtm_mcs_channel_t channel);
fsp_err_t R_GTM_MCS_HbpStatusGet(gtm_mcs_ctrl_t * const       p_ctrl,
                                 gtm_mcs_hbp_unit_t           unit,
                                 gtm_mcs_hbp_status_t * const p_status);
fsp_err_t R_GTM_MCS_HbpChannelResume(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_hbp_unit_t unit, gtm_mcs_channel_t channel);
fsp_err_t R_GTM_MCS_HbpIrqCfg(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_hbp_unit_t unit, gtm_mcs_hbp_irq_type_t hint);
fsp_err_t R_GTM_MCS_HbpPsdIrqGenerate(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_hbp_unit_t unit);
fsp_err_t R_GTM_MCS_HbpIrqClear(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_hbp_unit_t unit);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file */
FSP_FOOTER

#endif                                 /* R_GTM_MCS_H */

/*******************************************************************************************************************//**
 * @} (end addtogroup GTM_MCS)
 **********************************************************************************************************************/
