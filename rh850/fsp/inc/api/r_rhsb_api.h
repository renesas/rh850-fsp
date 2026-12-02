/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_RHSB_API_H
#define R_RHSB_API_H

/*******************************************************************************************************************//**
 * @ingroup RENESAS_CONNECTIVITY_INTERFACES
 * @defgroup RHSB_API RHSB Interface
 * @brief Interface for RHSB communications.
 *
 * @section RHSB_API_SUMMARY Summary
 * Provides a common interface for communication using the RHSB (Renesas High-Speed Serial Bus) protocol,
 * supporting both MSC Standard and MSC Plus protocol modes.
 *
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Events for the RHSB callback */
typedef enum e_rhsb_event
{
    RHSB_EVENT_DOWNSTREAM_DATA_TX_START         = 0x01,    ///< Downstream data frame transmission started
    RHSB_EVENT_DOWNSTREAM_DATA_TX_COMPLETE      = 0x02,    ///< Downstream data frame transmission completed
    RHSB_EVENT_DOWNSTREAM_COMMAND_TX_START      = 0x04,    ///< Downstream command frame transmission started
    RHSB_EVENT_DOWNSTREAM_COMMAND_TX_COMPLETE   = 0x08,    ///< Downstream command frame transmission completed
    RHSB_EVENT_DOWNSTREAM_EMERGENCY_TX_COMPLETE = 0x10,    ///< Downstream emergency frame transmission completed
    RHSB_EVENT_DOWNSTREAM_EMERGENCY_DETECTED    = 0x20,    ///< Downstream emergency status event detected
    RHSB_EVENT_UPSTREAM_COMMAND_RX_COMPLETE     = 0x40,    ///< Upstream command frame reception completed
    RHSB_EVENT_UPSTREAM_DATA_RX_COMPLETE        = 0x80,    ///< Upstream data frame reception completed
    RHSB_EVENT_UPSTREAM_EXT_INT_0               = 0x100,   ///< Upstream external interrupt 0 detected (MSC Plus)
    RHSB_EVENT_UPSTREAM_EXT_INT_1               = 0x200,   ///< Upstream external interrupt 1 detected (MSC Plus)
    RHSB_EVENT_UPSTREAM_COMMAND_RX_CANCELLED    = 0x400,   ///< Upstream command frame reception was cancelled
    RHSB_EVENT_UPSTREAM_COMMAND_LOST_ERROR      = 0x800,   ///< Upstream command data lost error
    RHSB_EVENT_UPSTREAM_COMMAND_PARITY_ERROR    = 0x1000,  ///< Upstream command parity error
    RHSB_EVENT_UPSTREAM_COMMAND_FRAMING_ERROR   = 0x2000,  ///< Upstream command framing error
    RHSB_EVENT_UPSTREAM_FRAME_LOST_ERROR        = 0x4000,  ///< Upstream frame lost error
    RHSB_EVENT_UPSTREAM_MANCHESTER_ERROR        = 0x8000,  ///< Upstream Manchester decoding error
    RHSB_EVENT_UPSTREAM_FRAME_LENGTH_ERROR      = 0x10000, ///< Upstream frame length error
    RHSB_EVENT_UPSTREAM_TIMEOUT                 = 0x20000, ///< Upstream reception timeout error
    RHSB_EVENT_UPSTREAM_PARITY_ERROR            = 0x40000, ///< Upstream data parity error
    RHSB_EVENT_UPSTREAM_FRAMING_ERROR           = 0x80000  ///< Upstream data framing error
} rhsb_event_t;

/** Common callback parameter definition */
typedef struct st_rhsb_callback_args
{
    uint32_t     channel;              ///< Device channel number
    rhsb_event_t event;                ///< Event code
    void       * p_context;            ///< Context provided to user during callback
} rhsb_callback_args_t;

/** RHSB configuration parameter definition */
typedef struct st_rhsb_cfg
{
    uint8_t channel;                                    ///< Device channel number

    void (* p_callback)(rhsb_callback_args_t * p_args); ///< Pointer to user callback function
    void * p_context;                                   ///< User defined context passed to callback function

    IRQn_Type int_line0_irq;                            ///< Interrupt line 0 IRQ number (downstream data)
    uint8_t   int_line0_ipl;                            ///< Interrupt line 0 priority (downstream data)
    IRQn_Type int_line1_irq;                            ///< Interrupt line 1 IRQ number (downstream command)
    uint8_t   int_line1_ipl;                            ///< Interrupt line 1 priority (downstream command)
    IRQn_Type int_line2_irq;                            ///< Interrupt line 2 IRQ number (downstream emergency)
    uint8_t   int_line2_ipl;                            ///< Interrupt line 2 priority (downstream emergency)
    IRQn_Type int_line3_irq;                            ///< Interrupt line 3 IRQ number (upstream command)
    uint8_t   int_line3_ipl;                            ///< Interrupt line 3 priority (upstream command)
    IRQn_Type int_line4_irq;                            ///< Interrupt line 4 IRQ number (upstream error)
    uint8_t   int_line4_ipl;                            ///< Interrupt line 4 priority (upstream error)
    IRQn_Type int_line5_irq;                            ///< Interrupt line 5 IRQ number (upstream data)
    uint8_t   int_line5_ipl;                            ///< Interrupt line 5 priority (upstream data)
    IRQn_Type int_line6_irq;                            ///< Interrupt line 6 IRQ number (upstream ext interrupt 0)
    uint8_t   int_line6_ipl;                            ///< Interrupt line 6 priority (upstream ext interrupt 0)
    IRQn_Type int_line7_irq;                            ///< Interrupt line 7 IRQ number (upstream ext interrupt 1)
    uint8_t   int_line7_ipl;                            ///< Interrupt line 7 priority (upstream ext interrupt 1)

    void const * p_extend;                              ///< Extended RHSB hardware dependent configuration
} rhsb_cfg_t;

