/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_emu3s.h"                   /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include <math.h>

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "EMU3" in ASCII. Used to determine if the control block is open. */
#define EMU3S_OPEN    (0x454D5533U)

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static inline int32_t  emu3s_fixed_q20_12(float f4_input_value); /* PRQA S 5209 EOF # Advisory D-4.6 */
static inline int32_t  emu3s_fixed_q16_16(float f4_input_value);
static inline uint32_t emu3s_bit(uint8_t u1_bit_pos);
static inline uint8_t  emu3s_bit_pos(uint32_t u4_bit_mask);
static inline void     emu3s_set_bit32(volatile uint8_t * p_reg_addr, uint8_t u1_bit_pos);
static inline void     emu3s_clear_bit32(volatile uint8_t * p_reg_addr, uint8_t u1_bit_pos);
static inline void     emu3s_set_bit16(volatile uint8_t * p_reg_addr, uint8_t u1_bit_pos);
static inline void     emu3s_clear_bit16(volatile uint8_t * p_reg_addr, uint8_t u1_bit_pos);
static void            emu3s_pi_gain_calc(emu3s_motor_parameter_t  * st_motor,
                                          emu3s_design_parameter_t * st_design_params,
                                          emu3s_pi_params_t        * p_pi_params);

static void emu3s_common_open(emu3s_instance_ctrl_t * const p_instance_ctrl, emu3s_cfg_t const * const p_cfg);
static void emu3s_pi_gain_update(emu3s_instance_ctrl_t * const p_instance_ctrl, emu3s_pi_params_t * const p_pi_param);
static void emu3s_input_current_gain_update(emu3s_instance_ctrl_t * const p_instance_ctrl, float f_curr_gain);

static void emu3s_input_current_offset_set(emu3s_instance_ctrl_t * const p_instance_ctrl,
                                           int16_t                       s2_offset_iu,
                                           int16_t                       s2_offset_iv,
                                           int16_t                       s2_offset_iw);
static void emu3s_iir_coeff_update(emu3s_instance_ctrl_t * const p_instance_ctrl,
                                   emu3s_iir_filter_channel_t    input_channel,
                                   emu3s_iir_params_t * const    p_iir_param);

static inline void emu3s_ip3_zone_set(emu3s_ip3_phase_t            phase,
                                      emu3s_ip3_zone_cfg_t const * p_zone,
                                      volatile uint32_t          * p_reg0,
                                      volatile uint32_t          * p_reg1,
                                      volatile uint32_t          * p_reg2);

static inline emu3s_rect_wave_pattern_t emu3s_ip3_cmp_get_level(uint16_t reg);
static inline uint16_t                  emu3s_ip3_cmp_get_value(uint16_t reg);

static void emu3s_idle_block_startup_set(emu3s_instance_ctrl_t * const p_instance_ctrl,
                                         emu3s_ip_idle_state_select_t  ip,
                                         emu3s_sw_startup_select_t     startup_mode,
                                         emu3s_specify_block_enable_t  block_enable,
                                         emu3s_ip_idle_block_t         ip_block);

static void emu3s_block_transition_set(emu3s_instance_ctrl_t * const p_instance_ctrl,
                                       emu3s_ip_trans_select_t       ip,
                                       emu3s_ip_block_transition_t   ip_block,
                                       emu3s_block_transition_t      transition_mode);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

BSP_INTERRUPT_ATTRIBUTE void emu3s_int_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/
const emu3s_api_t g_emu3s_on_emu3s =                /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                           = R_EMU3S_Open, /* PRQA S 3635 EOF # Advisory R-17.12 */
    .close                          = R_EMU3S_Close,
    .start                          = R_EMU3S_Start,
    .stop                           = R_EMU3S_Stop,
    .callbackSet                    = R_EMU3S_CallbackSet,
    .statusGet                      = R_EMU3S_StatusGet,
    .errStatusGet                   = R_EMU3S_ErrStatusGet,
    .infoGet                        = R_EMU3S_InfoGet,
    .ipSkipStatusGet                = R_EMU3S_IpSkipStatusGet,
    .disableInterrupt               = R_EMU3S_DisableInterrupt,
    .enableInterrupt                = R_EMU3S_EnableInterrupt,
    .enableErrDetection             = R_EMU3S_EnableErrDetection,
    .disableErrDetection            = R_EMU3S_DisableErrDetection,
    .inputSelectionSet              = R_EMU3S_InputSelectionSet,
    .inputCurrentGet                = R_EMU3S_InputCurrentGet,
    .inputCurrentOffsetSet          = R_EMU3S_InputCurrentOffsetSet,
    .inputCurrentConvGainSet        = R_EMU3S_InputCurrentConvGainSet,
    .inputAngleDataSelect           = R_EMU3S_InputAngleDataSelect,
    .inputSwAngleSet                = R_EMU3S_InputSoftwareAngleSet,
    .inputElecAngleOffsetSet        = R_EMU3S_InputElecAngleOffsetSet,
    .angGenRslvSWAngleSet           = R_EMU3S_AngGenRslvSoftwareAngleSet,
    .angGenRslvAngleOffsetSet       = R_EMU3S_AngGenRslvAngleOffsetSet,
    .angleGenDataGet                = R_EMU3S_AngGenDataGet,
    .angleGenDataSelect             = R_EMU3S_AngGenDataSelect,
    .angleCmp0Set                   = R_EMU3S_AngleCmp0Set,
    .angleCmp0CorrSet               = R_EMU3S_AngleCmp0CorrSet,
    .piCurrentRefSet                = R_EMU3S_PiCurrentRefSet,
    .piUpdateGainAndLimits          = R_EMU3S_PiUpdateGainsAndLimits,
    .piVdVqModeSet                  = R_EMU3S_PiVdVqModeSet,
    .piSwVdVqSet                    = R_EMU3S_PiSoftwareVdVqSet,
    .pwmSwAngularSpeedSet           = R_EMU3S_PwmSoftwareAngularSpeedSet,
    .pwmAngularSpeedGet             = R_EMU3S_PwmAngularSpeedGet,
    .pwmSwDutyCycleSet              = R_EMU3S_PwmSoftwareDutyCycleSet,
    .pwmOutputModeSet               = R_EMU3S_PwmOutputModeSet,
    .pwmSwDataTransfer              = R_EMU3S_PwmSoftwareDataTransfer,
    .pwmDecplModeSet                = R_EMU3S_PwmDecouplingModeSet,
    .pwmElecAngleSelect             = R_EMU3S_PwmElecAngleSelect,
    .pwmSwElecAngleSet              = R_EMU3S_PwmSoftwareElecAngleSet,
    .idleBlockStartupSet            = R_EMU3S_IdleBlockStartupSet,
    .waitBlockStartupSet            = R_EMU3S_WaitBlockStartupSet,
    .blockTransitionSet             = R_EMU3S_BlockTransitionSet,
    .blockOperationStatusGet        = R_EMU3S_BlockOperationStatusGet,
    .iirResetDelayValues            = R_EMU3S_IirResetDelayValues,
    .iirOutputGet                   = R_EMU3S_IirOutputGet,
    .iirSwStart                     = R_EMU3S_IirSoftwareStart,
    .iirCoeffReload                 = R_EMU3S_IirCoeffReload,
    .iirSwDataSet                   = R_EMU3S_IirSoftwareDataSet,
    .iirUpdateCoeffValue            = R_EMU3S_IirUpdateCoeffValue,
    .rslvTimerStart                 = R_EMU3S_RslvTimerStartCounter,
    .rslvTimerStop                  = R_EMU3S_RslvTimerStopCounter,
    .rslvTimerReset                 = R_EMU3S_RslvTimerResetCounter,
    .rslvTimerSwCapTrigger          = R_EMU3S_RslvTimerSoftwareCaptureTrigger,
    .rslvTimerStatusGet             = R_EMU3S_RslvTimerStatusGet,
    .rslvTimerChangeIntervalSetting = R_EMU3S_RslvTimerChangeIntervalSetting,
    .verifbufStatusGet              = R_EMU3S_VerifBufStatusGet,
    .verifbufTypeConfig             = R_EMU3S_VerifBufTypeConfig,
    .verifbufTimingSelect           = R_EMU3S_VerifBufTimingSelect,
    .verifbufSwEnable               = R_EMU3S_VerifBufSoftwareEnable,
    .verifbufDataGet                = R_EMU3S_VerifBufDataGet,
    .memwwriteEnable                = R_EMU3S_MemWriteEnable,
    .memwwriteDisable               = R_EMU3S_MemWriteDisable,
    .memwriteStatusGet              = R_EMU3S_MemWriteStatusGet,
    .memwriteDataGet                = R_EMU3S_MemWriteDataGet,
    .rectCtrlSet                    = R_EMU3S_RectCtrlSet,
    .rectSwPatternSet               = R_EMU3S_RectSwPatternSet,
    .rectPatternSet                 = R_EMU3S_RectPatternSet,
    .rectSwSwitchInstrSet           = R_EMU3S_RectSwSwitchInstrSet,
    .rectCmp0CorrSet                = R_EMU3S_RectCmp0CorrSet,
    .rectOutputModeSet              = R_EMU3S_RectOutputModeSet,
    .ip3Start                       = R_EMU3S_Ip3Start,
    .ip3Stop                        = R_EMU3S_Ip3Stop,
    .ip3InvTransDetectDisable       = R_EMU3S_Ip3InvTransDetectDisable,
    .ip3DirectionSet                = R_EMU3S_Ip3DirectionSet,
    .ip3InterruptSet                = R_EMU3S_Ip3InterruptSet,
    .ip3ADConvTriggerSet            = R_EMU3S_Ip3ADConvTriggerSet,
    .ip3OffsetSet                   = R_EMU3S_Ip3OffsetSet,
    .ip3CompareValueSet             = R_EMU3S_Ip3CompareValueSet,
    .ip3CompareValueGet             = R_EMU3S_Ip3CompareValueGet,
    .ip3ValidZoneSet                = R_EMU3S_Ip3ValidZoneSet,
    .ip3ReflectTrigger              = R_EMU3S_Ip3ReflectTrigger,
    .handshakeDataSet               = R_EMU3S_HandshakeDataSet,
    .handshakeTrigger               = R_EMU3S_HandshakeTrigger,
    .handshakeDataGet               = R_EMU3S_HandshakeDataGet,
    .swStart                        = R_EMU3S_SoftwareStart,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup EMU3S
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the EMU3S module instance.
 *
 * Implements @ref emu3s_api_t::open.
 *
 * @param[in] p_ctrl                     Pointer to EMU3S instance.
 * @param[in] p_cfg                      Pointer to EMU3S configuration structure.
 *
 * @retval  FSP_SUCCESS                  Initialize module successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_ALREADY_OPEN         Module is already open.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_Open (emu3s_ctrl_t * const p_ctrl, emu3s_cfg_t const * const p_cfg) /* PRQA S 1505 EOF # Advisory R-8.7 */
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 EOF # Advisory R-11.5 */

