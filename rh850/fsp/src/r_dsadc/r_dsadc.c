/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"                   /* PRQA S 0380 # Dir-1.1-C99,  Dir-1.1-C11 */
#include "r_dsadc.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "DSAD" in ASCII, used to determine if unit is open. */
#define DSADC_OPEN                                  (0x44534144U)

#define DSADC_ECR_PARITY_ERROR_STATUS_CLEAR         (R_DSADC00_DSADCnECR_PEC_Msk)
#define DSADC_ECR_OVERWRITE_ERROR_STATUS_CLEAR      (R_DSADC00_DSADCnECR_OWEC_Msk)
#define DSADC_ECR_LOWER_LIMIT_STATUS_CLEAR          (R_DSADC00_DSADCnECR_LLEC_Msk)
#define DSADC_ECR_UPPER_LIMIT_STATUS_CLEAR          (R_DSADC00_DSADCnECR_ULEC_Msk)
#define DSADC_ECR_UPPER_LOWER_LIMIT_STATUS_CLEAR    ((uint8_t) (DSADC_ECR_LOWER_LIMIT_STATUS_CLEAR | \
                                                                DSADC_ECR_UPPER_LIMIT_STATUS_CLEAR))
#define DSADC_ECR_CLEAR_ALL                         ((uint8_t) (DSADC_ECR_PARITY_ERROR_STATUS_CLEAR |    \
                                                                DSADC_ECR_OVERWRITE_ERROR_STATUS_CLEAR | \
                                                                DSADC_ECR_UPPER_LOWER_LIMIT_STATUS_CLEAR))

#define DSADC_CALLBACK_ARGS_GROUP_MASK_NOT_USE      (0U)

#define DSADC_AIRISELR0_RESET_VALUE                 (0x00000000U)
#define DSADC_AIRISELR1_RESET_VALUE                 (0xFF800000U)
#define DSADC_AIRDSELR0_RESET_VALUE                 (0x0F000000U)
#define DSADC_AIRDSELR1_RESET_VALUE                 (0xFF800000U)

/* Package pins of the devices in which some DSADC units have fewer virtual channels (HW UM Table 51.3). */
#define DSADC_PACKAGE_PINS_BGA292                   (292U)

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static fsp_err_t r_dsadc_unit_register_get(uint32_t unit, R_DSADCn_Type ** pp_reg);
static void      r_dsadc_unit_register_num_get(dsadc_instance_ctrl_t * const p_instance_ctrl, uint32_t unit);
static void      r_dsadc_force_stop(dsadc_instance_ctrl_t * const p_instance_ctrl);
static void      r_dsadc_interrupts_enable(dsadc_instance_ctrl_t * const p_instance_ctrl);
static void      r_dsadc_interrupts_disable(dsadc_instance_ctrl_t * const p_instance_ctrl);

/* This function is used to call user callback functions. */
__STATIC_INLINE void r_dsadc_call_callback(dsadc_instance_ctrl_t * const p_ctrl, adc_callback_args_t * const p_args);

/* This function handles overwrite error interrupt for DSADC. */
__STATIC_INLINE void r_dsadc_overwrite_error_handle(dsadc_instance_ctrl_t * const p_instance_ctrl);

/* This function handles upper/lower error interrupt for DSADC. */
__STATIC_INLINE void r_dsadc_upper_lower_error_handle(dsadc_instance_ctrl_t * const p_instance_ctrl);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void dsadc_error_isr(void); /* PRQA S 3449, 3451 # Rule-8.5, Rule-8.5 */

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const adc_api_t g_adc_on_dsadc =                    /* PRQA S 1502 # Rule-2.8 */
{
    .open           = R_DSADC_Open,                 /* PRQA S 3635 # Rule-17.12 */
    .scanCfg        = R_DSADC_ScanCfg,              /* PRQA S 3635 # Rule-17.12 */
    .scanStart      = R_DSADC_ScanStart,            /* PRQA S 3635 # Rule-17.12 */
    .scanGroupStart = R_DSADC_ScanGroupStart,       /* PRQA S 3635 # Rule-17.12 */
    .scanStop       = R_DSADC_ScanStop,             /* PRQA S 3635 # Rule-17.12 */
    .scanStatusGet  = R_DSADC_ScanStatusGet,        /* PRQA S 3635 # Rule-17.12 */
    .read           = R_DSADC_Read,                 /* PRQA S 3635 # Rule-17.12 */
    .read32         = R_DSADC_Read32,               /* PRQA S 3635 # Rule-17.12 */
    .calibrate      = R_DSADC_Calibrate,            /* PRQA S 3635 # Rule-17.12 */
    .offsetSet      = R_DSADC_OffsetSet,            /* PRQA S 3635 # Rule-17.12 */
    .callbackSet    = R_DSADC_CallbackSet,          /* PRQA S 3635 # Rule-17.12 */
    .close          = R_DSADC_Close,                /* PRQA S 3635 # Rule-17.12 */
    .infoGet        = R_DSADC_InfoGet               /* PRQA S 3635 # Rule-17.12 */
};

/* PRQA S 0292 ++ # Dir-1.1 */

/*******************************************************************************************************************//**
 * @addtogroup DSADC
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Initialize the DSADC.
 *
 * Implements @ref adc_api_t::open.
 *
 * This function configures DSADC global and unit registers from generated configuration.
 * The driver is intentionally config-driven:
 * - If a feature is not used, the generated configuration shall provide the HW default value.
 * - If a feature is used, the generated configuration shall provide the corresponding bit values.
 *
 * @param[in,out] p_ctrl   Pointer to DSADC control block.
 * @param[in]     p_cfg    Pointer to DSADC configuration.
 *
 * @retval FSP_SUCCESS                     DSADC instance is initialized successfully.
 * @retval FSP_ERR_ASSERTION               The pointer input is NULL.
 * @retval FSP_ERR_ALREADY_OPEN            DSADC instance has already opened.
 * @retval FSP_ERR_INVALID_ARGUMENT        Invalid unit.
 **********************************************************************************************************************/