/** RHSB control block.  Allocate an instance specific control block to pass into the RHSB API calls.
 */
typedef void rhsb_ctrl_t;

/** Interface definition for RHSB */
typedef struct st_rhsb_api
{
    /** Opens the RHSB driver and initializes the hardware.
     * May return FSP_ERR_TIMEOUT if the hardware does not acknowledge the state transition.
     *
     * @param[in] p_ctrl    Pointer to control block. Must be declared by user. Elements are set here.
     * @param[in] p_cfg     Pointer to configuration structure.
     */
    fsp_err_t (* open)(rhsb_ctrl_t * const p_ctrl, rhsb_cfg_t const * const p_cfg);

    /** Starts RHSB communication.
     * May return FSP_ERR_TIMEOUT if the hardware does not acknowledge the state transition.
     *
     * @param[in] p_ctrl    Pointer to control block set in rhsb_api_t::open call.
     */
    fsp_err_t (* start)(rhsb_ctrl_t * const p_ctrl);

    /** Stops RHSB communication.
     *
     * @param[in] p_ctrl    Pointer to control block set in rhsb_api_t::open call.
     */
    fsp_err_t (* stop)(rhsb_ctrl_t * const p_ctrl);

    /** Reconfigures RHSB frame bit counts.
     *
     * @param[in] p_ctrl       Pointer to control block set in rhsb_api_t::open call.
     * @param[in] p_reconfig   Pointer to reconfiguration settings (rhsb_reconfiguration_t, declared in r_rhsb.h).
     */
    fsp_err_t (* reconfiguration)(rhsb_ctrl_t * const p_ctrl, void const * const p_reconfig);

    /** Performs a downstream data write operation.
     *
     * Before Start, this preloads one payload frame when the selected mode allows preload.
     * Preload does not start transmission, set busy state, enable transaction interrupts, or generate callbacks.
     * After Start, this queues a runtime write and reports completion through
     * RHSB_EVENT_DOWNSTREAM_DATA_TX_COMPLETE.
     *
     * @param[in] p_ctrl    Pointer to control block set in rhsb_api_t::open call.
     * @param[in] p_data    Pointer to one or more logical downstream payload frames.
     * @param[in] length    Number of data frames to write. Preload before Start accepts exactly one frame.
     */
    fsp_err_t (* downstreamWrite)(rhsb_ctrl_t * const p_ctrl, void const * p_data, uint32_t const length);

    /** Performs a downstream command write operation.
     *
     * @param[in] p_ctrl      Pointer to control block set in rhsb_api_t::open call.
     * @param[in] p_command   Pointer to the downstream command data.
     * @param[in] length      Number of commands to write.
     */
    fsp_err_t (* downstreamCommandWrite)(rhsb_ctrl_t * const p_ctrl, void const * const p_command,
                                         uint32_t const length);

    /** Reads received upstream command data. MSC Standard does not have a separate upstream command receive path.
     *
     * @param[in]  p_ctrl      Pointer to control block set in rhsb_api_t::open call.
     * @param[out] p_command   Pointer to the location to store upstream command data.
     */
    fsp_err_t (* upstreamCommandRead)(rhsb_ctrl_t * const p_ctrl, void * const p_command);

    /** Reads received upstream data.
     *
     * @param[in]  p_ctrl   Pointer to control block set in rhsb_api_t::open call.
     * @param[out] p_data   Pointer to the location to store upstream data. In MSC Standard mode, the buffer
     *                      receives 1 byte for an 8-bit upstream frame or 2 little-endian bytes for a 12-bit
     *                      upstream frame.
     */
    fsp_err_t (* upstreamRead)(rhsb_ctrl_t * const p_ctrl, void * const p_data);

    /** Updates the user callback and context.
     *
     * @param[in] p_ctrl              Pointer to control block set in rhsb_api_t::open call.
     * @param[in] p_callback          Pointer to callback function. Set to NULL to disable callbacks.
     * @param[in] p_context           Pointer to user context.
     * @param[in] p_callback_memory   Pointer to callback argument memory. Set to NULL if not needed.
     */
    fsp_err_t (* callbackSet)(rhsb_ctrl_t * const p_ctrl, void (* p_callback)(rhsb_callback_args_t * p_args),
                              void const * const p_context, rhsb_callback_args_t * const p_callback_memory);

    /** Closes the driver and releases the RHSB device.
     *
     * @param[in] p_ctrl    Pointer to control block set in rhsb_api_t::open call.
     */
    fsp_err_t (* close)(rhsb_ctrl_t * const p_ctrl);
} rhsb_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_rhsb_instance
{
    rhsb_ctrl_t      * p_ctrl;         ///< Pointer to the control structure for this instance
    rhsb_cfg_t const * p_cfg;          ///< Pointer to the configuration structure for this instance
    rhsb_api_t const * p_api;          ///< Pointer to the API structure for this instance
} rhsb_instance_t;

/*******************************************************************************************************************//**
 * @} (end defgroup RHSB_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_RHSB_API_H */