#if EMU3S_CFG_PARAM_CHECKING_ENABLE                                                   /* PRQA S 3332 EOF # DP_MSR_R-20.9_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(EMU3S_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    emu3s_extended_cfg_t const * p_extend = (emu3s_extended_cfg_t const *) p_cfg->p_extend;

    /* Electrical angle generation cofficient with ratio. */
    float   f4_angle_coef_scaled = 0.0F;
    int16_t s2_angle_coef        = 0;

    /* Motor parameters */
    int32_t s4_dec_flux = 0;
    int32_t s4_dec_ld   = 0;
    int32_t s4_dec_lq   = 0;

    /* Block index. */
    emu3s_ip_block_transition_t block_index;

    /* Block transition. */
    uint32_t u4_input_block_next = 0U;
    uint32_t u4_pi_block_next    = 0U;
    uint32_t u4_pwm_block_next   = 0U;

    /* Initializes control structure */
    emu3s_common_open(p_instance_ctrl, p_cfg);

    /* ========================================== Initialize EMU3SHW Core ========================================== */
    p_instance_ctrl->p_reg->EMU3nPRT_b.PRTCT = (uint8_t) EMU3S_WRITE_PROTECTION_RELEASE; /* PRQA S 0662 EOF # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->EMU3nCTR_b.EMUST = (uint8_t) EMU3S_OPERATION_RUN;
    p_instance_ctrl->p_reg->EMU3nPRT_b.PRTCT = (uint8_t) EMU3S_WRITE_PROTECTION_SET;

    /* ====================================== End of Initialize EMU3SHW Core ======================================= */

    /* ===================================== Initialize for EDC Control ============================= */
    p_instance_ctrl->p_reg->EMU3nEDCCTR = (uint8_t) p_extend->err_detection_check;

    /* ================================= End of Initialize for EDC Control ================================ */

    /* ===================================== Initialize for Sensor Input Select ============================= */
    p_instance_ctrl->p_reg->EMU3nADRDCSL = (uint8_t) (((uint8_t) p_extend->adc_input_sel << 1U) |
                                                      (uint8_t) p_extend->rdc_input_sel);

    /* ================================= End of Initialize for Sensor Input Select ================================ */
    /* ========================================= Initialize for Function Safety Notification ======================= */
    p_instance_ctrl->p_reg->EMU3nSFERC_b.SENE = (uint8_t) p_extend->edc_1bit_err;
    p_instance_ctrl->p_reg->EMU3nSFERC_b.DENE = (uint8_t) p_extend->edc_2bit_err;
    p_instance_ctrl->p_reg->EMU3nSFERC_b.PDNE = (uint8_t) p_extend->clk_hsb_cmp_err;
    p_instance_ctrl->p_reg->EMU3nSFERC_b.CDNE = (uint8_t) p_extend->clk_hbus_cmp_err;

    /* ====================================== End of Initialize for Function Safety Notification =================== */

    /* =================================== Initialize for A/D Conversion Control =================================== */
    /* A/D conversion start trigger source select. */
    p_instance_ctrl->p_reg->EMU3nADTRG = p_extend->ad_startup_src_select;
    p_instance_ctrl->p_reg->EMU3nSMCTR = p_extend->ad_sampling_start_select;

    /* Setting A/D Sampling Start Offset. */
    p_instance_ctrl->p_reg->EMU3nADSMOFS = p_extend->mofs_counter;

    /* A/D Sampling Trigger Control. */
    p_instance_ctrl->p_reg->EMU3nADSMTRG_b.SMCNT = p_extend->mtrg_counter;
    p_instance_ctrl->p_reg->EMU3nADSMTRG_b.SMNUM = p_extend->number_of_startup;

    /* Setting mask for start sampling signals. */
    p_instance_ctrl->p_reg->EMU3nADTRGM = p_extend->ad_startup_trigger_mask;

    /* Do not generate an A/D startup trigger. */
    p_instance_ctrl->p_reg->EMU3nADTRGM_b.M0 = (uint16_t) EMU3S_AD_STARTUP_TRIGGER_SKIP_ENABLE;

    /* Setting delay counter for trigger signal. */
    p_instance_ctrl->p_reg->EMU3nRDDCNT = p_extend->angle_latch_delay_counter;
    p_instance_ctrl->p_reg->EMU3nADDCNT = p_extend->ad_conversion_delay_counter;

    /* Setting for the A/D conversion completion signals. */
    p_instance_ctrl->p_reg->EMU3nADCTR_b.ADRM = (uint8_t) p_extend->ad_completion_resume_select;

    /* Setting mask for completion sampling signals. */
    p_instance_ctrl->p_reg->EMU3nADEDM = p_extend->ad_completion_trigger_mask |
                                         (uint16_t) p_extend->ad_completion_trigger_mask_ctrl;

    /* Setting for the A/D conversion completion skip signals. */
    p_instance_ctrl->p_reg->EMU3nADTRGCTR_b.GCMEN     = (uint8_t) p_extend->ad_completion_trigger_skip;
    p_instance_ctrl->p_reg->EMU3nTRGGCM_b.TRG0CNT     = (uint16_t) p_extend->adtrg0_skip_cycles;
    p_instance_ctrl->p_reg->EMU3nTRGGCM_b.TRG1CNT     = (uint16_t) p_extend->adtrg1_skip_cycles;
    p_instance_ctrl->p_reg->EMU3nTRGGCM_b.TRG0SEL     = (uint16_t) p_extend->adtrg0_trigger_source_use;
    p_instance_ctrl->p_reg->EMU3nTRGGCM_b.TRGSEL      = (uint16_t) p_extend->ad_completion_trigger_output;
    p_instance_ctrl->p_reg->EMU3nADBUFSEL_b.AD0BUFSEL = (uint8_t) p_extend->ad_data0_input;
    p_instance_ctrl->p_reg->EMU3nADBUFSEL_b.AD1BUFSEL = (uint8_t) p_extend->ad_data1_input;
    p_instance_ctrl->p_reg->EMU3nADBUFSEL_b.AD2BUFSEL = (uint8_t) p_extend->ad_data2_input;

    /* =============================== End of Initialize for A/D Conversion Control ================================ */

    /* ================================= Initialize for Memory Write Interface ===================================== */
    p_instance_ctrl->p_reg->EMU3nPRT_b.PRTCT   = (uint8_t) EMU3S_WRITE_PROTECTION_RELEASE;
    p_instance_ctrl->p_reg->EMU3nTBLADR_b.DATA = p_extend->memory_write_base_address;
    p_instance_ctrl->p_reg->EMU3nPRT           =
        (uint8_t) (EMU3S_MEM0_ADDR_LOAD | (uint32_t) EMU3S_WRITE_PROTECTION_RELEASE);
    p_instance_ctrl->p_reg->EMU3nPRT         = (uint8_t) EMU3S_WRITE_PROTECTION_RELEASE;
    p_instance_ctrl->p_reg->EMU3nPRT_b.PRTCT = (uint8_t) EMU3S_WRITE_PROTECTION_SET;

    p_instance_ctrl->p_reg->EMU3nADMWCTR_b.MTRGSEL = (uint8_t) p_extend->memory_write_trigger;
    p_instance_ctrl->p_reg->EMU3nADMWCTR_b.THTSEL  = (uint8_t) p_extend->memory_write_angle_select;
    p_instance_ctrl->p_reg->EMU3nADMNCNT_b.DATA    = p_extend->memory_write_number_of_times_write;
    p_instance_ctrl->p_reg->EMU3nADMOFS2_b.DATA    = p_extend->memory_write_offset_address;

    /* ============================== End of Initialize for Memory Write Interface ================================= */

    /* ====================================== Initialize for Encoder Counter ======================================= */
    p_instance_ctrl->p_reg->EMU3nABZSEL_b.ABZSEL = (uint8_t) p_extend->abz_signal;

    /* =================================== End of Initialize for Encoder Counter =================================== */

    /* ================================= Initialize for Resolver Angle Measurement ================================= */
    p_instance_ctrl->p_reg->EMU3nPMT2INVL_b.DATA = (uint8_t) p_extend->resolver_measure_timer_interval_setting;

    /* ============================= End of Initialize for Resolver Angle Measurement ============================== */

    /* ==================================== Initialize for Angle Generation IP ===================================== */
    p_instance_ctrl->p_reg->EMU3nANGCTR_b.ANGSEL = (uint8_t) p_extend->angle_ip_src_select;
    p_instance_ctrl->p_reg->EMU3nANGOFS_b.DATA   = (uint16_t) p_extend->input_mech_angle_offset;

    /* Reset current offset value to 0. */
    emu3s_input_current_offset_set(p_instance_ctrl,
                                   p_extend->current_u_offset,
                                   p_extend->current_v_offset,
                                   p_extend->current_w_offset);

    if (EMU3S_ANGLE_INFO_SELECT_RESOLVER == p_extend->angle_ip_src_select)
    {
        /* Resolver angle in-use */
        f4_angle_coef_scaled = EMU3S_L_SHIFT_8BIT((float) (p_extend->p_motor_parameter->u2_mtr_pp) / /* PRQA S 3469 EOF # Advisory D-4.9 */
                                                  (float) (p_extend->resolver_pole_pairs));
    }
    else
    {
        if (1.0F > p_extend->p_encd_params->f_encd_ratio)
        {
            f4_angle_coef_scaled = EMU3S_L_SHIFT_8BIT((float) (p_extend->p_encd_params->u2_encd_max_cnt) /
                                                      (float) (p_extend->p_encd_params->u2_encd_cpr)) *
                                   (float) (p_extend->p_motor_parameter->u2_mtr_pp);
        }
        else
        {
            f4_angle_coef_scaled = EMU3S_L_SHIFT_8BIT((float) (p_extend->p_motor_parameter->u2_mtr_pp));
        }
    }

    s2_angle_coef = (int16_t) f4_angle_coef_scaled;
    p_instance_ctrl->p_reg->EMU3nPXR = (uint16_t) s2_angle_coef;

    p_instance_ctrl->p_reg->EMU3nRESRLD = p_extend->resolver_pole_pairs - EMU3S_ONE;

    /* ================================= End of Initialize for Angle Generation IP ================================= */

    /* ========================================== Initialize for Input IP ========================================== */
    /* Select trigger source and data source. */
    p_instance_ctrl->p_reg->EMU3nIPTRG_b.INIPTRG   = (uint8_t) p_extend->input_ip_startup_trigger_select;
    p_instance_ctrl->p_reg->EMU3nCTRINMD_b.INSTCTR = (uint16_t) p_extend->ad_conversion_completion_event;
    p_instance_ctrl->p_reg->EMU3nCTRINMD_b.CMES    = (uint16_t) p_extend->phase_measure_select;
    p_instance_ctrl->p_reg->EMU3nCTRINMD_b.CMUVW   = (uint16_t) p_extend->extended_phase_measure_select;
    p_instance_ctrl->p_reg->EMU3nCTRINMD_b.KCL     = (uint16_t) p_extend->kirchhoff_law_enable;
    p_instance_ctrl->p_reg->EMU3nCTRINMD_b.FREGIN  = (uint16_t) p_extend->input_ip_elec_angle_input;
    p_instance_ctrl->p_reg->EMU3nCTRINMD_b.IIRDQ   = (uint16_t) p_extend->input_ip_iir_filter_select;
    p_instance_ctrl->p_reg->EMU3nADENDCTR_b.ADEND  = (uint8_t) p_extend->input_ip_startup_trigger_timing_select;

    /* Setting offset and gain value. */
    p_instance_ctrl->p_reg->EMU3nEARD_b.DATA = p_extend->input_ip_angle_response_delay;

    emu3s_input_current_gain_update(p_instance_ctrl, p_extend->current_conversion_gain);

    /* ====================================== End of Initialize for Input IP ======================================= */

    /* ======================================== Initialize for IIR Filters ========================================= */
    if (EMU3S_INPUT_IP_IIR_FILTER_APPLY_DQ_CURRENT_VALUE == p_extend->input_ip_iir_filter_select)
    {
        /* Apply IIR filter for DQ current value.
         * Trigger source and data selection. */
        p_instance_ctrl->p_reg->EMU3nIIRCTR0_b.TRGSEL =
            (uint8_t) p_extend->iir_filter_ch0_currents_startup_trigger_select;
        p_instance_ctrl->p_reg->EMU3nIIRCTR0_b.DATSEL = (uint8_t) p_extend->iir_filter_ch0_currents_data_select;
        p_instance_ctrl->p_reg->EMU3nIIRCTR1_b.TRGSEL =
            (uint8_t) p_extend->iir_filter_ch1_currents_startup_trigger_select;
        p_instance_ctrl->p_reg->EMU3nIIRCTR1_b.DATSEL = (uint8_t) p_extend->iir_filter_ch1_currents_data_select;

        /* Assign configured values for all IIR Filter channel */
        p_instance_ctrl->p_iir_ch0_params = p_extend->p_iir_ch0_params;
        p_instance_ctrl->p_iir_ch1_params = p_extend->p_iir_ch1_params;
        p_instance_ctrl->p_iir_ch2_params = p_extend->p_iir_ch2_params;

        /* Coefficient value configuration. */
        emu3s_iir_coeff_update(p_instance_ctrl, EMU3S_IIR_FILTER_CHANNEL_0, p_instance_ctrl->p_iir_ch0_params);
        emu3s_iir_coeff_update(p_instance_ctrl, EMU3S_IIR_FILTER_CHANNEL_1, p_instance_ctrl->p_iir_ch1_params);
    }
    else
    {
        /* Apply IIR filter for AD conversion value.
         * Trigger source and data selection. */
        p_instance_ctrl->p_reg->EMU3nIIRCTR0_b.TRGSEL = (uint8_t) p_extend->iir_filter_ad0_startup_trigger_select;
        p_instance_ctrl->p_reg->EMU3nIIRCTR0_b.DATSEL = (uint8_t) p_extend->iir_filter_ad0_data_select;
        p_instance_ctrl->p_reg->EMU3nIIRCTR1_b.TRGSEL = (uint8_t) p_extend->iir_filter_ad1_startup_trigger_select;
        p_instance_ctrl->p_reg->EMU3nIIRCTR1_b.DATSEL = (uint8_t) p_extend->iir_filter_ad1_data_select;
        p_instance_ctrl->p_reg->EMU3nIIRCTR2_b.TRGSEL = (uint8_t) p_extend->iir_filter_ad2_startup_trigger_select;
        p_instance_ctrl->p_reg->EMU3nIIRCTR2_b.DATSEL = (uint8_t) p_extend->iir_filter_ad2_data_select;

        /* Assign configured values for all IIR Filter channel */
        p_instance_ctrl->p_iir_ch0_params = p_extend->p_iir_ch0_params;
        p_instance_ctrl->p_iir_ch1_params = p_extend->p_iir_ch1_params;
        p_instance_ctrl->p_iir_ch2_params = p_extend->p_iir_ch2_params;

        /* Coefficient value configuration. */
        emu3s_iir_coeff_update(p_instance_ctrl, EMU3S_IIR_FILTER_CHANNEL_0, p_instance_ctrl->p_iir_ch0_params);
        emu3s_iir_coeff_update(p_instance_ctrl, EMU3S_IIR_FILTER_CHANNEL_1, p_instance_ctrl->p_iir_ch1_params);
        emu3s_iir_coeff_update(p_instance_ctrl, EMU3S_IIR_FILTER_CHANNEL_2, p_instance_ctrl->p_iir_ch2_params);
    }

    /* ===================================== End of Initialize for IIR Filters ================================= */

    /* ======================================= Initialize for PI Control IP ==================================== */
    /* Select trigger source and setting Kp, Ki. */
    p_instance_ctrl->p_reg->EMU3nIPTRG_b.PIIPTRG = (uint8_t) p_extend->pi_control_ip_startup_trigger;
    p_instance_ctrl->p_reg->EMU3nPICTR_b.FPIIBTH = (uint8_t) p_extend->pi_control_ip_internal_buffer_en;
    p_instance_ctrl->p_reg->EMU3nPICTR_b.IQSEL   = (uint8_t) p_extend->pi_control_ip_q_axis_input;
    p_instance_ctrl->p_reg->EMU3nPICTR_b.IDSEL   = (uint8_t) p_extend->pi_control_ip_d_axis_input;

    /* Assign configured values of Kp0, Kp, Ki, Gidmax, Giqmax, Vdmax, Vqmax. */
    p_instance_ctrl->p_pi_params = p_extend->p_pi_params;

    if (EMU3S_PI_GAIN_SOURCE_AUTO == p_extend->pi_gains_select)
    {
        /* Re-calculate Kp, Ki from motor parameters and re-assign. */
        emu3s_pi_gain_calc(p_extend->p_motor_parameter, p_extend->p_design_parameter, p_instance_ctrl->p_pi_params);
    }

    emu3s_pi_gain_update(p_instance_ctrl, p_instance_ctrl->p_pi_params);

    p_instance_ctrl->p_reg->EMU3nPICTR_b.FSUMID = (uint8_t) p_extend->iq_src_select;
    p_instance_ctrl->p_reg->EMU3nPICTR_b.FSUMIQ = (uint8_t) p_extend->id_src_select;

    p_instance_ctrl->p_reg->EMU3nSUMID = EMU3S_CLEAR_32BIT;
    p_instance_ctrl->p_reg->EMU3nSUMIQ = EMU3S_CLEAR_32BIT;

    /* ==================================== End of Initialize for PI Control IP ==================================== */

    /* =========================================== Initialize for PWM IP =========================================== */
    p_instance_ctrl->p_reg->EMU3nIPTRG_b.PWMIPTRG    = (uint8_t) p_extend->pwm_ip_startup_trigger;
    p_instance_ctrl->p_reg->EMU3nPWMCTR_b.FPWMIBTH   = (uint32_t) p_extend->pwm_ip_internal_buffer_en;
    p_instance_ctrl->p_reg->EMU3nREFCTR_b.FPWMREFPER = (uint8_t) EMU3S_PWM_IP_VALUE_REFLECTION_ENABLE;

    p_instance_ctrl->p_reg->EMU3nCARR            = p_extend->carrier_cycle_count;
    p_instance_ctrl->p_reg->EMU3nPWMCTR_b.SETDEC = (uint32_t) EMU3S_DECOUPLING_CONTROL_DISABLE;
    p_instance_ctrl->p_reg->EMU3nPWMCTR_b.SETVEL = (uint32_t) p_extend->pwm_ip_angle_velocity_input;
    p_instance_ctrl->p_reg->EMU3nPWMCTR_b.DECIDQ = (uint32_t) p_extend->decoupling_voltage_dq_axis_current_input;
    p_instance_ctrl->p_reg->EMU3nDECVELG         = (uint32_t) p_extend->elec_angle_vel_gain;

    /* Cast type for motor parameters */
    s4_dec_flux = emu3s_fixed_q16_16(p_extend->p_motor_parameter->f4_mtr_m);
    s4_dec_ld   = emu3s_fixed_q16_16(p_extend->p_motor_parameter->f4_mtr_ld);
    s4_dec_lq   = emu3s_fixed_q16_16(p_extend->p_motor_parameter->f4_mtr_lq);

    p_instance_ctrl->p_reg->EMU3nDECFLUX = (uint32_t) s4_dec_flux;
    p_instance_ctrl->p_reg->EMU3nDECLD   = (uint32_t) s4_dec_ld;
    p_instance_ctrl->p_reg->EMU3nDECLQ   = (uint32_t) s4_dec_lq;

    p_instance_ctrl->p_reg->EMU3nVD2MAX = p_extend->vd_axis_max;
    p_instance_ctrl->p_reg->EMU3nVQ2MAX = p_extend->vq_axis_max;

    if (EMU3S_DECOUPLING_CONTROL_DISABLE == p_extend->decoupling_control_select)
    {
        p_instance_ctrl->p_reg->EMU3nVDCRCT = (uint32_t) p_extend->d_axis_correction_voltage;
        p_instance_ctrl->p_reg->EMU3nVQCRCT = (uint32_t) p_extend->q_axis_correction_voltage;
    }

    p_instance_ctrl->p_reg->EMU3nPWMCTR_b.FLININIP = (uint32_t) p_extend->pwm_ip_elec_angle_select;

    /* If Electrical Angle Software is used. */
    if (EMU3S_PWM_IP_ELEC_ANGLE_FROM_SOFTWARE_INPUT == p_extend->pwm_ip_elec_angle_select)
    {
        p_instance_ctrl->p_reg->EMU3nTHTFORESFT_b.DATA = 0U;
    }

    p_instance_ctrl->p_reg->EMU3nPHI              = (uint16_t) p_extend->pwm_ip_elec_angle_offset;
    p_instance_ctrl->p_reg->EMU3nCARRBUF          = p_extend->carrier_cycle_count;
    p_instance_ctrl->p_reg->EMU3nGTHT             = p_extend->pwm_ip_angle_gain;
    p_instance_ctrl->p_reg->EMU3nPWMCTR_b.VDQSEL  = (uint32_t) p_extend->dq_axis_voltage_input;
    p_instance_ctrl->p_reg->EMU3nSR23_b.DATA      = (uint32_t) p_extend->three_phases_vol_scale;
    p_instance_ctrl->p_reg->EMU3nPWMCTR_b.SETHARM = (uint32_t) p_extend->pwm_modulation_mode;
    p_instance_ctrl->p_reg->EMU3nVOLV             = (uint16_t) p_extend->vbus_input;
    p_instance_ctrl->p_reg->EMU3nPWMK1            = (uint32_t) p_extend->duty_voltage_scale;
    p_instance_ctrl->p_reg->EMU3nVUOFS            = (uint16_t) p_extend->u_phase_duty_offset;
    p_instance_ctrl->p_reg->EMU3nVVOFS            = (uint16_t) p_extend->v_phase_duty_offset;
    p_instance_ctrl->p_reg->EMU3nVWOFS            = (uint16_t) p_extend->w_phase_duty_offset;
    p_instance_ctrl->p_reg->EMU3nDTUL             = (uint32_t) p_extend->duty_upper_lim;
    p_instance_ctrl->p_reg->EMU3nDTLL             = (uint32_t) p_extend->duty_lower_lim;
    p_instance_ctrl->p_reg->EMU3nPWMCTR_b.PWMSEL  = (uint32_t) p_extend->pwm_ref_value_select;
    p_instance_ctrl->p_reg->EMU3nPWMCTR_b.PWMOP   = (uint32_t) p_extend->pwm_directive_value_select;
    p_instance_ctrl->p_reg->EMU3nPWMK2            = (uint32_t) p_extend->pwm_ip_pos_align2;
    p_instance_ctrl->p_reg->EMU3nPWMCTR_b.SETDTO  = (uint32_t) p_extend->pwm_deadtime_compensation_en;
    p_instance_ctrl->p_reg->EMU3nDTT              = p_extend->pwm_deadtime_count;

    /* If Dead Time Compensation Processing is enabled. */
    if (EMU3S_DEADTIME_COMPENSATION_ENABLE == p_extend->pwm_deadtime_compensation_en)
    {
        p_instance_ctrl->p_reg->EMU3nDTOTH = p_extend->deadtime_current_threshold;
        p_instance_ctrl->p_reg->EMU3nDTOPV = (uint32_t) p_extend->deadtime_add_pos;
        p_instance_ctrl->p_reg->EMU3nDTONV = (uint32_t) p_extend->deadtime_add_neg;
    }
    else
    {
        p_instance_ctrl->p_reg->EMU3nDTOTH = EMU3S_CLEAR_32BIT;
        p_instance_ctrl->p_reg->EMU3nDTOPV = EMU3S_CLEAR_32BIT;
        p_instance_ctrl->p_reg->EMU3nDTONV = EMU3S_CLEAR_32BIT;
    }

    p_instance_ctrl->p_reg->EMU3nPWMUL_b.DATA    = p_extend->pwm_count_upper_lim;
    p_instance_ctrl->p_reg->EMU3nPWMLL_b.DATA    = p_extend->pwm_count_lower_lim;
    p_instance_ctrl->p_reg->EMU3nPWMCTR_b.SETPWM = (uint32_t) p_extend->pwm_compare_val_select;
    p_instance_ctrl->p_reg->EMU3nPWMCTR_b.SHIPWM = (uint32_t) p_extend->pwm_compare_value_shift;

    /* ======================================= End of Initialize for PWM IP ====================================== */

    /* =================================== Initialize for Batch Rectangle IP ===================================== */
    p_instance_ctrl->p_reg->EMU3nRECCTR_b.FDRCT    = (uint8_t) p_extend->rect_rotation_dir;
    p_instance_ctrl->p_reg->EMU3nRECCTR_b.FIPPOSI  = (uint8_t) p_extend->rect_switch_source;
    p_instance_ctrl->p_reg->EMU3nRECCTR_b.SLCTCMP0 = (uint8_t) p_extend->rect_cmp0_source;
    p_instance_ctrl->p_reg->EMU3nRECCTR_b.SETREC   = (uint8_t) p_extend->rect_batch_select;
    p_instance_ctrl->p_reg->EMU3nRECMD_b.RECMD     = (uint8_t) p_extend->rect_wave_output;

    /* =================================== End of Initialize for Batch Rectangle IP ========================== */

    /* ========================================= Initialize for Rectangle IP ===================================== */
    p_instance_ctrl->p_reg->EMU3nIPTRG_b.RECIPTRG = (uint8_t) p_extend->rectangle_ip_startup_src;

    /* ==================================== End of Initialize for Rectangle IP ================================ */

    /* ============================== Initialize for Independent Rectangle IP3 ================================= */

    p_instance_ctrl->p_reg->EMU3nIR3CMODE_b.CMD  = (uint8_t) p_extend->ip3_comp_mode;
    p_instance_ctrl->p_reg->EMU3nIR3CMODE_b.PCT  = (uint8_t) EMU3S_IP3_ZONE_TRANSITION_INV_DETECT_ENABLE;
    p_instance_ctrl->p_reg->EMU3nIR3CMODE_b.MODE = EMU3S_IP3_SAWTOOTH_WAVE_MODE;

    p_instance_ctrl->p_reg->EMU3nIR3REFMODE_b.ADC = (uint8_t) p_extend->ip3_ad_conv_int_transfer_mode;
    p_instance_ctrl->p_reg->EMU3nIR3REFMODE_b.INT = (uint8_t) p_extend->ip3_int_transfer_mode;
    p_instance_ctrl->p_reg->EMU3nIR3REFMODE_b.OFS = (uint8_t) p_extend->ip3_offset_reg_transfer_mode;
    p_instance_ctrl->p_reg->EMU3nIR3REFMODE_b.CMP = (uint8_t) p_extend->ip3_comp_val_transfer_mode;

    p_instance_ctrl->p_reg->EMU3nIR3INTEN_b.EN = (uint8_t) p_extend->ip3_int_phase_select;

    /* =================================== End of Initialize for Independent Rectangle IP3 ========================== */

    /* =================================== Initialize for Verification Buffers =================================== */
    p_instance_ctrl->p_reg->EMU3nCBCTR0_b.CBEN1 = (uint8_t) p_extend->buffering_type;
    p_instance_ctrl->p_reg->EMU3nCBTIM          = p_extend->buffering_timing;

    /* ================================ End of Initialize for Verification Buffers =============================== */

    /* ===================================== Initialize for Interrupt Control ==================================== */

    /* Interrupt configuration and callback settings */
    for (uint8_t line = 0; line <= EMU3S_INTERRUPT_LINE_MAX; line++)
    {
        if (p_cfg->p_interrupt_cfg[line].cycle_end_irq != FSP_INVALID_VECTOR)
        {
            /* Enable BSP Interrupt for EMU3n source. */
            R_BSP_IrqCfgEnable(p_cfg->p_interrupt_cfg[line].cycle_end_irq,
                               p_cfg->p_interrupt_cfg[line].cycle_end_ipl,
                               p_instance_ctrl);
        }

        /* Callback settings. */
        if (NULL != p_cfg->p_interrupt_cfg[line].p_callback)
        {
            p_instance_ctrl->st_callback_args_ctrl[line].p_callback        = p_cfg->p_interrupt_cfg[line].p_callback;
            p_instance_ctrl->st_callback_args_ctrl[line].p_context         = p_cfg->p_interrupt_cfg[line].p_context;
            p_instance_ctrl->st_callback_args_ctrl[line].p_callback_memory = NULL;
        }
    }

    /* Configure interrupt source. */
    p_instance_ctrl->p_reg->EMU3nINT0 = p_extend->int_src_sel_0;
    p_instance_ctrl->p_reg->EMU3nINT1 = p_extend->int_src_sel_1;
    p_instance_ctrl->p_reg->EMU3nINT2 = p_extend->int_src_sel_2;
    p_instance_ctrl->p_reg->EMU3nINT3 = p_extend->int_src_sel_3;
    p_instance_ctrl->p_reg->EMU3nINT4 = p_extend->int_src_sel_4;
    p_instance_ctrl->p_reg->EMU3nINT5 = p_extend->int_src_sel_5;
    p_instance_ctrl->p_reg->EMU3nINT6 = p_extend->int_src_sel_6;
    p_instance_ctrl->p_reg->EMU3nINT7 = p_extend->int_src_sel_7;

    /* ================================== End of Initialize for Interrupt Control ================================== */

    /* ===================================== Initialize for Error Detecttion ====================================== */
    /* Configure error source. */
    p_instance_ctrl->p_reg->EMU3nERR0 = (uint16_t) p_extend->err_int_src_sel_0;
    p_instance_ctrl->p_reg->EMU3nERR1 = (uint16_t) p_extend->err_int_src_sel_1;
    p_instance_ctrl->p_reg->EMU3nERR2 = (uint16_t) p_extend->err_int_src_sel_2;
    p_instance_ctrl->p_reg->EMU3nERR3 = (uint16_t) p_extend->err_int_src_sel_3;
    p_instance_ctrl->p_reg->EMU3nERR4 = (uint16_t) p_extend->err_int_src_sel_4;
    p_instance_ctrl->p_reg->EMU3nERR5 = (uint16_t) p_extend->err_int_src_sel_5;
    p_instance_ctrl->p_reg->EMU3nERR6 = (uint16_t) p_extend->err_int_src_sel_6;
    p_instance_ctrl->p_reg->EMU3nERR7 = (uint16_t) p_extend->err_int_src_sel_7;

    /* ================================== End of Initialize for Error Detecttion ================================== */

    /* ================================== Initialize for Interlinked Operation ================================== */
    /* Configure idle block start. */
    emu3s_idle_block_startup_set(p_instance_ctrl,
                                 EMU3S_IDLE_INPUT_IP,
                                 p_extend->idle_startup_mode[0],
                                 p_extend->idle_block_enable[0],
                                 p_extend->idle_ip_block);
    emu3s_idle_block_startup_set(p_instance_ctrl,
                                 EMU3S_IDLE_PI_CONTROL_IP,
                                 p_extend->idle_startup_mode[1],
                                 p_extend->idle_block_enable[1],
                                 p_extend->idle_ip_block);
    emu3s_idle_block_startup_set(p_instance_ctrl,
                                 EMU3S_IDLE_PWM_IP,
                                 p_extend->idle_startup_mode[2],
                                 p_extend->idle_block_enable[2],
                                 p_extend->idle_ip_block);

    /* Configure block transition. */
    block_index.input_block = EMU3S_TRANS_INPUT_0;
    while (block_index.input_block <= EMU3S_TRANS_INPUT_3)
    {
        emu3s_block_transition_set(p_instance_ctrl,
                                   EMU3S_TRANS_INPUT_IP,
                                   block_index,
                                   p_extend->input_ip_transition_mode[(uint32_t) block_index.input_block / 2U]);

        u4_input_block_next     = (uint32_t) block_index.input_block + 2U;
        block_index.input_block = (emu3s_input_ip_block_transition_t) u4_input_block_next; /* PRQA S 4342 EOF # Advisory R-10.5 */
    }

    block_index.pi_block = EMU3S_TRANS_PI_0;
    while (block_index.pi_block <= EMU3S_TRANS_PI_1)
    {
        emu3s_block_transition_set(p_instance_ctrl,
                                   EMU3S_TRANS_PI_CONTROL_IP,
                                   block_index,
                                   p_extend->pi_control_ip_transition_mode[(uint32_t) block_index.pi_block / 2U]);

        u4_pi_block_next     = (uint32_t) block_index.pi_block + 2U;
        block_index.pi_block = (emu3s_pi_control_ip_block_transition_t) u4_pi_block_next;
    }

    block_index.pwm_block = EMU3S_TRANS_PWM_0;
    while (block_index.pwm_block <= EMU3S_TRANS_PWM_10)
    {
        emu3s_block_transition_set(p_instance_ctrl, EMU3S_TRANS_PWM_IP, block_index,
                                   p_extend->pwm_ip_transition_mode[(uint32_t) block_index.pwm_block / 2U]);

        u4_pwm_block_next     = (uint32_t) block_index.pwm_block + 2U;
        block_index.pwm_block = (emu3s_pwm_ip_block_transition_t) u4_pwm_block_next;
    }

    /* ================================== End of Initialize for Interlinked Operation ============================= */

    /* ====================================== Initialize for Overall Control ====================================== */
    p_instance_ctrl->p_reg->EMU3nIPTRGCTR_b.TNEN = (uint8_t) p_extend->ip_startup_trigger_skip_en;

    /* If IP Startup Trigger Skip Control is enabled. */
    if (EMU3S_IP_STARTUP_TRIGGER_SKIP_ENABLE == p_extend->ip_startup_trigger_skip_en)
    {
        p_instance_ctrl->p_reg->EMU3nIPTRGNUM_b.ADTRGNUM  = p_extend->num_skip_ad_startup_trigger;
        p_instance_ctrl->p_reg->EMU3nIPTRGNUM_b.INTRGNUM  = p_extend->num_skip_input_ip_trigger;
        p_instance_ctrl->p_reg->EMU3nIPTRGNUM_b.PITRGNUM  = p_extend->num_skip_pi_control_trigger;
        p_instance_ctrl->p_reg->EMU3nIPTRGNUM_b.PWMTRGNUM = p_extend->num_skip_pwm_ip_trigger;
    }

    /* =================================== End of Initialize for Overall Control =================================== */

    p_instance_ctrl->open = EMU3S_OPEN;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_Open */

