/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_dfe.h"                     /* PRQA S 0380 # DP_MSR_D-1.1_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define DFE_COEFF_BUFF_OFFSET                     (0x1000U)
#define DFE_COEFF_BUFF_SIZE                       (0x0040U)
#define DFE_COEFF_LOWER_16BIT_MASK                (0x0000FFFFUL)
#define DFE_COEFF_UPPER_16BIT_SHIFT               (16U)
#define DFE_CLEAR_CHANNEL_ERROR_BIT               (0x3FU) /* PRQA S 1534 EOF # Advisory R-2.5 */
#define DFE_CLEAR_SUB_CHANNEL_ERR_BIT             ((1U << 1U) | (1U << 2U) | (1U << 5U))

#define DFE_INPUT_SOFTWARE_MASK                   (0x0000FFFFUL)
#define DFE_INPUT_SOFTWARE_SHIFT                  (0U)

#define DFE_TAG_SOFTWARE_MASK                     (0x001F0000UL)
#define DFE_TAG_SOFTWARE_SHIFT                    (16U)
#define DFE_TAG_SOFTWARE_VALUE_MASK               (0x1FUL)
#define DFE_TRIGGER_SELECT_FIELD_MASK             (0x1FUL)

#define DFE_COMPARISON_ACC_DEC_REGISTER_B_MASK    (((uint32_t) 0x3U << 4U) | ((uint32_t) 0x3U << 10U) | \
                                                   ((uint32_t) 0x3UL << 28U) | ((uint32_t) 0x3UL << 30U))
#define DFE_CASCADE_MASK                          ((0x1UL << 23U) | (0x3UL << 24U))

#define FLOAT_TO_S15_FIX_POINT(x)    ((int16_t) ((x) * 32768.0f))              /* PRQA S 3472 EOF # Advisory D-4.9 */
#define FLOAT_TO_S1_31(x)            ((int32_t) ((x) * 2147483648.0f))
#define FLOAT_TO_S9_22(x)            ((int32_t) ((x) * 4194304.0f))

#define Q31_TO_FLOAT(x)              (((float) (int32_t) (x)) / 2147483648.0f) /* PRQA S 5209 EOF # Advisory D-4.6 */
#define Q9_22_TO_FLOAT(x)            (((float) (int32_t) (x)) / 4194304.0f)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
static void      r_dfe_clear_control_register(dfe_instance_ctrl_t * p_instance_ctrl);
static void      r_dfe_set_coefficient_memory(dfe_instance_ctrl_t * p_instance_ctrl);
static void      r_dfe_set_control_register_B(dfe_instance_ctrl_t * p_instance_ctrl);
static fsp_err_t r_dfe_set_ad_input(dfe_instance_ctrl_t * p_instance_ctrl);
static void      r_dfe_set_accumulation_decimation_count(dfe_instance_ctrl_t * p_instance_ctrl);
static void      r_dfe_set_ph_circuit(dfe_instance_ctrl_t * p_instance_ctrl);
static fsp_err_t r_dfe_config_ph_init_value(dfe_instance_ctrl_t * p_instance_ctrl, dfe_data_format_type_t data);
static fsp_err_t r_dfe_config_comparison_value(dfe_instance_ctrl_t * p_instance_ctrl, dfe_data_format_type_t data);
static fsp_err_t r_dfe_set_ph_comparison_offset_value(dfe_instance_ctrl_t  * p_instance_ctrl,
                                                      dfe_data_format_type_t data);
static fsp_err_t r_dfe_set_ph2_comparison_offset_value(dfe_instance_ctrl_t  * p_instance_ctrl,
                                                       dfe_data_format_type_t data);
static fsp_err_t r_dfe_set_ph3_comparison_offset_value(dfe_instance_ctrl_t  * p_instance_ctrl,
                                                       dfe_data_format_type_t data);
static void r_dfe_set_sub_circuit(dfe_instance_ctrl_t * p_instance_ctrl);
static void r_dfe_set_capture_circuit(dfe_instance_ctrl_t * p_instance_ctrl);
static void r_dfe_set_trigger_flag(dfe_instance_ctrl_t * p_instance_ctrl);
static void r_dfe_set_buffer(dfe_instance_ctrl_t * p_instance_ctrl);
static void r_dfe_set_control_register_A(dfe_instance_ctrl_t * p_instance_ctrl);
static void r_dfe_init_interrupt(dfe_instance_ctrl_t * p_instance_ctrl);
static void r_dfe_disable_interrupt(dfe_instance_ctrl_t * p_instance_ctrl);
static void r_dfe_clear_flag_condition_match_interrupt(dfe_instance_ctrl_t * p_instance_ctrl);
static void r_dfe_clear_flag_peak_hold_end(dfe_instance_ctrl_t * p_instance_ctrl);

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

/* PRQA S 3449, 3451 ++ */
BSP_INTERRUPT_ATTRIBUTE void dfe_output_data_condition_match_0_isr(void);
BSP_INTERRUPT_ATTRIBUTE void dfe_filter_processing_end_isr(void);

/* PRQA S 3449, 3451 -- */

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const dfe_api_t g_dfe_on_dfe =                          /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                 = R_DFE_Open,                 /* PRQA S 3635 # Advisory R-17.12 */
    .close                = R_DFE_Close,                /* PRQA S 3635 # Advisory R-17.12 */
    .start                = R_DFE_Start,                /* PRQA S 3635 # Advisory R-17.12 */
    .stop                 = R_DFE_Stop,                 /* PRQA S 3635 # Advisory R-17.12 */
    .softwareInput        = R_DFE_SoftwareInput,        /* PRQA S 3635 # Advisory R-17.12 */
    .startSoftwareTrigger = R_DFE_StartSoftwareTrigger, /* PRQA S 3635 # Advisory R-17.12 */
    .stopSoftwareTrigger  = R_DFE_StopSoftwareTrigger,  /* PRQA S 3635 # Advisory R-17.12 */
    .outputGet            = R_DFE_OutputGet,            /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet            = R_DFE_GetStatus,            /* PRQA S 3635 # Advisory R-17.12 */
    .setPHInitValue       = R_DFE_SetPHInitValue,       /* PRQA S 3635 # Advisory R-17.12 */
    .setComparisonValue   = R_DFE_SetComparisonValue,   /* PRQA S 3635 # Advisory R-17.12 */
    .phResultGet          = R_DFE_PHResultGet,          /* PRQA S 3635 # Advisory R-17.12 */
    .bufferBDataGet       = R_DFE_BufferBDataGet,       /* PRQA S 3635 # Advisory R-17.12 */
    .intermediateDataGet  = R_DFE_IntermediateDataGet,  /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet          = R_DFE_CallbackSet,          /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1 */

/*******************************************************************************************************************//**
 * @addtogroup DFE
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Public functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initialize DFE module and applies configurations.
 * Implements @ref dfe_api_t::open.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[in]  p_cfg                        Pointer to configuration structure.
 *
 * @retval FSP_SUCCESS                      DFE module is initialized successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN             Module is already open.
 * @retval FSP_ERR_INVALID_MODE             Module is not initialized.
 * @retval FSP_ERR_INVALID_ARGUMENT         Input parameter is invalid.
 **********************************************************************************************************************/
fsp_err_t R_DFE_Open (dfe_ctrl_t * const p_ctrl, dfe_cfg_t const * const p_cfg) /* PRQA S 1505 EOF # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

#if DFE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                 /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_cfg);                                                                  /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_cfg->p_extend);                                                        /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(DFE_OPEN != ((dfe_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_ALREADY_OPEN); /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) p_ctrl;                     /* PRQA S 0316 # Advisory R-11.5 */

    /* Set configuration pointer. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    p_instance_ctrl->p_regs_dfe0 = (R_DFE0_Type *) R_DFE0_BASE;                         /* PRQA S 0306 EOF # Advisory R-11.4 */

    p_instance_ctrl->p_regs_dfe1 = (R_DFE1_Type *) R_DFE1_BASE;

    p_instance_ctrl->p_regs_fifo = (R_DFE_FIFO_Type *) R_DFE_FIFO_BASE;

    /* Claer control register */
    r_dfe_clear_control_register(p_instance_ctrl);

    /* Set Coefficient Memory */
    r_dfe_set_coefficient_memory(p_instance_ctrl);

    /* Setting DFE unit 0 */
    if (DFE_UNIT_0 == p_cfg->unit)
    {
        /* set the gain coefficient in the IIR filter */
        if (DFE_FILTER_SELECT_IIR_2_STAGE_GAIN == p_extend->filter_select)
        {
            p_instance_ctrl->p_regs_dfe0->DFEjGAINCH_b[p_cfg->channel].GAIN2 = p_extend->gain2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if (DFE_FILTER_SELECT_IIR_3_STAGE_GAIN == p_extend->filter_select)
        {
            p_instance_ctrl->p_regs_dfe0->DFEjGAINCH_b[p_cfg->channel].GAIN2 = p_extend->gain2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_regs_dfe0->DFEjGAINCH_b[p_cfg->channel].GAIN3 = p_extend->gain3; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Do Nothing */
        }
    }
    else
    {
        /* set the gain coefficient in the IIR filter */
        if (DFE_FILTER_SELECT_IIR_2_STAGE_GAIN == p_extend->filter_select)
        {
            p_instance_ctrl->p_regs_dfe1->DFEjGAINCH_b[p_cfg->channel].GAIN2 = p_extend->gain2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if (DFE_FILTER_SELECT_IIR_3_STAGE_GAIN == p_extend->filter_select)
        {
            p_instance_ctrl->p_regs_dfe1->DFEjGAINCH_b[p_cfg->channel].GAIN2 = p_extend->gain2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_regs_dfe1->DFEjGAINCH_b[p_cfg->channel].GAIN3 = p_extend->gain3; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Do Nothing */
        }
    }

    /* Set control register B */
    r_dfe_set_control_register_B(p_instance_ctrl);

    /* Set input AD for each channel */
    err = r_dfe_set_ad_input(p_instance_ctrl);

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Set the accumulation /decimation count */
    r_dfe_set_accumulation_decimation_count(p_instance_ctrl);

    r_dfe_set_ph_circuit(p_instance_ctrl);

    /* Set ph cirrcuit */
    if ((DFE_PEAK_HOLD_CIRCUIT_SELECT_EXECUTED == p_extend->peak_hold_circuit_select) ||
        (DFE_PEAK_HOLD_CIRCUIT_SELECT_ALL_EXECUTED == p_extend->peak_hold_circuit_select))
    {
        err = r_dfe_config_ph_init_value(p_instance_ctrl, p_extend->ph_circuit_config.ph_init_value);

        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

        err =
            r_dfe_set_ph_comparison_offset_value(p_instance_ctrl, p_extend->ph_circuit_config.ph_compare_offset_value);

        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

        err = r_dfe_set_ph2_comparison_offset_value(p_instance_ctrl,
                                                    p_extend->ph_circuit_config.ph2_compare_offset_value);

        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */

        err = r_dfe_set_ph3_comparison_offset_value(p_instance_ctrl,
                                                    p_extend->ph_circuit_config.ph3_compare_offset_value);

        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    }

    if ((DFE_PEAK_HOLD_CIRCUIT_SELECT_COMPARISON_CALCULATION_EXECUTED == p_extend->peak_hold_circuit_select) ||
        (DFE_PEAK_HOLD_CIRCUIT_SELECT_ALL_EXECUTED == p_extend->peak_hold_circuit_select))
    {
        err = r_dfe_config_comparison_value(p_instance_ctrl, p_extend->ph_circuit_config.ph_compare_value);

        FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    }

    /* Set the subtraction circuit */
    r_dfe_set_sub_circuit(p_instance_ctrl);

    /* Set the capture circuit.*/
    r_dfe_set_capture_circuit(p_instance_ctrl);

    /* Set trigger flag */
    r_dfe_set_trigger_flag(p_instance_ctrl);

    /* Set the buffers */
    r_dfe_set_buffer(p_instance_ctrl);

    /* Set control register A */
    r_dfe_set_control_register_A(p_instance_ctrl);

    /* Enbale interrupt */
    r_dfe_init_interrupt(p_instance_ctrl);

    p_instance_ctrl->open = DFE_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * Start filter processing.
 * Implements @ref dfe_api_t::start.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      DEF is started successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 DFE is not open.
 **********************************************************************************************************************/

fsp_err_t R_DFE_Start (dfe_ctrl_t * const p_ctrl) /* PRQA S 1505, 3673 EOF # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

#if DFE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(DFE_OPEN == ((dfe_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316, 3678  # Advisory R-11.5, Advisory R-8.13  */

    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        /* Set ENABLE bit to 1 to start DFE operation */
        p_instance_ctrl->p_regs_dfe0->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].EN = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Set ENABLE bit to 1 to start DFE operation */
        p_instance_ctrl->p_regs_dfe1->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].EN = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Stop filter processing.
 * Implements @ref dfe_api_t::stop.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      DFE is stopped successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 DFE is not open.
 **********************************************************************************************************************/
fsp_err_t R_DFE_Stop (dfe_ctrl_t * const p_ctrl)                                            /* PRQA S 1505, 3673 */
{
#if DFE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(DFE_OPEN == ((dfe_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316, 3678  # Advisory R-11.5, Advisory R-8.13  */

    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        /* Set ENABLE bit to 1 to start DFE operation */
        p_instance_ctrl->p_regs_dfe0->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].EN = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Set ENABLE bit to 1 to start DFE operation */
        p_instance_ctrl->p_regs_dfe1->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].EN = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Start software trigger.
 * Implements @ref dfe_api_t::startSoftwareTrigger.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      DFE is started software trigger successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 DFE is not open.
 **********************************************************************************************************************/
