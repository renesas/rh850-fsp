/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/
#ifndef R_CADC_H
#define R_CADC_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup CADC
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_adc_api.h"
#include "r_cadc_cfg.h"

FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define CADC_UPPER_LOWER_LIMIT_TABLE_ENTRIES    (4U)
#define CADC_NUMBER_OF_VIRTUAL_CHANNEL          (8U)
#define CADC_NUMBER_OF_UNITS                    (1U)                                 /* PRQA S 1534 # Rule-2.5 */

#define CADC_TRANSFER_COUNT(info)    ((uint16_t) ((info).length[0]))                 /* PRQA S 1534 # Rule-2.5 */
#define CADC_SRC_ADDRESS(info)       ((void const * volatile) ((info).p_address[0])) /* PRQA S 1534 # Rule-2.5 */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** CADC start source used by R_CADC_ScanStart(). */
typedef enum e_cadc_start_source                   /* PRQA S 1536 # Rule-2.4 */
{
    CADC_START_SOURCE_SOFTWARE = 0U,               ///< Start by CADCnADSTCR.ADST
    CADC_START_SOURCE_HARDWARE_TRIGGER,            ///< Start by external/PIC trigger, ScanStart does not force ADST
} cadc_start_source_t;

/** Unsigned output control for CADCADGCR.UNSND. */
typedef enum e_cadc_unsigned_output                /* PRQA S 1536 # Rule-2.4 */
{
    CADC_UNSIGNED_OUTPUT_DISABLE = 0U,             ///< Signed output mode
    CADC_UNSIGNED_OUTPUT_ENABLE  = 1U              ///< Unsigned output mode
} cadc_unsigned_output_t;

/** Wiring-break detection control for CADCADGCR.ODE. */
typedef enum e_cadc_wiring_break_detect            /* PRQA S 1536 # Rule-2.4 */
{
    CADC_WIRING_BREAK_DETECT_DISABLE = 0U,         ///< Disable wiring-break detection
    CADC_WIRING_BREAK_DETECT_ENABLE  = 1U          ///< Enable wiring-break detection
} cadc_wiring_break_detect_t;

/** Wiring-break detection function self-diagnosis control for CADCADGCR.ODDE. */
typedef enum e_cadc_wiring_break_self_diag         /* PRQA S 1536 # Rule-2.4 */
{
    CADC_WIRING_BREAK_SELF_DIAG_DISABLE = 0U,      ///< Disable wiring-break self-diagnosis
    CADC_WIRING_BREAK_SELF_DIAG_ENABLE  = 1U       ///< Enable wiring-break self-diagnosis
} cadc_wiring_break_self_diag_t;

/** Pin level self-diagnosis control for CADCTDCR.TDE. */
typedef enum e_cadc_pin_level_self_diag            /* PRQA S 1536 # Rule-2.4 */
{
    CADC_PIN_LEVEL_SELF_DIAG_DISABLE = 0U,         ///< Disable pin level self-diagnosis
    CADC_PIN_LEVEL_SELF_DIAG_ENABLE  = 1U          ///< Enable pin level self-diagnosis
} cadc_pin_level_self_diag_t;

/** Trigger enable bits in CADCnADTCR. */
typedef enum e_cadc_trigger_enable                 /* PRQA S 1536 # Rule-2.4 */
{
    CADC_TRIGGER_DISABLE = 0U,                     ///< Disable trigger
    CADC_TRIGGER_ENABLE  = 1U                      ///< Enable trigger
} cadc_trigger_enable_t;

/** Read-gate DMA mode, CADCnUCR.RDMA. */
typedef enum e_cadc_rdma_mode                      /* PRQA S 1536 # Rule-2.4 */
{
    CADC_RDMA_ALL_RESULTS    = 0U,                 ///< DMA request for all A/D conversion results
    CADC_RDMA_READ_GATE_ONLY = 1U                  ///< DMA request only when read-gate asserted
} cadc_rdma_mode_t;

/** Virtual channel pointer reset behavior, CADCnUCR.VPRSTE. */
typedef enum e_cadc_vc_ptr_reset                   /* PRQA S 1536 # Rule-2.4 */
{
    CADC_VC_PTR_INCREMENT  = 0U,                   ///< Increment virtual channel pointer
    CADC_VC_PTR_RESET_TO_0 = 1U                    ///< Reset virtual channel pointer to 0
} cadc_vc_ptr_reset_t;