/*******************************************************************************************************************//**
 * Close module EMU3S. Set control register to reset mode.
 *
 * Implements @ref emu3s_api_t::close.
 *
 * @param[in] p_ctrl                     Pointer to EMU3S instance.
 *
 * @retval  FSP_SUCCESS                  Close module successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_Close (emu3s_ctrl_t * const p_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Release protection. */
    p_instance_ctrl->p_reg->EMU3nPRT_b.PRTCT = (uint8_t) EMU3S_WRITE_PROTECTION_RELEASE;

    /* Reset the EMU. */
    p_instance_ctrl->p_reg->EMU3nCTR_b.EMUST = (uint8_t) EMU3S_OPERATION_RESET;

    /* Set protection. */
    p_instance_ctrl->p_reg->EMU3nPRT_b.PRTCT = (uint8_t) EMU3S_WRITE_PROTECTION_SET;

    /* Clear open flag. */
    p_instance_ctrl->open = 0U;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_Close */

/*******************************************************************************************************************//**
 * Start module EMU3S. Start the operation of EMU3S module.
 *
 * Implements @ref emu3s_api_t::start.
 *
 * @param[in] p_ctrl                     Pointer to EMU3S instance.
 *
 * @retval  FSP_SUCCESS                  Start module successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_Start (emu3s_ctrl_t * const p_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Start EMU3S. */
    p_instance_ctrl->p_reg->EMU3nADTRGM_b.M0 = (uint16_t) EMU3S_STATE_ACTIVE;

    /* Set status. */
    p_instance_ctrl->emu3s_state = EMU3S_STATE_ACTIVE;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_Start */

/*******************************************************************************************************************//**
 * Stop module EMU3S. Stop the operation of EMU3S module.
 *
 * Implements @ref emu3s_api_t::stop.
 *
 * @param[in] p_ctrl                     Pointer to EMU3S instance.
 *
 * @retval  FSP_SUCCESS                  Stop module successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_Stop (emu3s_ctrl_t * const p_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Stop EMU3S. */
    p_instance_ctrl->p_reg->EMU3nADTRGM_b.M0 = (uint16_t) EMU3S_STATE_INACTIVE;

    /* Set status. */
    p_instance_ctrl->emu3s_state = EMU3S_STATE_INACTIVE;

    return FSP_SUCCESS;
}                                                                                     /* End of function R_EMU3S_Stop */

/*******************************************************************************************************************//**
 * Disable an interrupt source in an interrupt line.
 *
 * Implements @ref emu3s_api_t::disableInterrupt.
 *
 * @param[in] p_ctrl                     Pointer to EMU3S instance.
 * @param[in] interrupt_line             The target interrupt line to disable.
 * @param[in] source                     The target interrupt source to disable.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_DisableInterrupt (emu3s_ctrl_t * const          p_ctrl,             /* PRQA S 3673 EOF # Advisory R-8.13 */
                                    emu3s_hw_core_interrupt_src_t interrupt_line,
                                    emu3s_interrupt_event_t       source)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl; /* PRQA S 3678 EOF # Advisory R-8.13 */

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Write 0 to target bit in EMU3nINTk to disable interrupt source. */
    emu3s_clear_bit32((volatile uint8_t *) &(p_instance_ctrl->p_reg->EMU3nINT0) + /* PRQA S 0488 EOF # Advisory R-18.4 */
                      (EMU3S_INT_REG_OFFSET * (uint8_t) interrupt_line),
                      emu3s_bit_pos((uint32_t) source));

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_DisableInterrupt */

/*******************************************************************************************************************//**
 * Enable an interrupt source in an interrupt line.
 *
 * Implements @ref emu3s_api_t::enableInterrupt.
 *
 * @param[in] p_ctrl                     Pointer to EMU3S instance.
 * @param[in] interrupt_line             The target interrupt line to enable.
 * @param[in] source                     The target interrupt source to enable.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_EnableInterrupt (emu3s_ctrl_t * const          p_ctrl,
                                   emu3s_hw_core_interrupt_src_t interrupt_line,
                                   emu3s_interrupt_event_t       source)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Write 1 to target bit in EMU3nINTk to enable interrupt source. */
    emu3s_set_bit32((volatile uint8_t *) &(p_instance_ctrl->p_reg->EMU3nINT0) +
                    (EMU3S_INT_REG_OFFSET * (uint8_t) interrupt_line),
                    emu3s_bit_pos((uint32_t) source));

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_EnableInterrupt */

/*******************************************************************************************************************//**
 * Disable an error source in an error line.
 *
 * Implements @ref emu3s_api_t::disableErrDetection.
 *
 * @param[in] p_ctrl                     Pointer to EMU3S instance.
 * @param[in] error_line                 The target error line to disable.
 * @param[in] source                     The target error source to disable.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_DisableErrDetection (emu3s_ctrl_t * const      p_ctrl,
                                       emu3s_hw_core_error_src_t error_line,
                                       emu3s_error_event_t       source)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Write 0 to target bit in EMU3nERRk to disable error source. */
    emu3s_clear_bit16((volatile uint8_t *) &(p_instance_ctrl->p_reg->EMU3nERR0) +
                      (EMU3S_ERR_REG_OFFSET * (uint8_t) error_line),
                      emu3s_bit_pos((uint32_t) source));

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_DisableErrDetection */

/*******************************************************************************************************************//**
 * Enable an error source in an error line.
 *
 * Implements @ref emu3s_api_t::enableErrDetection.
 *
 * @param[in] p_ctrl                     Pointer to EMU3S instance.
 * @param[in] error_line                 The target error line to enable.
 * @param[in] source                     The target error source to enable.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_EnableErrDetection (emu3s_ctrl_t * const      p_ctrl,
                                      emu3s_hw_core_error_src_t error_line,
                                      emu3s_error_event_t       source)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Write 1 to target bit in EMU3nERRk to enable error source. */
    emu3s_set_bit16((volatile uint8_t *) &(p_instance_ctrl->p_reg->EMU3nERR0) +
                    (EMU3S_ERR_REG_OFFSET * (uint8_t) error_line),
                    emu3s_bit_pos((uint32_t) source));

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_EnableErrDetection */

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 *
 * Implements @ref emu3s_api_t::callbackSet.
 *
 * @param[in] p_ctrl                     Pointer to EMU3S instance.
 * @param[in] interrupt_line             The target interrupt source.
 * @param[in] p_callback                 The callback function.
 * @param[in] p_context                  The context of the callback function.
 * @param[in] p_callback_memory          The callback memory of the callback function.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_CallbackSet (emu3s_ctrl_t * const          p_ctrl,
                               emu3s_hw_core_interrupt_src_t interrupt_line,
                               void (                      * p_callback)(emu3s_callback_args_t * p_arg),
                               void const * const            p_context,
                               emu3s_callback_args_t * const p_callback_memory)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context. */
    p_instance_ctrl->st_callback_args_ctrl[interrupt_line].p_callback        = p_callback;
    p_instance_ctrl->st_callback_args_ctrl[interrupt_line].p_context         = p_context;
    p_instance_ctrl->st_callback_args_ctrl[interrupt_line].p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_CallbackSet */

/*******************************************************************************************************************//**
 * Get status of module EMU3S.
 *
 * Implements @ref emu3s_api_t::statusGet.
 *
 * @param[in]  p_ctrl                    Pointer to EMU3S instance.
 * @param[out] p_status                  Pointer to store EMU3S status.
 *
 * @retval  FSP_SUCCESS                  Get status successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_StatusGet (emu3s_ctrl_t * const p_ctrl, emu3s_status_t * const p_status)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get status of EMU3S. */
    p_status->state =
        ((p_instance_ctrl->p_reg->EMU3nADTRGM_b.M0 == (uint16_t) 0U) ? EMU3S_STATE_ACTIVE : EMU3S_STATE_INACTIVE);

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_StatusGet */

/*******************************************************************************************************************//**
 * Get EMU3S error status.
 *
 * Implements @ref emu3s_api_t::errStatusGet.
 *
 * @param[in]  p_ctrl         Pointer to EMU3S instance.
 * @param[out] p_status       Pointer to store error status.
 *
 * @retval  FSP_SUCCESS       Get status successfully.
 * @retval  FSP_ERR_ASSERTION A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN  The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_ErrStatusGet (emu3s_ctrl_t * const p_ctrl, emu3s_err_status_t * const p_status)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get error status */
    p_status->edc_1bit_error =
        (emu3s_err_flag_t) p_instance_ctrl->p_reg->EMU3nEDCSERR_b.SES;

    p_status->edc_2bit_error =
        (emu3s_err_flag_t) p_instance_ctrl->p_reg->EMU3nEDCDERR_b.DES;

    /* Clear error flags */
    if (EMU3S_ERR_OCCURRED == p_status->edc_1bit_error)
    {
        p_instance_ctrl->p_reg->EMU3nEDCSECLR = 0x01U;
    }

    if (EMU3S_ERR_OCCURRED == p_status->edc_2bit_error)
    {
        p_instance_ctrl->p_reg->EMU3nEDCDECLR = 0x01U;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get EMU3S information.
 *
 * Implements @ref emu3s_api_t::infoGet.
 *
 * @param[in]  p_ctrl                    Pointer to EMU3S instance.
 * @param[out] p_info                    Pointer to store EMU3S information.
 *
 * @retval  FSP_SUCCESS                  Get information successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_InfoGet (emu3s_ctrl_t * const p_ctrl, emu3s_info_t * const p_info)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_info);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get data of EMU3S. */
    p_info->u_voltage           = ((float) (int32_t) (p_instance_ctrl->p_reg->EMU3nVU0)) * EMU3S_DIV_1000;
    p_info->v_voltage           = ((float) (int32_t) (p_instance_ctrl->p_reg->EMU3nVV0)) * EMU3S_DIV_1000;
    p_info->w_voltage           = ((float) (int32_t) (p_instance_ctrl->p_reg->EMU3nVW0)) * EMU3S_DIV_1000;
    p_info->vd_reference        = ((float) (int32_t) (p_instance_ctrl->p_reg->EMU3nVD2)) * EMU3S_DIV_1000;
    p_info->vq_reference        = ((float) (int32_t) (p_instance_ctrl->p_reg->EMU3nVQ2)) * EMU3S_DIV_1000;
    p_info->theta_e             = p_instance_ctrl->p_reg->EMU3nTHTESEL;
    p_info->p_pi_params         = p_instance_ctrl->p_pi_params;
    p_info->compare_output_mode = (emu3s_pwm_compare_value_select_t) p_instance_ctrl->p_reg->EMU3nPWMCTR_b.SETPWM;
    p_info->u_duty_count_sw     = p_instance_ctrl->p_reg->EMU3nPWMU;
    p_info->v_duty_count_sw     = p_instance_ctrl->p_reg->EMU3nPWMV;
    p_info->w_duty_count_sw     = p_instance_ctrl->p_reg->EMU3nPWMW;
    p_info->u_duty_count_hw     = p_instance_ctrl->p_reg->EMU3nPWMUIP;
    p_info->v_duty_count_hw     = p_instance_ctrl->p_reg->EMU3nPWMVIP;
    p_info->w_duty_count_hw     = p_instance_ctrl->p_reg->EMU3nPWMWIP;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_InfoGet */

/*******************************************************************************************************************//**
 * Get number of skip startup trigger.
 *
 * Implements @ref emu3s_api_t::ipSkipStatusGet.
 *
 * @param[in]  p_ctrl          Pointer to EMU3S instance.
 * @param[out] p_status        Pointer to structure to store counter values.
 *
 * @retval FSP_SUCCESS         Get status successfully.
 * @retval FSP_ERR_ASSERTION   A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN    EMU3S instance not opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_IpSkipStatusGet (emu3s_ctrl_t * const p_ctrl, emu3s_ip_skip_status_t * p_status)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    uint32_t reg_val = p_instance_ctrl->p_reg->EMU3nIPTRGMON;

    /* Get the number of IPs skip trigger  */
    p_status->pwm_trg   = (uint8_t) (reg_val >> 24);
    p_status->pi_trg    = (uint8_t) (reg_val >> 16);
    p_status->input_trg = (uint8_t) (reg_val >> 8);
    p_status->ad_trg    = (uint8_t) (reg_val);

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_IpSkipStatusGet */

/*******************************************************************************************************************//**
 * Set ADC and RDC input channel.
 *
 * Implements @ref emu3s_api_t::inputSelectionSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] adc_input       ADC channel selection.
 * @param[in] rdc_input       RDC channel selection.
 *
 * @retval FSP_SUCCESS        Configuration applied successfully.
 * @retval FSP_ERR_ASSERTION  Null pointer provided.
 * @retval FSP_ERR_NOT_OPEN   EMU3S instance not opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_InputSelectionSet (emu3s_ctrl_t * const p_ctrl,
                                     emu3s_adc_input_t    adc_input,
                                     emu3s_rdc_input_t    rdc_input)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Set input mode for ADC and RDC */
    p_instance_ctrl->p_reg->EMU3nADRDCSL = (uint8_t) (((uint8_t) adc_input << 1) | (uint8_t) rdc_input);

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_InputSelectionSet */

/*******************************************************************************************************************//**
 * Get output current values of Input IP.
 *
 * Implements @ref emu3s_api_t::inputCurrentGet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[out] p_current      Pointer to store EMU3S current values.
 *
 * @retval  FSP_SUCCESS                  Close module successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_InputCurrentGet (emu3s_ctrl_t * const p_ctrl, emu3s_current_get_t * const p_current)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_current);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get current values from EMU3S. */
    p_current->f_id_ad = (float) ((int32_t) p_instance_ctrl->p_reg->EMU3nIDFIXOBUF) * EMU3S_DIV_1000;
    p_current->f_iq_ad = (float) ((int32_t) p_instance_ctrl->p_reg->EMU3nIQFIXOBUF) * EMU3S_DIV_1000;
    p_current->f_iu_ad = (float) ((int32_t) p_instance_ctrl->p_reg->EMU3nIUFIXOBUF) * EMU3S_DIV_1000;
    p_current->f_iv_ad = (float) ((int32_t) p_instance_ctrl->p_reg->EMU3nIVFIXOBUF) * EMU3S_DIV_1000;
    p_current->f_iw_ad = (float) ((int32_t) p_instance_ctrl->p_reg->EMU3nIWFIXOBUF) * EMU3S_DIV_1000;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_InputCurrentGet */

/*******************************************************************************************************************//**
 * Set A/D correction values for Input IP.
 *
 * Implements @ref emu3s_api_t::inputCurrentOffsetSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] s2_offset_iu     A/D offset value applied for EMU3nAD2OFS.
 * @param[in] s2_offset_iv     A/D offset value applied for EMU3nAD0OFS.
 * @param[in] s2_offset_iw     A/D offset value applied for EMU3nAD1OFS.
 *
 * @retval  FSP_SUCCESS                  Sets offset value successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_InputCurrentOffsetSet (emu3s_ctrl_t * const p_ctrl,
                                         int16_t              s2_offset_iu,
                                         int16_t              s2_offset_iv,
                                         int16_t              s2_offset_iw)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Set value for EMU3nAD0OFS, EMU3nAD1OFS, EMU3nAD2OFS. */
    emu3s_input_current_offset_set(p_instance_ctrl, s2_offset_iu, s2_offset_iv, s2_offset_iw);

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_InputCurrentOffsetSet */

/*******************************************************************************************************************//**
 * Set multiplication coefficient for 3-phase current values.
 *
 * Implements @ref emu3s_api_t::inputCurrentConvGainSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] f_curr_gain     Multiplication coefficient to be applied to each of the 3-phase current values
 *                            (-32768 to 32767.9999847412).
 *
 * @retval  FSP_SUCCESS                  Set gain successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_InputCurrentConvGainSet (emu3s_ctrl_t * const p_ctrl, float f_curr_gain)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Update the multiplication coefficient. */
    emu3s_input_current_gain_update(p_instance_ctrl, f_curr_gain);

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_InputCurrentConvGainSet */

/*******************************************************************************************************************//**
 * Selects the electrical angle to be used by the Input IP.
 *
 * Implements @ref emu3s_api_t::inputAngleDataSelect.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] mode            Type of angle input as software input or hardware input.
 *
 * @retval  FSP_SUCCESS                  Selects angle source successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_InputAngleDataSelect (emu3s_ctrl_t * const p_ctrl, emu3s_input_ip_elec_angle_input_t mode)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Select the angle input data (From software - THTESFT register / hardware - THTEIBUF register). */
    p_instance_ctrl->p_reg->EMU3nCTRINMD_b.FREGIN = (uint8_t) mode;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_InputAngleDataSelect */

/*******************************************************************************************************************//**
 * Set Input IP electrical angle software values.
 *
 * Implements @ref emu3s_api_t::inputSwAngleSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] f_angle         Electrical angle.
 *
 * @retval  FSP_SUCCESS                  Set angle successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_InputSoftwareAngleSet (emu3s_ctrl_t * const p_ctrl, float f_angle)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    emu3s_extended_cfg_t const * p_extend = (emu3s_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    /* Update the software input value of the electrical angle for use in the Input IP. */
    /* Convert degree to get fraction of full circle then convert to ADC range. */
    float f4_sw_angle = f_angle / EMU3S_FULL_ROTATION * (p_extend->f_ad_resolution);
    p_instance_ctrl->p_reg->EMU3nTHTESFT_b.DATA = (uint16_t) f4_sw_angle;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_InputSoftwareAngleSet */

/*******************************************************************************************************************//**
 * Set the electrical angle offset value for Input IP.
 *
 * Implements @ref emu3s_api_t::inputElecAngleOffsetSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] angle_offset    The offset value to be applied to the electrical angle (raw count, 0 - 4095).
 *
 * @retval  FSP_SUCCESS                  Set offset angle successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval  FSP_ERR_INVALID_ARGUMENT     The angle offset is out of range.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_InputElecAngleOffsetSet (emu3s_ctrl_t * const p_ctrl, uint16_t angle_offset)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(4095U >= angle_offset, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Update the offset value to be applied to the electrical angle. */
    p_instance_ctrl->p_reg->EMU3nEARD = angle_offset;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_InputElecAngleOffsetSet */

/*******************************************************************************************************************//**
 * Set resolver angle software input value for Angle Generation IP.
 *
 * Implements @ref emu3s_api_t::angGenRslvSWAngleSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] angle           Input value of resolver angle (0 - 4095).
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval  FSP_ERR_INVALID_ARGUMENT     The angle is out of range.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_AngGenRslvSoftwareAngleSet (emu3s_ctrl_t * const p_ctrl, uint16_t angle)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(4095U >= angle, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Update the resolver angle to be input by software for use in the Angle Generation IP. */
    p_instance_ctrl->p_reg->EMU3nRESTHSFT_b.DATA = angle;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_AngGenRslvSoftwareAngleSet */

/*******************************************************************************************************************//**
 * Set resolver angle offset value for Angle Generation IP.
 *
 * Implements @ref emu3s_api_t::angGenRslvAngleOffsetSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] offset          Input value of resolver angle offset (-2048 ... +2047).
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval  FSP_ERR_INVALID_ARGUMENT     The offset is out of range.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_AngGenRslvAngleOffsetSet (emu3s_ctrl_t * const p_ctrl, int16_t offset)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(((EMU3S_MIN_12BIT <= offset) && (EMU3S_MAX_12BIT >= offset)), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->p_reg->EMU3nANGOFS = (uint16_t) offset;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_AngGenRslvAngleOffsetSet */

/*******************************************************************************************************************//**
 * Set resolver angle value from Angle Generation IP.
 *
 * Implements @ref emu3s_api_t::angleGenDataGet.
 *
 * @param[in]  p_ctrl          Pointer to EMU3S instance.
 * @param[out] p_angle         Pointer to contain resolver angle value.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_AngGenDataGet (emu3s_ctrl_t * const p_ctrl, emu3s_angle_gen_data_get_t * p_angle)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_angle);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Read the angle in Angle Generation IP. */
    p_angle->input_angle_cnt_raw = p_instance_ctrl->p_reg->EMU3nRESTHTORG_b.DATA;
    p_angle->mech_angle_cnt      = p_instance_ctrl->p_reg->EMU3nTHTRESFIX_b.DATA;
    p_angle->mech_angle_rad      = (float) (p_angle->mech_angle_cnt) * EMU3S_ANGLE_RAD_PER_CNT_12BIT;
    p_angle->elec_angle_rad      = (float) (p_instance_ctrl->p_reg->EMU3nTHTEFIX_b.DATA) *
                                   EMU3S_ANGLE_RAD_PER_CNT_12BIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Angle data source select.
 *
 * Implements @ref emu3s_api_t::angleGenDataSelect.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] src             Angle information select value.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_AngGenDataSelect (emu3s_ctrl_t * const p_ctrl, emu3s_angle_info_select_t src)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->p_reg->EMU3nANGCTR_b.ANGSEL = (uint8_t) src;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_AngGenDataSelect */

/*******************************************************************************************************************//**
 * Angle comparison value setting.
 *
 * Implements @ref emu3s_api_t::angleCmp0Set.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] cmp0_val        Angle comparison value.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_INVALID_ARGUMENT     The angle value is out of range.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_AngleCmp0Set (emu3s_ctrl_t * const p_ctrl, uint16_t cmp0_val)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(4095U >= cmp0_val, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Set angle comparison value  */
    p_instance_ctrl->p_reg->EMU3nCMP0 = cmp0_val & 0xFFFU;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_AngleCmp0Set */

/*******************************************************************************************************************//**
 * Angle comparison correction value setting.
 *
 * Implements @ref emu3s_api_t::angleCmp0CorrSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] cmp0_corr_val   Angle comparison correction value.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_AngleCmp0CorrSet (emu3s_ctrl_t * const p_ctrl, uint8_t cmp0_corr_val)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Set angle compare correction */
    p_instance_ctrl->p_reg->EMU3nCPJUD0 = cmp0_corr_val;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_AngleCmp0CorrSet */

/*******************************************************************************************************************//**
 * Update id, iq setpoint value for PI Control IP.
 *
 * Implements @ref emu3s_api_t::piCurrentRefSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] id_cmd          User's d-axis input current.
 * @param[in] iq_cmd          User's q-axis input current.
 *
 * @retval  FSP_SUCCESS                  Set current successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_PiCurrentRefSet (emu3s_ctrl_t * const p_ctrl, float const id_cmd, float const iq_cmd)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    float f4_id_cmd_scaled = id_cmd * EMU3S_MULT_1000;
    float f4_iq_cmd_scaled = iq_cmd * EMU3S_MULT_1000;

    int32_t id_cmd_fixed = (int32_t) f4_id_cmd_scaled;
    int32_t iq_cmd_fixed = (int32_t) f4_iq_cmd_scaled;

    /* Update id setpoint value for PI control IP. */
    p_instance_ctrl->p_reg->EMU3nIDIN = (uint32_t) id_cmd_fixed;

    /* Update iq setpoint value for PI control IP. */
    p_instance_ctrl->p_reg->EMU3nIQIN = (uint32_t) iq_cmd_fixed;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_PiCurrentRefSet */

/*******************************************************************************************************************//**
 * Set Kp, Ki and Vd_max, Vq_max for PI Control IP.
 *
 * Implements @ref emu3s_api_t::piUpdateGainAndLimits.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] p_pi_param      Pointer to struct that stores PI Gains (in float), PI Limits (in float)
 *                            and Vdmax (V), Vqmax (V).
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_PiUpdateGainsAndLimits (emu3s_ctrl_t * const p_ctrl, emu3s_pi_params_t * const p_pi_param)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_pi_param);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Update parameters. */
    emu3s_pi_gain_update(p_instance_ctrl, p_pi_param);

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_PiUpdateGainsAndLimits */

/*******************************************************************************************************************//**
 * Select source to reflect value of Vd, Vq.
 *
 * Implements @ref emu3s_api_t::piVdVqModeSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] vd_mode         Select the input value for vd is from software or hardware.
 * @param[in] vq_mode         Select the input value for vq is from software or hardware.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_PiVdVqModeSet (emu3s_ctrl_t * const   p_ctrl,
                                 emu3s_integral_value_t vd_mode,
                                 emu3s_integral_value_t vq_mode)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->p_reg->EMU3nPICTR_b.FSUMID = (uint8_t) vd_mode;
    p_instance_ctrl->p_reg->EMU3nPICTR_b.FSUMIQ = (uint8_t) vq_mode;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_PiVdVqModeSet */

/*******************************************************************************************************************//**
 * Set Vd, Vq using software input value.
 *
 * Implements @ref emu3s_api_t::piSwVdVqSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] vd_val          Input value from Software (mV).
 * @param[in] vq_val          Input value from Software (mV).
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_PiSoftwareVdVqSet (emu3s_ctrl_t * const p_ctrl, float vd_val, float vq_val)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    float f4_vd_val_scaled = vd_val * EMU3S_MULT_1000;
    float f4_vq_val_scaled = vq_val * EMU3S_MULT_1000;

    int32_t s4_vd_val_fixed = (int32_t) f4_vd_val_scaled;
    int32_t s4_vq_val_fixed = (int32_t) f4_vq_val_scaled;

    /* Update d-axis voltage value. */
    p_instance_ctrl->p_reg->EMU3nSUMID = (uint32_t) s4_vd_val_fixed;

    /* Update q-axis voltage value. */
    p_instance_ctrl->p_reg->EMU3nSUMIQ = (uint32_t) s4_vq_val_fixed;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_PiSoftwareVdVqSet */

/*******************************************************************************************************************//**
 * Set angular speed for vector control algorithm.
 *
 * Implements @ref emu3s_api_t::pwmSwAngularSpeedSet.
 *
 * @param[in] p_ctrl                Pointer to EMU3S instance.
 * @param[in] speed_reference_rad   Value of angular speed to set.
 *
 * @retval  FSP_SUCCESS                  Close module successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_PwmSoftwareAngularSpeedSet (emu3s_ctrl_t * const p_ctrl, float speed_reference_rad)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (0U == p_instance_ctrl->p_reg->EMU3nPWMCTR_b.SETVEL)
    {
        /* Update the angle velocity by Software input value. */
        int32_t s4_speed_sw = emu3s_fixed_q20_12(speed_reference_rad);
        p_instance_ctrl->p_reg->EMU3nVELSFT = (uint32_t) s4_speed_sw;
    }

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_PwmSoftwareAngularSpeedSet */

/*******************************************************************************************************************//**
 * Get mechanical angular speed.
 *
 * Implements @ref emu3s_api_t::pwmAngularSpeedGet.
 *
 * @param[in]  p_ctrl          Pointer to EMU3S instance.
 * @param[out] p_speed_rad     Pointer to store speed value.
 *
 * @retval  FSP_SUCCESS                  Get speed successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_PwmAngularSpeedGet (emu3s_ctrl_t * const p_ctrl, float * p_speed_rad)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_speed_rad);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get the mechanical angle velocity. */
    *p_speed_rad = (float) ((int32_t) p_instance_ctrl->p_reg->EMU3nVEL) / EMU3S_12BIT;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_PwmAngularSpeedGet */

/*******************************************************************************************************************//**
 * Updates the PWM duty cycle to output to TSG3 using SW input value.
 *
 * Implements @ref emu3s_api_t::pwmSwDutyCycleSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] f_duty_u        The duty cycle of Phase-U (0.0 - 1.0).
 * @param[in] f_duty_v        The duty cycle of Phase-V (0.0 - 1.0).
 * @param[in] f_duty_w        The duty cycle of Phase-W (0.0 - 1.0).
 *
 * @retval  FSP_SUCCESS                  The compare value is updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_PwmSoftwareDutyCycleSet (emu3s_ctrl_t * const p_ctrl, float f_duty_u, float f_duty_v, float f_duty_w)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* If output PWM IP is software input. */
    if ((uint32_t) EMU3S_COMPARISION_VALUE_BY_SOFTWARE_INPUT == p_instance_ctrl->p_reg->EMU3nPWMCTR_b.SETPWM)
    {
        uint32_t u4_carrier_value  = p_instance_ctrl->p_reg->EMU3nCARR;
        uint32_t u4_deadtime_value = p_instance_ctrl->p_reg->EMU3nDTT;
        float    f4_period_sum     = (float) u4_carrier_value + (float) u4_deadtime_value;

        float f4_pwmu_scaled = f_duty_u * f4_period_sum;
        float f4_pwmv_scaled = f_duty_v * f4_period_sum;
        float f4_pwmw_scaled = f_duty_w * f4_period_sum;

        int32_t s4_pwmu_fixed = (int32_t) f4_pwmu_scaled;
        int32_t s4_pwmv_fixed = (int32_t) f4_pwmv_scaled;
        int32_t s4_pwmw_fixed = (int32_t) f4_pwmw_scaled;

        p_instance_ctrl->p_reg->EMU3nPWMU = (uint32_t) s4_pwmu_fixed;
        p_instance_ctrl->p_reg->EMU3nPWMV = (uint32_t) s4_pwmv_fixed;
        p_instance_ctrl->p_reg->EMU3nPWMW = (uint32_t) s4_pwmw_fixed;
    }

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_PwmSoftwareDutyCycleSet */

/*******************************************************************************************************************//**
 * Selects the output to the TSG3.
 *
 * Implements @ref emu3s_api_t::pwmOutputModeSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] mode            Mode select is either from software input value or from PWM IP.
 *
 * @retval  FSP_SUCCESS                  The setting is updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_PwmOutputModeSet (emu3s_ctrl_t * const p_ctrl, emu3s_pwm_compare_value_select_t mode)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Change PWM IP output to TSG3 or Output carrier / PWM comparison value input by software. */
    p_instance_ctrl->p_reg->EMU3nPWMCTR_b.SETPWM = (uint8_t) mode;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_PwmOutputModeSet */

/*******************************************************************************************************************//**
 * PWM IP data software transfer to TSG3 trigger.
 *
 * Implements @ref emu3s_api_t::pwmSwDataTransfer.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 *
 * @retval  FSP_SUCCESS                  The transfer is updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_PwmSoftwareDataTransfer (emu3s_ctrl_t * const p_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Setting this bit to 1 to transfers the carrier period and PWM compare values to the TSG3. */
    p_instance_ctrl->p_reg->EMU3nPWMDT_b.PWMDT = EMU3S_ONE;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_PwmSoftwareDataTransfer */

/*******************************************************************************************************************//**
 * PWM IP control set non-interference control.
 *
 * Implements @ref emu3s_api_t::pwmDecplModeSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] mode            Decoupling mode.
 *
 * @retval  FSP_SUCCESS                  The setting is updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_PwmDecouplingModeSet (emu3s_ctrl_t * const p_ctrl, emu3s_decoupling_control_select_t mode)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Setting this bit to enable or disable non-interference control processing. */
    p_instance_ctrl->p_reg->EMU3nPWMCTR_b.SETDEC = (uint8_t) mode;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_PwmDecouplingModeSet */

/*******************************************************************************************************************//**
 * Select the input source for electrical angle used in PWM IP.
 *
 * Implements @ref emu3s_api_t::pwmElecAngleSelect.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] mode            Input source for electrical angle used in PWM IP.
 *
 * @retval  FSP_SUCCESS                  The input source is updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_PwmElecAngleSelect (emu3s_ctrl_t * const p_ctrl, emu3s_pwm_ip_elec_angle_select_t mode)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Setting this bit to select source for electrical angle. */
    p_instance_ctrl->p_reg->EMU3nPWMCTR_b.FLININIP = (uint8_t) mode;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_PwmElecAngleSelect */

/*******************************************************************************************************************//**
 * Set PWM IP electrical angle software input.
 *
 * Implements @ref emu3s_api_t::pwmSwElecAngleSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] angle           Software input value of the electrical angle to be applied to the PWM IP (0 - 4095).
 *
 * @retval  FSP_SUCCESS                  The electrical angle of PWM IP is updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval  FSP_ERR_INVALID_ARGUMENT     The angle is out of range.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_PwmSoftwareElecAngleSet (emu3s_ctrl_t * const p_ctrl, uint16_t angle)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(4095U >= angle, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Setting software input value of the electrical angle to be applied to the PWM IP. */
    p_instance_ctrl->p_reg->EMU3nTHTFORESFT_b.DATA = angle;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_PwmSoftwareElecAngleSet */

/*******************************************************************************************************************//**
 * Sets the startup sequence for a specific EMU3S arithmetic block (when IP in IDLE state).
 *
 * Implements @ref emu3s_api_t::idleBlockStartupSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] ip              Target IP (Input, PI Control, or PWM).
 * @param[in] startup_mode    Software startup enable or disable.
 * @param[in] block_enable    Specifies whether to enable block selection for startup.
 * @param[in] ip_block        Arithmetic block to configure.
 *
 * @retval  FSP_SUCCESS                The software startup mode is applied successfully.
 * @retval  FSP_ERR_ASSERTION          A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN           Module is not opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_IdleBlockStartupSet (emu3s_ctrl_t * const         p_ctrl,
                                       emu3s_ip_idle_state_select_t ip,
                                       emu3s_sw_startup_select_t    startup_mode,
                                       emu3s_specify_block_enable_t block_enable,
                                       emu3s_ip_idle_block_t        ip_block)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    emu3s_idle_block_startup_set(p_instance_ctrl, ip, startup_mode, block_enable, ip_block);

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_IdleBlockStartupSet */

/*******************************************************************************************************************//**
 * Sets the startup sequence for a specific EMU3S arithmetic block (when IP in WAIT state).
 *
 * Implements @ref emu3s_api_t::waitBlockStartupSet.
 *
 * @param[in] p_ctrl          Pointer to EMU3S instance.
 * @param[in] ip              Target IP (Input, PI Control, or PWM).
 * @param[in] ip_block        Arithmetic block to configure.
 *
 * @retval  FSP_SUCCESS                The software startup mode is applied successfully.
 * @retval  FSP_ERR_ASSERTION          A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN           Module is not opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_WaitBlockStartupSet (emu3s_ctrl_t * const         p_ctrl,
                                       emu3s_ip_wait_state_select_t ip,
                                       emu3s_ip_wait_block_t        ip_block)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    uint16_t reg_value = 0;

    if (ip == EMU3S_WAIT_INPUT_IP)
    {
        reg_value = (uint16_t) (((uint16_t) ip << 8U) | (uint16_t) ip_block.input_block);
    }
    else if (ip == EMU3S_WAIT_PI_CONTROL_IP)
    {
        reg_value = (uint16_t) (((uint16_t) ip << 8U) | (uint16_t) ip_block.pi_block);
    }
    else if (ip == EMU3S_WAIT_PWM_IP)
    {
        reg_value = (uint16_t) (((uint16_t) ip << 8U) | (uint16_t) ip_block.pwm_block);
    }
    else if (ip == EMU3S_WAIT_DISABLE)
    {
        reg_value = 0U;
    }
    else
    {
        /* Do nothing */
    }

    p_instance_ctrl->p_reg->EMU3nFUNCWAITGRPA |= reg_value;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_WaitBlockStartupSet */

/*******************************************************************************************************************//**
 * Sets the transition mode for a specific EMU3S arithmetic block.
 *
 * Implements @ref emu3s_api_t::blockTransitionSet.
 *
 * @param[in] p_ctrl            Pointer to EMU3S instance.
 * @param[in] ip                Target IP (Input, PI Control, or PWM).
 * @param[in] ip_block          Arithmetic block to configure.
 * @param[in] transition_mode   Transition mode to apply to the selected arithmetic block.
 *
 * @retval  FSP_SUCCESS             The transition mode is applied successfully.
 * @retval  FSP_ERR_ASSERTION       A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN        Module is not opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_BlockTransitionSet (emu3s_ctrl_t * const        p_ctrl,
                                      emu3s_ip_trans_select_t     ip,
                                      emu3s_ip_block_transition_t ip_block,
                                      emu3s_block_transition_t    transition_mode)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    emu3s_block_transition_set(p_instance_ctrl, ip, ip_block, transition_mode);

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_BlockTransitionSet */

/*******************************************************************************************************************//**
 * Gets the current operation status of EMU3S arithmetic blocks and IPs.
 *
 * Implements @ref emu3s_api_t::blockOperationStatusGet.
 *
 * @param[in]  p_ctrl           Pointer to EMU3S instance.
 * @param[out] p_status         Pointer to a structure where the operation status will be stored.
 *
 * @retval  FSP_SUCCESS             Successfully read and stored the status.
 * @retval  FSP_ERR_ASSERTION       A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN        Module is not opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_BlockOperationStatusGet (emu3s_ctrl_t * const p_ctrl, emu3s_operation_status_t * const p_status)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* H/W Arithmetic Block Completion. */
    uint32_t u4_completed_ip =
        ((((uint32_t) p_instance_ctrl->p_reg->EMU3nFUNCFINGRPA) >> 8U) & 3U);
    p_status->hw_block.completed_ip = (emu3s_ip_completed_t) u4_completed_ip;

    uint32_t u4_completed_block = p_instance_ctrl->p_reg->EMU3nFUNCFINGRPA;
    p_status->hw_block.completed_block = (emu3s_func_completed_t) u4_completed_block;

    /*  Function IP State. */
    uint32_t u4_active_ip = (p_instance_ctrl->p_reg->EMU3nFSMSTGRPA >> 16U) & 3U;
    p_status->ip.active_ip = (emu3s_ip_active_t) u4_active_ip;

    uint32_t u4_wait_state = (p_instance_ctrl->p_reg->EMU3nFSMSTGRPA >> 8U) & 1U;
    p_status->ip.wait_state = (emu3s_ip_wait_state_t) u4_wait_state;

    uint32_t u4_busy_state = p_instance_ctrl->p_reg->EMU3nFSMSTGRPA & 1U;
    p_status->ip.busy_state = (emu3s_ip_busy_state_t) u4_busy_state;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_BlockOperationStatusGet */

/*******************************************************************************************************************//**
 * IIR Filter reset delay register value.
 *
 * Implements @ref emu3s_api_t::iirResetDelayValues.
 *
 * @param[in]  p_ctrl           Pointer to EMU3S instance.
 *
 * @retval  FSP_SUCCESS                  The setting is updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             Module is not opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_IirResetDelayValues (emu3s_ctrl_t * const p_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Reset Channel k Delay 1 Data Register value */
    p_instance_ctrl->p_reg->EMU3nIIRZN1DAT0 = 0U;
    p_instance_ctrl->p_reg->EMU3nIIRZN1DAT1 = 0U;
    p_instance_ctrl->p_reg->EMU3nIIRZN1DAT2 = 0U;

    /* Reset Channel k Delay 2 Data Register value */
    p_instance_ctrl->p_reg->EMU3nIIRZN2DAT0 = 0U;
    p_instance_ctrl->p_reg->EMU3nIIRZN2DAT1 = 0U;
    p_instance_ctrl->p_reg->EMU3nIIRZN2DAT2 = 0U;

    /* Mark those registers as initialized */
    p_instance_ctrl->p_reg->EMU3nIIRINIT_b.INIT0 = 1U;
    p_instance_ctrl->p_reg->EMU3nIIRINIT_b.INIT1 = 1U;
    p_instance_ctrl->p_reg->EMU3nIIRINIT_b.INIT2 = 1U;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_IirResetDelayValues */

/*******************************************************************************************************************//**
 * IIR Filter get data output value.
 *
 * Implements @ref emu3s_api_t::iirOutputGet.
 *
 * @param[in]   p_ctrl           Pointer to EMU3S instance.
 * @param[out]  p_data_out       Store IIR Filter output data.
 *
 * @retval  FSP_SUCCESS                  The setting is updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_IirOutputGet (emu3s_ctrl_t * const p_ctrl, emu3s_iir_data_get_t * const p_data_out)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_data_out);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Read data from all IIR Filter channel */
    p_data_out->f_data_ch0 = (float) ((int32_t) p_instance_ctrl->p_reg->EMU3nIIROUTDAT0);
    p_data_out->f_data_ch1 = (float) ((int32_t) p_instance_ctrl->p_reg->EMU3nIIROUTDAT1);
    p_data_out->f_data_ch2 = (float) ((int32_t) p_instance_ctrl->p_reg->EMU3nIIROUTDAT2);

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_IirOutputGet */

/*******************************************************************************************************************//**
 * Software startup trigger for specific IIR Filter channel.
 *
 * Implements @ref emu3s_api_t::iirSwStart.
 *
 * @param[in]  p_ctrl           Pointer to EMU3S instance.
 * @param[in]  startup_channel  IIR Filter channel to startup.
 * @param[in]  startup_option   Startup option to apply.
 *
 * @retval  FSP_SUCCESS                  The setting is updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_IirSoftwareStart (emu3s_ctrl_t * const                       p_ctrl,
                                    emu3s_iir_filter_channel_t                 startup_channel,
                                    emu3s_iir_filter_software_startup_option_t startup_option)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Apply start up option to specific channel */
    p_instance_ctrl->p_reg->EMU3nIIRSFT_b.TRGSEL = (uint8_t) startup_channel;

    /* Change start up option */
    p_instance_ctrl->p_reg->EMU3nIIRSFT_b.TRG = (uint8_t) startup_option;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_IirSoftwareStart */

