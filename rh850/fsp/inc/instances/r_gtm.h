/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef R_GTM_H
#define R_GTM_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_timer_api.h"
#include "r_gtm_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "GTM" in ASCII, used to determine if instance is open. */
#define GTM_OPEN                              (0x47544DU)
#define GTM_CLOSE                             (0U) /* PRQA S 1534 # Advisory R-2.5 */

#define GTM_ZERO                              (0U)
#define GTM_ONE                               (1U)
#define GTM_TWO                               (2U)
#define GTM_FOUR                              (4U)     /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_FIVE                              (5U)     /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_SIX                               (6U)     /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_SEVEN                             (7U)     /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_EIGHT                             (8U)     /* PRQA S 1534 # Advisory R-2.5 */

#define GTM_POS_8                             (8U)     /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_POS_6                             (6U)     /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MASK_1BIT                         (0x1U)
#define GTM_MASK_2BIT                         (0x3U)
#define GTM_MASK_4BIT                         (0xFU)
#define GTM_MASK_6BIT                         (0x3FU)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_MASK_8BIT                         (0xFFU)

#define GTM_DMA_SEL_ADDR_OFFSET               (0x300U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_DMA_SEL_DIM_INC_I                 (8U)     /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_DMA_SEL_DIM_INC_J                 (4U)     /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_CCM_INTR_MAX_8                    (8U)
#if BSP_FEATURE_DFA_IS_AVAILABLE
 #define GTM_DFA_INTR_NUMBER                  (3U)
#endif
#if (10U == BSP_FEATURE_GTM_DMASEL_NUMBER)
 #define GTM_ADC_STORE_CH_SEL_NUMBER          (6U)
 #define GTM_DMA_TRIGGER_PER_CLS              (10U)
 #define GTM_CCM_INTR_MAX_16                  (16U)
#elif (4U == BSP_FEATURE_GTM_DMASEL_NUMBER)
 #define GTM_ADC_STORE_CH_SEL_NUMBER          (3U)
 #define GTM_DMA_TRIGGER_PER_CLS              (4U)
#else
 #define GTM_ADC_STORE_CH_SEL_NUMBER          (2U)
#endif

#if ((BSP_FEATURE_GTM_IP_GEN_4) && (BSP_FEATURE_GTM_ADCI_RDC3A_SUPPORT))
 #define GTM_ADC_STORE_DATA_MODULE_NUMBER     (26U)
#endif

#if (1U == BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
 #define GTM_DPLL_INTSEL_MAX_ENTRIES          (16U)
#endif                                               /* (1U == BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

#if (BSP_FEATURE_GTM_INTSEL_SUPPORT)
 #define GTM_INTSEL_MAX_ENTRIES               (160U) ///< 16 interrupt selection per cluster, up to 10 clusters for all submodules.
 #define GTM_INT2SEL_MAX_ENTRIES              (40U)  ///< 4 interurpt 2 selection per cluster, up to 10 clusters for all submodules.

#else
 #define GTM_INTSEL_MAX_ENTRIES               (80U)  ///< 32 interrupt entries for TIM0..TIM3; 32 interrupt entries for MCS0..MCS3; 16 interrupt entries for ATOM0..ATOM3

#endif

#define GTM_CORE_INTR_NUMBER                  (7U)

/* GTM ARCH. */
#define GTM_ARCH_TO_VAL_BIT_POS               (4U)   /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_ARCH_TO_VAL_BIT_MSK               (0xFF) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_ARCH_CCM_SUPPORT_MAX_NUMBER       (10U)
#define GTM_ARCH_NUMBER_IRQ_SOURCE            (9U)

/* GTM CMU. */
#define GTM_CMU_EN_CLK_BIT_POS                (0U)
#define GTM_CMU_EN_ECLK_BIT_POS               (16U)
#define GTM_CMU_EN_FXCLK_BIT_POS              (22U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_CMU_CLK_NUMBER                    (8U)
#define GTM_CMU_ECLK_NUMBER                   (3U)
#define GTM_CMU_FXCLK_NUMBER                  (5U)
#define GTM_CMU_ALL_CLOCK_DISABLE             (0x00555555U)
#define GTM_CMU_FXCLK_DIV_1                   (1U)     /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_CMU_FXCLK_DIV_16                  (16U)    /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_CMU_FXCLK_DIV_256                 (256U)   /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_CMU_FXCLK_DIV_4096                (4096U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_CMU_FXCLK_DIV_65536               (65536U) /* PRQA S 1534 # Advisory R-2.5 */

/* Layout of the CMU frequency table gp_gtm_cmu_freq:
 *   [0..8]   Configurable clock resolution generator 0..8.
 *   [9..11]  External clock resolution generator 0..2.
 *   [12..16] Fixed clock resolution generator 0..4.
 *   [17]     Global clock resolution generator.
 *
 * GTM_CMU_CLK_NUMBER counts the generators 0..7 which share a common calculation. Generator 8 is derived
 * differently and therefore occupies one additional entry at the end of the configurable clock section.
 */
#define GTM_CMU_FREQ_CLK_NUMBER               (GTM_CMU_CLK_NUMBER + 1U)
#define GTM_CMU_FREQ_CLK_OFFSET               (0U)
#define GTM_CMU_FREQ_ECLK_OFFSET              (GTM_CMU_FREQ_CLK_NUMBER)
#define GTM_CMU_FREQ_FXCLK_OFFSET             (GTM_CMU_FREQ_CLK_NUMBER + GTM_CMU_ECLK_NUMBER)
#define GTM_CMU_FREQ_GCLK_OFFSET              (GTM_CMU_FREQ_FXCLK_OFFSET + GTM_CMU_FXCLK_NUMBER)
#define GTM_CMU_FREQ_NUMBER                   (GTM_CMU_FREQ_GCLK_OFFSET + 1U)

/* GTM CCM. */
#define GTM_CCM_CLK_NUMBER                    (8U)
#define GTM_CCM_FXCLK_NUMBER                  (5U)
#define GTM_CCM_ARP_SUPPORT_MAX_NUMBER        (10U)
#define GTM_CCM_ARP_SIZE_MIN                  (3U)
#define GTM_CCM_ARP_SIZE_MAX                  (15U)
#define GTM_CCM_TIM_CHANNEL_NUMBER            (8U)
#define GTM_CCM_TOM_OUT_CHANNEL               (16U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_CCM_ATOM_OUT_CHANNEL              (8U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_CCM_TIO_G0_OUT_CHANNEL            (8U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_CCM_MCS_CHANNEL_NUMBER            (8U)
#define GTM_CCM_EN_NUMBER                     (9U)

/* GTM TBU. */
#if (BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
 #define GTM_TBU_CHANNEL_NUMBER               (4U)    /* PRQA S 1534 # Advisory R-2.5 */
 #define GTM_TBU_ALL_CHANNEL_DISABLE          (0x55U) /* PRQA S 1534 # Advisory R-2.5 */
#else
 #define GTM_TBU_CHANNEL_NUMBER               (3U)    /* PRQA S 1534 # Advisory R-2.5 */
 #define GTM_TBU_ALL_CHANNEL_DISABLE          (0x15U)
#endif

/* GTM ARU. */
#define GTM_ARU_DYN_CLK_WAIT_BIT_POS          (24U)
#define GTM_ARU_DYN_UPDATE_EN_BIT_POS         (28U)
#define GTM_ARU_MASTER_ID_NUMBER              (6U)
#define GTM_ARU_INTERFACE_NUMBER              (2U)
#define GTM_ARU_INTERFACE_0                   (0U)
#define GTM_ARU_INTERFACE_1                   (1U)
#define GTM_ARU_DBG_CHANNEL_NUMBER            (2U)
#define GTM_ARU_DBG_0                         (0U)
#define GTM_ARU_DBG_1                         (1U)
#define GTM_ARU_DATA_L_WRITE_VALID            (0x1FFFFFFFU)
#define GTM_ARU_NUMBER_IRQ_SOURCE             (3U)

/* GTM BRC. */
#define GTM_BRC_BRC_MODE_BIT_POS              (12U)       /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_BRC_EN_TRASHBIN_BIT_POS           (22U)       /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_BRC_EN_DEST_BIT_MSK               (0x3FFFFFU) /* PRQA S 1534 # Advisory R-2.5 */

#define GTM_BRC_NUMBER_INPUT_CHANNEL          (12U)
#define GTM_BRC_NUMBER_OUTPUT_CHANNEL         (22U)
#define GTM_BRC_NUMBER_IRQ_SOURCE             (13U)

/* GTM MCFG.*/
#define GTM_MCFG_MCS_SUPPORT_MAX_NUMBER       (10U)

/* GTM CMP. */
#define GTM_CMP_ABWC_EN_BIT_POS               (0U)
#define GTM_CMP_TBWC_EN_BIT_POS               (12U)

#define GTM_CMP_NUMBER_ABWC_CHANNEL           (12U)
#define GTM_CMP_NUMBER_TBWC_CHANNEL           (12U)
#define GTM_CMP_NUMBER_IRQ_SOURCE             (24U)

/* Comparator bits implemented in CMP_EN, CMP_IRQ_NOTIFY, CMP_IRQ_EN, CMP_IRQ_FORCINT and CMP_EIRQ_EN.
 * On a device without TOM instances the comparators behind the bits 11 to 23 have no input source.
 * Writing 1 to one of these bits is answered on the AEI bus with an illegal address access, which
 * discards the complete write access (GTM-IP errata GTM-IP-155). */
#if (0U == BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE)
 #define GTM_CMP_REG_WRITE_MASK               (0x000007FFU)
#else
 #define GTM_CMP_REG_WRITE_MASK               (0x00FFFFFFU) /* PRQA S 1534 # Advisory R-2.5 */
#endif

/* GTM MON */
#define GTM_MON_ACT_CMU8_BIT_POS              (14U)
#define GTM_MON_ACT_CMUFX0_BIT_POS            (8U)
#define GTM_MON_CMP_ERR_BIT_POS               (16U)
#define GTM_MON_MCS0_ERR_BIT_POS              (20U)

/* GTM ICM */
#define GTM_ICM_MEI_PSM_SUPPORT_MAX_NUMBER    (2U)
#define GTM_ICM_MEI_PSM0_BIT_POS              (2U)
#define GTM_ICM_MEI_TIM_SUPPORT_MAX_NUMBER    (8U)
#define GTM_ICM_MEI_TIM0_BIT_POS              (4U)
#define GTM_ICM_MEI_MCS_SUPPORT_MAX_NUMBER    (8U)
#define GTM_ICM_MEI_MCS0_BIT_POS              (12U)
#define GTM_ICM_MEI_SPE_SUPPORT_MAX_NUMBER    (4U)
#define GTM_ICM_MEI_SPE0_BIT_POS              (20U)
#define GTM_ICM_MEI_CMP_BIT_POS               (24U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_ICM_MEI_DPLL_BIT_POS              (25U) /* PRQA S 1534 # Advisory R-2.5 */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** GTM common param enable/disable. */
typedef enum e_gtm_common_param                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DISABLE = 0U,                            ///< GTM disable.
    GTM_ENABLE  = 1U,                            ///< GTM enable.
} gtm_common_param_t;

/** GTM common interrupt mode. */
typedef enum e_gtm_common_irq_mode               /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_INTR_LEVEL_MODE        = 0U,             ///< Level Interrupt Mode.
    GTM_INTR_PULSE_MODE        = 1U,             ///< Pulse Interrupt Mode.
    GTM_INTR_PULSE_NOTIFY_MODE = 2U,             ///< Pulse-Notify Interrupt Mode.
    GTM_INTR_SINGLE_PULSE_MODE = 3U,             ///< Single-Pulse Interrupt Mode.
} gtm_common_irq_mode_t;

/** GTM common irq status. */
typedef enum e_gtm_common_irq_status             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_IRQ_CLEAR    = 0U,                       ///< No interrupt raised.
    GTM_IRQ_OCCURRED = 1U,                       ///< Interrupt was raised.
} gtm_common_irq_status_t;

/** GTM ARCH/AEI timeout mode. */
typedef enum e_gtm_arch_to_mode                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ARCH_AEI_TO_MODE_OBSERVE_ONCE = 0U,      ///< Observe once.
    GTM_ARCH_AEI_TO_MODE_ABORT_ONCE   = 1U,      ///< Abort once.
    GTM_ARCH_AEI_TO_MODE_RETRY        = 2U,      ///< Retry.
    GTM_ARCH_AEI_TO_MODE_ABORT        = 3U,      ///< Abort.
} gtm_arch_to_mode_t;

/** GTM ARCH/AEI Input source selection for signal TIM[i]_AUX_IN. */
typedef enum e_gtm_arch_src_in_mux               /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ARCH_SRC_IN_MUX_DIFF = 0U,               ///< Use for TIM[i] channel j the output of TOM[k] channel j+h; k = floor( i / 2); h = mod(i , 2) *8; j = {0, 1,..., 7}.
    GTM_ARCH_SRC_IN_MUX_SAME = 1U,               ///< Use for TIM[i] channel j the output of TOM[i] channel j (TIM and TOM are in the same cluster); j = {0, 1,..., 7}.
} gtm_arch_src_in_mux_t;

/** GTM ARCH/AEI cluster clock configuration. */
typedef enum e_gtm_arch_cls_clk_div              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ARCH_CLS_CLK_DIV_DISABLED     = 0U,      ///< Cluster is disabled.
    GTM_ARCH_CLS_CLK_DIV_ENABLED      = 1U,      ///< Cluster is enabled without clock divider.
    GTM_ARCH_CLS_CLK_DIV_ENABLED_HALF = 2U,      ///< Cluster is enabled with clock divider 2.
} gtm_arch_cls_clk_div_t;

/** GTM ARCH/AEI aru communication. */
typedef enum e_gtm_arch_aru_com_dis              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ARCH_ARU_COM_ENABLED  = 0U,              ///< ARU communication to all clusters enabled.
    GTM_ARCH_ARU_COM_DISABLED = 1U,              ///< ARU communication disabled to all clusters, except the own.
} gtm_arch_aru_com_dis_t;

/** GTM ARCH/AEI AEI bridge operation mode. */
typedef enum e_gtm_arch_brg_mode                 /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ARCH_BRG_MODE_SYNC  = 0U,                ///< AEI bridge operates in sync_bridge mode.
    GTM_ARCH_BRG_MODE_ASYNC = 1U,                ///< AEI bridge operates in async_bridge mode.
} gtm_arch_brg_mode_t;

/** GTM ARCH/AEI mask write response. */
typedef enum e_gtm_arch_msk_wr_rsp               /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ARCH_MSK_WR_RSP_DISABLED = 0U,           ///< Do not mask the write response.
    GTM_ARCH_MSK_WR_RSP_ENABLED  = 1U,           ///< Mask write response.
} gtm_arch_msk_wr_rsp_t;

/** GTM ARCH/AEI bypass synchronizer storage elements (only impact for async bridge mode). */
typedef enum e_gtm_arch_bypass_sync              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ARCH_BYPASS_SYNC_DISABLED = 0U,          ///< Synchronizer storage elements in use, latency increase due to synchronization (aei_clk to CLK and back CLK to aei_clk).
    GTM_ARCH_BYPASS_SYNC_ENABLED  = 1U,          ///< Synchronizer storage elements are bypassed. No additional latency due to synchronization.
} gtm_arch_bypass_sync_t;

/** GTM ARCH/AEI mcs aeim access in cluster. */
typedef enum e_gtm_arch_mcs_aeim_cls             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ARCH_MCS_AEIM_CLS_STATUS_ENABLED   = 0U, ///< MCS AEIM access in cluster j enabled.
    GTM_ARCH_MCS_AEIM_CLS_TRIGGER_ENABLED  = 1U, ///< Enable MCS AEIM access in cluster j.
    GTM_ARCH_MCS_AEIM_CLS_TRIGGER_DISABLED = 2U, ///< Disable MCS AEIM access in cluster j.
    GTM_ARCH_MCS_AEIM_CLS_STATUS_DISABLED  = 3U, ///< MCS AEIM access in cluster j disabled.
} gtm_arch_mcs_aeim_cls_t;

/** GTM ARCH/AEI interrupt sources. */
typedef enum e_gtm_arch_intr_src                 /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_AEI_TO_XPT_IRQ    = 0U,                  ///< AEI timeout exception occurred.
    GTM_AEI_USP_ADDR_IRQ  = 1U,                  ///< AEI unsupported address interrupt.
    GTM_AEI_IM_ADDR_IRQ   = 2U,                  ///< AEI illegal Module address interrupt.
    GTM_AEI_USP_BE_IRQ    = 3U,                  ///< AEI unsupported byte enable interrupt.
    GTM_AEIM_USP_ADDR_IRQ = 4U,                  ///< AEI master port unsupported address interrupt.
    GTM_AEIM_IM_ADDR_IRQ  = 5U,                  ///< AEI master port illegal Module address interrupt.
    GTM_AEIM_USP_BE_IRQ   = 6U,                  ///< AEI master port unsupported byte enable interrupt.
    GTM_CLK_EN_ERR_IRQ    = 7U,                  ///< Clock enable error interrupt.
    GTM_CLK_PER_ERR_IRQ   = 8U,                  ///< Clock period error interrupt.
} gtm_arch_intr_src_t;

/** GTM ARCH/AEI read/write exception flag. */
typedef enum e_gtm_aei_xpt_flag                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_AEI_XPT_FLAG_READ  = 0U,                 ///< AEI exception occurred for read transaction.
    GTM_AEI_XPT_FLAG_WRITE = 1U,                 ///< AEI exception occurred for write transaction.
} gtm_aei_xpt_flag_t;

/** GTM CMU configurable clock resolution generator. */
typedef enum e_gtm_cmu_clk_res_type              /* PRQA S 1536 # Advisory R-2.4 */
{
    /* PRQA S 1710 ++ # Advisory D-4.5 */
    GTM_CMU_CLK_RES_0 = 0U,                      ///< Clock resolution 0.
    GTM_CMU_CLK_RES_1 = 1U,                      ///< Clock resolution 1.
    GTM_CMU_CLK_RES_2 = 2U,                      ///< Clock resolution 2.
    GTM_CMU_CLK_RES_3 = 3U,                      ///< Clock resolution 3.
    GTM_CMU_CLK_RES_4 = 4U,                      ///< Clock resolution 4.
    GTM_CMU_CLK_RES_5 = 5U,                      ///< Clock resolution 5.
    GTM_CMU_CLK_RES_6 = 6U,                      ///< Clock resolution 6.
    GTM_CMU_CLK_RES_7 = 7U,                      ///< Clock resolution 7.
    GTM_CMU_CLK_RES_8 = 8U,                      ///< Clock resolution 8.

    /* PRQA S 1710 -- */
} gtm_cmu_clk_res_type_t;

/** GTM CMU external clock resolution generator. */
typedef enum e_gtm_cmu_eclk_res_type        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_CMU_ECLK_RES_0 = 0U,                ///< External clock resolution 0.
    GTM_CMU_ECLK_RES_1 = 1U,                ///< External clock resolution 1.
    GTM_CMU_ECLK_RES_2 = 2U,                ///< External clock resolution 2.
} gtm_cmu_eclk_res_type_t;

/** GTM CMU fixed clock resolution generator. */
typedef enum e_gtm_cmu_fxclk_res_type       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_CMU_FXCLK_RES_0 = 0U,               ///< Fixed clock resolution 0.
    GTM_CMU_FXCLK_RES_1 = 1U,               ///< Fixed clock resolution 1.
    GTM_CMU_FXCLK_RES_2 = 2U,               ///< Fixed clock resolution 2.
    GTM_CMU_FXCLK_RES_3 = 3U,               ///< Fixed clock resolution 3.
    GTM_CMU_FXCLK_RES_4 = 4U,               ///< Fixed clock resolution 4.
} gtm_cmu_fxclk_res_type_t;                 /* PRQA S 1535 # Advisory R-2.3 */

/** GTM CMU clock enable. */
typedef enum e_gtm_cmu_en_clk               /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_CMU_EN_CLK_STATUS_DISABLED  = 0U,   ///< Clock is disabled.
    GTM_CMU_EN_CLK_TRIGGER_DISABLED = 1U,   ///< Disable clock signal and reinitialize internal states.
    GTM_CMU_EN_CLK_TRIGGER_ENABLED  = 2U,   ///< Enable clock signal.
    GTM_CMU_EN_CLK_STATUS_ENABLED   = 3U,   ///< Clock is enabled.
} gtm_cmu_en_clk_t;

/** GTM CMU source selection as output of clock resolution generator 6 and 7. */
typedef enum e_gtm_cmu_clk_sel              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_CMU_CLK_SEL_INTERNAL = 0U,          ///< Use current output of clock resolution generator 6, 7.
#if (BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    GTM_CMU_CLK_SEL_SUB_INC2_DPLL  = 1U,    ///< Use signal SUB_INC2 of module DPLL as output of clock resolution generator 6.
    GTM_CMU_CLK_SEL_SUB_INC1_DPLL  = 1U,    ///< Use signal SUB_INC1 of module DPLL as output of clock resolution generator 7.
    GTM_CMU_CLK_SEL_SUB_INC1C_DPLL = 2U,    ///< Use signal SUB_INC1C of module DPLL as output of clock resolution generator 6.
    GTM_CMU_CLK_SEL_SUB_INC2C_DPLL = 2U,    ///< Use signal SUB_INC2C of module DPLL as output of clock resolution generator 7.
#endif  // (BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    GTM_CMU_CLK_SEL_CCM0_CLK_RES_7 = 3U,    ///< Use signal CCM[0]_CLK_RES[7:7] of submodule CCM0 as output of clock resolution 6.
} gtm_cmu_clk_sel_t;

/** GTM CMU input selection for fixed clock resolution generator. */
typedef enum e_gtm_cmu_fxclk_sel            /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_CMU_FXCLK_SEL_GCLK_EN   = 0U,       ///< CMU_GCLK_EN selected.
    GTM_CMU_FXCLK_SEL_CLK_RES_0 = 1U,       ///< CMU_CLK_RES[0:0] selected.
    GTM_CMU_FXCLK_SEL_CLK_RES_1 = 2U,       ///< CMU_CLK_RES[1:1] selected.
    GTM_CMU_FXCLK_SEL_CLK_RES_2 = 3U,       ///< CMU_CLK_RES[2:2] selected.
    GTM_CMU_FXCLK_SEL_CLK_RES_3 = 4U,       ///< CMU_CLK_RES[3:3] selected.
    GTM_CMU_FXCLK_SEL_CLK_RES_4 = 5U,       ///< CMU_CLK_RES[4:4] selected.
    GTM_CMU_FXCLK_SEL_CLK_RES_5 = 6U,       ///< CMU_CLK_RES[5:5] selected.
    GTM_CMU_FXCLK_SEL_CLK_RES_6 = 7U,       ///< CMU_CLK_RES[6:6] selected.
    GTM_CMU_FXCLK_SEL_CLK_RES_7 = 8U,       ///< CMU_CLK_RES[7:7] selected.
} gtm_cmu_fxclk_sel_t;

