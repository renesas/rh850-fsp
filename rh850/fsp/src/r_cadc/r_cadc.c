/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"                   /* PRQA S 0380 # Dir-1.1-C99,  Dir-1.1-C11 */
#include "r_cadc.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "CADC" in ASCII, used to determine if unit is open. */
#define CADC_OPEN                                (0x43414443U)

#define CADC_AIRISELR0_RESET_VALUE               (0x00000000U)
#define CADC_AIRISELR1_RESET_VALUE               (0xFF800000U)
#define CADC_AIRDSELR0_RESET_VALUE               (0x0F000000U)
#define CADC_AIRDSELR1_RESET_VALUE               (0xFF800000U)

#define CADC_ECR_CLEAR_ALL                       ((uint8_t) (R_CADC00_CADC00ECR_CADC00PEC_Msk |  \
                                                             R_CADC00_CADC00ECR_CADC00OWEC_Msk | \
                                                             R_CADC00_CADC00ECR_CADC00LLEC_Msk | \
                                                             R_CADC00_CADC00ECR_CADC00ULEC_Msk))
#define CADC_CALLBACK_ARGS_CHANNEL_NOT_USE       (0U)
#define CADC_CALLBACK_ARGS_GROUP_MASK_NOT_USE    (0U)

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void r_cadc_unit_register_get(R_CADC00_Type ** pp_reg);
static void r_cadc_force_stop(cadc_instance_ctrl_t * const p_instance_ctrl);
static void r_cadc_registers_clear(cadc_instance_ctrl_t * const p_instance_ctrl);
static void r_cadc_interrupts_enable(cadc_instance_ctrl_t * const p_instance_ctrl);
static void r_cadc_interrupts_disable(cadc_instance_ctrl_t * const p_instance_ctrl);

/* This function is used to call user callback functions. */
__STATIC_INLINE void r_cadc_call_callback(cadc_instance_ctrl_t * const p_ctrl, adc_callback_args_t * const p_args);

/* This function handles ID error interrupt for CADC. */
__STATIC_INLINE void r_cadc_id_error_handle(cadc_instance_ctrl_t * const p_instance_ctrl, adc_channel_t channel);

/* This function handles overwrite error interrupt for CADC. */
__STATIC_INLINE void r_cadc_overwrite_error_handle(cadc_instance_ctrl_t * const p_instance_ctrl);