/*******************************************************************************************************************//**
 * IIR Filter reload coefficient value for specific channel.
 *
 * Implements @ref emu3s_api_t::iirCoeffReload.
 *
 * @param[in]  p_ctrl           Pointer to EMU3S instance.
 * @param[in]  reload_channel   Channel to reload coefficient.
 * @param[in]  reload_option    Reload option to apply.
 *
 * @retval  FSP_SUCCESS                  The setting is updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_IirCoeffReload (emu3s_ctrl_t * const             p_ctrl,
                                  emu3s_iir_filter_channel_t       reload_channel,
                                  emu3s_iir_filter_reload_option_t reload_option)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Reload coefficient value for specific channel */
    if (EMU3S_IIR_FILTER_CHANNEL_0 == reload_channel)
    {
        /* Reload option apply for IIR Filter channel 0 */
        p_instance_ctrl->p_reg->EMU3nIIRRLD_b.RLD0 = (uint8_t) reload_option;
    }
    else if (EMU3S_IIR_FILTER_CHANNEL_1 == reload_channel)
    {
        /* Reload option apply for IIR Filter channel 1 */
        p_instance_ctrl->p_reg->EMU3nIIRRLD_b.RLD1 = (uint8_t) reload_option;
    }
    else
    {
        /* Reload option apply for IIR Filter channel 2 */
        p_instance_ctrl->p_reg->EMU3nIIRRLD_b.RLD2 = (uint8_t) reload_option;
    }

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_IirCoeffReload */

/*******************************************************************************************************************//**
 * IIR Filter input software data for specific channel.
 *
 * Implements @ref emu3s_api_t::iirSwDataSet.
 *
 * @param[in]  p_ctrl           Pointer to EMU3S instance.
 * @param[in]  input_channel    Channel to input software filter value.
 * @param[in]  input_value      Input value to apply into input software data register.
 *
 * @retval  FSP_SUCCESS                  The setting is updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_IirSoftwareDataSet (emu3s_ctrl_t * const       p_ctrl,
                                      emu3s_iir_filter_channel_t input_channel,
                                      int32_t                    input_value)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (EMU3S_IIR_FILTER_CHANNEL_0 == input_channel)
    {
        /* Input software value apply for IIR Filter channel 0 */
        p_instance_ctrl->p_reg->EMU3nIIRSFTDAT0_b.DATA = (uint32_t) input_value;
    }
    else if (EMU3S_IIR_FILTER_CHANNEL_1 == input_channel)
    {
        /* Input software value apply for IIR Filter channel 1 */
        p_instance_ctrl->p_reg->EMU3nIIRSFTDAT1_b.DATA = (uint32_t) input_value;
    }
    else
    {
        /* Input software value apply for IIR Filter channel 2 */
        p_instance_ctrl->p_reg->EMU3nIIRSFTDAT2_b.DATA = (uint32_t) input_value;
    }

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_IirSoftwareDataSet */

/*******************************************************************************************************************//**
 * Set coefficients value for specific channel of IIR Filter.
 *
 * Implements @ref emu3s_api_t::iirUpdateCoeffValue.
 *
 * @param[in]  p_ctrl           Pointer to EMU3S instance.
 * @param[in]  input_channel    Channel to input coefficient value.
 * @param[in]  p_iir_param      Pointer to struct that stores feedforward and feedback coefficients of IIR Filter.
 *
 * @retval FSP_SUCCESS              Successfully data is set.
 * @retval FSP_ERR_ASSERTION        A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_IirUpdateCoeffValue (emu3s_ctrl_t * const       p_ctrl,
                                       emu3s_iir_filter_channel_t input_channel,
                                       emu3s_iir_params_t * const p_iir_param)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_iir_param);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Update parameters. */
    emu3s_iir_coeff_update(p_instance_ctrl, input_channel, p_iir_param);

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_IirUpdateCoeffValue */

/*******************************************************************************************************************//**
 * Start EMU3S Resolver Angle Measurement Timer counter.
 *
 * Implements @ref emu3s_api_t::rslvTimerStart.
 *
 * @param[in]  p_ctrl           Pointer to EMU3S instance.
 *
 * @retval  FSP_SUCCESS                  Start counter successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_RslvTimerStartCounter (emu3s_ctrl_t * const p_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Start counter. */
    p_instance_ctrl->p_reg->EMU3nPMT2CTR_b.EN = (uint8_t) EMU3S_RESOLVER_ANGLE_MEASURE_TIMER_COUNTING_START;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_RslvTimerStartCounter */

/*******************************************************************************************************************//**
 * Stop EMU3S Resolver Angle Measurement Timer counter.
 *
 * Implements @ref emu3s_api_t::rslvTimerStop.
 *
 * @param[in]  p_ctrl           Pointer to EMU3S instance.
 *
 * @retval  FSP_SUCCESS                  Stop counter successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_RslvTimerStopCounter (emu3s_ctrl_t * const p_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Stop counter. */
    p_instance_ctrl->p_reg->EMU3nPMT2CTR_b.EN = (uint8_t) EMU3S_RESOLVER_ANGLE_MEASURE_TIMER_COUNTING_STOP;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_RslvTimerStopCounter */

/*******************************************************************************************************************//**
 * Reset EMU3S Resolver Angle Measurement Timer counter.
 *
 * Implements @ref emu3s_api_t::rslvTimerReset.
 *
 * @param[in]  p_ctrl           Pointer to EMU3S instance.
 *
 * @retval  FSP_SUCCESS                  Reset module successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_RslvTimerResetCounter (emu3s_ctrl_t * const p_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Reset counter value. */
    p_instance_ctrl->p_reg->EMU3nPMT2CNT_b.DATA = 0U;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_RslvTimerResetCounter */

/*******************************************************************************************************************//**
 * Get EMU3S Resolver Angle Measurement Timer status.
 *
 * Implements @ref emu3s_api_t::rslvTimerStatusGet.
 *
 * @param[in]   p_ctrl           Pointer to EMU3S instance.
 * @param[out]  p_status         Pointer to hold status of resolver angle measurement timer.
 *
 * @retval  FSP_SUCCESS                  Get status successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_RslvTimerStatusGet (emu3s_ctrl_t * const p_ctrl, emu3s_rslv_status_t * p_status)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get status of counter. */
    p_status->counter_status =
        (emu3s_resolver_measure_timer_counting_control_t) p_instance_ctrl->p_reg->EMU3nPMT2CTR_b.EN;

    /* Get latest captured counter value. */
    p_status->captured_counter_value = p_instance_ctrl->p_reg->EMU3nPMT2CAP_b.DATA;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_RslvTimerStatusGet */

/*******************************************************************************************************************//**
 * Trigger software to capture value of EMU3S Resolver Angle Measurement Timer counter.
 *
 * Implements @ref emu3s_api_t::rslvTimerSwCapTrigger.
 *
 * @param[in]  p_ctrl           Pointer to EMU3S instance.
 *
 * @retval  FSP_SUCCESS                  Trigger capture successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_RslvTimerSoftwareCaptureTrigger (emu3s_ctrl_t * const p_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Write bit to trigger software capture counter. */
    p_instance_ctrl->p_reg->EMU3nPMT2SFT_b.SCAPTRG = 1U;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_RslvTimerSoftwareCaptureTrigger */

/*******************************************************************************************************************//**
 * Change interval capture of EMU3S Resolver Angle Measurement Timer.
 *
 * Implements @ref emu3s_api_t::rslvTimerChangeIntervalSetting.
 *
 * @param[in]  p_ctrl                           Pointer to EMU3S instance.
 * @param[in]  capture_interval_setting         Timer capture setting.
 *
 * @retval  FSP_SUCCESS                  Settings successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_RslvTimerChangeIntervalSetting (emu3s_ctrl_t * const                p_ctrl,
                                                  emu3s_resolver_timer_interval_cfg_t capture_interval_setting)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    if ((uint8_t) EMU3S_RESOLVER_ANGLE_MEASURE_TIMER_COUNTING_STOP == p_instance_ctrl->p_reg->EMU3nPMT2CTR_b.EN)
    {
        /* Change interval capture setting.
         * Altering the value of this register
         * while the timer is running is prohibited */
        p_instance_ctrl->p_reg->EMU3nPMT2INVL_b.DATA = (uint8_t) capture_interval_setting;
    }
    else
    {
        return FSP_ERR_INVALID_MODE;
    }

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_RslvTimerChangeIntervalSetting */

/*******************************************************************************************************************//**
 * Get EMU3S Verification Buffers state.
 *
 * Implements @ref emu3s_api_t::verifbufStatusGet.
 *
 * @param[in]   p_ctrl           Pointer to EMU3S instance.
 * @param[out]  p_state          Pointer to hold state of buffering process of verification buffers.
 *
 * @retval  FSP_SUCCESS                  Get status successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_VerifBufStatusGet (emu3s_ctrl_t * const p_ctrl, emu3s_buffering_status_t * p_state)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_state);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get status of buffering process. */
    p_state->buffering_state =
        (emu3s_buffering_state_t) p_instance_ctrl->p_reg->EMU3nCBCTR0_b.CBMON;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_VerifBufStatusGet */

/*******************************************************************************************************************//**
 * Configure buffering type of Verification Buffers.
 *
 * Implements @ref emu3s_api_t::verifbufTypeConfig.
 *
 * @param[in]  p_ctrl           Pointer to EMU3S instance.
 * @param[in]  buffering_type   Buffering type of verification buffers.
 *
 * @retval  FSP_SUCCESS                  Set type successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_VerifBufTypeConfig (emu3s_ctrl_t * const p_ctrl, emu3s_buffering_type_t buffering_type)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Buffering type configuration. */
    p_instance_ctrl->p_reg->EMU3nCBCTR0_b.CBEN1 = (uint8_t) buffering_type;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_VerifBufTypeConfig */