/** GTM CMU input selection for clock resolution generators 0..7. */
typedef enum e_gtm_cmu_clk_ext_div          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_CMU_CLK_EXT_DIV_GCLK_EN  = 0U,      ///< Use Clock resolution CMU_GCLK_EN, as input for Configurable Clock Resolution Generator 0..7.
    GTM_CMU_CLK_EXT_DIV_ECLK1_EN = 1U,      ///< Use Clock resolution CMU_ECLK1_EN, as input for Configurable Clock Resolution Generator 0..7.
} gtm_cmu_clk_ext_div_t;

/** GTM CMU input selection for clock resolution generator 8. */
typedef enum e_gtm_cmu_clk_ext_div_8        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_CMU_CLK_EXT_DIV_CLS0_CLK = 0U,      ///< Use Clock resolution "1", which corresponds to the cluster clock CLS[0]_CLK operating frequency CLS[0]_CLK, as input for Configurable Clock Resolution Generator 8.
    GTM_CMU_CLK_EXT_DIV_ECLK0_EN = 1U,      ///< Use Clock resolution CMU_ECLK0_EN, as input for Configurable Clock Resolution Generator 8.
} gtm_cmu_clk_ext_div_8_t;

/** GTM CMU synchronizing ARU and clock source. */
typedef enum e_gtm_cmu_glb_ctrl             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_CMU_CLK_NO_SYNC_ARU = 0U,           ///< ARU counter has no synchronization with enabling of CMU clock resolution generator.
    GTM_CMU_CLK_SYNC_ARU    = 1U,           ///< Start of ARU counter is synchronized with enabling of CMU clock resolution generator. Hence, reset ARU caddr counter and ARU dynamic route counter.
} gtm_cmu_glb_ctrl_t;                       /* PRQA S 1535 # Advisory R-2.3 */

/** GTM CCM enable clock signal for submodule. */
typedef enum e_gtm_ccm_en                   /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_CCM_EN_TIM          = 0U,           ///< Enable TIM.
    GTM_CCM_EN_TOM_SPE_TDTM = 1U,           ///< Enable TOM, SPE and TDTM.
    GTM_CCM_EN_ATOM_ADTM    = 2U,           ///< Enable ATOM and ADTM.
    GTM_CCM_EN_MCS          = 3U,           ///< Enable MCS.
    GTM_CCM_EN_DPLL_MAP     = 4U,           ///< Enable DPLL and MAP.
    GTM_CCM_EN_BRC          = 5U,           ///< Enable BRC.
    GTM_CCM_EN_PSM          = 6U,           ///< Enable PSM.
    GTM_CCM_EN_CMP_MON      = 7U,           ///< Enable CMP and MON.
    GTM_CCM_EN_TIO_DTM      = 8U,           ///< Enable TIO and connected DTM.
} gtm_ccm_en_t;

/** GTM CCM clock source signal selector. */
typedef enum e_gtm_ccm_clk_src              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_CCM_CLK_SRC_CMU_CLK_RES_Y = 0U,     ///< Use CMU_CLK_RES[y:y] signal of CMU as CCM[i]_CLK_RES[y:y] signal within Cluster.
    GTM_CCM_CLK_SRC_CMU_CLK_RES_8 = 1U,     ///< Use CMU_CLK_RES[8:8] signal of CMU as CCM[i]_CLK_RES[y:y] signal within Cluster.
    GTM_CCM_CLK_SRC_TIM_EXT_CAP_Y = 2U,     ///< Use TIM_EXT_CAPTURE[y:y] of TIM[i] signal as CCM[i]_CLK_RES[y:y] signal within Cluster.
} gtm_ccm_clk_src_t;

/** GTM CCM fixed clock source signal selector. */
typedef enum e_gtm_ccm_fxclk_src            /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_CCM_FXCLK_SRC_CMU_FXCLK_RES_0 = 0U, ///< Use CMU_FXCLK_RES[0:0] signal of CMU as CCM[i]_FXCLK_RES[0:0] signal within Cluster.
    GTM_CCM_FXCLK_SRC_CMU_CLK_RES_8   = 1U, ///< Use CMU_CLK_RES[8:8] signal of CMU as CCM[i]_FXCLK_RES[0:0] signal within Cluster.
} gtm_ccm_fxclk_src_t;

/** GTM CCM AEIM exception status. */
typedef enum e_gtm_ccm_exception_sta        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_CCM_AEIM_XPT_STA_NO_ERROR    = 0U,  ///< No invalid MCS bus master access occurred.
    GTM_CCM_AEIM_XPT_STA_ILLEGAL_ACC = 2U,  ///< Illegal module access of MCS bus master.
    GTM_CCM_AEIM_XPT_STA_INVALID_ACC = 3U,  ///< Invalid MCS bus master access to unsupported address.
} gtm_ccm_exception_sta_t;

/** GTM TBU time base type. */
typedef enum e_gtm_tbu_ts_type              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TBU_TS0_BASE = 0U,                  ///< TBU_TS0_BASE.
    GTM_TBU_TS1_BASE = 1U,                  ///< TBU_TS1_BASE.
    GTM_TBU_TS2_BASE = 2U,                  ///< TBU_TS2_BASE.
#if (BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    GTM_TBU_TS3_BASE = 3U,                  ///< TBU_TS3_BASE.
#endif
} gtm_tbu_ts_type_t;                        /* PRQA S 1535 # Advisory R-2.3 */

/** GTM TBU global channel enable/disable. */
typedef enum e_gtm_tbu_endis_ch             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TBU_ENDIS_CH_STATUS_DISABLED  = 0U, ///< Channel is disabled.
    GTM_TBU_ENDIS_CH_TRIGGER_DISABLED = 1U, ///< Disable channel.
    GTM_TBU_ENDIS_CH_TRIGGER_ENABLED  = 2U, ///< Enable channel.
    GTM_TBU_ENDIS_CH_STATUS_ENABLED   = 3U, ///< Channel is enabled.
} gtm_tbu_endis_ch_t;

/** GTM TBU register solution for time base value. */
typedef enum e_gtm_tbu_low_res              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TBU_LOW_RES_23_0 = 0U,              ///< TBU channel uses lower counter bits [23:0].
    GTM_TBU_LOW_RES_26_3 = 1U,              ///< TBU channel uses upper counter bits [26:3].
} gtm_tbu_low_res_t;

/** GTM TBU channel mode. */
typedef enum e_gtm_tbu_ch_mode              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TBU_CH_MODE_FREERUN          = 0U,  ///< Free running counter mode.
    GTM_TBU_CH_MODE_FORWARD_BACKWARD = 1U,  ///< Forward/backward counter mode.
} gtm_tbu_ch_mode_t;

/** GTM TBU channel clock source for time base counter. */
typedef enum e_gtm_tbu_ch_clk_src           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TBU_CCM0_CLK_RES_0 = 0U,            ///< CCM[0]_CLK_RES[0:0] selected.
    GTM_TBU_CCM0_CLK_RES_1 = 1U,            ///< CCM[0]_CLK_RES[1:1] selected.
    GTM_TBU_CCM0_CLK_RES_2 = 2U,            ///< CCM[0]_CLK_RES[2:2] selected.
    GTM_TBU_CCM0_CLK_RES_3 = 3U,            ///< CCM[0]_CLK_RES[3:3] selected.
    GTM_TBU_CCM0_CLK_RES_4 = 4U,            ///< CCM[0]_CLK_RES[4:4] selected.
    GTM_TBU_CCM0_CLK_RES_5 = 5U,            ///< CCM[0]_CLK_RES[5:5] selected.
    GTM_TBU_CCM0_CLK_RES_6 = 6U,            ///< CCM[0]_CLK_RES[6:6] selected.
    GTM_TBU_CCM0_CLK_RES_7 = 7U,            ///< CCM[0]_CLK_RES[7:7] selected.
} gtm_tbu_ch_clk_src_t;

/** GTM TBU channel selector for modulo counter. */
typedef enum e_gtm_tbu_use_ch2              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TBU_USE_TBU_CH1 = 0U,               ///< TBU_CH1 values used. (SUB_INC1C for clock, DIR1 for counter direction, TBU_TS1_BASE for capturing).
    GTM_TBU_USE_TBU_CH2 = 1U,               ///< TBU_CH2 values used. (SUB_INC2C for clock, DIR2 for counter direction, TBU_TS2_BASE for capturing).
} gtm_tbu_use_ch2_t;

/** GTM TBU direction for the time base counter. */
typedef enum e_gtm_tbu_dir                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TBU_DIR_FORWARD  = 0U,              ///< Indicating forward direction for time base channel.
    GTM_TBU_DIR_BACKWARD = 1U,              ///< Indicating backward direction for time base channel.
} gtm_tbu_dir_t;

