/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_gtm.h"                     /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

#if ((0U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED))
 #include "r_gtm_tim.h"
#endif                                 /* ((0U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

#if ((0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) && (1U == GTM_TOM_TDTM_INSTANCE_USED))
 #include "r_gtm_tom.h"
#endif                                 /* ((0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) && (1U == GTM_TOM_TDTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

#if ((0U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED))
 #include "r_gtm_atom.h"
#endif                                 /* ((0U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

#if ((0U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #include "r_gtm_mcs.h"

#endif                                 /* ((0U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

#if ((0U < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE) && (1U == GTM_SPE_INSTANCE_USED))
 #include "r_gtm_spe.h"

#endif                                 /* ((0U < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE) && (1U == GTM_SPE_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

#if ((0U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE) && (1U == GTM_PSM_INSTANCE_USED))
 #include "r_gtm_psm.h"

#endif                                 /* ((0U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE) && (1U == GTM_PSM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

#if ((0U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED))
 #include "r_gtm_tio.h"

#endif                                 /* ((0U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

#if ((0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE) && (1U == GTM_DPLL_MAP_INSTANCE_USED))
 #include "r_gtm_dpll.h"

#endif                                 /* ((0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE) && (1U == GTM_DPLL_MAP_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Exported global variables (to be accessed by other files)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void      gtm_common_open(gtm_instance_ctrl_t * const p_instance_ctrl);
static void      gtm_common_close(gtm_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t gtm_hw_init(gtm_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t gtm_arch_init(gtm_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t gtm_cmu_init(gtm_instance_ctrl_t * const p_instance_ctrl);
static void      gtm_cmu_freq_calculate(gtm_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t gtm_ccm_init(gtm_instance_ctrl_t * const p_instance_ctrl);
static void      gtm_ccm_freq_calculate(gtm_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t gtm_tbu_init(gtm_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t gtm_aru_init(gtm_instance_ctrl_t * const p_instance_ctrl);

#if (0U < BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE)
static fsp_err_t gtm_brc_init(gtm_instance_ctrl_t * const p_instance_ctrl);

#endif

#if (0U < BSP_FEATURE_GTM_MCFG_NUMBER_INSTANCE)
static fsp_err_t gtm_mcfg_init(gtm_instance_ctrl_t * const p_instance_ctrl);

#endif

static fsp_err_t gtm_cmp_init(gtm_instance_ctrl_t * const p_instance_ctrl);

static void gtm_wrapper_init(gtm_instance_ctrl_t * const p_instance_ctrl);

static fsp_err_t gtm_ccm_arp_init(gtm_instance_ctrl_t * const p_instance_ctrl, uint8_t cluster, uint8_t arp);

static void gtm_irq_init(gtm_instance_ctrl_t * const p_instance_ctrl);
static void gtm_irq_deinit(gtm_instance_ctrl_t * const p_instance_ctrl);

static uint32_t gtm_cmu_primary_clock_freq_get(gtm_instance_ctrl_t * const p_instance_ctrl);
static uint32_t gtm_cmu_gclk_freq_get(gtm_instance_ctrl_t * const p_instance_ctrl);
static uint32_t gtm_cmu_clk_freq_get(gtm_instance_ctrl_t * const p_instance_ctrl, gtm_cmu_clk_res_type_t clk_num);
static uint32_t gtm_cmu_eclk_freq_get(gtm_instance_ctrl_t * const p_instance_ctrl, gtm_cmu_eclk_res_type_t eclk_num);

#if (0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE)
static uint32_t gtm_cmu_fxclk_freq_get(gtm_instance_ctrl_t * const p_instance_ctrl, gtm_cmu_fxclk_res_type_t fxclk_num);

#endif

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

/* ISR for core IRQs. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr(void);                                                         /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/* ISR for err IRQ. */
BSP_INTERRUPT_ATTRIBUTE void gtm_err_int_isr(void);                                                     /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/* ISR for Interrupt Selection Control [0..9] for GTM submodules. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_0(void);                                                       /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_1(void);                                                       /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_2(void);                                                       /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_3(void);                                                       /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_4(void);                                                       /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_5(void);                                                       /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_6(void);                                                       /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_7(void);                                                       /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_8(void);                                                       /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_9(void);                                                       /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/* ISR for Interrupt 2 Selection Control [0..9] for GTM submodules. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_0(void);                                                      /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_1(void);                                                      /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_2(void);                                                      /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_3(void);                                                      /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_4(void);                                                      /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_5(void);                                                      /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_6(void);                                                      /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_7(void);                                                      /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_8(void);                                                      /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_9(void);                                                      /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/* ISR for Interrupt Selection for DPLL submodule. */
BSP_INTERRUPT_ATTRIBUTE void gtm_dpll_int_isr(void);                                                    /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/* ISR from submodules. */
#if ((0U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED))
extern void gtm_tim_int_isr(gtm_tim_instance_ctrl_t * p_instance_ctrl);                                 /* PRQA S 1513, 1753 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.6_UC1 */

#endif                                                                                                  /* ((0U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

#if ((0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) && (1U == GTM_TOM_TDTM_INSTANCE_USED))
extern void gtm_tom_int_isr(gtm_tom_instance_ctrl_t * p_ctrl);                                          /* PRQA S 1513, 1753 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.6_UC1 */

#endif                                                                                                  /* ((0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) && (1U == GTM_TOM_TDTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

#if ((0U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED))
extern void gtm_atom_int_isr(gtm_atom_instance_ctrl_t * p_instance_ctrl);                               /* PRQA S 1513, 1753 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.6_UC1 */

#endif                                                                                                  /* ((0U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

#if ((0U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
extern void gtm_mcs_int_isr(gtm_mcs_instance_ctrl_t * p_instance_ctrl, gtm_mcs_channel_t channel);      /* PRQA S 1513, 1753 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.6_UC1 */
extern void gtm_mcs_e_int_isr(gtm_mcs_instance_ctrl_t * p_instance_ctrl, gtm_mcs_channel_t channel);    /* PRQA S 1513, 1753 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.6_UC1 */
extern void gtm_mcs_s_int_isr(gtm_mcs_instance_ctrl_t * p_instance_ctrl, gtm_mcs_sint_t sint);          /* PRQA S 1513, 1753 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.6_UC1 */

#endif                                                                                                  /* ((0U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

#if ((0U < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE) && (1U == GTM_SPE_INSTANCE_USED))
extern void gtm_spe_int_isr(gtm_spe_instance_ctrl_t * p_instance_ctrl);                                 /* PRQA S 1513, 1753 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.6_UC1 */

#endif                                                                                                  /* ((0U < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE) && (1U == GTM_SPE_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

#if ((0U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE) && (1U == GTM_PSM_INSTANCE_USED))
extern void gtm_psm_int_isr(gtm_psm_instance_ctrl_t * p_instance_ctrl, gtm_psm_fifo_channel_t channel); /* PRQA S 1513, 1753 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.6_UC1 */

#endif                                                                                                  /* ((0U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE) && (1U == GTM_PSM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

#if ((0U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED))
extern void gtm_tio_int_isr(gtm_tio_instance_ctrl_t * p_instance_ctrl, gtm_tio_intr_type_t int_factor); /* PRQA S 1513, 1753 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.6_UC1 */

#endif                                                                                                  /* ((0U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

#if ((0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE) && (1U == GTM_DPLL_MAP_INSTANCE_USED))
extern void dpll_int_isr(gtm_dpll_instance_ctrl_t * p_instance_ctrl);                                   /* PRQA S 1513, 1753 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.6_UC1 */

#endif                                                                                                  /* ((0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE) && (1U == GTM_DPLL_MAP_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* Frequencies of the CMU clock resolution generators, calculated once in gtm_cmu_init.
 * See GTM_CMU_FREQ_*_OFFSET for the table layout.
 */
uint32_t gp_gtm_cmu_freq[GTM_CMU_FREQ_NUMBER];                                             /* PRQA S 1504 # Advisory R-8.7 */

/* Frequencies of the per-cluster CCM clock signals, resolved in gtm_ccm_init from the configured clock
 * source of each cluster and the corresponding entry of gp_gtm_cmu_freq.
 */
uint32_t gp_gtm_ccm_clk_freq[BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE][GTM_CCM_CLK_NUMBER];     /* PRQA S 1514, 1510 # Advisory R-8.7 & Advisory R-8.9, DP_MSR_R-1.3_UC1 */
uint32_t gp_gtm_ccm_fxclk_freq[BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE][GTM_CCM_FXCLK_NUMBER]; /* PRQA S 1514, 1510 # Advisory R-8.7 & Advisory R-8.9, DP_MSR_R-1.3_UC1 */

/** GTM Implementation of function pointers.  */
const timer_api_t g_timer_on_gtm =                                                         /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = R_GTM_Open,                                                         /* PRQA S 3635 # Advisory R-17.12 */
    .start           = R_GTM_Start,                                                        /* PRQA S 3635 # Advisory R-17.12 */
    .stop            = R_GTM_Stop,                                                         /* PRQA S 3635 # Advisory R-17.12 */
    .reset           = R_GTM_Reset,                                                        /* PRQA S 3635 # Advisory R-17.12 */
    .enable          = R_GTM_Enable,                                                       /* PRQA S 3635 # Advisory R-17.12 */
    .disable         = R_GTM_Disable,                                                      /* PRQA S 3635 # Advisory R-17.12 */
    .periodSet       = R_GTM_PeriodSet,                                                    /* PRQA S 3635 # Advisory R-17.12 */
    .dutyCycleSet    = R_GTM_DutyCycleSet,                                                 /* PRQA S 3635 # Advisory R-17.12 */
    .compareMatchSet = R_GTM_CompareMatchSet,                                              /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet         = R_GTM_InfoGet,                                                      /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet       = R_GTM_StatusGet,                                                    /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet     = R_GTM_CallbackSet,                                                  /* PRQA S 3635 # Advisory R-17.12 */
    .close           = R_GTM_Close                                                         /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Public functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initialize the GTM module instance.
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                      GTM has been initialized successful.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN             Driver is already open.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid input parameter.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Driver is not in condition to be configured.
 **********************************************************************************************************************/
fsp_err_t R_GTM_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;         /* PRQA S 0316 # Advisory R-11.5 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != (gtm_extended_cfg_t const *) p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(GTM_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    /* Initialize configuration structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Initialize base register and base address. */
    gtm_common_open(p_instance_ctrl);

    /* Configure all GTM infrastructural submodules. */
    err = gtm_hw_init(p_instance_ctrl);
    if (FSP_SUCCESS != err)
    {
        /* Roll back the partially applied configuration to leave the GTM in its reset state.
         * The original error is preserved and reported to the caller.
         */
        gtm_common_close(p_instance_ctrl);

        return err;
    }

    /* Set callback and context pointers */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;

    /* Mark initialization as done. */
    p_instance_ctrl->open = GTM_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_Start is not supported.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_Start (timer_ctrl_t * const p_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_Stop is not supported.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_Stop (timer_ctrl_t * const p_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * GTM global reset.
 * Implements @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                      GTM driver reset successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Driver is not in condition to be configured.
 **********************************************************************************************************************/
fsp_err_t R_GTM_Reset (timer_ctrl_t * const p_ctrl)                         /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;

#if (1U == BSP_FEATURE_GTM_IP_GEN_3)
    gtm_arch_cls_clk_div_t cls0_clk_div = (gtm_arch_cls_clk_div_t) (p_arch_reg->GTM0_CLS_CLK_CFG_b.CLS0_CLK_DIV); /* PRQA S 4342, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Checking for Errata GTM-IP-316:
     * SW Reset not functional if cluster 0 is disabled.
     */
    if (GTM_ARCH_CLS_CLK_DIV_DISABLED == cls0_clk_div)
    {
        err = FSP_ERR_INVALID_HW_CONDITION;

        return err;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                                        // (BSP_FEATURE_GTM_IP_GEN_3)

    /* Disable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Initiate reset for all GTM submodules. */
    p_arch_reg->GTM0_RST_b.RST = (uint32_t) GTM_ENABLE;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_ENABLE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_Enable is not supported.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_Disable is not supported.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_PeriodSet is not supported.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period_counts) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(period_counts);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_DutyCycleSet is not supported.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(duty_cycle_counts);
    FSP_PARAMETER_NOT_USED(pin);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_CompareMatchSet is not supported.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_CompareMatchSet (timer_ctrl_t * const        p_ctrl, /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                 uint32_t const              compare_match_value,
                                 timer_compare_match_t const match_channel)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(compare_match_value);
    FSP_PARAMETER_NOT_USED(match_channel);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_InfoGet is not supported.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_info);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_GTM_StatusGet is not supported.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_GTM_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_status);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref timer_api_t::callbackSet.
 *
 * @retval FSP_SUCCESS                      Callback updated successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_CallbackSet (timer_ctrl_t * const          p_ctrl,    /* PRQA S 1505 # Advisory R-8.7 */
                             void (                      * p_callback)(timer_callback_args_t * p_args),
                             void * const                  p_context, /* PRQA S 3673 # Advisory R-8.13 */
                             timer_callback_args_t * const p_callback_memory)
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context. */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return err;
}

/*******************************************************************************************************************//**
 * Stops counter, disables interrupts, disables output pins, and clears internal driver data.
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                      GTM is closed successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Driver is not in condition to be configured.
 **********************************************************************************************************************/
fsp_err_t R_GTM_Close (timer_ctrl_t * const p_ctrl)                         /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

#if (1U == BSP_FEATURE_GTM_IP_GEN_3)

    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;                                              /* PRQA S 3678 # Advisory R-8.13 */

    gtm_arch_cls_clk_div_t cls0_clk_div = (gtm_arch_cls_clk_div_t) (p_arch_reg->GTM0_CLS_CLK_CFG_b.CLS0_CLK_DIV); /* PRQA S 4342, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Checking for Errata GTM-IP-316:
     * SW Reset not functional if cluster 0 is disabled.
     */
    if (GTM_ARCH_CLS_CLK_DIV_DISABLED == cls0_clk_div)
    {
        err = FSP_ERR_INVALID_HW_CONDITION;

        return err;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 // (BSP_FEATURE_GTM_IP_GEN_3)

    /* De-initialize the GTM hardware. */
    gtm_common_close(p_instance_ctrl);

    /* Mark de-initialization as done. */
    p_instance_ctrl->open = (uint32_t) GTM_DISABLE;

    return err;
}

/*******************************************************************************************************************//**
 * Collect GTM information about ARCH/AEI, CMU, CCM, TBU, ARU, BRC.
 *
 * @retval FSP_SUCCESS                      GTM information is collected and stored in p_info successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_CommonInfoGet (timer_ctrl_t * const p_ctrl, gtm_info_t * const p_info) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;            /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_info);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;   /* PRQA S 3678 # Advisory R-8.13 */

    /* Save the CCU register block. */
    volatile R_GTM0_CMU_Type * p_cmu_reg = p_instance_ctrl->p_cmu_reg; /* PRQA S 3678 # Advisory R-8.13 */

    /* Save the CCM register block. */
    volatile R_GTM0_CCM_Type * p_ccm_reg = p_instance_ctrl->p_ccm_reg; /* PRQA S 3678 # Advisory R-8.13 */

    /* Save the TBU register block. */
    volatile R_GTM0_TBU_Type * p_tbu_reg = p_instance_ctrl->p_tbu_reg; /* PRQA S 3678 # Advisory R-8.13 */

    /* Save the ARU register block. */
    volatile R_GTM0_ARU_Type * p_aru_reg = p_instance_ctrl->p_aru_reg; /* PRQA S 3678 # Advisory R-8.13 */

#if (0U < BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE)

    /* Save the BRC register block. */
    volatile R_GTM0_BRC_Type * p_brc_reg = p_instance_ctrl->p_brc_reg; /* PRQA S 3678 # Advisory R-8.13 */
#endif

    /* GTM ARCH information. */

    /* Get AEI timeout mode and value. */
    p_info->gtm_arch_info.to_mode = (gtm_arch_to_mode_t) (p_arch_reg->GTM0_CTRL_b.TO_MODE);      /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_info->gtm_arch_info.to_val  = (uint8_t) (p_arch_reg->GTM0_CTRL_b.TO_VAL);                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get AEI bridge operation mode. */
    p_info->gtm_arch_info.brg_mode = (gtm_arch_brg_mode_t) (p_arch_reg->BRIDGE_MODE_b.BRG_MODE); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    /* Get cluster clock, ARU communication and MCS AEIM access. */
    for (uint8_t cluster = 0U; cluster < GTM_ARCH_CCM_SUPPORT_MAX_NUMBER; cluster++)
    {
        uint32_t const cls_clk_div_val = (p_arch_reg->GTM0_CLS_CLK_CFG >> (cluster * 2U)) & GTM_MASK_2BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_info->gtm_arch_info.cls_clk_div[cluster] = (gtm_arch_cls_clk_div_t) cls_clk_div_val;             /* PRQA S 4342 # Advisory R-10.5 */
#if (1U == BSP_FEATURE_GTM_IP_GEN_4)
        uint32_t const aru_com_dis_val = p_arch_reg->GTM0_ARU_COM_DIS >> cluster;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_info->gtm_arch_info.aru_com_dis[cluster] = (gtm_arch_aru_com_dis_t) aru_com_dis_val;             /* PRQA S 4342 # Advisory R-10.5 */
#endif
        uint32_t const mcs_aeim_cls_val = (p_arch_reg->MCS_AEM_DIS >> (cluster * 2U)) & GTM_MASK_2BIT;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_info->gtm_arch_info.mcs_aeim_cls[cluster] = (gtm_arch_mcs_aeim_cls_t) mcs_aeim_cls_val;          /* PRQA S 4342 # Advisory R-10.5 */
    }

    /* GTM CMU information. */

    /* Get num and den of global clock. */
    p_info->gtm_cmu_info.gclk_num = p_cmu_reg->CMU_GCLK_NUM;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_info->gtm_cmu_info.gclk_den = p_cmu_reg->CMU_GCLK_DEN;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get num and den of external clock resolution generators. */
    p_info->gtm_cmu_info.eclk0_num = p_cmu_reg->CMU_ECLK_0_NUM; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_info->gtm_cmu_info.eclk0_den = p_cmu_reg->CMU_ECLK_0_DEN; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_info->gtm_cmu_info.eclk1_num = p_cmu_reg->CMU_ECLK_1_NUM; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_info->gtm_cmu_info.eclk1_den = p_cmu_reg->CMU_ECLK_1_DEN; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_info->gtm_cmu_info.eclk2_num = p_cmu_reg->CMU_ECLK_2_NUM; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_info->gtm_cmu_info.eclk2_den = p_cmu_reg->CMU_ECLK_2_DEN; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get input source for clock resolution generators 0..7. */
    for (uint8_t clk_n = 0U; clk_n < GTM_CMU_CLK_NUMBER; clk_n++)
    {
        uint32_t const clk_ext_div_val = (p_cmu_reg->CMU_CLK_CTRL >> clk_n) & GTM_MASK_1BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_info->gtm_cmu_info.clk_ext_div[clk_n] = (gtm_cmu_clk_ext_div_t) clk_ext_div_val;   /* PRQA S 4342 # Advisory R-10.5 */
    }

    /* Get input source for clock resolution generator 8. */
    uint32_t const clk_ext_div_8_val = (p_cmu_reg->CMU_CLK_CTRL >> 8U) & GTM_MASK_1BIT;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_info->gtm_cmu_info.clk_ext_div_8 = (gtm_cmu_clk_ext_div_8_t) clk_ext_div_8_val;        /* PRQA S 4342 # Advisory R-10.5 */

    /* Get count value for clock resolution generators 0..5. */
    for (uint8_t clk_n = 0U; clk_n < (GTM_CMU_CLK_NUMBER - 2U); clk_n++)
    {
        p_info->gtm_cmu_info.clk_cnt[clk_n] = p_cmu_reg->CMU_CLK_X_CTRL_b[clk_n].CLK_CNT;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Get count value for clock resolution generator 6. */
    p_info->gtm_cmu_info.clk_cnt[GTM_CMU_CLK_RES_6] = p_cmu_reg->CMU_CLK_6_CTRL_b.CLK_CNT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get count value for clock resolution generator 7. */
    p_info->gtm_cmu_info.clk_cnt[GTM_CMU_CLK_RES_7] = p_cmu_reg->CMU_CLK_7_CTRL_b.CLK_CNT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE)

    /* Get input source for fixed clock resolution generator. */
    p_info->gtm_cmu_info.fxclk_sel = (gtm_cmu_fxclk_sel_t) p_cmu_reg->CMU_FXCLK_CTRL_b.FXCLK_SEL; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
#endif

    /* Get global clock frequency. */
    p_info->gtm_cmu_info.gclk_freq = gp_gtm_cmu_freq[GTM_CMU_FREQ_GCLK_OFFSET];

    /* Get external clock frequency. */
    for (uint8_t eclk_n = 0U; eclk_n < GTM_CMU_ECLK_NUMBER; eclk_n++)
    {
        p_info->gtm_cmu_info.eclk_freq[eclk_n] = gp_gtm_cmu_freq[GTM_CMU_FREQ_ECLK_OFFSET + eclk_n];
    }

    /* Get clock frequency 0..7. */
    for (uint8_t clk_n = 0U; clk_n < GTM_CMU_CLK_NUMBER; clk_n++)
    {
        p_info->gtm_cmu_info.clk_freq[clk_n] = gp_gtm_cmu_freq[GTM_CMU_FREQ_CLK_OFFSET + clk_n];
    }

    /* Get clock frequency 8. */
    p_info->gtm_cmu_info.clk8_freq = gp_gtm_cmu_freq[GTM_CMU_FREQ_CLK_OFFSET + (uint32_t) GTM_CMU_CLK_RES_8];

#if (0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE)

    /* Get fixed clock frequency. */
    for (uint8_t fxclk_n = 0U; fxclk_n < GTM_CMU_FXCLK_NUMBER; fxclk_n++)
    {
        p_info->gtm_cmu_info.fxclk_freq[fxclk_n] = gp_gtm_cmu_freq[GTM_CMU_FREQ_FXCLK_OFFSET + fxclk_n];
    }
#endif

    /* GTM CCM information. */

    /* Loop all existed CCM. */
    for (uint8_t cluster = 0U; cluster < BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE; cluster++)
    {
        /* Save the CCM cluster register block. */
        volatile R_GTM0_CCM_CCM_CLS_Type * p_ccm_cls_reg = &p_ccm_reg->CCM_CLS[cluster];                             /* PRQA S 3678 # Advisory R-8.13 */

        /* Get cluster clock divider of current cluster. */
        p_info->gtm_ccm_info[cluster].cls_clk_div = (gtm_arch_cls_clk_div_t) (p_ccm_cls_reg->CCM_CFG_b.CLS_CLK_DIV); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* Get configuration of forwarding signal TIM_EXT_CAPTURE. */
        for (uint8_t channel = 0U; channel < GTM_CCM_TIM_CHANNEL_NUMBER; channel++)
        {
            uint32_t const tim_i_ext_cap_en_val = (p_ccm_cls_reg->CCM_EXT_CAP_EN >> channel) & GTM_MASK_1BIT;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_info->gtm_ccm_info[cluster].tim_i_ext_cap_en[channel] = (gtm_common_param_t) tim_i_ext_cap_en_val;       /* PRQA S 4342 # Advisory R-10.5 */
            uint32_t const tim_ip1_ext_cap_en_val = (p_ccm_cls_reg->CCM_EXT_CAP_EN >> (channel + 8U)) & GTM_MASK_1BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_info->gtm_ccm_info[cluster].tim_ip1_ext_cap_en[channel] = (gtm_common_param_t) tim_ip1_ext_cap_en_val;   /* PRQA S 4342 # Advisory R-10.5 */
        }

        /* Get clock source signal 0..7. */
        for (uint8_t clk_n = 0U; clk_n < GTM_CCM_CLK_NUMBER; clk_n++)
        {
            uint32_t const clk_src_val = (p_ccm_cls_reg->CCM_CMU_CLK_CFG >> (clk_n * 4U)) & GTM_MASK_2BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_info->gtm_ccm_info[cluster].clk_src[clk_n] = (gtm_ccm_clk_src_t) clk_src_val;                /* PRQA S 4342 # Advisory R-10.5 */
        }

        /* Get fixed clock 0 source signal. */
        p_info->gtm_ccm_info[cluster].fxclk0_src =
            (gtm_ccm_fxclk_src_t) (p_ccm_cls_reg->CCM_CMU_FXCLK_CFG_b.FXCLK0_SRC); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    }

    /* GTM TBU information. */

    /* Get TBU channel 0 information. */
    p_info->gtm_tbu_info.ch0_clk_src = (gtm_tbu_ch_clk_src_t) (p_tbu_reg->TBU_CH0_CTRL_b.CH_CLK_SRC); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_info->gtm_tbu_info.low_res     = (gtm_tbu_low_res_t) (p_tbu_reg->TBU_CH0_CTRL_b.LOW_RES);       /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    /* Get TBU channel 1 information. */
    p_info->gtm_tbu_info.ch1_clk_src = (gtm_tbu_ch_clk_src_t) (p_tbu_reg->TBU_CH1_CTRL_b.CH_CLK_SRC); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_info->gtm_tbu_info.ch1_mode    = (gtm_tbu_ch_mode_t) (p_tbu_reg->TBU_CH1_CTRL_b.CH_MODE);       /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    /* Get TBU channel 2 information. */
    p_info->gtm_tbu_info.ch2_clk_src = (gtm_tbu_ch_clk_src_t) (p_tbu_reg->TBU_CH2_CTRL_b.CH_CLK_SRC); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_info->gtm_tbu_info.ch2_mode    = (gtm_tbu_ch_mode_t) (p_tbu_reg->TBU_CH2_CTRL_b.CH_MODE);       /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

#if (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)

    /* Get TBU channel 3 information. */
    p_info->gtm_tbu_info.ch3_modulo    = (gtm_tbu_use_ch2_t) (p_tbu_reg->TBU_CH3_CTRL_b.USE_CH2); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_info->gtm_tbu_info.ch3_base_mark = p_tbu_reg->TBU_CH3_BASE_MARK;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_info->gtm_tbu_info.ch3_mode      = (gtm_tbu_ch_mode_t) (p_tbu_reg->TBU_CH3_CTRL_b.CH_MODE); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
#endif

    /* GTM ARU information. */

    /* Get ARU caddr counter end value. */
    p_info->gtm_aru_info.caddr_end = (uint8_t) (p_aru_reg->ARU_CADDR_END_b.CADDR_END);                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get ARU dynamic routing ring mode. */
    p_info->gtm_aru_info.dyn_ring_mode = (gtm_common_param_t) (p_aru_reg->ARU_CTRL_b.ARU_DYN_RING_MODE); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    /* Loop all ARU dynamic routing interfaces and collect the configuration information. */
    for (uint8_t interface = 0U; interface < GTM_ARU_INTERFACE_NUMBER; interface++)
    {
        /* ARU interface enable. */
        uint32_t const dyn_en_val = (p_aru_reg->ARU_CTRL >> (interface * 2U)) & GTM_MASK_2BIT;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_info->gtm_aru_info.dyn_cfg[interface].dyn_en = (gtm_aru_dyn_en_t) dyn_en_val;                            /* PRQA S 4342 # Advisory R-10.5 */

        /* DYN_ROUTE reload. */
        p_info->gtm_aru_info.dyn_cfg[interface].dyn_aru_update_en =
            (gtm_common_param_t) (p_aru_reg->ARU_DYN_CTRL_b[interface].DYN_ARU_UPDATE_EN);                         /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* DYN_ROUTE swap. */
        p_info->gtm_aru_info.dyn_cfg[interface].dyn_route_swap =
            (gtm_common_param_t) (p_aru_reg->ARU_DYN_CTRL_b[interface].DYN_ROUTE_SWAP);                            /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* ARU read address to reload DYN_ROUTE. */
        p_info->gtm_aru_info.dyn_cfg[interface].dyn_aru_raddr =
            (gtm_aru_write_addr_t) (p_aru_reg->ARU_DYN_RDADDR[interface]);                                         /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* ARU master ID. */
        for (uint8_t idx = 0U; idx < GTM_ARU_MASTER_ID_NUMBER; idx++)                                              /* PRQA S 1710 # Advisory D-4.5 */
        {
            if (3U > idx)
            {
                uint32_t const dyn_read_id_val = (p_aru_reg->ARU_DYN_ROUTE_LOW[interface] >> (idx * 8U)) &         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                 GTM_MASK_8BIT;
                p_info->gtm_aru_info.dyn_cfg[interface].dyn_read_id[idx] = (gtm_aru_master_id_t) dyn_read_id_val;  /* PRQA S 4342 # Advisory R-10.5 */
                uint32_t const dyn_read_id_sr_val = (p_aru_reg->ARU_DYN_ROUTE_SR_LOW[interface] >> (idx * 8U)) &   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                    GTM_MASK_8BIT;
                p_info->gtm_aru_info.dyn_cfg[interface].dyn_read_id_sr[idx] =
                    (gtm_aru_master_id_t) dyn_read_id_sr_val;                                                      /* PRQA S 4342 # Advisory R-10.5 */
            }
            else
            {
                uint32_t const dyn_read_id_val = (p_aru_reg->ARU_DYN_ROUTE_HIGH[interface] >> ((idx - 3U) * 8U)) & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                 GTM_MASK_8BIT;
                p_info->gtm_aru_info.dyn_cfg[interface].dyn_read_id[idx] = (gtm_aru_master_id_t) dyn_read_id_val;  /* PRQA S 4342 # Advisory R-10.5 */
                uint32_t const dyn_read_id_sr_val =
                    (p_aru_reg->ARU_DYN_ROUTE_SR_HIGH[interface] >> ((idx - 3U) * 8U)) &                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    GTM_MASK_8BIT;
                p_info->gtm_aru_info.dyn_cfg[interface].dyn_read_id_sr[idx] =
                    (gtm_aru_master_id_t) dyn_read_id_sr_val;                                                      /* PRQA S 4342 # Advisory R-10.5 */
            }
        }

        /* DYN_ROUTE update clock wait. */
        p_info->gtm_aru_info.dyn_cfg[interface].dyn_clk_wait =
            (uint8_t) ((p_aru_reg->ARU_DYN_ROUTE_HIGH[interface] >> GTM_ARU_DYN_CLK_WAIT_BIT_POS) & GTM_MASK_4BIT);    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_info->gtm_aru_info.dyn_cfg[interface].dyn_clk_wait_sr =
            (uint8_t) ((p_aru_reg->ARU_DYN_ROUTE_SR_HIGH[interface] >> GTM_ARU_DYN_CLK_WAIT_BIT_POS) & GTM_MASK_4BIT); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* DYN_ROUTE enable update from shadow registers. */
        uint32_t const dyn_update_en_sr_val =
            (p_aru_reg->ARU_DYN_ROUTE_SR_HIGH[interface] >> GTM_ARU_DYN_UPDATE_EN_BIT_POS) & GTM_MASK_1BIT;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_info->gtm_aru_info.dyn_cfg[interface].dyn_update_en_sr = (gtm_common_param_t) dyn_update_en_sr_val;          /* PRQA S 4342 # Advisory R-10.5 */
    }

#if (0U < BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE)

    /* GTM BRC information. */

    /* Loop all BRC input channels and collect the configuration information. */
    for (uint8_t channel = 0U; channel < GTM_BRC_NUMBER_INPUT_CHANNEL; channel++)
    {
        /* Get source ARU address. */
        p_info->gtm_brc_info[channel].addr = (gtm_aru_write_addr_t) (p_brc_reg->CH[channel].BRC_SRC_ADDR_b.ADDR);       /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* Get operation mode. */
        p_info->gtm_brc_info[channel].brc_mode = (gtm_brc_brc_mode_t) (p_brc_reg->CH[channel].BRC_SRC_ADDR_b.BRC_MODE); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* Get trash bin functionality. */
        p_info->gtm_brc_info[channel].en_trashbin =
            (gtm_brc_en_trashbin_t) (p_brc_reg->CH[channel].BRC_SRC_DEST_b.EN_TRASHBIN);                                /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* Get enabled destination addresses for BRC input channel. */
        for (uint8_t dest = 0U; dest < GTM_BRC_NUMBER_OUTPUT_CHANNEL; dest++)
        {
            uint32_t const en_dest_val = (p_brc_reg->CH[channel].BRC_SRC_DEST >> dest) & GTM_MASK_1BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_info->gtm_brc_info[channel].en_dest[dest] = (gtm_common_param_t) en_dest_val;             /* PRQA S 4342 # Advisory R-10.5 */
        }
    }
#endif                                                                                                  /* (0U < BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

    return err;
}

/*******************************************************************************************************************//**
 * Retrieve the current status of ICM and MON and store them in p_status.
 *
 * @retval FSP_SUCCESS                      Current status provided in p_status.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_CommonStatusGet (timer_ctrl_t * const p_ctrl, gtm_status_t * const p_status) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                  /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the ICM register block. */
    volatile R_GTM0_ICM_Type * p_icm_reg = p_instance_ctrl->p_icm_reg; /* PRQA S 3678 # Advisory R-8.13 */

    /* Save the MON register block. */
    volatile R_GTM0_MON_Type * p_mon_reg = p_instance_ctrl->p_mon_reg; /* PRQA S 3678 # Advisory R-8.13 */

    /* Retrieve the CMU clock activities 0..7.*/
    for (uint8_t clk_n = 0U; clk_n < GTM_CMU_CLK_NUMBER; clk_n++)
    {
        uint32_t const act_cmu_val = (p_mon_reg->GTM0_MON_STATUS >> clk_n) & GTM_MASK_1BIT;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_status->act_cmu[clk_n] = (gtm_mon_act_status_t) act_cmu_val;                                      /* PRQA S 4342 # Advisory R-10.5 */
    }

    /* Retrieve the CMU clock activity 8. */
    uint32_t const act_cmu8_val = (p_mon_reg->GTM0_MON_STATUS >> GTM_MON_ACT_CMU8_BIT_POS) & GTM_MASK_1BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->act_cmu8 = (gtm_mon_act_status_t) act_cmu8_val;                                               /* PRQA S 4342 # Advisory R-10.5 */

    /* Retrieve the CMU fixed clock activities 0..4. */
    for (uint8_t clk_n = 0U; clk_n < GTM_CMU_FXCLK_NUMBER; clk_n++)
    {
        uint32_t const act_cmufx_val = (p_mon_reg->GTM0_MON_STATUS >> (clk_n + GTM_MON_ACT_CMUFX0_BIT_POS)) & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                       GTM_MASK_1BIT;
        p_status->act_cmufx[clk_n] = (gtm_mon_act_status_t) act_cmufx_val;                                    /* PRQA S 4342 # Advisory R-10.5 */
    }

    /* Retrieve the CMP error. */
    uint32_t const cmp_err_val = (p_mon_reg->GTM0_MON_STATUS >> GTM_MON_CMP_ERR_BIT_POS) & GTM_MASK_1BIT;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->cmp_err = (gtm_mon_err_status_t) cmp_err_val;                                                   /* PRQA S 4342 # Advisory R-10.5 */

    /* Retrieve the MCS error. */
    for (uint8_t mcs_n = 0U; mcs_n < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE; mcs_n++)
    {
        uint32_t const mcs_err_val = (p_mon_reg->GTM0_MON_STATUS >> (mcs_n + GTM_MON_MCS0_ERR_BIT_POS)) & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                     GTM_MASK_1BIT;
        p_status->mcs_err[mcs_n] = (gtm_mon_err_status_t) mcs_err_val;                                    /* PRQA S 4342 # Advisory R-10.5 */
    }

    /* Retrieve AEI error interrupt. */
    p_status->gtm_eirq = (gtm_icm_irq_status_t) (p_icm_reg->ICM_IRQG_MEI_b.GTM0_EIRQ);                    /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    /* Retrieve BRC error interrupt. */
    p_status->brc_eirq = (gtm_icm_irq_status_t) (p_icm_reg->ICM_IRQG_MEI_b.BRC_EIRQ);                     /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    /* Retrieve FIFO error interrupt. */
    for (uint8_t ins = 0U; ins < GTM_ICM_MEI_PSM_SUPPORT_MAX_NUMBER; ins++)
    {
        uint32_t const fifo_eirq_val = (p_icm_reg->ICM_IRQG_MEI >> (ins + GTM_ICM_MEI_PSM0_BIT_POS)) & GTM_MASK_1BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_status->fifo_eirq[ins] = (gtm_icm_irq_status_t) fifo_eirq_val;                                              /* PRQA S 4342 # Advisory R-10.5 */
    }

    /* Retrieve TIM error interrupt. */
    for (uint8_t ins = 0U; ins < GTM_ICM_MEI_TIM_SUPPORT_MAX_NUMBER; ins++)
    {
        uint32_t const tim_eirq_val = (p_icm_reg->ICM_IRQG_MEI >> (ins + GTM_ICM_MEI_TIM0_BIT_POS)) & GTM_MASK_1BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_status->tim_eirq[ins] = (gtm_icm_irq_status_t) tim_eirq_val;                                               /* PRQA S 4342 # Advisory R-10.5 */
    }

    /* Retrieve MCS error interrupt. */
    for (uint8_t ins = 0U; ins < GTM_ICM_MEI_MCS_SUPPORT_MAX_NUMBER; ins++)
    {
        uint32_t const mcs_eirq_val = (p_icm_reg->ICM_IRQG_MEI >> (ins + GTM_ICM_MEI_MCS0_BIT_POS)) & GTM_MASK_1BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_status->mcs_eirq[ins] = (gtm_icm_irq_status_t) mcs_eirq_val;                                               /* PRQA S 4342 # Advisory R-10.5 */
    }

    /* Retrieve SPE error interrupt. */
    for (uint8_t ins = 0U; ins < GTM_ICM_MEI_SPE_SUPPORT_MAX_NUMBER; ins++)
    {
        uint32_t const spe_eirq_val = (p_icm_reg->ICM_IRQG_MEI >> (ins + GTM_ICM_MEI_SPE0_BIT_POS)) & GTM_MASK_1BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_status->spe_eirq[ins] = (gtm_icm_irq_status_t) spe_eirq_val;                                               /* PRQA S 4342 # Advisory R-10.5 */
    }

    /* Retrieve CMP error interrupt. */
    p_status->cmp_eirq = (gtm_icm_irq_status_t) (p_icm_reg->ICM_IRQG_MEI_b.CMP_EIRQ);                                /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

#if (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)

    /* Retrieve DPLL error interrupt. */
    p_status->dpll_eirq = (gtm_icm_irq_status_t) (p_icm_reg->ICM_IRQG_MEI_b.DPLL_EIRQ); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
#endif

    return err;
}

/*******************************************************************************************************************//**
 * Configure clock for cluster.
 *
 * @retval FSP_SUCCESS                      Cluster clock is configured successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid input parameter.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ARCH_ClsClkConfigure (timer_ctrl_t * const p_ctrl, uint8_t cluster, gtm_arch_cls_clk_div_t cls_clk_cfg) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                                             /* PRQA S 0316 # Advisory R-11.5 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE > cluster), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;

    uint32_t reg_cfg_val = (p_arch_reg->GTM0_CLS_CLK_CFG); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Update the configuration. */
    reg_cfg_val &= ~((uint32_t) GTM_MASK_2BIT << (cluster * GTM_TWO));
    reg_cfg_val |= ((uint32_t) cls_clk_cfg << (cluster * GTM_TWO));

    /* Disable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure cluster clock. */
    p_arch_reg->GTM0_CLS_CLK_CFG = reg_cfg_val;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_ENABLE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* The cluster 0 clock divider feeds the CMU primary clock, so every cached CMU frequency is derived from it,
     * and every cached CCM cluster clock is in turn derived from the CMU table. Recalculate both, CMU first,
     * whenever that divider changes.
     */
    if (GTM_ZERO == cluster)
    {
        gtm_cmu_freq_calculate(p_instance_ctrl);
        gtm_ccm_freq_calculate(p_instance_ctrl);
    }
    else
    {
        /* Do nothing. */
    }

    return err;
}

#if (1U == BSP_FEATURE_GTM_IP_GEN_4)

/*******************************************************************************************************************//**
 * Configure ARU communication for cluster.
 *
 * @retval FSP_SUCCESS                      ARU communication is configured successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid input parameter.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ARCH_AruComConfigure (timer_ctrl_t * const p_ctrl, uint8_t cluster, gtm_arch_aru_com_dis_t aru_com_dis) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                                             /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE > cluster), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
 #endif

    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;

    uint32_t reg_cfg_val = (p_arch_reg->GTM0_ARU_COM_DIS); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Update the configuration. */
    reg_cfg_val &= ~((uint32_t) GTM_MASK_1BIT << cluster);
    reg_cfg_val |= ((uint32_t) aru_com_dis << cluster);

    /* Disable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure aru communication for cluster. */
    p_arch_reg->GTM0_ARU_COM_DIS = reg_cfg_val;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_ENABLE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

#endif                                                                /* (1U == BSP_FEATURE_GTM_IP_GEN_4) */ /* PRQA S 2053 # Advisory D-4.4 */

/*******************************************************************************************************************//**
 * Configure MCS AEIM access in cluster.
 *
 * @retval FSP_SUCCESS                      Cluster clock is configured successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid input parameter.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ARCH_McsAemConfigure (timer_ctrl_t * const    p_ctrl, /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
                                      uint8_t                 mcs_instance,
                                      gtm_arch_mcs_aeim_cls_t mcs_aeim_cls)
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE > mcs_instance), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(((GTM_ARCH_MCS_AEIM_CLS_TRIGGER_DISABLED == mcs_aeim_cls) ||
                      (GTM_ARCH_MCS_AEIM_CLS_TRIGGER_ENABLED == mcs_aeim_cls)),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;

    uint32_t reg_cfg_val = (p_arch_reg->MCS_AEM_DIS); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Update the configuration. */
    reg_cfg_val &= ~((uint32_t) GTM_MASK_2BIT << (mcs_instance * GTM_TWO));
    reg_cfg_val |= ((uint32_t) mcs_aeim_cls << (mcs_instance * GTM_TWO));

    /* Disable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure MCS AEIM access. */
    p_arch_reg->MCS_AEM_DIS = reg_cfg_val;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_ENABLE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Generate pseudo IRQ for ARCH.
 *
 * @retval FSP_SUCCESS                      Pseudo IRQ for ARCH is triggered successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ARCH_PsdIrqGenerate (timer_ctrl_t * const p_ctrl, gtm_arch_intr_src_t intr_source) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                        /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((GTM_ARCH_NUMBER_IRQ_SOURCE > (uint32_t) intr_source), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;

    uint32_t old_rf_prot = (0U);

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Disable write-protection of GTM registers. */
    old_rf_prot = p_arch_reg->GTM0_CTRL_b.RF_PROT;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_DISABLE;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Generate pseudo interrupt by forcing setting of interrupt notify flag. */
    p_arch_reg->GTM0_IRQ_FORCINT |= ((uint32_t) GTM_ENABLE << (uint32_t) intr_source); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = old_rf_prot;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return err;
}

/*******************************************************************************************************************//**
 * Clear ARCH IRQ.
 *
 * @retval FSP_SUCCESS                      ARCH IRQ is cleared successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ARCH_IrqClear (timer_ctrl_t * const p_ctrl, gtm_arch_intr_src_t intr_source) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                  /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((GTM_ARCH_NUMBER_IRQ_SOURCE > (uint32_t) intr_source), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;

    /* Clear interrupt by writing to value "1" corresponding bit. */
    p_arch_reg->GTM0_IRQ_NOTIFY = ((uint32_t) GTM_ENABLE << (uint32_t) intr_source); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Get the status of ARCH/AEI.
 *
 * @retval FSP_SUCCESS                      ARCH/AEI status is collected successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ARCH_StatusGet (timer_ctrl_t * const p_ctrl, gtm_arch_status_t * const p_arch_status) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                           /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_arch_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;                             /* PRQA S 3678 # Advisory R-8.13 */

    /* Retrieve AEIM cluster number. */
    p_arch_status->aeim_cluster = (uint8_t) p_arch_reg->GTM0_CTRL_b.AEIM_CLUSTER;                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Retrieve AEI address for which the AEI timeout event occured and write/read flag. */
    p_arch_status->aei_to_addr = p_arch_reg->GTM0_AEI_ADDR_XPT_b.TO_ADDR;                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arch_status->aei_to_w1r0 = (gtm_aei_xpt_flag_t) (p_arch_reg->GTM0_AEI_ADDR_XPT_b.TO_W1R0); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    /* Retrieve first AEI address resulting with a non-zero and write/read flag. */
    p_arch_status->aei_sta_addr = p_arch_reg->GTM0_AEI_STA_XPT_b.ADDR;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arch_status->aei_sta_w1r0 = (gtm_aei_xpt_flag_t) (p_arch_reg->GTM0_AEI_STA_XPT_b.W1R0);    /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    /* Loop all ARCH/AEI interrupt sources and collect the status. */
    for (uint8_t irq_source = 0U; irq_source < GTM_ARCH_NUMBER_IRQ_SOURCE; irq_source++)
    {
        /* Retrieve ARCH/AEI interrupt notification. */
        uint32_t const irq_notify_val = (p_arch_reg->GTM0_IRQ_NOTIFY >> irq_source) & GTM_MASK_1BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_arch_status->irq_notify[irq_source] = (gtm_common_irq_status_t) irq_notify_val;            /* PRQA S 4342 # Advisory R-10.5 */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Get the status of CMU.
 *
 * @retval FSP_SUCCESS                      CMU status is collected successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_CMU_StatusGet (timer_ctrl_t * const p_ctrl, gtm_cmu_status_t * const p_cmu_status) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                        /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_cmu_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the CMU register block. */
    volatile R_GTM0_CMU_Type * p_cmu_reg = p_instance_ctrl->p_cmu_reg;               /* PRQA S 3678 # Advisory R-8.13 */

    /* Retrieve enable status of clock generators. */
    p_cmu_status->en_clk_0  = (gtm_cmu_en_clk_t) (p_cmu_reg->CMU_CLK_EN_b.EN_CLK0);  /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_cmu_status->en_clk_1  = (gtm_cmu_en_clk_t) (p_cmu_reg->CMU_CLK_EN_b.EN_CLK1);  /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_cmu_status->en_clk_2  = (gtm_cmu_en_clk_t) (p_cmu_reg->CMU_CLK_EN_b.EN_CLK2);  /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_cmu_status->en_clk_3  = (gtm_cmu_en_clk_t) (p_cmu_reg->CMU_CLK_EN_b.EN_CLK3);  /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_cmu_status->en_clk_4  = (gtm_cmu_en_clk_t) (p_cmu_reg->CMU_CLK_EN_b.EN_CLK4);  /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_cmu_status->en_clk_5  = (gtm_cmu_en_clk_t) (p_cmu_reg->CMU_CLK_EN_b.EN_CLK5);  /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_cmu_status->en_clk_6  = (gtm_cmu_en_clk_t) (p_cmu_reg->CMU_CLK_EN_b.EN_CLK6);  /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_cmu_status->en_clk_7  = (gtm_cmu_en_clk_t) (p_cmu_reg->CMU_CLK_EN_b.EN_CLK7);  /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_cmu_status->en_eclk_0 = (gtm_cmu_en_clk_t) (p_cmu_reg->CMU_CLK_EN_b.EN_ECLK0); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_cmu_status->en_eclk_1 = (gtm_cmu_en_clk_t) (p_cmu_reg->CMU_CLK_EN_b.EN_ECLK1); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_cmu_status->en_eclk_2 = (gtm_cmu_en_clk_t) (p_cmu_reg->CMU_CLK_EN_b.EN_ECLK2); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_cmu_status->en_fxclk  = (gtm_cmu_en_clk_t) (p_cmu_reg->CMU_CLK_EN_b.EN_FXCLK); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

    return err;
}

/*******************************************************************************************************************//**
 * Enable clock signal for submodule within cluster.
 *
 * @retval FSP_SUCCESS                      Clock signal for submodule is enabled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid input parameter.
 **********************************************************************************************************************/
fsp_err_t R_GTM_CCM_ClkSubEnable (timer_ctrl_t * const p_ctrl, uint8_t cluster, gtm_ccm_en_t clk_sub) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                           /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE > cluster), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((GTM_CCM_EN_NUMBER > (uint32_t) clk_sub), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the CCM register block. */
    volatile R_GTM0_CCM_Type * p_ccm_reg = p_instance_ctrl->p_ccm_reg;

    /* Save the CCM cluster register block. */
    volatile R_GTM0_CCM_CCM_CLS_Type * p_ccm_cls_reg = &p_ccm_reg->CCM_CLS[cluster];

    /* Disable write-protection of GTM cluster configuration registers. */
    p_ccm_cls_reg->CCM_PROT_b.CLS_PROT = (uint32_t) GTM_DISABLE;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable clock signal for submodule. */
    p_ccm_cls_reg->CCM_CFG |= ((uint32_t) GTM_ENABLE << (uint32_t) clk_sub); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection of GTM cluster configuration registers. */
    p_ccm_cls_reg->CCM_PROT_b.CLS_PROT = (uint32_t) GTM_ENABLE;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Disable clock signal for submodule in cluster.
 *
 * @retval FSP_SUCCESS                      Clock signal for submodule is disabled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid input parameter.
 **********************************************************************************************************************/
fsp_err_t R_GTM_CCM_ClkSubDisable (timer_ctrl_t * const p_ctrl, uint8_t cluster, gtm_ccm_en_t clk_sub) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                            /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE > cluster), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((GTM_CCM_EN_NUMBER > (uint32_t) clk_sub), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the CCM register block. */
    volatile R_GTM0_CCM_Type * p_ccm_reg = p_instance_ctrl->p_ccm_reg;

    /* Save the CCM cluster register block. */
    volatile R_GTM0_CCM_CCM_CLS_Type * p_ccm_cls_reg = &p_ccm_reg->CCM_CLS[cluster];

    /* Disable write-protection of GTM cluster configuration registers. */
    p_ccm_cls_reg->CCM_PROT_b.CLS_PROT = (uint32_t) GTM_DISABLE;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable clock signal for submodule. */
    p_ccm_cls_reg->CCM_CFG &= ~((uint32_t) GTM_ENABLE << (uint32_t) clk_sub); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection of GTM cluster configuration registers. */
    p_ccm_cls_reg->CCM_PROT_b.CLS_PROT = (uint32_t) GTM_ENABLE;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Get the status of CCM.
 *
 * @retval FSP_SUCCESS                      CCM status is collected successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_CCM_StatusGet (timer_ctrl_t * const p_ctrl, gtm_ccm_status_t * const p_ccm_status) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                        /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_ccm_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the CCM register block. */
    volatile R_GTM0_CCM_Type * p_ccm_reg = p_instance_ctrl->p_ccm_reg; /* PRQA S 3678 # Advisory R-8.13 */

    /* Loop all existed CCM. */
    for (uint8_t cluster = 0U; cluster < BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE; cluster++)
    {
        /* Save the current cluster register block. */
        volatile R_GTM0_CCM_CCM_CLS_Type * p_ccm_cls_reg = &p_ccm_reg->CCM_CLS[cluster];                           /* PRQA S 3678 # Advisory R-8.13 */

        /* Retrieve enable clock signal for submodules. */
        p_ccm_status[cluster].en_tim          = (gtm_common_param_t) (p_ccm_cls_reg->CCM_CFG_b.EN_TIM);            /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        p_ccm_status[cluster].en_tom_spe_tdtm = (gtm_common_param_t) (p_ccm_cls_reg->CCM_CFG_b.EN_TOM_SPE_TDTM);   /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        p_ccm_status[cluster].en_atom_adtm    = (gtm_common_param_t) (p_ccm_cls_reg->CCM_CFG_b.EN_ATOM_ADTM);      /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        p_ccm_status[cluster].en_mcs          = (gtm_common_param_t) (p_ccm_cls_reg->CCM_CFG_b.EN_MCS);            /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        p_ccm_status[cluster].en_dpll_map     = (gtm_common_param_t) (p_ccm_cls_reg->CCM_CFG_b.EN_DPLL_MAP);       /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        p_ccm_status[cluster].en_brc          = (gtm_common_param_t) (p_ccm_cls_reg->CCM_CFG_b.EN_BRC);            /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        p_ccm_status[cluster].en_psm          = (gtm_common_param_t) (p_ccm_cls_reg->CCM_CFG_b.EN_PSM);            /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        p_ccm_status[cluster].en_cmp_mon      = (gtm_common_param_t) (p_ccm_cls_reg->CCM_CFG_b.EN_CMP_MON);        /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
#if (0U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE)
        p_ccm_status[cluster].en_tio_dtm = (gtm_common_param_t) (p_ccm_cls_reg->CCM_CFG_b.EN_TIO_DTM);             /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
#endif

        /* Retrive invalid bus master AEIM address of MCS. */
        p_ccm_status[cluster].aeim_xpt_addr = p_ccm_cls_reg->CCM_AEIM_STA_b.AEIM_XPT_ADDR;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Retrive AEIM status. */
        p_ccm_status[cluster].aeim_xpt_sta = (gtm_ccm_exception_sta_t) p_ccm_cls_reg->CCM_AEIM_STA_b.AEIM_XPT_STA; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

#if (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)

        /* Retrieve direction value of time base channel. */
        p_ccm_status[cluster].tbu_dir1 = (gtm_tbu_dir_t) (p_ccm_cls_reg->CCM_CFG_b.TBU_DIR1); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        p_ccm_status[cluster].tbu_dir2 = (gtm_tbu_dir_t) (p_ccm_cls_reg->CCM_CFG_b.TBU_DIR2); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
#endif
    }

    return err;
}

/*******************************************************************************************************************//**
 * Start all the configured TBU channels.
 *
 * @retval FSP_SUCCESS                      Configured TBU channels are started successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TBU_Start (timer_ctrl_t * const p_ctrl)                     /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the gtm extended configuration. */
    gtm_extended_cfg_t const * p_ext = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Save the TBU register block. */
    volatile R_GTM0_TBU_Type * p_tbu_reg = p_instance_ctrl->p_tbu_reg;

    uint32_t tbu_ch_en = (0U);

    /* Get enabled configuration of TBU channels. */
    tbu_ch_en |= ((uint32_t) p_ext->gtm_tbu_cfg.tbu_ch0.endis_ch << R_GTM0_TBU_TBU_CHEN_ENDIS_CH0_Pos);
    tbu_ch_en |= ((uint32_t) p_ext->gtm_tbu_cfg.tbu_ch1.endis_ch << R_GTM0_TBU_TBU_CHEN_ENDIS_CH1_Pos);
    tbu_ch_en |= ((uint32_t) p_ext->gtm_tbu_cfg.tbu_ch2.endis_ch << R_GTM0_TBU_TBU_CHEN_ENDIS_CH2_Pos);
#if (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    tbu_ch_en |= ((uint32_t) p_ext->gtm_tbu_cfg.tbu_ch3.endis_ch << R_GTM0_TBU_TBU_CHEN_ENDIS_CH3_Pos);
#endif

    /* Start TBU channels. */
    p_tbu_reg->TBU_CHEN = tbu_ch_en;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Stop all the TBU channels.
 *
 * @retval FSP_SUCCESS                      All TBU channels are stopped successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TBU_Stop (timer_ctrl_t * const p_ctrl)                      /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the TBU register block. */
    volatile R_GTM0_TBU_Type * p_tbu_reg = p_instance_ctrl->p_tbu_reg;

    /* Stop all TBU channels. */
    p_tbu_reg->TBU_CHEN = GTM_TBU_ALL_CHANNEL_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Reconfigure and start again all TBU channels which are enabled.
 *
 * @retval FSP_SUCCESS                      TBU channels are reconfigured and started successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Driver is not in condition to be configured.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TBU_ConfigureStart (timer_ctrl_t * const p_ctrl, gtm_tbu_cfg_t * p_tbu_cfg) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_tbu_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the TBU register block. */
    volatile R_GTM0_TBU_Type * p_tbu_reg = p_instance_ctrl->p_tbu_reg;

    uint32_t tbu_ch_en = (0U);

    /* Verify all channels are disabled to be allowed to configure. */
    tbu_ch_en = p_tbu_reg->TBU_CHEN;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (GTM_ZERO != tbu_ch_en)
    {
        /* TBU is not ready to configure. */
        err = FSP_ERR_INVALID_HW_CONDITION;

        return err;
    }
    else
    {
        /* Do nothing. */
    }

    /* Configure TBU channel 0. */
    p_tbu_reg->TBU_CH0_CTRL_b.LOW_RES    = (uint32_t) p_tbu_cfg->tbu_ch0.low_res;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_reg->TBU_CH0_CTRL_b.CH_CLK_SRC = (uint32_t) p_tbu_cfg->tbu_ch0.ch_clk_src; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_reg->TBU_CH0_BASE              = p_tbu_cfg->tbu_ch0.base;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure TBU channel 1. */
    p_tbu_reg->TBU_CH1_CTRL_b.CH_MODE    = (uint32_t) p_tbu_cfg->tbu_ch1.ch_mode;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_reg->TBU_CH1_CTRL_b.CH_CLK_SRC = (uint32_t) p_tbu_cfg->tbu_ch1.ch_clk_src; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_reg->TBU_CH1_BASE              = p_tbu_cfg->tbu_ch1.base;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure TBU channel 2. */
    p_tbu_reg->TBU_CH2_CTRL_b.CH_MODE    = (uint32_t) p_tbu_cfg->tbu_ch2.ch_mode;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_reg->TBU_CH2_CTRL_b.CH_CLK_SRC = (uint32_t) p_tbu_cfg->tbu_ch2.ch_clk_src; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_reg->TBU_CH2_BASE              = p_tbu_cfg->tbu_ch2.base;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)

    /* Configure TBU channel 3. */
    p_tbu_reg->TBU_CH3_CTRL_b.USE_CH2 = (uint32_t) p_tbu_cfg->tbu_ch3.use_ch2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_reg->TBU_CH3_BASE           = p_tbu_cfg->tbu_ch3.base;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_reg->TBU_CH3_BASE_MARK      = p_tbu_cfg->tbu_ch3.base_mark;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    /* Get configured TBU channels. */
    tbu_ch_en |= ((uint32_t) p_tbu_cfg->tbu_ch0.endis_ch << R_GTM0_TBU_TBU_CHEN_ENDIS_CH0_Pos);
    tbu_ch_en |= ((uint32_t) p_tbu_cfg->tbu_ch1.endis_ch << R_GTM0_TBU_TBU_CHEN_ENDIS_CH1_Pos);
    tbu_ch_en |= ((uint32_t) p_tbu_cfg->tbu_ch2.endis_ch << R_GTM0_TBU_TBU_CHEN_ENDIS_CH2_Pos);
#if (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    tbu_ch_en |= ((uint32_t) p_tbu_cfg->tbu_ch3.endis_ch << R_GTM0_TBU_TBU_CHEN_ENDIS_CH3_Pos);
#endif

    /* Start TBU channels. */
    p_tbu_reg->TBU_CHEN = tbu_ch_en;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Get the status of TBU.
 *
 * @retval FSP_SUCCESS                      TBU status is collected successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_TBU_StatusGet (timer_ctrl_t * const p_ctrl, gtm_tbu_status_t * const p_tbu_status) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                        /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_tbu_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the TBU register block. */
    volatile R_GTM0_TBU_Type * p_tbu_reg = p_instance_ctrl->p_tbu_reg;                /* PRQA S 3678 # Advisory R-8.13 */

    /* Retrieve enable status and time base value of TBU channel 0. */
    p_tbu_status->endis_ch0 = (gtm_tbu_endis_ch_t) (p_tbu_reg->TBU_CHEN_b.ENDIS_CH0); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_tbu_status->ts0_base  = p_tbu_reg->TBU_CH0_BASE;                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Retrieve enable status and time base value of TBU channel 1. */
    p_tbu_status->endis_ch1 = (gtm_tbu_endis_ch_t) (p_tbu_reg->TBU_CHEN_b.ENDIS_CH1); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_tbu_status->ts1_base  = p_tbu_reg->TBU_CH1_BASE;                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Retrieve enable status and time base value of TBU channel 2. */
    p_tbu_status->endis_ch2 = (gtm_tbu_endis_ch_t) (p_tbu_reg->TBU_CHEN_b.ENDIS_CH2); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_tbu_status->ts2_base  = p_tbu_reg->TBU_CH2_BASE;                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)

    /* Retrieve enable status and time base value of TBU channel 3. */
    p_tbu_status->endis_ch3        = (gtm_tbu_endis_ch_t) (p_tbu_reg->TBU_CHEN_b.ENDIS_CH3); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_tbu_status->ts3_base         = p_tbu_reg->TBU_CH3_BASE;                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_status->ts3_base_capture = p_tbu_reg->TBU_CH3_BASE_CAPTURE;                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    return err;
}

/*******************************************************************************************************************//**
 * Initiate ARU read data request.
 *
 * @retval FSP_SUCCESS                      ARU read data request successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ARU_ReadData (timer_ctrl_t * const p_ctrl, gtm_aru_write_addr_t address) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;              /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((GTM_ZERO == ((uint32_t) address >> 9U)), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the ARU register block. */
    volatile R_GTM0_ARU_Type * p_aru_reg = p_instance_ctrl->p_aru_reg;

    /* Cancel pending write/read requests. */
    p_aru_reg->ARU_ACCESS_b.WREQ = GTM_ZERO;                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_aru_reg->ARU_ACCESS_b.RREQ = GTM_ZERO;                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if both write/read requests are cancelled. */
    if ((GTM_ZERO == p_aru_reg->ARU_ACCESS_b.WREQ) && (GTM_ZERO == p_aru_reg->ARU_ACCESS_b.RREQ)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Update ARU read address. */
        p_aru_reg->ARU_ACCESS_b.ADDR = (uint32_t) address;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Do nothing. */
    }

    /* Set read request to configured source ARU read address. */
    p_aru_reg->ARU_ACCESS_b.RREQ = GTM_ONE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Initiate ARU write data request.
 *
 * @retval FSP_SUCCESS                      ARU write data request successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid input parameter.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ARU_WriteData (timer_ctrl_t * const p_ctrl, uint32_t data_high, uint32_t data_low) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                        /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((GTM_ZERO == (data_high >> 29U)), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((GTM_ZERO == (data_low >> 29U)), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the ARU register block. */
    volatile R_GTM0_ARU_Type * p_aru_reg = p_instance_ctrl->p_aru_reg;

    /* Cancel pending write/read requests. */
    p_aru_reg->ARU_ACCESS_b.WREQ = GTM_ZERO;                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_aru_reg->ARU_ACCESS_b.RREQ = GTM_ZERO;                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if both write/read requests are cancelled. */
    if ((GTM_ZERO == p_aru_reg->ARU_ACCESS_b.WREQ) && (GTM_ZERO == p_aru_reg->ARU_ACCESS_b.RREQ)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Update ARU write address. */
        p_aru_reg->ARU_ACCESS_b.ADDR = (uint32_t) ARU_WRADDR;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Do nothing. */
    }

    /* Set upper and lower ARU data word to write. */
    p_aru_reg->ARU_DATA_H = data_high;                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_aru_reg->ARU_DATA_L = (data_low & GTM_ARU_DATA_L_WRITE_VALID); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Mark data in ARU_DATA_H and ARU_DATA_L as valid for write access. */
    p_aru_reg->ARU_ACCESS_b.WREQ = GTM_ONE;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Configure ARU address for debugging channel.
 *
 * @retval FSP_SUCCESS                      ARU address configured successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid input parameter.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ARU_DbgAddrSet (timer_ctrl_t * const p_ctrl, uint8_t dbg_channel, gtm_aru_write_addr_t address) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                                     /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(((GTM_ARU_DBG_0 == dbg_channel) || (GTM_ARU_DBG_1 == dbg_channel)), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((GTM_ZERO == ((uint32_t) address >> 9U)), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the ARU register block. */
    volatile R_GTM0_ARU_Type * p_aru_reg = p_instance_ctrl->p_aru_reg;

    /* Set ARU read address for debugging channel. */
    if (GTM_ARU_DBG_0 == dbg_channel)
    {
        p_aru_reg->ARU_DBG_ACCESS0_b.ADDR = (uint32_t) address; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else                                                        /* (GTM_ARU_DBG_1 == dbg_channel) */ /* PRQA S 2053 # Advisory D-4.4 */
    {
        p_aru_reg->ARU_DBG_ACCESS1_b.ADDR = (uint32_t) address; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Reset ARU caddr counter and ARU dynamic route counter.
 *
 * @retval FSP_SUCCESS                      ARU caddr counter and ARU dynamic route counter reset successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ARU_CounterReset (timer_ctrl_t * const p_ctrl)              /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;

    /* Save the CMU register block. */
    volatile R_GTM0_CMU_Type * p_cmu_reg = p_instance_ctrl->p_cmu_reg;

    /* Disable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_DISABLE;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Write trigger to reset ARU caddr counter and ARU dynamic route counter. */
    p_cmu_reg->CMU_GLB_CTRL_b.ARU_ADDR_RSTGLB = (uint32_t) GTM_CMU_CLK_SYNC_ARU; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_ENABLE;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Configure ARU dynamic routing interface.
 *
 * @retval FSP_SUCCESS                      ARU interface configured successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         Invalid input parameter.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ARU_DynConfigure (timer_ctrl_t * const p_ctrl, uint8_t aru_interface, gtm_aru_dyn_t * p_aru_dyn_cfg) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                                          /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_aru_dyn_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(((GTM_ARU_INTERFACE_0 == aru_interface) || (GTM_ARU_INTERFACE_1 == aru_interface)),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the ARU register block. */
    volatile R_GTM0_ARU_Type * p_aru_reg = p_instance_ctrl->p_aru_reg;

    uint32_t aru_dyn_reg_l    = (0U);
    uint32_t aru_dyn_reg_h    = (0U);
    uint32_t aru_dyn_reg_l_sr = (0U);
    uint32_t aru_dyn_reg_h_sr = (0U);

    /* Disable ARU interface to re-configure. */
    if (GTM_ARU_INTERFACE_0 == aru_interface)
    {
        p_aru_reg->ARU_CTRL_b.ARU_0_DYN_EN = (uint32_t) (GTM_ARU_DYN_EN_TRIGGER_DISABLE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_aru_reg->ARU_CTRL_b.ARU_1_DYN_EN = (uint32_t) (GTM_ARU_DYN_EN_TRIGGER_DISABLE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Set dynamic routing mode: reload or swap. */
    if ((GTM_ENABLE == p_aru_dyn_cfg->dyn_aru_update_en) &&
        (GTM_ENABLE == p_aru_dyn_cfg->dyn_route_swap))
    {
        /* Cannot support both DYN_ROUTE Reload and DYN_ROUTE Swap at the same time. */
        err = FSP_ERR_INVALID_HW_CONDITION;

        return err;
    }
    else
    {
        p_aru_reg->ARU_DYN_CTRL_b[aru_interface].DYN_ARU_UPDATE_EN = (uint32_t) p_aru_dyn_cfg->dyn_aru_update_en; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_aru_reg->ARU_DYN_CTRL_b[aru_interface].DYN_ROUTE_SWAP    = (uint32_t) p_aru_dyn_cfg->dyn_route_swap;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Set ARU read address ID to reload the dynamic routing register. */
    p_aru_reg->ARU_DYN_RDADDR[aru_interface] = (uint32_t) p_aru_dyn_cfg->dyn_aru_raddr;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    for (uint8_t master_id_n = 0U; master_id_n < GTM_ARU_MASTER_ID_NUMBER; master_id_n++)
    {
        if (3U > master_id_n)
        {
            /* Set master id 0, 1, 2, and 6, 7, 8 for shadow register. */
            aru_dyn_reg_l    |= ((uint32_t) p_aru_dyn_cfg->dyn_read_id[master_id_n] << (master_id_n * 8U));
            aru_dyn_reg_l_sr |= ((uint32_t) p_aru_dyn_cfg->dyn_read_id_sr[master_id_n] << (master_id_n * 8U));
        }
        else
        {
            /* Set master id 3, 4, 5 and 9, 10, 11 for shadow register. */
            aru_dyn_reg_h    |= ((uint32_t) p_aru_dyn_cfg->dyn_read_id[master_id_n] << ((master_id_n - 3U) * 8U));
            aru_dyn_reg_h_sr |= ((uint32_t) p_aru_dyn_cfg->dyn_read_id_sr[master_id_n] << ((master_id_n - 3U) * 8U));
        }
    }

    /* Set clock wait. */
    aru_dyn_reg_h    |= ((uint32_t) p_aru_dyn_cfg->dyn_clk_wait << GTM_ARU_DYN_CLK_WAIT_BIT_POS);
    aru_dyn_reg_h_sr |= ((uint32_t) p_aru_dyn_cfg->dyn_clk_wait_sr << GTM_ARU_DYN_CLK_WAIT_BIT_POS);

    /* Enable dynamic routing update from shadow register. Setting this can trigger the update only once. */
    uint32_t const dyn_update_en_sr_bit = (uint32_t) p_aru_dyn_cfg->dyn_update_en_sr << GTM_ARU_DYN_UPDATE_EN_BIT_POS;
    aru_dyn_reg_h_sr |= dyn_update_en_sr_bit;

    /* Set configuration to registers. */
    p_aru_reg->ARU_DYN_ROUTE_LOW[aru_interface]     = aru_dyn_reg_l;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_aru_reg->ARU_DYN_ROUTE_HIGH[aru_interface]    = aru_dyn_reg_h;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_aru_reg->ARU_DYN_ROUTE_SR_LOW[aru_interface]  = aru_dyn_reg_l_sr; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_aru_reg->ARU_DYN_ROUTE_SR_HIGH[aru_interface] = aru_dyn_reg_h_sr; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable ARU interface after re-configuring. */
    if (GTM_ARU_INTERFACE_0 == aru_interface)
    {
        p_aru_reg->ARU_CTRL_b.ARU_0_DYN_EN = (uint32_t) (GTM_ARU_DYN_EN_TRIGGER_ENABLE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_aru_reg->ARU_CTRL_b.ARU_1_DYN_EN = (uint32_t) (GTM_ARU_DYN_EN_TRIGGER_ENABLE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Generate pseudo IRQ for ARU.
 *
 * @retval FSP_SUCCESS                      Pseudo IRQ for ARU is triggered successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ARU_PsdIrqGenerate (timer_ctrl_t * const p_ctrl, gtm_aru_intr_src_t intr_source) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                      /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((GTM_ARU_NUMBER_IRQ_SOURCE > (uint32_t) intr_source), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;

    /* Save the ARU register block. */
    volatile R_GTM0_ARU_Type * p_aru_reg = p_instance_ctrl->p_aru_reg;

    uint32_t old_rf_prot = (0U);

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Disable write-protection of GTM registers. */
    old_rf_prot = p_arch_reg->GTM0_CTRL_b.RF_PROT;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_DISABLE;                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Generate pseudo interrupt by forcing setting of interrupt notify flag. */
    p_aru_reg->ARU_IRQ_FORCINT |= ((uint32_t) GTM_ENABLE << (uint32_t) intr_source); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = old_rf_prot;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return err;
}

/*******************************************************************************************************************//**
 * Clear ARU IRQ.
 *
 * @retval FSP_SUCCESS                      ARU IRQ is cleared successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ARU_IrqClear (timer_ctrl_t * const p_ctrl, gtm_aru_intr_src_t intr_source) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((GTM_ARU_NUMBER_IRQ_SOURCE > (uint32_t) intr_source), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the ARU register block. */
    volatile R_GTM0_ARU_Type * p_aru_reg = p_instance_ctrl->p_aru_reg;

    /* Clear interrupt by writing to value "1" corresponding bit. */
    p_aru_reg->ARU_IRQ_NOTIFY = ((uint32_t) GTM_ENABLE << (uint32_t) intr_source); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Get the status of ARU.
 *
 * @retval FSP_SUCCESS                      ARU status is collected successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_ARU_StatusGet (timer_ctrl_t * const p_ctrl, gtm_aru_status_t * const p_aru_status) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                        /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_aru_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the ARU register block. */
    volatile R_GTM0_ARU_Type * p_aru_reg = p_instance_ctrl->p_aru_reg;                                   /* PRQA S 3678 # Advisory R-8.13 */

    /* Retrieve the caddr counter of ARU_0 and ARU_1. */
    p_aru_status->caddr_0 = p_aru_reg->ARU_CADDR_b.CADDR_0;                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_aru_status->caddr_1 = p_aru_reg->ARU_CADDR_b.CADDR_1;                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Retrieve default ARU access. */
    p_aru_status->access_addr  = (gtm_aru_write_addr_t) (p_aru_reg->ARU_ACCESS_b.ADDR);                  /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_aru_status->access_udata = p_aru_reg->ARU_DATA_H;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_aru_status->access_ldata = p_aru_reg->ARU_DATA_L;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Retrieve ARU access debugging channel 0. */
    p_aru_status->dbg_addr[GTM_ARU_DBG_0]  = (gtm_aru_write_addr_t) (p_aru_reg->ARU_DBG_ACCESS0_b.ADDR); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_aru_status->dbg_udata[GTM_ARU_DBG_0] = p_aru_reg->ARU_DBG_DATA0_H;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_aru_status->dbg_ldata[GTM_ARU_DBG_0] = p_aru_reg->ARU_DBG_DATA0_L;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Retrieve ARU access debugging channel 1. */
    p_aru_status->dbg_addr[GTM_ARU_DBG_1]  = (gtm_aru_write_addr_t) (p_aru_reg->ARU_DBG_ACCESS1_b.ADDR); /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    p_aru_status->dbg_udata[GTM_ARU_DBG_1] = p_aru_reg->ARU_DBG_DATA1_H;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_aru_status->dbg_ldata[GTM_ARU_DBG_1] = p_aru_reg->ARU_DBG_DATA1_L;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Loop all ARU interrupt sources and collect the status. */
    for (uint8_t irq_source = 0U; irq_source < GTM_ARU_NUMBER_IRQ_SOURCE; irq_source++)
    {
        /* Get BRC interrupt notification. */
        uint32_t const irq_notify_val = (p_aru_reg->ARU_IRQ_NOTIFY >> irq_source) & GTM_MASK_1BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_aru_status->irq_notify[irq_source] = (gtm_common_irq_status_t) irq_notify_val;           /* PRQA S 4342 # Advisory R-10.5 */
    }

    return err;
}

#if (0U < BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE)

/*******************************************************************************************************************//**
 * Disable BRC input channel.
 *
 * @retval FSP_SUCCESS                      Input channel is disabled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_BRC_InputChannelDisable (timer_ctrl_t * const p_ctrl, gtm_brc_channel_t channel) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                      /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((GTM_BRC_NUMBER_INPUT_CHANNEL > (uint32_t) channel), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
 #endif

    /* Save the BRC register block. */
    volatile R_GTM0_BRC_Type * p_brc_reg = p_instance_ctrl->p_brc_reg;

    /* Disable BRC input channel by resetting all BRC destination addresses to zero. */
    p_brc_reg->CH[channel].BRC_SRC_DEST &= (uint32_t) ~GTM_BRC_EN_DEST_BIT_MSK; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Reconfigure BRC input channel.
 *
 * @note If the destination addresses have already been enabled by other input channels, the reconfiguration of
 *       destination addresses will not take effect.
 *
 * @retval FSP_SUCCESS                      Input channel is reconfigured successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Driver is not in condition to be configured.
 **********************************************************************************************************************/
fsp_err_t R_GTM_BRC_InputChannelConfigure (timer_ctrl_t * const     p_ctrl,             /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
                                           gtm_brc_channel_t        channel,
                                           gtm_brc_input_ch_cfg_t * p_brc_input_ch_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;             /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_brc_input_ch_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((GTM_BRC_NUMBER_INPUT_CHANNEL > (uint32_t) channel), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
 #endif

    /* Save the BRC register block. */
    volatile R_GTM0_BRC_Type * p_brc_reg = p_instance_ctrl->p_brc_reg;

    uint32_t ch_src_addr_reg;
    uint32_t ch_src_dest_reg;

    /* Get the status of BRC input channel. */
    uint32_t ch_status = (p_brc_reg->CH[channel].BRC_SRC_DEST & GTM_BRC_EN_DEST_BIT_MSK); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if BRC input channel is disabled. */
    if (GTM_ZERO == ch_status)
    {
        /* Get the configuration of BRC input channel. */
        ch_src_addr_reg =
            ((uint32_t) p_brc_input_ch_cfg->addr |
             ((uint32_t) p_brc_input_ch_cfg->brc_mode << GTM_BRC_BRC_MODE_BIT_POS));
        uint32_t const en_trashbin_bit = (uint32_t) p_brc_input_ch_cfg->en_trashbin << GTM_BRC_EN_TRASHBIN_BIT_POS;
        ch_src_dest_reg = (p_brc_input_ch_cfg->en_dest) | en_trashbin_bit;

        /* Re-configure the BRC input channel. */
        p_brc_reg->CH[channel].BRC_SRC_ADDR = ch_src_addr_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_brc_reg->CH[channel].BRC_SRC_DEST = ch_src_dest_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Fail to re-configure since BRC input channel is not disabled. */
        err = FSP_ERR_INVALID_HW_CONDITION;

        return err;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Enable/Disable trash bin functionality for BRC input channel.
 *
 * @retval FSP_SUCCESS                      Trash bin functionality is enabled/disabled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_BRC_TrashBinEnable (timer_ctrl_t * const  p_ctrl, /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
                                    gtm_brc_channel_t     channel,
                                    gtm_brc_en_trashbin_t trashbin_en)
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((GTM_BRC_NUMBER_INPUT_CHANNEL > (uint32_t) channel), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(((GTM_BRC_TRASHBIN_DISABLED == trashbin_en) || (GTM_BRC_TRASHBIN_ENABLED == trashbin_en)),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
 #endif

    /* Save the BRC register block. */
    volatile R_GTM0_BRC_Type * p_brc_reg = p_instance_ctrl->p_brc_reg;

    /* Configure the trash bin functionality. */
    p_brc_reg->CH[channel].BRC_SRC_DEST &= ~((uint32_t) GTM_MASK_1BIT << GTM_BRC_EN_TRASHBIN_BIT_POS); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_brc_reg->CH[channel].BRC_SRC_DEST |= ((uint32_t) trashbin_en << GTM_BRC_EN_TRASHBIN_BIT_POS);    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Generate pseudo IRQ for BRC.
 *
 * @retval FSP_SUCCESS                      Pseudo IRQ for BRC is triggered successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_BRC_PsdIrqGenerate (timer_ctrl_t * const p_ctrl, gtm_brc_intr_src_t intr_source) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                      /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((GTM_BRC_NUMBER_IRQ_SOURCE > (uint32_t) intr_source), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
 #endif

    /* Save the BRC register block. */
    volatile R_GTM0_BRC_Type * p_brc_reg = p_instance_ctrl->p_brc_reg;

    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;

    uint32_t old_rf_prot = (0U);

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Disable write-protection of GTM registers. */
    old_rf_prot = p_arch_reg->GTM0_CTRL_b.RF_PROT;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    /* Generate pseudo interrupt by forcing setting of interrupt notify flag. */
    p_brc_reg->BRC_IRQ_FORCINT |= ((uint32_t) GTM_ENABLE << (uint32_t) intr_source); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = old_rf_prot;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return err;
}

/*******************************************************************************************************************//**
 * Clear BRC IRQ.
 *
 * @retval FSP_SUCCESS                      BRC IRQ is cleared successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_BRC_IrqClear (timer_ctrl_t * const p_ctrl, gtm_brc_intr_src_t intr_source) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((GTM_BRC_NUMBER_IRQ_SOURCE > (uint32_t) intr_source), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
 #endif

    /* Save the BRC register block. */
    volatile R_GTM0_BRC_Type * p_brc_reg = p_instance_ctrl->p_brc_reg;

    /* Clear interrupt by writing to value "1" corresponding bit. */
    p_brc_reg->BRC_IRQ_NOTIFY = ((uint32_t) GTM_ENABLE << (uint32_t) intr_source); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Get the status of BRC.
 *
 * @retval FSP_SUCCESS                      BRC status is collected successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_BRC_StatusGet (timer_ctrl_t * const p_ctrl, gtm_brc_status_t * const p_brc_status) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                        /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_brc_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
 #endif

    /* Save the BRC register block. */
    volatile R_GTM0_BRC_Type * p_brc_reg = p_instance_ctrl->p_brc_reg; /* PRQA S 3678 # Advisory R-8.13 */

    /* Loop all BRC interrupt sources and collect the status. */
    for (uint8_t irq_source = 0U; irq_source < GTM_BRC_NUMBER_IRQ_SOURCE; irq_source++)
    {
        /* Get BRC interrupt notification. */
        uint32_t const irq_notify_val = (p_brc_reg->BRC_IRQ_NOTIFY >> irq_source) & GTM_MASK_1BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_brc_status->irq_notify[irq_source] = (gtm_common_irq_status_t) irq_notify_val;           /* PRQA S 4342 # Advisory R-10.5 */
    }

    return err;
}

#endif                                                                                                              /* (0U < BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

/*******************************************************************************************************************//**
 * Enable/Disable CMP channel in ABWC/TBWC.
 *
 * @retval FSP_SUCCESS                      Channel is enabled/disabled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_CMP_ChannelEndis (timer_ctrl_t * const p_ctrl, gtm_cmp_channel_t channel, gtm_common_param_t endis) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                                         /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(((GTM_CMP_NUMBER_ABWC_CHANNEL + GTM_CMP_NUMBER_TBWC_CHANNEL) > (uint32_t) channel),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(((GTM_DISABLE == endis) || (GTM_ENABLE == endis)), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the CMP register block. */
    volatile R_GTM0_CMP_Type * p_cmp_reg = p_instance_ctrl->p_cmp_reg;

    uint32_t reg_cfg_val = (p_cmp_reg->CMP_EN); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Update the configuration. */
    reg_cfg_val &= ~((uint32_t) GTM_MASK_1BIT << (uint32_t) channel);
    reg_cfg_val |= ((uint32_t) endis << (uint32_t) channel);

    /* The bits without an implemented comparator must be written with 0 (GTM-IP errata GTM-IP-155). */
    reg_cfg_val &= GTM_CMP_REG_WRITE_MASK;

    /* Enable/Disable channel. */
    p_cmp_reg->CMP_EN = reg_cfg_val;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Generate pseudo IRQ for CMP.
 *
 * @retval FSP_SUCCESS                      Pseudo IRQ for CMP is triggered successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_CMP_PsdIrqGenerate (timer_ctrl_t * const p_ctrl, gtm_cmp_intr_src_t intr_source) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                      /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((GTM_CMP_NUMBER_IRQ_SOURCE > (uint32_t) intr_source), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the CMP register block. */
    volatile R_GTM0_CMP_Type * p_cmp_reg = p_instance_ctrl->p_cmp_reg;

    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;

    uint32_t old_rf_prot = (0U);
    uint32_t forcint     = (((uint32_t) GTM_ENABLE << (uint32_t) intr_source) & GTM_CMP_REG_WRITE_MASK);

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Disable write-protection of GTM registers. */
    old_rf_prot = p_arch_reg->GTM0_CTRL_b.RF_PROT;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Generate pseudo interrupt by forcing setting of interrupt notify flag. */
    p_cmp_reg->CMP_IRQ_FORCINT |= forcint;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = old_rf_prot;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return err;
}

/*******************************************************************************************************************//**
 * Clear CMP IRQ.
 *
 * @retval FSP_SUCCESS                      CMP IRQ is cleared successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_CMP_IrqClear (timer_ctrl_t * const p_ctrl, gtm_cmp_intr_src_t intr_source) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((GTM_CMP_NUMBER_IRQ_SOURCE > (uint32_t) intr_source), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the CMP register block. */
    volatile R_GTM0_CMP_Type * p_cmp_reg = p_instance_ctrl->p_cmp_reg;

    uint32_t irq_clear = (((uint32_t) GTM_ENABLE << (uint32_t) intr_source) & GTM_CMP_REG_WRITE_MASK);

    /* Clear interrupt by writing to value "1" corresponding bit. */
    p_cmp_reg->CMP_IRQ_NOTIFY = irq_clear; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Get the status of CMP.
 *
 * @retval FSP_SUCCESS                      CMP status is collected successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_CMP_StatusGet (timer_ctrl_t * const p_ctrl, gtm_cmp_status_t * const p_cmp_status) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) p_ctrl;                        /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if (1U == GTM_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_cmp_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save the CMP register block. */
    volatile R_GTM0_CMP_Type * p_cmp_reg = p_instance_ctrl->p_cmp_reg; /* PRQA S 3678 # Advisory R-8.13 */

    /* Get enable status of channels in ABWC. */
    for (uint8_t channel = 0U; channel < GTM_CMP_NUMBER_ABWC_CHANNEL; channel++)
    {
        uint32_t const abwc_en_val = (p_cmp_reg->CMP_EN >> channel) & GTM_MASK_1BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_cmp_status->abwc_en[channel] = (gtm_common_param_t) abwc_en_val;           /* PRQA S 4342 # Advisory R-10.5 */
    }

    /* Get enable status of channels in TBWC. */
    for (uint8_t channel = 0U; channel < GTM_CMP_NUMBER_TBWC_CHANNEL; channel++)
    {
        uint32_t const tbwc_en_val = (p_cmp_reg->CMP_EN >> (channel + GTM_CMP_TBWC_EN_BIT_POS)) & GTM_MASK_1BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_cmp_status->tbwc_en[channel] = (gtm_common_param_t) tbwc_en_val;                                       /* PRQA S 4342 # Advisory R-10.5 */
    }

    /* Get CMP interrupt notification. */
    for (uint8_t irq_source = 0U; irq_source < GTM_CMP_NUMBER_IRQ_SOURCE; irq_source++)
    {
        uint32_t const irq_notify_val = (p_cmp_reg->CMP_IRQ_NOTIFY >> irq_source) & GTM_MASK_1BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_cmp_status->irq_notify[irq_source] = (gtm_common_irq_status_t) irq_notify_val;           /* PRQA S 4342 # Advisory R-10.5 */
    }

    return err;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup GTM)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes base registers for GTM.
 **********************************************************************************************************************/
static void gtm_common_open (gtm_instance_ctrl_t * const p_instance_ctrl)
{
    /* Set base registers for GTM. */
    p_instance_ctrl->p_gtm0_1_reg = (R_GTM0_1_Type *) R_GTM0_1;     /* PRQA S 0306 # Advisory R-11.4 */
    p_instance_ctrl->p_arch_reg   = (R_GTM0_Type *) R_GTM0;         /* PRQA S 0306 # Advisory R-11.4 */
    p_instance_ctrl->p_cmu_reg    = (R_GTM0_CMU_Type *) R_GTM0_CMU; /* PRQA S 0306 # Advisory R-11.4 */
    p_instance_ctrl->p_ccm_reg    = (R_GTM0_CCM_Type *) R_GTM0_CCM; /* PRQA S 0306 # Advisory R-11.4 */
    p_instance_ctrl->p_tbu_reg    = (R_GTM0_TBU_Type *) R_GTM0_TBU; /* PRQA S 0306 # Advisory R-11.4 */
    p_instance_ctrl->p_aru_reg    = (R_GTM0_ARU_Type *) R_GTM0_ARU; /* PRQA S 0306 # Advisory R-11.4 */
#if (0U < BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE)
    p_instance_ctrl->p_brc_reg = (R_GTM0_BRC_Type *) R_GTM0_BRC;    /* PRQA S 0306 # Advisory R-11.4 */
#endif
#if (0U < BSP_FEATURE_GTM_MCFG_NUMBER_INSTANCE)
    p_instance_ctrl->p_mcfg_reg = (R_GTM0_MCFG_Type *) R_GTM0_MCFG; /* PRQA S 0306 # Advisory R-11.4 */
#endif
#if (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    p_instance_ctrl->p_dpll_reg = (R_GTM0_DPLL_Type *) R_GTM0_DPLL; /* PRQA S 0306 # Advisory R-11.4 */
#endif
    p_instance_ctrl->p_icm_reg = (R_GTM0_ICM_Type *) R_GTM0_ICM;    /* PRQA S 0306 # Advisory R-11.4 */
    p_instance_ctrl->p_cmp_reg = (R_GTM0_CMP_Type *) R_GTM0_CMP;    /* PRQA S 0306 # Advisory R-11.4 */
    p_instance_ctrl->p_mon_reg = (R_GTM0_MON_Type *) R_GTM0_MON;    /* PRQA S 0306 # Advisory R-11.4 */
}

/*******************************************************************************************************************//**
 * De-initialize the GTM hardware to its reset state.
 *
 * @note For Errata GTM-IP-316 (RH850U2Ax), the software reset has no effect while cluster 0 is disabled.
 *       Therefore, the de-initialization is best-effort in that condition and no error is reported.
 **********************************************************************************************************************/
static void gtm_common_close (gtm_instance_ctrl_t * const p_instance_ctrl)
{
    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;

    /* Save the CMU register block. */
    volatile R_GTM0_CMU_Type * p_cmu_reg = p_instance_ctrl->p_cmu_reg;

    /* Save the ARU register block. */
    volatile R_GTM0_ARU_Type * p_aru_reg = p_instance_ctrl->p_aru_reg;

    /* Disable all dynamic routing channels. */
    p_aru_reg->ARU_CTRL_b.ARU_0_DYN_EN = (uint32_t) GTM_ARU_DYN_EN_TRIGGER_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_aru_reg->ARU_CTRL_b.ARU_1_DYN_EN = (uint32_t) GTM_ARU_DYN_EN_TRIGGER_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable all CMU clocks. */
    p_cmu_reg->CMU_CLK_EN = GTM_CMU_ALL_CLOCK_DISABLE;                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset AEI bridge. */
    p_arch_reg->BRIDGE_MODE_b.BRG_RST = 0x1U;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_DISABLE;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset all submodules. */
    p_arch_reg->GTM0_RST_b.RST = 0x1U;                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_ENABLE;                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable forwarding IRQs outside GTM-IP. */
    gtm_irq_deinit(p_instance_ctrl);
}

/*******************************************************************************************************************//**
 * Configure all GTM infrastructural submodules based on configuration.
 *
 * @note The caller is responsible for rolling back the partially applied configuration when this function fails.
 **********************************************************************************************************************/
static fsp_err_t gtm_hw_init (gtm_instance_ctrl_t * const p_instance_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Initialize ARCH configuration. */
    err = gtm_arch_init(p_instance_ctrl);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /* Initialize CMU configuration. */
    err = gtm_cmu_init(p_instance_ctrl);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /* Initialize CCM configuration. */
    err = gtm_ccm_init(p_instance_ctrl);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /* Initialize TBU configuration. */
    err = gtm_tbu_init(p_instance_ctrl);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /* Initialize ARU configuration. */
    err = gtm_aru_init(p_instance_ctrl);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

#if (0U < BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE)

    /* Initialize BRC configuration. */
    err = gtm_brc_init(p_instance_ctrl);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
#endif

#if (0U < BSP_FEATURE_GTM_MCFG_NUMBER_INSTANCE)

    /* Initialize MCFG configuration. */
    err = gtm_mcfg_init(p_instance_ctrl);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
#endif

    /* Initialize CMP configuration. */
    err = gtm_cmp_init(p_instance_ctrl);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /* Configure GTM wrapper for Input Selection and DMA Selection. */
    gtm_wrapper_init(p_instance_ctrl);

    /* Enable/Disable IRQs to be visible outside the GTM-IP. */
    gtm_irq_init(p_instance_ctrl);

    return err;
}

/*******************************************************************************************************************//**
 * Initialize ARCH/AEI based on configuration.
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 **********************************************************************************************************************/
static fsp_err_t gtm_arch_init (gtm_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Save the gtm extended configuration. */
    gtm_extended_cfg_t const * p_ext = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;

    uint32_t cls_clk_div = (0U);
#if (1U == BSP_FEATURE_GTM_IP_GEN_4)
    uint32_t aru_com_dis = (0U);
#endif
    uint32_t mcs_aeim_cls = (0U);

    /* Configure AEI timeout. */
    p_arch_reg->GTM0_CTRL_b.TO_MODE = (uint32_t) p_ext->gtm_arch_cfg.to_mode; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arch_reg->GTM0_CTRL_b.TO_VAL  = p_ext->gtm_arch_cfg.to_val;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if ((0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) && (0U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE))

    /* Configure source in mux for TIM. */
    p_arch_reg->GTM0_CFG_b.SRC_IN_MUX = (uint32_t) p_ext->gtm_arch_cfg.src_in_mux; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif                                                                             /* ((0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) && (0U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Disable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_DISABLE;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure cluster clock divider. */
    for (uint8_t cluster = 0U; cluster < BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE; cluster++)
    {
        cls_clk_div |= ((uint32_t) p_ext->gtm_arch_cfg.cls_clk_div[cluster] << (cluster * 2U));
    }

    p_arch_reg->GTM0_CLS_CLK_CFG = cls_clk_div; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (1U == BSP_FEATURE_GTM_IP_GEN_4)

    /* Configure ARU communication. */
    for (uint8_t cluster = 0U; cluster < BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE; cluster++)
    {
        aru_com_dis |= ((uint32_t) p_ext->gtm_arch_cfg.aru_com_dis[cluster] << cluster);
    }
    p_arch_reg->GTM0_ARU_COM_DIS = aru_com_dis; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    /* Configure MCS AEIM access in cluster. */
    for (uint8_t cluster = 0U; cluster < BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE; cluster++)
    {
        mcs_aeim_cls |= ((uint32_t) p_ext->gtm_arch_cfg.mcs_aeim_cls[cluster] << (cluster * 2U));
    }

    p_arch_reg->MCS_AEM_DIS = mcs_aeim_cls;                                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_ENABLE;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure bridge mode. */
    p_arch_reg->BRIDGE_MODE_b.BRG_MODE    = (uint32_t) p_ext->gtm_arch_cfg.brg_mode;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arch_reg->BRIDGE_MODE_b.MSK_WR_RSP  = (uint32_t) p_ext->gtm_arch_cfg.msk_wr_rsp;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arch_reg->BRIDGE_MODE_b.BYPASS_SYNC = (uint32_t) p_ext->gtm_arch_cfg.bypass_sync;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure interrupt mode. */
    p_arch_reg->GTM0_IRQ_MODE_b.IRQ_MODE = (uint32_t) (p_ext->gtm_arch_cfg.gtm_arch_irq_mode); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/Disable interrupt factors. */
    p_arch_reg->GTM0_IRQ_EN = (uint32_t) (p_ext->gtm_arch_cfg.gtm_arch_irq_en);                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/Disable error interrupt factors. */
    p_arch_reg->GTM0_EIRQ_EN = (uint32_t) (p_ext->gtm_arch_cfg.gtm_arch_eirq_en);              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Initialize CMU submodule based on configuration.
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 **********************************************************************************************************************/
static fsp_err_t gtm_cmu_init (gtm_instance_ctrl_t * const p_instance_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Save the gtm extended configuration. */
    gtm_extended_cfg_t const * p_ext = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Save the CMU register block. */
    volatile R_GTM0_CMU_Type * p_cmu_reg = p_instance_ctrl->p_cmu_reg;

    uint32_t cmu_clk_en   = (0U);
    uint32_t cmu_clk_ctrl = (0U);

    /* Configure clock count for clock resolution 0..7. */
    p_cmu_reg->CMU_CLK_X_CTRL_b[0U].CLK_CNT = p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_0.clk_cnt;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_cmu_reg->CMU_CLK_X_CTRL_b[1U].CLK_CNT = p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_1.clk_cnt;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_cmu_reg->CMU_CLK_X_CTRL_b[2U].CLK_CNT = p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_2.clk_cnt;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_cmu_reg->CMU_CLK_X_CTRL_b[3U].CLK_CNT = p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_3.clk_cnt;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_cmu_reg->CMU_CLK_X_CTRL_b[4U].CLK_CNT = p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_4.clk_cnt;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_cmu_reg->CMU_CLK_X_CTRL_b[5U].CLK_CNT = p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_5.clk_cnt;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_cmu_reg->CMU_CLK_6_CTRL_b.CLK_CNT     = p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_6.clk_cnt;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_cmu_reg->CMU_CLK_7_CTRL_b.CLK_CNT     = p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_7.clk_cnt;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure source selection for clock resolution 6 and 7. */
    p_cmu_reg->CMU_CLK_6_CTRL_b.CLK_SEL = (uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_6.clk_sel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_cmu_reg->CMU_CLK_7_CTRL_b.CLK_SEL = (uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_7.clk_sel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure input selection for clock resolution generator 0..8.*/
    cmu_clk_ctrl =
        ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_0.clk_ext_div << R_GTM0_CMU_CMU_CLK_CTRL_CLK0_EXT_DIVIDER_Pos) | \
        ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_1.clk_ext_div <<
            R_GTM0_CMU_CMU_CLK_CTRL_CLK1_EXT_DIVIDER_Pos) | \
        ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_2.clk_ext_div <<
            R_GTM0_CMU_CMU_CLK_CTRL_CLK2_EXT_DIVIDER_Pos) | \
        ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_3.clk_ext_div <<
            R_GTM0_CMU_CMU_CLK_CTRL_CLK3_EXT_DIVIDER_Pos) | \
        ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_4.clk_ext_div <<
            R_GTM0_CMU_CMU_CLK_CTRL_CLK4_EXT_DIVIDER_Pos) | \
        ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_5.clk_ext_div <<
            R_GTM0_CMU_CMU_CLK_CTRL_CLK5_EXT_DIVIDER_Pos) | \
        ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_6.clk_ext_div <<
            R_GTM0_CMU_CMU_CLK_CTRL_CLK6_EXT_DIVIDER_Pos) | \
        ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_7.clk_ext_div <<
            R_GTM0_CMU_CMU_CLK_CTRL_CLK7_EXT_DIVIDER_Pos) | \
        ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_8.clk_ext_div <<
            R_GTM0_CMU_CMU_CLK_CTRL_CLK8_EXT_DIVIDER_Pos);

    p_cmu_reg->CMU_CLK_CTRL = cmu_clk_ctrl; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE)

    /* Configure input selection for fixed clock resolution. */
    p_cmu_reg->CMU_FXCLK_CTRL_b.FXCLK_SEL = (uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_fxclk_res.fxclk_sel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    /* Configure numberator and denominator for global clock resolution generator. */
    p_cmu_reg->CMU_GCLK_NUM = p_ext->gtm_cmu_cfg.gtm_cmu_gclk.num;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_cmu_reg->CMU_GCLK_NUM = p_ext->gtm_cmu_cfg.gtm_cmu_gclk.num;                                     /* Writing twice for the secure purpose. */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_cmu_reg->CMU_GCLK_DEN = p_ext->gtm_cmu_cfg.gtm_cmu_gclk.den;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure numberator and denominator for external clock generator 0. */
    p_cmu_reg->CMU_ECLK_0_NUM = p_ext->gtm_cmu_cfg.gtm_cmu_eclk0.num;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_cmu_reg->CMU_ECLK_0_NUM = p_ext->gtm_cmu_cfg.gtm_cmu_eclk0.num;                                  /* Writing twice for the secure purpose. */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_cmu_reg->CMU_ECLK_0_DEN = p_ext->gtm_cmu_cfg.gtm_cmu_eclk0.den;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure numberator and denominator for external clock generator 1. */
    p_cmu_reg->CMU_ECLK_1_NUM = p_ext->gtm_cmu_cfg.gtm_cmu_eclk1.num;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_cmu_reg->CMU_ECLK_1_NUM = p_ext->gtm_cmu_cfg.gtm_cmu_eclk1.num;                                  /* Writing twice for the secure purpose. */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_cmu_reg->CMU_ECLK_1_DEN = p_ext->gtm_cmu_cfg.gtm_cmu_eclk1.den;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure numberator and denominator for external clock generator 2. */
    p_cmu_reg->CMU_ECLK_2_NUM = p_ext->gtm_cmu_cfg.gtm_cmu_eclk2.num;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_cmu_reg->CMU_ECLK_2_NUM = p_ext->gtm_cmu_cfg.gtm_cmu_eclk2.num;                                  /* Writing twice for the secure purpose. */ /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_cmu_reg->CMU_ECLK_2_DEN = p_ext->gtm_cmu_cfg.gtm_cmu_eclk2.den;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get CMU enable clock configurations.*/
    cmu_clk_en = ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_0.en_clk << R_GTM0_CMU_CMU_CLK_EN_EN_CLK0_Pos) | \
                 ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_1.en_clk << R_GTM0_CMU_CMU_CLK_EN_EN_CLK1_Pos) | \
                 ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_2.en_clk << R_GTM0_CMU_CMU_CLK_EN_EN_CLK2_Pos) | \
                 ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_3.en_clk << R_GTM0_CMU_CMU_CLK_EN_EN_CLK3_Pos) | \
                 ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_4.en_clk << R_GTM0_CMU_CMU_CLK_EN_EN_CLK4_Pos) | \
                 ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_5.en_clk << R_GTM0_CMU_CMU_CLK_EN_EN_CLK5_Pos) | \
                 ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_6.en_clk << R_GTM0_CMU_CMU_CLK_EN_EN_CLK6_Pos) | \
                 ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_clk_res_7.en_clk << R_GTM0_CMU_CMU_CLK_EN_EN_CLK7_Pos) | \
                 ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_eclk0.en_eclk << R_GTM0_CMU_CMU_CLK_EN_EN_ECLK0_Pos) |   \
                 ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_eclk1.en_eclk << R_GTM0_CMU_CMU_CLK_EN_EN_ECLK1_Pos) |   \
                 ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_eclk2.en_eclk << R_GTM0_CMU_CMU_CLK_EN_EN_ECLK2_Pos);

#if (0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE)
    cmu_clk_en |= ((uint32_t) p_ext->gtm_cmu_cfg.gtm_cmu_fxclk_res.en_fxclk << R_GTM0_CMU_CMU_CLK_EN_EN_FXCLK_Pos);
#endif

    /* Enable CMU. */
    p_cmu_reg->CMU_CLK_EN = cmu_clk_en; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Calculate the frequency of every clock resolution generator once, now that the CMU is fully configured. */
    gtm_cmu_freq_calculate(p_instance_ctrl);

    return err;
}

/*******************************************************************************************************************//**
 * Calculate the frequency of all CMU clock resolution generators and store them in gp_gtm_cmu_freq.
 *
 * @note Must be called after the CMU registers are configured, since the calculation reads them back.
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 **********************************************************************************************************************/
static void gtm_cmu_freq_calculate (gtm_instance_ctrl_t * const p_instance_ctrl)
{
    /* Save the CMU register block. */
    volatile R_GTM0_CMU_Type * p_cmu_reg = p_instance_ctrl->p_cmu_reg; /* PRQA S 3678 # Advisory R-8.13 */

    /* Calculate the frequency of the global clock resolution generator, which the other generators derive from. */
    gp_gtm_cmu_freq[GTM_CMU_FREQ_GCLK_OFFSET] = gtm_cmu_gclk_freq_get(p_instance_ctrl);

    /* Calculate the frequency of external clock resolution generator 0..2. */
    for (uint8_t eclk_n = 0U; eclk_n < GTM_CMU_ECLK_NUMBER; eclk_n++)
    {
        gp_gtm_cmu_freq[GTM_CMU_FREQ_ECLK_OFFSET + eclk_n] =
            gtm_cmu_eclk_freq_get(p_instance_ctrl, (gtm_cmu_eclk_res_type_t) eclk_n); /* PRQA S 4342 # Advisory R-10.5 */
    }

    /* Calculate the frequency of clock resolution generator 0..7. */
    for (uint8_t clk_n = 0U; clk_n < GTM_CMU_CLK_NUMBER; clk_n++)
    {
        gp_gtm_cmu_freq[GTM_CMU_FREQ_CLK_OFFSET + clk_n] =
            gtm_cmu_clk_freq_get(p_instance_ctrl, (gtm_cmu_clk_res_type_t) clk_n);                              /* PRQA S 4342 # Advisory R-10.5 */
    }

    /* Calculate the frequency of clock resolution generator 8, which is driven either by the cluster clock
     * CLS[0]_CLK or by the external clock resolution generator 0.
     */
    if (GTM_CMU_CLK_EXT_DIV_CLS0_CLK == (gtm_cmu_clk_ext_div_8_t) (p_cmu_reg->CMU_CLK_CTRL_b.CLK8_EXT_DIVIDER)) /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    {
        gp_gtm_cmu_freq[GTM_CMU_FREQ_CLK_OFFSET + (uint32_t) GTM_CMU_CLK_RES_8] =
            gtm_cmu_primary_clock_freq_get(p_instance_ctrl);
    }
    else
    {
        gp_gtm_cmu_freq[GTM_CMU_FREQ_CLK_OFFSET + (uint32_t) GTM_CMU_CLK_RES_8] =
            gp_gtm_cmu_freq[GTM_CMU_FREQ_ECLK_OFFSET + (uint32_t) GTM_CMU_ECLK_RES_0];
    }

#if (0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE)

    /* Calculate the frequency of fixed clock resolution generator 0..4. */
    for (uint8_t fxclk_n = 0U; fxclk_n < GTM_CMU_FXCLK_NUMBER; fxclk_n++)
    {
        gp_gtm_cmu_freq[GTM_CMU_FREQ_FXCLK_OFFSET + fxclk_n] =
            gtm_cmu_fxclk_freq_get(p_instance_ctrl, (gtm_cmu_fxclk_res_type_t) fxclk_n); /* PRQA S 4342 # Advisory R-10.5 */
    }
#endif                                                                                   /* (0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */
}

/*******************************************************************************************************************//**
 * Initialize CCM submodule based on configuration.
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 **********************************************************************************************************************/
static fsp_err_t gtm_ccm_init (gtm_instance_ctrl_t * const p_instance_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;

    /* Save the gtm extended configuration. */
    gtm_extended_cfg_t const * p_ext = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Save the CCM register block. */
    volatile R_GTM0_CCM_Type * p_ccm_reg = p_instance_ctrl->p_ccm_reg;

    uint32_t gtm_ccm_en        = (0U);
    uint32_t gtm_ccm_clk_src   = (0U);
    uint32_t gtm_ccm_fxclk_src = (0U);

    /* Configure cluster in order. */
    for (uint8_t cluster = 0U; cluster < BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE; cluster++)
    {
        /* Save the cluster register block. */
        volatile R_GTM0_CCM_CCM_CLS_Type * p_ccm_cls = &p_ccm_reg->CCM_CLS[cluster];

        /* Reset configuration values. */
        gtm_ccm_en        = (0U);
        gtm_ccm_clk_src   = (0U);
        gtm_ccm_fxclk_src = (0U);

        /* Get configuration of enabling clock signal for submodules. */
        gtm_ccm_en = p_ext->gtm_ccm_cfg[cluster].gtm_ccm_en;

        /* Get configuration of clock source. */
        for (uint8_t clk_num = 0U; clk_num < GTM_CCM_CLK_NUMBER; clk_num++)
        {
            gtm_ccm_clk_src |= ((uint32_t) p_ext->gtm_ccm_cfg[cluster].gtm_ccm_clk_src[clk_num] << (clk_num * 4U));
        }

        /* Get configuration of fixed clock 0 source. */
        gtm_ccm_fxclk_src = (uint32_t) (p_ext->gtm_ccm_cfg[cluster].gtm_ccm_fxclk0_src);

        /* Disable write-protection of cluster. */
        p_ccm_cls->CCM_PROT_b.CLS_PROT = (uint32_t) GTM_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Write configuration to hardware. */
        p_ccm_cls->CCM_CFG           = gtm_ccm_en;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ccm_cls->CCM_CMU_CLK_CFG   = gtm_ccm_clk_src;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ccm_cls->CCM_CMU_FXCLK_CFG = gtm_ccm_fxclk_src;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Configure each ARP. */
        for (uint8_t arp = 0U; arp < GTM_CCM_ARP_SUPPORT_MAX_NUMBER; arp++)
        {
            err = gtm_ccm_arp_init(p_instance_ctrl, cluster, arp);
            if (FSP_SUCCESS != err)
            {
                return err;
            }
        }
    }

    /* Resolve the frequency of every cluster clock signal from the configured sources. */
    gtm_ccm_freq_calculate(p_instance_ctrl);

    return err;
}

/*******************************************************************************************************************//**
 * Resolve the frequency of the per-cluster CCM clock signals into gp_gtm_ccm_clk_freq and gp_gtm_ccm_fxclk_freq.
 *
 * @note Must be called after gtm_cmu_freq_calculate, since every cluster clock is derived from gp_gtm_cmu_freq.
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 **********************************************************************************************************************/
static void gtm_ccm_freq_calculate (gtm_instance_ctrl_t * const p_instance_ctrl)                      /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Save the gtm extended configuration. */
    gtm_extended_cfg_t const * p_ext = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Resolve cluster in order. */
    for (uint8_t cluster = 0U; cluster < BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE; cluster++)
    {
        /* Resolve the frequency of clock resolution 0..7 from the selected clock source. */
        for (uint8_t clk_num = 0U; clk_num < GTM_CCM_CLK_NUMBER; clk_num++)
        {
            switch (p_ext->gtm_ccm_cfg[cluster].gtm_ccm_clk_src[clk_num])
            {
                case GTM_CCM_CLK_SRC_CMU_CLK_RES_8:
                {
                    gp_gtm_ccm_clk_freq[cluster][clk_num] =
                        gp_gtm_cmu_freq[GTM_CMU_FREQ_CLK_OFFSET + (uint32_t) GTM_CMU_CLK_RES_8];
                    break;
                }

                case GTM_CCM_CLK_SRC_TIM_EXT_CAP_Y:
                {
                    /* Driven by the external TIM_EXT_CAPTURE signal, whose frequency is unknown to the driver. */
                    gp_gtm_ccm_clk_freq[cluster][clk_num] = GTM_ZERO;
                    break;
                }

                case GTM_CCM_CLK_SRC_CMU_CLK_RES_Y:
                default:
                {
                    gp_gtm_ccm_clk_freq[cluster][clk_num] = gp_gtm_cmu_freq[GTM_CMU_FREQ_CLK_OFFSET + clk_num];
                    break;
                }
            }
        }

        /* Resolve the frequency of fixed clock resolution 0, the only one the CCM can remap. */
        if (GTM_CCM_FXCLK_SRC_CMU_CLK_RES_8 == p_ext->gtm_ccm_cfg[cluster].gtm_ccm_fxclk0_src)
        {
            gp_gtm_ccm_fxclk_freq[cluster][GTM_CMU_FXCLK_RES_0] =
                gp_gtm_cmu_freq[GTM_CMU_FREQ_CLK_OFFSET + (uint32_t) GTM_CMU_CLK_RES_8];
        }
        else
        {
            gp_gtm_ccm_fxclk_freq[cluster][GTM_CMU_FXCLK_RES_0] =
                gp_gtm_cmu_freq[GTM_CMU_FREQ_FXCLK_OFFSET + (uint32_t) GTM_CMU_FXCLK_RES_0];
        }

        /* Fixed clock resolution 1..4 pass through from the CMU unchanged. */
        for (uint8_t fxclk_num = 1U; fxclk_num < GTM_CCM_FXCLK_NUMBER; fxclk_num++)
        {
            gp_gtm_ccm_fxclk_freq[cluster][fxclk_num] = gp_gtm_cmu_freq[GTM_CMU_FREQ_FXCLK_OFFSET + fxclk_num];
        }
    }
}

/*******************************************************************************************************************//**
 * Initialize TBU submodule based on configuration.
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 **********************************************************************************************************************/
static fsp_err_t gtm_tbu_init (gtm_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Save the gtm extended configuration. */
    gtm_extended_cfg_t const * p_ext = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Save the TBU register block. */
    volatile R_GTM0_TBU_Type * p_tbu_reg = p_instance_ctrl->p_tbu_reg;

    /* Configure TBU channel 0. */
    p_tbu_reg->TBU_CH0_CTRL_b.LOW_RES    = (uint32_t) p_ext->gtm_tbu_cfg.tbu_ch0.low_res;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_reg->TBU_CH0_CTRL_b.CH_CLK_SRC = (uint32_t) p_ext->gtm_tbu_cfg.tbu_ch0.ch_clk_src; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_reg->TBU_CH0_BASE              = p_ext->gtm_tbu_cfg.tbu_ch0.base;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure TBU channel 1. */
    p_tbu_reg->TBU_CH1_CTRL_b.CH_MODE    = (uint32_t) p_ext->gtm_tbu_cfg.tbu_ch1.ch_mode;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_reg->TBU_CH1_CTRL_b.CH_CLK_SRC = (uint32_t) p_ext->gtm_tbu_cfg.tbu_ch1.ch_clk_src; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_reg->TBU_CH1_BASE              = p_ext->gtm_tbu_cfg.tbu_ch1.base;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure TBU channel 2. */
    p_tbu_reg->TBU_CH2_CTRL_b.CH_MODE    = (uint32_t) p_ext->gtm_tbu_cfg.tbu_ch2.ch_mode;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_reg->TBU_CH2_CTRL_b.CH_CLK_SRC = (uint32_t) p_ext->gtm_tbu_cfg.tbu_ch2.ch_clk_src; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_reg->TBU_CH2_BASE              = p_ext->gtm_tbu_cfg.tbu_ch2.base;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)

    /* Configure TBU channel 3. */
    p_tbu_reg->TBU_CH3_CTRL_b.USE_CH2 = (uint32_t) p_ext->gtm_tbu_cfg.tbu_ch3.use_ch2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_reg->TBU_CH3_BASE           = p_ext->gtm_tbu_cfg.tbu_ch3.base;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_tbu_reg->TBU_CH3_BASE_MARK      = p_ext->gtm_tbu_cfg.tbu_ch3.base_mark;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    return err;
}

/*******************************************************************************************************************//**
 * Initialize ARU submodule based on configuration.
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 **********************************************************************************************************************/
static fsp_err_t gtm_aru_init (gtm_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Save the gtm extended configuration. */
    gtm_extended_cfg_t const * p_ext = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Save the ARU register block. */
    volatile R_GTM0_ARU_Type * p_aru_reg = p_instance_ctrl->p_aru_reg;

    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;

    uint32_t aru_dyn_reg_l    = (0U);
    uint32_t aru_dyn_reg_h    = (0U);
    uint32_t aru_dyn_reg_l_sr = (0U);
    uint32_t aru_dyn_reg_h_sr = (0U);

    /* Initialize default ARU access. */
    p_aru_reg->ARU_ACCESS_b.ADDR = (uint32_t) p_ext->gtm_aru_cfg.gtm_aru_addr;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_aru_reg->ARU_DATA_H        = (uint32_t) p_ext->gtm_aru_cfg.gtm_aru_data_h; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_aru_reg->ARU_DATA_L        = (uint32_t) p_ext->gtm_aru_cfg.gtm_aru_data_l; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_DISABLE;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set end value of ARU caddr counter. */
    p_aru_reg->ARU_CADDR_END = (uint32_t) p_ext->gtm_aru_cfg.gtm_aru_caddr_end;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_ENABLE;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure dynamic routing ring mode. */
    if ((GTM_ENABLE == p_ext->gtm_aru_cfg.gtm_aru_dyn_ring_mode) &&                                   \
        ((GTM_ENABLE == p_ext->gtm_aru_cfg.gtm_aru_dyn_cfg[GTM_ARU_INTERFACE_0].dyn_aru_update_en) || \
         (GTM_ENABLE == p_ext->gtm_aru_cfg.gtm_aru_dyn_cfg[GTM_ARU_INTERFACE_1].dyn_aru_update_en)))
    {
        /* In dynamic routing ring mode, it is not allowed DYN_ROUTE Reload. */
        err = FSP_ERR_INVALID_HW_CONDITION;

        return err;
    }
    else
    {
        p_aru_reg->ARU_CTRL_b.ARU_DYN_RING_MODE = (uint32_t) (p_ext->gtm_aru_cfg.gtm_aru_dyn_ring_mode); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Configure dynamic routing for ARU interface. */
    for (uint8_t aru_n = 0U; aru_n < GTM_ARU_INTERFACE_NUMBER; aru_n++)
    {
        aru_dyn_reg_l    = (0U);
        aru_dyn_reg_h    = (0U);
        aru_dyn_reg_l_sr = (0U);
        aru_dyn_reg_h_sr = (0U);

        /* Set dynamic routing mode. */
        if ((GTM_ENABLE == p_ext->gtm_aru_cfg.gtm_aru_dyn_cfg[aru_n].dyn_aru_update_en) &&
            (GTM_ENABLE == p_ext->gtm_aru_cfg.gtm_aru_dyn_cfg[aru_n].dyn_route_swap))
        {
            /* Cannot support both DYN_ROUTE Reload and DYN_ROUTE Swap at the same time. */
            err = FSP_ERR_INVALID_HW_CONDITION;

            return err;
        }
        else
        {
            p_aru_reg->ARU_DYN_CTRL_b[aru_n].DYN_ARU_UPDATE_EN = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                 (uint32_t) p_ext->gtm_aru_cfg.gtm_aru_dyn_cfg[aru_n].
                                                                 dyn_aru_update_en;
            p_aru_reg->ARU_DYN_CTRL_b[aru_n].DYN_ROUTE_SWAP =    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                              (uint32_t) p_ext->gtm_aru_cfg.gtm_aru_dyn_cfg[aru_n].
                                                              dyn_route_swap;
        }

        /* Set ARU read address ID to reload the dynamic routing register. */
        p_aru_reg->ARU_DYN_RDADDR[aru_n] = (uint32_t) p_ext->gtm_aru_cfg.gtm_aru_dyn_cfg[aru_n].dyn_aru_raddr; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        for (uint8_t master_id_n = 0U; master_id_n < GTM_ARU_MASTER_ID_NUMBER; master_id_n++)
        {
            if (3U > master_id_n)
            {
                /* Set master id 0, 1, 2, and 6, 7, 8 for shadow register. */
                aru_dyn_reg_l |=
                    ((uint32_t) p_ext->gtm_aru_cfg.gtm_aru_dyn_cfg[aru_n].dyn_read_id[master_id_n] <<
                     (master_id_n * 8U));
                aru_dyn_reg_l_sr |=
                    ((uint32_t) p_ext->gtm_aru_cfg.gtm_aru_dyn_cfg[aru_n].dyn_read_id_sr[master_id_n] <<
                     (master_id_n * 8U));
            }
            else
            {
                /* Set master id 3, 4, 5 and 9, 10, 11 for shadow register. */
                aru_dyn_reg_h |=
                    ((uint32_t) p_ext->gtm_aru_cfg.gtm_aru_dyn_cfg[aru_n].dyn_read_id[master_id_n] <<
                     ((master_id_n - 3U) * 8U));
                aru_dyn_reg_h_sr |=
                    ((uint32_t) p_ext->gtm_aru_cfg.gtm_aru_dyn_cfg[aru_n].dyn_read_id_sr[master_id_n] <<
                     ((master_id_n - 3U) * 8U));
            }
        }

        /* Set clock wait. */
        aru_dyn_reg_h |=
            ((uint32_t) p_ext->gtm_aru_cfg.gtm_aru_dyn_cfg[aru_n].dyn_clk_wait << GTM_ARU_DYN_CLK_WAIT_BIT_POS);
        aru_dyn_reg_h_sr |=
            ((uint32_t) p_ext->gtm_aru_cfg.gtm_aru_dyn_cfg[aru_n].dyn_clk_wait_sr << GTM_ARU_DYN_CLK_WAIT_BIT_POS);

        /* Enable dynamic routing update from shadow register. Setting this can trigger the update only once. */
        uint32_t const dyn_update_en_sr_bit =
            (uint32_t) p_ext->gtm_aru_cfg.gtm_aru_dyn_cfg[aru_n].dyn_update_en_sr << GTM_ARU_DYN_UPDATE_EN_BIT_POS;
        aru_dyn_reg_h_sr |= dyn_update_en_sr_bit;

        /* Set configuration to registers. */
        p_aru_reg->ARU_DYN_ROUTE_LOW[aru_n]     = aru_dyn_reg_l;                                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_aru_reg->ARU_DYN_ROUTE_HIGH[aru_n]    = aru_dyn_reg_h;                                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_aru_reg->ARU_DYN_ROUTE_SR_LOW[aru_n]  = aru_dyn_reg_l_sr;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_aru_reg->ARU_DYN_ROUTE_SR_HIGH[aru_n] = aru_dyn_reg_h_sr;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Enable ARU interfaces. */
    p_aru_reg->ARU_CTRL_b.ARU_0_DYN_EN = (uint32_t) p_ext->gtm_aru_cfg.gtm_aru_dyn_cfg[GTM_ARU_INTERFACE_0].dyn_en; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_aru_reg->ARU_CTRL_b.ARU_1_DYN_EN = (uint32_t) p_ext->gtm_aru_cfg.gtm_aru_dyn_cfg[GTM_ARU_INTERFACE_1].dyn_en; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure interrupt mode for ARU. */
    p_aru_reg->ARU_IRQ_MODE_b.IRQ_MODE = (uint32_t) (p_ext->gtm_aru_cfg.gtm_aru_irq_mode);                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/Disable interrupt factors. */
    p_aru_reg->ARU_IRQ_EN = (uint32_t) (p_ext->gtm_aru_cfg.gtm_aru_irq_en);                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

#if (0U < BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE)

/*******************************************************************************************************************//**
 * Initialize BRC submodule based on configuration.
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 **********************************************************************************************************************/
static fsp_err_t gtm_brc_init (gtm_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Save the gtm extended configuration. */
    gtm_extended_cfg_t const * p_ext = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Save the BRC register block. */
    volatile R_GTM0_BRC_Type * p_brc_reg = p_instance_ctrl->p_brc_reg;

    uint32_t ch_reset_status = (0U);
    uint32_t ch_src_addr_reg = (0U);
    uint32_t ch_src_dest_reg = (0U);

    /* Software reset BRC instance to the initial hardware reset status. */
    p_brc_reg->BRC_RST_b.RST = 1U;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure BRC input channels. All BRC input channels must be disabled. */
    for (uint8_t channel = 0U; channel < GTM_BRC_NUMBER_INPUT_CHANNEL; channel++)
    {
        /* Get status of BRC input channel. */
        ch_reset_status = (p_brc_reg->CH[channel].BRC_SRC_DEST & GTM_BRC_EN_DEST_BIT_MSK); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Reset configured value. */
        ch_src_addr_reg = 0U;
        ch_src_dest_reg = 0U;

        /* Check if BRC input channel is disabled. */
        if (GTM_ZERO == ch_reset_status)
        {
            /* Set source ARU address. */
            ch_src_addr_reg |= (uint32_t) (p_ext->gtm_brc_cfg.gtm_brc_input_ch_cfg[channel].addr);

            /* Enable/Disable operation mode. */
            ch_src_addr_reg |=
                ((uint32_t) p_ext->gtm_brc_cfg.gtm_brc_input_ch_cfg[channel].brc_mode << GTM_BRC_BRC_MODE_BIT_POS);

            /* Enable/Disable mapping destination addresses to source ARU address. */
            ch_src_dest_reg |= (uint32_t) (p_ext->gtm_brc_cfg.gtm_brc_input_ch_cfg[channel].en_dest);

            /* Enable/Disable trash bin functionality. */
            ch_src_dest_reg |=
                ((uint32_t) p_ext->gtm_brc_cfg.gtm_brc_input_ch_cfg[channel].en_trashbin <<
                    GTM_BRC_EN_TRASHBIN_BIT_POS);

            p_brc_reg->CH[channel].BRC_SRC_ADDR = ch_src_addr_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_brc_reg->CH[channel].BRC_SRC_DEST = ch_src_dest_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Fail to configure since BRC input channel is not disabled. */
            err = FSP_ERR_INVALID_HW_CONDITION;

            return err;
        }
    }

    /* Configure interrupt mode for BRC. */
    p_brc_reg->BRC_IRQ_MODE_b.IRQ_MODE = (uint32_t) (p_ext->gtm_brc_cfg.gtm_brc_irq_mode); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/Disable interrupt factors. */
    p_brc_reg->BRC_IRQ_EN = (uint32_t) (p_ext->gtm_brc_cfg.gtm_brc_irq_en);                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/Disable error interrupt factors. */
    p_brc_reg->BRC_EIRQ_EN = (uint32_t) (p_ext->gtm_brc_cfg.gtm_brc_eirq_en);              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

#endif                                 /* (0U < BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

#if (0U < BSP_FEATURE_GTM_MCFG_NUMBER_INSTANCE)

/*******************************************************************************************************************//**
 * Initialize MCFG submodule based on configuration.
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 **********************************************************************************************************************/
static fsp_err_t gtm_mcfg_init (gtm_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Save the gtm extended configuration. */
    gtm_extended_cfg_t const * p_ext = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Save the MCFG register block. */
    volatile R_GTM0_MCFG_Type * p_mcfg_reg = p_instance_ctrl->p_mcfg_reg;

    /* Save the ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg;

    uint32_t mcfg = (0U);

    /* Get memory layout configuration of MCS instances. */
    for (uint8_t mcs_instance = 0U; mcs_instance < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE; mcs_instance++)
    {
        mcfg |= ((uint32_t) p_ext->gtm_mcfg.mem[mcs_instance] << (mcs_instance * 2U));
    }

    /* Disable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_DISABLE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure memory layout for all MCS instances. */
    p_mcfg_reg->MCFG_CTRL = mcfg;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection of GTM registers. */
    p_arch_reg->GTM0_CTRL_b.RF_PROT = (uint32_t) GTM_ENABLE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

#endif                                                                      /* (0U < BSP_FEATURE_GTM_MCFG_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

/*******************************************************************************************************************//**
 * Initialize CMP submodule based on configuration.
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 **********************************************************************************************************************/
static fsp_err_t gtm_cmp_init (gtm_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Save the gtm extended configuration. */
    gtm_extended_cfg_t const * p_ext = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Save the CMP register block. */
    volatile R_GTM0_CMP_Type * p_cmp_reg = p_instance_ctrl->p_cmp_reg;

    uint32_t cmp_en  = (0U);
    uint32_t irq_en  = (0U);
    uint32_t eirq_en = (0U);

    /* Get the comparator channels of ABWC and TBWC to be enabled. */
    cmp_en =
        ((p_ext->gtm_cmp_cfg.gtm_cmp_abwc_en << GTM_CMP_ABWC_EN_BIT_POS) |
         (p_ext->gtm_cmp_cfg.gtm_cmp_tbwc_en << GTM_CMP_TBWC_EN_BIT_POS));

    /* Get the interrupt factors and the error interrupt factors to be enabled/disabled. */
    irq_en  = (uint32_t) (p_ext->gtm_cmp_cfg.gtm_cmp_irq_en);
    eirq_en = (uint32_t) (p_ext->gtm_cmp_cfg.gtm_cmp_eirq_en);

    /* The bits without an implemented comparator must be written with 0 (GTM-IP errata GTM-IP-155). */
    cmp_en  &= GTM_CMP_REG_WRITE_MASK;
    irq_en  &= GTM_CMP_REG_WRITE_MASK;
    eirq_en &= GTM_CMP_REG_WRITE_MASK;

    /* Enable comparator channels in ABWC and TBWC. */
    p_cmp_reg->CMP_EN = cmp_en;                                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure interrupt mode for CMP. */
    p_cmp_reg->CMP_IRQ_MODE_b.IRQ_MODE = (uint32_t) (p_ext->gtm_cmp_cfg.gtm_cmp_irq_mode); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/Disable interrupt factors. */
    p_cmp_reg->CMP_IRQ_EN = irq_en;                                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/Disable error interrupt factors. */
    p_cmp_reg->CMP_EIRQ_EN = eirq_en;                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Configure GTM wrapper for Input Selection and DMA Selection.
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 **********************************************************************************************************************/
static void gtm_wrapper_init (gtm_instance_ctrl_t * const p_instance_ctrl)                            /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Save the gtm extended configuration. */
    gtm_extended_cfg_t const * p_ext = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Save the GTM wrapper register block. */
    volatile R_GTM0_1_Type * p_gtm0_1 = p_instance_ctrl->p_gtm0_1_reg;

#if (1U == BSP_FEATURE_GTM_IP_GEN_4)

    /* Control to GTM outputs and ICM outputs can be forwarded to DMAC/DTS. */
    uint32_t reg_val = 0U;
#endif

#if (1U == BSP_FEATURE_GTM_DMASEL_SUPPORT)
    for (uint32_t ccm_n = 0U; ccm_n < BSP_FEATURE_GTM_CCM_NUMBER_INSTANCE; ccm_n++)
    {
        if (ccm_n < GTM_CCM_INTR_MAX_8)
        {
            /* Cluster 0 to 7 dma selection configure */
            for (uint32_t dma_n = 0U; dma_n < GTM_CCM_INTR_MAX_8; dma_n++)
            {
                reg_val = GTM_ZERO;

                /* Get value to set to register */
                uint32_t const dma_tio_sel_bit =
                    (uint32_t) p_ext->gtm_ccm_dma_cfg[ccm_n][dma_n].gtm_dma_tio_sel << GTM_POS_8;
                reg_val |= dma_tio_sel_bit;
                reg_val |= ((uint32_t) p_ext->gtm_ccm_dma_cfg[ccm_n][dma_n].gtm_dma_output_type & GTM_MASK_2BIT) <<
                           GTM_POS_6;
                reg_val |= (uint32_t) p_ext->gtm_ccm_dma_cfg[ccm_n][dma_n].gtm_ccm_dma_sel & GTM_MASK_6BIT;
                uint32_t offset_bytes = GTM_DMA_SEL_ADDR_OFFSET + (((ccm_n * GTM_DMA_SEL_DIM_INC_I) + dma_n) *
                                                                   GTM_DMA_SEL_DIM_INC_J);
                volatile uint32_t * p_reg = (uint32_t *) ((uint8_t *) p_gtm0_1 + offset_bytes); /* PRQA S 0310, 0312, 3305, 0488 # DP_MSR_R-11.3_UC1, DP_MSR_R-11.8_UC1, DP_MSR_R-11.3_UC1, Advisory R-18.4 */
                *p_reg = reg_val;
            }
        }

 #if (8U < BSP_FEATURE_GTM_DMASEL_NUMBER)
        else if (ccm_n == GTM_CCM_INTR_MAX_8)
        {
            /* Cluster 8 dma selection configure */
            for (uint32_t dma_n = 0U; dma_n < GTM_CCM_INTR_MAX_8; dma_n++)
            {
                reg_val = GTM_ZERO;

                /* Get value to set to register */
                reg_val = (uint32_t) p_ext->gtm_ccm8_dma_sel[dma_n] & GTM_MASK_6BIT;
                p_gtm0_1->GTM_DMA_SEL8_b[dma_n].GTM_DMA_SEL = reg_val; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
        }
        else
        {
            /* Cluster 9 dma selection configure */
            for (uint32_t dma_n = 0U; dma_n < GTM_CCM_INTR_MAX_8; dma_n++)
            {
                reg_val = GTM_ZERO;

                /* Get value to set to register */
                reg_val = (uint32_t) p_ext->gtm_ccm9_dma_sel[dma_n] & GTM_MASK_6BIT;
                p_gtm0_1->GTM_DMA_SEL9_b[dma_n].GTM_DMA_SEL = reg_val; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
        }
 #endif
    }

    /* GTM select a DMA trigger from ICM */
    for (uint32_t dma_n = 0U; dma_n < GTM_DMA_TRIGGER_PER_CLS; dma_n++)
    {
        reg_val = GTM_ZERO;
        reg_val = (uint8_t) (p_ext->gtm_dma_com_sel[dma_n]);
        p_gtm0_1->GTM_DMA_COM_SEL_b[dma_n].GTM_DMA_COM_SEL = reg_val; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
#endif
#if (1U == BSP_FEATURE_GTM_ADCI_EMU3S_DFE_SUPPORT)
    for (uint32_t emu3s_n = 0U; emu3s_n < 2U; emu3s_n++)
    {
        reg_val = GTM_ZERO;
        if (p_ext->gtm_adc_ch_sel_emu3s[emu3s_n] == GTM_ADC_SEL_EMU3S)
        {
            reg_val = GTM_MASK_4BIT << (emu3s_n * GTM_FOUR);
        }

        p_gtm0_1->GTM_ADCI_STRSEL1 |= reg_val;
    }
#endif

    /* GTM select ADCI channel/conversion data storage */
    for (uint32_t adc_n = 0U; adc_n < GTM_ADC_STORE_CH_SEL_NUMBER; adc_n++)
    {
        p_gtm0_1->GTM_ADCI_CHSEL_b[adc_n].CHS = (uint32_t) p_ext->gtm_adc_ch_sel[adc_n]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

#if ((1U == BSP_FEATURE_GTM_IP_GEN_4) && (1U == BSP_FEATURE_GTM_ADCI_RDC3A_SUPPORT))
    reg_val = GTM_ZERO;
    for (uint32_t module_n = 0U; module_n < GTM_ADC_STORE_DATA_MODULE_NUMBER; module_n++)
    {
        if ((module_n < (uint32_t) GTM_RDC3A_0_PHI) ||
            ((module_n >= (uint32_t) GTM_RDC3A_0_PHI) && (p_ext->gtm_adc_ch_sel_rdc3a == GTM_ADC_SEL_RDC3A)))
        {
            reg_val |= ((uint32_t) p_ext->gtm_adc_module_store_sel[module_n] & GTM_MASK_1BIT) << module_n;
            p_gtm0_1->GTM_ADCI_STRSEL = reg_val; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    /* Select RDC3AL or RDC3AS for the ADC data channels configured by bits 22 to 25 of GTM_ADCI_STRSEL. */
    p_gtm0_1->GTM_ADCI_RDCSEL_b.RDCSEL = (uint32_t) (p_ext->gtm_adc_ch_sel_rdc3a); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif
#if ((1U == BSP_FEATURE_GTM_IP_GEN_4) && (0U == BSP_FEATURE_GTM_ADCI_RDC3A_SUPPORT))
    p_gtm0_1->GTM_ADCI_STRSEL = p_ext->gtm_adc_module_store_sel;
#endif

#if (1U == BSP_FEATURE_DFA_IS_AVAILABLE)

    /* Select the interrupt request DFA  */
    reg_val = GTM_ZERO;
    for (uint32_t dfa_n = 0U; dfa_n < GTM_DFA_INTR_NUMBER; dfa_n++)
    {
        reg_val |= ((uint32_t) p_ext->gtm_dfa_intr_sel[dfa_n] & GTM_MASK_4BIT) << (dfa_n * GTM_FOUR);
    }
    p_gtm0_1->GTMDFAINT = reg_val;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif
}

/*******************************************************************************************************************//**
 * Configure a single ARP entry within a CCM cluster.
 *
 * @param[in] p_instance_ctrl   Instance control block..
 * @param[in] cluster           Cluster number.
 * @param[in] arp               ARP entry index.
 *
 * @retval FSP_SUCCESS               ARP configured successfully.
 * @retval FSP_ERR_INVALID_ARGUMENT  Invalid input parameter.
 **********************************************************************************************************************/
static fsp_err_t gtm_ccm_arp_init (gtm_instance_ctrl_t * const p_instance_ctrl, uint8_t cluster, uint8_t arp) /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Save the gtm extended configuration. */
    gtm_extended_cfg_t const * p_ext = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Save the CCM register block. */
    volatile R_GTM0_CCM_Type * p_ccm_reg = p_instance_ctrl->p_ccm_reg;

    /* Save the cluster register block. */
    volatile R_GTM0_CCM_CCM_CLS_Type * p_ccm_cls_reg = &p_ccm_reg->CCM_CLS[cluster];

    /* Save the ARP register block. */
    volatile R_GTM0_CCM_CCM_CLS_CH_Type * p_arp_reg = &p_ccm_cls_reg->CH[arp];

    /* Save ARP configuration. */
    gtm_ccm_arp_cfg_t const * p_arp_cfg = &p_ext->gtm_ccm_cfg[cluster].gtm_ccm_arp_configs[arp];

    uint8_t arp_size = p_arp_cfg->gtm_ccm_arp_size;

    /* Verify ARP configuration. */
    if (GTM_CCM_ARP_SIZE_MAX < arp_size)
    {
        err = FSP_ERR_INVALID_ARGUMENT;

        return err;
    }
    else if (GTM_CCM_ARP_SIZE_MIN > arp_size)
    {
        arp_size = GTM_CCM_ARP_SIZE_MIN;
    }
    else
    {
        /* Do nothing. */
    }

    /* Disable write-protection of cluster. */
    p_ccm_cls_reg->CCM_PROT_b.CLS_PROT = (uint32_t) GTM_DISABLE;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set base address (all 16 bits [15:0] are used) */
    p_arp_reg->CCM_ARP_CTRL_b.ADDR = p_arp_cfg->gtm_ccm_arp_base_addr;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set size of protected range (4 bits [19:16]) */
    p_arp_reg->CCM_ARP_CTRL_b.SIZE = arp_size;                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set disable protection mode */
    p_arp_reg->CCM_ARP_CTRL_b.DIS_PROT = (uint32_t) p_arp_cfg->gtm_ccm_arp_dis_prot_mode;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set AEI write protection */
    p_arp_reg->CCM_ARP_CTRL_b.WPROT_AEI = (uint32_t) p_arp_cfg->gtm_ccm_arp_write_prot_aei; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Configure ARP Protection Register - Set individual channel protection bits */
    p_arp_reg->CCM_ARP_PROT_b.WPROT0 = (uint32_t) p_arp_cfg->gtm_ccm_mcs_channel_prot[0U];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arp_reg->CCM_ARP_PROT_b.WPROT1 = (uint32_t) p_arp_cfg->gtm_ccm_mcs_channel_prot[1U];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arp_reg->CCM_ARP_PROT_b.WPROT2 = (uint32_t) p_arp_cfg->gtm_ccm_mcs_channel_prot[2U];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arp_reg->CCM_ARP_PROT_b.WPROT3 = (uint32_t) p_arp_cfg->gtm_ccm_mcs_channel_prot[3U];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arp_reg->CCM_ARP_PROT_b.WPROT4 = (uint32_t) p_arp_cfg->gtm_ccm_mcs_channel_prot[4U];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arp_reg->CCM_ARP_PROT_b.WPROT5 = (uint32_t) p_arp_cfg->gtm_ccm_mcs_channel_prot[5U];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arp_reg->CCM_ARP_PROT_b.WPROT6 = (uint32_t) p_arp_cfg->gtm_ccm_mcs_channel_prot[6U];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_arp_reg->CCM_ARP_PROT_b.WPROT7 = (uint32_t) p_arp_cfg->gtm_ccm_mcs_channel_prot[7U];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection of cluster. */
    p_ccm_cls_reg->CCM_PROT_b.CLS_PROT = (uint32_t) GTM_ENABLE;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}

/*******************************************************************************************************************//**
 * Enable IRQs to be visible outside the GTM-IP.
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 **********************************************************************************************************************/
static void gtm_irq_init (gtm_instance_ctrl_t * const p_instance_ctrl)
{
    uint8_t int_sel;

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Configure interrupt DPLL selection control registers. */
#if (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    for (int_sel = 0U; int_sel < GTM_DPLL_INTSEL_MAX_ENTRIES; int_sel++)
    {
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_DPLL_SEL[int_sel] = p_extend->gtm_dpll_intr_sel[int_sel]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
#endif                                                                                                   /* (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* Configure interrupt selection control registers. */
    for (int_sel = 0U; int_sel < 16U; int_sel++)
    {
 #if (10U == BSP_FEATURE_GTM_INTSEL_NUMBER)
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL0[int_sel] = p_extend->gtm_sub_intr_sel[int_sel];                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL1[int_sel] = p_extend->gtm_sub_intr_sel[(int_sel + 16U)];        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL2[int_sel] = p_extend->gtm_sub_intr_sel[(int_sel + (2U * 16U))]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL3[int_sel] = p_extend->gtm_sub_intr_sel[(int_sel + (3U * 16U))]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL4[int_sel] = p_extend->gtm_sub_intr_sel[(int_sel + (4U * 16U))]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL5[int_sel] = p_extend->gtm_sub_intr_sel[(int_sel + (5U * 16U))]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL6[int_sel] = p_extend->gtm_sub_intr_sel[(int_sel + (6U * 16U))]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL7[int_sel] = p_extend->gtm_sub_intr_sel[(int_sel + (7U * 16U))]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL8[int_sel] = p_extend->gtm_sub_intr_sel[(int_sel + (8U * 16U))]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL9[int_sel] = p_extend->gtm_sub_intr_sel[(int_sel + (9U * 16U))]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
 #elif (3U == BSP_FEATURE_GTM_INTSEL_NUMBER)
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL0[int_sel] = p_extend->gtm_sub_intr_sel[int_sel];
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL1[int_sel] = p_extend->gtm_sub_intr_sel[(int_sel + 16U)];
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL2[int_sel] = p_extend->gtm_sub_intr_sel[(int_sel + (2U * 16U))];
 #endif
    }

    /* Configure interrupt 2 selection control registers. */
    for (int_sel = 0U; int_sel < 4U; int_sel++)
    {
 #if (10U == BSP_FEATURE_GTM_INTSEL_NUMBER)
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL0[int_sel] = p_extend->gtm_sub_intr2_sel[int_sel];               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL1[int_sel] = p_extend->gtm_sub_intr2_sel[(int_sel + 4U)];        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL2[int_sel] = p_extend->gtm_sub_intr2_sel[(int_sel + (2U * 4U))]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL3[int_sel] = p_extend->gtm_sub_intr2_sel[(int_sel + (3U * 4U))]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL4[int_sel] = p_extend->gtm_sub_intr2_sel[(int_sel + (4U * 4U))]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL5[int_sel] = p_extend->gtm_sub_intr2_sel[(int_sel + (5U * 4U))]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL6[int_sel] = p_extend->gtm_sub_intr2_sel[(int_sel + (6U * 4U))]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL7[int_sel] = p_extend->gtm_sub_intr2_sel[(int_sel + (7U * 4U))]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL8[int_sel] = p_extend->gtm_sub_intr2_sel[(int_sel + (8U * 4U))]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL9[int_sel] = p_extend->gtm_sub_intr2_sel[(int_sel + (9U * 4U))]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
 #elif (3U == BSP_FEATURE_GTM_INTSEL_NUMBER)
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL0[int_sel] = p_extend->gtm_sub_intr2_sel[int_sel];
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL1[int_sel] = p_extend->gtm_sub_intr2_sel[(int_sel + 4U)];
 #endif
    }
#endif                                 /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Enable forwarding DPLL IRQs outside the GTM-IP. */
#if (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    for (int_sel = 0U; int_sel < GTM_DPLL_INTSEL_MAX_ENTRIES; int_sel++)
    {
        R_BSP_IrqCfgEnable(p_extend->gtm_dpll_intr_irq[int_sel], p_extend->gtm_dpll_intr_ipl[int_sel], p_instance_ctrl);
    }
#endif                                 /* (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Enable forwarding sub-module IRQs outside the GTM-IP. */
#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    for (int_sel = 0U; int_sel < GTM_INTSEL_MAX_ENTRIES; int_sel++)
    {
        R_BSP_IrqCfgEnable(p_extend->gtm_sub_intr_irq[int_sel], p_extend->gtm_sub_intr_ipl[int_sel], p_instance_ctrl);
    }

    for (int_sel = 0U; int_sel < GTM_INT2SEL_MAX_ENTRIES; int_sel++)
    {
        R_BSP_IrqCfgEnable(p_extend->gtm_sub_intr2_irq[int_sel], p_extend->gtm_sub_intr2_ipl[int_sel], p_instance_ctrl);
    }

#else
    for (int_sel = 0U; int_sel < GTM_INTSEL_MAX_ENTRIES; int_sel++)
    {
        R_BSP_IrqCfgEnable(p_extend->gtm_sub_intr_irq[int_sel], p_extend->gtm_sub_intr_ipl[int_sel], p_instance_ctrl);
    }
#endif                                 /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Enable forwarding core IRQs outside the GTM-IP. */
    for (int_sel = 0U; int_sel < GTM_CORE_INTR_NUMBER; int_sel++)
    {
        R_BSP_IrqCfgEnable(p_extend->gtm_intr_irq[int_sel], p_extend->gtm_intr_ipl[int_sel], p_instance_ctrl);
    }
}

/*******************************************************************************************************************//**
 * Disable IRQs to be visible outside the GTM-IP.
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 **********************************************************************************************************************/
static void gtm_irq_deinit (gtm_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    uint8_t int_sel;

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

#if (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)

    /* De-initialize interrupt DPLL selection control registers. */
    for (int_sel = 0U; int_sel < GTM_DPLL_INTSEL_MAX_ENTRIES; int_sel++)
    {
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_DPLL_SEL[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
#endif                                                                       /* (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* De-initialize interrupt selection control registers. */
    for (int_sel = 0U; int_sel < 16U; int_sel++)
    {
 #if (10U == BSP_FEATURE_GTM_INTSEL_NUMBER)
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL0[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL1[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL2[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL3[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL4[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL5[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL6[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL7[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL8[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL9[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
 #elif (3U == BSP_FEATURE_GTM_INTSEL_NUMBER)
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL0[int_sel] = GTM_ZERO;
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL1[int_sel] = GTM_ZERO;
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ_SEL2[int_sel] = GTM_ZERO;
 #endif
    }

    /* De-initialize interrupt 2 selection control registers. */
    for (int_sel = 0U; int_sel < 4U; int_sel++)
    {
 #if (10U == BSP_FEATURE_GTM_INTSEL_NUMBER)
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL0[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL1[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL2[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL3[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL4[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL5[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL6[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL7[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL8[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL9[int_sel] = GTM_ZERO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
 #elif (3U == BSP_FEATURE_GTM_INTSEL_NUMBER)
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL0[int_sel] = GTM_ZERO;
        p_instance_ctrl->p_gtm0_1_reg->GTM_IRQ2_SEL1[int_sel] = GTM_ZERO;
 #endif
    }
#endif                                 /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Disable forwarding sub-module IRQs outside the GTM-IP. */
#if (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE)
    for (int_sel = 0U; int_sel < GTM_DPLL_INTSEL_MAX_ENTRIES; int_sel++)
    {
        R_BSP_IrqDisable(p_extend->gtm_dpll_intr_irq[int_sel]);
    }
#endif                                 /* (0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    for (int_sel = 0U; int_sel < GTM_INTSEL_MAX_ENTRIES; int_sel++)
    {
        R_BSP_IrqDisable(p_extend->gtm_sub_intr_irq[int_sel]);
    }

    for (int_sel = 0U; int_sel < GTM_INT2SEL_MAX_ENTRIES; int_sel++)
    {
        R_BSP_IrqDisable(p_extend->gtm_sub_intr2_irq[int_sel]);
    }

#else
    for (int_sel = 0U; int_sel < GTM_INTSEL_MAX_ENTRIES; int_sel++)
    {
        R_BSP_IrqDisable(p_extend->gtm_sub_intr_irq[int_sel]);
    }
#endif                                 /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Disable forwarding core IRQs outside the GTM-IP. */
    for (int_sel = 0U; int_sel < GTM_CORE_INTR_NUMBER; int_sel++)
    {
        R_BSP_IrqDisable(p_extend->gtm_intr_irq[int_sel]);
    }
}

/*******************************************************************************************************************//**
 * Get the CMU primary clock source from GTM clock, which is called cluster clock 0.
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 *
 * @return GTM CMU primary clock frequency in Hz with or without divider.
 **********************************************************************************************************************/
static uint32_t gtm_cmu_primary_clock_freq_get (gtm_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    uint32_t sys_freq     = (0U);
    uint32_t cmu_freq     = (0U);
    uint32_t cls0_clk_div = (0U);

    /* Save the GTM ARCH register block. */
    volatile R_GTM0_Type * p_arch_reg = p_instance_ctrl->p_arch_reg; /* PRQA S 3678 # Advisory R-8.13 */

    /* Get cluster 0 clock divider configuration. */
    cls0_clk_div = p_arch_reg->GTM0_CLS_CLK_CFG_b.CLS0_CLK_DIV;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if cluster 0 is disabled or enabled with/without clock divider. */
    if (GTM_ZERO != cls0_clk_div)
    {
        /* Get the GTM clock. */
#if (1U == BSP_FEATURE_GTM_IP_GEN_3)
        sys_freq = R_FSP_SystemClockHzGet(FSP_PRIV_CLOCK_CLK_UHSB);
#elif (1U == BSP_FEATURE_GTM_IP_GEN_4)
        sys_freq = R_FSP_SystemClockHzGet(FSP_PRIV_CLOCK_CLK_GTM);
#endif

        /* Calculate CMU primary clock. */
        cmu_freq = sys_freq / cls0_clk_div;
    }
    else
    {
        /* Cluster 0 is disabled. Therefore, the clock is zero. */
    }

    return cmu_freq;
}

/*******************************************************************************************************************//**
 * Get the CMU global clock resolution signal.
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 *
 * @return GTM CMU global clock resolution frequency in Hz.
 **********************************************************************************************************************/
static uint32_t gtm_cmu_gclk_freq_get (gtm_instance_ctrl_t * const p_instance_ctrl)
{
    uint32_t cmu_gclk_freq = (0U);
    uint32_t cmu_gclk_num  = (1U);
    uint32_t cmu_gclk_den  = (1U);

    /* Save the CMU register block. */
    volatile R_GTM0_CMU_Type * p_cmu_reg = p_instance_ctrl->p_cmu_reg;                      /* PRQA S 3678 # Advisory R-8.13 */

    /* Get numerator and denominator configuration of global clock resolution. */
    cmu_gclk_num = p_cmu_reg->CMU_GCLK_NUM;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    cmu_gclk_den = p_cmu_reg->CMU_GCLK_DEN;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Calculate gclk resolution. */
    float const cmu_gclk_freq_f =                                                           /* PRQA S 5209 # Advisory D-4.6 */
                                  (float) gtm_cmu_primary_clock_freq_get(p_instance_ctrl) * /* PRQA S 5209 # Advisory D-4.6 */
                                  ((float) cmu_gclk_den / (float) cmu_gclk_num);            /* PRQA S 5209 # Advisory D-4.6 */
    cmu_gclk_freq = (uint32_t) cmu_gclk_freq_f;

    return cmu_gclk_freq;
}

/*******************************************************************************************************************//**
 * Get the CMU configurable clock resolution signal [x:x].
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 * @param[in]  clk_num      GTM CMU configurable clock resolution generator.
 *
 * @return GTM CMU configurable clock resolution frequency [x:x] in Hz.
 **********************************************************************************************************************/
static uint32_t gtm_cmu_clk_freq_get (gtm_instance_ctrl_t * const p_instance_ctrl, gtm_cmu_clk_res_type_t clk_num)
{
    uint32_t cmu_clk_res_en   = (0U);
    uint32_t cmu_clk_res_freq = (0U);

    /* Save the CMU register block. */
    volatile R_GTM0_CMU_Type * p_cmu_reg = p_instance_ctrl->p_cmu_reg;                                                  /* PRQA S 3678 # Advisory R-8.13 */

    /* Get the enable status of current clock resolution. */
    cmu_clk_res_en = ((p_cmu_reg->CMU_CLK_EN >> (((uint32_t) clk_num * 2U) + GTM_CMU_EN_CLK_BIT_POS)) & GTM_MASK_2BIT); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    switch (clk_num)
    {
        case GTM_CMU_CLK_RES_7:
        {
            /* Check if current clock resolution is enabled. */
            if (GTM_CMU_EN_CLK_STATUS_ENABLED == (gtm_cmu_en_clk_t) cmu_clk_res_en)                                     /* PRQA S 4342 # Advisory R-10.5 */
            {
                /* Get source selection. */
                gtm_cmu_clk_sel_t clk_sel = (gtm_cmu_clk_sel_t) p_cmu_reg->CMU_CLK_7_CTRL_b.CLK_SEL;                    /* PRQA S 0662, 4342, 1710 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5, Advisory D-4.5 */

                /* Get input clock resolution. */
                gtm_cmu_clk_ext_div_t clk_ext_div = (gtm_cmu_clk_ext_div_t) p_cmu_reg->CMU_CLK_CTRL_b.CLK7_EXT_DIVIDER; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

                /* Get clock count value. */
                uint32_t clk_cnt = (p_cmu_reg->CMU_CLK_7_CTRL_b.CLK_CNT + 1U);                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                if ((GTM_CMU_CLK_SEL_INTERNAL == clk_sel) && (GTM_CMU_CLK_EXT_DIV_GCLK_EN == clk_ext_div))
                {
                    cmu_clk_res_freq = gtm_cmu_gclk_freq_get(p_instance_ctrl) / clk_cnt;
                }
                else if ((GTM_CMU_CLK_SEL_INTERNAL == clk_sel) && (GTM_CMU_CLK_EXT_DIV_ECLK1_EN == clk_ext_div))
                {
                    cmu_clk_res_freq = gtm_cmu_eclk_freq_get(p_instance_ctrl, GTM_CMU_ECLK_RES_1) / clk_cnt;
                }
                else
                {
                    /* Do nothing. */
                }
            }
            else
            {
                /* Clock is disabled. */
            }

            break;
        }

        case GTM_CMU_CLK_RES_6:
        {
            /* Check if current clock resolution is enabled. */
            if (GTM_CMU_EN_CLK_STATUS_ENABLED == (gtm_cmu_en_clk_t) cmu_clk_res_en)                                     /* PRQA S 4342 # Advisory R-10.5 */
            {
                /* Get source selection. */
                gtm_cmu_clk_sel_t clk_sel = (gtm_cmu_clk_sel_t) p_cmu_reg->CMU_CLK_6_CTRL_b.CLK_SEL;                    /* PRQA S 0662, 4342, 1710 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5, Advisory D-4.5 */

                /* Get input clock resolution. */
                gtm_cmu_clk_ext_div_t clk_ext_div = (gtm_cmu_clk_ext_div_t) p_cmu_reg->CMU_CLK_CTRL_b.CLK6_EXT_DIVIDER; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

                /* Get clock count value. */
                uint32_t clk_cnt = (p_cmu_reg->CMU_CLK_6_CTRL_b.CLK_CNT + 1U);                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                if ((GTM_CMU_CLK_SEL_INTERNAL == clk_sel) && (GTM_CMU_CLK_EXT_DIV_GCLK_EN == clk_ext_div))
                {
                    cmu_clk_res_freq = gtm_cmu_gclk_freq_get(p_instance_ctrl) / clk_cnt;
                }
                else if ((GTM_CMU_CLK_SEL_INTERNAL == clk_sel) && (GTM_CMU_CLK_EXT_DIV_ECLK1_EN == clk_ext_div))
                {
                    cmu_clk_res_freq = gtm_cmu_eclk_freq_get(p_instance_ctrl, GTM_CMU_ECLK_RES_1) / clk_cnt;
                }
                else
                {
                    /* Do nothing. */
                }
            }
            else
            {
                /* Clock is disabled. */
            }

            break;
        }

        case GTM_CMU_CLK_RES_5:
        case GTM_CMU_CLK_RES_4:
        case GTM_CMU_CLK_RES_3:
        case GTM_CMU_CLK_RES_2:
        case GTM_CMU_CLK_RES_1:
        case GTM_CMU_CLK_RES_0:
        default:                                                                                                         // GTM_CMU_CLK_RES_0..GTM_CMU_CLK_RES_5
        {
            /* Check if current clock resolution is enabled. */
            if (GTM_CMU_EN_CLK_STATUS_ENABLED == (gtm_cmu_en_clk_t) cmu_clk_res_en)                                      /* PRQA S 4342 # Advisory R-10.5 */
            {
                /* Get input clock resolution. */
                uint32_t const        clk_ext_div_val = (p_cmu_reg->CMU_CLK_CTRL >> (uint32_t) clk_num) & GTM_MASK_1BIT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                gtm_cmu_clk_ext_div_t clk_ext_div     = (gtm_cmu_clk_ext_div_t) clk_ext_div_val;                         /* PRQA S 4342 # Advisory R-10.5 */

                /* Get clock count value. */
                uint32_t clk_cnt = (p_cmu_reg->CMU_CLK_X_CTRL_b[clk_num].CLK_CNT + 1U);                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                if (GTM_CMU_CLK_EXT_DIV_GCLK_EN == clk_ext_div)
                {
                    cmu_clk_res_freq = gtm_cmu_gclk_freq_get(p_instance_ctrl) / clk_cnt;
                }
                else
                {
                    cmu_clk_res_freq = gtm_cmu_eclk_freq_get(p_instance_ctrl, GTM_CMU_ECLK_RES_1) / clk_cnt;
                }
            }
            else
            {
                /* Clock is disabled. */
            }

            break;
        }
    }

    return cmu_clk_res_freq;
}

/*******************************************************************************************************************//**
 * Get the CMU external clock signal [x:x].
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 * @param[in]  eclk_num         GTM CMU external clock resolution generator.
 *
 * @return GTM CMU external clock frequency [x:x] in Hz.
 **********************************************************************************************************************/
static uint32_t gtm_cmu_eclk_freq_get (gtm_instance_ctrl_t * const p_instance_ctrl, gtm_cmu_eclk_res_type_t eclk_num)
{
    uint32_t cmu_eclk_en   = (0U);
    uint32_t cmu_eclk_freq = (0U);
    uint32_t cmu_eclk_num  = (0U);
    uint32_t cmu_eclk_den  = (0U);

    /* Save the CMU register block. */
    volatile R_GTM0_CMU_Type * p_cmu_reg = p_instance_ctrl->p_cmu_reg;                                                 /* PRQA S 3678 # Advisory R-8.13 */

    /* Get the enable status of current external clock. */
    cmu_eclk_en = ((p_cmu_reg->CMU_CLK_EN >> (((uint32_t) eclk_num * 2U) + GTM_CMU_EN_ECLK_BIT_POS)) & GTM_MASK_2BIT); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    switch (eclk_num)
    {
        case GTM_CMU_ECLK_RES_0:
        {
            /* Check if current external clock is enabled. */
            if (GTM_CMU_EN_CLK_STATUS_ENABLED == (gtm_cmu_en_clk_t) cmu_eclk_en)                        /* PRQA S 4342 # Advisory R-10.5 */
            {
                cmu_eclk_num = p_cmu_reg->CMU_ECLK_0_NUM;                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                cmu_eclk_den = p_cmu_reg->CMU_ECLK_0_DEN;                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                float const cmu_eclk_freq_f =                                                           /* PRQA S 5209 # Advisory D-4.6 */
                                              (float) gtm_cmu_primary_clock_freq_get(p_instance_ctrl) * /* PRQA S 5209 # Advisory D-4.6 */
                                              ((float) cmu_eclk_den / (float) cmu_eclk_num);            /* PRQA S 5209 # Advisory D-4.6 */
                cmu_eclk_freq = (uint32_t) cmu_eclk_freq_f;
            }
            else
            {
                /* Clock is disabled. */
            }

            break;
        }

        case GTM_CMU_ECLK_RES_1:
        {
            /* Check if current external clock is enabled. */
            if (GTM_CMU_EN_CLK_STATUS_ENABLED == (gtm_cmu_en_clk_t) cmu_eclk_en)                        /* PRQA S 4342 # Advisory R-10.5 */
            {
                cmu_eclk_num = p_cmu_reg->CMU_ECLK_1_NUM;                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                cmu_eclk_den = p_cmu_reg->CMU_ECLK_1_DEN;                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                float const cmu_eclk_freq_f =                                                           /* PRQA S 5209 # Advisory D-4.6 */
                                              (float) gtm_cmu_primary_clock_freq_get(p_instance_ctrl) * /* PRQA S 5209 # Advisory D-4.6 */
                                              ((float) cmu_eclk_den / (float) cmu_eclk_num);            /* PRQA S 5209 # Advisory D-4.6 */
                cmu_eclk_freq = (uint32_t) cmu_eclk_freq_f;
            }
            else
            {
                /* Clock is disabled. */
            }

            break;
        }

        case GTM_CMU_ECLK_RES_2:
        {
            /* Check if current external clock is enabled. */
            if (GTM_CMU_EN_CLK_STATUS_ENABLED == (gtm_cmu_en_clk_t) cmu_eclk_en)                        /* PRQA S 4342 # Advisory R-10.5 */
            {
                cmu_eclk_num = p_cmu_reg->CMU_ECLK_2_NUM;                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                cmu_eclk_den = p_cmu_reg->CMU_ECLK_2_DEN;                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                float const cmu_eclk_freq_f =                                                           /* PRQA S 5209 # Advisory D-4.6 */
                                              (float) gtm_cmu_primary_clock_freq_get(p_instance_ctrl) * /* PRQA S 5209 # Advisory D-4.6 */
                                              ((float) cmu_eclk_den / (float) cmu_eclk_num);            /* PRQA S 5209 # Advisory D-4.6 */
                cmu_eclk_freq = (uint32_t) cmu_eclk_freq_f;
            }
            else
            {
                /* Clock is disabled. */
            }

            break;
        }

        default:
        {
            /* Do nothing. */
            break;
        }
    }

    return cmu_eclk_freq;
}

#if (0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE)

/*******************************************************************************************************************//**
 * Get the CMU fixed clock resolution signal [x:x].
 *
 * @param[in]  p_instance_ctrl  Instance control block.
 * @param[in]  fxclk_num        GTM CMU fixed clock resolution generator.
 *
 * @return GTM CMU fixed clock resolution frequency [x:x] in Hz.
 **********************************************************************************************************************/
static uint32_t gtm_cmu_fxclk_freq_get (gtm_instance_ctrl_t * const p_instance_ctrl, gtm_cmu_fxclk_res_type_t fxclk_num)
{
    uint32_t cmu_fxclk_en   = (0U);
    uint32_t cmu_fxclk_freq = (0U);

    /* Save the CMU register block. */
    volatile R_GTM0_CMU_Type * p_cmu_reg = p_instance_ctrl->p_cmu_reg;                               /* PRQA S 3678 # Advisory R-8.13 */

    /* Get the enable status of fixed clock resolution. */
    cmu_fxclk_en = ((p_cmu_reg->CMU_CLK_EN >> GTM_CMU_EN_FXCLK_BIT_POS) & GTM_MASK_2BIT);            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if current clock resolution is enabled. */
    if (GTM_CMU_EN_CLK_STATUS_ENABLED == (gtm_cmu_en_clk_t) cmu_fxclk_en)                            /* PRQA S 4342 # Advisory R-10.5 */
    {
        /* Get source selection. */
        gtm_cmu_fxclk_sel_t fxclk_sel = (gtm_cmu_fxclk_sel_t) p_cmu_reg->CMU_FXCLK_CTRL_b.FXCLK_SEL; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */

        /* Get the input fixed clock. */
        if (GTM_CMU_FXCLK_SEL_GCLK_EN == fxclk_sel)
        {
            cmu_fxclk_freq = gtm_cmu_gclk_freq_get(p_instance_ctrl);
        }
        else
        {
            uint32_t const cmu_fxclk_res_index = (uint32_t) fxclk_sel - 1U;

            cmu_fxclk_freq =
                gtm_cmu_clk_freq_get(p_instance_ctrl, (gtm_cmu_clk_res_type_t) cmu_fxclk_res_index); /* PRQA S 4342 # Advisory R-10.5 */
        }

        switch (fxclk_num)
        {
            case GTM_CMU_FXCLK_RES_0:
            {
                cmu_fxclk_freq = cmu_fxclk_freq / GTM_CMU_FXCLK_DIV_1;
                break;
            }

            case GTM_CMU_FXCLK_RES_1:
            {
                cmu_fxclk_freq = cmu_fxclk_freq / GTM_CMU_FXCLK_DIV_16;
                break;
            }

            case GTM_CMU_FXCLK_RES_2:
            {
                cmu_fxclk_freq = cmu_fxclk_freq / GTM_CMU_FXCLK_DIV_256;
                break;
            }

            case GTM_CMU_FXCLK_RES_3:
            {
                cmu_fxclk_freq = cmu_fxclk_freq / GTM_CMU_FXCLK_DIV_4096;
                break;
            }

            case GTM_CMU_FXCLK_RES_4:
            {
                cmu_fxclk_freq = cmu_fxclk_freq / GTM_CMU_FXCLK_DIV_65536;
                break;
            }

            default:
            {
                /* Do nothing. */
                break;
            }
        }
    }
    else
    {
        /* Do nothing. */
    }

    return cmu_fxclk_freq;
}

#endif                                                                                                       /* (0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

/*******************************************************************************************************************//**
 * Calls user callback.
 **********************************************************************************************************************/
static void gtm_call_callback (gtm_instance_ctrl_t * p_instance_ctrl, timer_event_t event, uint32_t counter) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Setup parameters for the user-supplied callback function. */
    timer_callback_args_t callback_args;

    /* Store callback arguments in memory provided by user if available.  This allows callback arguments to be
     * stored in non-secure memory so they can be accessed by a non-secure callback function. */
    timer_callback_args_t * p_args = p_instance_ctrl->p_callback_memory;
    if (NULL == p_args)
    {
        /* Store on stack */
        p_args = &callback_args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        callback_args = *p_args;
    }

    p_args->event     = event;
    p_args->capture   = counter;
    p_args->p_context = p_instance_ctrl->p_context;

    /* If the project is not Trustzone Secure, no need to change security status in order to call the callback. */
    p_instance_ctrl->p_callback(p_args);

    if (NULL != p_instance_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_instance_ctrl->p_callback_memory = callback_args;
    }
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/

/* To handle IRQs from infrastructural and safety components: AEI, ARU, BRC, CMP. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    uint32_t icm_irqg_status = (0U);
    uint32_t int_notify      = (0U);
    uint32_t int_factor      = (0U);

    /*********************************************************************************************
     * Determine whether the interrupt source is AEI.
     ********************************************************************************************/

    /* AEI interrupt notifications are recorded in ICM_IRQG_0[4].
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_0 >> 4U) & 0x1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if AEI is responsible for current IRQ signal. */
    if (GTM_ZERO != icm_irqg_status)
    {
        /* Get interrupt notification. */
        int_notify  = p_instance_ctrl->p_arch_reg->GTM0_IRQ_NOTIFY; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int_notify &= p_instance_ctrl->p_arch_reg->GTM0_IRQ_EN;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Handle every pending interrupt factor. */
        while (GTM_ZERO != int_notify)
        {
            /* Identify interrupt factor. */
            int_factor = __CLZ(__RBIT(int_notify));

            /* Clear interrupt by writing to value "1" corresponding bit. */
            p_instance_ctrl->p_arch_reg->GTM0_IRQ_NOTIFY = (1UL << int_factor); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Mark the factor as handled. */
            int_notify &= ~(1UL << int_factor);
        }
    }
    else
    {
        /* Do nothing. */
    }

    /*********************************************************************************************
     * Determine whether the interrupt source is ARU.
     ********************************************************************************************/

    /* ARU interrupt notifications are recorded in ICM_IRQG_0[0..2].
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_0 & 0x7U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if ARU is responsible for current IRQ signal. */
    if (GTM_ZERO != icm_irqg_status)
    {
        /* Get interrupt notification. */
        int_notify  = p_instance_ctrl->p_aru_reg->ARU_IRQ_NOTIFY; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int_notify &= p_instance_ctrl->p_aru_reg->ARU_IRQ_EN;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Handle every pending interrupt factor. */
        while (GTM_ZERO != int_notify)
        {
            /* Identify interrupt factor. */
            int_factor = __CLZ(__RBIT(int_notify));

            /* Clear interrupt by writing to value "1" corresponding bit. */
            p_instance_ctrl->p_aru_reg->ARU_IRQ_NOTIFY = (1UL << int_factor); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Mark the factor as handled. */
            int_notify &= ~(1UL << int_factor);
        }
    }
    else
    {
        /* Do nothing. */
    }

#if (0U < BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE)

    /*********************************************************************************************
     * Determine whether the interrupt source is BRC.
     ********************************************************************************************/

    /* BRC interrupt notifications are recorded in ICM_IRQG_0[3].
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_0 >> 3U) & 0x1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if BRC is responsible for current IRQ signal. */
    if (GTM_ZERO != icm_irqg_status)
    {
        /* Get interrupt notification. */
        int_notify  = p_instance_ctrl->p_brc_reg->BRC_IRQ_NOTIFY; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int_notify &= p_instance_ctrl->p_brc_reg->BRC_IRQ_EN;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Handle every pending interrupt factor. */
        while (GTM_ZERO != int_notify)
        {
            /* Identify interrupt factor. */
            int_factor = __CLZ(__RBIT(int_notify));

            /* Clear interrupt by writing to value "1" corresponding bit. */
            p_instance_ctrl->p_brc_reg->BRC_IRQ_NOTIFY = (1UL << int_factor); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Mark the factor as handled. */
            int_notify &= ~(1UL << int_factor);
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* (0U < BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is CMP.
     ********************************************************************************************/

    /* CMP interrupt notifications are recorded in ICM_IRQG_0[5].
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_0 >> 5U) & 0x1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if CMP is responsible for current IRQ signal. */
    if (GTM_ZERO != icm_irqg_status)
    {
        /* Get interrupt notification. */
        int_notify  = p_instance_ctrl->p_cmp_reg->CMP_IRQ_NOTIFY; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int_notify &= p_instance_ctrl->p_cmp_reg->CMP_IRQ_EN;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Handle every pending interrupt factor. */
        while (GTM_ZERO != int_notify)
        {
            /* Identify interrupt factor. */
            int_factor = __CLZ(__RBIT(int_notify));

            /* Clear interrupt by writing to value "1" corresponding bit. */
            p_instance_ctrl->p_cmp_reg->CMP_IRQ_NOTIFY = (1UL << int_factor); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Mark the factor as handled. */
            int_notify &= ~(1UL << int_factor);
        }
    }
    else
    {
        /* Do nothing. */
    }

    /* Invoke the gtm common callback. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle error IRQs for AEI, BRC, CMP, TIM, MCS, DPLL, SPE and FIFO. */
BSP_INTERRUPT_ATTRIBUTE void gtm_err_int_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

    uint32_t icm_irqg_status = (0U);
    uint32_t icm_irqg_factor = (0U);
    uint32_t eint_instance   = (0U);
    uint32_t eint_notify     = (0U);
    uint32_t eint_factor     = (0U);

    /*********************************************************************************************
     * Determine whether the error interrupt source is AEI.
     ********************************************************************************************/

    /* AEI error interrupt notifications are recorded in ICM_IRQG_MEI[0].
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_MEI & 0x1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if AEI is responsible for current EIRQ signal. */
    if (GTM_ZERO != icm_irqg_status)
    {
        /* Get error interrupt notification. */
        eint_notify  = p_instance_ctrl->p_arch_reg->GTM0_IRQ_NOTIFY; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        eint_notify &= p_instance_ctrl->p_arch_reg->GTM0_EIRQ_EN;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Handle every pending error interrupt factor. */
        while (GTM_ZERO != eint_notify)
        {
            /* Identify error interrupt factor. */
            eint_factor = __CLZ(__RBIT(eint_notify));

            /* Clear error interrupt by writing to value "1" corresponding bit. */
            p_instance_ctrl->p_arch_reg->GTM0_IRQ_NOTIFY = (1UL << eint_factor); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Mark the factor as handled. */
            eint_notify &= ~(1UL << eint_factor);
        }
    }
    else
    {
        /* Do nothing. */
    }

#if (0U < BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE)

    /*********************************************************************************************
     * Determine whether the error interrupt source is BRC.
     ********************************************************************************************/

    /* BRC error interrupt notifications are recorded in ICM_IRQG_MEI[1].
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_MEI >> 1U) & 0x1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if BRC is responsible for current EIRQ signal. */
    if (GTM_ZERO != icm_irqg_status)
    {
        /* Get error interrupt notification. */
        eint_notify  = p_instance_ctrl->p_brc_reg->BRC_IRQ_NOTIFY; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        eint_notify &= p_instance_ctrl->p_brc_reg->BRC_EIRQ_EN;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Handle every pending error interrupt factor. */
        while (GTM_ZERO != eint_notify)
        {
            /* Identify error interrupt factor. */
            eint_factor = __CLZ(__RBIT(eint_notify));

            /* Clear error interrupt by writing to value "1" corresponding bit. */
            p_instance_ctrl->p_brc_reg->BRC_IRQ_NOTIFY = (1UL << eint_factor); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Mark the factor as handled. */
            eint_notify &= ~(1UL << eint_factor);
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* (0U < BSP_FEATURE_GTM_BRC_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the error interrupt source is CMP.
     ********************************************************************************************/

    /* CMP error interrupt notifications are recorded in ICM_IRQG_MEI[24].
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_MEI >> 24U) & 0x1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if CMP is responsible for current EIRQ signal. */
    if (GTM_ZERO != icm_irqg_status)
    {
        /* Get error interrupt notification. */
        eint_notify  = p_instance_ctrl->p_cmp_reg->CMP_IRQ_NOTIFY; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        eint_notify &= p_instance_ctrl->p_cmp_reg->CMP_EIRQ_EN;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Handle every pending error interrupt factor. */
        while (GTM_ZERO != eint_notify)
        {
            /* Identify error interrupt factor. */
            eint_factor = __CLZ(__RBIT(eint_notify));

            /* Clear error interrupt by writing to value "1" corresponding bit. */
            p_instance_ctrl->p_cmp_reg->CMP_IRQ_NOTIFY = (1UL << eint_factor); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Mark the factor as handled. */
            eint_notify &= ~(1UL << eint_factor);
        }
    }
    else
    {
        /* Do nothing. */
    }

    /*********************************************************************************************
     * Determine whether the error interrupt source is TIM.
     ********************************************************************************************/
#if ((0U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED))

    /* TIM error interrupt notifications are recorded in ICM_IRQG_MEI[4..11] with respect to TIM0..TIM7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_MEI >> 4U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if TIM is responsible for current EIRQ signal. */
    if (GTM_ZERO != icm_irqg_status)
    {
        /* Identify which TIM unit. */
        icm_irqg_factor = __CLZ(__RBIT(icm_irqg_status));

        /* Each TIM unit includes 8 instances corresponding to 8 channels 0..7.
         * Error interrupt of TIM channels are recorded in ICM_IRQG_CEI1 (TIM0..TIM3) and ICM_IRQG_CEI2 (TIM4..TIM7).
         * Update error interrupt notification of TIM channels.
         */
        if (4U > icm_irqg_factor)                                                                                     // TIM0, TIM1, TIM2, TIM3
        {
            icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_CEI1 >> (icm_irqg_factor * 8U)) & 0xFFU);        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else // TIM4, TIM5, TIM6, TIM7
        {
            icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_CEI2 >> ((icm_irqg_factor - 4U) * 8U)) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* Identify which TIM instance. */
        eint_instance = (icm_irqg_factor * 8U) + (__CLZ(__RBIT(icm_irqg_status)));

        /* Check if a channel error is pending and the instance is valid.
         * The pending check must come first: when no channel error is recorded, the identified instance is
         * out of range and must not be used to index the ISR context table.
         */
        if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_tim_isr_context[eint_instance]))
        {
            /* Save the current instance control pointer. */
            gtm_tim_instance_ctrl_t * p_tim_ctrl = (gtm_tim_instance_ctrl_t *) gp_gtm_tim_isr_context[eint_instance]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

            /* Get error interrupt notification. */
            eint_notify  = p_tim_ctrl->p_tim_channel_cls->TIM_CH_IRQ_NOTIFY;                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            eint_notify &= p_tim_ctrl->p_tim_channel_cls->TIM_CH_EIRQ_EN;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Call submodule interrupt handler. */
            gtm_tim_int_isr(gp_gtm_tim_isr_context[eint_instance]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

            /* Notify that submodule callback will be invoked. */
            use_gtm_common_callback = false;
        }
        else
        {
            /* Do nothing. */
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((0U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the error interrupt source is MCS.
     ********************************************************************************************/
#if ((0U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))

    /* MCS error interrupt notifications are recorded in ICM_IRQG_MEI[12..19] with respect to MCS0..MCS7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_MEI >> 12U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if MCS is responsible for current EIRQ signal. */
    if (GTM_ZERO != icm_irqg_status)
    {
        /* Identify which MCS unit. */
        icm_irqg_factor = __CLZ(__RBIT(icm_irqg_status));

        /* Each MCS unit includes 8 channels 0..7.
         * Error interrupt of MCS channels are recorded in ICM_IRQG_CEI3 (MCS0..MCS3) and ICM_IRQG_CEI4 (MCS4..MCS7).
         * Update error interrupt notification of MCS channels.
         */
        if (4U > icm_irqg_factor)                                                                                     // MCS0, MCS1, MCS2, MCS3
        {
            icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_CEI3 >> (icm_irqg_factor * 8U)) & 0xFFU);        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else // MCS4, MCS5, MCS6, MCS7
        {
            icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_CEI4 >> ((icm_irqg_factor - 4U) * 8U)) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* Identify which MCS instance. */
        eint_instance = icm_irqg_factor;

        /* Check if a channel error is pending and the instance is valid.
         * The pending check must come first: when no channel error is recorded, the identified channel is
         * out of range and must not be passed to the submodule handler.
         */
        if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_mcs_isr_context[eint_instance]))
        {
            /* Identify which MCS channel. */
            eint_factor = __CLZ(__RBIT(icm_irqg_status));

            /* Call submodule interrupt handler. */
            gtm_mcs_e_int_isr(gp_gtm_mcs_isr_context[eint_instance], (gtm_mcs_channel_t) eint_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

            /* Notify that submodule callback will be invoked. */
            use_gtm_common_callback = false;
        }
        else
        {
            /* Do nothing. */
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((0U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the error interrupt source is SPE.
     ********************************************************************************************/
#if ((0U < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE) && (1U == GTM_SPE_INSTANCE_USED))

    /* SPE error interrupt notifications are recorded in ICM_IRQG_SPE_CEI[0..4] with respect to SPE0..SPE4.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = p_instance_ctrl->p_icm_reg->ICM_IRQG_SPE_CEI; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if SPE is responsible for current EIRQ signal. */
    if (GTM_ZERO != icm_irqg_status)
    {
        /* Identify which SPE unit. */
        eint_instance = __CLZ(__RBIT(icm_irqg_status));

        /* Check if instance is valid. */
        if (NULL != gp_gtm_spe_isr_context[eint_instance])
        {
            /* Save the current instance control pointer. */
            gtm_spe_instance_ctrl_t * p_spe_ctrl = (gtm_spe_instance_ctrl_t *) gp_gtm_spe_isr_context[eint_instance]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

            /* Get error interrupt notification. */
            eint_notify  = p_spe_ctrl->p_spe_cls_reg->SPE_IRQ_NOTIFY;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            eint_notify &= p_spe_ctrl->p_spe_cls_reg->SPE_EIRQ_EN;                                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Call submodule interrupt handler. */
            gtm_spe_int_isr(gp_gtm_spe_isr_context[eint_instance]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

            /* Notify that submodule callback will be invoked. */
            use_gtm_common_callback = false;
        }
        else
        {
            /* Do nothing. */
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((0U < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE) && (1U == GTM_SPE_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the error interrupt source is PSM0.
     ********************************************************************************************/
#if ((0U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE) && (1U == GTM_PSM_INSTANCE_USED))

    /* PSM error interrupt notifications are recorded in ICM_IRQG_PSM_0_CEI[0..7] with respect to PSM0 channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_PSM_0_CEI & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if PSM0 is responsible for current EIRQ signal. */
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_psm_isr_context[0U]))
    {
        /* Identify which PSM0 channel. */
        icm_irqg_factor = __CLZ(__RBIT(icm_irqg_status));

        /* Call submodule interrupt handler. */
        gtm_psm_int_isr(gp_gtm_psm_isr_context[0U], (gtm_psm_fifo_channel_t) icm_irqg_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((0U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE) && (1U == GTM_PSM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the error interrupt source is PSM1.
     ********************************************************************************************/
#if ((1U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE) && (1U == GTM_PSM_INSTANCE_USED))

    /* PSM error interrupt notifications are recorded in ICM_IRQG_PSM_0_CEI[8..15] with respect to PSM1 channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_PSM_0_CEI >> 8U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if PSM1 is responsible for current EIRQ signal. */
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_psm_isr_context[1U]))
    {
        /* Identify which PSM1 channel. */
        icm_irqg_factor = __CLZ(__RBIT(icm_irqg_status));

        /* Call submodule interrupt handler. */
        gtm_psm_int_isr(gp_gtm_psm_isr_context[1U], (gtm_psm_fifo_channel_t) icm_irqg_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((1U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE) && (1U == GTM_PSM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the error interrupt source is PSM2.
     ********************************************************************************************/
#if ((2U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE) && (1U == GTM_PSM_INSTANCE_USED))

    /* PSM error interrupt notifications are recorded in ICM_IRQG_PSM_0_CEI[16..23] with respect to PSM2 channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_PSM_0_CEI >> 16U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if PSM2 is responsible for current EIRQ signal. */
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_psm_isr_context[2U]))
    {
        /* Identify which PSM2 channel. */
        icm_irqg_factor = __CLZ(__RBIT(icm_irqg_status));

        /* Call submodule interrupt handler. */
        gtm_psm_int_isr(gp_gtm_psm_isr_context[2U], (gtm_psm_fifo_channel_t) icm_irqg_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((2U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE) && (1U == GTM_PSM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the error interrupt source is DPLL.
     ********************************************************************************************/
#if ((0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE) && (1U == GTM_DPLL_MAP_INSTANCE_USED))

    /* DPLL error interrupt notifications are recorded in ICM_IRQG_MEI[25].
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_MEI >> 25U) & 0x1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if DPLL is responsible for current EIRQ signal. */
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_dpll_isr_context[0U]))
    {
        /* Save the current instance control pointer. */
        gtm_dpll_instance_ctrl_t * p_dpll_ctrl = (gtm_dpll_instance_ctrl_t *) gp_gtm_dpll_isr_context[0U]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        /* Get error interrupt notification. */
        eint_notify  = p_dpll_ctrl->p_dpll_reg->DPLL_IRQ_NOTIFY;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        eint_notify &= p_dpll_ctrl->p_dpll_reg->DPLL_EIRQ_EN;                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Call submodule interrupt handler. */
        dpll_int_isr(gp_gtm_dpll_isr_context[0U]);                                                         /* PRQA S 0317 # Advisory R-11.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE) && (1U == GTM_DPLL_MAP_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

    /* To avoid build warnings. */
    (void) icm_irqg_factor;
    (void) eint_instance;

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle IRQs for submodules: TIM0, TOM0, ATOM0, MCS0, SPE0. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_0 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

    uint32_t icm_irqg_status = (0U);
    uint32_t icm_irqg_valid  = (0U);
    uint32_t int_notify      = (0U);

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t intsel_idx  = (0U);
    uint32_t intsel_val  = (0U);
    uint32_t intsel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt selection j (GTM_IRQ_SEL0j) of current IRQ signal. */
    for (uint8_t idx = 0U; idx <= 15U; idx++)                                                            /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr_irq[idx])
        {
            intsel_idx = idx;
            intsel_val = p_extend->gtm_sub_intr_sel[intsel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is TIM0.
     ********************************************************************************************/
#if ((0U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TIM interrupt selection is configured in GTM_IRQ_SELij[0..7] with respect to channel 0..7. */
    intsel_mask = (intsel_val & 0xFFU);
 #endif

    /* TIM0 interrupt notifications are recorded in ICM_IRQG_2[0..7] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_2 >> 0U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if TIM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if (GTM_ZERO != (icm_irqg_status & intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* TIM0 channel 0..7 instances in the isr context table are in range [0..7] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> chn) & 0x1U);
 #endif

            if ((NULL != gp_gtm_tim_isr_context[chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_tim_instance_ctrl_t * p_tim_ctrl = (gtm_tim_instance_ctrl_t *) gp_gtm_tim_isr_context[chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_tim_ctrl->p_tim_channel_cls->TIM_CH_IRQ_NOTIFY;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_tim_ctrl->p_tim_channel_cls->TIM_CH_IRQ_EN;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_tim_int_isr(gp_gtm_tim_isr_context[chn]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((0U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is TOM0.
     ********************************************************************************************/
#if ((0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) && (1U == GTM_TOM_TDTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TOM interrupt selection is configured in GTM_IRQ_SELij[8..15] with respect to channel 0..15 (grouping each 2 channels into 1). */
    intsel_mask = ((intsel_val >> 8U) & 0xFFU);
 #endif

    /* TOM0 interrupt notifications are recorded in ICM_IRQG_TOM_[0]_CI[0..15] with respect to channel 0..15.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_TOM_CI[0U] >> 0U) & 0xFFFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if TOM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != icm_irqg_status) && (GTM_ZERO != intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* TOM0 channel 0..15 instances in the isr context table are in range [0..15] respectively. */
        for (uint8_t chn = 0U; chn <= 15U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> (chn >> 1)) & 0x1U);
 #endif

            if ((NULL != gp_gtm_tom_isr_context[chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_tom_instance_ctrl_t * p_tom_ctrl = (gtm_tom_instance_ctrl_t *) gp_gtm_tom_isr_context[chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_tom_ctrl->p_tom_channel->TOM_CH_IRQ_NOTIFY;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_tom_ctrl->p_tom_channel->TOM_CH_IRQ_EN;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_tom_int_isr(gp_gtm_tom_isr_context[chn]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((0U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) && (1U == GTM_TOM_TDTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is ATOM0.
     ********************************************************************************************/
#if ((0U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* ATOM interrupt selection is configured in GTM_IRQ_SELij[16..19] with respect to channel 0..7 (grouping each 2 channels into 1). */
    intsel_mask = ((intsel_val >> 16U) & 0xFU);
 #endif

    /* ATOM0 interrupt notifications are recorded in ICM_IRQG_ATOM_[0]_CI[0..7] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_ATOM_CI[0U] >> 0U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if ATOM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != icm_irqg_status) && (GTM_ZERO != intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* ATOM0 channel 0..7 instances in the isr context table are in range [0..7] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> (chn >> 1)) & 0x1U);
 #endif

            if ((NULL != gp_gtm_atom_isr_context[chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_atom_instance_ctrl_t * p_atom_ctrl = (gtm_atom_instance_ctrl_t *) gp_gtm_atom_isr_context[chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_EN;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_atom_int_isr(gp_gtm_atom_isr_context[chn]);                                                     /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((0U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS0.
     ********************************************************************************************/
#if ((0U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt selection is configured in GTM_IRQ_SELij[20..27] with respect to channel 0..7. */
    intsel_mask = ((intsel_val >> 20U) & 0xFFU);
 #endif

    /* MCS0 interrupt notifications are recorded in ICM_IRQG_MCS[0]_CI[0..7] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_MCS_CI[0U] & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if MCS could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_mcs_isr_context[0U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_mcs_isr_context[0U]))
 #endif
    {
        /* MCS0 channel 0..7 are in same instance of MCS0.
         * Identify which MCS0 channel.
         */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status & intsel_mask));
 #else
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status));
 #endif

        /* Call submodule interrupt handler. */
        gtm_mcs_int_isr(gp_gtm_mcs_isr_context[0U], (gtm_mcs_channel_t) icm_irqg_valid); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((0U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is SPE0.
     ********************************************************************************************/
#if ((0U < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE) && (1U == GTM_SPE_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* SPE interrupt selection is configured in GTM_IRQ_SELij[28]. */
    intsel_mask = ((intsel_val >> 28U) & 0x1U);
 #endif

    /* SPE0 interrupt notifications are recorded in ICM_IRQG_SPE_CI.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_SPE_CI_b.SPE0_IRQ); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if SPE could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_spe_isr_context[0U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_spe_isr_context[0U]))
 #endif
    {
        /* Save the current instance control pointer. */
        gtm_spe_instance_ctrl_t * p_spe_ctrl = (gtm_spe_instance_ctrl_t *) gp_gtm_spe_isr_context[0U]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        /* Update interrupt notification from current instance. */
        int_notify  = p_spe_ctrl->p_spe_cls_reg->SPE_IRQ_NOTIFY;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int_notify &= p_spe_ctrl->p_spe_cls_reg->SPE_IRQ_EN;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Call submodule interrupt handler. */
        gtm_spe_int_isr(gp_gtm_spe_isr_context[0U]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((0U < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE) && (1U == GTM_SPE_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

    /* To avoid build warnings. */
    (void) icm_irqg_status;
    (void) icm_irqg_valid;
    (void) int_notify;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    (void) intsel_val;
    (void) intsel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle IRQs for submodules: TIM1, TOM1, ATOM1, MCS1, SPE1. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_1 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

    uint32_t icm_irqg_status = (0U);
    uint32_t icm_irqg_valid  = (0U);
    uint32_t int_notify      = (0U);

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t intsel_idx  = (0U);
    uint32_t intsel_val  = (0U);
    uint32_t intsel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt selection j (GTM_IRQ_SEL1j) of current IRQ signal. */
    for (uint8_t idx = 16U; idx <= 31U; idx++)                                                           /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr_irq[idx])
        {
            intsel_idx = idx;
            intsel_val = p_extend->gtm_sub_intr_sel[intsel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is TIM1.
     ********************************************************************************************/
#if ((1U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TIM interrupt selection is configured in GTM_IRQ_SELij[0..7] with respect to channel 0..7. */
    intsel_mask = (intsel_val & 0xFFU);
 #endif

    /* TIM1 interrupt notifications are recorded in ICM_IRQG_2[8..15] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_2 >> 8U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if TIM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if (GTM_ZERO != (icm_irqg_status & intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* TIM1 channel 0..7 instances in the isr context table are in range [8..15] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> chn) & 0x1U);
 #endif

            if ((NULL != gp_gtm_tim_isr_context[8U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_tim_instance_ctrl_t * p_tim_ctrl = (gtm_tim_instance_ctrl_t *) gp_gtm_tim_isr_context[8U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_tim_ctrl->p_tim_channel_cls->TIM_CH_IRQ_NOTIFY;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_tim_ctrl->p_tim_channel_cls->TIM_CH_IRQ_EN;                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_tim_int_isr(gp_gtm_tim_isr_context[8U + chn]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((1U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is TOM1.
     ********************************************************************************************/
#if ((1U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) && (1U == GTM_TOM_TDTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TOM interrupt selection is configured in GTM_IRQ_SELij[8..15] with respect to channel 0..15 (grouping each 2 channels into 1). */
    intsel_mask = ((intsel_val >> 8U) & 0xFFU);
 #endif

    /* TOM1 interrupt notifications are recorded in ICM_IRQG_TOM_[0]_CI[16..31] with respect to channel 0..15.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_TOM_CI[0U] >> 16U) & 0xFFFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if TOM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != icm_irqg_status) && (GTM_ZERO != intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* TOM1 channel 0..15 instances in the isr context table are in range [16..31] respectively. */
        for (uint8_t chn = 0U; chn <= 15U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> (chn >> 1)) & 0x1U);
 #endif

            if ((NULL != gp_gtm_tom_isr_context[16U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_tom_instance_ctrl_t * p_tom_ctrl = (gtm_tom_instance_ctrl_t *) gp_gtm_tom_isr_context[16U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_tom_ctrl->p_tom_channel->TOM_CH_IRQ_NOTIFY;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_tom_ctrl->p_tom_channel->TOM_CH_IRQ_EN;                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_tom_int_isr(gp_gtm_tom_isr_context[16U + chn]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((1U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) && (1U == GTM_TOM_TDTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is ATOM1.
     ********************************************************************************************/
#if ((1U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* ATOM interrupt selection is configured in GTM_IRQ_SELij[16..19] with respect to channel 0..7 (grouping each 2 channels into 1). */
    intsel_mask = ((intsel_val >> 16U) & 0xFU);
 #endif

    /* ATOM1 interrupt notifications are recorded in ICM_IRQG_ATOM_[0]_CI[8..15] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_ATOM_CI[0U] >> 8U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if ATOM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != icm_irqg_status) && (GTM_ZERO != intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* ATOM1 channel 0..7 instances in the isr context table are in range [8..15] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> (chn >> 1)) & 0x1U);
 #endif

            if ((NULL != gp_gtm_atom_isr_context[8U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_atom_instance_ctrl_t * p_atom_ctrl = (gtm_atom_instance_ctrl_t *) gp_gtm_atom_isr_context[8U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_EN;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_atom_int_isr(gp_gtm_atom_isr_context[8U + chn]);                                                     /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((1U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS1.
     ********************************************************************************************/
#if ((1U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt selection is configured in GTM_IRQ_SELij[20..27] with respect to channel 0..7. */
    intsel_mask = ((intsel_val >> 20U) & 0xFFU);
 #endif

    /* MCS1 interrupt notifications are recorded in ICM_IRQG_MCS[1]_CI[0..7] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_MCS_CI[1U] & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if MCS could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_mcs_isr_context[1U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_mcs_isr_context[1U]))
 #endif
    {
        /* MCS1 channel 0..7 are in same instance of MCS1.
         * Identify which MCS1 channel.
         */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status & intsel_mask));
 #else
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status));
 #endif

        /* Call submodule interrupt handler. */
        gtm_mcs_int_isr(gp_gtm_mcs_isr_context[1U], (gtm_mcs_channel_t) icm_irqg_valid); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((1U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is SPE1.
     ********************************************************************************************/
#if ((1U < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE) && (1U == GTM_SPE_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* SPE interrupt selection is configured in GTM_IRQ_SELij[28]. */
    intsel_mask = ((intsel_val >> 28U) & 0x1U);
 #endif

    /* SPE1 interrupt notifications are recorded in ICM_IRQG_SPE_CI.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_SPE_CI_b.SPE1_IRQ); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if SPE could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_spe_isr_context[1U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_spe_isr_context[1U]))
 #endif
    {
        /* Save the current instance control pointer. */
        gtm_spe_instance_ctrl_t * p_spe_ctrl = (gtm_spe_instance_ctrl_t *) gp_gtm_spe_isr_context[1U]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        /* Update interrupt notification from current instance. */
        int_notify  = p_spe_ctrl->p_spe_cls_reg->SPE_IRQ_NOTIFY;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int_notify &= p_spe_ctrl->p_spe_cls_reg->SPE_IRQ_EN;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Call submodule interrupt handler. */
        gtm_spe_int_isr(gp_gtm_spe_isr_context[1U]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((1U < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE) && (1U == GTM_SPE_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

    /* To avoid build warnings. */
    (void) icm_irqg_status;
    (void) icm_irqg_valid;
    (void) int_notify;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    (void) intsel_val;
    (void) intsel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle IRQs for submodules: TIM2, TOM2, ATOM2, MCS2, SPE2. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_2 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

    uint32_t icm_irqg_status = (0U);
    uint32_t icm_irqg_valid  = (0U);
    uint32_t int_notify      = (0U);

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t intsel_idx  = (0U);
    uint32_t intsel_val  = (0U);
    uint32_t intsel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt selection j (GTM_IRQ_SEL2j) of current IRQ signal. */
    for (uint8_t idx = 32U; idx <= 47U; idx++)                                                           /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr_irq[idx])
        {
            intsel_idx = idx;
            intsel_val = p_extend->gtm_sub_intr_sel[intsel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is TIM2.
     ********************************************************************************************/
#if ((2U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TIM interrupt selection is configured in GTM_IRQ_SELij[0..7] with respect to channel 0..7. */
    intsel_mask = (intsel_val & 0xFFU);
 #endif

    /* TIM2 interrupt notifications are recorded in ICM_IRQG_2[16..23] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_2 >> 16U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if TIM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if (GTM_ZERO != (icm_irqg_status & intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* TIM2 channel 0..7 instances in the isr context table are in range [16..23] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> chn) & 0x1U);
 #endif

            if ((NULL != gp_gtm_tim_isr_context[16U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_tim_instance_ctrl_t * p_tim_ctrl = (gtm_tim_instance_ctrl_t *) gp_gtm_tim_isr_context[16U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_tim_ctrl->p_tim_channel_cls->TIM_CH_IRQ_NOTIFY;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_tim_ctrl->p_tim_channel_cls->TIM_CH_IRQ_EN;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_tim_int_isr(gp_gtm_tim_isr_context[16U + chn]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((2U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is TOM2.
     ********************************************************************************************/
#if ((2U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) && (1U == GTM_TOM_TDTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TOM interrupt selection is configured in GTM_IRQ_SELij[8..15] with respect to channel 0..15 (grouping each 2 channels into 1). */
    intsel_mask = ((intsel_val >> 8U) & 0xFFU);
 #endif

    /* TOM2 interrupt notifications are recorded in ICM_IRQG_TOM_[1]_CI[0..15] with respect to channel 0..15.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_TOM_CI[1U] >> 0U) & 0xFFFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if TOM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != icm_irqg_status) && (GTM_ZERO != intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* TOM2 channel 0..15 instances in the isr context table are in range [32..47] respectively. */
        for (uint8_t chn = 0U; chn <= 15U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> (chn >> 1)) & 0x1U);
 #endif

            if ((NULL != gp_gtm_tom_isr_context[32U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_tom_instance_ctrl_t * p_tom_ctrl = (gtm_tom_instance_ctrl_t *) gp_gtm_tom_isr_context[32U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_tom_ctrl->p_tom_channel->TOM_CH_IRQ_NOTIFY;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_tom_ctrl->p_tom_channel->TOM_CH_IRQ_EN;                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_tom_int_isr(gp_gtm_tom_isr_context[32U + chn]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((2U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) && (1U == GTM_TOM_TDTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is ATOM2.
     ********************************************************************************************/
#if ((2U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* ATOM interrupt selection is configured in GTM_IRQ_SELij[16..19] with respect to channel 0..7 (grouping each 2 channels into 1). */
    intsel_mask = ((intsel_val >> 16U) & 0xFU);
 #endif

    /* ATOM2 interrupt notifications are recorded in ICM_IRQG_ATOM_[0]_CI[16..23] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_ATOM_CI[0U] >> 16U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if ATOM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != icm_irqg_status) && (GTM_ZERO != intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* ATOM2 channel 0..7 instances in the isr context table are in range [16..23] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> (chn >> 1)) & 0x1U);
 #endif

            if ((NULL != gp_gtm_atom_isr_context[16U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_atom_instance_ctrl_t * p_atom_ctrl =                                                            /* PRQA S 3678 # Advisory R-8.13 */
                                                         (gtm_atom_instance_ctrl_t *) gp_gtm_atom_isr_context[16U + /* PRQA S 0316 # Advisory R-11.5 */
                                                                                                              chn];

                /* Update interrupt notification of current instance. */
                int_notify  = p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_EN;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_atom_int_isr(gp_gtm_atom_isr_context[16U + chn]);                                               /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((2U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS2.
     ********************************************************************************************/
#if ((2U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt selection is configured in GTM_IRQ_SELij[20..27] with respect to channel 0..7. */
    intsel_mask = ((intsel_val >> 20U) & 0xFFU);
 #endif

    /* MCS2 interrupt notifications are recorded in ICM_IRQG_MCS[2]_CI[0..7] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_MCS_CI[2U] & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if MCS could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_mcs_isr_context[2U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_mcs_isr_context[2U]))
 #endif
    {
        /* MCS2 channel 0..7 are in same instance of MCS2.
         * Identify which MCS2 channel.
         */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status & intsel_mask));
 #else
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status));
 #endif

        /* Call submodule interrupt handler. */
        gtm_mcs_int_isr(gp_gtm_mcs_isr_context[2U], (gtm_mcs_channel_t) icm_irqg_valid); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((2U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is SPE2.
     ********************************************************************************************/
#if ((2U < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE) && (1U == GTM_SPE_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* SPE interrupt selection is configured in GTM_IRQ_SELij[28]. */
    intsel_mask = ((intsel_val >> 28U) & 0x1U);
 #endif

    /* SPE2 interrupt notifications are recorded in ICM_IRQG_SPE_CI.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_SPE_CI_b.SPE2_IRQ); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if SPE could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_spe_isr_context[2U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_spe_isr_context[2U]))
 #endif
    {
        /* Save the current instance control pointer. */
        gtm_spe_instance_ctrl_t * p_spe_ctrl = (gtm_spe_instance_ctrl_t *) gp_gtm_spe_isr_context[2U]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        /* Update interrupt notification from current instance. */
        int_notify  = p_spe_ctrl->p_spe_cls_reg->SPE_IRQ_NOTIFY;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int_notify &= p_spe_ctrl->p_spe_cls_reg->SPE_IRQ_EN;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Call submodule interrupt handler. */
        gtm_spe_int_isr(gp_gtm_spe_isr_context[2U]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((2U < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE) && (1U == GTM_SPE_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

    /* To avoid build warnings. */
    (void) icm_irqg_status;
    (void) icm_irqg_valid;
    (void) int_notify;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    (void) intsel_val;
    (void) intsel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle IRQs for submodules: TIM3, TOM3, ATOM3, MCS3, SPE3. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_3 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

    uint32_t icm_irqg_status = (0U);
    uint32_t icm_irqg_valid  = (0U);
    uint32_t int_notify      = (0U);

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t intsel_idx  = (0U);
    uint32_t intsel_val  = (0U);
    uint32_t intsel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt selection j (GTM_IRQ_SEL3j) of current IRQ signal. */
    for (uint8_t idx = 48U; idx <= 63U; idx++)                                                           /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr_irq[idx])
        {
            intsel_idx = idx;
            intsel_val = p_extend->gtm_sub_intr_sel[intsel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is TIM3.
     ********************************************************************************************/
#if ((3U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TIM interrupt selection is configured in GTM_IRQ_SELij[0..7] with respect to channel 0..7. */
    intsel_mask = (intsel_val & 0xFFU);
 #endif

    /* TIM3 interrupt notifications are recorded in ICM_IRQG_2[24..31] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_2 >> 24U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if TIM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if (GTM_ZERO != (icm_irqg_status & intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* TIM3 channel 0..7 instances in the isr context table are in range [24..31] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> chn) & 0x1U);
 #endif

            if ((NULL != gp_gtm_tim_isr_context[24U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_tim_instance_ctrl_t * p_tim_ctrl = (gtm_tim_instance_ctrl_t *) gp_gtm_tim_isr_context[24U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_tim_ctrl->p_tim_channel_cls->TIM_CH_IRQ_NOTIFY;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_tim_ctrl->p_tim_channel_cls->TIM_CH_IRQ_EN;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_tim_int_isr(gp_gtm_tim_isr_context[24U + chn]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((3U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is TOM3.
     ********************************************************************************************/
#if ((3U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) && (1U == GTM_TOM_TDTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TOM interrupt selection is configured in GTM_IRQ_SELij[8..15] with respect to channel 0..15 (grouping each 2 channels into 1). */
    intsel_mask = ((intsel_val >> 8U) & 0xFFU);
 #endif

    /* TOM3 interrupt notifications are recorded in ICM_IRQG_TOM_[1]_CI[16..31] with respect to channel 0..15.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_TOM_CI[1U] >> 16U) & 0xFFFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if TOM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != icm_irqg_status) && (GTM_ZERO != intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* TOM3 channel 0..15 instances in the isr context table are in range [48..63] respectively. */
        for (uint8_t chn = 0U; chn <= 15U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> (chn >> 1)) & 0x1U);
 #endif

            if ((NULL != gp_gtm_tom_isr_context[48U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_tom_instance_ctrl_t * p_tom_ctrl = (gtm_tom_instance_ctrl_t *) gp_gtm_tom_isr_context[48U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_tom_ctrl->p_tom_channel->TOM_CH_IRQ_NOTIFY;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_tom_ctrl->p_tom_channel->TOM_CH_IRQ_EN;                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_tom_int_isr(gp_gtm_tom_isr_context[48U + chn]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((3U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) && (1U == GTM_TOM_TDTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is ATOM3.
     ********************************************************************************************/
#if ((3U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* ATOM interrupt selection is configured in GTM_IRQ_SELij[16..19] with respect to channel 0..7 (grouping each 2 channels into 1). */
    intsel_mask = ((intsel_val >> 16U) & 0xFU);
 #endif

    /* ATOM3 interrupt notifications are recorded in ICM_IRQG_ATOM_[0]_CI[24..31] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_ATOM_CI[0U] >> 24U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if ATOM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != icm_irqg_status) && (GTM_ZERO != intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* ATOM3 channel 0..7 instances in the isr context table are in range [24..31] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> (chn >> 1)) & 0x1U);
 #endif

            if ((NULL != gp_gtm_atom_isr_context[24U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_atom_instance_ctrl_t * p_atom_ctrl =                                                            /* PRQA S 3678 # Advisory R-8.13 */
                                                         (gtm_atom_instance_ctrl_t *) gp_gtm_atom_isr_context[24U + /* PRQA S 0316 # Advisory R-11.5 */
                                                                                                              chn];

                /* Update interrupt notification of current instance. */
                int_notify  = p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_EN;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_atom_int_isr(gp_gtm_atom_isr_context[24U + chn]);                                               /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((3U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS3.
     ********************************************************************************************/
#if ((3U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt selection is configured in GTM_IRQ_SELij[20..27] with respect to channel 0..7. */
    intsel_mask = ((intsel_val >> 20U) & 0xFFU);
 #endif

    /* MCS3 interrupt notifications are recorded in ICM_IRQG_MCS[3]_CI[0..7] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_MCS_CI[3U] & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if MCS could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_mcs_isr_context[3U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_mcs_isr_context[3U]))
 #endif
    {
        /* MCS3 channel 0..7 are in same instance of MCS3.
         * Identify which MCS3 channel.
         */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status & intsel_mask));
 #else
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status));
 #endif

        /* Call submodule interrupt handler. */
        gtm_mcs_int_isr(gp_gtm_mcs_isr_context[3U], (gtm_mcs_channel_t) icm_irqg_valid); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((3U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is SPE3.
     ********************************************************************************************/
#if ((3U < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE) && (1U == GTM_SPE_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* SPE interrupt selection is configured in GTM_IRQ_SELij[28]. */
    intsel_mask = ((intsel_val >> 28U) & 0x1U);
 #endif

    /* SPE3 interrupt notifications are recorded in ICM_IRQG_SPE_CI.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_SPE_CI_b.SPE3_IRQ); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if SPE could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_spe_isr_context[3U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_spe_isr_context[3U]))
 #endif
    {
        /* Save the current instance control pointer. */
        gtm_spe_instance_ctrl_t * p_spe_ctrl = (gtm_spe_instance_ctrl_t *) gp_gtm_spe_isr_context[3U]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        /* Update interrupt notification from current instance. */
        int_notify  = p_spe_ctrl->p_spe_cls_reg->SPE_IRQ_NOTIFY;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int_notify &= p_spe_ctrl->p_spe_cls_reg->SPE_IRQ_EN;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Call submodule interrupt handler. */
        gtm_spe_int_isr(gp_gtm_spe_isr_context[3U]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((3U < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE) && (1U == GTM_SPE_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

    /* To avoid build warnings. */
    (void) icm_irqg_status;
    (void) icm_irqg_valid;
    (void) int_notify;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    (void) intsel_val;
    (void) intsel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle IRQs for submodules: TIM4, TOM4, ATOM4, MCS4, SPE4. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_4 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

    uint32_t icm_irqg_status = (0U);
    uint32_t icm_irqg_valid  = (0U);
    uint32_t int_notify      = (0U);

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t intsel_idx  = (0U);
    uint32_t intsel_val  = (0U);
    uint32_t intsel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt selection j (GTM_IRQ_SEL4j) of current IRQ signal. */
    for (uint8_t idx = 64U; idx <= 79U; idx++)                                                           /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr_irq[idx])
        {
            intsel_idx = idx;
            intsel_val = p_extend->gtm_sub_intr_sel[intsel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is TIM4.
     ********************************************************************************************/
#if ((4U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TIM interrupt selection is configured in GTM_IRQ_SELij[0..7] with respect to channel 0..7. */
    intsel_mask = (intsel_val & 0xFFU);
 #endif

    /* TIM4 interrupt notifications are recorded in ICM_IRQG_3[0..7] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_3 >> 0U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if TIM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if (GTM_ZERO != (icm_irqg_status & intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* TIM4 channel 0..7 instances in the isr context table are in range [32..39] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> chn) & 0x1U);
 #endif

            if ((NULL != gp_gtm_tim_isr_context[32U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_tim_instance_ctrl_t * p_tim_ctrl = (gtm_tim_instance_ctrl_t *) gp_gtm_tim_isr_context[32U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_tim_ctrl->p_tim_channel_cls->TIM_CH_IRQ_NOTIFY;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_tim_ctrl->p_tim_channel_cls->TIM_CH_IRQ_EN;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_tim_int_isr(gp_gtm_tim_isr_context[32U + chn]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((4U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is TOM4.
     ********************************************************************************************/
#if ((4U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) && (1U == GTM_TOM_TDTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TOM interrupt selection is configured in GTM_IRQ_SELij[8..15] with respect to channel 0..15 (grouping each 2 channels into 1). */
    intsel_mask = ((intsel_val >> 8U) & 0xFFU);
 #endif

    /* TOM4 interrupt notifications are recorded in ICM_IRQG_TOM_[2]_CI[0..15] with respect to channel 0..15.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_TOM_CI[2U] >> 0U) & 0xFFFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if TOM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != icm_irqg_status) && (GTM_ZERO != intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* TOM4 channel 0..15 instances in the isr context table are in range [64..79] respectively. */
        for (uint8_t chn = 0U; chn <= 15U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> (chn >> 1)) & 0x1U);
 #endif

            if ((NULL != gp_gtm_tom_isr_context[64U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_tom_instance_ctrl_t * p_tom_ctrl = (gtm_tom_instance_ctrl_t *) gp_gtm_tom_isr_context[64U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_tom_ctrl->p_tom_channel->TOM_CH_IRQ_NOTIFY;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_tom_ctrl->p_tom_channel->TOM_CH_IRQ_EN;                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_tom_int_isr(gp_gtm_tom_isr_context[64U + chn]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((4U < BSP_FEATURE_GTM_TOM_NUMBER_INSTANCE) && (1U == GTM_TOM_TDTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is ATOM4.
     ********************************************************************************************/
#if ((4U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* ATOM interrupt selection is configured in GTM_IRQ_SELij[16..19] with respect to channel 0..7 (grouping each 2 channels into 1). */
    intsel_mask = ((intsel_val >> 16U) & 0xFU);
 #endif

    /* ATOM4 interrupt notifications are recorded in ICM_IRQG_ATOM_[1]_CI[0..7] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_ATOM_CI[1U] >> 0U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if ATOM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != icm_irqg_status) && (GTM_ZERO != intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* ATOM4 channel 0..7 instances in the isr context table are in range [32..39] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> (chn >> 1)) & 0x1U);
 #endif

            if ((NULL != gp_gtm_atom_isr_context[32U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_atom_instance_ctrl_t * p_atom_ctrl =                                                            /* PRQA S 3678 # Advisory R-8.13 */
                                                         (gtm_atom_instance_ctrl_t *) gp_gtm_atom_isr_context[32U + /* PRQA S 0316 # Advisory R-11.5 */
                                                                                                              chn]; /* PRQA S 3678 # Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_EN;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_atom_int_isr(gp_gtm_atom_isr_context[32U + chn]);                                               /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((4U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS4.
     ********************************************************************************************/
#if ((4U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt selection is configured in GTM_IRQ_SELij[20..27] with respect to channel 0..7. */
    intsel_mask = ((intsel_val >> 20U) & 0xFFU);
 #endif

    /* MCS4 interrupt notifications are recorded in ICM_IRQG_MCS[4]_CI[0..7] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_MCS_CI[4U] & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if MCS could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_mcs_isr_context[4U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_mcs_isr_context[4U]))
 #endif
    {
        /* MCS4 channel 0..7 are in same instance of MCS4.
         * Identify which MCS4 channel.
         */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status & intsel_mask));
 #else
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status));
 #endif

        /* Call submodule interrupt handler. */
        gtm_mcs_int_isr(gp_gtm_mcs_isr_context[4U], (gtm_mcs_channel_t) icm_irqg_valid); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((4U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is SPE4.
     ********************************************************************************************/
#if ((4U < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE) && (1U == GTM_SPE_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* SPE interrupt selection is configured in GTM_IRQ_SELij[28]. */
    intsel_mask = ((intsel_val >> 28U) & 0x1U);
 #endif

    /* SPE4 interrupt notifications are recorded in ICM_IRQG_SPE_CI.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_SPE_CI_b.SPE4_IRQ); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if SPE could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_spe_isr_context[4U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_spe_isr_context[4U]))
 #endif
    {
        /* Save the current instance control pointer. */
        gtm_spe_instance_ctrl_t * p_spe_ctrl = (gtm_spe_instance_ctrl_t *) gp_gtm_spe_isr_context[4U]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        /* Update interrupt notification from current instance. */
        int_notify  = p_spe_ctrl->p_spe_cls_reg->SPE_IRQ_NOTIFY;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int_notify &= p_spe_ctrl->p_spe_cls_reg->SPE_IRQ_EN;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Call submodule interrupt handler. */
        gtm_spe_int_isr(gp_gtm_spe_isr_context[4U]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((4U < BSP_FEATURE_GTM_SPE_NUMBER_INSTANCE) && (1U == GTM_SPE_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

    /* To avoid build warnings. */
    (void) icm_irqg_status;
    (void) icm_irqg_valid;
    (void) int_notify;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    (void) intsel_val;
    (void) intsel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle IRQs for submodules: TIM5, ATOM5, MCS5. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_5 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

    uint32_t icm_irqg_status = (0U);
    uint32_t icm_irqg_valid  = (0U);
    uint32_t int_notify      = (0U);

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t intsel_idx  = (0U);
    uint32_t intsel_val  = (0U);
    uint32_t intsel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt selection j (GTM_IRQ_SEL5j) of current IRQ signal. */
    for (uint8_t idx = 80U; idx <= 95U; idx++)                                                           /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr_irq[idx])
        {
            intsel_idx = idx;
            intsel_val = p_extend->gtm_sub_intr_sel[intsel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is TIM5.
     ********************************************************************************************/
#if ((5U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TIM interrupt selection is configured in GTM_IRQ_SELij[0..7] with respect to channel 0..7. */
    intsel_mask = (intsel_val & 0xFFU);
 #endif

    /* TIM5 interrupt notifications are recorded in ICM_IRQG_3[8..15] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_3 >> 8U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if TIM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if (GTM_ZERO != (icm_irqg_status & intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* TIM5 channel 0..7 instances in the isr context table are in range [40..47] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> chn) & 0x1U);
 #endif

            if ((NULL != gp_gtm_tim_isr_context[40U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_tim_instance_ctrl_t * p_tim_ctrl = (gtm_tim_instance_ctrl_t *) gp_gtm_tim_isr_context[40U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_tim_ctrl->p_tim_channel_cls->TIM_CH_IRQ_NOTIFY;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_tim_ctrl->p_tim_channel_cls->TIM_CH_IRQ_EN;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_tim_int_isr(gp_gtm_tim_isr_context[40U + chn]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((5U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is ATOM5.
     ********************************************************************************************/
#if ((5U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* ATOM interrupt selection is configured in GTM_IRQ_SELij[16..19] with respect to channel 0..7 (grouping each 2 channels into 1). */
    intsel_mask = ((intsel_val >> 16U) & 0xFU);
 #endif

    /* ATOM5 interrupt notifications are recorded in ICM_IRQG_ATOM_[1]_CI[8..15] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_ATOM_CI[1U] >> 8U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if ATOM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != icm_irqg_status) && (GTM_ZERO != intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* ATOM5 channel 0..7 instances in the isr context table are in range [40..47] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> (chn >> 1)) & 0x1U);
 #endif

            if ((NULL != gp_gtm_atom_isr_context[40U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_atom_instance_ctrl_t * p_atom_ctrl =                                                            /* PRQA S 3678 # Advisory R-8.13 */
                                                         (gtm_atom_instance_ctrl_t *) gp_gtm_atom_isr_context[40U + /* PRQA S 0316 # Advisory R-11.5 */
                                                                                                              chn]; /* PRQA S 3678 # Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_EN;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_atom_int_isr(gp_gtm_atom_isr_context[40U + chn]);                                               /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((5U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS5.
     ********************************************************************************************/
#if ((5U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt selection is configured in GTM_IRQ_SELij[20..27] with respect to channel 0..7. */
    intsel_mask = ((intsel_val >> 20U) & 0xFFU);
 #endif

    /* MCS5 interrupt notifications are recorded in ICM_IRQG_MCS[5]_CI[0..7] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_MCS_CI[5U] & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if MCS could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_mcs_isr_context[5U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_mcs_isr_context[5U]))
 #endif
    {
        /* MCS5 channel 0..7 are in same instance of MCS5.
         * Identify which MCS5 channel.
         */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status & intsel_mask));
 #else
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status));
 #endif

        /* Call submodule interrupt handler. */
        gtm_mcs_int_isr(gp_gtm_mcs_isr_context[5U], (gtm_mcs_channel_t) icm_irqg_valid); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((5U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

    /* To avoid build warnings. */
    (void) icm_irqg_status;
    (void) icm_irqg_valid;
    (void) int_notify;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    (void) intsel_val;
    (void) intsel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle IRQs for submodules: TIM6, ATOM6, MCS6. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_6 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

    uint32_t icm_irqg_status = (0U);
    uint32_t icm_irqg_valid  = (0U);
    uint32_t int_notify      = (0U);

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t intsel_idx  = (0U);
    uint32_t intsel_val  = (0U);
    uint32_t intsel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt selection j (GTM_IRQ_SEL6j) of current IRQ signal. */
    for (uint8_t idx = 96U; idx <= 111U; idx++)                                                          /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr_irq[idx])
        {
            intsel_idx = idx;
            intsel_val = p_extend->gtm_sub_intr_sel[intsel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is TIM6.
     ********************************************************************************************/
#if ((6U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TIM interrupt selection is configured in GTM_IRQ_SELij[0..7] with respect to channel 0..7. */
    intsel_mask = (intsel_val & 0xFFU);
 #endif

    /* TIM6 interrupt notifications are recorded in ICM_IRQG_3[16..23] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_3 >> 16U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if TIM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if (GTM_ZERO != (icm_irqg_status & intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* TIM6 channel 0..7 instances in the isr context table are in range [48..55] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> chn) & 0x1U);
 #endif

            if ((NULL != gp_gtm_tim_isr_context[48U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_tim_instance_ctrl_t * p_tim_ctrl = (gtm_tim_instance_ctrl_t *) gp_gtm_tim_isr_context[48U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_tim_ctrl->p_tim_channel_cls->TIM_CH_IRQ_NOTIFY;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_tim_ctrl->p_tim_channel_cls->TIM_CH_IRQ_EN;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_tim_int_isr(gp_gtm_tim_isr_context[48U + chn]);                                                   /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((6U < BSP_FEATURE_GTM_TIM_NUMBER_INSTANCE) && (1U == GTM_TIM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is ATOM6.
     ********************************************************************************************/
#if ((6U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* ATOM interrupt selection is configured in GTM_IRQ_SELij[16..19] with respect to channel 0..7 (grouping each 2 channels into 1). */
    intsel_mask = ((intsel_val >> 16U) & 0xFU);
 #endif

    /* ATOM6 interrupt notifications are recorded in ICM_IRQG_ATOM_[1]_CI[16..23] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_ATOM_CI[1U] >> 16U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if ATOM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != icm_irqg_status) && (GTM_ZERO != intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* ATOM6 channel 0..7 instances in the isr context table are in range [48..55] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> (chn >> 1)) & 0x1U);
 #endif

            if ((NULL != gp_gtm_atom_isr_context[48U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_atom_instance_ctrl_t * p_atom_ctrl =                                                            /* PRQA S 3678 # Advisory R-8.13 */
                                                         (gtm_atom_instance_ctrl_t *) gp_gtm_atom_isr_context[48U + /* PRQA S 0316 # Advisory R-11.5 */
                                                                                                              chn]; /* PRQA S 3678 # Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_EN;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_atom_int_isr(gp_gtm_atom_isr_context[48U + chn]);                                               /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((6U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS6.
     ********************************************************************************************/
#if ((6U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt selection is configured in GTM_IRQ_SELij[20..27] with respect to channel 0..7. */
    intsel_mask = ((intsel_val >> 20U) & 0xFFU);
 #endif

    /* MCS6 interrupt notifications are recorded in ICM_IRQG_MCS[6]_CI[0..7] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_MCS_CI[6U] & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if MCS could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_mcs_isr_context[6U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_mcs_isr_context[6U]))
 #endif
    {
        /* MCS6 channel 0..7 are in same instance of MCS6.
         * Identify which MCS6 channel.
         */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status & intsel_mask));
 #else
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status));
 #endif

        /* Call submodule interrupt handler. */
        gtm_mcs_int_isr(gp_gtm_mcs_isr_context[6U], (gtm_mcs_channel_t) icm_irqg_valid); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((6U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

    /* To avoid build warnings. */
    (void) icm_irqg_status;
    (void) icm_irqg_valid;
    (void) int_notify;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    (void) intsel_val;
    (void) intsel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle IRQs for submodules: ATOM7, MCS7. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_7 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

    uint32_t icm_irqg_status = (0U);
    uint32_t icm_irqg_valid  = (0U);
    uint32_t int_notify      = (0U);

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t intsel_idx  = (0U);
    uint32_t intsel_val  = (0U);
    uint32_t intsel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt selection j (GTM_IRQ_SEL7j) of current IRQ signal. */
    for (uint8_t idx = 112U; idx <= 127U; idx++)                                                         /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr_irq[idx])
        {
            intsel_idx = idx;
            intsel_val = p_extend->gtm_sub_intr_sel[intsel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is ATOM7.
     ********************************************************************************************/
#if ((7U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* ATOM interrupt selection is configured in GTM_IRQ_SELij[16..19] with respect to channel 0..7 (grouping each 2 channels into 1). */
    intsel_mask = ((intsel_val >> 16U) & 0xFU);
 #endif

    /* ATOM7 interrupt notifications are recorded in ICM_IRQG_ATOM_[1]_CI[24..31] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_ATOM_CI[1U] >> 24U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if ATOM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != icm_irqg_status) && (GTM_ZERO != intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* ATOM7 channel 0..7 instances in the isr context table are in range [56..63] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> (chn >> 1)) & 0x1U);
 #endif

            if ((NULL != gp_gtm_atom_isr_context[56U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_atom_instance_ctrl_t * p_atom_ctrl =                                                            /* PRQA S 3678 # Advisory R-8.13 */
                                                         (gtm_atom_instance_ctrl_t *) gp_gtm_atom_isr_context[56U + /* PRQA S 0316 # Advisory R-11.5 */
                                                                                                              chn]; /* PRQA S 3678 # Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_EN;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_atom_int_isr(gp_gtm_atom_isr_context[56U + chn]);                                               /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((7U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS7.
     ********************************************************************************************/
#if ((7U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt selection is configured in GTM_IRQ_SELij[20..27] with respect to channel 0..7. */
    intsel_mask = ((intsel_val >> 20U) & 0xFFU);
 #endif

    /* MCS7 interrupt notifications are recorded in ICM_IRQG_MCS[7]_CI[0..7] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_MCS_CI[7U] & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if MCS could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_mcs_isr_context[7U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_mcs_isr_context[7U]))
 #endif
    {
        /* MCS7 channel 0..7 are in same instance of MCS7.
         * Identify which MCS7 channel.
         */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status & intsel_mask));
 #else
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status));
 #endif

        /* Call submodule interrupt handler. */
        gtm_mcs_int_isr(gp_gtm_mcs_isr_context[7U], (gtm_mcs_channel_t) icm_irqg_valid); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((7U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

    /* To avoid build warnings. */
    (void) icm_irqg_status;
    (void) icm_irqg_valid;
    (void) int_notify;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    (void) intsel_val;
    (void) intsel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle IRQs for submodules: ATOM8, PSM0, PSM1, PSM2. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_8 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

    uint32_t icm_irqg_status = (0U);
    uint32_t icm_irqg_valid  = (0U);
    uint32_t icm_irqg_factor = (0U);
    uint32_t int_notify      = (0U);

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t intsel_idx  = (0U);
    uint32_t intsel_val  = (0U);
    uint32_t intsel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt selection j (GTM_IRQ_SEL8j) of current IRQ signal. */
    for (uint8_t idx = 128U; idx <= 143U; idx++)                                                         /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr_irq[idx])
        {
            intsel_idx = idx;
            intsel_val = p_extend->gtm_sub_intr_sel[intsel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is ATOM8.
     ********************************************************************************************/
#if ((8U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* ATOM interrupt selection is configured in GTM_IRQ_SELij[16..19] with respect to channel 0..7 (grouping each 2 channels into 1). */
    intsel_mask = ((intsel_val >> 16U) & 0xFU);
 #endif

    /* ATOM8 interrupt notifications are recorded in ICM_IRQG_ATOM_[2]_CI[0..7] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_ATOM_CI[2U] >> 0U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if ATOM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != icm_irqg_status) && (GTM_ZERO != intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* ATOM8 channel 0..7 instances in the isr context table are in range [64..71] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> (chn >> 1)) & 0x1U);
 #endif

            if ((NULL != gp_gtm_atom_isr_context[64U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_atom_instance_ctrl_t * p_atom_ctrl =                                                            /* PRQA S 3678 # Advisory R-8.13 */
                                                         (gtm_atom_instance_ctrl_t *) gp_gtm_atom_isr_context[64U + /* PRQA S 0316 # Advisory R-11.5 */
                                                                                                              chn]; /* PRQA S 3678 # Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_EN;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_atom_int_isr(gp_gtm_atom_isr_context[64U + chn]);                                               /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((8U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is PSM0.
     ********************************************************************************************/
#if ((0U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE) && (1U == GTM_PSM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* PSM0 interrupt selection is configured in GTM_IRQ_SEL8j[0..7] with respect to channel 0..7. */
    intsel_mask = (intsel_val & 0xFFU);
 #endif

    /* PSM0 interrupt notifications are recorded in ICM_IRQG_PSM_0_CI[0..7] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_PSM_0_CI & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if PSM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_psm_isr_context[0U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_psm_isr_context[0U]))
 #endif
    {
        /* PSM0 channel 0..7 are in same instance of PSM0.
         * Identify which PSM0 channel.
         */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
        icm_irqg_factor = __CLZ(__RBIT(icm_irqg_status & intsel_mask));
 #else
        icm_irqg_factor = __CLZ(__RBIT(icm_irqg_status));
 #endif

        /* Call submodule interrupt handler. */
        gtm_psm_int_isr(gp_gtm_psm_isr_context[0U], (gtm_psm_fifo_channel_t) icm_irqg_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((0U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE) && (1U == GTM_PSM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is PSM1.
     ********************************************************************************************/
#if ((1U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE) && (1U == GTM_PSM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* PSM1 interrupt selection is configured in GTM_IRQ_SEL8j[8..15] with respect to channel 0..7. */
    intsel_mask = ((intsel_val >> 8U) & 0xFFU);
 #endif

    /* PSM1 interrupt notifications are recorded in ICM_IRQG_PSM_0_CI[8..15] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_PSM_0_CI >> 8U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if PSM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_psm_isr_context[1U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_psm_isr_context[1U]))
 #endif
    {
        /* PSM1 channel 0..7 are in same instance of PSM1.
         * Identify which PSM1 channel.
         */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
        icm_irqg_factor = __CLZ(__RBIT(icm_irqg_status & intsel_mask));
 #else
        icm_irqg_factor = __CLZ(__RBIT(icm_irqg_status));
 #endif

        /* Call submodule interrupt handler. */
        gtm_psm_int_isr(gp_gtm_psm_isr_context[1U], (gtm_psm_fifo_channel_t) icm_irqg_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((1U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE) && (1U == GTM_PSM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is PSM2.
     ********************************************************************************************/
#if ((2U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE) && (1U == GTM_PSM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* PSM2 interrupt selection is configured in GTM_IRQ_SEL8j[20..27] with respect to channel 0..7. */
    intsel_mask = ((intsel_val >> 20U) & 0xFFU);
 #endif

    /* PSM2 interrupt notifications are recorded in ICM_IRQG_PSM_0_CI[16..23] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_PSM_0_CI >> 16U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if PSM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_psm_isr_context[2U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_psm_isr_context[2U]))
 #endif
    {
        /* PSM2 channel 0..7 are in same instance of PSM2.
         * Identify which PSM2 channel.
         */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
        icm_irqg_factor = __CLZ(__RBIT(icm_irqg_status & intsel_mask));
 #else
        icm_irqg_factor = __CLZ(__RBIT(icm_irqg_status));
 #endif

        /* Call submodule interrupt handler. */
        gtm_psm_int_isr(gp_gtm_psm_isr_context[2U], (gtm_psm_fifo_channel_t) icm_irqg_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((2U < BSP_FEATURE_GTM_PSM_NUMBER_INSTANCE) && (1U == GTM_PSM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

    /* To avoid build warnings. */
    (void) icm_irqg_status;
    (void) icm_irqg_valid;
    (void) icm_irqg_factor;
    (void) int_notify;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    (void) intsel_val;
    (void) intsel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle IRQs for submodules: ATOM9, MCS8, MCS9. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int_isr_9 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

    uint32_t icm_irqg_status = (0U);
    uint32_t icm_irqg_valid  = (0U);
    uint32_t int_notify      = (0U);

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t intsel_idx  = (0U);
    uint32_t intsel_val  = (0U);
    uint32_t intsel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt selection j (GTM_IRQ_SEL9j) of current IRQ signal. */
    for (uint8_t idx = 144U; idx <= 159U; idx++)                                                         /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr_irq[idx])
        {
            intsel_idx = idx;
            intsel_val = p_extend->gtm_sub_intr_sel[intsel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is ATOM9.
     ********************************************************************************************/
#if ((9U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* ATOM interrupt selection is configured in GTM_IRQ_SELij[16..19] with respect to channel 0..7 (grouping each 2 channels into 1). */
    intsel_mask = ((intsel_val >> 16U) & 0xFU);
 #endif

    /* ATOM9 interrupt notifications are recorded in ICM_IRQG_ATOM_[2]_CI[8..15] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = ((p_instance_ctrl->p_icm_reg->ICM_IRQG_ATOM_CI[2U] >> 8U) & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if ATOM could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != icm_irqg_status) && (GTM_ZERO != intsel_mask))
 #else
    if (GTM_ZERO != icm_irqg_status)
 #endif
    {
        /* ATOM9 channel 0..7 instances in the isr context table are in range [72..79] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            icm_irqg_valid = ((icm_irqg_status >> chn) & 0x1U);

 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
            icm_irqg_valid &= ((intsel_mask >> (chn >> 1)) & 0x1U);
 #endif

            if ((NULL != gp_gtm_atom_isr_context[72U + chn]) && (1U == icm_irqg_valid))
            {
                /* Save the current instance control pointer. */
                gtm_atom_instance_ctrl_t * p_atom_ctrl =                                                            /* PRQA S 3678 # Advisory R-8.13 */
                                                         (gtm_atom_instance_ctrl_t *) gp_gtm_atom_isr_context[72U + /* PRQA S 0316 # Advisory R-11.5 */
                                                                                                              chn]; /* PRQA S 3678 # Advisory R-8.13 */

                /* Update interrupt notification of current instance. */
                int_notify  = p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_NOTIFY;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int_notify &= p_atom_ctrl->p_atom_channel_cls->ATOM_CH_IRQ_EN;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Call submodule interrupt handler. */
                gtm_atom_int_isr(gp_gtm_atom_isr_context[72U + chn]);                                               /* PRQA S 0317 # Advisory R-11.5 */

                /* Notify that submodule callback will be invoked. */
                use_gtm_common_callback = false;
            }
            else
            {
                /* Do nothing. */
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((9U < BSP_FEATURE_GTM_ATOM_NUMBER_INSTANCE) && (1U == GTM_ATOM_ADTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS8.
     ********************************************************************************************/
#if ((8U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt selection is configured in GTM_IRQ_SELij[0..7] with respect to channel 0..7. */
    intsel_mask = ((intsel_val >> 0U) & 0xFFU);
 #endif

    /* MCS8 interrupt notifications are recorded in ICM_IRQG_MCS[8]_CI[0..7] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_MCS_CI[8U] & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if MCS could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_mcs_isr_context[8U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_mcs_isr_context[8U]))
 #endif
    {
        /* MCS8 channel 0..7 are in same instance of MCS8.
         * Identify which MCS8 channel.
         */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status & intsel_mask));
 #else
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status));
 #endif

        /* Call submodule interrupt handler. */
        gtm_mcs_int_isr(gp_gtm_mcs_isr_context[8U], (gtm_mcs_channel_t) icm_irqg_valid); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((8U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS9.
     ********************************************************************************************/
#if ((9U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt selection is configured in GTM_IRQ_SELij[8..15] with respect to channel 0..7. */
    intsel_mask = ((intsel_val >> 8U) & 0xFFU);
 #endif

    /* MCS9 interrupt notifications are recorded in ICM_IRQG_MCS[9]_CI[0..7] with respect to channel 0..7.
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    icm_irqg_status = (p_instance_ctrl->p_icm_reg->ICM_IRQG_MCS_CI[9U] & 0xFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if MCS could be responsible for current IRQ signal. */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    if ((GTM_ZERO != (icm_irqg_status & intsel_mask)) && (NULL != gp_gtm_mcs_isr_context[9U]))
 #else
    if ((GTM_ZERO != icm_irqg_status) && (NULL != gp_gtm_mcs_isr_context[9U]))
 #endif
    {
        /* MCS9 channel 0..7 are in same instance of MCS9.
         * Identify which MCS9 channel.
         */
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status & intsel_mask));
 #else
        icm_irqg_valid = __CLZ(__RBIT(icm_irqg_status));
 #endif

        /* Call submodule interrupt handler. */
        gtm_mcs_int_isr(gp_gtm_mcs_isr_context[9U], (gtm_mcs_channel_t) icm_irqg_valid); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((9U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

    /* To avoid build warnings. */
    (void) icm_irqg_status;
    (void) icm_irqg_valid;
    (void) int_notify;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    (void) intsel_val;
    (void) intsel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle G0_IRQ of TIO0 and S_IRQ of MCS0. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_0 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t int2_notify = (0U);
    uint32_t int2_factor = (0U);

    uint32_t int2sel_idx  = (0U);
    uint32_t int2sel_val  = (0U);
    uint32_t int2sel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt 2 selection j (GTM_IRQ2_SEL0j) of current IRQ signal. */
    for (uint8_t idx = 0U; idx <= 3U; idx++)                                                             /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr2_irq[idx])
        {
            int2sel_idx = idx;
            int2sel_val = p_extend->gtm_sub_intr2_sel[int2sel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS0.
     ********************************************************************************************/
#if ((0U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt 2 selection is configured in GTM_IRQ2_SELij[0..7] with respect to channel 0..7. */
    int2sel_mask = (int2sel_val & 0xFFU);

    /* Check if MCS could be responsible for current IRQ2 signal. */
    if ((GTM_ZERO != int2sel_mask) && (NULL != gp_gtm_mcs_isr_context[0U]))
    {
        /* Save the current MCS instance control pointer. */
        gtm_mcs_instance_ctrl_t * p_mcs_ctrl = (gtm_mcs_instance_ctrl_t *) gp_gtm_mcs_isr_context[0U]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        /* MCS0 interrupt 2 notifications are only recorded in MCS0_SINT_IRQ_NOTIFY[0..7] with respect to share interrupt 0..7.
         * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
         */
        int2_notify  = p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_NOTIFY;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int2_notify &= p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_EN;                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Check if current IRQ2 signal is valid. */
        if (GTM_ZERO != int2_notify)
        {
            /* Identify MCS share interrupt. */
            int2_factor = __CLZ(__RBIT(int2_notify));

            /* Call submodule interrupt handler. */
            gtm_mcs_s_int_isr(gp_gtm_mcs_isr_context[0U], (gtm_mcs_sint_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

            /* Notify that submodule callback will be invoked. */
            use_gtm_common_callback = false;
        }
        else
        {
            /* Do nothing. */
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((0U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is TIO0_G0.
     ********************************************************************************************/
#if ((0U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TIO interrupt 2 selection is configured in GTM_IRQ2_SELij[8..15] with respect to channel 0..7 of G0. */
    int2sel_mask = ((int2sel_val >> 8U) & 0xFFU);

    /* Check if TIO could be responsible for current IRQ2 signal. */
    if (GTM_ZERO != int2sel_mask)
    {
        /* TIO0_G0 channel 0..7 instances in the isr context table are in range [0..7] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            if ((NULL != gp_gtm_tio_isr_context[chn]) && (1U == ((int2sel_mask >> chn) & 0x1U)))
            {
                /* Save the current TIO instance control pointer. */
                gtm_tio_instance_ctrl_t * p_tio_ctrl = (gtm_tio_instance_ctrl_t *) gp_gtm_tio_isr_context[chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* TIO0_G0 interrupt 2 notifications are only recorded in TIO0_G0_CH[chn]_IRQ_NOTIFY[0..5].
                 * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
                 */
                int2_notify  = p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_NOTIFY;                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int2_notify &= p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_EN;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Check if current IRQ2 signal is valid. */
                if (GTM_ZERO != int2_notify)
                {
                    /* Identify interrupt factor. */
                    int2_factor = __CLZ(__RBIT(int2_notify));

                    /* Call submodule interrupt handler. */
                    gtm_tio_int_isr(gp_gtm_tio_isr_context[chn], (gtm_tio_intr_type_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

                    /* Notify that submodule callback will be invoked. */
                    use_gtm_common_callback = false;
                }
                else
                {
                    /* Do nothing. */
                }
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((0U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* To avoid build warnings. */
    (void) int2_notify;
    (void) int2_factor;
    (void) int2sel_val;
    (void) int2sel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle G0_IRQ of TIO1 and S_IRQ of MCS1. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_1 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t int2_notify = (0U);
    uint32_t int2_factor = (0U);

    uint32_t int2sel_idx  = (0U);
    uint32_t int2sel_val  = (0U);
    uint32_t int2sel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt 2 selection j (GTM_IRQ2_SEL1j) of current IRQ signal. */
    for (uint8_t idx = 4U; idx <= 7U; idx++)                                                             /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr2_irq[idx])
        {
            int2sel_idx = idx;
            int2sel_val = p_extend->gtm_sub_intr2_sel[int2sel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS1.
     ********************************************************************************************/
#if ((1U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt 2 selection is configured in GTM_IRQ2_SELij[0..7] with respect to channel 0..7. */
    int2sel_mask = (int2sel_val & 0xFFU);

    /* Check if MCS could be responsible for current IRQ2 signal. */
    if ((GTM_ZERO != int2sel_mask) && (NULL != gp_gtm_mcs_isr_context[1U]))
    {
        /* Save the current MCS instance control pointer. */
        gtm_mcs_instance_ctrl_t * p_mcs_ctrl = (gtm_mcs_instance_ctrl_t *) gp_gtm_mcs_isr_context[1U]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        /* MCS1 interrupt 2 notifications are only recorded in MCS1_SINT_IRQ_NOTIFY[0..7] with respect to share interrupt 0..7.
         * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
         */
        int2_notify  = p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_NOTIFY;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int2_notify &= p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_EN;                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Check if current IRQ2 signal is valid. */
        if (GTM_ZERO != int2_notify)
        {
            /* Identify MCS share interrupt. */
            int2_factor = __CLZ(__RBIT(int2_notify));

            /* Call submodule interrupt handler. */
            gtm_mcs_s_int_isr(gp_gtm_mcs_isr_context[1U], (gtm_mcs_sint_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

            /* Notify that submodule callback will be invoked. */
            use_gtm_common_callback = false;
        }
        else
        {
            /* Do nothing. */
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((1U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is TIO1_G0.
     ********************************************************************************************/
#if ((1U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TIO interrupt 2 selection is configured in GTM_IRQ2_SELij[8..15] with respect to channel 0..7 of G0. */
    int2sel_mask = ((int2sel_val >> 8U) & 0xFFU);

    /* Check if TIO could be responsible for current IRQ2 signal. */
    if (GTM_ZERO != int2sel_mask)
    {
        /* TIO1_G0 channel 0..7 instances in the isr context table are in range [24..31] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            if ((NULL != gp_gtm_tio_isr_context[24U + chn]) && (1U == ((int2sel_mask >> chn) & 0x1U)))
            {
                /* Save the current TIO instance control pointer. */
                gtm_tio_instance_ctrl_t * p_tio_ctrl = (gtm_tio_instance_ctrl_t *) gp_gtm_tio_isr_context[24U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* TIO1_G0 interrupt 2 notifications are only recorded in TIO1_G0_CH[chn]_IRQ_NOTIFY[0..5].
                 * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
                 */
                int2_notify  = p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_NOTIFY;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int2_notify &= p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_EN;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Check if current IRQ2 signal is valid. */
                if (GTM_ZERO != int2_notify)
                {
                    /* Identify interrupt factor. */
                    int2_factor = __CLZ(__RBIT(int2_notify));

                    /* Call submodule interrupt handler. */
                    gtm_tio_int_isr(gp_gtm_tio_isr_context[24U + chn], (gtm_tio_intr_type_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

                    /* Notify that submodule callback will be invoked. */
                    use_gtm_common_callback = false;
                }
                else
                {
                    /* Do nothing. */
                }
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((1U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* To avoid build warnings. */
    (void) int2_notify;
    (void) int2_factor;
    (void) int2sel_val;
    (void) int2sel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle G0_IRQ of TIO2 and S_IRQ of MCS2. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_2 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t int2_notify = (0U);
    uint32_t int2_factor = (0U);

    uint32_t int2sel_idx  = (0U);
    uint32_t int2sel_val  = (0U);
    uint32_t int2sel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt 2 selection j (GTM_IRQ2_SEL2j) of current IRQ signal. */
    for (uint8_t idx = 8U; idx <= 11U; idx++)                                                            /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr2_irq[idx])
        {
            int2sel_idx = idx;
            int2sel_val = p_extend->gtm_sub_intr2_sel[int2sel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS2.
     ********************************************************************************************/
#if ((2U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt 2 selection is configured in GTM_IRQ2_SELij[0..7] with respect to channel 0..7. */
    int2sel_mask = (int2sel_val & 0xFFU);

    /* Check if MCS could be responsible for current IRQ2 signal. */
    if ((GTM_ZERO != int2sel_mask) && (NULL != gp_gtm_mcs_isr_context[2U]))
    {
        /* Save the current MCS instance control pointer. */
        gtm_mcs_instance_ctrl_t * p_mcs_ctrl = (gtm_mcs_instance_ctrl_t *) gp_gtm_mcs_isr_context[2U]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        /* MCS2 interrupt 2 notifications are only recorded in MCS2_SINT_IRQ_NOTIFY[0..7] with respect to share interrupt 0..7.
         * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
         */
        int2_notify  = p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_NOTIFY;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int2_notify &= p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_EN;                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Check if current IRQ2 signal is valid. */
        if (GTM_ZERO != int2_notify)
        {
            /* Identify MCS share interrupt. */
            int2_factor = __CLZ(__RBIT(int2_notify));

            /* Call submodule interrupt handler. */
            gtm_mcs_s_int_isr(gp_gtm_mcs_isr_context[2U], (gtm_mcs_sint_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

            /* Notify that submodule callback will be invoked. */
            use_gtm_common_callback = false;
        }
        else
        {
            /* Do nothing. */
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((2U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is TIO2_G0.
     ********************************************************************************************/
#if ((2U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TIO interrupt 2 selection is configured in GTM_IRQ2_SELij[8..15] with respect to channel 0..7 of G0. */
    int2sel_mask = ((int2sel_val >> 8U) & 0xFFU);

    /* Check if TIO could be responsible for current IRQ2 signal. */
    if (GTM_ZERO != int2sel_mask)
    {
        /* TIO2_G0 channel 0..7 instances in the isr context table are in range [48..55] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            if ((NULL != gp_gtm_tio_isr_context[48U + chn]) && (1U == ((int2sel_mask >> chn) & 0x1U)))
            {
                /* Save the current TIO instance control pointer. */
                gtm_tio_instance_ctrl_t * p_tio_ctrl = (gtm_tio_instance_ctrl_t *) gp_gtm_tio_isr_context[48U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* TIO2_G0 interrupt 2 notifications are only recorded in TIO2_G0_CH[chn]_IRQ_NOTIFY[0..5].
                 * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
                 */
                int2_notify  = p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_NOTIFY;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int2_notify &= p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_EN;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Check if current IRQ2 signal is valid. */
                if (GTM_ZERO != int2_notify)
                {
                    /* Identify interrupt factor. */
                    int2_factor = __CLZ(__RBIT(int2_notify));

                    /* Call submodule interrupt handler. */
                    gtm_tio_int_isr(gp_gtm_tio_isr_context[48U + chn], (gtm_tio_intr_type_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

                    /* Notify that submodule callback will be invoked. */
                    use_gtm_common_callback = false;
                }
                else
                {
                    /* Do nothing. */
                }
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((2U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* To avoid build warnings. */
    (void) int2_notify;
    (void) int2_factor;
    (void) int2sel_val;
    (void) int2sel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle G0_IRQ of TIO3 and S_IRQ of MCS3. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_3 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t int2_notify = (0U);
    uint32_t int2_factor = (0U);

    uint32_t int2sel_idx  = (0U);
    uint32_t int2sel_val  = (0U);
    uint32_t int2sel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt 2 selection j (GTM_IRQ2_SEL3j) of current IRQ signal. */
    for (uint8_t idx = 12U; idx <= 15U; idx++)                                                           /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr2_irq[idx])
        {
            int2sel_idx = idx;
            int2sel_val = p_extend->gtm_sub_intr2_sel[int2sel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS3.
     ********************************************************************************************/
#if ((3U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt 2 selection is configured in GTM_IRQ2_SELij[0..7] with respect to channel 0..7. */
    int2sel_mask = (int2sel_val & 0xFFU);

    /* Check if MCS could be responsible for current IRQ2 signal. */
    if ((GTM_ZERO != int2sel_mask) && (NULL != gp_gtm_mcs_isr_context[3U]))
    {
        /* Save the current MCS instance control pointer. */
        gtm_mcs_instance_ctrl_t * p_mcs_ctrl = (gtm_mcs_instance_ctrl_t *) gp_gtm_mcs_isr_context[3U]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        /* MCS3 interrupt 2 notifications are only recorded in MCS3_SINT_IRQ_NOTIFY[0..7] with respect to share interrupt 0..7.
         * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
         */
        int2_notify  = p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_NOTIFY;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int2_notify &= p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_EN;                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Check if current IRQ2 signal is valid. */
        if (GTM_ZERO != int2_notify)
        {
            /* Identify MCS share interrupt. */
            int2_factor = __CLZ(__RBIT(int2_notify));

            /* Call submodule interrupt handler. */
            gtm_mcs_s_int_isr(gp_gtm_mcs_isr_context[3U], (gtm_mcs_sint_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

            /* Notify that submodule callback will be invoked. */
            use_gtm_common_callback = false;
        }
        else
        {
            /* Do nothing. */
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((3U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is TIO3_G0.
     ********************************************************************************************/
#if ((3U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TIO interrupt 2 selection is configured in GTM_IRQ2_SELij[8..15] with respect to channel 0..7 of G0. */
    int2sel_mask = ((int2sel_val >> 8U) & 0xFFU);

    /* Check if TIO could be responsible for current IRQ2 signal. */
    if (GTM_ZERO != int2sel_mask)
    {
        /* TIO3_G0 channel 0..7 instances in the isr context table are in range [72..79] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            if ((NULL != gp_gtm_tio_isr_context[72U + chn]) && (1U == ((int2sel_mask >> chn) & 0x1U)))
            {
                /* Save the current TIO instance control pointer. */
                gtm_tio_instance_ctrl_t * p_tio_ctrl = (gtm_tio_instance_ctrl_t *) gp_gtm_tio_isr_context[72U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* TIO3_G0 interrupt 2 notifications are only recorded in TIO3_G0_CH[chn]_IRQ_NOTIFY[0..5].
                 * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
                 */
                int2_notify  = p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_NOTIFY;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int2_notify &= p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_EN;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Check if current IRQ2 signal is valid. */
                if (GTM_ZERO != int2_notify)
                {
                    /* Identify interrupt factor. */
                    int2_factor = __CLZ(__RBIT(int2_notify));

                    /* Call submodule interrupt handler. */
                    gtm_tio_int_isr(gp_gtm_tio_isr_context[72U + chn], (gtm_tio_intr_type_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

                    /* Notify that submodule callback will be invoked. */
                    use_gtm_common_callback = false;
                }
                else
                {
                    /* Do nothing. */
                }
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((3U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* To avoid build warnings. */
    (void) int2_notify;
    (void) int2_factor;
    (void) int2sel_val;
    (void) int2sel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle G0_IRQ of TIO4 and S_IRQ of MCS4. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_4 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t int2_notify = (0U);
    uint32_t int2_factor = (0U);

    uint32_t int2sel_idx  = (0U);
    uint32_t int2sel_val  = (0U);
    uint32_t int2sel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt 2 selection j (GTM_IRQ2_SEL4j) of current IRQ signal. */
    for (uint8_t idx = 16U; idx <= 19U; idx++)                                                           /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr2_irq[idx])
        {
            int2sel_idx = idx;
            int2sel_val = p_extend->gtm_sub_intr2_sel[int2sel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS4.
     ********************************************************************************************/
#if ((4U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt 2 selection is configured in GTM_IRQ2_SELij[0..7] with respect to channel 0..7. */
    int2sel_mask = (int2sel_val & 0xFFU);

    /* Check if MCS could be responsible for current IRQ2 signal. */
    if ((GTM_ZERO != int2sel_mask) && (NULL != gp_gtm_mcs_isr_context[4U]))
    {
        /* Save the current MCS instance control pointer. */
        gtm_mcs_instance_ctrl_t * p_mcs_ctrl = (gtm_mcs_instance_ctrl_t *) gp_gtm_mcs_isr_context[4U]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        /* MCS4 interrupt 2 notifications are only recorded in MCS4_SINT_IRQ_NOTIFY[0..7] with respect to share interrupt 0..7.
         * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
         */
        int2_notify  = p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_NOTIFY;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int2_notify &= p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_EN;                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Check if current IRQ2 signal is valid. */
        if (GTM_ZERO != int2_notify)
        {
            /* Identify MCS share interrupt. */
            int2_factor = __CLZ(__RBIT(int2_notify));

            /* Call submodule interrupt handler. */
            gtm_mcs_s_int_isr(gp_gtm_mcs_isr_context[4U], (gtm_mcs_sint_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

            /* Notify that submodule callback will be invoked. */
            use_gtm_common_callback = false;
        }
        else
        {
            /* Do nothing. */
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((4U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is TIO4_G0.
     ********************************************************************************************/
#if ((4U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TIO interrupt 2 selection is configured in GTM_IRQ2_SELij[8..15] with respect to channel 0..7 of G0. */
    int2sel_mask = ((int2sel_val >> 8U) & 0xFFU);

    /* Check if TIO could be responsible for current IRQ2 signal. */
    if (GTM_ZERO != int2sel_mask)
    {
        /* TIO4_G0 channel 0..7 instances in the isr context table are in range [96..103] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            if ((NULL != gp_gtm_tio_isr_context[96U + chn]) && (1U == ((int2sel_mask >> chn) & 0x1U)))
            {
                /* Save the current TIO instance control pointer. */
                gtm_tio_instance_ctrl_t * p_tio_ctrl = (gtm_tio_instance_ctrl_t *) gp_gtm_tio_isr_context[96U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* TIO4_G0 interrupt 2 notifications are only recorded in TIO4_G0_CH[chn]_IRQ_NOTIFY[0..5].
                 * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
                 */
                int2_notify  = p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_NOTIFY;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int2_notify &= p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_EN;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Check if current IRQ2 signal is valid. */
                if (GTM_ZERO != int2_notify)
                {
                    /* Identify interrupt factor. */
                    int2_factor = __CLZ(__RBIT(int2_notify));

                    /* Call submodule interrupt handler. */
                    gtm_tio_int_isr(gp_gtm_tio_isr_context[96U + chn], (gtm_tio_intr_type_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

                    /* Notify that submodule callback will be invoked. */
                    use_gtm_common_callback = false;
                }
                else
                {
                    /* Do nothing. */
                }
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((4U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* To avoid build warnings. */
    (void) int2_notify;
    (void) int2_factor;
    (void) int2sel_val;
    (void) int2sel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle S_IRQ of MCS5. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_5 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t int2_notify = (0U);
    uint32_t int2_factor = (0U);

    uint32_t int2sel_idx  = (0U);
    uint32_t int2sel_val  = (0U);
    uint32_t int2sel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt 2 selection j (GTM_IRQ2_SEL5j) of current IRQ signal. */
    for (uint8_t idx = 20U; idx <= 23U; idx++)                                                           /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr2_irq[idx])
        {
            int2sel_idx = idx;
            int2sel_val = p_extend->gtm_sub_intr2_sel[int2sel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS5.
     ********************************************************************************************/
#if ((5U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt 2 selection is configured in GTM_IRQ2_SELij[0..7] with respect to channel 0..7. */
    int2sel_mask = (int2sel_val & 0xFFU);

    /* Check if MCS could be responsible for current IRQ2 signal. */
    if ((GTM_ZERO != int2sel_mask) && (NULL != gp_gtm_mcs_isr_context[5U]))
    {
        /* Save the current MCS instance control pointer. */
        gtm_mcs_instance_ctrl_t * p_mcs_ctrl = (gtm_mcs_instance_ctrl_t *) gp_gtm_mcs_isr_context[5U]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        /* MCS5 interrupt 2 notifications are only recorded in MCS5_SINT_IRQ_NOTIFY[0..7] with respect to share interrupt 0..7.
         * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
         */
        int2_notify  = p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_NOTIFY;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int2_notify &= p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_EN;                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Check if current IRQ2 signal is valid. */
        if (GTM_ZERO != int2_notify)
        {
            /* Identify MCS share interrupt. */
            int2_factor = __CLZ(__RBIT(int2_notify));

            /* Call submodule interrupt handler. */
            gtm_mcs_s_int_isr(gp_gtm_mcs_isr_context[5U], (gtm_mcs_sint_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

            /* Notify that submodule callback will be invoked. */
            use_gtm_common_callback = false;
        }
        else
        {
            /* Do nothing. */
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((5U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* To avoid build warnings. */
    (void) int2_notify;
    (void) int2_factor;
    (void) int2sel_val;
    (void) int2sel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle G0_IRQ of TIO6 and S_IRQ of MCS6. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_6 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t int2_notify = (0U);
    uint32_t int2_factor = (0U);

    uint32_t int2sel_idx  = (0U);
    uint32_t int2sel_val  = (0U);
    uint32_t int2sel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt 2 selection j (GTM_IRQ2_SEL6j) of current IRQ signal. */
    for (uint8_t idx = 24U; idx <= 27U; idx++)                                                           /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr2_irq[idx])
        {
            int2sel_idx = idx;
            int2sel_val = p_extend->gtm_sub_intr2_sel[int2sel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS6.
     ********************************************************************************************/
#if ((6U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt 2 selection is configured in GTM_IRQ2_SELij[0..7] with respect to channel 0..7. */
    int2sel_mask = (int2sel_val & 0xFFU);

    /* Check if MCS could be responsible for current IRQ2 signal. */
    if ((GTM_ZERO != int2sel_mask) && (NULL != gp_gtm_mcs_isr_context[6U]))
    {
        /* Save the current MCS instance control pointer. */
        gtm_mcs_instance_ctrl_t * p_mcs_ctrl = (gtm_mcs_instance_ctrl_t *) gp_gtm_mcs_isr_context[6U]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        /* MCS6 interrupt 2 notifications are only recorded in MCS6_SINT_IRQ_NOTIFY[0..7] with respect to share interrupt 0..7.
         * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
         */
        int2_notify  = p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_NOTIFY;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int2_notify &= p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_EN;                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Check if current IRQ2 signal is valid. */
        if (GTM_ZERO != int2_notify)
        {
            /* Identify MCS share interrupt. */
            int2_factor = __CLZ(__RBIT(int2_notify));

            /* Call submodule interrupt handler. */
            gtm_mcs_s_int_isr(gp_gtm_mcs_isr_context[6U], (gtm_mcs_sint_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

            /* Notify that submodule callback will be invoked. */
            use_gtm_common_callback = false;
        }
        else
        {
            /* Do nothing. */
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((6U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is TIO6_G0.
     ********************************************************************************************/
#if ((6U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TIO interrupt 2 selection is configured in GTM_IRQ2_SELij[8..15] with respect to channel 0..7 of G0. */
    int2sel_mask = ((int2sel_val >> 8U) & 0xFFU);

    /* Check if TIO could be responsible for current IRQ2 signal. */
    if (GTM_ZERO != int2sel_mask)
    {
        /* TIO6_G0 channel 0..7 instances in the isr context table are in range [144..151] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            if ((NULL != gp_gtm_tio_isr_context[144U + chn]) && (1U == ((int2sel_mask >> chn) & 0x1U)))
            {
                /* Save the current TIO instance control pointer. */
                gtm_tio_instance_ctrl_t * p_tio_ctrl = (gtm_tio_instance_ctrl_t *) gp_gtm_tio_isr_context[144U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* TIO6_G0 interrupt 2 notifications are only recorded in TIO6_G0_CH[chn]_IRQ_NOTIFY[0..5].
                 * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
                 */
                int2_notify  = p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_NOTIFY;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int2_notify &= p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_EN;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Check if current IRQ2 signal is valid. */
                if (GTM_ZERO != int2_notify)
                {
                    /* Identify interrupt factor. */
                    int2_factor = __CLZ(__RBIT(int2_notify));

                    /* Call submodule interrupt handler. */
                    gtm_tio_int_isr(gp_gtm_tio_isr_context[144U + chn], (gtm_tio_intr_type_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

                    /* Notify that submodule callback will be invoked. */
                    use_gtm_common_callback = false;
                }
                else
                {
                    /* Do nothing. */
                }
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((6U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* To avoid build warnings. */
    (void) int2_notify;
    (void) int2_factor;
    (void) int2sel_val;
    (void) int2sel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle G0_IRQ of TIO7 and S_IRQ of MCS7. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_7 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t int2_notify = (0U);
    uint32_t int2_factor = (0U);

    uint32_t int2sel_idx  = (0U);
    uint32_t int2sel_val  = (0U);
    uint32_t int2sel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt 2 selection j (GTM_IRQ2_SEL7j) of current IRQ signal. */
    for (uint8_t idx = 28U; idx <= 31U; idx++)                                                           /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr2_irq[idx])
        {
            int2sel_idx = idx;
            int2sel_val = p_extend->gtm_sub_intr2_sel[int2sel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS7.
     ********************************************************************************************/
#if ((7U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt 2 selection is configured in GTM_IRQ2_SELij[0..7] with respect to channel 0..7. */
    int2sel_mask = (int2sel_val & 0xFFU);

    /* Check if MCS could be responsible for current IRQ2 signal. */
    if ((GTM_ZERO != int2sel_mask) && (NULL != gp_gtm_mcs_isr_context[7U]))
    {
        /* Save the current MCS instance control pointer. */
        gtm_mcs_instance_ctrl_t * p_mcs_ctrl = (gtm_mcs_instance_ctrl_t *) gp_gtm_mcs_isr_context[7U]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        /* MCS7 interrupt 2 notifications are only recorded in MCS7_SINT_IRQ_NOTIFY[0..7] with respect to share interrupt 0..7.
         * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
         */
        int2_notify  = p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_NOTIFY;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int2_notify &= p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_EN;                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Check if current IRQ2 signal is valid. */
        if (GTM_ZERO != int2_notify)
        {
            /* Identify MCS share interrupt. */
            int2_factor = __CLZ(__RBIT(int2_notify));

            /* Call submodule interrupt handler. */
            gtm_mcs_s_int_isr(gp_gtm_mcs_isr_context[7U], (gtm_mcs_sint_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

            /* Notify that submodule callback will be invoked. */
            use_gtm_common_callback = false;
        }
        else
        {
            /* Do nothing. */
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((7U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is TIO7_G0.
     ********************************************************************************************/
#if ((7U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TIO interrupt 2 selection is configured in GTM_IRQ2_SELij[8..15] with respect to channel 0..7 of G0. */
    int2sel_mask = ((int2sel_val >> 8U) & 0xFFU);

    /* Check if TIO could be responsible for current IRQ2 signal. */
    if (GTM_ZERO != int2sel_mask)
    {
        /* TIO7_G0 channel 0..7 instances in the isr context table are in range [168..175] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            if ((NULL != gp_gtm_tio_isr_context[168U + chn]) && (1U == ((int2sel_mask >> chn) & 0x1U)))
            {
                /* Save the current TIO instance control pointer. */
                gtm_tio_instance_ctrl_t * p_tio_ctrl = (gtm_tio_instance_ctrl_t *) gp_gtm_tio_isr_context[168U + chn]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

                /* TIO7_G0 interrupt 2 notifications are only recorded in TIO7_G0_CH[chn]_IRQ_NOTIFY[0..5].
                 * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
                 */
                int2_notify  = p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_NOTIFY;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                int2_notify &= p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_EN;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Check if current IRQ2 signal is valid. */
                if (GTM_ZERO != int2_notify)
                {
                    /* Identify interrupt factor. */
                    int2_factor = __CLZ(__RBIT(int2_notify));

                    /* Call submodule interrupt handler. */
                    gtm_tio_int_isr(gp_gtm_tio_isr_context[168U + chn], (gtm_tio_intr_type_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

                    /* Notify that submodule callback will be invoked. */
                    use_gtm_common_callback = false;
                }
                else
                {
                    /* Do nothing. */
                }
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((7U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* To avoid build warnings. */
    (void) int2_notify;
    (void) int2_factor;
    (void) int2sel_val;
    (void) int2sel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle G0_IRQ of TIO8 and S_IRQ of MCS8. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_8 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t int2_notify = (0U);
    uint32_t int2_factor = (0U);

    uint32_t int2sel_idx  = (0U);
    uint32_t int2sel_val  = (0U);
    uint32_t int2sel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt 2 selection j (GTM_IRQ2_SEL8j) of current IRQ signal. */
    for (uint8_t idx = 32U; idx <= 35U; idx++)                                                           /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr2_irq[idx])
        {
            int2sel_idx = idx;
            int2sel_val = p_extend->gtm_sub_intr2_sel[int2sel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS8.
     ********************************************************************************************/
#if ((8U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt 2 selection is configured in GTM_IRQ2_SELij[0..7] with respect to channel 0..7. */
    int2sel_mask = (int2sel_val & 0xFFU);

    /* Check if MCS could be responsible for current IRQ2 signal. */
    if ((GTM_ZERO != int2sel_mask) && (NULL != gp_gtm_mcs_isr_context[8U]))
    {
        /* Save the current MCS instance control pointer. */
        gtm_mcs_instance_ctrl_t * p_mcs_ctrl = (gtm_mcs_instance_ctrl_t *) gp_gtm_mcs_isr_context[8U]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        /* MCS8 interrupt 2 notifications are only recorded in MCS8_SINT_IRQ_NOTIFY[0..7] with respect to share interrupt 0..7.
         * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
         */
        int2_notify  = p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_NOTIFY;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int2_notify &= p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_EN;                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Check if current IRQ2 signal is valid. */
        if (GTM_ZERO != int2_notify)
        {
            /* Identify MCS share interrupt. */
            int2_factor = __CLZ(__RBIT(int2_notify));

            /* Call submodule interrupt handler. */
            gtm_mcs_s_int_isr(gp_gtm_mcs_isr_context[8U], (gtm_mcs_sint_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

            /* Notify that submodule callback will be invoked. */
            use_gtm_common_callback = false;
        }
        else
        {
            /* Do nothing. */
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((8U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is TIO8_G0.
     ********************************************************************************************/
#if ((8U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TIO interrupt 2 selection is configured in GTM_IRQ2_SELij[8..15] with respect to channel 0..7 of G0. */
    int2sel_mask = ((int2sel_val >> 8U) & 0xFFU);

    /* Check if TIO could be responsible for current IRQ2 signal. */
    if (GTM_ZERO != int2sel_mask)
    {
        /* TIO8_G0 channel 0..7 instances in the isr context table are in range [192..199] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            if ((NULL != gp_gtm_tio_isr_context[192U + chn]) && (1U == ((int2sel_mask >> chn) & 0x1U)))
            {
                /* Save the current TIO instance control pointer. */
                gtm_tio_instance_ctrl_t * p_tio_ctrl = (gtm_tio_instance_ctrl_t *) gp_gtm_tio_isr_context[192U + chn]; /* PRQA S 0316 # Advisory R-11.5 */

                /* TIO8_G0 interrupt 2 notifications are only recorded in TIO8_G0_CH[chn]_IRQ_NOTIFY[0..5].
                 * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
                 */
                int2_notify  = p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_NOTIFY;
                int2_notify &= p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_EN;

                /* Check if current IRQ2 signal is valid. */
                if (GTM_ZERO != int2_notify)
                {
                    /* Identify interrupt factor. */
                    int2_factor = __CLZ(__RBIT(int2_notify));

                    /* Call submodule interrupt handler. */
                    gtm_tio_int_isr(gp_gtm_tio_isr_context[192U + chn], (gtm_tio_intr_type_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

                    /* Notify that submodule callback will be invoked. */
                    use_gtm_common_callback = false;
                }
                else
                {
                    /* Do nothing. */
                }
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((8U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* To avoid build warnings. */
    (void) int2_notify;
    (void) int2_factor;
    (void) int2sel_val;
    (void) int2sel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle G0_IRQ of TIO9 and S_IRQ of MCS9. */
BSP_INTERRUPT_ATTRIBUTE void gtm_int2_isr_9 (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)
    uint32_t int2_notify = (0U);
    uint32_t int2_factor = (0U);

    uint32_t int2sel_idx  = (0U);
    uint32_t int2sel_val  = (0U);
    uint32_t int2sel_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Interrupt 2 selection j (GTM_IRQ2_SEL9j) of current IRQ signal. */
    for (uint8_t idx = 36U; idx <= 39U; idx++)                                                           /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_sub_intr2_irq[idx])
        {
            int2sel_idx = idx;
            int2sel_val = p_extend->gtm_sub_intr2_sel[int2sel_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif

    /*********************************************************************************************
     * Determine whether the interrupt source is MCS9.
     ********************************************************************************************/
#if ((9U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* MCS interrupt 2 selection is configured in GTM_IRQ2_SELij[0..7] with respect to channel 0..7. */
    int2sel_mask = (int2sel_val & 0xFFU);

    /* Check if MCS could be responsible for current IRQ2 signal. */
    if ((GTM_ZERO != int2sel_mask) && (NULL != gp_gtm_mcs_isr_context[9U]))
    {
        /* Save the current MCS instance control pointer. */
        gtm_mcs_instance_ctrl_t * p_mcs_ctrl = (gtm_mcs_instance_ctrl_t *) gp_gtm_mcs_isr_context[9U]; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

        /* MCS9 interrupt 2 notifications are only recorded in MCS9_SINT_IRQ_NOTIFY[0..7] with respect to share interrupt 0..7.
         * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
         */
        int2_notify  = p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_NOTIFY;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        int2_notify &= p_mcs_ctrl->p_reg->MCSn_SINT_IRQ_EN;                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Check if current IRQ2 signal is valid. */
        if (GTM_ZERO != int2_notify)
        {
            /* Identify MCS share interrupt. */
            int2_factor = __CLZ(__RBIT(int2_notify));

            /* Call submodule interrupt handler. */
            gtm_mcs_s_int_isr(gp_gtm_mcs_isr_context[9U], (gtm_mcs_sint_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

            /* Notify that submodule callback will be invoked. */
            use_gtm_common_callback = false;
        }
        else
        {
            /* Do nothing. */
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((9U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) && (1U == GTM_MCS_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is TIO9_G0.
     ********************************************************************************************/
#if ((9U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED))
 #if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* TIO interrupt 2 selection is configured in GTM_IRQ2_SELij[8..15] with respect to channel 0..7 of G0. */
    int2sel_mask = ((int2sel_val >> 8U) & 0xFFU);

    /* Check if TIO could be responsible for current IRQ2 signal. */
    if (GTM_ZERO != int2sel_mask)
    {
        /* TIO9_G0 channel 0..7 instances in the isr context table are in range [216..223] respectively. */
        for (uint8_t chn = 0U; chn <= 7U; chn++)
        {
            if ((NULL != gp_gtm_tio_isr_context[216U + chn]) && (1U == ((int2sel_mask >> chn) & 0x1U)))
            {
                /* Save the current TIO instance control pointer. */
                gtm_tio_instance_ctrl_t * p_tio_ctrl = (gtm_tio_instance_ctrl_t *) gp_gtm_tio_isr_context[216U + chn]; /* PRQA S 0316 # Advisory R-11.5 */

                /* TIO9_G0 interrupt 2 notifications are only recorded in TIO9_G0_CH[chn]_IRQ_NOTIFY[0..5].
                 * If Pulse Mode Interrupt is selected, interrupt 2 notifications will not be recorded.
                 */
                int2_notify  = p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_NOTIFY;
                int2_notify &= p_tio_ctrl->hw_reg_cache.p_ch->TIO_G_CH_IRQ_EN;

                /* Check if current IRQ2 signal is valid. */
                if (GTM_ZERO != int2_notify)
                {
                    /* Identify interrupt factor. */
                    int2_factor = __CLZ(__RBIT(int2_notify));

                    /* Call submodule interrupt handler. */
                    gtm_tio_int_isr(gp_gtm_tio_isr_context[216U + chn], (gtm_tio_intr_type_t) int2_factor); /* PRQA S 0317, 4342 # Advisory R-11.5, Advisory R-10.5 */

                    /* Notify that submodule callback will be invoked. */
                    use_gtm_common_callback = false;
                }
                else
                {
                    /* Do nothing. */
                }
            }
        }
    }
    else
    {
        /* Do nothing. */
    }
 #endif                                /* (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT) */ /* PRQA S 2053 # Advisory D-4.4 */
#endif                                 /* ((9U < BSP_FEATURE_GTM_TIO_NUMBER_INSTANCE) && (1U == GTM_TIO_DTM_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

#if (1U == BSP_FEATURE_GTM_INTSEL_SUPPORT)

    /* To avoid build warnings. */
    (void) int2_notify;
    (void) int2_factor;
    (void) int2sel_val;
    (void) int2sel_mask;
#endif

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* To handle IRQs for DPLL. */
BSP_INTERRUPT_ATTRIBUTE void gtm_dpll_int_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    gtm_instance_ctrl_t * p_instance_ctrl = (gtm_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    timer_event_t event   = TIMER_EVENT_CYCLE_END;
    uint32_t      counter = 0U;

    bool use_gtm_common_callback = true;

#if ((0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE) && (1U == GTM_DPLL_MAP_INSTANCE_USED))
    uint32_t int_dpll_notify = (0U);
    uint32_t int_dpll_factor = (0U);

    uint32_t int_dpll_idx  = (0U);
    uint32_t int_dpll_val  = (0U);
    uint32_t int_dpll_mask = (0U);

    /* Save extended configuration structure. */
    gtm_extended_cfg_t const * p_extend = (gtm_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Get interrupt dpll selection j (GTM_IRQ2_DPLL_SELj) of current IRQ signal. */
    for (uint8_t idx = 0U; idx <= 15U; idx++)                                                            /* PRQA S 1710 # Advisory D-4.5 */
    {
        if (irq == p_extend->gtm_dpll_intr_irq[idx])
        {
            int_dpll_idx = idx;
            int_dpll_val = p_extend->gtm_dpll_intr_sel[int_dpll_idx];
        }
        else
        {
            /* Do nothing. */
        }
    }
#endif                                 /* ((0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE) && (1U == GTM_DPLL_MAP_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /*********************************************************************************************
     * Determine whether the interrupt source is DPLL.
     ********************************************************************************************/
#if ((0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE) && (1U == GTM_DPLL_MAP_INSTANCE_USED))

    /* DPLL interrupt selection is configured in GTM_IRQ2_DPLL_SELj[0..26]. */
    int_dpll_mask = (int_dpll_val & 0x7FFFFFFU);

    /* DPLL interrupt notifications are recorded in ICM_IRQG_1[0..26].
     * If Pulse Mode Interrupt is selected, interrupt notifications will not be recorded.
     */
    int_dpll_notify = (p_instance_ctrl->p_icm_reg->ICM_IRQG_1 & 0x7FFFFFFU); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if DPLL could be responsible for current DPLL IRQ signal. */
    if ((GTM_ZERO != (int_dpll_notify & int_dpll_mask)) && (NULL != gp_gtm_dpll_isr_context[0U]))
    {
        /* Identify DPLL interrupt factor. */
        int_dpll_factor = __CLZ(__RBIT(int_dpll_notify & int_dpll_mask));

        /* Call submodule interrupt handler. */
        dpll_int_isr(gp_gtm_dpll_isr_context[0U]); /* PRQA S 0317 # Advisory R-11.5 */

        /* Notify that submodule callback will be invoked. */
        use_gtm_common_callback = false;

        /* To avoid build warnings. */
        (void) int_dpll_factor;
    }
    else
    {
        /* Do nothing. */
    }
#endif                                 /* ((0U < BSP_FEATURE_GTM_DPLL_NUMBER_INSTANCE) && (1U == GTM_DPLL_MAP_INSTANCE_USED)) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* Invoke the gtm common callback. */
    if ((NULL != p_instance_ctrl->p_callback) && (true == use_gtm_common_callback))
    {
        gtm_call_callback(p_instance_ctrl, event, counter);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}
