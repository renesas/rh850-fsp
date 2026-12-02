/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_atu_timerb.h"              /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "ATUB" in ASCII, used to determine if channel is open. */
#define ATU_TIMERB_OPEN                          (0x41545542U)
#define ATU_TIMERB_20BIT_MAX_VALUE               (0xFFFFFUL) /* PRQA S 1534 # Advisory R-2.5 */

#if defined(BSP_MCU_R7F70255x)
 #define ATU_TIMERB_EVENT_COUNTER_CAPTURE_NUM    (6U)        /* PRQA S 1534 # Advisory R-2.5 */
#else
 #define ATU_TIMERB_EVENT_COUNTER_CAPTURE_NUM    (8U)        /* PRQA S 1534 # Advisory R-2.5 */
#endif

#define ATU_TIMERB_RECRB_NUM                     (6U)
#define ATU_TIMERB_RECORD_BACKUP_NUM             (7U)
#define ATU_TIMERB_SEQUENCER_ENABLE_REG_NUM      (3U)

/* Timer B hardware reset values used when closing the driver. */
#define ATU_TIMERB_CLEAR_VALUE                   (0U)
#define ATU_TIMERB_TCNTB0_RESET_VALUE            (1U)
#define ATU_TIMERB_TCNTB1_RESET_VALUE            (0U)
#define ATU_TIMERB_OCRB0_RESET_VALUE             (0xFFFFFFFFU)
#define ATU_TIMERB_OCRB1_10_11_12_RESET_VALUE    (0xFFU)
#define ATU_TIMERB_OCRB20_43_RESET_VALUE         (0xFFU)
#define ATU_TIMERB_TEPCFB_RESET_VALUE            (0x0300U)
#define ATU_TIMERB_LDB_RESET_VALUE               (0U)
#define ATU_TIMERB_RLDB_RESET_VALUE              (0U)
#define ATU_TIMERB_TCNTB2_RESET_VALUE            (0U)
#define ATU_TIMERB_PIMR_RESET_VALUE              (1U)
#define ATU_TIMERB_TCNTB6_RESET_VALUE            (0U)
#define ATU_TIMERB_RARB6_RESET_VALUE             (0x40U)
#define ATU_TIMERB_TCNTB6M_RESET_VALUE           (0U)
#define ATU_TIMERB_OCRB6_7_8_RESET_VALUE         (0xFFFFF000U)
#define ATU_TIMERB_TCNTB3_RESET_VALUE            (0U)
#define ATU_TIMERB_TCNTB4_RESET_VALUE            (0U)
#define ATU_TIMERB_TCNTB5_RESET_FIELD_VALUE      (1U)
#define R_ATU_TIMER_B_TSCRB_ALL_FLAGS_Msk        (0x37FU)
#define R_ATU_TIMER_B_TSCR2B_ALL_FLAGS_Msk       (0x77U)

/* Build interrupt enable register values before a single peripheral write. */
#define ATU_TIMERB_TIERB_FIELD_SET(value, pos)     ((uint16_t) (((uint16_t) (value) & 1U) << (pos))) /* PRQA S 3472 # Advisory D-4.9 */
#define ATU_TIMERB_TIER2B_FIELD_SET(value, pos)    ((uint8_t) (((uint8_t) (value) & 1U) << (pos)))   /* PRQA S 3472 # Advisory D-4.9 */

/***********************************************************************************************************************
 * Private typedef definitions
 **********************************************************************************************************************/
typedef enum e_atu_timerb_isr_source                                                                 /* PRQA S 3213, 1536 # Advisory R-2.4, Advisory R-2.4 */
{
    ATU_TIMERB_ISR_SOURCE_ICIB0 = 0,
    ATU_TIMERB_ISR_SOURCE_CMIB0,
    ATU_TIMERB_ISR_SOURCE_CMIB1,
    ATU_TIMERB_ISR_SOURCE_CMIB6,
    ATU_TIMERB_ISR_SOURCE_CMIB10,
    ATU_TIMERB_ISR_SOURCE_CMIB11,
    ATU_TIMERB_ISR_SOURCE_CMIB12,
    ATU_TIMERB_ISR_SOURCE_CMIB6M,
    ATU_TIMERB_ISR_SOURCE_CMIB66M,
    ATU_TIMERB_ISR_SOURCE_ICI2B0,
    ATU_TIMERB_ISR_SOURCE_CMI2B0,
    ATU_TIMERB_ISR_SOURCE_CMI2B1,
    ATU_TIMERB_ISR_SOURCE_CMI2B10,
    ATU_TIMERB_ISR_SOURCE_CMI2B11,
    ATU_TIMERB_ISR_SOURCE_CMI2B12,
} atu_timerb_isr_source_t;

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void r_atu_timerb_common_open(atu_timerb_instance_ctrl_t * const p_instance_ctrl,
                                     timer_cfg_t const * const          p_cfg);
static void r_atu_timerb_hardware_initialize(atu_timerb_instance_ctrl_t * const p_instance_ctrl,
                                             timer_cfg_t const * const          p_cfg);
static void r_atu_timerb_edge_interval_initialize(atu_timerb_instance_ctrl_t * const      p_instance_ctrl,
                                                  atu_timerb_extended_cfg_t const * const p_extend);
static void r_atu_timerb_sequencer_initialize(atu_timerb_instance_ctrl_t * const      p_instance_ctrl,
                                              atu_timerb_extended_cfg_t const * const p_extend);
static void r_atu_timerb_clock_generator_initialize(atu_timerb_instance_ctrl_t * const      p_instance_ctrl,
                                                    atu_timerb_extended_cfg_t const * const p_extend);
static void r_atu_timerb_agck1_monitor_initialize(atu_timerb_instance_ctrl_t * const      p_instance_ctrl,
                                                  atu_timerb_extended_cfg_t const * const p_extend);
static void r_atu_timerb_signal_corrector_initialize(atu_timerb_instance_ctrl_t * const      p_instance_ctrl,
                                                     atu_timerb_extended_cfg_t const * const p_extend);
static void r_atu_timerb_interrupt_initialize(atu_timerb_instance_ctrl_t * const      p_instance_ctrl,
                                              atu_timerb_extended_cfg_t const * const p_extend);
static void r_atu_timerb_irq_enable(atu_timerb_instance_ctrl_t * const      p_instance_ctrl,
                                    atu_timerb_extended_cfg_t const * const p_extend);
static void r_atu_timerb_irq_disable(atu_timerb_extended_cfg_t const * const p_extend);
static void r_atu_timerb_irq_cfg_enable(atu_timerb_instance_ctrl_t * const p_instance_ctrl,
                                        atu_timerb_irq_cfg_t const * const p_irq_cfg);
static void r_atu_timerb_irq_cfg_disable(atu_timerb_irq_cfg_t const * const p_irq_cfg);
static void r_atu_timerb_registers_clear(atu_timerb_instance_ctrl_t * const p_instance_ctrl);
static void r_atu_timerb_all_status_flags_clear(atu_timerb_instance_ctrl_t * const p_instance_ctrl);
static void r_atu_timerb_status_flag_clear(atu_timerb_instance_ctrl_t * const p_instance_ctrl,
                                           atu_timerb_isr_source_t const      source);
static uint32_t r_atu_timerb_capture_get(atu_timerb_instance_ctrl_t * const p_instance_ctrl,
                                         atu_timerb_isr_source_t const      source);