/** GTM ARU write address. */
typedef enum e_gtm_aru_write_addr           /* PRQA S 1536 # Advisory R-2.4 */
{
    ARU_EMPTY_ADDR = 0x1FEU,
    ARU_FULL_ADDR  = 0x1FFU,
    ARU_WRADDR     = 0x000U,
#if (BSP_FEATURE_GTM_IP_GEN_4)
    F2A0_WRADDR0   = 0x001U,
    F2A0_WRADDR1   = 0x002U,
    F2A0_WRADDR2   = 0x003U,
    F2A0_WRADDR3   = 0x004U,
    F2A0_WRADDR4   = 0x005U,
    F2A0_WRADDR5   = 0x006U,
    F2A0_WRADDR6   = 0x007U,
    F2A0_WRADDR7   = 0x008U,
    F2A1_WRADDR0   = 0x009U,
    F2A1_WRADDR1   = 0x00AU,
    F2A1_WRADDR2   = 0x00BU,
    F2A1_WRADDR3   = 0x00CU,
    F2A1_WRADDR4   = 0x00DU,
    F2A1_WRADDR5   = 0x00EU,
    F2A1_WRADDR6   = 0x00FU,
    F2A1_WRADDR7   = 0x010U,
    F2A2_WRADDR0   = 0x011U,
    F2A2_WRADDR1   = 0x012U,
    F2A2_WRADDR2   = 0x013U,
    F2A2_WRADDR3   = 0x014U,
    F2A2_WRADDR4   = 0x015U,
    F2A2_WRADDR5   = 0x016U,
    F2A2_WRADDR6   = 0x017U,
    F2A2_WRADDR7   = 0x018U,
    BRC_WRADDR0    = 0x019U,
    BRC_WRADDR1    = 0x01AU,
    BRC_WRADDR2    = 0x01BU,
    BRC_WRADDR3    = 0x01CU,
    BRC_WRADDR4    = 0x01DU,
    BRC_WRADDR5    = 0x01EU,
    BRC_WRADDR6    = 0x01FU,
    BRC_WRADDR7    = 0x020U,
    BRC_WRADDR8    = 0x021U,
    BRC_WRADDR9    = 0x022U,
    BRC_WRADDR10   = 0x023U,
    BRC_WRADDR11   = 0x024U,
    BRC_WRADDR12   = 0x025U,
    BRC_WRADDR13   = 0x026U,
    BRC_WRADDR14   = 0x027U,
    BRC_WRADDR15   = 0x028U,
    BRC_WRADDR16   = 0x029U,
    BRC_WRADDR17   = 0x02AU,
    BRC_WRADDR18   = 0x02BU,
    BRC_WRADDR19   = 0x02CU,
    BRC_WRADDR20   = 0x02DU,
    BRC_WRADDR21   = 0x02EU,
    DPLL_WRADDR0   = 0x02FU,
    DPLL_WRADDR1   = 0x030U,
    DPLL_WRADDR2   = 0x031U,
    DPLL_WRADDR3   = 0x032U,
    DPLL_WRADDR4   = 0x033U,
    DPLL_WRADDR5   = 0x034U,
    DPLL_WRADDR6   = 0x035U,
    DPLL_WRADDR7   = 0x036U,
    DPLL_WRADDR8   = 0x037U,
    DPLL_WRADDR9   = 0x038U,
    DPLL_WRADDR10  = 0x039U,
    DPLL_WRADDR11  = 0x03AU,
    DPLL_WRADDR12  = 0x03BU,
    DPLL_WRADDR13  = 0x03CU,
    DPLL_WRADDR14  = 0x03DU,
    DPLL_WRADDR15  = 0x03EU,
    DPLL_WRADDR16  = 0x03FU,
    DPLL_WRADDR17  = 0x040U,
    DPLL_WRADDR18  = 0x041U,
    DPLL_WRADDR19  = 0x042U,
    DPLL_WRADDR20  = 0x043U,
    DPLL_WRADDR21  = 0x044U,
    DPLL_WRADDR22  = 0x045U,
    DPLL_WRADDR23  = 0x046U,
    DPLL_WRADDR24  = 0x047U,
    DPLL_WRADDR25  = 0x048U,
    DPLL_WRADDR26  = 0x049U,
    DPLL_WRADDR27  = 0x04AU,
    DPLL_WRADDR28  = 0x04BU,
    DPLL_WRADDR29  = 0x04CU,
    DPLL_WRADDR30  = 0x04DU,
    DPLL_WRADDR31  = 0x04EU,
    MCS0_WRADDR0   = 0x04FU,
    MCS0_WRADDR1   = 0x050U,
    MCS0_WRADDR2   = 0x051U,
    MCS0_WRADDR3   = 0x052U,
    MCS0_WRADDR4   = 0x053U,
    MCS0_WRADDR5   = 0x054U,
    MCS0_WRADDR6   = 0x055U,
    MCS0_WRADDR7   = 0x056U,
    MCS0_WRADDR8   = 0x057U,
    MCS0_WRADDR9   = 0x058U,
    MCS0_WRADDR10  = 0x059U,
    MCS0_WRADDR11  = 0x05AU,
    MCS0_WRADDR12  = 0x05BU,
    MCS0_WRADDR13  = 0x05CU,
    MCS0_WRADDR14  = 0x05DU,
    MCS0_WRADDR15  = 0x05EU,
    MCS0_WRADDR16  = 0x05FU,
    MCS0_WRADDR17  = 0x060U,
    MCS0_WRADDR18  = 0x061U,
    MCS0_WRADDR19  = 0x062U,
    MCS0_WRADDR20  = 0x063U,
    MCS0_WRADDR21  = 0x064U,
    MCS0_WRADDR22  = 0x065U,
    MCS0_WRADDR23  = 0x066U,
    MCS1_WRADDR0   = 0x067U,
    MCS1_WRADDR1   = 0x068U,
    MCS1_WRADDR2   = 0x069U,
    MCS1_WRADDR3   = 0x06AU,
    MCS1_WRADDR4   = 0x06BU,
    MCS1_WRADDR5   = 0x06CU,
    MCS1_WRADDR6   = 0x06DU,
    MCS1_WRADDR7   = 0x06EU,
    MCS1_WRADDR8   = 0x06FU,
    MCS1_WRADDR9   = 0x070U,
    MCS1_WRADDR10  = 0x071U,
    MCS1_WRADDR11  = 0x072U,
    MCS1_WRADDR12  = 0x073U,
    MCS1_WRADDR13  = 0x074U,
    MCS1_WRADDR14  = 0x075U,
    MCS1_WRADDR15  = 0x076U,
    MCS1_WRADDR16  = 0x077U,
    MCS1_WRADDR17  = 0x078U,
    MCS1_WRADDR18  = 0x079U,
    MCS1_WRADDR19  = 0x07AU,
    MCS1_WRADDR20  = 0x07BU,
    MCS1_WRADDR21  = 0x07CU,
    MCS1_WRADDR22  = 0x07DU,
    MCS1_WRADDR23  = 0x07EU,
    MCS2_WRADDR0   = 0x07FU,
    MCS2_WRADDR1   = 0x080U,
    MCS2_WRADDR2   = 0x081U,
    MCS2_WRADDR3   = 0x082U,
    MCS2_WRADDR4   = 0x083U,
    MCS2_WRADDR5   = 0x084U,
    MCS2_WRADDR6   = 0x085U,
    MCS2_WRADDR7   = 0x086U,
    MCS2_WRADDR8   = 0x087U,
    MCS2_WRADDR9   = 0x088U,
    MCS2_WRADDR10  = 0x089U,
    MCS2_WRADDR11  = 0x08AU,
    MCS2_WRADDR12  = 0x08BU,
    MCS2_WRADDR13  = 0x08CU,
    MCS2_WRADDR14  = 0x08DU,
    MCS2_WRADDR15  = 0x08EU,
    MCS2_WRADDR16  = 0x08FU,
    MCS2_WRADDR17  = 0x090U,
    MCS2_WRADDR18  = 0x091U,
    MCS2_WRADDR19  = 0x092U,
    MCS2_WRADDR20  = 0x093U,
    MCS2_WRADDR21  = 0x094U,
    MCS2_WRADDR22  = 0x095U,
    MCS2_WRADDR23  = 0x096U,
    MCS3_WRADDR0   = 0x097U,
    MCS3_WRADDR1   = 0x098U,
    MCS3_WRADDR2   = 0x099U,
    MCS3_WRADDR3   = 0x09AU,
    MCS3_WRADDR4   = 0x09BU,
    MCS3_WRADDR5   = 0x09CU,
    MCS3_WRADDR6   = 0x09DU,
    MCS3_WRADDR7   = 0x09EU,
    MCS3_WRADDR8   = 0x09FU,
    MCS3_WRADDR9   = 0x0A0U,
    MCS3_WRADDR10  = 0x0A1U,
    MCS3_WRADDR11  = 0x0A2U,
    MCS3_WRADDR12  = 0x0A3U,
    MCS3_WRADDR13  = 0x0A4U,
    MCS3_WRADDR14  = 0x0A5U,
    MCS3_WRADDR15  = 0x0A6U,
    MCS3_WRADDR16  = 0x0A7U,
    MCS3_WRADDR17  = 0x0A8U,
    MCS3_WRADDR18  = 0x0A9U,
    MCS3_WRADDR19  = 0x0AAU,
    MCS3_WRADDR20  = 0x0ABU,
    MCS3_WRADDR21  = 0x0ACU,
    MCS3_WRADDR22  = 0x0ADU,
    MCS3_WRADDR23  = 0x0AEU,
    MCS4_WRADDR0   = 0x0AFU,
    MCS4_WRADDR1   = 0x0B0U,
    MCS4_WRADDR2   = 0x0B1U,
    MCS4_WRADDR3   = 0x0B2U,
    MCS4_WRADDR4   = 0x0B3U,
    MCS4_WRADDR5   = 0x0B4U,
    MCS4_WRADDR6   = 0x0B5U,
    MCS4_WRADDR7   = 0x0B6U,
    MCS4_WRADDR8   = 0x0B7U,
    MCS4_WRADDR9   = 0x0B8U,
    MCS4_WRADDR10  = 0x0B9U,
    MCS4_WRADDR11  = 0x0BAU,
    MCS4_WRADDR12  = 0x0BBU,
    MCS4_WRADDR13  = 0x0BCU,
    MCS4_WRADDR14  = 0x0BDU,
    MCS4_WRADDR15  = 0x0BEU,
    MCS4_WRADDR16  = 0x0BFU,
    MCS4_WRADDR17  = 0x0C0U,
    MCS4_WRADDR18  = 0x0C1U,
    MCS4_WRADDR19  = 0x0C2U,
    MCS4_WRADDR20  = 0x0C3U,
    MCS4_WRADDR21  = 0x0C4U,
    MCS4_WRADDR22  = 0x0C5U,
    MCS4_WRADDR23  = 0x0C6U,
    MCS5_WRADDR0   = 0x0C7U,
    MCS5_WRADDR1   = 0x0C8U,
    MCS5_WRADDR2   = 0x0C9U,
    MCS5_WRADDR3   = 0x0CAU,
    MCS5_WRADDR4   = 0x0CBU,
    MCS5_WRADDR5   = 0x0CCU,
    MCS5_WRADDR6   = 0x0CDU,
    MCS5_WRADDR7   = 0x0CEU,
    MCS5_WRADDR8   = 0x0CFU,
    MCS5_WRADDR9   = 0x0D0U,
    MCS5_WRADDR10  = 0x0D1U,
    MCS5_WRADDR11  = 0x0D2U,
    MCS5_WRADDR12  = 0x0D3U,
    MCS5_WRADDR13  = 0x0D4U,
    MCS5_WRADDR14  = 0x0D5U,
    MCS5_WRADDR15  = 0x0D6U,
    MCS5_WRADDR16  = 0x0D7U,
    MCS5_WRADDR17  = 0x0D8U,
    MCS5_WRADDR18  = 0x0D9U,
    MCS5_WRADDR19  = 0x0DAU,
    MCS5_WRADDR20  = 0x0DBU,
    MCS5_WRADDR21  = 0x0DCU,
    MCS5_WRADDR22  = 0x0DDU,
    MCS5_WRADDR23  = 0x0DEU,
    MCS6_WRADDR0   = 0x0DFU,
    MCS6_WRADDR1   = 0x0E0U,
    MCS6_WRADDR2   = 0x0E1U,
    MCS6_WRADDR3   = 0x0E2U,
    MCS6_WRADDR4   = 0x0E3U,
    MCS6_WRADDR5   = 0x0E4U,
    MCS6_WRADDR6   = 0x0E5U,
    MCS6_WRADDR7   = 0x0E6U,
    MCS6_WRADDR8   = 0x0E7U,
    MCS6_WRADDR9   = 0x0E8U,
    MCS6_WRADDR10  = 0x0E9U,
    MCS6_WRADDR11  = 0x0EAU,
    MCS6_WRADDR12  = 0x0EBU,
    MCS6_WRADDR13  = 0x0ECU,
    MCS6_WRADDR14  = 0x0EDU,
    MCS6_WRADDR15  = 0x0EEU,
    MCS6_WRADDR16  = 0x0EFU,
    MCS6_WRADDR17  = 0x0F0U,
    MCS6_WRADDR18  = 0x0F1U,
    MCS6_WRADDR19  = 0x0F2U,
    MCS6_WRADDR20  = 0x0F3U,
    MCS6_WRADDR21  = 0x0F4U,
    MCS6_WRADDR22  = 0x0F5U,
    MCS6_WRADDR23  = 0x0F6U,
    MCS7_WRADDR0   = 0x0F7U,
    MCS7_WRADDR1   = 0x0F8U,
    MCS7_WRADDR2   = 0x0F9U,
    MCS7_WRADDR3   = 0x0FAU,
    MCS7_WRADDR4   = 0x0FBU,
    MCS7_WRADDR5   = 0x0FCU,
    MCS7_WRADDR6   = 0x0FDU,
    MCS7_WRADDR7   = 0x0FEU,
    MCS7_WRADDR8   = 0x0FFU,
    MCS7_WRADDR9   = 0x100U,
    MCS7_WRADDR10  = 0x101U,
    MCS7_WRADDR11  = 0x102U,
    MCS7_WRADDR12  = 0x103U,
    MCS7_WRADDR13  = 0x104U,
    MCS7_WRADDR14  = 0x105U,
    MCS7_WRADDR15  = 0x106U,
    MCS7_WRADDR16  = 0x107U,
    MCS7_WRADDR17  = 0x108U,
    MCS7_WRADDR18  = 0x109U,
    MCS7_WRADDR19  = 0x10AU,
    MCS7_WRADDR20  = 0x10BU,
    MCS7_WRADDR21  = 0x10CU,
    MCS7_WRADDR22  = 0x10DU,
    MCS7_WRADDR23  = 0x10EU,
    MCS8_WRADDR0   = 0x10FU,
    MCS8_WRADDR1   = 0x110U,
    MCS8_WRADDR2   = 0x111U,
    MCS8_WRADDR3   = 0x112U,
    MCS8_WRADDR4   = 0x113U,
    MCS8_WRADDR5   = 0x114U,
    MCS8_WRADDR6   = 0x115U,
    MCS8_WRADDR7   = 0x116U,
    MCS8_WRADDR8   = 0x117U,
    MCS8_WRADDR9   = 0x118U,
    MCS8_WRADDR10  = 0x119U,
    MCS8_WRADDR11  = 0x11AU,
    MCS8_WRADDR12  = 0x11BU,
    MCS8_WRADDR13  = 0x11CU,
    MCS8_WRADDR14  = 0x11DU,
    MCS8_WRADDR15  = 0x11EU,
    MCS8_WRADDR16  = 0x11FU,
    MCS8_WRADDR17  = 0x120U,
    MCS8_WRADDR18  = 0x121U,
    MCS8_WRADDR19  = 0x122U,
    MCS8_WRADDR20  = 0x123U,
    MCS8_WRADDR21  = 0x124U,
    MCS8_WRADDR22  = 0x125U,
    MCS8_WRADDR23  = 0x126U,
    MCS9_WRADDR0   = 0x127U,
    MCS9_WRADDR1   = 0x128U,
    MCS9_WRADDR2   = 0x129U,
    MCS9_WRADDR3   = 0x12AU,
    MCS9_WRADDR4   = 0x12BU,
    MCS9_WRADDR5   = 0x12CU,
    MCS9_WRADDR6   = 0x12DU,
    MCS9_WRADDR7   = 0x12EU,
    MCS9_WRADDR8   = 0x12FU,
    MCS9_WRADDR9   = 0x130U,
    MCS9_WRADDR10  = 0x131U,
    MCS9_WRADDR11  = 0x132U,
    MCS9_WRADDR12  = 0x133U,
    MCS9_WRADDR13  = 0x134U,
    MCS9_WRADDR14  = 0x135U,
    MCS9_WRADDR15  = 0x136U,
    MCS9_WRADDR16  = 0x137U,
    MCS9_WRADDR17  = 0x138U,
    MCS9_WRADDR18  = 0x139U,
    MCS9_WRADDR19  = 0x13AU,
    MCS9_WRADDR20  = 0x13BU,
    MCS9_WRADDR21  = 0x13CU,
    MCS9_WRADDR22  = 0x13DU,
    MCS9_WRADDR23  = 0x13EU,
    ATOM0_WRADDR0  = 0x157U,
    ATOM0_WRADDR1  = 0x158U,
    ATOM0_WRADDR2  = 0x159U,
    ATOM0_WRADDR3  = 0x15AU,
    ATOM0_WRADDR4  = 0x15BU,
    ATOM0_WRADDR5  = 0x15CU,
    ATOM0_WRADDR6  = 0x15DU,
    ATOM0_WRADDR7  = 0x15EU,
    ATOM1_WRADDR0  = 0x15FU,
    ATOM1_WRADDR1  = 0x160U,
    ATOM1_WRADDR2  = 0x161U,
    ATOM1_WRADDR3  = 0x162U,
    ATOM1_WRADDR4  = 0x163U,
    ATOM1_WRADDR5  = 0x164U,
    ATOM1_WRADDR6  = 0x165U,
    ATOM1_WRADDR7  = 0x166U,
    ATOM2_WRADDR0  = 0x167U,
    ATOM2_WRADDR1  = 0x168U,
    ATOM2_WRADDR2  = 0x169U,
    ATOM2_WRADDR3  = 0x16AU,
    ATOM2_WRADDR4  = 0x16BU,
    ATOM2_WRADDR5  = 0x16CU,
    ATOM2_WRADDR6  = 0x16DU,
    ATOM2_WRADDR7  = 0x16EU,
    ATOM3_WRADDR0  = 0x16FU,
    ATOM3_WRADDR1  = 0x170U,
    ATOM3_WRADDR2  = 0x171U,
    ATOM3_WRADDR3  = 0x172U,
    ATOM3_WRADDR4  = 0x173U,
    ATOM3_WRADDR5  = 0x174U,
    ATOM3_WRADDR6  = 0x175U,
    ATOM3_WRADDR7  = 0x176U,
    ATOM4_WRADDR0  = 0x177U,
    ATOM4_WRADDR1  = 0x178U,
    ATOM4_WRADDR2  = 0x179U,
    ATOM4_WRADDR3  = 0x17AU,
    ATOM4_WRADDR4  = 0x17BU,
    ATOM4_WRADDR5  = 0x17CU,
    ATOM4_WRADDR6  = 0x17DU,
    ATOM4_WRADDR7  = 0x17EU,
    ATOM5_WRADDR0  = 0x17FU,
    ATOM5_WRADDR1  = 0x180U,
    ATOM5_WRADDR2  = 0x181U,
    ATOM5_WRADDR3  = 0x182U,
    ATOM5_WRADDR4  = 0x183U,
    ATOM5_WRADDR5  = 0x184U,
    ATOM5_WRADDR6  = 0x185U,
    ATOM5_WRADDR7  = 0x186U,
    ATOM6_WRADDR0  = 0x187U,
    ATOM6_WRADDR1  = 0x188U,
    ATOM6_WRADDR2  = 0x189U,
    ATOM6_WRADDR3  = 0x18AU,
    ATOM6_WRADDR4  = 0x18BU,
    ATOM6_WRADDR5  = 0x18CU,
    ATOM6_WRADDR6  = 0x18DU,
    ATOM6_WRADDR7  = 0x18EU,
    ATOM7_WRADDR0  = 0x18FU,
    ATOM7_WRADDR1  = 0x190U,
    ATOM7_WRADDR2  = 0x191U,
    ATOM7_WRADDR3  = 0x192U,
    ATOM7_WRADDR4  = 0x193U,
    ATOM7_WRADDR5  = 0x194U,
    ATOM7_WRADDR6  = 0x195U,
    ATOM7_WRADDR7  = 0x196U,
    ATOM8_WRADDR0  = 0x197U,
    ATOM8_WRADDR1  = 0x198U,
    ATOM8_WRADDR2  = 0x199U,
    ATOM8_WRADDR3  = 0x19AU,
    ATOM8_WRADDR4  = 0x19BU,
    ATOM8_WRADDR5  = 0x19CU,
    ATOM8_WRADDR6  = 0x19DU,
    ATOM8_WRADDR7  = 0x19EU,
    ATOM9_WRADDR0  = 0x19FU,
    ATOM9_WRADDR1  = 0x1A0U,
    ATOM9_WRADDR2  = 0x1A1U,
    ATOM9_WRADDR3  = 0x1A2U,
    ATOM9_WRADDR4  = 0x1A3U,
    ATOM9_WRADDR5  = 0x1A4U,
    ATOM9_WRADDR6  = 0x1A5U,
    ATOM9_WRADDR7  = 0x1A6U,
    ATOM10_WRADDR0 = 0x1A7U,
    ATOM10_WRADDR1 = 0x1A8U,
    ATOM10_WRADDR2 = 0x1A9U,
    ATOM10_WRADDR3 = 0x1AAU,
    ATOM10_WRADDR4 = 0x1ABU,
    ATOM10_WRADDR5 = 0x1ACU,
    ATOM10_WRADDR6 = 0x1ADU,
    ATOM10_WRADDR7 = 0x1AEU,
    ATOM11_WRADDR0 = 0x1AFU,
    ATOM11_WRADDR1 = 0x1B0U,
    ATOM11_WRADDR2 = 0x1B1U,
    ATOM11_WRADDR3 = 0x1B2U,
    ATOM11_WRADDR4 = 0x1B3U,
    ATOM11_WRADDR5 = 0x1B4U,
    ATOM11_WRADDR6 = 0x1B5U,
    ATOM11_WRADDR7 = 0x1B6U,
    TIM0_WRADDR0   = 0x1B7U,
    TIM0_WRADDR1   = 0x1B8U,
    TIM0_WRADDR2   = 0x1B9U,
    TIM0_WRADDR3   = 0x1BAU,
    TIM0_WRADDR4   = 0x1BBU,
    TIM0_WRADDR5   = 0x1BCU,
    TIM0_WRADDR6   = 0x1BDU,
    TIM0_WRADDR7   = 0x1BEU,
    TIM1_WRADDR0   = 0x1BFU,
    TIM1_WRADDR1   = 0x1C0U,
    TIM1_WRADDR2   = 0x1C1U,
    TIM1_WRADDR3   = 0x1C2U,
    TIM1_WRADDR4   = 0x1C3U,
    TIM1_WRADDR5   = 0x1C4U,
    TIM1_WRADDR6   = 0x1C5U,
    TIM1_WRADDR7   = 0x1C6U,
    TIM2_WRADDR0   = 0x1C7U,
    TIM2_WRADDR1   = 0x1C8U,
    TIM2_WRADDR2   = 0x1C9U,
    TIM2_WRADDR3   = 0x1CAU,
    TIM2_WRADDR4   = 0x1CBU,
    TIM2_WRADDR5   = 0x1CCU,
    TIM2_WRADDR6   = 0x1CDU,
    TIM2_WRADDR7   = 0x1CEU,
    TIM3_WRADDR0   = 0x1CFU,
    TIM3_WRADDR1   = 0x1D0U,
    TIM3_WRADDR2   = 0x1D1U,
    TIM3_WRADDR3   = 0x1D2U,
    TIM3_WRADDR4   = 0x1D3U,
    TIM3_WRADDR5   = 0x1D4U,
    TIM3_WRADDR6   = 0x1D5U,
    TIM3_WRADDR7   = 0x1D6U,
    TIM4_WRADDR0   = 0x1D7U,
    TIM4_WRADDR1   = 0x1D8U,
    TIM4_WRADDR2   = 0x1D9U,
    TIM4_WRADDR3   = 0x1DAU,
    TIM4_WRADDR4   = 0x1DBU,
    TIM4_WRADDR5   = 0x1DCU,
    TIM4_WRADDR6   = 0x1DDU,
    TIM4_WRADDR7   = 0x1DEU,
    TIM5_WRADDR0   = 0x1DFU,
    TIM5_WRADDR1   = 0x1E0U,
    TIM5_WRADDR2   = 0x1E1U,
    TIM5_WRADDR3   = 0x1E2U,
    TIM5_WRADDR4   = 0x1E3U,
    TIM5_WRADDR5   = 0x1E4U,
    TIM5_WRADDR6   = 0x1E5U,
    TIM5_WRADDR7   = 0x1E6U,
    TIM6_WRADDR0   = 0x1E7U,
    TIM6_WRADDR1   = 0x1E8U,
    TIM6_WRADDR2   = 0x1E9U,
    TIM6_WRADDR3   = 0x1EAU,
    TIM6_WRADDR4   = 0x1EBU,
    TIM6_WRADDR5   = 0x1ECU,
    TIM6_WRADDR6   = 0x1EDU,
    TIM6_WRADDR7   = 0x1EEU,
    TIM7_WRADDR0   = 0x1EFU,
    TIM7_WRADDR1   = 0x1F0U,
    TIM7_WRADDR2   = 0x1F1U,
    TIM7_WRADDR3   = 0x1F2U,
    TIM7_WRADDR4   = 0x1F3U,
    TIM7_WRADDR5   = 0x1F4U,
    TIM7_WRADDR6   = 0x1F5U,
    TIM7_WRADDR7   = 0x1F6U,
#else
    TIM0_WRADDR0  = 0x001U,
    TIM0_WRADDR1  = 0x002U,
    TIM0_WRADDR2  = 0x003U,
    TIM0_WRADDR3  = 0x004U,
    TIM0_WRADDR4  = 0x005U,
    TIM0_WRADDR5  = 0x006U,
    TIM0_WRADDR6  = 0x007U,
    TIM0_WRADDR7  = 0x008U,
    TIM1_WRADDR0  = 0x009U,
    TIM1_WRADDR1  = 0x00AU,
    TIM1_WRADDR2  = 0x00BU,
    TIM1_WRADDR3  = 0x00CU,
    TIM1_WRADDR4  = 0x00DU,
    TIM1_WRADDR5  = 0x00EU,
    TIM1_WRADDR6  = 0x00FU,
    TIM1_WRADDR7  = 0x010U,
    TIM2_WRADDR0  = 0x011U,
    TIM2_WRADDR1  = 0x012U,
    TIM2_WRADDR2  = 0x013U,
    TIM2_WRADDR3  = 0x014U,
    TIM2_WRADDR4  = 0x015U,
    TIM2_WRADDR5  = 0x016U,
    TIM2_WRADDR6  = 0x017U,
    TIM2_WRADDR7  = 0x018U,
    TIM3_WRADDR0  = 0x019U,
    TIM3_WRADDR1  = 0x01AU,
    TIM3_WRADDR2  = 0x01BU,
    TIM3_WRADDR3  = 0x01CU,
    TIM3_WRADDR4  = 0x01DU,
    TIM3_WRADDR5  = 0x01EU,
    TIM3_WRADDR6  = 0x01FU,
    TIM3_WRADDR7  = 0x020U,
    MCS0_WRADDR0  = 0x077U,
    MCS0_WRADDR1  = 0x078U,
    MCS0_WRADDR2  = 0x079U,
    MCS0_WRADDR3  = 0x07AU,
    MCS0_WRADDR4  = 0x07BU,
    MCS0_WRADDR5  = 0x07CU,
    MCS0_WRADDR6  = 0x07DU,
    MCS0_WRADDR7  = 0x07EU,
    MCS0_WRADDR8  = 0x07FU,
    MCS0_WRADDR9  = 0x080U,
    MCS0_WRADDR10 = 0x081U,
    MCS0_WRADDR11 = 0x082U,
    MCS0_WRADDR12 = 0x083U,
    MCS0_WRADDR13 = 0x084U,
    MCS0_WRADDR14 = 0x085U,
    MCS0_WRADDR15 = 0x086U,
    MCS0_WRADDR16 = 0x087U,
    MCS0_WRADDR17 = 0x088U,
    MCS0_WRADDR18 = 0x089U,
    MCS0_WRADDR19 = 0x08AU,
    MCS0_WRADDR20 = 0x08BU,
    MCS0_WRADDR21 = 0x08CU,
    MCS0_WRADDR22 = 0x08DU,
    MCS0_WRADDR23 = 0x08EU,
    MCS1_WRADDR0  = 0x08FU,
    MCS1_WRADDR1  = 0x090U,
    MCS1_WRADDR2  = 0x091U,
    MCS1_WRADDR3  = 0x092U,
    MCS1_WRADDR4  = 0x093U,
    MCS1_WRADDR5  = 0x094U,
    MCS1_WRADDR6  = 0x095U,
    MCS1_WRADDR7  = 0x096U,
    MCS1_WRADDR8  = 0x097U,
    MCS1_WRADDR9  = 0x098U,
    MCS1_WRADDR10 = 0x099U,
    MCS1_WRADDR11 = 0x09AU,
    MCS1_WRADDR12 = 0x09BU,
    MCS1_WRADDR13 = 0x09CU,
    MCS1_WRADDR14 = 0x09DU,
    MCS1_WRADDR15 = 0x09EU,
    MCS1_WRADDR16 = 0x09FU,
    MCS1_WRADDR17 = 0x0A0U,
    MCS1_WRADDR18 = 0x0A1U,
    MCS1_WRADDR19 = 0x0A2U,
    MCS1_WRADDR20 = 0x0A3U,
    MCS1_WRADDR21 = 0x0A4U,
    MCS1_WRADDR22 = 0x0A5U,
    MCS1_WRADDR23 = 0x0A6U,
    MCS2_WRADDR0  = 0x0A7U,
    MCS2_WRADDR1  = 0x0A8U,
    MCS2_WRADDR2  = 0x0A9U,
    MCS2_WRADDR3  = 0x0AAU,
    MCS2_WRADDR4  = 0x0ABU,
    MCS2_WRADDR5  = 0x0ACU,
    MCS2_WRADDR6  = 0x0ADU,
    MCS2_WRADDR7  = 0x0AEU,
    MCS2_WRADDR8  = 0x0AFU,
    MCS2_WRADDR9  = 0x0B0U,
    MCS2_WRADDR10 = 0x0B1U,
    MCS2_WRADDR11 = 0x0B2U,
    MCS2_WRADDR12 = 0x0B3U,
    MCS2_WRADDR13 = 0x0B4U,
    MCS2_WRADDR14 = 0x0B5U,
    MCS2_WRADDR15 = 0x0B6U,
    MCS2_WRADDR16 = 0x0B7U,
    MCS2_WRADDR17 = 0x0B8U,
    MCS2_WRADDR18 = 0x0B9U,
    MCS2_WRADDR19 = 0x0BAU,
    MCS2_WRADDR20 = 0x0BBU,
    MCS2_WRADDR21 = 0x0BCU,
    MCS2_WRADDR22 = 0x0BDU,
    MCS2_WRADDR23 = 0x0BEU,
    MCS3_WRADDR0  = 0x0BFU,
    MCS3_WRADDR1  = 0x0C0U,
    MCS3_WRADDR2  = 0x0C1U,
    MCS3_WRADDR3  = 0x0C2U,
    MCS3_WRADDR4  = 0x0C3U,
    MCS3_WRADDR5  = 0x0C4U,
    MCS3_WRADDR6  = 0x0C5U,
    MCS3_WRADDR7  = 0x0C6U,
    MCS3_WRADDR8  = 0x0C7U,
    MCS3_WRADDR9  = 0x0C8U,
    MCS3_WRADDR10 = 0x0C9U,
    MCS3_WRADDR11 = 0x0CAU,
    MCS3_WRADDR12 = 0x0CBU,
    MCS3_WRADDR13 = 0x0CCU,
    MCS3_WRADDR14 = 0x0CDU,
    MCS3_WRADDR15 = 0x0CEU,
    MCS3_WRADDR16 = 0x0CFU,
    MCS3_WRADDR17 = 0x0D0U,
    MCS3_WRADDR18 = 0x0D1U,
    MCS3_WRADDR19 = 0x0D2U,
    MCS3_WRADDR20 = 0x0D3U,
    MCS3_WRADDR21 = 0x0D4U,
    MCS3_WRADDR22 = 0x0D5U,
    MCS3_WRADDR23 = 0x0D6U,
    ATOM0_WRADDR0 = 0x11FU,
    ATOM0_WRADDR1 = 0x120U,
    ATOM0_WRADDR2 = 0x121U,
    ATOM0_WRADDR3 = 0x122U,
    ATOM0_WRADDR4 = 0x123U,
    ATOM0_WRADDR5 = 0x124U,
    ATOM0_WRADDR6 = 0x125U,
    ATOM0_WRADDR7 = 0x126U,
    ATOM1_WRADDR0 = 0x127U,
    ATOM1_WRADDR1 = 0x128U,
    ATOM1_WRADDR2 = 0x129U,
    ATOM1_WRADDR3 = 0x12AU,
    ATOM1_WRADDR4 = 0x12BU,
    ATOM1_WRADDR5 = 0x12CU,
    ATOM1_WRADDR6 = 0x12DU,
    ATOM1_WRADDR7 = 0x12EU,
    ATOM2_WRADDR0 = 0x12FU,
    ATOM2_WRADDR1 = 0x130U,
    ATOM2_WRADDR2 = 0x131U,
    ATOM2_WRADDR3 = 0x132U,
    ATOM2_WRADDR4 = 0x133U,
    ATOM2_WRADDR5 = 0x134U,
    ATOM2_WRADDR6 = 0x135U,
    ATOM2_WRADDR7 = 0x136U,
    ATOM3_WRADDR0 = 0x137U,
    ATOM3_WRADDR1 = 0x138U,
    ATOM3_WRADDR2 = 0x139U,
    ATOM3_WRADDR3 = 0x13AU,
    ATOM3_WRADDR4 = 0x13BU,
    ATOM3_WRADDR5 = 0x13CU,
    ATOM3_WRADDR6 = 0x13DU,
    ATOM3_WRADDR7 = 0x13EU,
#endif                                 // (BSP_FEATURE_GTM_IP_GEN_4)
} gtm_aru_write_addr_t;

