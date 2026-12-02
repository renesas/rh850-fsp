/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_gtm_mcs.h"                 /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Pointers to the per-channel registers of a single MCS channel. */
typedef struct st_gtm_mcs_ch_reg                            /* PRQA S 3213, 1536 # Advisory R-2.4, Advisory R-2.4 */
{
    volatile uint32_t       * p_ctrl;                       ///< MCSn_CHm_CTRL.
    volatile uint32_t       * p_pc;                         ///< MCSn_CHm_PC.
    volatile uint32_t       * p_irq_en;                     ///< MCSn_CHm_IRQ_EN.
    volatile uint32_t       * p_irq_forcint;                ///< MCSn_CHm_IRQ_FORCINT.
    volatile uint32_t       * p_irq_mode;                   ///< MCSn_CHm_IRQ_MODE.
    volatile uint32_t       * p_eirq_en;                    ///< MCSn_CHm_EIRQ_EN.
    volatile uint32_t       * p_irq_notify;                 ///< MCSn_CHm_IRQ_NOTIFY (write-1-to-clear).
    volatile const uint32_t * p_acb;                        ///< MCSn_CHm_ACB (read-only).
    volatile const uint32_t * p_mhb;                        ///< MCSn_CHm_MHB (read-only).
    volatile uint32_t       * p_r[GTM_MCS_NUMBER_REGISTER]; ///< MCSn_CHm_R0 .. MCSn_CHm_R7.
} gtm_mcs_ch_reg_t;

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
static fsp_err_t gtm_mcs_open_param_check(gtm_mcs_cfg_t const * const p_cfg);

#endif
static fsp_err_t gtm_mcs_common_init(gtm_mcs_instance_ctrl_t * p_instance_ctrl);
static fsp_err_t gtm_mcs_hardware_init(gtm_mcs_instance_ctrl_t * p_instance_ctrl);
static fsp_err_t gtm_mcs_irq_init(gtm_mcs_instance_ctrl_t * p_instance_ctrl);
static fsp_err_t gtm_mcs_irq_deinit(gtm_mcs_instance_ctrl_t * p_instance_ctrl);
static void      gtm_mcs_call_callback(gtm_mcs_instance_ctrl_t * p_instance_ctrl, gtm_mcs_callback_args_t * p_args);
static void      gtm_mcs_channel_reg_get(gtm_mcs_instance_ctrl_t * p_instance_ctrl,
                                         gtm_mcs_channel_t         channel,
                                         gtm_mcs_ch_reg_t * const  p_ch_reg);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
extern void gtm_mcs_int_isr(gtm_mcs_instance_ctrl_t * p_instance_ctrl, gtm_mcs_channel_t channel);   /* PRQA S 1513 # DP_MSR_R-8.5_UC1 */
extern void gtm_mcs_e_int_isr(gtm_mcs_instance_ctrl_t * p_instance_ctrl, gtm_mcs_channel_t channel); /* PRQA S 1513 # DP_MSR_R-8.5_UC1 */
extern void gtm_mcs_s_int_isr(gtm_mcs_instance_ctrl_t * p_instance_ctrl, gtm_mcs_sint_t sint);       /* PRQA S 1513 # DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/

/* This table is used to store the context in the ISR. */
void * gp_gtm_mcs_isr_context[GTM_MCS_ISR_MAX_ENTRIES]; /* PRQA S 1504 # Advisory R-8.7 */

/* GTM_MCS implementation of interface. */
const gtm_mcs_api_t g_gtm_mcs_on_gtm_mcs =              /* PRQA S 1502 # Advisory R-2.8 */
{
    .open              = R_GTM_MCS_Open,                /* PRQA S 3635 # Advisory R-17.12 */
    .close             = R_GTM_MCS_Close,               /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet       = R_GTM_MCS_CallbackSet,         /* PRQA S 3635 # Advisory R-17.12 */
    .ramReset          = R_GTM_MCS_RamReset,            /* PRQA S 3635 # Advisory R-17.12 */
    .programLoad       = R_GTM_MCS_ProgramLoad,         /* PRQA S 3635 # Advisory R-17.12 */
    .programVerify     = R_GTM_MCS_ProgramVerify,       /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet         = R_GTM_MCS_StatusGet,           /* PRQA S 3635 # Advisory R-17.12 */
    .triggerSet        = R_GTM_MCS_TriggerSet,          /* PRQA S 3635 # Advisory R-17.12 */
    .triggerClear      = R_GTM_MCS_TriggerClear,        /* PRQA S 3635 # Advisory R-17.12 */
    .channelEnable     = R_GTM_MCS_ChannelEnable,       /* PRQA S 3635 # Advisory R-17.12 */
    .channelDisable    = R_GTM_MCS_ChannelDisable,      /* PRQA S 3635 # Advisory R-17.12 */
    .channelReset      = R_GTM_MCS_ChannelReset,        /* PRQA S 3635 # Advisory R-17.12 */
    .channelAruCancel  = R_GTM_MCS_ChannelAruCancel,    /* PRQA S 3635 # Advisory R-17.12 */
    .channelWaitCancel = R_GTM_MCS_ChannelWaitCancel,   /* PRQA S 3635 # Advisory R-17.12 */
    .channelErrClear   = R_GTM_MCS_ChannelErrClear,     /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_MCS
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Public functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initialize GTM_MCS module and apply configurations.
 * Implements @ref gtm_mcs_api_t::open.
 *
 * @note This API can only operate properly if GTM_CTRL.RF_PROT is cleared.
 *
 * @retval FSP_SUCCESS                      GTM_MCS module is initialized successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN             Module is already open.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_TIMEOUT                  Timeout.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_Open (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl;         /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t id_isr_context = (0U);

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != ((gtm_mcs_extended_cfg_t const *) p_cfg->p_extend)); /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(GTM_MCS_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE > p_cfg->instance, FSP_ERR_INVALID_ARGUMENT);

    /* Validate the configuration before any MCS register is written. */
    err = gtm_mcs_open_param_check(p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#endif

    /* Save configuration structure. */
    p_instance_ctrl->p_cfg             = p_cfg;
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;

    /* Initialize base register and base address. */
    err = gtm_mcs_common_init(p_instance_ctrl);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /* Initialize hardware configuration. */
    err = gtm_mcs_hardware_init(p_instance_ctrl);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /* Enable interrupts. */
    err = gtm_mcs_irq_init(p_instance_ctrl);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /* Mark driver as open. */
    p_instance_ctrl->open = GTM_MCS_OPEN;

    /* Save current control instance block to be used in interrupt service routines. */
    id_isr_context = p_instance_ctrl->p_cfg->instance;
    gp_gtm_mcs_isr_context[id_isr_context] = p_instance_ctrl;

    return err;
}                                                                                   /* End of function R_GTM_MCS_Open(). */

/*******************************************************************************************************************//**
 * De-initialize GTM_MCS module and clear driver configurations.
 * Implements @ref gtm_mcs_api_t::close.
 *
 * @retval FSP_SUCCESS                      GTM_MCS module is de-initialized successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_Close (gtm_mcs_ctrl_t * const p_ctrl)                           /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t id_isr_context = (0U);

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Reset all channels. */
    p_instance_ctrl->p_reg->MCSn_RESET = (uint32_t) GTM_MCS_RESET_ALL_CHANNEL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Disable interrupts. */
    err = gtm_mcs_irq_deinit(p_instance_ctrl);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /* Mark driver as close. */
    p_instance_ctrl->open = GTM_MCS_CLOSE;

    /* Clear current control instance block to be used in interrupt service routines. */
    id_isr_context = p_instance_ctrl->p_cfg->instance;
    gp_gtm_mcs_isr_context[id_isr_context] = NULL;

    return err;
}                                                                        /* End of function R_GTM_MCS_Close(). */

/*******************************************************************************************************************//**
 * Update the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref gtm_mcs_api_t::callbackSet.
 *
 * @retval FSP_SUCCESS                      Callback is updated successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_CallbackSet (gtm_mcs_ctrl_t * const          p_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                 void (                        * p_callback)(gtm_mcs_callback_args_t * p_args),
                                 void * const                    p_context,
                                 gtm_mcs_callback_args_t * const p_callback_memory)
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context. */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return err;
}                                                            /* End of function R_GTM_MCS_CallbackSet(). */

/*******************************************************************************************************************//**
 * Initialize MCS memory content with zeros.
 * Implements @ref gtm_mcs_api_t::ramReset.
 *
 * @note This API can only operate properly if GTM_CTRL.RF_PROT is cleared.
 *
 * @retval FSP_SUCCESS                      RAM is reset successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_HW_CONDITION     RAM is not ready for resetting.
 * @retval FSP_ERR_TIMEOUT                  Timeout.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_RamReset (gtm_mcs_ctrl_t * const p_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    uint32_t old_rf_prot = (0U);

    volatile uint32_t wait_cycle = GTM_MCS_RAM_RESET_TIMEOUT;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((GTM_MCS_BIT_CLEAR == p_instance_ctrl->p_reg->MCSn_CH0_CTRL_b.EN) && /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */ \
                     (GTM_MCS_BIT_CLEAR == p_instance_ctrl->p_reg->MCSn_CH1_CTRL_b.EN) && /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */ \
                     (GTM_MCS_BIT_CLEAR == p_instance_ctrl->p_reg->MCSn_CH2_CTRL_b.EN) && /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */ \
                     (GTM_MCS_BIT_CLEAR == p_instance_ctrl->p_reg->MCSn_CH3_CTRL_b.EN) && /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */ \
                     (GTM_MCS_BIT_CLEAR == p_instance_ctrl->p_reg->MCSn_CH4_CTRL_b.EN) && /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */ \
                     (GTM_MCS_BIT_CLEAR == p_instance_ctrl->p_reg->MCSn_CH5_CTRL_b.EN) && /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */ \
                     (GTM_MCS_BIT_CLEAR == p_instance_ctrl->p_reg->MCSn_CH6_CTRL_b.EN) && /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */ \
                     (GTM_MCS_BIT_CLEAR == p_instance_ctrl->p_reg->MCSn_CH7_CTRL_b.EN),   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                     FSP_ERR_INVALID_HW_CONDITION);
#endif

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Disable write-protection to GTM registers. */
    old_rf_prot = p_instance_ctrl->p_gtm_arch->GTM0_CTRL_b.RF_PROT;                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_gtm_arch->GTM0_CTRL_b.RF_PROT = GTM_MCS_BIT_CLEAR;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset MCS RAM. */
    p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.RAM_RST = (uint32_t) GTM_MCS_RAM_RST_INITIATE;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Waiting until the MCS RAM done resetting. */
    while ((uint32_t) GTM_MCS_RAM_RST_RUNNING == p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.RAM_RST) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        if (wait_cycle == 0U)
        {
            err = FSP_ERR_TIMEOUT;
            break;
        }

        wait_cycle = wait_cycle - 1U;
    }

    /* Enable write-protection to GTM registers. */
    p_instance_ctrl->p_gtm_arch->GTM0_CTRL_b.RF_PROT = old_rf_prot; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return err;
}                                                                  /* End of function R_GTM_MCS_RamReset(). */