fsp_err_t R_DSADC_Open (adc_ctrl_t * const p_ctrl, adc_cfg_t const * const p_cfg)                  /* PRQA S 1505 # Rule-8.7 */
{
    dsadc_instance_ctrl_t      * p_instance_ctrl = (dsadc_instance_ctrl_t *) p_ctrl;               /* PRQA S 0316 # Rule-11.5 */
    dsadc_extended_cfg_t const * p_extend        = (dsadc_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Rule-11.5 */
    fsp_err_t err = FSP_SUCCESS;

#if (DSADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                                           /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_cfg);                                                                     /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_cfg->p_extend);                                                           /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(DSADC_OPEN != p_instance_ctrl->opened, FSP_ERR_ALREADY_OPEN);                 /* PRQA S 3432 # Rule-20.7 */
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    err = r_dsadc_unit_register_get(p_cfg->unit, &p_instance_ctrl->p_reg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # Rule-20.7 */

    /* Only the virtual channel and upper/lower limit table registers which exist in this unit are accessed. */
    r_dsadc_unit_register_num_get(p_instance_ctrl, p_cfg->unit);

    p_instance_ctrl->p_scan_cfg = NULL;

    /* Stop any ongoing conversion or calibration before reconfiguration. */
    r_dsadc_force_stop(p_instance_ctrl);

    /* Clear all stale error flags. */
    p_instance_ctrl->p_reg->DSADCnECR = DSADC_ECR_CLEAR_ALL;                           /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    /* Configure global DSADC registers. */
    R_DSADC->DSADCADGCR = p_extend->global_cfg.adgcr;                                  /* PRQA S 0306, 0662 # Rule-11.4, Dir-1.1,  Rule-1.2 */
    R_DSADC->DSADCTDCR  = p_extend->pin_diag_ctrl.tdcr;                                /* PRQA S 0306, 0662 # Rule-11.4, Dir-1.1,  Rule-1.2 */

    /* Configure unit-specific DSADC registers. */
    p_instance_ctrl->p_reg->DSADCnUCR   = p_extend->unit_cfg.ucr;                      /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_instance_ctrl->p_reg->DSADCnSFTCR = p_extend->safety_cfg.sftcr;                  /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_instance_ctrl->p_reg->DSADCnTDLVR = p_extend->pin_level_cfg.tdlvr;               /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    for (uint32_t i = 0U; i < p_instance_ctrl->num_ul_tb; i++)                         /* PRQA S 1710 # Dir-4.5 */
    {
        p_instance_ctrl->p_reg->DSADCnULTBR[i].ULTBR = p_extend->ul_limit_tb[i].ultbr; /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    }

    /*
     * Trigger control must be programmed last, after all other registers are configured.
     */
    p_instance_ctrl->p_reg->DSADCnADTCR = p_extend->trigger_cfg.adtcr;                 /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    /* Optional registers [U2B-FCC only in HW-UM/header]. */
#if (BSP_FEATURE_DSADC_SUPPORTED_VARIANT == 0x0100U)                                   /* PRQA S 3332 # Rule-20.9 */
    p_instance_ctrl->p_reg->DSADCnTRCR             = p_extend->input_bias_cfg.trcr;
    p_instance_ctrl->p_reg->DSADCnVBIASR_b.VBIASEN = (uint8_t) p_extend->vbias_enable;
#endif

    /* Initialize callback related variables. */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_callback_memory = NULL;
    p_instance_ctrl->p_context         = p_cfg->p_context;

    /* Enable DSADC interrupts to DMAC. */
    p_instance_ctrl->p_air_reg              = R_AIR;                       /* PRQA S 0306 # Rule-11.4 */
    p_instance_ctrl->p_air_reg->AIRDSELR[0] = DSADC_AIRDSELR0_RESET_VALUE; /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_instance_ctrl->p_air_reg->AIRDSELR[1] = DSADC_AIRDSELR1_RESET_VALUE; /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_instance_ctrl->p_air_reg->AIRISELR[0] = DSADC_AIRISELR0_RESET_VALUE; /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_instance_ctrl->p_air_reg->AIRISELR[1] = DSADC_AIRISELR1_RESET_VALUE; /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    /* Enable DSADC interrupts. */
    r_dsadc_interrupts_enable(p_instance_ctrl);

    /* Mark this DSADC instance as opened. */
    p_instance_ctrl->opened = DSADC_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Close the DSADC.
 *
 * Implements @ref adc_api_t::close.
 *
 * @param[in,out] p_ctrl   Pointer to DSADC control block.
 *
 * @retval FSP_SUCCESS                 Module closed.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            Unit is not open.
 **********************************************************************************************************************/
fsp_err_t R_DSADC_Close (adc_ctrl_t * const p_ctrl)                             /* PRQA S 1505 # Rule-8.7 */
{
    dsadc_instance_ctrl_t * p_instance_ctrl = (dsadc_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Rule-11.5 */

#if (DSADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                        /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(DSADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);  /* PRQA S 3432 # Rule-20.7 */
#endif

    r_dsadc_interrupts_disable(p_instance_ctrl);
    r_dsadc_force_stop(p_instance_ctrl);

    p_instance_ctrl->initialized = 0U;
    p_instance_ctrl->opened      = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Configure DSADC virtual channels after the DSADC is opened.
 *
 * Implements @ref adc_api_t::scanCfg.
 *
 * This writes DSADCnVCRj for each virtual channel in the configured range.
 * The configurator is responsible for generating all VCR fields, including
 * filter fields FSELEXTE/DSDFTYP/ORT/TPVSL.
 *
 * @param[in,out] p_ctrl       Pointer to DSADC control block.
 * @param[in]     p_scan_cfg   Pointer to scan configuration.
 *
 * @retval FSP_SUCCESS                     DSADC scan configuration is initialized successfully.
 * @retval FSP_ERR_ASSERTION               The pointer input is NULL.
 * @retval FSP_ERR_NOT_OPEN                Unit is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT        Invalid start/end VC pointer.
 * @retval FSP_ERR_IN_USE                  DSADC conversion is in progress.
 **********************************************************************************************************************/
fsp_err_t R_DSADC_ScanCfg (adc_ctrl_t * const p_ctrl, void const * const p_scan_cfg)           /* PRQA S 1505 # Rule-8.7 */
{
    dsadc_instance_ctrl_t  * p_instance_ctrl = (dsadc_instance_ctrl_t *) p_ctrl;               /* PRQA S 0316 # Rule-11.5 */
    dsadc_scan_cfg_t const * p_cfg           = (dsadc_scan_cfg_t const *) p_scan_cfg;          /* PRQA S 0316 # Rule-11.5 */
    R_DSADCn_Type          * p_reg;

#if (DSADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                                       /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_cfg);                                                                 /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_cfg->p_vc_cfg);                                                       /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(DSADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);                 /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(p_cfg->start_vc_ptr < p_instance_ctrl->num_vc, FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(p_cfg->end_vc_ptr < p_instance_ctrl->num_vc, FSP_ERR_INVALID_ARGUMENT);   /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(p_cfg->start_vc_ptr <= p_cfg->end_vc_ptr, FSP_ERR_INVALID_ARGUMENT);      /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(0U == p_instance_ctrl->p_reg->DSADCnADSR_b.ADACT, FSP_ERR_IN_USE);        /* PRQA S 0662, 3432 # Dir-1.1,  Rule-1.2, Rule-20.7 */
#endif

    p_reg = p_instance_ctrl->p_reg;
    p_instance_ctrl->p_scan_cfg = p_cfg;

    /* Clear all virtual channel configuration first. */
    for (uint32_t channel = 0U; channel < p_instance_ctrl->num_vc; channel++)
    {
        p_reg->DSADCnVCR[channel].VCR = 0U; /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    }

    uint32_t cnt = 0U;

    /* Configure virtual channels in the selected range. */
    for (uint32_t channel = p_cfg->start_vc_ptr; channel <= p_cfg->end_vc_ptr; channel++, cnt++) /* PRQA S 2463, 3387, 3418 # Rule-14.2, Rule-13.3, Rule-12.3 */
    {
        p_reg->DSADCnVCR[channel].VCR = p_cfg->p_vc_cfg[cnt].vcr.vcr;                            /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    }

    /* VCPTR shall be written only when conversion is stopped. */
    p_reg->DSADCnVCPTRR_b.VCPTR = p_cfg->start_vc_ptr;                                           /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_reg->DSADCnUCR_b.VCEP     = p_cfg->end_vc_ptr;                                             /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    p_instance_ctrl->initialized = DSADC_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Start DSADC conversion.
 *
 * Implements @ref adc_api_t::scanStart.
 *
 * The actual start action is selected by dsadc_extended_cfg_t::start_source:
 * - SOFTWARE: write DSADCnADSTCR.ADST.
 * - SYNCHRONOUS: write DSADCSYNSTCR.ADSTART. Participating units must have ADSTTE set.
 * - HARDWARE_TRIGGER: no software start is issued; configured hardware trigger starts conversion.
 *
 * @param[in,out] p_ctrl   Pointer to DSADC control block.
 *
 * @retval FSP_SUCCESS                 A/D conversion start request was accepted.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            Unit is not open.
 * @retval FSP_ERR_NOT_INITIALIZED     Scan configuration has not been initialized.
 * @retval FSP_ERR_IN_USE              A/D conversion is already in progress.
 **********************************************************************************************************************/
fsp_err_t R_DSADC_ScanStart (adc_ctrl_t * const p_ctrl)                                    /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    dsadc_instance_ctrl_t      * p_instance_ctrl = (dsadc_instance_ctrl_t *) p_ctrl;       /* PRQA S 0316, 3678 # Rule-11.5, Rule-8.13 */
    dsadc_extended_cfg_t const * p_extend;

#if (DSADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                                   /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(DSADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);             /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(DSADC_OPEN == p_instance_ctrl->initialized, FSP_ERR_NOT_INITIALIZED); /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(0U == p_instance_ctrl->p_reg->DSADCnADSR_b.ADACT, FSP_ERR_IN_USE);    /* PRQA S 0662, 3432 # Dir-1.1,  Rule-1.2, Rule-20.7 */
#endif

    p_extend = (dsadc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;            /* PRQA S 0316 # Rule-11.5 */

    if (DSADC_START_SOURCE_SOFTWARE == p_extend->start_source)
    {
        p_instance_ctrl->p_reg->DSADCnADSTCR = R_DSADC00_DSADCnADSTCR_ADST_Msk;            /* PRQA S 0662, 1257 # Dir-1.1,  Rule-1.2, Rule-10.3 */
    }
    else if (DSADC_START_SOURCE_SYNCHRONOUS == p_extend->start_source)
    {
        R_DSADC->DSADCSYNSTCR = R_DSADC_DSADCSYNSTCR_ADSTART_Msk;                          /* PRQA S 0306, 0662, 1257 # Rule-11.4, Dir-1.1,  Rule-1.2, Rule-10.3 */
    }
    else
    {
        /* Hardware-trigger start: no software start is required. */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief scanGroupStart is not supported for DSADC.
 *
 * Implements @ref adc_api_t::scanGroupStart.
 *
 * @param[in,out] p_ctrl       Pointer to DSADC control block.
 * @param[in]     group_mask   Requested group mask.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_DSADC_ScanGroupStart (adc_ctrl_t * p_ctrl, adc_group_mask_t group_mask) /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(group_mask);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Stop DSADC conversion.
 *
 * Implements @ref adc_api_t::scanStop.
 *
 * @param[in,out] p_ctrl   Pointer to DSADC control block.
 *
 * @retval FSP_SUCCESS                 A/D conversion stop request was accepted successfully.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            Unit is not open.
 **********************************************************************************************************************/
fsp_err_t R_DSADC_ScanStop (adc_ctrl_t * const p_ctrl)                             /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    dsadc_instance_ctrl_t * p_instance_ctrl = (dsadc_instance_ctrl_t *) p_ctrl;    /* PRQA S 0316, 3678 # Rule-11.5, Rule-8.13 */

#if (DSADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                           /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(DSADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);     /* PRQA S 3432 # Rule-20.7 */
#endif

    if (0U != p_instance_ctrl->p_reg->DSADCnADSR_b.ADACT)                          /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    {
        p_instance_ctrl->p_reg->DSADCnADENDCR = R_DSADC00_DSADCnADENDCR_ADEND_Msk; /* PRQA S 0662, 1257 # Dir-1.1,  Rule-1.2, Rule-10.3 */
    }

    FSP_HARDWARE_REGISTER_WAIT(p_instance_ctrl->p_reg->DSADCnADSR_b.ADACT, 0U);    /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get overall DSADC conversion status.
 *
 * Implements @ref adc_api_t::scanStatusGet.
 *
 * Reports ADC_STATE_SCAN_IN_PROGRESS while conversion is active (DSADCnADSR.ADACT == 1),
 * ADC_STATE_CALIBRATION_IN_PROGRESS while calibration is active (DSADCnADSR.CLBACT == 1),
 * otherwise ADC_STATE_IDLE. This allows polling for calibration completion after
 * R_DSADC_Calibrate().
 *
 * @param[in,out] p_ctrl     Pointer to DSADC control block.
 * @param[out]    p_status   Pointer to returned status.
 *
 * @retval FSP_SUCCESS              Status stored successfully.
 * @retval FSP_ERR_ASSERTION        p_ctrl or p_status is NULL.
 * @retval FSP_ERR_NOT_OPEN         Unit is not open.
 **********************************************************************************************************************/
fsp_err_t R_DSADC_ScanStatusGet (adc_ctrl_t * const p_ctrl, adc_status_t * p_status) /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    dsadc_instance_ctrl_t * p_instance_ctrl = (dsadc_instance_ctrl_t *) p_ctrl;      /* PRQA S 0316, 3678 # Rule-11.5, Rule-8.13 */

#if (DSADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                             /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_status);                                                    /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(DSADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);       /* PRQA S 3432 # Rule-20.7 */
#endif

    if (0U != p_instance_ctrl->p_reg->DSADCnADSR_b.ADACT)                            /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    {
        p_status->state = ADC_STATE_SCAN_IN_PROGRESS;
    }
    else if (0U != p_instance_ctrl->p_reg->DSADCnADSR_b.CLBACT)                      /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    {
        /* Calibration started by R_DSADC_Calibrate() is still running (DSADCnADSR.CLBACT == 1).
         * The caller can poll this state to detect calibration completion. */
        p_status->state = ADC_STATE_CALIBRATION_IN_PROGRESS;
    }
    else
    {
        p_status->state = ADC_STATE_IDLE;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Read the data register of the virtual channel specified by reg_id.
 *
 * Implements @ref adc_api_t::read.
 *
 * This function reads DSADCnDIRj and returns DR[15:0]. User/application must
 * know which virtual channel maps to which signal.
 *
 * @param[in,out] p_ctrl    Pointer to DSADC control block.
 * @param[in]     reg_id    Virtual channel number to read.
 * @param[out]    p_data    Pointer to returned 16-bit conversion data.
 *
 * @retval FSP_SUCCESS                 The read operation is performed successfully.
 * @retval FSP_ERR_ASSERTION           The pointer input is NULL.
 * @retval FSP_ERR_NOT_OPEN            Unit is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT    reg_id is not supported.
 **********************************************************************************************************************/
fsp_err_t R_DSADC_Read (adc_ctrl_t * const p_ctrl, adc_channel_t const reg_id, uint16_t * const p_data) /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    dsadc_instance_ctrl_t * p_instance_ctrl = (dsadc_instance_ctrl_t *) p_ctrl;                         /* PRQA S 0316, 3678 # Rule-11.5, Rule-8.13 */
    uint32_t                dir_reg;

#if (DSADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                                                /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_data);                                                                         /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(DSADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);                          /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN((uint32_t) reg_id < p_instance_ctrl->num_vc, FSP_ERR_INVALID_ARGUMENT);            /* PRQA S 3432 # Rule-20.7 */
#endif

    dir_reg = p_instance_ctrl->p_reg->DSADCnDIR[reg_id].DIR;                                            /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    *p_data = (uint16_t) ((dir_reg & R_DSADC00_DSADCnDIR_DIR_DR_Msk) >> R_DSADC00_DSADCnDIR_DIR_DR_Pos);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Read latest unit stream result from DSADCnUDIR.
 *
 * Implements @ref adc_api_t::read32.
 *
 * UDIR contains latest converted sample plus channel number and status bits.
 * It is intended for stream-style processing and DMA-oriented flows.
 *
 * @param[in,out] p_ctrl    Pointer to DSADC control block.
 * @param[in]     reg_id    Unused for this API. Present for interface compatibility.
 * @param[out]    p_data    Pointer to returned 32-bit UDIR value.
 *
 * @retval FSP_SUCCESS                 The read operation is performed successfully.
 * @retval FSP_ERR_ASSERTION           The pointer input is NULL.
 * @retval FSP_ERR_NOT_OPEN            Unit is not open.
 **********************************************************************************************************************/
fsp_err_t R_DSADC_Read32 (adc_ctrl_t * const p_ctrl, adc_channel_t const reg_id, uint32_t * const p_data) /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    dsadc_instance_ctrl_t * p_instance_ctrl = (dsadc_instance_ctrl_t *) p_ctrl;                           /* PRQA S 0316, 3678 # Rule-11.5, Rule-8.13 */

    FSP_PARAMETER_NOT_USED(reg_id);

#if (DSADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                       /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_data);                                                /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(DSADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN); /* PRQA S 3432 # Rule-20.7 */
#endif

    *p_data = p_instance_ctrl->p_reg->DSADCnUDIR;                              /* PRQA S 0662, 1257 # Dir-1.1,  Rule-1.2, Rule-10.3 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Start calibration.
 *
 * Implements @ref adc_api_t::calibrate.
 *
 * @param[in, out] p_ctrl Pointer to DSADC control block.
 * @param[in]     p_extend Unused extension pointer.
 *
 * @retval FSP_SUCCESS Calibration started.
 * @retval FSP_ERR_ASSERTION p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN Unit is not open.
 * @retval FSP_ERR_IN_USE Conversion or calibration is active.
 **********************************************************************************************************************/
fsp_err_t R_DSADC_Calibrate (adc_ctrl_t * const p_ctrl, void const * p_extend)  /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    dsadc_instance_ctrl_t * p_instance_ctrl = (dsadc_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Rule-11.5, Rule-8.13 */

    FSP_PARAMETER_NOT_USED(p_extend);

#if (DSADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                                 /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(DSADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);           /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(0U == p_instance_ctrl->p_reg->DSADCnADSR_b.ADACT, FSP_ERR_IN_USE);  /* PRQA S 0662, 3432 # Dir-1.1,  Rule-1.2, Rule-20.7 */
    FSP_ERROR_RETURN(0U == p_instance_ctrl->p_reg->DSADCnADSR_b.CLBACT, FSP_ERR_IN_USE); /* PRQA S 0662, 3432 # Dir-1.1,  Rule-1.2, Rule-20.7 */
#endif

    p_instance_ctrl->p_reg->DSADCnCLBSTCR = R_DSADC00_DSADCnCLBSTCR_CLBST_Msk;           /* PRQA S 0662, 1257 # Dir-1.1,  Rule-1.2, Rule-10.3 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief OffsetSet is not supported by this DSADC implementation.
 *
 * @param[in,out] p_ctrl    Pointer to DSADC control block.
 * @param[in]     reg_id    Channel identifier.
 * @param[in]     offset    Requested offset value.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported.
 **********************************************************************************************************************/
fsp_err_t R_DSADC_OffsetSet (adc_ctrl_t * const p_ctrl, adc_channel_t const reg_id, int32_t const offset) /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(reg_id);
    FSP_PARAMETER_NOT_USED(offset);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Updates the user callback and optional callback memory.
 *
 * Implements @ref adc_api_t::callbackSet.
 *
 * @param[in,out] p_ctrl              Pointer to DSADC control block.
 * @param[in]     p_callback          User callback function.
 * @param[in]     p_context           User context passed back during callback.
 * @param[in,out] p_callback_memory   Optional memory for callback arguments.
 *
 * @retval FSP_SUCCESS                  Callback updated successfully.
 * @retval FSP_ERR_ASSERTION            p_ctrl or p_callback is NULL.
 * @retval FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_DSADC_CallbackSet (adc_ctrl_t * const          p_ctrl,                             /* PRQA S 1505 # Rule-8.7 */
                               void (                    * p_callback)(adc_callback_args_t *), /* PRQA S 1336 # Rule-8.2 */
                               void * const                p_context,
                               adc_callback_args_t * const p_callback_memory)
{
    dsadc_instance_ctrl_t * p_instance_ctrl = (dsadc_instance_ctrl_t *) p_ctrl;                /* PRQA S 0316 # Rule-11.5 */

#if (DSADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                                       /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_callback);                                                            /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(DSADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);                 /* PRQA S 3432 # Rule-20.7 */
#endif

    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Returns the address of the lowest number configured virtual channel and the number of virtual-channel
 * results (element count, not bytes) for the DTSC/DMAC to read the conversion results of configured virtual channels.
 * If no virtual channels are configured, then a length of 0 is returned.
 *
 * Implements @ref adc_api_t::infoGet.
 *
 * @param[in,out] p_ctrl        Pointer to DSADC control block.
 * @param[out]    p_adc_info    Pointer to transfer information output.
 *
 * @retval FSP_SUCCESS              Information stored successfully.
 * @retval FSP_ERR_ASSERTION        p_ctrl or p_adc_info is NULL.
 * @retval FSP_ERR_NOT_OPEN         Unit is not open.
 **********************************************************************************************************************/
fsp_err_t R_DSADC_InfoGet (adc_ctrl_t * const p_ctrl, adc_info_t * const p_adc_info) /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    dsadc_instance_ctrl_t  * p_instance_ctrl = (dsadc_instance_ctrl_t *) p_ctrl;     /* PRQA S 0316, 3678 # Rule-11.5, Rule-8.13 */
    dsadc_scan_cfg_t const * p_scan_cfg      = NULL;

#if (DSADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                             /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_adc_info);                                                  /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(DSADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);       /* PRQA S 3432 # Rule-20.7 */
#endif

    /* p_instance_ctrl->p_scan_cfg is set within ScanCfg. */
    p_scan_cfg = p_instance_ctrl->p_scan_cfg;

    if (NULL != p_scan_cfg)
    {
        p_adc_info->p_address[0] = &p_instance_ctrl->p_reg->DSADCnDIR[p_scan_cfg->start_vc_ptr];
        p_adc_info->length[0]    = (uint32_t) ((p_scan_cfg->end_vc_ptr - p_scan_cfg->start_vc_ptr) + 1U); /* PRQA S 4391 # Rule-10.8 */
    }
    else
    {
        p_adc_info->p_address[0] = NULL;
        p_adc_info->length[0]    = 0U;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup DSADC)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/* PRQA S 0306 ++ # Rule-11.4 */

/*******************************************************************************************************************//**
 * @brief Get unit register pointer from unit number.
 *
 * @param[in]     unit      DSADC unit number.
 * @param[out]    pp_reg    Pointer to store the DSADC unit register base address.
 *
 * @retval FSP_SUCCESS              Register pointer returned successfully.
 * @retval FSP_ERR_ASSERTION        pp_reg is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT Invalid unit.
 **********************************************************************************************************************/
static fsp_err_t r_dsadc_unit_register_get (uint32_t unit, R_DSADCn_Type ** pp_reg)
{
    /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != pp_reg);

    switch (unit)
    {
        case 0U:
        {
            /* PRQA S 0306 # Rule-11.4 */
            *pp_reg = R_DSADC00;
            break;
        }

        case 10U:
        {
            /* PRQA S 0306 # Rule-11.4 */
            *pp_reg = R_DSADC10;
            break;
        }

        case 20U:
        {
            /* PRQA S 0306 # Rule-11.4 */
            *pp_reg = R_DSADC20;
            break;
        }

        case 12U:
        {
            /* PRQA S 0306 # Rule-11.4 */
            *pp_reg = R_DSADC12;
            break;
        }

        case 13U:
        {
            /* PRQA S 0306 # Rule-11.4 */
            *pp_reg = R_DSADC13;
            break;
        }

        case 11U:
        {
            /* PRQA S 0306 # Rule-11.4 */
            *pp_reg = R_DSADC11;
            break;
        }

#if (BSP_FEATURE_DSADC_SUPPORTED_VARIANT == 0x0100U) /* PRQA S 3332 # Rule-20.9 */
        case 16U:
        {
            *pp_reg = R_DSADC16;
            break;
        }

        case 17U:
        {
            *pp_reg = R_DSADC17;
            break;
        }

        case 30U:
        {
            *pp_reg = R_DSADC30;
            break;
        }

        case 31U:
        {
            *pp_reg = R_DSADC31;
            break;
        }

        case 32U:
        {
            *pp_reg = R_DSADC32;
            break;
        }

        case 33U:
        {
            *pp_reg = R_DSADC33;
            break;
        }
#endif

#if (BSP_FEATURE_DSADC_SUPPORTED_VARIANT == 0x0010U)
        case 14U:
        {
            /* PRQA S 0306 # Rule-11.4 */
            *pp_reg = R_DSADC14;
            break;
        }

        case 15U:
        {
            /* PRQA S 0306 # Rule-11.4 */
            *pp_reg = R_DSADC15;
            break;
        }

        case 21U:
        {
            /* PRQA S 0306 # Rule-11.4 */
            *pp_reg = R_DSADC21;
            break;
        }

        case 22U:
        {
            *pp_reg = R_DSADC22;
            break;
        }
#endif

        default:                       /* PRQA S 2024 # Rule-16.3 */
/* PRQA S 0306 -- */
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get the number of virtual channels and upper/lower limit tables of the DSADC unit.
 *
 * A DSADC unit only has DSADCnVCRj/DSADCnDIRj (j < num_vc) and DSADCnULTBRj (j < num_ul_tb). The other addresses
 * are not specified and must not be accessed. See HW UM Section 51.1.1 (Table 51.2, Table 51.3) and
 * Section 51.3.1 (Table 51.14 Note 1, Note 2, Note 5).
 *
 * @param[in,out] p_instance_ctrl   Pointer to DSADC instance control block.
 * @param[in]     unit              DSADC unit number checked by r_dsadc_unit_register_get().
 **********************************************************************************************************************/
static void r_dsadc_unit_register_num_get (dsadc_instance_ctrl_t * const p_instance_ctrl, uint32_t unit)
{
    /* DSADC10 to DSADC13, DSADC15, DSADC30 to DSADC33: DSADCnVCR0 to 3, DSADCnULTBR0 to 1. */
    uint32_t num_vc    = 4U;
    uint32_t num_ul_tb = 2U;

    switch (unit)
    {
        /* DSADC00: DSADCnVCR0 to 7, DSADCnULTBR0 to 3. */
        case 0U:
        {
            num_vc    = DSADC_NUMBER_OF_VIRTUAL_CHANNEL;
            num_ul_tb = DSADC_UPPER_LOWER_LIMIT_TABLE_ENTRIES;
            break;
        }

        /* DSADC20: DSADCnVCR0 to 1, DSADCnULTBR0. */
        case 20U:
        {
            num_vc    = 2U;
            num_ul_tb = 1U;
            break;
        }

#if (BSP_FEATURE_DSADC_SUPPORTED_VARIANT == 0x0100U) /* PRQA S 3332 # Rule-20.9 */
        /* DSADC16, DSADC17: DSADCnVCR0 to 1, DSADCnULTBR0. */
        case 16U:
        case 17U:
        {
            num_vc    = 2U;
            num_ul_tb = 1U;
            break;
        }

 #if (DSADC_PACKAGE_PINS_BGA292 == BSP_PACKAGE_PINS)

        /* DSADC12 in BGA292: DSAN120P and DSAN120N only, DSADCnVCR0 to 1, DSADCnULTBR0 (Table 51.14 Note 5). */
        case 12U:
        {
            num_vc    = 2U;
            num_ul_tb = 1U;
            break;
        }
 #endif
#endif

#if (BSP_FEATURE_DSADC_SUPPORTED_VARIANT == 0x0010U) /* PRQA S 3332 # Rule-20.9 */
        /* DSADC21, DSADC22: DSADCnVCR0 to 1, DSADCnULTBR0. */
        case 21U:
        case 22U:
        {
            num_vc    = 2U;
            num_ul_tb = 1U;
            break;
        }

        /* DSADC14: DSADCnVCR0 to 7, DSADCnULTBR0 to 3.
         * In BGA292: DSAN140x, DSAN142x and DSAN143x only, DSADCnVCR0 to 5 (Table 51.2 Note 3, Table 51.3). */
        case 14U:
        {
 #if (DSADC_PACKAGE_PINS_BGA292 == BSP_PACKAGE_PINS)
            num_vc = 6U;
 #else
            num_vc = DSADC_NUMBER_OF_VIRTUAL_CHANNEL;
 #endif
            num_ul_tb = DSADC_UPPER_LOWER_LIMIT_TABLE_ENTRIES;
            break;
        }

 #if (DSADC_PACKAGE_PINS_BGA292 == BSP_PACKAGE_PINS)

        /* DSADC15 in BGA292: DSAN150P and DSAN150N only, DSADCnVCR0 to 1 (Table 51.2 Note 2, Table 51.3). */
        case 15U:
        {
            num_vc = 2U;
            break;
        }
 #endif
#endif

        default:
        {
            /* DSADC10 to DSADC13, DSADC15, DSADC30 to DSADC33 use the initial values. */
            break;
        }
    }

    p_instance_ctrl->num_vc    = num_vc;
    p_instance_ctrl->num_ul_tb = num_ul_tb;
}

/*******************************************************************************************************************//**
 * @brief Force stop conversion/calibration and clear DSADC unit registers.
 *
 * @param[in,out] p_instance_ctrl   Pointer to DSADC instance control block.
 **********************************************************************************************************************/
static void r_dsadc_force_stop (dsadc_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Rule-8.13 */
{
    R_DSADCn_Type * p_reg = p_instance_ctrl->p_reg;

    /* Stop conversion if active. */
    if (0U != p_reg->DSADCnADSR_b.ADACT)                            /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    {
        p_reg->DSADCnADENDCR = R_DSADC00_DSADCnADENDCR_ADEND_Msk;   /* PRQA S 0662, 1257 # Dir-1.1,  Rule-1.2, Rule-10.3 */
        FSP_HARDWARE_REGISTER_WAIT(p_reg->DSADCnADSR_b.ADACT, 0U);  /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    }

    /* Stop calibration if active. */
    if (0U != p_reg->DSADCnADSR_b.CLBACT)                           /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    {
        p_reg->DSADCnCLBEDCR = R_DSADC00_DSADCnCLBEDCR_CLBEND_Msk;  /* PRQA S 0662, 1257 # Dir-1.1,  Rule-1.2, Rule-10.3 */
        FSP_HARDWARE_REGISTER_WAIT(p_reg->DSADCnADSR_b.CLBACT, 0U); /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    }

    /* Clear all pending DSADC status/error flags. */
    p_reg->DSADCnECR = DSADC_ECR_CLEAR_ALL;                         /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    /* Clear unit configuration registers. */
    p_reg->DSADCnADTCR = 0U;                                        /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_reg->DSADCnUCR   = 0U;                                        /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_reg->DSADCnSFTCR = 0U;                                        /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_reg->DSADCnTDLVR = 0U;                                        /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
#if (BSP_FEATURE_DSADC_SUPPORTED_VARIANT == 0x0100U)                /* PRQA S 3332 # Rule-20.9 */
    p_reg->DSADCnTRCR   = 0U;
    p_reg->DSADCnVBIASR = 0U;
#endif

    /* Clear upper/lower limit tables. */
    for (uint32_t i = 0U; i < p_instance_ctrl->num_ul_tb; i++)
    {
        p_reg->DSADCnULTBR[i].ULTBR = 0U; /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    }

    /* Clear scan pointer/end pointer. */
    p_reg->DSADCnVCPTRR_b.VCPTR = 0U;     /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_reg->DSADCnUCR_b.VCEP     = 0U;     /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    /* Clear virtual channel configuration registers. */
    for (uint32_t i = 0U; i < p_instance_ctrl->num_vc; i++)
    {
        p_reg->DSADCnVCR[i].VCR = 0U;  /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    }
}

/*******************************************************************************************************************//**
 * @brief Enable configured DSADC interrupts.
 *
 * @param[in,out] p_instance_ctrl   Pointer to DSADC instance control block.
 **********************************************************************************************************************/
static void r_dsadc_interrupts_enable (dsadc_instance_ctrl_t * const p_instance_ctrl)
{
    dsadc_extended_cfg_t const * p_extend = (dsadc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Rule-11.5 */

    if (FSP_INVALID_VECTOR != p_extend->int_cfg.error_irq)
    {
        R_BSP_IrqCfgEnable(p_extend->int_cfg.error_irq, p_extend->int_cfg.error_ipl, p_instance_ctrl);
    }
}

/*******************************************************************************************************************//**
 * @brief Disable configured DSADC interrupts.
 *
 * @param[in,out] p_instance_ctrl   Pointer to DSADC instance control block.
 **********************************************************************************************************************/
static void r_dsadc_interrupts_disable (dsadc_instance_ctrl_t * const p_instance_ctrl)                       /* PRQA S 3673 # Rule-8.13 */
{
    dsadc_extended_cfg_t const * p_extend = (dsadc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Rule-11.5 */

    if (FSP_INVALID_VECTOR != p_extend->int_cfg.error_irq)
    {
        R_BSP_IrqDisable(p_extend->int_cfg.error_irq);
        R_FSP_IsrContextSet(p_extend->int_cfg.error_irq, NULL);
    }
}

/*******************************************************************************************************************//**
 * @brief Call user callback.
 *
 * @param[in,out] p_ctrl   Pointer to DSADC instance control block.
 * @param[in]     p_args   Pointer to callback arguments.
 **********************************************************************************************************************/
__STATIC_INLINE void r_dsadc_call_callback (dsadc_instance_ctrl_t * const p_ctrl, adc_callback_args_t * const p_args) /* PRQA S 3673 # Rule-8.13 */
{
    adc_callback_args_t args;

    /* Check if the user callback function is available. */
    if (NULL == p_ctrl->p_callback)
    {
        return;
    }

    /* Store callback arguments in memory provided by user if available. This allows callback arguments to be
     * stored in non-secure memory so they can be accessed by a non-secure callback function. */
    adc_callback_args_t * p_args_memory = p_ctrl->p_callback_memory;

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args_memory;

        /* Copy the stacked args to callback memory. */
        *p_args_memory = *p_args;
    }
    else
    {
        /* Use provided args struct on stack. */
        p_args_memory = p_args;
    }

    p_ctrl->p_callback(p_args_memory);

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * This function handles overwrite error interrupt for DSADC.
 *
 * @param[in] p_instance_ctrl     Pointer to DSADC instance control block.
 **********************************************************************************************************************/
__STATIC_INLINE void r_dsadc_overwrite_error_handle (dsadc_instance_ctrl_t * const p_instance_ctrl)
{
    R_DSADCn_Type     * p_reg = p_instance_ctrl->p_reg;
    adc_callback_args_t args  = {0U};

    args.unit      = p_instance_ctrl->p_cfg->unit;
    args.event     = ADC_EVENT_OVERWRITE_ERROR;
    args.p_context = (void *) p_instance_ctrl->p_context;

    /* Get the virtual channel in which overwrite error occurred. */
    args.channel    = (adc_channel_t) p_reg->DSADCnER_b.OWECAP;                  /* PRQA S 0662, 4342 # Dir-1.1,  Rule-1.2, Rule-10.5 */
    args.group_mask = (adc_group_mask_t) DSADC_CALLBACK_ARGS_GROUP_MASK_NOT_USE; /* PRQA S 4342 # Rule-10.5 */

    /* Clear the overwrite error status flag. */
    p_reg->DSADCnECR = DSADC_ECR_OVERWRITE_ERROR_STATUS_CLEAR;                   /* PRQA S 0662, 1257 # Dir-1.1,  Rule-1.2, Rule-10.3 */

    /* Call user callback function to notify an overwrite error had occurred. */
    r_dsadc_call_callback(p_instance_ctrl, &args);
}

/*******************************************************************************************************************//**
 * This function handles upper/lower limit check error interrupt for DSADC.
 *
 * @param[in] p_instance_ctrl     Pointer to DSADC instance control block.
 **********************************************************************************************************************/
__STATIC_INLINE void r_dsadc_upper_lower_error_handle (dsadc_instance_ctrl_t * const p_instance_ctrl)
{
    R_DSADCn_Type     * p_reg = p_instance_ctrl->p_reg;
    adc_callback_args_t args  = {0U};

    args.unit       = p_instance_ctrl->p_cfg->unit;
    args.event      = ADC_EVENT_UPPER_LOWER_LIMIT_ERROR;
    args.p_context  = (void *) p_instance_ctrl->p_context;
    args.group_mask = (adc_group_mask_t) DSADC_CALLBACK_ARGS_GROUP_MASK_NOT_USE; /* PRQA S 4342 # Rule-10.5 */

    /* Get the virtual channel in which upper/lower limit error occurred. */
    args.channel = (adc_channel_t) p_reg->DSADCnER_b.ULECAP;                     /* PRQA S 0662, 4342 # Dir-1.1,  Rule-1.2, Rule-10.5 */

    /* Clear lower-limit and/or upper-limit error status flags. */
    p_reg->DSADCnECR = DSADC_ECR_UPPER_LOWER_LIMIT_STATUS_CLEAR;                 /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    /* Call user callback function to notify an upper/lower limit check error had occurred. */
    r_dsadc_call_callback(p_instance_ctrl, &args);
}

/***********************************************************************************************************************
 * Interrupt Service Routines
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief DSADC error ISR.
 *
 * The dsadc_error_isr interrupt fires when overwrite error or upper/lower limit
 * check interrupt is activated. The user callback function is called with the
 * corresponding event code if it is available.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void dsadc_error_isr (void) /* PRQA S 1503 # Rule-2.1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* DSADC error interrupt is pulse interrupt so clear the flag at beginning of ISR. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    dsadc_instance_ctrl_t * p_instance_ctrl = (dsadc_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Rule-11.5 */
    R_DSADCn_Type         * p_reg           = p_instance_ctrl->p_reg;

    /* Check if overwrite error interrupt had happened and handle it. */
    if ((0U != p_reg->DSADCnSFTCR_b.OWEIE) && (0U != p_reg->DSADCnER_b.OWE))                      /* PRQA S 0662, 0662 # Dir-1.1,  Rule-1.2, Dir-1.1,  Rule-1.2 */
    {
        r_dsadc_overwrite_error_handle(p_instance_ctrl);
    }

    /* Check if lower-limit, upper-limit, or lower + upper limit error interrupt had happened and handle it. */
    if (0U != (p_reg->DSADCnER & (R_DSADC00_DSADCnER_LLE_Msk | R_DSADC00_DSADCnER_ULE_Msk))) /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    {
        r_dsadc_upper_lower_error_handle(p_instance_ctrl);
    }

    /* Parity error is not dispatched as a normal ADC callback event. Clear it here if it is pending. */
    if (0U != p_reg->DSADCnER_b.PE)                             /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    {
        p_reg->DSADCnECR = DSADC_ECR_PARITY_ERROR_STATUS_CLEAR; /* PRQA S 0662, 1257 # Dir-1.1,  Rule-1.2, Rule-10.3 */
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}