/** GTM ARU master id. */
typedef enum e_gtm_aru_master_id       /* PRQA S 1536 # Advisory R-2.4 */
{
    RESERVED   = 0U,                   /* PRQA S 1710 EOF # Advisory D-4.5 */
    ARU_0      = 1U,
    ARU_1      = 1U,
    BRC_CH0    = 2U,
    BRC_CH1    = 4U,
    BRC_CH2    = 6U,
    BRC_CH3    = 8U,
    BRC_CH4    = 10U,
    BRC_CH5    = 12U,
    BRC_CH6    = 14U,
    BRC_CH7    = 16U,
    BRC_CH8    = 18U,
    BRC_CH9    = 20U,
    BRC_CH10   = 22U,
    BRC_CH11   = 24U,
    PSM0_CH0   = 3U,
    PSM0_CH1   = 5U,
    PSM0_CH2   = 7U,
    PSM0_CH3   = 9U,
    PSM0_CH4   = 11U,
    PSM0_CH5   = 13U,
    PSM0_CH6   = 15U,
    PSM0_CH7   = 17U,
    PSM1_CH0   = 3U,
    PSM1_CH1   = 5U,
    PSM1_CH2   = 7U,
    PSM1_CH3   = 9U,
    PSM1_CH4   = 11U,
    PSM1_CH5   = 13U,
    PSM1_CH6   = 15U,
    PSM1_CH7   = 17U,
    PSM2_CH0   = 106U,
    PSM2_CH1   = 108U,
    PSM2_CH2   = 110U,
    PSM2_CH3   = 112U,
    PSM2_CH4   = 116U,
    PSM2_CH5   = 118U,
    PSM2_CH6   = 120U,
    PSM2_CH7   = 122U,
    MCS0_CH0   = 19U,
    MCS0_CH1   = 21U,
    MCS0_CH2   = 23U,
    MCS0_CH3   = 25U,
    MCS0_CH4   = 27U,
    MCS0_CH5   = 29U,
    MCS0_CH6   = 31U,
    MCS0_CH7   = 33U,
    MCS1_CH0   = 19U,
    MCS1_CH1   = 21U,
    MCS1_CH2   = 23U,
    MCS1_CH3   = 25U,
    MCS1_CH4   = 27U,
    MCS1_CH5   = 29U,
    MCS1_CH6   = 31U,
    MCS1_CH7   = 33U,
    MCS2_CH0   = 35U,
    MCS2_CH1   = 37U,
    MCS2_CH2   = 39U,
    MCS2_CH3   = 41U,
    MCS2_CH4   = 43U,
    MCS2_CH5   = 45U,
    MCS2_CH6   = 47U,
    MCS2_CH7   = 49U,
    MCS3_CH0   = 51U,
    MCS3_CH1   = 53U,
    MCS3_CH2   = 55U,
    MCS3_CH3   = 57U,
    MCS3_CH4   = 59U,
    MCS3_CH5   = 61U,
    MCS3_CH6   = 63U,
    MCS3_CH7   = 65U,
    MCS4_CH0   = 51U,
    MCS4_CH1   = 53U,
    MCS4_CH2   = 55U,
    MCS4_CH3   = 57U,
    MCS4_CH4   = 59U,
    MCS4_CH5   = 61U,
    MCS4_CH6   = 63U,
    MCS4_CH7   = 65U,
    MCS5_CH0   = 67U,
    MCS5_CH1   = 69U,
    MCS5_CH2   = 71U,
    MCS5_CH3   = 73U,
    MCS5_CH4   = 75U,
    MCS5_CH5   = 77U,
    MCS5_CH6   = 79U,
    MCS5_CH7   = 81U,
    MCS6_CH0   = 67U,
    MCS6_CH1   = 69U,
    MCS6_CH2   = 71U,
    MCS6_CH3   = 73U,
    MCS6_CH4   = 75U,
    MCS6_CH5   = 77U,
    MCS6_CH6   = 79U,
    MCS6_CH7   = 81U,
    MCS7_CH0   = 98U,
    MCS7_CH1   = 100U,
    MCS7_CH2   = 102U,
    MCS7_CH3   = 104U,
    MCS7_CH4   = 106U,
    MCS7_CH5   = 108U,
    MCS7_CH6   = 110U,
    MCS7_CH7   = 113U,
    MCS8_CH0   = 90U,
    MCS8_CH1   = 92U,
    MCS8_CH2   = 94U,
    MCS8_CH3   = 96U,
    MCS8_CH4   = 98U,
    MCS8_CH5   = 100U,
    MCS8_CH6   = 102U,
    MCS8_CH7   = 104U,
    MCS9_CH0   = 112U,
    MCS9_CH1   = 114U,
    MCS9_CH2   = 116U,
    MCS9_CH3   = 118U,
    MCS9_CH4   = 120U,
    MCS9_CH5   = 122U,
    MCS9_CH6   = 124U,
    MCS9_CH7   = 126U,
    ATOM0_CH0  = 26U,
    ATOM0_CH1  = 28U,
    ATOM0_CH2  = 30U,
    ATOM0_CH3  = 32U,
    ATOM0_CH4  = 34U,
    ATOM0_CH5  = 36U,
    ATOM0_CH6  = 38U,
    ATOM0_CH7  = 40U,
    ATOM1_CH0  = 35U,
    ATOM1_CH1  = 37U,
    ATOM1_CH2  = 39U,
    ATOM1_CH3  = 41U,
    ATOM1_CH4  = 43U,
    ATOM1_CH5  = 45U,
    ATOM1_CH6  = 47U,
    ATOM1_CH7  = 49U,
    ATOM2_CH0  = 42U,
    ATOM2_CH1  = 44U,
    ATOM2_CH2  = 46U,
    ATOM2_CH3  = 48U,
    ATOM2_CH4  = 50U,
    ATOM2_CH5  = 52U,
    ATOM2_CH6  = 54U,
    ATOM2_CH7  = 56U,
    ATOM3_CH0  = 66U,
    ATOM3_CH1  = 68U,
    ATOM3_CH2  = 70U,
    ATOM3_CH3  = 72U,
    ATOM3_CH4  = 74U,
    ATOM3_CH5  = 76U,
    ATOM3_CH6  = 78U,
    ATOM3_CH7  = 80U,
    ATOM4_CH0  = 58U,
    ATOM4_CH1  = 60U,
    ATOM4_CH2  = 62U,
    ATOM4_CH3  = 64U,
    ATOM4_CH4  = 66U,
    ATOM4_CH5  = 68U,
    ATOM4_CH6  = 70U,
    ATOM4_CH7  = 72U,
    ATOM5_CH0  = 82U,
    ATOM5_CH1  = 84U,
    ATOM5_CH2  = 86U,
    ATOM5_CH3  = 88U,
    ATOM5_CH4  = 90U,
    ATOM5_CH5  = 92U,
    ATOM5_CH6  = 94U,
    ATOM5_CH7  = 96U,
    ATOM6_CH0  = 74U,
    ATOM6_CH1  = 76U,
    ATOM6_CH2  = 78U,
    ATOM6_CH3  = 80U,
    ATOM6_CH4  = 82U,
    ATOM6_CH5  = 84U,
    ATOM6_CH6  = 86U,
    ATOM6_CH7  = 88U,
    ATOM7_CH0  = 83U,
    ATOM7_CH1  = 85U,
    ATOM7_CH2  = 87U,
    ATOM7_CH3  = 89U,
    ATOM7_CH4  = 91U,
    ATOM7_CH5  = 93U,
    ATOM7_CH6  = 95U,
    ATOM7_CH7  = 97U,
    ATOM8_CH0  = 83U,
    ATOM8_CH1  = 85U,
    ATOM8_CH2  = 87U,
    ATOM8_CH3  = 89U,
    ATOM8_CH4  = 91U,
    ATOM8_CH5  = 93U,
    ATOM8_CH6  = 95U,
    ATOM8_CH7  = 97U,
    ATOM9_CH0  = 99U,
    ATOM9_CH1  = 101U,
    ATOM9_CH2  = 103U,
    ATOM9_CH3  = 105U,
    ATOM9_CH4  = 107U,
    ATOM9_CH5  = 109U,
    ATOM9_CH6  = 111U,
    ATOM9_CH7  = 115U,
    DPLL_ACT0  = 2U,
    DPLL_ACT1  = 4U,
    DPLL_ACT2  = 6U,
    DPLL_ACT3  = 8U,
    DPLL_ACT4  = 10U,
    DPLL_ACT5  = 12U,
    DPLL_ACT6  = 14U,
    DPLL_ACT7  = 16U,
    DPLL_ACT8  = 18U,
    DPLL_ACT9  = 20U,
    DPLL_ACT10 = 22U,
    DPLL_ACT11 = 24U,
    DPLL_ACT12 = 26U,
    DPLL_ACT13 = 28U,
    DPLL_ACT14 = 30U,
    DPLL_ACT15 = 32U,
    DPLL_ACT16 = 34U,
    DPLL_ACT17 = 36U,
    DPLL_ACT18 = 38U,
    DPLL_ACT19 = 40U,
    DPLL_ACT20 = 42U,
    DPLL_ACT21 = 44U,
    DPLL_ACT22 = 46U,
    DPLL_ACT23 = 48U,
    DPLL_ACT24 = 50U,
    DPLL_ACT25 = 52U,
    DPLL_ACT26 = 54U,
    DPLL_ACT27 = 56U,
    DPLL_ACT28 = 58U,
    DPLL_ACT29 = 60U,
    DPLL_ACT30 = 62U,
    DPLL_ACT31 = 64U,
} gtm_aru_master_id_t;

/** GTM ARU interrupt sources. */
typedef enum e_gtm_aru_intr_src          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ARU_NEW_DATA0_IRQ = 0U,          ///< Data was transferred for addr ARU_DBG_ACCESS0.
    GTM_ARU_NEW_DATA1_IRQ = 1U,          ///< Data was transferred for addr ARU_DBG_ACCESS1.
    GTM_ARU_ACC_ACK_IRQ   = 2U,          ///< AEI to ARU access finished, on read access data are valid.
} gtm_aru_intr_src_t;

/** GTM ARU dynamic routing for ARU channels enable/disable. */
typedef enum e_gtm_aru_dyn_en            /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ARU_DYN_EN_STATUS_DISABLED = 0U, ///< Disabled dynamic routing.
    GTM_ARU_DYN_EN_TRIGGER_DISABLE = 1U, ///< Disable dynamic routing
    GTM_ARU_DYN_EN_TRIGGER_ENABLE  = 2U, ///< Enable dynamic routing.
    GTM_ARU_DYN_EN_STATUS_ENABLED  = 3U, ///< Disabled dynamic routing.
} gtm_aru_dyn_en_t;

/** GTM BRC input channel index. */
typedef enum e_gtm_brc_channel           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_BRC_INPUT_CH0  = 0U,             ///< Index of BRC input channel 0.
    GTM_BRC_INPUT_CH1  = 1U,             ///< Index of BRC input channel 1.
    GTM_BRC_INPUT_CH2  = 2U,             ///< Index of BRC input channel 2.
    GTM_BRC_INPUT_CH3  = 3U,             ///< Index of BRC input channel 3.
    GTM_BRC_INPUT_CH4  = 4U,             ///< Index of BRC input channel 4.
    GTM_BRC_INPUT_CH5  = 5U,             ///< Index of BRC input channel 5.
    GTM_BRC_INPUT_CH6  = 6U,             ///< Index of BRC input channel 6.
    GTM_BRC_INPUT_CH7  = 7U,             ///< Index of BRC input channel 7.
    GTM_BRC_INPUT_CH8  = 8U,             ///< Index of BRC input channel 8.
    GTM_BRC_INPUT_CH9  = 9U,             ///< Index of BRC input channel 9.
    GTM_BRC_INPUT_CH10 = 10U,            ///< Index of BRC input channel 10.
    GTM_BRC_INPUT_CH11 = 11U,            ///< Index of BRC input channel 11.
} gtm_brc_channel_t;

/** GTM BRC enable destination addresses. */
typedef enum e_gtm_brc_en_dest           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_BRC_EN_DEST_0  = 0U,             ///< Index of BRC output channel 0.
    GTM_BRC_EN_DEST_1  = 1U,             ///< Index of BRC output channel 1.
    GTM_BRC_EN_DEST_2  = 2U,             ///< Index of BRC output channel 2.
    GTM_BRC_EN_DEST_3  = 3U,             ///< Index of BRC output channel 3.
    GTM_BRC_EN_DEST_4  = 4U,             ///< Index of BRC output channel 4.
    GTM_BRC_EN_DEST_5  = 5U,             ///< Index of BRC output channel 5.
    GTM_BRC_EN_DEST_6  = 6U,             ///< Index of BRC output channel 6.
    GTM_BRC_EN_DEST_7  = 7U,             ///< Index of BRC output channel 7.
    GTM_BRC_EN_DEST_8  = 8U,             ///< Index of BRC output channel 8.
    GTM_BRC_EN_DEST_9  = 9U,             ///< Index of BRC output channel 9.
    GTM_BRC_EN_DEST_10 = 10U,            ///< Index of BRC output channel 10.
    GTM_BRC_EN_DEST_11 = 11U,            ///< Index of BRC output channel 11.
    GTM_BRC_EN_DEST_12 = 12U,            ///< Index of BRC output channel 12.
    GTM_BRC_EN_DEST_13 = 13U,            ///< Index of BRC output channel 13.
    GTM_BRC_EN_DEST_14 = 14U,            ///< Index of BRC output channel 14.
    GTM_BRC_EN_DEST_15 = 15U,            ///< Index of BRC output channel 15.
    GTM_BRC_EN_DEST_16 = 16U,            ///< Index of BRC output channel 16.
    GTM_BRC_EN_DEST_17 = 17U,            ///< Index of BRC output channel 17.
    GTM_BRC_EN_DEST_18 = 18U,            ///< Index of BRC output channel 18.
    GTM_BRC_EN_DEST_19 = 19U,            ///< Index of BRC output channel 19.
    GTM_BRC_EN_DEST_20 = 20U,            ///< Index of BRC output channel 20.
    GTM_BRC_EN_DEST_21 = 21U,            ///< Index of BRC output channel 21.
} gtm_brc_en_dest_t;                     /* PRQA S 1535 # Advisory R-2.3 */

/** GTM BRC operation mode selection. */
typedef enum e_gtm_brc_brc_mode          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_BRC_BRC_MODE_DCM = 0U,           ///< Data Consistency Mode (DCM) selected.
    GTM_BRC_BRC_MODE_MTM = 1U,           ///< Maximum Throughput Mode (MTM) selected.
} gtm_brc_brc_mode_t;

/** GTM BRC trash bin functionality. */
typedef enum e_gtm_brc_en_trashbin       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_BRC_TRASHBIN_DISABLED = 0U,      ///< Trash bin functionality disabled.
    GTM_BRC_TRASHBIN_ENABLED  = 1U,      ///< Trash bin functionality enabled.
} gtm_brc_en_trashbin_t;

/** GTM BRC interrupt sources. */
typedef enum e_gtm_brc_intr_src          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_BRC_DEST_ERR_IRQ = 0U,           ///< Configuration error interrupt for BRC submodule.
    GTM_BRC_DID_IRQ_0    = 1U,           ///< Data inconsistency occurred in MTM mode for channel 0.
    GTM_BRC_DID_IRQ_1    = 2U,           ///< Data inconsistency occurred in MTM mode for channel 1.
    GTM_BRC_DID_IRQ_2    = 3U,           ///< Data inconsistency occurred in MTM mode for channel 2.
    GTM_BRC_DID_IRQ_3    = 4U,           ///< Data inconsistency occurred in MTM mode for channel 3.
    GTM_BRC_DID_IRQ_4    = 5U,           ///< Data inconsistency occurred in MTM mode for channel 4.
    GTM_BRC_DID_IRQ_5    = 6U,           ///< Data inconsistency occurred in MTM mode for channel 5.
    GTM_BRC_DID_IRQ_6    = 7U,           ///< Data inconsistency occurred in MTM mode for channel 6.
    GTM_BRC_DID_IRQ_7    = 8U,           ///< Data inconsistency occurred in MTM mode for channel 7.
    GTM_BRC_DID_IRQ_8    = 9U,           ///< Data inconsistency occurred in MTM mode for channel 8.
    GTM_BRC_DID_IRQ_9    = 10U,          ///< Data inconsistency occurred in MTM mode for channel 9.
    GTM_BRC_DID_IRQ_10   = 11U,          ///< Data inconsistency occurred in MTM mode for channel 10.
    GTM_BRC_DID_IRQ_11   = 12U,          ///< Data inconsistency occurred in MTM mode for channel 11.
} gtm_brc_intr_src_t;

/** GTM MCFG memory layout configuration for MCS. */
typedef enum e_gtm_mcfg_mem              /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MCFG_MEM_DEFAULT = 0U,           ///< DEFAULT configuration.
    GTM_MCFG_MEM_SWAP    = 1U,           ///< SWAP configuration.
    GTM_MCFG_MEM_BORROW  = 2U,           ///< BORROW configuration.
} gtm_mcfg_mem_t;

/** GTM CMP comparator channels in ABWC/TBWC. */
typedef enum e_gtm_cmp_channel           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_CMP_ABWC_CH0  = 0U,              ///< ATOM Bitwise Compare Unit comparator channel 0.
    GTM_CMP_ABWC_CH1  = 1U,              ///< ATOM Bitwise Compare Unit comparator channel 1.
    GTM_CMP_ABWC_CH2  = 2U,              ///< ATOM Bitwise Compare Unit comparator channel 2.
    GTM_CMP_ABWC_CH3  = 3U,              ///< ATOM Bitwise Compare Unit comparator channel 3.
    GTM_CMP_ABWC_CH4  = 4U,              ///< ATOM Bitwise Compare Unit comparator channel 4.
    GTM_CMP_ABWC_CH5  = 5U,              ///< ATOM Bitwise Compare Unit comparator channel 5.
    GTM_CMP_ABWC_CH6  = 6U,              ///< ATOM Bitwise Compare Unit comparator channel 6.
    GTM_CMP_ABWC_CH7  = 7U,              ///< ATOM Bitwise Compare Unit comparator channel 7.
    GTM_CMP_ABWC_CH8  = 8U,              ///< ATOM Bitwise Compare Unit comparator channel 8.
    GTM_CMP_ABWC_CH9  = 9U,              ///< ATOM Bitwise Compare Unit comparator channel 9.
    GTM_CMP_ABWC_CH10 = 10U,             ///< ATOM Bitwise Compare Unit comparator channel 10.
    GTM_CMP_ABWC_CH11 = 11U,             ///< ATOM Bitwise Compare Unit comparator channel 11.
    GTM_CMP_TBWC_CH0  = 12U,             ///< TOM Bitwise Compare Unit comparator channel 0.
    GTM_CMP_TBWC_CH1  = 13U,             ///< TOM Bitwise Compare Unit comparator channel 1.
    GTM_CMP_TBWC_CH2  = 14U,             ///< TOM Bitwise Compare Unit comparator channel 2.
    GTM_CMP_TBWC_CH3  = 15U,             ///< TOM Bitwise Compare Unit comparator channel 3.
    GTM_CMP_TBWC_CH4  = 16U,             ///< TOM Bitwise Compare Unit comparator channel 4.
    GTM_CMP_TBWC_CH5  = 17U,             ///< TOM Bitwise Compare Unit comparator channel 5.
    GTM_CMP_TBWC_CH6  = 18U,             ///< TOM Bitwise Compare Unit comparator channel 6.
    GTM_CMP_TBWC_CH7  = 19U,             ///< TOM Bitwise Compare Unit comparator channel 7.
    GTM_CMP_TBWC_CH8  = 20U,             ///< TOM Bitwise Compare Unit comparator channel 8.
    GTM_CMP_TBWC_CH9  = 21U,             ///< TOM Bitwise Compare Unit comparator channel 9.
    GTM_CMP_TBWC_CH10 = 22U,             ///< TOM Bitwise Compare Unit comparator channel 10.
    GTM_CMP_TBWC_CH11 = 23U,             ///< TOM Bitwise Compare Unit comparator channel 11.
} gtm_cmp_channel_t;

/** GTM CMP interrupt sources. */
typedef enum e_gtm_cmp_intr_src          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_CMP_ABWC_IRQ_0  = 0U,            ///< ATOM submodules output bitwise comparator channel 0 error indication.
    GTM_CMP_ABWC_IRQ_1  = 1U,            ///< ATOM submodules output bitwise comparator channel 1 error indication.
    GTM_CMP_ABWC_IRQ_2  = 2U,            ///< ATOM submodules output bitwise comparator channel 2 error indication.
    GTM_CMP_ABWC_IRQ_3  = 3U,            ///< ATOM submodules output bitwise comparator channel 3 error indication.
    GTM_CMP_ABWC_IRQ_4  = 4U,            ///< ATOM submodules output bitwise comparator channel 4 error indication.
    GTM_CMP_ABWC_IRQ_5  = 5U,            ///< ATOM submodules output bitwise comparator channel 5 error indication.
    GTM_CMP_ABWC_IRQ_6  = 6U,            ///< ATOM submodules output bitwise comparator channel 6 error indication.
    GTM_CMP_ABWC_IRQ_7  = 7U,            ///< ATOM submodules output bitwise comparator channel 7 error indication.
    GTM_CMP_ABWC_IRQ_8  = 8U,            ///< ATOM submodules output bitwise comparator channel 8 error indication.
    GTM_CMP_ABWC_IRQ_9  = 9U,            ///< ATOM submodules output bitwise comparator channel 9 error indication.
    GTM_CMP_ABWC_IRQ_10 = 10U,           ///< ATOM submodules output bitwise comparator channel 10 error indication.
    GTM_CMP_ABWC_IRQ_11 = 11U,           ///< ATOM submodules output bitwise comparator channel 11 error indication.
    GTM_CMP_TBWC_IRQ_0  = 12U,           ///< TOM submodules output bitwise comparator channel 0 error indication.
    GTM_CMP_TBWC_IRQ_1  = 13U,           ///< TOM submodules output bitwise comparator channel 1 error indication.
    GTM_CMP_TBWC_IRQ_2  = 14U,           ///< TOM submodules output bitwise comparator channel 2 error indication.
    GTM_CMP_TBWC_IRQ_3  = 15U,           ///< TOM submodules output bitwise comparator channel 3 error indication.
    GTM_CMP_TBWC_IRQ_4  = 16U,           ///< TOM submodules output bitwise comparator channel 4 error indication.
    GTM_CMP_TBWC_IRQ_5  = 17U,           ///< TOM submodules output bitwise comparator channel 5 error indication.
    GTM_CMP_TBWC_IRQ_6  = 18U,           ///< TOM submodules output bitwise comparator channel 6 error indication.
    GTM_CMP_TBWC_IRQ_7  = 19U,           ///< TOM submodules output bitwise comparator channel 7 error indication.
    GTM_CMP_TBWC_IRQ_8  = 20U,           ///< TOM submodules output bitwise comparator channel 8 error indication.
    GTM_CMP_TBWC_IRQ_9  = 21U,           ///< TOM submodules output bitwise comparator channel 9 error indication.
    GTM_CMP_TBWC_IRQ_10 = 22U,           ///< TOM submodules output bitwise comparator channel 10 error indication.
    GTM_CMP_TBWC_IRQ_11 = 23U,           ///< TOM submodules output bitwise comparator channel 11 error indication.
} gtm_cmp_intr_src_t;

