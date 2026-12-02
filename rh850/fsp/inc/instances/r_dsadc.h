/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/
#ifndef R_DSADC_H
#define R_DSADC_H

/* PRQA S 0292 ++ # Dir-1.1 */

/*******************************************************************************************************************//**
 * @addtogroup DSADC
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_adc_api.h"
#include "r_dsadc_cfg.h"

FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define DSADC_UPPER_LOWER_LIMIT_TABLE_ENTRIES    (4U)
#define DSADC_NUMBER_OF_VIRTUAL_CHANNEL          (8U)

#define DSADC_TRANSFER_COUNT(info)    ((uint16_t) ((info).length[0]))        /* PRQA S 1534 # Rule-2.5 */
#define DSADC_SRC_ADDRESS(info)       ((void const *) ((info).p_address[0])) /* PRQA S 1534 # Rule-2.5 */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** DSADC start source used by R_DSADC_ScanStart(). */
typedef enum e_dsadc_start_source                   /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_START_SOURCE_SOFTWARE = 0U,               ///< Start by DSADCnADSTCR.ADST
    DSADC_START_SOURCE_HARDWARE_TRIGGER,            ///< Start by external/PIC trigger, ScanStart does not force ADST
    DSADC_START_SOURCE_SYNCHRONOUS                  ///< Start by DSADCSYNSTCR.ADSTART
} dsadc_start_source_t;

/** Unsigned output control for DSADCADGCR.UNSND. */
typedef enum e_dsadc_unsigned_output                /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_UNSIGNED_OUTPUT_DISABLE = 0U,             ///< Signed output mode
    DSADC_UNSIGNED_OUTPUT_ENABLE  = 1U              ///< Unsigned output mode
} dsadc_unsigned_output_t;

/** Wiring-break detection control for DSADCADGCR.ODE. */
typedef enum e_dsadc_wiring_break_detect            /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_WIRING_BREAK_DETECT_DISABLE = 0U,         ///< Disable wiring-break detection
    DSADC_WIRING_BREAK_DETECT_ENABLE  = 1U          ///< Enable wiring-break detection
} dsadc_wiring_break_detect_t;

/** Wiring-break detection function self-diagnosis control for DSADCADGCR.ODDE. */
typedef enum e_dsadc_wiring_break_self_diag         /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_WIRING_BREAK_SELF_DIAG_DISABLE = 0U,      ///< Disable wiring-break self-diagnosis
    DSADC_WIRING_BREAK_SELF_DIAG_ENABLE  = 1U       ///< Enable wiring-break self-diagnosis
} dsadc_wiring_break_self_diag_t;

/** Pin level self-diagnosis control for DSADCTDCR.TDE. */
typedef enum e_dsadc_pin_level_self_diag            /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_PIN_LEVEL_SELF_DIAG_DISABLE = 0U,         ///< Disable pin level self-diagnosis
    DSADC_PIN_LEVEL_SELF_DIAG_ENABLE  = 1U          ///< Enable pin level self-diagnosis
} dsadc_pin_level_self_diag_t;

/** Trigger enable bits in DSADCnADTCR. */
typedef enum e_dsadc_trigger_enable                 /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_TRIGGER_DISABLE = 0U,                     ///< Disable trigger
    DSADC_TRIGGER_ENABLE  = 1U                      ///< Enable trigger
} dsadc_trigger_enable_t;

/** Sync start enable through DSADCnADTCR.ADSTTE and DSADCSYNSTCR.ADSTART. */
typedef enum e_dsadc_sync_start_enable              /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_SYNC_START_DISABLE = 0U,                  ///< Sync start disable
    DSADC_SYNC_START_ENABLE  = 1U                   ///< Sync start enable
} dsadc_sync_start_enable_t;

/** DFE/GTM destination select, DSADCnUCR.DFES. */
typedef enum e_dsadc_dfe_channel_select             /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_DFE_CHANNEL_0_15  = 0U,                   ///< DFE channel 0 to 15
    DSADC_DFE_CHANNEL_16_31 = 1U                    ///< DFE channel 16 to 31
} dsadc_dfe_channel_select_t;

/** Resolution/input mode, DSADCnUCR.RESO0. */
typedef enum e_dsadc_resolution_mode                /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_RESOLUTION_MODE_HIGH_RESOLUTION = 0U,     ///< High resolution mode
    DSADC_RESOLUTION_MODE_HIGH_IMPEDANCE  = 1U      ///< High impedance mode
} dsadc_resolution_mode_t;

/** Read-gate DMA mode, DSADCnUCR.RDMA. */
typedef enum e_dsadc_rdma_mode                      /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_RDMA_ALL_RESULTS    = 0U,                 ///< DMA request for all A/D conversion results
    DSADC_RDMA_READ_GATE_ONLY = 1U                  ///< DMA request only when DSADRGTn is asserted
} dsadc_rdma_mode_t;

/** Virtual channel pointer reset behavior, DSADCnUCR.VPRSTE. */
typedef enum e_dsadc_vc_ptr_reset                   /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_VC_PTR_INCREMENT  = 0U,                   ///< The virtual channel pointer is incremented at the end of the A/D conversion by the A/D conversion end trigger n or ADEND
    DSADC_VC_PTR_RESET_TO_0 = 1U                    ///< The virtual channel pointer is set as 0 at the end of the A/D conversion by the A/D conversion end trigger n or ADEND
} dsadc_vc_ptr_reset_t;

/** Safety interrupt settings. */
typedef enum e_dsadc_id_error_int                   /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_ID_ERROR_INT_DISABLE = 0U,                ///< ID Error Interrupt Disable
    DSADC_ID_ERROR_INT_ENABLE  = 1U                 ///< ID Error Interrupt Enbale
} dsadc_id_error_int_t;

/* Parity Error Interrupt Setting */
typedef enum e_dsadc_parity_error_notification      /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_PARITY_ERROR_NOTIFICATION_DISABLE = 0U,   ///< Parity Error Interrupt Disable
    DSADC_PARITY_ERROR_NOTIFICATION_ENABLE  = 1U    ///< Parity Error Interrupt Enbale
} dsadc_parity_error_notification_t;

/*Overwrite Error Interrupt Setting */
typedef enum e_dsadc_overwrite_error_int            /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_OVERWRITE_ERROR_INT_DISABLE = 0U,         ///< Overwrite Error Interrupt Disable
    DSADC_OVERWRITE_ERROR_INT_ENABLE  = 1U          ///< Overwrite Error Interrupt Enbale
} dsadc_overwrite_error_int_t;

/* Read and Clear Enable */
typedef enum e_dsadc_clear_after_read               /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_CLEAR_AFTER_READ_DISABLE = 0U,            ///< DSADCnDIRj (DSADCnUDIR) is not cleared by reading DSADCnDIRj (DSADCnUDIR)
    DSADC_CLEAR_AFTER_READ_ENABLE  = 1U             ///< DSADCnDIRj (DSADCnUDIR) is cleared by reading DSADCnDIRj (DSADCnUDIR)
} dsadc_clear_after_read_t;

/** Conversion class for DSADCnVCR.CNVCLS. */
typedef enum e_dsadc_vc_conv_class                  /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_VC_CONV_CLASS_SINGLE_ENDED_VREFL    = 0U, ///< Single-ended conversion referenced to VREFL
    DSADC_VC_CONV_CLASS_SINGLE_ENDED_HALF_REF = 1U, ///< Single-ended conversion referenced to half reference
    DSADC_VC_CONV_CLASS_DIFFERENTIAL          = 2U, ///< Differential conversion
    DSADC_VC_CONV_CLASS_SELF_DIAG             = 3U  ///< Self-diagnosis conversion
} dsadc_vc_conv_class_t;

/** Single-ended input selection for DSADCnVCR.GCTRL when CNVCLS is single-ended. */
typedef enum e_dsadc_single_input                   /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_SINGLE_INPUT_AN0P = 0x0U,                 ///< Select AN0P
    DSADC_SINGLE_INPUT_AN0N = 0x1U,                 ///< Select AN0N
    DSADC_SINGLE_INPUT_AN1P = 0x2U,                 ///< Select AN1P
    DSADC_SINGLE_INPUT_AN1N = 0x3U,                 ///< Select AN1N
    DSADC_SINGLE_INPUT_AN2P = 0x4U,                 ///< Select AN2P
    DSADC_SINGLE_INPUT_AN2N = 0x5U,                 ///< Select AN2N
    DSADC_SINGLE_INPUT_AN3P = 0x6U,                 ///< Select AN3P
    DSADC_SINGLE_INPUT_AN3N = 0x7U                  ///< Select AN3N
} dsadc_single_input_t;                             /* PRQA S 1535 # Rule-2.3 */

/** Differential input selection for DSADCnVCR.GCTRL when CNVCLS is differential. */
typedef enum e_dsadc_differential_input             /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_DIFFERENTIAL_INPUT_AN0P_AN0N = 0x0U,      ///< Select AN0P-AN0N pair
    DSADC_DIFFERENTIAL_INPUT_AN1P_AN1N = 0x2U,      ///< Select AN1P-AN1N pair
    DSADC_DIFFERENTIAL_INPUT_AN2P_AN2N = 0x4U,      ///< Select AN2P-AN2N pair
    DSADC_DIFFERENTIAL_INPUT_AN3P_AN3N = 0x6U       ///< Select AN3P-AN3N pair
} dsadc_differential_input_t;                       /* PRQA S 1535 # Rule-2.3 */

/** Self-diagnosis level selection for DSADCnVCR.GCTRL when CNVCLS is self-diagnosis. */
typedef enum e_dsadc_self_diag_level                /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_SELF_DIAG_LEVEL_0V             = 0x0U,    ///< ADSVREFH x 0
    DSADC_SELF_DIAG_LEVEL_POS_HALF_VREFH = 0x4U,    ///< ADSVREFH x 1/2
    DSADC_SELF_DIAG_LEVEL_POS_FULL_VREFH = 0x7U,    ///< ADSVREFH x 1
    DSADC_SELF_DIAG_LEVEL_NEG_FULL_VREFH = 0x8U,    ///< -ADSVREFH x 1
    DSADC_SELF_DIAG_LEVEL_NEG_HALF_VREFH = 0xCU     ///< -ADSVREFH x 1/2
} dsadc_self_diag_level_t;                          /* PRQA S 1535 # Rule-2.3 */

/** Gain for DSADCnVCR.GAIN. */
typedef enum e_dsadc_gain                           /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_GAIN_X1 = 0U,                             ///< GAIN X1
    DSADC_GAIN_X2 = 1U,                             ///< GAIN X2
    DSADC_GAIN_X4 = 2U,                             ///< GAIN X3
    DSADC_GAIN_X8 = 3U                              ///< GAIN X4
} dsadc_gain_t;

/** Data format for DSADCnVCR.DFMT. */
typedef enum e_dsadc_data_format                    /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_DATA_FORMAT_NONE  = 0U,                   ///< No additional formatting
    DSADC_DATA_FORMAT_1_BIT = 1U,                   ///< 1-bit formatted output
    DSADC_DATA_FORMAT_2_BIT = 2U,                   ///< 2-bit formatted output
    DSADC_DATA_FORMAT_3_BIT = 3U,                   ///< 3-bit formatted output
    DSADC_DATA_FORMAT_4_BIT = 4U,                   ///< 4-bit formatted output
    DSADC_DATA_FORMAT_5_BIT = 5U,                   ///< 5-bit formatted output
    DSADC_DATA_FORMAT_6_BIT = 6U,                   ///< 6-bit formatted output
    DSADC_DATA_FORMAT_7_BIT = 7U                    ///< 7-bit formatted output
} dsadc_data_format_t;

/** VC conversion end interrupt, DSADCnVCR.ADIE. */
typedef enum e_dsadc_vc_end_int                     /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_VC_END_INT_DISABLE = 0U,                  ///< Disable virtual-channel end interrupt
    DSADC_VC_END_INT_ENABLE  = 1U                   ///< Enable virtual-channel end interrupt
} dsadc_vc_end_int_t;

/** VC upper/lower error interrupt, DSADCnVCR.ULEIE. */
typedef enum e_dsadc_vc_ul_error_int                /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_VC_UL_ERROR_INT_DISABLE = 0U,             ///< Disable VC upper/lower limit error interrupt
    DSADC_VC_UL_ERROR_INT_ENABLE  = 1U              ///< Enable VC upper/lower limit error interrupt
} dsadc_vc_ul_error_int_t;

/** VC upper/lower notification enable. */
typedef enum e_dsadc_vc_limit_notify                /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_VC_LIMIT_NOTIFY_DISABLE = 0U,             ///< Disable limit notification
    DSADC_VC_LIMIT_NOTIFY_ENABLE  = 1U              ///< Enable limit notification
} dsadc_vc_limit_notify_t;

/** ULTBR select for DSADCnVCR.VCULLMTBS. */
typedef enum e_dsadc_ul_limit_table                 /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_UL_LIMIT_TABLE_0 = 0U,                    ///< Use upper/lower limit table 0
    DSADC_UL_LIMIT_TABLE_1 = 1U,                    ///< Use upper/lower limit table 1
    DSADC_UL_LIMIT_TABLE_2 = 2U,                    ///< Use upper/lower limit table 2
    DSADC_UL_LIMIT_TABLE_3 = 3U                     ///< Use upper/lower limit table 3
} dsadc_ul_limit_table_t;

/** Extended Fs, DSADCnVCR.FSELEXTE. */
typedef enum e_dsadc_fs_extend                      /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_FS_NORMAL   = 0U,                         ///< Non-expanded Fs (Fs = F1a, F1b, F2, F3a, F3b, F4, F5, F7, F6)
    DSADC_FS_EXTENDED = 1U                          ///< Extended Fs (Fs = F8~F18)
} dsadc_fs_extend_t;

/** DFE entry enable option for DSADCnVCR.DFENT. */
typedef enum e_dsadc_dfe_entry                      /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_DFE_ENTRY_DISABLE = 0U,                   ///< Entry is not performed
    DSADC_DFE_ENTRY_ENABLE  = 1U                    ///< Entry is performed
} dsadc_dfe_entry_t;

/** DFE tag option for DSADCnVCR.DFTAG. */
typedef enum e_dsadc_dfe_tag                        /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_DFE_TAG_0  = 0U,                          ///< DFE tag 0
    DSADC_DFE_TAG_1  = 1U,                          ///< DFE tag 1
    DSADC_DFE_TAG_2  = 2U,                          ///< DFE tag 2
    DSADC_DFE_TAG_3  = 3U,                          ///< DFE tag 3
    DSADC_DFE_TAG_4  = 4U,                          ///< DFE tag 4
    DSADC_DFE_TAG_5  = 5U,                          ///< DFE tag 5
    DSADC_DFE_TAG_6  = 6U,                          ///< DFE tag 6
    DSADC_DFE_TAG_7  = 7U,                          ///< DFE tag 7
    DSADC_DFE_TAG_8  = 8U,                          ///< DFE tag 8
    DSADC_DFE_TAG_9  = 9U,                          ///< DFE tag 9
    DSADC_DFE_TAG_10 = 10U,                         ///< DFE tag 10
    DSADC_DFE_TAG_11 = 11U,                         ///< DFE tag 11
    DSADC_DFE_TAG_12 = 12U,                         ///< DFE tag 12
    DSADC_DFE_TAG_13 = 13U,                         ///< DFE tag 13
    DSADC_DFE_TAG_14 = 14U,                         ///< DFE tag 14
    DSADC_DFE_TAG_15 = 15U                          ///< DFE tag 15
} dsadc_dfe_tag_t;

/**
 * Delta-Sigma ADC post-filter type, DSADCnVCRj.DSDFTYP.
 *
 * Based on HW-UM Table 51.40 normal sampling-rate combinations currently used by
 * the configurator. Do not add raw values that are not listed by the supported
 * HW-UM table.
 */
typedef enum e_dsadc_post_filter_type               /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_POST_FILTER_TYPE_0 = 0U,                  ///< Delta-Sigma ADC Post-Filter Type 0
    DSADC_POST_FILTER_TYPE_1 = 1U,                  ///< Delta-Sigma ADC Post-Filter Type 1
    DSADC_POST_FILTER_TYPE_2 = 2U                   ///< Delta-Sigma ADC Post-Filter Tyoe 2
} dsadc_post_filter_type_t;

/**
 * 2nd-stage TAP coefficient select, DSADCnVCRj.TPVSL.
 *
 * HW-UM Table 51.40 uses only 0H through 4H. Values 5H through 7H are not
 * provided by the supported table and shall not be generated.
 */
typedef enum e_dsadc_tap_value_select               /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_TAP_VALUE_SELECT_2ND_STAGE_NOT_USED = 0U, ///< The 2nd stage of the post-filter in the delta-sigma ADC is not used. (Fs = 400ksps)
    DSADC_TAP_VALUE_SELECT_COEFF_1            = 1U, ///< The 2nd stage of the post-filter in the delta-sigma ADC is used, and coefficient 1 is applied
    DSADC_TAP_VALUE_SELECT_COEFF_2            = 2U, ///< The 2nd stage of the post-filter in the delta-sigma ADC is used, and coefficient 2 is applied
    DSADC_TAP_VALUE_SELECT_COEFF_3            = 3U, ///< The 2nd stage of the post-filter in the delta-sigma ADC is used, and coefficient 3 is applied
    DSADC_TAP_VALUE_SELECT_COEFF_4            = 4U  ///< The 2nd stage of the post-filter in the delta-sigma ADC is used, and coefficient 4 is applied
} dsadc_tap_value_select_t;

/** 2nd-stage output rate select, DSADCnVCRj.ORT. */
typedef enum e_dsadc_output_rate                    /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_OUTPUT_RATE_1_2 = 0U,                     ///< The 2nd stage output rate is set to 1/2
    DSADC_OUTPUT_RATE_1_4 = 1U                      ///< The 2nd stage output rate is set to 1/4
} dsadc_output_rate_t;

/** Pin level selection */
typedef enum e_dsadc_pin_level                      /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_PIN_LEVEL_LOW  = 0U,                      ///< Low level
    DSADC_PIN_LEVEL_HIGH = 1U                       ///< High level
} dsadc_pin_level_t;

/* PRQA S 0750 ++ # Advisory R-19.2 */
/* PRQA S 0634 ++ # Rule-6.1, Dir-1.1 */
/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/* PRQA S 3660 ++ # Dir-1.1, Rule-1.2, Rule-6.2 */
/** Global config for DSADCADGCR. */
typedef union u_dsadc_global_cfg                                   /* PRQA S 1536 # Rule-2.4 */
{
    uint8_t adgcr;                                                 // < Raw DSADCADGCR register value

    struct
    {
        dsadc_unsigned_output_t unsigned_output               : 1; ///< DSADCADGCR.UNSND: unsigned output control
        uint8_t                                               : 3; ///< Reserved
        dsadc_wiring_break_detect_t    wiring_break_detect    : 1; ///< DSADCADGCR.ODE: wiring-break detection
        dsadc_wiring_break_self_diag_t wiring_break_self_diag : 1; ///< DSADCADGCR.ODDE: wiring-break self-diagnosis
        uint8_t                                               : 2; ///< Reserved
    } adgcr_b;                                                     ///< Bit-field view of DSADCADGCR
} dsadc_global_cfg_t;

/* PRQA S 3660 -- */
/* PRQA S 0635 -- */
/* PRQA S 0634 -- */

/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/** Pin self-diagnosis control for DSADCTDCR. */
typedef union u_dsadc_pin_diag_ctrl    /* PRQA S 1536 # Rule-2.4 */
{
    uint8_t tdcr;                      ///< Raw DSADCTDCR register value

    struct
    {
        /* PRQA S 0634 ++ # Rule-6.1, Dir-1.1 */
        /* PRQA S 3660 ++ # Dir-1.1, Rule-1.2, Rule-6.2 */
        dsadc_pin_level_self_diag_t pin_level_self_diag : 1; ///< DSADCTDCR.TDE: pin level self-diagnosis enable

        /* PRQA S 3660 -- */
        /* PRQA S 0634 -- */

        uint8_t : 7;                   ///< Reserved
    } tdcr_b;                          ///< Bit-field view of DSADCTDCR
} dsadc_pin_diag_ctrl_t;

/* PRQA S 0635 -- */

/* PRQA S 0634 ++ # Rule-6.1, Dir-1.1 */
/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/* PRQA S 3660 ++ # Dir-1.1, Rule-1.2, Rule-6.2 */
/** Trigger configuration for DSADCnADTCR. */
typedef union u_dsadc_trigger_cfg                        /* PRQA S 1536 # Rule-2.4 */
{
    uint8_t adtcr;                                       ///< Raw DSADCnADTCR register value

    struct
    {
        dsadc_trigger_enable_t start_trigger_enable : 1; ///< DSADCnADTCR.STTRGE: A/D Conversion Start Trigger Enable
        dsadc_trigger_enable_t end_trigger_enable   : 1; ///< DSADCnADTCR.ENDTRGE: A/D Conversion End Trigger Enable
        uint8_t                                     : 4; ///< Reserved
        dsadc_sync_start_enable_t sync_start_enable : 1; ///< DSADCnADTCR.ADSTTE: A/D Synchronization Start Enable
        uint8_t                                     : 1; ///< Reserved
    } adtcr_b;                                           ///< Bit-field view of DSADCnADTCR
} dsadc_trigger_cfg_t;

/* PRQA S 3660 -- */
/* PRQA S 0635 -- */
/* PRQA S 0634 -- */

/* PRQA S 0634 ++ # Rule-6.1, Dir-1.1 */
/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/* PRQA S 3660 ++ # Dir-1.1, Rule-1.2, Rule-6.2 */
/** Unit configuration for DSADCnUCR. */
typedef union u_dsadc_unit_cfg                           /* PRQA S 1536 # Rule-2.4 */
{
    uint32_t ucr;                                        ///< Raw DSADCnUCR register value

    struct
    {
        uint32_t end_vc_ptr                        : 3;  ///< DSADCnUCR.VCEP: end virtual-channel pointer
        uint32_t                                   : 5;  ///< Reserved
        dsadc_data_format_t data_format            : 4;  ///< DSADCnUCR.DFMT: data format selection
        uint32_t                                   : 12; ///< Reserved
        dsadc_dfe_channel_select_t dfe_channel_sel : 1;  ///< DSADCnUCR.DFES: DFE Channel Select
        uint32_t                                   : 1;  ///< Reserved
        dsadc_resolution_mode_t resolution_mode    : 1;  ///< DSADCnUCR.RESO0: High Resolution Mode
        uint32_t                                   : 1;  ///< Reserved
        dsadc_rdma_mode_t    rdma_mode             : 1;  ///< DSADCnUCR.RESO0: High Resolution Mode
        dsadc_vc_ptr_reset_t vc_ptr_reset          : 1;  ///< DSADCnUCR.VPRSTE: Virtual Channel Pointer Reset Enable
        uint32_t                                   : 2;  ///< Reserved
    } ucr_b;                                             ///< Bit-field view of DSADCnUCR
} dsadc_unit_cfg_t;

/* PRQA S 3660 -- */
/* PRQA S 0635 -- */
/* PRQA S 0634 -- */

/* PRQA S 0634 ++ # Rule-6.1, Dir-1.1 */
/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/* PRQA S 3660 ++ # Dir-1.1, Rule-1.2, Rule-6.2 */
/** Safety configuration for DSADCnSFTCR. */
typedef union u_dsadc_safety_cfg                                         /* PRQA S 1536 # Rule-2.4 */
{
    uint8_t sftcr;                                                       ///< Raw DSADCnSFTCR register value

    struct
    {
        dsadc_id_error_int_t              id_error_int              : 1; ///< DSADCnSFTCR.IDEIE: ID Error Interrupt Enable
        dsadc_parity_error_notification_t parity_error_notification : 1; ///< DSADCnSFTCR.PEIE: Parity Error Interrupt Enable
        dsadc_overwrite_error_int_t       overwrite_error_int       : 1; ///< DSADCnSFTCR.OWEIE: Overwrite Error Interrupt Enable
        uint8_t                                                     : 4; ///< Reserved
        dsadc_clear_after_read_t read_clear                         : 1; ///< DSADCnSFTCR.RDCLRE: Read and Clear Enable
    } sftcr_b;                                                           ///< Bit-field view of DSADCnSFTCR
} dsadc_safety_cfg_t;

/* PRQA S 3660 -- */
/* PRQA S 0635 -- */
/* PRQA S 0634 -- */

/* PRQA S 0634 ++ # Rule-6.1, Dir-1.1 */
/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/* PRQA S 3660 ++ # Dir-1.1, Rule-1.2, Rule-6.2 */
/** Pin level configuration for DSADCnTDLVR. */
typedef union u_dsadc_pin_level_cfg       /* PRQA S 1536 # Rule-2.4 */
{
    uint8_t tdlvr;                        ///< Raw DSADCnTDLVR register value

    struct
    {
        dsadc_pin_level_t an0p_level : 1; ///< AN0P pin level
        dsadc_pin_level_t an0n_level : 1; ///< AN0N pin level
        dsadc_pin_level_t an1p_level : 1; ///< AN1P pin level
        dsadc_pin_level_t an1n_level : 1; ///< AN1N pin level
        dsadc_pin_level_t an2p_level : 1; ///< AN2P pin level
        dsadc_pin_level_t an2n_level : 1; ///< AN2N pin level
        dsadc_pin_level_t an3p_level : 1; ///< AN3P pin level
        dsadc_pin_level_t an3n_level : 1; ///< AN3N pin level
    } tdlvr_b;                            ///< Bit-field view of DSADCnTDLVR
} dsadc_pin_level_cfg_t;

/* PRQA S 3660 -- */
/* PRQA S 0635 -- */
/* PRQA S 0634 -- */

/** ULTBR entry. */
typedef union u_dsadc_ul_limit_tb      /* PRQA S 1536 # Rule-2.4 */
{
    uint32_t ultbr;                    ///< Raw ULTBR register value

    struct
    {
        uint16_t lower_limit;          ///< Lower limit threshold
        uint16_t upper_limit;          ///< Upper limit threshold
    } ultbr_b;                         ///< Bit-field view of ULTBR
} dsadc_ul_limit_tb_t;

/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/** TRCR config [U2B-FCC only]. */
typedef union u_dsadc_input_bias_cfg   /* PRQA S 1536 # Rule-2.4 */
{
    uint8_t trcr;                      ///< Raw DSADCnTRCR register value

    struct
    {
        uint8_t an0p_bias : 1;         ///< AD input bias control 0-P
        uint8_t an0n_bias : 1;         ///< AD input bias control 0-N
        uint8_t an1p_bias : 1;         ///< AD input bias control 1-P
        uint8_t an1n_bias : 1;         ///< AD input bias control 1-N
        uint8_t an2p_bias : 1;         ///< AD input bias control 2-P
        uint8_t an2n_bias : 1;         ///< AD input bias control 2-N
        uint8_t an3p_bias : 1;         ///< AD input bias control 3-P
        uint8_t an3n_bias : 1;         ///< AD input bias control 3-N
    } trcr_b;                          ///< Bit-field view of DSADCnTRCR
} dsadc_input_bias_cfg_t;

/* PRQA S 0635 -- */
/* PRQA S 0750 -- */

/** VBIAS enable [U2B-FCC only]. */
typedef enum e_dsadc_vbias_enable      /* PRQA S 1536 # Rule-2.4 */
{
    DSADC_VBIAS_DISABLE = 0U,          ///< VBIAS DISABLE
    DSADC_VBIAS_ENABLE  = 1U           ///< VBIAS ENABLE
} dsadc_vbias_enable_t;

/* PRQA S 0750 ++ # Advisory R-19.2 */
/* PRQA S 0634 ++ # Rule-6.1, Dir-1.1 */
/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/* PRQA S 3660 ++ # Dir-1.1, Rule-1.2, Rule-6.2 */
/** Virtual channel configuration for DSADCnVCRj. */
typedef union u_dsadc_vc_raw_cfg                          /* PRQA S 1536 # Rule-2.4 */
{
    uint32_t vcr;                                         ///< Raw DSADCnVCRj register value

    struct
    {
        uint32_t              general_ctrl           : 4; ///< DSADCnVCRj.GCTRL: input select or self-diagnosis level depending on CNVCLS
        dsadc_vc_conv_class_t conv_class             : 2; ///< DSADCnVCRj.CNVCLS: conversion class
        uint32_t                                     : 2; ///< Reserved
        dsadc_dfe_tag_t   dfe_tag                    : 4; ///< DSADCnVCRj.DFTAG: DFE tag
        dsadc_dfe_entry_t dfe_entry_enable           : 1; ///< DSADCnVCRj.DFENT: DFE entry enable
        uint32_t                                     : 1; ///< Reserved
        dsadc_vc_ul_error_int_t  ul_error_int_enable : 1; ///< DSADCnVCRj.ULEIE: upper/lower limit error interrupt enable
        dsadc_vc_end_int_t       channel_end_int     : 1; ///< DSADCnVCRj.ADIE: conversion end interrupt enable
        dsadc_post_filter_type_t post_filter_type    : 4; ///< DSADCnVCRj.DSDFTYP: normally generated from filter_profile
        dsadc_tap_value_select_t tap_value_select    : 3; ///< DSADCnVCRj.TPVSL: normally generated from filter_profile
        dsadc_output_rate_t      output_rate         : 1; ///< DSADCnVCRj.ORT: normally generated from filter_profile
        dsadc_ul_limit_table_t   ul_limit_sel        : 2; ///< DSADCnVCRj.VCULLMTBS: upper/lower limit table select
        dsadc_vc_limit_notify_t  lower_limit_enable  : 1; ///< Enable lower-limit notification
        dsadc_vc_limit_notify_t  upper_limit_enable  : 1; ///< Enable upper-limit notification
        dsadc_gain_t             gain                : 2; ///< Gain
        uint32_t                                     : 1; ///< Reserved
        dsadc_fs_extend_t fs_extension               : 1; ///< FSELEXTE; normally generated from filter_profile
    } vcr_b;
} dsadc_vc_raw_cfg_t;

/* PRQA S 3660 -- */
/* PRQA S 0635 -- */
/* PRQA S 0634 -- */
/* PRQA S 0750 -- */

/**
 * Per-virtual-channel configuration.
 *
 * The driver writes vcr.vcr to DSADCnVCRj without feature-specific translation.
 * The configurator shall generate all VCR bit fields, including filter fields:
 * - fs_extension
 * - post_filter_type
 * - output_rate
 * - tap_value_select
 *
 * This keeps the DSADC driver single-flow/config-driven. If a feature is unused,
 * the generated value should be the HW default value.
 */
typedef struct st_dsadc_vc_cfg                                                 /* PRQA S 1536 # Rule-2.4 */
{
    dsadc_vc_raw_cfg_t vcr;                                                    ///< Raw DSADCnVCRj register value
} dsadc_vc_cfg_t;

/** Scan configuration. */
typedef struct st_dsadc_scan_cfg                                               /* PRQA S 1536 # Rule-2.4 */
{
    uint8_t                start_vc_ptr;                                       ///< Start virtual-channel pointer
    uint8_t                end_vc_ptr;                                         ///< End virtual-channel pointer
    dsadc_vc_cfg_t const * p_vc_cfg;                                           ///< Pointer to virtual-channel config table
} dsadc_scan_cfg_t;

/** DSADC interrupt configuration. */
typedef struct st_dsadc_interrupt_cfg                                          /* PRQA S 1536 # Rule-2.4 */
{
    IRQn_Type error_irq;                                                       ///< Error interrupt vector
    uint8_t   error_ipl;                                                       ///< Error interrupt priority level
} dsadc_interrupt_cfg_t;

/** DSADC extended configuration stored in adc_cfg_t::p_extend. */
typedef struct st_dsadc_extended_cfg                                           /* PRQA S 1536 # Rule-2.4 */
{
    dsadc_start_source_t   start_source;                                       ///< Scan start source
    dsadc_global_cfg_t     global_cfg;                                         ///< Global CADC configuration
    dsadc_pin_diag_ctrl_t  pin_diag_ctrl;                                      ///< Pin self-diagnosis control
    dsadc_trigger_cfg_t    trigger_cfg;                                        ///< Trigger configuration
    dsadc_unit_cfg_t       unit_cfg;                                           ///< Unit configuration
    dsadc_safety_cfg_t     safety_cfg;                                         ///< Sampling configuration
    dsadc_pin_level_cfg_t  pin_level_cfg;                                      ///< Pin level configuration
    dsadc_ul_limit_tb_t    ul_limit_tb[DSADC_UPPER_LOWER_LIMIT_TABLE_ENTRIES]; ///< Upper/lower limit tables
    dsadc_input_bias_cfg_t input_bias_cfg;                                     ///< AD input bias control
    dsadc_vbias_enable_t   vbias_enable;                                       ///< VBIAS enable

    /* PRQA S 1710 ++ # Dir-4.5 */
    dsadc_interrupt_cfg_t int_cfg;                                             ///< Interrupt configuration

    /* PRQA S 1710 -- */
} dsadc_extended_cfg_t;

/** Instance control block. */
typedef struct st_dsadc_instance_ctrl           /* PRQA S 1536 # Rule-2.4 */
{
    uint32_t                 opened;            ///< Used by driver to check if control block is opened.
    uint32_t                 initialized;       ///< Used by driver to check if control block is initialized.
    adc_cfg_t const        * p_cfg;             ///< Pointer to the configuration passed to Open.
    dsadc_scan_cfg_t const * p_scan_cfg;        ///< Pointer to scan configuration.
    R_DSADCn_Type          * p_reg;             ///< Pointer to DSADC unit registers.
    uint32_t                 num_vc;            ///< Number of virtual channels (DSADCnVCRj, DSADCnDIRj) of the unit.
    uint32_t                 num_ul_tb;         ///< Number of upper/lower limit tables (DSADCnULTBRj) of the unit.
    R_AIR_Type             * p_air_reg;         ///< Pointer to AIR shared register block.

    /* PRQA S 1336 ++ # Rule-8.2 */
    void (* p_callback)(adc_callback_args_t *); ///< User callback function.

    /* PRQA S 1336 -- */
    adc_callback_args_t * p_callback_memory;    ///< Pointer to callback memory provided by user.
    void                * p_context;            ///< User context passed to callback.
} dsadc_instance_ctrl_t;

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this instance. */
extern const adc_api_t g_adc_on_dsadc;

/** @endcond */

fsp_err_t R_DSADC_Open(adc_ctrl_t * const p_ctrl, adc_cfg_t const * const p_cfg);
fsp_err_t R_DSADC_Close(adc_ctrl_t * const p_ctrl);
fsp_err_t R_DSADC_ScanCfg(adc_ctrl_t * const p_ctrl, void const * const p_scan_cfg);
fsp_err_t R_DSADC_ScanStart(adc_ctrl_t * const p_ctrl);
fsp_err_t R_DSADC_ScanGroupStart(adc_ctrl_t * p_ctrl, adc_group_mask_t group_mask);
fsp_err_t R_DSADC_ScanStop(adc_ctrl_t * const p_ctrl);
fsp_err_t R_DSADC_ScanStatusGet(adc_ctrl_t * const p_ctrl, adc_status_t * p_status);
fsp_err_t R_DSADC_Read(adc_ctrl_t * const p_ctrl, adc_channel_t const reg_id, uint16_t * const p_data);
fsp_err_t R_DSADC_Read32(adc_ctrl_t * const p_ctrl, adc_channel_t const reg_id, uint32_t * const p_data);
fsp_err_t R_DSADC_Calibrate(adc_ctrl_t * const p_ctrl, void const * p_extend);
fsp_err_t R_DSADC_OffsetSet(adc_ctrl_t * const p_ctrl, adc_channel_t const reg_id, int32_t const offset);
fsp_err_t R_DSADC_CallbackSet(adc_ctrl_t * const          p_ctrl,
                              void (                    * p_callback)(adc_callback_args_t *), /* PRQA S 1336 # Rule-8.2 */
                              void * const                p_context,
                              adc_callback_args_t * const p_callback_memory);
fsp_err_t R_DSADC_InfoGet(adc_ctrl_t * const p_ctrl, adc_info_t * const p_adc_info);

/*******************************************************************************************************************//**
 * @} (end addtogroup DSADC)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_DSADC_H */
