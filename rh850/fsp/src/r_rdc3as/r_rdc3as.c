/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_rdc3as.h"                  /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define RDC3AS_ZERO                  (0U)
#define RDC3AS_ONE                   (1U)
#define RDC3AS_MASK_BIT_DIAG2        (0x00770000U)
#define RDC3AS_MASK_BIT_DGOUT        (0x11770000U)

/** "RDC3" in ASCII, used to determine if channel is open. */
#define RDC3AS_OPEN                  (0x52444333U)

/** "RDCS" in ASCII, used to determine if channel is started. */
#define RDC3AS_STARTED               (0x52444353U)
#define RDC3AS_STOPPED               (0x52444354U)
#define RDC3AS_CLOSE                 (0U)
#define RDC3AS_OMG_CORR_COEFF        (0.0698F)

/* Number of shifts to set the INTCLR bits */
#define RDC3AS_PHICP0_INTCLR0_SFT    (24U)
#define RDC3AS_PHICP0_INTCLR1_SFT    (25U)
#define RDC3AS_PHICP0_INTCLR2_SFT    (26U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Constant data
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void      rdc3as_call_callback(rdc3as_instance_ctrl_t * p_ctrl, rdc_event_t event);
static void      rdc3as_common_isr(rdc_event_t event);
static void      rdc3as_phi_comparison_common_isr(rdc_event_t event);
static void      rdc3as_error_detection(rdc3as_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t rdc3as_execute_self_test(rdc3as_instance_ctrl_t * const p_instance_ctrl);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3as_phi_comparison_0_isr(void); /* PRQA S 3449, 3451 EOF # DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void rdc3as_phi_comparison_1_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rdc3as_phi_comparison_2_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rdc3as_fault_detection_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rdc3as_z_signal_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rdc3as_zero_crossing_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rdc3as_excitation_timer_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rdc3as_bist_complete_isr(void);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/** RDC Implementation of RDC3AS Driver  */
const rdc_api_t g_rdc_on_rdc3as =      /* PRQA S 1502 # Advisory R-2.8 */
{
    .open       = R_RDC3AS_Open,       /* PRQA S 3635 EOF # Advisory R-17.12 */
    .start      = R_RDC3AS_Start,
    .posSpdCalc = R_RDC3AS_PosSpdCalc,
    .errorGet   = R_RDC3AS_ErrorGet,
    .infoGet    = R_RDC3AS_InfoGet,
    .compensationParameterUpdate = R_RDC3AS_CompensationParameterUpdate,
    .stop        = R_RDC3AS_Stop,
    .close       = R_RDC3AS_Close,
    .callbackSet = R_RDC3AS_CallbackSet,
    .reset       = R_RDC3AS_Reset,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RDC3AS
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Initialize the RDC3AS
 * Implements @ref rdc_api_t::open.
 * This function configures the RDC3AS's registers and sets up the necessary hardware configuration for operation.
 * It must be called before any other API interacting with the RDC3AS.
 * This function forces to set up hardware features (tracking loop).
 *
 * @retval FSP_SUCCESS                      Initialization was successful.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT         A required input unit is invalid.
 * @retval FSP_ERR_ALREADY_OPEN             The module is already open.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AS_Open (rdc_ctrl_t * const p_ctrl, rdc_cfg_t const * const p_cfg) /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    /* Get pointer to instance control structure */
    rdc3as_instance_ctrl_t * p_instance_ctrl = (rdc3as_instance_ctrl_t *) p_ctrl;  /* PRQA S 0316 EOF # Advisory R-11.5 */

#if (RDC3AS_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);                                           /* PRQA S 3432 EOF # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != (p_cfg->p_extend));
    FSP_ERROR_RETURN(RDC3AS_OPEN != (p_instance_ctrl->open), FSP_ERR_ALREADY_OPEN);
    FSP_ERROR_RETURN((1U >= (uint32_t) (p_cfg->unit)), FSP_ERR_INVALID_ARGUMENT)
#endif

    /* Get pointer to extended configuration structure */
    rdc3as_extended_cfg_t const * p_extend = (rdc3as_extended_cfg_t const *) p_cfg->p_extend;

    /* Store configuration pointer in control block */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Interrupt configuration */
    for (uint8_t i = 0U; i < (uint8_t) RDC_EVENT_MAX; i++)
    {
        if ((FSP_INVALID_VECTOR != p_cfg->p_interrupt_cfg[i].irq) &&
            (BSP_IRQ_DISABLED != p_cfg->p_interrupt_cfg[i].ipl))
        {
            /* Enable the configured RDC3AS interrupt. */
            R_BSP_IrqCfgEnable(p_cfg->p_interrupt_cfg[i].irq, p_cfg->p_interrupt_cfg[i].ipl, p_instance_ctrl);
        }
    }

    /* Get the RDC3AS unit base address and store to p_reg */
    /* Store user configuration and set the base register address */
    p_instance_ctrl->p_reg = R_RDC3ASn; /* PRQA S 0306 # Advisory R-11.4*/

    /* Get RDC3AS unit index */
    /* Map unit 0 to CLS[1] and unit 1 to CLS[0] using subtraction */
    uint8_t unit = (uint8_t) (1U - (uint32_t) p_cfg->unit);

    /* Map the pointer to the specific cluster registers for fast access */
    p_instance_ctrl->p_rdc3as_cls = &p_instance_ctrl->p_reg->CLS[unit];

    /* DSADC group delay setting */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDSST_b.DSDL = (uint32_t) p_extend->group_delay_setting; /* PRQA S 0662 EOF # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* DSADC output update frequency setting */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDSST_b.DSFQ = (uint32_t) p_extend->output_update_frequency_setting;

    /* Setting of the excitation signal to be input */
    /* Sensor Selection */
    if (RDC3AS_SENS_CFG_VR_RESOLVER == p_extend->req_sens_selection)
    {
        /* VR resolver is selected when EXIO = 0 and SENS = 1. */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnREF_b.SENS = RDC3AS_ONE;
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnREF_b.EXIO = RDC3AS_ZERO;
    }
    else
    {
        /* DC resolver is selected when EXIO = 1 and SENS = 0. */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnREF_b.SENS = RDC3AS_ZERO;
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnREF_b.EXIO = RDC3AS_ONE;
    }

    /* Setting excitation component extraction function */
    /* Enable/Disable excitation component extraction function */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnREF_b.REFXS = (uint32_t) p_extend->exc_component_extract_cfg.exc_comp_extract;

    /* Enable/Disable the noise filter for the excitation component extraction circuit */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnREF_b.PLSNFS =
        (uint32_t) p_extend->exc_component_extract_cfg.exc_extract_noise_filter;

    /* Input excitation phase signal selection bit */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnREF_b.REFINSL =
        (uint32_t) p_extend->excitation_signal_cfg.input_excitation_phase_signal;

    /* Excitation phase signal shape selection bit */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnREF_b.EXRFPSL =
        (uint32_t) p_extend->excitation_signal_cfg.excitation_phase_signal_shape;

    /* Excitation phase signal delay adjustment counter setting */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnREF_b.REFDLCT = (uint32_t) p_extend->excitation_signal_cfg.exc_delay_counter;

    /* Select the PI compensator setting method */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI0_b.BWCS = (uint32_t) p_extend->pi_compensator_cfg.pi_compensator_method;

    if (RDC3AS_PI_COMPENSATOR_METHOD_AUTO_SET_COEF == p_extend->pi_compensator_cfg.pi_compensator_method)
    {
        /* Setting the bandwidth for PI compensator */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI0_b.LPGS =
            (uint32_t) p_extend->pi_compensator_cfg.pi_compensator_bandwidth;
    }
    else
    {
        /* Select Kv Gain method */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI0_b.KVMS = (uint32_t) p_extend->pi_compensator_cfg.kv_gain_method_sel;

        /* Select ERR Deviation Weighting */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI0_b.DVW = (uint32_t) p_extend->pi_compensator_cfg.err_deviation_weight;

        /* Kp Gain Quadruple */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI0_b.KPF = (uint32_t) p_extend->pi_compensator_cfg.kp_gain_quad;

        /* Selects Kp Gain */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI0_b.KPS = (uint32_t) p_extend->pi_compensator_cfg.kp_gain_sel;

        /* Select Ki Gain */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI0_b.KIS = (uint32_t) p_extend->pi_compensator_cfg.ki_gain_sel;

        /* Selects Control Variation Determination Clock */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI0_b.DEVCK =
            (uint32_t) p_extend->pi_compensator_cfg.ctrl_var_determin_clk;

        /* Select Low Kv Gain */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI0_b.LKVS = (uint32_t) p_extend->pi_compensator_cfg.low_kv_gain_sel;

        /* Select High Kv Gain */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI0_b.HKVS = (uint32_t) p_extend->pi_compensator_cfg.high_kv_gain_sel;
    }

    /* Enable/Disable Short-Period BIST recovery AGCON */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI1_b.SAGD = (uint32_t) p_extend->agcon_cfg.short_bist_recover;

    /* Set the intial value for Kv gain in AGCON state */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI1_b.AGST = (uint32_t) p_extend->agcon_cfg.short_bist_initial_agc_gain;

    /* Setting of the restriction to be applied on the forced gain control function (AGCON) */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI1_b.AGDS = (uint32_t) p_extend->agcon_cfg.agc_kv_gain_trans_restrict;

    /* Set AGC High Gain Limit */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI1_b.HKVLM = (uint32_t) p_extend->agcon_cfg.agc_high_gain_limit;

    /* Set AGC Low Gain Limit */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI1_b.LKVLM = (uint32_t) p_extend->agcon_cfg.agc_low_gain_limit;

    /* Setting maximum angular velocity */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI1_b.MAXV = (uint32_t) p_extend->max_angular_veloc;

    /* Compare match interrupt */
    /* Set PHI angle compare */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnPHICP1_b.CMP0 =
        (uint32_t) (p_extend->compare_match_int_cfg.compare_angle_degree.compare_angle_degree0) <<
        ((uint32_t) RDC_CONVERSION_RESOLUTION_16_BIT - (uint32_t) p_cfg->resolution);
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnPHICP1_b.CMP1 =
        (uint32_t) (p_extend->compare_match_int_cfg.compare_angle_degree.compare_angle_degree1) <<
        ((uint32_t) RDC_CONVERSION_RESOLUTION_16_BIT - (uint32_t) p_cfg->resolution);
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnPHICP2_b.CMP2 =
        (uint32_t) (p_extend->compare_match_int_cfg.compare_angle_degree.compare_angle_degree2) <<
        ((uint32_t) RDC_CONVERSION_RESOLUTION_16_BIT - (uint32_t) p_cfg->resolution);

    /* Select Compare Match Interrupt */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnPHICP0_b.IRS =
        (uint32_t) p_extend->compare_match_int_cfg.match_interrupt_type;

    /* Setting PHI Output Fixing */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.PHILTSL = (uint32_t) p_extend->monitor_func_cfg.phi_output_fixed_sel;

    /* Setting Angular Velocity Fixing Output */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.OMGLTSL =
        (uint32_t) p_extend->monitor_func_cfg.angvel_output_fixed_sel;

    /* Setting PHI Fixing Selection on Error */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.PHIERLK = (uint32_t) p_extend->monitor_func_cfg.phi_error_lock_sel;

    /* Set numbers of poles */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.XUVW =
        (uint32_t) p_extend->encoder_pulse_output_cfg.encoder_pulse_pole_sel;

    /* Enable/Disable Hysteresis Output */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.HYSS = (uint32_t) p_extend->compare_match_int_cfg.hysteresis_output;

    /* Error Detection */
    rdc3as_error_detection(p_instance_ctrl);

    /* Excitation Timer */
    if (RDC3AS_USE_EXCITATION_TIMER_USED == p_extend->excitation_timer_cfg.use_excitation_timer)
    {
        /* Excitation Zero-Crossing Signal */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.REFETSL =
            (uint32_t) p_extend->excitation_timer_cfg.zero_excitation_source;

        /* Event Generation Timer */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnETMCNT_b.RLD =
            (uint32_t) p_extend->excitation_timer_cfg.et_reload_counter;

        /* Period Measurement Timer - Excitation Period Error Detection */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnETCAP_b.CMP = (uint32_t) p_extend->excitation_timer_cfg.et_compare_value;
    }

    /* Setting Angular Velocity Measuring Period */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnTBUS_b.OMGPTC = (uint32_t) p_extend->monitor_func_cfg.angvel_measure_period;

    /* RDC Data Select */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnTBUS_b.DATSEL = (uint32_t) p_extend->monitor_func_cfg.data_select;

    /* Sine and cosine correction function */
    /* Sine and cosine gain correction */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR1_b.GNCSL =
        (uint32_t) p_extend->sin_cos_correction_cfg.gain_correction_type_sel;
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR1_b.GNCLT =
        (uint32_t) p_extend->sin_cos_correction_cfg.gain_correction_range_limit;
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR2_b.GNCNM =
        (uint32_t) p_extend->sin_cos_correction_cfg.gain_correction_fixed_value;

    /* Sine and cosine phase correction */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR1_b.CMCSL =
        (uint32_t) p_extend->sin_cos_correction_cfg.offset_correction_type_sel;
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR1_b.CMCLT =
        (uint32_t) p_extend->sin_cos_correction_cfg.offset_correction_range_limit;
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR3_b.CSOSN =
        (uint32_t) p_extend->sin_cos_correction_cfg.offset_sine_fixed_value;
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR3_b.CCOSN =
        (uint32_t) p_extend->sin_cos_correction_cfg.offset_cosine_fixed_value;

    /* Sine and Cosine Phase Correction */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR1_b.PHCSL =
        (uint32_t) p_extend->sin_cos_correction_cfg.phase_correction_type_sel;
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR1_b.PHCLT =
        (uint32_t) p_extend->sin_cos_correction_cfg.phase_correction_range_limit;
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR2_b.PHSNM =
        (uint32_t) p_extend->sin_cos_correction_cfg.phase_sine_fixed_value;
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR2_b.PHCNM =
        (uint32_t) p_extend->sin_cos_correction_cfg.phase_cosine_fixed_value;

    /* Sine and Cosine Angle Correction */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR0_b.SINPO =
        (uint32_t) p_extend->sin_cos_correction_cfg.angle_sine_correction;
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR0_b.COSPO =
        (uint32_t) p_extend->sin_cos_correction_cfg.angle_cosine_correction;

    p_instance_ctrl->open = RDC3AS_OPEN;

    return FSP_SUCCESS;
}                                      /* End of function R_RDC3AS_Open */

/*******************************************************************************************************************//**
 * @brief This function start to enable RDC hardware operation.
 *
 * @note This function is blocking while waiting for RDC3AS settling,
 *       error-detection initialization, and BIST completion.
 * @retval FSP_SUCCESS                      RDC3AS started successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Execute BIST fail.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AS_Start (rdc_ctrl_t * const p_ctrl, rdc_cfg_t const * const p_cfg)
{
    /* Get pointer to instance control structure */
    rdc3as_instance_ctrl_t * p_instance_ctrl = (rdc3as_instance_ctrl_t *) p_ctrl;

    /* Return value */
    fsp_err_t return_val = FSP_SUCCESS;

#if (RDC3AS_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != (p_cfg->p_extend));
    FSP_ERROR_RETURN((RDC3AS_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
#endif

    /* Get pointer to extended configuration structure */
    rdc3as_extended_cfg_t const * p_extend = (rdc3as_extended_cfg_t const *) p_cfg->p_extend;

    /* Store configuration pointer in control block */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Execute BIST */
    if (RDC3AS_USE_BIST_USED == p_extend->bist_cfg.use_bist)
    {
        return_val = rdc3as_execute_self_test(p_instance_ctrl);
        if (FSP_SUCCESS != return_val)
        {
            return FSP_ERR_INVALID_HW_CONDITION;
        }
    }

    /* Enable/Disable the AGCON function */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI1_b.AGCD = (uint32_t) p_extend->agcon_cfg.agcon_func_setting;

    uint32_t settling_time = (uint32_t) p_extend->pi_compensator_cfg.settling_time;

    /* If AGCON function is enabled, set settling time to 5ms */
    if (RDC3AS_AGCON_FUNCTION_ENABLE == p_extend->agcon_cfg.agcon_func_setting)
    {
        /* Set settling time to 5ms */
        settling_time = 5;
    }

    /* Ki reset */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG1_b.KIRST = RDC3AS_ONE;

    /* Wait */
    R_BSP_SoftwareDelay(settling_time, BSP_DELAY_UNITS_MILLISECONDS);

    /* Error Detection */
    if (RDC3AS_USE_ERROR_DETECTION_USED == p_extend->err_detect_cfg.use_error_detection)
    {
        /* Enable error detection function */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG1_b.ERDEN = (uint32_t) RDC3AS_USE_ERROR_DETECTION_USED;

        /* Wait for 26ms */
        R_BSP_SoftwareDelay(26, BSP_DELAY_UNITS_MILLISECONDS);

        /* Enable/Disable Error Detection interrupt */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.EINTEN = (uint32_t) p_extend->err_detect_cfg.error_detection_int;

        /* Reset error state */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG1_b.SQERST = 0x1U;
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG1_b.ERRST  = 0x1U;
    }

    /* Start Excitation Timer */
    if (RDC3AS_USE_EXCITATION_TIMER_USED == p_extend->excitation_timer_cfg.use_excitation_timer)
    {
        /* Enable Counter Operation */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.CNTEN =
            (uint32_t) p_extend->excitation_timer_cfg.use_excitation_timer;

        /* Selects the output method of excitation zero-crossing pulse interrupt signal */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.REFZSL =
            (uint32_t) p_extend->excitation_timer_cfg.zero_excitation_pulse_select;

        /* Enable software trigger for excitation zero-cross detection */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.ZCSTRG =
            (uint32_t) p_extend->excitation_timer_cfg.et_software_trigger;

        /* Selects the edge on the zero-crossing signal to be detected. */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.ZCES =
            (uint32_t) p_extend->excitation_timer_cfg.et_zero_signal_edge_select;

        /* Period Measurement Function */
        /* Compare Match Function Enable */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.CMPEN = (uint32_t) p_extend->excitation_timer_cfg.et_compare_match;

        /* Interrupt Request Enable */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.IREN = (uint32_t) p_extend->excitation_timer_cfg.et_compare_int;

        /* Event Generation Function */
        /* A/D Conversion Start Trigger Enable */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.ADTEN =
            (uint32_t) p_extend->excitation_timer_cfg.et_adconversion_start_trigger;

        /* DMA Request Enable */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.DREN = (uint32_t) p_extend->excitation_timer_cfg.et_dma_request;
    }

    /* Enable/Disable Excitation zero-crossing interrupt */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.REFZEN = (uint32_t) p_extend->excitation_timer_cfg.zero_crossing_int;

    /* Enable/Disable Compare Match Interrupt*/
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.CINTEN =
        (uint32_t) p_extend->compare_match_int_cfg.compare_match_int_en;

    /* Enable/Disable Z signal interrupt */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.ZEN =
        (uint32_t) p_extend->encoder_pulse_output_cfg.encoder_pulse_z_sel;

    /* Enable/Disable AB phase output */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.ABEN =
        (uint32_t) p_extend->encoder_pulse_output_cfg.encoder_pulse_ab_sel;

    /* Enable/Disable UVW phase output */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.UVWEN =
        (uint32_t) p_extend->encoder_pulse_output_cfg.encoder_pulse_uvw_sel;

    p_instance_ctrl->start = RDC3AS_STARTED;

    return return_val;
}                                      /* End of function R_RDC3AS_Start */

/*******************************************************************************************************************//**
 * @brief This function is read RDC output data, included velocity and angle conversion.
 *
 * @retval FSP_SUCCESS                      Read Conversion Data successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AS_PosSpdCalc (rdc_ctrl_t * const        p_ctrl,
                               rdc_cfg_t const * const   p_cfg,
                               rdc_result_data_t * const p_conversion_data)
{
    /* Get pointer to instance control structure */
    rdc3as_instance_ctrl_t * p_instance_ctrl = (rdc3as_instance_ctrl_t *) p_ctrl;

    /* OMG register value */
    int32_t omg_reg_val = 0;

    /* PHI register value */
    uint16_t angle_reg_val = 0;

#if (RDC3AS_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != (p_cfg->p_extend));
    FSP_ASSERT(NULL != p_conversion_data);
    FSP_ERROR_RETURN((RDC3AS_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
#endif

    /* Get pointer to extended configuration structure */
    rdc3as_extended_cfg_t const * p_extend = (rdc3as_extended_cfg_t const *) p_cfg->p_extend;

    /* Store configuration pointer in control block */
    p_instance_ctrl->p_cfg = p_cfg;

    if (RDC3AS_FIX_TRIGGER_METHOD_BY_SOFTWARE == p_extend->monitor_func_cfg.angvel_trigger_method)
    {
        /* Write 1 to OMGLT bit can serve as the trigger for fixing of the angular velocity output (OMG). */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.OMGLT = 0x1U;
    }

    if (RDC3AS_FIX_TRIGGER_METHOD_BY_SOFTWARE == p_extend->monitor_func_cfg.phi_trigger_method)
    {
        /* Write 1 to PHILT bit can serve as the trigger for fixing of the angle output (PHI). */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.PHILT = 0x1U;
    }

    /* Angular velocity (min-1) = OMG register value * RDC3AS_OMG_CORR_COEFF */
    omg_reg_val                 = (int32_t) p_instance_ctrl->p_rdc3as_cls->RDC3ASnOMG;
    p_conversion_data->velocity = ((float) omg_reg_val) * RDC3AS_OMG_CORR_COEFF; /* PRQA S 5209 EOF # Advisory D-4.6 */

    /* Read R/D Angle Conversion Value */
    angle_reg_val = p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC1_b.PHI;

    uint32_t resolution  = (uint32_t) p_cfg->resolution;
    uint32_t shift_count = 16U - resolution;

    p_conversion_data->angle_conversion =
        (uint16_t) ((((uint32_t) angle_reg_val) >> shift_count) &
                    ((uint32_t) ((uint32_t) 1U << resolution) - (uint32_t) 1U));

    uint32_t resolution_factor = ((uint32_t) 1U << (uint32_t) p_cfg->resolution);

    float resolution_factor_f = (float) resolution_factor;

    p_conversion_data->angle_degree = (((float) p_conversion_data->angle_conversion * 360.0F) / (resolution_factor_f));

    return FSP_SUCCESS;
}                                                                                                  /* End of function R_RDC3AS_PosSpdCalc */

/*******************************************************************************************************************//**
 * @brief This function is read RDC Error.
 *
 * @retval FSP_SUCCESS                      Read RDC Error successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AS_ErrorGet (rdc_ctrl_t * const p_ctrl, rdc_error_status_t * const p_error_status) /* PRQA S 3673 EOF # Rule-8.13 */
{
    /* Get pointer to instance control structure */
    rdc3as_instance_ctrl_t * p_instance_ctrl = (rdc3as_instance_ctrl_t *) p_ctrl;                  /* PRQA S 3678 EOF # Rule-8.13 */

#if (RDC3AS_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_error_status);
    FSP_ERROR_RETURN((RDC3AS_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
#endif

    p_error_status->err.reg      = p_instance_ctrl->p_rdc3as_cls->RDC3ASnDGOUT0 & RDC3AS_MASK_BIT_DGOUT;
    p_error_status->err_hold.reg = p_instance_ctrl->p_rdc3as_cls->RDC3ASnDGOUT1 & RDC3AS_MASK_BIT_DGOUT;

    return FSP_SUCCESS;
}                                      /* End of function R_RDC3AS_ErrorGet */

/*******************************************************************************************************************//**
 * @brief This function is read RDC information.
 *
 * @retval FSP_SUCCESS                      Read RDC information successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AS_InfoGet (rdc_ctrl_t * const p_ctrl, rdc_info_t * const p_info)
{
    /* Get pointer to instance control structure */
    rdc3as_instance_ctrl_t * p_instance_ctrl = (rdc3as_instance_ctrl_t *) p_ctrl;

#if (RDC3AS_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_info);
    FSP_ERROR_RETURN((RDC3AS_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
#endif

    /* Get Sum-of-Squares amplitude error Counter Value */
    p_info->sum_square_exc = p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG4_b.SQCNT;

    /* Get R/D Angle Conversion Value */
    p_info->phi_angle = p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC1_b.PHI;

    /* Get conversion Loop1 Output PHI */
    p_info->phi_angle_conversion_loop_1 = p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC2_b.PHIAD1;

    /* Get Angular Velocity */
    p_info->angular_velocity = (int32_t) p_instance_ctrl->p_rdc3as_cls->RDC3ASnOMG;

    /* Get BIST Status */
    p_info->bist_running_flag = p_instance_ctrl->p_rdc3as_cls->RDC3ASnBIST0_b.BSTF;
    p_info->bist_result_code  = p_instance_ctrl->p_rdc3as_cls->RDC3ASnBIST0_b.BISTCD;

    /* Get SINMNT peak */
    p_info->sin_peak = p_instance_ctrl->p_rdc3as_cls->RDC3ASnETC_b.SINPK;

    /* Get COSMNT peak */
    p_info->cos_peak = p_instance_ctrl->p_rdc3as_cls->RDC3ASnETC_b.COSPK;

    /* Get Test bus External Output */
    p_info->test_bus_external_output = p_instance_ctrl->p_rdc3as_cls->RDC3ASnTBUS_b.DATA;

    return FSP_SUCCESS;
}                                                                                         /* End of function R_RDC3AS_InfoGet */

/*******************************************************************************************************************//**
 * @brief Get Excitation Timer values (CAP and CMP) - RDC3AS.
 *
 * @retval FSP_SUCCESS             ET values read successfully.
 * @retval FSP_ERR_ASSERTION       p_ctrl or p_value is NULL.
 * @retval FSP_ERR_NOT_ENABLED     The instance control structure is not started.
 * @retval FSP_ERR_NOT_OPEN        The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AS_EtValueGet (rdc_ctrl_t * const p_ctrl, rdc_et_value_t * const p_value) /* PRQA S 1503 EOF # DP_MSR_R-2.1_UC1 */
{
    rdc3as_instance_ctrl_t * p_instance_ctrl = (rdc3as_instance_ctrl_t *) p_ctrl;

#if (RDC3AS_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_value);
    FSP_ERROR_RETURN((RDC3AS_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((RDC3AS_STARTED == (p_instance_ctrl->start)), FSP_ERR_NOT_ENABLED);
#endif

    /* Read ET capture and compare values */
    p_value->cap = p_instance_ctrl->p_rdc3as_cls->RDC3ASnETCAP_b.CAP;
    p_value->cmp = p_instance_ctrl->p_rdc3as_cls->RDC3ASnETCAP_b.CMP;

    return FSP_SUCCESS;
}                                      /* End of function R_RDC3AS_EtValueGet */

/*******************************************************************************************************************//**
 * @brief Get Counter values (CNT) - RDC3AS.
 *
 * @retval FSP_SUCCESS             Counter values read successfully.
 * @retval FSP_ERR_ASSERTION       p_ctrl or p_counter is NULL.
 * @retval FSP_ERR_NOT_ENABLED     The instance control structure is not started.
 * @retval FSP_ERR_NOT_OPEN        The instance control structure is not opened.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AS_EtCounterGet (rdc_ctrl_t * const p_ctrl, rdc_et_counter_t * const p_counter)
{
    rdc3as_instance_ctrl_t * p_instance_ctrl = (rdc3as_instance_ctrl_t *) p_ctrl;

#if (RDC3AS_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_counter);
    FSP_ERROR_RETURN((RDC3AS_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((RDC3AS_STARTED == (p_instance_ctrl->start)), FSP_ERR_NOT_ENABLED);
#endif

    /* ET Counter Register */
    p_counter->et_counter_register = p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.CNT;

    /* Read Zero-Crossing Period Measurement Counter */
    p_counter->zero_period_measure_counter = p_instance_ctrl->p_rdc3as_cls->RDC3ASnETMCNT_b.CNT;

    return FSP_SUCCESS;
}                                      /* End of function R_RDC3AS_EtCounterGet */

/*******************************************************************************************************************//**
 * @brief This function triggers the compensation parameter update (Gain, Common Offset, and Phase Correction).
 *        Note: The resolver must go through at least half a rotation (electrical angle) before calling this function
 *        to avoid invalid correction values.
 *
 * @param[in]  p_ctrl                       Pointer to control handle structure.
 *
 * @retval FSP_SUCCESS                      Compensation triggered successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_ENABLED              The instance control structure is not started.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AS_CompensationParameterUpdate (rdc_ctrl_t * const p_ctrl)
{
    rdc3as_instance_ctrl_t * p_instance_ctrl = (rdc3as_instance_ctrl_t *) p_ctrl;

#if (RDC3AS_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((RDC3AS_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((RDC3AS_STARTED == (p_instance_ctrl->start)), FSP_ERR_NOT_ENABLED);
#endif

    /* Trigger Phase Correction */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR1_b.PHCST = RDC3AS_ONE;

    /* Trigger Gain and Common Offset Correction */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR1_b.GNCST = RDC3AS_ONE;

    return FSP_SUCCESS;
}                                      /* End of function R_RDC3AS_CompensationParameterUpdate */

/*******************************************************************************************************************//**
 * @brief Stop the RDC3AS.
 * Implements @ref rdc_api_t::stop.
 *
 * @retval FSP_SUCCESS                      Read Conversion Data successfully.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AS_Stop (rdc_ctrl_t * const p_ctrl)
{
    /* Get pointer to instance control structure */
    rdc3as_instance_ctrl_t * p_instance_ctrl = (rdc3as_instance_ctrl_t *) p_ctrl;

#if (RDC3AS_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((RDC3AS_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
#endif

    /* Disable all Interrupts and Encoder Outputs in RDC3ASnENC0 */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.EINTEN = RDC3AS_ZERO; /* Disable Error Interrupt (effectively stops error reporting) */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.CINTEN = RDC3AS_ZERO; /* Disable Compare Match Interrupt */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.REFZEN = RDC3AS_ZERO; /* Disable Excitation zero-crossing interrupt */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.ABEN   = RDC3AS_ZERO; /* Disable A/B Phase Output */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.UVWEN  = RDC3AS_ZERO; /* Disable U/V/W Phase Output */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.ZEN    = RDC3AS_ZERO; /* Disable Z Phase Output */

    /* Stop Excitation Timer (ET) and related triggers in RDC3ASnETEN */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.CNTEN  = RDC3AS_ZERO; /* Stop Counter Operation */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.IREN   = RDC3AS_ZERO; /* Disable ET Interrupt Request */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.DREN   = RDC3AS_ZERO; /* Disable DMA Request */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.ADTEN  = RDC3AS_ZERO; /* Disable A/D Conversion Start Trigger */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.REFZSL = RDC3AS_ZERO; /* Selects the output method of excitation zero-crossing pulse interrupt signal */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.ZCES   = RDC3AS_ZERO; /* Selects the edge on the zero-crossing signal to be detected. */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnETEN_b.CMPEN  = RDC3AS_ZERO; /* Compare Match Function Disable */

    p_instance_ctrl->start = RDC3AS_STOPPED;

    return FSP_SUCCESS;
}                                      /* End of function R_RDC3AS_Stop */

/*******************************************************************************************************************//**
 * @brief Close the RDC3AS.
 * Implements @ref rdc_api_t::close.
 * This function halts all RDC3AS activities, disables interrupts.
 *
 * @retval FSP_SUCCESS                      Module closed successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AS_Close (rdc_ctrl_t * const p_ctrl)
{
    /* Get pointer to instance control structure */
    rdc3as_instance_ctrl_t * p_instance_ctrl = (rdc3as_instance_ctrl_t *) p_ctrl;

#if (RDC3AS_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((RDC3AS_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
#endif

    /* Disable error detection */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG1_b.ERDEN = (uint32_t) RDC3AS_USE_ERROR_DETECTION_NOT_USE;

    /* Disable excitation component extraction function */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnREF_b.REFXS = (uint32_t) RDC3AS_EXC_COMPONENT_EXTRACTION_DISABLE;

    /* Disable Short-Period BIST Recovery AGCON */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI1_b.SAGD = (uint32_t) RDC3AS_SHORT_BIST_RECOVERY_DISABLE;

    /* Disable AGCON function */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI1_b.AGCD = (uint32_t) RDC3AS_AGCON_FUNCTION_DISABLE;

    /* Disable BIST function */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnBIST1_b.BCON = (uint32_t) RDC3AS_BIST_EXECUTED_SETTING_DISABLED;

    /* Interrupt configuration */
    for (uint8_t i = 0U; i < (uint8_t) RDC_EVENT_MAX; i++)
    {
        if ((FSP_INVALID_VECTOR != p_instance_ctrl->p_cfg->p_interrupt_cfg[i].irq) &&
            (BSP_IRQ_DISABLED != p_instance_ctrl->p_cfg->p_interrupt_cfg[i].ipl))
        {
            /* Disable the configured RDC3AS interrupt. */
            R_BSP_IrqDisable(p_instance_ctrl->p_cfg->p_interrupt_cfg[i].irq);
        }
    }

    p_instance_ctrl->open = RDC3AS_CLOSE;

    p_instance_ctrl->start = RDC3AS_CLOSE;

    return FSP_SUCCESS;
}                                      /* End of function R_RDC3AS_Close */

/*******************************************************************************************************************//**
 * @brief Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref rdc_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                     Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION               A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN                The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AS_CallbackSet (rdc_ctrl_t * const          p_ctrl,
                                void (                    * p_callback)(rdc_callback_args_t * p_args),
                                void const * const          p_context,
                                rdc_callback_args_t * const p_callback_memory)
{
    /* Get pointer to instance control structure */
    rdc3as_instance_ctrl_t * p_instance_ctrl = (rdc3as_instance_ctrl_t *) p_ctrl;

#if (RDC3AS_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN((RDC3AS_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}                                      /* End of function R_RDC3AS_CallbackSet */

/*******************************************************************************************************************//**
 * @brief Reset the RDC3AS.
 * Implements @ref rdc_api_t::reset.
 * This function reset RDC3AS module.
 *
 * @retval FSP_SUCCESS                      RDC3AS reset successfully.
 * @retval FSP_ERR_ASSERTION                A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_RDC3AS_Reset (rdc_ctrl_t * const p_ctrl)
{
    /* Get pointer to instance control structure */
    rdc3as_instance_ctrl_t * p_instance_ctrl = (rdc3as_instance_ctrl_t *) p_ctrl;

#if (RDC3AS_CFG_PARAM_CHECKING_ENABLE == 1U)
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN((RDC3AS_OPEN == (p_instance_ctrl->open)), FSP_ERR_NOT_OPEN);
#endif

    /* Reset Error Signals
     * Writing 1 to ERRST clears error hold flags.
     */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG1_b.ERRST = RDC3AS_ONE;

    /* Reset Sum-of-Squares Amplitude Error Excitation Counter
     * Writing 1 to SQERST resets the counter to 0.
     */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG1_b.SQERST = RDC3AS_ONE;

    /* Reset Ki Component (Tracking Loop Reset)
     * The values of the Ki integrator and accumulator integrator become 0.
     * On reset, the AGCON function is enabled and the Kv gain of the PI compensator goes high.
     */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG1_b.KIRST = RDC3AS_ONE;

    /* After setting KIRST to 1, wait at least 2 us to set it again or before normal operation resumes */
    R_BSP_SoftwareDelay(2, BSP_DELAY_UNITS_MICROSECONDS);

    return FSP_SUCCESS;
}                                      /* End of function R_RDC3AS_Reset */

/*******************************************************************************************************************//**
 * @} (end addtogroup RDC3AS)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]  p_ctrl                       Instance control block.
 * @param[in]  event                        Event code.
 **********************************************************************************************************************/
static void rdc3as_call_callback (rdc3as_instance_ctrl_t * p_ctrl, rdc_event_t event)
{
    /* Get pointer to instance control block */
    rdc3as_instance_ctrl_t * p_instance_ctrl = (rdc3as_instance_ctrl_t *) p_ctrl;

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
}                                      /* End of function rdc3as_call_callback */

/*******************************************************************************************************************//**
 * Common ISR handler for all RDC3AS interrupts except Phi comparison interrupt.
 *
 * @param[in] event                         RDC3AS event to notify user callback.
 **********************************************************************************************************************/
static void rdc3as_common_isr (rdc_event_t event)
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    /* Return active interrupt vector number value */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting */
    R_BSP_IrqStatusClear(irq);

    rdc3as_instance_ctrl_t * p_instance_ctrl = (rdc3as_instance_ctrl_t *) R_FSP_IsrContextGet(irq);

    /* Invoke the callback function if it is set */
    if (NULL != p_instance_ctrl->p_callback)
    {
        rdc3as_call_callback(p_instance_ctrl, event);
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}                                      /* End of function rdc3as_common_isr */

/*******************************************************************************************************************//**
 * This function handle Phi comparison interrupt for RDC3AS.
 *
 * @param[in]  event                        Event that triggered the comparison match interrupt.
 **********************************************************************************************************************/
static void rdc3as_phi_comparison_common_isr (rdc_event_t event)
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Scan end interrupt is pulse interrupt so clear the flag at beginning of isr */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    rdc3as_instance_ctrl_t * p_instance_ctrl = (rdc3as_instance_ctrl_t *) R_FSP_IsrContextGet(irq);
    uint32_t                 bit_shift       = 0U;

    /* Get target compared angle value */
    if (RDC_EVENT_PHI_COMPARISON_0 == event)
    {
        bit_shift = RDC3AS_PHICP0_INTCLR0_SFT;
    }
    else if (RDC_EVENT_PHI_COMPARISON_1 == event)
    {
        bit_shift = RDC3AS_PHICP0_INTCLR1_SFT;
    }
    else if (RDC_EVENT_PHI_COMPARISON_2 == event)
    {
        bit_shift = RDC3AS_PHICP0_INTCLR2_SFT;
    }
    else
    {
        /* Invalid event. */
        FSP_CONTEXT_RESTORE;

        return;
    }

    /* Clear Comparison Match Interrupt Flag */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnPHICP0 |= (uint32_t) ((uint32_t) 1U << bit_shift);

    /* Call user callback function */
    if (NULL != p_instance_ctrl->p_callback)
    {
        rdc3as_call_callback(p_instance_ctrl, event);
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}                                      /* End of function rdc3as_phi_comparison_common_isr */

/*******************************************************************************************************************//**
 * RDC3AS Phi comparison 0 Interrupt Handler (INTRDC3ASnCMP0).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3as_phi_comparison_0_isr (void)
{
    rdc3as_phi_comparison_common_isr(RDC_EVENT_PHI_COMPARISON_0);
}                                      /* End of function rdc3as_phi_comparison_0_isr */

/*******************************************************************************************************************//**
 * RDC3AS Phi comparison 1 Interrupt Handler (INTRDC3ASnCMP1).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3as_phi_comparison_1_isr (void)
{
    rdc3as_phi_comparison_common_isr(RDC_EVENT_PHI_COMPARISON_1);
}                                      /* End of function rdc3as_phi_comparison_1_isr */

/*******************************************************************************************************************//**
 * RDC3AS Phi comparison 2 Interrupt Handler (INTRDC3ASnCMP2).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3as_phi_comparison_2_isr (void)
{
    rdc3as_phi_comparison_common_isr(RDC_EVENT_PHI_COMPARISON_2);
}                                      /* End of function rdc3as_phi_comparison_2_isr */

/*******************************************************************************************************************//**
 * RDC3AS Fault Detection Interrupt Handler (INTRDC3ASnERR).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3as_fault_detection_isr (void)
{
    /* Call common ISR with specific event */
    rdc3as_common_isr(RDC_EVENT_FAULT_DETECTION);
}                                      /* End of function rdc3as_fault_detection_isr */

/*******************************************************************************************************************//**
 * RDC3AS Z phase Interrupt Handler (INTRDC3ASnENCZ).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3as_z_signal_isr (void)
{
    rdc3as_common_isr(RDC_EVENT_Z_SIGNAL);
}                                      /* End of function rdc3as_z_signal_isr */

/*******************************************************************************************************************//**
 * RDC3AS Excitation zero-crossing Interrupt Handler (INTRDC3ASnEZC).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3as_zero_crossing_isr (void)
{
    rdc3as_common_isr(RDC_EVENT_ZERO_CROSSING);
}                                      /* End of function rdc3as_zero_crossing_isr */

/*******************************************************************************************************************//**
 * RDC3AS Excitation Timer Interrupt Handler (INTRDC3ASnET).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3as_excitation_timer_isr (void)
{
    /* Call common ISR with specific event */
    rdc3as_common_isr(RDC_EVENT_EXCITATION_TIMER);
}                                      /* End of function rdc3as_excitation_timer_isr */

/*******************************************************************************************************************//**
 * RDC3AS BIST completion Interrupt Handler (INTRDC3ASnBE).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rdc3as_bist_complete_isr (void)
{
    rdc3as_common_isr(RDC_EVENT_BIST_COMPLETE);
}                                      /* End of function rdc3as_bist_complete_isr */

/*******************************************************************************************************************//**
 * Error detection
 *
 * @param[in]  p_instance_ctrl              Instance control block.
 **********************************************************************************************************************/
static void rdc3as_error_detection (rdc3as_instance_ctrl_t * const p_instance_ctrl)
{
    rdc3as_extended_cfg_t const * p_extend = (rdc3as_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Disable/Enable view errors when they occur */
    if (RDC3AS_VIEW_ERROR_SEL_ENABLED == p_extend->err_detect_cfg.view_error_sel)
    {
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG2 = RDC3AS_ZERO;
    }
    else
    {
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG2 = RDC3AS_MASK_BIT_DIAG2;
    }

    /* Two path comparison conversion error - Setting the threshold in comparison of conversion between loop0 and loop1*/
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG0_b.P2ANT =
        (uint32_t) p_extend->err_detect_cfg.two_paths_conv_err_threshold;

    /* Resolver signal error - Setting the threshold for use in detecting errors */ // need re-caclulate the value.
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG0_b.EXCETH = p_extend->err_detect_cfg.rsv_sign_err_threshold;

    /* Resolver signal disconnect error - Setting the threshold for use in detecting disconnect */
    if (RDC3AS_SENS_CFG_VR_RESOLVER == p_extend->req_sens_selection)
    {
        /* VR resolver is used */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG0_b.SGBTH = p_extend->err_detect_cfg.disconnect_err_vr_threshold;
    }
    else
    {
        /* DC resolver is used */
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG0_b.SGBDTH = p_extend->err_detect_cfg.disconnect_err_dc_threshold;
    }

    /* R/D conversion error - Select the conversion error detection circuit and time */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG1_b.CVEDS = (uint32_t) p_extend->err_detect_cfg.conv_err_det_circuit;
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG1_b.EDPS  = (uint32_t) p_extend->err_detect_cfg.conv_err_det_time;

    /* Square-sum amplitude error */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG3_b.SQHTH = p_extend->err_detect_cfg.ss_up_threshold;
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG3_b.SQLTH = p_extend->err_detect_cfg.ss_lo_threshold;
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG4_b.SQCTH = (uint32_t) p_extend->err_detect_cfg.ss_co_threshold;
}                                      /* End of function rdc3as_error_detection */

/*******************************************************************************************************************//**
 * Execute Self-test.
 *
 * @param[in]  p_instance_ctrl              Instance control block.
 *
 * @retval FSP_SUCCESS                      BIST execute successfully.
 * @retval FSP_ERR_INVALID_HW_CONDITION     BIST execute fail.
 **********************************************************************************************************************/
static fsp_err_t rdc3as_execute_self_test (rdc3as_instance_ctrl_t * const p_instance_ctrl)
{
    rdc3as_extended_cfg_t const * p_extend = (rdc3as_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    fsp_err_t return_val  = FSP_SUCCESS;
    uint32_t  bist_result = 0U;

    /* Enable the AGCON function */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnPI1_b.AGCD = (uint32_t) RDC3AS_AGCON_FUNCTION_ENABLE;

    /* Ki reset - This bit becomes 0 after one or two clock cycles have elapsed following it being
     *  set to 1. After setting this bit to 1, wait at least 2 us to set it again. */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG1_b.KIRST = 0x1U;

    /* Wait at least 2 us */
    R_BSP_SoftwareDelay(2, BSP_DELAY_UNITS_MICROSECONDS);

    /* To execute a short-period BIST, set the EINTEN bit to 0 to disable error interrupts. */
    if (RDC3AS_BIST_SHORT_PERIOD == p_extend->bist_cfg.bist_type)
    {
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnENC0_b.EINTEN = (uint32_t) RDC3AS_ERROR_DETECTION_INT_DISABLE;
    }

    /* Sine and Cosine Angle Correction */
    if ((RDC3AS_BIST_EXECUTED_SETTING_ANGLE_CONV_0 == p_extend->bist_cfg.bist_executed_setting) ||
        (RDC3AS_BIST_EXECUTED_SETTING_ANGLE_CONV_45 == p_extend->bist_cfg.bist_executed_setting) ||
        (RDC3AS_BIST_EXECUTED_SETTING_ANGLE_CONV_270 == p_extend->bist_cfg.bist_executed_setting))
    {
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR0_b.SINPO = (uint32_t) RDC3AS_ANGLE_SINE_CORRECTION_NO_CORRECTION;
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnSCCOR0_b.COSPO = (uint32_t) RDC3AS_ANGLE_COSINE_CORRECTION_NO_CORRECTION;
    }

    /* To execute conversion error BIST, set the EDPS bit to 10B. */
    if (RDC3AS_BIST_EXECUTED_SETTING_ERR_CONV == p_extend->bist_cfg.bist_executed_setting)
    {
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG1_b.EDPS = (uint32_t) RDC3AS_ERR_DET_TIME_5_MS;
    }

    /* Clear the count value in the SQERST bit by setting 1 before running sum-of-squares amplitude
     *  detection BIST (high side/low side). */
    if ((RDC3AS_BIST_EXECUTED_SETTING_ERR_SS_LOW == p_extend->bist_cfg.bist_executed_setting) ||
        (RDC3AS_BIST_EXECUTED_SETTING_ERR_SS_HIGH == p_extend->bist_cfg.bist_executed_setting))
    {
        p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG1_b.SQERST = 0x1U;
    }

    /* Select the BIST to be executed */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnBIST1_b.BCON = (uint32_t) p_extend->bist_cfg.bist_executed_setting;

    /* Execute the BIST */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnBIST1_b.BEXE = 0x1U;

    /* Poll the BIST flag until BIST completion. */
    FSP_HARDWARE_REGISTER_WAIT(p_instance_ctrl->p_rdc3as_cls->RDC3ASnBIST0_b.BSTF, 0x0U);

    /* Read the result of the BIST */
    bist_result = p_instance_ctrl->p_rdc3as_cls->RDC3ASnBIST0_b.BISTCD;

    if (p_instance_ctrl->p_rdc3as_cls->RDC3ASnBIST1_b.BCON == bist_result)
    {
        return_val = FSP_SUCCESS;
    }
    else
    {
        return_val = FSP_ERR_INVALID_HW_CONDITION;
    }

    /* Stop BIST */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnBIST1_b.BCON = (uint32_t) RDC3AS_BIST_EXECUTED_SETTING_DISABLED;

    /* When the BIST is completed. */
    /* Clear the BIST results. */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnBIST1_b.BISTCL = 0x1U;

    /* Reset the counter value of sum-ofsquares amplitude error. */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG1_b.SQERST = 0x1U;

    /* Reset the error signal. */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG1_b.ERRST = 0x1U;

    /* Wait for recovery from the BIST */
    R_BSP_SoftwareDelay(10, BSP_DELAY_UNITS_MILLISECONDS);

    /* Return the settings of the registers which were changed to their original
     * values. */
    p_instance_ctrl->p_rdc3as_cls->RDC3ASnDIAG1_b.EDPS = (uint32_t) p_extend->err_detect_cfg.conv_err_det_time;

    return return_val;
}                                      /* End of function rdc3as_execute_self_test */
