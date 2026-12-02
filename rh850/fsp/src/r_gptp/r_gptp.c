/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes   <System Includes> , "Project Includes"
 ***********************************************************************************************************************/

/* Access to peripherals and board defines. */
#include "bsp_api.h"                   /* PRQA S 0380 # DP_MSR_R-1.1_UC1 */
#include "r_gptp.h"

/***********************************************************************************************************************
 * Macro definitions
 ***********************************************************************************************************************/

#ifndef GPTP_ERROR_RETURN

 #define GPTP_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

#define ETHER_AVBn_OFFSET                             (0x2000U) /* PRQA S 1534 # Rule-2.5 */

/** "GPTP" in ASCII.  Used to determine if the control block is open. */
#define GPTP_OPEN                                     (0x47505450U)

/* gPTP timer configuration */
#define GPTP_MAX_TIMER_NUMBER                         2UL
#define GPTP_TIMER_DOMAIN_0                           0UL
#define GPTP_TIMER_DOMAIN_1                           1UL
#define GPTP_TIMER_ENABLE                             1U
#define GPTP_TIMER_DISABLE_1                          1U
#define GPTP_NANOSEC_TO_SEC                           1000000000ULL
#define GPTP_FIRST_32BIT                              0xFFFFFFFFULL
#define GPTP_UPPER_POSITION                           32UL
#define GPTP_TIMEOUT_COUNT                            (63158U)
#define GPTP_ETNF_CCC_CSEL_MASK                       (0x00030000U)
#define GPTP_CAPTURE_MASK                             (0x00000003U)
#define GPTP_ETNF_GCCR_TCSS_MASK                      (0x00000300U)
#define GPTP_ETNF_GCCR_TCSS_ADJUSTED_GPTP             (0x00000100U)
#define GPTP_ETNF_GCCR_TCR_CAP_START                  (0x00000003U)
#define GPTP_ETNF_GCCR_TCR_MASK                       (0x00000003U)

#define GPTP_TIME_OUT_MAX_VALUE                       (0xFFFFU)
#define GPTP_TIME_OUT_INITIAL_VALUE                   (0x0000U)
#define GPTP_GCT2_UPPER_SECOND_MASK                   (0x0000FFFFU)
#define GPTP_ETNF_CCC_OPC_MASK                        (0x00000003U)
#define GPTP_ETNF_GCCR_LTI                            (0x00000008U)
#define GPTP_ETNF_CCC_OPC_OPERATION                   (0x00000002UL)

#define GPTP_ETNF_GCCR_LTO                            (0x00000004U)
#define GPTP_ETNB_CCC_OPC_MASK                        (0x00000003U)
#define GPTP_ETNB_CCC_CSEL_MASK                       (0x00030000U)
#define GPTP_ETNB_GCCR_TCSS_MASK                      (0x00000300U)
#define GPTP_ETNB_GCCR_TCSS_ADJUSTED_GPTP             (0x00000100U)
#define GPTP_ETNB_GCCR_TCR_CAP_START                  (0x00000003U)
#define GPTP_ETNB_GCCR_TCR_MASK                       (0x00000003U)
#define GPTP_ETNB_CCC_OPC_OPERATION                   (0x00000002U)
#define GPTP_ETNB_GCCR_LTO                            (0x00000004U)
#define GPTP_ETNB_GCCR_LTI                            (0x00000008U)

#define GPTP_ETNF_CCC_OPC_OPERATION_MODE_MASK         (0x00000002U)
#define GPTP_CAPTURE_MASK                             (0x00000003U)
#define GPTP_ETNF_GCCR_TCSS_MASK                      (0x00000300U)
#define GPTP_ETNF_GCCR_TCSS_ADJUSTED_GPTP             (0x00000100U)
#define GPTP_ETNF_GCCR_TCSS_AVTP_PRESENTATION_TIME    (0x00000200U)
#define GPTP_ETNF_GCCR_TCSS_NO_CHANGE                 (0x00000300U)
#define GPTP_ETNF_GCCR_TCR_CAP_START                  (0x00000003U)
#define GPTP_ETNF_GCCR_TCR_CONTINUOUS_CAP_MASK        (0x00000002U)
#define GPTP_ETNF_GCCR_TCR_CONTINUOUS_CAP             (0x00000002U)
#define GPTP_ETNF_GCCR_TCR_MASK                       (0x00000003U)
#define GPTP_ETNF_GCCR_LPTC_MASK                      (0x00000010U)
#define GPTP_ETNF_GCCR_ACTIVATE_SINGLE_SHOT           (0x00000310U)
#define GPTP_ETNF_GCCR_DEACTIVATE_PERIODIC_COMPARE    (0x00000310U)
#define GPTP_ETNF_GCCR_ACTIVATE_PERIODIC_COMPARE      (0x00080310U)

#define GPTP_ETNF_GCCR_LMTT_MASK                      (0x00000020U)
#define GPTP_ETNF_GCCR_LMTT                           (0x00000020U)
#define GPTP_ETNF_GCCR_LI_POSITION                    20U
#define GPTP_ETNF_AVTP_COMPARISION_LIMIT_RANGE        (0x77359400U)
#define GPTP_ETNF_GSR_AFU_MASK                        (0x01000000U)

#define GPTP_ETNF_GSR_AFU_MASK_CAL(num_cmp_unit) /* PRQA S 3472 # Advisory D-4.9 */ \
    (GPTP_ETNF_GSR_AFU_MASK << (num_cmp_unit))
#define GPTP_ETNF_GSR_AFFL_MASK                       (0x00000F00U)
#define GPTP_ETNF_GSR_AFFL_MIN_POSITION               (8U)

#define GPTP_ETNF_GSR_AFFL_MASK_CAL(num_cmp_unit) /* PRQA S 3472 # Advisory D-4.9 */ \
    (GPTP_ETNF_GSR_AFFL_MASK << ((num_cmp_unit) * 4U))
#define GPTP_ETNF_GSR_AFFL_POS_CAL(num_cmp_unit)  /* PRQA S 3472 # Advisory D-4.9 */ \
    (GPTP_ETNF_GSR_AFFL_MIN_POSITION + ((num_cmp_unit) * 4U))

#define GPTP_ETNF_COMPARE_UNIT_MAX                    (7U)

#define GPTP_ETND_GPTMA_GTM_CSS_POS                   (1U)
#define GPTP_ETND_ONE_SECOND                          (0x3B9ACA00UL)
#define GPTP_CLEAR_STATUS                             (1U)
#define GPTP_SET_MATCH_INTERRUPT                      (1U)

#define GPTP_ETNE_PTPTMEC_TE_MASK                     (0x00000003U)

#define GPTP_ETNE_SET_PTPTIVC_320MHZ                  (0x19000000U)
#define GPTP_ZERO                                     (0U)

/***********************************************************************************************************************
 * Typedef definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Exported global variables (to be accessed by other files)
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Exported global function
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Private global variables and functions
 ***********************************************************************************************************************/
static gptp_state_t g_gptp_timer_status[GPTP_MAX_TIMER_NUMBER];
static uint32_t     g_gptp_counter_value = 0; /* PRQA S 3218 # Advisory R-8.9 */

static fsp_err_t r_gptp_get_counter_value(uint32_t * p_value);
static fsp_err_t r_gptp_wait_ptp_request_completed(gptp_ctrl_t * const p_ctrl, uint32_t mask);
static uint32_t  r_gptp_get_elapsed_time(uint32_t * time_out_count);
static void      r_gptp_perodic_load_compare_data(gptp_instance_ctrl_t * p_instance_ctrl,
                                                  uint8_t                compare_unit,
                                                  const uint32_t * const p_list_compare_value,
                                                  uint32_t               start_time);
static fsp_err_t r_gptp_fifo_load_compare_data(gptp_instance_ctrl_t * p_instance_ctrl,
                                               uint8_t                compare_unit,
                                               const uint32_t * const p_list_compare_value,
                                               uint8_t                num_entries);
static fsp_err_t r_gptp_verify_compare_value(gptp_ctrl_t * const p_ctrl,
                                             uint32_t            compare_value,
                                             gptp_compare_mode_t compare_mode);
static fsp_err_t r_gptp_avtp_fifo_get_fill_level(gptp_instance_ctrl_t * p_instance_ctrl,
                                                 uint8_t                unit,
                                                 uint32_t             * p_fill_level);
static fsp_err_t r_gptp_avtp_fifo_write_hw(gptp_ctrl_t          * p_ctrl,
                                           gptp_instance_ctrl_t * p_instance_ctrl,
                                           uint8_t                unit,
                                           uint32_t               compare_value);
static uint32_t  r_gptp_sw_fifo_front(gptp_sw_fifo_t * p_sw_fifo);
static void      r_gptp_sw_fifo_pop(gptp_sw_fifo_t * p_sw_fifo);
static fsp_err_t r_gptp_enqueue_remaining_entries_to_sw_fifo(gptp_ctrl_t * const p_ctrl,
                                                             gptp_sw_fifo_t    * p_sw_fifo,
                                                             uint32_t            num_entries,
                                                             uint32_t          * p_list_compare_value,
                                                             uint32_t            current_index);

/** GPTP HAL API mapping for GPTP Controller interface */
const gptp_api_t g_gptp_on_gptp =            /* PRQA S 1502 # Advisory R-2.8 */
{
    .open           = R_GPTP_Open,           /* PRQA S 3635 # Advisory R-17.12 */
    .close          = R_GPTP_Close,          /* PRQA S 3635 # Advisory R-17.12 */
    .timerCfg       = R_GPTP_TimerCfg,       /* PRQA S 3635 # Advisory R-17.12 */
    .start          = R_GPTP_Start,          /* PRQA S 3635 # Advisory R-17.12 */
    .stop           = R_GPTP_Stop,           /* PRQA S 3635 # Advisory R-17.12 */
    .timerValueGet  = R_GPTP_TimerValueGet,  /* PRQA S 3635 # Advisory R-17.12 */
    .timerOffsetSet = R_GPTP_TimerOffsetSet, /* PRQA S 3635 # Advisory R-17.12 */
    .timerRateSet   = R_GPTP_TimerRateSet,   /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet    = R_GPTP_CallbackSet,    /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GPTP
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/********************************************************************************************************************//**
 * @brief Resets GPTP device. Implements @ref gptp_api_t::open.
 * @param[in] p_ctrl                                Pointer to control block.
 * @param[in] p_cfg                                 Pointer to configuration block.
 * @retval  FSP_SUCCESS                             Channel opened successfully.
 * @retval  FSP_ERR_ASSERTION                       Pointer to GPTP control block or configuration structure is NULL.
 * @retval  FSP_ERR_ALREADY_OPEN                    Control block has already been opened or channel is being used by another
 *                                                  instance. Call close() then open() to reconfigure.
 * @retval  FSP_ERR_INVALID_POINTER                 Pointer to p_cfg is NULL.
 ***********************************************************************************************************************/
fsp_err_t R_GPTP_Open (gptp_ctrl_t * const p_ctrl, gptp_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t              err             = FSP_SUCCESS;
    gptp_instance_ctrl_t * p_instance_ctrl = (gptp_instance_ctrl_t *) p_ctrl;      /* PRQA S 0316 # Advisory R-11.5 */

#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(NULL != p_cfg, FSP_ERR_INVALID_POINTER);
    GPTP_ERROR_RETURN((GPTP_OPEN != p_instance_ctrl->open), FSP_ERR_ALREADY_OPEN);
#endif
    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */

    /* Initialize configuration of GPTP module. */
    p_instance_ctrl->p_cfg             = p_cfg;
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;

    /* Initialize registers address of GPTP module. */
    if (p_extend->eth_reg == GPTP_ETH_REG_TSN)
    {
#if (BSP_FEATURE_ETND_IS_AVAILABLE)
        R_GPTMA0_Type * p_reg_gptma;

        p_reg_gptma = (R_GPTMA0_Type *) R_GPTMA0_BASE;                                                    /* PRQA S 0306 # Advisory R-11.4 */

        p_instance_ctrl->gptp_reg_tsn.p_reg_tme       = (volatile uint8_t *) &p_reg_gptma->TME;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_tmd       = (volatile uint8_t *) &p_reg_gptma->TMD;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gct00     = (const volatile uint32_t *) &p_reg_gptma->GCT00;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gct01     = (const volatile uint32_t *) &p_reg_gptma->GCT01;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gct02     = (const volatile uint16_t *) &p_reg_gptma->GCT02;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gct10     = (const volatile uint32_t *) &p_reg_gptma->GCT10;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gct11     = (const volatile uint32_t *) &p_reg_gptma->GCT11;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gct12     = (const volatile uint16_t *) &p_reg_gptma->GCT12;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gtov00    = (volatile uint32_t *) &p_reg_gptma->GTOV00;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gtov01    = (volatile uint32_t *) &p_reg_gptma->GTOV01;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gtov02    = (volatile uint16_t *) &p_reg_gptma->GTOV02;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gtov10    = (volatile uint32_t *) &p_reg_gptma->GTOV10;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gtov11    = (volatile uint32_t *) &p_reg_gptma->GTOV11;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gtov12    = (volatile uint16_t *) &p_reg_gptma->GTOV12;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gtiv0     = (volatile uint32_t *) &p_reg_gptma->GTIV0;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gtiv1     = (volatile uint32_t *) &p_reg_gptma->GTIV1;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gie       = (volatile uint8_t *) &p_reg_gptma->GIE;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gis       = (volatile uint8_t *) &p_reg_gptma->GIS;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gid       = (volatile uint8_t *) &p_reg_gptma->GID;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gtm[0]    = (volatile uint8_t *) &p_reg_gptma->GTM0;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_gtm[1]    = (volatile uint8_t *) &p_reg_gptma->GTM1;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_tcm[0]    = (volatile uint8_t *) &p_reg_gptma->TCM0;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_tcm[1]    = (volatile uint8_t *) &p_reg_gptma->TCM1;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_tffcec[0] = (const volatile uint8_t *) &p_reg_gptma->TFFCEC0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_tffcec[1] = (const volatile uint8_t *) &p_reg_gptma->TFFCEC1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_tcst[0]   = (volatile uint32_t *) &p_reg_gptma->TCST0;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_tcst[1]   = (volatile uint32_t *) &p_reg_gptma->TCST1;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_tcd[0]    = (volatile uint32_t *) &p_reg_gptma->TCD0;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_tcd[1]    = (volatile uint32_t *) &p_reg_gptma->TCD1;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_tpv[0]    = (const volatile uint32_t *) &p_reg_gptma->TPV0;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_tsn.p_reg_tpv[1]    = (const volatile uint32_t *) &p_reg_gptma->TPV1;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif                                                                                                    /* BSP_FEATURE_ETND_IS_AVAILABLE */
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_T1S)
    {
#if (BSP_FEATURE_ETNF_IS_AVAILABLE)
        R_ETNF0_Type * p_reg_etnf;

        p_reg_etnf = (R_ETNF0_Type *) R_ETNF0_BASE;                                                 /* PRQA S 0306 # Advisory R-11.4 */

        p_instance_ctrl->gptp_reg_t1s.p_reg_ccc     = (volatile uint32_t *) &p_reg_etnf->CCC;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gccr    = (volatile uint32_t *) &p_reg_etnf->GCCR;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gti     = (volatile uint32_t *) &p_reg_etnf->GTI;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gct0    = (volatile uint32_t *) &p_reg_etnf->GCT0;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gct1    = (volatile uint32_t *) &p_reg_etnf->GCT1;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gct2    = (volatile uint32_t *) &p_reg_etnf->GCT2;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gto0    = (volatile uint32_t *) &p_reg_etnf->GTO0;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gto1    = (volatile uint32_t *) &p_reg_etnf->GTO1;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gto2    = (volatile uint32_t *) &p_reg_etnf->GTO2;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gmtt    = (volatile uint32_t *) &p_reg_etnf->GMTT;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gptc    = (volatile uint32_t *) &p_reg_etnf->GPTC;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gic     = (volatile uint32_t *) &p_reg_etnf->GIC;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gis     = (volatile uint32_t *) &p_reg_etnf->GIS;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gsr     = (const volatile uint32_t *) &p_reg_etnf->GSR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gptf[0] = (volatile uint32_t *) &p_reg_etnf->GPTF0;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gptf[1] = (volatile uint32_t *) &p_reg_etnf->GPTF1;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gptf[2] = (volatile uint32_t *) &p_reg_etnf->GPTF2;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gptf[3] = (volatile uint32_t *) &p_reg_etnf->GPTF3;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Write max transit time to register */
        (*p_instance_ctrl->gptp_reg_t1s.p_reg_gmtt) = p_extend->max_transit_time;

        /* Enable load value */
        (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) |= GPTP_ETNF_GCCR_LMTT;

        /* Wait for GCCR.LMTT = 0 */
        err = r_gptp_wait_ptp_request_completed(p_ctrl, GPTP_ETNF_GCCR_LMTT_MASK);
        if (FSP_SUCCESS != err)
        {
            return err;
        }
        else
        {
            /* Do nothing*/
        }

        /* Enable presentation time match interrupt */
        if (0U != p_extend->avtp_time_match_isr)
        {
            (*p_instance_ctrl->gptp_reg_t1s.p_reg_gic) = p_extend->avtp_time_match_isr;
        }
#endif                                                                                          /* BSP_FEATURE_ETNF_IS_AVAILABLE */
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_AVB)
    {
#if (BSP_FEATURE_ETNB_IS_AVAILABLE)                                                             /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
        R_ETNB0_Type * p_reg_etnb;

        p_reg_etnb = (R_ETNB0_Type *) (R_ETNB0_BASE + (ETHER_AVBn_OFFSET * p_extend->channel)); /* PRQA S 0306 # Advisory R-11.4 */

        p_instance_ctrl->gptp_reg_avb.p_reg_ccc  = (volatile uint32_t *) &p_reg_etnb->CCC;
        p_instance_ctrl->gptp_reg_avb.p_reg_gccr = (volatile uint32_t *) &p_reg_etnb->GCCR;
        p_instance_ctrl->gptp_reg_avb.p_reg_gti  = (volatile uint32_t *) &p_reg_etnb->GTI;
        p_instance_ctrl->gptp_reg_avb.p_reg_gct0 = (volatile uint32_t *) &p_reg_etnb->GCT0;
        p_instance_ctrl->gptp_reg_avb.p_reg_gct1 = (volatile uint32_t *) &p_reg_etnb->GCT1;
        p_instance_ctrl->gptp_reg_avb.p_reg_gct2 = (volatile uint32_t *) &p_reg_etnb->GCT2;
        p_instance_ctrl->gptp_reg_avb.p_reg_gto0 = (volatile uint32_t *) &p_reg_etnb->GTO0;
        p_instance_ctrl->gptp_reg_avb.p_reg_gto1 = (volatile uint32_t *) &p_reg_etnb->GTO1;
        p_instance_ctrl->gptp_reg_avb.p_reg_gto2 = (volatile uint32_t *) &p_reg_etnb->GTO2;
#endif                                                          /* BSP_FEATURE_ETNB_IS_AVAILABLE */
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_TSNSWA)
    {
#if (BSP_FEATURE_ETNE_IS_AVAILABLE)                             /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
        R_ETNE0_GPTMA_Type * p_reg_etne;

        p_reg_etne = (R_ETNE0_GPTMA_Type *) R_ETNE0_GPTMA_BASE; /* PRQA S 0306 # Advisory R-11.4 */

        p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptmec     = (volatile uint32_t *) &p_reg_etne->PTPTMEC;
        p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptmdc     = (volatile uint32_t *) &p_reg_etne->PTPTMDC;
        p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm00 = (volatile uint32_t *) &p_reg_etne->PTPGPTPTM00;
        p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm01 = (volatile uint32_t *) &p_reg_etne->PTPGPTPTM01;
        p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm10 = (volatile uint32_t *) &p_reg_etne->PTPGPTPTM10;
        p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm11 = (volatile uint32_t *) &p_reg_etne->PTPGPTPTM11;
        p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm20 = (volatile uint32_t *) &p_reg_etne->PTPGPTPTM20;
        p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm21 = (volatile uint32_t *) &p_reg_etne->PTPGPTPTM21;
        p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptivc0    = (volatile uint32_t *) &p_reg_etne->PTPTIVC0;
        p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptivc1    = (volatile uint32_t *) &p_reg_etne->PTPTIVC1;
        p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc00   = (volatile uint32_t *) &p_reg_etne->PTPTOVC00;
        p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc10   = (volatile uint32_t *) &p_reg_etne->PTPTOVC10;
        p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc20   = (volatile uint32_t *) &p_reg_etne->PTPTOVC20;
        p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc01   = (volatile uint32_t *) &p_reg_etne->PTPTOVC01;
        p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc11   = (volatile uint32_t *) &p_reg_etne->PTPTOVC11;
        p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc21   = (volatile uint32_t *) &p_reg_etne->PTPTOVC21;
#endif                                 /* BSP_FEATURE_ETNE_IS_AVAILABLE */
    }
    else
    {
        /* Do nothing */
        ;
    }

    p_instance_ctrl->open = GPTP_OPEN;
    err = FSP_SUCCESS;

    return err;
}                                                                             /* End of function R_GPTP_Open() */

/*******************************************************************************************************************//**
 * Stops counter, disables output pins, and clears internal driver data.  Implements @ref gptp_api_t::close.
 * @param[in] p_ctrl                   Pointer to control block.
 * @retval FSP_SUCCESS                 Timer closed.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_Close (gptp_ctrl_t * const p_ctrl)                           /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t              err             = FSP_SUCCESS;
    gptp_instance_ctrl_t * p_instance_ctrl = (gptp_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

#if (BSP_FEATURE_ETNF_IS_AVAILABLE)
    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    if (p_extend->eth_reg == GPTP_ETH_REG_T1S)
    {
        /* Reset list software fifo for FIFO based single shot compare*/
        for (uint8_t i = 0; i < GPTP_ETNF_FIFO_COMPARE_MAX_UNIT; i++)                                        /* PRQA S 1710 # Advisory D-4.5 */
        {
            p_instance_ctrl->list_sw_fifo[i].head  = 0;
            p_instance_ctrl->list_sw_fifo[i].head  = 0;
            p_instance_ctrl->list_sw_fifo[i].tail  = 0;
            p_instance_ctrl->list_sw_fifo[i].count = 0;
            (void) memset(p_instance_ctrl->list_sw_fifo[i].list_compare_value, 0,
                          sizeof(p_instance_ctrl->list_sw_fifo[i].list_compare_value));
        }

        /* Clear presentime match flag */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gis = NULL;

        /* Disable presentime match interrupt */
        p_instance_ctrl->gptp_reg_t1s.p_reg_gic = NULL;
    }
#endif

    /** Clear configure block parameters. */
    p_instance_ctrl->p_cfg = NULL;

#if (BSP_FEATURE_ETND_IS_AVAILABLE)
    p_instance_ctrl->gptp_reg_tsn.p_reg_tme    = NULL;
    p_instance_ctrl->gptp_reg_tsn.p_reg_tmd    = NULL;
    p_instance_ctrl->gptp_reg_tsn.p_reg_gct00  = NULL;
    p_instance_ctrl->gptp_reg_tsn.p_reg_gct01  = NULL;
    p_instance_ctrl->gptp_reg_tsn.p_reg_gct02  = NULL;
    p_instance_ctrl->gptp_reg_tsn.p_reg_gct10  = NULL;
    p_instance_ctrl->gptp_reg_tsn.p_reg_gct11  = NULL;
    p_instance_ctrl->gptp_reg_tsn.p_reg_gct12  = NULL;
    p_instance_ctrl->gptp_reg_tsn.p_reg_gtov00 = NULL;
    p_instance_ctrl->gptp_reg_tsn.p_reg_gtov01 = NULL;
    p_instance_ctrl->gptp_reg_tsn.p_reg_gtov02 = NULL;
    p_instance_ctrl->gptp_reg_tsn.p_reg_gtov10 = NULL;
    p_instance_ctrl->gptp_reg_tsn.p_reg_gtov11 = NULL;
    p_instance_ctrl->gptp_reg_tsn.p_reg_gtov12 = NULL;
    p_instance_ctrl->gptp_reg_tsn.p_reg_gtiv0  = NULL;
    p_instance_ctrl->gptp_reg_tsn.p_reg_gtiv1  = NULL;
#endif                                 /* BSP_FEATURE_ETND_IS_AVAILABLE */

#if (BSP_FEATURE_ETNF_IS_AVAILABLE)
    p_instance_ctrl->gptp_reg_t1s.p_reg_ccc  = NULL;
    p_instance_ctrl->gptp_reg_t1s.p_reg_gccr = NULL;
    p_instance_ctrl->gptp_reg_t1s.p_reg_gti  = NULL;
    p_instance_ctrl->gptp_reg_t1s.p_reg_gct0 = NULL;
    p_instance_ctrl->gptp_reg_t1s.p_reg_gct1 = NULL;
    p_instance_ctrl->gptp_reg_t1s.p_reg_gct2 = NULL;
    p_instance_ctrl->gptp_reg_t1s.p_reg_gto0 = NULL;
    p_instance_ctrl->gptp_reg_t1s.p_reg_gto1 = NULL;
    p_instance_ctrl->gptp_reg_t1s.p_reg_gto2 = NULL;
#endif                                 /* BSP_FEATURE_ETNF_IS_AVAILABLE */

#if (BSP_FEATURE_ETNB_IS_AVAILABLE)    /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    p_instance_ctrl->gptp_reg_avb.p_reg_ccc  = NULL;
    p_instance_ctrl->gptp_reg_avb.p_reg_gccr = NULL;
    p_instance_ctrl->gptp_reg_avb.p_reg_gti  = NULL;
    p_instance_ctrl->gptp_reg_avb.p_reg_gct0 = NULL;
    p_instance_ctrl->gptp_reg_avb.p_reg_gct1 = NULL;
    p_instance_ctrl->gptp_reg_avb.p_reg_gct2 = NULL;
    p_instance_ctrl->gptp_reg_avb.p_reg_gto0 = NULL;
    p_instance_ctrl->gptp_reg_avb.p_reg_gto1 = NULL;
    p_instance_ctrl->gptp_reg_avb.p_reg_gto2 = NULL;
#endif                                 /* BSP_FEATURE_ETNB_IS_AVAILABLE */

#if (BSP_FEATURE_ETNE_IS_AVAILABLE)    /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptmec     = NULL;
    p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptmdc     = NULL;
    p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm00 = NULL;
    p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm01 = NULL;
    p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm10 = NULL;
    p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm11 = NULL;
    p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm20 = NULL;
    p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm21 = NULL;
    p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptivc0    = NULL;
    p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptivc1    = NULL;
    p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc00   = NULL;
    p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc10   = NULL;
    p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc20   = NULL;
    p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc01   = NULL;
    p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc11   = NULL;
    p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc21   = NULL;
#endif                                 /* BSP_FEATURE_ETNE_IS_AVAILABLE */

    p_instance_ctrl->open = 0;

    return err;
}                                                                                                                 /* End of function R_GPTP_Close() */

/*******************************************************************************************************************//**
 * Configure GPTP timer parameters.  Implements @ref gptp_api_t::timerCfg.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implemention.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_TimerCfg (gptp_ctrl_t * const p_ctrl, uint8_t timer, gptp_timer_cfg_t const * const p_timer_cfg) /* PRQA S 3673,1505 # Advisory R-8.13,Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(timer);
    FSP_PARAMETER_NOT_USED(p_timer_cfg);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Starts the GPTP timer. Implements @ref gptp_api_t::start.
 * @param[in] p_ctrl                   Pointer to control block.
 * @param[in] timer                    Timer index.
 * @retval FSP_SUCCESS                 Timer started.
 * @retval FSP_ERR_ASSERTION           p_ctrl is null.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_STATE       Timer not in valid state.
 * @retval FSP_ERR_INVALID_ARGUMENT    Timer index invalid.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_Start (gptp_ctrl_t * const p_ctrl, uint8_t timer)                        /* PRQA S 3673,1505 # Advisory R-8.13,Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    gptp_instance_ctrl_t const * p_instance_ctrl = (gptp_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    GPTP_ERROR_RETURN(GPTP_MAX_TIMER_NUMBER > timer, FSP_ERR_INVALID_ARGUMENT);
#endif
    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    if (p_extend->eth_reg == GPTP_ETH_REG_TSN)
    {
        if (timer < GPTP_MAX_TIMER_NUMBER)
        {
            /* GPTP Timer Enable */
            if (g_gptp_timer_status[timer] == GPTP_STATE_COUNTING)
            {
                err = FSP_ERR_INVALID_STATE;
            }
            else
            {
                (*p_instance_ctrl->gptp_reg_tsn.p_reg_tme) |= (uint8_t) (GPTP_TIMER_ENABLE << timer);
                g_gptp_timer_status[timer]                  = GPTP_STATE_COUNTING;
            }
        }
        else
        {
            /* No timer index found */
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_T1S)
    {
        /* For T1S, gPTP timer will start after ETNFnCCC.CSEL configure and transit to operation mode. */
        err = FSP_ERR_UNSUPPORTED;
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_AVB)
    {
        /* For AVB, gPTP timer will start after ETNFnCCC.CSEL configure and transit to operation mode. */
        err = FSP_ERR_UNSUPPORTED;
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_TSNSWA)
    {
        if (timer < GPTP_MAX_TIMER_NUMBER)
        {
            /* Check if GPTP Timer t is already Enable */
            if (0U != ((*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptmec) & ((uint32_t) GPTP_TIMER_ENABLE << timer)))
            {
                err = FSP_ERR_INVALID_STATE;
            }
            else
            {
                if (timer == GPTP_TIMER_DOMAIN_0)
                {
                    (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptivc0) = GPTP_ETNE_SET_PTPTIVC_320MHZ;
                }
                else
                {
                    (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptivc1) = GPTP_ETNE_SET_PTPTIVC_320MHZ;
                }

                /* gPTP Timer Enable Configuration */
                (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptmec) |= (uint32_t) GPTP_TIMER_ENABLE << timer;
            }
        }
        else
        {
            /* No timer index found */
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else
    {
        /* API unsupported for this ethernet register */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                                                                         /* End of function R_GPTP_Start() */

/*******************************************************************************************************************//**
 * Stops the GPTP timer.  Implements @ref gptp_api_t::stop.
 * @param[in] p_ctrl                   Pointer to control block.
 * @param[in] timer                    Timer index.
 * @retval FSP_SUCCESS                 Timer stopped.
 * @retval FSP_ERR_ASSERTION           p_ctrl was NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_STATE       Timer not in valid state.
 * @retval FSP_ERR_INVALID_ARGUMENT    Timer index invalid.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_Stop (gptp_ctrl_t * const p_ctrl, uint8_t timer)                         /* PRQA S 3673,1505 # Advisory R-8.13,Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    gptp_instance_ctrl_t const * p_instance_ctrl = (gptp_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    GPTP_ERROR_RETURN(GPTP_MAX_TIMER_NUMBER > timer, FSP_ERR_INVALID_ARGUMENT);
#endif

    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    if (p_extend->eth_reg == GPTP_ETH_REG_TSN)
    {
        if (timer < GPTP_MAX_TIMER_NUMBER)
        {
            if (g_gptp_timer_status[timer] == GPTP_STATE_STOPPED)
            {
                err = FSP_ERR_INVALID_STATE;
            }
            else
            {
                (*p_instance_ctrl->gptp_reg_tsn.p_reg_tmd) |= (uint8_t) (GPTP_TIMER_DISABLE_1 << timer);
                g_gptp_timer_status[timer]                  = GPTP_STATE_STOPPED;

                /* Clear interrupt status */
                *(p_instance_ctrl->gptp_reg_tsn.p_reg_gis) |= ((uint8_t) GPTP_CLEAR_STATUS << timer);

                /* Disable interrupt */
                *(p_instance_ctrl->gptp_reg_tsn.p_reg_gie) &= ~((uint8_t) GPTP_CLEAR_STATUS << timer);
            }
        }
        else
        {
            /* No timer index found */
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_T1S)
    {
        /* For T1S, gPTP timer stop when ETH not in operation mode. */
        err = FSP_ERR_UNSUPPORTED;
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_AVB)
    {
        /* For AVB, gPTP timer stop when ETH not in operation mode. */
        err = FSP_ERR_UNSUPPORTED;
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_TSNSWA)
    {
        if (timer < GPTP_MAX_TIMER_NUMBER)
        {
            (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptmdc) |= (uint32_t) GPTP_TIMER_DISABLE_1 << timer;
        }
        else
        {
            /* No timer index found */
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else
    {
        /* API unsupported for this ethernet register */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                                                                                                    /* End of function R_GPTP_Stop() */

/*******************************************************************************************************************//**
 * Get the current time value to GPTP timer. Implements @ref gptp_api_t::timerValueGet.
 * @param[in] p_ctrl                   Pointer to control block.
 * @param[in] timer                    Timer index.
 * @param[in] p_timer_value            Pointer to timer value.
 * @retval FSP_SUCCESS                 Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    Timer index invalid.
 * @retval FSP_ERR_INVALID_STATE       Timer not in valid state.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_TimerValueGet (gptp_ctrl_t * const p_ctrl, uint8_t timer, gptp_timer_value_t * const p_timer_value) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    gptp_instance_ctrl_t const * p_instance_ctrl = (gptp_instance_ctrl_t const *) p_ctrl;                            /* PRQA S 0316 # Advisory R-11.5 */

#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    GPTP_ERROR_RETURN(GPTP_MAX_TIMER_NUMBER > timer, FSP_ERR_INVALID_ARGUMENT);
#endif

    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    if (p_extend->eth_reg == GPTP_ETH_REG_TSN)
    {
        if (timer == GPTP_TIMER_DOMAIN_0)
        {
            /* Get the nanosecond part of the GPTP timer */
            p_timer_value->time_nsec = (*p_instance_ctrl->gptp_reg_tsn.p_reg_gct00);

            /* Get the lower 32 bit of second part of the GPTP timer */
            p_timer_value->time_sec_lower = (*p_instance_ctrl->gptp_reg_tsn.p_reg_gct01);

            /* Get the upper 16 bit of second part of the GPTP timer */
            p_timer_value->time_sec_upper = (uint16_t) (*p_instance_ctrl->gptp_reg_tsn.p_reg_gct02);
        }
        else if (timer == GPTP_TIMER_DOMAIN_1)
        {
            /* Get the nanosecond part of the GPTP timer */
            p_timer_value->time_nsec = (*p_instance_ctrl->gptp_reg_tsn.p_reg_gct10);

            /* Get the lower 32 bit of second part of the GPTP timer */
            p_timer_value->time_sec_lower = (*p_instance_ctrl->gptp_reg_tsn.p_reg_gct11);

            /* Get the upper 16 bit of second part of the GPTP timer */
            p_timer_value->time_sec_upper = (uint16_t) (*p_instance_ctrl->gptp_reg_tsn.p_reg_gct12);
        }
        else
        {
            /* No timer index found */
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_T1S)
    {
        if (timer == GPTP_TIMER_DOMAIN_0)
        {
            /* T1S gPTP */
            if ((0UL != ((*p_instance_ctrl->gptp_reg_t1s.p_reg_ccc) & GPTP_ETNF_CCC_CSEL_MASK)) &&
                (0UL == ((*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) & GPTP_CAPTURE_MASK)))
            {
                /* There is a clock to gPTP and no Active Time Request */
                /* Set Source as gPTP Timer value TCSS = 01 */
                (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) =
                    ((*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) & ~GPTP_ETNF_GCCR_TCSS_MASK) |
                    GPTP_ETNF_GCCR_TCSS_ADJUSTED_GPTP;

                /* Set GCCR.TCR = 11 */
                (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) |= GPTP_ETNF_GCCR_TCR_CAP_START;

                /* Wait for GCCR.TCR = 00 */
                err = r_gptp_wait_ptp_request_completed(p_ctrl, GPTP_ETNF_GCCR_TCR_MASK);

                if (FSP_SUCCESS == err)
                {
                    /* Timeout Not Occurred - Return Valid TimeStamp */
                    err = FSP_SUCCESS;
                }
                else
                {
                    /* Timeout !!! - Return Not valid TimeStamp  */
                    err = FSP_ERR_TIMEOUT;
                }
            }
            else
            {
                err = FSP_ERR_INVALID_STATE;
            }

            if (FSP_SUCCESS == err)
            {
                p_timer_value->time_nsec      = (*p_instance_ctrl->gptp_reg_t1s.p_reg_gct0);
                p_timer_value->time_sec_lower = (*p_instance_ctrl->gptp_reg_t1s.p_reg_gct1);

                /* In ETNFnGCT2, only the lower 16 bits are valid, casting to uint16 does no problem. */
                p_timer_value->time_sec_upper =
                    (uint16_t) ((*p_instance_ctrl->gptp_reg_t1s.p_reg_gct2) & GPTP_GCT2_UPPER_SECOND_MASK);
            }
            else
            {
                /* Return 0 as TS */
                p_timer_value->time_nsec      = (uint32_t) 0x0U;
                p_timer_value->time_sec_lower = (uint32_t) 0x0U;
                p_timer_value->time_sec_upper = (uint16_t) 0x0U;
            }
        }
        else
        {
            /* No timer index found */
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_AVB)
    {
        if ((timer == GPTP_TIMER_DOMAIN_0) || (timer == GPTP_TIMER_DOMAIN_1))
        {
            /* AVB gPTP */
            if ((0UL != ((*p_instance_ctrl->gptp_reg_avb.p_reg_ccc) & GPTP_ETNB_CCC_CSEL_MASK)) &&
                (0UL == ((*p_instance_ctrl->gptp_reg_avb.p_reg_gccr) & GPTP_CAPTURE_MASK)))
            {
                /* There is a clock to gPTP and no Active Time Request */
                /* Set Source as gPTP Timer value TCSS = 01 */
                (*p_instance_ctrl->gptp_reg_avb.p_reg_gccr) =
                    ((*p_instance_ctrl->gptp_reg_avb.p_reg_gccr) & ~GPTP_ETNB_GCCR_TCSS_MASK) |
                    GPTP_ETNB_GCCR_TCSS_ADJUSTED_GPTP;

                /* Set GCCR.TCR = 11 */
                (*p_instance_ctrl->gptp_reg_avb.p_reg_gccr) |= GPTP_ETNB_GCCR_TCR_CAP_START;

                /* Wait for GCCR.TCR = 00 */
                err = r_gptp_wait_ptp_request_completed(p_ctrl, GPTP_ETNB_GCCR_TCR_MASK);

                if (FSP_SUCCESS == err)
                {
                    /* Timeout Not Occurred - Return Valid TimeStamp */
                    err = FSP_SUCCESS;
                }
                else
                {
                    /* Timeout !!! - Return Not valid TimeStamp  */
                    err = FSP_ERR_TIMEOUT;
                }
            }
            else
            {
                err = FSP_ERR_INVALID_STATE;
            }

            if (FSP_SUCCESS == err)
            {
                p_timer_value->time_nsec      = (*p_instance_ctrl->gptp_reg_avb.p_reg_gct0);
                p_timer_value->time_sec_lower = (*p_instance_ctrl->gptp_reg_avb.p_reg_gct1);

                /* In ETNBnGCT2, only the lower 16 bits are valid, casting to uint16 does no problem. */
                p_timer_value->time_sec_upper =
                    (uint16_t) ((*p_instance_ctrl->gptp_reg_avb.p_reg_gct2) & GPTP_GCT2_UPPER_SECOND_MASK);
            }
            else
            {
                /* Return 0 as TS */
                p_timer_value->time_nsec      = (uint32_t) 0x0U;
                p_timer_value->time_sec_lower = (uint32_t) 0x0U;
                p_timer_value->time_sec_upper = (uint16_t) 0x0U;
            }
        }
        else
        {
            /* No timer index found */
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_TSNSWA)
    {
        if (timer < GPTP_MAX_TIMER_NUMBER)
        {
            /* gPTP timer status check */
            if (0UL != ((*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptmec) & GPTP_ETNE_PTPTMEC_TE_MASK))
            {
                if (timer == GPTP_TIMER_DOMAIN_0)
                {
                    p_timer_value->time_nsec      = (uint32_t) (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm00);
                    p_timer_value->time_sec_lower = (uint32_t) (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm10);
                    p_timer_value->time_sec_upper = (uint16_t) (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm20);
                }
                else
                {
                    p_timer_value->time_nsec      = (uint32_t) (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm01);
                    p_timer_value->time_sec_lower = (uint32_t) (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm11);
                    p_timer_value->time_sec_upper = (uint16_t) (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptpgptptm21);
                }

                err = FSP_SUCCESS;
            }
            else
            {
                /* Return 0 as TS */
                p_timer_value->time_nsec      = (uint32_t) 0x0U;
                p_timer_value->time_sec_lower = (uint32_t) 0x0U;
                p_timer_value->time_sec_upper = (uint16_t) 0x0U;

                err = FSP_ERR_NOT_ENABLED;
            }
        }
        else
        {
            /* No timer index found */
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else
    {
        /* API unsupported for this ethernet register */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                                                                           /* End of function R_GPTP_TimerValueGet() */

/*******************************************************************************************************************//**
 * Set time offset correction to GPTP timer. Implements @ref gptp_api_t::timerOffsetSet.
 * @note The corrected timer value follows: timer = raw_counter + increment + offset (all blocks).
 * Offset is unsigned; negative values return FSP_ERR_INVALID_ARGUMENT.
 * TSN/TSNSWA: offset is added directly to the running counter (auto-applied).
 * T1S/AVB: offset is loaded via the GCCR.LTO request bit and reflected in the
 * corrected (captured) value.
 * @param[in] p_ctrl                   Pointer to control block.
 * @param[in] timer                    Timer index.
 * @param[in] offset Timer offset value in nanoseconds (unsigned, must be >= 0).
 * @retval FSP_SUCCESS                 Offset applied successfully.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    Timer index invalid or offset is negative.
 * @retval FSP_ERR_INVALID_STATE       Timer not in valid state.
 * @retval FSP_ERR_UNSUPPORTED         API not supported for the configured Ethernet register.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_TimerOffsetSet (gptp_ctrl_t * const p_ctrl, uint8_t timer, int64_t offset) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    gptp_instance_ctrl_t const * p_instance_ctrl = (gptp_instance_ctrl_t const *) p_ctrl;   /* PRQA S 0316 # Advisory R-11.5 */
#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    GPTP_ERROR_RETURN(GPTP_MAX_TIMER_NUMBER > timer, FSP_ERR_INVALID_ARGUMENT);
#endif
    uint32_t operation_mode              = 0U;
    uint32_t load_time_inc               = 0U;
    uint64_t total_sec                   = (uint64_t) offset / GPTP_NANOSEC_TO_SEC;
    uint32_t ns_part                     = (uint32_t) ((uint64_t) offset % GPTP_NANOSEC_TO_SEC);
    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */

    /* HW offset register is UNSIGNED; negative offset corrupts sec/ns split -> always reject */
    if ((int64_t) GPTP_ZERO > offset)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if (p_extend->eth_reg == GPTP_ETH_REG_TSN)
    {
        if (timer == GPTP_TIMER_DOMAIN_0)
        {
            /* Set the upper 16 bit of second part of the GPTP timer GTOVt2 (t = 0) */
            (*p_instance_ctrl->gptp_reg_tsn.p_reg_gtov02) = (uint16_t) (total_sec >> GPTP_UPPER_POSITION);

            /* Set the lower 32 bit of second part of the GPTP timer GTOVt1 (t = 0) */
            (*p_instance_ctrl->gptp_reg_tsn.p_reg_gtov01) = (uint32_t) (total_sec & GPTP_FIRST_32BIT);

            /* Set the nanosecond part of the GPTP timer GTOVt0 (t = 0) */
            (*p_instance_ctrl->gptp_reg_tsn.p_reg_gtov00) = ns_part;
        }
        else if (timer == GPTP_TIMER_DOMAIN_1)
        {
            /* Set the upper 16 bit of second part of the GPTP timer GTOVt2 (t = 1) */
            (*p_instance_ctrl->gptp_reg_tsn.p_reg_gtov12) = (uint16_t) (total_sec >> GPTP_UPPER_POSITION);

            /* Set the lower 32 bit of second part of the GPTP timer GTOVt1 (t = 1) */
            (*p_instance_ctrl->gptp_reg_tsn.p_reg_gtov11) = (uint32_t) (total_sec & GPTP_FIRST_32BIT);

            /* Set the nanosecond part of the GPTP timer GTOVt0 (t = 1) */
            (*p_instance_ctrl->gptp_reg_tsn.p_reg_gtov10) = ns_part;
        }
        else
        {
            /* No timer index found */
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_T1S)
    {
        if (timer == GPTP_TIMER_DOMAIN_0)
        {
            operation_mode = (*p_instance_ctrl->gptp_reg_t1s.p_reg_ccc) & GPTP_ETNF_CCC_OPC_MASK;
            load_time_inc  = (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) & GPTP_ETNF_GCCR_LTO;

            if ((GPTP_ETNF_CCC_OPC_OPERATION != operation_mode) || (0U == load_time_inc))
            {
                /* Set the nanosecond */
                (*p_instance_ctrl->gptp_reg_t1s.p_reg_gto0) = ns_part;

                /* Set the second */
                (*p_instance_ctrl->gptp_reg_t1s.p_reg_gto1) = (uint32_t) (total_sec & GPTP_FIRST_32BIT);

                /* Set the upper second part */
                (*p_instance_ctrl->gptp_reg_t1s.p_reg_gto2) = (uint32_t) (total_sec >> GPTP_UPPER_POSITION);

                /* Set Request to update LTO */
                (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) |= GPTP_ETNF_GCCR_LTO;

                err = r_gptp_wait_ptp_request_completed(p_ctrl, GPTP_ETNF_GCCR_TCR_MASK);
            }
            else
            {
                /* Another Request is pending to gPTP */
                err = FSP_ERR_INVALID_STATE;
            }
        }
        else
        {
            /* No timer index found */
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_AVB)
    {
        if ((timer == GPTP_TIMER_DOMAIN_0) || (timer == GPTP_TIMER_DOMAIN_1))
        {
            operation_mode = (*p_instance_ctrl->gptp_reg_avb.p_reg_ccc) & GPTP_ETNB_CCC_OPC_MASK;
            load_time_inc  = (*p_instance_ctrl->gptp_reg_avb.p_reg_gccr) & GPTP_ETNB_GCCR_LTO;

            if ((GPTP_ETNB_CCC_OPC_OPERATION != operation_mode) || (0U == load_time_inc))
            {
                /* Set the nanosecond */
                (*p_instance_ctrl->gptp_reg_avb.p_reg_gto0) = ns_part;

                /* Set the second */
                (*p_instance_ctrl->gptp_reg_avb.p_reg_gto1) = (uint32_t) (total_sec & GPTP_FIRST_32BIT);

                /* Set the upper second part */
                (*p_instance_ctrl->gptp_reg_avb.p_reg_gto2) = (uint32_t) (total_sec >> GPTP_UPPER_POSITION);

                /* Set Request to update LTO */
                (*p_instance_ctrl->gptp_reg_avb.p_reg_gccr) |= GPTP_ETNB_GCCR_LTO;

                err = r_gptp_wait_ptp_request_completed(p_ctrl, GPTP_ETNB_GCCR_TCR_MASK);
            }
            else
            {
                /* Another Request is pending to gPTP */
                err = FSP_ERR_INVALID_STATE;
            }
        }
        else
        {
            /* No timer index found */
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_TSNSWA)
    {
        if (timer == GPTP_TIMER_DOMAIN_0)
        {
            /* Set the upper 16 bit of second part of the GPTP timer PTPTOVC2t (t = 0) */
            (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc20) = (uint16_t) (total_sec >> GPTP_UPPER_POSITION);

            /* Set the lower 32 bit of second part of the GPTP timer PTPTOVC1t (t = 0) */
            (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc10) = (uint32_t) (total_sec & GPTP_FIRST_32BIT);

            /* Set the nanosecond part of the GPTP timer PTPTOVC0t (t = 0) */
            (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc00) = ns_part;
        }
        else if (timer == GPTP_TIMER_DOMAIN_1)
        {
            /* Set the upper 16 bit of second part of the GPTP timer PTPTOVC2t (t = 1) */
            (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc21) = (uint16_t) (total_sec >> GPTP_UPPER_POSITION);

            /* Set the lower 32 bit of second part of the GPTP timer PTPTOVC1t (t = 1) */
            (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc11) = (uint32_t) (total_sec & GPTP_FIRST_32BIT);

            /* Set the nanosecond part of the GPTP timer PTPTOVC0t (t = 1) */
            (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptovc01) = ns_part;
        }
        else
        {
            /* No timer index found */
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else
    {
        /* API unsupported for this ethernet register */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                                                                        /* End of function R_GPTP_TimerOffsetSet() */

/*******************************************************************************************************************//**
 * Set clock rate correction to GPTP timer.  Implements @ref gptp_api_t::timerRateSet.
 * @param[in] p_ctrl                   Pointer to control block.
 * @param[in] timer                    Timer index.
 * @param[in] rate                     Timer rate value.
 * @retval FSP_SUCCESS                 Timer configured success.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    Timer index invalid.
 * @retval FSP_ERR_INVALID_STATE       Timer not in valid state.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_TimerRateSet (gptp_ctrl_t * const p_ctrl, uint8_t timer, uint32_t rate) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t              err             = FSP_SUCCESS;
    gptp_instance_ctrl_t * p_instance_ctrl = (gptp_instance_ctrl_t *) p_ctrl;            /* PRQA S 0316 # Advisory R-11.5 */

#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    GPTP_ERROR_RETURN(GPTP_MAX_TIMER_NUMBER > timer, FSP_ERR_INVALID_ARGUMENT);
#endif

    uint32_t operation_mode              = 0U;
    uint32_t load_time_inc               = 0U;
    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */

    if (p_extend->eth_reg == GPTP_ETH_REG_TSN)
    {
        /* Assigning the configured timer increment value to the GPTP timer GTIVt (t = 0 to PTPTN-1) */
        if (timer == GPTP_TIMER_DOMAIN_0)
        {
            (*p_instance_ctrl->gptp_reg_tsn.p_reg_gtiv0) = rate;
        }
        else if (timer == GPTP_TIMER_DOMAIN_1)
        {
            (*p_instance_ctrl->gptp_reg_tsn.p_reg_gtiv1) = rate;
        }
        else
        {
            /* No timer index found */
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_T1S)
    {
        if (timer == GPTP_TIMER_DOMAIN_0)
        {
            operation_mode = (*p_instance_ctrl->gptp_reg_t1s.p_reg_ccc) & GPTP_ETNF_CCC_OPC_MASK;
            load_time_inc  = (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) & GPTP_ETNF_GCCR_LTI;

            if ((GPTP_ETNF_CCC_OPC_OPERATION != operation_mode) || (0U == load_time_inc))
            {
                /* Set GTI */
                (*p_instance_ctrl->gptp_reg_t1s.p_reg_gti) = rate;

                /* Set Request to load LTI */
                (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) |= GPTP_ETNF_GCCR_LTI;

                err = r_gptp_wait_ptp_request_completed(p_instance_ctrl, GPTP_ETNF_GCCR_LTI);
            }
            else
            {
                /* Another Request is pending to gPTP */
                err = FSP_ERR_INVALID_STATE;
            }
        }
        else
        {
            /* No timer index found */
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_AVB)
    {
        if ((timer == GPTP_TIMER_DOMAIN_0) || (timer == GPTP_TIMER_DOMAIN_1))
        {
            operation_mode = (*p_instance_ctrl->gptp_reg_avb.p_reg_ccc) & GPTP_ETNB_CCC_OPC_MASK;
            load_time_inc  = (*p_instance_ctrl->gptp_reg_avb.p_reg_gccr) & GPTP_ETNB_GCCR_LTI;

            if ((GPTP_ETNB_CCC_OPC_OPERATION != operation_mode) || (0U == load_time_inc))
            {
                /* Set GTI */
                (*p_instance_ctrl->gptp_reg_avb.p_reg_gti) = rate;

                /* Set Request to load LTI */
                (*p_instance_ctrl->gptp_reg_avb.p_reg_gccr) |= GPTP_ETNB_GCCR_LTI;

                err = r_gptp_wait_ptp_request_completed(p_instance_ctrl, GPTP_ETNB_GCCR_LTI);
            }
            else
            {
                /* Another Request is pending to gPTP */
                err = FSP_ERR_INVALID_STATE;
            }
        }
        else
        {
            /* No timer index found */
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else if (p_extend->eth_reg == GPTP_ETH_REG_TSNSWA)
    {
        /* Assigning the configured timer increment value to the GPTP timer PTPTIVCt (t = 0 to PTP_TN-1) */
        if (timer == GPTP_TIMER_DOMAIN_0)
        {
            (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptivc0) = rate;
        }
        else if (timer == GPTP_TIMER_DOMAIN_1)
        {
            (*p_instance_ctrl->gptp_reg_tsnswa.p_reg_ptptivc1) = rate;
        }
        else
        {
            /* No timer index found */
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else
    {
        /* API unsupported for this ethernet register */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref gptp_api_t::callbackSet.
 * @param[in] p_ctrl                     Pointer to GPTP control structure.
 * @param[in] p_callback                 Callback function pointer input.
 * @param[in] p_context                  Context pointer input.
 * @param[in] p_callback_memory          Callback memory pointer input.
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_CallbackSet (gptp_ctrl_t * const          p_ctrl,                              /* PRQA S 1505 # Advisory R-8.7 */
                              void (                     * p_callback)(gptp_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                              void * const                 p_context,                           /* PRQA S 3673 # Advisory R-8.13 */
                              gptp_callback_args_t * const p_callback_memory)
{
    gptp_instance_ctrl_t * p_instance_ctrl = (gptp_instance_ctrl_t *) p_ctrl;                   /* PRQA S 0316 # Advisory R-11.5 */

#if GPTP_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_instance_ctrl->p_callback = p_callback;

    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set the compare configuration for the GPTMA timer.
 * @param[in] p_ctrl                   Pointer to control block.
 * @param[in] comparator_cfg_unit0                    Configuration of comparator unit 0.
 * @param[in] comparator_cfg_unit1                    Configuration of comparator unit 1.
 * @retval FSP_SUCCESS                 Timer configured success.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    Timer index invalid.
 * @retval FSP_ERR_UNSUPPORTED         Timer not supported.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_GPTMACompareSet (gptp_ctrl_t * const           p_ctrl,                    /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                  gptp_comparator_cfg_t * const comparator_cfg_unit0,      /* PRQA S 3673 # Advisory R-8.13 */
                                  gptp_comparator_cfg_t * const comparator_cfg_unit1)      /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t                           err             = FSP_SUCCESS;
    gptp_instance_ctrl_t              * p_instance_ctrl = (gptp_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    gptp_comparator_cfg_t const * const comparator_cfg[GPTP_ETND_COMPARE_UNIT] =
    {
        comparator_cfg_unit0, comparator_cfg_unit1
    };
#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    if (p_extend->eth_reg == GPTP_ETH_REG_TSN)
    {
        for (uint8_t unit = 0; unit < GPTP_ETND_COMPARE_UNIT; unit++)
        {
            if (comparator_cfg[unit] == NULL)
            {
                continue;
            }

            /* Verify timer mode */
            if ((GPTP_COMPARATOR_SOURCE_GPTP_TIMER == comparator_cfg[unit]->comparator_source) &&
                (GPTP_COMPARE_MODE_PERIODIC == comparator_cfg[unit]->timer_compare_mode))
            {
                return FSP_ERR_INVALID_ARGUMENT;
            }

            /* Set comparator source and compartor timer */
            *(p_instance_ctrl->gptp_reg_tsn.p_reg_gtm[unit]) =
                (uint8_t) (((uint8_t) (comparator_cfg[unit]->comparator_source) << GPTP_ETND_GPTMA_GTM_CSS_POS) |
                           ((uint8_t) comparator_cfg[unit]->comparator_timer));

            /* Set timer compare mode */
            *(p_instance_ctrl->gptp_reg_tsn.p_reg_tcm[unit]) = (uint8_t) comparator_cfg[unit]->timer_compare_mode;

            /* Set timer compare data */
            if (GPTP_COMPARE_MODE_SINGLE_SHOT == comparator_cfg[unit]->timer_compare_mode)
            {
                err = r_gptp_fifo_load_compare_data(p_instance_ctrl,
                                                    unit,
                                                    comparator_cfg[unit]->compare_value,
                                                    comparator_cfg[unit]->num_entries);
                if (FSP_SUCCESS != err)
                {
                    return err;
                }
            }
            else
            {
                r_gptp_perodic_load_compare_data(p_instance_ctrl,
                                                 unit,
                                                 comparator_cfg[unit]->compare_value,
                                                 comparator_cfg[unit]->timer_compare_start_time);
            }

            /* Clear interrupt status */
            *(p_instance_ctrl->gptp_reg_tsn.p_reg_gis) |= ((uint8_t) GPTP_CLEAR_STATUS << unit);

            /* Set compare match interrupt */
            if (GPTP_CMP_MATCH_ISR_ENABLE == comparator_cfg[unit]->enable_cmp_match_isr)
            {
                *(p_instance_ctrl->gptp_reg_tsn.p_reg_gie) |= ((uint8_t) GPTP_SET_MATCH_INTERRUPT << unit);
            }
            else
            {
                *(p_instance_ctrl->gptp_reg_tsn.p_reg_gid) |= ((uint8_t) GPTP_SET_MATCH_INTERRUPT << unit);
            }
        }
    }
    else
    {
        /* Only TSN support this feature. */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                                                                                            /* End of function R_GPTP_GPTMACompareSet() */

/*******************************************************************************************************************//**
 * Get the matched compare value.
 * @param[in] p_ctrl                   Pointer to control block.
 * @param[in] compare_unit             Index of compare unit.
 * @param[in] p_value                  Pointer to user value.
 * @retval FSP_SUCCESS                 Timer configured success.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    Timer index invalid.
 * @retval FSP_ERR_UNSUPPORTED         Timer not supported
 **********************************************************************************************************************/
fsp_err_t R_GPTP_GPTMAGetMatchedValue (gptp_ctrl_t * const p_ctrl, uint8_t compare_unit, uint32_t * p_value) /* PRQA S 3673,1503 # Advisory R-8.13,DP_MSR_R-2.1_UC1 */
{
    fsp_err_t err = FSP_SUCCESS;
    gptp_instance_ctrl_t const * p_instance_ctrl = (gptp_instance_ctrl_t const *) p_ctrl;                    /* PRQA S 0316 # Advisory R-11.5 */
#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    if (p_extend->eth_reg == GPTP_ETH_REG_TSN)
    {
        if (GPTP_ETND_COMPARE_UNIT <= compare_unit)
        {
            err = FSP_ERR_INVALID_ARGUMENT;
        }
        else
        {
            *p_value = *(p_instance_ctrl->gptp_reg_tsn.p_reg_tpv[compare_unit]);
        }
    }
    else
    {
        /* Only TSN support this feature. */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                                                                                        /* End of function R_GPTP_GPTMAGetMatchedValue() */

/*******************************************************************************************************************//**
 * Get AVTP timer value.
 * @param[in] p_ctrl                   Pointer to control block.
 * @param[in] timer                    Timer index.
 * @param[in] p_timer_value                  Pointer to user value.
 * @retval FSP_SUCCESS                 Timer configured success.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    Timer index invalid.
 * @retval FSP_ERR_UNSUPPORTED         Timer not supported
 **********************************************************************************************************************/
fsp_err_t R_GPTP_GPTMAGetAVTPValue (gptp_ctrl_t * const p_ctrl, uint8_t timer, uint32_t * p_timer_value) /* PRQA S 3673,1503 # Advisory R-8.13,DP_MSR_R-2.1_UC1 */
{
    fsp_err_t err = FSP_SUCCESS;
    gptp_instance_ctrl_t const * p_instance_ctrl = (gptp_instance_ctrl_t const *) p_ctrl;                /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t lower_second_part = 0;
    uint32_t nano_second_part  = 0;
#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    GPTP_ERROR_RETURN((timer == GPTP_TIMER_DOMAIN_0) || (timer == GPTP_TIMER_DOMAIN_1), FSP_ERR_INVALID_ARGUMENT);
#endif

    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    if (p_extend->eth_reg == GPTP_ETH_REG_TSN)
    {
        if (timer == GPTP_TIMER_DOMAIN_0)
        {
            /* Get the nanosecond part of the GPTP timer */
            nano_second_part = (*p_instance_ctrl->gptp_reg_tsn.p_reg_gct00);

            /* Get the lower 32 bit of second part of the GPTP timer */
            lower_second_part = (*p_instance_ctrl->gptp_reg_tsn.p_reg_gct01);

            /* Dummy read upper second part */
            (void) *p_instance_ctrl->gptp_reg_tsn.p_reg_gct02;
        }
        else if (timer == GPTP_TIMER_DOMAIN_1)
        {
            /* Get the nanosecond part of the GPTP timer */
            nano_second_part = (*p_instance_ctrl->gptp_reg_tsn.p_reg_gct10);

            /* Get the lower 32 bit of second part of the GPTP timer */
            lower_second_part = (*p_instance_ctrl->gptp_reg_tsn.p_reg_gct11);

            /* Dummy read upper second part */
            (void) *p_instance_ctrl->gptp_reg_tsn.p_reg_gct12;
        }
        else
        {
            /* Do nothing */
        }

        /* Calculate AVTP timer value */
        *p_timer_value = ((uint32_t) ((lower_second_part * GPTP_ETND_ONE_SECOND) + nano_second_part));
    }
    else
    {
        /* Only TSN support this feature. */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                                                                                   /* End of function R_GPTP_GPTMAGetAVTPValue() */

/*******************************************************************************************************************//**
 * Get the current AVTP presentation time.
 * @param[in] p_ctrl                   Pointer to control block.
 * @param[in] p_timer_value            Pointer to timer value.
 * @retval FSP_SUCCESS                 Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    Timer index invalid.
 * @retval FSP_ERR_INVALID_STATE       Timer not in valid state.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_AVTPTimerValueGetOnce (gptp_ctrl_t * const p_ctrl, uint32_t * const p_timer_value) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    fsp_err_t err = FSP_SUCCESS;
    gptp_instance_ctrl_t const * p_instance_ctrl = (gptp_instance_ctrl_t const *) p_ctrl;           /* PRQA S 0316 # Advisory R-11.5 */
#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    if (p_extend->eth_reg == GPTP_ETH_REG_T1S)
    {
        /* T1S gPTP */
        if ((0UL != ((*p_instance_ctrl->gptp_reg_t1s.p_reg_ccc) & GPTP_ETNF_CCC_CSEL_MASK)) &&
            (0UL == ((*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) & GPTP_CAPTURE_MASK)))
        {
            /* There is a clock to gPTP and no Active Time Request */
            /* Set Source as gPTP Timer value TCSS = 10 */
            (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) =
                ((*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) & ~GPTP_ETNF_GCCR_TCSS_MASK) |
                GPTP_ETNF_GCCR_TCSS_AVTP_PRESENTATION_TIME;

            /* Set GCCR.TCR = 11 */
            (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) |= GPTP_ETNF_GCCR_TCR_CAP_START;

            /* Wait for GCCR.TCR = 00 */
            err = r_gptp_wait_ptp_request_completed(p_ctrl, GPTP_ETNF_GCCR_TCR_MASK);

            if (FSP_SUCCESS == err)
            {
                /* Timeout Not Occurred - Return Valid TimeStamp */
                err = FSP_SUCCESS;
            }
            else
            {
                /* Timeout !!! - Return Not valid TimeStamp  */
                err = FSP_ERR_TIMEOUT;
            }
        }
        else
        {
            err = FSP_ERR_INVALID_STATE;
        }

        if (FSP_SUCCESS == err)
        {
            *p_timer_value = (*p_instance_ctrl->gptp_reg_t1s.p_reg_gct0);
        }
        else
        {
            /* Return 0 as TS */
            *p_timer_value = (uint32_t) 0x0U;
        }
    }
    else
    {
        /* Only T1S support this feature. */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                                                                         /* End of function R_GPTP_AVTPTimerValueGetOnce() */

/*******************************************************************************************************************//**
 * Enter continuous AVTP capture mode.
 * @param[in] p_ctrl                   Pointer to control block.
 * @retval FSP_SUCCESS                 Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    Timer index invalid.
 * @retval FSP_ERR_INVALID_STATE       Timer not in valid state.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_EnterContinuousAVTPCaptureMode (gptp_ctrl_t * const p_ctrl)              /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    fsp_err_t err = FSP_SUCCESS;
    gptp_instance_ctrl_t const * p_instance_ctrl = (gptp_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t last_value;
    uint32_t timeout = GPTP_TIME_OUT_MAX_VALUE;
#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    if (p_extend->eth_reg == GPTP_ETH_REG_T1S)
    {
        /* T1S gPTP */
        if ((0UL != ((*p_instance_ctrl->gptp_reg_t1s.p_reg_ccc) & GPTP_ETNF_CCC_CSEL_MASK)) &&
            (0UL == ((*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) & GPTP_CAPTURE_MASK)))
        {
            /* Wait for GCCR.TCR = 00 */
            err = r_gptp_wait_ptp_request_completed(p_ctrl, GPTP_ETNF_GCCR_TCR_MASK);

            if (FSP_SUCCESS == err)
            {
                last_value = (*p_instance_ctrl->gptp_reg_t1s.p_reg_gct0);

                /* Set  ETNFGCCR.TCR=10 */
                (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) =
                    ((*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) & ~GPTP_ETNF_GCCR_TCR_MASK) |
                    GPTP_ETNF_GCCR_TCR_CONTINUOUS_CAP;

                /* Set Source as gPTP Timer value TCSS = 10 */
                (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) =
                    ((*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) & ~GPTP_ETNF_GCCR_TCSS_MASK) |
                    GPTP_ETNF_GCCR_TCSS_AVTP_PRESENTATION_TIME;

                while ((last_value == (*p_instance_ctrl->gptp_reg_t1s.p_reg_gct0)) && (timeout > 0U))
                {
                    timeout--;

                    /* Wait until last_value is different with ETNFGCT0.CTV */
                }

                if (0U == timeout)
                {
                    err = FSP_ERR_TIMEOUT;
                }
            }
            else
            {
                err = FSP_ERR_TIMEOUT;
            }
        }
        else
        {
            err = FSP_ERR_INVALID_STATE;
        }
    }
    else
    {
        /* Only T1S support this feature. */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                                                                         /* End of function R_GPTP_EnterContinuousAVTPCaptureMode() */

/*******************************************************************************************************************//**
 * Stop continuous AVTP capture mode.
 * @param[in] p_ctrl                   Pointer to control block.
 * @retval FSP_SUCCESS                 Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    Timer index invalid.
 * @retval FSP_ERR_INVALID_STATE       Timer not in valid state.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_StopContinuousAVTPCaptureMode (gptp_ctrl_t * const p_ctrl)               /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    fsp_err_t err = FSP_SUCCESS;
    gptp_instance_ctrl_t const * p_instance_ctrl = (gptp_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    if (p_extend->eth_reg == GPTP_ETH_REG_T1S)
    {
        /* T1S gPTP */
        if ((0UL != ((*p_instance_ctrl->gptp_reg_t1s.p_reg_ccc) & GPTP_ETNF_CCC_CSEL_MASK)) &&
            (0UL != ((*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) & GPTP_ETNF_GCCR_TCR_CONTINUOUS_CAP_MASK)))
        {
            /* Set  ETNFGCCR.TCR=11 */
            (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) =
                ((*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) & ~GPTP_ETNF_GCCR_TCR_MASK) |
                GPTP_ETNF_GCCR_TCR_CAP_START;

            /* Wait for GCCR.TCR = 00 */
            err = r_gptp_wait_ptp_request_completed(p_ctrl, GPTP_ETNF_GCCR_TCR_MASK);
            if (FSP_SUCCESS != err)
            {
                err = FSP_ERR_TIMEOUT;
            }
        }
        else
        {
            err = FSP_ERR_INVALID_STATE;
        }
    }
    else
    {
        /* Only T1S support this feature. */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                                                                                         /* End of function R_GPTP_AVTPTimerValueGetOnce() */

/*******************************************************************************************************************//**
 * Get the current AVTP presentation time in continuous capture mode.
 * @param[in] p_ctrl                   Pointer to control block.
 * @param[in] p_timer_value            Pointer to timer value.
 * @retval FSP_SUCCESS                 Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    Timer index invalid.
 * @retval FSP_ERR_INVALID_STATE       Timer not in valid state.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_AVTPTimerContinuousValueGet (gptp_ctrl_t * const p_ctrl, uint32_t * const p_timer_value) /* PRQA S 3673,1503 # Advisory R-8.13,DP_MSR_R-2.1_UC1 */
{
    fsp_err_t err = FSP_SUCCESS;
    gptp_instance_ctrl_t const * p_instance_ctrl = (gptp_instance_ctrl_t const *) p_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */
#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    if (p_extend->eth_reg == GPTP_ETH_REG_T1S)
    {
        /* T1S gPTP */
        if ((0UL != ((*p_instance_ctrl->gptp_reg_t1s.p_reg_ccc) & GPTP_ETNF_CCC_CSEL_MASK)) &&
            (0UL != ((*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) & GPTP_ETNF_GCCR_TCR_CONTINUOUS_CAP_MASK)))
        {
            *p_timer_value = (*p_instance_ctrl->gptp_reg_t1s.p_reg_gct0);
        }
        else
        {
            err = FSP_ERR_INVALID_STATE;
        }
    }
    else
    {
        /* Only T1S support this feature. */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                                                   /* End of function R_GPTP_AVTPTimerContinuousValueGet() */

/*******************************************************************************************************************//**
 * Set compare mode to single shot.
 * @param[in] p_ctrl                   Pointer to control block.
 * @param[in] number_of_compare_unit                    Index of compare unit.
 * @param[in] compare_value            Value to compare.
 * @retval FSP_SUCCESS                 Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION           A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    Timer index invalid.
 * @retval FSP_ERR_INVALID_STATE       Timer not in valid state.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_AVTPSingleShotCompare (gptp_ctrl_t * const p_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                        uint8_t             number_of_compare_unit,
                                        uint32_t            compare_value)
{
    fsp_err_t err = FSP_SUCCESS;
    gptp_instance_ctrl_t const * p_instance_ctrl = (gptp_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */

    if (p_extend->eth_reg == GPTP_ETH_REG_T1S)
    {
        if (number_of_compare_unit > GPTP_ETNF_COMPARE_UNIT_MAX)
        {
            err = FSP_ERR_INVALID_ARGUMENT;
        }
        else
        {
            /* Verirfy T1S gPTP in operation mode */
            if ((0UL != ((*p_instance_ctrl->gptp_reg_t1s.p_reg_ccc) & GPTP_ETNF_CCC_OPC_OPERATION_MODE_MASK)) &&
                (0UL != ((*p_instance_ctrl->gptp_reg_t1s.p_reg_ccc) & GPTP_ETNF_CCC_CSEL_MASK)))
            {
                /* Verify compare value */
                err = r_gptp_verify_compare_value(p_ctrl, compare_value, GPTP_COMPARE_MODE_SINGLE_SHOT);
                if (FSP_SUCCESS == err)
                {
                    /* Set Source as gPTP Timer value TCSS = 11 */
                    (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) |= GPTP_ETNF_GCCR_TCSS_NO_CHANGE;

                    /* Wait for GCCR.LPTC = 00 */
                    err = r_gptp_wait_ptp_request_completed(p_ctrl, GPTP_ETNF_GCCR_LPTC_MASK);
                    if (FSP_SUCCESS == err)
                    {
                        /* Timeout Not Occurred write comparision value to register */
                        (*p_instance_ctrl->gptp_reg_t1s.p_reg_gptc) = compare_value;

                        /* Set GCCR.LPTC, reset GCCR.SPC and write  number of compare unit to GCCR.LI*/
                        (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) =
                            (GPTP_ETNF_GCCR_ACTIVATE_SINGLE_SHOT |
                             ((uint32_t) number_of_compare_unit << GPTP_ETNF_GCCR_LI_POSITION));
                    }
                    else
                    {
                        /* Timeout !!! - Return Not valid TimeStamp  */
                        err = FSP_ERR_TIMEOUT;
                    }
                }
                else
                {
                    /* Invalid compare value */
                }
            }
            else
            {
                err = FSP_ERR_INVALID_STATE;
            }
        }
    }
    else
    {
        /* Only T1S support this feature. */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                                                        /* End of function R_GPTP_AVTPSingleShotCompare() */

/*******************************************************************************************************************//**
 * Set compare mode to periodic.
 * @param[in] p_ctrl                    Pointer to control block.
 * @param[in] number_of_compare_unit    Index of compare unit.
 * @param[in] periodic_value            Periodic value to compare.
 * @param[in] phase_value               Phase value to compare.
 * @param[in] phase_relation            Phase relation setting.
 * @retval FSP_SUCCESS                  Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN             The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT     Timer index invalid.
 * @retval FSP_ERR_INVALID_STATE        Timer not in valid state.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_StartAVTPPeriodicCompare (gptp_ctrl_t * const   p_ctrl, /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                           uint8_t               number_of_compare_unit,
                                           uint32_t              periodic_value,
                                           uint32_t              phase_value,
                                           gptp_phase_relation_t phase_relation)
{
    fsp_err_t err = FSP_SUCCESS;
    gptp_instance_ctrl_t const * p_instance_ctrl = (gptp_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */

    if (GPTP_ETH_REG_T1S == p_extend->eth_reg)
    {
        if (number_of_compare_unit > GPTP_ETNF_COMPARE_UNIT_MAX)
        {
            err = FSP_ERR_INVALID_ARGUMENT;
        }
        else
        {
            /* Verirfy T1S gPTP in operation mode */
            if ((0UL != ((*p_instance_ctrl->gptp_reg_t1s.p_reg_ccc) & GPTP_ETNF_CCC_OPC_OPERATION_MODE_MASK)) &&
                (0UL != ((*p_instance_ctrl->gptp_reg_t1s.p_reg_ccc) & GPTP_ETNF_CCC_CSEL_MASK)))
            {
                if (GPTP_PHASE_RELATION_ENABLE == phase_relation)
                {
                    err = R_GPTP_AVTPSingleShotCompare(p_ctrl, number_of_compare_unit, phase_value);
                }

                if (FSP_SUCCESS != err)
                {
                    return err;
                }
                else
                {
                    /* Verify compare value */
                    err = r_gptp_verify_compare_value(p_ctrl, periodic_value, GPTP_COMPARE_MODE_PERIODIC);
                    if (FSP_SUCCESS == err)
                    {
                        /* Set Source as gPTP Timer value TCSS = 11 */
                        (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) |= GPTP_ETNF_GCCR_TCSS_NO_CHANGE;

                        /* Wait for GCCR.LPTC = 00 */
                        err = r_gptp_wait_ptp_request_completed(p_ctrl, GPTP_ETNF_GCCR_LPTC_MASK);
                        if (FSP_SUCCESS == err)
                        {
                            /* Timeout Not Occurred write comparision value to register */
                            (*p_instance_ctrl->gptp_reg_t1s.p_reg_gptc) = periodic_value;

                            /* Set GCCR.LPTC and GCCR.SPC, write  number of compare unit to GCCR.LI*/
                            (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) = GPTP_ETNF_GCCR_ACTIVATE_PERIODIC_COMPARE |
                                                                          ((uint32_t) number_of_compare_unit <<
                                                                           GPTP_ETNF_GCCR_LI_POSITION);
                        }
                        else
                        {
                            /* Timeout !!! - Return Not valid TimeStamp  */
                            err = FSP_ERR_TIMEOUT;
                        }
                    }
                    else
                    {
                        /* Invalid compare value */
                    }
                }
            }
            else
            {
                err = FSP_ERR_INVALID_STATE;
            }
        }
    }
    else
    {
        /* Only T1S support this feature. */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                                                                                     /* End of function R_GPTP_StartAVTPPeriodicCompare() */

/*******************************************************************************************************************//**
 * Stop periodic compare mode.
 * @param[in] p_ctrl                    Pointer to control block.
 * @param[in] number_of_compare_unit    Index of compare unit.
 * @retval FSP_SUCCESS                  Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN             The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT     Timer index invalid.
 * @retval FSP_ERR_INVALID_STATE        Timer not in valid state.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_StopAVTPPeriodicCompare (gptp_ctrl_t * const p_ctrl, uint8_t number_of_compare_unit) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    fsp_err_t err = FSP_SUCCESS;
    gptp_instance_ctrl_t const * p_instance_ctrl = (gptp_instance_ctrl_t const *) p_ctrl;             /* PRQA S 0316 # Advisory R-11.5 */
#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    gptp_extended_cfg_t const * p_extend = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */

    if (GPTP_ETH_REG_T1S == p_extend->eth_reg)
    {
        if (number_of_compare_unit > GPTP_ETNF_COMPARE_UNIT_MAX)
        {
            err = FSP_ERR_INVALID_ARGUMENT;
        }
        else
        {
            /* Verirfy T1S gPTP in operation mode */
            if ((0UL != ((*p_instance_ctrl->gptp_reg_t1s.p_reg_ccc) & GPTP_ETNF_CCC_OPC_OPERATION_MODE_MASK)) &&
                (0UL != ((*p_instance_ctrl->gptp_reg_t1s.p_reg_ccc) & GPTP_ETNF_CCC_CSEL_MASK)))
            {
                /* Wait for GCCR.LPTC = 00 */
                err = r_gptp_wait_ptp_request_completed(p_ctrl, GPTP_ETNF_GCCR_LPTC_MASK);
                if (FSP_SUCCESS == err)
                {
                    /* Set GCCR.LPTC, reset GCCR.SPC, write  number of compare unit to GCCR.LI*/
                    (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) = GPTP_ETNF_GCCR_DEACTIVATE_PERIODIC_COMPARE |
                                                                  ((uint32_t) number_of_compare_unit <<
                                                                   GPTP_ETNF_GCCR_LI_POSITION);
                }
                else
                {
                    /* Timeout !!! - Return Not valid TimeStamp  */
                    err = FSP_ERR_TIMEOUT;
                }
            }
            else
            {
                err = FSP_ERR_INVALID_STATE;
            }
        }
    }
    else
    {
        /* Only T1S support this feature. */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                                                       /* End of function R_GPTP_StopAVTPPeriodicCompare() */

/*******************************************************************************************************************//**
 * Set compare mode to FIFO based single shot.
 * @param[in] p_ctrl                    Pointer to control block.
 * @param[in] number_of_compare_unit    Index of compare unit.
 * @param[in] p_list_compare_value      Pointer to list compare value.
 * @param[in] num_entries               Number of compare value in list.
 * @retval FSP_SUCCESS                  Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN             The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT     Timer index invalid.
 * @retval FSP_ERR_INVALID_STATE        Timer not in valid state.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_AVTPFIFOSingleShotCompare (gptp_ctrl_t * const p_ctrl, /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                            uint8_t             number_of_compare_unit,
                                            uint32_t          * p_list_compare_value,
                                            uint32_t            num_entries)
{
    fsp_err_t              err             = FSP_SUCCESS;
    gptp_instance_ctrl_t * p_instance_ctrl = (gptp_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t               compare_value;
    uint32_t               fill_level;
#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    GPTP_ERROR_RETURN(number_of_compare_unit < GPTP_ETNF_FIFO_COMPARE_MAX_UNIT, FSP_ERR_INVALID_ARGUMENT);
    GPTP_ERROR_RETURN(NULL != p_instance_ctrl->p_cfg, FSP_ERR_INVALID_POINTER);
    GPTP_ERROR_RETURN(NULL != p_instance_ctrl->p_cfg->p_extend, FSP_ERR_INVALID_POINTER);

    if (num_entries > 0U)
    {
        GPTP_ERROR_RETURN(NULL != p_list_compare_value, FSP_ERR_INVALID_POINTER);
    }
#endif

    gptp_extended_cfg_t const * p_extend =
        (gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if (GPTP_ETH_REG_T1S == p_extend->eth_reg)
    {
        if (0UL != ((*p_instance_ctrl->gptp_reg_t1s.p_reg_ccc) & GPTP_ETNF_CCC_CSEL_MASK))
        {
            gptp_sw_fifo_t * p_sw_fifo = &p_instance_ctrl->list_sw_fifo[number_of_compare_unit];

            /* Flush old SW FIFO first. */
            while (p_sw_fifo->count > 0U)
            {
                err = r_gptp_avtp_fifo_get_fill_level(p_instance_ctrl, number_of_compare_unit, &fill_level);
                if (FSP_SUCCESS != err)
                {
                    return err;
                }

                if (fill_level >= 15U)
                {
                    break;
                }

                /* Get compare value from SW FIFO */
                compare_value = r_gptp_sw_fifo_front(p_sw_fifo);

                err = r_gptp_avtp_fifo_write_hw(p_ctrl, p_instance_ctrl, number_of_compare_unit, compare_value);

                if (FSP_SUCCESS != err)
                {
                    /* Pop invalid value out of SW FIFO */
                    r_gptp_sw_fifo_pop(p_sw_fifo);

                    return err;
                }

                /* Update index of SW FIFO */
                r_gptp_sw_fifo_pop(p_sw_fifo);
            }

            /* If old SW FIFO still has data, enqueue all new entries. */
            if (p_sw_fifo->count > 0U)
            {
                /* Store remaining compare value to SW FIFO */
                err = r_gptp_enqueue_remaining_entries_to_sw_fifo(p_ctrl,
                                                                  p_sw_fifo,
                                                                  num_entries,
                                                                  p_list_compare_value,
                                                                  0);

                return err;
            }

            /* SW FIFO is empty. Process user entries. */
            for (uint32_t index = 0U; index < num_entries; index++)
            {
                err = r_gptp_verify_compare_value(p_ctrl, p_list_compare_value[index], GPTP_COMPARE_MODE_SINGLE_SHOT);
                if (FSP_SUCCESS != err)
                {
                    return err;
                }

                err = r_gptp_avtp_fifo_get_fill_level(p_instance_ctrl, number_of_compare_unit, &fill_level);
                if (FSP_SUCCESS != err)
                {
                    return err;
                }

                if (fill_level < 15U)
                {
                    *(p_instance_ctrl->gptp_reg_t1s.p_reg_gptf[number_of_compare_unit]) =
                        p_list_compare_value[index];
                }
                else
                {
                    /* Get remaining compare value */
                    uint32_t remaining = num_entries - index;

                    /* Store remaining compare value to SW FIFO */
                    err = r_gptp_enqueue_remaining_entries_to_sw_fifo(p_ctrl,
                                                                      p_sw_fifo,
                                                                      remaining,
                                                                      p_list_compare_value,
                                                                      index);
                    break;
                }
            }
        }
        else
        {
            err = FSP_ERR_INVALID_STATE;
        }
    }
    else
    {
        /* Only T1S support this feature. */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                                                  /* End of function R_GPTP_AVTPFIFOSingleShotCompare() */

/*******************************************************************************************************************//**
 * Retrieves the current fill level of compare FIFO buffer.
 * @param[in] p_ctrl                    Pointer to control block.
 * @param[in] number_of_compare_unit    Index of compare unit.
 * @param[in] p_fill_level              Fill level of compare FIFO buffer.
 * @retval FSP_SUCCESS                  Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN             The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT     Timer index invalid.
 * @retval FSP_ERR_INVALID_STATE        Timer not in valid state.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_AVTPGetFIFOFillLevel (gptp_ctrl_t * const p_ctrl, /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                       uint8_t             number_of_compare_unit,
                                       uint32_t          * p_fill_level)
{
    fsp_err_t              err             = FSP_SUCCESS;
    gptp_instance_ctrl_t * p_instance_ctrl = (gptp_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    GPTP_ERROR_RETURN(number_of_compare_unit < GPTP_ETNF_FIFO_COMPARE_MAX_UNIT, FSP_ERR_INVALID_ARGUMENT);
    GPTP_ERROR_RETURN(NULL != p_instance_ctrl->p_cfg, FSP_ERR_INVALID_POINTER);
    GPTP_ERROR_RETURN(NULL != p_instance_ctrl->p_cfg->p_extend, FSP_ERR_INVALID_POINTER);
#endif

    gptp_extended_cfg_t const * p_extend =
        (gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if (GPTP_ETH_REG_T1S == p_extend->eth_reg)
    {
        if (0UL != ((*p_instance_ctrl->gptp_reg_t1s.p_reg_ccc) & GPTP_ETNF_CCC_CSEL_MASK))
        {
            err = r_gptp_avtp_fifo_get_fill_level(p_instance_ctrl, number_of_compare_unit, p_fill_level);
        }
        else
        {
            err = FSP_ERR_INVALID_STATE;
        }
    }
    else
    {
        /* Only T1S support this feature. */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                                                                                   /* End of function R_GPTP_AVTPGetFIFOFillLevel() */

/*******************************************************************************************************************//**
 * Flush software FIFO.
 * @param[in] p_ctrl                    Pointer to control block.
 * @param[in] number_of_compare_unit    Index of compare unit.
 * @retval FSP_SUCCESS                  Current status and counter value provided in p_status.
 * @retval FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN             The instance control structure is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT     Timer index invalid.
 * @retval FSP_ERR_INVALID_STATE        Timer not in valid state.
 **********************************************************************************************************************/
fsp_err_t R_GPTP_AVTPFlushSoftwareFIFO (gptp_ctrl_t * const p_ctrl, uint8_t number_of_compare_unit) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    fsp_err_t              err             = FSP_SUCCESS;
    gptp_instance_ctrl_t * p_instance_ctrl = (gptp_instance_ctrl_t *) p_ctrl;                       /* PRQA S 0316 # Advisory R-11.5 */
#if (GPTP_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);
    GPTP_ERROR_RETURN(GPTP_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    GPTP_ERROR_RETURN(number_of_compare_unit < GPTP_ETNF_FIFO_COMPARE_MAX_UNIT, FSP_ERR_INVALID_ARGUMENT);
    GPTP_ERROR_RETURN(NULL != p_instance_ctrl->p_cfg, FSP_ERR_INVALID_POINTER);
    GPTP_ERROR_RETURN(NULL != p_instance_ctrl->p_cfg->p_extend, FSP_ERR_INVALID_POINTER);
#endif

    gptp_extended_cfg_t const * p_extend =
        (gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if (GPTP_ETH_REG_T1S == p_extend->eth_reg)
    {
        gptp_sw_fifo_t * p_sw_fifo = &p_instance_ctrl->list_sw_fifo[number_of_compare_unit];

        /* Clear buffer and reset index buffer */
        (void) memset(p_sw_fifo->list_compare_value, 0, sizeof(p_sw_fifo->list_compare_value));
        p_sw_fifo->count = 0;
        p_sw_fifo->head  = 0;
        p_sw_fifo->tail  = 0;
    }
    else
    {
        /* Only T1S support this feature. */
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}                                      /* End of function R_GPTP_AVTPFlushSoftwareFIFO() */

/** @} (end addtogroup GPTP) */

/*******************************************************************************************************************//**
 * Function Name             r_gptp_get_counter_value
 * Description               Get counter value
 * @param[in] p_value        Counter value
 ***********************************************************************************************************************/
static fsp_err_t r_gptp_get_counter_value (uint32_t * p_value)
{
    if (g_gptp_counter_value == GPTP_TIMEOUT_COUNT)
    {
        g_gptp_counter_value = GPTP_TIME_OUT_INITIAL_VALUE;
    }

    g_gptp_counter_value++;
    *p_value = g_gptp_counter_value;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Function Name                     r_gptp_get_elapsed_time
 * Description                       This returns the elapsed timeout
 * @param[in] time_out_count         Update counter value
 ***********************************************************************************************************************/
static uint32_t r_gptp_get_elapsed_time (uint32_t * time_out_count)
{
    uint32_t time_out_count_curr = 0;
    uint32_t time_out_count_init = *time_out_count;
    uint32_t time_out_count_elapsed;

    /* Get the current tick value from Counter */
    (void) r_gptp_get_counter_value(&time_out_count_curr);
    if (time_out_count_curr >= time_out_count_init)
    {
        /* Calculate time elapsed when time out not overflow */
        time_out_count_elapsed = time_out_count_curr - time_out_count_init;
    }
    else
    {
        /* Count time elapsed when time out current is overflow */
        time_out_count_elapsed = (GPTP_TIMEOUT_COUNT - time_out_count_init) +
                                 time_out_count_curr;
    }

    *time_out_count = time_out_count_curr;

    return time_out_count_elapsed;
}

/*******************************************************************************************************************//**
 * Function Name             r_gptp_wait_ptp_request_completed
 * Description               Service Api to wait a Gptp request is complete
 * @param[in] p_ctrl         Pointer to the control block
 * @param[in] mask           Which Bit to poll in GCCR Register
 ***********************************************************************************************************************/
static fsp_err_t r_gptp_wait_ptp_request_completed (gptp_ctrl_t * const p_ctrl, uint32_t mask) /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t return_value                       = FSP_SUCCESS;
    uint32_t  reg_value                          = 0U;
    uint32_t  time_out_count_init                = 0U;
    uint32_t  time_out_count_elap                = 0U;
    gptp_instance_ctrl_t const * p_instance_ctrl = (gptp_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    gptp_extended_cfg_t const  * p_extend        =
        (gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;                   /* PRQA S 0316 # Advisory R-11.5 */
    (void) r_gptp_get_counter_value(&time_out_count_init);
    do
    {
        time_out_count_elap = time_out_count_elap + r_gptp_get_elapsed_time(&time_out_count_init);
        if (GPTP_ETH_REG_T1S == p_extend->eth_reg)
        {
            reg_value = (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) & mask;
        }
        else
        {
            reg_value = (*p_instance_ctrl->gptp_reg_avb.p_reg_gccr) & mask;
        }
    } while ((reg_value != 0UL) && (time_out_count_elap <= GPTP_TIMEOUT_COUNT));

    if (GPTP_TIMEOUT_COUNT < time_out_count_elap)
    {
        return_value = FSP_ERR_TIMEOUT;
    }

    return return_value;
}

/*******************************************************************************************************************//**
 * Function Name                        r_gptp_perodic_load_compare_data
 * Description                          Load compare data and start time to fifo in periodic compare mode
 * @param[in] p_instance_ctrl           Pointer to control block
 * @param[in] compare_unit              Number of entries
 * @param[in] p_list_compare_value      Pointer to list comapre value
 * @param[in] start_time                Start time of periodic compare
 *
 ***********************************************************************************************************************/
static void r_gptp_perodic_load_compare_data (gptp_instance_ctrl_t * p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                              uint8_t                compare_unit,
                                              const uint32_t * const p_list_compare_value,
                                              uint32_t               start_time)
{
    /* Set periodic compare time */
    *(p_instance_ctrl->gptp_reg_tsn.p_reg_tcst[compare_unit]) = start_time;

    /* Set periodic compare time */
    *(p_instance_ctrl->gptp_reg_tsn.p_reg_tcd[compare_unit]) = p_list_compare_value[0];
}

/*******************************************************************************************************************//**
 * Function Name                        r_gptp_fifo_load_compare_data
 * Description                          Load compare data to fifo in single compare mode
 * @param[in] p_instance_ctrl           Pointer to control block
 * @param[in] compare_unit              Compare unit
 * @param[in] p_list_compare_value      Pointer to list comapre value
 * @param[in] num_entries               Number of compare value in list
 *
 ***********************************************************************************************************************/
static fsp_err_t r_gptp_fifo_load_compare_data (gptp_instance_ctrl_t * p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                                uint8_t                compare_unit,
                                                const uint32_t * const p_list_compare_value,
                                                uint8_t                num_entries)
{
    fsp_err_t err = FSP_SUCCESS;

    if (num_entries > GPTP_ETND_COMPARE_FIFO_DEPTH)
    {
        err = FSP_ERR_INVALID_ARGUMENT;
    }
    else
    {
        for (uint8_t i = 0; i < num_entries; i++) /* PRQA S 1710 # Advisory D-4.5 */
        {
            /* Check whether FIFO have slot */
            if ((*(p_instance_ctrl->gptp_reg_tsn.p_reg_tffcec[compare_unit])) < GPTP_ETND_COMPARE_FIFO_DEPTH)
            {
                *(p_instance_ctrl->gptp_reg_tsn.p_reg_tcd[compare_unit]) = p_list_compare_value[i];
            }
            else
            {
                err = FSP_ERR_OVERFLOW;
                break;
            }
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * Function Name                r_gptp_verify_compare_value
 * Description                  Verify compare value
 * @param[in] p_ctrl            Pointer to control block
 * @param[in] compare_value     Value to compare with
 * @param[in] compare_mode      Compare mode
 ***********************************************************************************************************************/
static fsp_err_t r_gptp_verify_compare_value (gptp_ctrl_t * const p_ctrl,
                                              uint32_t            compare_value,
                                              gptp_compare_mode_t compare_mode)
{
    fsp_err_t err;
    uint32_t  current_avpt_timer_value;
    uint32_t  maximum_transit_time;
    uint32_t  real_avtp_timer_value;
    uint32_t  timer_increment_value;
    bool      is_future_value   = false;
    bool      is_value_in_range = false;

    gptp_instance_ctrl_t const * p_instance_ctrl = (gptp_instance_ctrl_t const *) p_ctrl;                            /* PRQA S 0316 # Advisory R-11.5 */
    gptp_extended_cfg_t const  * p_extend        = ((gptp_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */

    /* Wait for GCCR.TCR = 00 before changing TCSS value */
    err = r_gptp_wait_ptp_request_completed(p_ctrl, GPTP_ETNF_GCCR_TCR_MASK);

    if (FSP_SUCCESS != err)
    {
        return FSP_ERR_TIMEOUT;
    }

    /* There is a clock to gPTP and no Active Time Request */
    /* Set Source as gPTP Timer value TCSS = 10 */
    (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) =
        ((*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) & ~GPTP_ETNF_GCCR_TCSS_MASK) |
        GPTP_ETNF_GCCR_TCSS_AVTP_PRESENTATION_TIME;

    /* Set GCCR.TCR = 11 */
    (*p_instance_ctrl->gptp_reg_t1s.p_reg_gccr) |= GPTP_ETNF_GCCR_TCR_CAP_START;

    /* Wait for GCCR.TCR = 00 */
    err = r_gptp_wait_ptp_request_completed(p_ctrl, GPTP_ETNF_GCCR_TCR_MASK);

    if (FSP_SUCCESS == err)
    {
        /* Get current AVPT timer value*/
        current_avpt_timer_value = (*p_instance_ctrl->gptp_reg_t1s.p_reg_gct0);

        /* Get maximum transit time */
        maximum_transit_time = p_extend->max_transit_time;

        /* Real AVTP timer, exclude maximum transit time */
        real_avtp_timer_value = current_avpt_timer_value - maximum_transit_time;

        /* Get timer increment value */
        timer_increment_value = (*p_instance_ctrl->gptp_reg_t1s.p_reg_gti);

        /* Verify compare value is in the future*/
        is_future_value = compare_value > real_avtp_timer_value;

        /**
         * Ensure the comparison value is not too far in the future
         * (more than 2 seconds) with respect to the current AVTP timer value,
         * and verify that the comparison value is not in the range [x - 1, x + 1],
         * where x is the configured increment value in ETNFnGTI.TIV.
         */
        if (compare_mode == GPTP_COMPARE_MODE_SINGLE_SHOT)
        {
            is_value_in_range = ((compare_value - real_avtp_timer_value) <= GPTP_ETNF_AVTP_COMPARISION_LIMIT_RANGE) &&
                                ((compare_value < (timer_increment_value - 1U)) ||
                                 (compare_value > (timer_increment_value + 1U)));
        }
        else if (compare_mode == GPTP_COMPARE_MODE_PERIODIC)
        {
            is_value_in_range = (compare_value <= GPTP_ETNF_AVTP_COMPARISION_LIMIT_RANGE) &&
                                ((compare_value < (timer_increment_value - 1U)) ||
                                 (compare_value > (timer_increment_value + 1U)));
        }
        else
        {
            /* Do nothing*/
        }

        if ((compare_mode == GPTP_COMPARE_MODE_SINGLE_SHOT) ||
            (compare_mode == GPTP_COMPARE_MODE_PERIODIC))
        {
            /** For periodic compare mode, verify only that the value is in range.
             * For single-shot compare mode, verify that the value is both in the future and in range.
             */
            bool is_valid = is_value_in_range && ((compare_mode == GPTP_COMPARE_MODE_PERIODIC) || is_future_value);

            err = is_valid ? FSP_SUCCESS : FSP_ERR_INVALID_DATA;
        }
        else
        {
            err = FSP_ERR_INVALID_ARGUMENT;
        }
    }
    else
    {
        err = FSP_ERR_TIMEOUT;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Function Name                r_gptp_avtp_fifo_get_fill_level
 * Description                  Get fill level of avtp fifo
 * @param[in] p_instance_ctrl   Pointer to control block
 * @param[in] unit              Number of compare unit
 * @param[in] p_fill_level      Fill level value
 ***********************************************************************************************************************/
static fsp_err_t r_gptp_avtp_fifo_get_fill_level (gptp_instance_ctrl_t * p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                                  uint8_t                unit,
                                                  uint32_t             * p_fill_level)
{
    uint32_t timeout = GPTP_TIME_OUT_MAX_VALUE;
    uint32_t reg_gsr_val;

    do
    {
        reg_gsr_val = *p_instance_ctrl->gptp_reg_t1s.p_reg_gsr;
        timeout--;
    } while ((0U != (reg_gsr_val & GPTP_ETNF_GSR_AFU_MASK_CAL(unit))) && (timeout > 0U)); /* PRQA S 3469 # Advisory R-4.9 */

    if (0U == timeout)
    {
        return FSP_ERR_TIMEOUT;
    }

    *p_fill_level = ((uint32_t) reg_gsr_val & (uint32_t) GPTP_ETNF_GSR_AFFL_MASK_CAL(unit)) >> /* PRQA S 4391,3469 # Rule-10.8 & Advisory R-4.9 */
                    GPTP_ETNF_GSR_AFFL_POS_CAL(unit);                                          /* PRQA S 3469 # Advisory R-4.9 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Function Name                r_gptp_avtp_fifo_write_hw
 * Description                  Get fill level of avtp fifo
 * @param[in] p_ctrl            Pointer to control block
 * @param[in] p_instance_ctrl   Pointer to control block
 * @param[in] unit              Number of compare unit
 * @param[in] compare_value     Value to compare with
 ***********************************************************************************************************************/
static fsp_err_t r_gptp_avtp_fifo_write_hw (gptp_ctrl_t          * p_ctrl,
                                            gptp_instance_ctrl_t * p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                            uint8_t                unit,
                                            uint32_t               compare_value)
{
    fsp_err_t err;

    err = r_gptp_verify_compare_value(p_ctrl, compare_value, GPTP_COMPARE_MODE_SINGLE_SHOT);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    *(p_instance_ctrl->gptp_reg_t1s.p_reg_gptf[unit]) = compare_value;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Function Name            r_gptp_sw_fifo_front
 * Description              Return value of SW FIFO
 * @param[in] p_sw_fifo     Pointer to SW FIFO
 ***********************************************************************************************************************/
static uint32_t r_gptp_sw_fifo_front (gptp_sw_fifo_t * p_sw_fifo) /* PRQA S 3673 # Advisory R-8.13 */
{
    return p_sw_fifo->list_compare_value[p_sw_fifo->head];
}

/*******************************************************************************************************************//**
 * Function Name            r_gptp_sw_fifo_pop
 * Description              Update head index, head value and count of SW FIFO
 * @param[in] p_sw_fifo     Pointer to SW FIFO
 ***********************************************************************************************************************/
static void r_gptp_sw_fifo_pop (gptp_sw_fifo_t * p_sw_fifo)
{
    p_sw_fifo->list_compare_value[p_sw_fifo->head] = 0U;
    p_sw_fifo->head = (uint8_t) ((p_sw_fifo->head + 1U) % GPTP_SW_FIFO_MAX_SIZE);
    p_sw_fifo->count--;
}

/*******************************************************************************************************************//**
 * Function Name                        r_gptp_sw_fifo_pop
 * Description                          Update head index, head value and count of SW FIFO
 * @param[in] p_ctrl                    Pointer to control block
 * @param[in] p_sw_fifo                 Pointer to SW FIFO
 * @param[in] num_entries               Number of entries
 * @param[in] p_list_compare_value      Pointer to list comapre value
 * @param[in] current_index             Current index of list compare value
 ***********************************************************************************************************************/
static fsp_err_t r_gptp_enqueue_remaining_entries_to_sw_fifo (gptp_ctrl_t * const p_ctrl,
                                                              gptp_sw_fifo_t    * p_sw_fifo,
                                                              uint32_t            num_entries,
                                                              uint32_t          * p_list_compare_value, /* PRQA S 3673 # Advisory R-8.13 */
                                                              uint32_t            current_index)
{
    fsp_err_t err;
    uint32_t  available = (uint32_t) GPTP_SW_FIFO_MAX_SIZE - (uint32_t) p_sw_fifo->tail;

    if (available < num_entries)
    {
        return FSP_ERR_OVERFLOW;
    }

    for (uint32_t i = 0U; i < num_entries; i++) /* PRQA S 1710 # Advisory D-4.5 */
    {
        err = r_gptp_verify_compare_value(p_ctrl, p_list_compare_value[i], GPTP_COMPARE_MODE_SINGLE_SHOT);
        if (FSP_SUCCESS != err)
        {
            return err;
        }

        p_sw_fifo->list_compare_value[p_sw_fifo->tail] = p_list_compare_value[i + current_index];
        p_sw_fifo->tail = (uint8_t) ((p_sw_fifo->tail + 1U) % GPTP_SW_FIFO_MAX_SIZE);
        p_sw_fifo->count++;
    }

    return FSP_SUCCESS;
}
