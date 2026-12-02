/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_PSI5S_UART_H
#define R_PSI5S_UART_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup PSI5S_UART
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_uart_api.h"
#include "r_psi5s_uart_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** UART Input Polarity Switch */
typedef enum e_psi5s_uart_input                /* PRQA S 1536 # Advisory R-2.4 */
{
    PSI5S_UART_INPUT_NORMAL = 0U,              ///< Reception data normal output
    PSI5S_UART_INPUT_INVERT                    ///< Reception data with inverted output
} psi5s_uart_input_t;

/** UART Output Polarity Switch */
typedef enum e_psi5s_uart_output               /* PRQA S 1536 # Advisory R-2.4 */
{
    PSI5S_UART_OUTPUT_NORMAL = 0U,             ///< Transmission data normal output
    PSI5S_UART_OUTPUT_INVERT                   ///< Transmission data with inverted output
} psi5s_uart_output_t;

/** UART Transfer Format Order Select */
typedef enum e_psi5s_uart_transfer             /* PRQA S 1536 # Advisory R-2.4 */
{
    PSI5S_UART_TRANSFER_LSB_FIRST = 0U,        ///< LSB First
    PSI5S_UART_TRANSFER_MSB_FIRST              ///< MSB First
} psi5s_uart_transfer_t;

/** Noise cancellation configuration. */
typedef enum e_psi5s_uart_noise_cancellation   /* PRQA S 1536 # Advisory R-2.4 */
{
    PSI5S_UART_NOISE_CANCELLATION_DISABLE = 0, ///< Disable noise cancellation
    PSI5S_UART_NOISE_CANCELLATION_ENABLE       ///< Enable noise cancellation
} psi5s_uart_noise_cancellation_t;

/** Transmission Interrupt Generation Timing Select */
typedef enum e_psi5s_uart_transmission         /* PRQA S 1536 # Advisory R-2.4 */
{
    PSI5S_UART_TRANSMISSION_START = 0U,        ///< The transmission interrupt is generated at the start of transmission
    PSI5S_UART_TRANSMISSION_COMPLETE           ///< The transmission interrupt is generated at the completion of transmission
} psi5s_uart_transmission_t;

/** UART instance control block. */
typedef struct st_psi5s_uart_instance_ctrl     /* PRQA S 1536 # Advisory R-2.4 */
{
    /* Parameters to control UART peripheral device */
    uint32_t data_bytes : 2;                   // Set to 2 when UART 9bit transmit
    uint32_t open;                             // Used to determine if the channel is configured

    /* Source buffer pointer used to fill transmit ISR. */
    uint8_t const * p_tx_src;

    /* Size of source buffer pointer used to fill transmit ISR. */
    uint32_t tx_src_bytes;

    /* Destination buffer pointer used for receiving data. */
    uint8_t * p_rx_dest;

    /* Size of destination buffer pointer used for receiving data. */
    uint32_t rx_dest_bytes;

    /* Pointer to the configuration block. */
    uart_cfg_t const * p_cfg;

    /* Base register for this channel */
    R_PSI5S0_Type * p_reg;

    void (* p_callback)(uart_callback_args_t * p_args); // Pointer to callback that is called when a uart_event_t occurs.
    uart_callback_args_t * p_callback_memory;           // Pointer to non-secure memory that can be used to pass arguments to a callback in non-secure memory.

    /* Pointer to context to be passed into callback function */
    void * p_context;
} psi5s_uart_instance_ctrl_t;

/** Expansion Bit Comparison Disable */
typedef enum e_psi5s_uart_expansion_bit_comparison     /* PRQA S 1536 # Advisory R-2.4 */
{
    PSI5S_UART_EXPANSION_BIT_COMPARISON_DISABLE = 0x1, ///< Disables expansion bit comparison.
    PSI5S_UART_EXPANSION_BIT_COMPARISON_ENABLE  = 0x0, ///< Enables expansion bit comparison.
} psi5s_uart_expansion_bit_comparison_t;

/** Expansion Bit Comparison Disable */
typedef enum e_psi5s_uart_expansion_Enable             /* PRQA S 1536 # Advisory R-2.4 */
{
    PSI5S_UART_EXPANSION_BIT_DISABLE = 0x0,            ///< Disables expansion bit operation.
    PSI5S_UART_EXPANSION_BIT_ENABLE                    ///< Enables expansion bit operation.
} psi5s_uart_expansion_bit_enable_t;

/** Register settings to acheive a desired baud rate */
typedef struct psi5s_uart_baud_setting_t               /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t  bit_sampling;                             ///< Set value (5-15) for (6-16) bit sampling
    uint8_t  divider;                                  ///< Prescaler clock select
    uint16_t prescaler;                                ///< UART Baud Rate Prescaler
} psi5s_uart_baud_setting_t;

/* PRQA S 0635 ++ # Rule-6.1, Dir-1.1, Rule-1.2 */
/** UART on PSI5S device Configuration */
typedef struct st_psi5s_uart_extended_cfg                           /* PRQA S 1536 # Advisory R-2.4 */
{
    uart_dir_t                            operation_enable;         ///< TX, RX only or both RX_TX
    psi5s_uart_input_t                    invert_input;             ///< Invert input at RX pin
    psi5s_uart_output_t                   invert_output;            ///< Invert output at TX pin
    psi5s_uart_transfer_t                 transfer_order;           ///< LSB or MSB
    uint8_t                               tx_buffer;                ///< Reserved for future use - buffer transmission is not yet implemented by this driver
    uint8_t                               enb_parity_err   : 1;     ///< Bit error detection enable
    uint8_t                               enb_overrun_err  : 1;     ///< Overrun error detection enble
    uint8_t                               enb_frame_err    : 1;     ///< Framing error detection enable
    uint8_t                               inter_byte_space : 2;     ///< Reserved for future use - inter-byte spacing is not yet implemented by this driver
    psi5s_uart_noise_cancellation_t       noise_cancel;             ///< Noise cancellation setting
    psi5s_uart_baud_setting_t           * p_baud_setting;           ///< Register settings for a desired baud rate.
    psi5s_uart_expansion_bit_comparison_t expansion_bit_comparison; ///< Reserved for future use - not yet applied by this driver
    psi5s_uart_expansion_bit_enable_t     expansion_bit_enable;     ///< Reserved for future use - not yet applied by this driver
    psi5s_uart_transmission_t             timing_select;            ///< Reserved for future use - not yet applied by this driver
} psi5s_uart_extended_cfg_t;

/* PRQA S 0635 -- */

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const uart_api_t g_uart_on_psi5s;

/** @endcond */

fsp_err_t R_PSI5S_UART_Open(uart_ctrl_t * const p_api_ctrl, uart_cfg_t const * const p_cfg);
fsp_err_t R_PSI5S_UART_Close(uart_ctrl_t * const p_api_ctrl);
fsp_err_t R_PSI5S_UART_Read(uart_ctrl_t * const p_api_ctrl, uint8_t * const p_dest, uint32_t const bytes);
fsp_err_t R_PSI5S_UART_Write(uart_ctrl_t * const p_api_ctrl, uint8_t const * const p_src, uint32_t const bytes);
fsp_err_t R_PSI5S_UART_BaudSet(uart_ctrl_t * const p_api_ctrl, void const * const p_baud_setting);
fsp_err_t R_PSI5S_UART_InfoGet(uart_ctrl_t * const p_api_ctrl, uart_info_t * const p_info);
fsp_err_t R_PSI5S_UART_Abort(uart_ctrl_t * const p_api_ctrl, uart_dir_t communication_to_abort);
fsp_err_t R_PSI5S_UART_BaudCalculate(uart_ctrl_t const * const         p_api_ctrl,
                                     uint32_t                          baudrate,
                                     uint32_t                          baud_rate_error_x_1000,
                                     psi5s_uart_baud_setting_t * const p_baud_setting);
fsp_err_t R_PSI5S_UART_CallbackSet(uart_ctrl_t * const          p_api_ctrl,
                                   void (                     * p_callback)(uart_callback_args_t * p_args),
                                   void                       * p_context,
                                   uart_callback_args_t * const p_callback_memory);
fsp_err_t R_PSI5S_UART_ReadStop(uart_ctrl_t * const p_api_ctrl, uint32_t * remaining_bytes);
fsp_err_t R_PSI5S_UART_ReceiveSuspend(uart_ctrl_t * const p_api_ctrl);
fsp_err_t R_PSI5S_UART_ReceiveResume(uart_ctrl_t * const p_api_ctrl);

/*******************************************************************************************************************//**
 * @} (end addtogroup PSI5S_UART)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /*R_PSI5S_UART_H*/
