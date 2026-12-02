/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_tauj.h"                    /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "r_tauj_cfg.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "TAUJ" in ASCII, used to determine if channel is open. */
#define TAUJ_OPEN               (0x5441554AU)
#define TAUJ_CLEAR              (0U)
#define TAUJ_CTL_CDR            (0U)
#define TAUJ_CTL_CMOR           (0U)
#define TAUJ_CTL_CMUR           (0U)
#define TAUJ_CDR_MIN            (0U)          /* PRQA S 1534 # Advisory R-2.5 */
#define TAUJ_CDR_MAX            (4294967295U) /* 0xFFFF FFFF */

/** Overflow status of channel m. */
#define TAUJ_OVERFLOW_OCCURS    (0x01U)       /* PRQA S 1534 # Advisory R-2.5 */ /* Overflow occurs. */

/** Overflow value. */
#define TAUJ_OVERFLOW_VALUE     (0x100000000ULL)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void        r_tauj_common_open(tauj_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg);
static void        r_tauj_hardware_initialize(tauj_instance_ctrl_t * const p_instance_ctrl);
static uint32_t    r_tauj_clock_frequency_get(tauj_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t   r_tauj_channel_open(tauj_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg);
static fsp_err_t   r_tauj_channel_close(tauj_instance_ctrl_t * const p_instance_ctrl);
static inline bool r_tauj_rsf_active_get(tauj_instance_ctrl_t * const p_instance_ctrl);

#if (1U == BSP_FEATURE_TAUJ_FOUR_UNITS_V2_AVAILABLE)

/** Masks used to clear TAUJ input-selection register fields. */
 #define TAUJ_SELB_TAUJ3I_CHANNEL2_CLEAR    (0xFAU)
 #define TAUJ_SELB_TAUJ3I_CHANNEL3_CLEAR    (0xF5U)
 #define TAUJ_SELB_TAUJ2I_CHANNEL2_CLEAR    (0x02U)
 #define TAUJ_SELB_TAUJ2I_CHANNEL3_CLEAR    (0x01U)
#endif

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tauj_int_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* TAUJ implementation of timer interface. */
const timer_api_t g_timer_on_tauj =      /* PRQA S 1502 # Advisory R-2.8 */
{
    .open         = R_TAUJ_Open,         /* PRQA S 3635 # Advisory R-17.12 */
    .stop         = R_TAUJ_Stop,         /* PRQA S 3635 # Advisory R-17.12 */
    .start        = R_TAUJ_Start,        /* PRQA S 3635 # Advisory R-17.12 */
    .reset        = R_TAUJ_Reset,        /* PRQA S 3635 # Advisory R-17.12 */
    .enable       = R_TAUJ_Enable,       /* PRQA S 3635 # Advisory R-17.12 */
    .disable      = R_TAUJ_Disable,      /* PRQA S 3635 # Advisory R-17.12 */
    .periodSet    = R_TAUJ_PeriodSet,    /* PRQA S 3635 # Advisory R-17.12 */
    .dutyCycleSet = R_TAUJ_DutyCycleSet, /* PRQA S 3635 # Advisory R-17.12 */
    .infoGet      = R_TAUJ_InfoGet,      /* PRQA S 3635 # Advisory R-17.12 */
    .statusGet    = R_TAUJ_StatusGet,    /* PRQA S 3635 # Advisory R-17.12 */
    .callbackSet  = R_TAUJ_CallbackSet,  /* PRQA S 3635 # Advisory R-17.12 */
    .close        = R_TAUJ_Close         /* PRQA S 3635 # Advisory R-17.12 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup TAUJ
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the timer module and applies configurations.
 *
 * Implements @ref timer_api_t::open.
 *
 * @retval FSP_SUCCESS                   Initialization was successful and timer has started.
 * @retval FSP_ERR_ASSERTION             Required pointer was NULL.
 * @retval FSP_ERR_ALREADY_OPEN          Module is already open.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_Open (timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    tauj_instance_ctrl_t * p_instance_ctrl = (tauj_instance_ctrl_t *) p_ctrl;        /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t              err             = FSP_SUCCESS;

#if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_cfg);                                                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_cfg->p_extend);                                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl);                                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    /* Open the current channel. */
    err = r_tauj_channel_open(p_instance_ctrl, p_cfg);

    /* Return the error if the channel open operation fails. */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Initialize Slave Channel instances only for a Master Channel. */
    if (TAUJ_MASTER_CHANNEL == p_extend->channel_type)
    {
        /* Iterate through the Slave Channel instance list and process configured instances only. */
        for (uint8_t index = 0U; index < TAUJ_MAX_NUM_SLAVE_CHANNELS; index++)
        {
            /* Check whether the Slave Channel instance is configured. */
            if (NULL != p_extend->p_slave_channel_instances[index])
            {
                /* Get the control structure for the current Slave Channel instance. */
                tauj_instance_ctrl_t * p_slave_channel_instance_ctrl =
                    (tauj_instance_ctrl_t *) p_extend->p_slave_channel_instances[index]->p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

                /* Get the configuration structure for the current Slave Channel instance. */
                timer_cfg_t const * p_slave_channel_instance_cfg =
                    (timer_cfg_t const *) p_extend->p_slave_channel_instances[index]->p_cfg;

                /* Open the current Slave Channel instance. */
                err = r_tauj_channel_open(p_slave_channel_instance_ctrl, p_slave_channel_instance_cfg);

                if (FSP_SUCCESS != err)
                {
                    uint8_t rollback_index = index;

                    /* Roll back previously opened slaves. */
                    while (rollback_index > 0U)
                    {
                        rollback_index--;

                        timer_instance_t const * p_opened_slave = p_extend->p_slave_channel_instances[rollback_index];

                        if (NULL != p_opened_slave)
                        {
                            tauj_instance_ctrl_t * p_opened_slave_ctrl =
                                (tauj_instance_ctrl_t *) p_opened_slave->p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

                            (void) r_tauj_channel_close(p_opened_slave_ctrl);
                        }
                    }

                    /* Roll back the master opened by this invocation. */
                    (void) r_tauj_channel_close(p_instance_ctrl);

                    return err;
                }
            }
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops timer.
 *
 * @note For Synchronous Operation Functions,
 *       only the Master Channel can be used to stop the Master Channel and its Slave Channels simultaneously.
 *
 * Implements @ref timer_api_t::stop.
 *
 * @retval FSP_SUCCESS                   Timer successfully stopped.
 * @retval FSP_ERR_ASSERTION             Required pointer was NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED           The setting is not supported.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_Stop (timer_ctrl_t * const p_ctrl)                           /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    tauj_instance_ctrl_t * p_instance_ctrl = (tauj_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                               /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                     /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUJ_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    FSP_CRITICAL_SECTION_DEFINE;

    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Stop Synchronous Operation for the Master Channel and its Slave Channels. */
    if (TAUJ_MASTER_CHANNEL == p_extend->channel_type)
    {
        FSP_CRITICAL_SECTION_ENTER;

        /* Stop counter operations for the Master Channel and its Slave Channels. */
        p_instance_ctrl->p_reg->TT = p_instance_ctrl->channels_mask;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Disable output for the Master Channel and its Slave Channels. */
        p_instance_ctrl->p_reg->TOE &= (uint8_t) ~(p_instance_ctrl->output_mask); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Set the outputs of the Master Channel and its Slave Channels to the Low level. */
        p_instance_ctrl->p_reg->TO &= (uint8_t) ~(p_instance_ctrl->output_mask);  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        FSP_CRITICAL_SECTION_EXIT;
    }

    /* Stop Independent Channel Operation. */
    else if (TAUJ_INDEPENDENT_CHANNEL == p_extend->channel_type)
    {
        FSP_CRITICAL_SECTION_ENTER;

        /* Stop counter operation for the current channel. */
        p_instance_ctrl->p_reg->TT = (uint8_t) (1U << p_instance_ctrl->p_cfg->channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (TAUJ_OUTPUT_ENABLE == p_extend->output_enable)
        {
            /* Disable output for the current channel. */
            p_instance_ctrl->p_reg->TOE &= (uint8_t) ~(1U << p_instance_ctrl->p_cfg->channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Set the output of the current channel to the Low level. */
            p_instance_ctrl->p_reg->TO &= (uint8_t) ~(1U << p_instance_ctrl->p_cfg->channel);  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        FSP_CRITICAL_SECTION_EXIT;
    }
    else
    {
        /* Stopping a single Slave Channel is not supported. */
        return FSP_ERR_UNSUPPORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Starts timer.
 *
 * @note For Synchronous Operation Functions,
 *       only the Master Channel can be used to start the Master Channel and its Slave Channels simultaneously.
 *
 * Implements @ref timer_api_t::start.
 *
 * @retval FSP_SUCCESS                   Timer successfully started.
 * @retval FSP_ERR_ASSERTION             Required pointer was NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED           The setting is not supported.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_Start (timer_ctrl_t * const p_ctrl)                          /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    tauj_instance_ctrl_t * p_instance_ctrl =                                  /* PRQA S 3678 # Advisory R-8.13 */
                                             (tauj_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                               /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                     /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUJ_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    FSP_CRITICAL_SECTION_DEFINE;

    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Start synchronous operation for the Master and Slave Channels. */
    if (TAUJ_MASTER_CHANNEL == p_extend->channel_type)
    {
        /* Protect the shared-register read-modify-write operation. */
        FSP_CRITICAL_SECTION_ENTER;

        p_instance_ctrl->p_reg->TOE |= /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                       p_instance_ctrl->output_mask;

        FSP_CRITICAL_SECTION_EXIT;

        /* Start counter operations for all synchronous channels. */
        p_instance_ctrl->p_reg->TS =   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                     p_instance_ctrl->channels_mask;
    }

    /* Start Independent Channel Operation. */
    else if (TAUJ_INDEPENDENT_CHANNEL == p_extend->channel_type)
    {
        if (TAUJ_OUTPUT_ENABLE == p_extend->output_enable)
        {
            uint8_t const channel_mask =
                (uint8_t) (1U << p_instance_ctrl->p_cfg->channel);

            /* Protect the shared-register read-modify-write operation. */
            FSP_CRITICAL_SECTION_ENTER;

            p_instance_ctrl->p_reg->TOE |= channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            FSP_CRITICAL_SECTION_EXIT;
        }

        /* Start counter operation for the current channel. */
        p_instance_ctrl->p_reg->TS =   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                     (uint8_t) (1U << p_instance_ctrl->p_cfg->channel);
    }
    else
    {
        /* Starting a single Slave Channel is not supported. */
        return FSP_ERR_UNSUPPORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Resets timer.
 *
 * @note This function can not reset the counter when counter is stopped.
 *
 * Implements @ref timer_api_t::reset.
 *
 * @retval FSP_SUCCESS                   Counter value reset successfully.
 * @retval FSP_ERR_ASSERTION             Required pointer was NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED           The function setting is not supported.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_Reset (timer_ctrl_t * const p_ctrl)                                                       /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    tauj_instance_ctrl_t * p_instance_ctrl = (tauj_instance_ctrl_t *) p_ctrl;                              /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                                   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                            /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                                  /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUJ_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* The counter cannot be restarted during this function operation. */
    if ((TAUJ_FUNCTION_OVERFLOW_INTERRUPT_OUTPUT_TYPE_1 == p_extend->tauj_func) ||
        (TAUJ_FUNCTION_OVERFLOW_INTERRUPT_OUTPUT_TYPE_2 == p_extend->tauj_func))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* Check whether the target channel operation is currently active. */
    bool channel_in_use = false;

    /* Reset Synchronous Operation for the Master Channel and its Slave Channels. */
    if (TAUJ_MASTER_CHANNEL == p_extend->channel_type)
    {
        channel_in_use =
            (0U != ((uint32_t) p_instance_ctrl->p_reg->TE & p_instance_ctrl->channels_mask)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (true == channel_in_use)
        {
            /* Stop counter operations for all synchronous channels. */
            p_instance_ctrl->p_reg->TT = p_instance_ctrl->channels_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Restart counter operations for all synchronous channels. */
            p_instance_ctrl->p_reg->TS = p_instance_ctrl->channels_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    /* Reset Independent Channel Operation. */
    else if (TAUJ_INDEPENDENT_CHANNEL == p_extend->channel_type)
    {
        channel_in_use =
            (0U !=
             ((uint32_t) p_instance_ctrl->p_reg->TE & ((uint32_t) 1U << (uint32_t) p_instance_ctrl->p_cfg->channel))); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (true == channel_in_use)
        {
            /* Stop counter operation for the current channel. */
            p_instance_ctrl->p_reg->TT = (uint8_t) (1U << p_instance_ctrl->p_cfg->channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Restart counter operation for the current channel. */
            p_instance_ctrl->p_reg->TS = (uint8_t) (1U << p_instance_ctrl->p_cfg->channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }
    else
    {
        /* Resetting a single Slave Channel is not supported. */
        return FSP_ERR_UNSUPPORTED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Enables external event triggers that start, stop, clear, or capture the counter.
 *
 * Implements @ref timer_api_t::enable.
 *
 * @retval FSP_SUCCESS                   External events successfully enabled.
 * @retval FSP_ERR_ASSERTION             p_ctrl was NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_Enable (timer_ctrl_t * const p_ctrl)                               /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    tauj_instance_ctrl_t * p_instance_ctrl = (tauj_instance_ctrl_t *) p_ctrl;       /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                            /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                     /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUJ_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);         /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    /* Start counting. */
    p_instance_ctrl->p_reg->TS = (uint8_t) (1U << p_instance_ctrl->p_cfg->channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Disables external event triggers that start, stop, clear, or capture the counter.
 *
 * @note The timer could be running after R_TAUJ_Disable(). To ensure it is stopped, call R_TAUJ_Stop().
 *
 * Implements @ref timer_api_t::disable.
 *
 * @retval FSP_SUCCESS                   External events successfully disabled.
 * @retval FSP_ERR_ASSERTION             p_ctrl was NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_Disable (timer_ctrl_t * const p_ctrl)                              /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    tauj_instance_ctrl_t * p_instance_ctrl = (tauj_instance_ctrl_t *) p_ctrl;       /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                            /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                     /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUJ_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);         /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    /* Stop counting. */
    p_instance_ctrl->p_reg->TT = (uint8_t) (1U << p_instance_ctrl->p_cfg->channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get timer information and store it in provided pointer p_info.
 *
 * R_TAUJ_InfoGet support features: Interval Timer, Input Interval Timer, PWM Output (Master channel).
 *
 * Implements @ref timer_api_t::infoGet.
 *
 * @retval FSP_SUCCESS                   Period, count direction, frequency written to caller's structure successfully.
 * @retval FSP_ERR_ASSERTION             Required pointer was NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED           The function setting is not supported.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_InfoGet (timer_ctrl_t * const p_ctrl, timer_info_t * const p_info)                        /* PRQA S 1505 # Advisory R-8.7 */
{
    tauj_instance_ctrl_t * p_instance_ctrl = (tauj_instance_ctrl_t *) p_ctrl;                              /* PRQA S 0316 # Advisory R-11.5 */

#if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                                   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                            /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                                  /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_info);                                                                            /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUJ_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t          period_counts   = (0U);
    timer_direction_t count_direction = TIMER_DIRECTION_DOWN;

    /* Get Channel Data Register value. */
    uint32_t tauj_cdr = p_instance_ctrl->p_reg->CDR[p_instance_ctrl->p_cfg->channel].CDR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (((TAUJ_FUNCTION_PWM_OUTPUT == p_extend->tauj_func) &&
         (TAUJ_MASTER_CHANNEL == p_extend->channel_type)) ||
        (TAUJ_FUNCTION_INTERVAL_TIMER == p_extend->tauj_func) ||
        (TAUJ_FUNCTION_INPUT_INTERVAL_TIMER == p_extend->tauj_func))
    {
        period_counts   = tauj_cdr + 1U;
        count_direction = TIMER_DIRECTION_DOWN;
    }
    else
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* Store period counts. */
    p_info->period_counts = period_counts;

    /* Store count direction. */
    p_info->count_direction = count_direction;

    /* Store clock frequency. */
    p_info->clock_frequency = r_tauj_clock_frequency_get(p_instance_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Get current timer status and store it in provided pointer p_status.
 *
 * Implements @ref timer_api_t::statusGet.
 *
 * @retval FSP_SUCCESS                   Current timer state and counter value set successfully.
 * @retval FSP_ERR_ASSERTION             Required pointer was NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_StatusGet (timer_ctrl_t * const p_ctrl, timer_status_t * const p_status) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    tauj_instance_ctrl_t * p_instance_ctrl = (tauj_instance_ctrl_t *) p_ctrl;             /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                  /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                           /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_status);                                                         /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUJ_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);               /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    /* Get counter state. */
    p_status->state =
        ((p_instance_ctrl->p_reg->TE & (1U << p_instance_ctrl->p_cfg->channel)) >                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
         0U ? TIMER_STATE_COUNTING : TIMER_STATE_STOPPED);                                            /* PRQA S 3396 # Advisory R-12.1 */

    /* Get counter value. */
    p_status->counter = p_instance_ctrl->p_reg->CNT[p_instance_ctrl->p_cfg->channel].CNT;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Get simultaneous rewrite state of channel (RSF value). */
    p_status->is_rsf_active =
        (0U != ((p_instance_ctrl->p_reg->RSF & (1U << (uint32_t) p_instance_ctrl->p_cfg->channel)) >> /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                (uint32_t) p_instance_ctrl->p_cfg->channel));

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets period value provided. If the timer is running, the period will be updated after the next counter overflow.
 * If the timer is stopped, this function resets the counter and updates the period.
 *
 * R_TAUJ_PeriodSet support features: Interval Timer, Input Interval Timer, PWM Output (Master channel).
 *
 * The period count values is in the range 0...4294967295.
 *
 * Implements @ref timer_api_t::periodSet.
 *
 * @retval FSP_SUCCESS                   Period value written successfully.
 * @retval FSP_ERR_ASSERTION             Required pointer was NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED           The function setting is not supported.
 * @retval FSP_ERR_INVALID_HW_CONDITION  The simultaneous rewrite status (RSF flag) had not yet completed.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_PeriodSet (timer_ctrl_t * const p_ctrl, uint32_t const period)                            /* PRQA S 1505 # Advisory R-8.7 */
{
    tauj_instance_ctrl_t * p_instance_ctrl = (tauj_instance_ctrl_t *) p_ctrl;                              /* PRQA S 0316 # Advisory R-11.5 */

#if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                                   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                            /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                                  /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUJ_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* TAUJnCDRm value. */
    uint32_t cdr_value = (0U);

    if ((TAUJ_MASTER_CHANNEL == p_extend->channel_type) && (TAUJ_FUNCTION_PWM_OUTPUT == p_extend->tauj_func))
    {
        /* Set the period value for the Master channel. */
        cdr_value = period - 1U;
    }
    else if ((TAUJ_FUNCTION_INTERVAL_TIMER == p_extend->tauj_func) ||
             (TAUJ_FUNCTION_INPUT_INTERVAL_TIMER == p_extend->tauj_func))
    {
        /* Set the period value for the Master channel. */
        cdr_value = period - 1U;
    }
    else
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* Triggers a rewrite simultaneously. */
    if (TAUJ_SIMULTANEOUS_REWRITE_ENABLE == p_extend->simultaneous_rewrite)
    {
        /* Check if simultaneous rewrite enabling flag is not set. */
        if (false == r_tauj_rsf_active_get(p_instance_ctrl))
        {
            /* Write to Data Register. */
            p_instance_ctrl->p_reg->CDR[p_instance_ctrl->p_cfg->channel].CDR = (uint32_t) cdr_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Trigger simultaneous rewrite enabling state. */
            p_instance_ctrl->p_reg->RDT = (uint8_t) (1U << p_instance_ctrl->p_cfg->channel);         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Return an error because a simultaneous rewrite is already in progress. */
            return FSP_ERR_INVALID_HW_CONDITION;
        }
    }
    else
    {
        /* Write to Data Register. */
        p_instance_ctrl->p_reg->CDR[p_instance_ctrl->p_cfg->channel].CDR = (uint32_t) cdr_value; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Sets duty cycle for Slave Channel of PWM Output feature.
 *
 * The duty cycle count values is in the range 0...4294967295.
 *
 * Implements @ref timer_api_t::dutyCycleSet.
 *
 * @retval FSP_SUCCESS                   Duty cycle updated successfully.
 * @retval FSP_ERR_ASSERTION             Required pointer was NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_UNSUPPORTED           The function setting is not supported.
 * @retval FSP_ERR_INVALID_HW_CONDITION  The simultaneous rewrite status (RSF flag) had not yet completed.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_DutyCycleSet (timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin) /* PRQA S 1505 # Advisory R-8.7 */
{
    tauj_instance_ctrl_t * p_instance_ctrl = (tauj_instance_ctrl_t *) p_ctrl;                                     /* PRQA S 0316 # Advisory R-11.5 */

#if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                                          /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                                   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                                         /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUJ_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                                       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;        /* PRQA S 0316 # Advisory R-11.5 */

    FSP_PARAMETER_NOT_USED(pin);

    if (TAUJ_MASTER_CHANNEL == p_extend->channel_type)
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* Triggers a rewrite simultaneously. */
    if (TAUJ_SIMULTANEOUS_REWRITE_ENABLE == p_extend->simultaneous_rewrite)
    {
        if (false == r_tauj_rsf_active_get(p_instance_ctrl))
        {
            /* Write to Data Register. */
            p_instance_ctrl->p_reg->CDR[p_instance_ctrl->p_cfg->channel].CDR = (uint32_t) duty_cycle_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            /* Trigger simultaneous rewrite enabling state. */
            p_instance_ctrl->p_reg->RDT = (uint8_t) (1U << p_instance_ctrl->p_cfg->channel);                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            /* Return an error because a simultaneous rewrite is already in progress. */
            return FSP_ERR_INVALID_HW_CONDITION;
        }
    }
    else
    {
        /* Write to Data Register. */
        p_instance_ctrl->p_reg->CDR[p_instance_ctrl->p_cfg->channel].CDR = (uint32_t) duty_cycle_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 *
 * Implements @ref timer_api_t::callbackSet.
 *
 * @retval FSP_SUCCESS                   Callback updated successfully.
 * @retval FSP_ERR_ASSERTION             Required pointer was NULL.
 * @retval FSP_ERR_NOT_OPEN              The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_CallbackSet (timer_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                              void (                      * p_callback)(timer_callback_args_t * p_args),
                              void * const                  p_context,
                              timer_callback_args_t * const p_callback_memory)
{
    tauj_instance_ctrl_t * p_ctrl = (tauj_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);                                          /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUJ_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);       /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_callback);                                      /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    /* Store callback and context. */
    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops counter, disables output pins, and clears internal driver data.
 *
 * Implements @ref timer_api_t::close.
 *
 * @retval FSP_SUCCESS                   Successful close.
 * @retval FSP_ERR_ASSERTION             Required pointer was NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_Close (timer_ctrl_t * const p_ctrl)                          /* PRQA S 1505 # Advisory R-8.7 */
{
    tauj_instance_ctrl_t * p_instance_ctrl = (tauj_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t              err             = FSP_SUCCESS;

    /* Close the current channel. */
    err = r_tauj_channel_close(p_instance_ctrl);

    /* Return the error if the channel close operation fails. */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

#if (1U == BSP_FEATURE_TAUJ_FOUR_UNITS_V2_AVAILABLE)

    /* Clear the setting of Input Signal Selection registers (SELB_TAUJ2Im / SELB_TAUJ3Im). */
    if (TAUJ_SELB_TAUJ2I_NOT_USED != p_extend->tauj2ttin2_setting)
    {
        R_SELB_TAUJ2_Type * selb_tauj2_address = (R_SELB_TAUJ2_Type *) R_SELB_TAUJ2_BASE; /* PRQA S 0306 # Advisory R-11.4 */
        selb_tauj2_address->SELB_TAUJ2I &= TAUJ_SELB_TAUJ2I_CHANNEL2_CLEAR;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    if (TAUJ_SELB_TAUJ2I_NOT_USED != p_extend->tauj2ttin3_setting)
    {
        R_SELB_TAUJ2_Type * selb_tauj2_address = (R_SELB_TAUJ2_Type *) R_SELB_TAUJ2_BASE; /* PRQA S 0306 # Advisory R-11.4 */
        selb_tauj2_address->SELB_TAUJ2I &= TAUJ_SELB_TAUJ2I_CHANNEL3_CLEAR;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    if (TAUJ_SELB_TAUJ3I_NOT_USED != p_extend->tauj3ttin2_setting)
    {
        R_SELB_TAUJ3_Type * selb_tauj3_address = R_SELB_TAUJ3;              /* PRQA S 0306 # Advisory R-11.4 */
        selb_tauj3_address->SELB_TAUJ3I &= TAUJ_SELB_TAUJ3I_CHANNEL2_CLEAR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    if (TAUJ_SELB_TAUJ3I_NOT_USED != p_extend->tauj3ttin3_setting)
    {
        R_SELB_TAUJ3_Type * selb_tauj3_address = R_SELB_TAUJ3;              /* PRQA S 0306 # Advisory R-11.4 */
        selb_tauj3_address->SELB_TAUJ3I &= TAUJ_SELB_TAUJ3I_CHANNEL3_CLEAR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
#endif

#if (1U == BSP_FEATURE_TAUJ_FOUR_UNITS_V2_AVAILABLE)

    /* Clear the setting of PIMONSEL register. */
    if (TAUJ_MONITORING_SELECTION_NOT_USED != p_extend->tauj2_monitoring_setting)
    {
        R_SELB_TAUJ2_Type * selb_tauj2_address = (R_SELB_TAUJ2_Type *) R_SELB_TAUJ2_BASE; /* PRQA S 0306 # Advisory R-11.4 */
        selb_tauj2_address->PIMONSEL &= TAUJ_MONITORING_SELECTION_PORT_TAUJ2;             /* PRQA S 0662, 4434, 4522 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1, DP_MSR_R-10.1_UC1 */
    }
#endif

    /* Deinitialize Slave Channel instances only for a Master Channel. */
    if (TAUJ_MASTER_CHANNEL == p_extend->channel_type)
    {
        /* Iterate through the Slave Channel instance list and process configured instances only. */
        for (uint8_t index = 0U; index < TAUJ_MAX_NUM_SLAVE_CHANNELS; index++)
        {
            /* Check whether the Slave Channel instance is configured. */
            if (NULL != p_extend->p_slave_channel_instances[index])
            {
                /* Get the control structure for the current Slave Channel instance. */
                tauj_instance_ctrl_t * p_slave_channel_instance_ctrl =
                    (tauj_instance_ctrl_t *) p_extend->p_slave_channel_instances[index]->p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

                /* Close the current Slave Channel instance. */
                err = r_tauj_channel_close(p_slave_channel_instance_ctrl);

                /* Return immediately if closing the current Slave Channel instance fails. */
                FSP_ERROR_RETURN(FSP_SUCCESS == err, err); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
            }
        }
    }
    else
    {
        /* No operation is required for non-Master Channel. */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Sets the Input Signal of TAUJ2TTIN2 or TAUJ2TTIN3 through SELB_TAUJ2I register.
 * R_TAUJ_TAUJ2InputSelectionSet only supports for TAUJ Unit 2 Channel 2 or TAUJ Unit 2 Channel 3.
 *
 * @note Should use the available value belonging to type tauj_selb_tauj2i_t for argument.
 *       This API is only supported for U2Cx devices.
 *
 * @retval FSP_SUCCESS                   Select the input signal successfully.
 * @retval FSP_ERR_ASSERTION             Required pointer was NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT      The input selection for TAUJ2 is out of range or invalid Timer Unit/Channel.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_TAUJ2InputSelectionSet (timer_ctrl_t * const p_ctrl, tauj_selb_tauj2i_t const tauj2_input_selection) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
#if (1U == BSP_FEATURE_TAUJ_FOUR_UNITS_V2_AVAILABLE)
    tauj_instance_ctrl_t * p_instance_ctrl = (tauj_instance_ctrl_t *) p_ctrl;                                         /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(TAUJ_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(((TAUJ_UNIT2 == p_extend->unit_source) &&
                      ((uint32_t) TAUJ_CHANNEL2 == p_instance_ctrl->p_cfg->channel) &&                     /* Check for case TAUJ Unit 2 Channel 2. */
                      ((TAUJ_SELB_TAUJ2I_CHANNEL2_TAUJ2I2 == tauj2_input_selection) ||
                       (TAUJ_SELB_TAUJ2I_CHANNEL2_TAUJ1OUT0 == tauj2_input_selection))) ||
                     ((TAUJ_UNIT2 == p_extend->unit_source) &&
                      ((uint32_t) TAUJ_CHANNEL3 == p_instance_ctrl->p_cfg->channel) &&                     /* Check for case TAUJ Unit 2 Channel 3. */
                      ((TAUJ_SELB_TAUJ2I_CHANNEL3_TAUJ2I3 == tauj2_input_selection) ||
                       (TAUJ_SELB_TAUJ2I_CHANNEL3_TAUJ1OUT0 == tauj2_input_selection))),
                     FSP_ERR_INVALID_ARGUMENT);
 #else
    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
 #endif

    /* Set the Input Selection for TAUJ2 (TAUJ2TTIN2 / TAUJ2TTIN3) through SELB_TAUJ2I. */
    /* Case of TAUJ Unit 2, Channel 2. */
    if ((TAUJ_UNIT2 == p_extend->unit_source) &&
        ((uint32_t) TAUJ_CHANNEL2 == p_instance_ctrl->p_cfg->channel))
    {
        R_SELB_TAUJ2_Type * selb_tauj2_address = (R_SELB_TAUJ2_Type *) R_SELB_TAUJ2_BASE; /* PRQA S 0306 # Advisory R-11.4 */
        selb_tauj2_address->SELB_TAUJ2I &= TAUJ_SELB_TAUJ2I_CHANNEL2_CLEAR;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        selb_tauj2_address->SELB_TAUJ2I |= tauj2_input_selection;                         /* PRQA S 0662, 4434, 4522 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1, DP_MSR_R-10.1_UC1 */
    }

    /* Case of TAUJ Unit 2, Channel 3. */
    else
    {
        R_SELB_TAUJ2_Type * selb_tauj2_address = (R_SELB_TAUJ2_Type *) R_SELB_TAUJ2_BASE; /* PRQA S 0306 # Advisory R-11.4 */
        selb_tauj2_address->SELB_TAUJ2I &= TAUJ_SELB_TAUJ2I_CHANNEL3_CLEAR;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        selb_tauj2_address->SELB_TAUJ2I |= tauj2_input_selection;                         /* PRQA S 0662, 4434, 4522 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1, DP_MSR_R-10.1_UC1 */
    }

    return FSP_SUCCESS;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(tauj2_input_selection);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
#endif                                                                                                                /* End of #if (1U == BSP_FEATURE_TAUJ_FOUR_UNITS_V2_AVAILABLE) */
}

/*******************************************************************************************************************//**
 * Sets the Input Signal of TAUJ3TTIN2 or TAUJ3TTIN3 through SELB_TAUJ3I register.
 * R_TAUJ_TAUJ3InputSelectionSet only supports for TAUJ Unit 3 Channel 2 or TAUJ Unit 3 Channel 3.
 *
 * @note Should use the available value belonging to type tauj_selb_tauj3i_t for argument.
 *       This API is only supported for U2Cx devices.
 *
 * @retval FSP_SUCCESS                   Select the input signal successfully.
 * @retval FSP_ERR_ASSERTION             Required pointer was NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT      The input selection for TAUJ3 is out of range or invalid Timer Unit/Channel.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_TAUJ3InputSelectionSet (timer_ctrl_t * const p_ctrl, tauj_selb_tauj3i_t const tauj3_input_selection) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
#if (1U == BSP_FEATURE_TAUJ_FOUR_UNITS_V2_AVAILABLE)
    tauj_instance_ctrl_t * p_instance_ctrl = (tauj_instance_ctrl_t *) p_ctrl;                                         /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(TAUJ_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(((TAUJ_UNIT3 == p_extend->unit_source) &&
                      ((uint32_t) TAUJ_CHANNEL2 == p_instance_ctrl->p_cfg->channel) &&                     /* Check for case TAUJ Unit 3 Channel 2. */
                      ((TAUJ_SELB_TAUJ3I_CHANNEL2_TAUJ3I2 == tauj3_input_selection) ||
                       (TAUJ_SELB_TAUJ3I_CHANNEL2_RTCA0OUT == tauj3_input_selection) ||
                       (TAUJ_SELB_TAUJ3I_CHANNEL2_TAUJ0OUT0 == tauj3_input_selection))) ||
                     ((TAUJ_UNIT3 == p_extend->unit_source) &&
                      ((uint32_t) TAUJ_CHANNEL3 == p_instance_ctrl->p_cfg->channel) && /* Check for case TAUJ Unit 3 Channel 3. */
                      ((TAUJ_SELB_TAUJ3I_CHANNEL3_TAUJ3I3 == tauj3_input_selection) ||
                       (TAUJ_SELB_TAUJ3I_CHANNEL3_RTCA0OUT == tauj3_input_selection) ||
                       (TAUJ_SELB_TAUJ3I_CHANNEL3_TAUJ0OUT0 == tauj3_input_selection))),
                     FSP_ERR_INVALID_ARGUMENT);
 #else
    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
 #endif

    /* Set the Input Selection for TAUJ3 (TAUJ3TTIN2 / TAUJ3TTIN3) through SELB_TAUJ3I. */
    /* Case of TAUJ Unit 3, Channel 2. */
    if ((TAUJ_UNIT3 == p_extend->unit_source) &&
        ((uint32_t) TAUJ_CHANNEL2 == p_instance_ctrl->p_cfg->channel))
    {
        R_SELB_TAUJ3_Type * selb_tauj3_address = R_SELB_TAUJ3;              /* PRQA S 0306 # Advisory R-11.4 */
        selb_tauj3_address->SELB_TAUJ3I &= TAUJ_SELB_TAUJ3I_CHANNEL2_CLEAR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        selb_tauj3_address->SELB_TAUJ3I |= tauj3_input_selection;           /* PRQA S 0662, 4434, 4522 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1, DP_MSR_R-10.1_UC1 */
    }

    /* Case of TAUJ Unit 3, Channel 3. */
    else
    {
        R_SELB_TAUJ3_Type * selb_tauj3_address = R_SELB_TAUJ3;              /* PRQA S 0306 # Advisory R-11.4 */
        selb_tauj3_address->SELB_TAUJ3I &= TAUJ_SELB_TAUJ3I_CHANNEL3_CLEAR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        selb_tauj3_address->SELB_TAUJ3I |= tauj3_input_selection;           /* PRQA S 0662, 4434, 4522 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1, DP_MSR_R-10.1_UC1 */
    }

    return FSP_SUCCESS;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(tauj3_input_selection);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
#endif                                                                           /* End of #if (1U == BSP_FEATURE_TAUJ_FOUR_UNITS_V2_AVAILABLE) */
}

/*******************************************************************************************************************//**
 * Sets the Input Pins (Port TAUJ2 / TAUJ0 / TAUJ1) to be Monitored by the PIMONSEL register.
 * The input signals of TAUJ0 or TAUJ1 timer can be monitored by using TAUJ2.
 * R_TAUJ_TAUJ2InputMonitorSet only supports for TAUJ Unit 2.
 *
 * @retval FSP_SUCCESS                   Select the input monitor successfully.
 * @retval FSP_ERR_ASSERTION             Required pointer was NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT      The input monitor is out of range or invalid Timer Unit/Channel.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_TAUJ2InputMonitorSet (timer_ctrl_t * const              p_ctrl, /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
                                       tauj_monitoring_selection_t const tauj2_input_monitor)
{
#if (1U == BSP_FEATURE_TAUJ_FOUR_UNITS_V2_AVAILABLE)
    tauj_instance_ctrl_t * p_instance_ctrl = (tauj_instance_ctrl_t *) p_ctrl;    /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

 #if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(TAUJ_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN((TAUJ_UNIT2 == p_extend->unit_source) &&
                     ((TAUJ_MONITORING_SELECTION_PORT_TAUJ2 == tauj2_input_monitor) ||
                      (TAUJ_MONITORING_SELECTION_TAUJ0 == tauj2_input_monitor) ||
                      (TAUJ_MONITORING_SELECTION_TAUJ1 == tauj2_input_monitor)),
                     FSP_ERR_INVALID_ARGUMENT);
 #else
    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
 #endif

    /* Set the Input Pins (Port TAUJ2 / TAUJ0 / TAUJ1) to be Monitored through the PIMONSEL register. */
    if (TAUJ_UNIT2 == p_extend->unit_source)
    {
        R_SELB_TAUJ2_Type * selb_tauj2_address = (R_SELB_TAUJ2_Type *) R_SELB_TAUJ2_BASE; /* PRQA S 0306 # Advisory R-11.4 */
        selb_tauj2_address->PIMONSEL = tauj2_input_monitor;                               /* PRQA S 0662, 4424 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */
    }

    return FSP_SUCCESS;
#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(tauj2_input_monitor);

    /* Return the unsupported error. */
    return FSP_ERR_UNSUPPORTED;
#endif                                                                                                     /* End of #if (1U == BSP_FEATURE_TAUJ_FOUR_UNITS_V2_AVAILABLE) */
}

/*******************************************************************************************************************//**
 * This function is used to clear counter overflow occurrence flag.
 *
 * @retval FSP_SUCCESS                   Counter overflow occurrence flag is updated successfully.
 * @retval FSP_ERR_UNSUPPORTED           The function setting is not supported.
 * @retval FSP_ERR_ASSERTION             p_ctrl or p_extend is NULL.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_Clear (timer_ctrl_t * const p_ctrl)                                                       /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    tauj_instance_ctrl_t * p_instance_ctrl = (tauj_instance_ctrl_t *) p_ctrl;                              /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                                   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                            /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                                  /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUJ_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if ((TAUJ_FUNCTION_INPUT_SIGNAL_WIDTH_MEASUREMENT != p_extend->tauj_func) &&
        (TAUJ_FUNCTION_INPUT_PULSE_INTERVAL_MEASUREMENT != p_extend->tauj_func))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    uint8_t overflow_occurs = (0U);

    /* Get overflow status. */
    overflow_occurs = p_instance_ctrl->p_reg->CSR[p_instance_ctrl->p_cfg->channel].CSR_b.OVF; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Update when overflow occurs. */
    if (1U == overflow_occurs)
    {
        /* Clear the overflow flag. */
        if ((TAUJ_OVERFLOW_MANUAL_CLEAR == p_extend->overflow_timing) ||
            (TAUJ_OVERFLOW_COUNT_STOP_MANUAL_CLEAR == p_extend->overflow_timing))
        {
            p_instance_ctrl->p_reg->CSC[p_instance_ctrl->p_cfg->channel].CSC_b.CLOV = (1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Set input edge of TAUJnTTINm input signal.
 *
 * @retval FSP_SUCCESS                   Input edge is set successfully.
 * @retval FSP_ERR_NOT_OPEN              The instance is not opened.
 * @retval FSP_ERR_ASSERTION             p_instance_ctrl or p_extend is NULL.
 * @retval FSP_ERR_UNSUPPORTED           The function setting is not supported.
 * @retval FSP_ERR_INVALID_ARGUMENT      The input_edge is out of range.
 **********************************************************************************************************************/
fsp_err_t R_TAUJ_InputEdgeSet (timer_ctrl_t * const p_ctrl, tauj_edge_type_t const input_edge)             /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    tauj_instance_ctrl_t * p_instance_ctrl = (tauj_instance_ctrl_t *) p_ctrl;                              /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                                                   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                                                            /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                                                  /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUJ_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);                                /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN((TAUJ_INPUT_EDGE_BOTH_MEASURE_LOW >= input_edge), FSP_ERR_INVALID_ARGUMENT);          /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if ((TAUJ_FUNCTION_INPUT_PULSE_INTERVAL_MEASUREMENT != p_extend->tauj_func) &&
        (TAUJ_FUNCTION_INPUT_INTERVAL_TIMER != p_extend->tauj_func))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    if (input_edge != p_extend->edge_type)
    {
        /* Set type of valid edge detection for input signal. */
        p_instance_ctrl->p_reg->CMUR[p_instance_ctrl->p_cfg->channel].CMUR_b.TIS = (uint8_t) (input_edge); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup TAUJ)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes control structure based on configuration.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to timer configuration.
 **********************************************************************************************************************/
static void r_tauj_common_open (tauj_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg)
{
    /* Initialize control structure. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Save pointer to extended configuration structure. */
    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Set base address of TAUJ module. */
    uint32_t base_address;

#if (1U == BSP_FEATURE_TAUJ_SINGLE_UNIT_AVAILABLE)

    /* Only TAUJ2 is available on this device. */
    FSP_PARAMETER_NOT_USED(p_extend);
    base_address = (uint32_t) R_TAUJ2;                      /* PRQA S 0329 # Advisory R-11.4 */

    p_instance_ctrl->p_reg = (R_TAUJ2_Type *) base_address; /* PRQA S 0329 # Advisory R-11.4 */
#elif (1U == BSP_FEATURE_TAUJ_FOUR_UNITS_V1_AVAILABLE) || (1U == BSP_FEATURE_TAUJ_FOUR_UNITS_V2_AVAILABLE)
    if (TAUJ_UNIT0 == p_extend->unit_source)
    {
        base_address = (uint32_t) R_TAUJ0;                  /* PRQA S 0306, 0329 # Advisory R-11.4, Advisory R-11.4 */
    }
    else if (TAUJ_UNIT1 == p_extend->unit_source)
    {
        base_address = (uint32_t) R_TAUJ1;                  /* PRQA S 0306, 0329 # Advisory R-11.4, Advisory R-11.4 */
    }
    else if (TAUJ_UNIT2 == p_extend->unit_source)
    {
        base_address = (uint32_t) R_TAUJ2;                  /* PRQA S 0306, 0329 # Advisory R-11.4, Advisory R-11.4 */
    }
    else
    {
        base_address = (uint32_t) R_TAUJ3;                  /* PRQA S 0306, 0329 # Advisory R-11.4, Advisory R-11.4 */
    }
    p_instance_ctrl->p_reg = (R_TAUJ0_Type *) base_address; /* PRQA S 0306 # Advisory R-11.4 */
#endif

    /* Set callback and context pointers, if configured. */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;
}

/*******************************************************************************************************************//**
 * Performs hardware initialization of the TAUJ.
 *
 * @param[in]  p_instance_ctrl        Instance control block.
 **********************************************************************************************************************/
static void r_tauj_hardware_initialize (tauj_instance_ctrl_t * const p_instance_ctrl)
{
    FSP_CRITICAL_SECTION_DEFINE;

    /* Save pointer to configuration structure. */
    timer_cfg_t const * p_cfg = (timer_cfg_t const *) p_instance_ctrl->p_cfg;

    /* Save pointer to extended configuration structure. */
    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Set prescaler clock. */
    switch (p_extend->operation_clk)
    {
        case TAUJ_CK1:
        {
            p_instance_ctrl->p_reg->TPS_b.PRS1 = (uint16_t) (p_extend->clk_div); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case TAUJ_CK2:
        {
            p_instance_ctrl->p_reg->TPS_b.PRS2 = (uint16_t) (p_extend->clk_div); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        case TAUJ_CK3:
        {
            p_instance_ctrl->p_reg->TPS_b.PRS3 = (uint16_t) (p_extend->clk_div);      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_instance_ctrl->p_reg->BRS        = (uint8_t) (p_extend->baudrate - 1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }

        /* Case of TAUJ_CK0. */
        default:
        {
            p_instance_ctrl->p_reg->TPS_b.PRS0 = (uint16_t) (p_extend->clk_div); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            break;
        }
    }

    /* Set Operation Clock. */
    p_instance_ctrl->p_reg->CMOR[p_cfg->channel].CMOR_b.CKS = (uint8_t) (p_extend->operation_clk); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set Count Clock. */
    p_instance_ctrl->p_reg->CMOR[p_cfg->channel].CMOR_b.CCS = (uint8_t) (p_extend->count_clk);     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set channel type for operation. */
    if (TAUJ_INDEPENDENT_CHANNEL != p_extend->channel_type)
    {
        p_instance_ctrl->p_reg->CMOR[p_cfg->channel].CMOR_b.MAS = (uint8_t) (p_extend->channel_type); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_instance_ctrl->p_reg->CMOR[p_cfg->channel].CMOR_b.MAS = (uint8_t) (0U);                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Set external start trigger type. */
    p_instance_ctrl->p_reg->CMOR[p_cfg->channel].CMOR_b.STS = (uint8_t) (p_extend->trigger_type);     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Specifies the timing for updating capture register and overflow flag. */
    if (TAUJ_OVERFLOW_TIMING_UNUSED == p_extend->overflow_timing)
    {
        p_instance_ctrl->p_reg->CMOR[p_cfg->channel].CMOR_b.COS = (uint8_t) (0U);                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_instance_ctrl->p_reg->CMOR[p_cfg->channel].CMOR_b.COS = (uint8_t) (p_extend->overflow_timing); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Set operating mode. */
    /* 0x1FU fixes data alignment warning. */
    p_instance_ctrl->p_reg->CMOR[p_cfg->channel].CMOR_b.MD = /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                                             (((uint16_t) p_extend->operating_mode |
                                                               (uint16_t) p_extend->mode_config) & (0x1FU));

    /* Set Channel Data Register value. */
    switch (p_extend->tauj_func)
    {
        case TAUJ_FUNCTION_PWM_OUTPUT:
        {
            if (TAUJ_MASTER_CHANNEL == p_extend->channel_type)
            {
                /* Set period count. */
                p_instance_ctrl->p_reg->CDR[p_cfg->channel].CDR = p_cfg->period_counts - 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }
            else
            {
                /* Set duty cycle counts. */
                p_instance_ctrl->p_reg->CDR[p_cfg->channel].CDR = p_cfg->duty_cycle_counts; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            }

            break;
        }

        case TAUJ_FUNCTION_INPUT_INTERVAL_TIMER:
        {
            /* Set period count. */
            p_instance_ctrl->p_reg->CDR[p_cfg->channel].CDR = p_cfg->period_counts - 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }

        case TAUJ_FUNCTION_OVERFLOW_INTERRUPT_OUTPUT_TYPE_1:
        {
            /* Set value 0xFFFF FFFF for TAUJnCDRm. */
            p_instance_ctrl->p_reg->CDR[p_cfg->channel].CDR = TAUJ_CDR_MAX; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }

        case TAUJ_FUNCTION_OVERFLOW_INTERRUPT_OUTPUT_TYPE_2:
        {
            /* Set value 0xFFFF FFFF for TAUJnCDRm. */
            p_instance_ctrl->p_reg->CDR[p_cfg->channel].CDR = TAUJ_CDR_MAX; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }

        /* Case of TAUJ_FUNCTION_INTERVAL_TIMER. */
        default:
        {
            /* Set period count. */
            p_instance_ctrl->p_reg->CDR[p_cfg->channel].CDR = p_cfg->period_counts - 1U; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

            break;
        }
    }

    /* Set type of valid edge detection for input signal. */
    if (TAUJ_INPUT_EDGE_UNUSED == p_extend->edge_type)
    {
        p_instance_ctrl->p_reg->CMUR[p_cfg->channel].CMUR_b.TIS = (uint8_t) (0x00U);               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_instance_ctrl->p_reg->CMUR[p_cfg->channel].CMUR_b.TIS = (uint8_t) (p_extend->edge_type); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    FSP_CRITICAL_SECTION_ENTER;

    /* Set Channel Output Mode register. */
    if (TAUJ_OUTPUT_ENABLE == p_extend->output_enable)
    {
        /* Set enables/disables independent channel output mode. */
        p_instance_ctrl->p_reg->TOE |= (1U << p_cfg->channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Specifies Channel Output Mode. */
        if (TAUJ_OUTPUT_INDEPENDENT == p_extend->output_mode)
        {
            p_instance_ctrl->p_reg->TOM &= (uint8_t) ~(1U << p_cfg->channel);                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            p_instance_ctrl->p_reg->TOM |= (1U << p_cfg->channel);                                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* Specifies Channel Output Configuration. */
        p_instance_ctrl->p_reg->TOC &= (uint8_t) ~(1U << p_cfg->channel);                                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Specifies an output logic. */
        p_instance_ctrl->p_reg->TOL |= (uint8_t) ((uint8_t) (p_extend->output_logic) << (uint8_t) (p_cfg->channel)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        /* Set enables/disables independent channel output mode. */
        p_instance_ctrl->p_reg->TOE &= (uint8_t) ~(1U << p_cfg->channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    FSP_CRITICAL_SECTION_EXIT;
#if (1U == BSP_FEATURE_TAUJ_FOUR_UNITS_V2_AVAILABLE)

    /* Set SELB_TAUJ2Im Input Signal Selection register. */
    if (TAUJ_SELB_TAUJ2I_NOT_USED != p_extend->tauj2ttin2_setting)
    {
        R_SELB_TAUJ2_Type * selb_tauj2_address = (R_SELB_TAUJ2_Type *) R_SELB_TAUJ2_BASE; /* PRQA S 0306 # Advisory R-11.4 */
        selb_tauj2_address->SELB_TAUJ2I &= TAUJ_SELB_TAUJ2I_CHANNEL2_CLEAR;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        selb_tauj2_address->SELB_TAUJ2I |= p_extend->tauj2ttin2_setting;                  /* PRQA S 0662, 4434, 4522 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1, DP_MSR_R-10.1_UC1 */
    }

    if (TAUJ_SELB_TAUJ2I_NOT_USED != p_extend->tauj2ttin3_setting)
    {
        R_SELB_TAUJ2_Type * selb_tauj2_address = (R_SELB_TAUJ2_Type *) R_SELB_TAUJ2_BASE; /* PRQA S 0306 # Advisory R-11.4 */
        selb_tauj2_address->SELB_TAUJ2I &= TAUJ_SELB_TAUJ2I_CHANNEL3_CLEAR;               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        selb_tauj2_address->SELB_TAUJ2I |= p_extend->tauj2ttin3_setting;                  /* PRQA S 0662, 4434, 4522 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1, DP_MSR_R-10.1_UC1 */
    }

    /* Set SELB_TAUJ3Im Input Signal Selection register. */
    if (TAUJ_SELB_TAUJ3I_NOT_USED != p_extend->tauj3ttin2_setting)
    {
        R_SELB_TAUJ3_Type * selb_tauj3_address = R_SELB_TAUJ3;              /* PRQA S 0306 # Advisory R-11.4 */
        selb_tauj3_address->SELB_TAUJ3I &= TAUJ_SELB_TAUJ3I_CHANNEL2_CLEAR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        selb_tauj3_address->SELB_TAUJ3I |= p_extend->tauj3ttin2_setting;    /* PRQA S 0662, 4434, 4522 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1, DP_MSR_R-10.1_UC1 */
    }

    if (TAUJ_SELB_TAUJ3I_NOT_USED != p_extend->tauj3ttin3_setting)
    {
        R_SELB_TAUJ3_Type * selb_tauj3_address = R_SELB_TAUJ3;              /* PRQA S 0306 # Advisory R-11.4 */
        selb_tauj3_address->SELB_TAUJ3I &= TAUJ_SELB_TAUJ3I_CHANNEL3_CLEAR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        selb_tauj3_address->SELB_TAUJ3I |= p_extend->tauj3ttin3_setting;    /* PRQA S 0662, 4434, 4522 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1, DP_MSR_R-10.1_UC1 */
    }
#endif

#if (1U == BSP_FEATURE_TAUJ_FOUR_UNITS_V2_AVAILABLE)

    /* Select the input pins (Port TAUJ2 / TAUJ0 / TAUJ1) to be monitored by the PIMONSEL register. */
    if (TAUJ_MONITORING_SELECTION_NOT_USED != p_extend->tauj2_monitoring_setting)
    {
        R_SELB_TAUJ2_Type * selb_tauj2_address = (R_SELB_TAUJ2_Type *) R_SELB_TAUJ2_BASE; /* PRQA S 0306 # Advisory R-11.4 */
        selb_tauj2_address->PIMONSEL = p_extend->tauj2_monitoring_setting;                /* PRQA S 0662, 4424 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1 */
    }
#endif
    FSP_CRITICAL_SECTION_ENTER;

    /* Set Simultaneous Rewrite registers. */
    if ((TAUJ_SIMULTANEOUS_REWRITE_ENABLE == p_extend->simultaneous_rewrite) &&
        (TAUJ_INDEPENDENT_CHANNEL != p_extend->channel_type))
    {
        p_instance_ctrl->p_reg->RDE |= (1U << p_cfg->channel);            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_instance_ctrl->p_reg->RDE &= (uint8_t) ~(1U << p_cfg->channel); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    p_instance_ctrl->p_reg->RDM &= (uint8_t) ~(1U << p_cfg->channel);     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_CRITICAL_SECTION_EXIT;

    /* Configure Synchronous Operation masks for the current Master Channel. */
    if (TAUJ_MASTER_CHANNEL == p_extend->channel_type)
    {
        /* Add the Master Channel to the Synchronous Operation master_channel_mask. */
        p_instance_ctrl->master_channel_mask = (uint8_t) (1U << (p_cfg->channel));

        for (uint8_t index = 0U; index < TAUJ_MAX_NUM_SLAVE_CHANNELS; index++)
        {
            /* Check whether the Slave Channel instance is configured. */
            if (NULL != p_extend->p_slave_channel_instances[index])
            {
                /* Get the configuration structure for the current Slave Channel instance. */
                timer_cfg_t const * p_slave_channel_instance_cfg =
                    (timer_cfg_t const *) p_extend->p_slave_channel_instances[index]->p_cfg;

                /* Get the extension data structure for the current Slave Channel instance. */
                tauj_extended_cfg_t const * p_slave_channel_instance_extend =
                    (tauj_extended_cfg_t const *) p_extend->p_slave_channel_instances[index]->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

                /* Add the Slave Channel to the Synchronous Operation slave_channels_mask. */
                p_instance_ctrl->slave_channels_mask |= (1U << (p_slave_channel_instance_cfg->channel));

                /* Check whether output is enabled for the current Slave Channel. */
                if (TAUJ_OUTPUT_ENABLE == p_slave_channel_instance_extend->output_enable)
                {
                    /* Add the current Slave Channel output to the Synchronous Operation output_mask. */
                    p_instance_ctrl->output_mask |= (1U << (p_slave_channel_instance_cfg->channel));
                }
            }
        }

        /* Add the Master Channel and Slave Channels to the Synchronous Operation channels_mask. */
        p_instance_ctrl->channels_mask = p_instance_ctrl->master_channel_mask | p_instance_ctrl->slave_channels_mask;
    }
    else
    {
        /* No operation is required for non-Master Channel. */
    }

    /* Enable interrupts. */
    if (p_cfg->cycle_end_irq >= (IRQn_Type) 0) /* PRQA S 4332 # Advisory R-10.5 */
    {
        R_BSP_IrqCfgEnable(p_cfg->cycle_end_irq, p_cfg->cycle_end_ipl, p_instance_ctrl);
    }
}

/*******************************************************************************************************************//**
 * Calculates clock frequency of TAUJ counter.
 *
 * @param[in]  p_instance_ctrl           Instance control block
 *
 * @return     Clock frequency of the TAUJ counter.
 **********************************************************************************************************************/
static uint32_t r_tauj_clock_frequency_get (tauj_instance_ctrl_t * const p_instance_ctrl)                  /* PRQA S 3673 # Advisory R-8.13 */
{
    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t clock_frequency = (0U);
    uint32_t pclk_freq_hz    = (0U);

    /* Get TAUJ clock divider. */
    timer_source_div_t pclk_divisor = TIMER_SOURCE_DIV_1;

    switch (p_extend->operation_clk)
    {
        case TAUJ_CK1:
        {
            pclk_divisor = (timer_source_div_t) p_instance_ctrl->p_reg->TPS_b.PRS1; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
            break;
        }

        case TAUJ_CK2:
        {
            pclk_divisor = (timer_source_div_t) p_instance_ctrl->p_reg->TPS_b.PRS2; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
            break;
        }

        case TAUJ_CK3:
        {
            pclk_divisor = (timer_source_div_t) p_instance_ctrl->p_reg->TPS_b.PRS3; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
            break;
        }

        /* Case of TAUJ_CK0. */
        default:
        {
            pclk_divisor = (timer_source_div_t) p_instance_ctrl->p_reg->TPS_b.PRS0; /* PRQA S 0662, 4342 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, Advisory R-10.5 */
            break;
        }
    }

    /* TAUJ unit 0 and unit 1 are supplied by CLK_HSB, TAUJ unit 2 and unit 3 are supplied by CLKA_TAUJ. */
    if ((TAUJ_UNIT0 == p_extend->unit_source) || (TAUJ_UNIT1 == p_extend->unit_source))
    {
        pclk_freq_hz = R_FSP_SystemClockHzGet(FSP_PRIV_CLOCK_CLK_HSB);
    }
    else
    {
        pclk_freq_hz = R_FSP_SystemClockHzGet(FSP_PRIV_CLOCK_CLKA_TAUJ);
    }

    if (TAUJ_CK3 == p_extend->operation_clk)
    {
        clock_frequency =
            (uint32_t) ((pclk_freq_hz >> (uint32_t) pclk_divisor) / ((uint32_t) p_instance_ctrl->p_reg->BRS + 1U)); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        clock_frequency = (uint32_t) (pclk_freq_hz >> (uint32_t) pclk_divisor);
    }

    return clock_frequency;
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to TAUJ instance control block
 * @param[in]     event      Event code
 * @param[in]     capture    Event capture counts (if applicable)
 **********************************************************************************************************************/
static void r_tauj_call_callback (tauj_instance_ctrl_t * p_ctrl, timer_event_t event, uint64_t capture) /* PRQA S 3673 # Advisory R-8.13 */
{
    timer_callback_args_t args;

    args.event     = event;
    args.capture   = capture;
    args.p_context = p_ctrl->p_context;

    p_ctrl->p_callback(&args);
}

/*******************************************************************************************************************//**
 * Opens a TAUJ channel.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 * @param[in]  p_cfg                   Pointer to timer configuration.
 *
 * @retval     FSP_SUCCESS             Channel opened successfully.
 * @retval     FSP_ERR_ASSERTION       A required pointer is NULL.
 * @retval     FSP_ERR_ALREADY_OPEN    Channel is already open.
 **********************************************************************************************************************/
static fsp_err_t r_tauj_channel_open (tauj_instance_ctrl_t * const p_instance_ctrl, timer_cfg_t const * const p_cfg)
{
#if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                        /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_cfg);                                                  /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_cfg->p_extend);                                        /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUJ_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    /* Initializes the control structure. */
    r_tauj_common_open(p_instance_ctrl, p_cfg);

    /* Initialize hardware for this channel only. */
    r_tauj_hardware_initialize(p_instance_ctrl);

    /* Set open flag. */
    p_instance_ctrl->open = TAUJ_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes a TAUJ channel and clears the associated hardware and driver state.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 *
 * @retval     FSP_SUCCESS             Channel closed successfully.
 * @retval     FSP_ERR_ASSERTION       A required pointer is NULL.
 * @retval     FSP_ERR_NOT_OPEN        Channel is not open.
 **********************************************************************************************************************/
static fsp_err_t r_tauj_channel_close (tauj_instance_ctrl_t * const p_instance_ctrl)
{
#if TAUJ_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);                                    /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);                             /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);                   /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
    FSP_ERROR_RETURN(TAUJ_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN); /* PRQA S 3432 # DP_MSR_R-20.7_UC1 */
#endif

    FSP_CRITICAL_SECTION_DEFINE;

    tauj_extended_cfg_t const * p_extend = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t channel_mask                 = (uint8_t) (1U << p_instance_ctrl->p_cfg->channel);

    /* Disable channel counter operation. */
    p_instance_ctrl->p_reg->TT = channel_mask;                                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear Channel Mode OS Register. */
    p_instance_ctrl->p_reg->CMOR[p_instance_ctrl->p_cfg->channel].CMOR = TAUJ_CTL_CMOR;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear Channel Mode User Register. */
    p_instance_ctrl->p_reg->CMUR[p_instance_ctrl->p_cfg->channel].CMUR = TAUJ_CTL_CMUR;                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear Channel Data Register. */
    p_instance_ctrl->p_reg->CDR[p_instance_ctrl->p_cfg->channel].CDR = TAUJ_CTL_CDR;                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Clear Channel Output Mode settings. */
    if (TAUJ_OUTPUT_ENABLE == p_extend->output_enable)
    {
        FSP_CRITICAL_SECTION_ENTER;
        p_instance_ctrl->p_reg->TOE &= (uint8_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TO  &= (uint8_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TOM &= (uint8_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TOC &= (uint8_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->TOL &= (uint8_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        FSP_CRITICAL_SECTION_EXIT;
    }

    /* Clear Simultaneous Rewrite registers. */
    if ((TAUJ_SIMULTANEOUS_REWRITE_ENABLE == p_extend->simultaneous_rewrite) &&
        (TAUJ_INDEPENDENT_CHANNEL != p_extend->channel_type))
    {
        FSP_CRITICAL_SECTION_ENTER;
        p_instance_ctrl->p_reg->RDE &= (uint8_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_instance_ctrl->p_reg->RDM &= (uint8_t) ~channel_mask; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        FSP_CRITICAL_SECTION_EXIT;
    }

#if (1U == BSP_FEATURE_TAUJ_FOUR_UNITS_V2_AVAILABLE)

    /* Clear Input Signal Selection registers. */
    if (TAUJ_SELB_TAUJ2I_NOT_USED != p_extend->tauj2ttin2_setting)
    {
        R_SELB_TAUJ2_Type * p_selb_tauj2 =
            (R_SELB_TAUJ2_Type *) R_SELB_TAUJ2_BASE; /* PRQA S 0306 # Advisory R-11.4 */

        p_selb_tauj2->SELB_TAUJ2I &=                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                     TAUJ_SELB_TAUJ2I_CHANNEL2_CLEAR;
    }

    if (TAUJ_SELB_TAUJ2I_NOT_USED != p_extend->tauj2ttin3_setting)
    {
        R_SELB_TAUJ2_Type * p_selb_tauj2 =
            (R_SELB_TAUJ2_Type *) R_SELB_TAUJ2_BASE; /* PRQA S 0306 # Advisory R-11.4 */

        p_selb_tauj2->SELB_TAUJ2I &=                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                     TAUJ_SELB_TAUJ2I_CHANNEL3_CLEAR;
    }

    if (TAUJ_SELB_TAUJ3I_NOT_USED != p_extend->tauj3ttin2_setting)
    {
        R_SELB_TAUJ3_Type * p_selb_tauj3 = R_SELB_TAUJ3; /* PRQA S 0306 # Advisory R-11.4 */

        p_selb_tauj3->SELB_TAUJ3I &=                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                     TAUJ_SELB_TAUJ3I_CHANNEL2_CLEAR;
    }

    if (TAUJ_SELB_TAUJ3I_NOT_USED != p_extend->tauj3ttin3_setting)
    {
        R_SELB_TAUJ3_Type * p_selb_tauj3 = R_SELB_TAUJ3; /* PRQA S 0306 # Advisory R-11.4 */

        p_selb_tauj3->SELB_TAUJ3I &=                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                     TAUJ_SELB_TAUJ3I_CHANNEL3_CLEAR;
    }

    /* Clear PIMONSEL setting. */
    if (TAUJ_MONITORING_SELECTION_NOT_USED !=
        p_extend->tauj2_monitoring_setting)
    {
        R_SELB_TAUJ2_Type * p_selb_tauj2 =
            (R_SELB_TAUJ2_Type *) R_SELB_TAUJ2_BASE; /* PRQA S 0306 # Advisory R-11.4 */

        p_selb_tauj2->PIMONSEL &=                    /* PRQA S 0662, 4434, 4522 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.3_UC1, DP_MSR_R-10.1_UC1 */
                                  TAUJ_MONITORING_SELECTION_PORT_TAUJ2;
    }
#endif

    /* Disable interrupt. */
    if (p_instance_ctrl->p_cfg->cycle_end_irq >= (IRQn_Type) 0) /* PRQA S 4332 # Advisory R-10.5 */
    {
        R_BSP_IrqDisable(p_instance_ctrl->p_cfg->cycle_end_irq);
    }

    /* Clear open flag. */
    p_instance_ctrl->open = TAUJ_CLEAR;

    /* Clear the slave channel bit mask. */
    p_instance_ctrl->slave_channels_mask = 0U;
    p_instance_ctrl->output_mask         = 0U;
    p_instance_ctrl->channels_mask       = 0U;
    p_instance_ctrl->master_channel_mask = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Gets the simultaneous rewrite state of the current channel.
 *
 * @param[in]  p_instance_ctrl         Instance control block.
 *
 * @retval     true                    Simultaneous rewrite is active.
 * @retval     false                   Simultaneous rewrite is not active.
 **********************************************************************************************************************/
static inline bool r_tauj_rsf_active_get (tauj_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    uint8_t channel_mask = (uint8_t) (1U << p_instance_ctrl->p_cfg->channel);

    return 0U != (p_instance_ctrl->p_reg->RSF & channel_mask);                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void tauj_int_isr (void)                                        /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used. */
    FSP_CONTEXT_SAVE;

    /* Recover ISR context saved in open. */
    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);
    tauj_instance_ctrl_t      * p_instance_ctrl = (tauj_instance_ctrl_t *) R_FSP_IsrContextGet(irq);              /* PRQA S 0316 # Advisory R-11.5 */
    tauj_extended_cfg_t const * p_extend        = (tauj_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    uint64_t capture         = (0U);
    uint8_t  overflow_occurs = (0U);

    timer_event_t event = TIMER_EVENT_CYCLE_END;

    if ((TAUJ_FUNCTION_INPUT_POSITION_DETECTION == p_extend->tauj_func) ||
        (TAUJ_FUNCTION_INPUT_PERIOD_COUNT_DETECTION == p_extend->tauj_func))
    {
        event = TIMER_EVENT_INPUT_CAPTURE;

        /* Get captured value. */
        capture = (uint64_t) (p_instance_ctrl->p_reg->CDR[p_instance_ctrl->p_cfg->channel].CDR) + 1ULL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    if ((TAUJ_FUNCTION_INPUT_SIGNAL_WIDTH_MEASUREMENT == p_extend->tauj_func) ||
        (TAUJ_FUNCTION_INPUT_PULSE_INTERVAL_MEASUREMENT == p_extend->tauj_func))
    {
        event = TIMER_EVENT_INPUT_CAPTURE;

        /* Get captured value. */
        capture = (uint64_t) (p_instance_ctrl->p_reg->CDR[p_instance_ctrl->p_cfg->channel].CDR) + 1ULL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Get overflow status. */
        overflow_occurs = p_instance_ctrl->p_reg->CSR[p_instance_ctrl->p_cfg->channel].CSR_b.OVF;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        /* Update when overflow occurs. */
        if (1U == overflow_occurs)
        {
            /* Update captured value. */
            capture = capture + TAUJ_OVERFLOW_VALUE;
        }
    }

    /* Invoke the callback function if it is set. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        r_tauj_call_callback(p_instance_ctrl, event, capture);
    }

    /* Restore context if RTOS is used. */
    FSP_CONTEXT_RESTORE;
}
