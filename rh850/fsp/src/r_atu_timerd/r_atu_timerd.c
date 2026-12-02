/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_atu_timerd.h"              /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define REG_1_BIT                       (0x01U)
#define REG_2_BIT                       (0x03U)
#define REG_3_BIT                       (0x07U)
#define REG_4_BIT                       (0x0FU)
#define REG_31_BIT                      (0x7FFFFFFFU)
#define RESET_0                         (0x00000000U)
#define RESET_F                         (0xFFFFFFFFU)
#define RESET_PULSE_COUNT               (0x01U)
#define CHANNEL_0                       (0U)
#define CHANNEL_1                       (1U)
#define CHANNEL_2                       (2U)
#define CHANNEL_3                       (3U)
#define INTERRUPT_SEL_ALL               (5U)
#define CLEAR_DOWN_COUNTER              (0x11U)
#define ATU_TIMERD_MAX_PULSE_COUNT      (0xFU)                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define ATU_TIMERD_MAX_ADJUST_COUNT     (0xFU)                                                                     /* PRQA S 1534 # Advisory R-2.5 */
#define ATU_TIMERD_ALL_COUNTER_START    (0x1U)
#define ATU_TIMERD_IS_VALID_PULSE_COUNT(value)     ((value) <= (ATU_TIMERD_MAX_PULSE_COUNT))                       /* PRQA S 3472, 1534 # Advisory D-4.9, Advisory R-2.5 */
#define ATU_TIMERD_IS_VALID_ADJUST_COUNT(value)    (((value) >= 1U) && ((value) <= (ATU_TIMERD_MAX_ADJUST_COUNT))) /* PRQA S 3472, 1534 # Advisory D-4.9, Advisory R-2.5 */
#define ATU_TIMERD_IS_VALID_ADJUST_VALUE(value)    (((value) >= (-2048)) && ((value) <= 2047))                     /* PRQA S 3472, 1534 # Advisory D-4.9, Advisory R-2.5 */
#define ATU_TIMERD_SHIFT_CLEAR_CMP_FLAG(value)     ((((uint32_t) (value) + 1U) * 8U) - 1U)                         /* PRQA S 3472 # Advisory D-4.9 */
#define ATU_TIMERD_INT_SEL_OFFSET       (16U)

/** "ATUD" in ASCII, used to determine if channel is open. */
#define ATU_TIMERD_OPEN                 (0x41545544U)

/* Memory address of DNFA control and enable registers for ATU units . */

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void r_atu_timerd_common_open(atu_timerd_instance_ctrl_t * const p_instance_ctrl,
                                     timer_cfg_t const * const          p_cfg);
static fsp_err_t r_atu_timerd_hardware_initialize(atu_timerd_instance_ctrl_t * const p_instance_ctrl,
                                                  timer_cfg_t const * const          p_cfg);
static void r_atu_timerd_compare_control_register_set(atu_timerd_instance_ctrl_t * const p_instance_ctrl);
static void r_atu_timerd_min_guard_register_set(atu_timerd_instance_ctrl_t * const p_instance_ctrl);
static void r_atu_timerd_upperlimit_register_set(atu_timerd_instance_ctrl_t * const p_instance_ctrl);
static void r_atu_timerd_output_compare_register_set(atu_timerd_instance_ctrl_t * const p_instance_ctrl);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void atu_timerd_int_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* ATU Timer D implementation of timer interface. */
const timer_api_t g_timer_on_atu_timerd =            /* PRQA S 1533 # Advisory R-8.9 */
{
    .open            = R_ATU_TIMERD_Open,            /* PRQA S 3635 # Advisory R-17.12 */
    .start           = R_ATU_TIMERD_Start,           /* PRQA S 3635 # Advisory R-17.12 */
    .stop            = R_ATU_TIMERD_Stop,            /* PRQA S 3635 # Advisory R-17.12 */
    .enable          = R_ATU_TIMERD_Enable,          /* PRQA S 3635 # Advisory R-17.12 */
    .disable         = R_ATU_TIMERD_Disable,         /* PRQA S 3635 # Advisory R-17.12 */
    .reset           = R_ATU_TIMERD_Reset,           /* PRQA S 3635 # Advisory R-17.12 */
    .periodSet       = R_ATU_TIMERD_PeriodSet,       /* PRQA S 3635 # Advisory R-17.12 */
    .dutyCycleSet    = R_ATU_TIMERD_DutyCycleSet,    /* PRQA S 3635 # Advisory R-17.12 */
    .compareMatchSet = R_ATU_TIMERD_CompareMatchSet, /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet         = R_ATU_TIMERD_InfoGet,         /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet       = R_ATU_TIMERD_StatusGet,       /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet     = R_ATU_TIMERD_CallbackSet,     /* PRQA S 3635 # Advisory R-17.12 */
    .close           = R_ATU_TIMERD_Close,           /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup ATU_TIMERD
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/*******************************************************************************************************************//**
 * Initializes the timer module and applies configurations.
 *
 * The ATU implementation of the general timer can accept a atu_timerd_extended_cfg_t extension parameter.
 *
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                   Initialization was successful.
 * @retval FSP_ERR_ASSERTION             A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN          Module is already open.
 * @retval FSP_ERR_INVALID_ARGUMENT      Peer channel for multishot sync is NULL.
 * @retval FSP_ERR_INVALID_DATA          Peer channel counter clock is invalid
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    atu_timerd_instance_ctrl_t * p_instance_ctrl = (atu_timerd_instance_ctrl_t *) p_ctrl;  /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERD_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif
    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if ((ATU_TIMERD_MULTISHOT_CHANNEL_INDEPENDENT != p_extend->channel_sync) && (p_extend->peer_channel == NULL))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    /* Initializes control structure. */
    r_atu_timerd_common_open(p_instance_ctrl, p_cfg);

    (void) memset(&p_instance_ctrl->multishot_ctrl, 0, sizeof(atu_timerd_multishot_ctrl_t));

    /* Performs hardware initialization of the ATU_TIMERD. */
    err = r_atu_timerd_hardware_initialize(p_instance_ctrl, p_cfg);

    if (err != FSP_SUCCESS)
    {
        return err;
    }

    /* Enable interrupts. */
    if (p_cfg->cycle_end_irq >= (IRQn_Type) 0) /* PRQA S 4332 # Advisory R-10.5 */
    {
        R_BSP_IrqCfgEnable(p_cfg->cycle_end_irq, p_cfg->cycle_end_ipl, p_instance_ctrl);

        if (p_extend->operation_mode == ATU_TIMERD_MULTISHOT_PULSE_MODE)
        {
            switch (p_extend->subblock)
            {
                case 0:
                {
                    R_BSP_IrqCfgEnable((IRQn_Type) VECTOR_NUMBER_INTATUMULTID0, p_cfg->cycle_end_ipl, p_instance_ctrl); /* PRQA S 4332 # Advisory R-10.5 */
                    break;
                }

                case 1:
                {
                    R_BSP_IrqCfgEnable((IRQn_Type) VECTOR_NUMBER_INTATUMULTID1, p_cfg->cycle_end_ipl, p_instance_ctrl); /* PRQA S 4332 # Advisory R-10.5 */
                    break;
                }

#if (BSP_MCU_R7F70254x)                                                                                                 /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
                case 2:
                {
                    R_BSP_IrqCfgEnable((IRQn_Type) VECTOR_NUMBER_INTATUMULTID2, p_cfg->cycle_end_ipl, p_instance_ctrl); /* PRQA S 4332 # Advisory R-10.5 */
                    break;
                }

                case 3:
                {
                    R_BSP_IrqCfgEnable((IRQn_Type) VECTOR_NUMBER_INTATUMULTID3, p_cfg->cycle_end_ipl, p_instance_ctrl); /* PRQA S 4332 # Advisory R-10.5 */
                    break;
                }

                case 4:
                {
                    R_BSP_IrqCfgEnable((IRQn_Type) VECTOR_NUMBER_INTATUMULTID4, p_cfg->cycle_end_ipl, p_instance_ctrl); /* PRQA S 4332 # Advisory R-10.5 */
                    break;
                }

                case 5:
                {
                    /* Do nothing */
                    break;
                }
#endif
                default:
                {
                    /* Do nothing */
                    break;
                }
            }
        }
    }

    p_instance_ctrl->open = ATU_TIMERD_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * Stops timer.
 *
 * @note Timer D stop control affects the shared counter in the selected subblock.
 *       Stopping this instance stops the counter for all channels in that subblock.
 *
 * Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS                   Timer successfully stopped.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_Stop (timer_ctrl_t * const p_ctrl)                                             /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerd_instance_ctrl_t const * p_instance_ctrl = (atu_timerd_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t subblock = p_extend->subblock;

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    uint32_t atu_reg = (uint32_t) p_instance_ctrl->p_reg->TSTRD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint16_t mask =
        (uint16_t) ((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_TSTRD_STRD0_Pos + ((uint32_t) subblock * 1U)));

    if ((p_instance_ctrl->p_reg->TSTRD & mask) != 0U) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* TSTRD -> STRD11-0 Counter Dx Start (Disable down counter, Start CNT1 and CTN2) */
        atu_reg &= ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_TSTRD_STRD0_Pos + ((uint32_t) subblock * 1U)));

        p_instance_ctrl->p_reg->TSTRD = (uint16_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        atu_reg = 0;
    }
    else
    {
        /* Channel already stopped - no action required */
    }

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Starts timer.
 *
 * @note Timer D start control affects the shared counter in the selected subblock.
 *       Starting this instance starts the counter for all channels in that subblock.
 *
 * Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS                 Timer successfully started.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_Start (timer_ctrl_t * const p_ctrl)                                            /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerd_instance_ctrl_t const * p_instance_ctrl = (atu_timerd_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#else
    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#endif

    uint8_t channel = p_instance_ctrl->p_cfg->channel;

    uint8_t subblock = p_extend->subblock;

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    uint32_t atu_reg = (uint32_t) p_instance_ctrl->p_reg->TSTRD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TSTRD -> STRD11-0 Counter Dx Start (Enable down counter, Start CNT1 and CTN2) */
    atu_reg |=
        ((uint32_t) ATU_TIMERD_ALL_COUNTER_START <<
         ((uint32_t) R_ATU_TIMER_D_TSTRD_STRD0_Pos + ((uint32_t) subblock * 1U)));

    p_instance_ctrl->p_reg->TSTRD = (uint16_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    FSP_CRITICAL_SECTION_EXIT;

    if (ATU_TIMERD_MULTISHOT_PULSE_MODE == p_extend->operation_mode)
    {
        if (ATU_TIMERD_MULTISHOT_CHANNEL_INDEPENDENT != p_extend->channel_sync)
        {
            atu_reg |= (p_instance_ctrl->multishot_ctrl.peer_channel_mask);
        }
        else
        {
            /* MPTRGDx -> MPSTDx3-x0 Multi-Shot Pulse Operation Start Enable */
            atu_reg |=
                ((uint32_t) REG_1_BIT <<
                 ((uint32_t) R_ATU_TIMER_D_MULTI_SB_MPTRGD_MPSTDx0_Pos + ((uint32_t) channel * 8U)));
        }

        p_instance_ctrl->p_reg_mul->SB[subblock].MPTRGD = atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        atu_reg = 0;
    }
    else
    {
        if ((ATUD_TIMERD_DOWN_COUNTER_START == p_extend->down_counter_manual_start) &&
            (ATU_TIMERD_ALL_COUNTER_START != 0U))
        {
            atu_reg = p_instance_ctrl->p_reg->SB[subblock].DSTRD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* DSTRDx -> DSTDx3-x0 Down Counter Start */
            atu_reg |=
                ((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_DSTRD_DSTDx0_Pos + ((uint32_t) channel * 1U)));

            p_instance_ctrl->p_reg->SB[subblock].DSTRD = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            atu_reg = 0;
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Enables operational features and loads optional range compare/upper-limit settings.
 *
 * Implements @ref timer_api_t::enable.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_Enable (timer_ctrl_t * const p_ctrl)                                           /* PRQA S 1505 # Advisory R-8.7 */
{
    atu_timerd_instance_ctrl_t const * p_instance_ctrl = (atu_timerd_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t atu_reg = (0U);

    uint8_t subblock = p_extend->subblock;

    uint8_t channel = p_instance_ctrl->p_cfg->channel;

    if (ATU_TIMERD_MULTISHOT_PULSE_MODE == p_extend->operation_mode)
    {
        atu_reg = p_instance_ctrl->p_reg_mul->SB[subblock].MPCRD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* MPCRDx -> MPENDx3-x0 Enable multi-shot pulse function */
        if (ATU_TIMERD_MULTISHOT_CHANNEL_INDEPENDENT != p_extend->channel_sync)
        {
            atu_reg |= (p_instance_ctrl->multishot_ctrl.peer_channel_mask);
        }
        else
        {
            atu_reg |=
                ((uint32_t) REG_1_BIT <<
                 ((uint32_t) R_ATU_TIMER_D_MULTI_SB_MPCRD_MPENDx0_Pos + ((uint32_t) channel * 8U)));
        }

        p_instance_ctrl->p_reg_mul->SB[subblock].MPCRD = atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        atu_reg = 0;
    }

    if ((p_extend->range_comparison_1D > 0U) || (p_extend->range_comparison_2D > 0U)) // Range comparison function enable
    {
        /* RCR1Dx -> RC1Dx Range Comparison Value Setting Register 1Dx*/
        atu_reg = (p_extend->range_comparison_1D);

        p_instance_ctrl->p_reg->SB[subblock].RCR1D = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        atu_reg = 0;

        /* RCR2Dx -> RC2Dx Range Comparison Value Setting Register 2Dx*/
        atu_reg = (p_extend->range_comparison_2D);

        p_instance_ctrl->p_reg->SB[subblock].RCR2D = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        atu_reg = 0;
    }
    else
    {
        r_atu_timerd_output_compare_register_set(p_ctrl); /* PRQA S 0317 # Advisory R-11.5 */
    }

    /*  Enable Upper-Limit value. */
    r_atu_timerd_upperlimit_register_set(p_ctrl);         /* PRQA S 0317 # Advisory R-11.5 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set pulse for multishot mode.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval  FSP_ERR_INVALID_ARGUMENT     The pulse count value is out of range.
 * @retval  FSP_ERR_UNSUPPORTED          Operation mode is unsupported.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_PulseSet (timer_ctrl_t * const        p_ctrl,                      /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                 uint8_t                     pulse_count,
                                 atu_timerd_pulse_timing_t * pulse_array)
{
    atu_timerd_instance_ctrl_t * p_instance_ctrl = (atu_timerd_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(ATU_TIMERD_MULTISHOT_PULSE_MODE == p_extend->operation_mode, FSP_ERR_UNSUPPORTED);
    FSP_ERROR_RETURN(ATU_TIMERD_IS_VALID_PULSE_COUNT(pulse_count), FSP_ERR_INVALID_ARGUMENT);                          /* PRQA S 3469 # Advisory D-4.9 */
#else
    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#endif

    uint8_t channel = p_instance_ctrl->p_cfg->channel;

    uint8_t subblock = p_extend->subblock;

    if ((ATU_TIMERD_MULTISHOT_PULSE_MODE == p_extend->operation_mode))
    {
        /* Store pulse data so it can be retrieved later. */
        p_instance_ctrl->multishot_ctrl.p_pulse_data      = pulse_array;
        p_instance_ctrl->multishot_ctrl.total_pulses      = pulse_count;
        p_instance_ctrl->multishot_ctrl.current_pulse_idx = 0;
        p_instance_ctrl->multishot_ctrl.sequence_active   = ATU_SEQUENCE_ACTIVE;
    }

    r_atu_timerd_compare_control_register_set(p_ctrl); /* PRQA S 0317 # Advisory R-11.5 */

    if ((ATU_TIMERD_MULTISHOT_PULSE_MODE == p_extend->operation_mode) &&
        (p_instance_ctrl->multishot_ctrl.sequence_active == ATU_SEQUENCE_ACTIVE))
    {
        /* MPNSRDx Multi-Shot Pulse Count Setting Register Dx */
        /* MPNSRDx3-x0 Multi-Shot Pulse Count Setting Bit Dx3-x0 */

        p_instance_ctrl->p_reg_mul->SB[subblock].C1[channel].MPNSRD = pulse_count; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Adjust value ON in operation of multishot mode.
 *
 * @retval FSP_SUCCESS                   Callback updated successfully.
 * @retval FSP_ERR_ASSERTION             A required pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN              The control block has not been opened.
 * @retval FSP_ERR_UNSUPPORTED           Operation mode is unsupported.
 * @retval FSP_ERR_INVALID_ARGUMENT      The adjust value or adjust count is out of range.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_AdjustON (timer_ctrl_t * const p_ctrl, int16_t adjust_val_on, uint8_t adjust_num_on) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    atu_timerd_instance_ctrl_t const * p_instance_ctrl = (atu_timerd_instance_ctrl_t const *) p_ctrl;       /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    atu_timerd_extended_cfg_t * p_extend = (atu_timerd_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
    FSP_ERROR_RETURN(ATU_TIMERD_MULTISHOT_PULSE_MODE == p_extend->operation_mode, FSP_ERR_UNSUPPORTED);
    FSP_ERROR_RETURN(ATU_TIMERD_IS_VALID_ADJUST_VALUE(adjust_val_on), FSP_ERR_INVALID_ARGUMENT);           /* PRQA S 3469 # Advisory D-4.9 */
    FSP_ERROR_RETURN(ATU_TIMERD_IS_VALID_ADJUST_COUNT(adjust_num_on), FSP_ERR_INVALID_ARGUMENT);           /* PRQA S 3469 # Advisory D-4.9 */
#else
    atu_timerd_extended_cfg_t * p_extend = (atu_timerd_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
#endif

    uint8_t subblock = p_extend->subblock;

    if (ATU_TIMERD_MULTISHOT_PULSE_MODE == p_extend->operation_mode)
    {
        uint8_t channel = p_instance_ctrl->p_cfg->channel;

        /* Store the number of on pulses to adjust. */
        p_extend->number_adjust_on = adjust_num_on;

        /* Store the adjustment value of on pulses. */
        p_extend->adjust_value_on = adjust_val_on;

        uint32_t atu_reg = 0U;

        /* MPCODxy Multi-Shot Pulse Adjustment Register Dxy */
        /* ONCOCDxy Number of multi-shot pulses should be adjusted */
        atu_reg |= ((uint32_t) (adjust_num_on) << (uint32_t) R_ATU_TIMER_D_MULTI_SB_C2_MPCOD_ONCOCDxy_Pos);

        /* ONCOVDxy Adjustment value of on pulses */
        atu_reg |=
            (((uint32_t) (uint16_t) adjust_val_on & 0x0FFFU) <<
             (uint32_t) R_ATU_TIMER_D_MULTI_SB_C2_MPCOD_ONCOVDxy_Pos);

        p_instance_ctrl->p_reg_mul->SB[subblock].C2[channel].MPCOD &= ~(0xFFFF0000U);        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        p_instance_ctrl->p_reg_mul->SB[subblock].C2[channel].MPCOD |= atu_reg & 0xFFFF0000U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        atu_reg = 0;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Adjust value OFF in operation of multishot mode.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval  FSP_ERR_UNSUPPORTED          Operation mode is unsupported.
 * @retval  FSP_ERR_INVALID_ARGUMENT     The adjust value or adjust count is out of range.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_AdjustOFF (timer_ctrl_t * const p_ctrl, int16_t adjust_val_off, uint8_t adjust_num_off) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    atu_timerd_instance_ctrl_t const * p_instance_ctrl = (atu_timerd_instance_ctrl_t const *) p_ctrl;          /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    atu_timerd_extended_cfg_t * p_extend = (atu_timerd_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
    FSP_ERROR_RETURN(ATU_TIMERD_MULTISHOT_PULSE_MODE == p_extend->operation_mode, FSP_ERR_UNSUPPORTED);
    FSP_ERROR_RETURN(ATU_TIMERD_IS_VALID_ADJUST_VALUE(adjust_val_off), FSP_ERR_INVALID_ARGUMENT);          /* PRQA S 3469 # Advisory D-4.9 */
    FSP_ERROR_RETURN(ATU_TIMERD_IS_VALID_ADJUST_COUNT(adjust_num_off), FSP_ERR_INVALID_ARGUMENT);          /* PRQA S 3469 # Advisory D-4.9 */
#else
    atu_timerd_extended_cfg_t * p_extend = (atu_timerd_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
#endif

    uint8_t subblock = p_extend->subblock;

    if (ATU_TIMERD_MULTISHOT_PULSE_MODE == p_extend->operation_mode)
    {
        uint8_t channel = p_instance_ctrl->p_cfg->channel;

        /* Store the number of on pulses to adjust. */
        p_extend->number_adjust_off = adjust_num_off;

        /* Store the adjustment value of on pulses. */
        p_extend->adjust_value_off = adjust_val_off;

        uint32_t atu_reg = 0U;

        /* MPCODxy Multi-Shot Pulse Adjustment Register Dxy */
        /* OFCOCDxy Number of multi-shot pulses should be adjusted */

        atu_reg |= ((uint32_t) (adjust_num_off) << (uint32_t) R_ATU_TIMER_D_MULTI_SB_C2_MPCOD_OFCOCDxy_Pos);

        /* OFCOVDxy Adjustment value of off pulses */
        atu_reg |=
            (((uint32_t) (uint16_t) adjust_val_off & 0x0FFFU) <<
             (uint32_t) R_ATU_TIMER_D_MULTI_SB_C2_MPCOD_OFCOVDxy_Pos);

        p_instance_ctrl->p_reg_mul->SB[subblock].C2[channel].MPCOD &= ~(0xFFFFU);        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        p_instance_ctrl->p_reg_mul->SB[subblock].C2[channel].MPCOD |= atu_reg & 0xFFFFU; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        atu_reg = 0;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Disables operational features and clears programmable registers related to
 * range compare, output compare, upper limits and multishot mode features.
 *
 * Implements @ref timer_api_t::disable.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_Disable (timer_ctrl_t * const p_ctrl)                              /* PRQA S 1505 # Advisory R-8.7 */
{
    atu_timerd_instance_ctrl_t * p_instance_ctrl = (atu_timerd_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t channel = (uint8_t) p_instance_ctrl->p_cfg->channel;

    uint8_t subblock = p_extend->subblock;

    /* Force stop multi-shot pulse */
    if (ATU_TIMERD_MULTISHOT_PULSE_MODE == p_extend->operation_mode)
    {
        /* MPCRDx -> MPENDx3-x0 Disable multi-shot pulse function */
        if (ATU_TIMERD_MULTISHOT_CHANNEL_INDEPENDENT != p_extend->channel_sync)
        {
            uint32_t sync_disable_reg = (uint32_t) p_instance_ctrl->p_reg_mul->SB[subblock].MPCRD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            sync_disable_reg &= ~(p_instance_ctrl->multishot_ctrl.peer_channel_mask);

            p_instance_ctrl->p_reg_mul->SB[subblock].MPCRD = sync_disable_reg;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            p_instance_ctrl->p_reg_mul->SB[subblock].MPCRD &=                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                              ~((uint32_t) REG_1_BIT <<
                                                                ((uint32_t) R_ATU_TIMER_D_MULTI_SB_MPCRD_MPENDx0_Pos +
                                                                 ((uint32_t) channel * 8U)));
        }

        /* Check if the capture registers update */
        if (p_instance_ctrl->multishot_ctrl.current_pulse_idx > 2U)
        {
            /* ONCAP1Dxy Input Capture Register ONCAP1Dxy */
            p_instance_ctrl->multishot_ctrl.disable_status.last_on_cap1 =
                p_instance_ctrl->p_reg->SB[subblock].C2[channel].ONCAP1D; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* ONCAP2Dxy Input Capture Register ONCAP2Dxy */
            p_instance_ctrl->multishot_ctrl.disable_status.last_on_cap2 =
                p_instance_ctrl->p_reg->SB[subblock].C2[channel].ONCAP2D; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* OFCAP1Dxy Input Capture Register OFCAP1Dx */
            p_instance_ctrl->multishot_ctrl.disable_status.last_off_cap1 =
                p_instance_ctrl->p_reg->SB[subblock].C2[channel].OFCAP1D; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* OFCAP2Dxy Input Capture Register OFCAP2Dx */
            p_instance_ctrl->multishot_ctrl.disable_status.last_off_cap2 =
                p_instance_ctrl->p_reg->SB[subblock].C2[channel].OFCAP2D; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* Disable/Stop the pulse sequence */
        p_instance_ctrl->multishot_ctrl.sequence_active = ATU_SEQUENCE_NOT_ACTIVE;
    }
    else
    {
        /* Range comparison function enable. */
        if ((p_extend->range_comparison_1D > 0U) || (p_extend->range_comparison_2D > 0U))
        {
            /* RCR1Dx -> RC1Dx Range Comparison Value Setting Register 1Dx*/
            p_instance_ctrl->p_reg->SB[subblock].RCR1D = RESET_0;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* RCR2Dx -> RC2Dx Range Comparison Value Setting Register 2Dx*/
            p_instance_ctrl->p_reg->SB[subblock].RCR2D = RESET_0;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* OCR1Dxy -> OC1Dxy Output Compare Registers 1Dxy */
        p_instance_ctrl->p_reg->SB[subblock].C1[channel].OCR1D = RESET_F; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* OCR2Dxy -> OC2Dxy Output Compare Registers 2Dxy */
        p_instance_ctrl->p_reg->SB[subblock].C1[channel].OCR2D = RESET_F; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* CUCR1Dx -> CUCR1Dx Counter Upper-Limit Setting Compare Register 1Dx */
        if ((ATU_TIMERD_CLEARING_UPPER_LIMIT_USE == p_extend->clearing_1_upper) &&
            (p_extend->counter_upper_1_value > 0U))
        {
            p_instance_ctrl->p_reg->SB[subblock].CUCR1D = RESET_F; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* CUCR2Dx -> CUCR2Dx Counter Upper-Limit Setting Compare Register 2Dx */
        if ((ATU_TIMERD_CLEARING_UPPER_LIMIT_USE == p_extend->clearing_2_upper) &&
            (p_extend->counter_upper_2_value > 0U))
        {
            p_instance_ctrl->p_reg->SB[subblock].CUCR2D = RESET_F; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets the period for the down counter.
 *
 * Implements @ref timer_api_t::periodSet.
 *
 * @param[in] p_ctrl                    Pointer to the control block.
 * @param[in] period_counts             Period value to write to DCNTD.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval  FSP_ERR_UNSUPPORTED          Operation mode is unsupported.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period_counts)          /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerd_instance_ctrl_t const * p_instance_ctrl = (atu_timerd_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(ATU_TIMERD_ONESHOT_PULSE_MODE == p_extend->operation_mode, FSP_ERR_UNSUPPORTED);
#else
    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#endif

    uint8_t channel = (uint8_t) p_instance_ctrl->p_cfg->channel;

    uint8_t subblock = p_extend->subblock;

    /* DCNTDxy - Timer Down Counters Dxy */
    p_instance_ctrl->p_reg->SB[subblock].C1[channel].DCNTD = period_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Resets internal state and counters according to the configuration.
 *
 * @note Reset control affects the shared counter in the selected subblock.
 *       Resetting this instance resets the counter for all channels in that subblock.
 *
 * Implements @ref timer_api_t::reset.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_Reset (timer_ctrl_t * const p_ctrl)                                            /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerd_instance_ctrl_t const * p_instance_ctrl = (atu_timerd_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t channel = (uint8_t) p_instance_ctrl->p_cfg->channel;

    uint8_t subblock = p_extend->subblock;

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /*  Range comparison function enable. */
    if ((p_extend->range_comparison_1D > 0U) || (p_extend->range_comparison_2D > 0U))
    {
        /* RCR1Dx -> RC1Dx Range Comparison Value Setting Register 1Dx*/
        p_instance_ctrl->p_reg->SB[subblock].RCR1D = RESET_0;                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* RCR2Dx -> RC2Dx Range Comparison Value Setting Register 2Dx*/
        p_instance_ctrl->p_reg->SB[subblock].RCR2D = RESET_0;                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* OCR1Dxy -> OC1Dxy Output Compare Registers 1Dxy */
        p_instance_ctrl->p_reg->SB[subblock].C1[channel].OCR1D = RESET_F;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* OCR2Dxy -> OC2Dxy Output Compare Registers 2Dxy */
        p_instance_ctrl->p_reg->SB[subblock].C1[channel].OCR2D = RESET_F;                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Restart Counter 1. */
    if (p_instance_ctrl->p_reg->SB[subblock].TCNT1D != (uint32_t) 0)                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_instance_ctrl->p_reg->SB[subblock].TCNT1D = RESET_0;                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Restart Counter 2. */
    if (p_instance_ctrl->p_reg->SB[subblock].TCNT2D != (uint32_t) 0)                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_instance_ctrl->p_reg->SB[subblock].TCNT2D = RESET_0;                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* DCNTDxy - Timer Down Counters Dxy */
    if (p_instance_ctrl->p_reg->SB[subblock].C1[channel].DCNTD != 0U)                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        if (p_extend->operation_mode == ATU_TIMERD_ONESHOT_PULSE_MODE)
        {
            p_instance_ctrl->p_reg->SB[subblock].C1[channel].DCNTD = p_instance_ctrl->p_cfg->period_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    /* Clear down counter wait flag and wait record flag status */
    p_instance_ctrl->p_reg->SB[subblock].DSCRD = (uint8_t) (CLEAR_DOWN_COUNTER << channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @ref timer_api_t::R_ATU_TIMERD_DutyCycleSet is not supported on the RH850 MCUs.
 *
 * @retval FSP_ERR_UNSUPPORTED           Function not supported in this implementation.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(duty_cycle_counts);
    FSP_PARAMETER_NOT_USED(pin);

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
 * @retval FSP_SUCCESS                   Count direction, frequency written to caller's structure successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_info or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info)             /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerd_instance_ctrl_t const * p_instance_ctrl = (atu_timerd_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_info);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t pclk_freq_hz = ATU_TIMERD_CFG_CLOCK;

    R_ATU_COMMON_Type const * p_reg_common = (R_ATU_COMMON_Type const *) R_ATU_COMMON;                                 /* PRQA S 0306 # Advisory R-11.4 */

    /* Get ATU clock divider. */
    uint16_t pclk_divisor    = (0U);
    uint32_t clock_frequency = (0U);

    switch (p_extend->down_counter_clk)
    {
        case ATU_TIMERD_CLOCK_CK1:
        {
            pclk_divisor    = p_reg_common->PSCR1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERD_CLOCK_CK2:
        {
            pclk_divisor    = p_reg_common->PSCR2; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERD_CLOCK_CK3:
        {
            pclk_divisor    = p_reg_common->PSCR3; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }

        case ATU_TIMERD_CLOCK_CK4:
        case ATU_TIMERD_CLOCK_CK5:
        {
            /*
             * Clock bus 4 and clock bus 5 may be sourced from external or module-generated
             * clocks. Their effective frequency cannot be calculated from the ATU prescaler
             * registers in this driver.
             */
            clock_frequency = 0U;
            break;
        }

        /* Case of ATU_TIMERG_OPERATION_CLOCK_BUS_LINE_0. */
        default:
        {
            pclk_divisor    = p_reg_common->PSCR0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            clock_frequency = (uint32_t) (pclk_freq_hz / ((uint32_t) pclk_divisor + 1U));
            break;
        }
    }

    /* Store count direction. */
    p_info->count_direction = TIMER_DIRECTION_DOWN;

    /* Store clock frequency. */
    p_info->clock_frequency = clock_frequency;

    /* Set to 0 to indicate N/A. */
    p_info->period_counts = 0;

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
fsp_err_t R_ATU_TIMERD_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status)       /* PRQA S 3673, 1505 # Advisory R-8.13, Advisory R-8.7 */
{
    atu_timerd_instance_ctrl_t const * p_instance_ctrl = (atu_timerd_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Save pointer to extended configuration structure. */
    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t subblock = p_extend->subblock;

    /* Get counter state. */
    p_status->state =
        ((p_instance_ctrl->p_reg->SB[subblock].TCNT1D == 0U) ? TIMER_STATE_STOPPED : TIMER_STATE_COUNTING); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get counter 1 value OSBR1D/TCNT1D. */
    p_status->counter = (uint32_t) p_instance_ctrl->p_reg->SB[subblock].TCNT1D;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reads the captured values for counter 1 and counter 2.
 *
 * @param[in]  p_ctrl                    Pointer to the control block.
 * @param[out] capture_val               Pointer to the capture value structure.
 *
 * @retval FSP_SUCCESS                   Captured values read successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl, capture_val, or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED           Operation mode is unsupported.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_Read (timer_ctrl_t * const p_ctrl, atu_timerd_capture_val_t * const capture_val) /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    atu_timerd_instance_ctrl_t const * p_instance_ctrl = (atu_timerd_instance_ctrl_t const *) p_ctrl;   /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != capture_val);
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(ATU_TIMERD_ONESHOT_PULSE_MODE == p_extend->operation_mode, FSP_ERR_UNSUPPORTED);
#else
    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
#endif

    uint8_t channel = (uint8_t) p_instance_ctrl->p_cfg->channel;

    uint8_t subblock = p_extend->subblock;

    /* Capture the value of counter 1 and counter 2. */

    capture_val->capture_2d = (uint32_t) p_instance_ctrl->p_reg->SB[subblock].C1[channel].ICR2D; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    capture_val->capture_1d = (uint32_t) p_instance_ctrl->p_reg->SB[subblock].C1[channel].ICR1D; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets the compare match value for the specified compare match channel.
 *
 * In the ATU_TIMERD driver, the generic timer compare match channels are mapped as follows:
 * - TIMER_COMPARE_MATCH_A: OCR1Dxy register
 * - TIMER_COMPARE_MATCH_B: OCR2Dxy register
 *
 * Other compare match channels are not supported.
 *
 * Implements @ref timer_api_t::compareMatchSet
 *
 * @param[in] p_ctrl               Pointer to control block.
 * @param[in] compare_match_value  Compare match value to set.
 * @param[in] match_channel        Compare match channel.
 *
 * @retval FSP_SUCCESS              Compare match value written successfully.
 * @retval FSP_ERR_ASSERTION        p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT The channel is unsupported.
 * @retval FSP_ERR_NOT_OPEN         The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED      Operation mode is unsupported.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_CompareMatchSet (timer_ctrl_t * const        p_ctrl,                           /* PRQA S 1505 # Advisory R-8.7 */
                                        uint32_t const              compare_match_value,
                                        timer_compare_match_t const match_channel)
{
    atu_timerd_instance_ctrl_t const * p_instance_ctrl = (atu_timerd_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN((ATU_TIMERD_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((TIMER_COMPARE_MATCH_A == match_channel) ||
                     (TIMER_COMPARE_MATCH_B == match_channel),
                     FSP_ERR_INVALID_ARGUMENT);
    atu_timerd_extended_cfg_t * p_extend = (atu_timerd_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
    FSP_ERROR_RETURN(ATU_TIMERD_ONESHOT_PULSE_MODE == p_extend->operation_mode, FSP_ERR_UNSUPPORTED);
#else
    atu_timerd_extended_cfg_t * p_extend = (atu_timerd_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
#endif

    if (TIMER_COMPARE_MATCH_A == match_channel)
    {
        if (p_extend->output_compare_1D != compare_match_value)
        {
            p_extend->output_compare_1D = compare_match_value;
        }
    }
    else
    {
        if (p_extend->output_compare_2D != compare_match_value)
        {
            p_extend->output_compare_2D = compare_match_value;
        }
    }

    r_atu_timerd_output_compare_register_set(p_ctrl); /* PRQA S 0317 # Advisory R-11.5 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets minimum guard timing values.
 *
 * @param[in] p_ctrl                    Pointer to the control block.
 * @param[in] off_min_val               Minimum off-time value.
 * @param[in] on_min_val                Minimum on-time value.
 * @param[in] onton_min_val             Minimum on-to-on time value.
 *
 * @retval FSP_SUCCESS                  Minimum guard values written successfully.
 * @retval FSP_ERR_ASSERTION            p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN             The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED           Operation mode is unsupported.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_MINGuardSet (timer_ctrl_t * const p_ctrl, /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                    uint32_t             off_min_val,
                                    uint32_t             on_min_val,
                                    uint32_t             onton_min_val)
{
    atu_timerd_instance_ctrl_t const * p_instance_ctrl = (atu_timerd_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN((ATU_TIMERD_OPEN == p_instance_ctrl->open), FSP_ERR_NOT_OPEN);
    atu_timerd_extended_cfg_t * p_extend = (atu_timerd_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
    FSP_ERROR_RETURN(ATU_TIMERD_ONESHOT_PULSE_MODE == p_extend->operation_mode, FSP_ERR_UNSUPPORTED);
#else
    atu_timerd_extended_cfg_t * p_extend = (atu_timerd_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
#endif

    p_extend->off_min_val   = off_min_val;
    p_extend->on_min_val    = on_min_val;
    p_extend->onton_min_val = onton_min_val;

    r_atu_timerd_min_guard_register_set(p_ctrl); /* PRQA S 0317 # Advisory R-11.5 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets counter upper-limit values.
 *
 * @note Timer D upper limit set affects the shared counter in the selected subblock.
 *
 * @param[in] p_ctrl                    Pointer to the control block.
 * @param[in] counter_upper_1_value     Counter 1 upper-limit value.
 * @param[in] counter_upper_2_value     Counter 2 upper-limit value.
 *
 * @retval FSP_SUCCESS                  Upper-limit values written successfully.
 * @retval FSP_ERR_ASSERTION            p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN             The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED          Operation mode is unsupported.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_UpperLimitSet (timer_ctrl_t * const p_ctrl,                                    /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                      uint32_t             counter_upper_1_value,
                                      uint32_t             counter_upper_2_value)
{
    atu_timerd_instance_ctrl_t const * p_instance_ctrl = (atu_timerd_instance_ctrl_t const *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    atu_timerd_extended_cfg_t * p_extend = (atu_timerd_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0311, 0316 # DP_MSR_R-11.8_UC1, Advisory R-11.5 */
    FSP_ERROR_RETURN(ATU_TIMERD_ONESHOT_PULSE_MODE == p_extend->operation_mode, FSP_ERR_UNSUPPORTED);
#else
    atu_timerd_extended_cfg_t * p_extend = (atu_timerd_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
#endif

    p_extend->counter_upper_1_value = counter_upper_1_value;
    p_extend->counter_upper_2_value = counter_upper_2_value;

    /* Set Upper-Limit value. */
    r_atu_timerd_upperlimit_register_set(p_ctrl); /* PRQA S 0317 # Advisory R-11.5 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 *
 * Implements @ref timer_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_CallbackSet (timer_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                    void (                      * p_callback)(timer_callback_args_t * args),
                                    void * const                  p_context,
                                    timer_callback_args_t * const p_callback_memory)
{
    atu_timerd_instance_ctrl_t * p_ctrl = (atu_timerd_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(ATU_TIMERD_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_callback);
#endif

    /* Store callback and context */

    p_ctrl->p_callback = p_callback;

    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes the configured Timer D channel and clears channel-owned settings.
 *
 * @note Timer D uses a subblock-shared counter and several subblock-shared configuration registers.
 *       This function does not stop or reset the subblock counter. Call R_ATU_TIMERD_Stop()
 *       and R_ATU_TIMERD_Reset() before close if the subblock counter should be stopped or cleared.
 *
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                   Timer closed successfully.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_ATU_TIMERD_Close (timer_ctrl_t * const p_ctrl)                                /* PRQA S 1505 # Advisory R-8.7 */
{
    atu_timerd_instance_ctrl_t * p_instance_ctrl = (atu_timerd_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if ATU_TIMERD_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(ATU_TIMERD_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t  channel  = (uint8_t) p_instance_ctrl->p_cfg->channel;
    uint8_t  subblock = p_extend->subblock;
    uint32_t atu_reg  = 0;

    /* Reset output compare registers to default (0xFFFFFFFF after reset) */
    p_instance_ctrl->p_reg->SB[subblock].C1[channel].OCR1D = RESET_F;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->SB[subblock].C1[channel].OCR2D = RESET_F;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear min guard registers */
    p_instance_ctrl->p_reg->SB[subblock].C2[channel].OFMIND  = RESET_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->SB[subblock].C2[channel].ONMIND  = RESET_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->SB[subblock].C2[channel].OTOMIND = RESET_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear compare control register */
    atu_reg = p_instance_ctrl->p_reg->SB[subblock].TCCRLRD;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TCCRLRDx Timer Compare Control Register Dx */
    /* CMPSEL1Dxy, CMPSEL2Dxy compare match A/B select bit*/
    if (ATU_TIMERD_MULTISHOT_CHANNEL_INDEPENDENT != p_extend->channel_sync)
    {
        atu_reg &=
            ~((uint32_t) REG_1_BIT <<
              ((uint32_t) R_ATU_TIMER_D_SB_TCCRLRD_CMPSEL1Dx0_Pos + ((uint32_t) channel * 1U)));
    }
    else
    {
        atu_reg &=
            ~((uint32_t) REG_1_BIT <<
              ((uint32_t) R_ATU_TIMER_D_SB_TCCRLRD_CMPSEL1Dx0_Pos + ((uint32_t) channel * 1U)));
        atu_reg &=
            ~((uint32_t) REG_1_BIT <<
              ((uint32_t) R_ATU_TIMER_D_SB_TCCRLRD_CMPSEL2Dx0_Pos + ((uint32_t) channel * 1U)));
    }

    /* CLRSEL1Dx TCNT1Dx clear timing select bit */
    atu_reg &= ~((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_SB_TCCRLRD_CLRSEL1Dx_Pos);

    /* CLRSEL2Dx TCNT2Dx clear timing select bit */
    atu_reg &= ~((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_SB_TCCRLRD_CLRSEL2Dx_Pos);

    p_instance_ctrl->p_reg->SB[subblock].TCCRLRD = (uint16_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* Clear compare match enable register */
    /* TCMPEDx Timer Compare Match Control Register Dx */
    /* CMPE1Dx3-x0 Select counter A compare match control bit */
    /* CMPE2Dx3-x0 Select counter B compare match control bit */
    atu_reg = p_instance_ctrl->p_reg->SB[subblock].TCMPED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg &= ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TCMPED_CMPE1Dx0_Pos + ((uint32_t) channel * 1U)));

    atu_reg &= ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TCMPED_CMPE2Dx0_Pos + ((uint32_t) channel * 1U)));

    p_instance_ctrl->p_reg->SB[subblock].TCMPED = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* Clear I/O control registers */
    atu_reg = p_instance_ctrl->p_reg->SB[subblock].TIOR1D; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TIOR1Dx Timer I/O Control Register 1Dx */
    /* IOADx3-x0 IO control A */
    atu_reg &= ~((uint32_t) REG_2_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIOR1D_IOADx0_Pos + ((uint32_t) channel * 2U)));

    /* OSSDx3-x0 Compare match output source select */
    atu_reg &= ~((uint32_t) REG_2_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIOR1D_OSSDx0_Pos + ((uint32_t) channel * 2U)));

    p_instance_ctrl->p_reg->SB[subblock].TIOR1D = (uint16_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    atu_reg = p_instance_ctrl->p_reg->SB[subblock].TIOR2D;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TIOR2Dx Timer I/O Control Register 2Dx */
    /* IOBDx3-x0 IO control B */
    atu_reg &= ~((uint32_t) REG_3_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIOR2D_IOBDx0_Pos + ((uint32_t) channel * 4U)));

    p_instance_ctrl->p_reg->SB[subblock].TIOR2D = (uint16_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    atu_reg = p_instance_ctrl->p_reg->SB[subblock].TIORD;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TIORDx Timer I/O Control Register Dx */
    /* IO1Dx3-x0 TCNT1D compare match output value */
    atu_reg &= ~((uint32_t) REG_2_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIORD_IO1Dx0_Pos + ((uint32_t) channel * 2U)));

    /* IO2Dx3-x0 TCNT2D compare match output value */
    atu_reg &= ~((uint32_t) REG_2_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIORD_IO2Dx0_Pos + ((uint32_t) channel * 2U)));

    p_instance_ctrl->p_reg->SB[subblock].TIORD = (uint16_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* Clear output control registers */
    atu_reg = p_instance_ctrl->p_reg->SB[subblock].TOCCRD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TOCCRDx Timer Output Channel Control Registers Dx*/
    /* TONEADxy Channel output inversion select TODxyA */
    atu_reg &= ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TOCCRD_TONEADx0_Pos + ((uint32_t) channel * 1U)));

    /* TONEBDxy Channel output inversion select TODxyB */
    atu_reg &= ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TOCCRD_TONEBDx0_Pos + ((uint32_t) channel * 1U)));

    p_instance_ctrl->p_reg->SB[subblock].TOCCRD = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* Clear down counter control register */
    /* DCRDx Down Counter Control Register Dx */
    /* TRGSELDx3-x0 Down Counter Start/Stop Trigger Select */
    atu_reg  = p_instance_ctrl->p_reg->SB[subblock].DCRD;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    atu_reg &= ~((uint32_t) REG_4_BIT << ((uint32_t) R_ATU_TIMER_D_SB_DCRD_TRGSELDx0_Pos + ((uint32_t) channel * 4U)));

    p_instance_ctrl->p_reg->SB[subblock].DCRD = (uint16_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* Clear interrupt enable registers */

    /* TIER2Dx Timer Interrupt Enable Register 2Dx */
    /* CMPAEDx3-x0 Compare match A interrupt enable Dxy */
    /* CMPBEDx3-x0 Compare match B interrupt enable Dxy */
    /* UNDEDx3-x0 Underflow interrupt enable Dx */
    atu_reg  = p_instance_ctrl->p_reg->SB[subblock].TIER2D; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    atu_reg &=
        ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIER2D_CMPAEDx0_Pos + ((uint32_t) channel * 1U)));
    atu_reg &=
        ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIER2D_CMPBEDx0_Pos + ((uint32_t) channel * 1U)));
    atu_reg &= ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIER2D_UNDEDx0_Pos + ((uint32_t) channel * 1U)));

    p_instance_ctrl->p_reg->SB[subblock].TIER2D = (uint32_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* TIER3Dx Timer Interrupt Enable Register 3Dx */
    /* FEIEDxy OFF timing of the output waveform after MIN guard interrupt enable Dxy */
    /* REIEDxy ON timing of the output waveform after MIN guard interrupt enable Dxy */
    atu_reg = p_instance_ctrl->p_reg->SB[subblock].TIER3D; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg &=
        ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIER3D_FEIEDx0_Pos + ((uint32_t) channel * 1U)));
    atu_reg &=
        ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIER3D_REIEDx0_Pos + ((uint32_t) channel * 1U)));

    p_instance_ctrl->p_reg->SB[subblock].TIER3D = (uint16_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* Clear min guard control and select registers */
    /* MIGCRDx Min Guard Control Register Dx */
    /* MIGENDxy MIN Guard function Enable Dxy */
    atu_reg = p_instance_ctrl->p_reg->SB[subblock].MIGCRD;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg &= ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_MIGCRD_MIGENDx0_Pos + ((uint32_t) channel * 1U)));

    p_instance_ctrl->p_reg->SB[subblock].MIGCRD = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* MIGSELDx MIN Guard Pulse Select Register Dx */
    /* MIGSELxy MIN Guard pulse selected. */
    atu_reg  = p_instance_ctrl->p_reg->SB[subblock].MIGSELD;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    atu_reg &=
        ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_MIGSELD_MIGSELx0_Pos + ((uint32_t) channel * 1U)));

    p_instance_ctrl->p_reg->SB[subblock].MIGSELD = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* Clear timer counters */
    p_instance_ctrl->p_reg->SB[subblock].C1[channel].DCNTD = RESET_0;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear down counter status */
    p_instance_ctrl->p_reg->SB[subblock].DSCRD = (uint8_t) (CLEAR_DOWN_COUNTER << channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (ATU_TIMERD_MULTISHOT_PULSE_MODE == p_extend->operation_mode)
    {
        /* Clear multishot feature */

        /* MPCRDx -> MPENDx3-x0 Disable multi-shot pulse function */
        if (ATU_TIMERD_MULTISHOT_CHANNEL_INDEPENDENT != p_extend->channel_sync)
        {
            uint32_t sync_disable_reg = (uint32_t) p_instance_ctrl->p_reg_mul->SB[subblock].MPCRD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            sync_disable_reg &= ~(p_instance_ctrl->multishot_ctrl.peer_channel_mask);

            p_instance_ctrl->p_reg_mul->SB[subblock].MPCRD = sync_disable_reg;                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            p_instance_ctrl->p_reg_mul->SB[subblock].MPCRD &=                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                              ~((uint32_t) REG_1_BIT <<
                                                                ((uint32_t) R_ATU_TIMER_D_MULTI_SB_MPCRD_MPENDx0_Pos +
                                                                 ((uint32_t) channel * 8U)));
        }

        /* Clear channel sync channels */

        atu_reg = p_instance_ctrl->p_reg_mul->SB[subblock].MPSYCRD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* MPSYCRDx -> MPSYENDx0 Channel 0/1-2/3 Multi-Shot Pulse Channel Sync Function Enable bit Dx0 */
        if (ATU_TIMERD_MULTISHOT_CHANNEL_INDEPENDENT != p_extend->channel_sync)
        {
            if (channel <= CHANNEL_1)
            {
                atu_reg &= ~((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_MULTI_SB_MPSYCRD_MPSYENDx0_Pos);
            }
            else if (channel <= CHANNEL_3)
            {
                atu_reg &= ~((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_MULTI_SB_MPSYCRD_MPSYENDx2_Pos);
            }
            else
            {
                /* Do nothing */
            }
        }

        p_instance_ctrl->p_reg_mul->SB[subblock].MPSYCRD = atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        atu_reg = 0;

        /* Clear multishot interrupts registers */

        /* TIER4Dx -> MPSYEDx2-x0 Write Request Interrupt Enable Dx0 of Channel 0/1-2/3 Multi-Shot Pulse Channel Sync Function  */
        atu_reg = p_instance_ctrl->p_reg_mul->SB[subblock].TIER4D; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        if (ATU_TIMERD_MULTISHOT_WRITE_INT_SYNC_DISABLE != p_extend->channel_sync_int)
        {
            if (channel <= CHANNEL_1)
            {
                atu_reg &= ~((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_MULTI_SB_TIER4D_MPSYEDx0_Pos);
            }
            else if (channel <= CHANNEL_3)
            {
                atu_reg &= ~((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_MULTI_SB_TIER4D_MPSYEDx2_Pos);
            }
            else
            {
                /* Do nothing */
            }
        }

        /* TIER4Dx -> MPCEDx3-x0 Multi-Shot Pulse Completion Interrupt Enable Dx3-x0 */
        atu_reg &=
            ~((uint32_t) REG_1_BIT <<
              ((uint32_t) R_ATU_TIMER_D_MULTI_SB_TIER4D_MPCEDx0_Pos + ((uint32_t) channel * 8U)));

        /* TIER4Dx -> MPWQEDx3-x0 Multi-Shot Pulse Function Write Request Interrupt Enable Dx3-x0 */
        atu_reg &=
            ~((uint32_t) REG_1_BIT <<
              ((uint32_t) R_ATU_TIMER_D_MULTI_SB_TIER4D_MPWQEDx0_Pos + ((uint32_t) channel * 8U)));

        p_instance_ctrl->p_reg_mul->SB[subblock].TIER4D = atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        atu_reg = 0;

        /* Clear multishot pulse */
        p_instance_ctrl->p_reg_mul->SB[subblock].C1[channel].MPNSRD = RESET_PULSE_COUNT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Clear adjustment value */
        p_instance_ctrl->p_reg_mul->SB[subblock].C2[channel].MPCOD = RESET_0;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Disable interrupts */
    if (p_instance_ctrl->p_cfg->cycle_end_irq >= (IRQn_Type) 0)                          /* PRQA S 4332 # Advisory R-10.5 */
    {
        R_BSP_IrqDisable(p_instance_ctrl->p_cfg->cycle_end_irq);
        if (p_extend->operation_mode == ATU_TIMERD_MULTISHOT_PULSE_MODE)
        {
            switch (p_extend->subblock)
            {
                case 0:
                {
                    R_BSP_IrqDisable((IRQn_Type) VECTOR_NUMBER_INTATUMULTID0); /* PRQA S 4332 # Advisory R-10.5 */
                    break;
                }

                case 1:
                {
                    R_BSP_IrqDisable((IRQn_Type) VECTOR_NUMBER_INTATUMULTID1); /* PRQA S 4332 # Advisory R-10.5 */
                    break;
                }

#if (BSP_MCU_R7F70254x)                                                        /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
                case 2:
                {
                    R_BSP_IrqDisable((IRQn_Type) VECTOR_NUMBER_INTATUMULTID2); /* PRQA S 4332 # Advisory R-10.5 */
                    break;
                }

                case 3:
                {
                    R_BSP_IrqDisable((IRQn_Type) VECTOR_NUMBER_INTATUMULTID3); /* PRQA S 4332 # Advisory R-10.5 */
                    break;
                }

                case 4:
                {
                    R_BSP_IrqDisable((IRQn_Type) VECTOR_NUMBER_INTATUMULTID4); /* PRQA S 4332 # Advisory R-10.5 */
                    break;
                }

                case 5:
                {
                    /* Do nothing */
                    break;
                }
#endif
                default:
                {
                    /* Do nothing */
                    break;
                }
            }
        }
    }

    p_instance_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup ATU_TIMERD)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Configures the Timer D compare control register.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 **********************************************************************************************************************/
static void r_atu_timerd_compare_control_register_set (atu_timerd_instance_ctrl_t * const p_instance_ctrl)             /* PRQA S 3673 # Advisory R-8.13 */
{
    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t channel = p_instance_ctrl->p_cfg->channel;

    uint8_t subblock = p_extend->subblock;

    uint16_t atu_reg = p_instance_ctrl->p_reg->SB[subblock].TCCRLRD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TCCRLRDx Timer Compare Control Register Dx */
    /* CMPSEL1Dxy, CMPSEL2Dxy compare match A/B select bit*/
    atu_reg &= (uint16_t)
               ~((uint32_t) REG_1_BIT <<
                 ((uint32_t) R_ATU_TIMER_D_SB_TCCRLRD_CMPSEL1Dx0_Pos + ((uint32_t) channel * 1U)));
    if (ATU_TIMERD_MULTISHOT_CHANNEL_INDEPENDENT != p_extend->channel_sync)
    {
        if ((channel == 0U) || (channel == 2U))
        {
            atu_reg |=
                (uint16_t) ((uint32_t) p_extend->compare_match_a_select <<
                            ((uint32_t) R_ATU_TIMER_D_SB_TCCRLRD_CMPSEL1Dx0_Pos + ((uint32_t) channel * 1U)));
        }
    }
    else
    {
        atu_reg |= (uint16_t)
                   ((uint32_t) (uint8_t) (p_extend->compare_match_a_select) <<
                    ((uint32_t) R_ATU_TIMER_D_SB_TCCRLRD_CMPSEL1Dx0_Pos + ((uint32_t) channel * 1U)));
        atu_reg &= (uint16_t)
                   ~((uint32_t) REG_1_BIT <<
                     ((uint32_t) R_ATU_TIMER_D_SB_TCCRLRD_CMPSEL2Dx0_Pos + ((uint32_t) channel * 1U)));
        atu_reg |= (uint16_t)
                   ((uint32_t) (uint8_t) (p_extend->compare_match_b_select) <<
                    ((uint32_t) R_ATU_TIMER_D_SB_TCCRLRD_CMPSEL2Dx0_Pos + ((uint32_t) channel * 1U)));
    }

    /* CLRSEL1Dx TCNT1Dx clear timing select bit */
    atu_reg &= (uint16_t) ~((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_SB_TCCRLRD_CLRSEL1Dx_Pos);
    atu_reg |=
        (uint16_t) ((uint32_t) (uint8_t) (p_extend->clear_in_sync_1D) <<
                    (uint32_t) R_ATU_TIMER_D_SB_TCCRLRD_CLRSEL1Dx_Pos);

    /* CLRSEL2Dx TCNT2Dx clear timing select bit */
    atu_reg &= (uint16_t) ~((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_SB_TCCRLRD_CLRSEL2Dx_Pos);
    atu_reg |=
        (uint16_t) ((uint32_t) (uint8_t) (p_extend->clear_in_sync_2D) <<
                    (uint32_t) R_ATU_TIMER_D_SB_TCCRLRD_CLRSEL2Dx_Pos);

    p_instance_ctrl->p_reg->SB[subblock].TCCRLRD = (uint16_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;
}

/*******************************************************************************************************************//**
 * Configures the Timer D minimum guard registers.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 **********************************************************************************************************************/
static void r_atu_timerd_min_guard_register_set (atu_timerd_instance_ctrl_t * const p_instance_ctrl)                   /* PRQA S 3673 # Advisory R-8.13 */
{
    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t channel = (uint8_t) p_instance_ctrl->p_cfg->channel;

    uint8_t subblock = p_extend->subblock;

    uint32_t atu_reg = (0U);

    if (ATU_TIMERD_MULTISHOT_PULSE_MODE == p_extend->operation_mode)
    {
        /* OFMINDxy -> OFMINDxy Pulse Output Off Minimum Width Setting Register Dxy */
        if ((ATU_TIMERD_MULTISHOT_CHANNEL_INDEPENDENT != p_extend->channel_sync) &&
            ((channel == CHANNEL_1) || (channel == CHANNEL_3))) // Min guard width of channel 1 or channel 3 set to 0
        {
            atu_reg = 0;
        }
        else
        {
            atu_reg = ((uint32_t) p_extend->off_min_val & REG_31_BIT);
        }

        p_instance_ctrl->p_reg->SB[subblock].C2[channel].OFMIND = atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        atu_reg = 0;
    }
    else
    {
        /* OFMINDxy Pulse Output Off Minimum Width Setting Register Dxy */
        p_instance_ctrl->p_reg->SB[subblock].C2[channel].OFMIND = p_extend->off_min_val;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* ONMINDxy Pulse Output On Minimum Width Setting Register Dxy */
        p_instance_ctrl->p_reg->SB[subblock].C2[channel].ONMIND = p_extend->on_min_val;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* OTOMINDxy Pulse Output On-to-On Minimum Width Setting Register Dxy */
        p_instance_ctrl->p_reg->SB[subblock].C2[channel].OTOMIND = p_extend->onton_min_val; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
}

/*******************************************************************************************************************//**
 * Configures the Timer D counter upper-limit registers.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 **********************************************************************************************************************/
static void r_atu_timerd_upperlimit_register_set (atu_timerd_instance_ctrl_t * const p_instance_ctrl)                  /* PRQA S 3673 # Advisory R-8.13 */
{
    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t subblock = p_extend->subblock;

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* CUCR1Dx -> CUCR1Dx Counter Upper-Limit Setting Compare Register 1Dx */
    if ((ATU_TIMERD_CLEARING_UPPER_LIMIT_USE == p_extend->clearing_1_upper) && (p_extend->counter_upper_1_value > 0U))
    {
        p_instance_ctrl->p_reg->SB[subblock].CUCR1D = p_extend->counter_upper_1_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* CUCR2Dx -> CUCR2Dx Counter Upper-Limit Setting Compare Register 2Dx */
    if ((ATU_TIMERD_CLEARING_UPPER_LIMIT_USE == p_extend->clearing_2_upper) && (p_extend->counter_upper_2_value > 0U))
    {
        p_instance_ctrl->p_reg->SB[subblock].CUCR2D = p_extend->counter_upper_2_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    FSP_CRITICAL_SECTION_EXIT;
}

/*******************************************************************************************************************//**
 * Configures the Timer D output compare registers.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 **********************************************************************************************************************/
static void r_atu_timerd_output_compare_register_set (atu_timerd_instance_ctrl_t * const p_instance_ctrl)              /* PRQA S 3673 # Advisory R-8.13 */
{
    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t channel = (uint8_t) p_instance_ctrl->p_cfg->channel;

    uint8_t subblock = p_extend->subblock;

    uint32_t atu_reg = (0U);

    /* OCR1Dxy -> OC1Dxy Output Compare Registers 1Dxy */
    atu_reg = (((uint32_t) p_extend->output_compare_1D) << R_ATU_TIMER_D_SB_C1_OCR1D_OC1Dxy_Pos);

    p_instance_ctrl->p_reg->SB[subblock].C1[channel].OCR1D = atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* OCR2Dxy -> OC2Dxy Output Compare Registers 2Dxy */
    atu_reg = (((uint32_t) p_extend->output_compare_2D) << R_ATU_TIMER_D_SB_C1_OCR2D_OC2Dxy_Pos);

    p_instance_ctrl->p_reg->SB[subblock].C1[channel].OCR2D = atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;
}

/*******************************************************************************************************************//**
 * Initializes control structure based on configuration.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_atu_timerd_common_open (atu_timerd_instance_ctrl_t * const p_instance_ctrl,
                                      timer_cfg_t const * const          p_cfg)
{
    /* Initialize control structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    uint32_t base_address, base_address_m;

    /* Set base address of ATU module */
    base_address = (uint32_t) R_ATU_TIMER_D;                                  /* PRQA S 0306, 0329 # Advisory R-11.4, Advisory R-11.4 */

    /* Set Base address of ATU Multi-shot module. */
    base_address_m = (uint32_t) R_ATU_TIMER_D_MULTI;                          /* PRQA S 0306, 0329 # Advisory R-11.4, Advisory R-11.4 */

    /* Set Base address of ATU module. */
    p_instance_ctrl->p_reg = (R_ATU_TIMER_D_Type *) base_address;             /* PRQA S 0306 # Advisory R-11.4 */

    /* Set Base address of ATU Multi-shot module. */
    p_instance_ctrl->p_reg_mul = (R_ATU_TIMER_D_MULTI_Type *) base_address_m; /* PRQA S 0306 # Advisory R-11.4 */

    /* Set callback and context pointers, if configured. */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;
}

/*******************************************************************************************************************//**
 * Performs hardware initialization of the ATU.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 * @param[in]  p_cfg                  Pointer to timer configuration.
 * @retval     FSP_SUCCESS      ATU Timer D instance is initialized successfully
 * @retval     FSP_ERR_INVALID_DATA  Invalid counter clock source.
 **********************************************************************************************************************/
static fsp_err_t r_atu_timerd_hardware_initialize (atu_timerd_instance_ctrl_t * const p_instance_ctrl,
                                                   timer_cfg_t const * const          p_cfg)
{
    /* Save pointer to extended configuration structure. */
    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t channel = p_instance_ctrl->p_cfg->channel;

    uint8_t subblock = p_extend->subblock;

    uint32_t atu_reg = (0U);

    R_ATU_GL_SELB0_Type * p_reg_selb0 = (R_ATU_GL_SELB0_Type *) R_ATU_GL_SELB0_BASE; /* PRQA S 0306 # Advisory R-11.4 */

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    switch (subblock)
    {
        case 0:
        {
            p_reg_selb0->ATUINTSELD0 |= ((uint32_t) INTERRUPT_SEL_ALL << ((uint32_t) channel * 4U)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 1:
        {
            p_reg_selb0->ATUINTSELD0 |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                        ((uint32_t) INTERRUPT_SEL_ALL <<
                                         (((uint32_t) channel * 4U) + ATU_TIMERD_INT_SEL_OFFSET));
            break;
        }

        case 2:
        {
            p_reg_selb0->ATUINTSELD1 |= ((uint32_t) INTERRUPT_SEL_ALL << ((uint32_t) channel * 4U)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 3:
        {
            p_reg_selb0->ATUINTSELD1 |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                        ((uint32_t) INTERRUPT_SEL_ALL <<
                                         (((uint32_t) channel * 4U) + ATU_TIMERD_INT_SEL_OFFSET));
            break;
        }

        case 4:
        {
            p_reg_selb0->ATUINTSELD2 |= ((uint32_t) INTERRUPT_SEL_ALL << ((uint32_t) channel * 4U)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 5:
        {
            p_reg_selb0->ATUINTSELD2 |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                        ((uint32_t) INTERRUPT_SEL_ALL <<
                                         (((uint32_t) channel * 4U) + ATU_TIMERD_INT_SEL_OFFSET));
            break;
        }

        case 6:
        {
            p_reg_selb0->ATUINTSELD3 |= ((uint32_t) INTERRUPT_SEL_ALL << ((uint32_t) channel * 4U)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 7:
        {
            p_reg_selb0->ATUINTSELD3 |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                        ((uint32_t) INTERRUPT_SEL_ALL <<
                                         (((uint32_t) channel * 4U) + ATU_TIMERD_INT_SEL_OFFSET));
            break;
        }

        case 8:
        {
            p_reg_selb0->ATUINTSELD4 |= ((uint32_t) INTERRUPT_SEL_ALL << ((uint32_t) channel * 4U)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 9:
        {
            p_reg_selb0->ATUINTSELD4 |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                        ((uint32_t) INTERRUPT_SEL_ALL <<
                                         (((uint32_t) channel * 4U) + ATU_TIMERD_INT_SEL_OFFSET));
            break;
        }

        case 10:
        {
            p_reg_selb0->ATUINTSELD5 |= ((uint32_t) INTERRUPT_SEL_ALL << ((uint32_t) channel * 4U)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case 11:
        {
            p_reg_selb0->ATUINTSELD5 |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                        ((uint32_t) INTERRUPT_SEL_ALL <<
                                         (((uint32_t) channel * 4U) + ATU_TIMERD_INT_SEL_OFFSET));
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    FSP_CRITICAL_SECTION_EXIT;

    /* Multishot function setting */
    if (ATU_TIMERD_MULTISHOT_PULSE_MODE == p_extend->operation_mode)
    {
        if ((ATU_TIMERD_MULTISHOT_WRITE_INT_SYNC_DISABLE != p_extend->channel_sync_int) &&
            (ATU_TIMERD_MULTISHOT_CHANNEL_INDEPENDENT != p_extend->channel_sync))
        {
            /* Set channel mask from the current instance */
            p_instance_ctrl->multishot_ctrl.peer_channel_mask |= ((uint32_t) REG_1_BIT << ((uint32_t) channel * 8U));
            if (p_extend->peer_channel != NULL)
            {
                atu_timerd_peer_channel_handler_t const * peer_channel_handler = p_extend->peer_channel;

                /* Initialize peer channel mask */
                const timer_cfg_t               * peer_channel_cfg = peer_channel_handler->peer_cfg;
                atu_timerd_extended_cfg_t const * p_peer_extend    =
                    (atu_timerd_extended_cfg_t const *) peer_channel_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
                uint8_t  peer_channel      = peer_channel_cfg->channel;
                uint32_t peer_channel_mask = ((uint32_t) REG_1_BIT << ((uint32_t) peer_channel * 8U));

                /* Set peer channel mask from the peer channel */
                p_instance_ctrl->multishot_ctrl.peer_channel_mask |= peer_channel_mask;

                /* Copy the peer channel mask for the peer instance */
                atu_timerd_instance_ctrl_t * peer_channel_ctrl = peer_channel_handler->peer_ctrl;
                peer_channel_ctrl->multishot_ctrl.peer_channel_mask = p_instance_ctrl->multishot_ctrl.peer_channel_mask;

                /* Return error if there are different clock configs between 2 channels */
                if (p_peer_extend->down_counter_clk != p_extend->down_counter_clk)
                {
                    return FSP_ERR_INVALID_DATA;
                }

                if (p_peer_extend->counter_1_clk != p_extend->counter_1_clk)
                {
                    return FSP_ERR_INVALID_DATA;
                }

                if (p_peer_extend->counter_2_clk != p_extend->counter_2_clk)
                {
                    return FSP_ERR_INVALID_DATA;
                }
            }
        }

        /* TIER4Dx -> MPSYEDx2-x0 Write Request Interrupt Enable Dx0 of Channel 0/1-2/3 Multi-Shot Pulse Channel Sync Function  */
        atu_reg = p_instance_ctrl->p_reg_mul->SB[subblock].TIER4D; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        if (ATU_TIMERD_MULTISHOT_WRITE_INT_SYNC_DISABLE != p_extend->channel_sync_int)
        {
            if (channel <= CHANNEL_1)
            {
                atu_reg |= ((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_MULTI_SB_TIER4D_MPSYEDx0_Pos);
            }
            else if (channel <= CHANNEL_3)
            {
                atu_reg |= ((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_MULTI_SB_TIER4D_MPSYEDx2_Pos);
            }
            else
            {
                /* Do nothing */
            }
        }
        else
        {
            atu_reg &= ~((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_MULTI_SB_TIER4D_MPSYEDx0_Pos);
            atu_reg &= ~((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_MULTI_SB_TIER4D_MPSYEDx2_Pos);
        }

        /* TIER4Dx -> MPCEDx3-x0 Multi-Shot Pulse Completion Interrupt Enable Dx3-x0 */
        atu_reg &=
            ~((uint32_t) REG_1_BIT <<
              ((uint32_t) R_ATU_TIMER_D_MULTI_SB_TIER4D_MPCEDx0_Pos + ((uint32_t) channel * 8U)));
        atu_reg |=
            ((uint32_t) p_extend->completion_interrupt <<
             ((uint32_t) R_ATU_TIMER_D_MULTI_SB_TIER4D_MPCEDx0_Pos + ((uint32_t) channel * 8U)));

        /* TIER4Dx -> MPWQEDx3-x0 Multi-Shot Pulse Function Write Request Interrupt Enable Dx3-x0 */
        atu_reg &=
            ~((uint32_t) REG_1_BIT <<
              ((uint32_t) R_ATU_TIMER_D_MULTI_SB_TIER4D_MPWQEDx0_Pos + ((uint32_t) channel * 8U)));
        atu_reg |=
            ((uint32_t) p_extend->write_interrupt <<
             ((uint32_t) R_ATU_TIMER_D_MULTI_SB_TIER4D_MPWQEDx0_Pos + ((uint32_t) channel * 8U)));

        p_instance_ctrl->p_reg_mul->SB[subblock].TIER4D = atu_reg;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        atu_reg = 0;

        atu_reg = p_instance_ctrl->p_reg_mul->SB[subblock].MPSYCRD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* MPSYCRDx -> MPSYENDx0 Channel 0/1-2/3 Multi-Shot Pulse Channel Sync Function Enable bit Dx0 */
        if (ATU_TIMERD_MULTISHOT_CHANNEL_INDEPENDENT != p_extend->channel_sync)
        {
            if (channel <= CHANNEL_1)
            {
                atu_reg |= ((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_MULTI_SB_MPSYCRD_MPSYENDx0_Pos);
            }
            else if (channel <= CHANNEL_3)
            {
                atu_reg |= ((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_MULTI_SB_MPSYCRD_MPSYENDx2_Pos);
            }
            else
            {
                /* Do nothing */
            }
        }
        else
        {
            atu_reg &= ~((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_MULTI_SB_MPSYCRD_MPSYENDx0_Pos);
            atu_reg &= ~((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_MULTI_SB_MPSYCRD_MPSYENDx2_Pos);
        }

        p_instance_ctrl->p_reg_mul->SB[subblock].MPSYCRD = atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        atu_reg = 0;
    }

    atu_reg = 0;

    /* TCRDx Timer Control Register Dx */
    /* CKSEL2Dx, CKSEL1Dx, DCSELDx Clock select */
    atu_reg |= ((uint32_t) (uint8_t) (p_extend->counter_1_clk) << (uint32_t) R_ATU_TIMER_D_SB_TCRD_CKSEL1Dx_Pos);

    atu_reg |= ((uint32_t) (uint8_t) (p_extend->counter_2_clk) << (uint32_t) R_ATU_TIMER_D_SB_TCRD_CKSEL2Dx_Pos);

    atu_reg |= ((uint32_t) (uint8_t) (p_extend->down_counter_clk) << (uint32_t) R_ATU_TIMER_D_SB_TCRD_DCSELDx_Pos);

    /* CLR1Dx, CLR2Dx, C1CEDx, C2CEDx*/
    atu_reg |= ((uint32_t) (uint8_t) (p_extend->clearing_1_upper) << (uint32_t) R_ATU_TIMER_D_SB_TCRD_CLR1Dx_Pos);

    atu_reg |= ((uint32_t) (uint8_t) (p_extend->clearing_2_upper) << (uint32_t) R_ATU_TIMER_D_SB_TCRD_CLR2Dx_Pos);

    atu_reg |= ((uint32_t) (uint8_t) (p_extend->clearing_1_request_b) << (uint32_t) R_ATU_TIMER_D_SB_TCRD_C1CEDx_Pos);

    atu_reg |= ((uint32_t) (uint8_t) (p_extend->clearing_2_request_b) << (uint32_t) R_ATU_TIMER_D_SB_TCRD_C2CEDx_Pos);

    /* OBREDx Timer Offset Base Register Enable */
    atu_reg |= ((uint32_t) (uint8_t) (p_extend->capture_offset) << (uint32_t) R_ATU_TIMER_D_SB_TCRD_OBREDx_Pos);

    p_instance_ctrl->p_reg->SB[subblock].TCRD = (uint16_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    if (ATU_TIMERD_ONESHOT_PULSE_MODE == p_extend->operation_mode)
    {
        r_atu_timerd_compare_control_register_set(p_instance_ctrl);
    }

    atu_reg = p_instance_ctrl->p_reg->SB[subblock].TIOR1D; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TIOR1Dx Timer I/O Control Register 1Dx */
    /* IOADx3-x0 IO control A */
    atu_reg &= ~((uint32_t) REG_2_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIOR1D_IOADx0_Pos + ((uint32_t) channel * 2U)));
    atu_reg |=
        ((uint32_t) (uint8_t) (p_extend->io_control_a) <<
         ((uint32_t) R_ATU_TIMER_D_SB_TIOR1D_IOADx0_Pos + ((uint32_t) channel * 2U)));

    /* OSSDx3-x0 Compare match output source select */
    atu_reg &= ~((uint32_t) REG_2_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIOR1D_OSSDx0_Pos + ((uint32_t) channel * 2U)));
    atu_reg |=
        ((uint32_t) (uint8_t) (p_extend->output_source_sel) <<
         ((uint32_t) R_ATU_TIMER_D_SB_TIOR1D_OSSDx0_Pos + ((uint32_t) channel * 2U)));

    p_instance_ctrl->p_reg->SB[subblock].TIOR1D = (uint16_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    atu_reg = p_instance_ctrl->p_reg->SB[subblock].TIOR2D;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TIOR2Dx Timer I/O Control Register 2Dx */
    /* IOBDx3-x0 IO control B */
    atu_reg &= ~((uint32_t) REG_2_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIOR2D_IOBDx0_Pos + ((uint32_t) channel * 4U)));
    atu_reg |=
        ((uint32_t) (uint8_t) (p_extend->io_control_b) <<
         ((uint32_t) R_ATU_TIMER_D_SB_TIOR2D_IOBDx0_Pos + ((uint32_t) channel * 4U)));

    p_instance_ctrl->p_reg->SB[subblock].TIOR2D = (uint16_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* TOCRDx Timer Output Control Register Dx */
    /* TONEADx Output inversion select TODxyA */
    atu_reg |= ((uint32_t) (uint8_t) (p_extend->output_invert_a) << (uint32_t) R_ATU_TIMER_D_SB_TOCRD_TONEADx_Pos);

    /* TONEBDx Output inversion select TODxyB */
    atu_reg |= ((uint32_t) (uint8_t) (p_extend->output_invert_b) << (uint32_t) R_ATU_TIMER_D_SB_TOCRD_TONEBDx_Pos);

    p_instance_ctrl->p_reg->SB[subblock].TOCRD = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    atu_reg = p_instance_ctrl->p_reg->SB[subblock].TOCCRD;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TOCCRDx Timer Output Channel Control Registers Dx*/
    /* TONEADxy Channel output inversion select TODxyA */
    atu_reg |=
        ((uint32_t) (uint8_t) (p_extend->channel_output_a) <<
         ((uint32_t) R_ATU_TIMER_D_SB_TOCCRD_TONEADx0_Pos + ((uint32_t) channel * 1U)));

    /* TONEBDxy Channel output inversion select TODxyB */
    atu_reg |=
        ((uint32_t) (uint8_t) (p_extend->channel_output_b) <<
         ((uint32_t) R_ATU_TIMER_D_SB_TOCCRD_TONEBDx0_Pos + ((uint32_t) channel * 1U)));

    p_instance_ctrl->p_reg->SB[subblock].TOCCRD = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* TICTSELDx - Timer Input Capture Trigger Select Register Dx */
    /* TIDSELDx - The timer input capture trigger select register Dx */
    atu_reg = ((uint32_t) (uint8_t) (p_extend->trigger_select) << (uint32_t) R_ATU_TIMER_D_SB_TICTSELD_TIDSELDx_Pos);

    p_instance_ctrl->p_reg->SB[subblock].TICTSELD = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* TCMPEDx Timer Compare Match Control Register Dx */
    /* CMPE1Dx3-x0 Select counter A compare match control bit */
    /* CMPE2Dx3-x0 Select counter B compare match control bit */
    atu_reg = p_instance_ctrl->p_reg->SB[subblock].TCMPED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg &= ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TCMPED_CMPE1Dx0_Pos + ((uint32_t) channel * 1U)));

    atu_reg &= ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TCMPED_CMPE2Dx0_Pos + ((uint32_t) channel * 1U)));

    if (ATU_TIMERD_ONESHOT_PULSE_MODE == p_extend->operation_mode)
    {
        atu_reg |=
            ((uint32_t) (uint8_t) (p_extend->compare_match_a) <<
             ((uint32_t) R_ATU_TIMER_D_SB_TCMPED_CMPE1Dx0_Pos + ((uint32_t) channel * 1U)));

        atu_reg |=
            ((uint32_t) (uint8_t) (p_extend->compare_match_b) <<
             ((uint32_t) R_ATU_TIMER_D_SB_TCMPED_CMPE2Dx0_Pos + ((uint32_t) channel * 1U)));
    }

    p_instance_ctrl->p_reg->SB[subblock].TCMPED = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    atu_reg = p_instance_ctrl->p_reg->SB[subblock].TIORD;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TIORDx Timer I/O Control Register Dx */
    /* IO1Dx3-x0 TCNT1D compare match output value */
    atu_reg &= ~((uint32_t) REG_2_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIORD_IO1Dx0_Pos + ((uint32_t) channel * 2U)));
    atu_reg |=
        ((uint32_t) (uint8_t) (p_extend->io_control_a) <<
         ((uint32_t) R_ATU_TIMER_D_SB_TIORD_IO1Dx0_Pos + ((uint32_t) channel * 2U)));

    /* IO2Dx3-x0 TCNT2D compare match output value */
    atu_reg &= ~((uint32_t) REG_2_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIORD_IO2Dx0_Pos + ((uint32_t) channel * 2U)));
    atu_reg |=
        ((uint32_t) (uint8_t) (p_extend->io_control_b) <<
         ((uint32_t) R_ATU_TIMER_D_SB_TIORD_IO2Dx0_Pos + ((uint32_t) channel * 2U)));

    p_instance_ctrl->p_reg->SB[subblock].TIORD = (uint16_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* DCRDx Down Counter Control Register Dx */
    /* TRGSELDx3-x0 Down Counter Start/Stop Trigger Select */
    atu_reg = p_instance_ctrl->p_reg->SB[subblock].DCRD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg &= ~((uint32_t) REG_4_BIT << ((uint32_t) R_ATU_TIMER_D_SB_DCRD_TRGSELDx0_Pos + ((uint32_t) channel * 4U)));

    if (ATU_TIMERD_ONESHOT_PULSE_MODE == p_extend->operation_mode)
    {
        atu_reg |=
            (uint32_t) (((uint32_t) p_extend->down_counter_trigger_select) <<
                        ((uint32_t) R_ATU_TIMER_D_SB_DCRD_TRGSELDx0_Pos + ((uint32_t) channel * 4U)));
    }

    p_instance_ctrl->p_reg->SB[subblock].DCRD = (uint16_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* DCNTDxy - Timer Down Counters Dxy */
    p_instance_ctrl->p_reg->SB[subblock].C1[channel].DCNTD = p_instance_ctrl->p_cfg->period_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TIER1Dx Timer Interrupt Enable Register 2Dx */
    /* OV2EDx Overflow 2 interrupt enable Dx */
    /* OV1EDx Overflow 1 interrupt enable Dx */
    atu_reg |=
        ((uint32_t) (uint8_t) p_extend->overflow_cnt1_int << (uint32_t) R_ATU_TIMER_D_SB_TIER1D_OV1EDx_Pos);
    atu_reg |=
        ((uint32_t) (uint8_t) p_extend->overflow_cnt2_int << (uint32_t) R_ATU_TIMER_D_SB_TIER1D_OV2EDx_Pos);

    p_instance_ctrl->p_reg->SB[subblock].TIER1D = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* TIER2Dx Timer Interrupt Enable Register 2Dx */
    /* CMPAEDx3-x0 Compare match A interrupt enable Dxy */
    /* CMPBEDx3-x0 Compare match B interrupt enable Dxy */
    /* UNDEDx3-x0 Underflow interrupt enable Dx */
    atu_reg = p_instance_ctrl->p_reg->SB[subblock].TIER2D; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    if (ATU_TIMERD_MULTISHOT_PULSE_MODE == p_extend->operation_mode)
    {
        atu_reg &=
            ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIER2D_CMPAEDx0_Pos + ((uint32_t) channel * 1U)));
        atu_reg &=
            ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIER2D_CMPBEDx0_Pos + ((uint32_t) channel * 1U)));
        atu_reg &=
            ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIER2D_UNDEDx0_Pos + ((uint32_t) channel * 1U)));
    }
    else
    {
        atu_reg &=
            ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIER2D_CMPAEDx0_Pos + ((uint32_t) channel * 1U)));
        atu_reg &=
            ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIER2D_CMPBEDx0_Pos + ((uint32_t) channel * 1U)));
        atu_reg &=
            ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIER2D_UNDEDx0_Pos + ((uint32_t) channel * 1U)));

        atu_reg |=
            ((uint32_t) (uint8_t) (p_extend->compare_a_interrupt) <<
             ((uint32_t) R_ATU_TIMER_D_SB_TIER2D_CMPAEDx0_Pos + ((uint32_t) channel * 1U)));
        atu_reg |=
            ((uint32_t) (uint8_t) (p_extend->compare_b_interrupt) <<
             ((uint32_t) R_ATU_TIMER_D_SB_TIER2D_CMPBEDx0_Pos + ((uint32_t) channel * 1U)));
        atu_reg |=
            ((uint32_t) (uint8_t) (p_extend->underflow_dcnt_int) <<
             ((uint32_t) R_ATU_TIMER_D_SB_TIER2D_UNDEDx0_Pos + ((uint32_t) channel * 1U)));
    }

    p_instance_ctrl->p_reg->SB[subblock].TIER2D = (uint32_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* TIER3Dx Timer Interrupt Enable Register 3Dx */
    /* FEIEDxy OFF timing of the output waveform after MIN guard interrupt enable Dxy */
    /* REIEDxy ON timing of the output waveform after MIN guard interrupt enable Dxy */
    atu_reg  = p_instance_ctrl->p_reg->SB[subblock].TIER3D; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    atu_reg &=
        ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIER3D_FEIEDx0_Pos + ((uint32_t) channel * 1U)));
    atu_reg &=
        ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TIER3D_REIEDx0_Pos + ((uint32_t) channel * 1U)));

    atu_reg |=
        ((uint32_t) (uint8_t) (p_extend->off_trigger_interrupt) <<
         ((uint32_t) R_ATU_TIMER_D_SB_TIER3D_FEIEDx0_Pos + ((uint32_t) channel * 1U)));
    atu_reg |=
        ((uint32_t) (uint8_t) (p_extend->on_trigger_interrupt) <<
         ((uint32_t) R_ATU_TIMER_D_SB_TIER3D_REIEDx0_Pos + ((uint32_t) channel * 1U)));

    p_instance_ctrl->p_reg->SB[subblock].TIER3D = (uint16_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* MIGCRDx Min Guard Control Register Dx */
    /* MIGENDxy MIN Guard function Enable Dxy */
    atu_reg = p_instance_ctrl->p_reg->SB[subblock].MIGCRD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg &= ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_MIGCRD_MIGENDx0_Pos + ((uint32_t) channel * 1U)));

    if (ATU_TIMERD_ONESHOT_PULSE_MODE == p_extend->operation_mode)
    {
        atu_reg |=
            ((uint32_t) (uint8_t) (p_extend->min_guard) <<
             ((uint32_t) R_ATU_TIMER_D_SB_MIGCRD_MIGENDx0_Pos + ((uint32_t) channel * 1U)));
    }

    p_instance_ctrl->p_reg->SB[subblock].MIGCRD = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    r_atu_timerd_min_guard_register_set(p_instance_ctrl);

    /* MIGSELDx MIN Guard Pulse Select Register Dx */
    /* MIGSELxy MIN Guard pulse selected. */
    atu_reg = p_instance_ctrl->p_reg->SB[subblock].MIGSELD; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    if (ATU_TIMERD_MULTISHOT_PULSE_MODE == p_extend->operation_mode)
    {
        atu_reg |=
            ((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_MIGSELD_MIGSELx0_Pos + ((uint32_t) channel * 1U)));
    }
    else
    {
        atu_reg &=
            ~((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_MIGSELD_MIGSELx0_Pos + ((uint32_t) channel * 1U)));
        atu_reg |=
            ((uint32_t) (uint8_t) (p_extend->min_guard_pulse_select) <<
             ((uint32_t) R_ATU_TIMER_D_SB_MIGSELD_MIGSELx0_Pos + ((uint32_t) channel * 1U)));
    }

    p_instance_ctrl->p_reg->SB[subblock].MIGSELD = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    /* CCAPSELD - Common Input Capture Select Register D */
    atu_reg = ((uint32_t) (uint8_t) (p_extend->common_input) << (uint32_t) R_ATU_TIMER_D_CCAPSELD_CCAPSEL_Pos);

    p_instance_ctrl->p_reg->CCAPSELD = (uint8_t) atu_reg; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    atu_reg = 0;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Multishot isr handling.
 *
 * @param[in]     p_instance_ctrl     Pointer to ATU Timer D instance control
 * @param[in]     p_peer_channel_ctrl Pointer to peer channel instance control
 * @param[in]     p_peer_channel_cfg  Pointer to peer channel configuration
 * @param[in]     complete_interrupt_flag  Completion interrupt flag of channel, and pair channel (if applicable)
 **********************************************************************************************************************/
static void r_atu_timerd_multishot_isr_handling (atu_timerd_instance_ctrl_t * p_instance_ctrl,
                                                 atu_timerd_instance_ctrl_t * p_peer_channel_ctrl,
                                                 const timer_cfg_t          * p_peer_channel_cfg,
                                                 uint8_t                      complete_interrupt_flag)
{
    uint8_t channel = p_instance_ctrl->p_cfg->channel;
    atu_timerd_extended_cfg_t const * p_extend = (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t subblock = p_extend->subblock;
    uint8_t peer_write_interrupt_flag = 0;
    uint8_t write_interrupt_flag      =
        (uint8_t) ((uint8_t) (p_instance_ctrl->p_reg_mul->SB[subblock].MPSTRD >>                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                              ((uint8_t) R_ATU_TIMER_D_MULTI_SB_MPSTRD_MPRQFDx0_Pos + ((uint8_t) channel * 8U))) &
                   1U);

    if (ATU_TIMERD_MULTISHOT_WRITE_INT_SYNC_DISABLE != p_extend->channel_sync_int)
    {
        peer_write_interrupt_flag =
            (uint8_t) ((uint8_t) (p_peer_channel_ctrl->p_reg_mul->SB[subblock].MPSTRD >> /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                  ((uint8_t) R_ATU_TIMER_D_MULTI_SB_MPSTRD_MPRQFDx0_Pos +
                                   ((uint8_t) p_peer_channel_cfg->channel * 8U))) &
                       1U);
    }

    if ((p_instance_ctrl->multishot_ctrl.sequence_active == ATU_SEQUENCE_ACTIVE))
    {
        /* Check if pulse is available */
        if (p_instance_ctrl->multishot_ctrl.current_pulse_idx < p_instance_ctrl->multishot_ctrl.total_pulses)
        {
            /* Get current pulse timing*/
            atu_timerd_pulse_timing_t current_pulse =
                p_instance_ctrl->multishot_ctrl.p_pulse_data[p_instance_ctrl->multishot_ctrl.current_pulse_idx];

            /* Control flow of the channel sync function of multi-shot pulses using the interrupt
             * dedicated to the channel sync function.
             */

            /* Check multishot write interrupt synchronous channel*/
            if (((peer_write_interrupt_flag != 0U) && (write_interrupt_flag != 0U)) &&
                (p_peer_channel_ctrl->multishot_ctrl.sequence_active == ATU_SEQUENCE_ACTIVE))
            {
                /* Odd channel is written last. The final write commits the synchronized update,
                 * so the next interrupt is observed on the odd channel first.
                 */
                if ((channel % 2U) != 0U)
                {
                    atu_timerd_pulse_timing_t peer_current_pulse =
                        p_peer_channel_ctrl->multishot_ctrl.p_pulse_data[p_peer_channel_ctrl->multishot_ctrl.
                                                                         current_pulse_idx];

                    /* Write pulse ON/OFF timing settings */
                    p_peer_channel_ctrl->p_reg_mul->SB[subblock].C3[p_peer_channel_cfg->channel].MPONRD = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                          peer_current_pulse
                                                                                                          .on_time;
                    p_peer_channel_ctrl->p_reg_mul->SB[subblock].C3[p_peer_channel_cfg->channel].MPOFRD = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                                                          peer_current_pulse
                                                                                                          .off_time;
                    p_instance_ctrl->p_reg_mul->SB[subblock].C3[channel].MPONRD = current_pulse.on_time;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    p_instance_ctrl->p_reg_mul->SB[subblock].C3[channel].MPOFRD = current_pulse.off_time; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */ /* This write triggers next interrupt */

                    /* Move to next pulse */
                    p_instance_ctrl->multishot_ctrl.current_pulse_idx++;
                    p_peer_channel_ctrl->multishot_ctrl.current_pulse_idx++;
                }
            }
            /* Write interrupt channel (oneshot)*/
            else if ((write_interrupt_flag != 0U) &&
                     (p_instance_ctrl->multishot_ctrl.sequence_active == ATU_SEQUENCE_ACTIVE))
            {
                if (ATU_TIMERD_MULTISHOT_WRITE_INT_SYNC_DISABLE == p_extend->channel_sync_int)
                {
                    /* Write pulse ON/OFF timing settings */
                    p_instance_ctrl->p_reg_mul->SB[subblock].C3[channel].MPONRD = current_pulse.on_time;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                    p_instance_ctrl->p_reg_mul->SB[subblock].C3[channel].MPOFRD = current_pulse.off_time; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */ /* This write triggers next interrupt */

                    /* Move to next pulse */
                    p_instance_ctrl->multishot_ctrl.current_pulse_idx++;
                }
            }
            else
            {
                /* Do nothing */
            }

            if (p_instance_ctrl->multishot_ctrl.current_pulse_idx >= p_instance_ctrl->multishot_ctrl.total_pulses)
            {
                /* All pulses configured - sequence complete */
                p_instance_ctrl->multishot_ctrl.disable_status.was_active    = ATU_PULSE_WAS_ACTIVE;
                p_instance_ctrl->multishot_ctrl.sequence_active              = ATU_SEQUENCE_NOT_ACTIVE;
                p_instance_ctrl->multishot_ctrl.disable_status.last_on_cap1  = 0;
                p_instance_ctrl->multishot_ctrl.disable_status.last_on_cap2  = 0;
                p_instance_ctrl->multishot_ctrl.disable_status.last_off_cap1 = 0;
                p_instance_ctrl->multishot_ctrl.disable_status.last_off_cap2 = 0;
                if ((ATU_TIMERD_MULTISHOT_WRITE_INT_SYNC_DISABLE != p_extend->channel_sync_int) &&
                    (p_peer_channel_ctrl->multishot_ctrl.current_pulse_idx >=
                     p_peer_channel_ctrl->multishot_ctrl.total_pulses))
                {
                    p_peer_channel_ctrl->multishot_ctrl.disable_status.was_active    = ATU_PULSE_WAS_ACTIVE;
                    p_peer_channel_ctrl->multishot_ctrl.sequence_active              = ATU_SEQUENCE_NOT_ACTIVE;
                    p_peer_channel_ctrl->multishot_ctrl.disable_status.last_on_cap1  = 0;
                    p_peer_channel_ctrl->multishot_ctrl.disable_status.last_on_cap2  = 0;
                    p_peer_channel_ctrl->multishot_ctrl.disable_status.last_off_cap1 = 0;
                    p_peer_channel_ctrl->multishot_ctrl.disable_status.last_off_cap2 = 0;
                }
            }
        }
    }
    else if ((p_instance_ctrl->multishot_ctrl.sequence_active == ATU_SEQUENCE_NOT_ACTIVE) &&
             ((complete_interrupt_flag & 0x1U) != 0U))
    {
        /* Clear registers if complete interrupt */
        p_instance_ctrl->p_reg_mul->SB[subblock].C3[channel].MPONRD = 0U;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg_mul->SB[subblock].C3[channel].MPOFRD = 0U;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */ /* This write triggers next interrupt */
        p_instance_ctrl->p_reg_mul->SB[subblock].C1[channel].MPNSRD = 1U;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        if ((ATU_TIMERD_MULTISHOT_WRITE_INT_SYNC_DISABLE != p_extend->channel_sync_int) &&
            ((complete_interrupt_flag & 0x2U) != 0U))
        {
            p_peer_channel_ctrl->p_reg_mul->SB[subblock].C3[p_peer_channel_cfg->channel].MPONRD = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_peer_channel_ctrl->p_reg_mul->SB[subblock].C3[p_peer_channel_cfg->channel].MPOFRD = 0U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */ /* This write triggers next interrupt */
            p_peer_channel_ctrl->p_reg_mul->SB[subblock].C1[p_peer_channel_cfg->channel].MPNSRD = 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    else
    {
        /* Do nothing */
    }
}

/*******************************************************************************************************************//**
 * Clear isr flag.
 *
 * @param[in]     p_instance_ctrl     Pointer to ATU instance control block
 * @param[in]     complete_interrupt_flag  Completion interrupt flag of channel, and pair channel (if applicable)
 * @param[in]     status_channel_mask  Status channel mask for clearing flag
 * @param[in]     base_channel Based channel of channel, and pair channel (if applicable)
 **********************************************************************************************************************/
static void r_atu_timerd_clear_flag (atu_timerd_instance_ctrl_t * p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                     uint8_t                      complete_interrupt_flag,
                                     uint8_t                      status_channel_mask,
                                     uint8_t                      base_channel)
{
    uint8_t channel = p_instance_ctrl->p_cfg->channel;
    atu_timerd_extended_cfg_t const * p_extend =
        (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    atu_timerd_peer_channel_handler_t const * p_peer_channel_handler;
    atu_timerd_instance_ctrl_t const        * p_peer_channel_ctrl;
    uint8_t  subblock = p_extend->subblock;
    uint16_t mask, mask2;

    if (p_extend->peer_channel != NULL)
    {
        p_peer_channel_handler = (atu_timerd_peer_channel_handler_t *) p_extend->peer_channel;
        p_peer_channel_ctrl    = p_peer_channel_handler->peer_ctrl;
    }

    if (p_extend->operation_mode == ATU_TIMERD_MULTISHOT_PULSE_MODE)
    {
        if ((complete_interrupt_flag & 0x1U) != 0U)
        {
            p_instance_ctrl->p_reg_mul->SB[subblock].MPSCRD |=                                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                               ((uint32_t) REG_1_BIT <<
                                                                (ATU_TIMERD_SHIFT_CLEAR_CMP_FLAG(channel))); /* PRQA S 3469 # Advisory D-4.9 */
            if ((ATU_TIMERD_MULTISHOT_WRITE_INT_SYNC_DISABLE != p_extend->channel_sync_int) &&
                ((complete_interrupt_flag & 0x2U) != 0U))
            {
                p_peer_channel_ctrl->p_reg_mul->SB[subblock].MPSCRD |=                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                                       ((uint32_t) REG_1_BIT <<
                                                                        (ATU_TIMERD_SHIFT_CLEAR_CMP_FLAG(    /* PRQA S 3469 # Advisory D-4.9 */
                                                                             p_peer_channel_ctrl->p_cfg->channel)));
            }
        }
    }

    /* TSCRDx Timer Status Clear Register Dx */
    /* CMFCADx3-x0 Compare match A flag clear enable Dx3 to Dx0 */
    if (p_instance_ctrl->p_reg->SB[subblock].TSRD != 0U) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        mask = (uint16_t)
               ((uint32_t) status_channel_mask <<
                ((uint32_t) R_ATU_TIMER_D_SB_TSRD_CMFADx0_Pos + (uint32_t) base_channel));
        if ((p_instance_ctrl->p_reg->SB[subblock].TSRD & mask) != 0U) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            p_instance_ctrl->p_reg->SB[subblock].TSCRD = (uint16_t)   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         ((uint32_t) status_channel_mask <<
                                                          ((uint32_t) R_ATU_TIMER_D_SB_TSCRD_CMFCADx0_Pos +
                                                           (uint32_t) base_channel));
        }

        mask = (uint16_t)
               ((uint32_t) status_channel_mask <<
                ((uint32_t) R_ATU_TIMER_D_SB_TSRD_CMFBDx0_Pos + (uint32_t) base_channel));

        /* CMFCBDx3-x0 Compare match B flag clear enable Dx3 to Dx0 */
        if ((p_instance_ctrl->p_reg->SB[subblock].TSRD & mask) != 0U) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            p_instance_ctrl->p_reg->SB[subblock].TSCRD = (uint16_t)   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         ((uint32_t) status_channel_mask <<
                                                          ((uint32_t) R_ATU_TIMER_D_SB_TSCRD_CMFCBDx0_Pos +
                                                           (uint32_t) base_channel));
        }

        mask =
            (uint16_t) ((uint32_t) REG_1_BIT << ((uint32_t) R_ATU_TIMER_D_SB_TSCRD_UDFCDx0_Pos + (uint32_t) channel));

        /* UDFDx3-x0 Underflow flag clear enable Dx3 to Dx0 */
        if ((p_instance_ctrl->p_reg->SB[subblock].TSRD & mask) != 0U) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            p_instance_ctrl->p_reg->SB[subblock].TSCRD = (uint16_t)   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         ((uint32_t) REG_1_BIT <<
                                                          ((uint32_t) R_ATU_TIMER_D_SB_TSCRD_UDFCDx0_Pos +
                                                           ((uint32_t) channel * 1U)));
        }

        mask = (uint16_t) ((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_SB_TSCRD_OVFC2Dx_Pos);

        /* OVFC2Dx3-x0 Compare match B flag clear enable Dx3 to Dx0 */
        if ((p_instance_ctrl->p_reg->SB[subblock].TSRD & mask) != 0U) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            p_instance_ctrl->p_reg->SB[subblock].TSCRD = (uint16_t)   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         ((uint32_t) REG_1_BIT <<
                                                          (uint32_t) R_ATU_TIMER_D_SB_TSCRD_OVFC2Dx_Pos);
        }

        mask = (uint16_t) ((uint32_t) REG_1_BIT << (uint32_t) R_ATU_TIMER_D_SB_TSCRD_OVFC1Dx_Pos);

        /* OVFC1Dx3-x0 Compare match B flag clear enable Dx3 to Dx0 */
        if ((p_instance_ctrl->p_reg->SB[subblock].TSRD & mask) != 0U) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            p_instance_ctrl->p_reg->SB[subblock].TSCRD = (uint16_t)   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                         ((uint32_t) REG_1_BIT <<
                                                          (uint32_t) R_ATU_TIMER_D_SB_TSCRD_OVFC1Dx_Pos);
        }
    }

    /* TSCR2Dx Timer Status Clear Register Dx */
    if (p_instance_ctrl->p_reg->SB[subblock].TSR2D != 0U) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* REFDxy - Output pulse after MIN guard ON flag Dx3 to Dx0 */
        mask2 = (uint16_t)
                ((uint32_t) status_channel_mask <<
                 ((uint32_t) R_ATU_TIMER_D_SB_TSR2D_REFDx0_Pos + (uint32_t) base_channel));
        if ((p_instance_ctrl->p_reg->SB[subblock].TSR2D & mask2) != 0U) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            p_instance_ctrl->p_reg->SB[subblock].TSCR2D |= (uint16_t)   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                           ((uint32_t) status_channel_mask <<
                                                            ((uint32_t) R_ATU_TIMER_D_SB_TSCR2D_REFCDx0_Pos +
                                                             (uint32_t) base_channel));
        }

        /* FEFDxy - Output pulse after MIN guard OFF flag Dx3 to Dx0 */
        mask2 = (uint16_t)
                ((uint32_t) status_channel_mask <<
                 ((uint32_t) R_ATU_TIMER_D_SB_TSR2D_FEFDx0_Pos + (uint32_t) base_channel));
        if ((p_instance_ctrl->p_reg->SB[subblock].TSR2D & mask2) != 0U) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            p_instance_ctrl->p_reg->SB[subblock].TSCR2D |= (uint16_t)   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                           ((uint32_t) status_channel_mask <<
                                                            ((uint32_t) R_ATU_TIMER_D_SB_TSCR2D_FEFCDx0_Pos +
                                                             (uint32_t) base_channel));
        }
    }
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to ATU instance control block
 * @param[in]     event      Event code
 * @param[in]     capture    Event capture counts (if applicable)
 **********************************************************************************************************************/
static void r_atu_timerd_call_callback (atu_timerd_instance_ctrl_t * p_ctrl, timer_event_t event, uint32_t capture) /* PRQA S 3673 # Advisory R-8.13 */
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
 * Interrupt service routines
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void atu_timerd_int_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE;

    /* Recover ISR context saved in open. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);
    atu_timerd_instance_ctrl_t      * p_instance_ctrl = (atu_timerd_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    atu_timerd_extended_cfg_t const * p_extend        =
        (atu_timerd_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;                                    /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t channel  = p_instance_ctrl->p_cfg->channel;
    uint8_t subblock = p_extend->subblock;

    uint32_t      capture                 = (0U);
    timer_event_t event                   = TIMER_EVENT_CYCLE_END;
    uint8_t       complete_interrupt_flag = (0U);
    uint8_t       base_channel            = (0U);
    uint8_t       status_channel_mask     = (0U);

    capture = (uint32_t) p_instance_ctrl->p_reg->SB[subblock].TCNT1D;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    complete_interrupt_flag |= (uint8_t)
                               ((p_instance_ctrl->p_reg_mul->SB[subblock].MPSTRD >> /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                 ((uint32_t) R_ATU_TIMER_D_MULTI_SB_MPSTRD_MPCFDx0_Pos + ((uint32_t) channel * 8U))) &
                                1U);

    if ((ATU_TIMERD_MULTISHOT_PULSE_MODE == p_extend->operation_mode))
    {
        if (ATU_TIMERD_MULTISHOT_WRITE_INT_SYNC_DISABLE != p_extend->channel_sync_int)
        {
            atu_timerd_peer_channel_handler_t const * p_peer_channel_handler =
                (atu_timerd_peer_channel_handler_t *) p_extend->peer_channel;
            const timer_cfg_t          * p_peer_channel_cfg  = p_peer_channel_handler->peer_cfg;
            atu_timerd_instance_ctrl_t * p_peer_channel_ctrl = p_peer_channel_handler->peer_ctrl;

            complete_interrupt_flag |= (uint8_t)
                                       ((p_peer_channel_ctrl->p_reg_mul->SB[subblock].MPSTRD >> /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                         ((uint32_t) R_ATU_TIMER_D_MULTI_SB_MPSTRD_MPCFDx0_Pos +
                                          ((uint32_t) p_peer_channel_cfg->channel * 8U) - 1U)) &
                                        2U);

            r_atu_timerd_multishot_isr_handling(p_instance_ctrl,
                                                p_peer_channel_ctrl,
                                                p_peer_channel_cfg,
                                                complete_interrupt_flag);
        }
        else
        {
            r_atu_timerd_multishot_isr_handling(p_instance_ctrl, NULL, NULL, complete_interrupt_flag);
        }
    }

    if (p_extend->channel_sync == ATU_TIMERD_MULTISHOT_TWO_CHANNEL_SYNC)
    {
        if ((channel == CHANNEL_0) || (channel == CHANNEL_1))
        {
            base_channel = CHANNEL_0;
        }
        else if ((channel == CHANNEL_2) || (channel == CHANNEL_3))
        {
            base_channel = CHANNEL_2;
        }
        else
        {
            /* Do nothing */
        }

        status_channel_mask = REG_2_BIT;
    }
    else
    {
        base_channel        = channel;
        status_channel_mask = REG_1_BIT;
    }

    r_atu_timerd_clear_flag(p_instance_ctrl, complete_interrupt_flag, status_channel_mask, base_channel);

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        r_atu_timerd_call_callback(p_instance_ctrl, event, capture);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE;
}