/*******************************************************************************************************************//**
 * Load MCS program in form of C-array into MCS RAM.
 * Implements @ref gtm_mcs_api_t::programLoad.
 *
 * @retval FSP_SUCCESS                      MCS program is loaded successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_TIMEOUT                  Timeout.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ProgramLoad (gtm_mcs_ctrl_t * const p_ctrl,    /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
                                 uint32_t * const       p_program, /* PRQA S 3673 # Advisory R-8.13 */
                                 uint32_t               offset,
                                 uint32_t               size)
{
    fsp_err_t err = FSP_SUCCESS;

    uintptr_t mcs_ram_start = (0U);
    uint32_t  mcs_ram_entry = (0U);

    volatile uint32_t * p_mcs_prog;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_program);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((0U == (offset & GTM_MCS_ALIGN_4_BYTE)), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((0U == (size & GTM_MCS_ALIGN_4_BYTE)), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((GTM_MCS_MAX_MEM_SIZE_IN_BYTE > size), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((GTM_MCS_MAX_MEM_SIZE_IN_BYTE > (size + offset)), FSP_ERR_INVALID_ARGUMENT);
#endif

    volatile uint32_t wait_cycle = GTM_MCS_RAM_RESET_TIMEOUT;

    /* Verify MCS RAM not in reset state. */
    while (GTM_MCS_RAM_RST_RUNNING == (gtm_mcs_ram_rst_t) p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.RAM_RST) /* PRQA S 4342, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        if (wait_cycle == 0U)
        {
            err = FSP_ERR_TIMEOUT;

            return err;
        }

        wait_cycle = wait_cycle - 1U;
    }

    /* Retrieve MCS memory address to load program. */
    mcs_ram_start = ((uintptr_t) (p_instance_ctrl->p_ram) + offset);

    /* Retrieve number of instructions. */
    mcs_ram_entry = (size / GTM_MCS_INSTR_SIZE_IN_BYTE);

    /* Initialize pointer to save program in MCS memory. */
    p_mcs_prog = (volatile uint32_t *) mcs_ram_start;

    /* Load MCS program into MCS RAM. */
    for (uint32_t index = 0U; index < mcs_ram_entry; index++)
    {
        p_mcs_prog[index] = p_program[index];
    }

    return err;
}                                                                    /* End of function R_GTM_MCS_ProgramLoad(). */

/*******************************************************************************************************************//**
 * Verify MCS program in form of C-array against the content of MCS RAM.
 * Implements @ref gtm_mcs_api_t::programVerify.
 *
 * @note Call this function with the same p_program, offset and size passed to @ref R_GTM_MCS_ProgramLoad() to confirm
 * the MCS program reached MCS RAM intact.
 *
 * @retval FSP_SUCCESS                      MCS RAM content matches the MCS program.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_TIMEOUT                  Timeout.
 * @retval FSP_ERR_INVALID_DATA             MCS RAM content differs from the MCS program.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ProgramVerify (gtm_mcs_ctrl_t * const p_ctrl,    /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
                                   uint32_t * const       p_program, /* PRQA S 3673 # Advisory R-8.13 */
                                   uint32_t               offset,
                                   uint32_t               size)
{
    fsp_err_t err = FSP_SUCCESS;

    uintptr_t mcs_ram_start = (0U);
    uint32_t  mcs_ram_entry = (0U);

    volatile uint32_t * p_mcs_prog;                                                 /* PRQA S 3678 # Advisory R-8.13 */

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_program);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((0U == (offset & GTM_MCS_ALIGN_4_BYTE)), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((0U == (size & GTM_MCS_ALIGN_4_BYTE)), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((GTM_MCS_MAX_MEM_SIZE_IN_BYTE > size), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((GTM_MCS_MAX_MEM_SIZE_IN_BYTE > (size + offset)), FSP_ERR_INVALID_ARGUMENT);
#endif

    volatile uint32_t wait_cycle = GTM_MCS_RAM_RESET_TIMEOUT;

    /* Verify MCS RAM not in reset state. MCS RAM content is not readable while the RAM reset is running. */
    while (GTM_MCS_RAM_RST_RUNNING == (gtm_mcs_ram_rst_t) p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.RAM_RST) /* PRQA S 4342, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        if (wait_cycle == 0U)
        {
            err = FSP_ERR_TIMEOUT;

            return err;
        }

        wait_cycle = wait_cycle - 1U;
    }

    /* Retrieve MCS memory address to verify program. */
    mcs_ram_start = ((uintptr_t) (p_instance_ctrl->p_ram) + offset);

    /* Retrieve number of instructions. */
    mcs_ram_entry = (size / GTM_MCS_INSTR_SIZE_IN_BYTE);

    /* Initialize pointer to read program from MCS memory. */
    p_mcs_prog = (volatile uint32_t *) mcs_ram_start;

    /* Compare MCS RAM content against the MCS program. */
    for (uint32_t index = 0U; index < mcs_ram_entry; index++)
    {
        if (p_mcs_prog[index] != p_program[index])
        {
            err = FSP_ERR_INVALID_DATA;

            return err;
        }
    }

    return err;
}                                                                                                /* End of function R_GTM_MCS_ProgramVerify(). */

/*******************************************************************************************************************//**
 * Get current status of MCS instance.
 * Implements @ref gtm_mcs_api_t::statusGet.
 *
 * @retval FSP_SUCCESS                      Status of MCS instance is updated successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_StatusGet (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_status_t * const p_status) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    uint8_t          trigger = (0U);
    uint8_t          channel = (0U);
    uint32_t         ch_ctrl = (0U);
    gtm_mcs_ch_reg_t ch_reg;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Retrieve RAM reset status. */
    p_status->ram_rst = (gtm_mcs_ram_rst_t) p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.RAM_RST;          /* PRQA S 4342, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Retrieve error source id. If multiple errors occur, only the type of first error is returned. */
    p_status->err_src_id = (gtm_mcs_err_src_id_t) p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.ERR_SRC_ID; /* PRQA S 4342, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Retrieve status of trigger register. */
    for (trigger = 0U; trigger < BSP_FEATURE_GTM_MCS_NUMBER_TRIGGER; trigger++)
    {
        p_status->trigger[trigger] = (uint8_t)
                                     ((p_instance_ctrl->p_reg->MCSn_CTRG & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                       (((uint32_t) GTM_MCS_BIT_SET << (uint32_t) trigger))) >> trigger);
    }

    /* Retrieve status of internal registers of each MCS channel. */
    for (channel = 0U; channel < BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL; channel++)
    {
        gtm_mcs_channel_reg_get(p_instance_ctrl, (gtm_mcs_channel_t) channel, &ch_reg); /* PRQA S 4342 # Advisory R-10.5 */

        /* Sample the control register once so that all reported flags belong to the same snapshot. */
        ch_ctrl = *ch_reg.p_ctrl;

        p_status->ch_status[channel].en =
            ((ch_ctrl & R_GTM0_MCS0_MCSn_CH0_CTRL_EN_Msk) >> R_GTM0_MCS0_MCSn_CH0_CTRL_EN_Pos);         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_status->ch_status[channel].irq =
            ((ch_ctrl & R_GTM0_MCS0_MCSn_CH0_CTRL_IRQ_Msk) >> R_GTM0_MCS0_MCSn_CH0_CTRL_IRQ_Pos);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_status->ch_status[channel].err =
            ((ch_ctrl & R_GTM0_MCS0_MCSn_CH0_CTRL_ERR_Msk) >> R_GTM0_MCS0_MCSn_CH0_CTRL_ERR_Pos);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_status->ch_status[channel].cy =
            ((ch_ctrl & R_GTM0_MCS0_MCSn_CH0_CTRL_CY_Msk) >> R_GTM0_MCS0_MCSn_CH0_CTRL_CY_Pos);         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_status->ch_status[channel].z =
            ((ch_ctrl & R_GTM0_MCS0_MCSn_CH0_CTRL_Z_Msk) >> R_GTM0_MCS0_MCSn_CH0_CTRL_Z_Pos);           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_status->ch_status[channel].v =
            ((ch_ctrl & R_GTM0_MCS0_MCSn_CH0_CTRL_V_Msk) >> R_GTM0_MCS0_MCSn_CH0_CTRL_V_Pos);           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_status->ch_status[channel].n =
            ((ch_ctrl & R_GTM0_MCS0_MCSn_CH0_CTRL_N_Msk) >> R_GTM0_MCS0_MCSn_CH0_CTRL_N_Pos);           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_status->ch_status[channel].cat =
            ((ch_ctrl & R_GTM0_MCS0_MCSn_CH0_CTRL_CAT_Msk) >> R_GTM0_MCS0_MCSn_CH0_CTRL_CAT_Pos);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_status->ch_status[channel].cwt =
            ((ch_ctrl & R_GTM0_MCS0_MCSn_CH0_CTRL_CWT_Msk) >> R_GTM0_MCS0_MCSn_CH0_CTRL_CWT_Pos);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_status->ch_status[channel].sat =
            ((ch_ctrl & R_GTM0_MCS0_MCSn_CH0_CTRL_SAT_Msk) >> R_GTM0_MCS0_MCSn_CH0_CTRL_SAT_Pos);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#if (BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE)
        p_status->ch_status[channel].sp_cnt =
            ((ch_ctrl & R_GTM0_MCS0_MCSn_CH0_CTRL_SP_CNT_Msk) >> R_GTM0_MCS0_MCSn_CH0_CTRL_SP_CNT_Pos); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#else
        p_status->ch_status[channel].sp_cnt = GTM_MCS_BIT_CLEAR;                                        // reserved bit.
#endif

        p_status->ch_status[channel].pc  = *ch_reg.p_pc;
        p_status->ch_status[channel].acb = *ch_reg.p_acb;
        p_status->ch_status[channel].mhb = *ch_reg.p_mhb;

        /* Retrieve general-purpose registers R0..R7 of the channel. */
        p_status->ch_status[channel].r0 = *ch_reg.p_r[GTM_MCS_REGISTER_R0];
        p_status->ch_status[channel].r1 = *ch_reg.p_r[GTM_MCS_REGISTER_R1];
        p_status->ch_status[channel].r2 = *ch_reg.p_r[GTM_MCS_REGISTER_R2];
        p_status->ch_status[channel].r3 = *ch_reg.p_r[GTM_MCS_REGISTER_R3];
        p_status->ch_status[channel].r4 = *ch_reg.p_r[GTM_MCS_REGISTER_R4];
        p_status->ch_status[channel].r5 = *ch_reg.p_r[GTM_MCS_REGISTER_R5];
        p_status->ch_status[channel].r6 = *ch_reg.p_r[GTM_MCS_REGISTER_R6];
        p_status->ch_status[channel].r7 = *ch_reg.p_r[GTM_MCS_REGISTER_R7];
    }

    return err;
}                                                                                    /* End of function R_GTM_MCS_StatusGet(). */

/*******************************************************************************************************************//**
 * Set trigger bit of trigger register.
 * Implements @ref gtm_mcs_api_t::triggerSet.
 *
 * @retval FSP_SUCCESS                      Trigger bit is set successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_TriggerSet (gtm_mcs_ctrl_t * const p_ctrl, uint32_t trigger_bit) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl;  /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_TRIGGER > trigger_bit, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Set trigger bit. */
    p_instance_ctrl->p_reg->MCSn_STRG = ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) trigger_bit); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}                                                                                               /* End of function R_GTM_MCS_TriggerSet(). */

/*******************************************************************************************************************//**
 * Clear trigger bit of trigger register.
 * Implements @ref gtm_mcs_api_t::triggerClear.
 *
 * @retval FSP_SUCCESS                      Trigger bit is cleared successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_TriggerClear (gtm_mcs_ctrl_t * const p_ctrl, uint32_t trigger_bit)          /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl;             /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_TRIGGER > trigger_bit, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Clear trigger bit. */
    p_instance_ctrl->p_reg->MCSn_CTRG = ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) trigger_bit); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}                                                                                               /* End of function R_GTM_MCS_TriggerClear(). */

/*******************************************************************************************************************//**
 * Enable MCS channel.
 * Implements @ref gtm_mcs_api_t::channelEnable.
 *
 * @retval FSP_SUCCESS                      Channel is enabled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ChannelEnable (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel)    /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_ch_reg_t ch_reg;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Resolve the registers of the channel and enable it. */
    gtm_mcs_channel_reg_get(p_instance_ctrl, channel, &ch_reg);

    *ch_reg.p_ctrl |= (((uint32_t) GTM_MCS_BIT_SET << R_GTM0_MCS0_MCSn_CH0_CTRL_EN_Pos) &     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                       R_GTM0_MCS0_MCSn_CH0_CTRL_EN_Msk);                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}                                                                                             /* End of function R_GTM_MCS_ChannelEnable(). */

/*******************************************************************************************************************//**
 * Disable MCS channel.
 * Implements @ref gtm_mcs_api_t::channelDisable.
 *
 * @retval FSP_SUCCESS                      Channel is disabled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ChannelDisable (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_ch_reg_t ch_reg;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Resolve the registers of the channel and disable it. */
    gtm_mcs_channel_reg_get(p_instance_ctrl, channel, &ch_reg);

    *ch_reg.p_ctrl &= (uint32_t) ~R_GTM0_MCS0_MCSn_CH0_CTRL_EN_Msk;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Cancel any pending blocking ARU transfer and WURM instruction on the channel. */
    p_instance_ctrl->p_reg->MCSn_CAT = ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) channel);  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CWT = ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) channel);  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}                                                                                           /* End of function R_GTM_MCS_ChannelDisable(). */

/*******************************************************************************************************************//**
 * Reset channel by software.
 * Implements @ref gtm_mcs_api_t::channelReset.
 *
 * @retval FSP_SUCCESS                      Channel is reset successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ChannelReset (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl;         /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Reset channel. */
    p_instance_ctrl->p_reg->MCSn_RESET = ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) channel);    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}                                                                                               /* End of function R_GTM_MCS_ChannelReset(). */

/*******************************************************************************************************************//**
 * Cancel ARU transfer for channel.
 * Implements @ref gtm_mcs_api_t::channelAruCancel.
 *
 * @retval FSP_SUCCESS                      ARU transfer is cancelled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ChannelAruCancel (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl;             /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Cancel ARU transfer for channel. */
    p_instance_ctrl->p_reg->MCSn_CAT = ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) channel);       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}                                                                                                /* End of function R_GTM_MCS_ChannelAruCancel(). */

/*******************************************************************************************************************//**
 * Cancel waiting instruction for channel.
 * Implements @ref gtm_mcs_api_t::channelWaitCancel.
 *
 * @retval FSP_SUCCESS                      Waiting instruction is cancelled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ChannelWaitCancel (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl;              /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Cancel waiting instruction for channel. */
    p_instance_ctrl->p_reg->MCSn_CWT = ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) channel);     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}                                                                                              /* End of function R_GTM_MCS_ChannelWaitCancel(). */

/*******************************************************************************************************************//**
 * Clear error state for channel.
 * Implements @ref gtm_mcs_api_t::channelErrClear.
 *
 * @note This function can be used to clear ERR_IRQ type.
 *
 * @retval FSP_SUCCESS                      Error state is cleared successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ChannelErrClear (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl;            /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Clear error state for channel. */
    p_instance_ctrl->p_reg->MCSn_ERR = ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}                                                                                          /* End of function R_GTM_MCS_ChannelErrClear(). */

/*******************************************************************************************************************//**
 * Read data from the general-purpose register of channel.
 *
 * @retval FSP_SUCCESS                      Register value is read successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ChannelRegRead (gtm_mcs_ctrl_t * const p_ctrl,                         /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                    gtm_mcs_channel_t      channel,
                                    gtm_mcs_register_t     reg_id,
                                    uint32_t * const       p_value)
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_ch_reg_t ch_reg;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_value);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_MCS_NUMBER_REGISTER > (uint32_t) reg_id, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Resolve the registers of the channel and read the requested general-purpose register. */
    gtm_mcs_channel_reg_get(p_instance_ctrl, channel, &ch_reg);

    *p_value = *ch_reg.p_r[reg_id];

    return err;
}                                                                   /* End of function R_GTM_MCS_ChannelRegRead(). */