/*******************************************************************************************************************//**
 * Select timing option to enable or disable buffering process of Verification Buffers.
 *
 * Implements @ref emu3s_api_t::verifbufTimingSelect.
 *
 * @param[in]  p_ctrl           Pointer to EMU3S instance.
 * @param[in]  timing_event     Event to trigger buffering process of verification buffers.
 * @param[in]  buffering_option Option select to enable or disable buffering process.
 *
 * @retval  FSP_SUCCESS                  Settings successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_VerifBufTimingSelect (emu3s_ctrl_t * const           p_ctrl,
                                        emu3s_buffering_timing_event_t timing_event,
                                        emu3s_buffering_option_t       buffering_option)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Buffering timing event configuration. */
    switch (timing_event)
    {
        case EMU3S_BUFFERING_TIMING_EVENT_INPUT_IP_COMPLETED:
        {
            p_instance_ctrl->p_reg->EMU3nCBTIM_b.INBT = (uint16_t) buffering_option;
            break;
        }

        case EMU3S_BUFFERING_TIMING_EVENT_PWM_IP_COMPLETED:
        {
            p_instance_ctrl->p_reg->EMU3nCBTIM_b.PWMBT = (uint16_t) buffering_option;
            break;
        }

        case EMU3S_BUFFERING_TIMING_EVENT_ANGLE_COMP0_DETECTED:
        {
            p_instance_ctrl->p_reg->EMU3nCBTIM_b.CMP0BT = (uint16_t) buffering_option;
            break;
        }

        case EMU3S_BUFFERING_TIMING_EVENT_ANGLE_COMP_MATCH_IP3_U_PHASE_DETECTED:
        {
            p_instance_ctrl->p_reg->EMU3nCBTIM_b.IREC3UBT = (uint16_t) buffering_option;
            break;
        }

        case EMU3S_BUFFERING_TIMING_EVENT_ANGLE_COMP_MATCH_IP3_V_PHASE_DETECTED:
        {
            p_instance_ctrl->p_reg->EMU3nCBTIM_b.IREC3VBT = (uint16_t) buffering_option;
            break;
        }

        case EMU3S_BUFFERING_TIMING_EVENT_ANGLE_COMP_MATCH_IP3_W_PHASE_DETECTED:
        {
            p_instance_ctrl->p_reg->EMU3nCBTIM_b.IREC3WBT = (uint16_t) buffering_option;
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_VerifBufTimingSelect */

/*******************************************************************************************************************//**
 * Software trigger for data buffering process of EMU3S Verification Buffers.
 *
 * Implements @ref emu3s_api_t::verifbufSwEnable.
 *
 * @param[in]  p_ctrl           Pointer to EMU3S instance.
 *
 * @retval  FSP_SUCCESS                  Enables successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_VerifBufSoftwareEnable (emu3s_ctrl_t * const p_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Write bit to trigger software buffering process. */
    p_instance_ctrl->p_reg->EMU3nCBCTR0_b.CBEN0 = (uint8_t) EMU3S_ENABLE_BUFFERING;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_VerifBufSoftwareEnable */

/*******************************************************************************************************************//**
 * Get register data buffered by EMU3S Verification Buffers.
 *
 * Implements @ref emu3s_api_t::verifbufDataGet.
 *
 * @param[in]   p_ctrl           Pointer to EMU3S instance.
 * @param[out]  p_buffered_data  Pointer to hold data buffered by verification buffers.
 *
 * @retval  FSP_SUCCESS                  Gets data successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_VerifBufDataGet (emu3s_ctrl_t * const p_ctrl, emu3s_buffered_data_t * p_buffered_data)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_buffered_data);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get buffered data. */
    p_buffered_data->u2_buffered_ad0_data =
        (uint16_t) p_instance_ctrl->p_reg->EMU3nCBAD0_b.DATA;
    p_buffered_data->u2_buffered_ad1_data =
        (uint16_t) p_instance_ctrl->p_reg->EMU3nCBAD1_b.DATA;
    p_buffered_data->u2_buffered_ad2_data =
        (uint16_t) p_instance_ctrl->p_reg->EMU3nCBAD2_b.DATA;
    p_buffered_data->u2_buffered_resolver_angle_data =
        (uint16_t) p_instance_ctrl->p_reg->EMU3nCBTHTRESFIXIN_b.DATA;
    p_buffered_data->s4_buffered_d_axis_data =
        (int32_t) p_instance_ctrl->p_reg->EMU3nCBIDFIX_b.DATA;
    p_buffered_data->s4_buffered_q_axis_data =
        (int32_t) p_instance_ctrl->p_reg->EMU3nCBIQFIX_b.DATA;
    p_buffered_data->u4_buffered_u_phase_compare_data =
        (uint32_t) p_instance_ctrl->p_reg->EMU3nCBPWMUIP_b.DATA;
    p_buffered_data->u4_buffered_v_phase_compare_data =
        (uint32_t) p_instance_ctrl->p_reg->EMU3nCBPWMVIP_b.DATA;
    p_buffered_data->u4_buffered_w_phase_compare_data =
        (uint32_t) p_instance_ctrl->p_reg->EMU3nCBPWMWIP_b.DATA;
    p_buffered_data->u1_buffered_batch_rectangle_pattern_data =
        (uint8_t) p_instance_ctrl->p_reg->EMU3nCBBREC;
    p_buffered_data->u1_buffered_independent_rectangle_IP3_pattern_data =
        (uint8_t) p_instance_ctrl->p_reg->EMU3nCBIREC3;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_VerifBufDataGet */

/*******************************************************************************************************************//**
 * Enable Memory Write Interface.
 *
 * Implements @ref emu3s_api_t::memwwriteEnable.
 *
 * @param[in]   p_ctrl           Pointer to EMU3S instance.
 *
 * @retval  FSP_SUCCESS                  Enables successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_MemWriteEnable (emu3s_ctrl_t * const p_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Enable Memory Write Interface. */
    p_instance_ctrl->p_reg->EMU3nADMWCTR_b.EN = (uint8_t) EMU3S_MEMORY_WRITE_ENABLE;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_MemWriteEnable */

/*******************************************************************************************************************//**
 * Disable Memory Write Interface.
 *
 * Implements @ref emu3s_api_t::memwwriteDisable.
 *
 * @param[in]   p_ctrl           Pointer to EMU3S instance.
 *
 * @retval  FSP_SUCCESS                  Disables successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_MemWriteDisable (emu3s_ctrl_t * const p_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Disable Memory Write Interface. */
    p_instance_ctrl->p_reg->EMU3nADMWCTR_b.EN = (uint8_t) EMU3S_MEMORY_WRITE_DISABLE;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_MemWriteDisable */

/*******************************************************************************************************************//**
 * Get EMU3S Memory Write Interface status.
 *
 * Implements @ref emu3s_api_t::memwriteStatusGet.
 *
 * @param[in]    p_ctrl           Pointer to EMU3S instance.
 * @param[out]   p_status         Pointer to hold status of memory write interface.
 *
 * @retval  FSP_SUCCESS                  Get status successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_MemWriteStatusGet (emu3s_ctrl_t * const p_ctrl, emu3s_memory_write_status_t * p_status)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Current sampling memory area being written. */
    p_status->area_in_progress = (emu3s_memory_write_area_t) p_instance_ctrl->p_reg->EMU3nADMNMON_b.MNSEL;

    /* Get number of times samples have been written to memory. */
    p_status->write_count = p_instance_ctrl->p_reg->EMU3nADMNMON_b.MNNUM;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_MemWriteStatusGet */

/*******************************************************************************************************************//**
 * Get single data block written by Memory Write Interface.
 * Implements @ref emu3s_api_t::memwriteDataGet.
 *
 * @param[in]    p_ctrl           Pointer to EMU3S instance.
 * @param[in]    write_area       Specific sampling area to read data.
 * @param[in]    mem_sample_index Index of block data to read.
 * @param[out]   p_written_data   Pointer to hold data written by memory write interface.
 *
 * @retval  FSP_SUCCESS                  Close module successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_INVALID_ARGUMENT     The index value is out of range.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_MemWriteDataGet (emu3s_ctrl_t * const        p_ctrl,
                                   emu3s_memory_write_area_t   write_area,
                                   uint16_t                    mem_sample_index,
                                   emu3s_memory_write_data_t * p_written_data)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_written_data);
    FSP_ERROR_RETURN(8191U >= mem_sample_index, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    emu3s_extended_cfg_t const * p_extend = (emu3s_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    uint32_t   u4_memory_addr             = 0U;
    uint32_t * p_mem_word                 = NULL;
    uint32_t   u4_read_data_word          = 0U;

    /* Calculate memory address */
    if (EMU3S_MEMORY_WRITE_REGION_AREA0 == write_area)
    {
        u4_memory_addr = p_extend->memory_write_base_address +
                         ((uint32_t) mem_sample_index << EMU3S_MEMORY_WRITE_INDEX_ADDRESS_MULTIPLIER);
    }
    else
    {
        u4_memory_addr = p_extend->memory_write_base_address +
                         p_extend->memory_write_offset_address +
                         ((uint32_t) mem_sample_index << EMU3S_MEMORY_WRITE_INDEX_ADDRESS_MULTIPLIER);
    }

    /* Cast address to pointer */
    p_mem_word = (uint32_t *) u4_memory_addr; /* PRQA S 0306 EOF # Advisory R-11.4 */

    /* Read first 32-bit word */
    u4_read_data_word                = *p_mem_word;
    p_written_data->ad0_written_data = (uint16_t) u4_read_data_word & 0xFFFFU;
    p_written_data->ad1_written_data = (uint16_t) ((u4_read_data_word >> 16U) & 0xFFFFU);

    /* Read second 32-bit word */
    p_mem_word++;
    u4_read_data_word                  = *p_mem_word;
    p_written_data->ad2_written_data   = (uint16_t) u4_read_data_word & 0xFFFFU;
    p_written_data->angle_written_data = (uint16_t) ((u4_read_data_word >> 16U) & 0xFFFFU);

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_MemWriteDataGet */

/*******************************************************************************************************************//**
 * Rectangle IP control setting.
 *
 * Implements @ref emu3s_api_t::rectCtrlSet.
 *
 * @param[in]    p_ctrl          Pointer to EMU3S instance.
 * @param[in]    rect_ctrl       Specific rotation, switching instruction, angle cmp0 source and batch rectangle source.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_INVALID_ARGUMENT     The mode config is invalid.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_RectCtrlSet (emu3s_ctrl_t * const p_ctrl, emu3s_rectangle_control_t rect_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(!((rect_ctrl.cmp0_source == EMU3S_RECTANGLE_CMP0_SOURCE_SOFTWARE) &&
                       (rect_ctrl.batch_select == EMU3S_RECTANGLE_BATCH_BY_HARDWARE)),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    /*  Rotation direction select */
    p_instance_ctrl->p_reg->EMU3nRECCTR_b.FDRCT = (uint8_t) rect_ctrl.rotation_dir;

    /* Switching instruction select */
    p_instance_ctrl->p_reg->EMU3nRECCTR_b.FIPPOSI = (uint8_t) rect_ctrl.switch_source;

    /* Angle comparison 0 match detection compare value select */
    p_instance_ctrl->p_reg->EMU3nRECCTR_b.SLCTCMP0 = (uint8_t) rect_ctrl.cmp0_source;

    /* Batch rectangle setting*/
    p_instance_ctrl->p_reg->EMU3nRECCTR_b.SETREC = (uint8_t) rect_ctrl.batch_select;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_RectCtrlSet */

/*******************************************************************************************************************//**
 * Software pattern output setting.
 *
 * Implements @ref emu3s_api_t::rectSwPatternSet.
 *
 * @param[in]    p_ctrl          Pointer to EMU3S instance.
 * @param[in]    pattern         Output pattern value to TSG3.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_RectSwPatternSet (emu3s_ctrl_t * const p_ctrl, emu3s_rect_pattern_t pattern)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Set pattern output */
    p_instance_ctrl->p_reg->EMU3nPTNN_b.UPTN = (uint8_t) pattern.u_phase;

    p_instance_ctrl->p_reg->EMU3nPTNN_b.VPTN = (uint8_t) pattern.v_phase;

    p_instance_ctrl->p_reg->EMU3nPTNN_b.WPTN = (uint8_t) pattern.w_phase;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_RectSwPatternSet */

/*******************************************************************************************************************//**
 * Hardware pattern output setting.
 *
 * Implements @ref emu3s_api_t::rectPatternSet.
 *
 * @param[in]    p_ctrl          Pointer to EMU3S instance.
 * @param[in]    pattern_table   Output pattern value to TSG3.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_RectPatternSet (emu3s_ctrl_t * const p_ctrl, emu3s_rect_pattern_table_t pattern_table)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Set pattern for first step of positive rotation (or sixth step of negative rotation) */
    p_instance_ctrl->p_reg->EMU3nPTNAB_b.UPTNA = (uint8_t) pattern_table.pattern_a.u_phase;

    p_instance_ctrl->p_reg->EMU3nPTNAB_b.VPTNA = (uint8_t) pattern_table.pattern_a.v_phase;

    p_instance_ctrl->p_reg->EMU3nPTNAB_b.WPTNA = (uint8_t) pattern_table.pattern_a.w_phase;

    /* Set pattern for second step of positive rotation (or fifth step of negative rotation) */
    p_instance_ctrl->p_reg->EMU3nPTNAB_b.UPTNB = (uint8_t) pattern_table.pattern_b.u_phase;

    p_instance_ctrl->p_reg->EMU3nPTNAB_b.VPTNB = (uint8_t) pattern_table.pattern_b.v_phase;

    p_instance_ctrl->p_reg->EMU3nPTNAB_b.WPTNB = (uint8_t) pattern_table.pattern_b.w_phase;

    /* Set pattern for third step of positive rotation (or fourth step of negative rotation) */
    p_instance_ctrl->p_reg->EMU3nPTNCD_b.UPTNC = (uint8_t) pattern_table.pattern_c.u_phase;

    p_instance_ctrl->p_reg->EMU3nPTNCD_b.VPTNC = (uint8_t) pattern_table.pattern_c.v_phase;

    p_instance_ctrl->p_reg->EMU3nPTNCD_b.WPTNC = (uint8_t) pattern_table.pattern_c.w_phase;

    /* Set pattern for fourth step of positive rotation (or third step of negative rotation) */
    p_instance_ctrl->p_reg->EMU3nPTNCD_b.UPTND = (uint8_t) pattern_table.pattern_d.u_phase;

    p_instance_ctrl->p_reg->EMU3nPTNCD_b.VPTND = (uint8_t) pattern_table.pattern_d.v_phase;

    p_instance_ctrl->p_reg->EMU3nPTNCD_b.WPTND = (uint8_t) pattern_table.pattern_d.w_phase;

    /* Set pattern for fifth step of positive rotation (or second step of negative rotation) */
    p_instance_ctrl->p_reg->EMU3nPTNEF_b.UPTNE = (uint8_t) pattern_table.pattern_e.u_phase;

    p_instance_ctrl->p_reg->EMU3nPTNEF_b.VPTNE = (uint8_t) pattern_table.pattern_e.v_phase;

    p_instance_ctrl->p_reg->EMU3nPTNEF_b.WPTNE = (uint8_t) pattern_table.pattern_e.w_phase;

    /*  Set pattern for sixth step of positive rotation (or first step of negative rotation) */
    p_instance_ctrl->p_reg->EMU3nPTNEF_b.UPTNF = (uint8_t) pattern_table.pattern_f.u_phase;

    p_instance_ctrl->p_reg->EMU3nPTNEF_b.VPTNF = (uint8_t) pattern_table.pattern_f.v_phase;

    p_instance_ctrl->p_reg->EMU3nPTNEF_b.WPTNF = (uint8_t) pattern_table.pattern_f.w_phase;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_RectPatternSet */

/*******************************************************************************************************************//**
 * Switching instruction software input setting.
 *
 * Implements @ref emu3s_api_t::rectSwSwitchInstrSet.
 *
 * @param[in]    p_ctrl          Pointer to EMU3S instance.
 * @param[in]    sw_instr        Switching instruction value.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_RectSwSwitchInstrSet (emu3s_ctrl_t * const p_ctrl, emu3s_switch_instrucion_t sw_instr)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Set next switching  */
    p_instance_ctrl->p_reg->EMU3nPSWSFT = (uint8_t) sw_instr;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_RectSwSwitchInstrSet */

/*******************************************************************************************************************//**
 * Angle comparison correction value setting.
 *
 * Implements @ref emu3s_api_t::rectCmp0CorrSet.
 *
 * @param[in]    p_ctrl          Pointer to EMU3S instance.
 * @param[in]    cmp0_corr_val   Angle comparison correction value.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_INVALID_ARGUMENT     The angle value is out of range.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_RectCmp0CorrSet (emu3s_ctrl_t * const p_ctrl, int16_t cmp0_corr_val)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(((EMU3S_MIN_12BIT <= cmp0_corr_val) && (EMU3S_MAX_12BIT >= cmp0_corr_val)),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Set angle compare correction */
    p_instance_ctrl->p_reg->EMU3nPHQSFT = (uint16_t) cmp0_corr_val;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_RectCmp0CorrSet */

/*******************************************************************************************************************//**
 * Rectangle wave output mode setting.
 *
 * Implements @ref emu3s_api_t::rectOutputModeSet.
 *
 * @param[in]    p_ctrl          Pointer to EMU3S instance.
 * @param[in]    mode            Rectangle wave output mode.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_RectOutputModeSet (emu3s_ctrl_t * const p_ctrl, emu3s_rectangle_control_mode_t mode)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Set rectangle waves mode */
    p_instance_ctrl->p_reg->EMU3nRECMD_b.RECMD = (uint8_t) mode;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_RectOutputModeSet */

/*******************************************************************************************************************//**
 * Start the Independent Rectangle IP3.
 *
 * Implements @ref emu3s_api_t::ip3Start.
 *
 * @param[in] p_ctrl                            Pointer to EMU3S instance.
 *
 * @retval      FSP_SUCCESS                     Operation successfully.
 * @retval      FSP_ERR_ASSERTION               A required pointer is NULL.
 * @retval      FSP_ERR_NOT_OPEN                The module is not opened.
 * @retval      FSP_ERR_INVALID_HW_CONDITION    Detected hardware is in invalid condition.
 *
 * @note Start only when zone transition detection (inverse rotation) is enabled (default).
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_Ip3Start (emu3s_ctrl_t * const p_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Start Independent Rectangle IP3 */
    if ((uint8_t) EMU3S_IP3_ZONE_TRANSITION_INV_DETECT_ENABLE == p_instance_ctrl->p_reg->EMU3nIR3CMODE_b.PCT)
    {
        p_instance_ctrl->p_reg->EMU3nIR3CCTR = (uint8_t) EMU3S_IP3_RUN;
    }
    else if ((uint8_t) EMU3S_IP3_ZONE_TRANSITION_INV_DETECT_DISABLE == p_instance_ctrl->p_reg->EMU3nIR3CMODE_b.PCT)
    {
        return FSP_ERR_INVALID_HW_CONDITION;
    }
    else
    {
        /* Do nothing */
    }

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_Ip3Start */

/*******************************************************************************************************************//**
 * Stop the Independent Rectangle IP3.
 *
 * Implements @ref emu3s_api_t::ip3Stop.
 *
 * @param[in] p_ctrl                            Pointer to EMU3S instance.
 *
 * @retval      FSP_SUCCESS                     Operation successfully.
 * @retval      FSP_ERR_ASSERTION               A required pointer is NULL.
 * @retval      FSP_ERR_NOT_OPEN                The module is not opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_Ip3Stop (emu3s_ctrl_t * const p_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Stop Independent Rectangle IP3 */
    p_instance_ctrl->p_reg->EMU3nIR3CCTR = (uint8_t) EMU3S_IP3_STOP;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_Ip3Stop */

/*******************************************************************************************************************//**
 * Disable zone transition detection if the rotation direction is opposite to the RDI setting.
 *
 * Implements @ref emu3s_api_t::ip3InvTransDetectDisable.
 *
 * @param[in] p_ctrl                            Pointer to EMU3S instance.
 *
 * @retval      FSP_SUCCESS                     Operation successfully.
 * @retval      FSP_ERR_ASSERTION               A required pointer is NULL.
 * @retval      FSP_ERR_NOT_OPEN                The module is not opened.
 * @retval      FSP_ERR_INVALID_HW_CONDITION    Detected hardware is in invalid condition.
 *
 * @note Disable only when Independent Rectangle IP3 is running.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_Ip3InvTransDetectDisable (emu3s_ctrl_t * const p_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Disable zone transition detection (inverse rotation) */
    if ((uint8_t) EMU3S_IP3_RUN == p_instance_ctrl->p_reg->EMU3nIR3CCTR)
    {
        p_instance_ctrl->p_reg->EMU3nIR3CMODE_b.PCT = (uint8_t) EMU3S_IP3_ZONE_TRANSITION_INV_DETECT_DISABLE;
    }
    else if ((uint8_t) EMU3S_IP3_STOP == p_instance_ctrl->p_reg->EMU3nIR3CCTR)
    {
        return FSP_ERR_INVALID_HW_CONDITION;
    }
    else
    {
        /* Do nothing */
    }

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_Ip3InvTransDetectDisable */

/*******************************************************************************************************************//**
 * Set rotation direction.
 *
 * Implements @ref emu3s_api_t::ip3DirectionSet.
 *
 * @param[in] p_ctrl                            Pointer to EMU3S instance.
 * @param[in] direction                         IP3 rotation direction.
 *
 * @retval      FSP_SUCCESS                     Operation successfully.
 * @retval      FSP_ERR_ASSERTION               A required pointer is NULL.
 * @retval      FSP_ERR_NOT_OPEN                The module is not opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_Ip3DirectionSet (emu3s_ctrl_t * const p_ctrl, emu3s_ip3_direction_t direction)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Set rotation direction */
    p_instance_ctrl->p_reg->EMU3nIR3RDI = (uint8_t) direction;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_Ip3DirectionSet */

/*******************************************************************************************************************//**
 * Configure output interrupt signals for IP3.
 *
 * Implements @ref emu3s_api_t::ip3InterruptSet.
 *
 * @param[in] p_ctrl                            Pointer to EMU3S instance.
 * @param[in] phase                             IP3 phase or zone selection.
 * @param[in] p_zone                            Pointer to the IP3 zone configuration for interrupt signal.
 *
 * @retval      FSP_SUCCESS                     Operation successfully.
 * @retval      FSP_ERR_ASSERTION               A required pointer is NULL.
 * @retval      FSP_ERR_NOT_OPEN                The module is not opened.
 * @retval      FSP_ERR_INVALID_ARGUMENT        Invalid input configuration.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_Ip3InterruptSet (emu3s_ctrl_t * const         p_ctrl,
                                   emu3s_ip3_phase_t            phase,
                                   emu3s_ip3_zone_cfg_t const * p_zone)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_zone);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    emu3s_extended_cfg_t const * p_extend = (emu3s_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    FSP_ERROR_RETURN(((p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_INDEPENDENT) &&
                      ((phase == EMU3S_IP3_PHASE_U) ||
                       (phase == EMU3S_IP3_PHASE_V) ||
                       (phase == EMU3S_IP3_PHASE_W))) ||
                     (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_COMMON),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(((p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_COMMON) &&
                      ((phase == EMU3S_IP3_PHASE_UVW_ZONE_0_31) ||
                       (phase == EMU3S_IP3_PHASE_UVW_ZONE_32_63) ||
                       (phase == EMU3S_IP3_PHASE_UVW_ZONE_64_95))) ||
                     (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_INDEPENDENT),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    emu3s_ip3_zone_set(phase,
                       p_zone,
                       &p_instance_ctrl->p_reg->EMU3nIR3INT0,
                       &p_instance_ctrl->p_reg->EMU3nIR3INT1,
                       &p_instance_ctrl->p_reg->EMU3nIR3INT2);

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_Ip3InterruptSet */

/*******************************************************************************************************************//**
 * Configure A/D coversion trigger output signals for IP3.
 *
 * Implements @ref emu3s_api_t::ip3ADConvTriggerSet.
 *
 * @param[in] p_ctrl                            Pointer to EMU3S instance.
 * @param[in] phase                             IP3 phase or zone selection.
 * @param[in] p_zone                            Pointer to the IP3 zone configuration for AD conversion start trigger.
 *
 * @retval      FSP_SUCCESS                     Operation successfully.
 * @retval      FSP_ERR_ASSERTION               A required pointer is NULL.
 * @retval      FSP_ERR_NOT_OPEN                The module is not opened.
 * @retval      FSP_ERR_INVALID_ARGUMENT        Invalid input configuration.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_Ip3ADConvTriggerSet (emu3s_ctrl_t * const         p_ctrl,
                                       emu3s_ip3_phase_t            phase,
                                       emu3s_ip3_zone_cfg_t const * p_zone)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_zone);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    emu3s_extended_cfg_t const * p_extend = (emu3s_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

    FSP_ERROR_RETURN(((p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_INDEPENDENT) &&
                      ((phase == EMU3S_IP3_PHASE_U) ||
                       (phase == EMU3S_IP3_PHASE_V) ||
                       (phase == EMU3S_IP3_PHASE_W))) ||
                     (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_COMMON),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(((p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_COMMON) &&
                      ((phase == EMU3S_IP3_PHASE_UVW_ZONE_0_31) ||
                       (phase == EMU3S_IP3_PHASE_UVW_ZONE_32_63) ||
                       (phase == EMU3S_IP3_PHASE_UVW_ZONE_64_95))) ||
                     (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_INDEPENDENT),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    emu3s_ip3_zone_set(phase,
                       p_zone,
                       &p_instance_ctrl->p_reg->EMU3nIR3ADC0,
                       &p_instance_ctrl->p_reg->EMU3nIR3ADC1,
                       &p_instance_ctrl->p_reg->EMU3nIR3ADC2);

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_Ip3ADConvTriggerSet */

/*******************************************************************************************************************//**
 * Sets offset values for IP3 phase and common offset.
 *
 * Implements @ref emu3s_api_t::ip3OffsetSet.
 *
 * @param[in]  p_ctrl   Pointer to EMU3S instance.
 * @param[in]  p_offset Pointer to offset configuration structure.
 *
 * @retval     FSP_SUCCESS              Offset values set successfully.
 * @retval     FSP_ERR_ASSERTION        Pointer to control block or configuration is NULL.
 * @retval     FSP_ERR_INVALID_ARGUMENT Invalid input configuration.
 * @retval     FSP_ERR_NOT_OPEN         Module is not open.
 *
 * @note Electrical angle after offset addition must not shift >= 180 deg from reference.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_Ip3OffsetSet (emu3s_ctrl_t * const p_ctrl, emu3s_ip3_offset_cfg_t const * p_offset)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_offset);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((p_offset->u_offset <= EMU3S_MAX_12BIT), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((p_offset->v_offset <= EMU3S_MAX_12BIT), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((p_offset->w_offset <= EMU3S_MAX_12BIT), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((p_offset->common_offset <= EMU3S_MAX_12BIT), FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Set offset value */
    p_instance_ctrl->p_reg->EMU3nIR3COFSU   = (uint16_t) ((uint16_t) p_offset->u_offset & EMU3S_MASK_12BIT);
    p_instance_ctrl->p_reg->EMU3nIR3COFSV   = (uint16_t) ((uint16_t) p_offset->v_offset & EMU3S_MASK_12BIT);
    p_instance_ctrl->p_reg->EMU3nIR3COFSW   = (uint16_t) ((uint16_t) p_offset->w_offset & EMU3S_MASK_12BIT);
    p_instance_ctrl->p_reg->EMU3nIR3COFSALL = (uint16_t) ((uint16_t) p_offset->common_offset & EMU3S_MASK_12BIT);

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_Ip3OffsetSet */

/*******************************************************************************************************************//**
 * Configure compare value and ouput pattern for IP3.
 *
 * Implements @ref emu3s_api_t::ip3CompareValueSet.
 *
 * @param[in] p_ctrl                            Pointer to EMU3S instance.
 * @param[in] phase                             IP3 phase or zone selection.
 * @param[in] p_table                           Pointer to IP3 compare table entry (compare value and output pattern).
 *
 * @retval      FSP_SUCCESS                     Operation successfully.
 * @retval      FSP_ERR_ASSERTION               A required pointer is NULL.
 * @retval      FSP_ERR_NOT_OPEN                The module is not opened.
 * @retval      FSP_ERR_INVALID_ARGUMENT        Invalid input configuration.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_Ip3CompareValueSet (emu3s_ctrl_t * const          p_ctrl,
                                      emu3s_ip3_phase_t             phase,
                                      emu3s_ip3_cmp_table_t const * p_table)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_table);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    emu3s_extended_cfg_t const * p_extend = (emu3s_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extend);
    FSP_ERROR_RETURN(((p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_INDEPENDENT) &&
                      ((phase == EMU3S_IP3_PHASE_U) ||
                       (phase == EMU3S_IP3_PHASE_V) ||
                       (phase == EMU3S_IP3_PHASE_W))) ||
                     (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_COMMON),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(((p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_COMMON) &&
                      (phase == EMU3S_IP3_PHASE_UVW)) ||
                     (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_INDEPENDENT),
                     FSP_ERR_INVALID_ARGUMENT);

    uint32_t zone_valid_reg = p_instance_ctrl->p_reg->EMU3nIR3VALN;
    emu3s_ip3_cmp_entry_t const * p_entry;
    uint32_t valid_zone_num = 0U;
    uint32_t zone_num       = 0U;

    switch (phase)
    {
        case EMU3S_IP3_PHASE_U:
        {
            valid_zone_num = zone_valid_reg & EMU3S_MASK_6BIT;
            break;
        }

        case EMU3S_IP3_PHASE_V:
        {
            valid_zone_num = (zone_valid_reg >> EMU3S_BYTE1_POS) & EMU3S_MASK_6BIT;
            break;
        }

        case EMU3S_IP3_PHASE_W:
        {
            valid_zone_num = (zone_valid_reg >> EMU3S_BYTE2_POS) & EMU3S_MASK_6BIT;
            break;
        }

        case EMU3S_IP3_PHASE_UVW:
        {
            valid_zone_num = zone_valid_reg & EMU3S_MASK_7BIT;
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    if (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_INDEPENDENT)
    {
        p_entry  = p_table->phase_entry;
        zone_num = EMU3S_IP3_ZONE_NUM;
    }
    else if (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_COMMON)
    {
        p_entry  = p_table->common_entry;
        zone_num = EMU3S_PHASE_NUM * EMU3S_IP3_ZONE_NUM;
    }
    else
    {
        /* Do nothing */
    }

    for (uint32_t zone_idx = 0U; zone_idx < zone_num; zone_idx++)
    {
        if (zone_idx >= valid_zone_num)
        {
            /* Zone outside valid range must be 0 */
            FSP_ERROR_RETURN(p_entry[zone_idx].cmp == 0U, FSP_ERR_INVALID_ARGUMENT);
            FSP_ERROR_RETURN((uint8_t) p_entry[zone_idx].level == 0U, FSP_ERR_INVALID_ARGUMENT);
        }
        else
        {
            /* Check compare value range */
            FSP_ERROR_RETURN(p_entry[zone_idx].cmp <= EMU3S_MASK_12BIT, FSP_ERR_INVALID_ARGUMENT);

            /* Check ascending order */
            if ((zone_idx + 1U) < valid_zone_num)
            {
                FSP_ERROR_RETURN(p_entry[zone_idx + 1U].cmp > p_entry[zone_idx].cmp, FSP_ERR_INVALID_ARGUMENT);
            }
        }
    }
#endif

    if (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_INDEPENDENT)
    {
        /* Select compare write zone */
        p_instance_ctrl->p_reg->EMU3nIR3CMPWRMD = (uint8_t) (1U << (uint8_t) phase);

        /* Write compare table for single phase */
        for (uint32_t zone_idx = 0U; zone_idx < EMU3S_IP3_ZONE_NUM; zone_idx++)
        {
            p_instance_ctrl->p_reg->EMU3nIR3CMP[zone_idx] =
                EMU3S_IP3_CMP_REG_VALUE(p_table->phase_entry[zone_idx].level, p_table->phase_entry[zone_idx].cmp);
        }
    }
    else if (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_COMMON)
    {
        /* Loop through 3 phases: U, V, W */
        for (uint8_t phase_idx = (uint8_t) EMU3S_IP3_PHASE_U; phase_idx <= (uint8_t) EMU3S_IP3_PHASE_W; phase_idx++)
        {
            /* Select compare write zone */
            p_instance_ctrl->p_reg->EMU3nIR3CMPWRMD = (uint8_t) (1U << phase_idx);

            /* Write compare table for this phase (32 zones per phase) */
            for (uint32_t zone_idx = 0U; zone_idx < EMU3S_IP3_ZONE_NUM; zone_idx++)
            {
                uint32_t cmp_reg_no = ((uint32_t) phase_idx - (uint32_t) EMU3S_IP3_PHASE_U) *
                                      EMU3S_IP3_ZONE_NUM + zone_idx; /* PRQA S 3395 EOF # Advisory R-12.1*/
                p_instance_ctrl->p_reg->EMU3nIR3CMP[zone_idx] =
                    EMU3S_IP3_CMP_REG_VALUE(p_table->common_entry[cmp_reg_no].level,
                                            p_table->common_entry[cmp_reg_no].cmp);
            }
        }
    }
    else
    {
        /* Do nothing */
    }

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_Ip3CompareValueSet */

/*******************************************************************************************************************//**
 * Get compare value and pattern of IP3.
 *
 * Implements @ref emu3s_api_t::ip3CompareValueGet.
 *
 * @param[in]  p_ctrl                            Pointer to EMU3S instance.
 * @param[in]  phase                             IP3 phase or zone selection.
 * @param[out] p_table                           Pointer to IP3 compare table (compare value and output pattern).
 *
 * @retval      FSP_SUCCESS                     Operation successfully.
 * @retval      FSP_ERR_ASSERTION               A required pointer is NULL.
 * @retval      FSP_ERR_NOT_OPEN                The module is not opened.
 * @retval      FSP_ERR_INVALID_ARGUMENT        Invalid input configuration.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_Ip3CompareValueGet (emu3s_ctrl_t * const    p_ctrl,
                                      emu3s_ip3_phase_t       phase,
                                      emu3s_ip3_cmp_table_t * p_table)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_table);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    emu3s_extended_cfg_t const * p_extend = (emu3s_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extend);
    FSP_ERROR_RETURN(((p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_INDEPENDENT) &&
                      ((phase == EMU3S_IP3_PHASE_U) ||
                       (phase == EMU3S_IP3_PHASE_V) ||
                       (phase == EMU3S_IP3_PHASE_W))) ||
                     (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_COMMON),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(((p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_COMMON) &&
                      (phase == EMU3S_IP3_PHASE_UVW)) ||
                     (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_INDEPENDENT),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    if (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_INDEPENDENT)
    {
        /* Select compare read zone */
        p_instance_ctrl->p_reg->EMU3nIR3CMPRDMD = (uint8_t) (phase);

        /* Read compare table for one phase */
        for (uint32_t zone_idx = 0U; zone_idx < EMU3S_IP3_ZONE_NUM; zone_idx++)
        {
            p_table->phase_entry[zone_idx].level = emu3s_ip3_cmp_get_level(p_instance_ctrl->p_reg
                                                                           ->EMU3nIR3CMP[zone_idx]);
            p_table->phase_entry[zone_idx].cmp = emu3s_ip3_cmp_get_value(p_instance_ctrl->p_reg
                                                                         ->EMU3nIR3CMP[zone_idx]);
        }
    }
    else if (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_COMMON)
    {
        /* Loop through 3 phases: U, V, W */
        for (uint8_t phase_idx = (uint8_t) EMU3S_IP3_PHASE_U; phase_idx <= (uint8_t) EMU3S_IP3_PHASE_W; phase_idx++)
        {
            /* Select compare read zone */
            p_instance_ctrl->p_reg->EMU3nIR3CMPRDMD = (uint8_t) (phase_idx);

            /* Write compare table for this phase (32 zones per phase) */
            for (uint32_t zone_idx = 0U; zone_idx < EMU3S_IP3_ZONE_NUM; zone_idx++)
            {
                uint32_t index = ((uint32_t) phase_idx - (uint32_t) EMU3S_IP3_PHASE_U) * EMU3S_IP3_ZONE_NUM + zone_idx;

                p_table->common_entry[index].level = emu3s_ip3_cmp_get_level(p_instance_ctrl->p_reg
                                                                             ->EMU3nIR3CMP[zone_idx]);
                p_table->common_entry[index].cmp = emu3s_ip3_cmp_get_value(p_instance_ctrl->p_reg
                                                                           ->EMU3nIR3CMP[zone_idx]);
            }
        }
    }
    else
    {
        /* Do nothing */
    }

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_Ip3CompareValueGet */