/** Safety interrupt settings. */
typedef enum e_cadc_id_error_int                   /* PRQA S 1536 # Rule-2.4 */
{
    CADC_ID_ERROR_INT_DISABLE = 0U,                ///< Disable ID error interrupt
    CADC_ID_ERROR_INT_ENABLE  = 1U                 ///< Enable ID error interrupt
} cadc_id_error_int_t;

/** Parity error notification setting. */
typedef enum e_cadc_parity_error_notification      /* PRQA S 1536 # Rule-2.4 */
{
    CADC_PARITY_ERROR_NOTIFICATION_DISABLE = 0U,   ///< Disable parity error notification
    CADC_PARITY_ERROR_NOTIFICATION_ENABLE  = 1U    ///< Enable parity error notification
} cadc_parity_error_notification_t;

/** Overwrite error interrupt setting. */
typedef enum e_cadc_overwrite_error_int            /* PRQA S 1536 # Rule-2.4 */
{
    CADC_OVERWRITE_ERROR_INT_DISABLE = 0U,         ///< Disable overwrite error interrupt
    CADC_OVERWRITE_ERROR_INT_ENABLE  = 1U          ///< Enable overwrite error interrupt
} cadc_overwrite_error_int_t;

/** Clear-after-read control. */
typedef enum e_cadc_clear_after_read               /* PRQA S 1536 # Rule-2.4 */
{
    CADC_CLEAR_AFTER_READ_DISABLE = 0U,            ///< Keep data after read
    CADC_CLEAR_AFTER_READ_ENABLE  = 1U             ///< Clear data after read
} cadc_clear_after_read_t;

/** Conversion class for CADCnVCR.CNVCLS. */
typedef enum e_cadc_vc_conv_class                  /* PRQA S 1536 # Rule-2.4 */
{
    CADC_VC_CONV_CLASS_SINGLE_ENDED_VREFL    = 0U, ///< Single-ended conversion referenced to VREFL
    CADC_VC_CONV_CLASS_SINGLE_ENDED_HALF_REF = 1U, ///< Single-ended conversion referenced to half reference
    CADC_VC_CONV_CLASS_DIFFERENTIAL          = 2U, ///< Differential conversion
    CADC_VC_CONV_CLASS_SELF_DIAG             = 3U  ///< Self-diagnosis conversion
} cadc_vc_conv_class_t;

/** Single-ended input selection for CADCnVCR.GCTRL when CNVCLS is single-ended. */
typedef enum e_cadc_single_input                   /* PRQA S 1536 # Rule-2.4 */
{
    CADC_SINGLE_INPUT_AN0P = 0x0U,                 ///< Select AN0P
    CADC_SINGLE_INPUT_AN0N = 0x1U,                 ///< Select AN0N
    CADC_SINGLE_INPUT_AN1P = 0x2U,                 ///< Select AN1P
    CADC_SINGLE_INPUT_AN1N = 0x3U,                 ///< Select AN1N
    CADC_SINGLE_INPUT_AN2P = 0x4U,                 ///< Select AN2P
    CADC_SINGLE_INPUT_AN2N = 0x5U,                 ///< Select AN2N
    CADC_SINGLE_INPUT_AN3P = 0x6U,                 ///< Select AN3P
    CADC_SINGLE_INPUT_AN3N = 0x7U                  ///< Select AN3N
} cadc_single_input_t;                             /* PRQA S 1535 # Rule-2.3 */

/** Differential input selection for CADCnVCR.GCTRL when CNVCLS is differential. */
typedef enum e_cadc_differential_input             /* PRQA S 1536 # Rule-2.4 */
{
    CADC_DIFFERENTIAL_INPUT_AN0P_AN0N = 0x0U,      ///< Select AN0P-AN0N pair
    CADC_DIFFERENTIAL_INPUT_AN1P_AN1N = 0x2U,      ///< Select AN1P-AN1N pair
    CADC_DIFFERENTIAL_INPUT_AN2P_AN2N = 0x4U,      ///< Select AN2P-AN2N pair
    CADC_DIFFERENTIAL_INPUT_AN3P_AN3N = 0x6U       ///< Select AN3P-AN3N pair
} cadc_differential_input_t;                       /* PRQA S 1535 # Rule-2.3 */