fsp_err_t R_DFE_StartSoftwareTrigger (dfe_ctrl_t * const p_ctrl)                            /* PRQA S 1505, 3673 */
{
#if DFE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(DFE_OPEN == ((dfe_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316, 3678  # Advisory R-11.5, Advisory R-8.13  */

    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        /*  A software trigger is generated. */
        p_instance_ctrl->p_regs_dfe0->DFEjTRG_b.TRGA = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Set ENABLE bit to 1 to start DFE operation */
        p_instance_ctrl->p_regs_dfe1->DFEjTRG_b.TRGA = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stop software trigger.
 * Implements @ref dfe_api_t::stopSoftwareTrigger.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      DFE is stop software trigger successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 DFE is not open.
 **********************************************************************************************************************/
fsp_err_t R_DFE_StopSoftwareTrigger (dfe_ctrl_t * const p_ctrl)                             /* PRQA S 1505, 3673 */
{
#if DFE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(DFE_OPEN == ((dfe_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316, 3678  # Advisory R-11.5, Advisory R-8.13  */

    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        /*  A software trigger is generated. */
        p_instance_ctrl->p_regs_dfe0->DFEjTRG_b.TRGA = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Set ENABLE bit to 1 to start DFE operation */
        p_instance_ctrl->p_regs_dfe1->DFEjTRG_b.TRGA = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Software Input Data
 * Implements @ref dfe_api_t::softwareInput.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[in]  data    Input data.
 *
 * @retval FSP_SUCCESS                      DFE is set software input data successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 DFE is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT         Input parameter invalid.
 **********************************************************************************************************************/

fsp_err_t R_DFE_SoftwareInput (dfe_ctrl_t * const p_ctrl, dfe_sw_data_input_t data)                      /* PRQA S 1505, 3673 */
{
    fsp_err_t err = FSP_SUCCESS;
#if DFE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                          /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(DFE_OPEN == ((dfe_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN);              /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) p_ctrl;                              /* PRQA S 0316, 3678  # Advisory R-11.5, Advisory R-8.13  */

    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t reg_value;

    if (((DFE_FILTER_SELECT_FIR_64_TAP >= p_extend->filter_select) &&
         (DFE_FIR_INPUT_DATA_FORMAT_16_BIT_FIX_POINT == p_extend->fir_input_data_format)) ||
        (DFE_FILTER_SELECT_FIR_64_TAP < p_extend->filter_select))
    {
        if ((data.DI.float_value >= 1.0f) || (data.DI.float_value < (-1.0f)))
        {
            err = FSP_ERR_INVALID_ARGUMENT;
        }
        else
        {
            /* Set software data input */
            reg_value =
                (((uint32_t) FLOAT_TO_S15_FIX_POINT(data.DI.float_value) << DFE_INPUT_SOFTWARE_SHIFT) & /* PRQA S 4395, 3469 # DP_MSR_R-10.8_UC1, Advisory D-4.9 */
                 DFE_INPUT_SOFTWARE_MASK) |
                (((uint32_t) data.tag << DFE_TAG_SOFTWARE_SHIFT) & DFE_TAG_SOFTWARE_MASK);              /* PRQA S 1800 */
        }
    }
    else
    {
        /* Set software data input */
        reg_value = (((uint32_t) data.DI.integer_value << DFE_INPUT_SOFTWARE_SHIFT) & DFE_INPUT_SOFTWARE_MASK) |
                    (((uint32_t) data.tag << DFE_TAG_SOFTWARE_SHIFT) & DFE_TAG_SOFTWARE_MASK);
    }

    if (FSP_SUCCESS == err)
    {
        /* Setting DFE unit 0 */
        if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
        {
            p_instance_ctrl->p_regs_dfe0->DFEjDI = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            p_instance_ctrl->p_regs_dfe1->DFEjDI = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * Set PH Init Value
 * Implements @ref dfe_api_t::setPHInitValue.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[in]  data                         Initial value.
 * @retval FSP_SUCCESS                      DFE is set PH init value successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 DFE is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT         Input parameter is invalid.
 **********************************************************************************************************************/

fsp_err_t R_DFE_SetPHInitValue (dfe_ctrl_t * const p_ctrl, dfe_data_format_type_t data) /* PRQA S 1505, 3673, 0759, 1710  # Advisory R-8.7, Advisory R-8.13, Advisory R-19.2,Advisory D-4.5 */
{
    fsp_err_t err = FSP_SUCCESS;

#if DFE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(DFE_OPEN == ((dfe_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */

    err = r_dfe_config_ph_init_value(p_instance_ctrl, data);

    return err;
}

/*******************************************************************************************************************//**
 * Set Comparison Value
 * Implements @ref dfe_api_t::setComparisonValue.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[in]  data                         Comparison value.
 * @retval FSP_SUCCESS                      DFE is set comparison value successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 DFE is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT         Input parameter is invalid.
 **********************************************************************************************************************/

fsp_err_t R_DFE_SetComparisonValue (dfe_ctrl_t * const p_ctrl, dfe_data_format_type_t data) /* PRQA S 1505, 3673, 0759, 1710  # Advisory R-8.7, Advisory R-8.13, Advisory R-19.2,Advisory D-4.5 */
{
    fsp_err_t err = FSP_SUCCESS;

#if DFE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(DFE_OPEN == ((dfe_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */

    err = r_dfe_config_comparison_value(p_instance_ctrl, data);

    return err;
}

/*******************************************************************************************************************//**
 * Get Output value
 * Implements @ref dfe_api_t::outputGet.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[out] p_output                     Pointer to output data.
 * @retval FSP_SUCCESS                      DFE is get output data successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 DFE is not open.
 **********************************************************************************************************************/

fsp_err_t R_DFE_OutputGet (dfe_ctrl_t * const p_ctrl, dfe_data_format_type_t * p_output)                 /* PRQA S 1505, 3673 */
{
#if DFE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                          /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(DFE_OPEN == ((dfe_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN);              /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) p_ctrl;                              /* PRQA S 0316, 3678  # Advisory R-11.5, Advisory R-8.13  */

    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t reg_value;

    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)                                                      /* DFE unit 0 */
    {
        /* Get raw data */
        reg_value = p_instance_ctrl->p_regs_dfe0->DFEjDOCH[p_instance_ctrl->p_cfg->channel];             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else                                                                                                 /* DFE unit 1 */
    {
        /* Get raw data */
        reg_value = p_instance_ctrl->p_regs_dfe1->DFEjDOCH[p_instance_ctrl->p_cfg->channel];             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Convert output when input is fixed point */
    if (((DFE_FILTER_SELECT_FIR_64_TAP >= p_extend->filter_select) &&
         (DFE_FIR_INPUT_DATA_FORMAT_16_BIT_FIX_POINT == p_extend->fir_input_data_format)) ||
        (DFE_FILTER_SELECT_FIR_64_TAP < p_extend->filter_select))
    {
        if (DFE_FLOATING_POINT_CONVERSION_NOT_EXECUTED == p_extend->output_data_floating_point_conversion)
        {
            if (DFE_ACCUMULATION_PROCESSING_SELECT_ACCUMULATION_PROCESSING_EXECUTED ==
                p_extend->accumulation_processing)
            {
                /* Convert S9.22 to float */
                p_output->float_value = Q9_22_TO_FLOAT(reg_value); /* PRQA S 1800, 3469 # Rule-10.4, Advisory D-4.9 */
            }
            else
            {
                /* Convert S.31 to float */
                p_output->float_value = Q31_TO_FLOAT(reg_value); /* PRQA S 1800, 3469 # Rule-10.4, Advisory D-4.9 */
            }
        }
        else
        {
            /* Convert floating point to float */
            dfe_floating_point_t convert_data; /* PRQA S 0759 EOF # Advisory R-19.2 */
            convert_data.raw_value = reg_value;
            p_output->float_value  = convert_data.float_value;
        }
    }
    else                               /* Convert output when input is integer */
    {
        p_output->integer_value = (int32_t) reg_value;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get Peak-Hold Result
 * Implements @ref dfe_api_t::phResultGet.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[out] p_ph_result                  Pointer to peak-hold result.
 *
 * @retval FSP_SUCCESS                      DFE is get peak-hold result successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 DFE is not open.
 **********************************************************************************************************************/
fsp_err_t R_DFE_PHResultGet (dfe_ctrl_t * const p_ctrl, dfe_data_format_type_t * p_ph_result)            /* PRQA S 1505, 3673 */
{
#if DFE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                          /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(DFE_OPEN == ((dfe_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN);              /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) p_ctrl;                              /* PRQA S 0316, 3678  # Advisory R-11.5, Advisory R-8.13  */

    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t reg_value;

    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)                                                      /* DFE unit 0 */
    {
        /* Get raw data */
        reg_value = p_instance_ctrl->p_regs_dfe0->DFEjPHCH[p_instance_ctrl->p_cfg->channel];             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else                                                                                                 /* DFE unit 1 */
    {
        /* Get raw data */
        reg_value = p_instance_ctrl->p_regs_dfe1->DFEjPHCH[p_instance_ctrl->p_cfg->channel];             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Convert output when input is fixed point */
    if (((DFE_FILTER_SELECT_FIR_64_TAP >= p_extend->filter_select) &&
         (DFE_FIR_INPUT_DATA_FORMAT_16_BIT_FIX_POINT == p_extend->fir_input_data_format)) ||
        (DFE_FILTER_SELECT_FIR_64_TAP < p_extend->filter_select))
    {
        if (DFE_FLOATING_POINT_CONVERSION_NOT_EXECUTED == p_extend->ph_result_point_conversion)
        {
            if (DFE_ACCUMULATION_PROCESSING_SELECT_ACCUMULATION_PROCESSING_EXECUTED ==
                p_extend->accumulation_processing)
            {
                /* Convert S9.22 to float */
                p_ph_result->float_value = Q9_22_TO_FLOAT(reg_value); /* PRQA S 1800, 3469 # Rule-10.4, Advisory D-4.9 */
            }
            else
            {
                /* Convert S.31 to float */
                p_ph_result->float_value = Q31_TO_FLOAT(reg_value); /* PRQA S 1800, 3469 # Rule-10.4, Advisory D-4.9 */
            }
        }
        else
        {
            /* Convert floating point to float */
            dfe_floating_point_t convert_data;
            convert_data.raw_value   = reg_value;
            p_ph_result->float_value = convert_data.float_value;
        }
    }
    else                               /* Convert output when input is integer */
    {
        p_ph_result->integer_value = (int32_t) reg_value;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get Buffer B Output
 * Implements @ref dfe_api_t::bufferBDataGet.
 *
 * @param[in]   p_ctrl                      Pointer to control block.
 * @param[out]  p_bufferb_output            Pointer to Buffer B output.
 *
 * @retval FSP_SUCCESS                      DFE is get buffer b output successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 DFE is not open.
 **********************************************************************************************************************/
fsp_err_t R_DFE_BufferBDataGet (dfe_ctrl_t * const p_ctrl, dfe_data_format_type_t * p_bufferb_output)    /* PRQA S 1505, 3673 */
{
#if DFE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                          /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(DFE_OPEN == ((dfe_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN);              /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) p_ctrl;                              /* PRQA S 0316, 3678  # Advisory R-11.5, Advisory R-8.13  */

    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t reg_value;

    /* Get raw data */
    reg_value = p_instance_ctrl->p_regs_fifo->DFBFBDO; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Convert output when input is fixed point */
    if (((DFE_FILTER_SELECT_FIR_64_TAP >= p_extend->filter_select) &&
         (DFE_FIR_INPUT_DATA_FORMAT_16_BIT_FIX_POINT == p_extend->fir_input_data_format)) ||
        (DFE_FILTER_SELECT_FIR_64_TAP < p_extend->filter_select))
    {
        if (DFE_FLOATING_POINT_CONVERSION_NOT_EXECUTED == p_extend->output_data_floating_point_conversion)
        {
            if (DFE_ACCUMULATION_PROCESSING_SELECT_ACCUMULATION_PROCESSING_EXECUTED ==
                p_extend->accumulation_processing)
            {
                /* Convert S9.22 to float */
                p_bufferb_output->float_value = Q9_22_TO_FLOAT(reg_value); /* PRQA S 1800, 3469 # Rule-10.4, Advisory D-4.9 */
            }
            else
            {
                /* Convert S.31 to float */
                p_bufferb_output->float_value = Q31_TO_FLOAT(reg_value); /* PRQA S 1800, 3469 # Rule-10.4, Advisory D-4.9 */
            }
        }
        else
        {
            /* Convert floating point to float */
            dfe_floating_point_t convert_data;
            convert_data.raw_value        = reg_value;
            p_bufferb_output->float_value = convert_data.float_value;
        }
    }
    else                               /* Convert output when input is integer */
    {
        p_bufferb_output->integer_value = (int32_t) reg_value;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get intermediate data.
 * Implements @ref dfe_api_t::intermediateDataGet.
 *
 * @param[in]   p_ctrl                   Control block set in @ref dfe_api_t::open.
 * @param[out]  p_intermediate_output    Pointer to intermediate output.
 *
 * @retval FSP_SUCCESS                      DFE is get intermediate data successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 DFE is not open.
 * @retval FSP_ERR_INVALID_CHANNEL          DFE channel invalid.
 * @retval FSP_ERR_INVALID_MODE             DFE setting invalid.
 **********************************************************************************************************************/
fsp_err_t R_DFE_IntermediateDataGet (dfe_ctrl_t * const p_ctrl, dfe_intermediate_output_t * p_intermediate_output) /* PRQA S 1505, 3673 */
{
    fsp_err_t err = FSP_SUCCESS;
#if DFE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                                                    /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(DFE_OPEN == ((dfe_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN);                        /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) p_ctrl;                                        /* PRQA S 0316, 3678  # Advisory R-11.5, Advisory R-8.13  */

    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;           /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t reg_value = 0U;

    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        switch (p_instance_ctrl->p_cfg->channel)
        {
            case DFE_CHANNEL_0:
            {
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjHOLCH0;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_intermediate_output->guard_value = p_instance_ctrl->p_regs_dfe0->DFEjHOHCH0_b.GURD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_2:
            {
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjHOLCH2;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_intermediate_output->guard_value = p_instance_ctrl->p_regs_dfe0->DFEjHOHCH2_b.GURD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_4:
            {
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjHOLCH4;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_intermediate_output->guard_value = p_instance_ctrl->p_regs_dfe0->DFEjHOHCH4_b.GURD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_6:
            {
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjHOLCH6;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_intermediate_output->guard_value = p_instance_ctrl->p_regs_dfe0->DFEjHOHCH6_b.GURD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_8:
            {
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjHOLCH8;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_intermediate_output->guard_value = p_instance_ctrl->p_regs_dfe0->DFEjHOHCH8_b.GURD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_10:
            {
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjHOLCH10;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_intermediate_output->guard_value = p_instance_ctrl->p_regs_dfe0->DFEjHOHCH10_b.GURD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_12:
            {
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjHOLCH12;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_intermediate_output->guard_value = p_instance_ctrl->p_regs_dfe0->DFEjHOHCH12_b.GURD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_14:
            {
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjHOLCH14;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_intermediate_output->guard_value = p_instance_ctrl->p_regs_dfe0->DFEjHOHCH14_b.GURD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            default:
            {
                err = FSP_ERR_INVALID_CHANNEL;
                break;
            }
        }
    }
    else
    {
        switch (p_instance_ctrl->p_cfg->channel)
        {
            case DFE_CHANNEL_0:
            {
                reg_value = p_instance_ctrl->p_regs_dfe1->DFEjHOLCH0;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_intermediate_output->guard_value = p_instance_ctrl->p_regs_dfe1->DFEjHOHCH0_b.GURD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_2:
            {
                reg_value = p_instance_ctrl->p_regs_dfe1->DFEjHOLCH2;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_intermediate_output->guard_value = p_instance_ctrl->p_regs_dfe1->DFEjHOHCH2_b.GURD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            default:
            {
                err = FSP_ERR_INVALID_CHANNEL;
                break;
            }
        }
    }

    if (FSP_SUCCESS == err)
    {
        if ((DFE_FILTER_SELECT_FIR_64_TAP >= p_extend->filter_select) &&
            (DFE_FIR_INPUT_DATA_FORMAT_16_BIT_FIX_POINT == p_extend->fir_input_data_format))
        {
            if (DFE_FLOATING_POINT_CONVERSION_NOT_EXECUTED == p_extend->intermediate_values_output_conversion)
            {
                /* Convert S.31 to float */
                p_intermediate_output->output.float_value = Q31_TO_FLOAT(reg_value); /* PRQA S 1800, 3469 # Rule-10.4, Advisory D-4.9 */
            }
            else
            {
                /* Convert floating point to float */
                dfe_floating_point_t convert_data;
                convert_data.raw_value = reg_value;
                p_intermediate_output->output.float_value = convert_data.float_value;
                p_intermediate_output->guard_value        = 0U;
            }
        }
        else
        {
            err = FSP_ERR_INVALID_MODE;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 *  De-initialize DFE module and clear internal driver data.
 * Implements @ref dfe_api_t::close.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 *
 * @retval FSP_SUCCESS                      Successful close.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 DFE is not open.
 **********************************************************************************************************************/
fsp_err_t R_DFE_Close (dfe_ctrl_t * const p_ctrl)                                           /* PRQA S 1505, 3673 */
{
#if DFE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(DFE_OPEN == ((dfe_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */

    /* Clear control register */
    r_dfe_clear_control_register(p_instance_ctrl);

    /* Disable interrupt */
    r_dfe_disable_interrupt(p_instance_ctrl);

    /* Mark driver as close. */
    p_instance_ctrl->open = DFE_CLOSE;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 *  Get current status of DFE
 *  Implements @ref dfe_api_t::statusGet.
 *
 * @param[in]  p_ctrl                       Pointer to control block.
 * @param[out]  get_status                   Status of DFE
 *
 * @retval FSP_SUCCESS                      Successful get status.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 DFE is not open.
 **********************************************************************************************************************/

fsp_err_t R_DFE_GetStatus (dfe_ctrl_t * const p_ctrl, dfe_get_status_t * get_status) /* PRQA S 1505, 3673 */
{
    fsp_err_t err = FSP_SUCCESS;

#if DFE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(DFE_OPEN == ((dfe_instance_ctrl_t *) p_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) p_ctrl;                 /* PRQA S 0316, 3678  # Advisory R-11.5, Advisory R-8.13  */

    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        get_status->dfe_input_get =
            (dfe_input_status_t) p_instance_ctrl->p_regs_dfe0->DFEjSTCH_b[p_instance_ctrl->p_cfg->channel].VALID; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        get_status->dfe_output_get =
            (dfe_output_status_t) p_instance_ctrl->p_regs_dfe0->DFEjSTCH_b[p_instance_ctrl->p_cfg->channel].DOEN; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    }
    else
    {
        get_status->dfe_input_get =
            (dfe_input_status_t) p_instance_ctrl->p_regs_dfe1->DFEjSTCH_b[p_instance_ctrl->p_cfg->channel].VALID; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
        get_status->dfe_output_get =
            (dfe_output_status_t) p_instance_ctrl->p_regs_dfe1->DFEjSTCH_b[p_instance_ctrl->p_cfg->channel].DOEN; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref dfe_api_t::callbackSet.
 *
 * @retval FSP_SUCCESS                      Callback is updated successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 DFE is not open.
 **********************************************************************************************************************/
fsp_err_t R_DFE_CallbackSet (dfe_ctrl_t * const          p_api_ctrl,
                             void (                    * p_callback)(dfe_callback_args_t * p_args),
                             void * const                p_context,
                             dfe_callback_args_t * const p_callback_memory)                     /* PRQA S 1505, 3673 */
{
    fsp_err_t             err             = FSP_SUCCESS;
    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) p_api_ctrl;                 /* PRQA S 0316 # Advisory R-11.5 */

#if DFE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_api_ctrl);                                                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_callback);                                                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(DFE_OPEN == ((dfe_instance_ctrl_t *) p_api_ctrl)->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432, 0316 # DP_MSR_R-20.7_UC1, Advisory R-11.5  */
#endif

    /* Store callback and context. */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return err;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup DFE)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Clear control register
 **********************************************************************************************************************/

static void r_dfe_clear_control_register (dfe_instance_ctrl_t * p_instance_ctrl) /* PRQA S 1505, 3673 */
{
    /* Setting DFE unit 0 */
    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        p_instance_ctrl->p_regs_dfe0->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].EN = 0U;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_regs_dfe0->DFEjPH23CCTL0_b.PEN = 0U;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_regs_dfe0->DFEjCAPCTLCH_b[p_instance_ctrl->p_cfg->channel].CEN = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else                                                                                        /* Setting DFE unit 1 */
    {
        p_instance_ctrl->p_regs_dfe1->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].EN = 0U;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_regs_dfe1->DFEjPH23CCTL0_b.PEN = 0U;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_regs_dfe1->DFEjCAPCTLCH_b[p_instance_ctrl->p_cfg->channel].CEN = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Clear buffer A */
    if (1U == p_instance_ctrl->p_regs_fifo->DFBFACCTL_b.AEN)                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_instance_ctrl->p_regs_fifo->DFBFACCTL_b.AEN = 0U;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Clear buffer B */
    if (1U == p_instance_ctrl->p_regs_fifo->DFBFBCTL_b.BEN)                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_instance_ctrl->p_regs_fifo->DFBFBCTL_b.BEN = 0U;                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/***********************************************************************************************************************
 * Set Coefficient/Data Memory.
 **********************************************************************************************************************/
static void r_dfe_set_coefficient_memory (dfe_instance_ctrl_t * p_instance_ctrl)                         /* PRQA S 1505, 3673 */
{
    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Get channel current */
    uint8_t channel = p_instance_ctrl->p_cfg->channel;

    /* Get filter_select */
    dfe_filter_select_t filter_select = p_extend->filter_select;

    /* Get base address of current DFE unit */
    uint32_t base_addr = (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit) ? R_DFE0_BASE : R_DFE1_BASE;

    /* Get offset of current DFE channel  */
    uint32_t channel_offset =
        (DFE_FILTER_SELECT_FIR_64_TAP ==
         filter_select) ? (((uint32_t) channel * DFE_COEFF_BUFF_SIZE) * 2U) :
        ((uint32_t) channel * DFE_COEFF_BUFF_SIZE);

    /* Init Coefficient  Memory */
    uint32_t * cmem = (uint32_t *) (base_addr + DFE_COEFF_BUFF_OFFSET + channel_offset);

    /* Set coefficient memory for FIR filter */
    if (DFE_FILTER_SELECT_FIR_64_TAP >= filter_select)
    {
        for (uint8_t i = 0; i < ((uint32_t) p_extend->coeff.fir.fir_tap / 2U); i++)
        {
            cmem[i] = (((uint32_t) p_extend->coeff.fir.p_coeff[2U * i]) & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.fir.p_coeff[(2U * i) + 1U]) << DFE_COEFF_UPPER_16BIT_SHIFT);
        }
    }
    else                                                      /* Set coefficient memory for IIR filter */
    {
        if (DFE_IIR_1_STAGE == p_extend->coeff.iir.iif_stage) /* One-Stage IIR */
        {
            cmem[0] = ((uint32_t) p_extend->coeff.iir.input_gain & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.iir.stage[0].feedback_1) << DFE_COEFF_UPPER_16BIT_SHIFT);
            cmem[1] = ((uint32_t) p_extend->coeff.iir.stage[0].feedback_2 & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.iir.stage[0].feedforward_1) << DFE_COEFF_UPPER_16BIT_SHIFT);
            cmem[2] = ((uint32_t) p_extend->coeff.iir.stage[0].feedforward_2 & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.iir.stage[0].feedforward_0) << DFE_COEFF_UPPER_16BIT_SHIFT);
        }
        else if (DFE_IIR_2_STAGE == p_extend->coeff.iir.iif_stage) /* Two-Stage IIR */
        {
            cmem[0] = ((uint32_t) p_extend->coeff.iir.input_gain & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.iir.stage[0].feedback_1) << DFE_COEFF_UPPER_16BIT_SHIFT);
            cmem[1] = ((uint32_t) p_extend->coeff.iir.stage[0].feedback_2 & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.iir.stage[0].feedforward_1) << DFE_COEFF_UPPER_16BIT_SHIFT);
            cmem[2] = ((uint32_t) p_extend->coeff.iir.stage[0].feedforward_2 & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.iir.stage[1].feedback_1) << DFE_COEFF_UPPER_16BIT_SHIFT);
            cmem[3] = ((uint32_t) p_extend->coeff.iir.stage[1].feedback_2 & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.iir.stage[0].feedforward_0) << DFE_COEFF_UPPER_16BIT_SHIFT);
            cmem[4] = ((uint32_t) p_extend->coeff.iir.stage[1].feedforward_1 & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.iir.stage[1].feedforward_2) << DFE_COEFF_UPPER_16BIT_SHIFT);
            cmem[5] = (p_extend->coeff.iir.stage[1].feedforward_0 & DFE_COEFF_LOWER_16BIT_MASK);
        }
        else                           /* Three-Stage IIR */
        {
            cmem[0] = ((uint32_t) p_extend->coeff.iir.input_gain & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.iir.stage[0].feedback_1) << DFE_COEFF_UPPER_16BIT_SHIFT);
            cmem[1] = ((uint32_t) p_extend->coeff.iir.stage[0].feedback_2 & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.iir.stage[0].feedforward_1) << DFE_COEFF_UPPER_16BIT_SHIFT);
            cmem[2] = ((uint32_t) p_extend->coeff.iir.stage[0].feedforward_2 & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.iir.stage[1].feedback_1) << DFE_COEFF_UPPER_16BIT_SHIFT);
            cmem[3] = ((uint32_t) p_extend->coeff.iir.stage[1].feedback_2 & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.iir.stage[0].feedforward_0) << DFE_COEFF_UPPER_16BIT_SHIFT);
            cmem[4] = ((uint32_t) p_extend->coeff.iir.stage[1].feedforward_1 & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.iir.stage[1].feedforward_2) << DFE_COEFF_UPPER_16BIT_SHIFT);
            cmem[5] = ((uint32_t) p_extend->coeff.iir.stage[2].feedback_1 & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.iir.stage[2].feedback_2) << DFE_COEFF_UPPER_16BIT_SHIFT);
            cmem[6] = ((uint32_t) p_extend->coeff.iir.stage[1].feedforward_0 & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.iir.stage[2].feedforward_1) << DFE_COEFF_UPPER_16BIT_SHIFT);
            cmem[7] = ((uint32_t) p_extend->coeff.iir.stage[2].feedforward_2 & DFE_COEFF_LOWER_16BIT_MASK) |
                      (((uint32_t) p_extend->coeff.iir.stage[2].feedforward_0) << DFE_COEFF_UPPER_16BIT_SHIFT);
        }
    }
}

/***********************************************************************************************************************
 * Set control register B.
 **********************************************************************************************************************/
static void r_dfe_set_control_register_B (dfe_instance_ctrl_t * p_instance_ctrl) /* PRQA S 1505, 3673 */
{
    /* Save pointer to configuration structure. */
    dfe_cfg_t const * p_cfg = (dfe_cfg_t const *) p_instance_ctrl->p_cfg;

    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t reg_value;

    /* Setting DFE unit 0 */
    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        /* Set control register B (DFEjCTLBCHn) for accumulation/decimation and PH/comparison operation*/
        p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].PRCSA = (uint8_t) p_extend->accumulation_processing;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].ABS   =                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                           (uint8_t) p_extend->
                                                                           absolute_value_calculation;
        p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].PICS  = (uint8_t) p_extend->peak_hold_index;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].PRCSB = (uint8_t) p_extend->peak_hold_circuit_select; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].PRCSC =                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                           (uint8_t) p_extend->
                                                                           output_data_floating_point_conversion;
        p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].DISA =                                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                          (uint8_t) p_extend->
                                                                          accumulation_decimation_processing;
        p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].DISB = (uint8_t) p_extend->ph_processing;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (DFE_PEAK_HOLD_CIRCUIT_SELECT_ALL_EXECUTED == p_extend->peak_hold_circuit_select)
        {
            p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].PFMT =                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                              (uint8_t) p_extend->
                                                                              ph_result_point_conversion;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].PHSLB2 =                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                (uint8_t) p_extend->ph_init_value_select;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].CPCS =                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                              (uint8_t) p_extend->
                                                                              comparison_value_type_select;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].PHPS =                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                              (uint8_t) p_extend->
                                                                              ph_processing_detects_select;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].SELB2 =                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                               (uint8_t) p_extend->
                                                                               comparison_calculation_select;

            if ((DFE_COMPARISON_VALUE_TYPE_SELECT_SRC_PH == p_extend->comparison_value_type_select) &&
                (DFE_COMPARISON_TARGET_SELECT_CP0_OR_CPA == p_extend->comparison_target_select))
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].OFSL = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                  (uint8_t) p_extend->
                                                                                  comparison_offset_value_select;
            }
        }
        else if (DFE_PEAK_HOLD_CIRCUIT_SELECT_COMPARISON_CALCULATION_EXECUTED == p_extend->peak_hold_circuit_select)
        {
            p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].SELB2 = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                               (uint8_t) p_extend->
                                                                               comparison_calculation_select;
        }
        else if (DFE_PEAK_HOLD_CIRCUIT_SELECT_EXECUTED == p_extend->peak_hold_circuit_select)
        {
            p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].PFMT =                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                              (uint8_t) p_extend->
                                                                              ph_result_point_conversion;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].PHPS =                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                              (uint8_t) p_extend->
                                                                              ph_processing_detects_select;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].SELB2 = (uint8_t) p_extend->ph_init_value_select; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Do Nothing */
        }

        /* Check whether the current channel is even or odd */
        if (0U == ((p_cfg->channel) % 2U))
        {
            p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_cfg->channel].HOFS = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                              (uint8_t) p_extend->
                                                                              intermediate_values_output_conversion;
        }

        /* Get current value of Control Register B.*/
        reg_value = p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH[p_cfg->channel]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        reg_value = ((reg_value & ~DFE_COMPARISON_ACC_DEC_REGISTER_B_MASK) |
                     ((uint32_t) p_extend->comparison_target_select |
                      (uint32_t) p_extend->accumulation_decimation_select));

        p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH[p_cfg->channel] = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Set control register B (DFEjCTLBCHn) for accumulation/decimation and PH/comparison operation*/
        p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].PRCSA = (uint8_t) p_extend->accumulation_processing;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].ABS   =                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                           (uint8_t) p_extend->
                                                                           absolute_value_calculation;
        p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].PICS  = (uint8_t) p_extend->peak_hold_index;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].PRCSB = (uint8_t) p_extend->peak_hold_circuit_select; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].PRCSC =                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                           (uint8_t) p_extend->
                                                                           output_data_floating_point_conversion;
        p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].DISA =                                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                          (uint8_t) p_extend->
                                                                          accumulation_decimation_processing;
        p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].DISB = (uint8_t) p_extend->ph_processing;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (DFE_PEAK_HOLD_CIRCUIT_SELECT_ALL_EXECUTED == p_extend->peak_hold_circuit_select)
        {
            p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].PFMT =                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                              (uint8_t) p_extend->
                                                                              ph_result_point_conversion;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].PHSLB2 =                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                (uint8_t) p_extend->ph_init_value_select;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].CPCS =                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                              (uint8_t) p_extend->
                                                                              comparison_value_type_select;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].PHPS =                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                              (uint8_t) p_extend->
                                                                              ph_processing_detects_select;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].SELB2 =                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                               (uint8_t) p_extend->
                                                                               comparison_calculation_select;

            if ((DFE_COMPARISON_VALUE_TYPE_SELECT_SRC_PH == p_extend->comparison_value_type_select) &&
                (DFE_COMPARISON_TARGET_SELECT_CP0_OR_CPA == p_extend->comparison_target_select))
            {
                p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].OFSL = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                  (uint8_t) p_extend->
                                                                                  comparison_offset_value_select;
            }
        }
        else if (DFE_PEAK_HOLD_CIRCUIT_SELECT_COMPARISON_CALCULATION_EXECUTED == p_extend->peak_hold_circuit_select)
        {
            p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].SELB2 = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                               (uint8_t) p_extend->
                                                                               comparison_calculation_select;
        }
        else if (DFE_PEAK_HOLD_CIRCUIT_SELECT_EXECUTED == p_extend->peak_hold_circuit_select)
        {
            p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].PFMT =                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                              (uint8_t) p_extend->
                                                                              ph_result_point_conversion;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].PHPS =                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                              (uint8_t) p_extend->
                                                                              ph_processing_detects_select;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].SELB2 = (uint8_t) p_extend->ph_init_value_select; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Do Nothing */
        }

        /* Check whether the current channel is even or odd */
        if (0U == ((p_cfg->channel) % 2U))
        {
            p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_cfg->channel].HOFS = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                              (uint8_t) p_extend->
                                                                              intermediate_values_output_conversion;
        }

        /* Get current value of Control Register B.*/
        reg_value = p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH[p_cfg->channel]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        reg_value = ((reg_value & ~DFE_COMPARISON_ACC_DEC_REGISTER_B_MASK) |
                     ((uint32_t) p_extend->comparison_target_select |
                      (uint32_t) p_extend->accumulation_decimation_select));

        p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH[p_cfg->channel] = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/*******************************************************************************************************************//**
 * @brief Set AD input for each channel.
 *
 * @param[in]   p_instance_ctrl        Pointer to control block of this DFE instance
 * @retval      FSP_SUCCESS            Set AD input successfully.
 * @retval      FSP_ERR_INVALID_MODE   Can not set AD input.
 **********************************************************************************************************************/