/*******************************************************************************************************************//**
 * Configure valid zone for IP3.
 *
 * Implements @ref emu3s_api_t::ip3ValidZoneSet.
 *
 * @param[in] p_ctrl                            Pointer to EMU3S instance.
 * @param[in] p_zone                            Pointer to IP3 valid zone configuration.
 *
 * @retval      FSP_SUCCESS                     Operation successfully.
 * @retval      FSP_ERR_ASSERTION               A required pointer is NULL.
 * @retval      FSP_ERR_NOT_OPEN                The module is not opened.
 * @retval      FSP_ERR_INVALID_ARGUMENT        Invalid input configuration.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_Ip3ValidZoneSet (emu3s_ctrl_t * const p_ctrl, emu3s_ip3_valid_zone_t const * p_zone)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_zone);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    emu3s_extended_cfg_t const * p_extend = (emu3s_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extend);
    FSP_ERROR_RETURN(((p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_INDEPENDENT) &&
                      ((p_zone->u_phase_valid_zone_num >= EMU3S_IP3_VALID_ZONE_NUM_MIN) &&
                       (p_zone->u_phase_valid_zone_num <= EMU3S_IP3_ZONE_NUM)) &&
                      ((p_zone->v_phase_valid_zone_num >= EMU3S_IP3_VALID_ZONE_NUM_MIN) &&
                       (p_zone->v_phase_valid_zone_num <= EMU3S_IP3_ZONE_NUM)) &&
                      ((p_zone->w_phase_valid_zone_num >= EMU3S_IP3_VALID_ZONE_NUM_MIN) &&
                       (p_zone->w_phase_valid_zone_num <= EMU3S_IP3_ZONE_NUM))) ||
                     (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_COMMON),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(((p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_COMMON) &&
                      ((p_zone->common_zone_num >= EMU3S_IP3_VALID_ZONE_NUM_MIN) &&
                       (p_zone->common_zone_num <= EMU3S_IP3_VALID_ZONE_NUM_MAX))) ||
                     (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_INDEPENDENT),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    uint32_t zone_cfg = 0U;

    /* Independent mode */
    if (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_INDEPENDENT)
    {
        uint8_t u1_w_valid = (uint8_t) (p_zone->w_phase_valid_zone_num & EMU3S_MASK_6BIT);
        uint8_t u1_v_valid = (uint8_t) (p_zone->v_phase_valid_zone_num & EMU3S_MASK_6BIT);
        uint8_t u1_u_valid = (uint8_t) (p_zone->u_phase_valid_zone_num & EMU3S_MASK_6BIT);

        zone_cfg = ((uint32_t) u1_w_valid << EMU3S_BYTE2_POS) |
                   ((uint32_t) u1_v_valid << EMU3S_BYTE1_POS) |
                   ((uint32_t) u1_u_valid);
    }
    /* Common mode */
    else if (p_extend->ip3_comp_mode == EMU3S_IP3_COMPARE_MODE_COMMON)
    {
        uint16_t common_valid = (uint16_t) (p_zone->common_zone_num & EMU3S_MASK_7BIT);
        zone_cfg = (uint32_t) common_valid;
    }
    else
    {
        /* Do nothing */
    }

    p_instance_ctrl->p_reg->EMU3nIR3VALN = zone_cfg;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_Ip3ValidZoneSet */

/*******************************************************************************************************************//**
 * Generate an IP3 reflection trigger.
 *
 * Implements @ref emu3s_api_t::ip3ReflectTrigger.
 *
 * @param[in] p_ctrl                            Pointer to EMU3S instance.
 *
 * @retval      FSP_SUCCESS                     Operation successfully.
 * @retval      FSP_ERR_ASSERTION               A required pointer is NULL.
 * @retval      FSP_ERR_NOT_OPEN                The module is not opened.
 * @retval      FSP_ERR_INVALID_STATE           API not valid in the current state.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_Ip3ReflectTrigger (emu3s_ctrl_t * const p_ctrl)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* At least one register set to batch transfer */
    if (EMU3S_IP3_ANY_REG_IN_BATCH_MODE(p_instance_ctrl->p_reg->EMU3nIR3REFMODE))
    {
        p_instance_ctrl->p_reg->EMU3nIR3TRG_b.TRG = EMU3S_IP3_TRG_FETCH;
    }
    else
    {
        return FSP_ERR_INVALID_STATE;
    }

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_Ip3ReflectTrigger */

/*******************************************************************************************************************//**
 * Write data to handshake registers.
 *
 * Implements @ref emu3s_api_t::handshakeDataSet.
 *
 * @param[in] p_ctrl                    Pointer to EMU3S instance.
 * @param[in] set_id                    Set index (0->5).
 * @param[in] slot_id                   Slot index (0->3).
 * @param[in] data                      Written value.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_HandshakeDataSet (emu3s_ctrl_t * const   p_ctrl,
                                    emu3s_handshake_set_t  set_id,
                                    emu3s_handshake_slot_t slot_id,
                                    uint16_t               data)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Base address of EMU3nDATSETW00
     * EMU3nDATSETW00 = <EMU3n_base> + 0x820
     * Each register is 16-bit (2 bytes)
     * Continuous layout:
     *   index = (set_id * 4) + slot_id
     */
    volatile uint16_t * p_base =
        (volatile uint16_t *) &p_instance_ctrl->p_reg->EMU3nDATSETW00;

    /* Write handshake data */
    p_base[((uint32_t) set_id * EMU3S_HANDSHAKE_SLOT_COUNT) + (uint32_t) slot_id] = data;

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_HandshakeDataSet */

/*******************************************************************************************************************//**
 * Trigger transfer to write/read data to/from buffer.
 *
 * Implements @ref emu3s_api_t::handshakeTrigger.
 *
 * @param[in] p_ctrl                     Pointer to EMU3S instance.
 * @param[in] set_id                     Set index (0->5).
 * @param[in] trigger_type               Type of trigger transfer.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_HandshakeTrigger (emu3s_ctrl_t * const           p_ctrl,
                                    emu3s_handshake_set_t          set_id,
                                    emu3s_handshake_trigger_type_t trigger_type)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Trigger transfer based on enum type */
    if (trigger_type == EMU3S_HANDSHAKE_TRIGGER_WRITE)
    {
        p_instance_ctrl->p_reg->EMU3nDATSETWB = (uint8_t) (1U << (uint8_t) set_id);
    }
    else                               /* EMU3S_HANDSHAKE_TRIGGER_READ */
    {
        p_instance_ctrl->p_reg->EMU3nDATSETBR = (uint8_t) (1U << (uint8_t) set_id);
    }

    return FSP_SUCCESS;
}

/* End of function R_EMU3S_HandshakeWriteTrigger */

/*******************************************************************************************************************//**
 * Write data to handshake registers.
 *
 * Implements @ref emu3s_api_t::handshakeDataGet.
 *
 * @param[in]  p_ctrl                    Pointer to EMU3S instance.
 * @param[in]  set_id                    Set index (0->5).
 * @param[in]  slot_id                   Slot index (0->3).
 * @param[out] p_data                    Pointer to read data.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_HandshakeDataGet (emu3s_ctrl_t * const   p_ctrl,
                                    emu3s_handshake_set_t  set_id,
                                    emu3s_handshake_slot_t slot_id,
                                    uint16_t             * p_data)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_data);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Base address of EMU3nDATSETR00 */
    volatile uint16_t * p_base =
        (volatile uint16_t *) (uintptr_t) &p_instance_ctrl->p_reg->EMU3nDATSETR00; /* PRQA S 0303 EOF # Advisory R-11.4 */

    /* Read handshake data */
    *p_data = p_base[((uint32_t) set_id * EMU3S_HANDSHAKE_SLOT_COUNT) + (uint32_t) slot_id];

    return FSP_SUCCESS;
}

/* End of function R_EMU3S_HandshakeDataGet */

/*******************************************************************************************************************//**
 * Startup specific IP by software.
 *
 * Implements @ref emu3s_api_t::swStart.
 *
 * @param[in]  p_ctrl                    Pointer to EMU3S instance.
 * @param[in]  ip_start                  IP to start by software.
 *
 * @retval  FSP_SUCCESS                  Register updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_EMU3S_SoftwareStart (emu3s_ctrl_t * const p_ctrl, emu3s_software_startup_t ip_start)
{
    emu3s_instance_ctrl_t * const p_instance_ctrl = (emu3s_instance_ctrl_t *) p_ctrl;

#if EMU3S_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(EMU3S_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    switch (ip_start)
    {
        case EMU3S_SOFTWARE_STARTUP_INPUT_IP:
        {
            /* Startup trigger source must be set to software trigger */
            if ((uint8_t) EMU3S_INPUT_IP_STARTUP_TRIGGER_SOFTWARE == p_instance_ctrl->p_reg->EMU3nIPTRG_b.INIPTRG)
            {
                /* Setting this bit to 1 to trigger Input IP */
                p_instance_ctrl->p_reg->EMU3nIPSFT_b.INIPSFT = 1U;
            }
            else
            {
                return FSP_ERR_INVALID_MODE;
            }

            break;
        }

        case EMU3S_SOFTWARE_STARTUP_PI_IP:
        {
            /* Startup trigger source must be set to software trigger */
            if ((uint8_t) EMU3S_PI_CONTROL_IP_STARTUP_TRIGGER_SOFTWARE == p_instance_ctrl->p_reg->EMU3nIPTRG_b.PIIPTRG)
            {
                /* Setting this bit to 1 to trigger PI IP */
                p_instance_ctrl->p_reg->EMU3nIPSFT_b.PIIPSFT = 1U;
            }
            else
            {
                return FSP_ERR_INVALID_MODE;
            }

            break;
        }

        case EMU3S_SOFTWARE_STARTUP_PWM_IP:
        {
            /* Startup trigger source must be set to software trigger */
            if ((uint8_t) EMU3S_PWM_IP_STARTUP_TRIGGER_SOFTWARE == p_instance_ctrl->p_reg->EMU3nIPTRG_b.PWMIPTRG)
            {
                /* Setting this bit to 1 to trigger PWM IP */
                p_instance_ctrl->p_reg->EMU3nIPSFT_b.PWMIPSFT = 1U;
            }
            else
            {
                return FSP_ERR_INVALID_MODE;
            }

            break;
        }

        case EMU3S_SOFTWARE_STARTUP_RECTANGLE_IP:
        {
            /* Startup trigger source must be set to software trigger */
            if ((uint8_t) EMU3S_RECTANGLE_STARTUP_TRIGGER_SOFTWARE == p_instance_ctrl->p_reg->EMU3nIPTRG_b.RECIPTRG)
            {
                /* Setting this bit to 1 to trigger Rectangle IP */
                p_instance_ctrl->p_reg->EMU3nIPSFT_b.RECIPSFT = 1U;
            }
            else
            {
                return FSP_ERR_INVALID_MODE;
            }

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    return FSP_SUCCESS;
}                                      /* End of function R_EMU3S_SoftwareStart */

/*******************************************************************************************************************//**
 * @} (end addtogroup EMU3S)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/

BSP_INTERRUPT_ATTRIBUTE void emu3s_int_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE;

    /* Recover ISR context saved in open. */
    IRQn_Type               irq             = R_FSP_CurrentIrqGet();
    emu3s_instance_ctrl_t * p_instance_ctrl = (emu3s_instance_ctrl_t *) R_FSP_IsrContextGet(irq);
    uint8_t                 interrupt_line  = 0U;
    R_EMU3S0_Type         * p_reg           = p_instance_ctrl->p_reg;
    volatile uint32_t     * p_inten         = (volatile uint32_t *) (uintptr_t) &p_reg->EMU3nINT0;
    volatile uint16_t     * p_erren         = (volatile uint16_t *) (uintptr_t) &p_reg->EMU3nERR0;
    uint32_t                intsd           = p_reg->EMU3nINTSD;    // interrupt status
    uint8_t                 intst           = p_reg->EMU3nIR3INTST; // IP3 interrupt status
    uint8_t                 adcst           = p_reg->EMU3nIR3ADCST; // IP3 a/d startup status
    uint16_t                admon           = p_reg->EMU3nADMON;    // A/D startup status
    int32_t                 line_offset;

    /* Calculate interrupt line */
    if (EMU3S_UNIT0 == p_instance_ctrl->p_cfg->unit)
    {
        line_offset    = (int32_t) irq - (int32_t) VECTOR_NUMBER_EMU0_INT_0;
        interrupt_line = (uint8_t) line_offset;
    }
    else if (EMU3S_UNIT1 == p_instance_ctrl->p_cfg->unit)
    {
        line_offset    = (int32_t) irq - (int32_t) VECTOR_NUMBER_EMU1_INT_0;
        interrupt_line = (uint8_t) line_offset;
    }
    else
    {
        /* Do nothing */
    }

    /* Select corresponding INTx/ERRx register based on interrupt line */
    uint32_t inten = p_inten[interrupt_line];
    uint16_t erren = p_erren[interrupt_line];

    emu3s_callback_args_ctrl_t * p_cb_ctrl = &p_instance_ctrl->st_callback_args_ctrl[interrupt_line];

    /* Setup parameters for the user-supplied callback function. */
    emu3s_callback_args_t callback_args = {0};

    /* Initial event value for IP3. */
    callback_args.ip3_event.interrupt.phase_u = EMU3S_IP3_NONE;
    callback_args.ip3_event.interrupt.phase_v = EMU3S_IP3_NONE;
    callback_args.ip3_event.interrupt.phase_w = EMU3S_IP3_NONE;

    callback_args.ip3_event.ad_startup.phase_u = EMU3S_IP3_NONE;
    callback_args.ip3_event.ad_startup.phase_v = EMU3S_IP3_NONE;
    callback_args.ip3_event.ad_startup.phase_w = EMU3S_IP3_NONE;

    /* Store callback arguments in memory provided by user if available. This allows callback arguments to be
     * stored in non-secure memory so they can be accessed by a non-secure callback function. */
    emu3s_callback_args_t * p_args = p_cb_ctrl->p_callback_memory;

    if (NULL == p_args)
    {
        /* Store on stack. */
        p_args = &callback_args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        callback_args = *p_args;
    }

    /* ===== Interrupt event ===== */
    /* Store interrupt source. */
    p_args->interrupt_event.all = intsd & inten; // Save only the events that have their source enabled

    /* Clear interrupt flag. */
    p_reg->EMU3nINTSDC = intsd;

    /* ===== Error event ===== */
    if (0U != (intsd & EMU3S_INT_ERROR_MASK))
    {
        uint16_t errsd = p_reg->EMU3nERRSD;

        /* Store error source. */
        p_args->error_event.all = (uint16_t) (errsd & erren); // Save only the events that have their source enabled

        if (0U != (errsd & EMU3S_ERR_ZDEF_MASK))
        {
            p_args->zero_div_detection = (emu3s_zero_div_err_t) p_reg->EMU3nZDMON;
        }

        if (0U != (errsd & EMU3S_ERR_OVF_MASK))
        {
            p_args->overflow_detection = (emu3s_overflow_err_t) p_reg->EMU3nOFMON;
        }

        /* Clear error flag. */
        p_reg->EMU3nERRSDC = errsd;
    }

    /* ===== Store IP3 interrupt & A/D startup events ===== */
    if (0U != intst)
    {
        if ((0U != (inten & EMU3S_INT_IREC3_U_MASK)) &&
            (0U != (intst & EMU3S_IP3_PHASE_MASK((uint8_t) EMU3S_IP3_PHASE_U))))
        {
            p_args->ip3_event.interrupt.phase_u = (emu3s_ip3_src_t) p_reg->EMU3nIR3UINTMEM;
        }

        if ((0U != (inten & EMU3S_INT_IREC3_V_MASK)) &&
            (0U != (intst & EMU3S_IP3_PHASE_MASK((uint8_t) EMU3S_IP3_PHASE_V))))
        {
            p_args->ip3_event.interrupt.phase_v = (emu3s_ip3_src_t) p_reg->EMU3nIR3VINTMEM;
        }

        if ((0U != (inten & EMU3S_INT_IREC3_W_MASK)) &&
            (0U != (intst & EMU3S_IP3_PHASE_MASK((uint8_t) EMU3S_IP3_PHASE_W))))
        {
            p_args->ip3_event.interrupt.phase_w = (emu3s_ip3_src_t) p_reg->EMU3nIR3WINTMEM;
        }

        /* Clear interrupt flag. */
        p_reg->EMU3nIR3INTCLEAR = intst;
    }

    if (0U != adcst)
    {
        if ((0U != (inten & EMU3S_INT_IREC3_U_MASK)) &&
            (0U != (adcst & EMU3S_IP3_PHASE_MASK((uint8_t) EMU3S_IP3_PHASE_U))))
        {
            p_args->ip3_event.ad_startup.phase_u = (emu3s_ip3_src_t) p_reg->EMU3nIR3UADCMEM;
        }

        if ((0U != (inten & EMU3S_INT_IREC3_V_MASK)) &&
            (0U != (adcst & EMU3S_IP3_PHASE_MASK((uint8_t) EMU3S_IP3_PHASE_V))))
        {
            p_args->ip3_event.ad_startup.phase_v = (emu3s_ip3_src_t) p_reg->EMU3nIR3VADCMEM;
        }

        if ((0U != (inten & EMU3S_INT_IREC3_W_MASK)) &&
            (0U != (adcst & EMU3S_IP3_PHASE_MASK((uint8_t) EMU3S_IP3_PHASE_W))))
        {
            p_args->ip3_event.ad_startup.phase_w = (emu3s_ip3_src_t) p_reg->EMU3nIR3WADCMEM;
        }

        /* Clear startup trigger flag. */
        p_reg->EMU3nIR3ADCCLEAR = adcst;
    }

    /* ===== Store A/D startup trigger event ===== */
    if (0U != admon)
    {
        /* Store A/D startup event. */
        p_args->ad_trig_event.all = admon;

        /* Clear startup trigger flag. */
        p_reg->EMU3nADMONC = admon;
    }

    p_args->p_context = p_cb_ctrl->p_context;

    /* If the project is not Trustzone Secure, no need to change security state in order to call the callback. */
    if (NULL != p_cb_ctrl->p_callback)
    {
        p_cb_ctrl->p_callback(p_args);
    }

    if (NULL != p_cb_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_cb_ctrl->p_callback_memory = callback_args;
    }

    /* Clear pending IRQ to make sure it doesn't fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE;
}                                      /* End of function emu3s_int_isr */

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : emu3s_fixed_q20_12.
 *
 * Description   : Convert a floating-point value to Q20.12 fixed-point signed format.
 *
 * @param[in]  f4_input_value                       Floating-point value to convert.
 *
 * Return Value  : Q20.12 fixed-point signed representation of f4_input_value.
 **********************************************************************************************************************/