static void r_atu_timerb_isr(atu_timerb_isr_source_t source, timer_event_t event);
static void r_atu_timerb_call_callback(atu_timerb_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

BSP_INTERRUPT_ATTRIBUTE void atu_timerb_icib0_isr(void);   /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmib0_isr(void);   /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmib1_isr(void);   /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmib6_isr(void);   /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmib10_isr(void);  /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmib11_isr(void);  /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmib12_isr(void);  /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmib6m_isr(void);  /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmib66m_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void atu_timerb_ici2b0_isr(void);  /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmi2b0_isr(void);  /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmi2b1_isr(void);  /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmi2b10_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmi2b11_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmi2b12_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* ATU Timer B implementation of timer interface. */
const timer_api_t g_timer_on_atu_timerb =            /* PRQA S 1502 # Advisory R-2.8 */
{
    .open            = R_ATU_TIMERB_Open,            /* PRQA S 3635 # Advisory R-17.12 */
    .start           = R_ATU_TIMERB_Start,           /* PRQA S 3635 # Advisory R-17.12 */
    .stop            = R_ATU_TIMERB_Stop,            /* PRQA S 3635 # Advisory R-17.12 */
    .enable          = R_ATU_TIMERB_Enable,          /* PRQA S 3635 # Advisory R-17.12 */
    .disable         = R_ATU_TIMERB_Disable,         /* PRQA S 3635 # Advisory R-17.12 */
    .reset           = R_ATU_TIMERB_Reset,           /* PRQA S 3635 # Advisory R-17.12 */
    .periodSet       = R_ATU_TIMERB_PeriodSet,       /* PRQA S 3635 # Advisory R-17.12 */
    .dutyCycleSet    = R_ATU_TIMERB_DutyCycleSet,    /* PRQA S 3635 # Advisory R-17.12 */
    .compareMatchSet = R_ATU_TIMERB_CompareMatchSet, /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet         = R_ATU_TIMERB_InfoGet,         /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet       = R_ATU_TIMERB_StatusGet,       /* PRQA S 3635 # Advisory R-17.12 */
    .close           = R_ATU_TIMERB_Close,           /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet     = R_ATU_TIMERB_CallbackSet,     /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU_TIMERB
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the timer module and applies configurations.
 *
 * The ATU Timer B implementation of the general timer can accept an atu_timerb_extended_cfg_t extension parameter.
 *
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                   Initialization was successful.
 * @retval FSP_ERR_ASSERTION             A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN          Module is already open.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    atu_timerb_instance_ctrl_t * p_instance_ctrl = (atu_timerb_instance_ctrl_t *) p_ctrl;  /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERB_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    /* Initializes control structure. */
    r_atu_timerb_common_open(p_instance_ctrl, p_cfg);

    /* Performs hardware initialization of the ATU Timer B. */
    r_atu_timerb_hardware_initialize(p_instance_ctrl, p_cfg);

    /* Enable CPU interrupts configured by Timer B extension data. */
    r_atu_timerb_irq_enable(p_instance_ctrl, (atu_timerb_extended_cfg_t const *) p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */

    p_instance_ctrl->open = ATU_TIMERB_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * Starts timer.
 *
 * @note Timer B start control affects the shared Timer B operation.
 *       Starting this instance sets ATUENR.TBE and starts Timer B counting.
 *
 * Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS                   Timer successfully started.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_Start (timer_ctrl_t * const p_ctrl)                                            /* PRQA S 3206, 3673, 1505 # Advisory R-2.7, Advisory R-8.13, Advisory R-8.7 */
{
#if ATU_TIMERB_CFG_PARAM_CHECKING_ENABLE
    atu_timerb_instance_ctrl_t const * p_instance_ctrl = (atu_timerb_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
#endif

    R_ATU_COMMON_Type * p_reg_common = (R_ATU_COMMON_Type *) R_ATU_COMMON; /* PRQA S 0306 # Advisory R-11.4 */

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Start Timer B operation. */
    p_reg_common->ATUENR |= (uint8_t) (1U << R_ATU_COMMON_ATUENR_TBE_Pos); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops timer.
 *
 * @note Timer B stop control affects the shared Timer B operation.
 *       Stopping this instance clears ATUENR.TBE and stops Timer B counting, but counter values are not cleared.
 *
 * Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS                   Timer successfully stopped.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_Stop (timer_ctrl_t * const p_ctrl)                                             /* PRQA S 3206, 3673, 1505 # Advisory R-2.7, Advisory R-8.13, Advisory R-8.7 */
{
#if ATU_TIMERB_CFG_PARAM_CHECKING_ENABLE
    atu_timerb_instance_ctrl_t const * p_instance_ctrl = (atu_timerb_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
#endif

    R_ATU_COMMON_Type * p_reg_common = (R_ATU_COMMON_Type *) R_ATU_COMMON; /* PRQA S 0306 # Advisory R-11.4 */

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Stop Timer B operation. */
    p_reg_common->ATUENR &= (uint8_t) ~(1U << R_ATU_COMMON_ATUENR_TBE_Pos); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Resets Timer B counter values.
 *
 * @note Timer B reset control resets counter registers only. Configuration registers are not changed.
 *       If Timer B was running before reset, Timer B operation is restarted after counter reset.
 *       If Timer B was stopped before reset, Timer B remains stopped.
 *
 * Implements @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                   Counter values reset successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_IN_USE                Forced correction operation is running.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_Reset (timer_ctrl_t * const p_ctrl)                                            /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerb_instance_ctrl_t const * p_instance_ctrl = (atu_timerb_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    R_ATU_TIMER_B_Type * p_reg = p_instance_ctrl->p_reg;

    /*
     * Do not reset correction counters while the correction block is running.
     * Reset writes TCNTB4 and TCNTB5, which is restricted during forced correction.
     */
    FSP_ERROR_RETURN(0U == p_reg->TCCLFRB_b.TFCSFB, FSP_ERR_IN_USE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_ERROR_RETURN(0U == p_reg->TCCLFRB_b.TFCUFB, FSP_ERR_IN_USE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_ERROR_RETURN(0U == p_reg->TCCLFRB_b.TCFB, FSP_ERR_IN_USE);   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#else
    R_ATU_TIMER_B_Type * p_reg = p_instance_ctrl->p_reg;
#endif

    atu_timerb_extended_cfg_t const * p_extend =
        (atu_timerb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;                                   /* PRQA S 0316 # Advisory R-11.5 */

    R_ATU_COMMON_Type * p_reg_common = (R_ATU_COMMON_Type *) R_ATU_COMMON;                                      /* PRQA S 0306 # Advisory R-11.4 */

    uint8_t tbe_enabled     = (uint8_t) (p_reg_common->ATUENR & (uint8_t) (1U << R_ATU_COMMON_ATUENR_TBE_Pos)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint8_t evseqenb_backup = p_reg->TSEQCRB_b.EVSEQENB;                                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Stop Timer B operation before resetting counter values. */
    p_reg_common->ATUENR &= (uint8_t) ~(1U << R_ATU_COMMON_ATUENR_TBE_Pos); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    /*
     * TCNTB1/TCNTB1S1/TCNTB1S2 can be written only when TSEQCRB.EVSEQENB is 0.
     * Temporarily disable sequencer operation before resetting event counters.
     */
    p_reg->TSEQCRB_b.EVSEQENB = 0U;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset edge interval measuring counter B0. */
    p_reg->TCNTB0_b.CNTB0 = ATU_TIMERB_TCNTB0_RESET_VALUE;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset edge interval measuring counter B0S1. */
    p_reg->TCNTB0S1_b.CNTB0S1 = ATU_TIMERB_TCNTB0_RESET_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset edge interval measuring counter B0S2. */
    p_reg->TCNTB0S2_b.CNTB0S2 = ATU_TIMERB_TCNTB0_RESET_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset event counter B1. */
    p_reg->TCNTB1_b.CNTB1 = ATU_TIMERB_TCNTB1_RESET_VALUE;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset event counter B1S1. */
    p_reg->TCNTB1S1_b.CNTB1S1 = ATU_TIMERB_TCNTB1_RESET_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset event counter B1S2. */
    p_reg->TCNTB1S2_b.CNTB1S2 = ATU_TIMERB_TCNTB1_RESET_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset reloadable counter B2. */
    p_reg->TCNTB2_b.CNTB2 = ATU_TIMERB_TCNTB2_RESET_VALUE;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset multiplied clock counter B6. */
    p_reg->TCNTB6_b.CNTB6 = ATU_TIMERB_TCNTB6_RESET_VALUE;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset frequency-multiplied clock counter B6M. */
    p_reg->TCNTB6M_b.CNTB6M = ATU_TIMERB_TCNTB6M_RESET_VALUE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset correction event counter B3. */
    p_reg->TCNTB3_b.CNTB3 = ATU_TIMERB_TCNTB3_RESET_VALUE;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset multiplied-and-corrected clock counter B4. */
    p_reg->TCNTB4_b.CNTB4 = ATU_TIMERB_TCNTB4_RESET_VALUE;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset multiplied-and-corrected clock generating counter B5. */
    if (true == p_extend->corrected_clock_generation_enable)
    {
        /*
         * Keep TCNTB5 synchronized with TCCLRB before restarting Timer B.
         * This avoids startup AGCKM/CK5 pulses after Reset().
         */
        p_reg->TCNTB5_b.CNTB5 = p_extend->correction_clear_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /*
         * Restore the hardware reset field value.
         * Raw reset value is 0x00001000, so CNTB5 field value is 1.
         */
        p_reg->TCNTB5_b.CNTB5 = ATU_TIMERB_TCNTB5_RESET_FIELD_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Restore sequencer enable setting. */
    p_reg->TSEQCRB_b.EVSEQENB = evseqenb_backup;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (0U != tbe_enabled)
    {
        FSP_CRITICAL_SECTION_ENTER;

        /* Restart Timer B operation if it was running before reset. */
        p_reg_common->ATUENR |= (uint8_t) (1U << R_ATU_COMMON_ATUENR_TBE_Pos); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        FSP_CRITICAL_SECTION_EXIT;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERB_Enable is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_Enable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERB_Disable is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_Disable (timer_ctrl_t * const p_ctrl) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERB_PeriodSet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(period);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERB_DutyCycleSet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(duty_cycle_counts);
    FSP_PARAMETER_NOT_USED(pin);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERB_CompareMatchSet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_CompareMatchSet (timer_ctrl_t * const        p_ctrl, /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
                                        uint32_t const              compare_match_value,
                                        timer_compare_match_t const match_channel)
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(compare_match_value);
    FSP_PARAMETER_NOT_USED(match_channel);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Get timer information and store it in provided pointer p_info.
 *
 * @note When clock bus 4 or clock bus 5 is selected, clock_frequency is returned as 0.
 *       These clock buses can be sourced from external or module-generated clocks, so their
 *       effective frequency cannot be calculated from the ATU prescaler registers by this driver.
 *
 * Implements @ref timer_api_t::infoGet.
 *
 * @retval FSP_SUCCESS                   Timer information written to caller's structure successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl, p_info or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info)             /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerb_instance_ctrl_t const * p_instance_ctrl = (atu_timerb_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_info);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    R_ATU_COMMON_Type const         * p_reg_common = (R_ATU_COMMON_Type const *) R_ATU_COMMON; /* PRQA S 0306 # Advisory R-11.4 */
    atu_timerb_extended_cfg_t const * p_extend     =
        (atu_timerb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;                  /* PRQA S 0316 # Advisory R-11.5 */

    uint16_t pclk_divisor = 0U;

    switch (p_extend->count_clock_source)
    {
        case ATU_TIMERB_COUNT_CLOCK_BUS_LINE_1:
        {
            pclk_divisor = p_reg_common->PSCR1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERB_COUNT_CLOCK_BUS_LINE_2:
        {
            pclk_divisor = p_reg_common->PSCR2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERB_COUNT_CLOCK_BUS_LINE_3:
        {
            pclk_divisor = p_reg_common->PSCR3; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        /* Case of ATU_TIMERB_COUNT_CLOCK_BUS_LINE_0. */
        default:
        {
            pclk_divisor = p_reg_common->PSCR0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }
    }

    /* Store count direction. */
    p_info->count_direction = TIMER_DIRECTION_UP;

    /* Store Timer B operating clock frequency. */
    p_info->clock_frequency = (uint32_t) (ATU_TIMERB_CFG_CLOCK / ((uint32_t) pclk_divisor + 1U));

    /* Set to 0 to indicate N/A for Timer B generic timer interface. */
    p_info->period_counts = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get current timer status and store it in provided pointer p_status.
 *
 * Implements @ref timer_api_t::statusGet.
 *
 * @retval FSP_SUCCESS                   Current timer state and counter value set successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_status is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status)       /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerb_instance_ctrl_t const * p_instance_ctrl = (atu_timerb_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(ATU_TIMERB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    R_ATU_COMMON_Type const * p_reg_common = (R_ATU_COMMON_Type const *) R_ATU_COMMON; /* PRQA S 0306 # Advisory R-11.4 */

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Get Timer B enable state from the ATU common enable register. */
    p_status->state = ((p_reg_common->ATUENR & (1U << R_ATU_COMMON_ATUENR_TBE_Pos)) > 0U) ? /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                      TIMER_STATE_COUNTING : TIMER_STATE_STOPPED;

    FSP_CRITICAL_SECTION_EXIT;

    /* Store TCNTB0 as the representative Timer B counter value. */
    p_status->counter = p_instance_ctrl->p_reg->TCNTB0_b.CNTB0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 *
 * Implements @ref timer_api_t::callbackSet.
 *
 * @retval FSP_SUCCESS                   Callback updated successfully.
 * @retval FSP_ERR_ASSERTION             A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN              The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_CallbackSet (timer_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                    void (                      * p_callback)(timer_callback_args_t * args),
                                    void * const                  p_context,
                                    timer_callback_args_t * const p_callback_memory)
{
    atu_timerb_instance_ctrl_t * p_ctrl = (atu_timerb_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(ATU_TIMERB_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_callback);
#endif

    /* Store callback and context. */
    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops Timer B related operation, clears hardware configuration registers, and disables interrupts.
 *
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                   Successful close.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_Close (timer_ctrl_t * const p_ctrl)                                /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    atu_timerb_instance_ctrl_t * p_instance_ctrl = (atu_timerb_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    atu_timerb_extended_cfg_t const * p_extend =
        (atu_timerb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    R_ATU_COMMON_Type * p_reg_common = (R_ATU_COMMON_Type *) R_ATU_COMMON;    /* PRQA S 0306 # Advisory R-11.4 */

    /* Disable CPU interrupts configured by Timer B extension data. */
    r_atu_timerb_irq_disable(p_extend);

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /*
     * Stop Timer B operation before clearing Timer B registers.
     */
    p_reg_common->ATUENR &= (uint8_t) ~(1U << R_ATU_COMMON_ATUENR_TBE_Pos); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    /* Clear Timer B registers configured by this driver. */
    r_atu_timerb_registers_clear(p_instance_ctrl);

    /* Clear open flag. */
    p_instance_ctrl->open = 0U;

    return err;
}

/*******************************************************************************************************************//**
 * Starts forced correction by configuring TCCRB and writing the specified value to TCNTB3.
 *
 * This API selects the forced correction mode and start timing at runtime, then writes TCNTB3 to trigger the hardware
 * behavior. Forced count stop is used when AGCKM advances beyond the external event cycle. Forced count up is used when
 * AGCKM delays beyond the external event cycle.
 *
 * The forced correction function requires the correction block to be configured before calling this API:
 * - TCNTB4 target stop condition must be enabled.
 * - TCNTB3 clear source must be OCRB8.
 *
 * @note This API writes the logical 20-bit TCNTB3 value through the TCNTB3 bitfield. Do not shift the value by 12.
 * @note Do not write TCNTB4 or TCNTB5 after calling this API until TFCSFB/TFCUFB is cleared.
 *
 * @retval FSP_SUCCESS                   Forced correction request started successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl, p_cfg, or p_extend is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT      mode, timing, or tcntb3_value is invalid.
 * @retval FSP_ERR_INVALID_MODE          Required forced correction prerequisite configuration is invalid.
 * @retval FSP_ERR_IN_USE                A correction operation is already running, or immediate timing is not allowed
 *                                      while TCCLFB is set.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_ForcedCorrectionStart (timer_ctrl_t * const                              p_ctrl, /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
                                              atu_timerb_forced_correction_mode_t const         mode,
                                              atu_timerb_forced_correction_start_timing_t const timing,
                                              uint32_t const                                    tcntb3_value)
{
    atu_timerb_instance_ctrl_t const * p_instance_ctrl = (atu_timerb_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if ATU_TIMERB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);

    FSP_ERROR_RETURN(ATU_TIMERB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    FSP_ERROR_RETURN(ATU_TIMERB_20BIT_MAX_VALUE >= tcntb3_value, FSP_ERR_INVALID_ARGUMENT);

    FSP_ERROR_RETURN((ATU_TIMERB_FORCED_CORRECTION_COUNT_STOP == mode) ||
                     (ATU_TIMERB_FORCED_CORRECTION_COUNT_UP == mode),
                     FSP_ERR_INVALID_ARGUMENT);

    FSP_ERROR_RETURN((ATU_TIMERB_FORCED_CORRECTION_START_NEXT_AGCK == timing) ||
                     (ATU_TIMERB_FORCED_CORRECTION_START_IMMEDIATE == timing),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    R_ATU_TIMER_B_Type * p_reg = p_instance_ctrl->p_reg;

#if ATU_TIMERB_CFG_PARAM_CHECKING_ENABLE
    atu_timerb_extended_cfg_t const * p_extend =
        (atu_timerb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /*
     * Forced count up/stop requires TCNTB4 target stop control enabled.
     */
    FSP_ERROR_RETURN(true == p_extend->tcntb4_target_stop_enable, FSP_ERR_INVALID_MODE);

    /*
     * Forced count up/stop requires TCNTB3 clear by OCRB8.
     */
    FSP_ERROR_RETURN(ATU_TIMERB_TCNTB3_CLEAR_SOURCE_CORRECTION_COMPARE == p_extend->tcntb3_clear_source,
                     FSP_ERR_INVALID_MODE);

    /*
     * HWUM restriction:
     * Do not write TCNTB3 with TCTSB = 1 while TCCLFB = 1 after TCNTB4 becomes 0.
     */
    if (ATU_TIMERB_FORCED_CORRECTION_START_IMMEDIATE == timing)
    {
        FSP_ERROR_RETURN(0U == p_reg->TCCLFRB_b.TCCLFB, FSP_ERR_IN_USE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /*
     * Avoid starting another forced correction while a forced correction/correction operation is running.
     */
    FSP_ERROR_RETURN(0U == p_reg->TCCLFRB_b.TFCSFB, FSP_ERR_IN_USE);     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_ERROR_RETURN(0U == p_reg->TCCLFRB_b.TFCUFB, FSP_ERR_IN_USE);     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_ERROR_RETURN(0U == p_reg->TCCLFRB_b.TCFB, FSP_ERR_IN_USE);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    /* Select start timing for this forced correction request. */
    p_reg->TCCRB_b.TCTSB = (uint8_t) timing;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /*
     * Clear forced correction command bits before selecting a new command.
     * TFCSB has priority if both TFCSB and TFCUB are set, so avoid leaving a stale command bit.
     */
    p_reg->TCCRB_b.TFCSB = 0U;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->TCCRB_b.TFCUB = 0U;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select forced correction command for this request. */
    if (ATU_TIMERB_FORCED_CORRECTION_COUNT_STOP == mode)
    {
        p_reg->TCCRB_b.TFCSB = 1U;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_reg->TCCRB_b.TFCUB = 1U;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /*
     * Write TCNTB3 to trigger forced correction.
     * CNTB3 is a 20-bit bitfield, so tcntb3_value is a logical 20-bit value and must not be shifted.
     */
    p_reg->TCNTB3_b.CNTB3 = tcntb3_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reads a Timer B event counter capture value from ICRB30 to ICRB37.
 *
 * The selected ICRB30 to ICRB37 register stores the 8-bit event counter value captured
 * when the corresponding Timer A event input 1B to 1I is detected.
 *
 * @retval FSP_SUCCESS                 Capture value was read successfully.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_value is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    capture is out of range or unsupported on this device.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_EventCounterCaptureGet (timer_ctrl_t * const                     p_ctrl,       /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
                                               atu_timerb_event_counter_capture_t const capture,
                                               uint8_t * const                          p_value)
{
    atu_timerb_instance_ctrl_t const * p_instance_ctrl = (atu_timerb_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(ATU_TIMERB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_value);
    FSP_ERROR_RETURN((uint8_t) capture < ATU_TIMERB_EVENT_COUNTER_CAPTURE_NUM, FSP_ERR_INVALID_ARGUMENT);
#endif

    /*
     * ICRB30 to ICRB37 are 8-bit read-only capture registers.
     * On U2B6 devices, only ICRB30 to ICRB35 are available.
     */
    *p_value = p_instance_ctrl->p_reg->ICRB30_37[(uint8_t) capture]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reads a Timer B record backup value from RBURB0 to RBURB6.
 *
 * RBURB0 to RBURB6 back up ICRB0 and RECRB1 to RECRB6 at the configured OCRB12
 * compare timing. These registers provide a stable snapshot of measured interval
 * history for software.
 *
 * @retval FSP_SUCCESS                 Backup value was read successfully.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_value is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT    backup is out of range.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERB_RecordBackupGet (timer_ctrl_t * const             p_ctrl,                      /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
                                        atu_timerb_record_backup_t const backup,
                                        uint32_t * const                 p_value)
{
    atu_timerb_instance_ctrl_t const * p_instance_ctrl = (atu_timerb_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(ATU_TIMERB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_value);
    FSP_ERROR_RETURN((uint8_t) backup < ATU_TIMERB_RECORD_BACKUP_NUM, FSP_ERR_INVALID_ARGUMENT);
#endif

    /*
     * RBURB0 to RBURB6 are 32-bit backup registers.
     * RBURB0 backs up ICRB0, and RBURB1 to RBURB6 back up RECRB1 to RECRB6.
     */
    *p_value = p_instance_ctrl->p_reg->RBURB[(uint8_t) backup]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup ATU_TIMERB)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes control structure based on configuration.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timerb_common_open (atu_timerb_instance_ctrl_t * const p_instance_ctrl,
                                      timer_cfg_t const * const          p_cfg)
{
    /* Initialize control structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Set base address of ATU Timer B module. */
    p_instance_ctrl->p_reg = (R_ATU_TIMER_B_Type *) R_ATU_TIMER_B; /* PRQA S 0306 # Advisory R-11.4 */

    /* Set callback and context pointers, if configured. */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;
}

/*******************************************************************************************************************//**
 * Performs hardware initialization of the ATU Timer B.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_cfg                  Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timerb_hardware_initialize (atu_timerb_instance_ctrl_t * const p_instance_ctrl,
                                              timer_cfg_t const * const          p_cfg)
{
    atu_timerb_extended_cfg_t const * p_extend = (atu_timerb_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Configure edge-interval measuring block. */
    r_atu_timerb_edge_interval_initialize(p_instance_ctrl, p_extend);

    /* Configure sequencer correction. */
    r_atu_timerb_sequencer_initialize(p_instance_ctrl, p_extend);

    /* Configure frequency-multiplied clock generator. */
    r_atu_timerb_clock_generator_initialize(p_instance_ctrl, p_extend);

    /* Configure AGCK1 monitor. */
    r_atu_timerb_agck1_monitor_initialize(p_instance_ctrl, p_extend);

    /* Configure frequency-multiplied clock signal corrector. */
    r_atu_timerb_signal_corrector_initialize(p_instance_ctrl, p_extend);

    /* Configure Timer B interrupt enable registers. */
    r_atu_timerb_interrupt_initialize(p_instance_ctrl, p_extend);
}

/*******************************************************************************************************************//**
 * Configures Timer B edge-interval measuring blocks.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_extend               Pointer to Timer B extended configuration.
 **********************************************************************************************************************/
static void r_atu_timerb_edge_interval_initialize (atu_timerb_instance_ctrl_t * const      p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                                   atu_timerb_extended_cfg_t const * const p_extend)
{
    R_ATU_TIMER_B_Type * p_reg = p_instance_ctrl->p_reg;

    /* Select Timer B count clock source. */
    p_reg->TCRB_b.CKSELB = (uint8_t) p_extend->count_clock_source;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select main edge-interval block used as AGCK source. */
    p_reg->CHSELBR_b.CHSELB = (uint8_t) p_extend->main_edge_interval_block;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select edge-interval block used for TIER2B interrupt source. */
    p_reg->CHSELBR_b.INTSELB = (uint8_t) p_extend->tier2b_interrupt_block;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/disable external event input. */
    p_reg->TIORB_b.EVCNTB = (uint8_t) p_extend->external_event_input_enable; /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ---------------- Edge-Interval Measuring Block 0 ---------------- */

    /* Set edge stop compare value for block 0. */
    p_reg->OCRB0_b.OCB0 = p_extend->edge_block_cfg[0].edge_stop_compare_value;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set multi-interval latch count for block 0. */
    p_reg->OCRB1_b.OCB1 = p_extend->edge_block_cfg[0].multi_interval_latch_count;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set event counter clear compare value for block 0. */
    p_reg->OCRB10_b.OCB10 = p_extend->edge_block_cfg[0].event_counter_clear_compare;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set history backup event count for block 0. */
    p_reg->OCRB12_b.OCB12 = p_extend->edge_block_cfg[0].history_backup_event_count;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select event counter clear source for block 0. */
    p_reg->TCRB_b.CLRB1SEL = (uint8_t) p_extend->edge_block_cfg[0].event_counter_clear_source; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/disable event counter clear for block 0. */
    p_reg->TCRB_b.CLRB1 = (uint8_t) p_extend->edge_block_cfg[0].event_counter_clear_enable;    /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ---------------- Edge-Interval Measuring Block 1 ---------------- */

    /* Set edge stop compare value for block 1. */
    p_reg->OCRB0S1_b.OCB0S1 = p_extend->edge_block_cfg[1].edge_stop_compare_value;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set multi-interval latch count for block 1. */
    p_reg->OCRB1S1_b.OCB1S1 = p_extend->edge_block_cfg[1].multi_interval_latch_count;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set event counter clear compare value for block 1. */
    p_reg->OCRB10S1_b.OCB10S1 = p_extend->edge_block_cfg[1].event_counter_clear_compare;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set history backup event count for block 1. */
    p_reg->OCRB12S1_b.OCB12S1 = p_extend->edge_block_cfg[1].history_backup_event_count;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select event counter clear source for block 1. */
    p_reg->TCRBS1_b.CLRB1SELS1 = (uint8_t) p_extend->edge_block_cfg[1].event_counter_clear_source; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/disable event counter clear for block 1. */
    p_reg->TCRBS1_b.CLRB1S1 = (uint8_t) p_extend->edge_block_cfg[1].event_counter_clear_enable;    /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* ---------------- Edge-Interval Measuring Block 2 ---------------- */

    /* Set edge stop compare value for block 2. */
    p_reg->OCRB0S2_b.OCB0S2 = p_extend->edge_block_cfg[2].edge_stop_compare_value;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set multi-interval latch count for block 2. */
    p_reg->OCRB1S2_b.OCB1S2 = p_extend->edge_block_cfg[2].multi_interval_latch_count;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set event counter clear compare value for block 2. */
    p_reg->OCRB10S2_b.OCB10S2 = p_extend->edge_block_cfg[2].event_counter_clear_compare;                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set history backup event count for block 2. */
    p_reg->OCRB12S2_b.OCB12S2 = p_extend->edge_block_cfg[2].history_backup_event_count;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select event counter clear source for block 2. */
    p_reg->TCRBS2_b.CLRB1SELS2 = (uint8_t) p_extend->edge_block_cfg[2].event_counter_clear_source;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/disable event counter clear for block 2. */
    p_reg->TCRBS2_b.CLRB1S2 = (uint8_t) p_extend->edge_block_cfg[2].event_counter_clear_enable;         /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Configures Timer B sequencer correction settings.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_extend               Pointer to Timer B extended configuration.
 **********************************************************************************************************************/
static void r_atu_timerb_sequencer_initialize (atu_timerb_instance_ctrl_t * const      p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                               atu_timerb_extended_cfg_t const * const p_extend)
{
    R_ATU_TIMER_B_Type * p_reg = p_instance_ctrl->p_reg;

    /* Enable/disable event input cycle correction sequencer. */
    p_reg->TSEQCRB_b.EVSEQENB = (uint8_t) p_extend->sequencer_correction_enable; /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    for (uint8_t index = 0U; index < ATU_TIMERB_SEQUENCER_ENABLE_REG_NUM; index++)
    {
        /* Clear sequencer transition enable bitmap. */
        p_reg->TSEQENB[index] = ATU_TIMERB_CLEAR_VALUE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Clear correction formula enable bitmap. */
        p_reg->TEPCFENB[index] = ATU_TIMERB_CLEAR_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    for (uint8_t state = 0U; state < ATU_TIMERB_SEQUENCER_STATE_NUM; state++)
    {
        atu_timerb_sequencer_state_cfg_t const * p_state_cfg = &p_extend->sequencer_state_cfg[state];
        uint8_t const byte_index = (uint8_t) (state / 8U);
        uint8_t const bit_mask   = (uint8_t) (1U << (state % 8U));

        /* Set sequencer transition compare value. */
        p_reg->OCRB20_43_b[state].OCB20_43 = p_state_cfg->transition_compare; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (true == p_state_cfg->transition_enable)
        {
            /* Enable transition to this sequencer state. */
            p_reg->TSEQENB[byte_index] |= bit_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        if (true == p_state_cfg->formula_enable)
        {
            /* Enable correction formula for this sequencer state. */
            p_reg->TEPCFENB[byte_index] |= bit_mask;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* Select first correction formula input source. */
        p_reg->TEPCFB_b[state].CRFIT1x = (uint16_t) p_state_cfg->crfit1;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Select second correction formula input source. */
        p_reg->TEPCFB_b[state].CRFIT2x = (uint16_t) p_state_cfg->crfit2;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Select correction formula coefficient. */
        p_reg->TEPCFB_b[state].COEFFx = (uint16_t) p_state_cfg->coefficient;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Enable/disable half multiplication in correction formula. */
        p_reg->TEPCFB_b[state].HALFENx = (uint16_t) p_state_cfg->half_multiplication_enable; /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/*******************************************************************************************************************//**
 * Configures Timer B frequency-multiplied clock generator settings.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_extend               Pointer to Timer B extended configuration.
 **********************************************************************************************************************/
static void r_atu_timerb_clock_generator_initialize (atu_timerb_instance_ctrl_t * const      p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                                     atu_timerb_extended_cfg_t const * const p_extend)
{
    R_ATU_TIMER_B_Type * p_reg = p_instance_ctrl->p_reg;

    /* Set manual load value. */
    p_reg->LDB_b.LDVAL = p_extend->manual_load_value;                                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set initial TCNTB2 value. */
    p_reg->TCNTB2_b.CNTB2 = p_extend->initial_tcntb2_value;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set initial reload value. */
    p_reg->RLDB_b.RLDVAL = p_extend->initial_rldb_reload_value;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set PIMR1 multiplication ratio. */
    p_reg->PIMR1_b.PIM1 = p_extend->pimr1_multiplication_ratio;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set PIMR2 multiplication ratio. */
    p_reg->PIMR2_b.PIM2 = p_extend->pimr2_multiplication_ratio;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set PIMR2 switch event count for block 0. */
    p_reg->OCRB11_b.OCB11 = p_extend->pimr2_switch_event_count;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set PIMR2 switch event count for block 1. */
    p_reg->OCRB11S1_b.OCB11S1 = p_extend->pimr2_switch_event_count;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set PIMR2 switch event count for block 2. */
    p_reg->OCRB11S2_b.OCB11S2 = p_extend->pimr2_switch_event_count;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select interval source used for TCNTB2/RLDB load calculation. */
    p_reg->TIORB_b.LDSEL = (uint8_t) p_extend->interval_source;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/disable TCNTB2/RLDB update on AGCK capture. true maps to LDEN = 0. */
    p_reg->TIORB_b.LDEN = (uint8_t) (p_extend->update_tcntb2_rldb_on_agck_capture ? 0U : 1U);               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/disable PIMR2 switching. */
    p_reg->TCRB_b.PIMRSEL = (uint8_t) p_extend->pimr2_switching_enable;                                     /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Configures Timer B AGCK1 monitor settings.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_extend               Pointer to Timer B extended configuration.
 **********************************************************************************************************************/
static void r_atu_timerb_agck1_monitor_initialize (atu_timerb_instance_ctrl_t * const      p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                                   atu_timerb_extended_cfg_t const * const p_extend)
{
    R_ATU_TIMER_B_Type * p_reg = p_instance_ctrl->p_reg;

    /* Enable/disable compare match between TCNTB6 and OCRB6. */
    p_reg->TIORB_b.IOB6 = (uint8_t) p_extend->agck1_compare_match_interrupt_enable;                            /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set AGCK1 compare value. */
    p_reg->OCRB6_b.OCB6 = p_extend->agck1_compare_value;                                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set CMFB6 clear compare value. */
    p_reg->OCRB7_b.OCB7 = p_extend->cmfb6_clear_compare_value;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select CMFB6 interrupt timing. */
    p_reg->TICRB_b.IREGB6 = (uint8_t) p_extend->cmfb6_interrupt_timing;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set B6M multiplication setting. */
    p_reg->RARB6_b.RARB6 = p_extend->b6m_multiplication_setting;                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select B6 extended interrupt condition. */
    p_reg->TICRB_b.IREGB6E = (uint8_t) p_extend->b6_extended_interrupt_condition;                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Configures Timer B frequency-multiplied clock signal corrector settings.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_extend               Pointer to Timer B extended configuration.
 **********************************************************************************************************************/
static void r_atu_timerb_signal_corrector_initialize (atu_timerb_instance_ctrl_t * const      p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                                      atu_timerb_extended_cfg_t const * const p_extend)
{
    R_ATU_TIMER_B_Type * p_reg = p_instance_ctrl->p_reg;

    /* Set correcting counter clear value. */
    p_reg->TCCLRB_b.CCLRB = p_extend->correction_clear_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /*
     * Initialize TCNTB5 to the same value as TCCLRB before Timer B starts.
     *
     * HWUM requires the initial setting of TCNTB5 so that TCNTB5 and TCCLRB
     * have the same value before starting Timer B counter operation. If Timer B
     * starts while TCNTB5 is smaller than TCCLRB, TCNTB5 counts up to TCCLRB
     * and outputs AGCKM pulses during that startup period.
     */
    if (true == p_extend->corrected_clock_generation_enable)
    {
        p_reg->TCNTB5_b.CNTB5 = p_extend->correction_clear_value;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Select TCNTB4 stop condition and TCNTB5 clear value. */
    p_reg->TCNT4CRB_b.CU4SEL = (uint8_t) p_extend->tcntb4_tcntb5_mode;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/disable TCNTB4 target stop condition. */
    p_reg->TIORB_b.CCS = (uint8_t) p_extend->tcntb4_target_stop_enable;                                 /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/disable TCNTB3 automatic clear. */
    p_reg->TCRB_b.CLRB3 = (uint8_t) p_extend->tcntb3_clear_enable;                                      /* PRQA S 4304, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select TCNTB3 clear source. */
    p_reg->TCRB_b.CLRB3SEL = (uint8_t) p_extend->tcntb3_clear_source;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set TCNTB3 clear compare value. */
    p_reg->OCRB8_b.OCB8 = p_extend->tcntb3_clear_compare_value;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /*
     * Enable/disable TCNTB5 count operation last.
     * true maps to CTCNTB5 = 0.
     */
    p_reg->TIORB_b.CTCNTB5 = (uint8_t) (p_extend->corrected_clock_generation_enable ? 0U : 1U);         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Configures Timer B interrupt enable registers.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_extend               Pointer to Timer B extended configuration.
 **********************************************************************************************************************/
static void r_atu_timerb_interrupt_initialize (atu_timerb_instance_ctrl_t * const      p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                               atu_timerb_extended_cfg_t const * const p_extend)
{
    R_ATU_TIMER_B_Type * p_reg = p_instance_ctrl->p_reg;

    uint16_t tierb  = 0U;
    uint8_t  tier2b = 0U;

    /* Build TIERB interrupt request enable value. */
    tierb |= ATU_TIMERB_TIERB_FIELD_SET(p_extend->tierb_interrupt.cmfb0_enable, R_ATU_TIMER_B_TIERB_CMFB0IE_Pos);   /* PRQA S 3469, 4304 # Advisory D-4.9, Advisory R-10.5 */
    tierb |= ATU_TIMERB_TIERB_FIELD_SET(p_extend->tierb_interrupt.icfb0_enable, R_ATU_TIMER_B_TIERB_ICFB0IE_Pos);   /* PRQA S 3469, 4304 # Advisory D-4.9, Advisory R-10.5 */
    tierb |= ATU_TIMERB_TIERB_FIELD_SET(p_extend->tierb_interrupt.cmfb1_enable, R_ATU_TIMER_B_TIERB_CMFB1IE_Pos);   /* PRQA S 3469, 4304 # Advisory D-4.9, Advisory R-10.5 */
    tierb |= ATU_TIMERB_TIERB_FIELD_SET(p_extend->tierb_interrupt.cmfb6_enable, R_ATU_TIMER_B_TIERB_CMFB6IE_Pos);   /* PRQA S 3469, 4304 # Advisory D-4.9, Advisory R-10.5 */
    tierb |= ATU_TIMERB_TIERB_FIELD_SET(p_extend->tierb_interrupt.cmfb10_enable, R_ATU_TIMER_B_TIERB_CMFB10IE_Pos); /* PRQA S 3469, 4304 # Advisory D-4.9, Advisory R-10.5 */
    tierb |= ATU_TIMERB_TIERB_FIELD_SET(p_extend->tierb_interrupt.cmfb11_enable, R_ATU_TIMER_B_TIERB_CMFB11IE_Pos); /* PRQA S 3469, 4304 # Advisory D-4.9, Advisory R-10.5 */
    tierb |= ATU_TIMERB_TIERB_FIELD_SET(p_extend->tierb_interrupt.cmfb12_enable, R_ATU_TIMER_B_TIERB_CMFB12IE_Pos); /* PRQA S 3469, 4304 # Advisory D-4.9, Advisory R-10.5 */
    tierb |= ATU_TIMERB_TIERB_FIELD_SET(p_extend->tierb_interrupt.cmfb6m_enable, R_ATU_TIMER_B_TIERB_CMFB6MIE_Pos); /* PRQA S 3469, 4304 # Advisory D-4.9, Advisory R-10.5 */
    tierb |= ATU_TIMERB_TIERB_FIELD_SET(p_extend->tierb_interrupt.cmfb6e_enable, R_ATU_TIMER_B_TIERB_CMFB6EIE_Pos); /* PRQA S 3469, 4304 # Advisory D-4.9, Advisory R-10.5 */

    /* Clear stale CPU pending requests for selected Timer B B6 interrupt sources. */
    if (true == p_extend->tierb_interrupt.cmfb6_enable)
    {
        R_BSP_IrqStatusClear(p_extend->tierb_irq.cmib6.irq);
    }

    if (true == p_extend->tierb_interrupt.cmfb6m_enable)
    {
        R_BSP_IrqStatusClear(p_extend->tierb_irq.cmib6m.irq);
    }

    /* Enable/disable TIERB interrupt requests with a single peripheral write. */
    p_reg->TIERB = tierb;                                                                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Build TIER2B interrupt request enable value. */
    tier2b |= ATU_TIMERB_TIER2B_FIELD_SET(p_extend->tier2b_interrupt.cmf2b0_enable, R_ATU_TIMER_B_TIER2B_CMF2B0IE_Pos); /* PRQA S 3469, 4304 # Advisory D-4.9, Advisory R-10.5 */
    tier2b |= ATU_TIMERB_TIER2B_FIELD_SET(p_extend->tier2b_interrupt.icf2b0_enable, R_ATU_TIMER_B_TIER2B_ICF2B0IE_Pos); /* PRQA S 3469, 4304 # Advisory D-4.9, Advisory R-10.5 */
    tier2b |= ATU_TIMERB_TIER2B_FIELD_SET(p_extend->tier2b_interrupt.cmf2b1_enable, R_ATU_TIMER_B_TIER2B_CMF2B1IE_Pos); /* PRQA S 3469, 4304 # Advisory D-4.9, Advisory R-10.5 */
    tier2b |=
        ATU_TIMERB_TIER2B_FIELD_SET(p_extend->tier2b_interrupt.cmf2b10_enable, R_ATU_TIMER_B_TIER2B_CMFC2B10IE_Pos);    /* PRQA S 3469, 4304 # Advisory D-4.9, Advisory R-10.5 */
    tier2b |=
        ATU_TIMERB_TIER2B_FIELD_SET(p_extend->tier2b_interrupt.cmf2b11_enable, R_ATU_TIMER_B_TIER2B_CMF2B11IE_Pos);     /* PRQA S 3469, 4304 # Advisory D-4.9, Advisory R-10.5 */
    tier2b |=
        ATU_TIMERB_TIER2B_FIELD_SET(p_extend->tier2b_interrupt.cmf2b12_enable, R_ATU_TIMER_B_TIER2B_CMF2B12IE_Pos);     /* PRQA S 3469, 4304 # Advisory D-4.9, Advisory R-10.5 */

    /* Enable/disable TIER2B interrupt requests with a single peripheral write. */
    p_reg->TIER2B = tier2b;                                                                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Enables CPU interrupts configured by Timer B extension data.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_extend               Pointer to Timer B extended configuration.
 **********************************************************************************************************************/
static void r_atu_timerb_irq_enable (atu_timerb_instance_ctrl_t * const      p_instance_ctrl,
                                     atu_timerb_extended_cfg_t const * const p_extend)
{
    /* Enable ICIB0 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_enable(p_instance_ctrl, &p_extend->tierb_irq.icib0);

    /* Enable CMIB0 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_enable(p_instance_ctrl, &p_extend->tierb_irq.cmib0);

    /* Enable CMIB1 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_enable(p_instance_ctrl, &p_extend->tierb_irq.cmib1);

    /* Enable CMIB6 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_enable(p_instance_ctrl, &p_extend->tierb_irq.cmib6);

    /* Enable CMIB10 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_enable(p_instance_ctrl, &p_extend->tierb_irq.cmib10);

    /* Enable CMIB11 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_enable(p_instance_ctrl, &p_extend->tierb_irq.cmib11);

    /* Enable CMIB12 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_enable(p_instance_ctrl, &p_extend->tierb_irq.cmib12);

    /* Enable CMIB6M CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_enable(p_instance_ctrl, &p_extend->tierb_irq.cmib6m);

    /* Enable CMIB66M CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_enable(p_instance_ctrl, &p_extend->tierb_irq.cmib66m);

    /* Enable ICI2B0 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_enable(p_instance_ctrl, &p_extend->tier2b_irq.ici2b0);

    /* Enable CMI2B0 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_enable(p_instance_ctrl, &p_extend->tier2b_irq.cmi2b0);

    /* Enable CMI2B1 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_enable(p_instance_ctrl, &p_extend->tier2b_irq.cmi2b1);

    /* Enable CMI2B10 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_enable(p_instance_ctrl, &p_extend->tier2b_irq.cmi2b10);

    /* Enable CMI2B11 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_enable(p_instance_ctrl, &p_extend->tier2b_irq.cmi2b11);

    /* Enable CMI2B12 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_enable(p_instance_ctrl, &p_extend->tier2b_irq.cmi2b12);
}

/*******************************************************************************************************************//**
 * Disables CPU interrupts configured by Timer B extension data.
 *
 * @param[in]  p_extend               Pointer to Timer B extended configuration.
 **********************************************************************************************************************/
static void r_atu_timerb_irq_disable (atu_timerb_extended_cfg_t const * const p_extend)
{
    /* Disable ICIB0 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_disable(&p_extend->tierb_irq.icib0);

    /* Disable CMIB0 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_disable(&p_extend->tierb_irq.cmib0);

    /* Disable CMIB1 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_disable(&p_extend->tierb_irq.cmib1);

    /* Disable CMIB6 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_disable(&p_extend->tierb_irq.cmib6);

    /* Disable CMIB10 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_disable(&p_extend->tierb_irq.cmib10);

    /* Disable CMIB11 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_disable(&p_extend->tierb_irq.cmib11);

    /* Disable CMIB12 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_disable(&p_extend->tierb_irq.cmib12);

    /* Disable CMIB6M CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_disable(&p_extend->tierb_irq.cmib6m);

    /* Disable CMIB66M CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_disable(&p_extend->tierb_irq.cmib66m);

    /* Disable ICI2B0 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_disable(&p_extend->tier2b_irq.ici2b0);

    /* Disable CMI2B0 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_disable(&p_extend->tier2b_irq.cmi2b0);

    /* Disable CMI2B1 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_disable(&p_extend->tier2b_irq.cmi2b1);

    /* Disable CMI2B10 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_disable(&p_extend->tier2b_irq.cmi2b10);

    /* Disable CMI2B11 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_disable(&p_extend->tier2b_irq.cmi2b11);

    /* Disable CMI2B12 CPU interrupt, if configured. */
    r_atu_timerb_irq_cfg_disable(&p_extend->tier2b_irq.cmi2b12);
}

/*******************************************************************************************************************//**
 * Enables one CPU interrupt if a valid vector and priority are configured.
 *
 * @param[in]  p_instance_ctrl        Instance control block used as ISR context.
 * @param[in]  p_irq_cfg              Interrupt vector and priority configuration.
 **********************************************************************************************************************/
static void r_atu_timerb_irq_cfg_enable (atu_timerb_instance_ctrl_t * const p_instance_ctrl,
                                         atu_timerb_irq_cfg_t const * const p_irq_cfg)
{
    if ((p_irq_cfg->irq >= (IRQn_Type) 0) && (BSP_IRQ_DISABLED != p_irq_cfg->ipl)) /* PRQA S 4332 # Advisory R-10.5 */
    {
        R_BSP_IrqCfgEnable(p_irq_cfg->irq, p_irq_cfg->ipl, p_instance_ctrl);
    }
}

/*******************************************************************************************************************//**
 * Disables one CPU interrupt if a valid vector is configured.
 *
 * @param[in]  p_irq_cfg              Interrupt vector and priority configuration.
 **********************************************************************************************************************/
static void r_atu_timerb_irq_cfg_disable (atu_timerb_irq_cfg_t const * const p_irq_cfg)
{
    if (p_irq_cfg->irq >= (IRQn_Type) 0) /* PRQA S 4332 # Advisory R-10.5 */
    {
        R_BSP_IrqDisable(p_irq_cfg->irq);
    }
}

/*******************************************************************************************************************//**
 * Clears registers configured by Timer B driver.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 **********************************************************************************************************************/
static void r_atu_timerb_registers_clear (atu_timerb_instance_ctrl_t * const p_instance_ctrl)
{
    R_ATU_TIMER_B_Type * p_reg = p_instance_ctrl->p_reg;

    /* Disable TIERB interrupts. */
    p_reg->TIERB = ATU_TIMERB_CLEAR_VALUE;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable TIER2B interrupts. */
    p_reg->TIER2B = ATU_TIMERB_CLEAR_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear TSRB and TSR2B flags. */
    r_atu_timerb_all_status_flags_clear(p_instance_ctrl);

    /* Clear Timer Control Register B. */
    p_reg->TCRB = ATU_TIMERB_CLEAR_VALUE;                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear Timer I/O Control Register B. */
    p_reg->TIORB = ATU_TIMERB_CLEAR_VALUE;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear sequencer control register. */
    p_reg->TSEQCRB = ATU_TIMERB_CLEAR_VALUE;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear Timer Interrupt Control Register B. */
    p_reg->TICRB = ATU_TIMERB_CLEAR_VALUE;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear Channel Select Register B. */
    p_reg->CHSELBR = ATU_TIMERB_CLEAR_VALUE;                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear TCNTB4 control register. */
    p_reg->TCNT4CRB = ATU_TIMERB_CLEAR_VALUE;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear Timer Control Register BS1. */
    p_reg->TCRBS1 = ATU_TIMERB_CLEAR_VALUE;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear Timer Control Register BS2. */
    p_reg->TCRBS2 = ATU_TIMERB_CLEAR_VALUE;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Restore block 0 edge-interval counter and compare registers to reset values. */
    p_reg->TCNTB0_b.CNTB0 = ATU_TIMERB_TCNTB0_RESET_VALUE;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->OCRB0          = ATU_TIMERB_OCRB0_RESET_VALUE;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->TCNTB1_b.CNTB1 = ATU_TIMERB_TCNTB1_RESET_VALUE;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->OCRB1          = ATU_TIMERB_OCRB1_10_11_12_RESET_VALUE;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->OCRB10         = ATU_TIMERB_OCRB1_10_11_12_RESET_VALUE;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->OCRB11         = ATU_TIMERB_OCRB1_10_11_12_RESET_VALUE;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->OCRB12         = ATU_TIMERB_OCRB1_10_11_12_RESET_VALUE;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Restore block 1 edge-interval counter and compare registers to reset values. */
    p_reg->TCNTB0S1_b.CNTB0S1 = ATU_TIMERB_TCNTB0_RESET_VALUE;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->OCRB0S1            = ATU_TIMERB_OCRB0_RESET_VALUE;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->TCNTB1S1_b.CNTB1S1 = ATU_TIMERB_TCNTB1_RESET_VALUE;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->OCRB1S1            = ATU_TIMERB_OCRB1_10_11_12_RESET_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->OCRB10S1           = ATU_TIMERB_OCRB1_10_11_12_RESET_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->OCRB11S1           = ATU_TIMERB_OCRB1_10_11_12_RESET_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->OCRB12S1           = ATU_TIMERB_OCRB1_10_11_12_RESET_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Restore block 2 edge-interval counter and compare registers to reset values. */
    p_reg->TCNTB0S2_b.CNTB0S2 = ATU_TIMERB_TCNTB0_RESET_VALUE;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->OCRB0S2            = ATU_TIMERB_OCRB0_RESET_VALUE;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->TCNTB1S2_b.CNTB1S2 = ATU_TIMERB_TCNTB1_RESET_VALUE;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->OCRB1S2            = ATU_TIMERB_OCRB1_10_11_12_RESET_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->OCRB10S2           = ATU_TIMERB_OCRB1_10_11_12_RESET_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->OCRB11S2           = ATU_TIMERB_OCRB1_10_11_12_RESET_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_reg->OCRB12S2           = ATU_TIMERB_OCRB1_10_11_12_RESET_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    for (uint8_t index = 0U; index < ATU_TIMERB_RECRB_NUM; index++)
    {
        /* Clear record register. */
        p_reg->RECRB[index] = ATU_TIMERB_CLEAR_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    for (uint8_t index = 0U; index < ATU_TIMERB_RECORD_BACKUP_NUM; index++)
    {
        /* Clear record backup register. */
        p_reg->RBURB[index] = ATU_TIMERB_CLEAR_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    for (uint8_t index = 0U; index < ATU_TIMERB_SEQUENCER_STATE_NUM; index++)
    {
        /* Restore sequencer transition compare register to reset value. */
        p_reg->OCRB20_43[index] = ATU_TIMERB_OCRB20_43_RESET_VALUE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Restore sequencer correction formula definition register to reset value. */
        p_reg->TEPCFB[index] = ATU_TIMERB_TEPCFB_RESET_VALUE;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    for (uint8_t index = 0U; index < ATU_TIMERB_SEQUENCER_ENABLE_REG_NUM; index++)
    {
        /* Clear sequencer transition enable register. */
        p_reg->TSEQENB[index] = ATU_TIMERB_CLEAR_VALUE;                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Clear sequencer formula enable register. */
        p_reg->TEPCFENB[index] = ATU_TIMERB_CLEAR_VALUE;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Clear load register. */
    p_reg->LDB = ATU_TIMERB_LDB_RESET_VALUE;                                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear reload register. */
    p_reg->RLDB = ATU_TIMERB_RLDB_RESET_VALUE;                                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear reloadable counter. */
    p_reg->TCNTB2 = ATU_TIMERB_TCNTB2_RESET_VALUE;                                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Restore PIMR1 to reset value. */
    p_reg->PIMR1 = ATU_TIMERB_PIMR_RESET_VALUE;                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Restore PIMR2 to reset value. */
    p_reg->PIMR2 = ATU_TIMERB_PIMR_RESET_VALUE;                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear multiplied clock counter B6. */
    p_reg->TCNTB6 = ATU_TIMERB_TCNTB6_RESET_VALUE;                                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Restore B6M multiplication setting to reset value. */
    p_reg->RARB6 = ATU_TIMERB_RARB6_RESET_VALUE;                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear frequency-multiplied clock counter B6M. */
    p_reg->TCNTB6M = ATU_TIMERB_TCNTB6M_RESET_VALUE;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Restore AGCK1 compare register to reset value. */
    p_reg->OCRB6 = ATU_TIMERB_OCRB6_7_8_RESET_VALUE;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Restore CMFB6 clear compare register to reset value. */
    p_reg->OCRB7 = ATU_TIMERB_OCRB6_7_8_RESET_VALUE;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear correction event counter B3. */
    p_reg->TCNTB3 = ATU_TIMERB_TCNTB3_RESET_VALUE;                                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear multiplied-and-corrected clock counter B4. */
    p_reg->TCNTB4 = ATU_TIMERB_TCNTB4_RESET_VALUE;                                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Restore correction generating counter B5 to reset field value. */
    p_reg->TCNTB5_b.CNTB5 = ATU_TIMERB_TCNTB5_RESET_FIELD_VALUE;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear correction control register. */
    p_reg->TCCRB = ATU_TIMERB_CLEAR_VALUE;                                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear correcting counter clear register. */
    p_reg->TCCLRB = ATU_TIMERB_CLEAR_VALUE;                                                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Restore TCNTB3 clear compare register to reset value. */
    p_reg->OCRB8 = ATU_TIMERB_OCRB6_7_8_RESET_VALUE;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

static void r_atu_timerb_all_status_flags_clear (atu_timerb_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    R_ATU_TIMER_B_Type * p_reg = p_instance_ctrl->p_reg;

    /* Clear TSRB flags. */
    p_reg->TSCRB = R_ATU_TIMER_B_TSCRB_ALL_FLAGS_Msk;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear TSR2B flags. */
    p_reg->TSCR2B = R_ATU_TIMER_B_TSCR2B_ALL_FLAGS_Msk;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Clears the Timer B status flag corresponding to an ISR source.
 **********************************************************************************************************************/
static void r_atu_timerb_status_flag_clear (atu_timerb_instance_ctrl_t * const p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                            atu_timerb_isr_source_t const      source)
{
    R_ATU_TIMER_B_Type * p_reg = p_instance_ctrl->p_reg;

    switch (source)
    {
        case ATU_TIMERB_ISR_SOURCE_ICIB0:
        {
            p_reg->TSCRB_b.ICFCB0 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERB_ISR_SOURCE_CMIB0:
        {
            p_reg->TSCRB_b.CMFCB0 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERB_ISR_SOURCE_CMIB1:
        {
            p_reg->TSCRB_b.CMFCB1 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERB_ISR_SOURCE_CMIB6:
        {
            p_reg->TSCRB_b.CMFCB6 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERB_ISR_SOURCE_CMIB10:
        {
            p_reg->TSCRB_b.CMFCB10 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERB_ISR_SOURCE_CMIB11:
        {
            p_reg->TSCRB_b.CMFCB11 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERB_ISR_SOURCE_CMIB12:
        {
            p_reg->TSCRB_b.CMFCB12 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERB_ISR_SOURCE_CMIB6M:
        {
            p_reg->TSCRB_b.CMFCB6M = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERB_ISR_SOURCE_CMIB66M:
        {
            /*
             * CMFB6E is generated from CMFB6 and CMFB6M according to TICRB.IREGB6E.
             * Clear the final extended flag and its component flags together so that
             * the next B6 extended condition can be detected from a clean state.
             */
            p_reg->TSCRB_b.CMFCB6  = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_reg->TSCRB_b.CMFCB6M = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_reg->TSCRB_b.CMFCB6E = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERB_ISR_SOURCE_ICI2B0:
        {
            p_reg->TSCR2B_b.ICFC2B0 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERB_ISR_SOURCE_CMI2B0:
        {
            p_reg->TSCR2B_b.CMFC2B0 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERB_ISR_SOURCE_CMI2B1:
        {
            p_reg->TSCR2B_b.CMFC2B1 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERB_ISR_SOURCE_CMI2B10:
        {
            p_reg->TSCR2B_b.CMFC2B10 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERB_ISR_SOURCE_CMI2B11:
        {
            p_reg->TSCR2B_b.CMFC2B11 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case ATU_TIMERB_ISR_SOURCE_CMI2B12:
        {
            p_reg->TSCR2B_b.CMFC2B12 = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        default:                           /* PRQA S 2016 # DP_MSR_R-16.4_UC1 */
        {
            break;
        }
    }
}

/*******************************************************************************************************************//**
 * Reads capture value corresponding to an ISR source, if applicable.
 **********************************************************************************************************************/
static uint32_t r_atu_timerb_capture_get (atu_timerb_instance_ctrl_t * const p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                          atu_timerb_isr_source_t const      source)
{
    uint32_t capture = 0U;

    if (ATU_TIMERB_ISR_SOURCE_ICIB0 == source)
    {
        /* Read ICRB0 capture value. */
        capture = p_instance_ctrl->p_reg->ICRB0_b.ICB0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else if (ATU_TIMERB_ISR_SOURCE_ICI2B0 == source)
    {
        /* Read delayed ICRB0 capture value. */
        capture = p_instance_ctrl->p_reg->DICRB0_b.ICB0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* No capture value for compare-match sources. */
    }

    return capture;
}

/*******************************************************************************************************************//**
 * Calls user callback.
 **********************************************************************************************************************/
static void r_atu_timerb_call_callback (atu_timerb_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Setup parameters for the user-supplied callback function. */
    timer_callback_args_t callback_args;

    /* Store callback arguments in memory provided by user if available.  This allows callback arguments to be
     * stored in non-secure memory so they can be accessed by a non-secure callback function. */
    timer_callback_args_t * p_args = p_ctrl->p_callback_memory;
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
    p_args->capture   = capture;
    p_args->p_context = p_ctrl->p_context;

    p_ctrl->p_callback(p_args);

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = callback_args;
    }
}

/***********************************************************************************************************************
 * Interrupt service routines.
 *
 * Timer B callback event mapping:
 * - ICIB0/ICI2B0    : TIMER_EVENT_INPUT_CAPTURE
 * - CMIB0/CMI2B0    : TIMER_EVENT_COMPARE_MATCH_0
 * - CMIB1/CMI2B1    : TIMER_EVENT_COMPARE_MATCH_1
 * - CMIB6           : TIMER_EVENT_COMPARE_MATCH_6
 * - CMIB6M          : TIMER_EVENT_COMPARE_MATCH_8
 * - CMIB6E/CMIB66M  : TIMER_EVENT_COMPARE_MATCH_9
 * - CMIB10/CMI2B10  : TIMER_EVENT_COMPARE_MATCH_10
 * - CMIB11/CMI2B11  : TIMER_EVENT_COMPARE_MATCH_11
 * - CMIB12/CMI2B12  : TIMER_EVENT_COMPARE_MATCH_12
 *
 **********************************************************************************************************************/
static void r_atu_timerb_isr (atu_timerb_isr_source_t source, timer_event_t event)
{
    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);
    atu_timerb_instance_ctrl_t * p_instance_ctrl = (atu_timerb_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    /* Read capture value if this interrupt source has capture data. */
    uint32_t capture = r_atu_timerb_capture_get(p_instance_ctrl, source);

    /* Clear Timer B status flag for this interrupt source. */
    r_atu_timerb_status_flag_clear(p_instance_ctrl, source);

    /* Invoke callback if configured. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        r_atu_timerb_call_callback(p_instance_ctrl, event, capture);
    }
}

BSP_INTERRUPT_ATTRIBUTE void atu_timerb_icib0_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE;
    r_atu_timerb_isr(ATU_TIMERB_ISR_SOURCE_ICIB0, TIMER_EVENT_INPUT_CAPTURE);
    FSP_CONTEXT_RESTORE;
}

BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmib0_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE;
    r_atu_timerb_isr(ATU_TIMERB_ISR_SOURCE_CMIB0, TIMER_EVENT_COMPARE_MATCH_0);
    FSP_CONTEXT_RESTORE;
}

BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmib1_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE;
    r_atu_timerb_isr(ATU_TIMERB_ISR_SOURCE_CMIB1, TIMER_EVENT_COMPARE_MATCH_1);
    FSP_CONTEXT_RESTORE;
}

BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmib6_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE;
    r_atu_timerb_isr(ATU_TIMERB_ISR_SOURCE_CMIB6, TIMER_EVENT_COMPARE_MATCH_6);
    FSP_CONTEXT_RESTORE;
}

BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmib10_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE;
    r_atu_timerb_isr(ATU_TIMERB_ISR_SOURCE_CMIB10, TIMER_EVENT_COMPARE_MATCH_10);
    FSP_CONTEXT_RESTORE;
}

BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmib11_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE;
    r_atu_timerb_isr(ATU_TIMERB_ISR_SOURCE_CMIB11, TIMER_EVENT_COMPARE_MATCH_11);
    FSP_CONTEXT_RESTORE;
}

BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmib12_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE;
    r_atu_timerb_isr(ATU_TIMERB_ISR_SOURCE_CMIB12, TIMER_EVENT_COMPARE_MATCH_12);
    FSP_CONTEXT_RESTORE;
}

BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmib6m_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE;
    r_atu_timerb_isr(ATU_TIMERB_ISR_SOURCE_CMIB6M, TIMER_EVENT_COMPARE_MATCH_8);
    FSP_CONTEXT_RESTORE;
}

BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmib66m_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE;
    r_atu_timerb_isr(ATU_TIMERB_ISR_SOURCE_CMIB66M, TIMER_EVENT_COMPARE_MATCH_9);
    FSP_CONTEXT_RESTORE;
}

BSP_INTERRUPT_ATTRIBUTE void atu_timerb_ici2b0_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE;
    r_atu_timerb_isr(ATU_TIMERB_ISR_SOURCE_ICI2B0, TIMER_EVENT_INPUT_CAPTURE);
    FSP_CONTEXT_RESTORE;
}

BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmi2b0_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE;
    r_atu_timerb_isr(ATU_TIMERB_ISR_SOURCE_CMI2B0, TIMER_EVENT_COMPARE_MATCH_0);
    FSP_CONTEXT_RESTORE;
}

BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmi2b1_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE;
    r_atu_timerb_isr(ATU_TIMERB_ISR_SOURCE_CMI2B1, TIMER_EVENT_COMPARE_MATCH_1);
    FSP_CONTEXT_RESTORE;
}

BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmi2b10_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE;
    r_atu_timerb_isr(ATU_TIMERB_ISR_SOURCE_CMI2B10, TIMER_EVENT_COMPARE_MATCH_10);
    FSP_CONTEXT_RESTORE;
}

BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmi2b11_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE;
    r_atu_timerb_isr(ATU_TIMERB_ISR_SOURCE_CMI2B11, TIMER_EVENT_COMPARE_MATCH_11);
    FSP_CONTEXT_RESTORE;
}

BSP_INTERRUPT_ATTRIBUTE void atu_timerb_cmi2b12_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE;
    r_atu_timerb_isr(ATU_TIMERB_ISR_SOURCE_CMI2B12, TIMER_EVENT_COMPARE_MATCH_12);
    FSP_CONTEXT_RESTORE;
}