/** GTM MON clock activity status. */
typedef enum e_gtm_mon_act_status        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MON_STA_NO_ACTIVE = 0U,          ///< No activity detected for CMU.
    GTM_MON_STA_ACTIVE    = 1U,          ///< Activity detected for CMU.
} gtm_mon_act_status_t;

/** GTM MON error status. */
typedef enum e_gtm_mon_err_status        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MON_STA_NO_ERR = 0U,             ///< No error detected.
    GTM_MON_STA_ERR    = 1U,             ///< Error detected.
} gtm_mon_err_status_t;

/** GTM ICM interrupt status. */
typedef enum e_gtm_icm_irq_status        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ICM_STA_NO_IRQ = 0U,             ///< No (error) interrupt occurred.
    GTM_ICM_STA_IRQ    = 1U,             ///< (Error) Interrupt was raised by the corresponding submodule.
} gtm_icm_irq_status_t;

/** Optional GTM interrupt setting .*/
typedef enum e_gtm_common_en_type        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_CLK_STATUS_DISABLE  = 0,         ///< Read clock status is disable
    GTM_CLK_TRIGGER_DISABLE = 1,         ///< Write trigger clock to disable
    GTM_CLK_TRIGGER_ENABLE  = 2,         ///< Write trigger clock to enable
    GTM_CLK_STATUS_ENABLE   = 3,         ///< Read clock status is enable
} gtm_common_en_type_t;                  /* PRQA S 1535 # Advisory R-2.3 */

/** GTM select ADC store data in channel */
typedef enum e_gtm_adc_ch_sel            /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ADC_SEL_CH_0_15  = 0,            ///< AD data is stored in ADC_CH[y]_DATA (y = 0 to15)
    GTM_ADC_SEL_CH_16_31 = 1,            ///< AD data is stored in ADC_CH[y]_DATA (y = 16 to 31)
} gtm_adc_ch_sel_t;

/** GTM select ADC store data in channel */
typedef enum e_gtm_adc_ch_sel_rdc3a      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ADC_NOT_SEL_RDC3A = 0,           ///< RDC3AS is not selected.
    GTM_ADC_SEL_RDC3A     = 1,           ///< RDC3AS is selected.
} gtm_adc_ch_sel_rdc3a_t;

#if (BSP_FEATURE_GTM_ADCI_EMU3S_DFE_SUPPORT)

/** GTM select ADC store data in channel */
typedef enum e_gtm_adc_ch_sel_emu3s    /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ADC_SEL_DFE   = 0,             ///< DEF is selected.
    GTM_ADC_SEL_EMU3S = 1,             ///< EMU3S is selected.
} gtm_adc_ch_sel_emu3s_t;
#endif

/** GTM select module to store data to ADC */
typedef enum e_gtm_adc_store_list        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ADCK_0 = 0,                      ///< ADC 0
    GTM_ADCK_1 = 1,                      ///< ADC 1
    GTM_ADCK_2 = 2,                      ///< ADC 2
    GTM_ADCK_3 = 3,                      ///< ADC 3
    GTM_CADC   = 4,                      ///< CADC
    GTM_DSMIF  = 5,                      ///< DSMIF
} gtm_adc_store_list_t;                  /* PRQA S 1535 # Advisory R-2.3 */

/** GTM select ADC store data in channel */
typedef enum e_gtm_adc_module_store_sel  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_ADC_STORE_RESULT_DATA = 0,       ///< Stores the analog to digital conversion results of ADCK, DSADC and CADC.
    GTM_ADC_STORE_MODULE_DATA = 1,       ///< Stores the data of other module
} gtm_adc_module_store_sel_t;

/** GTM select module to store data to ADC */
typedef enum e_gtm_adc_module_store_list /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DFE0_CH00_SEL = 0,               ///< SELECT DFE0 channel 0
    GTM_DFE0_CH01_SEL = 1,               ///< SELECT DFE0 channel 1
    GTM_DFE0_CH02_SEL = 2,               ///< SELECT DFE0 channel 2
    GTM_DFE0_CH03_SEL = 3,               ///< SELECT DFE0 channel 3
    GTM_DFE0_CH04_SEL = 4,               ///< SELECT DFE0 channel 4
    GTM_DFE0_CH05_SEL = 5,               ///< SELECT DFE0 channel 5
    GTM_DFE0_CH06_SEL = 6,               ///< SELECT DFE0 channel 6
    GTM_DFE0_CH07_SEL = 7,               ///< SELECT DFE0 channel 7
    GTM_DFE0_CH08_SEL = 8,               ///< SELECT DFE0 channel 8
    GTM_DFE0_CH09_SEL = 9,               ///< SELECT DFE0 channel 9
    GTM_DFE0_CH10_SEL = 10,              ///< SELECT DFE0 channel 10
    GTM_DFE0_CH11_SEL = 11,              ///< SELECT DFE0 channel 11
    GTM_DFE0_CH12_SEL = 12,              ///< SELECT DFE0 channel 12
    GTM_DFE0_CH13_SEL = 13,              ///< SELECT DFE0 channel 13
    GTM_DFE0_CH14_SEL = 14,              ///< SELECT DFE0 channel 14
    GTM_DFE0_CH15_SEL = 15,              ///< SELECT DFE0 channel 15
    GTM_DFE1_CH00_SEL = 16,              ///< SELECT DFE1 channel 0
    GTM_DFE1_CH01_SEL = 17,              ///< SELECT DFE1 channel 1
    GTM_DFE1_CH02_SEL = 18,              ///< SELECT DFE1 channel 2
    GTM_DFE1_CH03_SEL = 19,              ///< SELECT DFE1 channel 3
    GTM_ENCA0TCNT     = 20,              ///< SELECT ENCA0TCNT
    GTM_ENCA1TCNT     = 21,              ///< SELECT ENCA1TCNT
    GTM_RDC3A_0_PHI   = 22,              ///< SELECT GTM RDC3A 0 PHI
    GTM_RDC3A_0_OMEGA = 23,              ///< SELECT GTM RDC3A 0 OMEGA
    GTM_RDC3A_1_PHI   = 24,              ///< SELECT GTM RDC3A 1 PHI
    GTM_RDC3A_1_OMEGA = 25,              ///< SELECT GTM RDC3A 1 OMEGA
} gtm_adc_module_store_list_t;           /* PRQA S 1535 # Advisory R-2.3 */

#if (BSP_FEATURE_GTM_IP_GEN_4)

/** GTM DMA edge type */
typedef enum e_gtm_dma_output_type     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DMA_RISING_EDGE_SELECT  = 0,   ///< DMA rising edge mode select
    GTM_DMA_FALLING_EDGE_SELECT = 1,   ///< DMA falling edge mode select
    GTM_DMA_BOTH_EDGE_SELECT    = 2,   ///< DMA both edge mode select
} gtm_dma_output_type_t;

/** GTM DMA tio and tom mapping select */
typedef enum e_gtm_dma_tio_sel         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DMA_TOM_MAPPING = 0,           ///< DMA TOM Mapping
    GTM_DMA_TIO_MAPPING = 1,           ///< DMA TIO Mapping
} gtm_dma_tio_sel_t;

/** GTM INTR select for DPLL */
typedef enum e_gtm_dpll_intr_sel       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DPLL_IRQ0    = (1UL << 0),     ///< DPLL direction change interrupt
    GTM_DPLL_IRQ1    = (1UL << 1),     ///< DPLL enable or disable interrupt
    GTM_DPLL_IRQ2    = (1UL << 2),     ///< DPLL TRIG. min. hold time (THMI) viol. detected
    GTM_DPLL_IRQ3    = (1UL << 3),     ///< DPLL TRIG. max. hold time (THMA) viol. detected
    GTM_DPLL_IRQ4    = (1UL << 4),     ///< DPLL STATE inactive slope detected
    GTM_DPLL_IRQ5    = (1UL << 5),     ///< DPLL TRIGGER inactive slope detected
    GTM_DPLL_IRQ6    = (1UL << 6),     ///< DPLL Missing STATE interrupt
    GTM_DPLL_IRQ7    = (1UL << 7),     ///< DPLL Missing TRIGGER interrupt
    GTM_DPLL_IRQ8    = (1UL << 8),     ///< DPLL STATE active slope detected
    GTM_DPLL_IRQ9    = (1UL << 9),     ///< DPLL TRIG. active slope detected while NTI_CNT is 0
    GTM_DPLL_IRQ10   = (1UL << 10),    ///< DPLL Plausibility window (PVT) viol. int. of TRIG.
    GTM_DPLL_IRQ11   = (1UL << 11),    ///< DPLL Write access to RAM region 2 interrupt
    GTM_DPLL_IRQ12   = (1UL << 12),    ///< DPLL Write access to RAM region 1b or 1c int
    GTM_DPLL_IRQ13   = (1UL << 13),    ///< DPLL Get of lock interrupt for SUB_INC1
    GTM_DPLL_IRQ14   = (1UL << 14),    ///< DPLL Lost of lock interrupt for SUB_INC1
    GTM_DPLL_IRQ15   = (1UL << 15),    ///< DPLL Error interrupt
    GTM_DPLL_IRQ16   = (1UL << 16),    ///< DPLL Get of lock interrupt for SUB_INC2
    GTM_DPLL_IRQ17   = (1UL << 17),    ///< DPLL Lost of lock interrupt for SUB_INC2
    GTM_DPLL_IRQ18   = (1UL << 18),    ///< DPLL TRIGGER event interrupt 0
    GTM_DPLL_IRQ19   = (1UL << 19),    ///< DPLL TRIGGER event interrupt 1
    GTM_DPLL_IRQ20   = (1UL << 20),    ///< DPLL TRIGGER event interrupt 2
    GTM_DPLL_IRQ21   = (1UL << 21),    ///< DPLL TRIGGER event interrupt 3
    GTM_DPLL_IRQ22   = (1UL << 22),    ///< DPLL TRIGGER event interrupt 4
    GTM_DPLL_IRQ23   = (1UL << 23),    ///< DPLL calculated duration interrupt for TRIGGER
    GTM_DPLL_IRQ24   = (1UL << 24),    ///< DPLL calculated duration interrupt for STATE
    GTM_DPLL_IRQ25   = (1UL << 25),    ///< TRIGGER out of range interrupt
    GTM_DPLL_IRQ26   = (1UL << 26),    ///< STATE out of range interrupt
    GTM_DPLL_NON_SEL = 0U,             ///< GTM DPLL NO SELECT IRQ
} gtm_dpll_intr_sel_t;                 /* PRQA S 1535 # Advisory R-2.3 */
#endif
#if (BSP_FEATURE_DFA_IS_AVAILABLE)

/** GTM DFA Interrupt Request Configuration */
typedef enum e_gtm_dfa_intr_sel        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DFA_INTR_DISABLE  = 0,         ///< GTM DFA INTR DISABLE
    GTM_DFA_INTR_MCS0_SEL = 1,         ///< GTM DFA INTR MCS0 SELECT
    GTM_DFA_INTR_MCS1_SEL = 2,         ///< GTM DFA INTR MCS1 SELECT
    GTM_DFA_INTR_MCS2_SEL = 3,         ///< GTM DFA INTR MCS2 SELECT
    GTM_DFA_INTR_MCS3_SEL = 4,         ///< GTM DFA INTR MCS3 SELECT
    GTM_DFA_INTR_MCS4_SEL = 5,         ///< GTM DFA INTR MCS4 SELECT
    GTM_DFA_INTR_MCS5_SEL = 6,         ///< GTM DFA INTR MCS5 SELECT
    GTM_DFA_INTR_MCS6_SEL = 7,         ///< GTM DFA INTR MCS6 SELECT
    GTM_DFA_INTR_MCS7_SEL = 8,         ///< GTM DFA INTR MCS7 SELECT
    GTM_DFA_INTR_MCS8_SEL = 9,         ///< GTM DFA INTR MCS8 SELECT
    GTM_DFA_INTR_MCS9_SEL = 10,        ///< GTM DFA INTR MCS9 SELECT
} gtm_dfa_intr_sel_t;
#endif
#if (BSP_FEATURE_GTM_IP_GEN_4)

/** GTM DMA common select */
typedef enum e_gtm_dma_com_sel         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DMA_COM_NO_SEL = 0,            ///< GTM DMA COM NO SEL
    GTM_DMA_ARU_IRQ0   = 1,            ///< GTM DMA ARU IRQ0
    GTM_DMA_ARU_IRQ1   = 2,            ///< GTM DMA ARU IRQ1
    GTM_DMA_ARU_IRQ2   = 3,            ///< GTM DMA ARU IRQ2
 #if (BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE)
    GTM_DMA_BRC_IRQ = 4,               ///< GTM DMA BRC IRQ
 #endif
    GTM_DMA_CMP_IRQ = 5,               ///< GTM DMA CMP IRQ
 #if (0U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE)
    GTM_DMA_PSM0_IRQ0 = 6,             ///< GTM DMA PSM0 IRQ0
    GTM_DMA_PSM0_IRQ1 = 7,             ///< GTM DMA PSM0 IRQ1
    GTM_DMA_PSM0_IRQ2 = 8,             ///< GTM DMA PSM0 IRQ2
    GTM_DMA_PSM0_IRQ3 = 9,             ///< GTM DMA PSM0 IRQ3
    GTM_DMA_PSM0_IRQ4 = 10,            ///< GTM DMA PSM0 IRQ4
    GTM_DMA_PSM0_IRQ5 = 11,            ///< GTM DMA PSM0 IRQ5
    GTM_DMA_PSM0_IRQ6 = 12,            ///< GTM DMA PSM0 IRQ6
    GTM_DMA_PSM0_IRQ7 = 13,            ///< GTM DMA PSM0 IRQ7
 #endif
 #if (1U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE)
    GTM_DMA_PSM1_IRQ0 = 14,            ///< GTM DMA PSM1 IRQ0
    GTM_DMA_PSM1_IRQ1 = 15,            ///< GTM DMA PSM1 IRQ1
    GTM_DMA_PSM1_IRQ2 = 16,            ///< GTM DMA PSM1 IRQ2
    GTM_DMA_PSM1_IRQ3 = 17,            ///< GTM DMA PSM1 IRQ3
    GTM_DMA_PSM1_IRQ4 = 18,            ///< GTM DMA PSM1 IRQ4
    GTM_DMA_PSM1_IRQ5 = 19,            ///< GTM DMA PSM1 IRQ5
    GTM_DMA_PSM1_IRQ6 = 20,            ///< GTM DMA PSM1 IRQ6
    GTM_DMA_PSM1_IRQ7 = 21,            ///< GTM DMA PSM1 IRQ7
 #endif
 #if (BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    GTM_DMA_DPLL_IRQ0  = 22,           ///< GTM DMA DPLL IRQ0
    GTM_DMA_DPLL_IRQ1  = 23,           ///< GTM DMA DPLL IRQ1
    GTM_DMA_DPLL_IRQ4  = 24,           ///< GTM DMA DPLL IRQ4
    GTM_DMA_DPLL_IRQ5  = 25,           ///< GTM DMA DPLL IRQ5
    GTM_DMA_DPLL_IRQ6  = 26,           ///< GTM DMA DPLL IRQ6
    GTM_DMA_DPLL_IRQ7  = 27,           ///< GTM DMA DPLL IRQ7
    GTM_DMA_DPLL_IRQ8  = 28,           ///< GTM DMA DPLL IRQ8
    GTM_DMA_DPLL_IRQ9  = 29,           ///< GTM DMA DPLL IRQ9
    GTM_DMA_DPLL_IRQ10 = 30,           ///< GTM DMA DPLL IRQ10
    GTM_DMA_DPLL_IRQ11 = 31,           ///< GTM DMA DPLL IRQ11
    GTM_DMA_DPLL_IRQ12 = 32,           ///< GTM DMA DPLL IRQ12
    GTM_DMA_DPLL_IRQ13 = 33,           ///< GTM DMA DPLL IRQ13
    GTM_DMA_DPLL_IRQ14 = 34,           ///< GTM DMA DPLL IRQ14
    GTM_DMA_DPLL_IRQ16 = 35,           ///< GTM DMA DPLL IRQ16
    GTM_DMA_DPLL_IRQ17 = 36,           ///< GTM DMA DPLL IRQ17
    GTM_DMA_DPLL_IRQ18 = 37,           ///< GTM DMA DPLL IRQ18
    GTM_DMA_DPLL_IRQ19 = 38,           ///< GTM DMA DPLL IRQ19
    GTM_DMA_DPLL_IRQ20 = 39,           ///< GTM DMA DPLL IRQ20
    GTM_DMA_DPLL_IRQ21 = 40,           ///< GTM DMA DPLL IRQ21
    GTM_DMA_DPLL_IRQ22 = 41,           ///< GTM DMA DPLL IRQ22
    GTM_DMA_DPLL_IRQ23 = 42,           ///< GTM DMA DPLL IRQ23
    GTM_DMA_DPLL_IRQ24 = 43,           ///< GTM DMA DPLL IRQ24
    GTM_DMA_DPLL_IRQ25 = 44,           ///< GTM DMA DPLL IRQ25
    GTM_DMA_DPLL_IRQ26 = 45,           ///< GTM DMA DPLL IRQ26
 #endif
 #if (2U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE)
    GTM_DMA_PSM2_IRQ0 = 46,            ///< GTM DMA PSM2 IRQ0
    GTM_DMA_PSM2_IRQ1 = 47,            ///< GTM DMA PSM2 IRQ1
    GTM_DMA_PSM2_IRQ2 = 48,            ///< GTM DMA PSM2 IRQ2
    GTM_DMA_PSM2_IRQ3 = 49,            ///< GTM DMA PSM2 IRQ3
    GTM_DMA_PSM2_IRQ4 = 50,            ///< GTM DMA PSM2 IRQ4
    GTM_DMA_PSM2_IRQ5 = 51,            ///< GTM DMA PSM2 IRQ5
    GTM_DMA_PSM2_IRQ6 = 52,            ///< GTM DMA PSM2 IRQ6
    GTM_DMA_PSM2_IRQ7 = 53,            ///< GTM DMA PSM2 IRQ7
 #endif
} gtm_dma_com_sel_t;

/** GTM INTR select for intr group 0..7 */
typedef enum e_gtm_ccm_intr_sel        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_TIM_IRQ0     = (1UL << 0),     ///< TIM Shared interrupt 0
    GTM_TIM_IRQ1     = (1UL << 1),     ///< TIM Shared interrupt 1
    GTM_TIM_IRQ2     = (1UL << 2),     ///< TIM Shared interrupt 2
    GTM_TIM_IRQ3     = (1UL << 3),     ///< TIM Shared interrupt 3
    GTM_TIM_IRQ4     = (1UL << 4),     ///< TIM Shared interrupt 4
    GTM_TIM_IRQ5     = (1UL << 5),     ///< TIM Shared interrupt 5
    GTM_TIM_IRQ6     = (1UL << 6),     ///< TIM Shared interrupt 6
    GTM_TIM_IRQ7     = (1UL << 7),     ///< TIM Shared interrupt 7
    GTM_TOM_IRQ0     = (1UL << 8),     ///< TOM Shared interrupt 0
    GTM_TOM_IRQ1     = (1UL << 9),     ///< TOM Shared interrupt 1
    GTM_TOM_IRQ2     = (1UL << 10),    ///< TOM Shared interrupt 2
    GTM_TOM_IRQ3     = (1UL << 11),    ///< TOM Shared interrupt 3
    GTM_TOM_IRQ4     = (1UL << 12),    ///< TOM Shared interrupt 4
    GTM_TOM_IRQ5     = (1UL << 13),    ///< TOM Shared interrupt 5
    GTM_TOM_IRQ6     = (1UL << 14),    ///< TOM Shared interrupt 6
    GTM_TOM_IRQ7     = (1UL << 15),    ///< TOM Shared interrupt 7
    GTM_ATOM_IRQ0    = (1UL << 16),    ///< ATOM Shared interrupt 0
    GTM_ATOM_IRQ1    = (1UL << 17),    ///< ATOM Shared interrupt 1
    GTM_ATOM_IRQ2    = (1UL << 18),    ///< ATOM Shared interrupt 2
    GTM_ATOM_IRQ3    = (1UL << 19),    ///< ATOM Shared interrupt 3
    GTM_MCS_IRQ0     = (1UL << 20),    ///< MCS interrupt for channel interrupt 0
    GTM_MCS_IRQ1     = (1UL << 21),    ///< MCS interrupt for channel interrupt 1
    GTM_MCS_IRQ2     = (1UL << 22),    ///< MCS interrupt for channel interrupt 2
    GTM_MCS_IRQ3     = (1UL << 23),    ///< MCS interrupt for channel interrupt 3
    GTM_MCS_IRQ4     = (1UL << 24),    ///< MCS interrupt for channel interrupt 4
    GTM_MCS_IRQ5     = (1UL << 25),    ///< MCS interrupt for channel interrupt 5
    GTM_MCS_IRQ6     = (1UL << 26),    ///< MCS interrupt for channel interrupt 6
    GTM_MCS_IRQ7     = (1UL << 27),    ///< MCS interrupt for channel interrupt 7
    GTM_SPE_IRQ      = (1UL << 28),    ///< SPE Shared interrupt
    GTM_IRQ_SEL_NONE = 0U,             ///< GTM IRQ SEL NONE
} gtm_ccm_intr_sel_t;                  /* PRQA S 1535 # Advisory R-2.3 */

/** GTM INTR2 select for intr group 0..7 */
typedef enum e_gtm_ccm_intr2_sel       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MCS_S_IRQ0    = (1UL << 0),    ///< MCS Shared interrupt 0
    GTM_MCS_S_IRQ1    = (1UL << 1),    ///< MCS Shared interrupt 1
    GTM_MCS_S_IRQ2    = (1UL << 2),    ///< MCS Shared interrupt 2
    GTM_MCS_S_IRQ3    = (1UL << 3),    ///< MCS Shared interrupt 3
    GTM_MCS_S_IRQ4    = (1UL << 4),    ///< MCS Shared interrupt 4
    GTM_MCS_S_IRQ5    = (1UL << 5),    ///< MCS Shared interrupt 5
    GTM_MCS_S_IRQ6    = (1UL << 6),    ///< MCS Shared interrupt 6
    GTM_MCS_S_IRQ7    = (1UL << 7),    ///< MCS Shared interrupt 7
    GTM_TIO_G0_IRQ0   = (1UL << 8),    ///< TIO Shared interrupt 0
    GTM_TIO_G0_IRQ1   = (1UL << 9),    ///< TIO Shared interrupt 1
    GTM_TIO_G0_IRQ2   = (1UL << 10),   ///< TIO Shared interrupt 2
    GTM_TIO_G0_IRQ3   = (1UL << 11),   ///< TIO Shared interrupt 3
    GTM_TIO_G0_IRQ4   = (1UL << 12),   ///< TIO Shared interrupt 4
    GTM_TIO_G0_IRQ5   = (1UL << 13),   ///< TIO Shared interrupt 5
    GTM_TIO_G0_IRQ6   = (1UL << 14),   ///< TIO Shared interrupt 6
    GTM_TIO_G0_IRQ7   = (1UL << 15),   ///< TIO Shared interrupt 7
    GTM_IRQ2_SEL_NONE = 0U,            ///< GTM IRQ2 SEL NONE
} gtm_ccm_intr2_sel_t;                 /* PRQA S 1535 # Advisory R-2.3 */

/** GTM INTR select for intr group 8 */
typedef enum e_gtm_ccm8_intr_sel       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_PSM0_IRQ0     = (1UL << 0),    ///< PSM0 Shared interrupt 0
    GTM_PSM0_IRQ1     = (1UL << 1),    ///< PSM0 Shared interrupt 1
    GTM_PSM0_IRQ2     = (1UL << 2),    ///< PSM0 Shared interrupt 2
    GTM_PSM0_IRQ3     = (1UL << 3),    ///< PSM0 Shared interrupt 3
    GTM_PSM0_IRQ4     = (1UL << 4),    ///< PSM0 Shared interrupt 4
    GTM_PSM0_IRQ5     = (1UL << 5),    ///< PSM0 Shared interrupt 5
    GTM_PSM0_IRQ6     = (1UL << 6),    ///< PSM0 Shared interrupt 6
    GTM_PSM0_IRQ7     = (1UL << 7),    ///< PSM0 Shared interrupt 7
    GTM_PSM1_IRQ0     = (1UL << 8),    ///< PSM1 Shared interrupt 0
    GTM_PSM1_IRQ1     = (1UL << 9),    ///< PSM1 Shared interrupt 1
    GTM_PSM1_IRQ2     = (1UL << 10),   ///< PSM1 Shared interrupt 2
    GTM_PSM1_IRQ3     = (1UL << 11),   ///< PSM1 Shared interrupt 3
    GTM_PSM1_IRQ4     = (1UL << 12),   ///< PSM1 Shared interrupt 4
    GTM_PSM1_IRQ5     = (1UL << 13),   ///< PSM1 Shared interrupt 5
    GTM_PSM1_IRQ6     = (1UL << 14),   ///< PSM1 Shared interrupt 6
    GTM_PSM1_IRQ7     = (1UL << 15),   ///< PSM1 Shared interrupt 7
    GTM_ATOM8_IRQ0    = (1UL << 16),   ///< ATOM8 Shared interrupt 0
    GTM_ATOM8_IRQ1    = (1UL << 17),   ///< ATOM8 Shared interrupt 1
    GTM_ATOM8_IRQ2    = (1UL << 18),   ///< ATOM8 Shared interrupt 2
    GTM_ATOM8_IRQ3    = (1UL << 19),   ///< ATOM8 Shared interrupt 3
    GTM_PSM2_IRQ0     = (1UL << 20),   ///< PSM2 Shared interrupt 0
    GTM_PSM2_IRQ1     = (1UL << 21),   ///< PSM2 Shared interrupt 1
    GTM_PSM2_IRQ2     = (1UL << 22),   ///< PSM2 Shared interrupt 2
    GTM_PSM2_IRQ3     = (1UL << 23),   ///< PSM2 Shared interrupt 3
    GTM_PSM2_IRQ4     = (1UL << 24),   ///< PSM2 Shared interrupt 4
    GTM_PSM2_IRQ5     = (1UL << 25),   ///< PSM2 Shared interrupt 5
    GTM_PSM2_IRQ6     = (1UL << 26),   ///< PSM2 Shared interrupt 6
    GTM_PSM2_IRQ7     = (1UL << 27),   ///< PSM2 Shared interrupt 7
    GTM_IRQ_SEL8_NONE = 0U,            ///< GTM IRQ SEL8 NONE
} gtm_ccm8_intr_sel_t;                 /* PRQA S 1535 # Advisory R-2.3 */

/** GTM INTR select for intr group 9 */
typedef enum e_gtm_ccm9_intr_sel       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_MCS8_IRQ0     = (1UL << 0),    ///< MCS8 interrupt for channel 0
    GTM_MCS8_IRQ1     = (1UL << 1),    ///< MCS8 interrupt for channel 1
    GTM_MCS8_IRQ2     = (1UL << 2),    ///< MCS8 interrupt for channel 2
    GTM_MCS8_IRQ3     = (1UL << 3),    ///< MCS8 interrupt for channel 3
    GTM_MCS8_IRQ4     = (1UL << 4),    ///< MCS8 interrupt for channel 4
    GTM_MCS8_IRQ5     = (1UL << 5),    ///< MCS8 interrupt for channel 5
    GTM_MCS8_IRQ6     = (1UL << 6),    ///< MCS8 interrupt for channel 6
    GTM_MCS8_IRQ7     = (1UL << 7),    ///< MCS8 interrupt for channel 7
    GTM_MCS9_IRQ0     = (1UL << 8),    ///< MCS9 interrupt for channel 0
    GTM_MCS9_IRQ1     = (1UL << 9),    ///< MCS9 interrupt for channel 1
    GTM_MCS9_IRQ2     = (1UL << 10),   ///< MCS9 interrupt for channel 2
    GTM_MCS9_IRQ3     = (1UL << 11),   ///< MCS9 interrupt for channel 3
    GTM_MCS9_IRQ4     = (1UL << 12),   ///< MCS9 interrupt for channel 4
    GTM_MCS9_IRQ5     = (1UL << 13),   ///< MCS9 interrupt for channel 5
    GTM_MCS9_IRQ6     = (1UL << 14),   ///< MCS9 interrupt for channel 6
    GTM_MCS9_IRQ7     = (1UL << 15),   ///< MCS9 interrupt for channel 7
    GTM_ATOM9_IRQ0    = (1UL << 16),   ///< ATOM9 Shared interrupt 0
    GTM_ATOM9_IRQ1    = (1UL << 17),   ///< ATOM9 Shared interrupt 1
    GTM_ATOM9_IRQ2    = (1UL << 18),   ///< ATOM9 Shared interrupt 2
    GTM_ATOM9_IRQ3    = (1UL << 19),   ///< ATOM9 Shared interrupt 3
    GTM_IRQ_SEL9_NONE = 0U,            ///< GTM IRQ SEL9 NONE
} gtm_ccm9_intr_sel_t;                 /* PRQA S 1535 # Advisory R-2.3 */

/** GTM DMA select */
typedef enum e_gtm_ccm_dma_sel         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DMA_TIM_IRQ0      = 0,         ///< GTM DMA TIM IRQ0
    GTM_DMA_TIM_IRQ1      = 1,         ///< GTM DMA TIM IRQ1
    GTM_DMA_TIM_IRQ2      = 2,         ///< GTM DMA TIM IRQ2
    GTM_DMA_TIM_IRQ3      = 3,         ///< GTM DMA TIM IRQ3
    GTM_DMA_TIM_IRQ4      = 4,         ///< GTM DMA TIM IRQ4
    GTM_DMA_TIM_IRQ5      = 5,         ///< GTM DMA TIM IRQ5
    GTM_DMA_TIM_IRQ6      = 6,         ///< GTM DMA TIM IRQ6
    GTM_DMA_TIM_IRQ7      = 7,         ///< GTM DMA TIM IRQ7
    GTM_DMA_TOM_TIO_IRQ0  = 8,         ///< GTM DMA TOM TIO IRQ0
    GTM_DMA_TOM_TIO_IRQ1  = 9,         ///< GTM DMA TOM TIO IRQ1
    GTM_DMA_TOM_TIO_IRQ2  = 10,        ///< GTM DMA TOM TIO IRQ2
    GTM_DMA_TOM_TIO_IRQ3  = 11,        ///< GTM DMA TOM TIO IRQ3
    GTM_DMA_TOM_TIO_IRQ4  = 12,        ///< GTM DMA TOM TIO IRQ4
    GTM_DMA_TOM_TIO_IRQ5  = 13,        ///< GTM DMA TOM TIO IRQ5
    GTM_DMA_TOM_TIO_IRQ6  = 14,        ///< GTM DMA TOM TIO IRQ6
    GTM_DMA_TOM_TIO_IRQ7  = 15,        ///< GTM DMA TOM TIO IRQ7
    GTM_DMA_TOM_TIO_OUT0  = 16,        ///< GTM DMA TOM TIO OUT0
    GTM_DMA_TOM_TIO_OUT1  = 17,        ///< GTM DMA TOM TIO OUT1
    GTM_DMA_TOM_TIO_OUT2  = 18,        ///< GTM DMA TOM TIO OUT2
    GTM_DMA_TOM_TIO_OUT3  = 19,        ///< GTM DMA TOM TIO OUT3
    GTM_DMA_TOM_TIO_OUT4  = 20,        ///< GTM DMA TOM TIO OUT4
    GTM_DMA_TOM_TIO_OUT5  = 21,        ///< GTM DMA TOM TIO OUT5
    GTM_DMA_TOM_TIO_OUT6  = 22,        ///< GTM DMA TOM TIO OUT6
    GTM_DMA_TOM_TIO_OUT7  = 23,        ///< GTM DMA TOM TIO OUT7
    GTM_DMA_TOM_TIO_OUT8  = 24,        ///< GTM DMA TOM TIO OUT8
    GTM_DMA_TOM_TIO_OUT9  = 25,        ///< GTM DMA TOM TIO OUT9
    GTM_DMA_TOM_TIO_OUT10 = 26,        ///< GTM DMA TOM TIO OUT10
    GTM_DMA_TOM_TIO_OUT11 = 27,        ///< GTM DMA TOM TIO OUT11
    GTM_DMA_TOM_TIO_OUT12 = 28,        ///< GTM DMA TOM TIO OUT12
    GTM_DMA_TOM_TIO_OUT13 = 29,        ///< GTM DMA TOM TIO OUT13
    GTM_DMA_TOM_TIO_OUT14 = 30,        ///< GTM DMA TOM TIO OUT14
    GTM_DMA_TOM_TIO_OUT15 = 31,        ///< GTM DMA TOM TIO OUT15
    GTM_DMA_ATOM_IRQ0     = 32,        ///< GTM DMA ATOM IRQ0
    GTM_DMA_ATOM_IRQ1     = 33,        ///< GTM DMA ATOM IRQ1
    GTM_DMA_ATOM_IRQ2     = 34,        ///< GTM DMA ATOM IRQ2
    GTM_DMA_ATOM_IRQ3     = 35,        ///< GTM DMA ATOM IRQ3
    GTM_DMA_ATOM_OUT0     = 36,        ///< GTM DMA ATOM OUT0
    GTM_DMA_ATOM_OUT1     = 37,        ///< GTM DMA ATOM OUT1
    GTM_DMA_ATOM_OUT2     = 38,        ///< GTM DMA ATOM OUT2
    GTM_DMA_ATOM_OUT3     = 39,        ///< GTM DMA ATOM OUT3
    GTM_DMA_ATOM_OUT4     = 40,        ///< GTM DMA ATOM OUT4
    GTM_DMA_ATOM_OUT5     = 41,        ///< GTM DMA ATOM OUT5
    GTM_DMA_ATOM_OUT6     = 42,        ///< GTM DMA ATOM OUT6
    GTM_DMA_ATOM_OUT7     = 43,        ///< GTM DMA ATOM OUT7
    GTM_DMA_MCS_IRQ0      = 44,        ///< GTM DMA MCS IRQ0
    GTM_DMA_MCS_IRQ1      = 45,        ///< GTM DMA MCS IRQ1
    GTM_DMA_MCS_IRQ2      = 46,        ///< GTM DMA MCS IRQ2
    GTM_DMA_MCS_IRQ3      = 47,        ///< GTM DMA MCS IRQ3
    GTM_DMA_MCS_IRQ4      = 48,        ///< GTM DMA MCS IRQ4
    GTM_DMA_MCS_IRQ5      = 49,        ///< GTM DMA MCS IRQ5
    GTM_DMA_MCS_IRQ6      = 50,        ///< GTM DMA MCS IRQ6
    GTM_DMA_MCS_IRQ7      = 51,        ///< GTM DMA MCS IRQ7
    GTM_DMA_SPE_IRQ       = 52,        ///< GTM DMA SPE IRQ
    GTM_DMA_MCS_S_IRQ0    = 53,        ///< GTM DMA MCS S IRQ0
    GTM_DMA_MCS_S_IRQ1    = 54,        ///< GTM DMA MCS S IRQ1
    GTM_DMA_MCS_S_IRQ2    = 55,        ///< GTM DMA MCS S IRQ2
    GTM_DMA_MCS_S_IRQ3    = 56,        ///< GTM DMA MCS S IRQ3
    GTM_DMA_MCS_S_IRQ4    = 57,        ///< GTM DMA MCS S IRQ4
    GTM_DMA_MCS_S_IRQ5    = 58,        ///< GTM DMA MCS S IRQ5
    GTM_DMA_MCS_S_IRQ6    = 59,        ///< GTM DMA MCS S IRQ6
    GTM_DMA_MCS_S_IRQ7    = 60,        ///< GTM DMA MCS S IRQ7
    GTM_DMA_SEL_NONE      = 256,       ///< GTM DMA SEL NONE
} gtm_ccm_dma_sel_t;

typedef enum e_gtm_ccm8_9_dma_sel      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DMA_MCS8_IRQ0   = 0,           ///< GTM DMA MCS8 IRQ0
    GTM_DMA_MCS8_IRQ1   = 1,           ///< GTM DMA MCS8 IRQ1
    GTM_DMA_MCS8_IRQ2   = 2,           ///< GTM DMA MCS8 IRQ2
    GTM_DMA_MCS8_IRQ3   = 3,           ///< GTM DMA MCS8 IRQ3
    GTM_DMA_MCS8_IRQ4   = 4,           ///< GTM DMA MCS8 IRQ4
    GTM_DMA_MCS8_IRQ5   = 5,           ///< GTM DMA MCS8 IRQ5
    GTM_DMA_MCS8_IRQ6   = 6,           ///< GTM DMA MCS8 IRQ6
    GTM_DMA_MCS8_IRQ7   = 7,           ///< GTM DMA MCS8 IRQ7
    GTM_DMA_MCS9_IRQ0   = 8,           ///< GTM DMA MCS9 IRQ0
    GTM_DMA_MCS9_IRQ1   = 9,           ///< GTM DMA MCS9 IRQ1
    GTM_DMA_MCS9_IRQ2   = 10,          ///< GTM DMA MCS9 IRQ2
    GTM_DMA_MCS9_IRQ3   = 11,          ///< GTM DMA MCS9 IRQ3
    GTM_DMA_MCS9_IRQ4   = 12,          ///< GTM DMA MCS9 IRQ4
    GTM_DMA_MCS9_IRQ5   = 13,          ///< GTM DMA MCS9 IRQ5
    GTM_DMA_MCS9_IRQ6   = 14,          ///< GTM DMA MCS9 IRQ6
    GTM_DMA_MCS9_IRQ7   = 15,          ///< GTM DMA MCS9 IRQ7
    GTM_DMA_ATOM8_IRQ0  = 16,          ///< GTM DMA ATOM8 IRQ0
    GTM_DMA_ATOM8_IRQ1  = 17,          ///< GTM DMA ATOM8 IRQ1
    GTM_DMA_ATOM8_IRQ2  = 18,          ///< GTM DMA ATOM8 IRQ2
    GTM_DMA_ATOM8_IRQ3  = 19,          ///< GTM DMA ATOM8 IRQ3
    GTM_DMA_ATOM9_IRQ0  = 20,          ///< GTM DMA ATOM9 IRQ0
    GTM_DMA_ATOM9_IRQ1  = 21,          ///< GTM DMA ATOM9 IRQ1
    GTM_DMA_ATOM9_IRQ2  = 22,          ///< GTM DMA ATOM9 IRQ2
    GTM_DMA_ATOM9_IRQ3  = 23,          ///< GTM DMA ATOM9 IRQ3
    GTM_DMA_TIO8_IRQ0   = 32,          ///< GTM DMA TIO8 IRQ0
    GTM_DMA_TIO8_IRQ1   = 33,          ///< GTM DMA TIO8 IRQ1
    GTM_DMA_TIO8_IRQ2   = 34,          ///< GTM DMA TIO8 IRQ2
    GTM_DMA_TIO8_IRQ3   = 35,          ///< GTM DMA TIO8 IRQ3
    GTM_DMA_TIO8_IRQ4   = 36,          ///< GTM DMA TIO8 IRQ4
    GTM_DMA_TIO8_IRQ5   = 37,          ///< GTM DMA TIO8 IRQ5
    GTM_DMA_TIO8_IRQ6   = 38,          ///< GTM DMA TIO8 IRQ6
    GTM_DMA_TIO8_IRQ7   = 39,          ///< GTM DMA TIO8 IRQ7
    GTM_DMA_TIO9_IRQ0   = 40,          ///< GTM DMA TIO9 IRQ0
    GTM_DMA_TIO9_IRQ1   = 41,          ///< GTM DMA TIO9 IRQ1
    GTM_DMA_TIO9_IRQ2   = 42,          ///< GTM DMA TIO9 IRQ2
    GTM_DMA_TIO9_IRQ3   = 43,          ///< GTM DMA TIO9 IRQ3
    GTM_DMA_TIO9_IRQ4   = 44,          ///< GTM DMA TIO9 IRQ4
    GTM_DMA_TIO9_IRQ5   = 45,          ///< GTM DMA TIO9 IRQ5
    GTM_DMA_TIO9_IRQ6   = 46,          ///< GTM DMA TIO9 IRQ6
    GTM_DMA_TIO9_IRQ7   = 47,          ///< GTM DMA TIO9 IRQ7
    GTM_DMA_MCS8_S_IRQ0 = 48,          ///< GTM DMA MCS8 S IRQ0
    GTM_DMA_MCS8_S_IRQ1 = 49,          ///< GTM DMA MCS8 S IRQ1
    GTM_DMA_MCS8_S_IRQ2 = 50,          ///< GTM DMA MCS8 S IRQ2
    GTM_DMA_MCS8_S_IRQ3 = 51,          ///< GTM DMA MCS8 S IRQ3
    GTM_DMA_MCS8_S_IRQ4 = 52,          ///< GTM DMA MCS8 S IRQ4
    GTM_DMA_MCS8_S_IRQ5 = 53,          ///< GTM DMA MCS8 S IRQ5
    GTM_DMA_MCS8_S_IRQ6 = 54,          ///< GTM DMA MCS8 S IRQ6
    GTM_DMA_MCS8_S_IRQ7 = 55,          ///< GTM DMA MCS8 S IRQ7
    GTM_DMA_MCS9_S_IRQ0 = 56,          ///< GTM DMA MCS9 S IRQ0
    GTM_DMA_MCS9_S_IRQ1 = 57,          ///< GTM DMA MCS9 S IRQ1
    GTM_DMA_MCS9_S_IRQ2 = 58,          ///< GTM DMA MCS9 S IRQ2
    GTM_DMA_MCS9_S_IRQ3 = 59,          ///< GTM DMA MCS9 S IRQ3
    GTM_DMA_MCS9_S_IRQ4 = 60,          ///< GTM DMA MCS9 S IRQ4
    GTM_DMA_MCS9_S_IRQ5 = 61,          ///< GTM DMA MCS9 S IRQ5
    GTM_DMA_MCS9_S_IRQ6 = 62,          ///< GTM DMA MCS9 S IRQ6
    GTM_DMA_MCS9_S_IRQ7 = 63,          ///< GTM DMA MCS9 S IRQ7
    GTM_DMA_SEL8_9_NONE = 256,         ///< GTM DMA SEL8 or 9 NONE
} gtm_ccm8_9_dma_sel_t;
#endif

/** GTM CMU global clock resolution generator. */
typedef struct st_gtm_cmu_gclk         /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t num;                      ///< Numerator for global clock resolution generator. Defines numerator of the fractional divider.
    uint32_t den;                      ///< Denominator for global clock resolution generator. Defines denominator of the fractional divider.
} gtm_cmu_gclk_t;

/** GTM CMU clock resolution generators 0..5. */
typedef struct st_gtm_cmu_clk_res      /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_cmu_en_clk_t      en_clk;      ///< Enable/Disable clock resolution CMU_CLK_RES[x:x].
    gtm_cmu_clk_ext_div_t clk_ext_div; ///< Input selection for Clock Resolution Generator [x].
    uint32_t              clk_cnt;     ///< Clock count. Defines count value for the clock divider.
} gtm_cmu_clk_res_t;

/** GTM CMU clock resolution generators 6 and 7. */
typedef struct st_gtm_cmu_clk_res_67   /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_cmu_en_clk_t      en_clk;      ///< Enable/Disable clock resolution CMU_CLK_RES[x:x].
    gtm_cmu_clk_ext_div_t clk_ext_div; ///< Input selection for Clock Resolution Generator [x].
    uint32_t              clk_cnt;     ///< Clock count. Defines count value for the clock divider.

    /* PRQA S 1710 ++ # Advisory D-4.5 */
    gtm_cmu_clk_sel_t clk_sel;         ///< Source selection as output of Clock Resolution Generator [x].

    /* PRQA S 1710 -- */
} gtm_cmu_clk_res_67_t;

/** GTM CMU clock resolution generator 8. */
typedef struct st_gtm_cmu_clk_res_8                                          /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_cmu_en_clk_t        en_clk;                                          ///< Enable/Disable clock resolution CMU_CLK_RES[8:8].
    gtm_cmu_clk_ext_div_8_t clk_ext_div;                                     ///< Input selection for Clock Resolution Generator 8.
} gtm_cmu_clk_res_8_t;