/*******************************************************************************************************************//**
 * Write data to the general-purpose register of channel.
 *
 * @retval FSP_SUCCESS                      Register value is written successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ChannelRegWrite (gtm_mcs_ctrl_t * const p_ctrl, /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                     gtm_mcs_channel_t      channel,
                                     gtm_mcs_register_t     reg_id,
                                     uint32_t               value)
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_ch_reg_t ch_reg;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_MCS_NUMBER_REGISTER > (uint32_t) reg_id, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Resolve the registers of the channel and write the requested general-purpose register. */
    gtm_mcs_channel_reg_get(p_instance_ctrl, channel, &ch_reg);

    *ch_reg.p_r[reg_id] = value;

    return err;
}                                                                                                                  /* End of function R_GTM_MCS_ChannelRegWrite(). */

/*******************************************************************************************************************//**
 * Read the program counter of channel.
 *
 * @note The program counter is a byte-wise address pointing into the MCS memory.
 *
 * @retval FSP_SUCCESS                      Program counter is read successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ChannelPcGet (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel, uint32_t * const p_pc) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_ch_reg_t ch_reg;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_pc);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Resolve the registers of the channel and read the program counter. */
    gtm_mcs_channel_reg_get(p_instance_ctrl, channel, &ch_reg);

    *p_pc = ((*ch_reg.p_pc & R_GTM0_MCS0_MCSn_CH0_PC_PC_Msk) >> R_GTM0_MCS0_MCSn_CH0_PC_PC_Pos);         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}                                                                                                        /* End of function R_GTM_MCS_ChannelPcGet(). */

/*******************************************************************************************************************//**
 * Write the program counter of channel.
 *
 * @note The program counter is a byte-wise address pointing into the MCS memory. Its bits 0 and 1 are always written
 * as zeros by the hardware, so pc must be 4-byte aligned.
 *
 * @note The program counter is only writable while the corresponding MCS channel is disabled. Call
 * @ref R_GTM_MCS_ChannelDisable() beforehand, otherwise the write is rejected.
 *
 * @retval FSP_SUCCESS                      Program counter is written successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range or not 4-byte aligned.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Channel is enabled.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ChannelPcSet (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel, uint32_t pc) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_ch_reg_t ch_reg;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((0U == (pc & GTM_MCS_ALIGN_4_BYTE)), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((GTM_MCS_MAX_MEM_SIZE_IN_BYTE > pc), FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Resolve the registers of the channel. */
    gtm_mcs_channel_reg_get(p_instance_ctrl, channel, &ch_reg);

    /* The program counter is only writable while the channel is disabled. */
    if (GTM_MCS_BIT_CLEAR != (*ch_reg.p_ctrl & R_GTM0_MCS0_MCSn_CH0_CTRL_EN_Msk)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        err = FSP_ERR_INVALID_HW_CONDITION;

        return err;
    }

    /* Write the program counter. */
    *ch_reg.p_pc = (uint32_t) ((*ch_reg.p_pc & ~R_GTM0_MCS0_MCSn_CH0_PC_PC_Msk) |                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                               ((pc << R_GTM0_MCS0_MCSn_CH0_PC_PC_Pos) & R_GTM0_MCS0_MCSn_CH0_PC_PC_Msk)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return err;
}                                                                                                          /* End of function R_GTM_MCS_ChannelPcSet(). */

/*******************************************************************************************************************//**
 * Enable the internal signalization of IRQ for channel.
 *
 * @note It is strongly recommended not to enable both normal interrupt and error interrupt at the same time.
 *
 * @note One call enables the single interrupt type given by irq_type. Repeat the call to cover several types.
 *
 * @retval FSP_SUCCESS                      IRQ is enabled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ChannelIrqEnable (gtm_mcs_ctrl_t * const p_ctrl,                                       /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                      gtm_mcs_channel_t      channel,
                                      gtm_mcs_irq_type_t     irq_type)
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_ch_reg_t ch_reg;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(((GTM_MCS_MCS_IRQ == irq_type) || (GTM_MCS_STK_ERR_IRQ == irq_type) ||
                      (GTM_MCS_ERR_IRQ == irq_type)),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Resolve the registers of the channel. */
    gtm_mcs_channel_reg_get(p_instance_ctrl, channel, &ch_reg);

    /* Enable IRQ for channel. */
    if (GTM_MCS_MCS_IRQ == irq_type)
    {
        *ch_reg.p_irq_en |= (uint32_t) R_GTM0_MCS0_MCSn_CH0_IRQ_EN_MCS_IRQ_EN_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

#if (BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE)
    else if (GTM_MCS_STK_ERR_IRQ == irq_type)
    {
        *ch_reg.p_irq_en |= (uint32_t) R_GTM0_MCS0_MCSn_CH0_IRQ_EN_STK_ERR_IRQ_EN_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
#endif                                                                                 /* (BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE) */ /* PRQA S 2053 # Advisory D-4.4 */
    else if (GTM_MCS_ERR_IRQ == irq_type)
    {
        *ch_reg.p_irq_en |= (uint32_t) R_GTM0_MCS0_MCSn_CH0_IRQ_EN_ERR_IRQ_EN_Msk;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Do nothing. */
    }

    return err;
}                                                                     /* End of function R_GTM_MCS_ChannelIrqEnable(). */

/*******************************************************************************************************************//**
 * Disable the internal signalization of IRQ for channel.
 *
 * @note One call disables the single interrupt type given by irq_type. Repeat the call to cover several types.
 *
 * @retval FSP_SUCCESS                      IRQ is disabled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ChannelIrqDisable (gtm_mcs_ctrl_t * const p_ctrl, /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                       gtm_mcs_channel_t      channel,
                                       gtm_mcs_irq_type_t     irq_type)
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_ch_reg_t ch_reg;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(((GTM_MCS_MCS_IRQ == irq_type) || (GTM_MCS_STK_ERR_IRQ == irq_type) ||
                      (GTM_MCS_ERR_IRQ == irq_type)),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Resolve the registers of the channel. */
    gtm_mcs_channel_reg_get(p_instance_ctrl, channel, &ch_reg);

    /* Disable IRQ for channel. */
    if (GTM_MCS_MCS_IRQ == irq_type)
    {
        *ch_reg.p_irq_en &= (uint32_t) ~R_GTM0_MCS0_MCSn_CH0_IRQ_EN_MCS_IRQ_EN_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

#if (BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE)
    else if (GTM_MCS_STK_ERR_IRQ == irq_type)
    {
        *ch_reg.p_irq_en &= (uint32_t) ~R_GTM0_MCS0_MCSn_CH0_IRQ_EN_STK_ERR_IRQ_EN_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
#endif                                                                                  /* (BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE) */ /* PRQA S 2053 # Advisory D-4.4 */
    else if (GTM_MCS_ERR_IRQ == irq_type)
    {
        *ch_reg.p_irq_en &= (uint32_t) ~R_GTM0_MCS0_MCSn_CH0_IRQ_EN_ERR_IRQ_EN_Msk;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Do nothing. */
    }

    return err;
}                                                                     /* End of function R_GTM_MCS_ChannelIrqDisable(). */

/*******************************************************************************************************************//**
 * Enable the global signalization of IRQ for channel as EIRQ.
 *
 * @note It is strongly recommended not to enable both normal interrupt and error interrupt at the same time.
 *
 * @note One call enables the single interrupt type given by eirq_type. Repeat the call to cover several types.
 *
 * @retval FSP_SUCCESS                      EIRQ is enabled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ChannelEirqEnable (gtm_mcs_ctrl_t * const p_ctrl, /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                       gtm_mcs_channel_t      channel,
                                       gtm_mcs_irq_type_t     eirq_type)
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_ch_reg_t ch_reg;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(((GTM_MCS_MCS_IRQ == eirq_type) || (GTM_MCS_STK_ERR_IRQ == eirq_type) ||
                      (GTM_MCS_ERR_IRQ == eirq_type)),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Resolve the registers of the channel. */
    gtm_mcs_channel_reg_get(p_instance_ctrl, channel, &ch_reg);

    /* Enable EIRQ for channel. */
    if (GTM_MCS_MCS_IRQ == eirq_type)
    {
        *ch_reg.p_eirq_en |= (uint32_t) R_GTM0_MCS0_MCSn_CH0_EIRQ_EN_MCS_EIRQ_EN_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

#if (BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE)
    else if (GTM_MCS_STK_ERR_IRQ == eirq_type)
    {
        *ch_reg.p_eirq_en |= (uint32_t) R_GTM0_MCS0_MCSn_CH0_EIRQ_EN_STK_ERR_EIRQ_EN_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
#endif                                                                                    /* (BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE) */ /* PRQA S 2053 # Advisory D-4.4 */
    else if (GTM_MCS_ERR_IRQ == eirq_type)
    {
        *ch_reg.p_eirq_en |= (uint32_t) R_GTM0_MCS0_MCSn_CH0_EIRQ_EN_ERR_EIRQ_EN_Msk;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Do nothing. */
    }

    return err;
}                                                                      /* End of function R_GTM_MCS_ChannelEirqEnable(). */

/*******************************************************************************************************************//**
 * Disable the global signalization of IRQ for channel as EIRQ.
 *
 * @note One call disables the single interrupt type given by eirq_type. Repeat the call to cover several types.
 *
 * @retval FSP_SUCCESS                      EIRQ is disabled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ChannelEirqDisable (gtm_mcs_ctrl_t * const p_ctrl, /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                        gtm_mcs_channel_t      channel,
                                        gtm_mcs_irq_type_t     eirq_type)
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_ch_reg_t ch_reg;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(((GTM_MCS_MCS_IRQ == eirq_type) || (GTM_MCS_STK_ERR_IRQ == eirq_type) ||
                      (GTM_MCS_ERR_IRQ == eirq_type)),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Resolve the registers of the channel. */
    gtm_mcs_channel_reg_get(p_instance_ctrl, channel, &ch_reg);

    /* Disable EIRQ for channel. */
    if (GTM_MCS_MCS_IRQ == eirq_type)
    {
        *ch_reg.p_eirq_en &= (uint32_t) ~R_GTM0_MCS0_MCSn_CH0_EIRQ_EN_MCS_EIRQ_EN_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

#if (BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE)
    else if (GTM_MCS_STK_ERR_IRQ == eirq_type)
    {
        *ch_reg.p_eirq_en &= (uint32_t) ~R_GTM0_MCS0_MCSn_CH0_EIRQ_EN_STK_ERR_EIRQ_EN_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
#endif                                                                                     /* (BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE) */ /* PRQA S 2053 # Advisory D-4.4 */
    else if (GTM_MCS_ERR_IRQ == eirq_type)
    {
        *ch_reg.p_eirq_en &= (uint32_t) ~R_GTM0_MCS0_MCSn_CH0_EIRQ_EN_ERR_EIRQ_EN_Msk;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Do nothing. */
    }

    return err;
}                                                                         /* End of function R_GTM_MCS_ChannelEirqDisable(). */

/*******************************************************************************************************************//**
 * Generate pseudo IRQ for channel by forcing setting of IRQ notify flag.
 *
 * @note This function can only operate properly if GTM_CTRL.RF_PROT is cleared.
 *
 * @retval FSP_SUCCESS                      Pseudo IRQ is triggered successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ChannelPsdIrqGenerate (gtm_mcs_ctrl_t * const p_ctrl, /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                           gtm_mcs_channel_t      channel,
                                           gtm_mcs_irq_type_t     irq_type)
{
    fsp_err_t err = FSP_SUCCESS;

    uint32_t old_rf_prot = (0U);

    gtm_mcs_ch_reg_t ch_reg;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(((GTM_MCS_MCS_IRQ == irq_type) || (GTM_MCS_STK_ERR_IRQ == irq_type) ||
                      (GTM_MCS_ERR_IRQ == irq_type)),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Resolve the registers of the channel. */
    gtm_mcs_channel_reg_get(p_instance_ctrl, channel, &ch_reg);

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Disable write-protection to GTM registers. */
    old_rf_prot = p_instance_ctrl->p_gtm_arch->GTM0_CTRL_b.RF_PROT;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_gtm_arch->GTM0_CTRL_b.RF_PROT = GTM_MCS_BIT_CLEAR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Generate IRQ by forcing setting of IRQ notify flag. */
    if (GTM_MCS_MCS_IRQ == irq_type)
    {
        *ch_reg.p_irq_forcint |= (uint32_t) R_GTM0_MCS0_MCSn_CH0_IRQ_FORCINT_TRG_MCS_IRQ_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

#if (BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE)
    else if (GTM_MCS_STK_ERR_IRQ == irq_type)
    {
        *ch_reg.p_irq_forcint |= (uint32_t) R_GTM0_MCS0_MCSn_CH0_IRQ_FORCINT_TRG_STK_ERR_IRQ_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
#endif                                                                                            /* (BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE) */ /* PRQA S 2053 # Advisory D-4.4 */
    else if (GTM_MCS_ERR_IRQ == irq_type)
    {
        *ch_reg.p_irq_forcint |= (uint32_t) R_GTM0_MCS0_MCSn_CH0_IRQ_FORCINT_TRG_ERR_IRQ_Msk;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Do nothing. */
    }

    /* Enable write-protection to GTM registers. */
    p_instance_ctrl->p_gtm_arch->GTM0_CTRL_b.RF_PROT = old_rf_prot; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    return err;
}                                                                   /* End of function R_GTM_MCS_ChannelPsdIrqGenerate(). */

/*******************************************************************************************************************//**
 * Clear IRQ state for channel.
 *
 * @note This function cannot be used to clear ERR_IRQ type if ERR_EIRQ_EN is set.
 *
 * @note One call clears the single interrupt type given by irq_type. Repeat the call to cover several types.
 *
 * @retval FSP_SUCCESS                      IRQ is cleared successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_ChannelIrqClear (gtm_mcs_ctrl_t * const p_ctrl, /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
                                     gtm_mcs_channel_t      channel,
                                     gtm_mcs_irq_type_t     irq_type)
{
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_ch_reg_t ch_reg;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(((GTM_MCS_MCS_IRQ == irq_type) || (GTM_MCS_STK_ERR_IRQ == irq_type) ||
                      (GTM_MCS_ERR_IRQ == irq_type)),
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Resolve the registers of the channel. */
    gtm_mcs_channel_reg_get(p_instance_ctrl, channel, &ch_reg);

    /* Clear IRQ state for channel. */
    if (GTM_MCS_MCS_IRQ == irq_type)
    {
        *ch_reg.p_irq_notify |= (uint32_t) R_GTM0_MCS0_MCSn_CH0_IRQ_NOTIFY_MCS_IRQ_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

#if (BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE)
    else if (GTM_MCS_STK_ERR_IRQ == irq_type)
    {
        *ch_reg.p_irq_notify |= (uint32_t) R_GTM0_MCS0_MCSn_CH0_IRQ_NOTIFY_STK_ERR_IRQ_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
#endif                                                                                      /* (BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE) */ /* PRQA S 2053 # Advisory D-4.4 */
    else if (GTM_MCS_ERR_IRQ == irq_type)
    {
        *ch_reg.p_irq_notify |= (uint32_t) R_GTM0_MCS0_MCSn_CH0_IRQ_NOTIFY_ERR_IRQ_Msk;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Do nothing. */
    }

    return err;
}                                                                                      /* End of function R_GTM_MCS_ChannelIrqClear(). */

/*******************************************************************************************************************//**
 * Enable the share interrupt for instance.
 *
 * @retval FSP_SUCCESS                      Share interrupt is enabled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Current device is not supported by hardware.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_SintIrqEnable (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_sint_t sint) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
#if !(BSP_FEATURE_GTM_MCS_NUMBER_SINT)

    /* This public function is NOT supported for current device. */
    fsp_err_t err = FSP_ERR_INVALID_HW_CONDITION;

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(sint);
#else
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_SINT > (uint32_t) sint, FSP_ERR_INVALID_ARGUMENT);
 #endif

    /* Enable share interrupt source. */
    p_instance_ctrl->p_reg->MCSn_SINT_IRQ_EN |= ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) sint); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif                                                                                           /* !(BSP_FEATURE_GTM_MCS_NUMBER_SINT) */ /* PRQA S 2053 # Advisory D-4.4 */

    return err;
}                                                                                                /* End of function R_GTM_MCS_SintIrqEnable(). */

/*******************************************************************************************************************//**
 * Disable the share interrupt for instance.
 *
 * @retval FSP_SUCCESS                      Share interrupt is disabled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Current device is not supported by hardware.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_SintIrqDisable (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_sint_t sint)          /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
#if !(BSP_FEATURE_GTM_MCS_NUMBER_SINT)

    /* This public function is NOT supported for current device. */
    fsp_err_t err = FSP_ERR_INVALID_HW_CONDITION;

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(sint);
#else
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_SINT > (uint32_t) sint, FSP_ERR_INVALID_ARGUMENT);
 #endif

    /* Disable share interrupt source. */
    p_instance_ctrl->p_reg->MCSn_SINT_IRQ_EN &= ~(((uint32_t) GTM_MCS_BIT_SET << (uint32_t) sint)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif                                                                                              /* !(BSP_FEATURE_GTM_MCS_NUMBER_SINT) */ /* PRQA S 2053 # Advisory D-4.4 */

    return err;
}                                                                                                   /* End of function R_GTM_MCS_SintIrqDisable(). */

/*******************************************************************************************************************//**
 * Generate pseudo IRQ of share interrupt for instance by forcing setting of IRQ notify flag.
 *
 * @note This function can only operate properly if GTM_CTRL.RF_PROT is cleared.
 *
 * @retval FSP_SUCCESS                      Pseudo IRQ of share interrupt is triggered successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Current device is not supported by hardware.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_SintPsdIrqGenerate (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_sint_t sint)         /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
#if !(BSP_FEATURE_GTM_MCS_NUMBER_SINT)

    /* This public function is NOT supported for current device. */
    fsp_err_t err = FSP_ERR_INVALID_HW_CONDITION;

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(sint);
#else
    fsp_err_t err = FSP_SUCCESS;

    uint32_t old_rf_prot = (0U);

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_SINT > (uint32_t) sint, FSP_ERR_INVALID_ARGUMENT);
 #endif

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Disable write-protection to GTM registers. */
    old_rf_prot = p_instance_ctrl->p_gtm_arch->GTM0_CTRL_b.RF_PROT;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_gtm_arch->GTM0_CTRL_b.RF_PROT = GTM_MCS_BIT_CLEAR;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Generate IRQ by forcing setting of IRQ notify flag. */
    p_instance_ctrl->p_reg->MCSn_SINT_IRQ_FORCINT = ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) sint); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable write-protection to GTM registers. */
    p_instance_ctrl->p_gtm_arch->GTM0_CTRL_b.RF_PROT = old_rf_prot;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;
#endif                                                                                               /* !(BSP_FEATURE_GTM_MCS_NUMBER_SINT) */ /* PRQA S 2053 # Advisory D-4.4 */

    return err;
}                                                                                                    /* End of function R_GTM_MCS_SintPsdIrqGenerate(). */

/*******************************************************************************************************************//**
 * Clear IRQ state of share interrupt for instance.
 *
 * @retval FSP_SUCCESS                      Share interrupt is cleared successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Current device is not supported by hardware.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_SintIrqClear (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_sint_t sint)                /* PRQA S 1503, 3673, 1505 # DP_MSR_R-2.1_UC1, Advisory R-8.13, Advisory R-8.7 */
{
#if !(BSP_FEATURE_GTM_MCS_NUMBER_SINT)

    /* This public function is NOT supported for current device. */
    fsp_err_t err = FSP_ERR_INVALID_HW_CONDITION;

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(sint);
#else
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_SINT > (uint32_t) sint, FSP_ERR_INVALID_ARGUMENT);
 #endif

    /* Clear IRQ state of share interrupt for instance. */
    p_instance_ctrl->p_reg->MCSn_SINT_IRQ_NOTIFY = ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) sint); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif                                                                                              /* !(BSP_FEATURE_GTM_MCS_NUMBER_SINT) */ /* PRQA S 2053 # Advisory D-4.4 */

    return err;
}                                                                                                   /* End of function R_GTM_MCS_SintIrqClear(). */

/*******************************************************************************************************************//**
 * Configure pattern or address for hardware break point unit of MCS instance.
 *
 * @retval FSP_SUCCESS                      Pattern or address is configured successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Current device is not supported by hardware.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_HbpPatternCfg (gtm_mcs_ctrl_t * const p_ctrl,                                   /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
                                   gtm_mcs_hbp_unit_t     unit,
                                   uint16_t               udata,
                                   uint16_t               ldata)
{
#if !(BSP_FEATURE_GTM_MCS_NUMBER_HBP)

    /* This public function is NOT supported for current device. */
    fsp_err_t err = FSP_ERR_INVALID_HW_CONDITION;

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(unit);
    FSP_PARAMETER_NOT_USED(udata);
    FSP_PARAMETER_NOT_USED(ldata);
#else
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_HBP > (uint32_t) unit, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((0U == (udata % 8U)), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((0U == (ldata % 8U)), FSP_ERR_INVALID_ARGUMENT);
 #endif

    switch (unit)
    {
        case GTM_MCS_HBP_UNIT_0:
        {
            /* Re-define data. */
            p_instance_ctrl->p_reg->MCSn_HBP0_PATTERN = (((uint32_t) udata << 16U) | ldata); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }

        case GTM_MCS_HBP_UNIT_1:
        {
            /* Re-define data. */
            p_instance_ctrl->p_reg->MCSn_HBP1_PATTERN = (((uint32_t) udata << 16U) | ldata); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }

        default:
        {
            /* Default case is required by MISRA-C:2023 Rule 16.4; all valid values are handled above. */
            break;
        }
    }
#endif                                                                                                                   /* !(BSP_FEATURE_GTM_MCS_NUMBER_HBP) */ /* PRQA S 2053 # Advisory D-4.4 */

    return err;
}                                                                                                                        /* End of function R_GTM_MCS_HbpPatternCfg(). */

/*******************************************************************************************************************//**
 * Enable hardware break point for specific channel.
 *
 * @retval FSP_SUCCESS                      Hardware break point for channel is enabled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Current device is not supported by hardware.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_HbpChannelEnable (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_hbp_unit_t unit, gtm_mcs_channel_t channel) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
#if !(BSP_FEATURE_GTM_MCS_NUMBER_HBP)

    /* This public function is NOT supported for current device. */
    fsp_err_t err = FSP_ERR_INVALID_HW_CONDITION;

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(unit);
    FSP_PARAMETER_NOT_USED(channel);
#else
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_HBP > (uint32_t) unit, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
 #endif

    switch (unit)
    {
        case GTM_MCS_HBP_UNIT_0:
        {
            p_instance_ctrl->p_reg->MCSn_HBP0_CTRL |= ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_MCS_HBP_UNIT_1:
        {
            p_instance_ctrl->p_reg->MCSn_HBP1_CTRL |= ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        default:
        {
            /* Default case is required by MISRA-C:2023 Rule 16.4; all valid values are handled above. */
            break;
        }
    }
#endif                                                                /* !(BSP_FEATURE_GTM_MCS_NUMBER_HBP) */ /* PRQA S 2053 # Advisory D-4.4 */

    return err;
}                                                                     /* End of function R_GTM_MCS_HbpChannelEnable(). */

/*******************************************************************************************************************//**
 * Disable hardware break point for specific channel.
 *
 * @retval FSP_SUCCESS                      Hardware break point for channel is disabled successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Current device is not supported by hardware.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_HbpChannelDisable (gtm_mcs_ctrl_t * const p_ctrl, /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
                                       gtm_mcs_hbp_unit_t     unit,
                                       gtm_mcs_channel_t      channel)
{
#if !(BSP_FEATURE_GTM_MCS_NUMBER_HBP)

    /* This public function is NOT supported for current device. */
    fsp_err_t err = FSP_ERR_INVALID_HW_CONDITION;

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(unit);
    FSP_PARAMETER_NOT_USED(channel);
#else
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_HBP > (uint32_t) unit, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
 #endif

    switch (unit)
    {
        case GTM_MCS_HBP_UNIT_0:
        {
            p_instance_ctrl->p_reg->MCSn_HBP0_CTRL &= ~(((uint32_t) GTM_MCS_BIT_SET << (uint32_t) channel)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_MCS_HBP_UNIT_1:
        {
            p_instance_ctrl->p_reg->MCSn_HBP1_CTRL &= ~(((uint32_t) GTM_MCS_BIT_SET << (uint32_t) channel)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        default:
        {
            /* Default case is required by MISRA-C:2023 Rule 16.4; all valid values are handled above. */
            break;
        }
    }
#endif                                                                   /* !(BSP_FEATURE_GTM_MCS_NUMBER_HBP) */ /* PRQA S 2053 # Advisory D-4.4 */

    return err;
}                                                                        /* End of function R_GTM_MCS_HbpChannelDisable(). */

/*******************************************************************************************************************//**
 * Get status of hardware break point unit.
 *
 * @retval FSP_SUCCESS                      Status of hardware break point unit is updated successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Current device is not supported by hardware.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_HbpStatusGet (gtm_mcs_ctrl_t * const       p_ctrl,   /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
                                  gtm_mcs_hbp_unit_t           unit,
                                  gtm_mcs_hbp_status_t * const p_status) /* PRQA S 3673 # Advisory R-8.13 */
{
#if !(BSP_FEATURE_GTM_MCS_NUMBER_HBP)

    /* This public function is NOT supported for current device. */
    fsp_err_t err = FSP_ERR_INVALID_HW_CONDITION;

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(unit);
    FSP_PARAMETER_NOT_USED(p_status);
#else
    fsp_err_t err = FSP_SUCCESS;

    uint8_t chn = (0U);

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_HBP > (uint32_t) unit, FSP_ERR_INVALID_ARGUMENT);
 #endif

    switch (unit)
    {
        case GTM_MCS_HBP_UNIT_0:
        {
            for (chn = 0U; chn < BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL; chn++)
            {
                /* Current status of channels which are enabled. */
                p_status->en_ch[chn] = (uint8_t)
                                       ((p_instance_ctrl->p_reg->MCSn_HBP0_CTRL & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                         ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) chn)) >> chn);

                /* Current status of channels which are halted. */
                p_status->halt_ch[chn] = (uint8_t)
                                         ((p_instance_ctrl->p_reg->MCSn_HBP0_STATUS & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                           ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) chn)) >>
                                          chn);
            }

            /* Get upper data. */
            p_status->udata = (uint16_t) ((p_instance_ctrl->p_reg->MCSn_HBP0_PATTERN & 0xFFFF0000U) >> 16U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Get lower data. */
            p_status->ldata = (uint16_t) (p_instance_ctrl->p_reg->MCSn_HBP0_PATTERN & 0xFFFFU);              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }

        case GTM_MCS_HBP_UNIT_1:
        {
            for (chn = 0U; chn < BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL; chn++)
            {
                /* Current status of channels which are enabled. */
                p_status->en_ch[chn] = (uint8_t)
                                       ((p_instance_ctrl->p_reg->MCSn_HBP1_CTRL & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                         ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) chn)) >> chn);

                /* Current status of channels which are halted. */
                p_status->halt_ch[chn] = (uint8_t)
                                         ((p_instance_ctrl->p_reg->MCSn_HBP1_STATUS & /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                           ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) chn)) >>
                                          chn);
            }

            /* Get upper data. */
            p_status->udata = (uint16_t) ((p_instance_ctrl->p_reg->MCSn_HBP1_PATTERN & 0xFFFF0000U) >> 16U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Get lower data. */
            p_status->ldata = (uint16_t) (p_instance_ctrl->p_reg->MCSn_HBP1_PATTERN & 0xFFFFU);              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }

        default:
        {
            /* Default case is required by MISRA-C:2023 Rule 16.4; all valid values are handled above. */
            break;
        }
    }