static fsp_err_t r_dfe_set_ad_input (dfe_instance_ctrl_t * p_instance_ctrl) /* PRQA S 1505, 3673 */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Setting DFE unit 0 */
    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        if ((1U == (p_instance_ctrl->p_regs_dfe0->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].EN)) || /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            (1U == (p_instance_ctrl->p_regs_dfe0->DFEjSTCH_b[p_instance_ctrl->p_cfg->channel].VALID)))  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            err = FSP_ERR_INVALID_MODE;
        }
        else
        {
            /* Set control register C */
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].SA0E =  /* PRQA S 4304, 0662 EOF # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_sadc0;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].SA1E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_sadc1;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].SA2E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_sadc2;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].SA3E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_sadc3;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DSM00 = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                (uint8_t) p_extend->
                                                                                                enable_ad_input.
                                                                                                ad_input_dsmif00;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DSM01 = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                (uint8_t) p_extend->
                                                                                                enable_ad_input.
                                                                                                ad_input_dsmif01;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DSM10 = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                (uint8_t) p_extend->
                                                                                                enable_ad_input.
                                                                                                ad_input_dsmif10;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DSM11 = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                (uint8_t) p_extend->
                                                                                                enable_ad_input.
                                                                                                ad_input_dsmif11;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA0E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc0;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA1E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc1;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA2E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc2;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA3E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc3;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA4E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc4;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA5E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc5;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA6E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc6;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA7E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc7;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA8E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc8;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA9E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc9;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].CA0E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_cadc;
        }
    }
    else
    {
        if ((1U == (p_instance_ctrl->p_regs_dfe1->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].EN)) || /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            (1U == (p_instance_ctrl->p_regs_dfe1->DFEjSTCH_b[p_instance_ctrl->p_cfg->channel].VALID)))  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            err = FSP_ERR_INVALID_MODE;
        }
        else
        {
            /* Set control register C */
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].SA0E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_sadc0;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].SA1E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_sadc1;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].SA2E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_sadc2;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].SA3E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_sadc3;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DSM00 = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                (uint8_t) p_extend->
                                                                                                enable_ad_input.
                                                                                                ad_input_dsmif00;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DSM01 = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                (uint8_t) p_extend->
                                                                                                enable_ad_input.
                                                                                                ad_input_dsmif01;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DSM10 = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                (uint8_t) p_extend->
                                                                                                enable_ad_input.
                                                                                                ad_input_dsmif10;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DSM11 = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                (uint8_t) p_extend->
                                                                                                enable_ad_input.
                                                                                                ad_input_dsmif11;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA0E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc0;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA1E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc1;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA2E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc2;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA3E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc3;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA4E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc4;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA5E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc5;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA6E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc6;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA7E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc7;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA8E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc8;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].DA9E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_dsadc9;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLCCH_b[p_instance_ctrl->p_cfg->channel].CA0E =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               enable_ad_input.
                                                                                               ad_input_cadc;
        }
    }

    return err;
}

/***********************************************************************************************************************
 * Set AD input for each channel.
 **********************************************************************************************************************/
static void r_dfe_set_accumulation_decimation_count (dfe_instance_ctrl_t * p_instance_ctrl)              /* PRQA S 1505, 3673 */
{
    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Setting DFE unit 0 */
    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        if ((1U == (p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_instance_ctrl->p_cfg->channel].PRCSA)) || /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            (2U == (p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_instance_ctrl->p_cfg->channel].PRCSA)))   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            switch (p_extend->accumulation_decimation_select)
            {
                case DFE_ACCUMULATION_DECIMATION_SELECT_AC0_OR_ACA:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjAC0_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC1_OR_ACB:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjAC1_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC2_OR_ACC:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjAC2_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC3_OR_ACD:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjAC3_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC4:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjAC4_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC5:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjAC5_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC6:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjAC6_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC7:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjAC7_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC8:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjAC8_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC9:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjAC9_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC10:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjAC10_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC11:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjAC11_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC12:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjAC12_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC13:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjAC13_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC14:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjAC14_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC15:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjAC15_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                default:
                {
                    /* Do Nothing */
                    break;
                }
            }
        }
    }
    else                                                                                                   /* Setting DFE unit 1 */
    {
        if ((1U == (p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_instance_ctrl->p_cfg->channel].PRCSA)) || /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            (2U == (p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_instance_ctrl->p_cfg->channel].PRCSA)))   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            /* Configure the accumulation/decimation count for the current channel */
            switch (p_extend->accumulation_decimation_select)
            {
                case DFE_ACCUMULATION_DECIMATION_SELECT_AC0_OR_ACA:
                {
                    p_instance_ctrl->p_regs_dfe1->DFEjAC0_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC1_OR_ACB:
                {
                    p_instance_ctrl->p_regs_dfe1->DFEjAC1_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC2_OR_ACC:
                {
                    p_instance_ctrl->p_regs_dfe1->DFEjAC2_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_ACCUMULATION_DECIMATION_SELECT_AC3_OR_ACD:
                {
                    p_instance_ctrl->p_regs_dfe1->DFEjAC3_b.AC = p_extend->acc_dec_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                default:
                {
                    /* Do Nothing */
                    break;
                }
            }
        }
    }
}

/***********************************************************************************************************************
 * Set the Peak-Hold circuit.
 **********************************************************************************************************************/
static void r_dfe_set_ph_circuit (dfe_instance_ctrl_t * p_instance_ctrl)                                 /* PRQA S 1505, 3673, 0759 # Advisory R-8.7, Advisory R-8.13, Advisory R-19.2  */
{
    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Setting DFE unit 0 */
    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        /* Peak-Hold Update Notification Setting Register  */
        p_instance_ctrl->p_regs_dfe0->DFEjPHUPDC0_b.OEPHUPD = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                              (uint8_t) p_extend->ph_circuit_config.
                                                              dfe_ph_update_notification[0].
                                                              ph_result_update_notification;

        if (true == p_extend->ph_circuit_config.dfe_ph_update_notification[0].ph_result_update_notification)
        {
            p_instance_ctrl->p_regs_dfe0->DFEjPHUPDC0_b.PH23E =                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                (uint8_t) p_extend->ph_circuit_config.
                                                                dfe_ph_update_notification[0].ph23e;
            p_instance_ctrl->p_regs_dfe0->DFEjPHUPDC0_b.PH23SL =                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                 (uint8_t) p_extend->ph_circuit_config.
                                                                 dfe_ph_update_notification[0].ph23sl;
            p_instance_ctrl->p_regs_dfe0->DFEjPHUPDC0_b.PHUPDCH = p_instance_ctrl->p_cfg->channel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        p_instance_ctrl->p_regs_dfe0->DFEjPHUPDC1_b.OEPHUPD =                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                              (uint8_t) p_extend->ph_circuit_config.
                                                              dfe_ph_update_notification[1].
                                                              ph_result_update_notification;

        if (true == p_extend->ph_circuit_config.dfe_ph_update_notification[1].ph_result_update_notification)
        {
            p_instance_ctrl->p_regs_dfe0->DFEjPHUPDC1_b.PH23E =                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                (uint8_t) p_extend->ph_circuit_config.
                                                                dfe_ph_update_notification[1].ph23e;
            p_instance_ctrl->p_regs_dfe0->DFEjPHUPDC1_b.PH23SL =                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                 (uint8_t) p_extend->ph_circuit_config.
                                                                 dfe_ph_update_notification[1].ph23sl;
            p_instance_ctrl->p_regs_dfe0->DFEjPHUPDC1_b.PHUPDCH = p_instance_ctrl->p_cfg->channel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        p_instance_ctrl->p_regs_dfe0->DFEjPHUPDC2_b.OEPHUPD =                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                              (uint8_t) p_extend->ph_circuit_config.
                                                              dfe_ph_update_notification[2].
                                                              ph_result_update_notification;

        if (true == p_extend->ph_circuit_config.dfe_ph_update_notification[2].ph_result_update_notification)
        {
            p_instance_ctrl->p_regs_dfe0->DFEjPHUPDC2_b.PH23E =                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                (uint8_t) p_extend->ph_circuit_config.
                                                                dfe_ph_update_notification[2].ph23e;
            p_instance_ctrl->p_regs_dfe0->DFEjPHUPDC2_b.PH23SL =                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                 (uint8_t) p_extend->ph_circuit_config.
                                                                 dfe_ph_update_notification[2].ph23sl;
            p_instance_ctrl->p_regs_dfe0->DFEjPHUPDC2_b.PHUPDCH = p_instance_ctrl->p_cfg->channel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        p_instance_ctrl->p_regs_dfe0->DFEjPHUPDC3_b.OEPHUPD =                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                              (uint8_t) p_extend->ph_circuit_config.
                                                              dfe_ph_update_notification[3].
                                                              ph_result_update_notification;

        if (true == p_extend->ph_circuit_config.dfe_ph_update_notification[3].ph_result_update_notification)
        {
            p_instance_ctrl->p_regs_dfe0->DFEjPHUPDC3_b.PH23E =                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                (uint8_t) p_extend->ph_circuit_config.
                                                                dfe_ph_update_notification[3].ph23e;
            p_instance_ctrl->p_regs_dfe0->DFEjPHUPDC3_b.PH23SL =                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                 (uint8_t) p_extend->ph_circuit_config.
                                                                 dfe_ph_update_notification[3].ph23sl;
            p_instance_ctrl->p_regs_dfe0->DFEjPHUPDC3_b.PHUPDCH = p_instance_ctrl->p_cfg->channel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        if (DFE_PEAK_HOLD_CIRCUIT_SELECT_ALL_EXECUTED == p_extend->peak_hold_circuit_select)
        {
            /* Setting PH23 function */
            if (true == p_extend->ph_circuit_config.ph23_common_config.ph23_function_enable)
            {
                /* Setting Peak-Hold 23 Common Control register */
                p_instance_ctrl->p_regs_dfe0->DFEjPH23CCTL0_b.PEN =   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                    (uint8_t) p_extend->ph_circuit_config.
                                                                    ph23_common_config.ph23_function_enable;
                p_instance_ctrl->p_regs_dfe0->DFEjPH23CCTL0_b.PFMT =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                     (uint8_t) p_extend->ph_circuit_config.
                                                                     ph23_common_config.ph23_floating_point_conversion;
                p_instance_ctrl->p_regs_dfe0->DFEjPH23CCTL0_b.CHS =   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                    p_instance_ctrl->p_cfg->channel;

                /* Setting Peak-Hold 2 Control Register 0 */
                p_instance_ctrl->p_regs_dfe0->DFEjPH2CTL0_b.CN2SLB2 = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                      (uint8_t) p_extend->ph_circuit_config.ph2_control.
                                                                      ph23_comparison_calculation_select;
                p_instance_ctrl->p_regs_dfe0->DFEjPH2CTL0_b.PHPS =    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                   (uint8_t) p_extend->ph_circuit_config.ph2_control.
                                                                   ph23_peak_type_select;
                p_instance_ctrl->p_regs_dfe0->DFEjPH2CTL0_b.OFSL =    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                   (uint8_t) p_extend->ph_circuit_config.ph2_control.
                                                                   ph23_comparison_offset_value_select;

                /* Setting Peak-Hold 3 Control Register 0 */
                p_instance_ctrl->p_regs_dfe0->DFEjPH3CTL0_b.CN3SLB2 = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                      (uint8_t) p_extend->ph_circuit_config.ph3_control.
                                                                      ph23_comparison_calculation_select;
                p_instance_ctrl->p_regs_dfe0->DFEjPH3CTL0_b.PHPS =    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                   (uint8_t) p_extend->ph_circuit_config.ph3_control.
                                                                   ph23_peak_type_select;
                p_instance_ctrl->p_regs_dfe0->DFEjPH3CTL0_b.OFSL =    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                   (uint8_t) p_extend->ph_circuit_config.ph3_control.
                                                                   ph23_comparison_offset_value_select;
            }
        }
    }
    else                                                      /* Setting DFE unit 1 */
    {
        /* Peak-Hold Update Notification Setting Register  */
        p_instance_ctrl->p_regs_dfe1->DFEjPHUPDC0_b.OEPHUPD = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                              (uint8_t) p_extend->ph_circuit_config.
                                                              dfe_ph_update_notification[0].
                                                              ph_result_update_notification;

        if (true == p_extend->ph_circuit_config.dfe_ph_update_notification[0].ph_result_update_notification)
        {
            p_instance_ctrl->p_regs_dfe1->DFEjPHUPDC0_b.PH23E =                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                (uint8_t) p_extend->ph_circuit_config.
                                                                dfe_ph_update_notification[0].ph23e;
            p_instance_ctrl->p_regs_dfe1->DFEjPHUPDC0_b.PH23SL =                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                 (uint8_t) p_extend->ph_circuit_config.
                                                                 dfe_ph_update_notification[0].ph23sl;
            p_instance_ctrl->p_regs_dfe1->DFEjPHUPDC0_b.PHUPDCH = p_instance_ctrl->p_cfg->channel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        p_instance_ctrl->p_regs_dfe1->DFEjPHUPDC1_b.OEPHUPD =                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                              (uint8_t) p_extend->ph_circuit_config.
                                                              dfe_ph_update_notification[1].
                                                              ph_result_update_notification;

        if (true == p_extend->ph_circuit_config.dfe_ph_update_notification[1].ph_result_update_notification)
        {
            p_instance_ctrl->p_regs_dfe1->DFEjPHUPDC1_b.PH23E =                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                (uint8_t) p_extend->ph_circuit_config.
                                                                dfe_ph_update_notification[1].ph23e;
            p_instance_ctrl->p_regs_dfe1->DFEjPHUPDC1_b.PH23SL =                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                 (uint8_t) p_extend->ph_circuit_config.
                                                                 dfe_ph_update_notification[1].ph23sl;
            p_instance_ctrl->p_regs_dfe1->DFEjPHUPDC1_b.PHUPDCH = p_instance_ctrl->p_cfg->channel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        p_instance_ctrl->p_regs_dfe1->DFEjPHUPDC2_b.OEPHUPD =                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                              (uint8_t) p_extend->ph_circuit_config.
                                                              dfe_ph_update_notification[2].
                                                              ph_result_update_notification;

        if (true == p_extend->ph_circuit_config.dfe_ph_update_notification[2].ph_result_update_notification)
        {
            p_instance_ctrl->p_regs_dfe1->DFEjPHUPDC2_b.PH23E =                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                (uint8_t) p_extend->ph_circuit_config.
                                                                dfe_ph_update_notification[2].ph23e;
            p_instance_ctrl->p_regs_dfe1->DFEjPHUPDC2_b.PH23SL =                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                 (uint8_t) p_extend->ph_circuit_config.
                                                                 dfe_ph_update_notification[2].ph23sl;
            p_instance_ctrl->p_regs_dfe1->DFEjPHUPDC2_b.PHUPDCH = p_instance_ctrl->p_cfg->channel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        p_instance_ctrl->p_regs_dfe1->DFEjPHUPDC3_b.OEPHUPD =                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                              (uint8_t) p_extend->ph_circuit_config.
                                                              dfe_ph_update_notification[3].
                                                              ph_result_update_notification;

        if (true == p_extend->ph_circuit_config.dfe_ph_update_notification[3].ph_result_update_notification)
        {
            p_instance_ctrl->p_regs_dfe1->DFEjPHUPDC3_b.PH23E =                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                (uint8_t) p_extend->ph_circuit_config.
                                                                dfe_ph_update_notification[3].ph23e;
            p_instance_ctrl->p_regs_dfe1->DFEjPHUPDC3_b.PH23SL =                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                 (uint8_t) p_extend->ph_circuit_config.
                                                                 dfe_ph_update_notification[3].ph23sl;
            p_instance_ctrl->p_regs_dfe1->DFEjPHUPDC3_b.PHUPDCH = p_instance_ctrl->p_cfg->channel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        if (DFE_PEAK_HOLD_CIRCUIT_SELECT_ALL_EXECUTED == p_extend->peak_hold_circuit_select)
        {
            /* Setting PH23 function */
            if (true == p_extend->ph_circuit_config.ph23_common_config.ph23_function_enable)
            {
                /* Setting Peak-Hold 23 Common Control register */
                p_instance_ctrl->p_regs_dfe1->DFEjPH23CCTL0_b.PEN =   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                    (uint8_t) p_extend->ph_circuit_config.
                                                                    ph23_common_config.ph23_function_enable;
                p_instance_ctrl->p_regs_dfe1->DFEjPH23CCTL0_b.PFMT =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                     (uint8_t) p_extend->ph_circuit_config.
                                                                     ph23_common_config.ph23_floating_point_conversion;
                p_instance_ctrl->p_regs_dfe1->DFEjPH23CCTL0_b.CHS =   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                    p_instance_ctrl->p_cfg->channel;

                /* Setting Peak-Hold 2 Control Register 0 */
                p_instance_ctrl->p_regs_dfe1->DFEjPH2CTL0_b.CN2SLB2 = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                      (uint8_t) p_extend->ph_circuit_config.ph2_control.
                                                                      ph23_comparison_calculation_select;
                p_instance_ctrl->p_regs_dfe1->DFEjPH2CTL0_b.PHPS =    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                   (uint8_t) p_extend->ph_circuit_config.ph2_control.
                                                                   ph23_peak_type_select;
                p_instance_ctrl->p_regs_dfe1->DFEjPH2CTL0_b.OFSL =    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                   (uint8_t) p_extend->ph_circuit_config.ph2_control.
                                                                   ph23_comparison_offset_value_select;

                /* Setting Peak-Hold 3 Control Register 0 */
                p_instance_ctrl->p_regs_dfe1->DFEjPH3CTL0_b.CN3SLB2 = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                      (uint8_t) p_extend->ph_circuit_config.ph3_control.
                                                                      ph23_comparison_calculation_select;
                p_instance_ctrl->p_regs_dfe1->DFEjPH3CTL0_b.PHPS =    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                   (uint8_t) p_extend->ph_circuit_config.ph3_control.
                                                                   ph23_peak_type_select;
                p_instance_ctrl->p_regs_dfe1->DFEjPH3CTL0_b.OFSL =    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                   (uint8_t) p_extend->ph_circuit_config.ph3_control.
                                                                   ph23_comparison_offset_value_select;
            }
        }
    }
}

/*******************************************************************************************************************//**
 * @brief Set ph init value.
 *
 * @param[in]   p_instance_ctrl            Pointer to control block of this DFE instance
 * @param[in]   data                       PH input value.
 * @retval      FSP_SUCCESS                Set PH init value successfully.
 * @retval      FSP_ERR_INVALID_ARGUMENT   Input parameter invalid.
 **********************************************************************************************************************/
static fsp_err_t r_dfe_config_ph_init_value (dfe_instance_ctrl_t * p_instance_ctrl, dfe_data_format_type_t data) /* PRQA S 1505, 3673 */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t reg_value;

    /* Convert input data to hex */
    if (((DFE_FILTER_SELECT_FIR_64_TAP >= p_extend->filter_select) &&
         (DFE_FIR_INPUT_DATA_FORMAT_16_BIT_FIX_POINT == p_extend->fir_input_data_format)) ||
        (DFE_FILTER_SELECT_FIR_64_TAP < p_extend->filter_select))
    {
        if (DFE_ACCUMULATION_PROCESSING_SELECT_ACCUMULATION_PROCESSING_EXECUTED ==
            p_extend->accumulation_processing)
        {
            /* Check input value */
            if ((data.float_value >= 512.0f) || (data.float_value < (-512.0f)))
            {
                err = FSP_ERR_INVALID_ARGUMENT;
            }
            else
            {
                reg_value = (uint32_t) FLOAT_TO_S9_22(data.float_value); /* PRQA S 4395, 4434,3469  # DP_MSR_R-10.8_UC1, DP_MSR_R-10.3_UC1, Advisory D-4.9  */
            }
        }
        else
        {
            /* Check input value */
            if ((data.float_value >= 1.0f) || (data.float_value < (-1.0f)))
            {
                err = FSP_ERR_INVALID_ARGUMENT;
            }
            else
            {
                reg_value = (uint32_t) FLOAT_TO_S1_31(data.float_value); /* PRQA S 4395, 4434,3469  # DP_MSR_R-10.8_UC1, DP_MSR_R-10.3_UC1, Advisory D-4.9  */
            }
        }
    }
    else
    {
        reg_value = (uint32_t) data.integer_value;
    }

    if (FSP_SUCCESS == err)
    {
        /* Setting DFE unit 0 */
        if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
        {
            /* Setting ph init value */
            switch (p_extend->ph_init_value_select)
            {
                case DFE_PEAK_HOLD_INIT_VALUE_SELECT_PHIA:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjPHIA = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_PEAK_HOLD_INIT_VALUE_SELECT_PHIB:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjPHIB = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_PEAK_HOLD_INIT_VALUE_SELECT_PHIC:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjPHIC = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_PEAK_HOLD_INIT_VALUE_SELECT_PHID:
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjPHID = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                default:
                {
                    /* Do Nothing */
                    break;
                }
            }
        }
        else                           /* Setting DFE unit 1 */
        {
            /* Setting ph init value */
            switch (p_extend->ph_init_value_select)
            {
                case DFE_PEAK_HOLD_INIT_VALUE_SELECT_PHIA:
                {
                    p_instance_ctrl->p_regs_dfe1->DFEjPHIA = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_PEAK_HOLD_INIT_VALUE_SELECT_PHIB:
                {
                    p_instance_ctrl->p_regs_dfe1->DFEjPHIB = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_PEAK_HOLD_INIT_VALUE_SELECT_PHIC:
                {
                    p_instance_ctrl->p_regs_dfe1->DFEjPHIC = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                case DFE_PEAK_HOLD_INIT_VALUE_SELECT_PHID:
                {
                    p_instance_ctrl->p_regs_dfe1->DFEjPHID = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    break;
                }

                default:
                {
                    /* Do Nothing */
                    break;
                }
            }
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Set compare value.
 *
 * @param[in]   p_instance_ctrl            Pointer to control block of this DFE instance
 * @param[in]   data                       Compare value.
 * @retval      FSP_SUCCESS                Set compare value successfully.
 * @retval      FSP_ERR_INVALID_ARGUMENT   Input parameter invalid.
 **********************************************************************************************************************/

static fsp_err_t r_dfe_config_comparison_value (dfe_instance_ctrl_t * p_instance_ctrl, dfe_data_format_type_t data) /* PRQA S 1505, 3673, 0759 # Advisory R-8.7, Advisory R-8.13, Advisory R-19.2  */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Get value comparion target select */
    uint32_t target_select = p_extend->comparison_target_select;

    uint32_t reg_value;

    /* Get the register selected as the comparison target value */
    uint32_t get_index = (uint32_t) ((((target_select >> 30U) & 0x3U) << 2U) | ((target_select >> 10U) & 0x3U));

    /* Convert input data to hex */
    if (((DFE_FILTER_SELECT_FIR_64_TAP >= p_extend->filter_select) &&
         (DFE_FIR_INPUT_DATA_FORMAT_16_BIT_FIX_POINT == p_extend->fir_input_data_format)) ||
        (DFE_FILTER_SELECT_FIR_64_TAP < p_extend->filter_select))
    {
        if (DFE_ACCUMULATION_PROCESSING_SELECT_ACCUMULATION_PROCESSING_EXECUTED ==
            p_extend->accumulation_processing)
        {
            /* Check input value */
            if ((data.float_value >= 512.0f) || (data.float_value < (-512.0f)))
            {
                err = FSP_ERR_INVALID_ARGUMENT;
            }
            else
            {
                reg_value = (uint32_t) FLOAT_TO_S9_22(data.float_value); /* PRQA S 4395, 4434,3469  # DP_MSR_R-10.8_UC1, DP_MSR_R-10.3_UC1, Advisory D-4.9  */
            }
        }
        else
        {
            /* Check input value */
            if ((data.float_value >= 1.0f) || (data.float_value < (-1.0f)))
            {
                err = FSP_ERR_INVALID_ARGUMENT;
            }
            else
            {
                reg_value = (uint32_t) FLOAT_TO_S1_31(data.float_value); /* PRQA S 4395, 4434,3469  # DP_MSR_R-10.8_UC1, DP_MSR_R-10.3_UC1, Advisory D-4.9  */
            }
        }
    }
    else
    {
        reg_value = (uint32_t) data.integer_value;
    }

    if (FSP_SUCCESS == err)
    {
        if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
        {
            /* Setting compare value */
            p_instance_ctrl->p_regs_dfe0->DFEjCP[get_index] = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Setting compare value */
            p_instance_ctrl->p_regs_dfe1->DFEjCP[get_index] = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Set Comparison Offset Value alpha Selection.
 *
 * @param[in]   p_instance_ctrl            Pointer to control block of this DFE instance
 * @param[in]   data                       Comparison Offset Value
 * @retval      FSP_SUCCESS                Set comparison offset value successfully.
 * @retval      FSP_ERR_INVALID_ARGUMENT   Input parameter invalid.
 **********************************************************************************************************************/
static fsp_err_t r_dfe_set_ph_comparison_offset_value (dfe_instance_ctrl_t  * p_instance_ctrl,
                                                       dfe_data_format_type_t data) /* PRQA S 1505, 3673, 0759 # Advisory R-8.7, Advisory R-8.13, Advisory R-19.2  */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t reg_value;

    /* Convert input data to hex */
    if (((DFE_FILTER_SELECT_FIR_64_TAP >= p_extend->filter_select) &&
         (DFE_FIR_INPUT_DATA_FORMAT_16_BIT_FIX_POINT == p_extend->fir_input_data_format)) ||
        (DFE_FILTER_SELECT_FIR_64_TAP < p_extend->filter_select))
    {
        if (DFE_ACCUMULATION_PROCESSING_SELECT_ACCUMULATION_PROCESSING_EXECUTED ==
            p_extend->accumulation_processing)
        {
            /* Check input value */
            if ((data.float_value >= 512.0f) || (data.float_value < (-512.0f)))
            {
                err = FSP_ERR_INVALID_ARGUMENT;
            }
            else
            {
                reg_value = (uint32_t) FLOAT_TO_S9_22(data.float_value); /* PRQA S 4395, 4434,3469  # DP_MSR_R-10.8_UC1, DP_MSR_R-10.3_UC1, Advisory D-4.9  */
            }
        }
        else
        {
            /* Check input value */
            if ((data.float_value >= 1.0f) || (data.float_value < (-1.0f)))
            {
                err = FSP_ERR_INVALID_ARGUMENT;
            }
            else
            {
                reg_value = (uint32_t) FLOAT_TO_S1_31(data.float_value); /* PRQA S 4395, 4434,3469  # DP_MSR_R-10.8_UC1, DP_MSR_R-10.3_UC1, Advisory D-4.9  */
            }
        }
    }
    else
    {
        reg_value = (uint32_t) data.integer_value;
    }

    if ((DFE_PEAK_HOLD_CIRCUIT_SELECT_ALL_EXECUTED == p_extend->peak_hold_circuit_select) &&
        (DFE_COMPARISON_VALUE_TYPE_SELECT_SRC_PH == p_extend->comparison_value_type_select))
    {
        if (FSP_SUCCESS == err)
        {
            /* Setting DFE unit 0 */
            if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
            {
                /* Setting Comparison Offset Value of PH2 */
                p_instance_ctrl->p_regs_dfe0->DFEjCPOFST[p_extend->comparison_offset_value_select] = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                /* Setting Comparison Offset Value of PH2 */
                p_instance_ctrl->p_regs_dfe1->DFEjCPOFST[p_extend->comparison_offset_value_select] = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Set PH2 Comparison Offset Value alpha Selection.
 *
 * @param[in]   p_instance_ctrl            Pointer to control block of this DFE instance
 * @param[in]   data                       PH2 Comparison Offset Value.
 * @retval      FSP_SUCCESS                Set PH2 Comparison Offset Value successfully.
 * @retval      FSP_ERR_INVALID_ARGUMENT   Input parameter invalid.
 **********************************************************************************************************************/
static fsp_err_t r_dfe_set_ph2_comparison_offset_value (dfe_instance_ctrl_t  * p_instance_ctrl,
                                                        dfe_data_format_type_t data) /* PRQA S 1505, 3673, 0759 # Advisory R-8.7, Advisory R-8.13, Advisory R-19.2  */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t reg_value;

    /* Convert input data to hex */
    if (((DFE_FILTER_SELECT_FIR_64_TAP >= p_extend->filter_select) &&
         (DFE_FIR_INPUT_DATA_FORMAT_16_BIT_FIX_POINT == p_extend->fir_input_data_format)) ||
        (DFE_FILTER_SELECT_FIR_64_TAP < p_extend->filter_select))
    {
        if (DFE_ACCUMULATION_PROCESSING_SELECT_ACCUMULATION_PROCESSING_EXECUTED ==
            p_extend->accumulation_processing)
        {
            /* Check input value */
            if ((data.float_value >= 512.0f) || (data.float_value < (-512.0f)))
            {
                err = FSP_ERR_INVALID_ARGUMENT;
            }
            else
            {
                reg_value = (uint32_t) FLOAT_TO_S9_22(data.float_value); /* PRQA S 4395, 4434,3469  # DP_MSR_R-10.8_UC1, DP_MSR_R-10.3_UC1, Advisory D-4.9  */
            }
        }
        else
        {
            /* Check input value */
            if ((data.float_value >= 1.0f) || (data.float_value < (-1.0f)))
            {
                err = FSP_ERR_INVALID_ARGUMENT;
            }
            else
            {
                reg_value = (uint32_t) FLOAT_TO_S1_31(data.float_value); /* PRQA S 4395, 4434,3469  # DP_MSR_R-10.8_UC1, DP_MSR_R-10.3_UC1, Advisory D-4.9  */
            }
        }
    }
    else
    {
        reg_value = (uint32_t) data.integer_value;
    }

    if ((DFE_PEAK_HOLD_CIRCUIT_SELECT_ALL_EXECUTED == p_extend->peak_hold_circuit_select) &&
        (true == p_extend->ph_circuit_config.ph23_common_config.ph23_function_enable))
    {
        if (FSP_SUCCESS == err)
        {
            /* Setting DFE unit 0 */
            if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
            {
                /* Setting Comparison Offset Value of PH2 */
                p_instance_ctrl->p_regs_dfe0->DFEjCPOFST[p_extend->ph_circuit_config.ph2_control. /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         ph23_comparison_offset_value_select] = reg_value;
            }
            else
            {
                /* Setting Comparison Offset Value of PH2 */
                p_instance_ctrl->p_regs_dfe1->DFEjCPOFST[p_extend->ph_circuit_config.ph2_control. /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         ph23_comparison_offset_value_select] = reg_value;
            }
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Set PH3 Comparison Offset Value alpha Selection.
 *
 * @param[in]   p_instance_ctrl            Pointer to control block of this DFE instance
 * @param[in]   data                       PH3 Comparison Offset Value.
 * @retval      FSP_SUCCESS                Set PH3 Comparison Offset Value successfully.
 * @retval      FSP_ERR_INVALID_ARGUMENT   Input parameter invalid.
 **********************************************************************************************************************/
static fsp_err_t r_dfe_set_ph3_comparison_offset_value (dfe_instance_ctrl_t  * p_instance_ctrl,
                                                        dfe_data_format_type_t data) /* PRQA S 1505, 3673, 0759 # Advisory R-8.7, Advisory R-8.13, Advisory R-19.2  */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t reg_value;

    /* Convert input data to hex */
    if (((DFE_FILTER_SELECT_FIR_64_TAP >= p_extend->filter_select) &&
         (DFE_FIR_INPUT_DATA_FORMAT_16_BIT_FIX_POINT == p_extend->fir_input_data_format)) ||
        (DFE_FILTER_SELECT_FIR_64_TAP < p_extend->filter_select))
    {
        if (DFE_ACCUMULATION_PROCESSING_SELECT_ACCUMULATION_PROCESSING_EXECUTED ==
            p_extend->accumulation_processing)
        {
            /* Check input value */
            if ((data.float_value >= 512.0f) || (data.float_value < (-512.0f)))
            {
                err = FSP_ERR_INVALID_ARGUMENT;
            }
            else
            {
                reg_value = (uint32_t) FLOAT_TO_S9_22(data.float_value); /* PRQA S 4395, 4434,3469  # DP_MSR_R-10.8_UC1, DP_MSR_R-10.3_UC1, Advisory D-4.9  */
            }
        }
        else
        {
            /* Check input value */
            if ((data.float_value >= 1.0f) || (data.float_value < (-1.0f)))
            {
                err = FSP_ERR_INVALID_ARGUMENT;
            }
            else
            {
                reg_value = (uint32_t) FLOAT_TO_S1_31(data.float_value); /* PRQA S 4395, 4434,3469  # DP_MSR_R-10.8_UC1, DP_MSR_R-10.3_UC1, Advisory D-4.9  */
            }
        }
    }
    else
    {
        reg_value = (uint32_t) data.integer_value;
    }

    if ((DFE_PEAK_HOLD_CIRCUIT_SELECT_ALL_EXECUTED == p_extend->peak_hold_circuit_select) &&
        (true == p_extend->ph_circuit_config.ph23_common_config.ph23_function_enable))
    {
        if (FSP_SUCCESS == err)
        {
            /* Setting DFE unit 0 */
            if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
            {
                /* Setting Comparison Offset Value of PH2 */
                p_instance_ctrl->p_regs_dfe0->DFEjCPOFST[p_extend->ph_circuit_config.ph3_control. /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         ph23_comparison_offset_value_select] = reg_value;
            }
            else
            {
                /* Setting Comparison Offset Value of PH2 */
                p_instance_ctrl->p_regs_dfe1->DFEjCPOFST[p_extend->ph_circuit_config.ph3_control. /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         ph23_comparison_offset_value_select] = reg_value;
            }
        }
    }

    return err;
}

/***********************************************************************************************************************
 * Set the subtraction circuit.
 **********************************************************************************************************************/
static void r_dfe_set_sub_circuit (dfe_instance_ctrl_t * p_instance_ctrl)                                /* PRQA S 1505, 3673 */
{
    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t reg_value;

    /* Setting DFE unit 0 */
    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        /* Set the subtraction control registers */
        for (uint8_t i = 0; i < DFE_MAX_SUB_CIRCUIT; i++)
        {
            if (true == p_extend->sub_circuit[i].sub_channel_enable)
            {
                p_instance_ctrl->p_regs_dfe0->DFEjSUBCTLCH_b[i].SIEO =                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       (uint8_t) p_extend->sub_circuit[i].
                                                                       sub_output_interrupt_req;
                p_instance_ctrl->p_regs_dfe0->DFEjSUBCTLCH_b[i].SIEE =                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       (uint8_t) p_extend->sub_circuit[i].
                                                                       sub_error_interrupt_req;
                p_instance_ctrl->p_regs_dfe0->DFEjSUBCTLCH_b[i].SFMT =                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       (uint8_t) p_extend->sub_circuit[i].
                                                                       sub_result_floating_point_conversion;
                p_instance_ctrl->p_regs_dfe0->DFEjSUBCTLCH_b[i].SUBCH = p_extend->sub_circuit[i].subtrahend_channel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_instance_ctrl->p_regs_dfe0->DFEjSUBCTLCH_b[i].MINCH = p_extend->sub_circuit[i].minuend_channel;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_instance_ctrl->p_regs_dfe0->DFEjSUBCTLCH_b[i].CATAG =                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                        p_extend->sub_circuit[i].catag;

                /* Get current value of Subtraction Control Register i.*/
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjSUBCTLCH[i];                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                reg_value = ((reg_value & ~DFE_CASCADE_MASK) |
                             ((uint32_t) p_extend->sub_circuit[i].cascade_config));

                p_instance_ctrl->p_regs_dfe0->DFEjSUBCTLCH[i] = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Subtraction Channel enabled */
                p_instance_ctrl->p_regs_dfe0->DFEjSUBCTLCH_b[i].SEN = 1U;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
        }
    }
    else                                                                   /* Setting DFE unit 1 */
    {
        /* Set the subtraction control registers */
        for (uint8_t i = 0; i < DFE_MAX_SUB_CIRCUIT; i++)
        {
            if (true == p_extend->sub_circuit[i].sub_channel_enable)
            {
                p_instance_ctrl->p_regs_dfe1->DFEjSUBCTLCH_b[i].SIEO =                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       (uint8_t) p_extend->sub_circuit[i].
                                                                       sub_output_interrupt_req;
                p_instance_ctrl->p_regs_dfe1->DFEjSUBCTLCH_b[i].SIEE =                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       (uint8_t) p_extend->sub_circuit[i].
                                                                       sub_error_interrupt_req;
                p_instance_ctrl->p_regs_dfe1->DFEjSUBCTLCH_b[i].SFMT =                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       (uint8_t) p_extend->sub_circuit[i].
                                                                       sub_result_floating_point_conversion;
                p_instance_ctrl->p_regs_dfe1->DFEjSUBCTLCH_b[i].SUBCH = p_extend->sub_circuit[i].subtrahend_channel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_instance_ctrl->p_regs_dfe1->DFEjSUBCTLCH_b[i].MINCH = p_extend->sub_circuit[i].minuend_channel;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_instance_ctrl->p_regs_dfe1->DFEjSUBCTLCH_b[i].CATAG =                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                        p_extend->sub_circuit[i].catag;

                /* Get current value of Subtraction Control Register i.*/
                reg_value = p_instance_ctrl->p_regs_dfe1->DFEjSUBCTLCH[i];                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                reg_value = ((reg_value & ~DFE_CASCADE_MASK) |
                             ((uint32_t) p_extend->sub_circuit[i].cascade_config));

                p_instance_ctrl->p_regs_dfe1->DFEjSUBCTLCH[i] = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Subtraction Channel enabled */
                p_instance_ctrl->p_regs_dfe1->DFEjSUBCTLCH_b[i].SEN = 1U;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
        }
    }
}

/***********************************************************************************************************************
 * Set the capture circuit.
 **********************************************************************************************************************/
static void r_dfe_set_capture_circuit (dfe_instance_ctrl_t * p_instance_ctrl)                            /* PRQA S 1505, 3673 */
{
    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Setting DFE unit 0 */
    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        /* Capture Control Register n */
        for (uint8_t i = 0; i < DFE_MAX_CAPTURE_CIRCUIT; i++)
        {
            if (true == p_extend->capture_circuit[i].capture_channel_enable)
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCAPCTLCH_b[i].CIEE =                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       (uint8_t) p_extend->capture_circuit[i].
                                                                       capture_error_interrupt_req;
                p_instance_ctrl->p_regs_dfe0->DFEjCAPCTLCH_b[i].CAPCH = p_instance_ctrl->p_cfg->channel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_instance_ctrl->p_regs_dfe0->DFEjCAPCTLCH_b[i].CEN   = 1U;                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
        }
    }
    else                                                                                                 /* Setting DFE unit 1 */
    {
        /* Capture Control Register n */
        for (uint8_t i = 0; i < DFE_MAX_CAPTURE_CIRCUIT; i++)
        {
            if (true == p_extend->capture_circuit[i].capture_channel_enable)
            {
                p_instance_ctrl->p_regs_dfe1->DFEjCAPCTLCH_b[i].CIEE =                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       (uint8_t) p_extend->capture_circuit[i].
                                                                       capture_error_interrupt_req;
                p_instance_ctrl->p_regs_dfe1->DFEjCAPCTLCH_b[i].CAPCH = p_instance_ctrl->p_cfg->channel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                p_instance_ctrl->p_regs_dfe1->DFEjCAPCTLCH_b[i].CEN   = 1U;                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
        }
    }
}

/***********************************************************************************************************************
 * Set the trigger flag.
 **********************************************************************************************************************/
static void r_dfe_set_trigger_flag (dfe_instance_ctrl_t * p_instance_ctrl) /* PRQA S 1505, 3673 */
{
    /* Save pointer to configuration structure. */
    dfe_cfg_t const * p_cfg = (dfe_cfg_t const *) p_instance_ctrl->p_cfg;

    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Get value register */
    uint32_t reg_value;

    /* Get value of flag timer trigger */
    dfe_flag_timer_trigger_t time_trigger;

    /* Setting DFE unit 0 */
    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        /* Filter initialization flag setting */
        p_instance_ctrl->p_regs_dfe0->DFEjTRGCH_b[p_cfg->channel].FE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       (uint8_t) p_extend->trigger_config.
                                                                       filter_init_trigger.filter_trigger_source;

        if ((DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_3 ==
             p_extend->trigger_config.filter_init_trigger.filter_trigger_source) ||
            (DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_5 ==
             p_extend->trigger_config.filter_init_trigger.filter_trigger_source))
        {
            if (DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_3 ==
                p_extend->trigger_config.filter_init_trigger.filter_trigger_source)
            {
                p_instance_ctrl->p_regs_dfe0->DFEjTRGCH_b[p_cfg->channel].FT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                               (uint8_t) p_extend->trigger_config.
                                                                               filter_init_trigger.filter_timer_trigger;
            }
            else
            {
                p_instance_ctrl->p_regs_dfe0->DFEjTMTRGCH_b[p_cfg->channel].FT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                 (uint8_t) p_extend->trigger_config.
                                                                                 filter_init_trigger.
                                                                                 filter_timer_trigger;
            }

            /* Get value of Filter Initialization Flag Timer Trigger */
            time_trigger = p_extend->trigger_config.filter_init_trigger.filter_timer_trigger;

            if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
            {
                /* Get value of Filter Initialization Timer Trigger Select Register */
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjFITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                            ((uint32_t) p_extend->trigger_config.filter_init_trigger.filter_timer_trigger_select <<
                             ((uint32_t) time_trigger * 8U));
                p_instance_ctrl->p_regs_dfe0->DFEjFITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                /* Get value of Filter Initialization Timer Trigger Select Register */
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjFITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                            ((uint32_t) p_extend->trigger_config.filter_init_trigger.filter_timer_trigger_select <<
                             bit_position);

                p_instance_ctrl->p_regs_dfe0->DFEjFITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
        }

        /* Setting of Accumulation/Decimation Initialization/Disable Flag */
        p_instance_ctrl->p_regs_dfe0->DFEjTRGCH_b[p_cfg->channel].AE =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       (uint8_t) p_extend->trigger_config.
                                                                       acc_dec_init_trigger.acc_dec_init_trigger_source;
        p_instance_ctrl->p_regs_dfe0->DFEjTRGCH_b[p_cfg->channel].AFE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                        (uint8_t) p_extend->trigger_config.
                                                                        acc_dec_disable_trigger.
                                                                        acc_dec_disable_trigger_source;

        if ((DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_3 ==
             p_extend->trigger_config.acc_dec_init_trigger.acc_dec_init_trigger_source) ||
            (DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_5 ==
             p_extend->trigger_config.acc_dec_init_trigger.acc_dec_init_trigger_source))
        {
            /* Get time_trigger */
            time_trigger = p_extend->trigger_config.acc_dec_init_trigger.acc_dec_init_timer_trigger;

            if (DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_3 ==
                p_extend->trigger_config.acc_dec_init_trigger.acc_dec_init_trigger_source)
            {
                p_instance_ctrl->p_regs_dfe0->DFEjTRGCH_b[p_cfg->channel].AT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                               (uint8_t) p_extend->trigger_config.
                                                                               acc_dec_init_trigger.
                                                                               acc_dec_init_timer_trigger;

                /* Get value of Filter Initialization Timer Trigger Select Register */
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjMITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                            ((uint32_t) p_extend->trigger_config.acc_dec_init_trigger.acc_dec_init_trigger_select <<
                             ((uint32_t) time_trigger * 8U));
                p_instance_ctrl->p_regs_dfe0->DFEjMITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER ==
                    p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_trigger_source)
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjTMTRGCH_b[p_cfg->channel].AT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                     (uint8_t) p_extend->trigger_config.
                                                                                     acc_dec_disable_trigger.
                                                                                     acc_dec_disable_timer_trigger_0_to_5;

                    if (time_trigger !=
                        p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_timer_trigger_0_to_5)
                    {
                        time_trigger =
                            p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_timer_trigger_0_to_5;

                        if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
                        {
                            /* Get value of Filter Initialization Timer Trigger Select Register */
                            reg_value = p_instance_ctrl->p_regs_dfe0->DFEjMITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                            reg_value =
                                (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                ((uint32_t) p_extend->trigger_config.acc_dec_disable_trigger.
                                 acc_dec_disable_trigger_select_0_to_5 << ((uint32_t) time_trigger * 8U));
                            p_instance_ctrl->p_regs_dfe0->DFEjMITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        }
                        else
                        {
                            uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                            /* Get value of Filter Initialization Timer Trigger Select Register */
                            reg_value = p_instance_ctrl->p_regs_dfe0->DFEjMITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                            reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                                        ((uint32_t) p_extend->trigger_config.acc_dec_disable_trigger.
                                         acc_dec_disable_trigger_select_0_to_5 << bit_position);

                            p_instance_ctrl->p_regs_dfe0->DFEjMITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        }
                    }
                }
            }
            else
            {
                p_instance_ctrl->p_regs_dfe0->DFEjTMTRGCH_b[p_cfg->channel].AT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                 (uint8_t) p_extend->trigger_config.
                                                                                 acc_dec_init_trigger.
                                                                                 acc_dec_init_timer_trigger;

                if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
                {
                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe0->DFEjMITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                ((uint32_t) p_extend->trigger_config.acc_dec_init_trigger.acc_dec_init_trigger_select <<
                                 ((uint32_t) time_trigger * 8U));
                    p_instance_ctrl->p_regs_dfe0->DFEjMITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else
                {
                    uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe0->DFEjMITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                                ((uint32_t) p_extend->trigger_config.acc_dec_init_trigger.acc_dec_init_trigger_select <<
                                 bit_position);

                    p_instance_ctrl->p_regs_dfe0->DFEjMITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }

                if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER ==
                    p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_trigger_source)
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjTRGCH_b[p_cfg->channel].AT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                   (uint8_t) p_extend->trigger_config.
                                                                                   acc_dec_disable_trigger.
                                                                                   acc_dec_disable_timer_trigger_0_to_3;

                    if (time_trigger !=
                        p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_timer_trigger_0_to_3)
                    {
                        time_trigger =
                            p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_timer_trigger_0_to_3;

                        /* Get value of Filter Initialization Timer Trigger Select Register */
                        reg_value = p_instance_ctrl->p_regs_dfe0->DFEjMITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                    ((uint32_t) p_extend->trigger_config.acc_dec_disable_trigger.
                                     acc_dec_disable_trigger_select_0_to_3 << ((uint32_t) time_trigger * 8U));
                        p_instance_ctrl->p_regs_dfe0->DFEjMITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    }
                }
            }
        }
        else
        {
            if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER ==
                p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_trigger_source)
            {
                p_instance_ctrl->p_regs_dfe0->DFEjTRGCH_b[p_cfg->channel].AT =   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                               (uint8_t) p_extend->trigger_config.
                                                                               acc_dec_disable_trigger.
                                                                               acc_dec_disable_timer_trigger_0_to_3;
                p_instance_ctrl->p_regs_dfe0->DFEjTMTRGCH_b[p_cfg->channel].AT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                 (uint8_t) p_extend->trigger_config.
                                                                                 acc_dec_disable_trigger.
                                                                                 acc_dec_disable_timer_trigger_0_to_5;

                /* Setting timer trigger for Accumulation/Decimation Disable */
                time_trigger = p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_timer_trigger_0_to_3;

                /* Get value of Filter Initialization Timer Trigger Select Register */
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjMITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                            ((uint32_t) p_extend->trigger_config.acc_dec_disable_trigger.
                             acc_dec_disable_trigger_select_0_to_3 <<
                             ((uint32_t) time_trigger * 8U));
                p_instance_ctrl->p_regs_dfe0->DFEjMITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                if (time_trigger ==
                    p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_timer_trigger_0_to_5)
                {
                    time_trigger =
                        p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_timer_trigger_0_to_5;

                    /* Setting timer trigger for Accumulation/Decimation Initialization/Prohibition */
                    if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
                    {
                        /* Get value of Filter Initialization Timer Trigger Select Register */
                        reg_value = p_instance_ctrl->p_regs_dfe0->DFEjMITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                    ((uint32_t) p_extend->trigger_config.acc_dec_disable_trigger.
                                     acc_dec_disable_trigger_select_0_to_5 << ((uint32_t) time_trigger * 8U));
                        p_instance_ctrl->p_regs_dfe0->DFEjMITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    }
                    else
                    {
                        uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                        /* Get value of Filter Initialization Timer Trigger Select Register */
                        reg_value = p_instance_ctrl->p_regs_dfe0->DFEjMITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                        reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                                    ((uint32_t) p_extend->trigger_config.acc_dec_disable_trigger.
                                     acc_dec_disable_trigger_select_0_to_5 << bit_position);

                        p_instance_ctrl->p_regs_dfe0->DFEjMITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    }
                }
            }
        }

        /* Setting of Peak-Hold Initialization/End Flag */
        p_instance_ctrl->p_regs_dfe0->DFEjTRGCH_b[p_cfg->channel].PE =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       (uint8_t) p_extend->trigger_config.
                                                                       ph_init_trigger.ph_init_trigger_source;
        p_instance_ctrl->p_regs_dfe0->DFEjTRGCH_b[p_cfg->channel].PFE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                        (uint8_t) p_extend->trigger_config.
                                                                        ph_end_trigger.ph_end_trigger_source;

        if ((DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_3 ==
             p_extend->trigger_config.ph_init_trigger.ph_init_trigger_source) ||
            (DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_5 ==
             p_extend->trigger_config.ph_init_trigger.ph_init_trigger_source))
        {
            /* Get time_trigger */
            time_trigger = p_extend->trigger_config.ph_init_trigger.ph_init_timer_trigger;

            if (DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_3 ==
                p_extend->trigger_config.ph_init_trigger.ph_init_trigger_source)
            {
                p_instance_ctrl->p_regs_dfe0->DFEjTRGCH_b[p_cfg->channel].PT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                               (uint8_t) p_extend->trigger_config.
                                                                               ph_init_trigger.ph_init_timer_trigger;

                /* Get value of Filter Initialization Timer Trigger Select Register */
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjPITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                            ((uint32_t) p_extend->trigger_config.ph_init_trigger.ph_init_trigger_select <<
                             ((uint32_t) time_trigger * 8U));
                p_instance_ctrl->p_regs_dfe0->DFEjPITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER ==
                    p_extend->trigger_config.ph_end_trigger.ph_end_trigger_source)
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjTMTRGCH_b[p_cfg->channel].PT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                     (uint8_t) p_extend->trigger_config.
                                                                                     ph_end_trigger.
                                                                                     ph_end_trigger_select_0_to_5;

                    if (time_trigger != p_extend->trigger_config.ph_end_trigger.ph_end_timer_trigger_0_to_5)
                    {
                        time_trigger = p_extend->trigger_config.ph_end_trigger.ph_end_timer_trigger_0_to_5;

                        if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
                        {
                            /* Get value of Filter Initialization Timer Trigger Select Register */
                            reg_value = p_instance_ctrl->p_regs_dfe0->DFEjPITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                            reg_value =
                                (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                ((uint32_t) p_extend->trigger_config.ph_end_trigger.ph_end_trigger_select_0_to_5
                                    <<
                                 ((uint32_t) time_trigger * 8U));
                            p_instance_ctrl->p_regs_dfe0->DFEjPITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        }
                        else
                        {
                            uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                            /* Get value of Filter Initialization Timer Trigger Select Register */
                            reg_value = p_instance_ctrl->p_regs_dfe0->DFEjPITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                            reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                                        ((uint32_t) p_extend->trigger_config.ph_end_trigger.ph_end_trigger_select_0_to_5
                                         <<
                                         bit_position);

                            p_instance_ctrl->p_regs_dfe0->DFEjPITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        }
                    }
                }
            }
            else
            {
                p_instance_ctrl->p_regs_dfe0->DFEjTMTRGCH_b[p_cfg->channel].PT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                 (uint8_t) p_extend->trigger_config.
                                                                                 ph_init_trigger.ph_init_timer_trigger;

                if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
                {
                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe0->DFEjPITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                ((uint32_t) p_extend->trigger_config.ph_init_trigger.ph_init_trigger_select <<
                                 ((uint32_t) time_trigger * 8U));
                    p_instance_ctrl->p_regs_dfe0->DFEjPITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else
                {
                    uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe0->DFEjPITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                                ((uint32_t) p_extend->trigger_config.ph_init_trigger.ph_init_trigger_select <<
                                 bit_position);

                    p_instance_ctrl->p_regs_dfe0->DFEjPITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }

                if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER ==
                    p_extend->trigger_config.ph_end_trigger.ph_end_trigger_source)
                {
                    p_instance_ctrl->p_regs_dfe0->DFEjTRGCH_b[p_cfg->channel].PT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                   (uint8_t) p_extend->trigger_config.
                                                                                   ph_end_trigger.
                                                                                   ph_end_timer_trigger_0_to_3;

                    if (time_trigger != p_extend->trigger_config.ph_end_trigger.ph_end_timer_trigger_0_to_3)
                    {
                        time_trigger = p_extend->trigger_config.ph_end_trigger.ph_end_timer_trigger_0_to_3;

                        /* Get value of Filter Initialization Timer Trigger Select Register */
                        reg_value = p_instance_ctrl->p_regs_dfe0->DFEjPITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                    ((uint32_t) p_extend->trigger_config.ph_end_trigger.ph_end_trigger_select_0_to_3 <<
                                     ((uint32_t) time_trigger * 8U));
                        p_instance_ctrl->p_regs_dfe0->DFEjPITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    }
                }
            }
        }
        else
        {
            if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER == p_extend->trigger_config.ph_end_trigger.ph_end_trigger_source)
            {
                p_instance_ctrl->p_regs_dfe0->DFEjTRGCH_b[p_cfg->channel].PT =   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                               (uint8_t) p_extend->trigger_config.
                                                                               ph_end_trigger.
                                                                               ph_end_timer_trigger_0_to_3;
                p_instance_ctrl->p_regs_dfe0->DFEjTMTRGCH_b[p_cfg->channel].PT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                 (uint8_t) p_extend->trigger_config.
                                                                                 ph_end_trigger.
                                                                                 ph_end_timer_trigger_0_to_5;

                /* Peak-Hold End Timer Trigger Select */
                time_trigger = p_extend->trigger_config.ph_end_trigger.ph_end_timer_trigger_0_to_5;

                /* Peak-Hold Initialization Timer Trigger Select */
                if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
                {
                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe0->DFEjPITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                ((uint32_t) p_extend->trigger_config.ph_end_trigger.ph_end_trigger_select_0_to_5 <<
                                 ((uint32_t) time_trigger * 8U));
                    p_instance_ctrl->p_regs_dfe0->DFEjPITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else
                {
                    uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe0->DFEjPITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                                ((uint32_t) p_extend->trigger_config.ph_end_trigger.ph_end_trigger_select_0_to_5 <<
                                 bit_position);

                    p_instance_ctrl->p_regs_dfe0->DFEjPITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }

                if (time_trigger != p_extend->trigger_config.ph_end_trigger.ph_end_timer_trigger_0_to_3)
                {
                    time_trigger = p_extend->trigger_config.ph_end_trigger.ph_end_timer_trigger_0_to_3;

                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe0->DFEjPITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                ((uint32_t) p_extend->trigger_config.ph_end_trigger.ph_end_trigger_select_0_to_3 <<
                                 ((uint32_t) time_trigger * 8U));
                    p_instance_ctrl->p_regs_dfe0->DFEjPITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
            }
        }

        /*  Peak-Hold Mask-Start/End */

        p_instance_ctrl->p_regs_dfe0->DFEjTRGCH_b[p_cfg->channel].PME =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                        (uint8_t) p_extend->trigger_config.
                                                                        ph_mask_start_trigger.
                                                                        ph_mask_start_trigger_source;
        p_instance_ctrl->p_regs_dfe0->DFEjTRGCH_b[p_cfg->channel].PMFE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                         (uint8_t) p_extend->trigger_config.
                                                                         ph_mask_end_trigger.ph_mask_end_trigger_source;

        if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER ==
            p_extend->trigger_config.ph_mask_start_trigger.ph_mask_start_trigger_source)
        {
            p_instance_ctrl->p_regs_dfe0->DFEjTMTRGCH_b[p_cfg->channel].PMT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                              (uint8_t) p_extend->trigger_config.
                                                                              ph_mask_start_trigger.
                                                                              ph_mask_start_timer_trigger;

            time_trigger = p_extend->trigger_config.ph_mask_start_trigger.ph_mask_start_timer_trigger;

            /* Peak-Hold Initialization Timer Trigger Select */
            if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
            {
                /* Get value of Filter Initialization Timer Trigger Select Register */
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjPMITRG0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                            ((uint32_t) p_extend->trigger_config.ph_mask_start_trigger.ph_mask_start_trigger_select <<
                             ((uint32_t) time_trigger * 8U));
                p_instance_ctrl->p_regs_dfe0->DFEjPMITRG0 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                /* Get value of Filter Initialization Timer Trigger Select Register */
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjPMITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                            ((uint32_t) p_extend->trigger_config.ph_mask_start_trigger.ph_mask_start_trigger_select <<
                             bit_position);

                p_instance_ctrl->p_regs_dfe0->DFEjPMITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
        }
        else
        {
            if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER ==
                p_extend->trigger_config.ph_mask_end_trigger.ph_mask_end_trigger_source)
            {
                p_instance_ctrl->p_regs_dfe0->DFEjTMTRGCH_b[p_cfg->channel].PMT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                  (uint8_t) p_extend->trigger_config.
                                                                                  ph_mask_end_trigger.
                                                                                  ph_mask_end_timer_trigger;

                time_trigger = p_extend->trigger_config.ph_mask_end_trigger.ph_mask_end_timer_trigger;

                /* Peak-Hold Initialization Timer Trigger Select */
                if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
                {
                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe0->DFEjPMITRG0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                ((uint32_t) p_extend->trigger_config.ph_mask_end_trigger.ph_mask_end_trigger_select <<
                                 ((uint32_t) time_trigger * 8U));
                    p_instance_ctrl->p_regs_dfe0->DFEjPMITRG0 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else
                {
                    uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe0->DFEjPMITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                                ((uint32_t) p_extend->trigger_config.ph_mask_end_trigger.ph_mask_end_trigger_select <<
                                 bit_position);

                    p_instance_ctrl->p_regs_dfe0->DFEjPMITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
            }
        }

        for (uint8_t i = 0; i < DFE_MAX_SUB_CIRCUIT; i++)
        {
            /* Subtraction Start/End Timer Trigger */
            p_instance_ctrl->p_regs_dfe0->DFEjSUBTRGCH_b[i].SBE =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                  (uint8_t) p_extend->trigger_config.
                                                                  sub_start_end_trigger[i].ph_sub_start_trigger.
                                                                  ph_sub_start_trigger_source;
            p_instance_ctrl->p_regs_dfe0->DFEjSUBTRGCH_b[i].SBFE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                   (uint8_t) p_extend->trigger_config.
                                                                   sub_start_end_trigger[i].ph_sub_end_trigger_source;

            if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER ==
                p_extend->trigger_config.sub_start_end_trigger[i].ph_sub_start_trigger.ph_sub_start_trigger_source)
            {
                p_instance_ctrl->p_regs_dfe0->DFEjSUBTRGCH_b[i].SBT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                      (uint8_t) p_extend->trigger_config.
                                                                      sub_start_end_trigger[i].ph_sub_start_trigger.
                                                                      ph_sub_start_timer_trigger;

                uint32_t get_sub_timer = p_instance_ctrl->p_regs_dfe0->DFEjSUBTRGCH_b[i].SBT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Get value of Filter Initialization Timer Trigger Select Register */
                reg_value = p_instance_ctrl->p_regs_dfe0->DFEjSUBTRG0;                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << (get_sub_timer * 8U))) |
                            ((uint32_t) p_extend->trigger_config.sub_start_end_trigger[i].ph_sub_start_trigger.
                             ph_sub_start_trigger_select << (get_sub_timer * 8U));
                p_instance_ctrl->p_regs_dfe0->DFEjSUBTRG0 = reg_value;                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
        }

        /* Set software trigger */
        p_instance_ctrl->p_regs_dfe0->DFEjTRG_b.TRGA = (uint8_t) p_extend->trigger_config.software_trigger; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else                                                                                                    /* Setting DFE unit 1 */
    {
        /* Filter initialization flag setting */
        p_instance_ctrl->p_regs_dfe1->DFEjTRGCH_b[p_cfg->channel].FE =                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       (uint8_t) p_extend->trigger_config.
                                                                       filter_init_trigger.filter_trigger_source;

        if ((DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_3 ==
             p_extend->trigger_config.filter_init_trigger.filter_trigger_source) ||
            (DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_5 ==
             p_extend->trigger_config.filter_init_trigger.filter_trigger_source))
        {
            if (DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_3 ==
                p_extend->trigger_config.filter_init_trigger.filter_trigger_source)
            {
                p_instance_ctrl->p_regs_dfe1->DFEjTRGCH_b[p_cfg->channel].FT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                               (uint8_t) p_extend->trigger_config.
                                                                               filter_init_trigger.filter_timer_trigger;
            }
            else
            {
                p_instance_ctrl->p_regs_dfe1->DFEjTMTRGCH_b[p_cfg->channel].FT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                 (uint8_t) p_extend->trigger_config.
                                                                                 filter_init_trigger.
                                                                                 filter_timer_trigger;
            }

            /* Get value of Filter Initialization Flag Timer Trigger */
            time_trigger = p_extend->trigger_config.filter_init_trigger.filter_timer_trigger;

            if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
            {
                /* Get value of Filter Initialization Timer Trigger Select Register */
                reg_value = p_instance_ctrl->p_regs_dfe1->DFEjFITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                            ((uint32_t) p_extend->trigger_config.filter_init_trigger.filter_timer_trigger_select <<
                             ((uint32_t) time_trigger * 8U));
                p_instance_ctrl->p_regs_dfe1->DFEjFITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                /* Get value of Filter Initialization Timer Trigger Select Register */
                reg_value = p_instance_ctrl->p_regs_dfe1->DFEjFITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                            ((uint32_t) p_extend->trigger_config.filter_init_trigger.filter_timer_trigger_select <<
                             bit_position);

                p_instance_ctrl->p_regs_dfe1->DFEjFITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
        }

        /* Setting of Accumulation/Decimation Initialization/Disable Flag */
        p_instance_ctrl->p_regs_dfe1->DFEjTRGCH_b[p_cfg->channel].AE =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       (uint8_t) p_extend->trigger_config.
                                                                       acc_dec_init_trigger.acc_dec_init_trigger_source;
        p_instance_ctrl->p_regs_dfe1->DFEjTRGCH_b[p_cfg->channel].AFE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                        (uint8_t) p_extend->trigger_config.
                                                                        acc_dec_disable_trigger.
                                                                        acc_dec_disable_trigger_source;

        if ((DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_3 ==
             p_extend->trigger_config.acc_dec_init_trigger.acc_dec_init_trigger_source) ||
            (DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_5 ==
             p_extend->trigger_config.acc_dec_init_trigger.acc_dec_init_trigger_source))
        {
            /* Get time_trigger */
            time_trigger = p_extend->trigger_config.acc_dec_init_trigger.acc_dec_init_timer_trigger;

            if (DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_3 ==
                p_extend->trigger_config.acc_dec_init_trigger.acc_dec_init_trigger_source)
            {
                p_instance_ctrl->p_regs_dfe1->DFEjTRGCH_b[p_cfg->channel].AT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                               (uint8_t) p_extend->trigger_config.
                                                                               acc_dec_init_trigger.
                                                                               acc_dec_init_timer_trigger;

                /* Get value of Filter Initialization Timer Trigger Select Register */
                reg_value = p_instance_ctrl->p_regs_dfe1->DFEjMITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                            ((uint32_t) p_extend->trigger_config.acc_dec_init_trigger.acc_dec_init_trigger_select <<
                             ((uint32_t) time_trigger * 8U));
                p_instance_ctrl->p_regs_dfe1->DFEjMITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER ==
                    p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_trigger_source)
                {
                    p_instance_ctrl->p_regs_dfe1->DFEjTMTRGCH_b[p_cfg->channel].AT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                     (uint8_t) p_extend->trigger_config.
                                                                                     acc_dec_disable_trigger.
                                                                                     acc_dec_disable_timer_trigger_0_to_5;

                    if (time_trigger !=
                        p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_timer_trigger_0_to_5)
                    {
                        time_trigger =
                            p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_timer_trigger_0_to_5;

                        if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
                        {
                            /* Get value of Filter Initialization Timer Trigger Select Register */
                            reg_value = p_instance_ctrl->p_regs_dfe1->DFEjMITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                            reg_value =
                                (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                ((uint32_t) p_extend->trigger_config.acc_dec_disable_trigger.
                                 acc_dec_disable_trigger_select_0_to_5 << ((uint32_t) time_trigger * 8U));
                            p_instance_ctrl->p_regs_dfe1->DFEjMITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        }
                        else
                        {
                            uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                            /* Get value of Filter Initialization Timer Trigger Select Register */
                            reg_value = p_instance_ctrl->p_regs_dfe1->DFEjMITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                            reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                                        ((uint32_t) p_extend->trigger_config.acc_dec_disable_trigger.
                                         acc_dec_disable_trigger_select_0_to_5 << bit_position);

                            p_instance_ctrl->p_regs_dfe1->DFEjMITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        }
                    }
                }
            }
            else
            {
                p_instance_ctrl->p_regs_dfe1->DFEjTMTRGCH_b[p_cfg->channel].AT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                 (uint8_t) p_extend->trigger_config.
                                                                                 acc_dec_init_trigger.
                                                                                 acc_dec_init_timer_trigger;

                if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
                {
                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe1->DFEjMITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                ((uint32_t) p_extend->trigger_config.acc_dec_init_trigger.acc_dec_init_trigger_select <<
                                 ((uint32_t) time_trigger * 8U));
                    p_instance_ctrl->p_regs_dfe1->DFEjMITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else
                {
                    uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe1->DFEjMITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                                ((uint32_t) p_extend->trigger_config.acc_dec_init_trigger.acc_dec_init_trigger_select <<
                                 bit_position);

                    p_instance_ctrl->p_regs_dfe1->DFEjMITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }

                if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER ==
                    p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_trigger_source)
                {
                    p_instance_ctrl->p_regs_dfe1->DFEjTRGCH_b[p_cfg->channel].AT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                   (uint8_t) p_extend->trigger_config.
                                                                                   acc_dec_disable_trigger.
                                                                                   acc_dec_disable_timer_trigger_0_to_3;

                    if (time_trigger !=
                        p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_timer_trigger_0_to_3)
                    {
                        time_trigger =
                            p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_timer_trigger_0_to_3;

                        /* Get value of Filter Initialization Timer Trigger Select Register */
                        reg_value = p_instance_ctrl->p_regs_dfe1->DFEjMITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                    ((uint32_t) p_extend->trigger_config.acc_dec_disable_trigger.
                                     acc_dec_disable_trigger_select_0_to_3 << ((uint32_t) time_trigger * 8U));
                        p_instance_ctrl->p_regs_dfe1->DFEjMITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    }
                }
            }
        }
        else
        {
            if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER ==
                p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_trigger_source)
            {
                p_instance_ctrl->p_regs_dfe1->DFEjTRGCH_b[p_cfg->channel].AT =   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                               (uint8_t) p_extend->trigger_config.
                                                                               acc_dec_disable_trigger.
                                                                               acc_dec_disable_timer_trigger_0_to_3;
                p_instance_ctrl->p_regs_dfe1->DFEjTMTRGCH_b[p_cfg->channel].AT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                 (uint8_t) p_extend->trigger_config.
                                                                                 acc_dec_disable_trigger.
                                                                                 acc_dec_disable_timer_trigger_0_to_5;

                /* Setting timer trigger for Accumulation/Decimation Disable */
                time_trigger = p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_timer_trigger_0_to_3;

                /* Get value of Filter Initialization Timer Trigger Select Register */
                reg_value = p_instance_ctrl->p_regs_dfe1->DFEjMITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                            ((uint32_t) p_extend->trigger_config.acc_dec_disable_trigger.
                             acc_dec_disable_trigger_select_0_to_3 <<
                             ((uint32_t) time_trigger * 8U));
                p_instance_ctrl->p_regs_dfe1->DFEjMITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                if (time_trigger ==
                    p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_timer_trigger_0_to_5)
                {
                    time_trigger =
                        p_extend->trigger_config.acc_dec_disable_trigger.acc_dec_disable_timer_trigger_0_to_5;

                    /* Setting timer trigger for Accumulation/Decimation Initialization/Prohibition */
                    if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
                    {
                        /* Get value of Filter Initialization Timer Trigger Select Register */
                        reg_value = p_instance_ctrl->p_regs_dfe1->DFEjMITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                    ((uint32_t) p_extend->trigger_config.acc_dec_disable_trigger.
                                     acc_dec_disable_trigger_select_0_to_5 << ((uint32_t) time_trigger * 8U));
                        p_instance_ctrl->p_regs_dfe1->DFEjMITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    }
                    else
                    {
                        uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                        /* Get value of Filter Initialization Timer Trigger Select Register */
                        reg_value = p_instance_ctrl->p_regs_dfe1->DFEjMITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                        reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                                    ((uint32_t) p_extend->trigger_config.acc_dec_disable_trigger.
                                     acc_dec_disable_trigger_select_0_to_5 << bit_position);

                        p_instance_ctrl->p_regs_dfe1->DFEjMITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    }
                }
            }
        }

        /* Setting of Peak-Hold Initialization/End Flag */
        p_instance_ctrl->p_regs_dfe1->DFEjTRGCH_b[p_cfg->channel].PE =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       (uint8_t) p_extend->trigger_config.
                                                                       ph_init_trigger.ph_init_trigger_source;
        p_instance_ctrl->p_regs_dfe1->DFEjTRGCH_b[p_cfg->channel].PFE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                        (uint8_t) p_extend->trigger_config.
                                                                        ph_end_trigger.ph_end_trigger_source;

        if ((DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_3 ==
             p_extend->trigger_config.ph_init_trigger.ph_init_trigger_source) ||
            (DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_5 ==
             p_extend->trigger_config.ph_init_trigger.ph_init_trigger_source))
        {
            /* Get time_trigger */
            time_trigger = p_extend->trigger_config.ph_init_trigger.ph_init_timer_trigger;

            if (DFE_INIT_FLAG_TRIGGER_GENERATED_BY_TIMER_0_TIMER_3 ==
                p_extend->trigger_config.ph_init_trigger.ph_init_trigger_source)
            {
                p_instance_ctrl->p_regs_dfe1->DFEjTRGCH_b[p_cfg->channel].PT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                               (uint8_t) p_extend->trigger_config.
                                                                               ph_init_trigger.ph_init_timer_trigger;

                /* Get value of Filter Initialization Timer Trigger Select Register */
                reg_value = p_instance_ctrl->p_regs_dfe1->DFEjPITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                            ((uint32_t) p_extend->trigger_config.ph_init_trigger.ph_init_trigger_select <<
                             ((uint32_t) time_trigger * 8U));
                p_instance_ctrl->p_regs_dfe1->DFEjPITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER ==
                    p_extend->trigger_config.ph_end_trigger.ph_end_trigger_source)
                {
                    p_instance_ctrl->p_regs_dfe1->DFEjTMTRGCH_b[p_cfg->channel].PT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                     (uint8_t) p_extend->trigger_config.
                                                                                     ph_end_trigger.
                                                                                     ph_end_trigger_select_0_to_5;

                    if (time_trigger != p_extend->trigger_config.ph_end_trigger.ph_end_timer_trigger_0_to_5)
                    {
                        time_trigger = p_extend->trigger_config.ph_end_trigger.ph_end_timer_trigger_0_to_5;

                        if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
                        {
                            /* Get value of Filter Initialization Timer Trigger Select Register */
                            reg_value = p_instance_ctrl->p_regs_dfe1->DFEjPITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                            reg_value =
                                (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                ((uint32_t) p_extend->trigger_config.ph_end_trigger.ph_end_trigger_select_0_to_5
                                    <<
                                 ((uint32_t) time_trigger * 8U));
                            p_instance_ctrl->p_regs_dfe1->DFEjPITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        }
                        else
                        {
                            uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                            /* Get value of Filter Initialization Timer Trigger Select Register */
                            reg_value = p_instance_ctrl->p_regs_dfe1->DFEjPITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                            reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                                        ((uint32_t) p_extend->trigger_config.ph_end_trigger.ph_end_trigger_select_0_to_5
                                         <<
                                         bit_position);

                            p_instance_ctrl->p_regs_dfe1->DFEjPITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                        }
                    }
                }
            }
            else
            {
                p_instance_ctrl->p_regs_dfe1->DFEjTMTRGCH_b[p_cfg->channel].PT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                 (uint8_t) p_extend->trigger_config.
                                                                                 ph_init_trigger.ph_init_timer_trigger;

                if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
                {
                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe1->DFEjPITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                ((uint32_t) p_extend->trigger_config.ph_init_trigger.ph_init_trigger_select <<
                                 ((uint32_t) time_trigger * 8U));
                    p_instance_ctrl->p_regs_dfe1->DFEjPITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else
                {
                    uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe1->DFEjPITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                                ((uint32_t) p_extend->trigger_config.ph_init_trigger.ph_init_trigger_select <<
                                 bit_position);

                    p_instance_ctrl->p_regs_dfe1->DFEjPITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }

                if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER ==
                    p_extend->trigger_config.ph_end_trigger.ph_end_trigger_source)
                {
                    p_instance_ctrl->p_regs_dfe1->DFEjTRGCH_b[p_cfg->channel].PT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                   (uint8_t) p_extend->trigger_config.
                                                                                   ph_end_trigger.
                                                                                   ph_end_timer_trigger_0_to_3;

                    time_trigger = p_extend->trigger_config.ph_end_trigger.ph_end_timer_trigger_0_to_3;

                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe1->DFEjPITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                ((uint32_t) p_extend->trigger_config.ph_end_trigger.ph_end_trigger_select_0_to_3 <<
                                 ((uint32_t) time_trigger * 8U));
                    p_instance_ctrl->p_regs_dfe1->DFEjPITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
            }
        }
        else
        {
            if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER == p_extend->trigger_config.ph_end_trigger.ph_end_trigger_source)
            {
                p_instance_ctrl->p_regs_dfe1->DFEjTRGCH_b[p_cfg->channel].PT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                               (uint8_t) p_extend->trigger_config.
                                                                               ph_end_trigger.
                                                                               ph_end_trigger_select_0_to_3;

                p_instance_ctrl->p_regs_dfe1->DFEjTMTRGCH_b[p_cfg->channel].PT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                 (uint8_t) p_extend->trigger_config.
                                                                                 ph_end_trigger.
                                                                                 ph_end_trigger_select_0_to_5;

                /* Peak-Hold End Timer Trigger Select */
                time_trigger = p_extend->trigger_config.ph_end_trigger.ph_end_timer_trigger_0_to_5;

                /* Peak-Hold Initialization Timer Trigger Select */
                if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
                {
                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe1->DFEjPITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                ((uint32_t) p_extend->trigger_config.ph_end_trigger.ph_end_trigger_select_0_to_5 <<
                                 ((uint32_t) time_trigger * 8U));
                    p_instance_ctrl->p_regs_dfe1->DFEjPITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else
                {
                    uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe1->DFEjPITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                                ((uint32_t) p_extend->trigger_config.ph_end_trigger.ph_end_trigger_select_0_to_5 <<
                                 bit_position);

                    p_instance_ctrl->p_regs_dfe1->DFEjPITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }

                if (time_trigger != p_extend->trigger_config.ph_end_trigger.ph_end_timer_trigger_0_to_3)
                {
                    time_trigger = p_extend->trigger_config.ph_end_trigger.ph_end_timer_trigger_0_to_3;

                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe1->DFEjPITRG; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                ((uint32_t) p_extend->trigger_config.ph_end_trigger.ph_end_trigger_select_0_to_5 <<
                                 ((uint32_t) time_trigger * 8U));
                    p_instance_ctrl->p_regs_dfe1->DFEjPITRG = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
            }
        }

        /*  Peak-Hold Mask-Start/End */

        p_instance_ctrl->p_regs_dfe1->DFEjTRGCH_b[p_cfg->channel].PME =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                        (uint8_t) p_extend->trigger_config.
                                                                        ph_mask_start_trigger.
                                                                        ph_mask_start_trigger_source;
        p_instance_ctrl->p_regs_dfe1->DFEjTRGCH_b[p_cfg->channel].PMFE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                         (uint8_t) p_extend->trigger_config.
                                                                         ph_mask_end_trigger.ph_mask_end_trigger_source;

        if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER ==
            p_extend->trigger_config.ph_mask_start_trigger.ph_mask_start_trigger_source)
        {
            p_instance_ctrl->p_regs_dfe1->DFEjTMTRGCH_b[p_cfg->channel].PMT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                              (uint8_t) p_extend->trigger_config.
                                                                              ph_mask_start_trigger.
                                                                              ph_mask_start_timer_trigger;

            time_trigger = p_extend->trigger_config.ph_mask_start_trigger.ph_mask_start_timer_trigger;

            /* Peak-Hold Initialization Timer Trigger Select */
            if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
            {
                /* Get value of Filter Initialization Timer Trigger Select Register */
                reg_value = p_instance_ctrl->p_regs_dfe1->DFEjPMITRG0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                            ((uint32_t) p_extend->trigger_config.ph_mask_start_trigger.ph_mask_start_trigger_select <<
                             ((uint32_t) time_trigger * 8U));
                p_instance_ctrl->p_regs_dfe1->DFEjPMITRG0 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                /* Get value of Filter Initialization Timer Trigger Select Register */
                reg_value = p_instance_ctrl->p_regs_dfe1->DFEjPMITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                            ((uint32_t) p_extend->trigger_config.ph_mask_start_trigger.ph_mask_start_trigger_select <<
                             bit_position);

                p_instance_ctrl->p_regs_dfe1->DFEjPMITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
        }
        else
        {
            if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER ==
                p_extend->trigger_config.ph_mask_end_trigger.ph_mask_end_trigger_source)
            {
                p_instance_ctrl->p_regs_dfe1->DFEjTMTRGCH_b[p_cfg->channel].PMT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                  (uint8_t) p_extend->trigger_config.
                                                                                  ph_mask_end_trigger.
                                                                                  ph_mask_end_timer_trigger;

                time_trigger = p_extend->trigger_config.ph_mask_end_trigger.ph_mask_end_timer_trigger;

                /* Peak-Hold Initialization Timer Trigger Select */
                if (DFE_FLAG_TIMER_TRIGGER_3 >= time_trigger)
                {
                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe1->DFEjPMITRG0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << ((uint32_t) time_trigger * 8U))) |
                                ((uint32_t) p_extend->trigger_config.ph_mask_end_trigger.ph_mask_end_trigger_select <<
                                 ((uint32_t) time_trigger * 8U));
                    p_instance_ctrl->p_regs_dfe1->DFEjPMITRG0 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
                else
                {
                    uint8_t bit_position = (DFE_FLAG_TIMER_TRIGGER_4 == time_trigger) ? 0U : 8U;

                    /* Get value of Filter Initialization Timer Trigger Select Register */
                    reg_value = p_instance_ctrl->p_regs_dfe1->DFEjPMITRG1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                    reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << bit_position)) |
                                ((uint32_t) p_extend->trigger_config.ph_mask_end_trigger.ph_mask_end_trigger_select <<
                                 bit_position);

                    p_instance_ctrl->p_regs_dfe1->DFEjPMITRG1 = reg_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                }
            }
        }

        for (uint8_t i = 0; i < DFE_MAX_SUB_CIRCUIT; i++)
        {
            /* Subtraction Start/End Timer Trigger */
            p_instance_ctrl->p_regs_dfe1->DFEjSUBTRGCH_b[i].SBE =  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                  (uint8_t) p_extend->trigger_config.
                                                                  sub_start_end_trigger[i].ph_sub_start_trigger.
                                                                  ph_sub_start_trigger_source;
            p_instance_ctrl->p_regs_dfe1->DFEjSUBTRGCH_b[i].SBFE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                   (uint8_t) p_extend->trigger_config.
                                                                   sub_start_end_trigger[i].ph_sub_end_trigger_source;

            if (DFE_FLAG_TRIGGER_GENERATED_BY_A_TIMER ==
                p_extend->trigger_config.sub_start_end_trigger[i].ph_sub_start_trigger.ph_sub_start_trigger_source)
            {
                p_instance_ctrl->p_regs_dfe1->DFEjSUBTRGCH_b[i].SBT = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                      (uint8_t) p_extend->trigger_config.
                                                                      sub_start_end_trigger[i].ph_sub_start_trigger.
                                                                      ph_sub_start_timer_trigger;

                uint32_t get_sub_timer = p_instance_ctrl->p_regs_dfe1->DFEjSUBTRGCH_b[i].SBT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

                /* Get value of Filter Initialization Timer Trigger Select Register */
                reg_value = p_instance_ctrl->p_regs_dfe1->DFEjSUBTRG0;                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                reg_value = (reg_value & ~(DFE_TRIGGER_SELECT_FIELD_MASK << (get_sub_timer * 8U))) |
                            ((uint32_t) p_extend->trigger_config.sub_start_end_trigger[i].ph_sub_start_trigger.
                             ph_sub_start_trigger_select << (get_sub_timer * 8U));
                p_instance_ctrl->p_regs_dfe1->DFEjSUBTRG0 = reg_value;                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
        }

        /* Set software trigger */
        p_instance_ctrl->p_regs_dfe1->DFEjTRG_b.TRGA = (uint8_t) p_extend->trigger_config.software_trigger; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/***********************************************************************************************************************
 * set the buffers
 **********************************************************************************************************************/
static void r_dfe_set_buffer (dfe_instance_ctrl_t * p_instance_ctrl)                                     /* PRQA S 1505, 3673 */
{
    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Setting the buffer A */
    if (true == p_extend->buffer_config.buffer_a_setting.buffer_a_common.buffer_a_enable)
    {
        p_instance_ctrl->p_regs_fifo->DFBFACCTL_b.AIEO = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         (uint8_t) p_extend->buffer_config.buffer_a_setting.
                                                         buffer_a_common.buffer_a_output_data_int_req;
        p_instance_ctrl->p_regs_fifo->DFBFACCTL_b.AIEE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         (uint8_t) p_extend->buffer_config.buffer_a_setting.
                                                         buffer_a_common.buffer_a_error_data_int_req;
        p_instance_ctrl->p_regs_fifo->DFBFACCTL_b.AUNE = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         (uint8_t) p_extend->buffer_config.buffer_a_setting.
                                                         buffer_a_common.buffer_a_data_update_flag_enable;

        for (uint8_t i = 0; i < DFE_MAX_BUFFER_A; i++)
        {
            p_instance_ctrl->p_regs_fifo->DFBFACTLCH_b[i].CHEN =                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                 (uint32_t) p_extend->buffer_config.buffer_a_setting.
                                                                 buffer_a_channel_n_enable[i];
            p_instance_ctrl->p_regs_fifo->DFBFACTLCH_b[i].ADSL  = p_instance_ctrl->p_cfg->unit;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_regs_fifo->DFBFACTLCH_b[i].BFACH = p_instance_ctrl->p_cfg->channel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* Enbale buffer A */
        p_instance_ctrl->p_regs_fifo->DFBFACCTL_b.AEN = 1U;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Clear buffer A */
        p_instance_ctrl->p_regs_fifo->DFBFACLR_b.CLRA = 0U;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Setting the buffer B */
    if (true == p_extend->buffer_config.buffer_b_setting.buffer_b_enable)
    {
        p_instance_ctrl->p_regs_fifo->DFBFBCTL_b.BIEO =                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                        (uint8_t) p_extend->buffer_config.buffer_b_setting.
                                                        buffer_b_output_data_int_req;
        p_instance_ctrl->p_regs_fifo->DFBFBCTL_b.BIEE =                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                        (uint8_t) p_extend->buffer_config.buffer_b_setting.
                                                        buffer_b_error_data_int_req;
        p_instance_ctrl->p_regs_fifo->DFBFBCTL_b.BDSL  = p_instance_ctrl->p_cfg->unit;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_regs_fifo->DFBFBCTL_b.BFBCH = p_instance_ctrl->p_cfg->channel; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Enbale buffer B */
        p_instance_ctrl->p_regs_fifo->DFBFBCTL_b.BEN = 1U;                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Clear buffer B */
        p_instance_ctrl->p_regs_fifo->DFBFBCLR_b.CLRB = 0U;                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/***********************************************************************************************************************
 * set control register A
 **********************************************************************************************************************/
static void r_dfe_set_control_register_A (dfe_instance_ctrl_t * p_instance_ctrl)                         /* PRQA S 1505, 3673 */
{
    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t reg_value;

    /* Setting DFE unit 0 */
    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        p_instance_ctrl->p_regs_dfe0->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].AIME = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                           (uint8_t) p_extend->
                                                                                           automatic_init_enable;

        if (DFE_PEAK_HOLD_CIRCUIT_SELECT_ALL_EXECUTED ==
            (dfe_peak_hold_circuit_select_t) p_instance_ctrl->p_regs_dfe0->DFEjCTLBCH_b[p_instance_ctrl->p_cfg->channel] /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
            .PRCSB)
        {
            p_instance_ctrl->p_regs_dfe0->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].CNSLE =                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                (uint8_t) p_extend->
                                                                                                cnsl_enable;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].CNSL =                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               condition_match_interrupt_01_function_select;
            p_instance_ctrl->p_regs_dfe0->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].IEP =                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                              (uint8_t) p_extend->
                                                                                              ph_end_interrupt_req;
        }

        p_instance_ctrl->p_regs_dfe0->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].IEO =                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                          (uint8_t) p_extend->
                                                                                          output_data_interrupt_data_req;
        p_instance_ctrl->p_regs_dfe0->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].IEC =                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                          (uint8_t) p_extend->
                                                                                          condition_match_interrupt_req;
        p_instance_ctrl->p_regs_dfe0->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].IEE =                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                          (uint8_t) p_extend->
                                                                                          error_interrupt_req;
        p_instance_ctrl->p_regs_dfe0->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].FMT =                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                          (uint8_t) p_extend->
                                                                                          fir_input_data_format;
        p_instance_ctrl->p_regs_dfe0->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].IEF =                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                          (uint8_t) p_extend->
                                                                                          filter_processing_interrupt_req;
        p_instance_ctrl->p_regs_dfe0->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].CMD =                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                          (uint8_t) p_extend->
                                                                                          filter_select;
        p_instance_ctrl->p_regs_dfe0->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].TAG   = p_extend->tag;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_regs_dfe0->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].CATAG = p_extend->catag; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Get current value of DFEjCTLACHn register */
        reg_value = p_instance_ctrl->p_regs_dfe0->DFEjCTLACH[p_instance_ctrl->p_cfg->channel];               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        reg_value = ((reg_value & ~DFE_CASCADE_MASK) | ((uint32_t) p_extend->cascade_config));

        p_instance_ctrl->p_regs_dfe0->DFEjCTLACH[p_instance_ctrl->p_cfg->channel] = reg_value;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else                                                                                                     /* Setting DFE unit 1 */
    {
        p_instance_ctrl->p_regs_dfe1->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].AIME =                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                           (uint8_t) p_extend->
                                                                                           automatic_init_enable;

        if (DFE_PEAK_HOLD_CIRCUIT_SELECT_ALL_EXECUTED ==
            (dfe_peak_hold_circuit_select_t) p_instance_ctrl->p_regs_dfe1->DFEjCTLBCH_b[p_instance_ctrl->p_cfg->channel] /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
            .PRCSB)
        {
            p_instance_ctrl->p_regs_dfe1->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].CNSLE =                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                (uint8_t) p_extend->
                                                                                                cnsl_enable;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].CNSL =                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                               (uint8_t) p_extend->
                                                                                               condition_match_interrupt_01_function_select;
            p_instance_ctrl->p_regs_dfe1->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].IEP =                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                              (uint8_t) p_extend->
                                                                                              ph_end_interrupt_req;
        }

        p_instance_ctrl->p_regs_dfe1->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].IEO =                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                          (uint8_t) p_extend->
                                                                                          output_data_interrupt_data_req;
        p_instance_ctrl->p_regs_dfe1->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].IEC =                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                          (uint8_t) p_extend->
                                                                                          condition_match_interrupt_req;
        p_instance_ctrl->p_regs_dfe1->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].IEE =                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                          (uint8_t) p_extend->
                                                                                          error_interrupt_req;
        p_instance_ctrl->p_regs_dfe1->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].FMT =                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                          (uint8_t) p_extend->
                                                                                          fir_input_data_format;
        p_instance_ctrl->p_regs_dfe1->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].IEF =                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                          (uint8_t) p_extend->
                                                                                          filter_processing_interrupt_req;
        p_instance_ctrl->p_regs_dfe1->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].CMD =                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                          (uint8_t) p_extend->
                                                                                          filter_select;
        p_instance_ctrl->p_regs_dfe1->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].TAG   = p_extend->tag;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_regs_dfe1->DFEjCTLACH_b[p_instance_ctrl->p_cfg->channel].CATAG = p_extend->catag; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Get current value of DFEjCTLACHn register */
        reg_value = p_instance_ctrl->p_regs_dfe1->DFEjCTLACH[p_instance_ctrl->p_cfg->channel];               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        reg_value = ((reg_value & ~DFE_CASCADE_MASK) | ((uint32_t) p_extend->cascade_config));

        p_instance_ctrl->p_regs_dfe1->DFEjCTLACH[p_instance_ctrl->p_cfg->channel] = reg_value;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/***********************************************************************************************************************
 * Enable interrupts
 **********************************************************************************************************************/
static void r_dfe_init_interrupt (dfe_instance_ctrl_t * p_instance_ctrl) /* PRQA S 1505, 3673 */
{
    dfe_cfg_t const * p_cfg = (dfe_cfg_t const *) p_instance_ctrl->p_cfg;

    /* Enable the output data interrupt */
    if ((FSP_INVALID_VECTOR != p_cfg->output_data_condition_match_0_interrupt.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->output_data_condition_match_0_interrupt.irq_number)) /* PRQA S 4332 EOF # Advisory R-10.5 */
    {
        /* Enable Interrupts. */
        R_BSP_IrqCfgEnable(p_cfg->output_data_condition_match_0_interrupt.irq_number,
                           p_cfg->output_data_condition_match_0_interrupt.irq_priority_level,
                           p_instance_ctrl);
    }

    /* Enable the error interrupt dfe unit */
    if ((FSP_INVALID_VECTOR != p_cfg->error_interrupt_dfe_unit.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->error_interrupt_dfe_unit.irq_number))
    {
        /* Enable Interrupts. */
        R_BSP_IrqCfgEnable(p_cfg->error_interrupt_dfe_unit.irq_number,
                           p_cfg->error_interrupt_dfe_unit.irq_priority_level,
                           p_instance_ctrl);
    }

    /* Enable the condition match interrupt 1 */
    if ((FSP_INVALID_VECTOR != p_cfg->condition_match_interrupt_1.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->condition_match_interrupt_1.irq_number))
    {
        /* Enable Interrupts. */
        R_BSP_IrqCfgEnable(p_cfg->condition_match_interrupt_1.irq_number,
                           p_cfg->condition_match_interrupt_1.irq_priority_level,
                           p_instance_ctrl);
    }

    /* Enable subtraction data interrupt 0 */
    if ((FSP_INVALID_VECTOR != p_cfg->sub_data_interrupt_0.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->sub_data_interrupt_0.irq_number))
    {
        /* Enable Interrupts. */
        R_BSP_IrqCfgEnable(p_cfg->sub_data_interrupt_0.irq_number,
                           p_cfg->sub_data_interrupt_0.irq_priority_level,
                           p_instance_ctrl);
    }

    /* Enable subtraction data interrupt 1 */
    if ((FSP_INVALID_VECTOR != p_cfg->sub_data_interrupt_1.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->sub_data_interrupt_1.irq_number))
    {
        /* Enable Interrupts. */
        R_BSP_IrqCfgEnable(p_cfg->sub_data_interrupt_1.irq_number,
                           p_cfg->sub_data_interrupt_1.irq_priority_level,
                           p_instance_ctrl);
    }

    /* Enable subtraction data interrupt 2 */
    if ((FSP_INVALID_VECTOR != p_cfg->sub_data_interrupt_2.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->sub_data_interrupt_2.irq_number))
    {
        /* Enable Interrupts. */
        R_BSP_IrqCfgEnable(p_cfg->sub_data_interrupt_2.irq_number,
                           p_cfg->sub_data_interrupt_2.irq_priority_level,
                           p_instance_ctrl);
    }

    /* Enable the filter processing end interrupt request */
    if ((FSP_INVALID_VECTOR != p_cfg->filter_processing_end_interrupt.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->filter_processing_end_interrupt.irq_number))
    {
        /* Enable Interrupts. */
        R_BSP_IrqCfgEnable(p_cfg->filter_processing_end_interrupt.irq_number,
                           p_cfg->filter_processing_end_interrupt.irq_priority_level,
                           p_instance_ctrl);
    }

    /* Enable subtraction data interrupt 1 */
    if ((FSP_INVALID_VECTOR != p_cfg->buffer_a_capture_finished_interrupt.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->buffer_a_capture_finished_interrupt.irq_number))
    {
        /* Enable Interrupts. */
        R_BSP_IrqCfgEnable(p_cfg->buffer_a_capture_finished_interrupt.irq_number,
                           p_cfg->buffer_a_capture_finished_interrupt.irq_priority_level,
                           p_instance_ctrl);
    }

    /* Enable subtraction data interrupt 2 */
    if ((FSP_INVALID_VECTOR != p_cfg->buffer_b_capture_finished_interrupt.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->buffer_b_capture_finished_interrupt.irq_number))
    {
        /* Enable Interrupts. */
        R_BSP_IrqCfgEnable(p_cfg->buffer_b_capture_finished_interrupt.irq_number,
                           p_cfg->buffer_b_capture_finished_interrupt.irq_priority_level,
                           p_instance_ctrl);
    }

    /* Enable the filter processing end interrupt request */
    if ((FSP_INVALID_VECTOR != p_cfg->error_interrupt_dfe_fifo.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->error_interrupt_dfe_fifo.irq_number))
    {
        /* Enable Interrupts. */
        R_BSP_IrqCfgEnable(p_cfg->error_interrupt_dfe_fifo.irq_number,
                           p_cfg->error_interrupt_dfe_fifo.irq_priority_level,
                           p_instance_ctrl);
    }
}

/***********************************************************************************************************************
 * Disable interrupts
 **********************************************************************************************************************/
static void r_dfe_disable_interrupt (dfe_instance_ctrl_t * p_instance_ctrl) /* PRQA S 1505, 3673 */
{
    dfe_cfg_t const * p_cfg = (dfe_cfg_t const *) p_instance_ctrl->p_cfg;

    /* Disable the output data interrupt */
    if ((FSP_INVALID_VECTOR != p_cfg->output_data_condition_match_0_interrupt.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->output_data_condition_match_0_interrupt.irq_number))
    {
        /* Disable Interrupts. */
        R_BSP_IrqDisable(p_cfg->output_data_condition_match_0_interrupt.irq_number);
    }

    /* Disable the error interrupt dfe unit */
    if ((FSP_INVALID_VECTOR != p_cfg->error_interrupt_dfe_unit.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->error_interrupt_dfe_unit.irq_number))
    {
        /* Disable Interrupts. */
        R_BSP_IrqDisable(p_cfg->error_interrupt_dfe_unit.irq_number);
    }

    /* Disable the condition match interrupt 1 */
    if ((FSP_INVALID_VECTOR != p_cfg->condition_match_interrupt_1.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->condition_match_interrupt_1.irq_number))
    {
        /* Disable Interrupts. */
        R_BSP_IrqDisable(p_cfg->condition_match_interrupt_1.irq_number);
    }

    /* Disable subtraction data interrupt 0 */
    if ((FSP_INVALID_VECTOR != p_cfg->sub_data_interrupt_0.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->sub_data_interrupt_0.irq_number))
    {
        /* Disable Interrupts. */
        R_BSP_IrqDisable(p_cfg->sub_data_interrupt_0.irq_number);
    }

    /* Disable subtraction data interrupt 1 */
    if ((FSP_INVALID_VECTOR != p_cfg->sub_data_interrupt_1.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->sub_data_interrupt_1.irq_number))
    {
        /* Disable Interrupts. */
        R_BSP_IrqDisable(p_cfg->sub_data_interrupt_1.irq_number);
    }

    /* Disable subtraction data interrupt 2 */
    if ((FSP_INVALID_VECTOR != p_cfg->sub_data_interrupt_2.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->sub_data_interrupt_2.irq_number))
    {
        /* Disable Interrupts. */
        R_BSP_IrqDisable(p_cfg->sub_data_interrupt_2.irq_number);
    }

    /* Disable the filter processing end interrupt request */
    if ((FSP_INVALID_VECTOR != p_cfg->filter_processing_end_interrupt.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->filter_processing_end_interrupt.irq_number))
    {
        /* Disable Interrupts. */
        R_BSP_IrqDisable(p_cfg->filter_processing_end_interrupt.irq_number);
    }

    /* Disable subtraction data interrupt 1 */
    if ((FSP_INVALID_VECTOR != p_cfg->buffer_a_capture_finished_interrupt.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->buffer_a_capture_finished_interrupt.irq_number))
    {
        /* Disable Interrupts. */
        R_BSP_IrqDisable(p_cfg->buffer_a_capture_finished_interrupt.irq_number);
    }

    /* Disable subtraction data interrupt 2 */
    if ((FSP_INVALID_VECTOR != p_cfg->buffer_b_capture_finished_interrupt.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->buffer_b_capture_finished_interrupt.irq_number))
    {
        /* Disable Interrupts. */
        R_BSP_IrqDisable(p_cfg->buffer_b_capture_finished_interrupt.irq_number);
    }

    /* Disable the filter processing end interrupt request */
    if ((FSP_INVALID_VECTOR != p_cfg->error_interrupt_dfe_fifo.irq_number) &&
        ((IRQn_Type) 0 <= p_cfg->error_interrupt_dfe_fifo.irq_number))
    {
        /* Disable Interrupts. */
        R_BSP_IrqDisable(p_cfg->error_interrupt_dfe_fifo.irq_number);
    }
}

/***********************************************************************************************************************
 * clear flag of condition match interrupts
 **********************************************************************************************************************/
static void r_dfe_clear_flag_condition_match_interrupt (dfe_instance_ctrl_t * p_instance_ctrl) /* PRQA S 1505, 3673 */
{
    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        switch (p_instance_ctrl->p_cfg->channel)
        {
            case DFE_CHANNEL_0:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH0_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_1:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH1_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_2:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH2_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_3:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH3_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_4:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH4_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_5:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH5_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_6:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH6_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_7:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH7_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_8:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH8_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_9:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH9_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_10:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH10_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_11:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH11_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_12:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH12_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_13:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH13_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_14:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH14_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_15:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH15_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            default:
            {
                /* Do Nothing */
                break;
            }
        }
    }
    else
    {
        switch (p_instance_ctrl->p_cfg->channel)
        {
            case DFE_CHANNEL_0:
            {
                p_instance_ctrl->p_regs_dfe1->DFEjCLRSTCH0_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_1:
            {
                p_instance_ctrl->p_regs_dfe1->DFEjCLRSTCH1_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_2:
            {
                p_instance_ctrl->p_regs_dfe1->DFEjCLRSTCH2_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_3:
            {
                p_instance_ctrl->p_regs_dfe1->DFEjCLRSTCH3_b.CLRCND = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            default:
            {
                /* Do Nothing */
                break;
            }
        }
    }
}

/***********************************************************************************************************************
 * clear Peak-Hold end bit
 **********************************************************************************************************************/
static void r_dfe_clear_flag_peak_hold_end (dfe_instance_ctrl_t * p_instance_ctrl) /* PRQA S 1505, 3673 */
{
    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        switch (p_instance_ctrl->p_cfg->channel)
        {
            case DFE_CHANNEL_0:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH0_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_1:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH1_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_2:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH2_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_3:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH3_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_4:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH4_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_5:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH5_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_6:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH6_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_7:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH7_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_8:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH8_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_9:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH9_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_10:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH10_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_11:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH11_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_12:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH12_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_13:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH13_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_14:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH14_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_15:
            {
                p_instance_ctrl->p_regs_dfe0->DFEjCLRSTCH15_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            default:
            {
                /* Do Nothing */
                break;
            }
        }
    }
    else
    {
        switch (p_instance_ctrl->p_cfg->channel)
        {
            case DFE_CHANNEL_0:
            {
                p_instance_ctrl->p_regs_dfe1->DFEjCLRSTCH0_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_1:
            {
                p_instance_ctrl->p_regs_dfe1->DFEjCLRSTCH1_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_2:
            {
                p_instance_ctrl->p_regs_dfe1->DFEjCLRSTCH2_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            case DFE_CHANNEL_3:
            {
                p_instance_ctrl->p_regs_dfe1->DFEjCLRSTCH3_b.CLRPHE = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                break;
            }

            default:
            {
                /* Do Nothing */
                break;
            }
        }
    }
}

/***********************************************************************************************************************
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to DFE instance control block.
 * @param[in]     event      Event code.
 **********************************************************************************************************************/
static void dfe_call_callback (dfe_instance_ctrl_t * p_ctrl, dfe_event_t event) /* PRQA S 1505, 3673 */
{
    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) p_ctrl;     /* PRQA S 3678 # Advisory R-8.13 */

    /* Setup parameters for the user-supplied callback function. */
    dfe_callback_args_t callback_args;

    /* Store callback arguments in non-secure memory and can be accessed by a non-secure callback function. */
    dfe_callback_args_t * p_args = p_instance_ctrl->p_callback_memory;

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

    p_args->event     = event;
    p_args->p_context = p_instance_ctrl->p_context;

    /* If the project is not Trustzone Secure, no need to change security state in order to call the callback. */
    p_instance_ctrl->p_callback(p_args);

    if (NULL != p_instance_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_instance_ctrl->p_callback_memory = callback_args;
    }
}

/* PRQA S 1503 ++ # DP_MSR_R-2.1_UC1 */

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void dfe_output_data_condition_match_0_isr (void)
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Return active interrupt vector number value. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it does not fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) R_FSP_IsrContextGet(irq);            /* PRQA S 0316 # Advisory R-11.5 */

    /* Save pointer to extended configuration structure. */
    dfe_extended_cfg_t const * p_extend = (dfe_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    dfe_event_t event;

    /* Check type interrupt */
    if (DFE_UNIT_0 == p_instance_ctrl->p_cfg->unit)
    {
        if (1U == p_instance_ctrl->p_regs_dfe0->DFEjSTCH_b[p_instance_ctrl->p_cfg->channel].DOEN) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            event = DFE_EVENT_OUTPUT_DATA;
        }
        else
        {
            /* Clear flag related condition match interrupt 0 */
            if (DFE_CONDITION_MATCH_INTTERRUPT_01_CND0_COMPARISON_MATCH_INTERRUPT ==
                p_extend->condition_match_interrupt_01_function_select)
            {
                event = DFE_EVENT_CONDITION_MATCH_0;

                r_dfe_clear_flag_condition_match_interrupt(p_instance_ctrl);
            }
            else
            {
                event = DFE_EVENT_CONDITION_MATCH_0;

                r_dfe_clear_flag_peak_hold_end(p_instance_ctrl);
            }
        }
    }
    else
    {
        if (1U == p_instance_ctrl->p_regs_dfe1->DFEjSTCH_b[p_instance_ctrl->p_cfg->channel].DOEN) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            event = DFE_EVENT_OUTPUT_DATA;
        }
        else
        {
            /* Clear flag related condition match interrupt 0 */
            if (DFE_CONDITION_MATCH_INTTERRUPT_01_CND0_COMPARISON_MATCH_INTERRUPT ==
                p_extend->condition_match_interrupt_01_function_select)
            {
                event = DFE_EVENT_CONDITION_MATCH_0;

                r_dfe_clear_flag_condition_match_interrupt(p_instance_ctrl);
            }
            else
            {
                event = DFE_EVENT_CONDITION_MATCH_0;

                r_dfe_clear_flag_peak_hold_end(p_instance_ctrl);
            }
        }
    }

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        dfe_call_callback(p_instance_ctrl, event);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

BSP_INTERRUPT_ATTRIBUTE void dfe_filter_processing_end_isr (void)
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE

    /* Return active interrupt vector number value. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it does not fire again after exiting. */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    dfe_instance_ctrl_t * p_instance_ctrl = (dfe_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    dfe_event_t event = DFE_EVENT_FILTER_PROCCESSING_END;

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        dfe_call_callback(p_instance_ctrl, event);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE
}

/* PRQA S 1503 -- */
