/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_CONNECTIVITY_INTERFACES
 * @defgroup RHSIF_API RHSIF Interface
 * @brief Interface for RHSIF communications.
 *
 * @section RHSIF_INTERFACE_SUMMARY Summary
 * The RHSIF interface provides common APIs for RHSIF HAL drivers. The RHSIF interface supports the following features:
 * - Full-duplex RHSIF communication
 * - Writing and Reading a single 8/16/32-bit data value to/from the register of a target device
 * - Supports Fast mode speed (80 Mbaud, 160 Mbaud, 320 Mbaud) and Slow mode (4 Mbaud, 5 Mbaud)
 * - Programmable timeouts for detection of blocked answer transfers
 * - Callback function with returned event code
 * - Runtime speed mode switching (changing between Slow mode and Fast mode)
 * - CTS hardware flow control support
 * - ICLC command support
 * - Detection of unsupported channel numbers and unsupported payload sizes
 * - Remote triggering of events/interrupts in the target device by the initiator
 * - DMA streaming support for transmit and receive operations
 * - Secure authentication : ID command and challenge-response mechanism
 *
 * @{
 **********************************************************************************************************************/

#ifndef R_RHSIF_API_H
#define R_RHSIF_API_H

/**********************************************************************************************************************
 * Includes
 *********************************************************************************************************************/

/* Register definitions, common services and error codes. */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

#ifndef BSP_OVERRIDE_RHSIF_CCT_CMD_WRITE_T

/** RHSIF Write command  */
typedef enum e_rhsif_cct_cmd_write
{
    RHSIF_CCT_CMD_WRITE_8BIT  = 0U,    ///< CMD Write 8-bit
    RHSIF_CCT_CMD_WRITE_16BIT = 1U,    ///< CMD Write 16-bit
    RHSIF_CCT_CMD_WRITE_32BIT = 2U     ///< CMD Write 32-bit
} rhsif_cct_cmd_write_t;
#endif

#ifndef BSP_OVERRIDE_RHSIF_CCT_CMD_READ_T

/** RHSIF Read command  */
typedef enum e_rhsif_cct_cmd_read
{
    RHSIF_CCT_CMD_READ_8BIT  = 0U,     ///< CMD Read 8-bit
    RHSIF_CCT_CMD_READ_16BIT = 1U,     ///< CMD Read 16-bit
    RHSIF_CCT_CMD_READ_32BIT = 2U      ///< CMD Read 32-bit
} rhsif_cct_cmd_read_t;
#endif

/** RHSIF event codes */
#ifndef BSP_OVERRIDE_RHSIF_EVENT_T
typedef enum e_rhsif_event
{
    RHSIF_EVENT_TX_ERROR               = 0U,  ///< Transmission Error
    RHSIF_EVENT_RX_ERROR               = 1U,  ///< Reception Error
    RHSIF_EVENT_TX_ITCL2_COMPLETE      = 2U,  ///< Transmission ITCL2 Complete
    RHSIF_EVENT_TX_TCCT_COMPLETE       = 3U,  ///< Transmission CTS Complete
    RHSIF_EVENT_TX_TCIC_COMPLETE       = 4U,  ///< Transmission TCIC Complete
    RHSIF_EVENT_RX_ITCL2_COMPLETE      = 5U,  ///< Reception ITCL2 Complete
    RHSIF_EVENT_RX_TCCT_COMPLETE       = 6U,  ///< Reception CTS Complete
    RHSIF_EVENT_RX_TCIC_COMPLETE       = 7U,  ///< Reception TCIC Complete
    RHSIF_EVENT_CHANNEL_WRITE_COMPLETE = 8U,  ///< Write Channel Command Complete
    RHSIF_EVENT_CHANNEL_READ_COMPLETE  = 9U,  ///< Read Channel Command Complete
    RHSIF_EVENT_CHANNEL_EVENT          = 10U, ///< Channel Event Detected
    RHSIF_EVENT_NACK_ERROR             = 11U, ///< NACK Error Detected
    RHSIF_EVENT_REPLY_TIMEOUT          = 12U, ///< Reply Timeout Detected
    RHSIF_EVENT_ID_ERROR               = 13U, ///< ID Error Detected
    RHSIF_EVENT_OTHERS_ERROR           = 14U, ///< Other Errors Detected
    RHSIF_EVENT_BUS_ERROR              = 15U, ///< Bus Error Detected
    RHSIF_EVENT_CRC_ERROR              = 16U, ///< CRC Error Detected
    RHSIF_EVENT_WRITE_WINDOW_ERROR     = 17U, ///< Write Window Hit Error Detected
    RHSIF_EVENT_READ_WINDOW_ERROR      = 18U, ///< Read Window Hit Error Detected
    RHSIF_EVENT_PING_RECEIVE           = 19U, ///< ICLC Ping Received
    RHSIF_EVENT_PING_ANSWER_RECEIVE    = 20U, ///< ICLC Ping Answer Received
    RHSIF_EVENT_MASTER_UNSUPPORTED     = 21U, ///< Master Unsupported Command Detected
    RHSIF_EVENT_STREAM_TX_COMPLETE     = 22U, ///< Stream TX Complete
    RHSIF_EVENT_STREAM_RX_COMPLETE     = 23U, ///< Stream RX Complete
    RHSIF_EVENT_STREAM_DATA_DISCARDED  = 24U  ///< Stream RX Discarded
} rhsif_event_t;
#endif

#ifndef BSP_OVERRIDE_RHSIF_ICLC_CMD_T

/** ICLC command codes for RHSIF slave interface control. */
typedef enum e_rhsif_iclc_cmd
{
    RHSIF_ICLC_CMD_SLAVE_PLL_START     = 1U,  ///< Start PLL (prepare for high-speed mode).
    RHSIF_ICLC_CMD_SLAVE_PLL_STOP      = 2U,  ///< Stop PLL (after fallback from high-speed).
    RHSIF_ICLC_CMD_RX_SPEED_SLOW       = 3U,  ///< Select RX Slave receives from the Master use Slow Speed.
    RHSIF_ICLC_CMD_RX_SPEED_FAST       = 4U,  ///< Select RX Slave receives from the Master use Fast Speed.
    RHSIF_ICLC_CMD_TX_SPEED_SLOW       = 5U,  ///< Selects TX Slave tranfers to the Master use Slow Speed.
    RHSIF_ICLC_CMD_TX_SPEED_FAST       = 6U,  ///< Selects TX Slave tranfers to the Master use Fast Speed.
    RHSIF_ICLC_CMD_SLAVE_TX_ENABLE     = 7U,  ///< Enable slave transmitter.
    RHSIF_ICLC_CMD_SLAVE_TX_DISABLE    = 8U,  ///< Disable slave transmitter.
    RHSIF_ICLC_CMD_PING                = 0U,  ///< Master sends slave replies fixed 32-bit payload ABCD EF01h.
    RHSIF_ICLC_CMD_TEST_MODE_ON        = 9U,  ///< Test mode: send 101010… on RX line at configured RX data rate (until OFF).
    RHSIF_ICLC_CMD_TEST_MODE_OFF       = 10U, ///< Exit test mode also cancels payload loopback.
    RHSIF_ICLC_CMD_PAYLOAD_LOOPBACK_ON = 11U  ///< Loop back incoming frames at slave until TEST_MODE_OFF.
} rhsif_iclc_cmd_t;
#endif

#ifndef BSP_OVERRIDE_RHSIF_SPEED_SELECT_T

/** RHSIF speed mode selection */
typedef enum e_rhsif_speed_select
{
    RHSIF_SPEED_SELECT_SLOW = 0U,      ///< Select Slow mode
    RHSIF_SPEED_SELECT_FAST = 1U       ///< Select Fast mode
} rhsif_speed_select_t;
#endif

/** RHSIF Window ID definitions */
typedef enum e_rhsif_window_id
{
    RHSIF_WINDOW_ID_A = 0U,            ///< Window A
    RHSIF_WINDOW_ID_B = 1U,            ///< Window B
    RHSIF_WINDOW_ID_C = 2U,            ///< Window C
    RHSIF_WINDOW_ID_D = 3U             ///< Window D
} rhsif_window_id_t;

/** RHSIF Memory Window Size definitions */
typedef enum e_rhsif_mws_size
{
    RHSIF_MWS_SIZE_128B,               ///< Window size 128 Bytes
    RHSIF_MWS_SIZE_256B,               ///< Window size 256 Bytes
    RHSIF_MWS_SIZE_512B,               ///< Window size 512 Bytes
    RHSIF_MWS_SIZE_1KB,                ///< Window size 1 KBytes
    RHSIF_MWS_SIZE_2KB,                ///< Window size 2 KBytes
    RHSIF_MWS_SIZE_4KB,                ///< Window size 4 KBytes
    RHSIF_MWS_SIZE_8KB,                ///< Window size 8 KBytes
    RHSIF_MWS_SIZE_16KB,               ///< Window size 16 KBytes
    RHSIF_MWS_SIZE_32KB,               ///< Window size 32 KBytes
    RHSIF_MWS_SIZE_64KB,               ///< Window size 64 KBytes
    RHSIF_MWS_SIZE_128KB,              ///< Window size 128 KBytes
    RHSIF_MWS_SIZE_256KB,              ///< Window size 256 KBytes
    RHSIF_MWS_SIZE_512KB,              ///< Window size 512 KBytes
    RHSIF_MWS_SIZE_1MB,                ///< Window size 1 MBytes
    RHSIF_MWS_SIZE_2MB,                ///< Window size 2 MBytes
    RHSIF_MWS_SIZE_4MB,                ///< Window size 4 MBytes
    RHSIF_MWS_SIZE_8MB,                ///< Window size 8 MBytes
    RHSIF_MWS_SIZE_16MB,               ///< Window size 16 MBytes
    RHSIF_MWS_SIZE_32MB,               ///< Window size 32 MBytes
    RHSIF_MWS_SIZE_64MB,               ///< Window size 64 MBytes
    RHSIF_MWS_SIZE_128MB,              ///< Window size 128 MBytes
    RHSIF_MWS_SIZE_256MB,              ///< Window size 256 MBytes
    RHSIF_MWS_SIZE_512MB,              ///< Window size 512 MBytes
    RHSIF_MWS_SIZE_1GB,                ///< Window size 1 GBytes
    RHSIF_MWS_SIZE_2GB,                ///< Window size 2 GBytes
    RHSIF_MWS_SIZE_4GB                 ///< Window size 4 GBytes
} rhsif_mws_size_t;

/** RHSIF Window access permission definitions */
typedef enum e_rhsif_window_perm
{
    RHSIF_WINDOW_PERM_NONE  = 0U,      ///< No access
    RHSIF_WINDOW_PERM_READ  = 1U,      ///< Read only
    RHSIF_WINDOW_PERM_WRITE = 2U,      ///< Write only
    RHSIF_WINDOW_PERM_RW    = 3U       ///< Read and Write
} rhsif_window_perm_t;

/** RHSIF callback arguments definitions  */
typedef struct st_rhsif_callback_args
{
    rhsif_event_t event;               ///< RHSIF general event
    uint32_t      error_mask;          ///< RHSIF error bit mask
    void const  * p_context;           ///< Context provided to user during callback
} rhsif_callback_args_t;

/** RHSIF data write structure */
typedef struct st_rhsif_data_write
{
    void                * tx_data;       ///< Data to write
    uint32_t              tx_address;    ///< Address to write data
    uint32_t              data_length;   ///< Number of bytes to write
    uint32_t              offset;        ///< Offset size of data to write
    rhsif_cct_cmd_write_t cct_cmd_write; ///< Write command
} rhsif_data_write_t;

/** RHSIF data read structure */
typedef struct st_rhsif_data_read
{
    void               * rx_data;      ///< Data to read
    uint32_t             rx_address;   ///< Address to read data
    uint32_t             data_length;  ///< Number of bytes to read
    uint32_t             offset;       ///< Offset size of data to read
    rhsif_cct_cmd_read_t cct_cmd_read; ///< Read command
} rhsif_data_read_t;

/** RHSIF stream data write structure */
typedef struct st_rhsif_stream_data_write
{
    void   * tx_data;                  ///< Data to write
    uint32_t tx_address;               ///< Address to write data
    uint32_t data_length;              ///< Number of bytes to write is 16 or 32
} rhsif_stream_data_write_t;

/** RHSIF data stream read structure */
typedef struct st_rhsif_stream_data_read
{
    void   * rx_data;                  ///< Data to read
    uint32_t rx_address;               ///< Address to read data
    uint32_t data_length;              ///< Number of bytes to read is 16 or 32
} rhsif_stream_data_read_t;

/** RHSIF Configuration */
typedef struct st_rhsif_cfg
{
    /** Generic configuration */
    uint8_t unit;                                        ///< Unit number
    uint8_t channel;                                     ///< Channel number

    uint8_t   txi_ipl;                                   ///< Transmit interrupt priority
    IRQn_Type txi_irq;                                   ///< Transmit interrupt IRQ number
    uint8_t   tei_ipl;                                   ///< Transmit exception interrupt priority
    IRQn_Type tei_irq;                                   ///< Transmit exception interrupt IRQ number
    uint8_t   rxi_ipl;                                   ///< Receive interrupt priority
    IRQn_Type rxi_irq;                                   ///< Receive interrupt IRQ number
    uint8_t   rei_ipl;                                   ///< Transmit exception interrupt priority
    IRQn_Type rei_irq;                                   ///< Transmit exception interrupt IRQ number
    uint8_t   iri_ipl;                                   ///< ICLC receive interrupt priority
    IRQn_Type iri_irq;                                   ///< ICLC receive interrupt IRQ number
    uint8_t   esi_ipl;                                   ///< Error interrupt or Security interrupt priority
    IRQn_Type esi_irq;                                   ///< Error interrupt or Security interrupt IRQ number
    uint8_t   chi_ipl;                                   ///< Channel interrupt priority
    IRQn_Type chi_irq;                                   ///< Channel interrupt IRQ number
    uint8_t   str_ipl;                                   ///< Stream Interrupt priority
    IRQn_Type str_irq;                                   ///< Stream Interrupt IRQ number

    /* Configuration for RHSIF Event processing */
    void (* p_callback)(rhsif_callback_args_t * p_args); ///< Pointer to callback function
    void * p_context;                                    ///< User defined context passed into callback function

    /* Pointer to RHSIF peripheral specific configuration */
    void const * p_extend;                               ///< RHSIF hardware dependent configuration
} rhsif_cfg_t;

/** RHSIF control block.  Allocate an instance specific control block to pass into the RHSIF API calls.
 */
typedef void rhsif_ctrl_t;

/** Shared Interface definition for RHSIF */
typedef struct st_rhsif_api
{
    /** Open RHSIF device.
     *
     * @param[in,out]  p_ctrl       Pointer to the RHSIF control block. Must be declared by user. Value set here.
     * @param[in]      rhsif_cfg_t  Pointer to RHSIF configuration structure. All elements of this structure must be set by
     *                              user.
     */
    fsp_err_t (* open)(rhsif_ctrl_t * const p_ctrl, rhsif_cfg_t const * const p_cfg);

    /**
     * Select ICLC speed mode for both slave and master.
     * This function sets the RHSIF Slave to Speed Mode and automatically synchronizes the Master to the same mode.
     * The transition is performed at runtime by sending the appropriate ICLC command.
     *
     * @note: Not applicable in Slave mode. Note that this function forces the Slave TX to an Enabled state.
     * To disable it again, please call the RHSIF_ICLC_CMD_SLAVE_TX_DISABLE command.
     *
     * @param[in]  p_ctrl     Pointer to the RHSIF control block for the channel.
     * @param[in]  speed_mode Speed mode to select.
     */
    fsp_err_t (* selectSlaveSpeedMode)(rhsif_ctrl_t * const p_ctrl, rhsif_speed_select_t speed_select);

    /**
     * Send ICLC command to disable Tx port received.
     *
     * @param[in]  p_ctrl     Pointer to the RHSIF control block for the channel.
     */
    fsp_err_t (* slaveTxDisable)(rhsif_ctrl_t * const p_ctrl);

    /**
     * Sends a built-in test ICLC command to the target device
     *
     * @param[in]  p_ctrl     Pointer to the RHSIF control block for the channel.
     * @param[in]  test_mode  Built-in test ICLC command.
     */
    fsp_err_t (* testMode)(rhsif_ctrl_t * const p_ctrl, rhsif_iclc_cmd_t test_mode);

    /**
     * Performs a write operation on an RHSIF device.
     *
     * @param[in] p_ctrl        Pointer to the RHSIF control block for the channel.
     * @param[in] data_write    Pointer to the RHSIF data write structure.
     */
    fsp_err_t (* write)(rhsif_ctrl_t * const p_ctrl, rhsif_data_write_t * const data_write);

    /**
     * Performs a read operation on an RHSIF device.
     *
     * @param[in] p_ctrl       Pointer to the RHSIF control block for the channel.
     * @param[in] data_read    Pointer to the RHSIF data read structure.
     */
    fsp_err_t (* read)(rhsif_ctrl_t * const p_ctrl, rhsif_data_read_t * const data_read);

    /**
     * Performs a stream write operation on an RHSIF device.
     *
     * @param[in] p_ctrl          Pointer to the RHSIF control block for the channel.
     * @param[in] p_data_write    Pointer to the RHSIF data write structure.
     */
    fsp_err_t (* streamWrite)(rhsif_ctrl_t * const p_ctrl, rhsif_stream_data_write_t * const p_data_write);

    /**
     * Performs a stream read operation on an RHSIF device.
     *
     * @param[in] p_ctrl         Pointer to the RHSIF control block for the channel.
     * @param[in] p_data_read    Pointer to the RHSIF data read structure.
     */
    fsp_err_t (* streamRead)(rhsif_ctrl_t * const p_ctrl, rhsif_stream_data_read_t * const p_data_read);

    /**
     * Sent Event command to Target device.
     *
     * @param[in] p_ctrl        Pointer to the RHSIF control block for the channel.
     *
     */
    fsp_err_t (* eventCommand)(rhsif_ctrl_t * const p_ctrl);

    /**
     * Specify callback function and optional context pointer and working memory pointer.
     *
     * @param[in]   p_ctrl                   Pointer to the RHSIF control block for the channel.
     * @param[in]   p_callback               Callback function
     * @param[in]   p_context                Pointer to send to callback function
     * @param[in]   p_callback_memory        Pointer to volatile memory where callback structure can be allocated.
     *                                       Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(rhsif_ctrl_t * const p_ctrl, void (* p_callback)(rhsif_callback_args_t *),
                              void * const p_context, rhsif_callback_args_t * const p_callback_memory);

    /**
     * Reconfigure the window setting for RHSIF driver.
     *
     * @param[in]   p_ctrl                   Pointer to the RHSIF control block for the channel.
     * @param[in]   window_id                Window ID
     * @param[in]   start_address            Start address for window
     * @param[in]   window_size              Window size
     * @param[in]   window_permission        Window access permission
     */
    fsp_err_t (* windowReconfig)(rhsif_ctrl_t * const p_ctrl, rhsif_window_id_t window_id, uint32_t start_address,
                                 rhsif_mws_size_t window_size, rhsif_window_perm_t window_permission);

    /** Close RHSIF device.
     *
     * @param[in]   p_ctrl    Pointer to the RHSIF control block.
     */
    fsp_err_t (* close)(rhsif_ctrl_t * const p_ctrl);
} rhsif_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_rhsif_instance
{
    rhsif_ctrl_t      * p_ctrl;        ///< Pointer to the control structure for this instance
    rhsif_cfg_t const * p_cfg;         ///< Pointer to the configuration structure for this instance
    rhsif_api_t const * p_api;         ///< Pointer to the API structure for this instance
} rhsif_instance_t;

/** @} (end defgroup RHSIF_API) */

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif
