/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_SCI3_UART_H
#define R_SCI3_UART_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_uart_api.h"
#include "r_sci3_uart_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup SCI3_UART
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* PRQA S 1536 ++ # Advisory R-2.4 */
/** Enumeration for SCI clock source */
typedef enum e_sci3_uart_clock
{
    SCI3_UART_CLOCK_INT = 0U,                      ///< Use internal clock for baud generation
    SCI3_UART_CLOCK_INT_WITH_BAUDRATE_OUTPUT = 1U, ///< Use internal clock for baud generation and output on SCK
    SCI3_UART_CLOCK_EXT8X  = 2U,                   ///< Use external clock 8x baud rate
    SCI3_UART_CLOCK_EXT16X = 3U                    ///< Use external clock 16x baud rate
} sci3_uart_clock_t;

/** Enumeration for multi-processor mode */
typedef enum e_sci3_multi_processor
{
    SCI3_MULTI_PROCESSOR_DISABLED = 0U, ///< Multi-processor mode disabled
    SCI3_MULTI_PROCESSOR_ENABLED  = 1U  ///< Multi-processor mode enabled
} sci3_multi_processor_t;

/** Asynchronous Start Bit Edge Detection configuration. */
typedef enum e_sci3_uart_start_bit
{
    SCI3_UART_START_BIT_LOW_LEVEL    = 0x0U, ///< Detect low level on RXDn pin as start bit
    SCI3_UART_START_BIT_FALLING_EDGE = 0x1U  ///< Detect falling edge on RXDn pin as start bit
} sci3_uart_start_bit_t;

/* PRQA S 0750 ++ # Advisory R-19.2 */
/** Register settings to achieve a desired baud rate and modulation duty. */
typedef struct st_sci3_baud_setting_t
{
    union u_semr_baudrate_t
    {
        uint8_t semr_baudrate_bits;    /* SEMR raw */

/* PRQA S 0635 ++ # DP_MSR_R-6.1_UC1 & DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        struct st_semr_baudrate_t
        {
            uint8_t        : 1;        /* bit0: Reserved */
            uint8_t        : 1;        /* bit1: Reserved */
            uint8_t rxdmon : 1;        /* bit2: RXDMON (read-only monitor) */
            uint8_t abcs   : 1;        /* bit3: Asynchronous Reference Clock Select */
            uint8_t bgdm   : 1;        /* bit4: Baud Rate Generator Double-Speed */
            uint8_t        : 1;        /* bit5: Reserved */
            uint8_t mddrs  : 1;        /* bit6: Modulation Duty Register Select */
            uint8_t brme   : 1;        /* bit7: Bit Rate Modulation Enable */
        } semr_baudrate_bits_b;
    } semr_baudrate_t;

    uint8_t cks : 2;                   /* SMR.CKS1:0 (alpha) */
/* PRQA S 0635 -- */
    uint8_t brr;                       /* BRR (0..255) */
    uint8_t mddr;                      /* MDDR (128..255 when BRME=1) */
} sci3_baud_setting_t;

/* PRQA S 0750 -- */

/** UART instance control block. */
typedef struct st_sci3_uart_instance_ctrl
{
    uint32_t           open;                            ///< Flag to indicate if the channel is open
    uint8_t const    * p_tx_src;                        ///< Pointer to TX data
    uint32_t           tx_remain;                       ///< Number of bytes remaining to transmit
    uint8_t          * p_rx_dest;                       ///< Pointer to RX data
    uint32_t           rx_remain;                       ///< Number of bytes remaining to receive
    uart_cfg_t const * p_cfg;                           ///< Pointer to the configuration block
    R_SCI30_Type     * p_reg;                           ///< Base register for this channel
    void (* p_callback)(uart_callback_args_t * p_args); ///< Pointer to callback function
    uart_callback_args_t * p_callback_memory;           ///< Pointer to callback argument memory
    void                 * p_context;                   ///< Pointer to context to be passed into callback function
    bool id_byte;                                       ///< ID byte when using multi-processor
} sci3_uart_instance_ctrl_t;

/** UART on SCI3 device Configuration */
typedef struct st_sci3_uart_extended_cfg
{
    sci3_uart_clock_t           clock;          ///< The source clock for the baud-rate generator.
    sci3_uart_start_bit_t       rx_edge_start;  ///< Start reception on falling edge
    sci3_baud_setting_t const * p_baud_setting; ///< Register settings for a desired baud rate.
    uart_dir_t             operation;           ///< TX, RX only or both RX_TX
    sci3_multi_processor_t mp_mode_enabled;     ///< Multi-processor mode enabled
} sci3_uart_extended_cfg_t;

/* PRQA S 1536 -- */

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const uart_api_t g_uart_on_sci3;

/** @endcond */

/**********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_SCI3_UART_Open(uart_ctrl_t * const p_api_ctrl, uart_cfg_t const * const p_cfg);
fsp_err_t R_SCI3_UART_Read(uart_ctrl_t * const p_api_ctrl, uint8_t * const p_dest, uint32_t const bytes);
fsp_err_t R_SCI3_UART_Write(uart_ctrl_t * const p_api_ctrl, uint8_t const * const p_src, uint32_t const bytes);
fsp_err_t R_SCI3_UART_BaudSet(uart_ctrl_t * const p_api_ctrl, void const * const p_baud_setting);
fsp_err_t R_SCI3_UART_InfoGet(uart_ctrl_t * const p_api_ctrl, uart_info_t * const p_info);
fsp_err_t R_SCI3_UART_Close(uart_ctrl_t * const p_api_ctrl);
fsp_err_t R_SCI3_UART_Abort(uart_ctrl_t * const p_api_ctrl, uart_dir_t communication_to_abort);
fsp_err_t R_SCI3_UART_BaudCalculate(uint32_t                    baudrate,
                                    bool                        bitrate_modulation,
                                    uint32_t                    baud_rate_error_x_1000,
                                    sci3_baud_setting_t * const p_baud_setting);
fsp_err_t R_SCI3_UART_CallbackSet(uart_ctrl_t * const          p_api_ctrl,
                                  void (                     * p_callback)(uart_callback_args_t * p_args),
                                  void * const                 p_context,
                                  uart_callback_args_t * const p_callback_memory);
fsp_err_t R_SCI3_UART_ReadStop(uart_ctrl_t * const p_api_ctrl, uint32_t * p_remaining_bytes);
fsp_err_t R_SCI3_UART_ReceiveSuspend(uart_ctrl_t * const p_api_ctrl);
fsp_err_t R_SCI3_UART_ReceiveResume(uart_ctrl_t * const p_api_ctrl);

/*******************************************************************************************************************//**
 * @} (end addtogroup SCI3_UART)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_SCI3_UART_H */
