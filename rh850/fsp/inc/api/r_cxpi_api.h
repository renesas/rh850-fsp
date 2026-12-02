/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_CXPI_API_H
#define R_CXPI_API_H

/*******************************************************************************************************************//**
 * @ingroup RENESAS_CONNECTIVITY_INTERFACES
 * @defgroup CXPI_API CXPI Interface
 * @brief Interface for CXPI communications.
 *
 * @section CXPI_INTERFACE_SUMMARY Summary
 * The CXPI interface provides common APIs for CXPI HAL drivers. The CXPI interface supports the following features:
 *  - Half-duplex master or slave CXPI communication
 *  - Transfer Mode PWM or NRZ
 *  - Interrupt driven transmit/receive processing
 *  - Callback function with returned event code and data
 *  - CRC Error detection and validation
 *
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Includes board and MCU related header files. */
#include "bsp_api.h"
#include "r_transfer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** CXPI driver node */
typedef enum e_cxpi_node
{
    CXPI_NODE_SLAVE  = 0U,             ///< Slave mode
    CXPI_NODE_MASTER = 1U,             ///< Master mode
} cxpi_node_t;

/** CXPI transfer mode */
typedef enum e_cxpi_transfer_mode
{
    CXPI_TRANSFER_MODE_PWM = 0U,       ///< PWM basis
    CXPI_TRANSFER_MODE_NRZ = 1U,       ///< UART format
} cxpi_transfer_mode_t;

/** CXPI access trigger method */
typedef enum e_cxpi_access_method
{
    CXPI_ACCESS_METHOD_EVENT   = 0U,   ///< Event trigger method
    CXPI_ACCESS_METHOD_POLLING = 1U,   ///< Polling method
} cxpi_access_method_t;

/** CXPI Frame */
typedef enum e_cxpi_transfer
{
    CXPI_TRANSFER_PID_TX_RESPONSE_RX = 0U, ///< Transmit PID , Receive Response
    CXPI_TRANSFER_PID_TX_RESPONSE_TX = 1U, ///< Transmit PID , Transmit Response
    CXPI_TRANSFER_PID_RX_RESPONSE_TX = 2U, ///< Receive PID , Transmit Response
    CXPI_TRANSFER_PID_RX_RESPONSE_RX = 3U, ///< Receive PID , Receive Response
    CXPI_TRANSFER_TX_PTYPE           = 4U, ///< Master Transmit PTYPE
    CXPI_TRANSFER_AUTO_RESPONSE      = 5U, ///< Update Auto Response frame
} cxpi_transfer_t;

/** CXPI Event codes */
typedef enum e_cxpi_event
{
    CXPI_EVENT_PID_TX           = 1U << 0,  ///< PID transmission completion interrupt mask
    CXPI_EVENT_FRAME_TX         = 1U << 1,  ///< Frame transmission completion interrupt mask
    CXPI_EVENT_PTYPE_TX         = 1U << 3,  ///< PTYPE transmission completion interrupt mask
    CXPI_EVENT_REQUEST_TXDATA   = 1U << 4,  ///< Transmission data setting request interrupt mask
    CXPI_EVENT_PID_RX           = 1U << 8,  ///< PID reception completion interrupt mask
    CXPI_EVENT_FRAME_RX         = 1U << 9,  ///< Frame reception completion interrupt mask
    CXPI_EVENT_PTYPE_RX         = 1U << 11, ///< PTYPE reception completion interrupt mask
    CXPI_EVENT_REQUEST_RXDATA   = 1U << 12, ///< Received data save request interrupt mask
    CXPI_EVENT_PTYPE_VALID      = 1U << 13, ///< PTYPE valid period completion interrupt mask
    CXPI_EVENT_SLEEP_TRANSITION = 1U << 14, ///< Sleep transition completion interrupt mask
    CXPI_EVENT_ERROR_DETECT     = 1U << 15, ///< Error detection interrupt mask
    CXPI_EVENT_NONE             = 0xFFU,
} cxpi_event_t;

/** CXPI Frame Information Setting  */
typedef union u_cxpi_frame_info
{
    uint16_t frame_info_u16;
    struct
    {
        uint16_t counter       : 2;    ///< Counter setting, Indicate the continuity of frames
        uint16_t sleep_enable  : 1;    ///< Sleep indicator setting
        uint16_t wakeup_enable : 1;    ///< Wakeup indicator setting
        uint16_t dlc1          : 4;    ///< Normal data length setting 0-12, setting 0xF for Long frame
        uint16_t dlc2          : 8;    ///< Extended frame data length setting
    } frame_info_b;
} cxpi_frame_info_t;

/** CXPI Transfer Parameters */
typedef struct st_cxpi_transfer_params
{
    uint8_t           id;              ///< The unprotected frame ID associated with the information frame transfer
    uint8_t         * p_tx_buff;       ///< Pointer to tx buffer is declared by user
    uint8_t         * p_rx_buff;       ///< Pointer to rx buffer is declared by user
    cxpi_transfer_t   transfer_dir;    ///< Transfer Direction for PID and Response
    cxpi_frame_info_t frame_inf;       ///< Frame Information
} cxpi_transfer_params_t;

