/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#include "r_cxpi.h"                    /* PRQA S 0380 # DP_MSR_D-1.1_UC1 & DP_MSR_D-1.1_UC2 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "CXPI" in ASCII.  Used to determine if the control block is open. */
#define CXPI_OPEN                   (0x43585049U)
#define CXPI_REG_GAP                (R_CXP12_BASE - R_CXP10_BASE)
#define CXPI_GROUP_GAP              (R_CXP11_BASE - R_CXP10_BASE)
#define CXPI_MAX_DLC1               (0x0FU)
#define CXPI_ERROR_MASK             (0xFFU)

/* Frame ID reserved for future extension */
#define CXPI_PID_RESERVED_FUTURE    (0x7FU)

/* Frame ID for Sleep Frame */
#define CXPI_PID_SLEEP_FRAME        (0x1FU)

/**********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/

/* CXPI on CXPI HAL API mapping for CXPI interface */
const cxpi_api_t g_cxpi_on_cxpi =      /* PRQA S 1502 # Advisory R-2.8 */
{
    .open               = &R_CXPI_Open,
    .wake               = &R_CXPI_Wake,
    .write              = &R_CXPI_Write,
    .read               = &R_CXPI_Read,
    .sleep              = &R_CXPI_Sleep,
    .communicationAbort = &R_CXPI_CommunicationAbort,
    .callbackSet        = &R_CXPI_CallbackSet,
    .close              = &R_CXPI_Close,
};

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void    r_cxpi_auto_response_init(cxpi_instance_ctrl_t * const p_ctrl);
static void    r_cxpi_hw_configure(cxpi_instance_ctrl_t const * const p_ctrl);
static void    r_cxpi_call_callback(cxpi_instance_ctrl_t const * p_ctrl, cxpi_event_t event);
static uint8_t r_cxpi_id_with_even_parity(uint8_t frame_id);
static void    r_cxpi_transmission(cxpi_instance_ctrl_t * const p_ctrl, uint8_t data_length);
static void    r_cxpi_reception(cxpi_instance_ctrl_t * const p_ctrl, uint8_t data_length);
static void    r_cxpi_update_pid_table(cxpi_instance_ctrl_t const * const p_ctrl, cxpi_rxid_t const * p_id_table);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

BSP_INTERRUPT_ATTRIBUTE void cxpi_rxi_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC2 */
BSP_INTERRUPT_ATTRIBUTE void cxpi_txi_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC2 */
BSP_INTERRUPT_ATTRIBUTE void cxpi_eri_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC2 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup CXPI
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Configures the CXPI driver channel based on the input configuration.
 *
 * Implements @ref cxpi_api_t::open.
 *
 * @retval  FSP_SUCCESS                    Channel opened successfully.
 * @retval  FSP_ERR_ASSERTION              Pointer to CXPI control block or configuration structure is NULL.
 * @retval  FSP_ERR_INVALID_CHANNEL        The requested channel does not exist on this MCU
 * @retval  FSP_ERR_ALREADY_OPEN           Control block has already been opened or channel is being used by another
 *                                         instance. Call close() then open() to reconfigure.
 **********************************************************************************************************************/
