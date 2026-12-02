/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_dsmif.h" /* PRQA S 0380 */
#include "r_adc_api.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "DSMIF" in ASCII, used to determine if channel is open */
#define DSMIF_OPEN                 (0x44534D49U)

#define DSMIF_MAX_NUM_UNITS        (2U) /* PRQA S 1534 # Advisory R-2.5 */
#define DSMIF_VALID_UNIT_MASK      (0x03U) /* PRQA S 1534 # Advisory R-2.5 */

#define DSMIF_DATA_CHANNEL_MASK    (0x03U)
#define DSMIF_DATA_TYPE_MASK       (0x0CU)
#define DSMIF_DATA_TYPE_SHIFT      (0x2U)

#define DSMIF_CHANNEL_MASK_ALL     (0x03U)
#define DSMIF_CHANNEL0_MASK        (1U << 0U)
#define DSMIF_CHANNEL1_MASK        (1U << 1U)

#define DSMIF_TIMEOUT              (1000000U)

#define DSMIF_AIR_BASE             (0xFFCB2500U)
#define DSMIF_AIR_ISELR1           (*(volatile uint32_t *) (DSMIF_AIR_BASE + 0x0004U))
#define DSMIF_AIR_OFFSET           (0xF7800000U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
#if DSMIF_CFG_PARAM_CHECKING_ENABLE

static fsp_err_t r_dsmif_open_param_check(dsmif_instance_ctrl_t const * const p_instance_ctrl, adc_cfg_t const * const p_cfg);

#endif

static fsp_err_t r_dsmif_start(dsmif_instance_ctrl_t const * const p_instance_ctrl);
static fsp_err_t r_dsmif_stop(dsmif_instance_ctrl_t * const p_instance_ctrl);

static fsp_err_t r_dsmif_read(dsmif_instance_ctrl_t const * const p_instance_ctrl,
                              adc_channel_t const           reg_id,
                              uint16_t                    * p_data);
static void r_dsmif_irq_enable(dsmif_instance_ctrl_t * const       p_instance_ctrl,
                               dsmif_interrupt_cfg_t const * const p_irq_cfg);
static void r_dsmif_irq_disable(dsmif_interrupt_cfg_t const * const p_irq_cfg);

static void r_dsmif_call_callback(dsmif_instance_ctrl_t const * p_instance_ctrl, adc_event_t event, adc_channel_t channel);

static uint32_t r_dsmif_channel_state_mask_get(uint32_t channel_mask);
static fsp_err_t r_dsmif_wait_channel_stopped(dsmif_instance_ctrl_t const * const p_instance_ctrl, uint32_t channel_mask);

#if DSMIF_CFG_FILTER_SUPPORT
static fsp_err_t r_dsmif_wait_filter_stopped(dsmif_instance_ctrl_t const * const p_instance_ctrl, uint32_t channel);

#endif

/* PRQA S 3449, 3451 ++ */
BSP_INTERRUPT_ATTRIBUTE void dsmif_err_isr(void);
BSP_INTERRUPT_ATTRIBUTE void dsmif_update_isr(void);
/* PRQA S 3449, 3451 -- */

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/
/* PRQA S 3635 ++ # Advisory R-17.2 */

/** DMAC implementation of transfer API. */
const adc_api_t g_adc_on_dsmif = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open           = R_DSMIF_Open,
    .scanCfg        = R_DSMIF_ScanCfg,
    .scanStart      = R_DSMIF_ScanStart,
    .scanGroupStart = R_DSMIF_ScanGroupStart,
    .scanStop       = R_DSMIF_ScanStop,
    .scanStatusGet  = R_DSMIF_ScanStatusGet,
    .read           = R_DSMIF_Read,
    .read32         = R_DSMIF_Read32,
    .calibrate      = R_DSMIF_Calibrate,
    .offsetSet      = R_DSMIF_OffsetSet,
    .callbackSet    = R_DSMIF_CallbackSet,
    .close          = R_DSMIF_Close,
    .infoGet        = R_DSMIF_InfoGet,
};
/* PRQA S 3635 -- */
/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup DSMIF
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Applies power to the DSMIF and initializes the hardware based on the user configuration.
 * As part of this initialization, set interrupts, set DSMIF error interrupt registers, etc.
 *
 * @retval  FSP_SUCCESS                 Configuration successful.
 * @retval  FSP_ERR_ASSERTION           An input pointer is NULL or an input parameter is invalid.
 * @retval  FSP_ERR_ALREADY_OPEN        Control block is already open.
 * @retval  FSP_ERR_IP_UNIT_NOT_PRESENT The Unit requested in the p_cfg parameter is not available on this device.
 **********************************************************************************************************************/
