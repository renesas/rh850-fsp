/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_RHSIF_H
#define R_RHSIF_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RHSIF
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "bsp_api.h"
#include "r_rhsif_api.h"
#include "r_rhsif_cfg.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** RHSIF clock source setting */
typedef enum e_rhsif_clksel_t                 /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    RHSIF_CLKSEL_20M = 0x00,                  ///< 20 MHz clock
    RHSIF_CLKSEL_10M = 0x02,                  ///< 10 MHz clock
    RHSIF_CLKSEL_16M = 0x04                   ///< 16 MHz clock
} rhsif_clksel_t;

/** RHSIF Tx/Rx enable setting */
typedef enum e_rhsif_txrx_ctrl_t              /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    RHSIF_TXRX_CTRL_TX    = 0x10000,          ///< Enable TX, Disable RX
    RHSIF_TXRX_CTRL_RX    = 0x1,              ///< Disable TX, Enable RX
    RHSIF_TXRX_CTRL_TX_RX = 0x10001           ///< Enable TX, Enable RX
} rhsif_txrx_ctrl_t;

/** RHSIF flow control setting */
typedef enum e_rhsif_flow_ctrl                /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    RHSIF_FLOW_CTRL_CTS_DIS = 0U,             ///< CTS flow control disabled
    RHSIF_FLOW_CTRL_CTS_EN  = 1U              ///< CTS flow control enabled
} rhsif_flow_ctrl_t;

/** RHSIF reply clock speed selection.*/
typedef enum e_rhsif_reply_clock_scale        /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    RHSIF_REPLY_CLOCK_SCALE_DIV_2     = 1U,   ///< Reply clock = cclk / 2
    RHSIF_REPLY_CLOCK_SCALE_DIV_4     = 2U,   ///< Reply clock = cclk / 4
    RHSIF_REPLY_CLOCK_SCALE_DIV_8     = 3U,   ///< Reply clock = cclk / 8
    RHSIF_REPLY_CLOCK_SCALE_DIV_16    = 4U,   ///< Reply clock = cclk / 16
    RHSIF_REPLY_CLOCK_SCALE_DIV_32    = 5U,   ///< Reply clock = cclk / 32
    RHSIF_REPLY_CLOCK_SCALE_DIV_64    = 6U,   ///< Reply clock = cclk / 64
    RHSIF_REPLY_CLOCK_SCALE_DIV_128   = 7U,   ///< Reply clock = cclk / 128
    RHSIF_REPLY_CLOCK_SCALE_DIV_256   = 8U,   ///< Reply clock = cclk / 256
    RHSIF_REPLY_CLOCK_SCALE_DIV_512   = 9U,   ///< Reply clock = cclk / 512
    RHSIF_REPLY_CLOCK_SCALE_DIV_1024  = 0xAU, ///< Reply clock = cclk / 1024
    RHSIF_REPLY_CLOCK_SCALE_DIV_2048  = 0xBU, ///< Reply clock = cclk / 2048
    RHSIF_REPLY_CLOCK_SCALE_DIV_4096  = 0xCU, ///< Reply clock = cclk / 4096
    RHSIF_REPLY_CLOCK_SCALE_DIV_8192  = 0xDU, ///< Reply clock = cclk / 8192
    RHSIF_REPLY_CLOCK_SCALE_DIV_16384 = 0xEU, ///< Reply clock = cclk / 16384
    RHSIF_REPLY_CLOCK_SCALE_DIV_32768 = 0xFU  ///< Reply clock = cclk / 32768
} rhsif_reply_clock_scale_t;

/** RHSIF operating mode selection */
typedef enum e_rhsif_mode                     /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    RHSIF_MODE_SLAVE  = 0U,                   ///< Slave mode
    RHSIF_MODE_MASTER = 1U                    ///< Master mode
} rhsif_mode_t;

/** RHSIF speed mode selection */
typedef enum  e_rhsif_speed_mode              /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    RHSIF_SPEED_MODE_SLOW = 0U,               ///< Slow Speed Mode
    RHSIF_SPEED_MODE_FAST = 1U                ///< Fast Speed Mode
} rhsif_speed_mode_t;

/** RHSIF baud rate selection */
typedef enum e_rhsif_baud                     /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    RHSIF_BAUD_80M  = 0U,                     ///< 80 MBauds
    RHSIF_BAUD_160M = 1U,                     ///< 160 MBauds
    RHSIF_BAUD_320M = 2U                      ///< 320 MBauds
} rhsif_baud_t;

/** RHSIF data transfer on streaming channel */
typedef enum e_rhsif_transfer_bit             /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    RHSIF_TRANSFER_BIT_256 = 0U,              ///< 256 bits
    RHSIF_TRANSFER_BIT_128 = 1U               ///< 128 bits
} rhsif_transfer_bit_t;

/** RHSIF transmit and receive speed mode configuration */
typedef struct st_rhsif_txrx_speed_mode       /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    rhsif_speed_mode_t speed_mode;
    rhsif_baud_t       baud;
} rhsif_txrx_speed_mode_t;

/** RHSIF L2 window configuration */
typedef struct st_rhsif_window_cfg                                                                                      /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    rhsif_window_id_t   window_id;                                                                                      ///< Window ID
    uint32_t            start_addr;                                                                                     ///< Window start address
    rhsif_mws_size_t    mws_size;                                                                                       ///< Window size bitmask
    rhsif_window_perm_t window_perm;                                                                                    ///< Window access permission
} rhsif_window_cfg_t;