/** Self-diagnosis level selection for CADCnVCR.GCTRL when CNVCLS is self-diagnosis. */
typedef enum e_cadc_self_diag_level                /* PRQA S 1536 # Rule-2.4 */
{
    CADC_SELF_DIAG_LEVEL_0V             = 0x0U,    ///< Self-diagnosis at 0 V
    CADC_SELF_DIAG_LEVEL_POS_HALF_VREFH = 0x4U,    ///< Self-diagnosis at +1/2 VREFH
    CADC_SELF_DIAG_LEVEL_POS_FULL_VREFH = 0x7U,    ///< Self-diagnosis at +VREFH
    CADC_SELF_DIAG_LEVEL_NEG_FULL_VREFH = 0x8U,    ///< Self-diagnosis at -VREFH
    CADC_SELF_DIAG_LEVEL_NEG_HALF_VREFH = 0xCU     ///< Self-diagnosis at -1/2 VREFH
} cadc_self_diag_level_t;                          /* PRQA S 1535 # Rule-2.3 */

/** Data format for CADCnUCR.DFMT. */
typedef enum e_cadc_data_format                    /* PRQA S 1536 # Rule-2.4 */
{
    CADC_DATA_FORMAT_NONE  = 0U,                   ///< No additional formatting
    CADC_DATA_FORMAT_1_BIT = 1U,                   ///< 1-bit formatted output
    CADC_DATA_FORMAT_2_BIT = 2U,                   ///< 2-bit formatted output
    CADC_DATA_FORMAT_3_BIT = 3U,                   ///< 3-bit formatted output
    CADC_DATA_FORMAT_4_BIT = 4U,                   ///< 4-bit formatted output
    CADC_DATA_FORMAT_5_BIT = 5U,                   ///< 5-bit formatted output
    CADC_DATA_FORMAT_6_BIT = 6U,                   ///< 6-bit formatted output
    CADC_DATA_FORMAT_7_BIT = 7U,                   ///< 7-bit formatted output
    CADC_DATA_FORMAT_8_BIT = 8U                    ///< 8-bit formatted output
} cadc_data_format_t;

/** VC conversion end interrupt, CADCnVCR.ADIE. */
typedef enum e_cadc_vc_end_int                     /* PRQA S 1536 # Rule-2.4 */
{
    CADC_VC_END_INT_DISABLE = 0U,                  ///< Disable virtual-channel end interrupt
    CADC_VC_END_INT_ENABLE  = 1U                   ///< Enable virtual-channel end interrupt
} cadc_vc_end_int_t;

/** VC upper/lower error interrupt, CADCnVCR.ULEIE. */
typedef enum e_cadc_vc_ul_error_int                /* PRQA S 1536 # Rule-2.4 */
{
    CADC_VC_UL_ERROR_INT_DISABLE = 0U,             ///< Disable VC upper/lower limit error interrupt
    CADC_VC_UL_ERROR_INT_ENABLE  = 1U              ///< Enable VC upper/lower limit error interrupt
} cadc_vc_ul_error_int_t;

/** VC upper/lower notification enable. */
typedef enum e_cadc_vc_limit_notify                /* PRQA S 1536 # Rule-2.4 */
{
    CADC_VC_LIMIT_NOTIFY_DISABLE = 0U,             ///< Disable limit notification
    CADC_VC_LIMIT_NOTIFY_ENABLE  = 1U              ///< Enable limit notification
} cadc_vc_limit_notify_t;

/** ULTBR select for CADCnVCR.VCULLMTBS. */
typedef enum e_cadc_ul_limit_table                 /* PRQA S 1536 # Rule-2.4 */
{
    CADC_UL_LIMIT_TABLE_0 = 0U,                    ///< Use upper/lower limit table 0
    CADC_UL_LIMIT_TABLE_1 = 1U,                    ///< Use upper/lower limit table 1
    CADC_UL_LIMIT_TABLE_2 = 2U,                    ///< Use upper/lower limit table 2
    CADC_UL_LIMIT_TABLE_3 = 3U                     ///< Use upper/lower limit table 3
} cadc_ul_limit_table_t;

/** DFE entry enable option for CADCnVCR.DFENT. */
typedef enum e_cadc_dfe_entry                      /* PRQA S 1536 # Rule-2.4 */
{
    CADC_DFE_ENTRY_DISABLE = 0U,                   ///< Disable DFE entry
    CADC_DFE_ENTRY_ENABLE  = 1U                    ///< Enable DFE entry
} cadc_dfe_entry_t;

/** DFE tag option for CADCnVCR.DFTAG. */
typedef enum e_cadc_dfe_tag                        /* PRQA S 1536 # Rule-2.4 */
{
    CADC_DFE_TAG_0  = 0U,                          ///< DFE tag 0
    CADC_DFE_TAG_1  = 1U,                          ///< DFE tag 1
    CADC_DFE_TAG_2  = 2U,                          ///< DFE tag 2
    CADC_DFE_TAG_3  = 3U,                          ///< DFE tag 3
    CADC_DFE_TAG_4  = 4U,                          ///< DFE tag 4
    CADC_DFE_TAG_5  = 5U,                          ///< DFE tag 5
    CADC_DFE_TAG_6  = 6U,                          ///< DFE tag 6
    CADC_DFE_TAG_7  = 7U,                          ///< DFE tag 7
    CADC_DFE_TAG_8  = 8U,                          ///< DFE tag 8
    CADC_DFE_TAG_9  = 9U,                          ///< DFE tag 9
    CADC_DFE_TAG_10 = 10U,                         ///< DFE tag 10
    CADC_DFE_TAG_11 = 11U,                         ///< DFE tag 11
    CADC_DFE_TAG_12 = 12U,                         ///< DFE tag 12
    CADC_DFE_TAG_13 = 13U,                         ///< DFE tag 13
    CADC_DFE_TAG_14 = 14U,                         ///< DFE tag 14
    CADC_DFE_TAG_15 = 15U                          ///< DFE tag 15
} cadc_dfe_tag_t;

/** Pin level selection */
typedef enum e_cadc_pin_level                      /* PRQA S 1536 # Rule-2.4 */
{
    CADC_PIN_LEVEL_LOW  = 0U,                      ///< Low level
    CADC_PIN_LEVEL_HIGH = 1U                       ///< High level
} cadc_pin_level_t;

/* PRQA S 0750 ++ # Advisory R-19.2 */
/* PRQA S 0634 ++ # Rule-6.1, Dir-1.1 */
/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/* PRQA S 3660 ++ # Dir-1.1, Rule-1.2, Rule-6.2 */
/** Global config for CADCADGCR. */
typedef union u_cadc_global_cfg                                   /* PRQA S 1536 # Rule-2.4 */
{
    uint8_t adgcr;                                                ///< Raw CADCADGCR register value

    struct
    {
        cadc_unsigned_output_t unsigned_output               : 1; ///< CADCADGCR.UNSND: unsigned output control
        uint8_t                                              : 3; ///< Reserved
        cadc_wiring_break_detect_t    wiring_break_detect    : 1; ///< CADCADGCR.ODE: wiring-break detection
        cadc_wiring_break_self_diag_t wiring_break_self_diag : 1; ///< CADCADGCR.ODDE: wiring-break self-diagnosis
        uint8_t                                              : 2; ///< Reserved
    } adgcr_b;                                                    ///< Bit-field view of CADCADGCR
} cadc_global_cfg_t;

/* PRQA S 3660 -- */
/* PRQA S 0635 -- */
/* PRQA S 0634 -- */

/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */

/** Pin self-diagnosis control for CADCTDCR. */
typedef union u_cadc_pin_diag_ctrl     /* PRQA S 1536 # Rule-2.4 */
{
    uint8_t tdcr;                      ///< Raw CADCTDCR register value

    struct
    {
        /* PRQA S 0634 ++ # Rule-6.1, Dir-1.1 */
        /* PRQA S 3660 ++ # Dir-1.1, Rule-1.2, Rule-6.2 */
        cadc_pin_level_self_diag_t pin_level_self_diag : 1; ///< CADCTDCR.TDE: pin level self-diagnosis enable

        /* PRQA S 3660 -- */
        /* PRQA S 0634 -- */

        uint8_t : 7;                   ///< Reserved
    } tdcr_b;                          ///< Bit-field view of CADCTDCR
} cadc_pin_diag_ctrl_t;

/* PRQA S 0635 -- */