static inline int32_t emu3s_fixed_q20_12 (float f4_input_value)
{
    float f4_scaled = f4_input_value * 4096.0F;

    return (int32_t) f4_scaled;
}                                      /* End of function emu3s_fixed_q20_12 */

/***********************************************************************************************************************
 * Function Name : emu3s_fixed_q16_16.
 *
 * Description   : Convert a floating-point value to Q16.16 fixed-point signed format.
 *
 * @param[in]  f4_input_value                       Floating-point value to convert.
 *
 * Return Value  : Q16.16 fixed-point signed representation of f4_input_value.
 **********************************************************************************************************************/
static inline int32_t emu3s_fixed_q16_16 (float f4_input_value)
{
    float f4_scaled = f4_input_value * 65536.0F;

    return (int32_t) f4_scaled;
}                                      /* End of function emu3s_fixed_q16_16 */

/***********************************************************************************************************************
 * Function Name : emu3s_bit.
 *
 * Description   : Compute a 32-bit mask with a single bit set at the given position.
 *
 * @param[in]  u1_bit_pos                       Bit position (0-31).
 *
 * Return Value  : 32-bit value with bit n set.
 **********************************************************************************************************************/
static inline uint32_t emu3s_bit (uint8_t u1_bit_pos)
{
    return (uint32_t) 1U << (uint32_t) u1_bit_pos;
}                                      /* End of function emu3s_bit */

/***********************************************************************************************************************
 * Function Name : emu3s_bit_pos.
 *
 * Description   : Calculate the bit position (0-31) of a single-bit mask value.
 *
 * @param[in]  u4_bit_mask                      Single-bit mask value (must be a power of 2, non-zero).
 *
 * Return Value  : Bit position corresponding to u4_bit_mask.
 **********************************************************************************************************************/
static inline uint8_t emu3s_bit_pos (uint32_t u4_bit_mask)
{
    uint8_t u1_pos = 0U;

    if (0U != u4_bit_mask)
    {
        while (0U == (u4_bit_mask & 1U))
        {
            u4_bit_mask >>= 1U;        /* PRQA S 1338 EOF # Advisory R-17.8 */
            u1_pos       += 1U;
        }
    }

    return u1_pos;
}                                      /* End of function emu3s_bit_pos */

/***********************************************************************************************************************
 * Function Name : emu3s_set_bit32.
 *
 * Description   : Set a single bit in a 32-bit hardware register.
 *
 * @param[in]  p_reg_addr              Byte-address pointer to the target register.
 * @param[in]  u1_bit_pos              Bit position to set.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static inline void emu3s_set_bit32 (volatile uint8_t * p_reg_addr, uint8_t u1_bit_pos)
{
    volatile uint32_t * p_reg = (volatile uint32_t *) (uintptr_t) p_reg_addr;

    *p_reg |= emu3s_bit(u1_bit_pos);
}                                      /* End of function emu3s_set_bit32 */

/***********************************************************************************************************************
 * Function Name : emu3s_clear_bit32.
 *
 * Description   : Clear a single bit in a 32-bit hardware register.
 *
 * @param[in]  p_reg_addr              Byte-address pointer to the target register.
 * @param[in]  u1_bit_pos              Bit position to clear.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static inline void emu3s_clear_bit32 (volatile uint8_t * p_reg_addr, uint8_t u1_bit_pos)
{
    volatile uint32_t * p_reg = (volatile uint32_t *) (uintptr_t) p_reg_addr;

    *p_reg &= ~emu3s_bit(u1_bit_pos);
}                                      /* End of function emu3s_clear_bit32 */

/***********************************************************************************************************************
 * Function Name : emu3s_set_bit16.
 *
 * Description   : Set a single bit in a 16-bit hardware register.
 *
 * @param[in]  p_reg_addr              Byte-address pointer to the target register.
 * @param[in]  u1_bit_pos              Bit position to set.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static inline void emu3s_set_bit16 (volatile uint8_t * p_reg_addr, uint8_t u1_bit_pos)
{
    volatile uint16_t * p_reg = (volatile uint16_t *) (uintptr_t) p_reg_addr;

    *p_reg |= (uint16_t) emu3s_bit(u1_bit_pos);
}                                      /* End of function emu3s_set_bit16 */

/***********************************************************************************************************************
 * Function Name : emu3s_clear_bit16.
 *
 * Description   : Clear a single bit in a 16-bit hardware register.
 *
 * @param[in]  p_reg_addr              Byte-address pointer to the target register.
 * @param[in]  u1_bit_pos              Bit position to clear.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static inline void emu3s_clear_bit16 (volatile uint8_t * p_reg_addr, uint8_t u1_bit_pos)
{
    volatile uint16_t * p_reg = (volatile uint16_t *) (uintptr_t) p_reg_addr;

    *p_reg &= ~((uint16_t) emu3s_bit(u1_bit_pos));
}                                      /* End of function emu3s_clear_bit16 */

/***********************************************************************************************************************
 * Function Name : emu3s_pi_gain_calc.
 *
 * Description   : Designs current pi control gain by given parameters.
 *
 * @param[in]  st_motor                The pointer to the motor parameter structure.
 * @param[in]  st_design_params        The pointer to the motor control parameter structure.
 * @param[in]  p_pi_params             The pointer to the PI data structure.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void emu3s_pi_gain_calc (emu3s_motor_parameter_t  * st_motor,
                                emu3s_design_parameter_t * st_design_params,
                                emu3s_pi_params_t        * p_pi_params)
{
    float f4_temp0;
    float f4_temp1;

    /* d-axis, q-axis current PI gain. */
    f4_temp0 = EMU3S_TWO * st_design_params->f_current_zeta;
    f4_temp1 = EMU3S_TWOPI * st_design_params->f_current_omega;
    f4_temp0 = f4_temp0 * f4_temp1;
    f4_temp1 = (f4_temp1 * f4_temp1) * (st_design_params->f_current_ctrl_period * EMU3S_DIV_KHZ);

    p_pi_params->d_axis_kp = ((f4_temp0 * st_motor->f4_mtr_ld) - st_motor->f4_mtr_r);
    p_pi_params->d_axis_ki = (f4_temp1 * st_motor->f4_mtr_ld);

    p_pi_params->q_axis_kp = ((f4_temp0 * st_motor->f4_mtr_lq) - st_motor->f4_mtr_r);
    p_pi_params->q_axis_ki = (f4_temp1 * st_motor->f4_mtr_lq);
}                                      /* End of function emu3s_pi_gain_calc */

/***********************************************************************************************************************
 * Function Name : emu3s_pi_gain_update.
 *
 * Description   : Designs current pi control gain by given parameters.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_pi_param              The pointer to struct that stores PI Gains (in float),
 *                                     PI Limits (in float) and Vdmax (V), Vqmax (V)
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void emu3s_pi_gain_update (emu3s_instance_ctrl_t * const p_instance_ctrl, emu3s_pi_params_t * const p_pi_param)
{
    /* Update Kp, Ki parameters. */
    int32_t s4_gpd0 = emu3s_fixed_q16_16(p_pi_param->d_axis_kp0);
    int32_t s4_gpd  = emu3s_fixed_q16_16(p_pi_param->d_axis_kp);
    int32_t s4_gid  = emu3s_fixed_q16_16(p_pi_param->d_axis_ki);
    int32_t s4_gpq0 = emu3s_fixed_q16_16(p_pi_param->q_axis_kp0);
    int32_t s4_gpq  = emu3s_fixed_q16_16(p_pi_param->q_axis_kp);
    int32_t s4_giq  = emu3s_fixed_q16_16(p_pi_param->q_axis_ki);

    p_instance_ctrl->p_reg->EMU3nGPD0 = (uint32_t) s4_gpd0;
    p_instance_ctrl->p_reg->EMU3nGPD  = (uint32_t) s4_gpd;
    p_instance_ctrl->p_reg->EMU3nGID  = (uint32_t) s4_gid;
    p_instance_ctrl->p_reg->EMU3nGPQ0 = (uint32_t) s4_gpq0;
    p_instance_ctrl->p_reg->EMU3nGPQ  = (uint32_t) s4_gpq;
    p_instance_ctrl->p_reg->EMU3nGIQ  = (uint32_t) s4_giq;

    /* Update PI limit. */
    p_instance_ctrl->p_reg->EMU3nGIDMAX = p_pi_param->d_axis_max_integral;
    p_instance_ctrl->p_reg->EMU3nGIQMAX = p_pi_param->q_axis_max_integral;
    p_instance_ctrl->p_reg->EMU3nVDMAX  = p_pi_param->d_axis_max_voltage;
    p_instance_ctrl->p_reg->EMU3nVQMAX  = p_pi_param->q_axis_max_voltage;
}                                      /* End of function emu3s_pi_gain_update */

/***********************************************************************************************************************
 * Function Name : emu3s_common_open.
 *
 * Description   : Initializes control structure based on configuration.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to EMU3S configuration.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void emu3s_common_open (emu3s_instance_ctrl_t * const p_instance_ctrl, emu3s_cfg_t const * const p_cfg)
{
    /* Initialize control structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Set base address of EMU3S module. */
    uint32_t base_address = 0U;

    if (EMU3S_UNIT0 == p_instance_ctrl->p_cfg->unit)
    {
        base_address = (uint32_t) R_EMU3S0; /* PRQA S 0329 EOF # Advisory R-11.4 */
    }
    else if (EMU3S_UNIT1 == p_instance_ctrl->p_cfg->unit)
    {
        base_address = (uint32_t) R_EMU3S1;
    }
    else
    {
        /* Do nothing */
    }

    /* Set Base address of EMU3S module. */
    p_instance_ctrl->p_reg = (R_EMU3S0_Type *) base_address;
}                                      /* End of function emu3s_common_open */

/***********************************************************************************************************************
 * Function Name : emu3s_input_current_gain_update.
 *
 * Description   : Update the multiplication coefficient for each 3-phase current value.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  f_curr_gain             Current gain value.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void emu3s_input_current_gain_update (emu3s_instance_ctrl_t * const p_instance_ctrl, float f_curr_gain)
{
    /* Set value for current multiplication coefficient. */
    int32_t s4_curr_gain = emu3s_fixed_q16_16(f_curr_gain);
    p_instance_ctrl->p_reg->EMU3nDIVLSB = (uint32_t) s4_curr_gain;
}                                      /* End of function emu3s_input_current_gain_update */

/***********************************************************************************************************************
 * Function Name : emu3s_input_current_offset_set.
 *
 * Description   : Set value for EMU3nAD0OFS, EMU3nAD1OFS, EMU3nAD2OFS (Current offset value).
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  f_offset_iu             A/D offset value to applied to EMU3nAD2OFS.
 * @param[in]  f_offset_iv             A/D offset value to applied to EMU3nAD0OFS.
 * @param[in]  f_offset_iw             A/D offset value to applied to EMU3nAD1OFS.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void emu3s_input_current_offset_set (emu3s_instance_ctrl_t * const p_instance_ctrl,
                                            int16_t                       s2_offset_iu,
                                            int16_t                       s2_offset_iv,
                                            int16_t                       s2_offset_iw)
{
    /* Matching offset value according to Input IP */
    p_instance_ctrl->p_reg->EMU3nAD0OFS = (uint16_t) s2_offset_iv;
    p_instance_ctrl->p_reg->EMU3nAD1OFS = (uint16_t) s2_offset_iw;
    p_instance_ctrl->p_reg->EMU3nAD2OFS = (uint16_t) s2_offset_iu;
}                                      /* End of function emu3s_input_current_offset_set */

/***********************************************************************************************************************
 * Function Name : emu3s_iir_coeff_update.
 *
 * Description   : Set coefficients value for specific channel of IIR Filter.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  input_channel           Channel to input coefficient value.
 * @param[in]  p_iir_param             Pointer to struct that stores feedforward
 *                                     and feedback coefficients of IIR Filter.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void emu3s_iir_coeff_update (emu3s_instance_ctrl_t * const p_instance_ctrl,
                                    emu3s_iir_filter_channel_t    input_channel,
                                    emu3s_iir_params_t * const    p_iir_param)
{
    /* Update coefficient value configuration. */
    p_instance_ctrl->p_reg->EMU3nIIRICOEF_b.DATA = (uint32_t) p_iir_param->iir_input_coefficient;
    p_instance_ctrl->p_reg->EMU3nIIRCOEF0_b.DATA = (uint16_t) p_iir_param->iir_input_feedforward_coefficient_0;
    p_instance_ctrl->p_reg->EMU3nIIRCOEF1_b.DATA = (uint16_t) p_iir_param->iir_input_feedforward_coefficient_1; // (z^-1).
    p_instance_ctrl->p_reg->EMU3nIIRCOEF2_b.DATA = (uint16_t) p_iir_param->iir_input_feedforward_coefficient_2; // (z^-2).
    p_instance_ctrl->p_reg->EMU3nIIRCOEF3_b.DATA = (uint16_t) p_iir_param->iir_input_feedback_coefficient_0;    // (z^-1).
    p_instance_ctrl->p_reg->EMU3nIIRCOEF4_b.DATA = (uint16_t) p_iir_param->iir_input_feedback_coefficient_1;    // (z^-2).
    p_instance_ctrl->p_reg->EMU3nIIROCOEF_b.DATA = (uint32_t) p_iir_param->iir_output_coefficient;

    /* Reload coefficient to specific channel */
    if (EMU3S_IIR_FILTER_CHANNEL_0 == input_channel)
    {
        p_instance_ctrl->p_reg->EMU3nIIRRLD_b.RLD0 = (uint8_t) EMU3S_IIR_FILTER_RELOAD_COEFFICIENT;
    }
    else if (EMU3S_IIR_FILTER_CHANNEL_1 == input_channel)
    {
        p_instance_ctrl->p_reg->EMU3nIIRRLD_b.RLD1 = (uint8_t) EMU3S_IIR_FILTER_RELOAD_COEFFICIENT;
    }
    else
    {
        p_instance_ctrl->p_reg->EMU3nIIRRLD_b.RLD2 = (uint8_t) EMU3S_IIR_FILTER_RELOAD_COEFFICIENT;
    }
}                                      /* End of function emu3s_iir_coeff_update */

/***********************************************************************************************************************
 * Function Name : emu3s_ip3_cmp_get_level.
 *
 * Description   : Extract the rectangular wave pattern level (bit 15) from an IP3 compare register value.
 *
 * @param[in]  reg                     Raw 16-bit value read from the IP3 compare register (EMU3nIR3CMP).
 *
 * Return Value  : Rectangular wave pattern level extracted from bit 15 of the register value.
 **********************************************************************************************************************/
static inline emu3s_rect_wave_pattern_t emu3s_ip3_cmp_get_level (uint16_t reg)
{
    uint16_t tmp_val = (uint16_t) ((reg >> EMU3S_BIT_15) & EMU3S_MASK_1BIT);

    return (emu3s_rect_wave_pattern_t) tmp_val;
}                                      /* End of function emu3s_ip3_cmp_get_level */

/***********************************************************************************************************************
 * Function Name : emu3s_ip3_cmp_get_value.
 *
 * Description   : Extract the 12-bit compare value from an IP3 compare register value.
 *
 * @param[in]  reg                     Raw 16-bit value read from the IP3 compare register (EMU3nIR3CMP).
 *
 * Return Value  : 12-bit compare value extracted from the register value.
 **********************************************************************************************************************/
static inline uint16_t emu3s_ip3_cmp_get_value (uint16_t reg)
{
    return (uint16_t) (reg & EMU3S_MASK_12BIT);
}                                      /* End of function emu3s_ip3_cmp_get_value */

/***********************************************************************************************************************
 * Function Name : emu3s_ip3_zone_set.
 *
 * Description   : Configure IP3 zone settings for the specified phase.
 *
 * @param[in]  phase                   IP3 phase selection.
 * @param[in]  p_zone                  Pointer to IP3 zone configuration.
 * @param[in]  p_reg0                  Pointer to zone configuration register 0.
 * @param[in]  p_reg1                  Pointer to zone configuration register 1.
 * @param[in]  p_reg2                  Pointer to zone configuration register 2.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static inline void emu3s_ip3_zone_set (emu3s_ip3_phase_t            phase,
                                       emu3s_ip3_zone_cfg_t const * p_zone,
                                       volatile uint32_t          * p_reg0,
                                       volatile uint32_t          * p_reg1,
                                       volatile uint32_t          * p_reg2)
{
    uint32_t reg_value = 0;

    /* Convert zone enable table to 32-bit register value */
    for (uint32_t zone_idx = 0; zone_idx < EMU3S_IP3_ZONE_NUM; zone_idx++)
    {
        reg_value |= ((uint32_t) p_zone->zone[zone_idx] << zone_idx);
    }

    /* Set zone register */
    switch (phase)
    {
        case EMU3S_IP3_PHASE_U:
        case EMU3S_IP3_PHASE_UVW_ZONE_0_31:
        {
            *p_reg0 = reg_value;
            break;
        }

        case EMU3S_IP3_PHASE_V:
        case EMU3S_IP3_PHASE_UVW_ZONE_32_63:
        {
            *p_reg1 = reg_value;
            break;
        }

        case EMU3S_IP3_PHASE_W:
        case EMU3S_IP3_PHASE_UVW_ZONE_64_95:
        {
            *p_reg2 = reg_value;
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }
}                                      /* End of function emu3s_ip3_zone_set */

/***********************************************************************************************************************
 * Function Name : emu3s_idle_block_startup_set.
 *
 * Description   : Sets the startup sequence for a specific EMU3S arithmetic block (when IP in IDLE state).
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  ip                      Target IP (Input, PI Control, or PWM).
 * @param[in]  startup_mode            Software startup enable or disable.
 * @param[in]  block_enable            Enable hw block.
 * @param[in]  ip_block                Arithmetic block to configure.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void emu3s_idle_block_startup_set (emu3s_instance_ctrl_t * const p_instance_ctrl,
                                          emu3s_ip_idle_state_select_t  ip,
                                          emu3s_sw_startup_select_t     startup_mode,
                                          emu3s_specify_block_enable_t  block_enable,
                                          emu3s_ip_idle_block_t         ip_block)
{
    uint16_t reg_value = 0;

    if (ip == EMU3S_IDLE_INPUT_IP)
    {
        reg_value =
            (uint16_t) (((uint16_t) startup_mode << 12U) | ((uint16_t) block_enable << 8) |
                        (uint16_t) ip_block.input_block);
        p_instance_ctrl->p_reg->EMU3nFUNCIDLEGRPA0 |= reg_value;
    }
    else if (ip == EMU3S_IDLE_PI_CONTROL_IP)
    {
        reg_value =
            (uint16_t) (((uint16_t) startup_mode << 12U) | ((uint16_t) block_enable << 8) |
                        (uint16_t) ip_block.pi_block);
        p_instance_ctrl->p_reg->EMU3nFUNCIDLEGRPA1 |= reg_value;
    }
    else if (ip == EMU3S_IDLE_PWM_IP)
    {
        reg_value =
            (uint16_t) (((uint16_t) startup_mode << 12U) | ((uint16_t) block_enable << 8) |
                        (uint16_t) ip_block.pwm_block);
        p_instance_ctrl->p_reg->EMU3nFUNCIDLEGRPA2 |= reg_value;
    }
    else
    {
        /* Do nothing */
    }
}                                      /* End of function emu3s_idle_block_startup_set */

/***********************************************************************************************************************
 * Function Name : emu3s_block_transition_set.
 *
 * Description   : Sets the transition mode for a specific EMU3S arithmetic block.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  ip                      Target IP (Input, PI Control, or PWM).
 * @param[in]  ip_block                Arithmetic block to configure.
 * @param[in]  transition_mode         Transition mode to apply to the selected arithmetic block.
 *
 * Return Value  : None.
 **********************************************************************************************************************/
static void emu3s_block_transition_set (emu3s_instance_ctrl_t * const p_instance_ctrl,
                                        emu3s_ip_trans_select_t       ip,
                                        emu3s_ip_block_transition_t   ip_block,
                                        emu3s_block_transition_t      transition_mode)
{
    uint32_t reg_value = 0;

    if (ip == EMU3S_TRANS_INPUT_IP)
    {
        reg_value = (uint32_t) ((uint32_t) transition_mode << (uint32_t) ip_block.input_block);
        p_instance_ctrl->p_reg->EMU3nFUNCFLGRPA0 |= (uint16_t) reg_value;
    }
    else if (ip == EMU3S_TRANS_PI_CONTROL_IP)
    {
        reg_value = (uint32_t) ((uint32_t) transition_mode << (uint32_t) ip_block.pi_block);
        p_instance_ctrl->p_reg->EMU3nFUNCFLGRPA1 |= (uint8_t) reg_value;
    }
    else if (ip == EMU3S_TRANS_PWM_IP)
    {
        reg_value = (uint32_t) ((uint32_t) transition_mode << (uint32_t) ip_block.pwm_block);
        p_instance_ctrl->p_reg->EMU3nFUNCFLGRPA2 |= reg_value;
    }
    else
    {
        /* Do nothing */
    }
}                                      /* End of function emu3s_block_transition_set */