/** RHSIF reply time configuration */
typedef struct st_rhsif_reply_time                                                                                      /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    uint16_t counter : 10; /* PRQA S 0635 # DP_MSR_R-6.1_UC1 & DP_MSR_D-1.1_UC1, DP_MSR_R-6.1_UC1 & DP_MSR_R-1.2_UC1 */ ///< Reply time counter value 0 to 1023
    rhsif_reply_clock_scale_t reply_clock_scale;                                                                        ///< Reply clock scale
} rhsif_reply_time_t;

typedef struct st_rhsif_instance_ctrl                                                                                   /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    uint32_t            open;                                                                                           ///< Used to determine if the channel is open.
    rhsif_cfg_t const * p_cfg;                                                                                          ///< Pointer to initial configurations.
    R_RHSIF0_L1_Type  * p_reg_l1;                                                                                       ///< Base register for this channel.
    R_RHSIF0_L2_Type  * p_reg_l2;                                                                                       ///< Base register for this channel.

    uint8_t       channel;                                                                                              ///< Current channel number
    volatile bool tx_busy;                                                                                              ///< Busy write flag
    volatile bool rx_busy;                                                                                              ///< Busy read flag

    void   * buffer;                                                                                                    ///< Pointer to data buffer
    uint32_t length;                                                                                                    ///< Write or read number of elements
    uint32_t index;                                                                                                     ///< Current element index
    uint32_t base_addr;                                                                                                 ///< Start base address
    uint32_t step;                                                                                                      ///< Step size (by byte) for each write or read

    rhsif_cct_cmd_write_t cct_cmd_write;                                                                                ///< CCT write command
    rhsif_cct_cmd_read_t  cct_cmd_read;                                                                                 ///< CCT read command

    void * p_context;                                                                                                   ///< Placeholder for user data.  Passed to user callback function.
    void (* p_callback)(rhsif_callback_args_t * p_args);                                                                ///< Callback provided when events occur.
    rhsif_callback_args_t * p_callback_memory;                                                                          ///< Pointer to non-secure memory that can be used to pass arguments to a callback in non-secure memory.
} rhsif_instance_ctrl_t;

/** RHSIF device Configuration*/
typedef struct st_rhsif_extended_cfg                                                                                    /* PRQA S 1536 # DP_MSR_R-2.4_UC1 */
{
    rhsif_clksel_t            clksel;                                                                                   ///< Communication rate
    rhsif_mode_t              mode;                                                                                     ///< Select Master or slave mode
    rhsif_flow_ctrl_t         flow_ctrl;                                                                                ///< Flow control
    rhsif_txrx_ctrl_t         txrx_ctrl;                                                                                ///< Tx and Rx enable/disable
    rhsif_txrx_speed_mode_t * txrx_speed_mode;                                                                          ///< Transmit and Receive speed mode
    rhsif_reply_time_t      * reply_time;                                                                               ///< Reply time configuration
    rhsif_window_cfg_t      * window_cfg;                                                                               ///< L2 window configuration
    rhsif_transfer_bit_t      stream_bit;                                                                               ///< Data transfer on streaming channel
} rhsif_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const rhsif_api_t g_rhsif_on_rhsif;

/** @endcond */

fsp_err_t R_RHSIF_Open(rhsif_ctrl_t * const p_api_ctrl, rhsif_cfg_t const * const p_cfg);
fsp_err_t R_RHSIF_SlaveTxDisable(rhsif_ctrl_t * const p_api_ctrl);
fsp_err_t R_RHSIF_SelectSlaveSpeedMode(rhsif_ctrl_t * const p_api_ctrl, rhsif_speed_select_t speed_select);
fsp_err_t R_RHSIF_TestMode(rhsif_ctrl_t * const p_api_ctrl, rhsif_iclc_cmd_t test_mode);
fsp_err_t R_RHSIF_Write(rhsif_ctrl_t * const p_api_ctrl, rhsif_data_write_t * const data_write);
fsp_err_t R_RHSIF_Read(rhsif_ctrl_t * const p_api_ctrl, rhsif_data_read_t * const data_read);
fsp_err_t R_RHSIF_EventCommand(rhsif_ctrl_t * const p_api_ctrl);
fsp_err_t R_RHSIF_CallbackSet(rhsif_ctrl_t * const          p_api_ctrl,
                              void (                      * p_callback)(rhsif_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                              void                        * p_context,
                              rhsif_callback_args_t * const p_callback_memory);
fsp_err_t R_RHSIF_WindowReconfig(rhsif_ctrl_t * const p_api_ctrl,
                                 rhsif_window_id_t    window_id,
                                 uint32_t             start_address,
                                 rhsif_mws_size_t     window_size,
                                 rhsif_window_perm_t  window_permission);
fsp_err_t R_RHSIF_Close(rhsif_ctrl_t * const p_api_ctrl);
fsp_err_t R_RHSIF_StreamWrite(rhsif_ctrl_t * const p_api_ctrl, rhsif_stream_data_write_t * const p_stream_write);
fsp_err_t R_RHSIF_StreamRead(rhsif_ctrl_t * const p_api_ctrl, rhsif_stream_data_read_t * const p_stream_read);

/*******************************************************************************************************************//**
 * @} (end defgroup RHSIF)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 // R_RHSIF_H