/* PRQA S 0634 ++ # Rule-6.1, Dir-1.1 */
/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/* PRQA S 3660 ++ # Dir-1.1, Rule-1.2, Rule-6.2 */
/** Trigger configuration for CADCnADTCR. */
typedef union u_cadc_trigger_cfg                        /* PRQA S 1536 # Rule-2.4 */
{
    uint8_t adtcr;                                      ///< Raw CADCnADTCR register value

    struct
    {
        cadc_trigger_enable_t start_trigger_enable : 1; ///< CADCnADTCR.STTRGE: start trigger enable
        cadc_trigger_enable_t end_trigger_enable   : 1; ///< CADCnADTCR.ENDTRGE: end trigger enable
        uint8_t                                    : 6; ///< Reserved
    } adtcr_b;                                          ///< Bit-field view of CADCnADTCR
} cadc_trigger_cfg_t;

/* PRQA S 3660 -- */
/* PRQA S 0635 -- */
/* PRQA S 0634 -- */

/* PRQA S 0634 ++ # Rule-6.1, Dir-1.1 */
/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/* PRQA S 3660 ++ # Dir-1.1, Rule-1.2, Rule-6.2 */
/** Unit configuration for CADCnUCR. */
typedef union u_cadc_unit_cfg                  /* PRQA S 1536 # Rule-2.4 */
{
    uint32_t ucr;                              ///< Raw CADCnUCR register value

    struct
    {
        uint32_t end_vc_ptr              : 3;  ///< CADCnUCR.VCEP: end virtual-channel pointer
        uint32_t                         : 5;  ///< Reserved
        cadc_data_format_t data_format   : 4;  ///< CADCnUCR.DFMT: data format selection
        uint32_t                         : 16; ///< Reserved
        cadc_rdma_mode_t    rdma_mode    : 1;  ///< CADCnUCR.RDMA: RDMA request mode
        cadc_vc_ptr_reset_t vc_ptr_reset : 1;  ///< CADCnUCR.VPRSTE: VC pointer reset behavior
        uint32_t                         : 2;  ///< Reserved
    } ucr_b;                                   ///< Bit-field view of CADCnUCR
} cadc_unit_cfg_t;

/* PRQA S 3660 -- */
/* PRQA S 0635 -- */
/* PRQA S 0634 -- */

/** Sampling rate control for CADCnSMPCR. */
typedef union u_cadc_sampling_cfg          /* PRQA S 1536 # Rule-2.4 */
{
    uint32_t smpcr;                        ///< Raw CADCnSMPCR register value

    struct
    {
        uint32_t                     : 16; ///< Reserved
        uint32_t output_data_average : 1;  ///< Output data averaging control
        uint32_t                     : 15; ///< Reserved
    } smpcr_b;                             ///< Bit-field view of CADCnSMPCR
} cadc_sampling_cfg_t;

/* PRQA S 0634 ++ # Rule-6.1, Dir-1.1 */
/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/* PRQA S 3660 ++ # Dir-1.1, Rule-1.2, Rule-6.2 */
/** Safety configuration for CADCnSFTCR. */
typedef union u_cadc_safety_cfg                                         /* PRQA S 1536 # Rule-2.4 */
{
    uint8_t sftcr;                                                      ///< Raw CADCnSFTCR register value

    struct
    {
        cadc_id_error_int_t              id_error_int              : 1; ///< CADCnSFTCR.IDEIE: ID error interrupt enable
        cadc_parity_error_notification_t parity_error_notification : 1; ///< CADCnSFTCR.PEIE: parity error notification enable
        cadc_overwrite_error_int_t       overwrite_error_int       : 1; ///< CADCnSFTCR.OWEIE: overwrite error interrupt enable
        uint8_t                                                    : 4; ///< Reserved
        cadc_clear_after_read_t read_clear                         : 1; ///< CADCnSFTCR.RDCLRE: clear after read
    } sftcr_b;                                                          ///< Bit-field view of CADCnSFTCR
} cadc_safety_cfg_t;

/* PRQA S 3660 -- */
/* PRQA S 0635 -- */
/* PRQA S 0634 -- */