/** CXPI Callback Arguments */
typedef struct st_cxpi_callback_arg
{
    uint32_t     channel;              ///< Channel number
    cxpi_event_t event;                ///< Event code

    /** For CXPI slave: Contains the most recently received protected identifier
     * For CXPI master: Contains the most recently transmitted protected identifier.
     */
    uint8_t pid;

    /** Transmission/Reception crc. */
    uint16_t crc;

    void const * p_context;            ///< Context provided to user during callback
} cxpi_callback_args_t;

/** CXPI configuration block */
typedef struct st_cxpi_cfg
{
    /* CXPI generic configuration */
    uint8_t              channel;                       ///< Select a channel corresponding to the channel number of the hardware.
    cxpi_node_t          node;                          ///< Driver node (master or slave)
    cxpi_transfer_mode_t transfer_mode;                 ///< Driver transfer_mode (PWM or NRZ)
    cxpi_access_method_t access_method;                 ///< CXPI access method (Event Trigger or Polling )
    uint8_t              txi_ipl;                       ///< Transmit interrupt priority
    IRQn_Type            txi_irq;                       ///< Transmit interrupt IRQ number
    uint8_t              rxi_ipl;                       ///< Receive interrupt priority
    IRQn_Type            rxi_irq;                       ///< Receive interrupt IRQ number
    uint8_t              eri_ipl;                       ///< Error interrupt priority
    IRQn_Type            eri_irq;                       ///< Error interrupt IRQ number

    /** Transfer API support */
    transfer_instance_t const * p_transfer_tx;          ///< Transfer instance for CXPI transmit. Set to NULL if unused.
    transfer_instance_t const * p_transfer_rx;          ///< Transfer instance for CXPI receive. Set to NULL if unused.

    /* Configuration for CXPI Event processing */
    void (* p_callback)(cxpi_callback_args_t * p_args); ///< Pointer to callback function
    void const * p_context;                             ///< User defined context passed into callback function

    /* Pointer to CXPI peripheral specific configuration */
    void const * p_extend;                              ///< CXPI hardware dependent configuration
} cxpi_cfg_t;

/** CXPI control block.  Allocate an instance specific control block to pass into the CXPI API calls.
 */
typedef void cxpi_ctrl_t;

/** Interface definition for CXPI */
typedef struct st_cxpi_api
{
    /** Open CXPI device.  Transmission and reception of CXPI frames is enabled upon successful return from this function.
     *
     * @param[in,out]  p_ctrl     Pointer to the CXPI control block.  Must be declared by user.  Value set here.
     * @param[in]      p_cfg      Pointer to CXPI configuration structure.  All elements of this structure must be set by
     *                            user.
     */
    fsp_err_t (* open)(cxpi_ctrl_t * const p_ctrl, cxpi_cfg_t const * const p_cfg);

    /** Write function for CXPI device
     *
     * @param[in,out]   p_ctrl               Pointer to the CXPI control block.
     * @param[in]       p_transfer_params    Pointer to parameters required for the write transaction.
     */
    fsp_err_t (* write)(cxpi_ctrl_t * const p_ctrl, const cxpi_transfer_params_t * const p_transfer_params);

    /** Read function for CXPI device
     *
     * @param[in,out]   p_ctrl               Pointer to the CXPI control block.
     * @param[in]       p_transfer_params    Pointer to parameters required for the read transaction.
     */
    fsp_err_t (* read)(cxpi_ctrl_t * const p_ctrl, const cxpi_transfer_params_t * const p_transfer_params);

    /** Wake function for CXPI device
     *
     * @param[in,out]   p_ctrl               Pointer to the CXPI control block.
     */
    fsp_err_t (* wake)(cxpi_ctrl_t * const p_ctrl);

    /** Turn CXPI Master to Sleep Mode and stop Clock
     *
     * @param[in,out]   p_ctrl               Pointer to the CXPI control block.
     */
    fsp_err_t (* sleep)(cxpi_ctrl_t * const p_ctrl);

    /** Abort Transmission in CXPI device
     *
     * @param[in]   p_ctrl                   Pointer to the CXPI control block for the channel.
     * @param[in]   p_transfer_params        Pointer to parameters required for the read transaction.
     */
    fsp_err_t (* communicationAbort)(cxpi_ctrl_t * const p_ctrl);

    /** Specify callback function and optional context pointer and working memory pointer.
     *
     * @param[in]   p_ctrl                   Pointer to the CXPI control block.
     * @param[in]   p_callback               Callback function
     * @param[in]   p_context                Pointer to send to callback function
     * @param[in]   p_callback_memory        Pointer to volatile memory where callback structure can be allocated.
     *                                       Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(cxpi_ctrl_t * const p_ctrl, void (* p_callback)(cxpi_callback_args_t *),
                              void const * const p_context, cxpi_callback_args_t * const p_callback_memory);

    /** Close CXPI device.
     *
     * @param[in]   p_ctrl                  Pointer to the CXPI control block.
     */
    fsp_err_t (* close)(cxpi_ctrl_t * const p_ctrl);
} cxpi_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_cxpi_instance
{
    cxpi_ctrl_t      * p_ctrl;         ///< Pointer to the control structure for this instance
    cxpi_cfg_t const * p_cfg;          ///< Pointer to the configuration structure for this instance
    cxpi_api_t const * p_api;          ///< Pointer to the API structure for this instance
} cxpi_instance_t;

/******************************************************************************************************************//**
 * @} (end addtogroup R_CXPI_API_H)
 *********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif
