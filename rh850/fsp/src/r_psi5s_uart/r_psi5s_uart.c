/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"                   /* PRQA S 0380 # Required R-1.1-C99 */
#include "r_psi5s_uart.h"
#include <string.h>

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define PSI5S_UART_MAX_READ_WRITE                (0xFFFFFFFFU)
#define PSI5S_UART_MAX_CLKDIV_SEL                (256U)
#define PSI5S_UART_MAX_BITSAMPLING               (15U)
#define PSI5S_UART_MIN_BITSAMPLING               (4U)
#define PSI5S_UART_MAX_BAUDRATE_PRESCALER        (127U)
#define PSI5S_UART_DATA_1_BYTES                  (1U)
#define PSI5S_RESET_MODE                         (1U)
#define PSI5S_RESET_VALUE                        (0U)
#define PSI5S_UART_MODE                          (0U)
#define PSI5S_UART_MAX_BAUD_RATE_ERROR_X_1000    (15000U)
#define PSI5S_UART_100_PERCENT_X_1000            (100000U)

/* Worst case ratio of ((cpu_clk / PCLK) / cycles_per_nop) * Max_frame = 1.5*234 approximately. */
#define PSI5S_UART_PERIPHERAL_REG_MAX_WAIT       (0x160U)
#define PSI5S_UART_OPEN                          (0x50534953U)

/* Gap between two UART channels in the same PSI5S group */
/* PRQA S 3472 # Advisory R-4.9 */
#define PSI5S_UART_HARDWARE_REGISTER_WAIT(reg, required_value, timeout) \
    while (0U != (timeout))                                             \
    {                                                                   \
        if ((required_value) == (reg))                                  \
        {                                                               \
            break;                                                      \
        }                                                               \
        (timeout)--;                                                    \
    }

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static fsp_err_t psi5s_uart_config_set(psi5s_uart_instance_ctrl_t const * const p_ctrl, uart_cfg_t const * const p_cfg);
static void      psi5s_uart_baud_set(psi5s_uart_instance_ctrl_t const * const p_ctrl,
                                     psi5s_uart_baud_setting_t const * const  p_baud_setting);
static void psi5s_uart_call_callback(psi5s_uart_instance_ctrl_t const * const p_ctrl,
                                     uint32_t                                 data,
                                     uart_event_t                             event);
static void psi5s_uart_error_operation(psi5s_uart_instance_ctrl_t * const p_ctrl, uint8_t data);

BSP_INTERRUPT_ATTRIBUTE void psi5s_uart_txi_isr(void); /* PRQA S 3449, 3451 # Required R-8.5, Required R-8.5 */
BSP_INTERRUPT_ATTRIBUTE void psi5s_uart_rxi_isr(void); /* PRQA S 3449, 3451 # Required R-8.5, Required R-8.5 */

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/
const uart_api_t g_uart_on_psi5s =                     /* PRQA S 1502 # Published object */
{
    .open               = R_PSI5S_UART_Open,           /* PRQA S 3635 # Advisory R-13.4 */
    .read               = R_PSI5S_UART_Read,           /* PRQA S 3635 # Advisory R-13.4 */
    .write              = R_PSI5S_UART_Write,          /* PRQA S 3635 # Advisory R-13.4 */
    .baudSet            = R_PSI5S_UART_BaudSet,        /* PRQA S 3635 # Advisory R-13.4 */
    .infoGet            = R_PSI5S_UART_InfoGet,        /* PRQA S 3635 # Advisory R-13.4 */
    .communicationAbort = R_PSI5S_UART_Abort,          /* PRQA S 3635 # Advisory R-13.4 */
    .callbackSet        = R_PSI5S_UART_CallbackSet,    /* PRQA S 3635 # Advisory R-13.4 */
    .close              = R_PSI5S_UART_Close,          /* PRQA S 3635 # Advisory R-13.4 */
    .readStop           = R_PSI5S_UART_ReadStop,       /* PRQA S 3635 # Advisory R-13.4 */
    .receiveSuspend     = R_PSI5S_UART_ReceiveSuspend, /* PRQA S 3635 # Advisory R-13.4 */
    .receiveResume      = R_PSI5S_UART_ReceiveResume,  /* PRQA S 3635 # Advisory R-13.4 */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup PSI5S_UART
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Configures the UART driver based on the input configurations.  If reception is enabled at compile time, reception is
 * enabled at the end of this function. Implements @ref uart_api_t::open
 *
 *
 * @retval  FSP_SUCCESS                    Channel opened successfully.
 * @retval  FSP_ERR_ASSERTION              Pointer to UART control block or configuration structure is NULL.
 * @retval  FSP_ERR_ALREADY_OPEN           Control block has already been opened or channel is being used by another
 *                                         instance. Call close() then open() to reconfigure.
 **********************************************************************************************************************/
fsp_err_t R_PSI5S_UART_Open (uart_ctrl_t * const p_api_ctrl, uart_cfg_t const * const p_cfg) /* PRQA S 1505, 3673 # Published API, Advisory R-8.13 */

{
    psi5s_uart_instance_ctrl_t * p_ctrl = (psi5s_uart_instance_ctrl_t *) p_api_ctrl;         /* PRQA S 0316 # Advisory R-11.5 */

#if (PSI5S_UART_CFG_PARAM_CHECKING_ENABLE)

    /* Check parameters. */
    FSP_ASSERT(p_ctrl != NULL);                                                                         /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_cfg != NULL);                                                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_cfg->p_callback != NULL);                                                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_cfg->p_extend != NULL);                                                                /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(((psi5s_uart_extended_cfg_t const *) p_cfg->p_extend)->p_baud_setting != NULL);          /* PRQA S 0316, 3432 # Advisory R-11.5, Advisory R-20.7 */
    FSP_ERROR_RETURN(PSI5S_UART_OPEN != p_ctrl->open, (FSP_ERR_ALREADY_OPEN));                          /* PRQA S 3432 # Advisory R-20.7 */
#endif

    psi5s_uart_extended_cfg_t const * p_extend = ((psi5s_uart_extended_cfg_t const *) p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    uint16_t timeout = PSI5S_UART_PERIPHERAL_REG_MAX_WAIT;

    /* Initialize control block */
    /* Set register call to PSI5_UART channel*/
#if (BSP_FEATURE_PSI5S_NUM_UNIT > 1U)
    static R_PSI5S0_Type * const gp_psi5s_uart_reg[BSP_FEATURE_PSI5S_NUM_UNIT] = {R_PSI5S0, R_PSI5S1}; /* PRQA S 0306 # Advisory R-11.4 */
    p_ctrl->p_reg = gp_psi5s_uart_reg[p_cfg->channel];
#else
    p_ctrl->p_reg = R_PSI5S0;
#endif
    p_ctrl->p_cfg             = p_cfg;
    p_ctrl->p_callback        = p_cfg->p_callback;
    p_ctrl->p_context         = p_cfg->p_context;
    p_ctrl->p_callback_memory = NULL;

    p_ctrl->data_bytes = PSI5S_UART_DATA_1_BYTES;

    if (((uint32_t) p_extend->operation_enable & (uint32_t) UART_DIR_TX) != 0U)
    {
        R_BSP_IrqDisable(p_cfg->txi_irq);
    }

    if (((uint32_t) p_extend->operation_enable & (uint32_t) UART_DIR_RX) != 0U)
    {
        R_BSP_IrqDisable(p_cfg->rxi_irq);
    }

    /* Software reset PSI5S */
    p_ctrl->p_reg->PUSWR = PSI5S_RESET_MODE;                                            /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    PSI5S_UART_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg->PUOS, PSI5S_RESET_VALUE, timeout); /* PRQA S 3469, 0662 # Advisory R-4.9, Advisory R-1.2 */
    FSP_ERROR_RETURN(0U != timeout, (FSP_ERR_TIMEOUT));                                 /* PRQA S 3432 # Advisory R-20.7 */

    fsp_err_t err = psi5s_uart_config_set(p_ctrl, p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, (err));                                        /* PRQA S 3432 # Advisory R-20.7 */

    p_ctrl->p_tx_src      = NULL;
    p_ctrl->tx_src_bytes  = 0U;
    p_ctrl->p_rx_dest     = NULL;
    p_ctrl->rx_dest_bytes = 0U;

    if (((uint32_t) p_extend->operation_enable & (uint32_t) UART_DIR_TX) != 0U)
    {
        R_BSP_IrqCfgEnable(p_ctrl->p_cfg->txi_irq, p_ctrl->p_cfg->txi_ipl, p_ctrl);
    }

    if (((uint32_t) p_extend->operation_enable & (uint32_t) UART_DIR_RX) != 0U)
    {
        R_BSP_IrqCfgEnable(p_ctrl->p_cfg->rxi_irq, p_ctrl->p_cfg->rxi_ipl, p_ctrl);
    }

    /* Check if interrupt select is selected*/
    p_ctrl->open = PSI5S_UART_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Provides the driver information, including the maximum number of bytes that can be received or transmitted at a time.
 * Implements @ref uart_api_t::infoGet
 *
 * @retval  FSP_SUCCESS                  Information stored in provided p_info.
 * @retval  FSP_ERR_ASSERTION            Pointer to UART control block is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_PSI5S_UART_InfoGet (uart_ctrl_t * const p_api_ctrl, uart_info_t * const p_info)            /* PRQA S 1505, 3673 # Published API, Advisory R-8.13 */

{
#if (PSI5S_UART_CFG_PARAM_CHECKING_ENABLE)
    psi5s_uart_instance_ctrl_t const * const p_ctrl = (psi5s_uart_instance_ctrl_t const *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(p_ctrl != NULL);                                                                        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_info != NULL);                                                                        /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PSI5S_UART_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                             /* PRQA S 3432 # Advisory R-20.7 */
#endif
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
    p_info->read_bytes_max  = PSI5S_UART_MAX_READ_WRITE;
    p_info->write_bytes_max = PSI5S_UART_MAX_READ_WRITE;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Aborts any in progress transfers. Disables interrupts, receiver, and transmitter.  Closes lower level transfer
 * drivers if used. Removes power. Implements @ref uart_api_t::close
 *
 * @retval  FSP_SUCCESS              Channel successfully closed.
 * @retval  FSP_ERR_ASSERTION        Pointer to UART control block is NULL.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_PSI5S_UART_Close (uart_ctrl_t * const p_api_ctrl)                                                   /* PRQA S 1505, 3673 # Published API, Advisory R-8.13 */

{
    psi5s_uart_instance_ctrl_t * p_ctrl = (psi5s_uart_instance_ctrl_t *) p_api_ctrl;                            /* PRQA S 0316 # Advisory R-11.5 */

#if (PSI5S_UART_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl != NULL);                                                                                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PSI5S_UART_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_ctrl->p_cfg != NULL);                                                                          /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_ctrl->p_cfg->p_extend != NULL);                                                                /* PRQA S 3432 # Advisory R-20.7 */
#endif

    psi5s_uart_extended_cfg_t const * p_extend = ((psi5s_uart_extended_cfg_t const *) p_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */

    uint16_t timeout = PSI5S_UART_PERIPHERAL_REG_MAX_WAIT;

    /* Software reset PSI5S */
    p_ctrl->p_reg->PUSWR = PSI5S_RESET_MODE;                                            /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    PSI5S_UART_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg->PUOS, PSI5S_RESET_VALUE, timeout); /* PRQA S 3469, 0662 # Advisory R-4.9, Advisory R-1.2 */
    FSP_ERROR_RETURN(0U != timeout, (FSP_ERR_TIMEOUT));                                 /* PRQA S 3432 # Advisory R-20.7 */

    if (((uint32_t) p_extend->operation_enable & (uint32_t) UART_DIR_TX) != 0U)
    {
        R_BSP_IrqDisable(p_ctrl->p_cfg->txi_irq);
    }

    if (((uint32_t) p_extend->operation_enable & (uint32_t) UART_DIR_RX) != 0U)
    {
        R_BSP_IrqDisable(p_ctrl->p_cfg->rxi_irq);
    }

    p_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the baud rate using the clock selected in Open. p_baud_setting is a pointer to a psi5s_uart_baud_setting_t structure.
 * Implements @ref uart_api_t::baudSet
 *
 * @warning This terminates any in-progress transmission.
 *
 * @retval  FSP_SUCCESS                  Baud rate was successfully changed.
 * @retval  FSP_ERR_ASSERTION            Pointer to UART control block is NULL or the UART is not configured to use the
 *                                       internal clock.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_PSI5S_UART_BaudSet (uart_ctrl_t * const p_api_ctrl, void const * const p_baud_setting)  /* PRQA S 1505, 3673 # Published API, Advisory R-8.13 */

{
    psi5s_uart_instance_ctrl_t const * p_ctrl = (psi5s_uart_instance_ctrl_t const *) p_api_ctrl;    /* PRQA S 0316 # Advisory R-11.5 */
    psi5s_uart_baud_setting_t const  * p_baud = (psi5s_uart_baud_setting_t const *) p_baud_setting; /* PRQA S 0316 # Advisory R-11.5 */

#if (PSI5S_UART_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl != NULL);                                                                     /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_baud != NULL);                                                                     /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PSI5S_UART_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                          /* PRQA S 3432 # Advisory R-20.7 */
#endif

    uint16_t timeout = PSI5S_UART_PERIPHERAL_REG_MAX_WAIT;

    /* Setting into configuration mode */
    p_ctrl->p_reg->PUOEB = 0x00U;                                                               /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    PSI5S_UART_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg->PUOS_b.ACSTS, PSI5S_RESET_VALUE, timeout); /* PRQA S 3469, 0662 # Advisory R-4.9, Advisory R-1.2 */
    FSP_ERROR_RETURN(0U != timeout, (FSP_ERR_TIMEOUT));                                         /* PRQA S 3432 # Advisory R-20.7 */

    psi5s_uart_baud_set(p_ctrl, p_baud);

    p_ctrl->p_reg->PUOEB = (uint32_t) R_PSI5S0_PUOEB_OPEN_Msk;                                  /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    timeout              = PSI5S_UART_PERIPHERAL_REG_MAX_WAIT;
    PSI5S_UART_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg->PUOS_b.MSTS, PSI5S_UART_MODE, timeout);    /* PRQA S 3469, 0662 # Advisory R-4.9, Advisory R-1.2 */
    FSP_ERROR_RETURN(0U != timeout, (FSP_ERR_TIMEOUT));                                         /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Calculates baud rate register settings. Evaluates and determines the best possible settings set to the baud rate
 * related registers.
 *
 * @param[in]  p_api_ctrl                Pointer to UART specific configuration structure
 * @param[in]  baudrate                  Baud rate [bps]. For example, 19200, 57600, 115200, etc.
 * @param[in]  baud_rate_error_x_1000    Max baud rate error. At most &lt;baud_rate_percent_error&gt; x 1000 required
 *                                       for module to function. Absolute max baud_rate_error is 15000 (15%).
 * @param[out] p_baud_setting            Baud setting information stored here if successful.
 *
 * @retval     FSP_SUCCESS               Baud rate is set successfully.
 * @retval     FSP_ERR_ASSERTION         Null pointer.
 * @retval     FSP_ERR_INVALID_ARGUMENT  Baud rate is '0', error in calculated baud rate is larger than requested
 *                                       max error, or requested max error in baud rate is larger than 15%.
 **********************************************************************************************************************/
fsp_err_t R_PSI5S_UART_BaudCalculate (uart_ctrl_t const * const         p_api_ctrl,     /* PRQA S 1503 # Required R-2.1 */
                                      uint32_t                          baudrate,
                                      uint32_t                          baud_rate_error_x_1000,
                                      psi5s_uart_baud_setting_t * const p_baud_setting) /* PRQA S 1505, 3673 # Published API, Advisory R-8.13 */
{
    /* Initialization for UART configuration parameters for baud rate calculation. */
    uint32_t divisor       = 0U;
    uint32_t err_divisor   = 0U;
    int32_t  hit_bit_err   = (int32_t) PSI5S_UART_100_PERCENT_X_1000;
    int32_t  bit_err       = (int32_t) PSI5S_UART_100_PERCENT_X_1000;
    uint32_t bit_divide    = 0U;
    uint8_t  bit_samp      = 0U;
    uint8_t  bit_prescaler = 0U;
    uint8_t  flag_check    = 0U;

    /* Determine the UART clock frequency based on the channel number */
    uint32_t freq_hz = PSI5S_UART_CFG_CLOCK;
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
#if (PSI5S_UART_CFG_PARAM_CHECKING_ENABLE)                                                                         /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_baud_setting != NULL);                                                                            /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PSI5S_UART_MAX_BAUD_RATE_ERROR_X_1000 >= baud_rate_error_x_1000, (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN((0U != baudrate), (FSP_ERR_INVALID_ARGUMENT));                                                /* PRQA S 3432 # Advisory R-20.7 */
    uint32_t scale_max = (PSI5S_UART_MAX_BITSAMPLING + 1U) * PSI5S_UART_MAX_CLKDIV_SEL *
                         (PSI5S_UART_MAX_BAUDRATE_PRESCALER + 1U);
    uint32_t baurate_min = PSI5S_UART_CFG_CLOCK / scale_max;
    FSP_ERROR_RETURN(baudrate >= baurate_min, (FSP_ERR_INVALID_ARGUMENT));                                         /* PRQA S 3432 # Advisory R-20.7 */
#endif
    for (bit_divide = 0U;
         ((uint32_t) bit_divide < (uint32_t) PSI5S_UART_MAX_CLKDIV_SEL) && (0U == flag_check);
         bit_divide++)
    {
        for (bit_samp = PSI5S_UART_MIN_BITSAMPLING;
             (bit_samp <= PSI5S_UART_MAX_BITSAMPLING) && (0U == flag_check);
             bit_samp++)
        {
            divisor       = ((uint32_t) bit_divide + 1U) * ((uint32_t) bit_samp + 1U) * baudrate;
            bit_prescaler = (uint8_t) ((freq_hz / divisor) - 1U);
            if (bit_prescaler > PSI5S_UART_MAX_BAUDRATE_PRESCALER)
            {
                continue;
            }

            err_divisor = divisor * ((uint32_t) bit_prescaler + 1U);

            if ((freq_hz % err_divisor) > (err_divisor / 2U))
            {
                err_divisor = err_divisor + 1U;
            }

            bit_err = (int32_t) (((((int64_t) freq_hz) * (int64_t) PSI5S_UART_100_PERCENT_X_1000) /
                                  (int64_t) err_divisor) - (int64_t) PSI5S_UART_100_PERCENT_X_1000);
            if (bit_err < 0)
            {
                bit_err = -bit_err;
            }

            if (bit_err <= hit_bit_err)
            {
                hit_bit_err = bit_err;
                if (hit_bit_err <= (int32_t) baud_rate_error_x_1000)
                {
                    flag_check = 1U;
                    p_baud_setting->bit_sampling = ((uint8_t) bit_samp) & 0x0FU;
                    p_baud_setting->divider      = (uint8_t) (((uint32_t) bit_divide) & 0x000000FFU);
                    p_baud_setting->prescaler    = ((uint16_t) bit_prescaler) & 0x007FU;
                }
            }
        }
    }

    FSP_ERROR_RETURN((hit_bit_err <= (int32_t) baud_rate_error_x_1000), (FSP_ERR_INVALID_ARGUMENT)); /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Receives user specified number of bytes into destination buffer pointer. Implements @ref uart_api_t::read
 *
 * @retval  FSP_SUCCESS                  Data reception successfully ends.
 * @retval  FSP_ERR_ASSERTION            Pointer to UART control block is NULL.
 *                                       Number of transfers outside the max or min boundary when transfer instance used.
 * @retval  FSP_ERR_INVALID_ARGUMENT     Destination address or data size is not valid for 9-bit mode.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval  FSP_ERR_IN_USE               A previous read operation is still in progress.
 * @retval  FSP_ERR_UNSUPPORTED          p_extend->operation_enable is set to 0.
 **********************************************************************************************************************/
fsp_err_t R_PSI5S_UART_Read (uart_ctrl_t * const p_api_ctrl, uint8_t * const p_dest, uint32_t const bytes) /* PRQA S 1505, 3673 # Published API, Advisory R-8.13 */

{
    psi5s_uart_instance_ctrl_t * p_ctrl = (psi5s_uart_instance_ctrl_t *) p_api_ctrl;                       /* PRQA S 0316 # Advisory R-11.5 */

    fsp_err_t err = FSP_SUCCESS;

#if (PSI5S_UART_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl != NULL);                                                                                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_dest != NULL);                                                                                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PSI5S_UART_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(0U == p_ctrl->rx_dest_bytes, (FSP_ERR_IN_USE));                                            /* PRQA S 3432 # Advisory R-20.7 */
#endif

    psi5s_uart_extended_cfg_t const * p_extend = ((psi5s_uart_extended_cfg_t const *) p_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */

    if (((uint32_t) p_extend->operation_enable & (uint32_t) UART_DIR_RX) != 0U)
    {
        p_ctrl->p_rx_dest     = p_dest;
        p_ctrl->rx_dest_bytes = bytes;
    }
    else
    {
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Transmits user specified number of bytes from the source buffer pointer. Implements @ref uart_api_t::write
 *
 * @retval  FSP_SUCCESS                  Data transmission finished successfully.
 * @retval  FSP_ERR_ASSERTION            Pointer to UART control block is NULL.
 *                                       Number of transfers outside the max or min boundary when transfer instance used.
 * @retval  FSP_ERR_INVALID_ARGUMENT     Source address or data size is not valid for 9-bit mode.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval  FSP_ERR_IN_USE               A UART transmission is in progress.
 * @retval  FSP_ERR_UNSUPPORTED          p_extend->operation_enable is set to 0.
 **********************************************************************************************************************/
fsp_err_t R_PSI5S_UART_Write (uart_ctrl_t * const p_api_ctrl, uint8_t const * const p_src, uint32_t const bytes) /* PRQA S 1505, 3673 # Published API, Advisory R-8.13 */

{
    psi5s_uart_instance_ctrl_t * p_ctrl = (psi5s_uart_instance_ctrl_t *) p_api_ctrl;                             /* PRQA S 0316 # Advisory R-11.5 */

    fsp_err_t err = FSP_SUCCESS;

#if (PSI5S_UART_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl != NULL);                                                                                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_src != NULL);                                                                                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(0U != bytes);                                                                                    /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PSI5S_UART_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(0U == p_ctrl->tx_src_bytes, (FSP_ERR_IN_USE));                                             /* PRQA S 3432 # Advisory R-20.7 */
#endif
    psi5s_uart_extended_cfg_t const * p_extend = ((psi5s_uart_extended_cfg_t const *) p_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
    uint16_t timeout = PSI5S_UART_PERIPHERAL_REG_MAX_WAIT;
    PSI5S_UART_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg->UCTM_b.UTTBBF, PSI5S_RESET_VALUE, timeout);                /* PRQA S 3469, 0662 # Advisory R-4.9, Advisory R-1.2 */
    FSP_ERROR_RETURN(0U != timeout, (FSP_ERR_IN_USE));                                                          /* PRQA S 3432 # Advisory R-20.7 */

    if (((uint32_t) p_extend->operation_enable & (uint32_t) UART_DIR_TX) != 0U)
    {
        p_ctrl->tx_src_bytes = bytes;
        p_ctrl->p_tx_src     = p_src;

        /* Transmiss 8 bit */
        p_ctrl->p_reg->UCTD = *(p_ctrl->p_tx_src);  /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */

        /* Increase pointer of source data to transmit next data */
        p_ctrl->tx_src_bytes -= p_ctrl->data_bytes;
        p_ctrl->p_tx_src     += p_ctrl->data_bytes; /* PRQA S 0488 # Advisory R-18.4 */
    }
    else
    {
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Updates the user callback and has option of providing memory for callback structure.
 * Implements uart_api_t::callbackSet
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_PSI5S_UART_CallbackSet (uart_ctrl_t * const          p_api_ctrl, /* PRQA S 1505, 3673 # Published API, Advisory R-8.13 */
                                    void (                     * p_callback)(uart_callback_args_t * p_args),
                                    void                       * p_context,
                                    uart_callback_args_t * const p_callback_memory)
{
    psi5s_uart_instance_ctrl_t * p_ctrl = (psi5s_uart_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if (PSI5S_UART_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl != NULL);                                                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_callback != NULL);                                                  /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PSI5S_UART_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));           /* PRQA S 3432 # Advisory R-20.7 */
#endif

    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Provides API to abort ongoing read. Reception is still enabled after abort(). Any characters received after abort()
 * and before the transfer is reset in the next call to read(), will arrive via the callback function with event
 * UART_EVENT_RX_CHAR.
 * Implements @ref uart_api_t::readStop
 *
 * @retval  FSP_SUCCESS                  UART transaction aborted successfully.
 * @retval  FSP_ERR_ASSERTION            Pointer to UART control block is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_PSI5S_UART_ReadStop (uart_ctrl_t * const p_api_ctrl, uint32_t * remaining_bytes) /* PRQA S 1505, 3673 # Published API, Advisory R-8.13 */

{
    psi5s_uart_instance_ctrl_t * p_ctrl = (psi5s_uart_instance_ctrl_t *) p_api_ctrl;         /* PRQA S 0316 # Advisory R-11.5 */

#if (PSI5S_UART_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl != NULL);                                                              /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(remaining_bytes != NULL);                                                     /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PSI5S_UART_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                   /* PRQA S 3432 # Advisory R-20.7 */
#endif

    *remaining_bytes      = p_ctrl->rx_dest_bytes;
    p_ctrl->rx_dest_bytes = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Provides API to abort ongoing transfer. Transmission is aborted after the current character is transmitted.
 * Reception is still enabled after abort(). Any characters received after abort() and before the transfer
 * is reset in the next call to read(), will arrive via the callback function with event UART_EVENT_RX_CHAR.
 * Implements @ref uart_api_t::communicationAbort
 *
 * @retval  FSP_SUCCESS                  UART transaction aborted successfully.
 * @retval  FSP_ERR_ASSERTION            Pointer to UART control block is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval  FSP_ERR_UNSUPPORTED          The requested Abort direction is unsupported.
 **********************************************************************************************************************/

fsp_err_t R_PSI5S_UART_Abort (uart_ctrl_t * const p_api_ctrl, uart_dir_t communication_to_abort)                /* PRQA S 1505, 3673 # Published API, Advisory R-8.13 */

{
    psi5s_uart_instance_ctrl_t * p_ctrl = (psi5s_uart_instance_ctrl_t *) p_api_ctrl;                            /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t err = FSP_ERR_UNSUPPORTED;

#if (PSI5S_UART_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl != NULL);                                                                                 /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ERROR_RETURN(PSI5S_UART_OPEN == p_ctrl->open, (FSP_ERR_NOT_OPEN));                                      /* PRQA S 3432 # Advisory R-20.7 */
#endif

    psi5s_uart_extended_cfg_t const * p_extend = ((psi5s_uart_extended_cfg_t const *) p_ctrl->p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */

    if (((uint32_t) p_extend->operation_enable & (uint32_t) UART_DIR_TX) != 0U)
    {
        if (((uint32_t) communication_to_abort & (uint32_t) UART_DIR_TX) != 0U)
        {
            err = FSP_SUCCESS;
            p_ctrl->tx_src_bytes = 0U;
        }
    }

    if (((uint32_t) p_extend->operation_enable & (uint32_t) UART_DIR_RX) != 0U)
    {
        if (((uint32_t) communication_to_abort & (uint32_t) UART_DIR_RX) != 0U)
        {
            err = FSP_SUCCESS;
            p_ctrl->rx_dest_bytes = 0U;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * Suspend Reception
 *
 * @retval     FSP_ERR_UNSUPPORTED       Functionality not supported by this driver instance
 **********************************************************************************************************************/
fsp_err_t R_PSI5S_UART_ReceiveSuspend (uart_ctrl_t * const p_api_ctrl) /* PRQA S 1505, 3673 # Published API, Advisory R-8.13 */

{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Resume Reception
 *
 * @retval     FSP_ERR_UNSUPPORTED       Functionality not supported by this driver instance
 **********************************************************************************************************************/
fsp_err_t R_PSI5S_UART_ReceiveResume (uart_ctrl_t * const p_api_ctrl) /* PRQA S 1505, 3673 # Published API, Advisory R-8.13 */

{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup PSI5S_UART)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to UART instance control block
 * @param[in]     data       See uart_callback_args_t in r_uart_api.h
 * @param[in]     event      Event code
 **********************************************************************************************************************/
static void psi5s_uart_call_callback (psi5s_uart_instance_ctrl_t const * const p_ctrl, uint32_t data,
                                      uart_event_t event)
{
    uart_callback_args_t args;

    uart_callback_args_t * p_args = p_ctrl->p_callback_memory;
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
    p_args->data      = data;
    p_args->event     = event;
    p_args->p_context = p_ctrl->p_context;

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
 * Check error operation.
 *
 * @param[in]     p_ctrl     Pointer to UART instance control block
 * @param[in]     data       See uart_callback_args_t in r_uart_api.h
 **********************************************************************************************************************/
static void psi5s_uart_error_operation (psi5s_uart_instance_ctrl_t * const p_ctrl, uint8_t data) /* PRQA S 3673 # Advisory R-8.13 */
{
    if (0U != (p_ctrl->p_reg->UCRS & R_PSI5S0_UCRS_UTROE_Msk))                                   /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    {
        psi5s_uart_call_callback(p_ctrl, data, UART_EVENT_ERR_OVERRUN);
        p_ctrl->p_reg->UCRSC_b.UTROECL = 1U;                                                     /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    }

    if (0U != (p_ctrl->p_reg->UCRS & R_PSI5S0_UCRS_UTRFE_Msk))                                   /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    {
        psi5s_uart_call_callback(p_ctrl, data, UART_EVENT_ERR_FRAMING);
        p_ctrl->p_reg->UCRSC_b.UTRFECL = 1U;                                                     /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    }

    if (0U != (p_ctrl->p_reg->UCRS & R_PSI5S0_UCRS_UTRPE_Msk))                                   /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    {
        psi5s_uart_call_callback(p_ctrl, data, UART_EVENT_ERR_PARITY);
        p_ctrl->p_reg->UCRSC_b.UTRPECL = 1U;                                                     /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    }
}

/*******************************************************************************************************************//**
 * Changes baud rate based on predetermined register settings.
 *
 * @param[in]   p_ctrl               Pointer to instance control block
 * @param[in]   p_baud_setting       Pointer to other divisor related settings
 *
 * @note Preconditions (ensured by caller):
 *       - PSI5S operation is in Configuration mode.
 *       - Psis_tx_sclk (UART TX clock output) is disabled.
 **********************************************************************************************************************/
static void psi5s_uart_baud_set (psi5s_uart_instance_ctrl_t const * const p_ctrl,
                                 psi5s_uart_baud_setting_t const * const  p_baud_setting)
{
    uint32_t pubpr_reg =
        ((((uint32_t) p_baud_setting->bit_sampling) << R_PSI5S0_PUBPR_RXOSMP_Pos) & R_PSI5S0_PUBPR_RXOSMP_Msk) |
        ((((uint32_t) p_baud_setting->divider) << R_PSI5S0_PUBPR_SCKDIV_Pos) & R_PSI5S0_PUBPR_SCKDIV_Msk) |
        ((((uint32_t) p_baud_setting->prescaler) << R_PSI5S0_PUBPR_SCKPRS_Pos) & R_PSI5S0_PUBPR_SCKPRS_Msk);

    p_ctrl->p_reg->PUBPR = pubpr_reg;  /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
}

/*******************************************************************************************************************//**
 * Configures UART related registers based on user configurations.
 *
 * @param[in]     p_ctrl  Pointer to UART control structure
 * @param[in]     p_cfg   Pointer to UART specific configuration structure
 **********************************************************************************************************************/
static fsp_err_t psi5s_uart_config_set (psi5s_uart_instance_ctrl_t const * const p_ctrl, uart_cfg_t const * const p_cfg)
{
    psi5s_uart_extended_cfg_t const * p_extend = ((psi5s_uart_extended_cfg_t const *) p_cfg->p_extend); /* PRQA S 0316 # Advisory R-11.5 */
#if PSI5S_UART_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_extend->invert_output == PSI5S_UART_OUTPUT_NORMAL);                                    /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_extend->invert_input == PSI5S_UART_INPUT_NORMAL);                                      /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_cfg->stop_bits == UART_STOP_BITS_1);                                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_cfg->data_bits == UART_DATA_BITS_8);                                                   /* PRQA S 3432 # Advisory R-20.7 */
    FSP_ASSERT(p_extend->transfer_order == PSI5S_UART_TRANSFER_LSB_FIRST);                              /* PRQA S 3432 # Advisory R-20.7 */
#endif
    uint32_t ucrie   = PSI5S_RESET_VALUE;
    uint32_t uctie   = PSI5S_RESET_VALUE;
    uint16_t timeout = PSI5S_UART_PERIPHERAL_REG_MAX_WAIT;

    static const uint8_t parity_value[4] =
    {
        [(uint8_t) UART_PARITY_OFF]  = 0U,
        [(uint8_t) UART_PARITY_EVEN] = 1U,
        [(uint8_t) UART_PARITY_ZERO] = 2U,
        [(uint8_t) UART_PARITY_ODD]  = 3U,
    };

    /*Setting into configuration mode*/
    p_ctrl->p_reg->PUOEB = 0x00U;                                                               /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    PSI5S_UART_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg->PUOS_b.ACSTS, PSI5S_RESET_VALUE, timeout); /* PRQA S 3469, 0662 # Advisory R-4.9, Advisory R-1.2 */
    FSP_ERROR_RETURN(0U != timeout, (FSP_ERR_TIMEOUT));                                         /* PRQA S 3432 # Advisory R-20.7 */

    /* Setting UART Mode Register */
    p_ctrl->p_reg->PUOMD = PSI5S_UART_MODE;                                                     /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    timeout              = PSI5S_UART_PERIPHERAL_REG_MAX_WAIT;
    PSI5S_UART_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg->PUOS, PSI5S_RESET_VALUE, timeout);         /* PRQA S 3469, 0662 # Advisory R-4.9, Advisory R-1.2 */
    FSP_ERROR_RETURN(0U != timeout, (FSP_ERR_TIMEOUT));                                         /* PRQA S 3432 # Advisory R-20.7 */

    /* Setting UART configuration Register */
    p_ctrl->p_reg->PUPTS =                                                                      /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
                           (((uint32_t) (parity_value[(uint8_t) p_ctrl->p_cfg->parity]) << R_PSI5S0_PUPTS_UTPRTY_Pos) &
                            R_PSI5S0_PUPTS_UTPRTY_Msk) |
                           (((uint32_t) (parity_value[(uint8_t) p_ctrl->p_cfg->parity]) << R_PSI5S0_PUPTS_URPRTY_Pos) &
                            R_PSI5S0_PUPTS_URPRTY_Msk);

    /*Setting noise filter*/
    p_ctrl->p_reg->PUNFST_b.NFSET = (uint32_t) p_extend->noise_cancel; /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */

    /* Setting UART Error Detection Enable Register */
    p_ctrl->p_reg->UCTIE = (uint8_t) PSI5S_RESET_VALUE;                /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    p_ctrl->p_reg->UCRIE = (uint8_t) PSI5S_RESET_VALUE;                /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    uctie                = (uint32_t) R_PSI5S0_UCTIE_IETFIN_Msk;
    ucrie                =
        (((uint32_t) p_extend->enb_parity_err << R_PSI5S0_UCRIE_IERPE_Pos) & R_PSI5S0_UCRIE_IERPE_Msk) |
        (((uint32_t) p_extend->enb_overrun_err << R_PSI5S0_UCRIE_IEROE_Pos) &
         R_PSI5S0_UCRIE_IEROE_Msk) |
        (((uint32_t) p_extend->enb_frame_err << R_PSI5S0_UCRIE_IERFE_Pos) & R_PSI5S0_UCRIE_IERFE_Msk);

    psi5s_uart_baud_set(p_ctrl, p_extend->p_baud_setting);

    if (p_extend->operation_enable == UART_DIR_TX)
    {
        p_ctrl->p_reg->UCTIE = (uint8_t) uctie;                                              /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    }
    else if (p_extend->operation_enable == UART_DIR_RX)
    {
        p_ctrl->p_reg->UCRIE = (uint8_t) (ucrie | R_PSI5S0_UCRIE_IERFIN_Msk);                /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    }
    else
    {
        p_ctrl->p_reg->UCTIE = (uint8_t) uctie;                                              /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
        p_ctrl->p_reg->UCRIE = (uint8_t) (ucrie | R_PSI5S0_UCRIE_IERFIN_Msk);                /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    }

    p_ctrl->p_reg->PUOEB = (uint32_t) R_PSI5S0_PUOEB_OPEN_Msk;                               /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    timeout              = PSI5S_UART_PERIPHERAL_REG_MAX_WAIT;
    PSI5S_UART_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg->PUOS_b.MSTS, PSI5S_UART_MODE, timeout); /* PRQA S 3469, 0662 # Advisory R-4.9, Advisory R-1.2 */
    FSP_ERROR_RETURN(0U != timeout, (FSP_ERR_TIMEOUT));                                      /* PRQA S 3432 # Advisory R-20.7 */

    return FSP_SUCCESS;
}

/***********************************************************************************************************************
 * Interrupt service routines
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * TXI interrupt processing for UART mode. TXI interrupt fires when the data in the data register or all data bufffer
 * register transmit successfully, and the next data can be written. This interrupt writes the next data. In buffer
 * transmission, UART Buffer Transmission Flag has been clear after the last data byte is written
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void psi5s_uart_txi_isr (void) /* PRQA S 1503 # Required R-2.1 */
{
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    psi5s_uart_instance_ctrl_t * p_ctrl = (psi5s_uart_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    if (0U != p_ctrl->tx_src_bytes)
    {
        p_ctrl->p_reg->UCTD = *(p_ctrl->p_tx_src);                                                 /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */

        /* Increase buffer receive pointer for next transmission */
        p_ctrl->tx_src_bytes -= p_ctrl->data_bytes;
        p_ctrl->p_tx_src     += p_ctrl->data_bytes;                                                /* PRQA S 0488 # Advisory R-18.4 */
    }
    else
    {
        p_ctrl->p_tx_src = NULL;
        psi5s_uart_call_callback(p_ctrl, 0U, UART_EVENT_TX_COMPLETE);
    }

    /* Clear buffer transmission flag */
    if (0U != (p_ctrl->p_reg->UCTS & R_PSI5S0_UCTS_UTTFIN_Msk)) /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    {
        p_ctrl->p_reg->UCTSC_b.UTTFINCL = 1U;                   /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    }

    if (0U != (p_ctrl->p_reg->UCTS & R_PSI5S0_UCTS_UTTOWE_Msk)) /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    {
        p_ctrl->p_reg->UCTSC_b.UTTOWECL = 1U;                   /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    }

    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * RXI interrupt processing for UART mode. RXI interrupt happens when data arrives to the data register. This function
 * calls callback function when it meets conditions below.
 *  - UART_EVENT_RX_COMPLETE: The number of data which has been read reaches to the number specified in
 *    R_PSI5S_UART_Read() if a transfer instance is used for reception.
 *  - UART_EVENT_RX_CHAR: Data is received asynchronously (read has not been called).
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void psi5s_uart_rxi_isr (void) /* PRQA S 1503 # Required R-2.1 */
{
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    psi5s_uart_instance_ctrl_t * p_ctrl = (psi5s_uart_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t data = (uint8_t) p_ctrl->p_reg->UCRD;                                                  /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    if (R_PSI5S0_UCRS_UTRFIN_Msk == p_ctrl->p_reg->UCRS)                                           /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    {
        if (0U == p_ctrl->rx_dest_bytes)
        {
            /* Call user callback with the data. */
            psi5s_uart_call_callback(p_ctrl, data, UART_EVENT_RX_CHAR);
        }
        else
        {
            *p_ctrl->p_rx_dest     = data;
            p_ctrl->p_rx_dest     += p_ctrl->data_bytes; /* PRQA S 0488 # Advisory R-18.4 */
            p_ctrl->rx_dest_bytes -= p_ctrl->data_bytes;
            if (0U == p_ctrl->rx_dest_bytes)
            {
                psi5s_uart_call_callback(p_ctrl, 0U, UART_EVENT_RX_COMPLETE);
            }
        }

        p_ctrl->p_reg->UCRSC_b.UTRFINCL = 1U; /* PRQA S 0662 # Advisory R-1.2/Dir-1.1 */
    }
    else
    {
        psi5s_uart_error_operation(p_ctrl, data);
    }

    FSP_CONTEXT_RESTORE
}