/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/** Error clear register CADCnECR. */
typedef union u_cadc_error_clear_cfg          /* PRQA S 1536 # Rule-2.4 */
{
    uint8_t ecr;                              ///< Raw CADCnECR register value

    struct
    {
        uint8_t                       : 1;    ///< Reserved
        uint8_t parity_error_clear    : 1;    ///< CADCnECR.PEC: parity error clear
        uint8_t overwrite_error_clear : 1;    ///< CADCnECR.OWEC: overwrite error clear
        uint8_t lower_limit_clear     : 1;    ///< CADCnECR.LLEC: lower-limit error clear
        uint8_t upper_limit_clear     : 1;    ///< CADCnECR.ULEC: upper-limit error clear
        uint8_t                       : 3;    ///< Reserved
    } ecr_b;                                  ///< Bit-field view of CADCnECR
} cadc_error_clear_cfg_t;                     /* PRQA S 1535 # Rule-2.3 */
/* PRQA S 0635 -- */

/** Error status register CADCnER. */
typedef union u_cadc_error_status             /* PRQA S 1536 # Rule-2.4 */
{
    uint32_t er;                              ///< Raw CADCnER register value

    struct
    {
        uint32_t                         : 8; ///< Reserved
        uint32_t parity_error_capture    : 3; ///< Captured channel info for parity error
        uint32_t                         : 4; ///< Reserved
        uint32_t parity_error            : 1; ///< Parity error status
        uint32_t overwrite_error_capture : 3; ///< Captured channel info for overwrite error
        uint32_t                         : 4; ///< Reserved
        uint32_t overwrite_error         : 1; ///< Overwrite error status
        uint32_t ul_error_capture        : 3; ///< Captured channel info for upper/lower limit error
        uint32_t                         : 3; ///< Reserved
        uint32_t lower_limit_error       : 1; ///< Lower-limit error status
        uint32_t upper_limit_error       : 1; ///< Upper-limit error status
    } er_b;                                   ///< Bit-field view of CADCnER
} cadc_error_status_t;                        /* PRQA S 1535 # Rule-2.3 */

/* PRQA S 0634 ++ # Rule-6.1, Dir-1.1 */
/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/* PRQA S 3660 ++ # Dir-1.1, Rule-1.2, Rule-6.2 */
/** Pin level configuration for CADCnTDLVR. */
typedef union u_cadc_pin_level_cfg       /* PRQA S 1536 # Rule-2.4 */
{
    uint8_t tdlvr;                       ///< Raw CADCnTDLVR register value

    struct
    {
        cadc_pin_level_t an0p_level : 1; ///< AN0P pin level
        cadc_pin_level_t an0n_level : 1; ///< AN0N pin level
        cadc_pin_level_t an1p_level : 1; ///< AN1P pin level
        cadc_pin_level_t an1n_level : 1; ///< AN1N pin level
        cadc_pin_level_t an2p_level : 1; ///< AN2P pin level
        cadc_pin_level_t an2n_level : 1; ///< AN2N pin level
        cadc_pin_level_t an3p_level : 1; ///< AN3P pin level
        cadc_pin_level_t an3n_level : 1; ///< AN3N pin level
    } tdlvr_b;                           ///< Bit-field view of CADCnTDLVR
} cadc_pin_level_cfg_t;

/* PRQA S 3660 -- */
/* PRQA S 0635 -- */
/* PRQA S 0634 -- */

/** ULTBR entry. */
typedef union u_cadc_ul_limit_tb       /* PRQA S 1536 # Rule-2.4 */
{
    uint32_t ultbr;                    ///< Raw ULTBR register value

    struct
    {
        uint16_t lower_limit;          ///< Lower limit threshold
        uint16_t upper_limit;          ///< Upper limit threshold
    } ultbr_b;                         ///< Bit-field view of ULTBR
} cadc_ul_limit_tb_t;

/* PRQA S 0634 ++ # Rule-6.1, Dir-1.1 */
/* PRQA S 0635 ++ # Dir-1.1, Rule-6.1 */
/* PRQA S 3660 ++ # Dir-1.1, Rule-1.2, Rule-6.2 */
/** Virtual channel configuration for CADCnVCRj. */
typedef union u_cadc_vc_raw_cfg                         /* PRQA S 1536 # Rule-2.4 */
{
    uint32_t vcr;                                       ///< Raw CADCnVCRj register value

    struct
    {
        uint32_t             general_ctrl : 4;          ///< CADCnVCR.GCTRL: input/general control
        cadc_vc_conv_class_t conv_class   : 2;          ///< CADCnVCR.CNVCLS: conversion class
        uint32_t                          : 2;          ///< Reserved

        /* PRQA S 1710 ++ # Advisory D-4.5 */
        cadc_dfe_tag_t dfe_tag : 4;                     ///< CADCnVCR.DFTAG: DFE tag

        /* PRQA S 1710 -- */
        cadc_dfe_entry_t dfe_entry_enable          : 1; ///< CADCnVCR.DFENT: DFE entry enable
        uint32_t                                   : 1; ///< Reserved
        cadc_vc_ul_error_int_t ul_error_int_enable : 1; ///< CADCnVCR.ULEIE: upper/lower limit error interrupt enable
        cadc_vc_end_int_t      channel_end_int     : 1; ///< CADCnVCR.ADIE: conversion end interrupt enable
        uint32_t                                   : 8; ///< Reserved
        cadc_ul_limit_table_t  ul_limit_sel        : 2; ///< CADCnVCR.VCULLMTBS: upper/lower limit table select
        cadc_vc_limit_notify_t lower_limit_enable  : 1; ///< Enable lower-limit notification
        cadc_vc_limit_notify_t upper_limit_enable  : 1; ///< Enable upper-limit notification
        uint32_t                                   : 4; ///< Reserved
    } vcr_b;                                            ///< Bit-field view of CADCnVCRj
} cadc_vc_raw_cfg_t;

/* PRQA S 3660 -- */
/* PRQA S 0635 -- */
/* PRQA S 0634 -- */

/** CADCnDIRj decode. */
typedef union u_cadc_dir_data          /* PRQA S 1536 # Rule-2.4 */
{
    /* PRQA S 1710 ++ # Advisory D-4.5 */
    uint32_t dir;                      ///< Raw CADCnDIRj register value

    /* PRQA S 1710 -- */
    struct
    {
        uint32_t data       : 16;      ///< Conversion result data
        uint32_t            : 8;       ///< Reserved
        uint32_t parity     : 1;       ///< Parity bit
        uint32_t write_flag : 1;       ///< Write flag
        uint32_t id_error   : 1;       ///< ID error indication
        uint32_t            : 5;       ///< Reserved
    } dir_b;                           ///< Bit-field view of CADCnDIRj
} cadc_dir_data_t;                     /* PRQA S 1535 # Rule-2.3 */

/** CADCnUDIR decode. */
typedef union u_cadc_udir_data         /* PRQA S 1536 # Rule-2.4 */
{
    uint32_t udir;                     ///< Raw CADCnUDIR register value

    struct
    {
        uint32_t data        : 16;     ///< Latest conversion result data
        uint32_t             : 8;      ///< Reserved
        uint32_t parity      : 1;      ///< Parity bit
        uint32_t write_flag  : 1;      ///< Write flag
        uint32_t id_error    : 1;      ///< ID error indication
        uint32_t             : 2;      ///< Reserved
        uint32_t channel_num : 3;      ///< Latest converted virtual channel number
    } udir_b;                          ///< Bit-field view of CADCnUDIR
} cadc_udir_data_t;

/* PRQA S 0750 -- */

/**
 * Per-virtual-channel configuration.
 *
 * The driver writes vcr.vcr to CADCnVCRj without feature-specific translation.
 * The configurator shall generate all supported VCR bit fields for this product.
 */
typedef struct st_cadc_vc_cfg                                               /* PRQA S 1536 # Rule-2.4 */
{
    cadc_vc_raw_cfg_t vcr;                                                  ///< Raw virtual-channel configuration
} cadc_vc_cfg_t;

/** Scan configuration. */
typedef struct st_cadc_scan_cfg                                             /* PRQA S 1536 # Rule-2.4 */
{
    uint8_t               start_vc_ptr;                                     ///< Start virtual-channel pointer
    uint8_t               end_vc_ptr;                                       ///< End virtual-channel pointer
    cadc_vc_cfg_t const * p_vc_cfg;                                         ///< Pointer to virtual-channel config table
} cadc_scan_cfg_t;

/** CADC interrupt configuration. */
typedef struct st_cadc_interrupt_cfg                                        /* PRQA S 1536 # Rule-2.4 */
{
    IRQn_Type error_irq;                                                    ///< Error interrupt vector
    uint8_t   error_ipl;                                                    ///< Error interrupt priority level
} cadc_interrupt_cfg_t;

/** CADC extended configuration stored in adc_cfg_t::p_extend. */
typedef struct st_cadc_extended_cfg                                         /* PRQA S 1536 # Rule-2.4 */
{
    cadc_start_source_t  start_source;                                      ///< Scan start source
    cadc_global_cfg_t    global_cfg;                                        ///< Global CADC configuration
    cadc_pin_diag_ctrl_t pin_diag_ctrl;                                     ///< Pin self-diagnosis control
    cadc_trigger_cfg_t   trigger_cfg;                                       ///< Trigger configuration
    cadc_unit_cfg_t      unit_cfg;                                          ///< Unit configuration
    cadc_sampling_cfg_t  sampling_cfg;                                      ///< Sampling configuration
    cadc_safety_cfg_t    safety_cfg;                                        ///< Safety configuration
    cadc_pin_level_cfg_t pin_level_cfg;                                     ///< Pin level configuration
    cadc_ul_limit_tb_t   ul_limit_tb[CADC_UPPER_LOWER_LIMIT_TABLE_ENTRIES]; ///< Upper/lower limit tables

    /* PRQA S 1710 ++ # Dir-4.5 */
    cadc_interrupt_cfg_t int_cfg;                                           ///< Interrupt configuration

    /* PRQA S 1710 -- */
} cadc_extended_cfg_t;

/** Instance control block. */
typedef struct st_cadc_instance_ctrl            /* PRQA S 1536 # Rule-2.4 */
{
    uint32_t                opened;             ///< Open state flag
    uint32_t                initialized;        ///< Scan configuration initialized flag
    adc_cfg_t const       * p_cfg;              ///< Pointer to open configuration
    cadc_scan_cfg_t const * p_scan_cfg;         ///< Pointer to active scan configuration
    R_CADC00_Type         * p_reg;              ///< Pointer to CADC unit registers
    R_AIR_Type            * p_air_reg;          ///< Pointer to AIR registers

    /* PRQA S 1336 ++ # Rule-8.2 */
    void (* p_callback)(adc_callback_args_t *); ///< User callback function

    /* PRQA S 1336 -- # Rule-8.2 */
    adc_callback_args_t * p_callback_memory;    ///< Optional callback argument memory
    void const          * p_context;            ///< User context passed to callback
} cadc_instance_ctrl_t;

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this instance. */
extern const adc_api_t g_adc_on_cadc;

/** @endcond */

fsp_err_t R_CADC_Open(adc_ctrl_t * const p_ctrl, adc_cfg_t const * const p_cfg);
fsp_err_t R_CADC_Close(adc_ctrl_t * const p_ctrl);
fsp_err_t R_CADC_ScanCfg(adc_ctrl_t * const p_ctrl, void const * const p_scan_cfg);
fsp_err_t R_CADC_ScanStart(adc_ctrl_t * const p_ctrl);
fsp_err_t R_CADC_ScanGroupStart(adc_ctrl_t * p_ctrl, adc_group_mask_t group_mask);
fsp_err_t R_CADC_ScanStop(adc_ctrl_t * const p_ctrl);
fsp_err_t R_CADC_ScanStatusGet(adc_ctrl_t * const p_ctrl, adc_status_t * p_status);
fsp_err_t R_CADC_Read(adc_ctrl_t * const p_ctrl, adc_channel_t const reg_id, uint16_t * const p_data);
fsp_err_t R_CADC_Read32(adc_ctrl_t * const p_ctrl, adc_channel_t const reg_id, uint32_t * const p_data);
fsp_err_t R_CADC_Calibrate(adc_ctrl_t * const p_ctrl, void const * p_extend);
fsp_err_t R_CADC_OffsetSet(adc_ctrl_t * const p_ctrl, adc_channel_t const reg_id, int32_t const offset);
fsp_err_t R_CADC_CallbackSet(adc_ctrl_t * const          p_ctrl,
                             void (                    * p_callback)(adc_callback_args_t *), /* PRQA S 1336 # Rule-8.2 */
                             void * const                p_context,
                             adc_callback_args_t * const p_callback_memory);
fsp_err_t R_CADC_InfoGet(adc_ctrl_t * const p_ctrl, adc_info_t * const p_adc_info);

/*******************************************************************************************************************//**
 * @} (end addtogroup CADC)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_CADC_H */