/* This function handles upper/lower error interrupt for CADC. */
__STATIC_INLINE void r_cadc_upper_lower_error_handle(cadc_instance_ctrl_t * const p_instance_ctrl);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void cadc_error_isr(void); /* PRQA S 3449, 3451 # Rule-8.5 */

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const adc_api_t g_adc_on_cadc =                    /* PRQA S 1502 # Rule-2.8 */
{
    .open           = R_CADC_Open,                 /* PRQA S 3635 # Rule-17.12 */
    .scanCfg        = R_CADC_ScanCfg,              /* PRQA S 3635 # Rule-17.12 */
    .scanStart      = R_CADC_ScanStart,            /* PRQA S 3635 # Rule-17.12 */
    .scanGroupStart = R_CADC_ScanGroupStart,       /* PRQA S 3635 # Rule-17.12 */
    .scanStop       = R_CADC_ScanStop,             /* PRQA S 3635 # Rule-17.12 */
    .scanStatusGet  = R_CADC_ScanStatusGet,        /* PRQA S 3635 # Rule-17.12 */
    .read           = R_CADC_Read,                 /* PRQA S 3635 # Rule-17.12 */
    .read32         = R_CADC_Read32,               /* PRQA S 3635 # Rule-17.12 */
    .calibrate      = R_CADC_Calibrate,            /* PRQA S 3635 # Rule-17.12 */
    .offsetSet      = R_CADC_OffsetSet,            /* PRQA S 3635 # Rule-17.12 */
    .callbackSet    = R_CADC_CallbackSet,          /* PRQA S 3635 # Rule-17.12 */
    .close          = R_CADC_Close,                /* PRQA S 3635 # Rule-17.12 */
    .infoGet        = R_CADC_InfoGet               /* PRQA S 3635 # Rule-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup CADC
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Initialize the CADC.
 *
 * Implements @ref adc_api_t::open.
 *
 * This function configures CADC global and unit registers from generated configuration.
 * The driver is intentionally config-driven:
 * - If a feature is not used, the generated configuration shall provide the HW default value.
 * - If a feature is used, the generated configuration shall provide the corresponding bit values.
 *
 * @param[in,out] p_ctrl   Pointer to CADC control block.
 * @param[in]     p_cfg    Pointer to CADC configuration.
 *
 * @retval FSP_SUCCESS                     CADC instance is initialized successfully.
 * @retval FSP_ERR_ASSERTION               The pointer input is NULL.
 * @retval FSP_ERR_ALREADY_OPEN            CADC instance has already opened.
 * @retval FSP_ERR_INVALID_ARGUMENT        The requested unit is not supported.
 **********************************************************************************************************************/
fsp_err_t R_CADC_Open (adc_ctrl_t * const p_ctrl, adc_cfg_t const * const p_cfg)                 /* PRQA S 1505 # Rule-8.7 */
{
    cadc_instance_ctrl_t      * p_instance_ctrl = (cadc_instance_ctrl_t *) p_ctrl;               /* PRQA S 0316 # Rule-11.5 */
    cadc_extended_cfg_t const * p_extend        = (cadc_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Rule-11.5 */

#if (CADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                                         /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_cfg);                                                                   /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_cfg->p_extend);                                                         /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(CADC_OPEN != p_instance_ctrl->opened, FSP_ERR_ALREADY_OPEN);                /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(0U == p_cfg->unit, FSP_ERR_INVALID_ARGUMENT);                               /* PRQA S 3432 # Rule-20.7 */
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    r_cadc_unit_register_get(&p_instance_ctrl->p_reg);

    p_instance_ctrl->p_scan_cfg = NULL;

    /* Stop any ongoing conversion or calibration before reconfiguration. */
    r_cadc_force_stop(p_instance_ctrl);

    /* Clear all stale error flags. */
    p_instance_ctrl->p_reg->CADC00ECR = CADC_ECR_CLEAR_ALL;                            /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    /* Configure global CADC registers. */
    R_CADC->CADCADGCR = p_extend->global_cfg.adgcr;                                    /* PRQA S 0306, 0662 # Rule-11.4, Dir-1.1,  Rule-1.2 */
    R_CADC->CADCTDCR  = p_extend->pin_diag_ctrl.tdcr;                                  /* PRQA S 0306, 0662 # Rule-11.4, Dir-1.1,  Rule-1.2 */

    /* Configure unit-specific CADC registers. */
    p_instance_ctrl->p_reg->CADC00UCR   = p_extend->unit_cfg.ucr;                      /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_instance_ctrl->p_reg->CADC00SFTCR = p_extend->safety_cfg.sftcr;                  /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_instance_ctrl->p_reg->CADC00TDLVR = p_extend->pin_level_cfg.tdlvr;               /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    for (uint32_t i = 0U; i < CADC_UPPER_LOWER_LIMIT_TABLE_ENTRIES; i++)               /* PRQA S 1710 # Dir-4.5 */
    {
        p_instance_ctrl->p_reg->CADC00ULTBR[i].ULTBR = p_extend->ul_limit_tb[i].ultbr; /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    }

    /*
     * Trigger control must be programmed last, after all other registers are configured
     * (HW manual R01UH0923EJ0100, Figure 52.4 "A/D Conversion Flow", Note 1). Enabling
     * CADCnSTTRGE/ENDTRGE earlier would violate the "set ... when CADCnSTTRGE = 0" note of
     * every other CADC register.
     */
    p_instance_ctrl->p_reg->CADC00ADTCR = p_extend->trigger_cfg.adtcr;                 /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    /* Initialize callback related variables. */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_callback_memory = NULL;
    p_instance_ctrl->p_context         = p_cfg->p_context;

    /* Enable CADC interrupts to DMAC. */
    p_instance_ctrl->p_air_reg              = R_AIR;                      /* PRQA S 0306 # Rule-11.4 */
    p_instance_ctrl->p_air_reg->AIRDSELR[0] = CADC_AIRDSELR0_RESET_VALUE; /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_instance_ctrl->p_air_reg->AIRDSELR[1] = CADC_AIRDSELR1_RESET_VALUE; /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_instance_ctrl->p_air_reg->AIRISELR[0] = CADC_AIRISELR0_RESET_VALUE; /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_instance_ctrl->p_air_reg->AIRISELR[1] = CADC_AIRISELR1_RESET_VALUE; /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    /* Enable CADC interrupts. */
    r_cadc_interrupts_enable(p_instance_ctrl);

    /* Mark this CADC instance as opened. */
    p_instance_ctrl->opened = CADC_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Close the CADC.
 *
 * Implements @ref adc_api_t::close.
 *
 * @param[in,out] p_ctrl   Pointer to CADC control block.
 *
 * @retval FSP_SUCCESS                 Module closed.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            Unit is not open.
 **********************************************************************************************************************/
fsp_err_t R_CADC_Close (adc_ctrl_t * const p_ctrl)                            /* PRQA S 1505 # Rule-8.7 */
{
    cadc_instance_ctrl_t * p_instance_ctrl = (cadc_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Rule-11.5 */

#if (CADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                      /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(CADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN); /* PRQA S 3432 # Rule-20.7 */
#endif

    r_cadc_interrupts_disable(p_instance_ctrl);
    r_cadc_force_stop(p_instance_ctrl);
    r_cadc_registers_clear(p_instance_ctrl);

    p_instance_ctrl->initialized = 0U;
    p_instance_ctrl->opened      = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Configure CADC virtual channels after the CADC is opened.
 *
 * Implements @ref adc_api_t::scanCfg.
 *
 * This writes CADCnVCRj for each virtual channel in the configured range.
 * The configurator is responsible for generating all CADCnVCRj bit fields
 * (see HW manual Table 52.15).
 *
 * @param[in,out] p_ctrl       Pointer to CADC control block.
 * @param[in]     p_scan_cfg   Pointer to scan configuration.
 *
 * @retval FSP_SUCCESS                     CADC scan configuration is initialized successfully.
 * @retval FSP_ERR_ASSERTION               The pointer input is NULL.
 * @retval FSP_ERR_NOT_OPEN                Unit is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT        Virtual-channel range is invalid.
 * @retval FSP_ERR_IN_USE                  CADC conversion is in progress.
 **********************************************************************************************************************/
fsp_err_t R_CADC_ScanCfg (adc_ctrl_t * const p_ctrl, void const * const p_scan_cfg)                   /* PRQA S 1505 # Rule-8.7 */
{
    cadc_instance_ctrl_t  * p_instance_ctrl = (cadc_instance_ctrl_t *) p_ctrl;                        /* PRQA S 0316 # Rule-11.5 */
    cadc_scan_cfg_t const * p_cfg           = (cadc_scan_cfg_t const *) p_scan_cfg;                   /* PRQA S 0316 # Rule-11.5 */
    R_CADC00_Type         * p_reg;

#if (CADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                                              /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_cfg);                                                                        /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_cfg->p_vc_cfg);                                                              /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(CADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);                         /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(p_cfg->start_vc_ptr < CADC_NUMBER_OF_VIRTUAL_CHANNEL, FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(p_cfg->end_vc_ptr < CADC_NUMBER_OF_VIRTUAL_CHANNEL, FSP_ERR_INVALID_ARGUMENT);   /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(p_cfg->start_vc_ptr <= p_cfg->end_vc_ptr, FSP_ERR_INVALID_ARGUMENT);             /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(0U == p_instance_ctrl->p_reg->CADC00ADSR_b.CADC00ADACT, FSP_ERR_IN_USE);         /* PRQA S 0662, 3432 # Dir-1.1,  Rule-1.2, Rule-20.7 */
#endif

    p_reg = p_instance_ctrl->p_reg;
    p_instance_ctrl->p_scan_cfg = p_cfg;

    /* Clear all virtual channel configuration first. */
    for (uint32_t channel = 0U; channel < CADC_NUMBER_OF_VIRTUAL_CHANNEL; channel++)
    {
        p_reg->CADC00VCR[channel].VCR = 0U;                                                                /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    }

    /* Configure virtual channels in the selected range. */
    for (uint32_t channel = p_cfg->start_vc_ptr, cnt = 0U; channel <= p_cfg->end_vc_ptr; channel++, cnt++) /* PRQA S 2462, 2463, 3387, 3418 # Rule-14.2, Rule-13.3, Rule-12.3 */
    {
        p_reg->CADC00VCR[channel].VCR = p_cfg->p_vc_cfg[cnt].vcr.vcr;                                      /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    }

    /* VCPTR shall be written only when conversion is stopped. */
    p_reg->CADC00VCPTRR_b.CADC00VCPTR = p_cfg->start_vc_ptr;                                               /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_reg->CADC00UCR_b.CADC00VCEP     = p_cfg->end_vc_ptr;                                                 /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    p_instance_ctrl->initialized = CADC_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Start CADC conversion.
 *
 * Implements @ref adc_api_t::scanStart.
 *
 * The actual start action is selected by cadc_extended_cfg_t::start_source:
 * - SOFTWARE: write CADCnADSTCR.ADST.
 * - HARDWARE_TRIGGER: no software start is issued; configured hardware trigger starts conversion.
 *
 * @param[in,out] p_ctrl   Pointer to CADC control block.
 *
 * @retval FSP_SUCCESS                 A/D conversion start request was accepted.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_INITIALIZED     Scan configuration has not been initialized.
 * @retval FSP_ERR_NOT_OPEN            Unit is not open.
 **********************************************************************************************************************/
fsp_err_t R_CADC_ScanStart (adc_ctrl_t * const p_ctrl)                                    /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    cadc_instance_ctrl_t      * p_instance_ctrl = (cadc_instance_ctrl_t *) p_ctrl;        /* PRQA S 0316, 3678 # Rule-11.5, Rule-8.13 */
    cadc_extended_cfg_t const * p_extend;

#if (CADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                                  /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(CADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);             /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(CADC_OPEN == p_instance_ctrl->initialized, FSP_ERR_NOT_INITIALIZED); /* PRQA S 3432 # Rule-20.7 */
#endif

    p_extend = (cadc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;            /* PRQA S 0316 # Rule-11.5 */

    if (CADC_START_SOURCE_SOFTWARE == p_extend->start_source)
    {
        p_instance_ctrl->p_reg->CADC00ADSTCR = R_CADC00_CADC00ADSTCR_CADC00ADST_Msk;      /* PRQA S 0662, 1257 # Dir-1.1,  Rule-1.2, Rule-10.3 */
    }
    else
    {
        /* Hardware-trigger start: no software start is required. */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief scanGroupStart is not supported for CADC.
 *
 * Implements @ref adc_api_t::scanGroupStart.
 *
 * @param[in,out] p_ctrl       Pointer to CADC control block.
 * @param[in]     group_mask   Requested group mask.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_CADC_ScanGroupStart (adc_ctrl_t * p_ctrl, adc_group_mask_t group_mask) /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(group_mask);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @brief Stop CADC conversion.
 *
 * Implements @ref adc_api_t::scanStop.
 *
 * @param[in,out] p_ctrl   Pointer to CADC control block.
 *
 * @retval FSP_SUCCESS                 A/D conversion stop request was accepted successfully.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            Unit is not open.
 **********************************************************************************************************************/
fsp_err_t R_CADC_ScanStop (adc_ctrl_t * const p_ctrl)                                 /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    cadc_instance_ctrl_t * p_instance_ctrl = (cadc_instance_ctrl_t *) p_ctrl;         /* PRQA S 0316, 3678 # Rule-11.5, Rule-8.13 */

#if (CADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                              /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(CADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);         /* PRQA S 3432 # Rule-20.7 */
#endif

    p_instance_ctrl->p_reg->CADC00ADENDCR = R_CADC00_CADC00ADENDCR_CADC00ADEND_Msk;   /* PRQA S 0662, 1257 # Dir-1.1,  Rule-1.2, Rule-10.3 */
    FSP_HARDWARE_REGISTER_WAIT(p_instance_ctrl->p_reg->CADC00ADSR_b.CADC00ADACT, 0U); /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get overall CADC conversion status.
 *
 * Implements @ref adc_api_t::scanStatusGet.
 *
 * @param[in,out] p_ctrl     Pointer to CADC control block.
 * @param[out]    p_status   Pointer to returned status.
 *
 * @retval FSP_SUCCESS              Status stored successfully.
 * @retval FSP_ERR_ASSERTION        p_ctrl or p_status is NULL.
 * @retval FSP_ERR_NOT_OPEN         Unit is not open.
 **********************************************************************************************************************/
fsp_err_t R_CADC_ScanStatusGet (adc_ctrl_t * const p_ctrl, adc_status_t * p_status) /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    cadc_instance_ctrl_t * p_instance_ctrl = (cadc_instance_ctrl_t *) p_ctrl;       /* PRQA S 0316, 3678 # Rule-11.5, Rule-8.13 */

#if (CADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                            /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_status);                                                   /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(CADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);       /* PRQA S 3432 # Rule-20.7 */
#endif

    if (0U != p_instance_ctrl->p_reg->CADC00ADSR_b.CADC00ADACT)                     /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    {
        p_status->state = ADC_STATE_SCAN_IN_PROGRESS;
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
 * This function reads CADCnDIRj and returns DR[15:0]. User/application must
 * know which virtual channel maps to which signal.
 *
 * @param[in,out] p_ctrl    Pointer to CADC control block.
 * @param[in]     reg_id    Virtual channel number to read.
 * @param[out]    p_data    Pointer to returned 16-bit conversion data.
 *
 * @retval FSP_SUCCESS                 The read operation is performed successfully.
 * @retval FSP_ERR_ASSERTION           The pointer input is NULL.
 * @retval FSP_ERR_NOT_OPEN            Unit is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT    reg_id is not supported.
 **********************************************************************************************************************/
fsp_err_t R_CADC_Read (adc_ctrl_t * const p_ctrl, adc_channel_t const reg_id, uint16_t * const p_data) /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    cadc_instance_ctrl_t * p_instance_ctrl = (cadc_instance_ctrl_t *) p_ctrl;                          /* PRQA S 0316, 3678 # Rule-11.5, Rule-8.13 */
    uint32_t               dir_reg;

#if (CADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                                               /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_data);                                                                        /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(CADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);                          /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN((uint32_t) reg_id < CADC_NUMBER_OF_VIRTUAL_CHANNEL, FSP_ERR_INVALID_ARGUMENT);    /* PRQA S 3432 # Rule-20.7 */
#endif

    dir_reg = p_instance_ctrl->p_reg->CADC00DIR[reg_id].DIR;                                           /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    *p_data = (uint16_t) ((dir_reg & R_CADC00_CADC00DIR_DIR_CADC00DR_Msk) >> R_CADC00_CADC00DIR_DIR_CADC00DR_Pos);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Read latest unit stream result from CADCnUDIR.
 *
 * Implements @ref adc_api_t::read32.
 *
 * UDIR contains latest converted sample plus channel number and status bits.
 * It is intended for stream-style processing and DMA-oriented flows.
 *
 * @param[in,out] p_ctrl    Pointer to CADC control block.
 * @param[in]     reg_id    Unused for this API. Present for interface compatibility.
 * @param[out]    p_data    Pointer to returned 32-bit UDIR value.
 *
 * @retval FSP_SUCCESS                 The read operation is performed successfully.
 * @retval FSP_ERR_ASSERTION           The pointer input is NULL.
 * @retval FSP_ERR_NOT_OPEN            Unit is not open.
 **********************************************************************************************************************/
fsp_err_t R_CADC_Read32 (adc_ctrl_t * const p_ctrl, adc_channel_t const reg_id, uint32_t * const p_data) /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    cadc_instance_ctrl_t * p_instance_ctrl = (cadc_instance_ctrl_t *) p_ctrl;                            /* PRQA S 0316, 3678 # Rule-11.5, Rule-8.13 */

    FSP_PARAMETER_NOT_USED(reg_id);

#if (CADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                      /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_data);                                               /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(CADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN); /* PRQA S 3432 # Rule-20.7 */
#endif

    *p_data = p_instance_ctrl->p_reg->CADC00UDIR;                             /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Start calibration.
 *
 * Implements @ref adc_api_t::calibrate.
 *
 * @param[in,out] p_ctrl      Pointer to CADC control block.
 * @param[in]     p_extend    Unused extension pointer.
 *
 * @retval FSP_SUCCESS                 Calibration started.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            Unit is not open.
 * @retval FSP_ERR_IN_USE              Conversion or calibration is already active.
 **********************************************************************************************************************/
fsp_err_t R_CADC_Calibrate (adc_ctrl_t * const p_ctrl, void const * p_extend) /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    cadc_instance_ctrl_t * p_instance_ctrl = (cadc_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Rule-11.5, Rule-8.13 */

    FSP_PARAMETER_NOT_USED(p_extend);

#if (CADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                                       /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(CADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);                  /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(0U == p_instance_ctrl->p_reg->CADC00ADSR_b.CADC00ADACT, FSP_ERR_IN_USE);  /* PRQA S 0662, 3432 # Dir-1.1,  Rule-1.2, Rule-20.7 */
    FSP_ERROR_RETURN(0U == p_instance_ctrl->p_reg->CADC00ADSR_b.CADC00CLBACT, FSP_ERR_IN_USE); /* PRQA S 0662, 3432 # Dir-1.1,  Rule-1.2, Rule-20.7 */
#endif

    p_instance_ctrl->p_reg->CADC00CLBSTCR = R_CADC00_CADC00CLBSTCR_CADC00CLBST_Msk;            /* PRQA S 0662, 1257 # Dir-1.1,  Rule-1.2, Rule-10.3 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief OffsetSet is not supported by this CADC implementation.
 *
 * @param[in,out] p_ctrl    Pointer to CADC control block.
 * @param[in]     reg_id    Channel identifier.
 * @param[in]     offset    Requested offset value.
 *
 * @retval FSP_ERR_UNSUPPORTED            Function not supported.
 **********************************************************************************************************************/
fsp_err_t R_CADC_OffsetSet (adc_ctrl_t * const p_ctrl, adc_channel_t const reg_id, int32_t const offset) /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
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
 * @param[in,out] p_ctrl              Pointer to CADC control block.
 * @param[in]     p_callback          User callback function.
 * @param[in]     p_context           User context passed back during callback.
 * @param[in,out] p_callback_memory   Optional memory for callback arguments.
 *
 * @retval FSP_SUCCESS                  Callback updated successfully.
 * @retval FSP_ERR_ASSERTION            p_ctrl or p_callback is NULL.
 * @retval FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_CADC_CallbackSet (adc_ctrl_t * const          p_ctrl,                             /* PRQA S 1505 # Rule-8.7 */
                              void (                    * p_callback)(adc_callback_args_t *), /* PRQA S 1336 # Rule-8.2 */
                              void * const                p_context,                          /* PRQA S 3673 # Rule-8.13 */
                              adc_callback_args_t * const p_callback_memory)
{
    cadc_instance_ctrl_t * p_instance_ctrl = (cadc_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316 # Rule-11.5 */

#if (CADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                                      /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_callback);                                                           /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(CADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);                 /* PRQA S 3432 # Rule-20.7 */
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
 * @param[in,out] p_ctrl        Pointer to CADC control block.
 * @param[out]    p_adc_info    Pointer to transfer information output.
 *
 * @retval FSP_SUCCESS              Information stored successfully.
 * @retval FSP_ERR_ASSERTION        p_ctrl or p_adc_info is NULL.
 * @retval FSP_ERR_NOT_OPEN         Unit is not open.
 **********************************************************************************************************************/
fsp_err_t R_CADC_InfoGet (adc_ctrl_t * const p_ctrl, adc_info_t * const p_adc_info) /* PRQA S 3673, 1505 # Rule-8.13, Rule-8.7 */
{
    cadc_instance_ctrl_t  * p_instance_ctrl = (cadc_instance_ctrl_t *) p_ctrl;      /* PRQA S 0316, 3678 # Rule-11.5, Rule-8.13 */
    cadc_scan_cfg_t const * p_scan_cfg      = NULL;

#if (CADC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(NULL != p_instance_ctrl);                                            /* PRQA S 3432 # Rule-20.7 */
    FSP_ASSERT(NULL != p_adc_info);                                                 /* PRQA S 3432 # Rule-20.7 */
    FSP_ERROR_RETURN(CADC_OPEN == p_instance_ctrl->opened, FSP_ERR_NOT_OPEN);       /* PRQA S 3432 # Rule-20.7 */
#endif

    p_scan_cfg = p_instance_ctrl->p_scan_cfg;

    if (NULL != p_scan_cfg)
    {
        p_adc_info->p_address[0] = &p_instance_ctrl->p_reg->CADC00DIR[p_scan_cfg->start_vc_ptr];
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
 * @} (end addtogroup CADC)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Get unit register pointer.
 **********************************************************************************************************************/
static void r_cadc_unit_register_get (R_CADC00_Type ** pp_reg)
{
    *pp_reg = R_CADC00;                                                                    /* PRQA S 0306 # Rule-11.4 */
}

/*******************************************************************************************************************//**
 * @brief Force stop conversion and calibration if active.
 *
 * @param[in,out] p_instance_ctrl   Pointer to CADC instance control block.
 **********************************************************************************************************************/
static void r_cadc_force_stop (cadc_instance_ctrl_t * const p_instance_ctrl)               /* PRQA S 3673 # Rule-8.13 */
{
    if (0U != p_instance_ctrl->p_reg->CADC00ADSR_b.CADC00ADACT)                            /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    {
        p_instance_ctrl->p_reg->CADC00ADENDCR = R_CADC00_CADC00ADENDCR_CADC00ADEND_Msk;    /* PRQA S 0662, 1257 # Dir-1.1,  Rule-1.2, Rule-10.3 */
        FSP_HARDWARE_REGISTER_WAIT(p_instance_ctrl->p_reg->CADC00ADSR_b.CADC00ADACT, 0U);  /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    }

    if (0U != p_instance_ctrl->p_reg->CADC00ADSR_b.CADC00CLBACT)                           /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    {
        p_instance_ctrl->p_reg->CADC00CLBEDCR = R_CADC00_CADC00CLBEDCR_CADCCLBEND_Msk;     /* PRQA S 0662, 1257 # Dir-1.1,  Rule-1.2, Rule-10.3 */
        FSP_HARDWARE_REGISTER_WAIT(p_instance_ctrl->p_reg->CADC00ADSR_b.CADC00CLBACT, 0U); /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    }
}

/*******************************************************************************************************************//**
 * @brief Clear all unit registers to their default (reset) values.
 *
 * @param[in,out] p_instance_ctrl   Pointer to CADC instance control block.
 **********************************************************************************************************************/
static void r_cadc_registers_clear (cadc_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Rule-8.13 */
{
    /* Clear all virtual channel configuration. */
    for (uint32_t channel = 0U; channel < CADC_NUMBER_OF_VIRTUAL_CHANNEL; channel++)
    {
        p_instance_ctrl->p_reg->CADC00VCR[channel].VCR = 0U;   /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    }

    /* Clear unit-specific registers. */
    p_instance_ctrl->p_reg->CADC00UCR    = 0U;                 /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_instance_ctrl->p_reg->CADC00ADTCR  = 0U;                 /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_instance_ctrl->p_reg->CADC00SFTCR  = 0U;                 /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_instance_ctrl->p_reg->CADC00TDLVR  = 0U;                 /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_instance_ctrl->p_reg->CADC00VCPTRR = 0U;                 /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    p_instance_ctrl->p_reg->CADC00ECR    = CADC_ECR_CLEAR_ALL; /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    /* Clear upper/lower limit table registers. */
    for (uint32_t i = 0U; i < CADC_UPPER_LOWER_LIMIT_TABLE_ENTRIES; i++)
    {
        p_instance_ctrl->p_reg->CADC00ULTBR[i].ULTBR = 0U; /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    }
}

/*******************************************************************************************************************//**
 * @brief Enable configured CADC interrupts.
 *
 * @param[in,out] p_instance_ctrl   Pointer to CADC instance control block.
 **********************************************************************************************************************/
static void r_cadc_interrupts_enable (cadc_instance_ctrl_t * const p_instance_ctrl)
{
    cadc_extended_cfg_t const * p_extend = (cadc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Rule-11.5 */

    if (FSP_INVALID_VECTOR != p_extend->int_cfg.error_irq)
    {
        R_BSP_IrqCfgEnable(p_extend->int_cfg.error_irq, p_extend->int_cfg.error_ipl, p_instance_ctrl);
    }
}

/*******************************************************************************************************************//**
 * @brief Disable configured CADC interrupts.
 *
 * @param[in,out] p_instance_ctrl   Pointer to CADC instance control block.
 **********************************************************************************************************************/
static void r_cadc_interrupts_disable (cadc_instance_ctrl_t * const p_instance_ctrl)                       /* PRQA S 3673 # Rule-8.13 */
{
    cadc_extended_cfg_t const * p_extend = (cadc_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Rule-11.5 */

    if (FSP_INVALID_VECTOR != p_extend->int_cfg.error_irq)
    {
        R_BSP_IrqDisable(p_extend->int_cfg.error_irq);
        R_FSP_IsrContextSet(p_extend->int_cfg.error_irq, NULL);
    }
}

/*******************************************************************************************************************//**
 * @brief Call user callback.
 *
 * @param[in,out] p_ctrl   Pointer to CADC instance control block.
 * @param[in]     p_args   Pointer to callback arguments.
 **********************************************************************************************************************/
__STATIC_INLINE void r_cadc_call_callback (cadc_instance_ctrl_t * const p_ctrl, adc_callback_args_t * const p_args) /* PRQA S 3673 # Rule-8.13 */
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
 * This function handles ID error interrupt for CADC.
 *
 * @param[in] p_instance_ctrl     Pointer to CADC instance control block.
 * @param[in] channel             Virtual channel number in which the ID error was detected.
 **********************************************************************************************************************/
__STATIC_INLINE void r_cadc_id_error_handle (cadc_instance_ctrl_t * const p_instance_ctrl, adc_channel_t channel)
{
    adc_callback_args_t args = {0U};

    args.event      = ADC_EVENT_ID_ERROR;
    args.channel    = channel;
    args.group_mask = (adc_group_mask_t) CADC_CALLBACK_ARGS_GROUP_MASK_NOT_USE; /* PRQA S 4342 # Rule-10.5 */
    args.p_context  = (void *) p_instance_ctrl->p_context;                      /* PRQA S 0311 # Rule-11.8 */

    /* Call user callback function to notify an ID error had occurred. */
    r_cadc_call_callback(p_instance_ctrl, &args);
}

/*******************************************************************************************************************//**
 * This function handles overwrite error interrupt for CADC.
 *
 * @param[in] p_instance_ctrl     Pointer to CADC instance control block.
 **********************************************************************************************************************/
__STATIC_INLINE void r_cadc_overwrite_error_handle (cadc_instance_ctrl_t * const p_instance_ctrl)
{
    adc_callback_args_t args = {0U};

    args.event      = ADC_EVENT_OVERWRITE_ERROR;
    args.channel    = (adc_channel_t) CADC_CALLBACK_ARGS_CHANNEL_NOT_USE;       /* PRQA S 4342 # Rule-10.5 */
    args.group_mask = (adc_group_mask_t) CADC_CALLBACK_ARGS_GROUP_MASK_NOT_USE; /* PRQA S 4342 # Rule-10.5 */
    args.p_context  = (void *) p_instance_ctrl->p_context;                      /* PRQA S 0311 # Rule-11.8 */

    /* Call user callback function to notify an overwrite error had occurred. */
    r_cadc_call_callback(p_instance_ctrl, &args);
}

/*******************************************************************************************************************//**
 * This function handles upper/lower limit error interrupt for CADC.
 *
 * @param[in] p_instance_ctrl     Pointer to CADC instance control block.
 **********************************************************************************************************************/
__STATIC_INLINE void r_cadc_upper_lower_error_handle (cadc_instance_ctrl_t * const p_instance_ctrl)
{
    R_CADC00_Type     * p_reg = p_instance_ctrl->p_reg; /* PRQA S 3678 # Rule-8.13 */
    adc_callback_args_t args  = {0U};

    /* Get the channel in which upper/lower limit error occurred. */
    args.event      = ADC_EVENT_UPPER_LOWER_LIMIT_ERROR;
    args.channel    = (adc_channel_t) p_reg->CADC00UDPTRR_b.CADC00UDPTR;        /* PRQA S 0662, 4342 # Dir-1.1,  Rule-1.2, Rule-10.5 */
    args.group_mask = (adc_group_mask_t) CADC_CALLBACK_ARGS_GROUP_MASK_NOT_USE; /* PRQA S 4342 # Rule-10.5 */
    args.p_context  = (void *) p_instance_ctrl->p_context;                      /* PRQA S 0311 # Rule-11.8 */

    /* Call user callback function to notify an upper/lower limit error had occurred. */
    r_cadc_call_callback(p_instance_ctrl, &args);
}

/***********************************************************************************************************************
 * Interrupt Service Routines
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief CADC error ISR.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void cadc_error_isr (void) /* PRQA S 1503 # Rule-2.1 */
{
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    R_BSP_IrqStatusClear(irq);

    cadc_instance_ctrl_t * p_instance_ctrl = (cadc_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Rule-11.5 */

    /* CADCnER is a 32-bit register (PE=bit15, OWE=bit23, LLE=bit30, ULE=bit31), so the status
     * must be held in a 32-bit variable. Using a narrower type would truncate every error bit. */
    uint32_t error_status = p_instance_ctrl->p_reg->CADC00ER;                                   /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

    /*
     * Parity error is a hardware safety notification path. On RH850 devices this
     * condition is normally notified to ECM according to the safety configuration.
     * The CADC driver does not dispatch a software ADC callback for parity error
     * because it is not handled as a normal conversion error event.
     */
    if (0U != (error_status & R_CADC00_CADC00ER_CADC00PE_Msk))
    {
        /* No software callback. Error flag is cleared below through CADCnECR. */
    }

    if ((0U != p_instance_ctrl->p_reg->CADC00SFTCR_b.CADC00OWEIE) && /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
        (0U != (error_status & R_CADC00_CADC00ER_CADC00OWE_Msk)))
    {
        r_cadc_overwrite_error_handle(p_instance_ctrl);
    }

    /*
     * CADCnER does not contain an ID-error bit. The ID error is reported per unit in
     * CADCnUDIR.UIDEF (0 = error present) together with the channel in CADCnCHNUM.
     * Only inspect UDIR when the ID error interrupt is enabled, because reading UDIR clears
     * CADCnWFLG (and the corresponding CADCnDIRj data when CADCnRDCLRE = 1).
     */
    if (0U != p_instance_ctrl->p_reg->CADC00SFTCR_b.CADC00IDEIE)                              /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
    {
        cadc_udir_data_t udir;                                                                /* PRQA S 0759 # Rule-19.2 */
        udir.udir = p_instance_ctrl->p_reg->CADC00UDIR;                                       /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */

        if (0U == udir.udir_b.id_error)
        {
            r_cadc_id_error_handle(p_instance_ctrl, (adc_channel_t) udir.udir_b.channel_num); /* PRQA S 4342 # Rule-10.5 */
        }
    }

    if (0U != (error_status & (R_CADC00_CADC00ER_CADC00LLE_Msk | R_CADC00_CADC00ER_CADC00ULE_Msk)))
    {
        r_cadc_upper_lower_error_handle(p_instance_ctrl);
    }

    p_instance_ctrl->p_reg->CADC00ECR = CADC_ECR_CLEAR_ALL; /* PRQA S 0662 # Dir-1.1,  Rule-1.2 */
}