fsp_err_t R_DSMIF_Open (adc_ctrl_t * p_ctrl, adc_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    dsmif_instance_ctrl_t      * p_instance_ctrl = (dsmif_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if DSMIF_CFG_PARAM_CHECKING_ENABLE
    err = r_dsmif_open_param_check(p_instance_ctrl, p_cfg);
    FSP_ERROR_RETURN((FSP_SUCCESS == err), (err)); /* PRQA S 3432 */
#endif

    dsmif_extended_cfg_t const * p_extend        = (dsmif_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Set all p_instance_ctrl fields prior to using it in any functions. */
    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;

    /* Calculate the register base address. */
    uint32_t address_offset = ((uint32_t) R_DSMIF1 - (uint32_t) R_DSMIF0); /* PRQA S 0306, 0329 # Advisory R-11.4 */
    p_instance_ctrl->p_reg = (R_DSMIF0_Type *) ((uint32_t) R_DSMIF0 + address_offset * p_cfg->unit); /* PRQA S 0306, 0329, 3395 # Advisory R-11.4,  Advisory R-12.1 */

    /* If module standby is not handled by generated BSP/startup code, release module stop here.
       AIR/ABFG standby release and route configuration must be handled by BSP/generated code or application example.
       Keep comparator interrupt disabled during initial configuration. */

    p_instance_ctrl->p_reg->DSMIFnCIMK = p_extend->com_int_mask.comint; /* PRQA S 0662 */
    p_instance_ctrl->p_reg->DSMIFnCERM = p_extend->com_error_mask.comint; /* PRQA S 0662 */
    p_instance_ctrl->p_reg->DSMIFnCIEN = p_extend->com_int.comint; /* PRQA S 0662 */

    p_instance_ctrl->p_reg->DSMIFnCCFG = p_extend->com_cfg.comcfg; /* PRQA S 0662 */
    p_instance_ctrl->p_reg->DSMIFnCMON = p_extend->compare_monitor; /* PRQA S 0662 */

    /* Register settings for each channel */
    /* PRQA S 1710 ++ # Advisory D-4.5 */
    for (uint32_t ch = 0U; ch < DSMIF_MAX_NUM_CHANNELS; ch++)
    {
        if (p_extend->p_channel_cfgs[ch] != NULL)
        {
            /* Get the channel register struct for this channel. */
            __IOM R_DSMIF0_DSMIFnDSCMCCRCH_Type * p_channel_reg = &p_instance_ctrl->p_reg->DSMIFnDSCMCCRCH[ch];

            /* Get the channel configuration for this channel. */
            dsmif_channel_cfg_t const   * p_channel_cfg = p_extend->p_channel_cfgs[ch];
            dsmif_clock_cfg_t const     * p_clock_cfg   = &p_channel_cfg->clock_cfg;
            dsmif_filter_cfg_t const    * p_filter_cfg  = &p_channel_cfg->filter_cfg;
            dsmif_interrupt_cfg_t const * p_irq_cfg     = &p_channel_cfg->irq_cfg;

#if DSMIF_CFG_ERROR_DETECTION_SUPPORT
            dsmif_error_detection_cfg_t const * p_error_detection_cfg = &p_channel_cfg->error_detection_cfg;

            dsmif_filter_cfg_t const * p_overcurrent_filter_cfg = &p_error_detection_cfg->overcurrent_filter_cfg;
#endif

#if DSMIF_CFG_FILTER_SUPPORT
            __IOM R_DSMIF0_DSMIFnFER_Type * p_filter_reg = &p_instance_ctrl->p_reg->DSMIFnFER[ch];

            dsmif_cfg_t const * p_dsmop_filter_cfg = &p_channel_cfg->dsmop_filter_cfg;

            dsmif_filter_channel_t const * p_filter_channel = &p_channel_cfg->filter_channel;
#endif

#if DSMIF_CFG_ERROR_DETECTION_SUPPORT

            /* The error configuration is already per-channel; use its first threshold pair. */
            p_channel_reg->DSOCLTRCH = p_error_detection_cfg->overcurrent_lower_limit[0]; /* PRQA S 0662 */
            p_channel_reg->DSOCHTRCH = p_error_detection_cfg->overcurrent_upper_limit[0]; /* PRQA S 0662 */

            /* Keep overcurrent detection disabled during Open. Enable after channel start/settling. */
            p_channel_reg->DSODCRCH = 0U; /* PRQA S 0662 */
#endif

            /* Set channel clock settings. */
            p_channel_reg->DSCMCCRCH = /* PRQA S 0662 */
                (((uint32_t) p_clock_cfg->direction << R_DSMIF0_DSMIFnDSCMCCRCH_DSCMCCRCH_CKDIR_Pos) |
                 ((uint32_t) p_clock_cfg->edge << R_DSMIF0_DSMIFnDSCMCCRCH_DSCMCCRCH_SEDGE_Pos) |
                 ((uint32_t) p_clock_cfg->divider << R_DSMIF0_DSMIFnDSCMCCRCH_DSCMCCRCH_CKDIV_Pos));

            /* Set Current Measurement Filter settings. */
            p_channel_reg->DSCMFCRCH = /* PRQA S 0662 */
                (((uint32_t) p_filter_cfg->filter_order << R_DSMIF0_DSMIFnDSCMCCRCH_DSCMFCRCH_CMSINC_Pos) |
                 ((uint32_t) p_filter_cfg->decimation_count << R_DSMIF0_DSMIFnDSCMCCRCH_DSCMFCRCH_CMDEC_Pos) |
                 ((uint32_t) p_filter_cfg->data_shift << R_DSMIF0_DSMIFnDSCMCCRCH_DSCMFCRCH_CMSH_Pos));

#if DSMIF_CFG_ERROR_DETECTION_SUPPORT

            /* Set Overcurrent Measurement Filter settings. */
            p_channel_reg->DSOCFCRCH = /* PRQA S 0662 */
                (((uint32_t) p_overcurrent_filter_cfg->filter_order << R_DSMIF0_DSMIFnDSCMCCRCH_DSOCFCRCH_OCSINC_Pos) |
                 ((uint32_t) p_overcurrent_filter_cfg->decimation_count <<
                    R_DSMIF0_DSMIFnDSCMCCRCH_DSOCFCRCH_OCDEC_Pos) |
                 ((uint32_t) p_overcurrent_filter_cfg->data_shift << R_DSMIF0_DSMIFnDSCMCCRCH_DSOCFCRCH_OCSH_Pos));
#endif

#if DSMIF_CFG_FILTER_SUPPORT

            /*
             DSMOP CFG/IOF should be configured while DSMIF is stopped.
             Do not wait FER.STS here without timeout.
             Set DSMOP config register channel. */

            uint32_t cfg =
                (((uint32_t) p_dsmop_filter_cfg->extended_sampling_mode << R_DSMIF0_DSMIFnFER_CFG_SMPMD_Pos) |
                 ((uint32_t) p_dsmop_filter_cfg->input_version_mode << R_DSMIF0_DSMIFnFER_CFG_INV_Pos) |
                 ((uint32_t) p_dsmop_filter_cfg->port_sel << R_DSMIF0_DSMIFnFER_CFG_PS_Pos) |
                 ((uint32_t) p_dsmop_filter_cfg->filter_1_decimation << R_DSMIF0_DSMIFnFER_CFG_F1D_Pos) |
                 ((uint32_t) p_dsmop_filter_cfg->filter_0_decimation << R_DSMIF0_DSMIFnFER_CFG_F0D_Pos) |
                 ((uint32_t) p_dsmop_filter_cfg->request_output_sel << R_DSMIF0_DSMIFnFER_CFG_RSEL_Pos) |
                 ((uint32_t) p_dsmop_filter_cfg->filter_1_bypass << R_DSMIF0_DSMIFnFER_CFG_F1B_Pos) |
                 ((uint32_t) p_dsmop_filter_cfg->test_data_injection << R_DSMIF0_DSMIFnFER_CFG_TST_Pos) |
                 ((uint32_t) p_dsmop_filter_cfg->filter_0_bypass << R_DSMIF0_DSMIFnFER_CFG_F0B_Pos));

            p_filter_reg->CFG = cfg; /* PRQA S 0662 */

            p_filter_reg->IOF = /* PRQA S 0662 */
                ((uint32_t) p_filter_channel->input_offset << R_DSMIF0_DSMIFnFER_IOF_OFF_Pos);

            /* Enable/disable post filter according to configuration. */
            p_filter_reg->FER = /* PRQA S 0662 */
                ((uint32_t) p_filter_channel->filen << R_DSMIF0_DSMIFnFER_FER_EN_Pos);

            /* Configuration DFE */
            p_filter_reg->TAG = /* PRQA S 0662 */
                ((uint32_t) p_filter_channel->dfetag << R_DSMIF0_DSMIFnFER_TAG_DFTAG_Pos);
#endif

            /* Enable configured channel interrupts. */
            r_dsmif_irq_enable(p_instance_ctrl, p_irq_cfg);
        }
    }
    /* PRQA S 1710 -- */

    /* Access register value */
    DSMIF_AIR_ISELR1 = DSMIF_AIR_OFFSET; /* PRQA S 0303 # Advisory R-11.4 */ /* PRQA S 1840 */

    /* Clear state flags before opening. */
    p_instance_ctrl->p_reg->DSMIFnDSCSCR  = DSMIF_CHANNEL_MASK_ALL; /* PRQA S 0662 */
    p_instance_ctrl->p_reg->DSMIFnDSCESCR = p_instance_ctrl->p_reg->DSMIFnDSCESR; /* PRQA S 0662 */

    /* Clear comparator status. */
    p_instance_ctrl->p_reg->DSMIFnCIST    = 0U; /* PRQA S 0662 */

    /* Mark driver as open by initializing it to "DSMI" - its ASCII equivalent. */
    p_instance_ctrl->open = DSMIF_OPEN; /* PRQA S 1257 */

    return err;
}

/*******************************************************************************************************************//**
 * @ref adc_api_t::scanCfg is not supported on DSMIF.
 *
 * @retval  FSP_ERR_UNSUPPORTED        This function is not supported by the DSMIF instance.
 **********************************************************************************************************************/
fsp_err_t R_DSMIF_ScanCfg (adc_ctrl_t * p_ctrl, void const * const p_extend) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED((p_ctrl));
    FSP_PARAMETER_NOT_USED((p_extend));

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Starts all configured DSMIF channels
 *
 * @note After executing R_DSMIF_ScanStart, it is necessary to wait until the filter result is output stably.
 *
 * @retval  FSP_SUCCESS                Scan started or hardware triggers enabled successfully.
 * @retval  FSP_ERR_ASSERTION          An input pointer was NULL.
 * @retval  FSP_ERR_NOT_OPEN           Instance control block is not open.
 * @retval  FSP_ERR_INVALID_STATE      State not valid
 **********************************************************************************************************************/
fsp_err_t R_DSMIF_ScanStart (adc_ctrl_t * p_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    dsmif_instance_ctrl_t * p_instance_ctrl = (dsmif_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if DSMIF_CFG_PARAM_CHECKING_ENABLE

    /* Verify the pointers are not NULL and ensure the DSMIF unit is already open. */
    FSP_ASSERT((NULL != p_instance_ctrl)); /* PRQA S 3432 */
    FSP_ERROR_RETURN((DSMIF_OPEN == p_instance_ctrl->open), (FSP_ERR_NOT_OPEN)); /* PRQA S 3432 */
#endif

    /* Propagate the actual start result to the caller. */
    return r_dsmif_start(p_instance_ctrl);

}

/*******************************************************************************************************************//**
 * @ref adc_api_t::scanGroupStart is not supported on DSMIF.
 *
 * @retval  FSP_ERR_UNSUPPORTED        This function is not supported by the DSMIF instance.
 **********************************************************************************************************************/
fsp_err_t R_DSMIF_ScanGroupStart (adc_ctrl_t * p_ctrl, adc_group_mask_t group_mask) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED((p_ctrl));
    FSP_PARAMETER_NOT_USED((group_mask)); /* PRQA S 1505 # Advisory R-8.7 */

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup DSMIF)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/
#if DSMIF_CFG_PARAM_CHECKING_ENABLE

/*******************************************************************************************************************//**
 * Validates the input parameters to open().
 *
 * @param[in]  p_instance_ctrl  Pointer to instance control block
 * @param[in]  p_cfg   Pointer to configuration structure
 *
 * @retval  FSP_SUCCESS                 No invalid configurations identified.
 * @retval  FSP_ERR_ALREADY_OPEN        Control block is already open.
 * @retval  FSP_ERR_ASSERTION           An input pointer is NULL or an input parameter is invalid.
 * @retval  FSP_ERR_IP_UNIT_NOT_PRESENT The Unit requested in the p_cfg parameter is not available on this device.
 **********************************************************************************************************************/
static fsp_err_t r_dsmif_open_param_check (dsmif_instance_ctrl_t const * const p_instance_ctrl, adc_cfg_t const * const p_cfg)
{
    FSP_ASSERT((NULL != p_instance_ctrl)); /* PRQA S 3432 */
    FSP_ASSERT((NULL != p_cfg)); /* PRQA S 3432 */
    FSP_ASSERT((NULL != p_cfg->p_extend)); /* PRQA S 3432 */

    FSP_ERROR_RETURN(DSMIF_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN); /* PRQA S 3432 */

    FSP_ERROR_RETURN(p_cfg->unit < DSMIF_MAX_NUM_UNITS, FSP_ERR_IP_UNIT_NOT_PRESENT); /* PRQA S 3432 */
    FSP_ERROR_RETURN(0U != ((1U << p_cfg->unit) & DSMIF_VALID_UNIT_MASK), FSP_ERR_IP_UNIT_NOT_PRESENT); /* PRQA S 3432 */

    dsmif_extended_cfg_t const * p_extend = (dsmif_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ASSERT((0U != p_extend->channel_mask) && (0U == (p_extend->channel_mask & ~DSMIF_CHANNEL_MASK_ALL))); /* PRQA S 3432 */

    /* If a channel interrupt is enabled, then a callback must be provided. */
    for (uint32_t i = 0; i < DSMIF_MAX_NUM_CHANNELS; i++) /* PRQA S 1710 EOF # Advisory D-4.5 */
    {
        if ((NULL != p_extend->p_channel_cfgs[i]) &&
            ((p_extend->p_channel_cfgs[i]->irq_cfg.data_update_irq >= 0) || /* PRQA S 1880 */
            (p_extend->p_channel_cfgs[i]->irq_cfg.error_irq >= 0))) /* PRQA S 1880 */
        {
            FSP_ASSERT(p_cfg->p_callback != NULL); /* PRQA S 3432 */
            break;
        }
    }

    return FSP_SUCCESS;

}

#endif

/*******************************************************************************************************************//**
 * Start DSMIF conversion on all configured channels.
 *
 * @param[in]  p_instance_ctrl               Pointer to instance control block
 * @retval     FSP_SUCCESS                   Start DSMIF conversion successfully.
 * @retval     FSP_ERR_INVALID_STATE         State not valid to start DSMIF conversion.
 * @retval     FSP_ERR_NOT_OPEN              Instance control block is not open.
 * @retval     FSP_ERR_ASSERTION             An input pointer was NULL.
 **********************************************************************************************************************/
static fsp_err_t r_dsmif_start (dsmif_instance_ctrl_t const * const p_instance_ctrl)
{
    dsmif_extended_cfg_t const * p_extend = (dsmif_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t channel_mask = p_extend->channel_mask;
    uint32_t state_mask   = r_dsmif_channel_state_mask_get(channel_mask); /* PRQA S 3205 # Advisory R-2.3 */
    FSP_PARAMETER_NOT_USED(state_mask);

#if DSMIF_CFG_PARAM_CHECKING_ENABLE

    /* Verify the pointers are not NULL and ensure the DSMIF unit is already open. */
    FSP_ASSERT(NULL != p_instance_ctrl); /* PRQA S 3432 */
    FSP_ERROR_RETURN(DSMIF_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432 */
    FSP_ERROR_RETURN(0U == (p_instance_ctrl->p_reg->DSMIFnDSCSSR & state_mask), FSP_ERR_INVALID_STATE); /* PRQA S 0662 */ /* PRQA S 3432 */
#endif

    /* Start all configured channels simultaneously. */
    p_instance_ctrl->p_reg->DSMIFnDSCSTRTR = p_extend->channel_mask; /* PRQA S 0662 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Returns the status of a scan started by software.
 *
 * @retval  FSP_SUCCESS                No software scan is in progress.
 * @retval  FSP_ERR_ASSERTION          An input pointer was NULL.
 * @retval  FSP_ERR_NOT_OPEN           Instance control block is not open.
 **********************************************************************************************************************/
fsp_err_t R_DSMIF_ScanStatusGet (adc_ctrl_t * p_ctrl, adc_status_t * p_status) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    dsmif_instance_ctrl_t * p_instance_ctrl = (dsmif_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if DSMIF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl); /* PRQA S 3432 */
    FSP_ASSERT(NULL != p_status); /* PRQA S 3432 */
    FSP_ERROR_RETURN(DSMIF_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432 */
#endif

    dsmif_extended_cfg_t const * p_extend =
        (dsmif_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t state_mask = r_dsmif_channel_state_mask_get(p_extend->channel_mask); /* PRQA S 0662 */

    if (0U == (p_instance_ctrl->p_reg->DSMIFnDSCSSR & state_mask)) /* PRQA S 0662 */
    {
        p_status->state = ADC_STATE_IDLE;
    }
    else
    {
        p_status->state = ADC_STATE_SCAN_IN_PROGRESS;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reads the most recent result from a channel.
 *
 * @retval  FSP_SUCCESS                Result in p_data.
 * @retval  FSP_ERR_ASSERTION          An input pointer was NULL or an input parameter was invalid.
 * @retval  FSP_ERR_NOT_OPEN           Instance control block is not open.
 * @retval  FSP_ERR_UNSUPPORTED        Unsupport read data
 **********************************************************************************************************************/
fsp_err_t R_DSMIF_Read (adc_ctrl_t * p_ctrl, adc_channel_t const reg_id, uint16_t * const p_data) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
#if DSMIF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_data != NULL); /* PRQA S 3432 */
#endif

    return r_dsmif_read(p_ctrl, reg_id, p_data); /* PRQA S 0317 # Advisory R-11.5 */
}

/*******************************************************************************************************************//**
 * Reads the most recent conversion result from a single channel into a 32-bit result.
 *
 * @retval  FSP_SUCCESS                Result in p_data.
 * @retval  FSP_ERR_ASSERTION          An input pointer was NULL or an input parameter was invalid.
 * @retval  FSP_ERR_NOT_OPEN           Instance control block is not open.
 * @retval  FSP_ERR_UNSUPPORTED        Unsupport read data
 **********************************************************************************************************************/
fsp_err_t R_DSMIF_Read32 (adc_ctrl_t * p_ctrl, adc_channel_t const reg_id, uint32_t * const p_data) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
#if DSMIF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_data != NULL); /* PRQA S 3432 */
#endif
    uint16_t  data16 = 0;
    fsp_err_t err    = r_dsmif_read(p_ctrl, reg_id, &data16); /* PRQA S 0317 # Advisory R-11.5 */
    if (FSP_SUCCESS == err)
    {
        dsmif_instance_ctrl_t * const p_instance_ctrl = (dsmif_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
        if (ADC_ALIGNMENT_LEFT == p_instance_ctrl->p_cfg->alignment)
        {
            *p_data = (uint32_t) data16 << 16U;
        }
        else
        {
            *p_data = data16;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @ref adc_api_t::calibrate is not supported on DSMIF.
 *
 * @retval  FSP_ERR_UNSUPPORTED        This function is not supported by the DSMIF instance.
 **********************************************************************************************************************/
fsp_err_t R_DSMIF_Calibrate (adc_ctrl_t * p_ctrl, void const * p_extend) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_extend);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref adc_api_t::offsetSet is not supported on DSMIF.
 *
 * @retval  FSP_ERR_UNSUPPORTED        This function is not supported by the DSMIF instance.
 **********************************************************************************************************************/
fsp_err_t R_DSMIF_OffsetSet (adc_ctrl_t * const p_ctrl, adc_channel_t const reg_id, int32_t const offset) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(reg_id);
    FSP_PARAMETER_NOT_USED(offset);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Stops any in-progress scan started by software.
 *
 * @retval  FSP_SUCCESS                Scan stopped or hardware triggers disabled successfully.
 * @retval  FSP_ERR_ASSERTION          An input pointer was NULL.
 * @retval  FSP_ERR_NOT_OPEN           Instance control block is not open.
 * @retval  FSP_ERR_TIMEOUT            Timeout error.
 **********************************************************************************************************************/
fsp_err_t R_DSMIF_ScanStop (adc_ctrl_t * p_ctrl) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t               err;
    dsmif_instance_ctrl_t * p_instance_ctrl = (dsmif_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if DSMIF_CFG_PARAM_CHECKING_ENABLE

    /* Verify the pointers are not NULL and ensure the DSMIF unit is already open. */
    FSP_ASSERT(NULL != p_instance_ctrl); /* PRQA S 3432 */
    FSP_ERROR_RETURN(DSMIF_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432 */
#endif

    err = r_dsmif_stop(p_instance_ctrl);

    /* Return the error code */
    return err;
}

/*******************************************************************************************************************//**
 * Stop DMSIF conversion on all configured channels.
 *
 * @param[in]  p_instance_ctrl     Pointer to instance control block
 *
 * @retval  FSP_SUCCESS            Stop processing succeeded.
 * @retval  FSP_ERR_TIMEOUT        Timeout error.
 **********************************************************************************************************************/
static fsp_err_t r_dsmif_stop (dsmif_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    dsmif_extended_cfg_t const * p_extend =
        (dsmif_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t channel_mask = p_extend->channel_mask;

    /* Disable comparator interrupt first. */
    p_instance_ctrl->p_reg->DSMIFnCIEN = 0U; /* PRQA S 0662 */

    /* Request stop for target channels simultaneously. */
    p_instance_ctrl->p_reg->DSMIFnDSCSTPTR = channel_mask; /* PRQA S 0662 */

    fsp_err_t err = r_dsmif_wait_channel_stopped(p_instance_ctrl, channel_mask);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 */

#if DSMIF_CFG_ERROR_DETECTION_SUPPORT

    /* Disable overcurrent detection for target channels. */
    for (uint32_t ch = 0U; ch < DSMIF_MAX_NUM_CHANNELS; ch++)
    {
        if (0U != (channel_mask & (1U << ch))) /* PRQA S 1891 */
        {
            p_instance_ctrl->p_reg->DSMIFnDSCMCCRCH[ch].DSODCRCH = 0U; /* PRQA S 0662 */
        }
    }
#endif

#if DSMIF_CFG_FILTER_SUPPORT

    /* Disable DSMOP post filter and wait STS = 0. */
    for (uint32_t ch = 0U; ch < DSMIF_MAX_NUM_CHANNELS; ch++)
    {
        if (0U != (channel_mask & (1U << ch))) /* PRQA S 1891 */
        {
            p_instance_ctrl->p_reg->DSMIFnFER[ch].FER = 0U; /* PRQA S 0662 */

            err = r_dsmif_wait_filter_stopped(p_instance_ctrl, ch);
            FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 */
        }
    }
#endif

    /* Disable comparator function after target channels are stopped. */
    p_instance_ctrl->p_reg->DSMIFnCCFG = 0U; /* PRQA S 0662 */

    /* Clear status flags. */
    p_instance_ctrl->p_reg->DSMIFnDSCSCR  = channel_mask; /* PRQA S 0662 */
    p_instance_ctrl->p_reg->DSMIFnDSCESCR = p_instance_ctrl->p_reg->DSMIFnDSCESR; /* PRQA S 0662 */

    /* Clear comparator status. */
    p_instance_ctrl->p_reg->DSMIFnCIST    = 0U; /* PRQA S 0662 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reads the most recent conversion result from a single channel into a 32-bit result.
 *
 * @param[in]  p_instance_ctrl     Pointer to instance control block
 * @param[in]  reg_id              Channel to read data from
 * @param[out] p_data              Pointer to store the conversion result
 * @retval     FSP_SUCCESS                   Reads the most recent conversion successfully.
 * @retval     FSP_ERR_UNSUPPORTED           Not supported reads data.
 * @retval     FSP_ERR_NOT_OPEN              Instance control block is not open.
 * @retval     FSP_ERR_ASSERTION             An input pointer was NULL.
 **********************************************************************************************************************/
static fsp_err_t r_dsmif_read (dsmif_instance_ctrl_t const * const p_instance_ctrl,
                               adc_channel_t const           reg_id,
                               uint16_t                    * p_data)
{
#if DSMIF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl); /* PRQA S 3432 */
    FSP_ASSERT(NULL != p_data); /* PRQA S 3432 */
    FSP_ERROR_RETURN(DSMIF_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432 */

#endif

    uint32_t channel =
        ((uint32_t) reg_id & DSMIF_DATA_CHANNEL_MASK);

    dsmif_current_data_t dsmif_data_type =
        (dsmif_current_data_t) (((uint32_t) reg_id & DSMIF_DATA_TYPE_MASK) >> DSMIF_DATA_TYPE_SHIFT); /* PRQA S 4394, 4342 # Advisory R-10.5 */

    /*
      DSMIF hardware supports only channel 0 and channel 1.
      Do not access DSMIFnDSCMCCRCH[channel] if channel is out of range.
    */

    if (channel >= DSMIF_MAX_NUM_CHANNELS)
    {
        return FSP_ERR_UNSUPPORTED;
    }

#if DSMIF_CFG_PARAM_CHECKING_ENABLE
    dsmif_extended_cfg_t const * p_extend =
        (dsmif_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ASSERT(0U != ((1U << channel) & p_extend->channel_mask)); /* PRQA S 1891 */ /* PRQA S 3432 */
#endif

    if (DSMIF_CURRENT_DATA == dsmif_data_type)
    {
        /* Raw SINC current measurement output, unsigned 16-bit. */
        *p_data = (uint16_t) p_instance_ctrl->p_reg->DSMIFnDSCMCCRCH[channel].DSCDRCH; /* PRQA S 0662 */
    }

#if DSMIF_CFG_ERROR_DETECTION_SUPPORT
    else if (DSMIF_OVERCURRENT_DATA == dsmif_data_type)
    {
        *p_data = (uint16_t) p_instance_ctrl->p_reg->DSMIFnDSCMCCRCH[channel].DSOCDRCH; /* PRQA S 0662 */
    }
    else if (DSMIF_OVERCURRENT_CAPTURE_DATA == dsmif_data_type)
    {
        *p_data = (uint16_t) p_instance_ctrl->p_reg->DSMIFnDSCMCCRCH[channel].DSCOCDRCH; /* PRQA S 0662 */
    }
#endif
    else
    {
        return FSP_ERR_UNSUPPORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_DSMIF_CallbackSet (adc_ctrl_t * const          p_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                               void (                    * p_callback)(adc_callback_args_t * p_args), /* PRQA S 1336 */
                               void * const                p_context,
                               adc_callback_args_t * const p_callback_memory)
{
    dsmif_instance_ctrl_t * p_instance_ctrl = (dsmif_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if DSMIF_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_instance_ctrl); /* PRQA S 3432 */
    FSP_ASSERT(p_callback); /* PRQA S 3344 */ /* PRQA S 3432 */
    FSP_ERROR_RETURN(DSMIF_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432 */
#endif

    /* Store callback and context */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops any scan in progress, disables interrupts, and powers down the DSMIF peripheral.
 *
 * @note This function is delayed at least until the outage is complete, as required by the DSMIF outage procedure.
 *
 * @retval  FSP_SUCCESS                Instance control block closed successfully.
 * @retval  FSP_ERR_ASSERTION          An input pointer was NULL.
 * @retval  FSP_ERR_NOT_OPEN           Instance control block is not open.
 **********************************************************************************************************************/
fsp_err_t R_DSMIF_Close (adc_ctrl_t * p_ctrl) /* PRQA S 1505 # Advisory R-8.7 */
{
    dsmif_instance_ctrl_t * p_instance_ctrl = (dsmif_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    /* Perform parameter checking*/
#if DSMIF_CFG_PARAM_CHECKING_ENABLE

    /* Verify the pointers are not NULL and ensure the DSMIF unit is already open. */
    FSP_ASSERT(NULL != p_instance_ctrl); /* PRQA S 3432 */
    FSP_ERROR_RETURN(DSMIF_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432 */
#endif

    dsmif_extended_cfg_t const * p_extend =
        (dsmif_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Stop hardware first while the control block is still open. */
    (void) r_dsmif_stop(p_instance_ctrl);

    /* Disable comparator and comparator interrupt/error. */
    p_instance_ctrl->p_reg->DSMIFnCIMK = 0U; /* PRQA S 0662 */
    p_instance_ctrl->p_reg->DSMIFnCERM = 0U; /* PRQA S 0662 */
    p_instance_ctrl->p_reg->DSMIFnCIEN = 0U; /* PRQA S 0662 */
    p_instance_ctrl->p_reg->DSMIFnCCFG = 0U; /* PRQA S 0662 */

    /* Clear comparator status. */
    p_instance_ctrl->p_reg->DSMIFnCIST    = 0U; /* PRQA S 0662 */

    for (uint32_t ch = 0U; ch < DSMIF_MAX_NUM_CHANNELS; ch++)
    {
        if (NULL != p_extend->p_channel_cfgs[ch])
        {
            r_dsmif_irq_disable(&p_extend->p_channel_cfgs[ch]->irq_cfg);
        }
    }

    p_instance_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Fill in the adc_callback_args_t, then call the user callback.
 **********************************************************************************************************************/
static void r_dsmif_call_callback (dsmif_instance_ctrl_t const * p_instance_ctrl, adc_event_t event, adc_channel_t channel)
{
    adc_callback_args_t args;

    /* Store callback arguments in memory provided by user if available.  This allows callback arguments to be
     * stored in non-secure memory so they can be accessed by a non-secure callback function. */
    adc_callback_args_t * p_args = p_instance_ctrl->p_callback_memory;
    if (NULL == p_args)
    {
        /* Store on stack */
        p_args = &args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args;
    }

    /* If a callback was provided, call it with the argument */
    if (NULL != p_instance_ctrl->p_callback)
    {
        /* Store the event into the callback argument */
        p_args->event     = event;
        p_args->unit      = p_instance_ctrl->p_cfg->unit;
        p_args->channel   = channel;
        p_args->p_context = p_instance_ctrl->p_context;
        p_instance_ctrl->p_callback(p_args);
    }

    if (NULL != p_instance_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_instance_ctrl->p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * @ref adc_api_t::infoGet is not supported on DSMIF.
 *
 * @retval  FSP_ERR_UNSUPPORTED        This function is not supported by the DSMIF instance.
 **********************************************************************************************************************/
fsp_err_t R_DSMIF_InfoGet (adc_ctrl_t * const p_ctrl, adc_info_t * const p_adc_info) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_adc_info);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Enable error detection.
 *
 * @retval  FSP_SUCCESS                Configuration setting successfully.
 * @retval  FSP_ERR_ASSERTION          An input pointer was NULL.
 * @retval  FSP_ERR_NOT_OPEN           Instance control block is not open.
 * @retval  FSP_ERR_UNSUPPORTED        Unsupport error dectection enable
 **********************************************************************************************************************/
fsp_err_t R_DSMIF_ErrorDetectionEnable (adc_ctrl_t * p_ctrl) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
#if DSMIF_CFG_ERROR_DETECTION_SUPPORT
    dsmif_instance_ctrl_t * p_instance_ctrl = (dsmif_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */
 #if DSMIF_CFG_PARAM_CHECKING_ENABLE

    /* Verify the pointers are not NULL and ensure the DSMIF unit is already open. */
    FSP_ASSERT(NULL != p_instance_ctrl); /* PRQA S 3432 */
    FSP_ERROR_RETURN(DSMIF_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432 */
 #endif
    adc_cfg_t const * const p_cfg = p_instance_ctrl->p_cfg;

    dsmif_extended_cfg_t const * p_extend = (dsmif_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Clear error flags after reading. */
    p_instance_ctrl->p_reg->DSMIFnDSCESCR = p_instance_ctrl->p_reg->DSMIFnDSCESR; /* PRQA S 0662 */

    /* Enable Overcurrent Detection for each channel. */
    for (uint32_t ch = 0U; ch < DSMIF_MAX_NUM_CHANNELS; ch++)
    {
        if (NULL != p_extend->p_channel_cfgs[ch])
        {
            __IOM R_DSMIF0_DSMIFnDSCMCCRCH_Type * p_channel_reg =
                &p_instance_ctrl->p_reg->DSMIFnDSCMCCRCH[ch];

            dsmif_error_detection_cfg_t const * p_error_detection_cfg =
                &p_extend->p_channel_cfgs[ch]->error_detection_cfg;

            uint32_t lower_enable =
                p_error_detection_cfg->overcurrent_detection_enable_cfg.overcurrent_detection_enable_b.
                lower_limit_enable;

            uint32_t upper_enable =
                p_error_detection_cfg->overcurrent_detection_enable_cfg.overcurrent_detection_enable_b.
                upper_limit_enable;

            p_channel_reg->DSODCRCH = /* PRQA S 0662 */
                ((lower_enable << R_DSMIF0_DSMIFnDSCMCCRCH_DSODCRCH_ODEL_Pos) |
                 (upper_enable << R_DSMIF0_DSMIFnDSCMCCRCH_DSODCRCH_ODEH_Pos));
        }
    }

    return FSP_SUCCESS;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
#endif
}

/*******************************************************************************************************************//**
 * Returns the error status of a scan started by software.
 *
 * @retval  FSP_SUCCESS                No software scan is in progress.
 * @retval  FSP_ERR_ASSERTION          An input pointer was NULL.
 * @retval  FSP_ERR_NOT_OPEN           Instance control block is not open.
 * @retval  FSP_ERR_UNSUPPORTED        Unsupport error status get
 **********************************************************************************************************************/
fsp_err_t R_DSMIF_ErrorStatusGet (adc_ctrl_t * p_ctrl, dsmif_error_status_t * p_error_status) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
#if DSMIF_CFG_ERROR_DETECTION_SUPPORT
    dsmif_instance_ctrl_t * p_instance_ctrl = (dsmif_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if DSMIF_CFG_PARAM_CHECKING_ENABLE

    /* Verify the pointers are not NULL and ensure the DSMIF unit is already open. */
    FSP_ASSERT(NULL != p_instance_ctrl); /* PRQA S 3432 */
    FSP_ASSERT(NULL != p_error_status); /* PRQA S 3432 */
    FSP_ERROR_RETURN(DSMIF_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432 */
 #endif

    uint32_t dscesr = p_instance_ctrl->p_reg->DSMIFnDSCESR; /* PRQA S 0662 */

    p_error_status->channel_overcurrent_status = (dsmif_overcurrent_status_t) dscesr; /* PRQA S 4342 # Advisory R-10.5 */

    /* Clear only flags that were read. */
    p_instance_ctrl->p_reg->DSMIFnDSCESCR = dscesr; /* PRQA S 0662 */

    return FSP_SUCCESS;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_error_status);

    return FSP_ERR_UNSUPPORTED;
#endif
}

/*******************************************************************************************************************//**
 * Convert channel trigger mask to DSCSSR CHSTATE mask.
 **********************************************************************************************************************/
static uint32_t r_dsmif_channel_state_mask_get (uint32_t channel_mask)
{
    uint32_t state_mask = 0U;

    if (0U != (channel_mask & DSMIF_CHANNEL0_MASK))
    {
        state_mask |= R_DSMIF0_DSMIFnDSCSSR_CHSTATE0_Msk;
    }

    if (0U != (channel_mask & DSMIF_CHANNEL1_MASK))
    {
        state_mask |= (R_DSMIF0_DSMIFnDSCSSR_CHSTATE0_Msk << 4U);
    }

    return state_mask;
}

/*******************************************************************************************************************//**
 * @param[in]  p_instance_ctrl               Pointer to instance control block
 * @param[in]  channel_mask                  Channel mask
 * @retval     FSP_SUCCESS                   Stop channel successfully.
 * @retval     FSP_ERR_TIMEOUT               Time out
 **********************************************************************************************************************/
static fsp_err_t r_dsmif_wait_channel_stopped (dsmif_instance_ctrl_t const * const p_instance_ctrl, uint32_t channel_mask)
{
    uint32_t timeout    = DSMIF_TIMEOUT; /* PRQA S 1257 */
    uint32_t state_mask = r_dsmif_channel_state_mask_get(channel_mask);

    while ((0U != (p_instance_ctrl->p_reg->DSMIFnDSCSSR & state_mask)) && (timeout > 0U)) /* PRQA S 0662 */
    {
        timeout--;
    }

    FSP_ERROR_RETURN(timeout > 0U, FSP_ERR_TIMEOUT); /* PRQA S 3432 */

    return FSP_SUCCESS;
}

#if DSMIF_CFG_FILTER_SUPPORT
/*******************************************************************************************************************//**
 * Wait until DSMOP filter stopped.
 * @param[in]  p_instance_ctrl               Pointer to instance control block
 * @param[in]  channel                       Channel
 * @retval     FSP_SUCCESS                   Stop channel successfully.
 * @retval     FSP_ERR_TIMEOUT               Time out
 **********************************************************************************************************************/
static fsp_err_t r_dsmif_wait_filter_stopped (dsmif_instance_ctrl_t const * const p_instance_ctrl, uint32_t channel)
{
    uint32_t timeout = DSMIF_TIMEOUT; /* PRQA S 1257 */

    while ((0U != p_instance_ctrl->p_reg->DSMIFnFER[channel].FER_b.STS) && (timeout > 0U)) /* PRQA S 0662 */
    {
        timeout--;
    }

    FSP_ERROR_RETURN(timeout > 0U, FSP_ERR_TIMEOUT); /* PRQA S 3432 */

    return FSP_SUCCESS;
}
#endif

/*******************************************************************************************************************//**
 * Configures channel interrupts.
 *
 * @param[in]  p_instance_ctrl     Pointer to instance control block
 * @param[in]  p_irq_cfg           Pointer to interrupt configuration structure
 *
 **********************************************************************************************************************/
static void r_dsmif_irq_enable (dsmif_instance_ctrl_t * const       p_instance_ctrl,
                                dsmif_interrupt_cfg_t const * const p_irq_cfg)
{
    /* Set the interrupt priorities. */
    if (p_irq_cfg->data_update_irq >= 0) /* PRQA S 1880 */
    {
        R_BSP_IrqCfgEnable(p_irq_cfg->data_update_irq, p_irq_cfg->data_update_ipl, p_instance_ctrl);
    }

    if (p_irq_cfg->error_irq >= 0) /* PRQA S 1880 */
    {
        R_BSP_IrqCfgEnable(p_irq_cfg->error_irq, p_irq_cfg->error_ipl, p_instance_ctrl);
    }
}

/*******************************************************************************************************************//**
 * Disables channel interrupts.
 *
 * @param[in]  p_irq_cfg           Pointer to interrupt configuration structure
 **********************************************************************************************************************/
static void r_dsmif_irq_disable (dsmif_interrupt_cfg_t const * const p_irq_cfg)
{
    if (p_irq_cfg->data_update_irq >= 0) /* PRQA S 1880 */
    {
        R_BSP_IrqDisable(p_irq_cfg->data_update_irq);
        R_FSP_IsrContextSet(p_irq_cfg->data_update_irq, NULL);
    }

    if (p_irq_cfg->error_irq >= 0) /* PRQA S 1880 */
    {
        R_BSP_IrqDisable(p_irq_cfg->error_irq);
        R_FSP_IsrContextSet(p_irq_cfg->error_irq, NULL);
    }
}

/*******************************************************************************************************************//**
 * DSMIFn Common Current data update interrupt handler.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void dsmif_update_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE;

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    dsmif_instance_ctrl_t * p_instance_ctrl = /* PRQA S 3678 # Advisory R-8.13 */
        (dsmif_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    /* Clear pending IRQ to make sure it doesn't fire again after exiting */
    R_BSP_IrqStatusClear(irq);

    if (NULL != p_instance_ctrl)
    {
        dsmif_extended_cfg_t const * p_extend =
            (dsmif_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

        uint32_t active = p_instance_ctrl->p_reg->DSMIFnDSCSR & p_extend->channel_mask; /* PRQA S 0662 */

        /* Clear only active DUF flags. */
        if (0U != active)
        {
            p_instance_ctrl->p_reg->DSMIFnDSCSCR = active; /* PRQA S 0662 */
        }

        if (0U != (active & DSMIF_CHANNEL0_MASK))
        {
            r_dsmif_call_callback(p_instance_ctrl, ADC_EVENT_SCAN_COMPLETE_GROUP_0, (adc_channel_t) 0U); /* PRQA S 4342 # Advisory R-10.5 */
            /* PRQA S 4342 # Advisory R-10.5 */
        }

        if (0U != (active & DSMIF_CHANNEL1_MASK))
        {
            r_dsmif_call_callback(p_instance_ctrl, ADC_EVENT_SCAN_COMPLETE_GROUP_0, (adc_channel_t) 1U); /* PRQA S 4342 # Advisory R-10.5 */
            /* PRQA S 4342 # Advisory R-10.5 */
        }
    }

    FSP_CONTEXT_RESTORE;
}

/*******************************************************************************************************************//**
 * DSMIFn Common Error interrupt handler.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void dsmif_err_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE;

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    dsmif_instance_ctrl_t * p_instance_ctrl = /* PRQA S 3678 # Advisory R-8.13 */
        (dsmif_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    /* Clear pending IRQ to make sure it doesn't fire again after exiting */
    R_BSP_IrqStatusClear(irq);

    if (NULL != p_instance_ctrl)
    {
        uint32_t const cist         = p_instance_ctrl->p_reg->DSMIFnCIST; /* PRQA S 0662 */
        uint32_t const error_status = p_instance_ctrl->p_reg->DSMIFnDSCESR; /* PRQA S 0662 */
        bool callback_issued = false;

        /* Report each channel that raised an overcurrent/limit error. */
        if (0U != (error_status & (DSMIF_OVERCURRENT_STATUS_CH0_LOWER_LIMIT | /* PRQA S 1841 */ /* PRQA S 4522 */ /* PRQA S 4542 */
                                   DSMIF_OVERCURRENT_STATUS_CH0_UPPER_LIMIT)))
        {
            r_dsmif_call_callback(p_instance_ctrl, ADC_EVENT_UPPER_LOWER_LIMIT_ERROR, ADC_CHANNEL_0);
            callback_issued = true;
        }
        if (0U != (error_status & (DSMIF_OVERCURRENT_STATUS_CH1_LOWER_LIMIT |  /* PRQA S 1841 */ /* PRQA S 4522 */ /* PRQA S 4542 */
                                   DSMIF_OVERCURRENT_STATUS_CH1_UPPER_LIMIT)))
        {
            r_dsmif_call_callback(p_instance_ctrl, ADC_EVENT_UPPER_LOWER_LIMIT_ERROR, ADC_CHANNEL_1);
            callback_issued = true;
        }

        /* Comparator status is common to the unit. Report it once if no channel flag is set. */
        if ((!callback_issued) && (0U != cist))
        {
            r_dsmif_call_callback(p_instance_ctrl, ADC_EVENT_UPPER_LOWER_LIMIT_ERROR, ADC_CHANNEL_0);
        }

        /* Clear the handled comparator and overcurrent status flags. */
        p_instance_ctrl->p_reg->DSMIFnCIST    = 0U; /* PRQA S 0662 */
        p_instance_ctrl->p_reg->DSMIFnDSCESCR = error_status; /* PRQA S 0662 */
    }

    FSP_CONTEXT_RESTORE;
}