#endif                                                                                                                   /* !(BSP_FEATURE_GTM_MCS_NUMBER_HBP) */ /* PRQA S 2053 # Advisory D-4.4 */

    return err;
}                                                                                                                        /* End of function R_GTM_MCS_HbpStatusGet(). */

/*******************************************************************************************************************//**
 * Resume a specific MCS channel from a hardware break point.
 *
 * @retval FSP_SUCCESS                      Channel is resumed from a hardware break point successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Current device is not supported by hardware.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_HbpChannelResume (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_hbp_unit_t unit, gtm_mcs_channel_t channel) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
#if !(BSP_FEATURE_GTM_MCS_NUMBER_HBP)

    /* This public function is NOT supported for current device. */
    fsp_err_t err = FSP_ERR_INVALID_HW_CONDITION;

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(unit);
    FSP_PARAMETER_NOT_USED(channel);
#else
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_HBP > (uint32_t) unit, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL > (uint32_t) channel, FSP_ERR_INVALID_ARGUMENT);
 #endif

    switch (unit)
    {
        case GTM_MCS_HBP_UNIT_0:
        {
            p_instance_ctrl->p_reg->MCSn_HBP0_STATUS = ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_MCS_HBP_UNIT_1:
        {
            p_instance_ctrl->p_reg->MCSn_HBP1_STATUS = ((uint32_t) GTM_MCS_BIT_SET << (uint32_t) channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        default:
        {
            /* Default case is required by MISRA-C:2023 Rule 16.4; all valid values are handled above. */
            break;
        }
    }
#endif                                                                                                              /* !(BSP_FEATURE_GTM_MCS_NUMBER_HBP) */ /* PRQA S 2053 # Advisory D-4.4 */

    return err;
}                                                                                                                   /* End of function R_GTM_MCS_HbpChannelResume(). */

/*******************************************************************************************************************//**
 * Enable/Disable interrupt of the hardware break point unit.
 *
 * @retval FSP_SUCCESS                      Interrupt for hardware break point is configured successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Current device is not supported by hardware.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_HbpIrqCfg (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_hbp_unit_t unit, gtm_mcs_hbp_irq_type_t hint) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
#if !(BSP_FEATURE_GTM_MCS_NUMBER_HBP)

    /* This public function is NOT supported for current device. */
    fsp_err_t err = FSP_ERR_INVALID_HW_CONDITION;

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(unit);
    FSP_PARAMETER_NOT_USED(hint);
#else
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_HBP > (uint32_t) unit, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_MCS_IS_VALID_HBP_IRQ_TYPE(hint), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3469 # Advisory D-4.9 */
 #endif

    switch (unit)
    {
        case GTM_MCS_HBP_UNIT_0:
        {
            p_instance_ctrl->p_reg->MCSn_HBP0_IRQ_EN_b.HBP_IRQ_EN = (uint32_t) hint; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_MCS_HBP_UNIT_1:
        {
            p_instance_ctrl->p_reg->MCSn_HBP1_IRQ_EN_b.HBP_IRQ_EN = (uint32_t) hint; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        default:
        {
            /* Default case is required by MISRA-C:2023 Rule 16.4; all valid values are handled above. */
            break;
        }
    }
#endif                                                                                         /* !(BSP_FEATURE_GTM_MCS_NUMBER_HBP) */ /* PRQA S 2053 # Advisory D-4.4 */

    return err;
}                                                                                              /* End of function R_GTM_MCS_HbpIrqCfg(). */

/*******************************************************************************************************************//**
 * Generate pseudo IRQ of hardware break point by forcing setting of IRQ notify flag.
 *
 * @note This function can only operate properly if GTM_CTRL.RF_PROT is cleared.
 *
 * @retval FSP_SUCCESS                      Pseudo IRQ of a hardware break point is triggered successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Current device is not supported by hardware.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_HbpPsdIrqGenerate (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_hbp_unit_t unit) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
#if !(BSP_FEATURE_GTM_MCS_NUMBER_HBP)

    /* This public function is NOT supported for current device. */
    fsp_err_t err = FSP_ERR_INVALID_HW_CONDITION;

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(unit);
#else
    fsp_err_t err = FSP_SUCCESS;

    uint32_t old_rf_prot = (0U);

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_HBP > (uint32_t) unit, FSP_ERR_INVALID_ARGUMENT);
 #endif

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Disable write-protection to GTM registers. */
    old_rf_prot = p_instance_ctrl->p_gtm_arch->GTM0_CTRL_b.RF_PROT;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_gtm_arch->GTM0_CTRL_b.RF_PROT = GTM_MCS_BIT_CLEAR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Generate IRQ by forcing setting of IRQ notify flag. */
    switch (unit)
    {
        case GTM_MCS_HBP_UNIT_0:
        {
            p_instance_ctrl->p_reg->MCSn_HBP0_IRQ_FORCINT_b.TRG_HBP_IRQ = GTM_MCS_BIT_SET; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_MCS_HBP_UNIT_1:
        {
            p_instance_ctrl->p_reg->MCSn_HBP1_IRQ_FORCINT_b.TRG_HBP_IRQ = GTM_MCS_BIT_SET; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        default:
        {
            /* Default case is required by MISRA-C:2023 Rule 16.4; all valid values are handled above. */
            break;
        }
    }

    /* Enable write-protection to GTM registers. */
    p_instance_ctrl->p_gtm_arch->GTM0_CTRL_b.RF_PROT = old_rf_prot;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;
#endif                                                                                   /* !(BSP_FEATURE_GTM_MCS_NUMBER_HBP) */ /* PRQA S 2053 # Advisory D-4.4 */

    return err;
}                                                                                        /* End of function R_GTM_MCS_HbpPsdIrqGenerate(). */

/*******************************************************************************************************************//**
 * Clear IRQ state of hardware break point for instance.
 *
 * @retval FSP_SUCCESS                      Interrupt of hardware break point is cleared successfully.
 * @retval FSP_ERR_ASSERTION                A required input pointer is NULL.
 * @retval FSP_ERR_NOT_OPEN                 Module is not opened.
 * @retval FSP_ERR_INVALID_ARGUMENT         An input value is out of range.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Current device is not supported by hardware.
 **********************************************************************************************************************/
fsp_err_t R_GTM_MCS_HbpIrqClear (gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_hbp_unit_t unit) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
#if !(BSP_FEATURE_GTM_MCS_NUMBER_HBP)

    /* This public function is NOT supported for current device. */
    fsp_err_t err = FSP_ERR_INVALID_HW_CONDITION;

    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(unit);
#else
    fsp_err_t err = FSP_SUCCESS;

    gtm_mcs_instance_ctrl_t * p_instance_ctrl = (gtm_mcs_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if GTM_MCS_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_MCS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_HBP > (uint32_t) unit, FSP_ERR_INVALID_ARGUMENT);
 #endif

    /* Clear IRQ state of share interrupt for instance. */
    switch (unit)
    {
        case GTM_MCS_HBP_UNIT_0:
        {
            p_instance_ctrl->p_reg->MCSn_HBP0_IRQ_NOTIFY_b.HBP_IRQ = GTM_MCS_BIT_SET; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_MCS_HBP_UNIT_1:
        {
            p_instance_ctrl->p_reg->MCSn_HBP1_IRQ_NOTIFY_b.HBP_IRQ = GTM_MCS_BIT_SET; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        default:
        {
            /* Default case is required by MISRA-C:2023 Rule 16.4; all valid values are handled above. */
            break;
        }
    }
#endif                                 /* !(BSP_FEATURE_GTM_MCS_NUMBER_HBP) */ /* PRQA S 2053 # Advisory D-4.4 */

    return err;
}                                      /* End of function R_GTM_MCS_HbpIrqClear(). */

/*******************************************************************************************************************//**
 * @} (end addtogroup GTM_MCS)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

#if GTM_MCS_CFG_PARAM_CHECKING_ENABLE

/*******************************************************************************************************************//**
 * Validate the configuration values which R_GTM_MCS_Open() writes into the MCS register bit fields.
 **********************************************************************************************************************/
static fsp_err_t gtm_mcs_open_param_check (gtm_mcs_cfg_t const * const p_cfg)
{
    uint32_t index = (0U);

    /* Save extended configuration structure. */
    gtm_mcs_extended_cfg_t const * p_extend = (gtm_mcs_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Values which are written into MCSn_CTRL_STAT. */
    FSP_ERROR_RETURN(GTM_MCS_IS_VALID_SCD_MODE(p_cfg->scd_mode), FSP_ERR_INVALID_ARGUMENT);     /* PRQA S 3469 # Advisory D-4.9 */
    FSP_ERROR_RETURN(BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL >= p_cfg->scd_ch, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(GTM_MCS_IS_VALID_TIM_FOUT(p_cfg->en_tim_fout), FSP_ERR_INVALID_ARGUMENT);  /* PRQA S 3469 # Advisory D-4.9 */
 #if (BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE)
    FSP_ERROR_RETURN(GTM_MCS_IS_VALID_XOREG(p_cfg->en_xoreg), FSP_ERR_INVALID_ARGUMENT);        /* PRQA S 3469 # Advisory D-4.9 */
 #else
    FSP_ERROR_RETURN(GTM_MCS_IS_VALID_HVD(p_cfg->en_hvd), FSP_ERR_INVALID_ARGUMENT);            /* PRQA S 3469 # Advisory D-4.9 */
 #endif
    FSP_ERROR_RETURN(GTM_MCS_IS_VALID_AEIM_ERR(p_cfg->hlt_aeim_err), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3469 # Advisory D-4.9 */

    /* Values which are written into MCSn_CHm_IRQ_MODE, MCSn_CHm_IRQ_EN and MCSn_CHm_EIRQ_EN. */
    for (index = 0U; index < BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL; index++)
    {
        FSP_ERROR_RETURN(GTM_MCS_IS_VALID_IRQ_MODE(p_extend->ch_irq_mode[index]), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3469 # Advisory D-4.9 */
        FSP_ERROR_RETURN(GTM_MCS_IS_VALID_IRQ_EN(p_extend->ch_irq_en[index]), FSP_ERR_INVALID_ARGUMENT);     /* PRQA S 3469 # Advisory D-4.9 */
        FSP_ERROR_RETURN(GTM_MCS_IS_VALID_IRQ_EN(p_extend->ch_eirq_en[index]), FSP_ERR_INVALID_ARGUMENT);    /* PRQA S 3469 # Advisory D-4.9 */
    }

 #if (0U < BSP_FEATURE_GTM_MCS_NUMBER_SINT)

    /* Value which is written into MCSn_SINT_IRQ_MODE. */
    FSP_ERROR_RETURN(GTM_MCS_IS_VALID_IRQ_MODE(p_extend->sint_irq_mode), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3469 # Advisory D-4.9 */
 #endif

 #if (0U < BSP_FEATURE_GTM_MCS_NUMBER_HBP)

    /* Values which are written into MCSn_HBPh_CTRL, MCSn_HBPh_IRQ_MODE and MCSn_HBPh_IRQ_EN. */
    for (index = 0U; index < BSP_FEATURE_GTM_MCS_NUMBER_HBP; index++)
    {
        FSP_ERROR_RETURN(GTM_MCS_IS_VALID_HBP_SCOPE(p_extend->hbp_scope[index]), FSP_ERR_INVALID_ARGUMENT);      /* PRQA S 3469 # Advisory D-4.9 */
        FSP_ERROR_RETURN(GTM_MCS_IS_VALID_HBP_TYPE(p_extend->hbp_type[index]), FSP_ERR_INVALID_ARGUMENT);        /* PRQA S 3469 # Advisory D-4.9 */
        FSP_ERROR_RETURN(GTM_MCS_IS_VALID_HBP_LOGICAL(p_extend->hbp_andconj[index]), FSP_ERR_INVALID_ARGUMENT);  /* PRQA S 3469 # Advisory D-4.9 */
        FSP_ERROR_RETURN(GTM_MCS_IS_VALID_HBP_LOGICAL(p_extend->hbp_negation[index]), FSP_ERR_INVALID_ARGUMENT); /* PRQA S 3469 # Advisory D-4.9 */
        FSP_ERROR_RETURN(GTM_MCS_IS_VALID_IRQ_MODE(p_extend->hbp_irq_mode[index]), FSP_ERR_INVALID_ARGUMENT);    /* PRQA S 3469 # Advisory D-4.9 */
        FSP_ERROR_RETURN(GTM_MCS_IS_VALID_HBP_IRQ_TYPE(p_extend->hbp_irq_en[index]), FSP_ERR_INVALID_ARGUMENT);  /* PRQA S 3469 # Advisory D-4.9 */
    }
 #endif

    return FSP_SUCCESS;
}                                      /* End of function gtm_mcs_open_param_check(). */

#endif

/*******************************************************************************************************************//**
 * Initialize base register and base address for MCS module and MCS RAM.
 **********************************************************************************************************************/
static fsp_err_t gtm_mcs_common_init (gtm_mcs_instance_ctrl_t * p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    uint8_t inst = (0U);

    /* Get current MCS instance. */
    inst = p_instance_ctrl->p_cfg->instance;

    /* Set base register block for GTM ARCH and GTM Interrupt Selection Control. */
    p_instance_ctrl->p_gtm_arch   = (R_GTM0_Type *) R_GTM0;     /* PRQA S 0306 # Advisory R-11.4 */
    p_instance_ctrl->p_gtm_intsel = (R_GTM0_1_Type *) R_GTM0_1; /* PRQA S 0306 # Advisory R-11.4 */

    /* Set base register for MCS instance. */
    switch (inst)
    {
        case GTM_MCS_INSTANCE_0:
        {
#if (0U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
            p_instance_ctrl->p_reg = (R_GTM0_MCS0_Type *) R_GTM0_MCS0;         /* PRQA S 0306 # Advisory R-11.4 */
            p_instance_ctrl->p_ram = (R_GTM0_MCS0_MEM_Type *) R_GTM0_MCS0_MEM; /* PRQA S 0306 # Advisory R-11.4 */
#endif
            break;
        }

        case 1U:
        {
#if (1U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
            p_instance_ctrl->p_reg = (R_GTM0_MCS0_Type *) R_GTM0_MCS1;         /* PRQA S 0306 # Advisory R-11.4 */
            p_instance_ctrl->p_ram = (R_GTM0_MCS0_MEM_Type *) R_GTM0_MCS1_MEM; /* PRQA S 0306 # Advisory R-11.4 */
#endif
            break;
        }

        case 2U:
        {
#if (2U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
            p_instance_ctrl->p_reg = (R_GTM0_MCS0_Type *) R_GTM0_MCS2;         /* PRQA S 0306 # Advisory R-11.4 */
            p_instance_ctrl->p_ram = (R_GTM0_MCS0_MEM_Type *) R_GTM0_MCS2_MEM; /* PRQA S 0306 # Advisory R-11.4 */
#endif
            break;
        }

        case 3U:
        {
#if (3U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
            p_instance_ctrl->p_reg = (R_GTM0_MCS0_Type *) R_GTM0_MCS3;         /* PRQA S 0306 # Advisory R-11.4 */
            p_instance_ctrl->p_ram = (R_GTM0_MCS0_MEM_Type *) R_GTM0_MCS3_MEM; /* PRQA S 0306 # Advisory R-11.4 */
#endif
            break;
        }

        case 4U:
        {
#if (4U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
            p_instance_ctrl->p_reg = (R_GTM0_MCS0_Type *) R_GTM0_MCS4;         /* PRQA S 0306 # Advisory R-11.4 */
            p_instance_ctrl->p_ram = (R_GTM0_MCS0_MEM_Type *) R_GTM0_MCS4_MEM; /* PRQA S 0306 # Advisory R-11.4 */
#endif
            break;
        }

        case 5U:
        {
#if (5U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
            p_instance_ctrl->p_reg = (R_GTM0_MCS0_Type *) R_GTM0_MCS5;         /* PRQA S 0306 # Advisory R-11.4 */
            p_instance_ctrl->p_ram = (R_GTM0_MCS0_MEM_Type *) R_GTM0_MCS5_MEM; /* PRQA S 0306 # Advisory R-11.4 */
#endif
            break;
        }

        case 6U:
        {
#if (6U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
            p_instance_ctrl->p_reg = (R_GTM0_MCS0_Type *) R_GTM0_MCS6;         /* PRQA S 0306 # Advisory R-11.4 */
            p_instance_ctrl->p_ram = (R_GTM0_MCS0_MEM_Type *) R_GTM0_MCS6_MEM; /* PRQA S 0306 # Advisory R-11.4 */
#endif
            break;
        }

        case 7U:
        {
#if (7U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
            p_instance_ctrl->p_reg = (R_GTM0_MCS0_Type *) R_GTM0_MCS7;         /* PRQA S 0306 # Advisory R-11.4 */
            p_instance_ctrl->p_ram = (R_GTM0_MCS0_MEM_Type *) R_GTM0_MCS7_MEM; /* PRQA S 0306 # Advisory R-11.4 */
#endif
            break;
        }

        case 8U:
        {
#if (8U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
            p_instance_ctrl->p_reg = (R_GTM0_MCS0_Type *) R_GTM0_MCS8;         /* PRQA S 0306 # Advisory R-11.4 */
            p_instance_ctrl->p_ram = (R_GTM0_MCS0_MEM_Type *) R_GTM0_MCS8_MEM; /* PRQA S 0306 # Advisory R-11.4 */
#endif
            break;
        }

        case 9U:
        {
#if (9U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
            p_instance_ctrl->p_reg = (R_GTM0_MCS0_Type *) R_GTM0_MCS9;         /* PRQA S 0306 # Advisory R-11.4 */
            p_instance_ctrl->p_ram = (R_GTM0_MCS0_MEM_Type *) R_GTM0_MCS9_MEM; /* PRQA S 0306 # Advisory R-11.4 */
#endif
            break;
        }

        default:
        {
            /* Default case is required by MISRA-C:2023 Rule 16.4; all valid values are handled above. */
            break;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * Initialize hardware configuration for MCS module.
 **********************************************************************************************************************/
static fsp_err_t gtm_mcs_hardware_init (gtm_mcs_instance_ctrl_t * p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    uint8_t  chn         = (0U);
    uint32_t old_rf_prot = (0U);

    volatile uint32_t wait_cycle = GTM_MCS_RAM_RESET_TIMEOUT;

    /* Save extended configuration structure. */
    gtm_mcs_extended_cfg_t const * p_extend = (gtm_mcs_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Select MCS scheduling mode. */
    p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.SCD_MODE = (uint32_t) p_instance_ctrl->p_cfg->scd_mode;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set priority MCS channels for scheduling mode. */
    p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.SCD_CH = p_instance_ctrl->p_cfg->scd_ch;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/Disable routing of TIMn_CHm_F_OUT signal. */
    p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.EN_TIM_FOUT = (uint32_t) p_instance_ctrl->p_cfg->en_tim_fout;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (BSP_FEATURE_GTM_MCS_SP_CNT_AVAILABLE)

    /* Enable/Disable extended register set. */
    p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.EN_XOREG = (uint32_t) p_instance_ctrl->p_cfg->en_xoreg;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#else

    /* Enable/Disable modified Harvard architecture. */
    p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.EN_HVD = (uint32_t) p_instance_ctrl->p_cfg->en_hvd;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    /* Handle on invalid AEI bus master access. */
    p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.HLT_AEIM_ERR = (uint32_t) p_instance_ctrl->p_cfg->hlt_aeim_err; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Register Write-Protection of MCS channel. */
    for (chn = 0U; chn < BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL; chn++)
    {
        p_instance_ctrl->p_reg->MCSn_REG_PROT |= (uint32_t) ((uint32_t) p_extend->ch_reg_wprot[chn] << (2U * chn)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Disable all channels for initiate RAM reset. */
    p_instance_ctrl->p_reg->MCSn_CH0_CTRL_b.EN = GTM_MCS_BIT_CLEAR;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH1_CTRL_b.EN = GTM_MCS_BIT_CLEAR;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH2_CTRL_b.EN = GTM_MCS_BIT_CLEAR;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH3_CTRL_b.EN = GTM_MCS_BIT_CLEAR;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH4_CTRL_b.EN = GTM_MCS_BIT_CLEAR;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH5_CTRL_b.EN = GTM_MCS_BIT_CLEAR;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH6_CTRL_b.EN = GTM_MCS_BIT_CLEAR;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH7_CTRL_b.EN = GTM_MCS_BIT_CLEAR;                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Disable write-protection to GTM registers. */
    old_rf_prot = p_instance_ctrl->p_gtm_arch->GTM0_CTRL_b.RF_PROT;                                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_gtm_arch->GTM0_CTRL_b.RF_PROT = GTM_MCS_BIT_CLEAR;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Initialize RAM memory content with zeros. */
    p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.RAM_RST = (uint32_t) GTM_MCS_RAM_RST_INITIATE;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Waiting until the MCS RAM done resetting. */
    while ((uint32_t) GTM_MCS_RAM_RST_RUNNING == p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.RAM_RST) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        if (wait_cycle == 0U)
        {
            err = FSP_ERR_TIMEOUT;
            break;
        }

        wait_cycle = wait_cycle - 1U;
    }

    /* Enable write-protection to GTM registers. */
    p_instance_ctrl->p_gtm_arch->GTM0_CTRL_b.RF_PROT = old_rf_prot; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

#if (0U < BSP_FEATURE_GTM_MCS_NUMBER_HBP)

    /* Define scope of hardware break point. */
    p_instance_ctrl->p_reg->MCSn_HBP0_CTRL_b.SCOPE = (uint32_t) p_extend->hbp_scope[GTM_MCS_HBP_UNIT_0];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_HBP1_CTRL_b.SCOPE = (uint32_t) p_extend->hbp_scope[GTM_MCS_HBP_UNIT_1];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Define type of hardware break point. */
    p_instance_ctrl->p_reg->MCSn_HBP0_CTRL_b.TYPE = (uint32_t) p_extend->hbp_type[GTM_MCS_HBP_UNIT_0];    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_HBP1_CTRL_b.TYPE = (uint32_t) p_extend->hbp_type[GTM_MCS_HBP_UNIT_1];    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/Disable logical AND conjuntion of hardware break point. */
    p_instance_ctrl->p_reg->MCSn_HBP0_CTRL_b.AND = (uint32_t) p_extend->hbp_andconj[GTM_MCS_HBP_UNIT_0];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_HBP1_CTRL_b.AND = (uint32_t) p_extend->hbp_andconj[GTM_MCS_HBP_UNIT_1];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/Disable logical negation of hardware break point. */
    p_instance_ctrl->p_reg->MCSn_HBP0_CTRL_b.NOT = (uint32_t) p_extend->hbp_negation[GTM_MCS_HBP_UNIT_0]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_HBP1_CTRL_b.NOT = (uint32_t) p_extend->hbp_negation[GTM_MCS_HBP_UNIT_1]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Initialize data pattern/address. */
    p_instance_ctrl->p_reg->MCSn_HBP0_PATTERN = p_extend->hbp_data[GTM_MCS_HBP_UNIT_0];                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_HBP1_PATTERN = p_extend->hbp_data[GTM_MCS_HBP_UNIT_1];                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear all stored break point events for each channel in each hardware break point unit. */
    p_instance_ctrl->p_reg->MCSn_HBP0_CTRL &= ~(GTM_MCS_RESET_ALL_CHANNEL);                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_HBP1_CTRL &= ~(GTM_MCS_RESET_ALL_CHANNEL);                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif                                                                                                    /* (BSP_FEATURE_GTM_MCS_NUMBER_HBP) */ /* PRQA S 2053 # Advisory D-4.4 */

    return err;
}

/*******************************************************************************************************************//**
 * Enable IRQ for MCS module.
 **********************************************************************************************************************/
static fsp_err_t gtm_mcs_irq_init (gtm_mcs_instance_ctrl_t * p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

    /* Save extended configuration structure. */
    gtm_mcs_extended_cfg_t const * p_extend = (gtm_mcs_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

#if (BSP_FEATURE_GTM_MCS_EXT_IRQ_AVAILABLE)
    uint8_t  instance  = (0U);
    uint32_t ext_irq_0 = (0U);
    uint32_t ext_irq_1 = (0U);

    /* Get current MCS instance. */
    instance = p_instance_ctrl->p_cfg->instance;
#endif

    /* Select interrupt mode and enable interrupts/error interrupts for MCS channel 0. */
    p_instance_ctrl->p_reg->MCSn_CH0_IRQ_MODE_b.IRQ_MODE = (uint32_t) p_extend->ch_irq_mode[GTM_MCS_CHANNEL_0]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH0_IRQ_EN              = (uint32_t) p_extend->ch_irq_en[GTM_MCS_CHANNEL_0];   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH0_EIRQ_EN             = (uint32_t) p_extend->ch_eirq_en[GTM_MCS_CHANNEL_0];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select interrupt mode and enable interrupts/error interrupts for MCS channel 1. */
    p_instance_ctrl->p_reg->MCSn_CH1_IRQ_MODE_b.IRQ_MODE = (uint32_t) p_extend->ch_irq_mode[GTM_MCS_CHANNEL_1]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH1_IRQ_EN              = (uint32_t) p_extend->ch_irq_en[GTM_MCS_CHANNEL_1];   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH1_EIRQ_EN             = (uint32_t) p_extend->ch_eirq_en[GTM_MCS_CHANNEL_1];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select interrupt mode and enable interrupts/error interrupts for MCS channel 2. */
    p_instance_ctrl->p_reg->MCSn_CH2_IRQ_MODE_b.IRQ_MODE = (uint32_t) p_extend->ch_irq_mode[GTM_MCS_CHANNEL_2]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH2_IRQ_EN              = (uint32_t) p_extend->ch_irq_en[GTM_MCS_CHANNEL_2];   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH2_EIRQ_EN             = (uint32_t) p_extend->ch_eirq_en[GTM_MCS_CHANNEL_2];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select interrupt mode and enable interrupts/error interrupts for MCS channel 3. */
    p_instance_ctrl->p_reg->MCSn_CH3_IRQ_MODE_b.IRQ_MODE = (uint32_t) p_extend->ch_irq_mode[GTM_MCS_CHANNEL_3]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH3_IRQ_EN              = (uint32_t) p_extend->ch_irq_en[GTM_MCS_CHANNEL_3];   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH3_EIRQ_EN             = (uint32_t) p_extend->ch_eirq_en[GTM_MCS_CHANNEL_3];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select interrupt mode and enable interrupts/error interrupts for MCS channel 4. */
    p_instance_ctrl->p_reg->MCSn_CH4_IRQ_MODE_b.IRQ_MODE = (uint32_t) p_extend->ch_irq_mode[GTM_MCS_CHANNEL_4]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH4_IRQ_EN              = (uint32_t) p_extend->ch_irq_en[GTM_MCS_CHANNEL_4];   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH4_EIRQ_EN             = (uint32_t) p_extend->ch_eirq_en[GTM_MCS_CHANNEL_4];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select interrupt mode and enable interrupts/error interrupts for MCS channel 5. */
    p_instance_ctrl->p_reg->MCSn_CH5_IRQ_MODE_b.IRQ_MODE = (uint32_t) p_extend->ch_irq_mode[GTM_MCS_CHANNEL_5]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH5_IRQ_EN              = (uint32_t) p_extend->ch_irq_en[GTM_MCS_CHANNEL_5];   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH5_EIRQ_EN             = (uint32_t) p_extend->ch_eirq_en[GTM_MCS_CHANNEL_5];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select interrupt mode and enable interrupts/error interrupts for MCS channel 6. */
    p_instance_ctrl->p_reg->MCSn_CH6_IRQ_MODE_b.IRQ_MODE = (uint32_t) p_extend->ch_irq_mode[GTM_MCS_CHANNEL_6]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH6_IRQ_EN              = (uint32_t) p_extend->ch_irq_en[GTM_MCS_CHANNEL_6];   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH6_EIRQ_EN             = (uint32_t) p_extend->ch_eirq_en[GTM_MCS_CHANNEL_6];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Select interrupt mode and enable interrupts/error interrupts for MCS channel 7. */
    p_instance_ctrl->p_reg->MCSn_CH7_IRQ_MODE_b.IRQ_MODE = (uint32_t) p_extend->ch_irq_mode[GTM_MCS_CHANNEL_7]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH7_IRQ_EN              = (uint32_t) p_extend->ch_irq_en[GTM_MCS_CHANNEL_7];   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH7_EIRQ_EN             = (uint32_t) p_extend->ch_eirq_en[GTM_MCS_CHANNEL_7];  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (BSP_FEATURE_GTM_MCS_EXT_IRQ_AVAILABLE)
    switch (instance)
    {
 #if (0U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_0:
        {
            /* Select trigger for external interrupt of MCS channel 0..3. */
            ext_irq_0 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_0]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_1] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_2] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_3] << 24U));

            /* Select trigger for external interrupt of MCS channel 4..7. */
            ext_irq_1 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_4]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_5] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_6] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_7] << 24U));

            /* Enable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS0INT_0 = ext_irq_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS0INT_1 = ext_irq_1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                              /* (0U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (1U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_1:
        {
            /* Select trigger for external interrupt of MCS channel 0..3. */
            ext_irq_0 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_0]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_1] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_2] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_3] << 24U));

            /* Select trigger for external interrupt of MCS channel 4..7. */
            ext_irq_1 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_4]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_5] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_6] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_7] << 24U));

            /* Enable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS1INT_0 = ext_irq_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS1INT_1 = ext_irq_1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                              /* (1U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (2U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_2:
        {
            /* Select trigger for external interrupt of MCS channel 0..3. */
            ext_irq_0 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_0]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_1] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_2] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_3] << 24U));

            /* Select trigger for external interrupt of MCS channel 4..7. */
            ext_irq_1 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_4]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_5] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_6] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_7] << 24U));

            /* Enable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS2INT_0 = ext_irq_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS2INT_1 = ext_irq_1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                              /* (2U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (3U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_3:
        {
            /* Select trigger for external interrupt of MCS channel 0..3. */
            ext_irq_0 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_0]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_1] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_2] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_3] << 24U));

            /* Select trigger for external interrupt of MCS channel 4..7. */
            ext_irq_1 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_4]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_5] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_6] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_7] << 24U));

            /* Enable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS3INT_0 = ext_irq_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS3INT_1 = ext_irq_1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                              /* (3U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (4U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_4:
        {
            /* Select trigger for external interrupt of MCS channel 0..3. */
            ext_irq_0 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_0]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_1] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_2] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_3] << 24U));

            /* Select trigger for external interrupt of MCS channel 4..7. */
            ext_irq_1 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_4]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_5] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_6] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_7] << 24U));

            /* Enable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS4INT_0 = ext_irq_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS4INT_1 = ext_irq_1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                              /* (4U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (5U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_5:
        {
            /* Select trigger for external interrupt of MCS channel 0..3. */
            ext_irq_0 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_0]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_1] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_2] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_3] << 24U));

            /* Select trigger for external interrupt of MCS channel 4..7. */
            ext_irq_1 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_4]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_5] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_6] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_7] << 24U));

            /* Enable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS5INT_0 = ext_irq_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS5INT_1 = ext_irq_1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                              /* (5U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (6U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_6:
        {
            /* Select trigger for external interrupt of MCS channel 0..3. */
            ext_irq_0 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_0]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_1] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_2] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_3] << 24U));

            /* Select trigger for external interrupt of MCS channel 4..7. */
            ext_irq_1 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_4]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_5] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_6] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_7] << 24U));

            /* Enable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS6INT_0 = ext_irq_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS6INT_1 = ext_irq_1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                              /* (6U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (7U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_7:
        {
            /* Select trigger for external interrupt of MCS channel 0..3. */
            ext_irq_0 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_0]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_1] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_2] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_3] << 24U));

            /* Select trigger for external interrupt of MCS channel 4..7. */
            ext_irq_1 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_4]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_5] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_6] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_7] << 24U));

            /* Enable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS7INT_0 = ext_irq_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS7INT_1 = ext_irq_1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                              /* (7U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (8U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_8:
        {
            /* Select trigger for external interrupt of MCS channel 0..3. */
            ext_irq_0 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_0]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_1] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_2] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_3] << 24U));

            /* Select trigger for external interrupt of MCS channel 4..7. */
            ext_irq_1 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_4]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_5] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_6] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_7] << 24U));

            /* Enable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS8INT_0 = ext_irq_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS8INT_1 = ext_irq_1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                              /* (8U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (9U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_9:
        {
            /* Select trigger for external interrupt of MCS channel 0..3. */
            ext_irq_0 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_0]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_1] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_2] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_3] << 24U));

            /* Select trigger for external interrupt of MCS channel 4..7. */
            ext_irq_1 = (((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_4]) |        \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_5] << 8U) |  \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_6] << 16U) | \
                         ((uint32_t) p_extend->ch_ext_irq_en[GTM_MCS_CHANNEL_7] << 24U));

            /* Enable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS9INT_0 = ext_irq_0; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS9INT_1 = ext_irq_1; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                              /* (9U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

        default:
        {
            /* Default case is required by MISRA-C:2023 Rule 16.4; all valid values are handled above. */
            break;
        }
    }
#endif                                 /* (BSP_FEATURE_GTM_MCS_EXT_IRQ_AVAILABLE) */ /* PRQA S 2053 # Advisory D-4.4 */

#if (0U < BSP_FEATURE_GTM_MCS_NUMBER_SINT)

    /* Select share interrupt mode. */
    p_instance_ctrl->p_reg->MCSn_SINT_IRQ_MODE_b.IRQ_MODE = (uint32_t) p_extend->sint_irq_mode; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/Disable MCS share interrupt source. */
    p_instance_ctrl->p_reg->MCSn_SINT_IRQ_EN = (uint32_t) p_extend->sint_irq_en;                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif                                                                                          /* (BSP_FEATURE_GTM_MCS_NUMBER_SINT) */ /* PRQA S 2053 # Advisory D-4.4 */

#if (0U < BSP_FEATURE_GTM_MCS_NUMBER_HBP)

    /* Select HBP interrupt mode. */
    p_instance_ctrl->p_reg->MCSn_HBP0_IRQ_MODE_b.IRQ_MODE = (uint32_t) p_extend->hbp_irq_mode[GTM_MCS_HBP_UNIT_0]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_HBP1_IRQ_MODE_b.IRQ_MODE = (uint32_t) p_extend->hbp_irq_mode[GTM_MCS_HBP_UNIT_1]; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Enable/Disable HBP_IRQ. */
    p_instance_ctrl->p_reg->MCSn_HBP0_IRQ_EN_b.HBP_IRQ_EN = (uint32_t) p_extend->hbp_irq_en[GTM_MCS_HBP_UNIT_0];   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_HBP1_IRQ_EN_b.HBP_IRQ_EN = (uint32_t) p_extend->hbp_irq_en[GTM_MCS_HBP_UNIT_1];   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif                                                                                                             /* (BSP_FEATURE_GTM_MCS_NUMBER_HBP) */ /* PRQA S 2053 # Advisory D-4.4 */

    return err;
}

/*******************************************************************************************************************//**
 * Disable IRQ for MCS module.
 **********************************************************************************************************************/
static fsp_err_t gtm_mcs_irq_deinit (gtm_mcs_instance_ctrl_t * p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;

#if (BSP_FEATURE_GTM_MCS_EXT_IRQ_AVAILABLE)
    uint8_t instance = (0U);

    /* Get current MCS instance. */
    instance = p_instance_ctrl->p_cfg->instance;
#endif                                                                              /* (BSP_FEATURE_GTM_MCS_EXT_IRQ_AVAILABLE) */ /* PRQA S 2053 # Advisory D-4.4 */

    /* De-initialize MCS channel interrupts. */
    p_instance_ctrl->p_reg->MCSn_CH0_IRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH1_IRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH2_IRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH3_IRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH4_IRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH5_IRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH6_IRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH7_IRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* De-initialize MCS channel error interrupts. */
    p_instance_ctrl->p_reg->MCSn_CH0_EIRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH1_EIRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH2_EIRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH3_EIRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH4_EIRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH5_EIRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH6_EIRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_CH7_EIRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

#if (BSP_FEATURE_GTM_MCS_EXT_IRQ_AVAILABLE)
    switch (instance)
    {
 #if (0U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_0:
        {
            /* Disable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS0INT_0 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS0INT_1 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                                                        /* (0U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (1U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_1:
        {
            /* Disable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS1INT_0 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS1INT_1 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                                                        /* (1U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (2U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_2:
        {
            /* Disable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS2INT_0 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS2INT_1 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                                                        /* (2U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (3U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_3:
        {
            /* Disable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS3INT_0 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS3INT_1 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                                                        /* (3U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (4U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_4:
        {
            /* Disable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS4INT_0 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS4INT_1 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                                                        /* (4U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (5U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_5:
        {
            /* Disable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS5INT_0 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS5INT_1 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                                                        /* (5U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (6U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_6:
        {
            /* Disable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS6INT_0 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS6INT_1 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                                                        /* (6U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (7U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_7:
        {
            /* Disable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS7INT_0 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS7INT_1 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                                                        /* (7U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (8U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_8:
        {
            /* Disable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS8INT_0 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS8INT_1 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                                                        /* (8U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

 #if (9U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE)
        case GTM_MCS_INSTANCE_9:
        {
            /* Disable external interrupts for MCS channels. */
            p_instance_ctrl->p_gtm_intsel->GTMMCS9INT_0 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_gtm_intsel->GTMMCS9INT_1 = (uint32_t) GTM_MCS_EXT_IRQ_DISABLED; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
 #endif                                                                                        /* (9U < BSP_FEATURE_GTM_MCS_NUMBER_INSTANCE) */ /* PRQA S 2053 # Advisory D-4.4 */

        default:
        {
            /* Default case is required by MISRA-C:2023 Rule 16.4; all valid values are handled above. */
            break;
        }
    }
#endif                                 /* (BSP_FEATURE_GTM_MCS_EXT_IRQ_AVAILABLE) */ /* PRQA S 2053 # Advisory D-4.4 */

#if (0U < BSP_FEATURE_GTM_MCS_NUMBER_SINT)

    /* De-initialize MCS share interrupts. */
    p_instance_ctrl->p_reg->MCSn_SINT_IRQ_EN = (uint32_t) GTM_MCS_IRQ_EN_CLEAR_ALL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

#if (0U < BSP_FEATURE_GTM_MCS_NUMBER_HBP)

    /* De-initialize MCS HBP interrupt. */
    p_instance_ctrl->p_reg->MCSn_HBP0_IRQ_EN_b.HBP_IRQ_EN = (uint32_t) GTM_MCS_BIT_CLEAR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_instance_ctrl->p_reg->MCSn_HBP1_IRQ_EN_b.HBP_IRQ_EN = (uint32_t) GTM_MCS_BIT_CLEAR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    return err;
}

/*******************************************************************************************************************//**
 * Resolve the addresses of the registers belonging to one MCS channel.
 **********************************************************************************************************************/
static void gtm_mcs_channel_reg_get (gtm_mcs_instance_ctrl_t * p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                     gtm_mcs_channel_t         channel,
                                     gtm_mcs_ch_reg_t * const  p_ch_reg)
{
    R_GTM0_MCS0_Type * p_reg = p_instance_ctrl->p_reg;                          /* PRQA S 3678 # Advisory R-8.13 */

    switch (channel)
    {
        case GTM_MCS_CHANNEL_0:
        {
            p_ch_reg->p_ctrl                   = &p_reg->MCSn_CH0_CTRL;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_pc                     = &p_reg->MCSn_CH0_PC;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_en                 = &p_reg->MCSn_CH0_IRQ_EN;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_forcint            = &p_reg->MCSn_CH0_IRQ_FORCINT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_mode               = &p_reg->MCSn_CH0_IRQ_MODE;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_eirq_en                = &p_reg->MCSn_CH0_EIRQ_EN;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_notify             = &p_reg->MCSn_CH0_IRQ_NOTIFY;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_acb                    = &p_reg->MCSn_CH0_ACB;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_mhb                    = &p_reg->MCSn_CH0_MHB;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R0] = &p_reg->MCSn_CH0_R0;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R1] = &p_reg->MCSn_CH0_R1;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R2] = &p_reg->MCSn_CH0_R2;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R3] = &p_reg->MCSn_CH0_R3;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R4] = &p_reg->MCSn_CH0_R4;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R5] = &p_reg->MCSn_CH0_R5;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R6] = &p_reg->MCSn_CH0_R6;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R7] = &p_reg->MCSn_CH0_R7;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_MCS_CHANNEL_1:
        {
            p_ch_reg->p_ctrl                   = &p_reg->MCSn_CH1_CTRL;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_pc                     = &p_reg->MCSn_CH1_PC;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_en                 = &p_reg->MCSn_CH1_IRQ_EN;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_forcint            = &p_reg->MCSn_CH1_IRQ_FORCINT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_mode               = &p_reg->MCSn_CH1_IRQ_MODE;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_eirq_en                = &p_reg->MCSn_CH1_EIRQ_EN;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_notify             = &p_reg->MCSn_CH1_IRQ_NOTIFY;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_acb                    = &p_reg->MCSn_CH1_ACB;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_mhb                    = &p_reg->MCSn_CH1_MHB;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R0] = &p_reg->MCSn_CH1_R0;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R1] = &p_reg->MCSn_CH1_R1;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R2] = &p_reg->MCSn_CH1_R2;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R3] = &p_reg->MCSn_CH1_R3;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R4] = &p_reg->MCSn_CH1_R4;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R5] = &p_reg->MCSn_CH1_R5;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R6] = &p_reg->MCSn_CH1_R6;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R7] = &p_reg->MCSn_CH1_R7;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_MCS_CHANNEL_2:
        {
            p_ch_reg->p_ctrl                   = &p_reg->MCSn_CH2_CTRL;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_pc                     = &p_reg->MCSn_CH2_PC;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_en                 = &p_reg->MCSn_CH2_IRQ_EN;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_forcint            = &p_reg->MCSn_CH2_IRQ_FORCINT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_mode               = &p_reg->MCSn_CH2_IRQ_MODE;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_eirq_en                = &p_reg->MCSn_CH2_EIRQ_EN;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_notify             = &p_reg->MCSn_CH2_IRQ_NOTIFY;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_acb                    = &p_reg->MCSn_CH2_ACB;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_mhb                    = &p_reg->MCSn_CH2_MHB;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R0] = &p_reg->MCSn_CH2_R0;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R1] = &p_reg->MCSn_CH2_R1;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R2] = &p_reg->MCSn_CH2_R2;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R3] = &p_reg->MCSn_CH2_R3;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R4] = &p_reg->MCSn_CH2_R4;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R5] = &p_reg->MCSn_CH2_R5;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R6] = &p_reg->MCSn_CH2_R6;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R7] = &p_reg->MCSn_CH2_R7;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_MCS_CHANNEL_3:
        {
            p_ch_reg->p_ctrl                   = &p_reg->MCSn_CH3_CTRL;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_pc                     = &p_reg->MCSn_CH3_PC;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_en                 = &p_reg->MCSn_CH3_IRQ_EN;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_forcint            = &p_reg->MCSn_CH3_IRQ_FORCINT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_mode               = &p_reg->MCSn_CH3_IRQ_MODE;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_eirq_en                = &p_reg->MCSn_CH3_EIRQ_EN;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_notify             = &p_reg->MCSn_CH3_IRQ_NOTIFY;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_acb                    = &p_reg->MCSn_CH3_ACB;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_mhb                    = &p_reg->MCSn_CH3_MHB;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R0] = &p_reg->MCSn_CH3_R0;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R1] = &p_reg->MCSn_CH3_R1;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R2] = &p_reg->MCSn_CH3_R2;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R3] = &p_reg->MCSn_CH3_R3;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R4] = &p_reg->MCSn_CH3_R4;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R5] = &p_reg->MCSn_CH3_R5;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R6] = &p_reg->MCSn_CH3_R6;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R7] = &p_reg->MCSn_CH3_R7;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_MCS_CHANNEL_4:
        {
            p_ch_reg->p_ctrl                   = &p_reg->MCSn_CH4_CTRL;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_pc                     = &p_reg->MCSn_CH4_PC;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_en                 = &p_reg->MCSn_CH4_IRQ_EN;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_forcint            = &p_reg->MCSn_CH4_IRQ_FORCINT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_mode               = &p_reg->MCSn_CH4_IRQ_MODE;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_eirq_en                = &p_reg->MCSn_CH4_EIRQ_EN;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_notify             = &p_reg->MCSn_CH4_IRQ_NOTIFY;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_acb                    = &p_reg->MCSn_CH4_ACB;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_mhb                    = &p_reg->MCSn_CH4_MHB;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R0] = &p_reg->MCSn_CH4_R0;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R1] = &p_reg->MCSn_CH4_R1;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R2] = &p_reg->MCSn_CH4_R2;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R3] = &p_reg->MCSn_CH4_R3;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R4] = &p_reg->MCSn_CH4_R4;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R5] = &p_reg->MCSn_CH4_R5;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R6] = &p_reg->MCSn_CH4_R6;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R7] = &p_reg->MCSn_CH4_R7;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_MCS_CHANNEL_5:
        {
            p_ch_reg->p_ctrl                   = &p_reg->MCSn_CH5_CTRL;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_pc                     = &p_reg->MCSn_CH5_PC;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_en                 = &p_reg->MCSn_CH5_IRQ_EN;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_forcint            = &p_reg->MCSn_CH5_IRQ_FORCINT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_mode               = &p_reg->MCSn_CH5_IRQ_MODE;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_eirq_en                = &p_reg->MCSn_CH5_EIRQ_EN;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_notify             = &p_reg->MCSn_CH5_IRQ_NOTIFY;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_acb                    = &p_reg->MCSn_CH5_ACB;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_mhb                    = &p_reg->MCSn_CH5_MHB;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R0] = &p_reg->MCSn_CH5_R0;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R1] = &p_reg->MCSn_CH5_R1;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R2] = &p_reg->MCSn_CH5_R2;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R3] = &p_reg->MCSn_CH5_R3;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R4] = &p_reg->MCSn_CH5_R4;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R5] = &p_reg->MCSn_CH5_R5;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R6] = &p_reg->MCSn_CH5_R6;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R7] = &p_reg->MCSn_CH5_R7;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_MCS_CHANNEL_6:
        {
            p_ch_reg->p_ctrl                   = &p_reg->MCSn_CH6_CTRL;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_pc                     = &p_reg->MCSn_CH6_PC;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_en                 = &p_reg->MCSn_CH6_IRQ_EN;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_forcint            = &p_reg->MCSn_CH6_IRQ_FORCINT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_mode               = &p_reg->MCSn_CH6_IRQ_MODE;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_eirq_en                = &p_reg->MCSn_CH6_EIRQ_EN;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_notify             = &p_reg->MCSn_CH6_IRQ_NOTIFY;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_acb                    = &p_reg->MCSn_CH6_ACB;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_mhb                    = &p_reg->MCSn_CH6_MHB;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R0] = &p_reg->MCSn_CH6_R0;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R1] = &p_reg->MCSn_CH6_R1;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R2] = &p_reg->MCSn_CH6_R2;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R3] = &p_reg->MCSn_CH6_R3;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R4] = &p_reg->MCSn_CH6_R4;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R5] = &p_reg->MCSn_CH6_R5;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R6] = &p_reg->MCSn_CH6_R6;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R7] = &p_reg->MCSn_CH6_R7;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case GTM_MCS_CHANNEL_7:
        {
            p_ch_reg->p_ctrl                   = &p_reg->MCSn_CH7_CTRL;        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_pc                     = &p_reg->MCSn_CH7_PC;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_en                 = &p_reg->MCSn_CH7_IRQ_EN;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_forcint            = &p_reg->MCSn_CH7_IRQ_FORCINT; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_mode               = &p_reg->MCSn_CH7_IRQ_MODE;    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_eirq_en                = &p_reg->MCSn_CH7_EIRQ_EN;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_irq_notify             = &p_reg->MCSn_CH7_IRQ_NOTIFY;  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_acb                    = &p_reg->MCSn_CH7_ACB;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_mhb                    = &p_reg->MCSn_CH7_MHB;         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R0] = &p_reg->MCSn_CH7_R0;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R1] = &p_reg->MCSn_CH7_R1;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R2] = &p_reg->MCSn_CH7_R2;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R3] = &p_reg->MCSn_CH7_R3;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R4] = &p_reg->MCSn_CH7_R4;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R5] = &p_reg->MCSn_CH7_R5;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R6] = &p_reg->MCSn_CH7_R6;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_ch_reg->p_r[GTM_MCS_REGISTER_R7] = &p_reg->MCSn_CH7_R7;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        default:
        {
            /* Default case is required by MISRA-C:2023 Rule 16.4; all valid values are handled above. */
            break;
        }
    }
}