fsp_err_t R_CXPI_Open (cxpi_ctrl_t * const p_api_ctrl, cxpi_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    cxpi_instance_ctrl_t * p_ctrl = (cxpi_instance_ctrl_t *) p_api_ctrl;               /* PRQA S 0316 # Advisory R-11.5 */

#if CXPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_callback);
    FSP_ASSERT(p_cfg->p_extend);
    FSP_ERROR_RETURN(CXPI_OPEN != p_ctrl->open, FSP_ERR_ALREADY_OPEN);
    FSP_ERROR_RETURN(p_cfg->channel < BSP_FEATURE_CXPI_NUM_CHANNELS, FSP_ERR_INVALID_CHANNEL);
#endif

    /* Initialize control block */
    p_ctrl->p_reg = (R_CXP10_Type *) (R_CXP10_BASE + (CXPI_GROUP_GAP * ((uint32_t) p_cfg->channel % 2U)) + /* PRQA S 0306 # Advisory R-11.4 */
                                      (CXPI_REG_GAP * ((uint32_t) p_cfg->channel / 2U)));
    p_ctrl->p_cfg             = p_cfg;
    p_ctrl->p_callback        = p_cfg->p_callback;
    p_ctrl->p_context         = p_cfg->p_context;
    p_ctrl->p_callback_memory = NULL;
    p_ctrl->event             = CXPI_EVENT_NONE;
    p_ctrl->p_tx_buff         = NULL;
    p_ctrl->p_rx_buff         = NULL;
    p_ctrl->remain            = 0U;
    p_ctrl->crc               = 0U;
    p_ctrl->long_frame_cnt    = 0U;
    p_ctrl->rx_isr_cnt        = 0U;

    /* Switch CXPI reset mode */
    p_ctrl->p_reg->MODE |= R_CXP10_MODE_EN_Msk; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    r_cxpi_hw_configure(p_ctrl);

    R_BSP_IrqCfgEnable(p_ctrl->p_cfg->txi_irq, p_ctrl->p_cfg->txi_ipl, p_ctrl);
    R_BSP_IrqCfgEnable(p_ctrl->p_cfg->rxi_irq, p_ctrl->p_cfg->rxi_ipl, p_ctrl);
    R_BSP_IrqCfgEnable(p_ctrl->p_cfg->eri_irq, p_ctrl->p_cfg->eri_ipl, p_ctrl);

    /* Mark the control block as open */
    p_ctrl->open = CXPI_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Switch CXPI to wake up state.
 *
 * Implements @ref cxpi_api_t::wake.
 *
 * @retval  FSP_SUCCESS              CXPI woke up successfully and switched into normal mode.
 * @retval  FSP_ERR_ASSERTION        Pointer to CXPI control block is NULL
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval  FSP_ERR_INVALID_MODE     CXPI is not in Sleep mode to wakeup
 **********************************************************************************************************************/
fsp_err_t R_CXPI_Wake (cxpi_ctrl_t * const p_api_ctrl)                               /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    cxpi_instance_ctrl_t const * p_ctrl = (cxpi_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if CXPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ERROR_RETURN(CXPI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(1U == p_ctrl->p_reg->FLW1_b.CXMD, FSP_ERR_INVALID_MODE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    /* Request Wakeup or Clock on based on transfer mode and node selection */
    if ((CXPI_TRANSFER_MODE_NRZ == p_ctrl->p_cfg->transfer_mode) || (CXPI_NODE_MASTER == p_ctrl->p_cfg->node))
    {
        p_ctrl->p_reg->WUP_b.CLKON = 1U;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }
    else
    {
        p_ctrl->p_reg->WUP_b.WUPREQ = 1U;                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Wait for CXPI to wake up and switch to normal mode */
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg->FLW1_b.CXMD, 0x3U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Turn CXPI Master to Sleep Mode and stop Clock
 *
 * Implements @ref cxpi_api_t::sleep.
 *
 * @retval  FSP_SUCCESS              CXPI switched into Sleep mode successfully.
 * @retval  FSP_ERR_ASSERTION        Pointer to CXPI control block is NULL
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval  FSP_ERR_INVALID_MODE     Current Device is not Master or  Normal Mode
 **********************************************************************************************************************/
fsp_err_t R_CXPI_Sleep (cxpi_ctrl_t * const p_api_ctrl) /* PRQA S 1505 # Advisory R-8.7 */
{
    /* Sleep Frame Data */
    static uint16_t sleep_frame[4] = {0x0U, 0xFFFFU, 0xFFFFU, 0xFFFFU};

    cxpi_instance_ctrl_t * p_ctrl = (cxpi_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if CXPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ERROR_RETURN(CXPI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(3U == p_ctrl->p_reg->FLW1_b.CXMD, FSP_ERR_INVALID_MODE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_ERROR_RETURN(CXPI_NODE_MASTER == p_ctrl->p_cfg->node, FSP_ERR_INVALID_MODE);
#endif

    /* Prepare PID and Data Sleep Frame Transmission */
    p_ctrl->last_pid  = r_cxpi_id_with_even_parity(CXPI_PID_SLEEP_FRAME);
    p_ctrl->p_tx_buff = (uint8_t *) sleep_frame;

    /* Frame Information for Sleep Frame: DLC1=8, DLC2=0, Counter=0, Sleep Enable=1, Wakeup Enable=0 */
    p_ctrl->frame_inf.frame_info_b.dlc1          = 8U;
    p_ctrl->frame_inf.frame_info_b.dlc2          = 0U;
    p_ctrl->frame_inf.frame_info_b.counter       = 0U;
    p_ctrl->frame_inf.frame_info_b.sleep_enable  = 1U;
    p_ctrl->frame_inf.frame_info_b.wakeup_enable = 0U;

    /* Update Frame Information and PID Register */
    p_ctrl->p_reg->SFRI = p_ctrl->frame_inf.frame_info_u16; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->p_reg->SPID = p_ctrl->last_pid;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_ctrl->remain = 8U;

    /* Update Frame Data register */
    r_cxpi_transmission(p_ctrl, p_ctrl->remain);

    /* Request Sleep Frame Transmission */
    p_ctrl->p_reg->SND |= R_CXP10_SND_SFRREQ_Msk;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait for IFS to elapse */
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg->FLW1_b.CXST, 0x2U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Stop CXPI Clock */
    p_ctrl->p_reg->WUP_b.CLKOFF = 1U;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait for CXPI to enter Sleep mode */
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg->FLW1_b.CXMD, 0x1U); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Begins CXPI frame transmission/reception.
 *
 * Implements @ref cxpi_api_t::write.
 *
 * @retval  FSP_SUCCESS              Start writing frame successfully.
 * @retval  FSP_ERR_ASSERTION        Pointer to CXPI control block, transfer param or transmit buffer is NULL
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval  FSP_ERR_NOT_ENABLED      Auto Response is not enabled
 * @retval  FSP_ERR_INVALID_MODE     CXPI is not in normal mode, or Master Polling when transmit PTYPE
 * @retval  FSP_ERR_IN_USE           A transmission is currently in progress. Call R_CXPI_CommunicationAbort to cancel it if desired, or wait for the current transfer operation to complete before starting a new one.
 **********************************************************************************************************************/
fsp_err_t R_CXPI_Write (cxpi_ctrl_t * const p_api_ctrl, const cxpi_transfer_params_t * const p_transfer_params) /* PRQA S 1505 # Advisory R-8.7 */
{
    cxpi_instance_ctrl_t * p_ctrl = (cxpi_instance_ctrl_t *) p_api_ctrl;                                        /* PRQA S 0316 # Advisory R-11.5 */

#if CXPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(NULL != p_transfer_params);
    FSP_ASSERT(NULL != p_transfer_params->p_tx_buff);
    FSP_ERROR_RETURN(CXPI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(3U == p_ctrl->p_reg->FLW1_b.CXMD, FSP_ERR_INVALID_MODE);            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    FSP_ERROR_RETURN((CXPI_TRANSFER_AUTO_RESPONSE != p_transfer_params->transfer_dir) || /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                     (1U == p_ctrl->p_reg->MODE_b.ARESEN),
                     FSP_ERR_NOT_ENABLED);
    FSP_ERROR_RETURN((CXPI_TRANSFER_TX_PTYPE != p_transfer_params->transfer_dir) ||
                     ((CXPI_ACCESS_METHOD_POLLING == p_ctrl->p_cfg->access_method) &&
                      (CXPI_NODE_MASTER == p_ctrl->p_cfg->node)),
                     FSP_ERR_INVALID_MODE);

    /* If tx buffer is still set, then a transmit is already in progress and we don't want to overwrite the buffer pointer */
    FSP_ERROR_RETURN(NULL == p_ctrl->p_tx_buff, FSP_ERR_IN_USE);
#endif

    cxpi_extended_cfg_t const * const p_extend = (cxpi_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t snd = p_ctrl->p_reg->SND;                                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_ctrl->last_pid = r_cxpi_id_with_even_parity(p_transfer_params->id);

    if (CXPI_TRANSFER_PID_TX_RESPONSE_RX == p_transfer_params->transfer_dir)
    {
        /* PID transmit using ID in p_transfer_params */
        p_ctrl->remain      = 0U;
        p_ctrl->p_reg->SPID = p_ctrl->last_pid; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        snd                |= R_CXP10_SND_SIDREQ_Msk;

        /* Check if custom retransmission is used */
        if (1U == p_extend->retransmission_cfg.custom_retransmission)
        {
            /* Configure setting number for retransmission */
            snd |= ((uint32_t) (p_extend->retransmission_cfg.retransmission_set) << R_CXP10_SND_REPSEL_Pos);
        }
    }
    else if (CXPI_TRANSFER_PID_TX_RESPONSE_TX == p_transfer_params->transfer_dir)
    {
        p_ctrl->p_tx_buff = p_transfer_params->p_tx_buff;

        /* Response Transmission need to define frame information data */
        p_ctrl->p_reg->SPID = p_ctrl->last_pid;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ctrl->frame_inf   = p_transfer_params->frame_inf;
        p_ctrl->p_reg->SFRI = p_ctrl->frame_inf.frame_info_u16; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        if (CXPI_MAX_DLC1 == p_transfer_params->frame_inf.frame_info_b.dlc1)
        {
            p_ctrl->remain = p_transfer_params->frame_inf.frame_info_b.dlc2;
            r_cxpi_transmission(p_ctrl, CXPI_MAX_DLC1 + 1U);
        }
        else
        {
            p_ctrl->remain = p_transfer_params->frame_inf.frame_info_b.dlc1;
            r_cxpi_transmission(p_ctrl, p_ctrl->remain);
        }

        snd |= R_CXP10_SND_SFRREQ_Msk;

        /* Check if custom retransmission is used */
        if (1U == p_extend->retransmission_cfg.custom_retransmission)
        {
            /* Configure setting number for retransmission */
            snd |= ((uint32_t) (p_extend->retransmission_cfg.retransmission_set) << R_CXP10_SND_REPSEL_Pos);
        }
    }
    else if (CXPI_TRANSFER_PID_RX_RESPONSE_TX == p_transfer_params->transfer_dir)
    {
        p_ctrl->p_tx_buff = p_transfer_params->p_tx_buff;

        /* Response TX should be called after receiving the PID. Frame Information and Transmit Data is updated*/
        p_ctrl->frame_inf   = p_transfer_params->frame_inf;
        p_ctrl->p_reg->SFRI = p_ctrl->frame_inf.frame_info_u16; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (0x0FU == p_transfer_params->frame_inf.frame_info_b.dlc1)
        {
            p_ctrl->remain = p_transfer_params->frame_inf.frame_info_b.dlc2;
            r_cxpi_transmission(p_ctrl, CXPI_MAX_DLC1 + 1U);
        }
        else
        {
            p_ctrl->remain = p_transfer_params->frame_inf.frame_info_b.dlc1;
            r_cxpi_transmission(p_ctrl, p_ctrl->remain);
        }

        snd |= R_CXP10_SND_SRSREQ_Msk;
    }
    else if (CXPI_TRANSFER_PID_RX_RESPONSE_RX == p_transfer_params->transfer_dir)
    {
        /*  Call after PID reception interrupt completion is generated, and data is updated in interrupt */
        p_ctrl->remain = 0U;
    }
    else if (CXPI_TRANSFER_AUTO_RESPONSE == p_transfer_params->transfer_dir)
    {
        p_ctrl->p_tx_buff = p_transfer_params->p_tx_buff;

        /*  Update automatic response ID, frame info, buffer. */
        p_ctrl->p_reg->ARPID = p_ctrl->last_pid;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ctrl->frame_inf    = p_transfer_params->frame_inf;
        p_ctrl->remain       = p_transfer_params->frame_inf.frame_info_b.dlc1;
        p_ctrl->p_reg->ARFRI = p_ctrl->frame_inf.frame_info_u16; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        r_cxpi_auto_response_init(p_ctrl);
    }
    else if (CXPI_TRANSFER_TX_PTYPE == p_transfer_params->transfer_dir)
    {
        /*  Start PTYPE transmission in Master Polling Mode. */
        snd |= R_CXP10_SND_SPTREQ_Msk;
    }
    else
    {
        /* Do nothing */
    }

    p_ctrl->p_reg->SND = snd;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Prepare buffer for CXPI frame reception.
 *
 * Implements @ref cxpi_api_t::read.
 *
 * @retval  FSP_SUCCESS              Buffer prepared successfully for reception
 * @retval  FSP_ERR_ASSERTION        Pointer to CXPI control block, transfer param or receive buffer is NULL
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened
 * @retval  FSP_ERR_INVALID_MODE     CXPI is not in normal mode
 * @retval  FSP_ERR_IN_USE           A reception is currently in progress. Call R_CXPI_CommunicationAbort to cancel it if desired, or wait for the current communicate operation to complete before starting a new one
 **********************************************************************************************************************/
fsp_err_t R_CXPI_Read (cxpi_ctrl_t * const p_api_ctrl, const cxpi_transfer_params_t * const p_transfer_params) /* PRQA S 1505 # Advisory R-8.7 */
{
    cxpi_instance_ctrl_t * p_ctrl = (cxpi_instance_ctrl_t *) p_api_ctrl;                                       /* PRQA S 0316 # Advisory R-11.5 */

#if CXPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(NULL != p_transfer_params);
    FSP_ASSERT(NULL != p_transfer_params->p_rx_buff);
    FSP_ERROR_RETURN(CXPI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(3U == p_ctrl->p_reg->FLW1_b.CXMD, FSP_ERR_INVALID_MODE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* If rx buffer is still set, then a reception is already in progress and we don't want to overwrite the buffer pointer */
    FSP_ERROR_RETURN(NULL == p_ctrl->p_rx_buff, FSP_ERR_IN_USE);
#endif

    /* Set buffer for reception */
    p_ctrl->p_rx_buff = p_transfer_params->p_rx_buff;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Cancels in progress information frame read or write, or start frame read or write. Reception may continue for one
 * more frame when this function is called
 *
 * Implements @ref cxpi_api_t::communicationAbort.
 *
 * @retval  FSP_SUCCESS              Data transfer aborted successfully or no transfer was in progress.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval  FSP_ERR_ASSERTION        Pointer to CXPI control block is NULL.
 **********************************************************************************************************************/
fsp_err_t R_CXPI_CommunicationAbort (cxpi_ctrl_t * const p_api_ctrl)     /* PRQA S 1505 # Advisory R-8.7 */
{
    cxpi_instance_ctrl_t * p_ctrl = (cxpi_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if (CXPI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl);
    FSP_ERROR_RETURN(CXPI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Cancel information frame or start frame write */
    p_ctrl->remain = 0U;

    /* Cancel Transmission by Simple Reset */
    p_ctrl->p_reg->WUP_b.STCLR = 0U;   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reset information buffer pointer */
    p_ctrl->p_rx_buff = NULL;
    p_ctrl->p_tx_buff = NULL;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback and has option of providing memory for callback structure.
 *
 * Implements @ref cxpi_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            Pointer to CXPI control block or callback is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_CXPI_CallbackSet (cxpi_ctrl_t * const          p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                              void (                     * p_callback)(cxpi_callback_args_t * p_args),
                              void const * const           p_context,
                              cxpi_callback_args_t * const p_callback_memory)
{
    cxpi_instance_ctrl_t * p_ctrl = (cxpi_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if (CXPI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(CXPI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Update Received ID Table
 *
 * @retval  FSP_SUCCESS              PID Table is updated successfully.
 * @retval  FSP_ERR_ASSERTION        Pointer to CXPI control block is NULL
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 *
 * @return                                 See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                          possible return codes.
 **********************************************************************************************************************/
fsp_err_t R_CXPI_UpdateIDTable (cxpi_ctrl_t * const p_api_ctrl, cxpi_rxid_t * p_id_table) /* PRQA S 1503, 3673 # DP_MSR_R-2.1_UC1, Advisory R-8.13 */
{
    cxpi_instance_ctrl_t const * p_ctrl = (cxpi_instance_ctrl_t const *) p_api_ctrl;      /* PRQA S 0316 # Advisory R-11.5 */

#if CXPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ERROR_RETURN(CXPI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    r_cxpi_update_pid_table(p_ctrl, p_id_table);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Cancel retransmission
 *
 * @retval  FSP_SUCCESS              Retransmission cancelled successfully.
 * @retval  FSP_ERR_ASSERTION        Pointer to CXPI control block is NULL
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened
 * @retval  FSP_ERR_INVALID_MODE     Retransmission is not set
 * @return                           See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                   possible return codes
 **********************************************************************************************************************/
fsp_err_t R_CXPI_RetransmissionCancel (cxpi_ctrl_t * const p_api_ctrl)               /* PRQA S 3673, 1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    cxpi_instance_ctrl_t const * p_ctrl = (cxpi_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if CXPI_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_ctrl);
    FSP_ERROR_RETURN(CXPI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((0U != p_ctrl->p_reg->REP) || (0U == p_ctrl->p_reg->MODE_b.REPOP), FSP_ERR_INVALID_MODE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

    /* Retransmission is not judged (unlimited number of retransmissions) */
    if (0U == p_ctrl->p_reg->MODE_b.REPOP)                                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_ctrl->p_reg->SND_b.SFRREQ = 0U;                                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ctrl->p_reg->SND_b.SIDREQ = 0U;                                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Retransmission is judged (the number of retransmissions is set by the CXP1nREP register) */
    else
    {
        p_ctrl->p_reg->FLG2 = 0U;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes the CXPI driver.
 *
 * Implements @ref cxpi_api_t::close.
 *
 *
 * @retval  FSP_SUCCESS              Channel successfully closed.
 * @retval  FSP_ERR_ASSERTION        Pointer to CXPI control block is NULL.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 *
 * @return                           See @ref RENESAS_ERROR_CODES or functions called by this function for other possible
 *                                   return codes.
 **********************************************************************************************************************/
fsp_err_t R_CXPI_Close (cxpi_ctrl_t * const p_api_ctrl)                  /* PRQA S 1505 # Advisory R-8.7 */
{
    cxpi_instance_ctrl_t * p_ctrl = (cxpi_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if (CXPI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_ctrl->p_cfg->p_extend);
    FSP_ERROR_RETURN(CXPI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    R_BSP_IrqDisable(p_ctrl->p_cfg->txi_irq);
    R_BSP_IrqDisable(p_ctrl->p_cfg->rxi_irq);
    R_BSP_IrqDisable(p_ctrl->p_cfg->eri_irq);

    /* Force Reset */
    p_ctrl->p_reg->MODE_b.EN = 0U;     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup CXPI)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the CXPI common
 *
 * @param[in]  p_ctrl                    Pointer to driver control block
 **********************************************************************************************************************/
static void r_cxpi_hw_configure (cxpi_instance_ctrl_t const * const p_ctrl)
{
    cxpi_cfg_t const                * p_cfg    = p_ctrl->p_cfg;
    cxpi_extended_cfg_t const * const p_extend = (cxpi_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t mode = 0U;

    /* Configure CXPI Operating mode */
    mode = ((uint32_t) p_extend->auto_response << 10U) |
           ((uint32_t) p_extend->retransmission_cfg.custom_retransmission << 9U) |
           ((uint32_t) p_cfg->access_method << 8U) | ((uint32_t) p_cfg->node << 3U) |
           ((uint32_t) p_cfg->transfer_mode << 1U) | R_CXP10_MODE_EN_Msk;
    p_ctrl->p_reg->MODE = mode;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Baud Rate Setting*/
    p_ctrl->p_reg->BRT = (uint32_t) (p_extend->p_baudrate_cfg->baud_u32); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* PWM Width Configuration in CXPI PWM mode */
    if (CXPI_TRANSFER_MODE_PWM == p_cfg->transfer_mode)
    {
        p_ctrl->p_reg->V1LW = p_extend->p_pwm_value->logic_value_1;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ctrl->p_reg->V0LW = p_extend->p_pwm_value->logic_value_0;                                        /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ctrl->p_reg->SAMP = p_extend->p_pwm_value->sampling_u.sampling_u32;                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ctrl->p_reg->FIL  = p_extend->p_pwm_value->noise_filter;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Inter-frame Space Width */
    p_ctrl->p_reg->FRMW = p_extend->inter_frame_cfg.inter_frame_u32;                                       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if (1U == p_extend->retransmission_cfg.custom_retransmission)
    {
        p_ctrl->p_reg->REP = p_extend->retransmission_cfg.retransmission_count_u.retransmission_count_u32; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Config Wakeup Pulse and Sleep transition time for Slave mode*/
    if (CXPI_NODE_MASTER != p_cfg->node)
    {
        p_ctrl->p_reg->WU  = p_extend->state_cfg.wakeup_pulse_u.wakeup_pulse_u32; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ctrl->p_reg->SLP = p_extend->state_cfg.sleep_transition_time;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    p_ctrl->p_reg->IMSK = p_extend->int_mask;                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    r_cxpi_update_pid_table(p_ctrl, p_extend->p_id_list);
}

/*******************************************************************************************************************//**
 * Update Received ID Table
 *
 * @param[in]  p_ctrl       Pointer to driver control block
 * @param[in]  p_id_table   Updated ID Table
 **********************************************************************************************************************/
static void r_cxpi_update_pid_table (cxpi_instance_ctrl_t const * const p_ctrl, cxpi_rxid_t const * p_id_table)
{
    /* ID filter in Range */
    for (uint32_t range_idx = 0U; range_idx < 4U; range_idx++)
    {
        p_ctrl->p_reg->RPIDF2[range_idx] = ((uint32_t) p_id_table->id[range_idx] & CXPI_PID_RESERVED_FUTURE) | /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
                                           (((uint32_t) p_id_table->id_range[range_idx] & CXPI_PID_RESERVED_FUTURE) <<
                                            8U);
    }

    /* Specific ID */
    for (uint32_t spec_idx = 0U; spec_idx < 12U; spec_idx++)
    {
        p_ctrl->p_reg->RPIDF1[spec_idx] = (uint32_t) p_id_table->id[spec_idx + 4U] & CXPI_PID_RESERVED_FUTURE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    p_ctrl->p_reg->ARPID = (uint32_t) p_id_table->auto_id & CXPI_PID_RESERVED_FUTURE;                          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
}

/*******************************************************************************************************************//**
 * Move data to CXPI auto response buffer.
 *
 * @param[in]  p_ctrl       Pointer to driver control block
 **********************************************************************************************************************/
static void r_cxpi_auto_response_init (cxpi_instance_ctrl_t * const p_ctrl)
{
    uint8_t             data_length   = p_ctrl->remain;
    uint16_t volatile * p_tx_data_reg = (uint16_t volatile *) (&p_ctrl->p_reg->ARDATA[0]); /* PRQA S 0310, 0662 # DP_MSR_R-11.3_UC1, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint8_t             tx_idx        = 0U;
    uint16_t            tmp_tx_data;

    /* using normal frame or the last transfer of long frame */
    while (tx_idx < data_length)
    {
        if (1U == p_ctrl->remain)
        {
            p_tx_data_reg[tx_idx] = *p_ctrl->p_tx_buff;
            tx_idx               += 1U;
            p_ctrl->remain       -= 1U;
            p_ctrl->p_tx_buff     = &p_ctrl->p_tx_buff[1];
        }
        else
        {
            (void) memcpy(&tmp_tx_data, p_ctrl->p_tx_buff, 2U); /* PRQA S 1495 # DP_MSR_R-21.15_UC1 */
            p_tx_data_reg[tx_idx] = tmp_tx_data;
            tx_idx               += 2U;
            p_ctrl->remain       -= 2U;
            p_ctrl->p_tx_buff     = &p_ctrl->p_tx_buff[2];
        }
    }
}

/*******************************************************************************************************************//**
 * Move data to CXPI buffer.
 *
 * @param[in]  p_ctrl       Pointer to driver control block
 * @param[in]  data_length       Data Transmission length
 **********************************************************************************************************************/
static void r_cxpi_transmission (cxpi_instance_ctrl_t * const p_ctrl, uint8_t data_length)
{
    uint16_t volatile * p_tx_data_reg = (uint16_t volatile *) (&p_ctrl->p_reg->SDATA[0]); /* PRQA S 0310, 0662 # DP_MSR_R-11.3_UC1, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint8_t             tx_idx        = 0U;
    uint8_t             tx_length     = data_length;
    uint16_t            tmp_tx_data;

    if (CXPI_MAX_DLC1 == p_ctrl->p_reg->SFRI_b.SDLC1) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        if ((0U == (p_ctrl->long_frame_cnt % 2U)) && (0U < p_ctrl->long_frame_cnt))
        {
            /* Update data buffer SDATA05 -> SDATA08 when transfer even frame in long frame */
            p_tx_data_reg = (uint16_t volatile *) (&p_ctrl->p_reg->SDATA[4]); /* PRQA S 0310, 0662 # DP_MSR_R-11.3_UC1, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        p_ctrl->long_frame_cnt += 1U;
        if (8U >= p_ctrl->remain)
        {
            /* Transmit the remaining bytes correctly*/
            tx_length              = p_ctrl->remain;
            p_ctrl->long_frame_cnt = 0U;
        }
    }

    /* using normal frame or the last transfer of long frame */
    while (tx_idx < tx_length)
    {
        if (1U == p_ctrl->remain)
        {
            p_tx_data_reg[tx_idx] = *p_ctrl->p_tx_buff;
            tx_idx               += 1U;
            p_ctrl->remain       -= 1U;
            p_ctrl->p_tx_buff     = &p_ctrl->p_tx_buff[1];
        }
        else
        {
            (void) memcpy(&tmp_tx_data, p_ctrl->p_tx_buff, 2U); /* PRQA S 1495 # DP_MSR_R-21.15_UC1 */
            p_tx_data_reg[tx_idx] = tmp_tx_data;
            tx_idx               += 2U;
            p_ctrl->remain       -= 2U;
            p_ctrl->p_tx_buff     = &p_ctrl->p_tx_buff[2];
        }
    }
}

/*******************************************************************************************************************//**
 * Read Data buffer.
 *
 * @param[in]  p_ctrl            Pointer to driver control block
 * @param[in]  data_length       Data Reception length
 **********************************************************************************************************************/
static void r_cxpi_reception (cxpi_instance_ctrl_t * const p_ctrl, uint8_t data_length)
{
    uint16_t volatile const * p_rx_data_reg = (uint16_t volatile const *) (&p_ctrl->p_reg->RDATA[0]); /* PRQA S 0310, 0662 # DP_MSR_R-11.3_UC1, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint8_t  rx_idx = 0U;
    uint16_t tmp_rx_data;

    if (CXPI_MAX_DLC1 == p_ctrl->p_reg->RFRI_b.RDLC1)                                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        if (1U == (p_ctrl->rx_isr_cnt % 2U))
        {
            /* Read data buffer RDATA05 -> RDATA08 after odd frame received in long frame */
            p_rx_data_reg = (uint16_t volatile const *) (&p_ctrl->p_reg->RDATA[4]); /* PRQA S 0310, 0662 # DP_MSR_R-11.3_UC1, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        p_ctrl->rx_isr_cnt += 1U;
    }

    /* using normal frame or the last transfer of long frame */
    while (rx_idx < data_length)
    {
        if (NULL != p_ctrl->p_rx_buff)
        {
            if (1U == (data_length - rx_idx))
            {
                *p_ctrl->p_rx_buff = (uint8_t) p_rx_data_reg[rx_idx];
                rx_idx            += 1U;
                p_ctrl->p_rx_buff  = &p_ctrl->p_rx_buff[1];
                p_ctrl->remain    -= 1U;
            }
            else
            {
                tmp_rx_data = p_rx_data_reg[rx_idx];
                (void) memcpy(p_ctrl->p_rx_buff, &tmp_rx_data, 2U); /* PRQA S 1495 # DP_MSR_R-21.15_UC1 */
                rx_idx           += 2U;
                p_ctrl->p_rx_buff = &p_ctrl->p_rx_buff[2];
                p_ctrl->remain   -= 2U;
            }
        }
        else
        {
            rx_idx += 1U;
        }
    }
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to CXPI instance control block
 * @param[in]     event      Event code
 **********************************************************************************************************************/
static void r_cxpi_call_callback (cxpi_instance_ctrl_t const * p_ctrl, cxpi_event_t event)
{
    cxpi_callback_args_t args;

    /* Store callback arguments in memory provided by user if available.  This allows callback arguments to be
     * stored in non-secure memory so they can be accessed by a non-secure callback function. */
    cxpi_callback_args_t * p_args = p_ctrl->p_callback_memory;
    if (NULL == p_args)
    {
        /* Store on stack */
        p_args = &args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args;
    }

    p_args->channel   = p_ctrl->p_cfg->channel;
    p_args->event     = event;
    p_args->pid       = p_ctrl->last_pid;
    p_args->p_context = p_ctrl->p_context;
    p_args->crc       = p_ctrl->crc;

    if (NULL != p_ctrl->p_callback)
    {
        p_ctrl->p_callback(p_args);
    }

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * Calculate Parity for 7 Bit ID.
 *
 * @param[in]     frame_id     ID 7 bit from 0x00 to 0x7F
 **********************************************************************************************************************/
static uint8_t r_cxpi_id_with_even_parity (uint8_t frame_id)
{
    uint8_t parity = frame_id;
    uint8_t pid    = frame_id;
    parity ^= parity >> 4U;
    parity ^= parity >> 2U;
    parity ^= parity >> 1U;
    parity  = (uint8_t) ((~(uint32_t) parity) & 1U);
    pid    |= parity << 7U;

    return pid;
}

/*******************************************************************************************************************//**
 * Interrupt service routines
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * TXI interrupt processing for CXPI mode. The TXI interrupt fires after CXPI frame or header transmission completes successfully,
 *  and the next data can be written.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void cxpi_txi_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    cxpi_instance_ctrl_t * p_ctrl = (cxpi_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    cxpi_event_t           event  = CXPI_EVENT_NONE;

    if (0U != (p_ctrl->p_reg->INT & (uint32_t) CXPI_EVENT_PID_TX))                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_ctrl->p_reg->INT_b.SIDINT = 0U;                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        event = CXPI_EVENT_PID_TX;
        r_cxpi_call_callback(p_ctrl, event);
    }

    if (0U != (p_ctrl->p_reg->INT & (uint32_t) CXPI_EVENT_FRAME_TX)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_ctrl->p_reg->INT_b.SFRINT = 0U;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        if (p_ctrl->p_reg->ARPID == p_ctrl->last_pid)                /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            p_ctrl->crc = (uint16_t) p_ctrl->p_reg->ARCRC;           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            p_ctrl->crc = (uint16_t) p_ctrl->p_reg->SCRC;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        p_ctrl->p_tx_buff = NULL;
        event             = CXPI_EVENT_FRAME_TX;
        r_cxpi_call_callback(p_ctrl, event);
    }

    if (0U != (p_ctrl->p_reg->INT & (uint32_t) CXPI_EVENT_PTYPE_TX)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_ctrl->p_reg->INT_b.SPTINT = 0U;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        event = CXPI_EVENT_PTYPE_TX;
        r_cxpi_call_callback(p_ctrl, event);
    }

    if (0U != (p_ctrl->p_reg->INT & (uint32_t) CXPI_EVENT_REQUEST_TXDATA)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_ctrl->p_reg->INT_b.SFQINT = 0U;                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        r_cxpi_transmission(p_ctrl, 8U);
        event = CXPI_EVENT_REQUEST_TXDATA;
        r_cxpi_call_callback(p_ctrl, event);
    }

#if BSP_VLAB_HARDWARE_BASED_USED       /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    uint32_t merge_group = (uint32_t) g_irq_merge_table[irq].merge_group;
    while (0U != R_IMFU->IMFUL[merge_group].IMFULF)
    {
        ;
    }
#endif

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * RXI interrupt processing for CXPI mode. RXI interrupt fires when CXPI frame or header reception completes successfully.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void cxpi_rxi_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    cxpi_instance_ctrl_t * p_ctrl = (cxpi_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    cxpi_event_t           event  = CXPI_EVENT_NONE;

    if (0U != (p_ctrl->p_reg->INT & (uint32_t) CXPI_EVENT_PID_RX))                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_ctrl->p_reg->INT_b.RIDINT = 0U;                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ctrl->last_pid            = (uint8_t) p_ctrl->p_reg->RPID;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        event = CXPI_EVENT_PID_RX;
        r_cxpi_call_callback(p_ctrl, event);
    }

    if (0U != (p_ctrl->p_reg->INT & (uint32_t) CXPI_EVENT_FRAME_RX))       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_ctrl->p_reg->INT_b.RFRINT      = 0U;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ctrl->frame_inf.frame_info_u16 = (uint16_t) p_ctrl->p_reg->RFRI; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ctrl->crc = (uint16_t) p_ctrl->p_reg->RCRC;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (0U == p_ctrl->rx_isr_cnt)
        {
            p_ctrl->remain = p_ctrl->p_reg->RFRI_b.RDLC1;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        r_cxpi_reception(p_ctrl, p_ctrl->remain);
        p_ctrl->rx_isr_cnt = 0U;
        p_ctrl->p_rx_buff  = NULL;
        event              = CXPI_EVENT_FRAME_RX;
        r_cxpi_call_callback(p_ctrl, event);
    }

    if (0U != (p_ctrl->p_reg->INT & (uint32_t) CXPI_EVENT_REQUEST_RXDATA)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_ctrl->p_reg->INT_b.RFQINT      = 0U;                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ctrl->frame_inf.frame_info_u16 = (uint16_t) p_ctrl->p_reg->RFRI; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (0U == p_ctrl->rx_isr_cnt)
        {
            p_ctrl->remain = p_ctrl->p_reg->RFRI_b.RDLC2;                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        r_cxpi_reception(p_ctrl, 8U);
        event = CXPI_EVENT_REQUEST_RXDATA;
        r_cxpi_call_callback(p_ctrl, event);
    }

    if (0U != (p_ctrl->p_reg->INT & (uint32_t) CXPI_EVENT_PTYPE_RX)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_ctrl->p_reg->INT_b.RPTINT = 0U;                            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        event = CXPI_EVENT_PTYPE_RX;
        r_cxpi_call_callback(p_ctrl, event);
    }

    if (0U != (p_ctrl->p_reg->INT & (uint32_t) CXPI_EVENT_PTYPE_VALID)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_ctrl->p_reg->INT_b.REXINT = 0U;                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        event = CXPI_EVENT_PTYPE_VALID;
        r_cxpi_call_callback(p_ctrl, event);
    }

#if BSP_VLAB_HARDWARE_BASED_USED       /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    uint32_t merge_group = (uint32_t) g_irq_merge_table[irq].merge_group;
    while (0U != R_IMFU->IMFUL[merge_group].IMFULF)
    {
        ;
    }
#endif

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * ERI interrupt processing for CXPI mode. The ERI interrupt fires when an error or sleep transition event that
 * is detectable by the CXPI hardware occurs.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void cxpi_eri_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    cxpi_instance_ctrl_t * p_ctrl = (cxpi_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    cxpi_event_t           event  = CXPI_EVENT_NONE;
    cxpi_error_t           error  = CXPI_ERROR_NONE;

    if (0U != (p_ctrl->p_reg->INT & (uint32_t) CXPI_EVENT_ERROR_DETECT))               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_ctrl->p_reg->INT_b.ERRINT = 0U;                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_ctrl->p_reg->INT_b.SFRINT = 0U;                                              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

        if (1U == p_ctrl->p_reg->FLG1_b.FTERR)                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            /* Force Reset */
            error = CXPI_ERROR_FATAL;
            p_ctrl->p_reg->MODE_b.EN = 0U;                                             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if (1U == p_ctrl->p_reg->FLG1_b.STERR)                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            /* Simple Reset */
            error = CXPI_ERROR_STATE;
            p_ctrl->p_reg->WUP_b.STCLR = 1U;                                           /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else if (1U == p_ctrl->p_reg->FLG1_b.FAIL)                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            error               = CXPI_ERROR_FAILURE_MANAGEMENT;
            p_ctrl->p_reg->FLG1 = 0U;                                                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }
        else
        {
            uint32_t reg_err = p_ctrl->p_reg->ERR & CXPI_ERROR_MASK;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            error = (cxpi_error_t) reg_err;                                            /* PRQA S 4342 # Advisory R-10.5 */

            /* Clear error flags only, exclude error count */
            p_ctrl->p_reg->ERR &= ~CXPI_ERROR_MASK;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        /* Reset parameters for next transmission or reception */
        p_ctrl->remain         = 0U;
        p_ctrl->crc            = 0U;
        p_ctrl->long_frame_cnt = 0U;
        p_ctrl->rx_isr_cnt     = 0U;

        event = CXPI_EVENT_ERROR_DETECT;
    }
    else if (0U != (p_ctrl->p_reg->INT & (uint32_t) CXPI_EVENT_SLEEP_TRANSITION)) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        p_ctrl->p_reg->INT_b.SLPINT = 0U;                                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        event = CXPI_EVENT_SLEEP_TRANSITION;
    }
    else
    {
        // Do nothing
    }

    p_ctrl->error = error;

    if (CXPI_EVENT_NONE != event)
    {
        r_cxpi_call_callback(p_ctrl, event);
    }

#if BSP_VLAB_HARDWARE_BASED_USED       /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    uint32_t merge_group = (uint32_t) g_irq_merge_table[irq].merge_group;
    while (0U != R_IMFU->IMFUL[merge_group].IMFULF)
    {
        ;
    }
#endif
    FSP_CONTEXT_RESTORE
}
