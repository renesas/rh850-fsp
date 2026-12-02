/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_rdc3al.h"                  /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "RDCL" in ASCII, used to determine if channel is open. */
#define RDC3AL_OPEN                               (0x5244434CU)
#define RDC3AL_CLOSE                              (0U)
#define RDC3AL_NUMBER_OF_UNIT                     (2U) /* PRQA S 1534 EOF # Advisory R-2.5 */
#define RDC3AL_OMG_CORR_COEFF                     (0.0698F)

/* Number of row and column excitation frequency table */
#define RDC3AL_FREQ_EXC_ROWS                      (32U)
#define RDC3AL_FREQ_EXC_COLUMNS                   (16U)
#define RDC3AL_EXCITATION_FREQ_IS_EQUAL_15KHZ     (0x1U)
#define RDC3AL_EXCITATION_FREQ_NOT_EQUAL_15KHZ    (0x0U)
#define RDC3AL_EXCITATION_FREQ_15KHZ              (15.00F)
#define RDC3AL_EXCITATION_FREQ_30KHZ              (30.00F)

/* Number of shifts to set the INTCLR bits */
#define RDC3AL_PHICP0_INTCLR0_SFT                 (24U)
#define RDC3AL_PHICP0_INTCLR1_SFT                 (25U)
#define RDC3AL_PHICP0_INTCLR2_SFT                 (26U)

#define RDC3AL_RD_CONVERT_ENABLE                  (0x0U)
#define RDC3AL_RD_CONVERT_DISABLE                 (0x1U)

#define RDC3AL_AVERAGING_1                        (0x1U)
#define RDC3AL_AVERAGING_2                        (0x2U)

#define RDC3AL_ADC_CALIB_SETTING_3                (0x3U)

#define RDC3AL_ADC_SOFTWARE_BIST_TOLERANCE        (32)

#define RDC3AL_BIST_MAX_EVENT                     (16U)
#define RDC3AL_BIST_DISABLE                       (0U)

#define RDC3AL_MASK_BIT_DGOUT0                    (0x91773F3FU)
#define RDC3AL_MASK_BIT_DGOUT1                    (0x11773F3FU)
#define RDC3AL_MASK_BIT_DIAG2                     (0x00773F3FU)