/*******************************************************************************************************************//**
 * Calls user callback.
 **********************************************************************************************************************/
static void gtm_mcs_call_callback (gtm_mcs_instance_ctrl_t * p_instance_ctrl, gtm_mcs_callback_args_t * p_args) /* PRQA S 3673 # Advisory R-8.13 */
{
    gtm_mcs_callback_args_t args;

    /* Store callback arguments in memory provided by user if available. This allows callback arguments to be
     * stored in non-secure memory so they can be accessed by a non-secure callback function. */
    gtm_mcs_callback_args_t * p_args_memory = p_instance_ctrl->p_callback_memory; /* PRQA S 3678 # Advisory R-8.13 */

    if (NULL == p_args_memory)
    {
        /* Use provided args struct on stack. */
        p_args_memory = p_args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args_memory;

        /* Copy the current stack args to callback memory. */
        *p_args_memory = *p_args;
    }

    /* If the project is not Trustzone Secure, then it will never need to change security state in order to call the callback. */
    p_instance_ctrl->p_callback(p_args_memory);

    if (NULL != p_instance_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_instance_ctrl->p_callback_memory = args;
    }
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/

/* MCS channel interrupt handler. */
void gtm_mcs_int_isr (gtm_mcs_instance_ctrl_t * p_instance_ctrl, gtm_mcs_channel_t channel)     /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    gtm_mcs_callback_args_t args = {(gtm_mcs_event_t) 0U, 0U, (gtm_mcs_err_src_id_t) 0U, NULL}; /* PRQA S 4342 # Advisory R-10.5 */

    gtm_mcs_ch_reg_t ch_reg;

    /* Clear every interrupt flag of the channel so that a level-mode interrupt line is always de-asserted. */
    gtm_mcs_channel_reg_get(p_instance_ctrl, channel, &ch_reg);

    *ch_reg.p_irq_notify = GTM_MCS_IRQ_NOTIFY_CLEAR_ALL;

    /* Update callback arguments. */
    args.cb_event = GTM_MCS_EVENT_CH_IRQ;
    args.factor   = (uint8_t) channel;
    args.error    = (gtm_mcs_err_src_id_t) p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.ERR_SRC_ID; /* PRQA S 4342, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Invoke the callback. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        gtm_mcs_call_callback(p_instance_ctrl, &args);
    }
}

/* MCS channel error interrupt handler. */
void gtm_mcs_e_int_isr (gtm_mcs_instance_ctrl_t * p_instance_ctrl, gtm_mcs_channel_t channel)   /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    gtm_mcs_callback_args_t args = {(gtm_mcs_event_t) 0U, 0U, (gtm_mcs_err_src_id_t) 0U, NULL}; /* PRQA S 4342 # Advisory R-10.5 */

    gtm_mcs_ch_reg_t ch_reg;

    /* Clear every interrupt flag of the channel so that a level-mode interrupt line is always de-asserted. */
    gtm_mcs_channel_reg_get(p_instance_ctrl, channel, &ch_reg);

    *ch_reg.p_irq_notify = GTM_MCS_IRQ_NOTIFY_CLEAR_ALL;

    /* Update callback arguments. */
    args.cb_event = GTM_MCS_EVENT_CH_EIRQ;
    args.factor   = (uint8_t) channel;
    args.error    = (gtm_mcs_err_src_id_t) p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.ERR_SRC_ID; /* PRQA S 4342, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Update error event in case the error interrupt was triggered by software instead of hardware. */
    if (GTM_MCS_ERR_NONE == args.error)
    {
        args.error = GTM_MCS_ERR_BY_SOFTWARE;
    }

    /* Invoke the callback. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        gtm_mcs_call_callback(p_instance_ctrl, &args);
    }
}

/* MCS share interrupt handler. */
void gtm_mcs_s_int_isr (gtm_mcs_instance_ctrl_t * p_instance_ctrl, gtm_mcs_sint_t sint)         /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
#if (0U < BSP_FEATURE_GTM_MCS_NUMBER_SINT)
    gtm_mcs_callback_args_t args = {(gtm_mcs_event_t) 0U, 0U, (gtm_mcs_err_src_id_t) 0U, NULL}; /* PRQA S 4342 # Advisory R-10.5 */

    /* Clear MCS share interrupt. */
    (void) R_GTM_MCS_SintIrqClear(p_instance_ctrl, sint);

    /* Update callback arguments. */
    args.cb_event = GTM_MCS_EVENT_S_IRQ;
    args.factor   = (uint8_t) sint;
    args.error    = (gtm_mcs_err_src_id_t) p_instance_ctrl->p_reg->MCSn_CTRL_STAT_b.ERR_SRC_ID; /* PRQA S 4342, 0662 # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Invoke the callback. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        gtm_mcs_call_callback(p_instance_ctrl, &args);
    }

#else
    FSP_PARAMETER_NOT_USED(p_instance_ctrl);
    FSP_PARAMETER_NOT_USED(sint);
#endif                                 /* (BSP_FEATURE_GTM_MCS_NUMBER_SINT) */ /* PRQA S 2053 # Advisory D-4.4 */
}