/** GTM CMU external clock generators 0..2. */
typedef struct st_gtm_cmu_eclk                                               /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_cmu_en_clk_t en_eclk;                                                ///< Enable/Disable clock CMU_ECLK[x:x].
    uint32_t         num;                                                    ///< The numerator for external clock resolution generator.
    uint32_t         den;                                                    // < The denominator for external clock resolution generator.
} gtm_cmu_eclk_t;

/** GTM CMU fixed clock resolution generators 0..4. */
typedef struct st_gtm_cmu_fxclk_res                                          /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_cmu_en_clk_t    en_fxclk;                                            ///< Enable/Disable clock resolution CMU_FXCLK_RES[x:x].
    gtm_cmu_fxclk_sel_t fxclk_sel;                                           ///< Input selection for EN_FXCLK line.
} gtm_cmu_fxclk_res_t;

/** CCM ARP Configuration Structure */
typedef struct st_gtm_ccm_arp_cfg                                            /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t           gtm_ccm_arp_base_addr;                                ///< Base address for ARP (bits [15:0])
    uint8_t            gtm_ccm_arp_size;                                     ///< Size of protected range (2^size addresses)
    gtm_common_param_t gtm_ccm_arp_dis_prot_mode;                            ///< Disable protection mode (GTM_ENABLE/GTM_DISABLE)
    gtm_common_param_t gtm_ccm_arp_write_prot_aei;                           ///< Write protection for AEI slave
    gtm_common_param_t gtm_ccm_mcs_channel_prot[GTM_CCM_MCS_CHANNEL_NUMBER]; ///< MCS channel write protection array (ch 0-7)
} gtm_ccm_arp_cfg_t;

/** GTM TBU configuration for channel 0. */
typedef struct st_gtm_tbu_ch0                                                /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_tbu_endis_ch_t   endis_ch;                                           ///< TBU channel enable/disable control.
    gtm_tbu_low_res_t    low_res;                                            ///< TBU_CH0_BASE register resolution.
    gtm_tbu_ch_clk_src_t ch_clk_src;                                         ///< Clock source for channel time base counter.
    uint32_t             base;                                               ///< Time base value for channel.
} gtm_tbu_ch0_t;

/** GTM TBU configuration for channel 1 and 2. */
typedef struct st_gtm_tbu_ch12                                               /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_tbu_endis_ch_t   endis_ch;                                           ///< TBU channel enable/disable control.
    gtm_tbu_ch_mode_t    ch_mode;                                            ///< Channel mode.
    gtm_tbu_ch_clk_src_t ch_clk_src;                                         ///< Clock source for channel time base counter.
    uint32_t             base;                                               ///< Time base value for channel.
} gtm_tbu_ch12_t;

/** GTM TBU configuration for channel 3. */
typedef struct st_gtm_tbu_ch3                                                /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_tbu_endis_ch_t endis_ch;                                             ///< TBU channel enable/disable control.
    gtm_tbu_ch_mode_t  ch_mode;                                              ///< Channel mode.
    gtm_tbu_use_ch2_t  use_ch2;                                              ///< Channel selector for modulo counter.
    uint32_t           base;                                                 ///< Time base value for channel.
    uint32_t           base_mark;                                            ///< Modulo value for channel.
} gtm_tbu_ch3_t;

/** GTM ARU dynamic routing configuration. */
typedef struct st_gtm_aru_dyn                                                /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_aru_dyn_en_t     dyn_en;                                             ///< Enable dynamic routing for ARU interface.
    gtm_common_param_t   dyn_aru_update_en;                                  ///< Enable/Disable reload of DYN_ROUTE registers from ARU itself.
    gtm_common_param_t   dyn_route_swap;                                     ///< Enable/Disable swapping DYN_ROUTE_SR with DYN_ROUTE registers.
    gtm_aru_write_addr_t dyn_aru_raddr;                                      ///< ARU read address ID to reload the DYN_ROUTE registers.
    gtm_aru_master_id_t  dyn_read_id[GTM_ARU_MASTER_ID_NUMBER];              ///< ARU master ID for dynamic routing 0..5.
    uint8_t              dyn_clk_wait;                                       ///< Defines the number of clock cycles between each dynamic routing ID.
    gtm_aru_master_id_t  dyn_read_id_sr[GTM_ARU_MASTER_ID_NUMBER];           ///< ARU master ID for dynamic routing 6..11.
    uint8_t              dyn_clk_wait_sr;                                    ///< Defines the number of clock cycles between each dynamic routing ID will be updated from shadow register.
    gtm_common_param_t   dyn_update_en_sr;                                   ///< Update enable from shadow register.
} gtm_aru_dyn_t;

/** GTM BRC input channel configuration. */
typedef struct st_gtm_brc_input_ch_cfg                                       /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_aru_write_addr_t  addr;                                              ///< Source ARU address. Define an ARU read address used as data source for input channel.
    gtm_brc_brc_mode_t    brc_mode;                                          ///< BRC Operation mode select.
    uint32_t              en_dest;                                           ///< BRC destination channels for input channel.
    gtm_brc_en_trashbin_t en_trashbin;                                       ///< Control trash bin functionality.
} gtm_brc_input_ch_cfg_t;

#if (BSP_FEATURE_GTM_IP_GEN_4)

/** GTM CCM interrupt, dma configuration */
typedef struct st_gtm_ccm_dma_cfg              /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_ccm_dma_sel_t     gtm_ccm_dma_sel;     ///< GTM DMA submodule output selector
    gtm_dma_tio_sel_t     gtm_dma_tio_sel;     ///< GTM DMA mapping for tio or tom
    gtm_dma_output_type_t gtm_dma_output_type; ///< GTM DMA output type
} gtm_ccm_dma_cfg_t;
#endif

/** GTM ARCH/AEI information. */
typedef struct st_gtm_arch_info                                            /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_arch_to_mode_t     to_mode;                                        ///< AEI timeout mode.
    uint8_t                to_val;                                         ///< AEI timeout value.
    gtm_arch_brg_mode_t    brg_mode;                                       ///< AEI bridge operation mode.
    gtm_arch_cls_clk_div_t cls_clk_div[GTM_ARCH_CCM_SUPPORT_MAX_NUMBER];   ///< Cluster clock.
#if (BSP_FEATURE_GTM_IP_GEN_4)
    gtm_arch_aru_com_dis_t aru_com_dis[GTM_ARCH_CCM_SUPPORT_MAX_NUMBER];   ///< ARU communication cluster.
#endif
    gtm_arch_mcs_aeim_cls_t mcs_aeim_cls[GTM_ARCH_CCM_SUPPORT_MAX_NUMBER]; ///< MCS AEIM access in cluster.
} gtm_arch_info_t;

/** GTM ARCH/AEI status. */
typedef struct st_gtm_arch_status                                          /* PRQA S 3630, 1536 # Advisory D-4.8, Advisory R-2.4 */
{
    uint8_t                 aeim_cluster;                                  ///< AEIM cluster number.
    uint32_t                aei_to_addr;                                   ///< AEI address for which the AEI timeout event occurred.
    gtm_aei_xpt_flag_t      aei_to_w1r0;                                   ///< AEI Read/Write flag for which the AEI timeout event occurred.
    uint32_t                aei_sta_addr;                                  ///< First AEI access resulting with a non-zero AEI status signal.
    gtm_aei_xpt_flag_t      aei_sta_w1r0;                                  ///< AEI Read/Write flag for which the AEI access resulting with a non-zero occurred.
    gtm_common_irq_status_t irq_notify[GTM_ARCH_NUMBER_IRQ_SOURCE];        ///< ARCH/AEI IRQ notification.
} gtm_arch_status_t;

/** GTM CMU information. */
typedef struct st_gtm_cmu_info                                             /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t                gclk_num;                                      ///< Numerator for global clock resolution generator.
    uint32_t                gclk_den;                                      ///< Denominator for global clock resolution generator.
    uint32_t                eclk0_num;                                     ///< Numerator for external clock 0 resolution generators.
    uint32_t                eclk0_den;                                     ///< Denominator for external clock 0 resolution generators.
    uint32_t                eclk1_num;                                     ///< Numerator for external clock 1 resolution generators.
    uint32_t                eclk1_den;                                     ///< Denominator for external clock 1 resolution generators.
    uint32_t                eclk2_num;                                     ///< Numerator for external clock 2 resolution generators.
    uint32_t                eclk2_den;                                     ///< Denominator for external clock 2 resolution generators.
    gtm_cmu_clk_ext_div_t   clk_ext_div[GTM_CMU_CLK_NUMBER];               ///< Input source for clock resolution generators 0..7.
    gtm_cmu_clk_ext_div_8_t clk_ext_div_8;                                 ///< Input source for clock resolution generator 8.
    uint32_t                clk_cnt[GTM_CMU_CLK_NUMBER];                   ///< Count value for clock resolution generators 0..7.
    gtm_cmu_fxclk_sel_t     fxclk_sel;                                     ///< Input source for fixed clock resolution generator.
    uint32_t                gclk_freq;                                     ///< Global clock frequency.
    uint32_t                eclk_freq[GTM_CMU_ECLK_NUMBER];                ///< External clock frequency 0..2.
    uint32_t                clk_freq[GTM_CMU_CLK_NUMBER];                  ///< Clock frequency 0..7.
    uint32_t                clk8_freq;                                     ///< Clock frequency 8.
    uint32_t                fxclk_freq[GTM_CMU_FXCLK_NUMBER];              ///< Fixed clock frequency 0..4.
} gtm_cmu_info_t;

/** GTM CMU status. */
typedef struct st_gtm_cmu_status                                           /* PRQA S 3630, 1536 # Advisory D-4.8, Advisory R-2.4 */
{
    gtm_cmu_en_clk_t en_clk_0;                                             ///< Enable/Disable clock resolution CMU_CLK_RES[0:0].
    gtm_cmu_en_clk_t en_clk_1;                                             ///< Enable/Disable clock resolution CMU_CLK_RES[1:1].
    gtm_cmu_en_clk_t en_clk_2;                                             ///< Enable/Disable clock resolution CMU_CLK_RES[2:2].
    gtm_cmu_en_clk_t en_clk_3;                                             ///< Enable/Disable clock resolution CMU_CLK_RES[3:3].
    gtm_cmu_en_clk_t en_clk_4;                                             ///< Enable/Disable clock resolution CMU_CLK_RES[4:4].
    gtm_cmu_en_clk_t en_clk_5;                                             ///< Enable/Disable clock resolution CMU_CLK_RES[5:5].
    gtm_cmu_en_clk_t en_clk_6;                                             ///< Enable/Disable clock resolution CMU_CLK_RES[6:6].
    gtm_cmu_en_clk_t en_clk_7;                                             ///< Enable/Disable clock resolution CMU_CLK_RES[7:7].
    gtm_cmu_en_clk_t en_eclk_0;                                            ///< Enable/Disable external clock resolution CMU_CLK_RES[0:0].
    gtm_cmu_en_clk_t en_eclk_1;                                            ///< Enable/Disable external clock resolution CMU_CLK_RES[1:1].
    gtm_cmu_en_clk_t en_eclk_2;                                            ///< Enable/Disable external clock resolution CMU_CLK_RES[2:2].
    gtm_cmu_en_clk_t en_fxclk;                                             ///< Enable/Disable fixed clock resolution CMU_FXCLK_RES.
} gtm_cmu_status_t;

/** GTM CCM information. */
typedef struct st_gtm_ccm_info                                             /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_arch_cls_clk_div_t cls_clk_div;                                    ///< Cluster clock divider for CCM[i].
    gtm_ccm_clk_src_t      clk_src[GTM_CCM_CLK_NUMBER];                    ///< Clock source signal selector for CCM[i]_CLK_RES[x:x].
    gtm_ccm_fxclk_src_t    fxclk0_src;                                     ///< Fixed clock 0 source signal selector.
    gtm_common_param_t     tim_i_ext_cap_en[GTM_CCM_TIM_CHANNEL_NUMBER];   ///< Enable/Disable forwarding of signal TIM_EXT_CAPTURE[x:x] of TIM[i] to MCS[i].
    gtm_common_param_t     tim_ip1_ext_cap_en[GTM_CCM_TIM_CHANNEL_NUMBER]; ///< Enable/Disable forwarding of signal TIM_EXT_CAPTURE[x:x] of TIM[i+1] to MCS[i].
} gtm_ccm_info_t;

/** GTM CCM status. */
typedef struct st_gtm_ccm_status                                           /* PRQA S 3630, 1536 # Advisory D-4.8, Advisory R-2.4 */
{
    gtm_common_param_t      en_tim;                                        ///< Clock signal for submodule TIM.
    gtm_common_param_t      en_tom_spe_tdtm;                               ///< Clock signal for submodule TOM, SPE and TDTM.
    gtm_common_param_t      en_atom_adtm;                                  ///< Clock signal for submodule ATOM and ADTM.
    gtm_common_param_t      en_mcs;                                        ///< Clock signal for submodule MCS.
    gtm_common_param_t      en_dpll_map;                                   ///< Clock signal for submodule DPLL and MAP.
    gtm_common_param_t      en_brc;                                        ///< Clock signal for submodule BRC.
    gtm_common_param_t      en_psm;                                        ///< Clock signal for submodule PSM.
    gtm_common_param_t      en_cmp_mon;                                    ///< Clock signal for submodule CMP and MON.
    gtm_common_param_t      en_tio_dtm;                                    ///< Clock signal for submodule TIO and DTM.
    uint16_t                aeim_xpt_addr;                                 ///< Invalid bus master (AEIM) address of MCS module.
    gtm_ccm_exception_sta_t aeim_xpt_sta;                                  ///< AEIM exception status.
#if (BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    gtm_tbu_dir_t tbu_dir1;                                                ///< Direction value for time base channel 1.
    gtm_tbu_dir_t tbu_dir2;                                                ///< Direction value for time base channel 2.
#endif
} gtm_ccm_status_t;

/** GTM TBU information. */
typedef struct st_gtm_tbu_info         /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_tbu_ch_clk_src_t ch0_clk_src;  ///< TBU_CH0 clock source.
    gtm_tbu_low_res_t    low_res;      ///< TBU_CH0_BASE register resolution.
    gtm_tbu_ch_clk_src_t ch1_clk_src;  ///< TBU_CH1 clock source.
    gtm_tbu_ch_mode_t    ch1_mode;     ///< TBU_CH1 mode.
    gtm_tbu_ch_clk_src_t ch2_clk_src;  ///< TBU_CH2 clock source.
    gtm_tbu_ch_mode_t    ch2_mode;     ///< TBU_CH2 mode.
#if (BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    gtm_tbu_use_ch2_t ch3_modulo;      ///< Channel selector for modulo counter of TBU_CH3.
    uint32_t          ch3_base_mark;   ///< Modulo value for channel 3.
    gtm_tbu_ch_mode_t ch3_mode;        ///< TBU_CH3 mode.
#endif
} gtm_tbu_info_t;

/** GTM TBU status. */
typedef struct st_gtm_tbu_status         /* PRQA S 3630, 1536 # Advisory D-4.8, Advisory R-2.4 */
{
    gtm_tbu_endis_ch_t endis_ch0;        ///< Enable/Disable TBU channel 0.
    uint32_t           ts0_base;         ///< Time base value of channel 0.
    gtm_tbu_endis_ch_t endis_ch1;        ///< Enable/Disable TBU channel 1.
    uint32_t           ts1_base;         ///< Time base value of channel 1.
    gtm_tbu_endis_ch_t endis_ch2;        ///< Enable/Disable TBU channel 2.
    uint32_t           ts2_base;         ///< Time base value of channel 2.
#if (BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    gtm_tbu_endis_ch_t endis_ch3;        ///< Enable/Disable TBU channel 3.
    uint32_t           ts3_base;         ///< Time base value of channel 3.
    uint32_t           ts3_base_capture; ///< Capture time base value of channel 1 or 2.
#endif // (BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
} gtm_tbu_status_t;

/** GTM ARU information. */
typedef struct st_gtm_aru_info                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t            caddr_end;                                      ///< Value of end of ARU caddr counter.
    gtm_common_param_t dyn_ring_mode;                                  ///< Enable/Disable dynamic routing ring mode for both ARU_0 and ARU_1.
    gtm_aru_dyn_t      dyn_cfg[GTM_ARU_INTERFACE_NUMBER];              ///< ARU interface dynamic routing.
} gtm_aru_info_t;

/** GTM ARU status. */
typedef struct st_gtm_aru_status                                       /* PRQA S 3630, 1536 # Advisory D-4.8, Advisory R-2.4 */
{
    uint8_t                 caddr_0;                                   ///< Value of ARU_0 caddr counter.
    uint8_t                 caddr_1;                                   ///< Value of ARU_1 caddr counter.
    gtm_aru_write_addr_t    access_addr;                               ///< ARU address used for transferring data.
    uint32_t                access_udata;                              ///< Transferred upper ARU data word.
    uint32_t                access_ldata;                              ///< Transferred lower ARU data word.
    gtm_aru_write_addr_t    dbg_addr[GTM_ARU_DBG_CHANNEL_NUMBER];      ///< ARU address of debugging channel.
    uint32_t                dbg_udata[GTM_ARU_DBG_CHANNEL_NUMBER];     ///< Upper ARU data word of debugging channel.
    uint32_t                dbg_ldata[GTM_ARU_DBG_CHANNEL_NUMBER];     ///< Lower ARU data word of debugging channel.
    gtm_common_irq_status_t irq_notify[GTM_ARU_NUMBER_IRQ_SOURCE];     ///< ARU IRQ notification.
} gtm_aru_status_t;

/** GTM BRC info. */
typedef struct st_gtm_brc_info                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_aru_write_addr_t  addr;                                        ///< Source ARU address. Define an ARU read address used as data source for input channel.
    gtm_brc_brc_mode_t    brc_mode;                                    ///< BRC Operation mode select.
    gtm_brc_en_trashbin_t en_trashbin;                                 ///< Control trash bin functionality.
    gtm_common_param_t    en_dest[GTM_BRC_NUMBER_OUTPUT_CHANNEL];      ///< BRC destination addresses for input channel.
} gtm_brc_info_t;

/** GTM BRC status. */
typedef struct st_gtm_brc_status                                       /* PRQA S 3630, 1536 # Advisory D-4.8, Advisory R-2.4 */
{
    gtm_common_irq_status_t irq_notify[GTM_BRC_NUMBER_IRQ_SOURCE];     ///< BRC IRQ notification.
} gtm_brc_status_t;

/** GTM CMP status. */
typedef struct st_gtm_cmp_status                                       /* PRQA S 3630, 1536 # Advisory D-4.8, Advisory R-2.4 */
{
    gtm_common_param_t      abwc_en[GTM_CMP_NUMBER_ABWC_CHANNEL];      ///< Enable/Disable channels in ABWC.
    gtm_common_param_t      tbwc_en[GTM_CMP_NUMBER_TBWC_CHANNEL];      ///< Enable/Disable channels in TBWC.
    gtm_common_irq_status_t irq_notify[GTM_CMP_NUMBER_IRQ_SOURCE];     ///< CMP IRQ notification.
} gtm_cmp_status_t;

/** GTM Common info. */
typedef struct st_gtm_info                                             /* PRQA S 3630, 1536 # Advisory D-4.8, Advisory R-2.4 */
{
    gtm_arch_info_t gtm_arch_info;                                     ///< ARCH/AEI information.
    gtm_cmu_info_t  gtm_cmu_info;                                      ///< CMU information.
    gtm_ccm_info_t  gtm_ccm_info[BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE]; ///< CCM information.
    gtm_tbu_info_t  gtm_tbu_info;                                      ///< TBU information.
    gtm_aru_info_t  gtm_aru_info;                                      ///< ARU information.

#if (BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE)
    gtm_brc_info_t gtm_brc_info[GTM_BRC_NUMBER_INPUT_CHANNEL];         ///< BRC information.
#endif
} gtm_info_t;

/** GTM ICM and MON status. */
typedef struct st_gtm_status                                            /* PRQA S 3630, 1536 # Advisory D-4.8, Advisory R-2.4 */
{
    gtm_mon_act_status_t act_cmu[GTM_CMU_CLK_NUMBER];                   ///< CCM[1]_CLK_RES activity [x:x].
    gtm_mon_act_status_t act_cmu8;                                      ///< CCM[1]_CLK_RES[8:8] activity.
    gtm_mon_act_status_t act_cmufx[GTM_CMU_FXCLK_NUMBER];               ///< CCM[1]_FXCLK_RES activity [y:y].
    gtm_mon_err_status_t cmp_err;                                       ///< Error detected at CMP.
    gtm_mon_err_status_t mcs_err[BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE];  ///< Error detected at MCS.
    gtm_icm_irq_status_t gtm_eirq;                                      ///< AEI error interrupt.
    gtm_icm_irq_status_t brc_eirq;                                      ///< BRC error interrupt.
    gtm_icm_irq_status_t fifo_eirq[GTM_ICM_MEI_PSM_SUPPORT_MAX_NUMBER]; ///< FIFO error interrupt.
    gtm_icm_irq_status_t tim_eirq[GTM_ICM_MEI_TIM_SUPPORT_MAX_NUMBER];  ///< TIM error interrupt.
    gtm_icm_irq_status_t mcs_eirq[GTM_ICM_MEI_MCS_SUPPORT_MAX_NUMBER];  ///< MCS error interrupt.
    gtm_icm_irq_status_t spe_eirq[GTM_ICM_MEI_SPE_SUPPORT_MAX_NUMBER];  ///< SPE error interrupt.
    gtm_icm_irq_status_t cmp_eirq;                                      ///< CMP error interrupt.
#if (BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    gtm_icm_irq_status_t dpll_eirq;                                     ///< DPLL error interrupt.
#endif
} gtm_status_t;

/** GTM ARCH/AEI configuration. */
typedef struct st_gtm_arch_cfg                                               /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_arch_to_mode_t     to_mode;                                          ///< AEI timeout mode.
    uint8_t                to_val;                                           ///< AEI timeout value.
    gtm_arch_src_in_mux_t  src_in_mux;                                       ///< Input source selection for signal TIM[i]_AUX_IN.
    gtm_arch_brg_mode_t    brg_mode;                                         ///< Defines the operation mode for the AEI bridge.
    gtm_arch_msk_wr_rsp_t  msk_wr_rsp;                                       ///< Mask write response.
    gtm_arch_bypass_sync_t bypass_sync;                                      ///< Bypass synchronizer storage elements.
    gtm_arch_cls_clk_div_t cls_clk_div[GTM_ARCH_CCM_SUPPORT_MAX_NUMBER];     ///< Enable/Disable cluster clock divider.