#define RDC3AL_EXFS_15KHZ                         (7U)
#define RDC3AL_EXFS2_15KHZ                        (3U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Constant data
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void      r_rdc3al_call_callback(rdc3al_instance_ctrl_t * p_ctrl, rdc_event_t event);
static void      r_rdc3al_common_isr(rdc_event_t event);
static void      r_rdc3al_phi_comparison_common_isr(rdc_event_t event);
static void      r_rdc3al_excitation_timer(rdc3al_instance_ctrl_t * const p_instance_ctrl);
static void      r_rdc3al_error_detection(rdc3al_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t r_rdc3al_execute_self_test(rdc3al_instance_ctrl_t * const p_instance_ctrl, uint16_t bist_event);
static fsp_err_t r_rdc3al_execute_adc_software_bist(rdc3al_instance_ctrl_t * const p_instance_ctrl, uint16_t dac_code);
static fsp_err_t r_rdc3al_execute_power_on_bist(rdc3al_instance_ctrl_t * const p_instance_ctrl, uint16_t bist_event);
static bool      r_rdc3al_is_valid_short_period_bist(rdc_short_bist_event_t bist_event);
static void      r_rdc3al_interrupt_enable(rdc3al_instance_ctrl_t * const p_instance_ctrl);
static void      r_rdc3al_interrupt_disable(rdc3al_instance_ctrl_t * const p_instance_ctrl);
static void      r_rdc3al_excitation_signal_config(rdc3al_instance_ctrl_t * const      p_instance_ctrl,
                                                   rdc3al_extended_cfg_t const * const p_extend);
static void r_rdc3al_tracking_loop_config(rdc3al_instance_ctrl_t * const      p_instance_ctrl,
                                          rdc3al_extended_cfg_t const * const p_extend);
static void r_rdc3al_compare_match_config(rdc3al_instance_ctrl_t * const      p_instance_ctrl,
                                          rdc3al_extended_cfg_t const * const p_extend);
static void r_rdc3al_monitor_and_agcon_config(rdc3al_instance_ctrl_t * const      p_instance_ctrl,
                                              rdc3al_extended_cfg_t const * const p_extend);
static void r_rdc3al_auto_amplitude_config(rdc3al_instance_ctrl_t * const      p_instance_ctrl,
                                           rdc3al_extended_cfg_t const * const p_extend);
static void r_rdc3al_sin_cos_correction_config(rdc3al_instance_ctrl_t * const      p_instance_ctrl,
                                               rdc3al_extended_cfg_t const * const p_extend);
static int32_t r_rdc3al_testbus_decode(rdc3al_data_select_t data_select, uint16_t raw);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

BSP_INTERRUPT_ATTRIBUTE void rdc3al_phi_comparison_0_isr(void); /* PRQA S 3449, 3451 EOF # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void rdc3al_phi_comparison_1_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rdc3al_phi_comparison_2_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rdc3al_fault_detection_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rdc3al_z_signal_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rdc3al_zero_crossing_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rdc3al_excitation_timer_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rdc3al_bist_complete_isr(void);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/** RDC Implementation of RDC3AL Driver  */
const rdc_api_t g_rdc_on_rdc3al =                 /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                        = R_RDC3AL_Open, /* PRQA S 3635 EOF # Advisory R-17.12 */
    .start                       = R_RDC3AL_Start,
    .posSpdCalc                  = R_RDC3AL_PosSpdCalc,
    .errorGet                    = R_RDC3AL_ErrorGet,
    .infoGet                     = R_RDC3AL_InfoGet,
    .selfDiagnosis               = R_RDC3AL_SelfDiagnosis,
    .sinCosCalibration           = R_RDC3AL_SinCosCalibration,
    .captureCountRead            = R_RDC3AL_CaptureCountRead,
    .parameterGet                = R_RDC3AL_ParameterGet,
    .parameterUpdate             = R_RDC3AL_ParameterUpdate,
    .compensationParameterUpdate = R_RDC3AL_CompensationParameterUpdate,
    .stop                        = R_RDC3AL_Stop,
    .close                       = R_RDC3AL_Close,
    .callbackSet                 = R_RDC3AL_CallbackSet,
    .reset                       = R_RDC3AL_Reset,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RDC3AL
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Initialize the RDC3AL
 * Implements @ref rdc_api_t::open
 * This function configures the RDC3AL's registers and sets up the necessary hardware configuration for operation.
 * It must be called before any other API interacting with the RDC3AL.
 * This function forces to set up hardware features (tracking loop).
 *
 * @retval FSP_SUCCESS                      Initialization was successful.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN             The module is already open.
 * @retval FSP_ERR_IP_UNIT_NOT_PRESENT      This unit is not supported.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AL_Open (rdc_ctrl_t * const p_ctrl, rdc_cfg_t const * const p_cfg) /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    /* Get pointer to instance control structure */
    rdc3al_instance_ctrl_t * p_instance_ctrl = (rdc3al_instance_ctrl_t *) p_ctrl;  /* PRQA S 0316 EOF # Advisory R-11.5 */

#if (RDC3AL_CFG_PARAM_CHECKING_ENABLE)                                             /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    /* Verify the pointers are valid */
    FSP_ASSERT(NULL != p_instance_ctrl);                                           /* PRQA S 3432 EOF # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ASSERT(NULL != p_cfg->p_interrupt_cfg);

    /* Verify unit input is valid */
    FSP_ERROR_RETURN((RDC3AL_NUMBER_OF_UNIT > p_cfg->unit), FSP_ERR_IP_UNIT_NOT_PRESENT);

    /* Verify this unit has not already been opened */
    FSP_ERROR_RETURN(RDC3AL_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    /* Get pointer to extended configuration structure */
    rdc3al_extended_cfg_t const * p_extend = (rdc3al_extended_cfg_t const *) p_cfg->p_extend;

    /* Store the configuration */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Get the RDC3AL unit base address */
    if (0U == p_instance_ctrl->p_cfg->unit)
    {
        p_instance_ctrl->p_reg = R_RDC3AL0; /* PRQA S 0306 EOF # Advisory R-11.4 */
    }
    else
    {
        p_instance_ctrl->p_reg = R_RDC3AL1;
    }

    /* Set callback and context pointer */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;

    /* Configure excitation signal */
    r_rdc3al_excitation_signal_config(p_instance_ctrl, p_extend);

    /* Configure tracking loop */
    r_rdc3al_tracking_loop_config(p_instance_ctrl, p_extend);

    /* Configure compare match interrupt and encoder output */
    r_rdc3al_compare_match_config(p_instance_ctrl, p_extend);

    /* Configure error detection */
    r_rdc3al_error_detection(p_instance_ctrl);

    /* Configure excitation timer */
    r_rdc3al_excitation_timer(p_instance_ctrl);

    /* Configure monitor and AGCON functions */
    r_rdc3al_monitor_and_agcon_config(p_instance_ctrl, p_extend);

    /* Configure automatic amplitude adjustment */
    r_rdc3al_auto_amplitude_config(p_instance_ctrl, p_extend);

    /* Configure sine and cosine correction */
    r_rdc3al_sin_cos_correction_config(p_instance_ctrl, p_extend);

    /* Enable interrupt configuration */
    r_rdc3al_interrupt_enable(p_instance_ctrl);

    /* Open completed successfully */
    p_instance_ctrl->start_completed = false;
    p_instance_ctrl->module_status   = RDC3AL_STATUS_STOP;

    /* Mark the instance as open */
    p_instance_ctrl->open = RDC3AL_OPEN;

    return FSP_SUCCESS;
}                                      /* End of function R_RDC3AL_Open */

/*******************************************************************************************************************//**
 * @brief Enable RDC3AL hardware operation
 * Implements @ref rdc_api_t::start
 *
 * @retval FSP_SUCCESS                      RDC3AL started successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Execute BIST fail
 **********************************************************************************************************************/
fsp_err_t R_RDC3AL_Start (rdc_ctrl_t * const p_ctrl, rdc_cfg_t const * const p_cfg)
{
    /* Get pointer to instance control structure */
    rdc3al_instance_ctrl_t * p_instance_ctrl = (rdc3al_instance_ctrl_t *) p_ctrl;

    /* Return value */
    fsp_err_t return_val = FSP_SUCCESS;

#if (RDC3AL_CFG_PARAM_CHECKING_ENABLE) /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    /* Verify the pointers are valid */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(RDC3AL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get pointer to extended configuration structure */
    rdc3al_extended_cfg_t const * p_extend = (rdc3al_extended_cfg_t const *) p_cfg->p_extend;

    /* Store configuration pointer in control block */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Enable R/D Converter operation */
    p_instance_ctrl->p_reg->RDC3ALnRDSTP_b.ANSTP = RDC3AL_RD_CONVERT_ENABLE; /* PRQA S 0662 EOF # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Execute RDC3AL Initialization*/
    p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.INIT = 0x1U;

    /* Wait for 900 us for stable hardware operation */
    R_BSP_SoftwareDelay(900, BSP_DELAY_UNITS_MICROSECONDS);

    /* Confirm completion of initialization */
    FSP_HARDWARE_REGISTER_WAIT(p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.INIT, 0x0U);

    /* Select ADC calibration setting 3 */
    p_instance_ctrl->p_reg->RDC3ALnADSTD0_b.ADCALCK = RDC3AL_ADC_CALIB_SETTING_3;

    /* Start ADC calibration */
    p_instance_ctrl->p_reg->RDC3ALnADSTD1_b.ADCALST = 0x1U;

    /* Wait for 2 ms */
    R_BSP_SoftwareDelay(2, BSP_DELAY_UNITS_MILLISECONDS);

    /* Enable/Disable Automatic ROM Table Correction */
    p_instance_ctrl->p_reg->RDC3ALnROMCOR1_b.ROMBSTEN = (uint32_t) (p_extend->rom_tbl_auto_correction);

    /* Start Automatic ROM Table Correct */
    p_instance_ctrl->p_reg->RDC3ALnROMCOR1_b.ROMBST = 0x1U;

    /* Wait for 20 ms or wait for BIST complete interrupt */
    R_BSP_SoftwareDelay(20, BSP_DELAY_UNITS_MILLISECONDS);
    FSP_HARDWARE_REGISTER_WAIT(p_instance_ctrl->p_reg->RDC3ALnBIST0_b.BSTF, 0U);

    /* Execute BIST */
    if (RDC3AL_USE_BIST_USED == p_extend->bist_cfg.use_bist)
    {
        /* Executed Long-period BIST */
        return_val = r_rdc3al_execute_power_on_bist(p_instance_ctrl, p_extend->bist_cfg.long_bist_event);

        if (FSP_SUCCESS == return_val)
        {
            /* Executed Short-period BIST */
            return_val = r_rdc3al_execute_power_on_bist(p_instance_ctrl, p_extend->bist_cfg.short_bist_event);
        }
    }

    /* Execute ADC software BIST */
    if ((FSP_SUCCESS == return_val) && (RDC3AL_USE_ADC_SOFTWARE_BIST_USED == p_extend->bist_cfg.use_adc_software_bist))
    {
        return_val = r_rdc3al_execute_adc_software_bist(p_instance_ctrl, p_extend->bist_cfg.adc_bist_value);
    }

    if (FSP_SUCCESS == return_val)
    {
        /* PGA Gain Setting */
        p_instance_ctrl->p_reg->RDC3ALnRDSTP_b.PGAX1 = (uint32_t) (p_extend->auto_ampli_adj_cfg.pga_gain);

        /* Select use or not use excitation automatic adjustment */
        if (RDC3AL_EXC_OUTPUT_MODE_AUTO_ADJUST == p_extend->auto_ampli_adj_cfg.exc_out_mode)
        {
            /* Use excitation automatic adjustment */
            p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.EAATSP = 0x0U;
        }

        /* Forced gain control function */
        uint32_t settling_time;
        if (RDC3AL_AGCON_FUNCTION_DISABLE == p_extend->agcon_cfg.agcon_func_setting)
        {
            /* Use the configured settling time when the AGCON function is disabled */
            settling_time = p_extend->pi_compensator_cfg.settling_time;
        }
        else
        {
            /* Use 5 ms settling time when the AGCON function is enabled */
            settling_time = 5U;
        }

        /* Configure the AGCON function */
        p_instance_ctrl->p_reg->RDC3ALnPI1_b.AGCD = (uint32_t) p_extend->agcon_cfg.agcon_func_setting;

        /* Reset Ki */
        p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.KIRST = 0x1U;

        /* Wait for the settling time */
        R_BSP_SoftwareDelay(settling_time, BSP_DELAY_UNITS_MILLISECONDS);

        /* Set PGA Inversion */
        p_instance_ctrl->p_reg->RDC3ALnDCUR0_b.PGAIVSL = (uint32_t) (p_extend->pga_inversion);

        /* Error Detection */
        if (RDC3AL_USE_ERROR_DETECTION_USED == p_extend->err_detect_cfg.use_error_detection)
        {
            /* Enable error detection function */
            p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.ERDEN = (uint32_t) (RDC3AL_USE_ERROR_DETECTION_USED);

            /* Wait for 26 ms */
            R_BSP_SoftwareDelay(26, BSP_DELAY_UNITS_MILLISECONDS);

            /* Reset error state */
            p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.SQERST = 0x1U;
            p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.ERRST  = 0x1U;

            /* Enable/Disable Error Detection interrupt */
            p_instance_ctrl->p_reg->RDC3ALnENC0_b.EINTEN = (uint32_t) (p_extend->err_detect_cfg.error_detection_int);
        }

        /* Configure excitation timer */
        if (RDC3AL_USE_EXCITATION_TIMER_NOT_USE == p_extend->excitation_timer_cfg.use_excitation_timer)
        {
            p_instance_ctrl->p_reg->RDC3ALnETEN_b.CNTEN = 0x0U;
        }
        else
        {
            p_instance_ctrl->p_reg->RDC3ALnETEN_b.CNTEN = 0x1U;

            /* Period Measurement */
            p_instance_ctrl->p_reg->RDC3ALnETEN_b.CMPEN = (uint32_t) (p_extend->excitation_timer_cfg.et_compare_match);
            p_instance_ctrl->p_reg->RDC3ALnETEN_b.IREN  = (uint32_t) (p_extend->excitation_timer_cfg.et_compare_int);

            /* Event Generation */
            if (RDC3AL_ET_SIGNAL_GENERATE_AD_TRIGGER == p_extend->excitation_timer_cfg.et_signal_generate)
            {
                p_instance_ctrl->p_reg->RDC3ALnETEN_b.ADTEN = 0x1U;
                p_instance_ctrl->p_reg->RDC3ALnETEN_b.DREN  = 0x0U;
            }
            else if (RDC3AL_ET_SIGNAL_GENERATE_DMA_REQUEST == p_extend->excitation_timer_cfg.et_signal_generate)
            {
                p_instance_ctrl->p_reg->RDC3ALnETEN_b.ADTEN = 0x0U;
                p_instance_ctrl->p_reg->RDC3ALnETEN_b.DREN  = 0x1U;
            }
            else
            {
                p_instance_ctrl->p_reg->RDC3ALnETEN_b.ADTEN = 0x0U;
                p_instance_ctrl->p_reg->RDC3ALnETEN_b.DREN  = 0x0U;
            }
        }

        /* Enable/Disable Excitation zero-crossing interrupt */
        p_instance_ctrl->p_reg->RDC3ALnENC0_b.REFZEN = (uint32_t) (p_extend->excitation_timer_cfg.zero_crossing_int);

        /* Enable/Disable Phase Correction */
        p_instance_ctrl->p_reg->RDC3ALnSCCOR1_b.PHCST =
            (uint32_t) (p_extend->sin_cos_correction_cfg.phase_correction_select);

        /* Enable/Disable Compare Match Interrupt*/
        p_instance_ctrl->p_reg->RDC3ALnENC0_b.CINTEN =
            (uint32_t) (p_extend->compare_match_int_cfg.compare_match_int_en);

        /* Enable/Disable Z signal interrupt */
        p_instance_ctrl->p_reg->RDC3ALnENC0_b.ZEN = (uint32_t) (p_extend->encoder_pulse_output_cfg.encoder_pulse_z_sel);

        /* Enable/Disable AB phase output */
        p_instance_ctrl->p_reg->RDC3ALnENC0_b.ABEN =
            (uint32_t) (p_extend->encoder_pulse_output_cfg.encoder_pulse_ab_sel);

        /* Enable/Disable UVW phase output */
        p_instance_ctrl->p_reg->RDC3ALnENC0_b.UVWEN =
            (uint32_t) (p_extend->encoder_pulse_output_cfg.encoder_pulse_uvw_sel);

        /* Start completed successfully */
        p_instance_ctrl->start_completed = true;
        p_instance_ctrl->module_status   = RDC3AL_STATUS_RUN;
    }

    return return_val;
}                                      /* End of function R_RDC3AL_Start */

/*******************************************************************************************************************//**
 * @brief Calculate and Read RDC3AL output data (Velocity and Angle Conversion)
 * Implements @ref rdc_api_t::posSpdCalc
 *
 * @retval FSP_SUCCESS                      Read Conversion Data successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_NOT_ENABLED              The module has not been started (call R_RDC3AL_Start first).
 **********************************************************************************************************************/
fsp_err_t R_RDC3AL_PosSpdCalc (rdc_ctrl_t * const        p_ctrl,
                               rdc_cfg_t const * const   p_cfg,
                               rdc_result_data_t * const p_conversion_data)
{
    /* Get pointer to instance control structure */
    rdc3al_instance_ctrl_t * p_instance_ctrl = (rdc3al_instance_ctrl_t *) p_ctrl;

    /* Return value */
    fsp_err_t return_val = FSP_SUCCESS;

#if (RDC3AL_CFG_PARAM_CHECKING_ENABLE) /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    /* Verify the pointers are valid */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ASSERT(NULL != p_conversion_data);
    FSP_ERROR_RETURN(RDC3AL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (RDC3AL_STATUS_RUN != p_instance_ctrl->module_status)
    {
        return_val = FSP_ERR_NOT_ENABLED;
    }

    if (FSP_SUCCESS == return_val)
    {
        /* Get pointer to extended configuration structure */
        rdc3al_extended_cfg_t const * p_extend = (rdc3al_extended_cfg_t const *) p_cfg->p_extend;

        /* Store configuration pointer in control block */
        p_instance_ctrl->p_cfg = p_cfg;

        /* Calculation values */
        int32_t  omg_reg_val;
        uint32_t angle_reg_val;
        uint32_t resolution;
        uint32_t shift_count;
        uint32_t angle_mask;
        uint32_t angle_value;
        uint32_t angle_range;

        if (RDC3AL_FIX_TRIGGER_METHOD_BY_SOFTWARE == p_extend->monitor_func_cfg.angvel_trigger_method)
        {
            /* Trigger fixing of the angular velocity output */
            p_instance_ctrl->p_reg->RDC3ALnENC0_b.OMGLT = 0x1U;
        }

        if (RDC3AL_FIX_TRIGGER_METHOD_BY_SOFTWARE == p_extend->monitor_func_cfg.phi_trigger_method)
        {
            /* Trigger fixing of the angle output. */
            p_instance_ctrl->p_reg->RDC3ALnENC0_b.PHILT = 0x1U;
        }

        /* Angular velocity (min-1) = OMG register value * RDC3AL_OMG_CORR_COEFF */
        omg_reg_val                 = (int32_t) p_instance_ctrl->p_reg->RDC3ALnOMG;
        p_conversion_data->velocity = (float) omg_reg_val * RDC3AL_OMG_CORR_COEFF; /* PRQA S 5209 EOF # Advisory D-4.6 */

        /* Calculate Angle according to the configured resolution */
        angle_reg_val = (uint32_t) p_instance_ctrl->p_reg->RDC3ALnENC1_b.PHI;
        resolution    = (uint32_t) p_cfg->resolution;
        shift_count   = (uint32_t) RDC_CONVERSION_RESOLUTION_16_BIT - resolution;
        angle_range   = (uint32_t) 1U << resolution;
        angle_mask    = angle_range - (uint32_t) 1U;
        angle_value   = (angle_reg_val >> shift_count) & angle_mask;

        p_conversion_data->angle_conversion = (uint16_t) angle_value;
        p_conversion_data->angle_degree     = ((float) p_conversion_data->angle_conversion * 360.0F) /
                                              (float) angle_range;
    }

    return return_val;
}                                                                                                  /* End of function R_RDC3AL_PosSpdCalc */

/*******************************************************************************************************************//**
 * @brief Read RDC3AL Error
 * Implements @ref rdc_api_t::errorGet
 *
 * @retval FSP_SUCCESS                      Read RDC Error successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_NOT_ENABLED              The module has not been started (call R_RDC3AL_Start first).
 **********************************************************************************************************************/
fsp_err_t R_RDC3AL_ErrorGet (rdc_ctrl_t * const p_ctrl, rdc_error_status_t * const p_error_status) /* PRQA S 3673 EOF # Advisory R-8.13 */
{
    /* Get pointer to instance control structure */
    rdc3al_instance_ctrl_t * p_instance_ctrl = (rdc3al_instance_ctrl_t *) p_ctrl;                  /* PRQA S 3678 EOF # Advisory R-8.13 */

    /* Return value */
    fsp_err_t return_val = FSP_SUCCESS;

#if (RDC3AL_CFG_PARAM_CHECKING_ENABLE) /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    /* Verify the pointers are valid */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_error_status);
    FSP_ERROR_RETURN(RDC3AL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (RDC3AL_STATUS_RUN != p_instance_ctrl->module_status)
    {
        return_val = FSP_ERR_NOT_ENABLED;
    }

    if (FSP_SUCCESS == return_val)
    {
        p_error_status->err.reg      = p_instance_ctrl->p_reg->RDC3ALnDGOUT0 & RDC3AL_MASK_BIT_DGOUT0;
        p_error_status->err_hold.reg = p_instance_ctrl->p_reg->RDC3ALnDGOUT1 & RDC3AL_MASK_BIT_DGOUT1;
    }

    return return_val;
}                                      /* End of function R_RDC3AL_ErrorGet */

/*******************************************************************************************************************//**
 * @brief Read RDC3AL information
 * Implements @ref rdc_api_t::infoGet
 *
 * @retval FSP_SUCCESS                      Read RDC information successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_NOT_ENABLED              The module has not been started (call R_RDC3AL_Start first).
 **********************************************************************************************************************/
fsp_err_t R_RDC3AL_InfoGet (rdc_ctrl_t * const p_ctrl, rdc_info_t * const p_info)
{
    /* Get pointer to instance control structure */
    rdc3al_instance_ctrl_t * p_instance_ctrl = (rdc3al_instance_ctrl_t *) p_ctrl;

    /* Return value */
    fsp_err_t return_val = FSP_SUCCESS;

#if (RDC3AL_CFG_PARAM_CHECKING_ENABLE) /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    /* Verify the pointers are valid */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_info);
    FSP_ERROR_RETURN(RDC3AL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (RDC3AL_STATUS_RUN != p_instance_ctrl->module_status)
    {
        return_val = FSP_ERR_NOT_ENABLED;
    }

    if (FSP_SUCCESS == return_val)
    {
        /* Get Sum-of-Squares Excitation Amplitude */
        p_info->sum_square_exc = (uint32_t) p_instance_ctrl->p_reg->RDC3ALnATMNT1_b.RLT;

        /* Get R/D Angle Conversion Value */
        p_info->phi_angle = (uint16_t) p_instance_ctrl->p_reg->RDC3ALnENC1_b.PHI;

        /* Get R/D Angle Conversion Loop1 Value */
        p_info->phi_angle_conversion_loop_1 = (uint16_t) p_instance_ctrl->p_reg->RDC3ALnENC2_b.PHIAD1;

        /* Get R/D Angular Velocity Value */
        p_info->angular_velocity = (int32_t) p_instance_ctrl->p_reg->RDC3ALnOMG;

        /* Get SINMNT peak, raw SINPK */
        p_info->sin_peak = (uint16_t) p_instance_ctrl->p_reg->RDC3ALnETC_b.SINPK;

        /* Get COSMNT peak, raw COSPK */
        p_info->cos_peak = (uint16_t) p_instance_ctrl->p_reg->RDC3ALnETC_b.COSPK;
    }

    return return_val;
}                                      /* End of function R_RDC3AL_InfoGet */

/*******************************************************************************************************************//**
 * @brief Verifies RDC3AL operation via Self-Diagnosis
 * Implements @ref rdc_api_t::selfDiagnosis
 *
 * @retval FSP_SUCCESS                      Self-Diagnosis run successfully.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Execute BIST fail.
 * @retval FSP_ERR_NOT_ENABLED              The module has not been started (call R_RDC3AL_Start first).
 **********************************************************************************************************************/
fsp_err_t R_RDC3AL_SelfDiagnosis (rdc_ctrl_t * const p_ctrl, rdc_short_bist_event_t bist_event)
{
    /* Get pointer to instance control structure */
    rdc3al_instance_ctrl_t * p_instance_ctrl = (rdc3al_instance_ctrl_t *) p_ctrl;

    /* Return value */
    fsp_err_t return_val = FSP_SUCCESS;

#if (RDC3AL_CFG_PARAM_CHECKING_ENABLE) /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    /* Verify the pointers are valid */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(RDC3AL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (RDC3AL_STATUS_RUN != p_instance_ctrl->module_status)
    {
        return_val = FSP_ERR_NOT_ENABLED;
    }

    if (FSP_SUCCESS == return_val)
    {
        if (false == r_rdc3al_is_valid_short_period_bist(bist_event))
        {
            return_val = FSP_ERR_INVALID_HW_CONDITION;
        }
        else
        {
            return_val = r_rdc3al_execute_self_test(p_instance_ctrl, (uint16_t) bist_event);
        }
    }

    return return_val;
}                                      /* End of function R_RDC3AL_SelfDiagnosis */

/*******************************************************************************************************************//**
 * @brief Start calibrating Sine/Cosine Gain and Common Offset.
 * Implements @ref rdc_api_t::sinCosCalibration
 * This function performs Sine/Cosine signal calibration by correcting both gain mismatch and common offset.
 * This should be invoke after the RDC has entered the angular tracking state and
 * the resolver has rotated through an electrical angle of at least 180 degree
 *
 * @retval FSP_SUCCESS                      Gain and Common Offset start calib successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_NOT_ENABLED              The module has not been started (call R_RDC3AL_Start first).
 **********************************************************************************************************************/
fsp_err_t R_RDC3AL_SinCosCalibration (rdc_ctrl_t * const p_ctrl)
{
    /* Get pointer to instance control structure */
    rdc3al_instance_ctrl_t * p_instance_ctrl = (rdc3al_instance_ctrl_t *) p_ctrl;

    /* Return value */
    fsp_err_t return_val = FSP_SUCCESS;

#if (RDC3AL_CFG_PARAM_CHECKING_ENABLE) /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    FSP_ASSERT(p_instance_ctrl);
    FSP_ERROR_RETURN(RDC3AL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (RDC3AL_STATUS_RUN != p_instance_ctrl->module_status)
    {
        return_val = FSP_ERR_NOT_ENABLED;
    }

    if (FSP_SUCCESS == return_val)
    {
        /* Start Gain and Common Offset Correction */
        p_instance_ctrl->p_reg->RDC3ALnSCCOR1_b.GNCST = (uint32_t) (RDC3AL_GAIN_NOISE_CORRECTION_ENABLE);
    }

    return return_val;
}                                                                                                                    /* End of function R_RDC3AL_SinCosCalibration */

/*******************************************************************************************************************//**
 * Read DATA in RDC3ALnTBUS register
 *
 * @retval FSP_SUCCESS                      The selected testbus data was read and decoded successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_NOT_ENABLED              The module has not been started (call R_RDC3AL_Start first).
 * @retval FSP_ERR_ABORTED                  The DATSEL was not applied
 **********************************************************************************************************************/
fsp_err_t R_RDC3AL_TestbusRead (rdc_ctrl_t * const p_ctrl, rdc3al_data_select_t data_select, int32_t * const p_data) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Get pointer to instance control structure */
    rdc3al_instance_ctrl_t * p_instance_ctrl = (rdc3al_instance_ctrl_t *) p_ctrl;

    /* Return value */
    fsp_err_t return_val = FSP_SUCCESS;

#if (RDC3AL_CFG_PARAM_CHECKING_ENABLE) /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_data);
    FSP_ERROR_RETURN(RDC3AL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (RDC3AL_STATUS_RUN != p_instance_ctrl->module_status)
    {
        return_val = FSP_ERR_NOT_ENABLED;
    }

    if (FSP_SUCCESS == return_val)
    {
        /* Select the RDC internal data to be output on the testbus */
        p_instance_ctrl->p_reg->RDC3ALnTBUS_b.DATSEL = (uint32_t) data_select;

        /* Wait for 2 us */
        R_BSP_SoftwareDelay(2, BSP_DELAY_UNITS_MICROSECONDS);

        /* Verify the data select was applied */
        if ((uint32_t) data_select != p_instance_ctrl->p_reg->RDC3ALnTBUS_b.DATSEL)
        {
            return_val = FSP_ERR_ABORTED;
        }
        else
        {
            /* raw 16-bit testbus data */
            uint16_t raw;

            /* Read the raw 16-bit testbus data */
            raw = (uint16_t) p_instance_ctrl->p_reg->RDC3ALnTBUS_b.DATA;

            /* Decode data according to the selected signal */
            *p_data = r_rdc3al_testbus_decode(data_select, raw);
        }
    }

    return return_val;
}                                      /* End of function R_RDC3AL_TestbusRead */

/*******************************************************************************************************************//**
 * @ref rdc_api_t::captureCountRead is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED              Function not supported in this implemention.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AL_CaptureCountRead (rdc_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function R_RDC3AL_CaptureCountRead */

/*******************************************************************************************************************//**
 * @ref rdc_api_t::parameterGet is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED              Function not supported in this implemention.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AL_ParameterGet (rdc_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function R_RDC3AL_ParameterGet */

/*******************************************************************************************************************//**
 * @ref rdc_api_t::parameterUpdate is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED              Function not supported in this implemention.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AL_ParameterUpdate (rdc_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function R_RDC3AL_ParameterUpdate */

/*******************************************************************************************************************//**
 * @ref rdc_api_t::compensationParameterUpdate is not supported on the U2x.
 *
 * @retval FSP_ERR_UNSUPPORTED              Function not supported in this implemention.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AL_CompensationParameterUpdate (rdc_ctrl_t * const p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}                                      /* End of function R_RDC3AL_CompensationParameterUpdate */

/*******************************************************************************************************************//**
 * @brief Stop the RDC3AL
 * Implements @ref rdc_api_t::stop
 *
 * @retval FSP_SUCCESS                      Read Conversion Data successfully.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AL_Stop (rdc_ctrl_t * const p_ctrl)
{
    /* Get pointer to instance control structure */
    rdc3al_instance_ctrl_t * p_instance_ctrl = (rdc3al_instance_ctrl_t *) p_ctrl;

#if (RDC3AL_CFG_PARAM_CHECKING_ENABLE) /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(RDC3AL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Disable Error Interrupt */
    p_instance_ctrl->p_reg->RDC3ALnENC0_b.EINTEN = (uint32_t) RDC3AL_ERROR_DETECTION_INT_DISABLE;

    /* Reset error state */
    p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.SQERST = 0x1U;
    p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.ERRST  = 0x1U;

    /* Disable all the power supply analog circuits */
    p_instance_ctrl->p_reg->RDC3ALnRDSTP_b.ANSTP = RDC3AL_RD_CONVERT_DISABLE;

    /* Stop completed successfully */
    p_instance_ctrl->module_status = RDC3AL_STATUS_STOP;

    return FSP_SUCCESS;
}                                      /* End of function R_RDC3AL_Stop */

/*******************************************************************************************************************//**
 * @brief Close the RDC3AL
 * Implements @ref rdc_api_t::close
 * This function halts all RDC3AL activities, disables interrupts
 *
 * @retval FSP_SUCCESS                      Module closed successfully..
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AL_Close (rdc_ctrl_t * const p_ctrl)
{
    /* Get pointer to instance control structure */
    rdc3al_instance_ctrl_t * p_instance_ctrl = (rdc3al_instance_ctrl_t *) p_ctrl;

#if (RDC3AL_CFG_PARAM_CHECKING_ENABLE) /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(RDC3AL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Disable Error Interrupt */
    p_instance_ctrl->p_reg->RDC3ALnENC0_b.EINTEN = (uint32_t) RDC3AL_ERROR_DETECTION_INT_DISABLE;

    /* Reset error state */
    p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.SQERST = 0x1U;
    p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.ERRST  = 0x1U;

    /* Disable all the power supply analog circuits */
    p_instance_ctrl->p_reg->RDC3ALnRDSTP_b.ANSTP = RDC3AL_RD_CONVERT_DISABLE;

    /* Restore the R/D conversion error determination time */
    p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.EDPS = (uint32_t) RDC3AL_ERR_DET_TIME_7_MS;

    /* Restore the excitation component extraction function */
    p_instance_ctrl->p_reg->RDC3ALnREF_b.REFXS = (uint32_t) RDC3AL_EXC_COMPONENT_EXTRACTION_ENABLE;

    /* Restore the excitation extraction noise filter */
    p_instance_ctrl->p_reg->RDC3ALnREF_b.PLSNFS = (uint32_t) RDC3AL_EXC_EXTRACTION_NOISE_FILTER_ENABLE;

    /* Restore the short-period BIST recovery AGCON setting */
    p_instance_ctrl->p_reg->RDC3ALnPI1_b.SAGD = (uint32_t) RDC3AL_SHORT_BIST_RECOVERY_ENABLE;

    /* Restore the AGCON function */
    p_instance_ctrl->p_reg->RDC3ALnPI1_b.AGCD = (uint32_t) RDC3AL_AGCON_FUNCTION_ENABLE;

    /* Disable the BIST function */
    p_instance_ctrl->p_reg->RDC3ALnBIST1_b.BCON = RDC3AL_BIST_DISABLE;

    /* Restore the PGA inversion setting */
    p_instance_ctrl->p_reg->RDC3ALnDCUR0_b.PGAIVSL = (uint32_t) RDC3AL_PGA_INVERSION_NO_INVERSION;

    /* Disable interrupt configuration */
    r_rdc3al_interrupt_disable(p_instance_ctrl);

    /* Close completed successfully */
    p_instance_ctrl->start_completed = false;
    p_instance_ctrl->module_status   = RDC3AL_STATUS_STOP;

    p_instance_ctrl->open = RDC3AL_CLOSE;

    return FSP_SUCCESS;
}                                      /* End of function R_RDC3AL_Close */

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref rdc_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                     Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION               A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN                The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AL_CallbackSet (rdc_ctrl_t * const          p_ctrl,
                                void (                    * p_callback)(rdc_callback_args_t * p_args),
                                void const * const          p_context,
                                rdc_callback_args_t * const p_callback_memory)
{
    /* Get pointer to instance control structure */
    rdc3al_instance_ctrl_t * p_instance_ctrl = (rdc3al_instance_ctrl_t *) p_ctrl;

#if (RDC3AL_CFG_PARAM_CHECKING_ENABLE) /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(RDC3AL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}                                      /* End of function R_RDC3AL_CallbackSet */

/*******************************************************************************************************************//**
 * @brief Reset the RDC3AL
 * Implements @ref rdc_api_t::reset
 * This function reset RDC3AL module
 *
 * @retval FSP_SUCCESS                      RDC3AL reset successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AL_Reset (rdc_ctrl_t * const p_ctrl)
{
    /* Get pointer to instance control structure */
    rdc3al_instance_ctrl_t * p_instance_ctrl = (rdc3al_instance_ctrl_t *) p_ctrl;

    /* Return value */
    fsp_err_t return_val = FSP_SUCCESS;

#if (RDC3AL_CFG_PARAM_CHECKING_ENABLE) /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(RDC3AL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (false == p_instance_ctrl->start_completed)
    {
        p_instance_ctrl->module_status = RDC3AL_STATUS_STOP;
    }
    else
    {
        /* Disable all the power supply analog circuits */
        p_instance_ctrl->p_reg->RDC3ALnRDSTP_b.ANSTP = RDC3AL_RD_CONVERT_DISABLE;

        /* Clear the BIST result, the sum-of-squares error counter and the latched error status */
        p_instance_ctrl->p_reg->RDC3ALnBIST1_b.BISTCL = 1U;
        p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.SQERST = 1U;
        p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.ERRST  = 1U;

        /* Re-enable all the power supply analog circuits */
        p_instance_ctrl->p_reg->RDC3ALnRDSTP_b.ANSTP = RDC3AL_RD_CONVERT_ENABLE;

        /* Reset the Ki component so that the tracking loop re-acquires the rotor angle */
        p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.KIRST = 1U;

        /* Wait at least 2 us before the KIRST bit can be set again */
        R_BSP_SoftwareDelay(2U, BSP_DELAY_UNITS_MICROSECONDS);

        /* The module is running again */
        p_instance_ctrl->module_status = RDC3AL_STATUS_RUN;
    }

    return return_val;
}                                      /* End of function R_RDC3AL_Reset */

/*******************************************************************************************************************//**
 * @} (end addtogroup RDC3AL)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]  p_ctrl                       Instance control block.
 * @param[in]  event                        Event code.
 **********************************************************************************************************************/
static void r_rdc3al_call_callback (rdc3al_instance_ctrl_t * p_ctrl, rdc_event_t event)
{
/* Get pointer to instance control block */
    rdc3al_instance_ctrl_t * p_instance_ctrl = (rdc3al_instance_ctrl_t *) p_ctrl;

    /* Setup parameters for the user-supplied callback function */
    rdc_callback_args_t callback_args = {0};

    /* Store callback arguments in non-secure memory and can be accessed by a non-secure callback function */
    rdc_callback_args_t * p_args = p_instance_ctrl->p_callback_memory;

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
    p_args->p_context = p_instance_ctrl->p_context;

    /* If the project is not Trustzone Secure, no need to change security state in order to call the callback */
    p_instance_ctrl->p_callback(p_args);

    if (NULL != p_instance_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_instance_ctrl->p_callback_memory = callback_args;
    }
}                                      /* End of function r_rdc3al_call_callback */

/***********************************************************************************************************************
 * Common ISR handler for all RDC3AL interrupts except Phi comparison interrupt.
 *
 * @param[in] event                         RDC3AL event to notify user callback
 **********************************************************************************************************************/
static void r_rdc3al_common_isr (rdc_event_t event)
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Return active interrupt vector number value */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting */
    R_BSP_IrqStatusClear(irq);

    rdc3al_instance_ctrl_t * p_instance_ctrl = (rdc3al_instance_ctrl_t *) R_FSP_IsrContextGet(irq);

    /* Invoke the callback function if it is set */
    if (NULL != p_instance_ctrl->p_callback)
    {
        r_rdc3al_call_callback(p_instance_ctrl, event);
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}                                      /* End of function r_rdc3al_common_isr */

/*******************************************************************************************************************//**
 * This function handle Phi comparison interrupt for RDC3AL.
 *
 * @param[in]  event                        Event that triggered the comparison match interrupt
 **********************************************************************************************************************/
static void r_rdc3al_phi_comparison_common_isr (rdc_event_t event)
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Scan end interrupt is pulse interrupt so clear the flag at beginning of isr */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    rdc3al_instance_ctrl_t * p_instance_ctrl = (rdc3al_instance_ctrl_t *) R_FSP_IsrContextGet(irq);
    uint32_t                 bit_shift       = 0U;

    /* Get target compared angle value */
    if (RDC_EVENT_PHI_COMPARISON_0 == event)
    {
        bit_shift = RDC3AL_PHICP0_INTCLR0_SFT;
    }
    else if (RDC_EVENT_PHI_COMPARISON_1 == event)
    {
        bit_shift = RDC3AL_PHICP0_INTCLR1_SFT;
    }
    else if (RDC_EVENT_PHI_COMPARISON_2 == event)
    {
        bit_shift = RDC3AL_PHICP0_INTCLR2_SFT;
    }
    else
    {
        /* Do nothing */
    }

    /* Clear Comparison Match Interrupt Flag */
    p_instance_ctrl->p_reg->RDC3ALnPHICP0 |= ((uint32_t) 1U << bit_shift);

    /* Call user callback function */
    if (NULL != p_instance_ctrl->p_callback)
    {
        r_rdc3al_call_callback(p_instance_ctrl, event);
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}                                                               /* End of function r_rdc3al_phi_comparison_common_isr */

/*******************************************************************************************************************//**
 * RDC3AL Phi comparison 0 Interrupt Handler (INTRDC3ALnCMP0).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3al_phi_comparison_0_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    r_rdc3al_phi_comparison_common_isr(RDC_EVENT_PHI_COMPARISON_0);
}                                                               /* End of function rdc3al_phi_comparison_0_isr */

/*******************************************************************************************************************//**
 * RDC3AL Phi comparison 1 Interrupt Handler (INTRDC3ALnCMP1).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3al_phi_comparison_1_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    r_rdc3al_phi_comparison_common_isr(RDC_EVENT_PHI_COMPARISON_1);
}                                                               /* End of function rdc3al_phi_comparison_1_isr */

/*******************************************************************************************************************//**
 * RDC3AL Phi comparison 2 Interrupt Handler (INTRDC3ALnCMP2).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3al_phi_comparison_2_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    r_rdc3al_phi_comparison_common_isr(RDC_EVENT_PHI_COMPARISON_2);
}                                                               /* End of function rdc3al_phi_comparison_2_isr */

/*******************************************************************************************************************//**
 * RDC3AL Fault Detection Interrupt Handler (INTRDC3ALnERR).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3al_fault_detection_isr (void)  /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Call common ISR with specific event */
    r_rdc3al_common_isr(RDC_EVENT_FAULT_DETECTION);
}                                                               /* End of function rdc3al_fault_detection_isr */

/*******************************************************************************************************************//**
 * RDC3AL Z phase Interrupt Handler (INTRDC3ALnENCZ).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3al_z_signal_isr (void)         /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    r_rdc3al_common_isr(RDC_EVENT_Z_SIGNAL);
}                                                               /* End of function rdc3al_z_signal_isr */

/*******************************************************************************************************************//**
 * RDC3AL Excitation zero-crossing Interrupt Handler (INTRDC3ALnEZC).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3al_zero_crossing_isr (void)    /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    r_rdc3al_common_isr(RDC_EVENT_ZERO_CROSSING);
}                                                               /* End of function rdc3al_zero_crossing_isr */

/*******************************************************************************************************************//**
 * RDC3AL Excitation Timer Interrupt Handler (INTRDC3ALnET).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3al_excitation_timer_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Call common ISR with specific event */
    r_rdc3al_common_isr(RDC_EVENT_EXCITATION_TIMER);
}                                                               /* End of function rdc3al_excitation_timer_isr */

/*******************************************************************************************************************//**
 * RDC3AL BIST completion Interrupt Handler (INTRDC3ALnBE).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3al_bist_complete_isr (void)    /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    r_rdc3al_common_isr(RDC_EVENT_BIST_COMPLETE);
}                                                               /* End of function rdc3al_bist_complete_isr */

/***********************************************************************************************************************
 * Excitation timer
 *
 * @param[in]  p_instance_ctrl              Instance control block.
 **********************************************************************************************************************/
static void r_rdc3al_excitation_timer (rdc3al_instance_ctrl_t * const p_instance_ctrl)
{
    rdc3al_extended_cfg_t const * p_extend = (rdc3al_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Excitation Zero-Crossing Signal */
    p_instance_ctrl->p_reg->RDC3ALnETEN_b.REFETSL = (uint32_t) (p_extend->excitation_timer_cfg.zero_excitation_source);

    /* Event Generation Timer */
    p_instance_ctrl->p_reg->RDC3ALnETMCNT_b.RLD = p_extend->excitation_timer_cfg.et_reload_time;

    /* Period Measurement Timer - Excitation Period Error Detection */
    p_instance_ctrl->p_reg->RDC3ALnETCAP_b.CMP = p_extend->excitation_timer_cfg.et_compare_value;
}                                      /* End of function r_rdc3al_excitation_timer */

/***********************************************************************************************************************
 * Error detection
 *
 * @param[in]  p_instance_ctrl              Instance control block.
 **********************************************************************************************************************/
static void r_rdc3al_error_detection (rdc3al_instance_ctrl_t * const p_instance_ctrl)
{
    rdc3al_extended_cfg_t const * p_extend = (rdc3al_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Disable/Enable view errors when they occur */
    if (RDC3AL_VIEW_ERROR_SEL_ENABLED == p_extend->err_detect_cfg.view_error_sel)
    {
        p_instance_ctrl->p_reg->RDC3ALnDIAG2 = 0x0U;
    }
    else if (RDC3AL_VIEW_ERROR_SEL_DISABLE == p_extend->err_detect_cfg.view_error_sel)
    {
        p_instance_ctrl->p_reg->RDC3ALnDIAG2 = RDC3AL_MASK_BIT_DIAG2;
    }
    else
    {
        /* Do nothing */
    }

    /* Resolver signal error - Setting the threshold for use in detecting errors */
    p_instance_ctrl->p_reg->RDC3ALnDIAG0_b.EXCETH = p_extend->err_detect_cfg.rsv_sign_err_threshold;

    /* Resolver signal disconnect error - Setting the threshold for use in detecting disconnect */
    if ((uint32_t) RDC3AL_SENS_CFG_VR_RESOLVER == p_instance_ctrl->p_reg->RDC3ALnREF_b.SENS)
    {
        /* VR resolver is used */
        p_instance_ctrl->p_reg->RDC3ALnDIAG0_b.SGBTH = p_extend->err_detect_cfg.disconnect_err_vr_threshold;
    }
    else
    {
        /* DC resolver is used */
        p_instance_ctrl->p_reg->RDC3ALnDIAG0_b.SGBDTH = p_extend->err_detect_cfg.disconnect_err_dc_threshold;
    }

    /* R/D conversion error - Select the conversion error detection circuit and time */
    p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.CVEDS = p_extend->err_detect_cfg.conv_err_det_circuit;

    if ((uint16_t) RDC_LONG_BIST_EVENT_ERR_CONV == p_extend->bist_cfg.long_bist_event)
    {
        p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.EDPS = (uint32_t) RDC3AL_ERR_DET_TIME_5_MS;
    }
    else
    {
        p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.EDPS = (uint32_t) p_extend->err_detect_cfg.conv_err_det_time;
    }

    /* Two path comparison conversion error - Setting the threshold in comparison of conversion between loop0 and loop1 */
    p_instance_ctrl->p_reg->RDC3ALnDIAG0_b.P2ANT = (uint32_t) p_extend->err_detect_cfg.two_paths_conv_err_threshold;

    /* Resolver signal Power/ground short error - Selects the timing to start detection of a power/ground short error */
    p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.VGASL = (uint32_t) p_extend->err_detect_cfg.short_circuit_timing;

    /* Square-sum amplitude error */
    p_instance_ctrl->p_reg->RDC3ALnDIAG3_b.SQLTH = p_extend->err_detect_cfg.ss_lo_threshold;
    p_instance_ctrl->p_reg->RDC3ALnDIAG3_b.SQHTH = p_extend->err_detect_cfg.ss_up_threshold;
    p_instance_ctrl->p_reg->RDC3ALnDIAG4_b.SQCTH = (uint32_t) p_extend->err_detect_cfg.ss_co_threshold;
}                                      /* End of function r_rdc3al_error_detection */

/***********************************************************************************************************************
 * Execute Self-test
 *
 * @param[in]  p_instance_ctrl              Instance control block.
 * @param[in]  bist_event                   BIST event.
 *
 * @retval FSP_SUCCESS                      BIST execute successfully.
 * @retval FSP_ERR_INVALID_HW_CONDITION     BIST execute fail.
 **********************************************************************************************************************/
static fsp_err_t r_rdc3al_execute_self_test (rdc3al_instance_ctrl_t * const p_instance_ctrl, uint16_t bist_event)
{
    rdc3al_extended_cfg_t const * p_extend = (rdc3al_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    fsp_err_t return_val  = FSP_SUCCESS;
    uint32_t  bist_result = 0U;

    /* Backup data */
    uint32_t const backup_agcd   = p_instance_ctrl->p_reg->RDC3ALnPI1_b.AGCD;
    uint32_t const backup_einten = p_instance_ctrl->p_reg->RDC3ALnENC0_b.EINTEN;
    uint32_t const backup_vgasl  = p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.VGASL;
    uint32_t const backup_sinpo  = p_instance_ctrl->p_reg->RDC3ALnSCCOR0_b.SINPO;
    uint32_t const backup_cospo  = p_instance_ctrl->p_reg->RDC3ALnSCCOR0_b.COSPO;
    uint32_t const backup_pgax1  = p_instance_ctrl->p_reg->RDC3ALnRDSTP_b.PGAX1;
    uint32_t const backup_atmnt0 = p_instance_ctrl->p_reg->RDC3ALnATMNT0;

    /* Enable the AGCON function */
    p_instance_ctrl->p_reg->RDC3ALnPI1_b.AGCD    = (uint32_t) RDC3AL_AGCON_FUNCTION_ENABLE;
    p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.KIRST = 1U;
    R_BSP_SoftwareDelay(5, BSP_DELAY_UNITS_MILLISECONDS);

    /* Disable Error Detection interrupt */
    p_instance_ctrl->p_reg->RDC3ALnENC0_b.EINTEN = (uint32_t) RDC3AL_ERROR_DETECTION_INT_DISABLE;

    /* Disable Power/Ground Short Error */
    p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.VGASL = (uint32_t) RDC3AL_ERR_SHORT_CIRCUIT_TIMING_NO_DETECT;

    /* Read the VGFLG bit as 0 */
    FSP_HARDWARE_REGISTER_WAIT(p_instance_ctrl->p_reg->RDC3ALnDGOUT0_b.VGFLG, 0U);

    /* Sine and Cosine Angle Correction */
    p_instance_ctrl->p_reg->RDC3ALnSCCOR0_b.SINPO = (uint32_t) RDC3AL_ANGLE_SINE_CORRECTION_NO_CORRECTION;
    p_instance_ctrl->p_reg->RDC3ALnSCCOR0_b.COSPO = (uint32_t) RDC3AL_ANGLE_COSINE_CORRECTION_NO_CORRECTION;

    /* PGA setting for normal gain */
    p_instance_ctrl->p_reg->RDC3ALnRDSTP_b.PGAX1 = (uint32_t) RDC3AL_PGA_GAIN_NORMAL;

    /* Set input gain resistance defaults */
    p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.IRSS0 = 1U;
    p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.IRSS1 = 0U;
    p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.IRSC  = (uint32_t) RDC3AL_INPUT_GAIN_RES_VAL_TYP_0;

    /* Set excitation buffer defaults */
    p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.EXOC   = (uint32_t) RDC3AL_EXC_MANUAL_OUT_VAL_TYP_0;
    p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.EXOS   = (uint32_t) RDC3AL_EXC_OUTPUT_MODE_MANUAL_SET;
    p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.EAATSP = 1U;

    /* Clear the count value before running sum-of-squares amplitude detection BIST */
    if (((uint16_t) RDC_SHORT_BIST_EVENT_ERR_SS_LOW == bist_event) ||
        ((uint16_t) RDC_SHORT_BIST_EVENT_ERR_SS_HIGH == bist_event))
    {
        p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.SQERST = 1U;
    }

    /* Clear the previous BIST result before executing a new one */
    p_instance_ctrl->p_reg->RDC3ALnBIST1_b.BISTCL = 1U;

    /* Select the BIST to be executed */
    p_instance_ctrl->p_reg->RDC3ALnBIST1_b.BCON = bist_event;

    /* Execute the BIST */
    p_instance_ctrl->p_reg->RDC3ALnBIST1_b.BEXE = 1U;

    /* Wait until the BIST execution completes */
    R_BSP_SoftwareDelay(20, BSP_DELAY_UNITS_MILLISECONDS);
    FSP_HARDWARE_REGISTER_WAIT(p_instance_ctrl->p_reg->RDC3ALnBIST0_b.BSTF, 0U);

    /* Read the result of the BIST */
    bist_result = p_instance_ctrl->p_reg->RDC3ALnBIST0_b.BISTCD;

    if (p_instance_ctrl->p_reg->RDC3ALnBIST1_b.BCON == bist_result)
    {
        return_val = FSP_SUCCESS;
    }
    else
    {
        return_val = FSP_ERR_INVALID_HW_CONDITION;
    }

    /* In the conversion error BIST, write 1 to the KIRST bit after reading the result. */
    if ((uint16_t) RDC_LONG_BIST_EVENT_ERR_CONV == bist_event)
    {
        p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.KIRST = 1U;

        /* Wait at least 2 us */
        R_BSP_SoftwareDelay(2, BSP_DELAY_UNITS_MICROSECONDS);
    }

    /* Stop BIST */
    p_instance_ctrl->p_reg->RDC3ALnBIST1_b.BCON = RDC3AL_BIST_DISABLE;

    /* Clear the result and errors */
    p_instance_ctrl->p_reg->RDC3ALnBIST1_b.BISTCL = 1U;
    p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.SQERST = 1U;
    p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.ERRST  = 1U;

    /* Restore the AGCON function only when it was changed to execute the BIST */
    if ((uint32_t) RDC3AL_AGCON_FUNCTION_ENABLE != backup_agcd)
    {
        p_instance_ctrl->p_reg->RDC3ALnPI1_b.AGCD = backup_agcd;

        /* The KIRST bit must be written after the AGCD setting has been changed */
        p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.KIRST = 1U;

        /* Wait for the configured settling time */
        R_BSP_SoftwareDelay(p_extend->pi_compensator_cfg.settling_time, BSP_DELAY_UNITS_MILLISECONDS);
    }

    /* Restore Interrupt Enable */
    p_instance_ctrl->p_reg->RDC3ALnENC0_b.EINTEN = backup_einten;

    /* Restore Power/Ground Short Detection */
    p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.VGASL = backup_vgasl;

    /* Restore Angle Correction */
    p_instance_ctrl->p_reg->RDC3ALnSCCOR0_b.SINPO = backup_sinpo;
    p_instance_ctrl->p_reg->RDC3ALnSCCOR0_b.COSPO = backup_cospo;

    /* Re-apply the configured conversion error detection time */
    if ((uint16_t) RDC_LONG_BIST_EVENT_ERR_CONV == bist_event)
    {
        p_instance_ctrl->p_reg->RDC3ALnDIAG1_b.EDPS = (uint32_t) p_extend->err_detect_cfg.conv_err_det_time;
    }

    /* Restore PGA Gain */
    p_instance_ctrl->p_reg->RDC3ALnRDSTP_b.PGAX1 = backup_pgax1;

    /* Restore Amplitude Adjustment Settings */
    p_instance_ctrl->p_reg->RDC3ALnATMNT0 = backup_atmnt0;

    /* Wait for recovery from the BIST */
    R_BSP_SoftwareDelay(10, BSP_DELAY_UNITS_MILLISECONDS);

    return return_val;
}                                      /* End of function r_rdc3al_execute_self_test */

/***********************************************************************************************************************
 * Execute ADC software BIST
 *
 * @param[in]  p_instance_ctrl              Instance control block.
 *
 * @retval FSP_SUCCESS                      ADC software BIST execute successfully.
 * @retval FSP_ERR_INVALID_HW_CONDITION     ADC software BIST execute fail.
 **********************************************************************************************************************/
static fsp_err_t r_rdc3al_execute_adc_software_bist (rdc3al_instance_ctrl_t * const p_instance_ctrl, uint16_t dac_code)
{
    fsp_err_t return_val      = FSP_SUCCESS;
    uint32_t  original_datsel = 0U;
    uint16_t  adc_result      = 0U;
    int32_t   diff            = 0;

    original_datsel = p_instance_ctrl->p_reg->RDC3ALnTBUS_b.DATSEL;

    /* Set the data to be output to DATA bits */
    p_instance_ctrl->p_reg->RDC3ALnTBUS_b.DATSEL = (uint32_t) RDC3AL_DATA_SELECT_ADC_SOFTWARE_BIST;

    /* Enable the ADC software BIST */
    p_instance_ctrl->p_reg->RDC3ALnADSTD1_b.ADSFBMD = 1U;

    /* Set the DAC code */
    p_instance_ctrl->p_reg->RDC3ALnADSTD1_b.ADSFBIN = (uint32_t) dac_code;

    /* Wait for 2 us */
    R_BSP_SoftwareDelay(2, BSP_DELAY_UNITS_MICROSECONDS);

    /* Read ADC result */
    adc_result = (uint16_t) p_instance_ctrl->p_reg->RDC3ALnTBUS_b.DATA;

    /* Check if result is within tolerance */
    diff = (int32_t) adc_result - (int32_t) dac_code;

    if (0 > diff)
    {
        diff = -diff;
    }

    if (RDC3AL_ADC_SOFTWARE_BIST_TOLERANCE < diff)
    {
        /* ADC Software BIST Fail */
        return_val = FSP_ERR_INVALID_HW_CONDITION;
    }
    else
    {
        /* ADC Software BIST Pass */
        return_val = FSP_SUCCESS;
    }

    /* Disable the ADC software BIST */
    p_instance_ctrl->p_reg->RDC3ALnADSTD1_b.ADSFBMD = 0U;

    /* Restore the original DATSEL setting */
    p_instance_ctrl->p_reg->RDC3ALnTBUS_b.DATSEL = original_datsel;

    return return_val;
}                                      /* End of function r_rdc3al_execute_adc_software_bist */

/***********************************************************************************************************************
 * Execute power_on BIST
 *
 * @param[in]  p_instance_ctrl              Instance control block.
 * @param[in]  bist_event                   BIST event.
 *
 * @retval FSP_SUCCESS                      BIST execute successfully.
 * @retval FSP_ERR_INVALID_HW_CONDITION     BIST execute fail.
 **********************************************************************************************************************/
static fsp_err_t r_rdc3al_execute_power_on_bist (rdc3al_instance_ctrl_t * const p_instance_ctrl, uint16_t bist_event)
{
    fsp_err_t return_val = FSP_SUCCESS;

    for (uint16_t event_id = 0U; event_id < RDC3AL_BIST_MAX_EVENT; event_id++)
    {
        uint16_t const event_mask = (uint16_t) ((uint16_t) 1U << event_id);
        if (0U != (bist_event & event_mask))
        {
            return_val = r_rdc3al_execute_self_test(p_instance_ctrl, event_id);
            if (FSP_SUCCESS != return_val)
            {
                break;
            }
        }
    }

    return return_val;
}                                      /* End of function r_rdc3al_execute_power_on_bist */

/***********************************************************************************************************************
 * Validate Short-period BIST
 *
 * @param[in]  bist_event                   BIST event.
 *
 * @retval true                             Short-period BIST event.
 * @retval false                            Not Short-period BIST event.
 **********************************************************************************************************************/
static bool r_rdc3al_is_valid_short_period_bist (rdc_short_bist_event_t bist_event)
{
    bool is_valid = false;

    switch (bist_event)
    {
        case RDC_SHORT_BIST_EVENT_DISABLED:
        case RDC_SHORT_BIST_EVENT_ERR_SS_LOW:
        case RDC_SHORT_BIST_EVENT_ERR_SS_HIGH:
        case RDC_SHORT_BIST_EVENT_ADBIST:
        case RDC_SHORT_BIST_EVENT_ERR_SIG:
        case RDC_SHORT_BIST_EVENT_ERR_SIG_DISC_COS:
        case RDC_SHORT_BIST_EVENT_ERR_SIG_DISC_SIN:
        case RDC_SHORT_BIST_EVENT_ERR_POWER_SHORT:
        case RDC_SHORT_BIST_EVENT_ERR_GROUND_SHORT:
        {
            /* Valid short-period BIST event */
            is_valid = true;
            break;
        }

        default:
        {
            /* Invalid short-period BIST event */
            is_valid = false;
            break;
        }
    }

    return is_valid;
}                                      /* End of function r_rdc3al_is_valid_short_period_bist */

/***********************************************************************************************************************
 * Enable configured RDC3AL interrupts
 *
 * @param[in]  p_instance_ctrl              Instance control block.
 **********************************************************************************************************************/
static void r_rdc3al_interrupt_enable (rdc3al_instance_ctrl_t * const p_instance_ctrl)
{
    for (uint8_t i = 0U; i < (uint8_t) RDC_EVENT_MAX; i++) /* PRQA S 1710 EOF # Advisory D-4.5 */
    {
        if ((FSP_INVALID_VECTOR != p_instance_ctrl->p_cfg->p_interrupt_cfg[i].irq) &&
            (BSP_IRQ_DISABLED != p_instance_ctrl->p_cfg->p_interrupt_cfg[i].ipl))
        {
            /* Enable the configured RDC3AL interrupt */
            R_BSP_IrqCfgEnable(p_instance_ctrl->p_cfg->p_interrupt_cfg[i].irq,
                               p_instance_ctrl->p_cfg->p_interrupt_cfg[i].ipl,
                               p_instance_ctrl);
        }
    }
}                                      /* End of function r_rdc3al_interrupt_enable */

/***********************************************************************************************************************
 * Disable configured RDC3AL interrupts
 *
 * @param[in]  p_instance_ctrl              Instance control block.
 **********************************************************************************************************************/
static void r_rdc3al_interrupt_disable (rdc3al_instance_ctrl_t * const p_instance_ctrl)
{
    for (uint8_t i = 0U; i < (uint8_t) RDC_EVENT_MAX; i++)
    {
        if ((FSP_INVALID_VECTOR != p_instance_ctrl->p_cfg->p_interrupt_cfg[i].irq) &&
            (BSP_IRQ_DISABLED != p_instance_ctrl->p_cfg->p_interrupt_cfg[i].ipl))
        {
            /* Disable the configured RDC3AL interrupt */
            R_BSP_IrqDisable(p_instance_ctrl->p_cfg->p_interrupt_cfg[i].irq);
        }
    }
}                                      /* End of function r_rdc3al_interrupt_disable */

/***********************************************************************************************************************
 * Excitation signal configuration
 *
 * @param[in]  p_instance_ctrl              Instance control block
 * @param[in]  p_extend                     Extended instance control block
 **********************************************************************************************************************/
static void r_rdc3al_excitation_signal_config (rdc3al_instance_ctrl_t * const      p_instance_ctrl,
                                               rdc3al_extended_cfg_t const * const p_extend)
{
    float const excitation_frequency = p_extend->excitation_signal_cfg.exc_signal_frequency;

    /* Select the excitation signal source */
    p_instance_ctrl->p_reg->RDC3ALnREF_b.EXIO = (uint32_t) p_extend->excitation_signal_cfg.rso_com_pins_signal_sel;

    /* Configure excitation frequency */
    if ((RDC3AL_EXFS_15KHZ == p_extend->excitation_signal_cfg.exfs) &&
        (RDC3AL_EXFS2_15KHZ == p_extend->excitation_signal_cfg.exfs2))
    {
        /* Excitation frequency is equal to 15 kHz */
        p_instance_ctrl->p_reg->RDC3ALnREF_b.EXF15 = RDC3AL_EXCITATION_FREQ_IS_EQUAL_15KHZ;
    }
    else
    {
        p_instance_ctrl->p_reg->RDC3ALnREF_b.EXFS  = p_extend->excitation_signal_cfg.exfs;
        p_instance_ctrl->p_reg->RDC3ALnREF_b.EXFS2 = p_extend->excitation_signal_cfg.exfs2;

        /* Excitation frequency is not equal to 15 kHz */
        p_instance_ctrl->p_reg->RDC3ALnREF_b.EXF15 = RDC3AL_EXCITATION_FREQ_NOT_EQUAL_15KHZ;
    }

    /* Set the averaging method */
    if (RDC3AL_EXCITATION_FREQ_30KHZ > excitation_frequency)
    {
        /* Excitation frequency is less than 30 kHz */
        p_instance_ctrl->p_reg->RDC3ALnDCUR0_b.AVE4 = RDC3AL_AVERAGING_1;
    }
    else
    {
        /* Excitation frequency is equal to or higher than 30 kHz */
        p_instance_ctrl->p_reg->RDC3ALnDCUR0_b.AVE4 = RDC3AL_AVERAGING_2;
    }
}                                      /* End of function r_rdc3al_excitation_signal_config */

/***********************************************************************************************************************
 * Tracking-loop configuration
 *
 * @param[in]  p_instance_ctrl              Instance control block
 * @param[in]  p_extend                     Extended instance control block
 **********************************************************************************************************************/
static void r_rdc3al_tracking_loop_config (rdc3al_instance_ctrl_t * const      p_instance_ctrl,
                                           rdc3al_extended_cfg_t const * const p_extend)
{
    /* Select the required sensor */
    p_instance_ctrl->p_reg->RDC3ALnREF_b.SENS = (uint32_t) p_extend->req_sens_selection;

    /* Configure excitation component extraction */
    p_instance_ctrl->p_reg->RDC3ALnREF_b.REFXS = (uint32_t) p_extend->exc_component_extract_cfg.exc_comp_extract;

    p_instance_ctrl->p_reg->RDC3ALnREF_b.PLSNFS =
        (uint32_t) p_extend->exc_component_extract_cfg.exc_extract_noise_filter;

    /* Select the PI compensator setting method */
    p_instance_ctrl->p_reg->RDC3ALnPI0_b.BWCS = (uint32_t) p_extend->pi_compensator_cfg.pi_compensator_method;

    if (RDC3AL_PI_COMPENSATOR_METHOD_AUTO_SET_COEF == p_extend->pi_compensator_cfg.pi_compensator_method)
    {
        /* Setting the bandwidth for PI compensator */
        p_instance_ctrl->p_reg->RDC3ALnPI0_b.LPGS = (uint32_t) p_extend->pi_compensator_cfg.pi_compensator_bandwidth;
    }
    else
    {
        /* Select ERR Deviation Weighting */
        p_instance_ctrl->p_reg->RDC3ALnPI0_b.DVW = (uint32_t) p_extend->pi_compensator_cfg.err_deviation_weight;

        /* Selects Control Variation Determination Clock */
        p_instance_ctrl->p_reg->RDC3ALnPI0_b.DEVCK = (uint32_t) p_extend->pi_compensator_cfg.ctrl_var_determin_clk;

        /* Select Ki Gain */
        p_instance_ctrl->p_reg->RDC3ALnPI0_b.KIS = (uint32_t) p_extend->pi_compensator_cfg.ki_gain_sel;

        /* Selects Kp Gain */
        p_instance_ctrl->p_reg->RDC3ALnPI0_b.KPS = (uint32_t) p_extend->pi_compensator_cfg.kp_gain_sel;

        /* Kp Gain Quadruple */
        p_instance_ctrl->p_reg->RDC3ALnPI0_b.KPF = (uint32_t) p_extend->pi_compensator_cfg.kp_gain_quad;

        /* Select Kv Gain method */
        p_instance_ctrl->p_reg->RDC3ALnPI0_b.KVMS = (uint32_t) p_extend->pi_compensator_cfg.kv_gain_method_sel;

        /* Select Low Kv Gain */
        p_instance_ctrl->p_reg->RDC3ALnPI0_b.LKVS = (uint32_t) p_extend->pi_compensator_cfg.low_kv_gain_sel;

        /* Select High Kv Gain */
        p_instance_ctrl->p_reg->RDC3ALnPI0_b.HKVS = (uint32_t) p_extend->pi_compensator_cfg.high_kv_gain_sel;
    }

    /* Set maximum angular velocity */
    p_instance_ctrl->p_reg->RDC3ALnPI1_b.MAXV = (uint32_t) p_extend->max_angular_veloc;

    /* Configure forced gain control restriction */
    p_instance_ctrl->p_reg->RDC3ALnPI1_b.AGDS = (uint32_t) p_extend->agcon_cfg.agc_kv_gain_trans_restrict;
}                                      /* End of function r_rdc3al_tracking_loop_config */

/***********************************************************************************************************************
 * Compare match configuration
 *
 * @param[in]  p_instance_ctrl              Instance control block
 * @param[in]  p_extend                     Extended instance control block
 **********************************************************************************************************************/
static void r_rdc3al_compare_match_config (rdc3al_instance_ctrl_t * const      p_instance_ctrl,
                                           rdc3al_extended_cfg_t const * const p_extend)
{
    uint32_t const angle_shift = (uint32_t) RDC_CONVERSION_RESOLUTION_16_BIT -
                                 (uint32_t) p_instance_ctrl->p_cfg->resolution;

    /* Set PHI angle compare */
    p_instance_ctrl->p_reg->RDC3ALnPHICP1_b.CMP0 =
        ((uint32_t) p_extend->compare_match_int_cfg.compare_angle_degree.compare_angle_degree0 << angle_shift);

    p_instance_ctrl->p_reg->RDC3ALnPHICP1_b.CMP1 =
        ((uint32_t) p_extend->compare_match_int_cfg.compare_angle_degree.compare_angle_degree1 << angle_shift);

    p_instance_ctrl->p_reg->RDC3ALnPHICP2_b.CMP2 =
        ((uint32_t) p_extend->compare_match_int_cfg.compare_angle_degree.compare_angle_degree2 << angle_shift);

    /* Select type of compare match interrupt */
    p_instance_ctrl->p_reg->RDC3ALnPHICP0_b.IRS =
        (uint32_t) p_extend->compare_match_int_cfg.match_interrupt_type;

    /* Enable/Disable hysteresis output */
    p_instance_ctrl->p_reg->RDC3ALnENC0_b.HYSS =
        (uint32_t) p_extend->compare_match_int_cfg.hysteresis_output;

    /* Set the number of encoder poles */
    p_instance_ctrl->p_reg->RDC3ALnENC0_b.XUVW =
        (uint32_t) p_extend->encoder_pulse_output_cfg.encoder_pulse_pole_sel;
}                                      /* End of function r_rdc3al_compare_match_config */

/***********************************************************************************************************************
 * Monitor and AGCON configuration
 *
 * @param[in]  p_instance_ctrl              Instance control block
 * @param[in]  p_extend                     Extended instance control block
 **********************************************************************************************************************/
static void r_rdc3al_monitor_and_agcon_config (rdc3al_instance_ctrl_t * const      p_instance_ctrl,
                                               rdc3al_extended_cfg_t const * const p_extend)
{
    /* Configure monitored output pins */
    p_instance_ctrl->p_reg->RDC3ALnRDSTP_b.MNTC = (uint32_t) p_extend->monitor_func_cfg.sin_cos_monitor_pins;

    /* Configure angular velocity measuring period */
    p_instance_ctrl->p_reg->RDC3ALnTBUS_b.OMGPTC = (uint32_t) p_extend->monitor_func_cfg.angvel_measure_period;

    /* Configure angular velocity output fixing */
    p_instance_ctrl->p_reg->RDC3ALnENC0_b.OMGLTSL = (uint32_t) p_extend->monitor_func_cfg.angvel_output_fixed_sel;

    /* Configure PHI output fixing */
    p_instance_ctrl->p_reg->RDC3ALnENC0_b.PHILTSL = (uint32_t) p_extend->monitor_func_cfg.phi_output_fixed_sel;

    /* Configure short-period BIST recovery AGCON */
    p_instance_ctrl->p_reg->RDC3ALnPI1_b.SAGD = (uint32_t) p_extend->agcon_cfg.short_bist_recover;

    /* Configure initial Kv gain in AGCON state */
    p_instance_ctrl->p_reg->RDC3ALnPI1_b.AGST = (uint32_t) p_extend->agcon_cfg.short_bist_initial_agc_gain;

    /* Configure AGC high gain limit */
    p_instance_ctrl->p_reg->RDC3ALnPI1_b.HKVLM = (uint32_t) p_extend->agcon_cfg.agc_high_gain_limit;

    /* Configure AGC low gain limit */
    p_instance_ctrl->p_reg->RDC3ALnPI1_b.LKVLM = (uint32_t) p_extend->agcon_cfg.agc_low_gain_limit;
}                                      /* End of function r_rdc3al_monitor_and_agcon_config */

/***********************************************************************************************************************
 * Auto amplitude configuration
 *
 * @param[in]  p_instance_ctrl              Instance control block
 * @param[in]  p_extend                     Extended instance control block
 **********************************************************************************************************************/
static void r_rdc3al_auto_amplitude_config (rdc3al_instance_ctrl_t * const      p_instance_ctrl,
                                            rdc3al_extended_cfg_t const * const p_extend)
{
    rdc3al_input_gain_res_type_t input_gain_res_mode = p_extend->auto_ampli_adj_cfg.input_gain_res_type_sel;

    uint32_t const igrt_signal = p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.IGRT;

    /* Check the trimming value set in the flash memory is valid or not */
    if ((RDC3AL_INPUT_GAIN_RES_TYPE_FROM_FLASH_TRIM == input_gain_res_mode) && (1U == igrt_signal))
    {
        input_gain_res_mode = RDC3AL_INPUT_GAIN_RES_TYPE_FROM_IRSC_DIRECT;
    }

    switch (input_gain_res_mode)
    {
        case RDC3AL_INPUT_GAIN_RES_TYPE_FROM_IRSC_DIRECT:
        {
            /* Select input gain resistance setting by IRSC register */
            p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.IRSS0 = 1U;
            p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.IRSS1 = 0U;

            /* Set the input gain resistance value */
            p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.IRSC = (uint32_t) p_extend->auto_ampli_adj_cfg.input_gain_res_val;
            break;
        }

        case RDC3AL_INPUT_GAIN_RES_TYPE_RES_AUTO_ADJUST:
        {
            /* Automatically adjusted input gain resistance value */
            p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.IRSS1 = 1U;
            break;
        }

        case RDC3AL_INPUT_GAIN_RES_TYPE_FROM_FLASH_TRIM:
        default:
        {
            /* Select input gain resistance setting from flash memory */
            p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.IRSS0 = 0U;
            p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.IRSS1 = 0U;
            break;
        }
    }

    /* Configure excitation amplitude automatic adjustment order */
    p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.EAAOD =
        (uint32_t) p_extend->auto_ampli_adj_cfg.exc_ampli_auto_adj_ord_sel;

    /* Select input gain resistance adjustment output */
    p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.EXOS =
        (uint32_t) p_extend->auto_ampli_adj_cfg.exc_out_mode;

    /* Select excitation amplitude sum-of-squares judgment time */
    p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.SQJGT =
        (uint32_t) p_extend->auto_ampli_adj_cfg.exc_ampli_squar_jud_time;

    /* Set the manual excitation output value */
    p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.EXOC =
        (uint32_t) p_extend->auto_ampli_adj_cfg.manual_exc_out_val;

    /* Enable/Disable stopping automatic amplitude adjustment */
    p_instance_ctrl->p_reg->RDC3ALnATMNT0_b.EADSTS =
        (uint32_t) p_extend->auto_ampli_adj_cfg.exc_ampli_auto_adj_stop_set;
}                                      /* End of function r_rdc3al_auto_amplitude_config */

/***********************************************************************************************************************
 * Sine Cosine Correction configuration
 *
 * @param[in]  p_instance_ctrl              Instance control block
 * @param[in]  p_extend                     Extended instance control block
 **********************************************************************************************************************/
static void r_rdc3al_sin_cos_correction_config (rdc3al_instance_ctrl_t * const      p_instance_ctrl,
                                                rdc3al_extended_cfg_t const * const p_extend)
{
    /* ADC noise elimination */
    p_instance_ctrl->p_reg->RDC3ALnSCCOR1_b.GNCND =
        (uint32_t) p_extend->sin_cos_correction_cfg.adc_noise_elimination_select;

    p_instance_ctrl->p_reg->RDC3ALnSCCOR1_b.SGLMD =
        (uint32_t) p_extend->sin_cos_correction_cfg.adc_stucking_detection_select;

    p_instance_ctrl->p_reg->RDC3ALnSCCOR1_b.GNCNS =
        (uint32_t) p_extend->sin_cos_correction_cfg.adc_noise_elimination_threshold;

    p_instance_ctrl->p_reg->RDC3ALnSCCOR1_b.GNJSP =
        (uint32_t) p_extend->sin_cos_correction_cfg.adc_noise_elimination_compare_sel;

    p_instance_ctrl->p_reg->RDC3ALnSCCOR1_b.NSRSL =
        (uint32_t) p_extend->sin_cos_correction_cfg.adc_noise_elimination_target_sel;

    /* Sine and cosine gain correction */
    p_instance_ctrl->p_reg->RDC3ALnSCCOR1_b.GNCSL =
        (uint32_t) p_extend->sin_cos_correction_cfg.gain_correction_type_sel;

    p_instance_ctrl->p_reg->RDC3ALnSCCOR2_b.GNCNM =
        p_extend->sin_cos_correction_cfg.gain_correction_fixed_value;

    p_instance_ctrl->p_reg->RDC3ALnSCCOR1_b.GNCLT =
        (uint32_t) p_extend->sin_cos_correction_cfg.gain_correction_range_limit;

    /* Sine and cosine common-offset correction */
    p_instance_ctrl->p_reg->RDC3ALnSCCOR1_b.CMCSL =
        (uint32_t) p_extend->sin_cos_correction_cfg.offset_correction_type_sel;

    p_instance_ctrl->p_reg->RDC3ALnSCCOR3_b.CSOSN =
        p_extend->sin_cos_correction_cfg.offset_sine_fixed_value;

    p_instance_ctrl->p_reg->RDC3ALnSCCOR3_b.CCOSN =
        p_extend->sin_cos_correction_cfg.offset_cosine_fixed_value;

    p_instance_ctrl->p_reg->RDC3ALnSCCOR1_b.CMCLT =
        (uint32_t) p_extend->sin_cos_correction_cfg.offset_correction_range_limit;

    /* Sine and cosine phase correction */
    p_instance_ctrl->p_reg->RDC3ALnSCCOR1_b.PHCSL =
        (uint32_t) p_extend->sin_cos_correction_cfg.phase_correction_type_sel;

    p_instance_ctrl->p_reg->RDC3ALnSCCOR2_b.PHSNM =
        p_extend->sin_cos_correction_cfg.phase_sine_fixed_value;

    p_instance_ctrl->p_reg->RDC3ALnSCCOR2_b.PHCNM =
        p_extend->sin_cos_correction_cfg.phase_cosine_fixed_value;

    p_instance_ctrl->p_reg->RDC3ALnSCCOR1_b.PHCLT =
        (uint32_t) p_extend->sin_cos_correction_cfg.phase_correction_range_limit;

    /* Sine and cosine angle correction */
    p_instance_ctrl->p_reg->RDC3ALnSCCOR0_b.SINPO =
        (uint32_t) p_extend->sin_cos_correction_cfg.angle_sine_correction;

    p_instance_ctrl->p_reg->RDC3ALnSCCOR0_b.COSPO =
        (uint32_t) p_extend->sin_cos_correction_cfg.angle_cosine_correction;
}                                      /* End of function r_rdc3al_sin_cos_correction_config */

/***********************************************************************************************************************
 * Test Bus decode
 *
 * @param[in]  data_select                  Data select
 * @param[in]  raw                          Extended instance control block
 **********************************************************************************************************************/
static int32_t r_rdc3al_testbus_decode (rdc3al_data_select_t data_select, uint16_t raw)
{
    uint32_t valid_bits;
    bool     is_signed;
    uint32_t mask;
    uint32_t sign_bit;
    uint32_t range;
    uint32_t masked;
    int32_t  result;

    /* Select bit width and signedness */
    switch (data_select)
    {
        case RDC3AL_DATA_SELECT_SINE_ADC:
        case RDC3AL_DATA_SELECT_COS_ADC:
        {
            valid_bits = 13U;
            is_signed  = true;
            break;
        }

        case RDC3AL_DATA_SELECT_SIN_OFFSET:
        case RDC3AL_DATA_SELECT_COS_OFFSET:
        {
            valid_bits = 10U;
            is_signed  = true;
            break;
        }

        case RDC3AL_DATA_SELECT_VARIATION_VALUE:
        {
            valid_bits = 8U;
            is_signed  = true;
            break;
        }

        case RDC3AL_DATA_SELECT_ADC_SOFTWARE_BIST:
        {
            valid_bits = 12U;
            is_signed  = false;
            break;
        }

        case RDC3AL_DATA_SELECT_SS_1US:
        case RDC3AL_DATA_SELECT_SS_EXCITATION_PERIOD:
        default:
        {
            valid_bits = 16U;
            is_signed  = false;
            break;
        }
    }

    /* Limit raw value to the valid bits */
    mask   = (((uint32_t) 1U << valid_bits) - (uint32_t) 1U);
    masked = ((uint32_t) raw) & mask;

    /* The masked value fits in a positive int32_t (valid_bits <= 16) */
    result = (int32_t) masked;

    /* Sign-extend if the value is signed and the sign bit is set */
    if (is_signed)
    {
        sign_bit = ((uint32_t) 1U << (valid_bits - (uint32_t) 1U));
        if ((uint32_t) 0U != (masked & sign_bit))
        {
            range   = ((uint32_t) 1U << valid_bits);
            result -= (int32_t) range;
        }
    }

    return result;
}                                      /* End of function r_rdc3al_testbus_decode */