#if (BSP_FEATURE_GTM_IP_GEN_4)
    gtm_arch_aru_com_dis_t aru_com_dis[GTM_ARCH_CCM_SUPPORT_MAX_NUMBER];     ///< Enable/Disable ARU communication to all clusters, except the own.
#endif
    gtm_arch_mcs_aeim_cls_t mcs_aeim_cls[GTM_ARCH_CCM_SUPPORT_MAX_NUMBER];   ///< Enable/Disable MCS AEIM access in cluster.
    gtm_common_irq_mode_t   gtm_arch_irq_mode;                               ///< Configure ARCH/AEI interrupt mode.
    uint32_t                gtm_arch_irq_en;                                 ///< Enable/Disable ARCH/AEI interrupt factors.
    uint32_t                gtm_arch_eirq_en;                                ///< Enable/Disable ARCH/AEI interrupt factors as GTM error interrupt.
} gtm_arch_cfg_t;

/** GTM CMU configuration. */
typedef struct st_gtm_cmu_cfg                                                /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_cmu_gclk_t gtm_cmu_gclk;                                             ///< Configuration of global clock resolution generator.

    /* PRQA S 1710 ++ # Advisory D-4.5 */
    gtm_cmu_clk_res_t    gtm_cmu_clk_res_0;                                  ///< Configuration of clock resolution generator 0.
    gtm_cmu_clk_res_t    gtm_cmu_clk_res_1;                                  ///< Configuration of clock resolution generator 1.
    gtm_cmu_clk_res_t    gtm_cmu_clk_res_2;                                  ///< Configuration of clock resolution generator 2.
    gtm_cmu_clk_res_t    gtm_cmu_clk_res_3;                                  ///< Configuration of clock resolution generator 3.
    gtm_cmu_clk_res_t    gtm_cmu_clk_res_4;                                  ///< Configuration of clock resolution generator 4.
    gtm_cmu_clk_res_t    gtm_cmu_clk_res_5;                                  ///< Configuration of clock resolution generator 5.
    gtm_cmu_clk_res_67_t gtm_cmu_clk_res_6;                                  ///< Configuration of clock resolution generator 6.
    gtm_cmu_clk_res_67_t gtm_cmu_clk_res_7;                                  ///< Configuration of clock resolution generator 7.
    gtm_cmu_clk_res_8_t  gtm_cmu_clk_res_8;                                  ///< Configuration of clock resolution generator 8.

    /* PRQA S 1710 -- */
    gtm_cmu_eclk_t      gtm_cmu_eclk0;                                       ///< Configuration of external clock generator 0.
    gtm_cmu_eclk_t      gtm_cmu_eclk1;                                       ///< Configuration of external clock generator 1.
    gtm_cmu_eclk_t      gtm_cmu_eclk2;                                       ///< Configuration of external clock generator 2.
    gtm_cmu_fxclk_res_t gtm_cmu_fxclk_res;                                   ///< Configuration of fixed clock resolution generators.
} gtm_cmu_cfg_t;

/** GTM CCM configuration. */
typedef struct st_gtm_ccm_cfg                                                /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t            gtm_ccm_en;                                          ///< Enable clock signal for submodules.
    gtm_ccm_clk_src_t   gtm_ccm_clk_src[GTM_CCM_CLK_NUMBER];                 ///< Clock source signal selector.
    gtm_ccm_fxclk_src_t gtm_ccm_fxclk0_src;                                  ///< Fixed clock 0 source signal selector.
    gtm_common_param_t  tim_i_ext_cap_en;                                    ///< Enable/Disable forwarding of signal TIM_EXT_CAPTURE[x:x] of TIM[i] to MCS[i].
    gtm_common_param_t  tim_ip1_ext_cap_en;                                  ///< Enable/Disable forwarding of signal TIM_EXT_CAPTURE[x:x] of TIM[i+1] to MCS[i].
    gtm_ccm_arp_cfg_t   gtm_ccm_arp_configs[GTM_CCM_ARP_SUPPORT_MAX_NUMBER]; ///< ARP configurations array.
} gtm_ccm_cfg_t;

/** GTM TBU configuration. */
typedef struct st_gtm_tbu_cfg                                                /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_tbu_ch0_t  tbu_ch0;                                                  ///< Configuration for TBU channel 0.
    gtm_tbu_ch12_t tbu_ch1;                                                  ///< Configuration for TBU channel 1.
    gtm_tbu_ch12_t tbu_ch2;                                                  ///< Configuration for TBU channel 2.
#if (BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    gtm_tbu_ch3_t tbu_ch3;                                                   ///< Configuration for TBU channel 3.
#endif
} gtm_tbu_cfg_t;

/** GTM ARU configuration. */
typedef struct st_gtm_aru_cfg                                                             /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_aru_write_addr_t  gtm_aru_addr;                                                   ///< Define the ARU address used for transferring data.
    uint32_t              gtm_aru_data_h;                                                 ///< Upper ARU data word.
    uint32_t              gtm_aru_data_l;                                                 ///< Lower ARU data word.
    uint8_t               gtm_aru_caddr_end;                                              ///< Set end value of ARU caddr counter. The ARU round-trip counter aru_caddr runs from zero to caddr_end value.
    gtm_common_param_t    gtm_aru_dyn_ring_mode;                                          ///< Enable/Disable dynamic routing ring mode for both ARU_0 and ARU_1.
    gtm_aru_dyn_t         gtm_aru_dyn_cfg[GTM_ARU_INTERFACE_NUMBER];                      ///< Dynamic routing configuration for ARU interface.
    gtm_common_irq_mode_t gtm_aru_irq_mode;                                               ///< Configure ARU interrupt mode.
    uint32_t              gtm_aru_irq_en;                                                 ///< Enable/Disable ARU interrupt factors.
} gtm_aru_cfg_t;

/** GTM BRC configuration. */
typedef struct st_gtm_brc_cfg                                                             /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_brc_input_ch_cfg_t gtm_brc_input_ch_cfg[GTM_BRC_NUMBER_INPUT_CHANNEL];            ///< Configure BRC input channels.
    gtm_common_irq_mode_t  gtm_brc_irq_mode;                                              ///< Configure BRC interrupt mode.
    uint32_t               gtm_brc_irq_en;                                                ///< Enable/Disable BRC interrupt factors.
    uint32_t               gtm_brc_eirq_en;                                               ///< Enable/Disable BRC interrupt factors as GTM error interrupt.
} gtm_brc_cfg_t;

/** GTM MCFG configuration. */
typedef struct st_gtm_mcfg                                                                /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_mcfg_mem_t mem[GTM_MCFG_MCS_SUPPORT_MAX_NUMBER];                                  ///< Configure memory pages for MCS.
} gtm_mcfg_t;                                                                             /* PRQA S 1535 # Advisory R-2.3 */

/** GTM CMP configuration. */
typedef struct st_gtm_cmp_cfg                                                             /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t              gtm_cmp_abwc_en;                                                ///< Enable comparator channels in ABWC.
    uint32_t              gtm_cmp_tbwc_en;                                                ///< Enable comparator channels in TBWC.
    gtm_common_irq_mode_t gtm_cmp_irq_mode;                                               ///< Configure CMP interrupt mode.
    uint32_t              gtm_cmp_irq_en;                                                 ///< Enable/Disable CMP interrupt factors.
    uint32_t              gtm_cmp_eirq_en;                                                ///< Enable/Disable CMP interrupt factors as GTM error interrupt.
} gtm_cmp_cfg_t;

/** GTM extended configuration. */
typedef struct st_gtm_extended_cfg                                                        /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_arch_cfg_t gtm_arch_cfg;                                                          ///< ARCH/AEI configuration.
    gtm_cmu_cfg_t  gtm_cmu_cfg;                                                           ///< CMU configuration.
    gtm_ccm_cfg_t  gtm_ccm_cfg[BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE];                      ///< CCM configuration.
    gtm_tbu_cfg_t  gtm_tbu_cfg;                                                           ///< TBU configuration.
    gtm_aru_cfg_t  gtm_aru_cfg;                                                           ///< ARU configuration.
#if (BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE)
    gtm_brc_cfg_t gtm_brc_cfg;                                                            ///< BRC configuration.
#endif
#if (BSP_FEATURE_GTM_MCFG_NUMBER_INSTANCE)
    gtm_mcfg_t gtm_mcfg;                                                                  ///< MCFG configuration.
#endif
    gtm_cmp_cfg_t gtm_cmp_cfg;                                                            ///< CMP configuration.

#if (BSP_FEATURE_GTM_DMASEL_SUPPORT)
    gtm_ccm_dma_cfg_t gtm_ccm_dma_cfg[BSP_FEATURE_GTM_DMASEL_NUMBER][GTM_CCM_INTR_MAX_8]; ///< DMA selector for cluster 0 .. max
#endif
#if (BSP_FEATURE_GTM_DMASEL_SUPPORT)
    gtm_dma_com_sel_t gtm_dma_com_sel[GTM_DMA_TRIGGER_PER_CLS];                           ///< DMA common selector
#endif
#if (8U < BSP_FEATURE_GTM_DMASEL_NUMBER)
    gtm_ccm8_9_dma_sel_t gtm_ccm8_dma_sel[GTM_CCM_INTR_MAX_16];                           ///< DMA selector for cluster 8
    gtm_ccm8_9_dma_sel_t gtm_ccm9_dma_sel[GTM_CCM_INTR_MAX_16];                           ///< DMA selector for cluster 9
#endif
#if (BSP_FEATURE_DFA_IS_AVAILABLE)
    gtm_dfa_intr_sel_t gtm_dfa_intr_sel[GTM_DFA_INTR_NUMBER];
#endif

    gtm_adc_ch_sel_t gtm_adc_ch_sel[GTM_ADC_STORE_CH_SEL_NUMBER];                          ///< ADC stored data select
#if ((BSP_FEATURE_GTM_IP_GEN_4) && (BSP_FEATURE_GTM_ADCI_RDC3A_SUPPORT))
    gtm_adc_module_store_sel_t gtm_adc_module_store_sel[GTM_ADC_STORE_DATA_MODULE_NUMBER]; ///< ADC stored module select
    gtm_adc_ch_sel_rdc3a_t     gtm_adc_ch_sel_rdc3a;                                       ///< ADC stored module RCD3S select
#endif
#if ((BSP_FEATURE_GTM_IP_GEN_4) && (!BSP_FEATURE_GTM_ADCI_RDC3A_SUPPORT))
    gtm_adc_module_store_sel_t gtm_adc_module_store_sel;                                   ///< ADC stored module select
#endif
#if (BSP_FEATURE_GTM_ADCI_EMU3S_DFE_SUPPORT)
    gtm_adc_ch_sel_emu3s_t gtm_adc_ch_sel_emu3s[GTM_TWO];                                  ///< ADC stored module EMU3S select
#endif

#if (BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    uint32_t  gtm_dpll_intr_sel[GTM_DPLL_INTSEL_MAX_ENTRIES];                              ///< DPLL interrupt selection control register.
    IRQn_Type gtm_dpll_intr_irq[GTM_DPLL_INTSEL_MAX_ENTRIES];                              ///< DPLL IRQ.
    uint8_t   gtm_dpll_intr_ipl[GTM_DPLL_INTSEL_MAX_ENTRIES];                              ///< DPLL IRQ priority.
#endif  // (BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)

#if (BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t gtm_sub_intr_sel[GTM_INTSEL_MAX_ENTRIES];                                     ///< Sub-module interrupt selection control register.
    uint32_t gtm_sub_intr2_sel[GTM_INT2SEL_MAX_ENTRIES];                                   ///< Sub-module interrupt 2 selection control register.

    IRQn_Type gtm_sub_intr_irq[GTM_INTSEL_MAX_ENTRIES];                                    ///< Sub-module IRQ.
    uint8_t   gtm_sub_intr_ipl[GTM_INTSEL_MAX_ENTRIES];                                    ///< Sub-module IRQ priority.

    IRQn_Type gtm_sub_intr2_irq[GTM_INT2SEL_MAX_ENTRIES];                                  ///< Sub-module IRQ2.
    uint8_t   gtm_sub_intr2_ipl[GTM_INT2SEL_MAX_ENTRIES];                                  ///< Sub-module IRQ2 priority.
#else
    IRQn_Type gtm_sub_intr_irq[GTM_INTSEL_MAX_ENTRIES];                                    ///< Sub-module IRQ.
    uint8_t   gtm_sub_intr_ipl[GTM_INTSEL_MAX_ENTRIES];                                    ///< Sub-module IRQ priority.
#endif // (BSP_FEATURE_GTM_INTSEL_SUPPORT)

    IRQn_Type gtm_intr_irq[GTM_CORE_INTR_NUMBER];                                          ///< GTM core IRQ.
    uint8_t   gtm_intr_ipl[GTM_CORE_INTR_NUMBER];                                          ///< GTM core IRQ priority.
} gtm_extended_cfg_t;

/** Channel control block. DO NOT INITIALIZE.  Initialization occurs when Open is called */
typedef struct st_gtm_instance_ctrl                                                        /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t            open;                                                              ///< Whether or not channel is open
    const timer_cfg_t * p_cfg;                                                             ///< Pointer to initial configurations

    volatile R_GTM0_1_Type   * p_gtm0_1_reg;                                               ///< GTM wrapper register block.
    volatile R_GTM0_Type     * p_arch_reg;                                                 ///< ARCH register block.
    volatile R_GTM0_CMU_Type * p_cmu_reg;                                                  ///< CMU register block.
    volatile R_GTM0_CCM_Type * p_ccm_reg;                                                  ///< CCM register block.
    volatile R_GTM0_TBU_Type * p_tbu_reg;                                                  ///< TBU register block.
    volatile R_GTM0_ARU_Type * p_aru_reg;                                                  ///< ARU register block.
#if (BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE)
    volatile R_GTM0_BRC_Type * p_brc_reg;                                                  ///< BRC register block.
#endif
#if (BSP_FEATURE_GTM_MCFG_NUMBER_INSTANCE)
    volatile R_GTM0_MCFG_Type * p_mcfg_reg;                                                ///< MCFG register block.
#endif
#if (BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    volatile R_GTM0_DPLL_Type * p_dpll_reg;                                                ///< DPLL register block
#endif
    volatile R_GTM0_ICM_Type * p_icm_reg;                                                  ///< ICM register block.
    volatile R_GTM0_CMP_Type * p_cmp_reg;                                                  ///< CMP register block.
    volatile R_GTM0_MON_Type * p_mon_reg;                                                  ///< MON register block.

    uint32_t period;                                                                       ///< Current timer period (counts)
    void (* p_callback)(timer_callback_args_t * p_arg);                                    ///< Pointer to callback
    timer_callback_args_t * p_callback_memory;                                             ///< Pointer to pre-allocated callback argument
    void const            * p_context;                                                     ///< Pointer to context to be passed into callback function
} gtm_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_timer_on_gtm;

/**
 * Frequencies of the CMU clock resolution generators, calculated by the GTM common driver.
 * Valid only while the GTM common driver is open.
 */
extern uint32_t gp_gtm_cmu_freq[GTM_CMU_FREQ_NUMBER];

/**
 * Frequencies of the per-cluster CCM clock signals, resolved by the GTM common driver from each cluster's configured clock source.
 * Valid only while the GTM common driver is open.
 */
extern uint32_t gp_gtm_ccm_clk_freq[BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE][GTM_CCM_CLK_NUMBER];     /* PRQA S 1510 # DP_MSR_R-1.3_UC1 */
extern uint32_t gp_gtm_ccm_fxclk_freq[BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE][GTM_CCM_FXCLK_NUMBER]; /* PRQA S 1510 # DP_MSR_R-1.3_UC1 */

/** @endcond */

/***********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t R_GTM_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_GTM_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period_counts);
fsp_err_t R_GTM_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_GTM_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                uint32_t const              compare_match_value,
                                timer_compare_match_t const match_channel);
fsp_err_t R_GTM_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_GTM_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_GTM_CallbackSet(timer_ctrl_t * const          p_ctrl,
                            void (                      * p_callback)(timer_callback_args_t * p_args),
                            void * const                  p_context,
                            timer_callback_args_t * const p_callback_memory);
fsp_err_t R_GTM_Close(timer_ctrl_t * const p_ctrl);

fsp_err_t R_GTM_CommonInfoGet(timer_ctrl_t * const p_ctrl, gtm_info_t * const p_info);
fsp_err_t R_GTM_CommonStatusGet(timer_ctrl_t * const p_ctrl, gtm_status_t * const p_status);

fsp_err_t R_GTM_ARCH_ClsClkConfigure(timer_ctrl_t * const p_ctrl, uint8_t cluster, gtm_arch_cls_clk_div_t cls_clk_cfg);

#if (BSP_FEATURE_GTM_IP_GEN_4)
fsp_err_t R_GTM_ARCH_AruComConfigure(timer_ctrl_t * const p_ctrl, uint8_t cluster, gtm_arch_aru_com_dis_t aru_com_dis); /* PRQA S 1753 # DP_MSR_R-8.6_UC1 */

#endif
fsp_err_t R_GTM_ARCH_McsAemConfigure(timer_ctrl_t * const    p_ctrl,
                                     uint8_t                 mcs_instance,
                                     gtm_arch_mcs_aeim_cls_t mcs_aeim_cls);
fsp_err_t R_GTM_ARCH_PsdIrqGenerate(timer_ctrl_t * const p_ctrl, gtm_arch_intr_src_t intr_source);
fsp_err_t R_GTM_ARCH_IrqClear(timer_ctrl_t * const p_ctrl, gtm_arch_intr_src_t intr_source);
fsp_err_t R_GTM_ARCH_StatusGet(timer_ctrl_t * const p_ctrl, gtm_arch_status_t * const p_arch_status);

fsp_err_t R_GTM_CMU_StatusGet(timer_ctrl_t * const p_ctrl, gtm_cmu_status_t * const p_cmu_status);

fsp_err_t R_GTM_CCM_ClkSubEnable(timer_ctrl_t * const p_ctrl, uint8_t cluster, gtm_ccm_en_t clk_sub);
fsp_err_t R_GTM_CCM_ClkSubDisable(timer_ctrl_t * const p_ctrl, uint8_t cluster, gtm_ccm_en_t clk_sub);
fsp_err_t R_GTM_CCM_StatusGet(timer_ctrl_t * const p_ctrl, gtm_ccm_status_t * const p_ccm_status);

fsp_err_t R_GTM_TBU_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TBU_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_TBU_ConfigureStart(timer_ctrl_t * const p_ctrl, gtm_tbu_cfg_t * p_tbu_cfg);
fsp_err_t R_GTM_TBU_StatusGet(timer_ctrl_t * const p_ctrl, gtm_tbu_status_t * const p_tbu_status);

fsp_err_t R_GTM_ARU_ReadData(timer_ctrl_t * const p_ctrl, gtm_aru_write_addr_t address);
fsp_err_t R_GTM_ARU_WriteData(timer_ctrl_t * const p_ctrl, uint32_t data_high, uint32_t data_low);
fsp_err_t R_GTM_ARU_DbgAddrSet(timer_ctrl_t * const p_ctrl, uint8_t dbg_channel, gtm_aru_write_addr_t address);
fsp_err_t R_GTM_ARU_CounterReset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_ARU_DynConfigure(timer_ctrl_t * const p_ctrl, uint8_t aru_interface, gtm_aru_dyn_t * p_aru_dyn_cfg);
fsp_err_t R_GTM_ARU_PsdIrqGenerate(timer_ctrl_t * const p_ctrl, gtm_aru_intr_src_t intr_source);
fsp_err_t R_GTM_ARU_IrqClear(timer_ctrl_t * const p_ctrl, gtm_aru_intr_src_t intr_source);
fsp_err_t R_GTM_ARU_StatusGet(timer_ctrl_t * const p_ctrl, gtm_aru_status_t * const p_aru_status);

#if (BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE)
fsp_err_t R_GTM_BRC_InputChannelDisable(timer_ctrl_t * const p_ctrl, gtm_brc_channel_t channel);   /* PRQA S 1753 # DP_MSR_R-8.6_UC1 */
fsp_err_t R_GTM_BRC_InputChannelConfigure(timer_ctrl_t * const     p_ctrl,                         /* PRQA S 1753 # DP_MSR_R-8.6_UC1 */
                                          gtm_brc_channel_t        channel,
                                          gtm_brc_input_ch_cfg_t * p_brc_input_ch_cfg);
fsp_err_t R_GTM_BRC_TrashBinEnable(timer_ctrl_t * const  p_ctrl,                                   /* PRQA S 1753 # DP_MSR_R-8.6_UC1 */
                                   gtm_brc_channel_t     channel,
                                   gtm_brc_en_trashbin_t trashbin_en);
fsp_err_t R_GTM_BRC_PsdIrqGenerate(timer_ctrl_t * const p_ctrl, gtm_brc_intr_src_t intr_source);   /* PRQA S 1753 # DP_MSR_R-8.6_UC1 */
fsp_err_t R_GTM_BRC_IrqClear(timer_ctrl_t * const p_ctrl, gtm_brc_intr_src_t intr_source);         /* PRQA S 1753 # DP_MSR_R-8.6_UC1 */
fsp_err_t R_GTM_BRC_StatusGet(timer_ctrl_t * const p_ctrl, gtm_brc_status_t * const p_brc_status); /* PRQA S 1753 # DP_MSR_R-8.6_UC1 */

#endif                                                                                             // (BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE)

fsp_err_t R_GTM_CMP_ChannelEndis(timer_ctrl_t * const p_ctrl, gtm_cmp_channel_t channel, gtm_common_param_t endis);
fsp_err_t R_GTM_CMP_PsdIrqGenerate(timer_ctrl_t * const p_ctrl, gtm_cmp_intr_src_t intr_source);
fsp_err_t R_GTM_CMP_IrqClear(timer_ctrl_t * const p_ctrl, gtm_cmp_intr_src_t intr_source);
fsp_err_t R_GTM_CMP_StatusGet(timer_ctrl_t * const p_ctrl, gtm_cmp_status_t * const p_cmp_status);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file */
FSP_FOOTER

#endif                                 /* R_GTM_H */

/*******************************************************************************************************************//**
 * @} (end defgroup GTM)
 **********************************************************************************************************************/
