/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_can_transport.h"                                 /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define     CAN_TRANSPORT_OPEN                  (0x43545050U) // "CTPP" in ASCII

#define CAN_TRANSPORT_INVALID_CONNECTION_NUM    (0xFFU)

/* ISO-TP configuration for header */
#define CAN_TRANSPORT_NIBBLE_MASK               (0x0FU)
#define CAN_TRANSPORT_BYTE_MASK                 (0xFFU)
#define CAN_TRANSPORT_PCI_TYPE_SHIFT            (4U)
#define CAN_TRANSPORT_PCI_TYPE_SF               (0x0U)
#define CAN_TRANSPORT_PCI_TYPE_FF               (0x1U)
#define CAN_TRANSPORT_PCI_TYPE_CF               (0x2U)
#define CAN_TRANSPORT_PCI_TYPE_FC               (0x3U)

#define CAN_TRANSPORT_FC_MIN_LEN                (3U)
#define CAN_TRANSPORT_FC_FS_CTS                 (0x0U)
#define CAN_TRANSPORT_FC_FS_WAIT                (0x1U)
#define CAN_TRANSPORT_FC_FS_OVFLW               (0x2U)
#define CAN_TRANSPORT_3_BYTES_TO_BIT            (24U)
#define CAN_TRANSPORT_BYTE_TO_BIT               (8U)
#define CAN_TRANSPORT_PCI_EQ_FF_BYTES           (6U)
#define CAN_TRANSPORT_PCI_NON_EQ_FF_BYTES       (2U)
#define CAN_TRANSPORT_MILLI_TO_MICRO_SECOND     (1000U)
#define CAN_TRANSPORT_ISO_STMIN_MS              (0x7FU)
#define CAN_TRANSPORT_ISO_STMIN_US_MIN          (0xF1U)
#define CAN_TRANSPORT_ISO_STMIN_US_MAX          (0xF9U)
#define CAN_TRANSPORT_ISO_STMIN_US_STEP         (100U)
#define CAN_TRANSPORT_ISO_STMIN_US_BASE         (0xF0U)
#define CAN_TRANSPORT_DL_NON_ESCAPE_SEQUENCE    (4095U)
#define CAN_TRANSPORT_CC_MAX_DLC                (8U)
#define CAN_TRANSPORT_FD_MAX_DLC                (64U)

#define CAN_TRANSPORT_TX_LABEL_CONN_MASK        (0xFFU)
#define CAN_TRANSPORT_TX_LABEL_TYPE_SHIFT       (8U)
#define CAN_TRANSPORT_TX_LABEL_TYPE_MASK        (0xFFU)

#define CAN_TRANSPORT_TX_LABEL_MAKE(conn_id, type) /* PRQA S 3472 # Advisory D-4.9 */ \
    ((((uint32_t) (type)) << CAN_TRANSPORT_TX_LABEL_TYPE_SHIFT) | ((uint32_t) (conn_id)))

#define CAN_TRANSPORT_TX_LABEL_GET_CONN(label)     /* PRQA S 3472 # Advisory D-4.9 */ \
    ((uint8_t) ((label) & CAN_TRANSPORT_TX_LABEL_CONN_MASK))

#define CAN_TRANSPORT_TX_LABEL_GET_TYPE(label)     /* PRQA S 3472 # Advisory D-4.9 */ \
    ((uint8_t) (((label) >> CAN_TRANSPORT_TX_LABEL_TYPE_SHIFT) & CAN_TRANSPORT_TX_LABEL_TYPE_MASK))

#define CAN_TRANSPORT_TX_LABEL_TYPE_SF       (1U)
#define CAN_TRANSPORT_TX_LABEL_TYPE_FF       (2U)
#define CAN_TRANSPORT_TX_LABEL_TYPE_CF       (3U)
#define CAN_TRANSPORT_TX_LABEL_TYPE_FC       (4U)

/* TX session "waiting_fc" states: what the transmitter is currently waiting for. */
#define CAN_TRANSPORT_TX_WAIT_NONE           (0U) ///< Not waiting (idle / cleared)
#define CAN_TRANSPORT_TX_WAIT_FC             (1U) ///< Waiting for a Flow Control (FC) frame from the receiver
#define CAN_TRANSPORT_TX_WAIT_CONFIRM        (2U) ///< Waiting for the CAN driver transmit confirmation

#define CAN_TP_PF_NORMAL_FIXED_PHYSICAL      (0xDAU)
#define CAN_TP_PF_NORMAL_FIXED_FUNCTIONAL    (0xDBU)

#define CAN_TP_PF_MIXED_PHYSICAL             (0xCEU)
#define CAN_TP_PF_MIXED_FUNCTIONAL           (0xCDU)

/* ISO 15765-2 extended (29-bit) CAN ID field layout for normal-fixed / mixed addressing.
 * Layout (MSB..LSB): [priority byte][PDU format][target address][source address]. */
#define CAN_TP_29BIT_PRIORITY                (0x18U) ///< Priority byte (priority 6) placed in bits 31..24
#define CAN_TP_29BIT_PRIORITY_SHIFT          (24U)   ///< Bit position of the priority byte
#define CAN_TP_29BIT_PDU_FORMAT_SHIFT        (16U)   ///< Bit position of the PDU Format (N_TAtype) byte
#define CAN_TP_29BIT_TARGET_ADDR_SHIFT       (8U)    ///< Bit position of the Target Address (N_TA) byte
#define CAN_TP_29BIT_SOURCE_ADDR_SHIFT       (0U)    ///< Bit position of the Source Address (N_SA) byte

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Action requested by an RX scan helper to control the connection-scan loop in rm_can_transport_handle_rx(). */
typedef enum e_can_transport_rx_scan_action /* PRQA S 3213, 1536 # Advisory R-2.4 */
{
    CAN_TRANSPORT_RX_SCAN_CONTINUE,         ///< Skip to the next connection.
    CAN_TRANSPORT_RX_SCAN_BREAK,            ///< Stop scanning connections.
} can_transport_rx_scan_action_t;

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void      rm_can_transport_close_all(can_transport_instance_ctrl_t * p_ctrl);
static fsp_err_t rm_can_transport_config_session(can_transport_instance_ctrl_t      * p_ctrl,
                                                 can_transport_extended_cfg_t const * p_extend,
                                                 uint8_t                              connection_id);
static bool rm_can_transport_cfifo_check(
    can_transport_connection_cfg_t const * p_connection_cfg,
    can_cfg_t const                      * p_can_config);
static fsp_err_t rm_can_transport_config_check(
    can_transport_connection_cfg_t const * p_connection_cfg,
    can_transport_driver_cfg_t const     * p_driver_config);
static uint16_t rm_can_transport_timeout_to_ticks(can_transport_instance_ctrl_t const * p_ctrl,
                                                  uint16_t                              time_value,
                                                  can_transport_timeout_unit_t          unit);
static uint16_t rm_can_transport_stmin_to_ticks(can_transport_instance_ctrl_t const * p_ctrl,
                                                uint8_t                               stmin);
static can_transport_frame_type_t rm_can_transport_detect_ft(uint8_t pci0);
static inline uint8_t             rm_can_transport_pci_offset(can_transport_addr_mode_t mode);
static inline uint8_t             rm_can_transport_payload_max(uint8_t max_dlc, uint8_t offset);
static inline uint8_t             rm_can_transport_ff_payload_max(uint8_t max_dlc, uint8_t offset);
static bool                       rm_can_transport_can_dl_valid(uint8_t can_dl);
static uint32_t                   rm_can_transport_ff_dl_min(uint8_t tx_dl, can_transport_addr_mode_t addr_mode);
static uint32_t                   rm_can_transport_build_29bit_can_id(uint8_t pdu_format,
                                                                      uint8_t target_addr,
                                                                      uint8_t source_addr);
static void rm_can_transport_calculate_id(can_transport_instance_ctrl_t        * p_ctrl,
                                          can_transport_connection_cfg_t const * p_can_connection,
                                          uint8_t                                connection_id);
static void rm_can_transport_calculate_normal_fixed_id(can_transport_instance_ctrl_t        * p_ctrl,
                                                       can_transport_connection_cfg_t const * p_can_connection,
                                                       uint8_t                                connection_id);
static void rm_can_transport_calculate_mixed_id(can_transport_instance_ctrl_t        * p_ctrl,
                                                can_transport_connection_cfg_t const * p_can_connection,
                                                uint8_t                                connection_id);
static void rm_can_transport_invoke_cb(can_transport_instance_ctrl_t * p_ctrl,
                                       can_transport_event_t           event,
                                       uint8_t                         connection_id,
                                       can_transport_err_t             err);
static void rm_can_transport_tx_reset(can_transport_tx_session_t * p_tx_session);
static void rm_can_transport_rx_reset(can_transport_rx_session_t * p_rx_session);
static bool rm_can_transport_rx_ready(
    can_transport_connection_cfg_t const * p_can_connection);
static void rm_can_transport_rx_request_cts(can_transport_instance_ctrl_t        * p_ctrl,
                                            can_transport_rx_session_t           * p_rx_session,
                                            can_transport_connection_cfg_t const * p_can_connection);
static uint8_t rm_can_transport_find_conn_index(can_transport_instance_ctrl_t * p_ctrl,
                                                uint8_t                         connection_id);
static fsp_err_t rm_can_transport_tx_send_sf(can_transport_instance_ctrl_t        * p_ctrl,
                                             can_transport_tx_session_t           * p_tx_session,
                                             can_transport_connection_cfg_t const * p_can_connection);
static fsp_err_t rm_can_transport_tx_send_ff(can_transport_instance_ctrl_t        * p_ctrl,
                                             can_transport_tx_session_t           * p_tx_session,
                                             can_transport_connection_cfg_t const * p_can_connection);
static fsp_err_t rm_can_transport_tx_send_cf(can_transport_instance_ctrl_t        * p_ctrl,
                                             can_transport_tx_session_t           * p_tx_session,
                                             can_transport_connection_cfg_t const * p_can_connection);
static void rm_can_transport_tx_process_fc(can_transport_instance_ctrl_t        * p_ctrl,
                                           can_transport_tx_session_t           * p_tx_session,
                                           can_transport_connection_cfg_t const * p_can_connection,
                                           uint8_t const                        * p_data);
static fsp_err_t rm_can_transport_rx_send_fc(can_transport_instance_ctrl_t        * p_ctrl,
                                             can_transport_rx_session_t           * p_rx_session,
                                             can_transport_connection_cfg_t const * p_can_connection,
                                             uint8_t                                fc_fs);
static void rm_can_transport_rx_handle_sf(can_transport_instance_ctrl_t        * p_ctrl,
                                          can_transport_rx_session_t           * p_rx_session,
                                          can_transport_connection_cfg_t const * p_can_connection,
                                          uint8_t const                        * p_data,
                                          uint8_t                                dlc);
static void rm_can_transport_rx_handle_cf(can_transport_instance_ctrl_t        * p_ctrl,
                                          can_transport_rx_session_t           * p_rx_session,
                                          can_transport_connection_cfg_t const * p_can_connection,
                                          uint8_t const                        * p_data,
                                          uint8_t                                dlc);
static void rm_can_transport_rx_handle_ff(can_transport_instance_ctrl_t        * p_ctrl,
                                          can_transport_rx_session_t           * p_rx_session,
                                          can_transport_connection_cfg_t const * p_can_connection,
                                          uint8_t const                        * p_data,
                                          uint8_t                                dlc);
static void rm_can_transport_call_callback(can_transport_instance_ctrl_t * p_ctrl,
                                           can_transport_callback_args_t * p_args);
static bool rm_can_transport_rx_try_process_fc(can_transport_instance_ctrl_t        * p_ctrl,
                                               can_transport_tx_session_t           * p_tx_session,
                                               can_transport_connection_cfg_t const * p_can_connection,
                                               can_frame_t const                    * p_frame);
static can_transport_rx_scan_action_t rm_can_transport_rx_dispatch_data(can_transport_instance_ctrl_t        * p_ctrl,
                                                                        can_transport_extended_cfg_t const   * p_extend,
                                                                        can_transport_rx_session_t           * p_rx_session,
                                                                        can_transport_tx_session_t const     * p_tx_session,
                                                                        can_transport_connection_cfg_t const * p_can_connection,
                                                                        can_frame_t const                    * p_frame);
static void rm_can_transport_handle_fc_tx_complete(can_transport_rx_session_t * p_rx_session);
void        rm_can_transport_can_callback(can_callback_args_t * p_arg);
static void rm_can_transport_handle_tx(can_callback_args_t * p_can_args);
static void rm_can_transport_handle_rx(can_callback_args_t * p_can_args);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/
can_transport_api_t const g_can_transport_on_can_transport = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open               = &RM_CAN_TRANSPORT_Open,
    .close              = &RM_CAN_TRANSPORT_Close,
    .write              = &RM_CAN_TRANSPORT_Write,
    .read               = &RM_CAN_TRANSPORT_Read,
    .registerConnection = &RM_CAN_TRANSPORT_RegisterConnection,
    .modeTransition     = &RM_CAN_TRANSPORT_ModeTransition,
    .callbackSet        = &RM_CAN_TRANSPORT_CallbackSet,
    .mainFunction       = &RM_CAN_TRANSPORT_MainFunction,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup CAN_TRANSPORT
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the CAN Transport module. Implements @ref can_transport_api_t::open.
 *
 * @retval FSP_SUCCESS                  CAN Transport Driver successfully configured.
 * @retval FSP_ERR_ALREADY_OPEN         Module is already open
 * @retval FSP_ERR_ASSERTION            Null pointer in the configuration
 * @retval FSP_ERR_INVALID_DATA         A connection is configured with invalid data
 * @retval FSP_ERR_INVALID_MODE         A connection is configured with an invalid mode
 * @retval FSP_ERR_INVALID_ARGUMENT     A connection is configured with an invalid addressing or Common FIFO setting
 *
 **********************************************************************************************************************/
fsp_err_t RM_CAN_TRANSPORT_Open (can_transport_ctrl_t * const p_api_ctrl, can_transport_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    can_transport_instance_ctrl_t      * p_ctrl;
    can_transport_extended_cfg_t const * p_extend;

#if CAN_TRANSPORT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_api_ctrl);
    FSP_ASSERT(p_cfg);
    FSP_ASSERT(p_cfg->p_extend);
    p_extend = (can_transport_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(p_extend->p_drivers);
    FSP_ASSERT(p_extend->p_drivers->p_can_instance);
    FSP_ASSERT(p_extend->p_connections_cfg);
    FSP_ASSERT(p_extend->p_connections_cfg->p_connections);
    FSP_ASSERT(p_extend->p_connections_cfg->num_connection); /* PRQA S 3344 # DP_MSR_R-14.4_UC1 */
    FSP_ASSERT(p_extend->tick_period_ms);                    /* PRQA S 3344 # DP_MSR_R-14.4_UC1 */
    FSP_ASSERT(p_extend->p_tx_session);
    FSP_ASSERT(p_extend->p_rx_session);
    FSP_ASSERT(p_extend->p_can_tx_frame);
    FSP_ASSERT(p_extend->p_can_rx_frame);

    p_ctrl = (can_transport_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    /* Check driver is opened */
    FSP_ERROR_RETURN(CAN_TRANSPORT_OPEN != p_ctrl->open, FSP_ERR_ALREADY_OPEN);
#else
    p_ctrl   = (can_transport_instance_ctrl_t *) p_api_ctrl;           /* PRQA S 0316 # Advisory R-11.5 */
    p_extend = (can_transport_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Store control variable */
    p_ctrl->p_cfg = p_cfg;

    p_ctrl->mode  = CAN_TRANSPORT_MODE_IDLE;
    p_ctrl->p_can = p_extend->p_drivers->p_can_instance;

    /* Reset CAN transmit buffer */
    p_ctrl->p_can_tx_frame = p_extend->p_can_tx_frame;
    (void) memset(p_ctrl->p_can_tx_frame, 0, sizeof(can_frame_t));

    /* Reset CAN receive buffer */
    p_ctrl->p_can_rx_frame = p_extend->p_can_rx_frame;
    (void) memset(p_ctrl->p_can_rx_frame, 0, sizeof(can_frame_t));

    /* Reset CAN transmit session */
    p_ctrl->p_tx_session = p_extend->p_tx_session;
    (void) memset(p_ctrl->p_tx_session, 0, sizeof(can_transport_tx_session_t));

    /* Reset CAN receive session */
    p_ctrl->p_rx_session = p_extend->p_rx_session;
    (void) memset(p_ctrl->p_rx_session, 0, sizeof(can_transport_rx_session_t));

    /* Configured connection */
    p_ctrl->p_connections_cfg = p_extend->p_connections_cfg;

    /* Set callback and context pointers, if configured */
    p_ctrl->p_callback        = p_cfg->p_callback;
    p_ctrl->p_context         = p_cfg->p_context;
    p_ctrl->p_callback_memory = NULL;

    uint8_t num_of_connection = p_ctrl->p_connections_cfg->num_connection;

    /* Configure sessions per connection table index */
    for (uint8_t index = 0; index < num_of_connection; index++)
    {
        err = rm_can_transport_config_session(p_ctrl, p_extend, index);
        if (FSP_SUCCESS != err)
        {
            return err;
        }
    }

    /* Open CAN driver */
    if (NULL != p_ctrl->p_can)
    {
        const can_instance_t * p_can = p_ctrl->p_can;
        err = p_can->p_api->open(p_can->p_ctrl, p_can->p_cfg);

        if (FSP_SUCCESS != err)
        {
            return err;
        }

        /* Register callback function */
        p_can->p_api->callbackSet(p_can->p_ctrl,
                                  (void (*)(can_callback_args_t *)) & rm_can_transport_can_callback, /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                                  p_ctrl,
                                  NULL);
    }

    p_ctrl->open = CAN_TRANSPORT_OPEN;
    p_ctrl->mode = CAN_TRANSPORT_MODE_ACTIVE;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables CAN Transport. Implements @ref can_transport_api_t::close.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer or return result not success
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_CAN_TRANSPORT_Close (can_transport_ctrl_t * const p_api_ctrl) /* PRQA S 1505 # Advisory R-8.7 */
{
    can_transport_instance_ctrl_t * p_ctrl;

#if CAN_TRANSPORT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_api_ctrl);
    p_ctrl = (can_transport_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(CAN_TRANSPORT_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#else
    p_ctrl = (can_transport_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Close all CAN instances */
    rm_can_transport_close_all(p_ctrl);

    /* Reset open flag */
    p_ctrl->open = 0U;
    p_ctrl->mode = CAN_TRANSPORT_MODE_IDLE;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Write data to the selected CAN connection Implements @ref can_transport_api_t::write.
 *
 * @retval FSP_SUCCESS                  Write frame to selected drivers successfully.
 * @retval FSP_ERR_ASSERTION            Null pointer.
 * @retval FSP_ERR_NOT_OPEN             Module is not open.
 * @retval FSP_ERR_INVALID_MODE         Operation mode for connection is invalid
 * @retval FSP_ERR_INVALID_ARGUMENT     Connection id is invalid.
 * @retval FSP_ERR_INVALID_DATA         Data is invalid: the length is zero or exceeds the maximum payload length.
 * @retval FSP_ERR_CAN_TRANSMIT_NOT_READY   Transmit in progress, cannot write data at this time.
 * @retval FSP_ERR_UNSUPPORTED          Selected buffer or frame format not supported.
 **********************************************************************************************************************/
fsp_err_t RM_CAN_TRANSPORT_Write (can_transport_ctrl_t * const p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                  uint8_t                      connection_id,
                                  uint8_t                    * p_data,     /* PRQA S 3673 # Advisory R-8.13 */
                                  uint32_t                     length)
{
    fsp_err_t err = FSP_SUCCESS;
    can_transport_instance_ctrl_t * p_ctrl;
    uint8_t connection_index  = 0U;
    uint8_t num_of_connection = 0U;
    can_transport_extended_cfg_t const   * p_extend;
    can_transport_tx_session_t           * p_tx_session;
    can_transport_connection_cfg_t const * p_can_connection;
    uint8_t offset;

#if CAN_TRANSPORT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_api_ctrl);
    p_ctrl = (can_transport_instance_ctrl_t *) p_api_ctrl;                     /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(p_ctrl->p_cfg);
    FSP_ASSERT(p_ctrl->p_cfg->p_extend);
    p_extend = (can_transport_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(p_ctrl->p_connections_cfg);
    FSP_ERROR_RETURN(CAN_TRANSPORT_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(p_data);
#else
    p_ctrl   = (can_transport_instance_ctrl_t *) p_api_ctrl;                   /* PRQA S 0316 # Advisory R-11.5 */
    p_extend = (can_transport_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Check if CAN Transport is not active */
    if (CAN_TRANSPORT_MODE_ACTIVE != p_ctrl->mode)
    {
        return FSP_ERR_INVALID_MODE;
    }

    connection_index  = rm_can_transport_find_conn_index(p_ctrl, connection_id);
    num_of_connection = p_ctrl->p_connections_cfg->num_connection;

    if (num_of_connection <= connection_index)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    p_can_connection = &p_ctrl->p_connections_cfg->p_connections[connection_index];
    p_tx_session     = &p_ctrl->p_tx_session[connection_index];

    /* Check connection is disabled */
    if (CAN_TRANSPORT_CONNECTION_STATUS_ENABLE != p_can_connection->enable)
    {
        return FSP_ERR_INVALID_DATA;
    }

    /* Half-duplex: deny TX if RX ongoing on same connection */
    if ((CAN_TRANSPORT_HALF_DUPLEX_MODE_DISABLE != p_extend->half_duplex) &&
        (CAN_TRANSPORT_RX_STATE_IDLE != p_ctrl->p_rx_session[connection_index].state))
    {
        return FSP_ERR_INVALID_MODE;
    }

    /* Connection direction check */
    if ((CAN_TRANSPORT_DIRECTION_TX != p_can_connection->direction) &&
        (CAN_TRANSPORT_DIRECTION_BIDIR != p_can_connection->direction))
    {
        return FSP_ERR_INVALID_MODE;
    }

    /* Check state of connection is ready for transmit */
    if (CAN_TRANSPORT_TX_STATE_IDLE != p_tx_session->state)
    {
        return FSP_ERR_INVALID_MODE;
    }

    /* A zero-length N-SDU cannot be sent: SF_DL = 0 is the extended length marker, not an empty payload */
    if ((0U == length) || (length > p_can_connection->max_payload_len))
    {
        return FSP_ERR_INVALID_DATA;
    }

    /* Reset all parameters related to the transmit side before sending the frame. */
    p_tx_session->p_buf      = p_data;
    p_tx_session->total_len  = length;
    p_tx_session->offset     = 0U;
    p_tx_session->sn         = 1U;
    p_tx_session->bs_cnt     = 0U;
    p_tx_session->waiting_fc = CAN_TRANSPORT_TX_WAIT_NONE;
    p_tx_session->stmin_cnt  = 0U;

    /* Check offset byte based on addressing mode */
    offset = rm_can_transport_pci_offset(p_can_connection->addr_mode);

    /* Calculate SF Data length
     * ISO-TP SF format changes when CAN_DL > 8.
     * For CAN Classic (CAN_DL <= 8), SF_DL is carried in PCI byte 1.
     * For CAN FD (CAN_DL > 8), SF_DL is carried in PCI byte 2. */
    if (p_tx_session->total_len > CAN_TRANSPORT_CC_MAX_DLC)
    {
        offset++;
    }

    /* SF or FF */
    if (length <= (uint32_t) rm_can_transport_payload_max(p_tx_session->max_dlc, offset))
    {
        err = rm_can_transport_tx_send_sf(p_ctrl, p_tx_session, p_can_connection);

        return err;
    }

    err = rm_can_transport_tx_send_ff(p_ctrl, p_tx_session, p_can_connection);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Read data from selected CAN connection Implements @ref can_transport_api_t::read.
 *
 * @retval FSP_SUCCESS                  Data read from the selected connection successfully.
 * @retval FSP_ERR_ASSERTION            Null pointer.
 * @retval FSP_ERR_NOT_OPEN             Module is not open.
 * @retval FSP_ERR_INVALID_MODE         Operation mode for connection is invalid
 * @retval FSP_ERR_BUFFER_EMPTY         The buffer is empty.
 * @retval FSP_ERR_INVALID_ARGUMENT     Connection id is invalid.
 *
 **********************************************************************************************************************/
fsp_err_t RM_CAN_TRANSPORT_Read (can_transport_ctrl_t * const p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                 uint8_t                      connection_id,
                                 uint8_t                    * p_buf,
                                 uint32_t                   * p_length)
{
    fsp_err_t err               = FSP_SUCCESS;
    uint8_t   connection_index  = 0;
    uint8_t   num_of_connection = 0;
    can_transport_instance_ctrl_t        * p_ctrl;
    can_transport_rx_session_t           * p_rx_session;
    can_transport_connection_cfg_t const * p_can_connection;

#if CAN_TRANSPORT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_api_ctrl);
    p_ctrl = (can_transport_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(p_ctrl->p_cfg);
    FSP_ASSERT(p_buf);
    FSP_ASSERT(p_length);
    FSP_ASSERT(p_ctrl->p_connections_cfg);
    FSP_ERROR_RETURN(CAN_TRANSPORT_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#else
    p_ctrl = (can_transport_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    connection_index = rm_can_transport_find_conn_index(p_ctrl, connection_id);

    num_of_connection = p_ctrl->p_connections_cfg->num_connection;

    if (num_of_connection <= connection_index)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    p_can_connection = &p_ctrl->p_connections_cfg->p_connections[connection_index];

    /* Connection direction check */
    if ((CAN_TRANSPORT_DIRECTION_RX != p_can_connection->direction) &&
        (CAN_TRANSPORT_DIRECTION_BIDIR != p_can_connection->direction))
    {
        return FSP_ERR_INVALID_MODE;
    }

    p_rx_session = &p_ctrl->p_rx_session[connection_index];

    /* No complete N-SDU is available to read on this connection */
    if (0U == p_rx_session->total_len)
    {
        *p_length = 0U;

        return FSP_ERR_BUFFER_EMPTY;
    }

    if (CAN_TRANSPORT_RX_MODE_NON_STREAMING == p_can_connection->rx_buf_mode)
    {
        /*Copy data to buffer */
        (void) memcpy(p_buf, p_rx_session->p_buf, p_rx_session->total_len);

        *p_length = p_rx_session->total_len;

        /* Reset information of receive session */
        rm_can_transport_rx_reset(p_rx_session);
    }
    else
    {
        if (p_rx_session->offset >= p_rx_session->total_len)
        {
            *p_length = p_rx_session->total_len - p_rx_session->pre_offset;

            /*Copy data to buffer */
            (void) memcpy(p_buf, p_rx_session->p_buf, *p_length);

            /* Reset information of receive session */
            rm_can_transport_rx_reset(p_rx_session);
        }
        else
        {
            *p_length = p_rx_session->offset - p_rx_session->pre_offset;

            /*Copy data to buffer */
            (void) memcpy(p_buf, p_rx_session->p_buf, *p_length);
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Register CAN connection. Implements @ref can_transport_api_t::registerConnection.
 *
 * @retval FSP_SUCCESS                  Connection registered successfully.
 * @retval FSP_ERR_ASSERTION            Null pointer.
 * @retval FSP_ERR_NOT_OPEN             Module is not open.
 * @retval FSP_ERR_INVALID_MODE         Operation mode for connection is invalid
 * @retval FSP_ERR_INVALID_ARGUMENT     Connection id (unknown, or different from the id in the configuration),
 *                                      addressing or Common FIFO setting is invalid
 * @retval FSP_ERR_INVALID_DATA         Data is invalid.
 * @retval FSP_ERR_IN_USE               A transmit or receive session of the connection is still active.
 *
 * @note When the registration is rejected, the previous configuration of the connection is kept unchanged.
 **********************************************************************************************************************/
fsp_err_t RM_CAN_TRANSPORT_RegisterConnection (can_transport_ctrl_t * const     p_api_ctrl,       /* PRQA S 1505 # Advisory R-8.7 */
                                               uint8_t                          connection_id,
                                               can_transport_connection_cfg_t * p_connection_cfg) /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t err               = FSP_SUCCESS;
    uint8_t   connection_index  = 0U;
    uint8_t   num_of_connection = 0U;
    can_transport_instance_ctrl_t      * p_ctrl;
    can_transport_extended_cfg_t const * p_extend;

#if CAN_TRANSPORT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_api_ctrl);
    p_ctrl = (can_transport_instance_ctrl_t *) p_api_ctrl;                     /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(p_ctrl->p_cfg);
    FSP_ASSERT(p_ctrl->p_cfg->p_extend);
    FSP_ASSERT(p_connection_cfg);
    p_extend = (can_transport_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(p_ctrl->p_connections_cfg);
    FSP_ERROR_RETURN(CAN_TRANSPORT_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#else
    p_ctrl   = (can_transport_instance_ctrl_t *) p_api_ctrl;                   /* PRQA S 0316 # Advisory R-11.5 */
    p_extend = (can_transport_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    connection_index = rm_can_transport_find_conn_index(p_ctrl, connection_id);

    num_of_connection = p_ctrl->p_connections_cfg->num_connection;

    if (num_of_connection <= connection_index)
    {
        err = FSP_ERR_INVALID_ARGUMENT;

        return err;
    }

    /* The new configuration must describe the connection it is registered for, otherwise the table entry would no
     * longer be found under connection_id */
    if (p_connection_cfg->connection_id != connection_id)
    {
        err = FSP_ERR_INVALID_ARGUMENT;

        return err;
    }

    /* Deny if connection is busy */
    if ((CAN_TRANSPORT_TX_STATE_IDLE != p_ctrl->p_tx_session[connection_index].state) ||
        (CAN_TRANSPORT_RX_STATE_IDLE != p_ctrl->p_rx_session[connection_index].state))
    {
        err = FSP_ERR_IN_USE;

        return err;
    }

    /* Keep the current configuration so a rejected update can be rolled back */
    can_transport_connection_cfg_t previous_cfg = p_ctrl->p_connections_cfg->p_connections[connection_index];

    p_ctrl->p_connections_cfg->p_connections[connection_index] = *p_connection_cfg;

    /* Configure new value for the connection. The configuration is validated before any session is modified. */
    err = rm_can_transport_config_session(p_ctrl, p_extend, connection_index);
    if (FSP_SUCCESS != err)
    {
        /* Rejected: restore the previous configuration so the connection keeps working as before */
        p_ctrl->p_connections_cfg->p_connections[connection_index] = previous_cfg;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Mode transition to the selected CAN drivers Implements @ref can_transport_api_t::modeTransition.
 *
 * @retval FSP_SUCCESS                          Mode transition successfully.
 * @retval FSP_ERR_ASSERTION                    Null pointer.
 * @retval FSP_ERR_NOT_OPEN                     Module is not open.
 * @retval FSP_ERR_CAN_MODE_SWITCH_FAILED       Selected driver that cannot switch mode.
 * @retval FSP_ERR_INVALID_ARGUMENT             Selected driver is not available.
 **********************************************************************************************************************/
fsp_err_t RM_CAN_TRANSPORT_ModeTransition (can_transport_ctrl_t * const p_api_ctrl, /* PRQA S 1505,3673 # Advisory R-8.7, Advisory R-8.13 */
                                           can_operation_mode_t         operation_mode,
                                           can_test_mode_t              test_mode)
{
    fsp_err_t err = FSP_SUCCESS;
    can_transport_instance_ctrl_t * p_ctrl;                /* PRQA S 3678 # Advisory R-8.13 */

#if CAN_TRANSPORT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_api_ctrl);
    p_ctrl = (can_transport_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(CAN_TRANSPORT_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(p_ctrl->p_can != NULL, FSP_ERR_INVALID_ARGUMENT);
#else
    p_ctrl = (can_transport_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Get the selected CAN driver */
    if (NULL != p_ctrl->p_can)
    {
        /* Call mode transition */
        err =
            p_ctrl->p_can->p_api->modeTransition(p_ctrl->p_can->p_ctrl, operation_mode, test_mode);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, FSP_ERR_CAN_MODE_SWITCH_FAILED);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Set callback function and optional context pointer and working memory pointer.
 * Implements @ref can_transport_api_t::callbackSet.
 *
 * @param[in]     p_api_ctrl            Control block set in @ref RM_CAN_TRANSPORT_Open call.
 * @param[in]     p_callback            Callback function to register.
 * @param[in]     p_context             Pointer to send to callback function.
 * @param[in]     p_callback_memory     Pointer to volatile memory where callback structure can be allocated.
 *                                      Callback arguments allocated here are only valid during the callback.
 *
 * @retval FSP_SUCCESS                  Callback set successfully.
 * @retval FSP_ERR_ASSERTION            Null pointer.
 * @retval FSP_ERR_NOT_OPEN             Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_CAN_TRANSPORT_CallbackSet (can_transport_ctrl_t * const    p_api_ctrl,                                   /* PRQA S 1505 # Advisory R-8.7 */
                                        void (                        * p_callback)(can_transport_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                                        void const                    * p_context,
                                        can_transport_callback_args_t * p_callback_memory)
{
    can_transport_instance_ctrl_t * p_ctrl;

#if CAN_TRANSPORT_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(p_api_ctrl);
    p_ctrl = (can_transport_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(p_callback);                                /* PRQA S 3344 # DP_MSR_R-14.4_UC1 */
    FSP_ERROR_RETURN(CAN_TRANSPORT_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#else
    p_ctrl = (can_transport_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Store callback and context */
    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Main periodic task for CAN Transport. Implements @ref can_transport_api_t::mainFunction.
 *
 * This function processes the CANTP state machine for all configured connections.
 * It is expected to be called periodically based on configured tick period
 *
 **********************************************************************************************************************/
void RM_CAN_TRANSPORT_MainFunction (can_transport_ctrl_t * const p_api_ctrl)               /* PRQA S 1505 # Advisory R-8.7 */
{
    can_transport_instance_ctrl_t * p_ctrl = (can_transport_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t num_of_connection              = 0;

    if ((NULL == p_ctrl) || (NULL == p_ctrl->p_connections_cfg))
    {
        return;
    }

    /* Check current status of CANTP */
    if (CAN_TRANSPORT_MODE_ACTIVE != p_ctrl->mode)
    {
        return;
    }

    num_of_connection = p_ctrl->p_connections_cfg->num_connection;

    /* TX state machine / timeouts */
    for (uint32_t connection_id = 0; connection_id < num_of_connection; connection_id++)
    {
        can_transport_connection_cfg_t const * p_can_connection =
            &p_ctrl->p_connections_cfg->p_connections[connection_id];

        /* Check if connection is disabled */
        if (CAN_TRANSPORT_CONNECTION_STATUS_ENABLE == p_can_connection->enable)
        {
            /* Get pointer for transmit/receive session of the connection */
            can_transport_tx_session_t * p_tx_session = &p_ctrl->p_tx_session[connection_id];
            can_transport_rx_session_t * p_rx_session = &p_ctrl->p_rx_session[connection_id];

            /* Decrement TX counters for sending */
            if (0U != p_tx_session->n_as_cnt)
            {
                p_tx_session->n_as_cnt--;
            }

            /* Decrement TX counters for waiting FC */
            if (0U != p_tx_session->n_bs_cnt)
            {
                p_tx_session->n_bs_cnt--;
            }

            /* Decrement counters for Separation Time Minimum */
            if (0U != p_tx_session->stmin_cnt)
            {
                p_tx_session->stmin_cnt--;
            }

            if (0U != p_rx_session->n_ar_cnt)
            {
                p_rx_session->n_ar_cnt--;
            }

            /* Check RX timeout N_Ar: waiting to send FC */
            if ((CAN_TRANSPORT_RX_STATE_WAIT_FC_TX == p_rx_session->state) &&
                (0U == p_rx_session->n_ar_cnt))
            {
                /* Report timeout when RX cannot send FC within N_Ar */
                rm_can_transport_invoke_cb(p_ctrl,
                                           CAN_TRANSPORT_EVENT_TIMEOUT,
                                           p_can_connection->connection_id,
                                           CAN_TRANSPORT_ERR_N_AR_TIMEOUT);

                /* Reset RX session */
                rm_can_transport_rx_reset(p_rx_session);
            }

            /* Check TX timeout N_As: waiting TX confirmation */
            if ((CAN_TRANSPORT_TX_WAIT_CONFIRM == p_tx_session->waiting_fc) && (0U == p_tx_session->n_as_cnt) &&
                (p_tx_session->state != CAN_TRANSPORT_TX_STATE_IDLE))
            {
                /* Report event timeout when TX waiting the confirmation */
                rm_can_transport_invoke_cb(p_ctrl,
                                           CAN_TRANSPORT_EVENT_TIMEOUT,
                                           p_can_connection->connection_id,
                                           CAN_TRANSPORT_ERR_N_AS_TIMEOUT);

                /* Clear information of tx session */
                rm_can_transport_tx_reset(p_tx_session);
            }

            /* Check TX timeout N_Bs: waiting FC */
            if ((CAN_TRANSPORT_TX_STATE_WAIT_FC == p_tx_session->state) && (0U == p_tx_session->n_bs_cnt))
            {
                /* Report event timeout when TX waiting FC */
                rm_can_transport_invoke_cb(p_ctrl,
                                           CAN_TRANSPORT_EVENT_TIMEOUT,
                                           p_can_connection->connection_id,
                                           CAN_TRANSPORT_ERR_N_BS_TIMEOUT);

                /* Clear information of tx session */
                rm_can_transport_tx_reset(p_tx_session);
            }

            /* Check RX timeout N_Cr */
            if (0U != p_rx_session->n_cr_cnt)
            {
                p_rx_session->n_cr_cnt--;
                if ((CAN_TRANSPORT_RX_STATE_RECV_CF == p_rx_session->state) && (0U == p_rx_session->n_cr_cnt))
                {
                    /* Report event timeout when RX waiting CF */
                    rm_can_transport_invoke_cb(p_ctrl,
                                               CAN_TRANSPORT_EVENT_TIMEOUT,
                                               p_can_connection->connection_id,
                                               CAN_TRANSPORT_ERR_N_CR_TIMEOUT);

                    /* Clear information of rx session */
                    rm_can_transport_rx_reset(p_rx_session);
                }
            }

            /* N_Br: after FC.WAIT, poll consumer readiness and send the next FC (CTS or WAIT) */
            if (0U != p_rx_session->n_br_cnt)
            {
                p_rx_session->n_br_cnt--;
            }

            if ((CAN_TRANSPORT_RX_STATE_WAIT_FC == p_rx_session->state) && (0U == p_rx_session->n_br_cnt))
            {
                rm_can_transport_rx_request_cts(p_ctrl, p_rx_session, p_can_connection);
            }

            /* Check status of TX multi-frame progression */
            if (CAN_TRANSPORT_TX_STATE_SEND_CF == p_tx_session->state)
            {
                /* Waiting TX confirm */
                if (CAN_TRANSPORT_TX_WAIT_CONFIRM == p_tx_session->waiting_fc)
                {
                    continue;
                }

                /* Check that the STmin delay has expired, CF is allowed to send */
                if (0U == p_tx_session->stmin_cnt)
                {
                    /* Check Block Size is full, change to status for waiting FC frame*/
                    if ((0U != p_tx_session->bs) && (p_tx_session->bs_cnt >= p_tx_session->bs))
                    {
                        p_tx_session->state      = CAN_TRANSPORT_TX_STATE_WAIT_FC;
                        p_tx_session->waiting_fc = CAN_TRANSPORT_TX_WAIT_FC;
                        p_tx_session->n_bs_cnt   = p_tx_session->n_bs_tks;
                    }
                    else
                    {
                        /* Process to send CF frame */
                        if (FSP_SUCCESS != rm_can_transport_tx_send_cf(p_ctrl, p_tx_session, p_can_connection))
                        {
                            /* CF could not be queued: arm N_As so the transfer is bounded by the
                             * transmit-confirmation timeout instead of retrying indefinitely. State
                             * stays SEND_CF, so the N_As check below aborts the session on expiry. */
                            p_tx_session->waiting_fc = CAN_TRANSPORT_TX_WAIT_CONFIRM;
                            p_tx_session->n_as_cnt   = p_tx_session->n_as_tks;
                        }
                    }
                }
            }
        }
    }
}

/*******************************************************************************************************************//**
 * @} (end addtogroup CAN_TRANSPORT)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Close all CAN instances.
 *
 * @param[in]     p_ctrl     Pointer to CAN instance control block.
 **********************************************************************************************************************/
static void rm_can_transport_close_all (can_transport_instance_ctrl_t * p_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    const can_instance_t * p_can = p_ctrl->p_can;
    if (NULL != p_can)
    {
        p_can->p_api->close(p_can->p_ctrl);
    }
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to CAN instance control block.
 * @param[in]     p_args     Pointer to arguments on stack.
 **********************************************************************************************************************/
static void rm_can_transport_call_callback (can_transport_instance_ctrl_t * p_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                            can_transport_callback_args_t * p_args)
{
    can_transport_callback_args_t args;

    /* Store callback arguments in memory provided by user if available. */
    can_transport_callback_args_t * p_args_memory = p_ctrl->p_callback_memory;
    if (NULL == p_args_memory)
    {
        /* Use provided args struct on stack */
        p_args_memory = p_args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args_memory;

        /* Copy the stacked args to callback memory */
        *p_args_memory = *p_args;
    }

    p_ctrl->p_callback(p_args_memory);

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * CAN Callback function, This function is called from CAN Driver.
 *
 * @param[in]     p_arg     Pointer to arguments on stack.
 **********************************************************************************************************************/
void rm_can_transport_can_callback (can_callback_args_t * p_arg) /* PRQA S 1505 # Advisory R-8.7 */
{
    switch (p_arg->event)
    {
        case CAN_EVENT_RX_COMPLETE:
        {
            /* Handle CAN RX complete event */
            rm_can_transport_handle_rx(p_arg);
            break;
        }

        case CAN_EVENT_TX_COMPLETE:
        case CAN_EVENT_TX_QUEUE_EMPTY:
        case CAN_EVENT_TX_FIFO_EMPTY:
        {
            /* Handle CAN TX complete event */
            rm_can_transport_handle_tx(p_arg);
            break;
        }

        default:
        {
            /* Handle other event */
            break;
        }
    }
}

/*******************************************************************************************************************//**
 * Calculate tick period milliseconds
 *
 * @param[in]     p_ctrl                Pointer to CAN Transport instance control block.
 *
 * @retval tick_period                  tick period in millisecond
 **********************************************************************************************************************/
static inline uint16_t rm_can_transport_tick_period_ms (can_transport_instance_ctrl_t const * p_ctrl)
{
    uint16_t tick_period = 0U;
    can_transport_extended_cfg_t const * p_extend = (can_transport_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    tick_period = (p_extend->tick_period_ms != 0U) ? p_extend->tick_period_ms : 1U;

    return tick_period;
}

/*******************************************************************************************************************//**
 * Convert milliseconds to tick
 *
 * @param[in]     p_ctrl                Pointer to CAN Transport instance control block.
 * @param[in]     ms                    Value of milliseconds.
 *
 * @retval ms_tick                      Tick value after being converted from millisecond
 **********************************************************************************************************************/
static uint16_t rm_can_transport_ms_to_ticks (can_transport_instance_ctrl_t const * p_ctrl, uint16_t ms)
{
    uint16_t ms_tick = 0U;
    uint16_t tp      = rm_can_transport_tick_period_ms(p_ctrl);

    /* Round up value of ticks*/
    ms_tick = (uint16_t) ((ms + tp - 1U) / tp);

    return ms_tick;
}

/*******************************************************************************************************************//**
 * Convert micro-second to tick
 *
 * @param[in]     p_ctrl                Pointer to CAN Transport instance control block.
 * @param[in]     us                    Value of micro-second.
 *
 * @retval us_tick                      Tick value after being converted from microsecond
 **********************************************************************************************************************/
static uint16_t rm_can_transport_us_to_ticks (can_transport_instance_ctrl_t const * p_ctrl, uint16_t us)
{
    uint16_t us_tick = 0U;
    uint32_t tp_ms   = (uint32_t) rm_can_transport_tick_period_ms(p_ctrl);
    uint32_t tp_us   = tp_ms * CAN_TRANSPORT_MILLI_TO_MICRO_SECOND;
    if (0U == tp_us)
    {
        tp_us = CAN_TRANSPORT_MILLI_TO_MICRO_SECOND;
    }

    /* Round up value of ticks*/
    us_tick = (uint16_t) ((us + tp_us - 1U) / tp_us);

    return us_tick;
}

/*******************************************************************************************************************//**
 * Build an ISO 15765-2 extended (29-bit) CAN ID for normal-fixed / mixed addressing.
 *
 * @param[in]     pdu_format            PDU Format (N_TAtype) byte selecting physical/functional addressing.
 * @param[in]     target_addr           Target Address (N_TA).
 * @param[in]     source_addr           Source Address (N_SA).
 *
 * @retval        Assembled 29-bit CAN ID: priority | PDU format | target address | source address.
 **********************************************************************************************************************/
static uint32_t rm_can_transport_build_29bit_can_id (uint8_t pdu_format, uint8_t target_addr, uint8_t source_addr)
{
    return ((uint32_t) CAN_TP_29BIT_PRIORITY << CAN_TP_29BIT_PRIORITY_SHIFT) |
           ((uint32_t) pdu_format << CAN_TP_29BIT_PDU_FORMAT_SHIFT) |
           ((uint32_t) target_addr << CAN_TP_29BIT_TARGET_ADDR_SHIFT) |
           ((uint32_t) source_addr << CAN_TP_29BIT_SOURCE_ADDR_SHIFT);
}

/*******************************************************************************************************************//**
 * Calculate the TX/RX CAN IDs for normal-fixed addressing mode.
 *
 * @param[in,out] p_ctrl                Pointer to CAN Transport instance control block.
 * @param[in]     p_can_connection      Pointer to the connection configuration.
 * @param[in]     connection_id         Value of connection id.
 **********************************************************************************************************************/
static void rm_can_transport_calculate_normal_fixed_id (can_transport_instance_ctrl_t        * p_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                                        can_transport_connection_cfg_t const * p_can_connection,
                                                        uint8_t                                connection_id)
{
    uint8_t pdu_format;

    pdu_format = (CAN_TRANSPORT_COMM_TYPE_FUNCTIONAL == p_can_connection->comm_type) ?
                 CAN_TP_PF_NORMAL_FIXED_FUNCTIONAL :
                 CAN_TP_PF_NORMAL_FIXED_PHYSICAL;

    if ((CAN_TRANSPORT_DIRECTION_TX == p_can_connection->direction) ||
        (CAN_TRANSPORT_DIRECTION_BIDIR == p_can_connection->direction))
    {
        p_ctrl->p_tx_session[connection_id].tx_id =
            rm_can_transport_build_29bit_can_id(pdu_format,
                                                p_can_connection->tx_side.target_addr,
                                                p_can_connection->tx_side.source_addr);

        p_ctrl->p_tx_session[connection_id].fc_rx_id =
            rm_can_transport_build_29bit_can_id(pdu_format,
                                                p_can_connection->tx_side.source_addr,
                                                p_can_connection->tx_side.target_addr);
    }

    if ((CAN_TRANSPORT_DIRECTION_RX == p_can_connection->direction) ||
        (CAN_TRANSPORT_DIRECTION_BIDIR == p_can_connection->direction))
    {
        p_ctrl->p_rx_session[connection_id].rx_id =
            rm_can_transport_build_29bit_can_id(pdu_format,
                                                p_can_connection->rx_side.target_addr,
                                                p_can_connection->rx_side.source_addr);

        p_ctrl->p_rx_session[connection_id].fc_tx_id =
            rm_can_transport_build_29bit_can_id(pdu_format,
                                                p_can_connection->rx_side.source_addr,
                                                p_can_connection->rx_side.target_addr);
    }
}

/*******************************************************************************************************************//**
 * Calculate the TX/RX CAN IDs for mixed addressing mode (29-bit or 11-bit).
 *
 * @param[in,out] p_ctrl                Pointer to CAN Transport instance control block.
 * @param[in]     p_can_connection      Pointer to the connection configuration.
 * @param[in]     connection_id         Value of connection id.
 **********************************************************************************************************************/
static void rm_can_transport_calculate_mixed_id (can_transport_instance_ctrl_t        * p_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                                 can_transport_connection_cfg_t const * p_can_connection,
                                                 uint8_t                                connection_id)
{
    uint8_t pdu_format;

    if (CAN_TRANSPORT_EXTEND_CAN_ID_ENABLED == p_can_connection->use_ext_can_id)
    {
        /* Mixed 29-bit addressing */
        pdu_format = (CAN_TRANSPORT_COMM_TYPE_FUNCTIONAL == p_can_connection->comm_type) ?
                     CAN_TP_PF_MIXED_FUNCTIONAL :
                     CAN_TP_PF_MIXED_PHYSICAL;

        if ((CAN_TRANSPORT_DIRECTION_TX == p_can_connection->direction) ||
            (CAN_TRANSPORT_DIRECTION_BIDIR == p_can_connection->direction))
        {
            p_ctrl->p_tx_session[connection_id].tx_id =
                rm_can_transport_build_29bit_can_id(pdu_format,
                                                    p_can_connection->tx_side.target_addr,
                                                    p_can_connection->tx_side.source_addr);

            p_ctrl->p_tx_session[connection_id].fc_rx_id =
                rm_can_transport_build_29bit_can_id(pdu_format,
                                                    p_can_connection->tx_side.source_addr,
                                                    p_can_connection->tx_side.target_addr);
        }

        if ((CAN_TRANSPORT_DIRECTION_RX == p_can_connection->direction) ||
            (CAN_TRANSPORT_DIRECTION_BIDIR == p_can_connection->direction))
        {
            p_ctrl->p_rx_session[connection_id].rx_id =
                rm_can_transport_build_29bit_can_id(pdu_format,
                                                    p_can_connection->rx_side.target_addr,
                                                    p_can_connection->rx_side.source_addr);

            p_ctrl->p_rx_session[connection_id].fc_tx_id =
                rm_can_transport_build_29bit_can_id(pdu_format,
                                                    p_can_connection->rx_side.source_addr,
                                                    p_can_connection->rx_side.target_addr);
        }
    }
    else
    {
        /* Mixed 11-bit addressing */
        if ((CAN_TRANSPORT_DIRECTION_TX == p_can_connection->direction) ||
            (CAN_TRANSPORT_DIRECTION_BIDIR == p_can_connection->direction))
        {
            p_ctrl->p_tx_session[connection_id].tx_id    = p_can_connection->tx_can_id;
            p_ctrl->p_tx_session[connection_id].fc_rx_id = p_can_connection->fc_rx_id;
        }

        if ((CAN_TRANSPORT_DIRECTION_RX == p_can_connection->direction) ||
            (CAN_TRANSPORT_DIRECTION_BIDIR == p_can_connection->direction))
        {
            p_ctrl->p_rx_session[connection_id].rx_id    = p_can_connection->rx_can_id;
            p_ctrl->p_rx_session[connection_id].fc_tx_id = p_can_connection->fc_tx_id;
        }
    }
}

/*******************************************************************************************************************//**
 * Calculate and store the TX/RX CAN IDs, including the Flow Control IDs, for a connection based on its addressing mode.
 * Normal-fixed and mixed 29-bit addressing derive the Flow Control IDs from the addresses, other modes use the
 * configured CAN IDs.
 *
 * @param[in,out] p_ctrl                Pointer to CAN Transport instance control block.
 * @param[in]     p_can_connection      Pointer to the connection configuration.
 * @param[in]     connection_id         Value of connection id.
 **********************************************************************************************************************/
static void rm_can_transport_calculate_id (can_transport_instance_ctrl_t        * p_ctrl,
                                           can_transport_connection_cfg_t const * p_can_connection,
                                           uint8_t                                connection_id)
{
    if ((CAN_TRANSPORT_ADDR_MODE_NORMAL == p_can_connection->addr_mode) ||
        (CAN_TRANSPORT_ADDR_MODE_EXTENDED == p_can_connection->addr_mode))
    {
        p_ctrl->p_tx_session[connection_id].tx_id    = p_can_connection->tx_can_id;
        p_ctrl->p_rx_session[connection_id].rx_id    = p_can_connection->rx_can_id;
        p_ctrl->p_tx_session[connection_id].fc_rx_id = p_can_connection->fc_rx_id;
        p_ctrl->p_rx_session[connection_id].fc_tx_id = p_can_connection->fc_tx_id;
    }
    else if (CAN_TRANSPORT_ADDR_MODE_NORMAL_FIXED == p_can_connection->addr_mode)
    {
        rm_can_transport_calculate_normal_fixed_id(p_ctrl, p_can_connection, connection_id);
    }
    else
    {
        rm_can_transport_calculate_mixed_id(p_ctrl, p_can_connection, connection_id);
    }
}

/*******************************************************************************************************************//**
 * Configure information of Transmit and Receive session
 *
 * @param[in]     p_ctrl                Pointer to CAN Transport instance control block.
 * @param[in]     p_extend              Pointer to extended configuration structure.
 * @param[in]     connection_id         Value of connection id.
 *
 * @retval FSP_SUCCESS                  Connection is successfully configured
 * @retval FSP_ERR_INVALID_DATA         Connection failed due to invalid data
 * @retval FSP_ERR_INVALID_MODE         Connection failed due to invalid mode
 * @retval FSP_ERR_INVALID_ARGUMENT     Connection failed due to invalid addressing or Common FIFO setting
 **********************************************************************************************************************/
static fsp_err_t rm_can_transport_config_session (can_transport_instance_ctrl_t      * p_ctrl,
                                                  can_transport_extended_cfg_t const * p_extend,
                                                  uint8_t                              connection_id)
{
    fsp_err_t err = FSP_SUCCESS;

    can_transport_connection_cfg_t const * p_can_connection = &p_ctrl->p_connections_cfg->p_connections[connection_id];

    if (CAN_TRANSPORT_CONNECTION_STATUS_ENABLE == p_can_connection->enable)
    {
        can_transport_driver_cfg_t const * p_can_driver = p_extend->p_drivers;

        /* Check connection configuration */
        err = rm_can_transport_config_check(p_can_connection, p_can_driver);
        if (FSP_SUCCESS != err)
        {
            return err;
        }

        rm_can_transport_calculate_id(p_ctrl, p_can_connection, connection_id);

        /* TX session */
        p_ctrl->p_tx_session[connection_id].max_dlc  = p_can_driver->max_dlc;
        p_ctrl->p_tx_session[connection_id].can_type = p_can_driver->can_type;

        p_ctrl->p_tx_session[connection_id].tx_buf = p_can_connection->tx_buf;

        p_ctrl->p_tx_session[connection_id].bs    = p_can_connection->bs;
        p_ctrl->p_tx_session[connection_id].stmin = p_can_connection->stmin;

        p_ctrl->p_tx_session[connection_id].n_as_tks = rm_can_transport_timeout_to_ticks(p_ctrl,
                                                                                         p_can_connection->n_as,
                                                                                         p_can_connection->t_unit);
        p_ctrl->p_tx_session[connection_id].n_bs_tks = rm_can_transport_timeout_to_ticks(p_ctrl,
                                                                                         p_can_connection->n_bs,
                                                                                         p_can_connection->t_unit);

        rm_can_transport_tx_reset(&p_ctrl->p_tx_session[connection_id]);

        /* RX session */
        p_ctrl->p_rx_session[connection_id].max_dlc  = p_can_driver->max_dlc;
        p_ctrl->p_rx_session[connection_id].can_type = p_can_driver->can_type;

        p_ctrl->p_rx_session[connection_id].bs    = p_can_connection->bs;
        p_ctrl->p_rx_session[connection_id].stmin = p_can_connection->stmin;

        p_ctrl->p_rx_session[connection_id].n_cr_tks = rm_can_transport_timeout_to_ticks(p_ctrl,
                                                                                         p_can_connection->n_cr,
                                                                                         p_can_connection->t_unit);
        p_ctrl->p_rx_session[connection_id].n_ar_tks = rm_can_transport_timeout_to_ticks(p_ctrl,
                                                                                         p_can_connection->n_ar,
                                                                                         p_can_connection->t_unit);
        p_ctrl->p_rx_session[connection_id].n_br_tks = rm_can_transport_timeout_to_ticks(p_ctrl,
                                                                                         p_can_connection->n_br,
                                                                                         p_can_connection->t_unit);

        p_ctrl->p_rx_session[connection_id].buf_size = p_can_connection->rx_buf_size;

        p_ctrl->p_rx_session[connection_id].p_buf       = p_can_connection->p_rx_alloc;
        p_ctrl->p_rx_session[connection_id].rx_buf_mode = p_can_connection->rx_buf_mode;

        rm_can_transport_rx_reset(&p_ctrl->p_rx_session[connection_id]);
    }

    return err;
}

/*******************************************************************************************************************//**
 * Check configuration of common fifo
 *
 * @param[in]     p_connection_cfg         Pointer to CAN Transport connection configuration.
 * @param[in]     p_can_config             Pointer to CAN Driver configuration.
 *
 **********************************************************************************************************************/
static bool rm_can_transport_cfifo_check (can_transport_connection_cfg_t const * p_connection_cfg,
                                          can_cfg_t const                      * p_can_config)
{
    canfd_extended_cfg_t const * p_extend     = (canfd_extended_cfg_t const *) p_can_config->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    canfd_global_cfg_t         * p_global_cfg = p_extend->p_global_cfg;                                /* PRQA S 3678 # Advisory R-8.13 */
    uint32_t cfifo_index = 0U;
    uint32_t channel     = (uint32_t) p_can_config->channel;

    /* The Common FIFO configuration is stored per unit, so use the unit-local channel index (as R_CANFD_Open does) */
    uint32_t unit_first_channel = (uint32_t) CANFD_MAX_CHANNEL_PER_UNIT * (uint32_t) p_global_cfg->unit;

    if (channel < unit_first_channel)
    {
        return false;
    }

    uint32_t channel_index = (channel - unit_first_channel) * (uint32_t) BSP_FEATURE_CANFD_NUM_CFIFO_CHANNEL;

    /* Calculate Common FIFO index */
    if (CAN_BUFFER_TX_FIFO_0 == p_connection_cfg->tx_buf)
    {
        cfifo_index = 0U + channel_index;
    }
    else if (CAN_BUFFER_TX_FIFO_1 == p_connection_cfg->tx_buf)
    {
        cfifo_index = 1U + channel_index;
    }
    else if (CAN_BUFFER_TX_FIFO_2 == p_connection_cfg->tx_buf)
    {
        cfifo_index = 2U + channel_index;
    }
    else
    {
        return false;
    }

    /* The index must stay inside the configuration array of the unit */
    if (cfifo_index >= (uint32_t) BSP_FEATURE_CANFD_NUM_CFIFO_PER_UNIT)
    {
        return false;
    }

    /* Check condition of CFIFO and interrupt are enable, transmission mode is configured */
    if (!((1U == p_global_cfg->common_fifo_config[cfifo_index].cfifo_cfg_b.enable) &&
          (1U == p_global_cfg->common_fifo_config[cfifo_index].cfifo_cfg_b.tx_int_enable) &&
          (CANFD_CFIFO_MODE_TRANSMIT == p_global_cfg->common_fifo_config[cfifo_index].cfifo_cfg_b.mode))) /* PRQA S 1881 # DP_MSR_R-10.4_UC1 */
    {
        return false;
    }

    return true;
}

/*******************************************************************************************************************//**
 * Check configuration of connection
 *
 * @param[in]     p_connection_cfg         Pointer to CAN Transport connection configuration.
 * @param[in]     p_driver_config          Pointer to CAN Driver configuration.
 *
 * @retval FSP_SUCCESS                     Connection configuration is successfully checked
 * @retval FSP_ERR_INVALID_DATA            Connection configuration failed due to invalid data
 * @retval FSP_ERR_INVALID_MODE            Connection configuration failed due to invalid mode
 * @retval FSP_ERR_INVALID_ARGUMENT        Common FIFO setting is invalid
 **********************************************************************************************************************/
static fsp_err_t rm_can_transport_config_check (can_transport_connection_cfg_t const * p_connection_cfg,
                                                can_transport_driver_cfg_t const     * p_driver_config)
{
    fsp_err_t err = FSP_SUCCESS;

    /* If max payload length greater than 4095 bytes, Streaming mode should be used */
    bool payload_len_check = (CAN_TRANSPORT_DL_NON_ESCAPE_SEQUENCE < p_connection_cfg->max_payload_len) &&
                             (CAN_TRANSPORT_RX_MODE_NON_STREAMING == p_connection_cfg->rx_buf_mode);

    /* The maximum data length code must be less than or equal to 8 when the CAN type is Classic CAN */
    bool data_length_check_in_canc = (CAN_FRAME_FORMAT_CC == p_driver_config->can_type) &&
                                     (CAN_TRANSPORT_CC_MAX_DLC < p_driver_config->max_dlc);

    if (payload_len_check || data_length_check_in_canc)
    {
        return FSP_ERR_INVALID_MODE;
    }

    /* Check RX buffer allocation exists */
    bool rx_buff_allocation_check = (NULL == p_connection_cfg->p_rx_alloc);

    /* The maximum data length code must be a valid ISO 15765-2 frame length: 8 for Classic CAN and 8, 12, 16, 20,
     * 24, 32, 48 or 64 for CAN FD. Smaller or in-between values cannot hold the PCI/address header plus payload. */
    bool data_length_check_in_canfd = (CAN_TRANSPORT_FD_MAX_DLC < p_driver_config->max_dlc) ||
                                      !rm_can_transport_can_dl_valid(p_driver_config->max_dlc);

    if (rx_buff_allocation_check || data_length_check_in_canfd)
    {
        return FSP_ERR_INVALID_DATA;
    }

    /* Check valid argument when using normal fixed mode with standard ID */
    if ((CAN_TRANSPORT_ADDR_MODE_NORMAL_FIXED == p_connection_cfg->addr_mode) &&
        (CAN_TRANSPORT_EXTEND_CAN_ID_DISABLED == p_connection_cfg->use_ext_can_id))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    /* Check the common FIFO of the unconfigured data */
    bool cfifo_check = rm_can_transport_cfifo_check(p_connection_cfg, p_driver_config->p_can_instance->p_cfg);

    if (false == cfifo_check)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Calculate timeout to ticks
 *
 * @param[in]     p_ctrl                Pointer to CAN Transport instance control block.
 * @param[in]     time_value            Time value configured for N_As/N_Ar/N_Bs/N_Cr
 * @param[in]     unit                  Definition value of a unit of time.
 *
 * @retval tick_timeout                 Tick value after being calculated from timeout value
 **********************************************************************************************************************/
static uint16_t rm_can_transport_timeout_to_ticks (can_transport_instance_ctrl_t const * p_ctrl,
                                                   uint16_t                              time_value,
                                                   can_transport_timeout_unit_t          unit)
{
    return (unit == CAN_TRANSPORT_TIMEOUT_UNIT_MS) ? rm_can_transport_ms_to_ticks(p_ctrl, time_value) : time_value;
}

/*******************************************************************************************************************//**
 * Convert separation time minimum format to tick
 *
 * @param[in]     p_ctrl                Pointer to CAN Transport instance control block.
 * @param[in]     stmin                 Value of Separation Time Minimum.
 *
 * @retval tick_stmin                   Tick value after being converted from separation time minimum
 **********************************************************************************************************************/
static uint16_t rm_can_transport_stmin_to_ticks (can_transport_instance_ctrl_t const * p_ctrl, uint8_t stmin)
{
    /* ISO encoding: 0x00..0x7F = absolute milliseconds */
    if (CAN_TRANSPORT_ISO_STMIN_MS >= stmin)
    {
        return rm_can_transport_ms_to_ticks(p_ctrl, (uint16_t) stmin);
    }

    /* ISO encoding: 0xF1..0xF9 = 100us..900us */
    if ((CAN_TRANSPORT_ISO_STMIN_US_MIN <= stmin) && (CAN_TRANSPORT_ISO_STMIN_US_MAX >= stmin))
    {
        uint32_t temp = ((uint32_t) stmin - (uint32_t) CAN_TRANSPORT_ISO_STMIN_US_BASE) *
                        (uint32_t) CAN_TRANSPORT_ISO_STMIN_US_STEP;

        uint16_t us = (uint16_t) temp;

        return rm_can_transport_us_to_ticks(p_ctrl, us);
    }

    /* Reserved values (0x80..0xF0, 0xFA..0xFF): per ISO 15765-2, use 0x7F (127 ms) */
    return rm_can_transport_ms_to_ticks(p_ctrl, CAN_TRANSPORT_ISO_STMIN_MS);
}

/*******************************************************************************************************************//**
 * Detect type of frame
 *
 * @param[in]     pci0                      Protocol control information value.
 *
 * @retval CAN_TRANSPORT_FRAME_TYPE_SF      Single frame
 * @retval CAN_TRANSPORT_FRAME_TYPE_FF      First frame
 * @retval CAN_TRANSPORT_FRAME_TYPE_CF      Consecutive frame
 * @retval CAN_TRANSPORT_FRAME_TYPE_FC      Flow control frame
 * @retval CAN_TRANSPORT_FRAME_TYPE_INVALID Invalid type frame
 **********************************************************************************************************************/
static can_transport_frame_type_t rm_can_transport_detect_ft (uint8_t pci0)
{
    can_transport_frame_type_t frame_type = CAN_TRANSPORT_FRAME_TYPE_INVALID;

    switch ((pci0 >> CAN_TRANSPORT_PCI_TYPE_SHIFT) & CAN_TRANSPORT_NIBBLE_MASK)
    {
        /* Frame type: Single Frame */
        case CAN_TRANSPORT_PCI_TYPE_SF:
        {
            frame_type = CAN_TRANSPORT_FRAME_TYPE_SF;
            break;
        }

        /* Frame type: First Frame */
        case CAN_TRANSPORT_PCI_TYPE_FF:
        {
            frame_type = CAN_TRANSPORT_FRAME_TYPE_FF;
            break;
        }

        /* Frame type: Consecutive Frame */
        case CAN_TRANSPORT_PCI_TYPE_CF:
        {
            frame_type = CAN_TRANSPORT_FRAME_TYPE_CF;
            break;
        }

        /* Frame type: Flow Control Frame */
        case CAN_TRANSPORT_PCI_TYPE_FC:
        {
            frame_type = CAN_TRANSPORT_FRAME_TYPE_FC;
            break;
        }

        /* Invalid frame type */
        default:
        {
            frame_type = CAN_TRANSPORT_FRAME_TYPE_INVALID;
            break;
        }
    }

    return frame_type;
}

/*******************************************************************************************************************//**
 * Get offset value of addressing mode
 *
 * @param[in]     mode              Addressing mode of frame.
 *
 * @retval offset_val               Offset value of addressing mode
 **********************************************************************************************************************/
static inline uint8_t rm_can_transport_pci_offset (can_transport_addr_mode_t mode)
{

    /* Extended/Mixed addressing: first byte is address extension */
    return ((mode == CAN_TRANSPORT_ADDR_MODE_EXTENDED) ||
            (mode == CAN_TRANSPORT_ADDR_MODE_MIXED)) ? 1U : 0U;
}

/*******************************************************************************************************************//**
 * Calculate the max payload of First frame/Single/Consecutive frame
 *
 * @param[in]     max_dlc               Max data length code of frame.
 * @param[in]     offset                The offset contains the header value that identifies the frame.
 *
 * @retval max_payload                  Max payload of First frame/Single/Consecutive frame
 **********************************************************************************************************************/
static inline uint8_t rm_can_transport_payload_max (uint8_t max_dlc, uint8_t offset)
{
    uint8_t max_payload = 0;

    /* The maximum payload is equal to the maximum data length of the frame minus
     * the offset containing the frame's identifier header value. A frame too short for its header has no payload
     * capacity (never wrap around). */
    if (max_dlc > (1U + (uint32_t) offset))
    {
        max_payload = (uint8_t) (max_dlc - (1U + offset));
    }

    return max_payload;
}

/*******************************************************************************************************************//**
 * Calculate the max payload of a First frame
 *
 * The offset of a First Frame already contains the address byte, the PCI byte(s) and the FF_DL byte(s), so unlike
 *
 * @param[in]     max_dlc               Max data length code of frame.
 * @param[in]     offset                Number of header bytes of the First Frame (address, PCI and FF_DL).
 *
 * @retval max_payload                  Max payload of the First frame (0 if the frame cannot hold its header)
 **********************************************************************************************************************/
static inline uint8_t rm_can_transport_ff_payload_max (uint8_t max_dlc, uint8_t offset)
{
    uint8_t max_payload = 0;

    if (max_dlc > offset)
    {
        max_payload = (uint8_t) (max_dlc - offset);
    }

    return max_payload;
}

/*******************************************************************************************************************//**
 * Check whether a received CAN_DL is a valid ISO 15765-2 frame length.
 *
 * Valid CAN_DL values are 8, 12, 16, 20, 24, 32, 48 and 64. Any CAN_DL below 8 (or any value not part of the
 * CAN FD length set) is treated as malformed. This is used to validate RX_DL derived from a received First Frame.
 *
 * @param[in]     can_dl                CAN data length (number of data bytes) reported by the driver.
 *
 * @retval true                         CAN_DL is a valid frame length.
 * @retval false                        CAN_DL is invalid (< 8 or not a CAN FD length).
 **********************************************************************************************************************/
static bool rm_can_transport_can_dl_valid (uint8_t can_dl)
{
    bool dl_valid = false;

    switch (can_dl)
    {
        case 8U:
        case 12U:
        case 16U:
        case 20U:
        case 24U:
        case 32U:
        case 48U:
        case 64U:
        {
            dl_valid = true;
            break;
        }

        default:
        {
            dl_valid = false;
            break;
        }
    }

    return dl_valid;
}

/*******************************************************************************************************************//**
 * Calculate the minimum FF_DL of First frame
 *
 * @param[in]     tx_dl               Data length of buffer
 * @param[in]     addr_mode           Addressing mode of frame.
 *
 * @retval ff_dl_min                  Minimum FF_DL of First frame
 **********************************************************************************************************************/
static uint32_t rm_can_transport_ff_dl_min (uint8_t tx_dl, can_transport_addr_mode_t addr_mode)
{
    uint32_t ff_dl_min = 0U;

    /* Check minimum value of FF_DL based on the addressing scheme */
    if (CAN_TRANSPORT_CC_MAX_DLC == tx_dl)
    {
        /* Addressing mode is normal */
        if ((CAN_TRANSPORT_ADDR_MODE_NORMAL == addr_mode) ||
            (CAN_TRANSPORT_ADDR_MODE_NORMAL_FIXED == addr_mode))
        {
            ff_dl_min = 8U;
        }
        /* Addressing mode is mixed/extended */
        else
        {
            ff_dl_min = 7U;
        }
    }
    else
    {
        /* Addressing mode is normal */
        if ((CAN_TRANSPORT_ADDR_MODE_NORMAL == addr_mode) ||
            (CAN_TRANSPORT_ADDR_MODE_NORMAL_FIXED == addr_mode))
        {
            ff_dl_min = (uint32_t) tx_dl - 1U;
        }
        /* Addressing mode is mixed/extended */
        else
        {
            ff_dl_min = (uint32_t) tx_dl - 2U;
        }
    }

    return ff_dl_min;
}

/*******************************************************************************************************************//**
 * Handle CAN Transport event
 *
 * @param[in]     p_ctrl               Pointer to CAN Transport instance control block.
 * @param[in]     event                CAN Transport detailed event.
 * @param[in]     connection_id        Connection id related to event.
 * @param[in]     err                  CAN Transport error detailed event.
 **********************************************************************************************************************/
static void rm_can_transport_invoke_cb (can_transport_instance_ctrl_t * p_ctrl,
                                        can_transport_event_t           event,
                                        uint8_t                         connection_id,
                                        can_transport_err_t             err)
{
    if (p_ctrl->p_callback != NULL)
    {
        can_transport_callback_args_t args;
        args.event         = event;
        args.connection_id = connection_id;
        args.error         = err;
        args.p_context     = p_ctrl->p_context;

        rm_can_transport_call_callback(p_ctrl, &args);
    }
}

/*******************************************************************************************************************//**
 * Reset all information of transmit session
 *
 * @param[in]     p_tx_session                Pointer to transmission session of related connection.
 **********************************************************************************************************************/
static void rm_can_transport_tx_reset (can_transport_tx_session_t * p_tx_session)
{
    p_tx_session->p_buf      = NULL;
    p_tx_session->total_len  = 0U;
    p_tx_session->offset     = 0U;
    p_tx_session->sn         = 1U;
    p_tx_session->bs_cnt     = 0U;
    p_tx_session->waiting_fc = CAN_TRANSPORT_TX_WAIT_NONE;
    p_tx_session->n_as_cnt   = 0U;
    p_tx_session->n_bs_cnt   = 0U;
    p_tx_session->stmin_cnt  = 0U;
    p_tx_session->state      = CAN_TRANSPORT_TX_STATE_IDLE;
}

/*******************************************************************************************************************//**
 * Reset all information of receive session
 *
 * @param[in]     p_rx_session                Pointer to receive session of related connection.
 **********************************************************************************************************************/
static void rm_can_transport_rx_reset (can_transport_rx_session_t * p_rx_session)
{
    p_rx_session->total_len     = 0U;
    p_rx_session->offset        = 0U;
    p_rx_session->expected_sn   = 1U;
    p_rx_session->bs_cnt        = 0U;
    p_rx_session->n_cr_cnt      = 0U;
    p_rx_session->n_ar_cnt      = 0U;
    p_rx_session->state         = CAN_TRANSPORT_RX_STATE_IDLE;
    p_rx_session->wft_cnt       = 0U;
    p_rx_session->pre_offset    = 0U;
    p_rx_session->pending_fc_fs = 0U;
    p_rx_session->n_br_cnt      = 0U;
    p_rx_session->rx_dl         = 0U;
}

/*******************************************************************************************************************//**
 * Loop to find connection id
 *
 * @param[in]     p_ctrl                   Pointer to the CAN Transport instance control block.
 * @param[in]     connection_id            Connection related to connection id.
 *
 * @retval  connection_id                  Connection id
 **********************************************************************************************************************/
static uint8_t rm_can_transport_find_conn_index (can_transport_instance_ctrl_t * p_ctrl, uint8_t connection_id) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* Loop all available connection */
    uint8_t num_of_connection = p_ctrl->p_connections_cfg->num_connection;

    for (uint8_t conn_index = 0; conn_index < num_of_connection; conn_index++)
    {
        if (connection_id == p_ctrl->p_connections_cfg->p_connections[conn_index].connection_id)
        {
            return conn_index;
        }
    }

    return CAN_TRANSPORT_INVALID_CONNECTION_NUM;
}

/*******************************************************************************************************************//**
 * Process to send single frame
 *
 * @param[in]     p_ctrl                    Pointer to CAN Transport instance control block.
 * @param[in]     p_tx_session              Pointer to transmission session of related connection.
 * @param[in]     p_can_connection          Pointer to CAN connection.
 *
 * @retval FSP_ERR_INVALID_DATA             Invalid data is detected
 * @retval FSP_SUCCESS                      Transmission of single frame is successful
 * @retval FSP_ERR_NOT_OPEN                 Control block not open.
 * @retval FSP_ERR_CAN_TRANSMIT_NOT_READY   Transmit in progress, cannot write data at this time.
 * @retval FSP_ERR_INVALID_ARGUMENT         Data length or buffer invalid.
 * @retval FSP_ERR_INVALID_MODE             An FD option was set on a non-FD frame.
 * @retval FSP_ERR_ASSERTION                Null pointer presented
 * @retval FSP_ERR_UNSUPPORTED              Selected buffer or frame format not supported
 **********************************************************************************************************************/
static fsp_err_t rm_can_transport_tx_send_sf (can_transport_instance_ctrl_t        * p_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                              can_transport_tx_session_t           * p_tx_session,
                                              can_transport_connection_cfg_t const * p_can_connection)
{
    fsp_err_t              err            = FSP_SUCCESS;
    uint8_t                offset         = 0U;
    uint8_t                dlc            = 0U;
    can_instance_t const * p_can_instance = (can_instance_t const *) p_ctrl->p_can;
    can_frame_t          * p_can_tx_frame = p_ctrl->p_can_tx_frame;

    /* Calculate offset of addressing mode and max payload size*/
    offset = rm_can_transport_pci_offset(p_can_connection->addr_mode);

    /* Set value 0 for frame data */
    (void) memset(p_can_tx_frame->data, 0, sizeof(p_can_tx_frame->data));

    /* Set addressing mode if addressing mode is extended/mixed */
    if (0U != offset)
    {
        if (CAN_TRANSPORT_ADDR_MODE_MIXED == p_can_connection->addr_mode)
        {
            p_can_tx_frame->data[0] = p_can_connection->tx_side.address_extension;
        }
        else
        {
            p_can_tx_frame->data[0] = p_can_connection->tx_side.target_addr;
        }
    }

    /* Add header id for Single frame */
    p_can_tx_frame->data[offset] = (uint8_t) (CAN_TRANSPORT_PCI_TYPE_SF << CAN_TRANSPORT_PCI_TYPE_SHIFT);

    /* Calculate position of SF Data length */
    /* Use 2-byte SF PCI escape when a 1-byte-PCI SF would not fit in a Classic CAN (<=8 byte) frame */
    if (((uint32_t) offset + 1UL + p_tx_session->total_len) > CAN_TRANSPORT_CC_MAX_DLC)
    {
        /* Escape form: byte0 low nibble = 0 (already set), byte1 = SF_DL */
        offset++;
        p_can_tx_frame->data[offset] = ((uint8_t) p_tx_session->total_len & CAN_TRANSPORT_BYTE_MASK);
    }
    else
    {
        p_can_tx_frame->data[offset] |= ((uint8_t) p_tx_session->total_len & CAN_TRANSPORT_NIBBLE_MASK);
    }

    /* Copy data from source (p_buf) to target frame */
    (void) memcpy(&p_can_tx_frame->data[offset + 1U], p_tx_session->p_buf, p_tx_session->total_len);

    /* Calculate dlc */
    dlc = (uint8_t) (offset + 1U + (uint8_t) p_tx_session->total_len);

    /* Prepare frame to send */
    p_can_tx_frame->id               = p_tx_session->tx_id;
    p_can_tx_frame->data_length_code = dlc;
    p_can_tx_frame->format           = p_tx_session->can_type;

    if (CAN_TRANSPORT_EXTEND_CAN_ID_DISABLED != p_can_connection->use_ext_can_id)
    {
        p_can_tx_frame->id_mode = CAN_ID_MODE_EXTENDED;
    }
    else
    {
        p_can_tx_frame->id_mode = CAN_ID_MODE_STANDARD;
    }

    p_can_tx_frame->labels =
        CAN_TRANSPORT_TX_LABEL_MAKE(p_can_connection->connection_id, CAN_TRANSPORT_TX_LABEL_TYPE_SF); /* PRQA S 3469 # Advisory D-4.9 */

    /* Send frame to CAN Driver */
    err = p_can_instance->p_api->write(p_can_instance->p_ctrl, p_tx_session->tx_buf, p_can_tx_frame);

    /* On write failure, leave the session untouched (state stays IDLE) so the caller can retry */
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /* Update state and status only after the frame has been accepted by the driver */
    p_tx_session->state      = CAN_TRANSPORT_TX_STATE_SF_SENT;
    p_tx_session->waiting_fc = CAN_TRANSPORT_TX_WAIT_CONFIRM;
    p_tx_session->n_as_cnt   = p_tx_session->n_as_tks;

    return err;
}

/*******************************************************************************************************************//**
 * Process to send First frame
 *
 * @param[in]     p_ctrl                    Pointer to CAN Transport instance control block.
 * @param[in]     p_tx_session              Pointer to transmission session of related connection.
 * @param[in]     p_can_connection          Pointer to CAN connection.
 *
 * @retval FSP_SUCCESS                      Transmission of first frame is successful
 * @retval FSP_ERR_NOT_OPEN                 Control block not open.
 * @retval FSP_ERR_CAN_TRANSMIT_NOT_READY   Transmit in progress, cannot write data at this time.
 * @retval FSP_ERR_INVALID_ARGUMENT         Data length or buffer invalid.
 * @retval FSP_ERR_INVALID_MODE             An FD option was set on a non-FD frame.
 * @retval FSP_ERR_ASSERTION                Null pointer presented
 * @retval FSP_ERR_UNSUPPORTED              Selected buffer or frame format not supported
 **********************************************************************************************************************/
static fsp_err_t rm_can_transport_tx_send_ff (can_transport_instance_ctrl_t        * p_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                              can_transport_tx_session_t           * p_tx_session,
                                              can_transport_connection_cfg_t const * p_can_connection)
{
    fsp_err_t              err            = FSP_SUCCESS;
    uint8_t                offset         = 0U;
    uint8_t                payload_max    = 0U;
    uint32_t               copy           = 0U;
    uint8_t                dlc            = 0U;
    uint32_t               ff_dl_min      = 0U;
    uint32_t               total_len      = p_tx_session->total_len;
    const can_instance_t * p_can_instance = p_ctrl->p_can;
    can_frame_t          * p_can_tx_frame = p_ctrl->p_can_tx_frame;

    /* Calculate offset of addressing mode*/
    offset = rm_can_transport_pci_offset(p_can_connection->addr_mode);

    /* Basic 12-bit length only (1..4294967295) */
    if (0U == total_len)
    {
        err = FSP_ERR_INVALID_ARGUMENT;

        return err;
    }

    /* Calculate FF_DL Min */
    ff_dl_min = rm_can_transport_ff_dl_min(p_tx_session->max_dlc, p_can_connection->addr_mode);

    if (total_len < ff_dl_min)
    {
        err = FSP_ERR_INVALID_ARGUMENT;

        return err;
    }

    /* Set value 0 for frame data */
    (void) memset(p_can_tx_frame->data, 0, sizeof(p_can_tx_frame->data));

    /* Set addressing mode if addressing mode is extended/mixed */
    if (0U != offset)
    {
        if (CAN_TRANSPORT_ADDR_MODE_MIXED == p_can_connection->addr_mode)
        {
            p_can_tx_frame->data[0] = p_can_connection->tx_side.address_extension;
        }
        else
        {
            p_can_tx_frame->data[0] = p_can_connection->tx_side.target_addr;
        }
    }

    /* Add header id for First frame */
    p_can_tx_frame->data[offset] = (uint8_t) (CAN_TRANSPORT_PCI_TYPE_FF << CAN_TRANSPORT_PCI_TYPE_SHIFT);

    /* Calculate position of FF Data length */
    if (CAN_TRANSPORT_DL_NON_ESCAPE_SEQUENCE < total_len)
    {
        /* Add 0 for next byte follow ISO spec */
        p_can_tx_frame->data[offset + 1U] = 0x00U;

        /* Add DL from byte 2nd to 5th */
        for (uint8_t index = 0U; index < 4U; index++)
        {
            p_can_tx_frame->data[offset + 2U +
                                 index] =
                (uint8_t) (total_len >> ((CAN_TRANSPORT_3_BYTES_TO_BIT - (CAN_TRANSPORT_BYTE_TO_BIT * index)) &
                                         CAN_TRANSPORT_BYTE_MASK));
        }

        /* Offset to Calculate used bytes (header: 1 byte , 0: 1 byte, DL: 4 bytes) */
        offset = offset + 6U;
    }
    else
    {
        /* Add 0 for byte 1st follow ISO spec */
        p_can_tx_frame->data[offset] |= (uint8_t) ((total_len >> 8U) & CAN_TRANSPORT_NIBBLE_MASK);

        /* Add DL for next byte */
        p_can_tx_frame->data[offset + 1U] = (uint8_t) (total_len & CAN_TRANSPORT_BYTE_MASK);

        /* Offset to Calculate used bytes (header: 1 byte, DL: 1 byte) */
        offset = offset + 2U;
    }

    /* Calculate used payloads. offset already includes the First Frame PCI and length bytes (and the address byte),
     * so the capacity is simply what is left of the frame. rm_can_transport_payload_max() must not be used here: it
     * subtracts one more PCI byte, hence the dedicated First Frame helper. */
    payload_max = rm_can_transport_ff_payload_max(p_tx_session->max_dlc, offset);

    /* Calculate number of payload data can be used to transmit */
    copy = (total_len < payload_max) ? total_len : payload_max;

    (void) memcpy(&p_can_tx_frame->data[offset], p_tx_session->p_buf, copy);

    /* The actual dlc need to be sent (include header, DL, data) */
    dlc = (uint8_t) (offset + (uint8_t) copy);

    /* Prepare frame to send */
    p_can_tx_frame->id               = p_tx_session->tx_id;
    p_can_tx_frame->data_length_code = dlc;
    p_can_tx_frame->format           = p_tx_session->can_type;

    if (CAN_TRANSPORT_EXTEND_CAN_ID_DISABLED != p_can_connection->use_ext_can_id)
    {
        p_can_tx_frame->id_mode = CAN_ID_MODE_EXTENDED;
    }
    else
    {
        p_can_tx_frame->id_mode = CAN_ID_MODE_STANDARD;
    }

    p_can_tx_frame->labels =
        CAN_TRANSPORT_TX_LABEL_MAKE(p_can_connection->connection_id, CAN_TRANSPORT_TX_LABEL_TYPE_FF); /* PRQA S 3469 # Advisory D-4.9 */

    /* Send frame to CAN Driver */
    err = p_can_instance->p_api->write(p_can_instance->p_ctrl, p_tx_session->tx_buf, p_can_tx_frame);

    /* On write failure, leave the session untouched (state stays IDLE) so the caller can retry */
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /* Update state and status only after the frame has been accepted by the driver */
    p_tx_session->offset     = copy;
    p_tx_session->state      = CAN_TRANSPORT_TX_STATE_FF_SENT;
    p_tx_session->waiting_fc = CAN_TRANSPORT_TX_WAIT_CONFIRM;
    p_tx_session->n_as_cnt   = p_tx_session->n_as_tks;
    p_tx_session->sn         = 1U;
    p_tx_session->bs_cnt     = 0U;

    return err;
}

/*******************************************************************************************************************//**
 * Process to send Consecutive frame
 *
 * @param[in]     p_ctrl                    Pointer to CAN Transport instance control block.
 * @param[in]     p_tx_session              Pointer to transmission session of related connection.
 * @param[in]     p_can_connection          Pointer to CAN connection.
 *
 * @retval FSP_SUCCESS                     Transmission of consecutive frame is successful
 * @retval FSP_ERR_INVALID_DATA            Invalid data is detected
 * @retval FSP_ERR_NOT_OPEN                 Control block not open.
 * @retval FSP_ERR_CAN_TRANSMIT_NOT_READY   Transmit in progress, cannot write data at this time.
 * @retval FSP_ERR_INVALID_ARGUMENT         Data length or buffer invalid.
 * @retval FSP_ERR_INVALID_MODE             An FD option was set on a non-FD frame.
 * @retval FSP_ERR_ASSERTION                Null pointer presented
 * @retval FSP_ERR_UNSUPPORTED              Selected buffer or frame format not supported
 **********************************************************************************************************************/
static fsp_err_t rm_can_transport_tx_send_cf (can_transport_instance_ctrl_t        * p_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                              can_transport_tx_session_t           * p_tx_session,
                                              can_transport_connection_cfg_t const * p_can_connection)
{
    fsp_err_t              err            = FSP_SUCCESS;
    uint8_t                offset         = 0U;
    uint8_t                payload_max    = 0U;
    uint32_t               remain         = 0U;
    uint32_t               copy           = 0U;
    uint8_t                dlc            = 0U;
    const can_instance_t * p_can_instance = p_ctrl->p_can;
    can_frame_t          * p_can_tx_frame = p_ctrl->p_can_tx_frame;

    /* Calculate offset of addressing mode and max payload size*/
    offset      = rm_can_transport_pci_offset(p_can_connection->addr_mode);
    payload_max = rm_can_transport_payload_max(p_tx_session->max_dlc, offset);

    /* Check if payload of frame larger than payload max  */
    if (p_tx_session->offset >= p_tx_session->total_len)
    {
        err = FSP_ERR_INVALID_DATA;

        return err;
    }

    /* Set value 0 for frame data */
    (void) memset(p_can_tx_frame->data, 0, sizeof(p_can_tx_frame->data));

    /* Set addressing mode if addressing mode is extended/mixed */
    if (0U != offset)
    {
        if (CAN_TRANSPORT_ADDR_MODE_MIXED == p_can_connection->addr_mode)
        {
            p_can_tx_frame->data[0] = p_can_connection->tx_side.address_extension;
        }
        else
        {
            p_can_tx_frame->data[0] = p_can_connection->tx_side.target_addr;
        }
    }

    /* Add header id for Consecutive frame */
    p_can_tx_frame->data[offset] =
        (uint8_t) ((CAN_TRANSPORT_PCI_TYPE_CF << CAN_TRANSPORT_PCI_TYPE_SHIFT) |
                   (p_tx_session->sn & CAN_TRANSPORT_NIBBLE_MASK));

    /* Calculate remaining data and copy need to be used for send CF*/
    remain = p_tx_session->total_len - p_tx_session->offset;
    copy   = (remain > payload_max) ? payload_max : remain;

    /* Copy data from source (p_buf) to target frame */
    (void) memcpy(&p_can_tx_frame->data[offset + 1U], &p_tx_session->p_buf[p_tx_session->offset], copy);

    /* Calculate dlc */
    dlc = (uint8_t) (offset + 1U + (uint8_t) copy);

    /* Prepare frame to send */
    p_can_tx_frame->id               = p_tx_session->tx_id;
    p_can_tx_frame->data_length_code = dlc;
    p_can_tx_frame->format           = p_tx_session->can_type;

    if (CAN_TRANSPORT_EXTEND_CAN_ID_DISABLED != p_can_connection->use_ext_can_id)
    {
        p_can_tx_frame->id_mode = CAN_ID_MODE_EXTENDED;
    }
    else
    {
        p_can_tx_frame->id_mode = CAN_ID_MODE_STANDARD;
    }

    p_can_tx_frame->labels =
        CAN_TRANSPORT_TX_LABEL_MAKE(p_can_connection->connection_id, CAN_TRANSPORT_TX_LABEL_TYPE_CF); /* PRQA S 3469 # Advisory D-4.9 */

    /* Send frame to CAN Driver */
    err = p_can_instance->p_api->write(p_can_instance->p_ctrl, p_tx_session->tx_buf, p_can_tx_frame);

    /* On write failure, do not advance the session (offset/sn/bs_cnt kept);
     * the periodic MainFunction will retry this CF on the next tick */
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /* After putting CF on bus, wait TX confirm, then pace by STmin */
    p_tx_session->state = CAN_TRANSPORT_TX_STATE_SEND_CF;

    /* Status to waiting TX confirmation */
    p_tx_session->waiting_fc = CAN_TRANSPORT_TX_WAIT_CONFIRM;
    p_tx_session->n_as_cnt   = p_tx_session->n_as_tks;

    /* Offset to save sent frame */
    p_tx_session->offset += copy;

    /* Increase Sequence number */
    p_tx_session->sn = (uint8_t) ((p_tx_session->sn + 1U) & CAN_TRANSPORT_NIBBLE_MASK);

    /* Count Block Size for each sending frame */
    p_tx_session->bs_cnt++;

    return err;
}

/*******************************************************************************************************************//**
 * Process to handle Flow Control frame
 *
 * @param[in]     p_ctrl                Pointer to CAN Transport instance control block.
 * @param[in]     p_tx_session          Pointer to transmission session of related connection.
 * @param[in]     p_can_connection      Pointer to CAN connection.
 * @param[in]     p_data                Pointer to frame data.
 **********************************************************************************************************************/
static void rm_can_transport_tx_process_fc (can_transport_instance_ctrl_t        * p_ctrl,
                                            can_transport_tx_session_t           * p_tx_session,
                                            can_transport_connection_cfg_t const * p_can_connection,
                                            uint8_t const                        * p_data)
{
    uint8_t offset = 0U;
    uint8_t fc_fs  = 0U;
    uint8_t fc_bs  = 0U;
    uint8_t fc_st  = 0U;

    /* Calculate offset of addressing mode*/
    offset = rm_can_transport_pci_offset(p_can_connection->addr_mode);

    /* Validate addressing extension if used */
    if (0U != offset)
    {
        if (CAN_TRANSPORT_ADDR_MODE_EXTENDED == p_can_connection->addr_mode)
        {
            if (p_data[0] != p_can_connection->tx_side.source_addr)
            {

                /* Ignore frames not addressed to this connection. */
                return;
            }
        }
        else if (CAN_TRANSPORT_ADDR_MODE_MIXED == p_can_connection->addr_mode)
        {
            if (p_data[0] != p_can_connection->tx_side.address_extension)
            {

                /* Ignore frames not addressed to this connection. */
                return;
            }
        }
        else
        {
            /* Do nothing */
        }
    }

    /* Get flow status, block size, STmin */
    fc_fs = (uint8_t) (p_data[offset] & CAN_TRANSPORT_NIBBLE_MASK);
    fc_bs = p_data[offset + 1U];
    fc_st = p_data[offset + 2U];

    /* Check if flow status is Continue to Send */

    if (CAN_TRANSPORT_FC_FS_CTS == fc_fs)
    {
        p_tx_session->waiting_fc = CAN_TRANSPORT_TX_WAIT_NONE;
        p_tx_session->bs_cnt     = 0U;
        p_tx_session->bs         = fc_bs;
        p_tx_session->stmin      = fc_st;
        p_tx_session->stmin_cnt  = rm_can_transport_stmin_to_ticks(p_ctrl, fc_st);
        p_tx_session->state      = CAN_TRANSPORT_TX_STATE_SEND_CF;

        /* Now ready to send next CF after stmin (stmin_cnt could be 0) */
    }
    /* Check if flow status is wait to receive the next CF frame */
    else if (CAN_TRANSPORT_FC_FS_WAIT == fc_fs)
    {
        /* Reset N_Bs */
        p_tx_session->n_bs_cnt = p_tx_session->n_bs_tks;
    }
    /* Check if flow status is overflow */
    else if (CAN_TRANSPORT_FC_FS_OVFLW == fc_fs)
    {
        p_tx_session->state = CAN_TRANSPORT_TX_STATE_ABORT;
        rm_can_transport_invoke_cb(p_ctrl,
                                   CAN_TRANSPORT_EVENT_ERROR,
                                   p_can_connection->connection_id,
                                   CAN_TRANSPORT_ERR_FC_OVFL);

        /* Reset transmit session */
        rm_can_transport_tx_reset(p_tx_session);
    }
    else
    {
        /* Reserved/unsupported Flow Status value received.
         * Treat all other values as N_INVALID_FS and abort the transfer.
         */
        rm_can_transport_invoke_cb(p_ctrl,
                                   CAN_TRANSPORT_EVENT_ERROR,
                                   p_can_connection->connection_id,
                                   CAN_TRANSPORT_ERR_INVALID_FS);

        rm_can_transport_tx_reset(p_tx_session);

        return;
    }
}

/*******************************************************************************************************************//**
 * Process to send Flow Control frame
 *
 * @param[in]     p_ctrl                    Pointer to CAN Transport instance control block.
 * @param[in]     p_rx_session              Pointer to transmission session of related connection.
 * @param[in]     p_can_connection          Pointer to CAN connection.
 * @param[in]     fc_fs                        Flow status of CAN Connection.
 *
 * @retval FSP_SUCCESS                      Transmission of flow control frame is successful
 * @retval FSP_ERR_INVALID_STATE            Invalid state is detected
 * @retval FSP_ERR_NOT_OPEN                 Control block not open.
 * @retval FSP_ERR_CAN_TRANSMIT_NOT_READY   Transmit in progress, cannot write data at this time.
 * @retval FSP_ERR_INVALID_ARGUMENT         Data length or buffer invalid.
 * @retval FSP_ERR_INVALID_MODE             An FD option was set on a non-FD frame.
 * @retval FSP_ERR_ASSERTION                Null pointer presented
 * @retval FSP_ERR_UNSUPPORTED              Selected buffer or frame format not supported
 **********************************************************************************************************************/
static fsp_err_t rm_can_transport_rx_send_fc (can_transport_instance_ctrl_t        * p_ctrl,
                                              can_transport_rx_session_t           * p_rx_session,
                                              can_transport_connection_cfg_t const * p_can_connection,
                                              uint8_t                                fc_fs)
{
    fsp_err_t              err            = FSP_SUCCESS;
    uint8_t                offset         = 0;
    uint8_t                dlc            = 0;
    const can_instance_t * p_can_instance = p_ctrl->p_can;
    can_frame_t          * p_can_tx_frame = p_ctrl->p_can_tx_frame;

    /* Calculate offset of addressing mode*/
    offset = rm_can_transport_pci_offset(p_can_connection->addr_mode);

    /* Build the frame directly in the transmit frame buffer; clear it first */
    (void) memset(p_can_tx_frame->data, 0, sizeof(p_can_tx_frame->data));

    if (0U != offset)
    {
        /* For responses (FC) used correct address */
        if (CAN_TRANSPORT_ADDR_MODE_MIXED == p_can_connection->addr_mode)
        {
            p_can_tx_frame->data[0] = p_can_connection->tx_side.address_extension;
        }
        else
        {
            p_can_tx_frame->data[0] = p_can_connection->tx_side.target_addr;
        }
    }

    /* Add header id for Flow Control Type */
    p_can_tx_frame->data[offset] =
        (uint8_t) ((CAN_TRANSPORT_PCI_TYPE_FC << CAN_TRANSPORT_PCI_TYPE_SHIFT) | (fc_fs & CAN_TRANSPORT_NIBBLE_MASK));

    /* Get value of Block size, STmin and add to PCI of FC frame */
    p_can_tx_frame->data[offset + 1U] = p_can_connection->bs;
    p_can_tx_frame->data[offset + 2U] = p_can_connection->stmin;

    /* Calculate dlc */
    dlc = (uint8_t) (offset + 3u);

    /* Check N_WFTmax before sending FC.WAIT */
    if (CAN_TRANSPORT_FC_FS_WAIT == fc_fs)
    {
        /* If N_WFTmax = 0, FC.WAIT shall not be used */
        if (0U == p_can_connection->n_wftmax)
        {
            return FSP_ERR_INVALID_STATE;
        }

        /* Allow only N_WFTmax consecutive WAIT frames, then abort */
        if (p_rx_session->wft_cnt >= p_can_connection->n_wftmax)
        {
            rm_can_transport_invoke_cb(p_ctrl,
                                       CAN_TRANSPORT_EVENT_ERROR,
                                       p_can_connection->connection_id,
                                       CAN_TRANSPORT_ERR_WFT_OVERRUN);
            rm_can_transport_rx_reset(p_rx_session);

            return FSP_ERR_INVALID_STATE;
        }
    }

    /* Prepare frame to send */
    p_can_tx_frame->id               = p_rx_session->fc_tx_id;
    p_can_tx_frame->data_length_code = dlc;
    p_can_tx_frame->format           = p_rx_session->can_type;

    if (CAN_TRANSPORT_EXTEND_CAN_ID_DISABLED != p_can_connection->use_ext_can_id)
    {
        p_can_tx_frame->id_mode = CAN_ID_MODE_EXTENDED;
    }
    else
    {
        p_can_tx_frame->id_mode = CAN_ID_MODE_STANDARD;
    }

    p_can_tx_frame->labels =
        CAN_TRANSPORT_TX_LABEL_MAKE(p_can_connection->connection_id, CAN_TRANSPORT_TX_LABEL_TYPE_FC); /* PRQA S 3469 # Advisory D-4.9 */

    /*
     * Publish the pending Flow Control BEFORE the frame is queued. Once write() has started the transmission, the
     * transmit confirmation of this FC and the first Consecutive Frame of the sender can be handled before write()
     * returns. Both must already find the session in WAIT_FC_TX with the pending flow status, otherwise the
     * confirmation resets the session and the Consecutive Frame is dropped.
     */
    can_transport_rx_state_t previous_state = p_rx_session->state;
    uint8_t  previous_pending_fs            = p_rx_session->pending_fc_fs;
    uint16_t previous_n_ar_cnt              = p_rx_session->n_ar_cnt;

    p_rx_session->pending_fc_fs = fc_fs;
    p_rx_session->n_ar_cnt      = p_rx_session->n_ar_tks;
    p_rx_session->state         = CAN_TRANSPORT_RX_STATE_WAIT_FC_TX;

    /* Send frame to CAN Driver */
    err = p_can_instance->p_api->write(p_can_instance->p_ctrl, p_can_connection->tx_buf, p_can_tx_frame);

    if (FSP_SUCCESS == err)
    {
        /* Update the WAIT-frame counter only after the FC has actually been queued */
        if (CAN_TRANSPORT_FC_FS_WAIT == fc_fs)
        {
            p_rx_session->wft_cnt++;
        }
        else
        {
            /* CTS/OVFL break the WAIT sequence */
            p_rx_session->wft_cnt = 0U;
        }
    }
    else
    {
        /* The FC was not queued: restore the session so the request can be retried */
        p_rx_session->pending_fc_fs = previous_pending_fs;
        p_rx_session->n_ar_cnt      = previous_n_ar_cnt;
        p_rx_session->state         = previous_state;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Query whether the consumer/upper layer is ready to accept more data.
 *
 * @param[in]     p_can_connection      Pointer to CAN connection.
 *
 * @retval        true                  No hook configured, or the hook reports ready.
 * @retval        false                 A hook is configured and reports not ready.
 **********************************************************************************************************************/
static bool rm_can_transport_rx_ready (can_transport_connection_cfg_t const * p_can_connection)
{
    if (NULL == p_can_connection->p_rx_ready)
    {

        /* No consumer-ready hook: always ready (default behaviour) */
        return true;
    }

    return p_can_connection->p_rx_ready(p_can_connection->connection_id);
}

/*******************************************************************************************************************//**
 * Request permission for the sender to continue: send FC.CTS if the consumer is ready,
 * otherwise send FC.WAIT and start the N_Br poll. The N_WFTmax ceiling is enforced inside
 * rm_can_transport_rx_send_fc().
 *
 * @param[in]     p_ctrl                Pointer to CAN Transport instance control block.
 * @param[in]     p_rx_session          Pointer to receive session of related connection.
 * @param[in]     p_can_connection      Pointer to CAN connection.
 **********************************************************************************************************************/
static void rm_can_transport_rx_request_cts (can_transport_instance_ctrl_t        * p_ctrl,
                                             can_transport_rx_session_t           * p_rx_session,
                                             can_transport_connection_cfg_t const * p_can_connection)
{
    if (rm_can_transport_rx_ready(p_can_connection))
    {
        (void) rm_can_transport_rx_send_fc(p_ctrl, p_rx_session, p_can_connection, CAN_TRANSPORT_FC_FS_CTS);
    }
    else
    {
        /* Consumer not ready: send FC.WAIT and (re)arm the N_Br poll interval */
        if (FSP_SUCCESS ==
            rm_can_transport_rx_send_fc(p_ctrl, p_rx_session, p_can_connection, CAN_TRANSPORT_FC_FS_WAIT))
        {
            p_rx_session->n_br_cnt = p_rx_session->n_br_tks;
        }
    }
}

/*******************************************************************************************************************//**
 * Process to handle single frame
 *
 * @param[in]     p_ctrl                Pointer to CAN Transport instance control block.
 * @param[in]     p_rx_session          Pointer to transmission session of related connection.
 * @param[in]     p_can_connection      Pointer to CAN connection.
 * @param[in]     p_data                Pointer to frame data.
 * @param[in]     dlc                   Data length code of frame.
 **********************************************************************************************************************/
static void rm_can_transport_rx_handle_sf (can_transport_instance_ctrl_t        * p_ctrl,
                                           can_transport_rx_session_t           * p_rx_session,
                                           can_transport_connection_cfg_t const * p_can_connection,
                                           uint8_t const                        * p_data,
                                           uint8_t                                dlc)
{
    /* Check allow overwrite frame. A completed Single Frame leaves the state IDLE but total_len keeps marking an
     * unread N-SDU, so it is still busy until RM_CAN_TRANSPORT_Read() resets the session. */
    if ((CAN_TRANSPORT_RX_STATE_IDLE != p_rx_session->state) || (0U != p_rx_session->total_len))
    {
        if (CAN_TRANSPORT_BUFFER_OVERWRITE_DISABLED != p_can_connection->allow_overwrite)
        {
            /* Overwrite current session */
            rm_can_transport_rx_reset(p_rx_session);
        }
        else
        {
            /*Connection is busy, reject frame */
            rm_can_transport_invoke_cb(p_ctrl,
                                       CAN_TRANSPORT_EVENT_ERROR,
                                       p_can_connection->connection_id,
                                       CAN_TRANSPORT_ERR_BUSY);

            return;
        }
    }

    /* Calculate offset of addressing mode*/
    uint8_t offset = rm_can_transport_pci_offset(p_can_connection->addr_mode);

    /* Get PCI from frame */
    uint8_t pci = p_data[offset];

    /* Take the low 4 bits for length code */
    uint8_t data_len = (uint8_t) (pci & CAN_TRANSPORT_NIBBLE_MASK);

    /* If the low 4 bits is 0 -> message is Single Frame with length larger than 8 bytes */
    if (0U == data_len)
    {
        /* The extended length byte must be present in the received frame */
        if (dlc <= (uint8_t) (offset + 1U))
        {
            rm_can_transport_invoke_cb(p_ctrl,
                                       CAN_TRANSPORT_EVENT_ERROR,
                                       p_can_connection->connection_id,
                                       CAN_TRANSPORT_ERR_PARAM);

            return;
        }

        /* Increase offset for position of data */
        offset++;
        data_len = (uint8_t) (p_data[offset] & CAN_TRANSPORT_BYTE_MASK);

        /* A received SF with SF_DL = 0 shall be ignored. */
        if (0U == data_len)
        {
            return;
        }
    }

    /* If length is larger than buffer size, error overflow is detected */
    if ((uint32_t) data_len > p_rx_session->buf_size)
    {
        rm_can_transport_invoke_cb(p_ctrl,
                                   CAN_TRANSPORT_EVENT_ERROR,
                                   p_can_connection->connection_id,
                                   CAN_TRANSPORT_ERR_OVERFLOW);

        return;
    }

    /* If length is larger than dlc, length of frame is invalid */
    if ((uint8_t) (offset + 1U + data_len) > dlc)
    {
        rm_can_transport_invoke_cb(p_ctrl,
                                   CAN_TRANSPORT_EVENT_ERROR,
                                   p_can_connection->connection_id,
                                   CAN_TRANSPORT_ERR_PARAM);

        return;
    }

    p_rx_session->total_len = data_len;

    /* The whole N-SDU is in the buffer: RM_CAN_TRANSPORT_Read() in streaming mode reads it and resets the session */
    p_rx_session->offset     = data_len;
    p_rx_session->pre_offset = 0U;

    /* Copy received frame to buffer stack */
    (void) memcpy(p_rx_session->p_buf, &p_data[offset + 1U], p_rx_session->total_len);

    /* Return callback that all frames are received */
    rm_can_transport_invoke_cb(p_ctrl,
                               CAN_TRANSPORT_EVENT_RX_COMPLETE,
                               p_can_connection->connection_id,
                               CAN_TRANSPORT_ERR_NONE);
}

/*******************************************************************************************************************//**
 * Process to handle First frame
 *
 * @param[in]     p_ctrl                Pointer to CAN Transport instance control block.
 * @param[in]     p_rx_session          Pointer to transmission session of related connection.
 * @param[in]     p_can_connection      Pointer to CAN connection.
 * @param[in]     p_data                Pointer to frame data.
 * @param[in]     dlc                   Data length code of frame.
 **********************************************************************************************************************/
static void rm_can_transport_rx_handle_ff (can_transport_instance_ctrl_t        * p_ctrl,
                                           can_transport_rx_session_t           * p_rx_session,
                                           can_transport_connection_cfg_t const * p_can_connection,
                                           uint8_t const                        * p_data,
                                           uint8_t                                dlc)
{
    if (CAN_TRANSPORT_RX_STATE_IDLE != p_rx_session->state)
    {
        if (CAN_TRANSPORT_BUFFER_OVERWRITE_DISABLED != p_can_connection->allow_overwrite)
        {
            /* Overwrite current session */
            rm_can_transport_rx_reset(p_rx_session);
        }
        else
        {
            /*Connection is busy, reject frame */
            rm_can_transport_invoke_cb(p_ctrl,
                                       CAN_TRANSPORT_EVENT_ERROR,
                                       p_can_connection->connection_id,
                                       CAN_TRANSPORT_ERR_BUSY);

            return;
        }
    }

    /* ISO 15765-2: RX_DL is derived from the First Frame CAN_DL.
     * CAN_DL < 8 is invalid and any CAN_DL that is not a valid CAN FD length makes the FF malformed.
     * Reject such a First Frame with CAN_TRANSPORT_ERR_PARAM and abort the reception. */
    if (!rm_can_transport_can_dl_valid(dlc))
    {
        rm_can_transport_invoke_cb(p_ctrl,
                                   CAN_TRANSPORT_EVENT_ERROR,
                                   p_can_connection->connection_id,
                                   CAN_TRANSPORT_ERR_PARAM);
        rm_can_transport_rx_reset(p_rx_session);

        return;
    }

    /* Calculate offset of addressing mode*/
    uint8_t offset = rm_can_transport_pci_offset(p_can_connection->addr_mode);

    /* Get PCI from frame */
    uint8_t pci0 = p_data[offset];

    /* Take the low 4 bits of pci and the next byte for length code */
    uint32_t total = (((uint32_t) pci0 & CAN_TRANSPORT_NIBBLE_MASK) << 8) | p_data[offset + 1U];

    /* If the total is 0 -> First Frame uses the escape sequence (FF_DL encoded in the following 4 bytes) */
    if (0U == total)
    {
        /* Calculate total length for First Frame with Escape Sequence */
        for (uint8_t index = 0; index < 4U; index++)
        {
            total = (total << 8) | p_data[offset + 2U + index];
        }

        /* Number of bytes using for N_PCI */
        offset |= CAN_TRANSPORT_PCI_EQ_FF_BYTES;

        /* ISO 15765-2 (9.6.3.2): when the escape sequence is used but the decoded FF_DL is less than or
         * equal to 4095 (including FF_DL == 0), the First Frame is malformed. The network layer shall
         * ignore the FF N_PDU and shall not transmit a Flow Control N_PDU. */
        if (total <= CAN_TRANSPORT_DL_NON_ESCAPE_SEQUENCE)
        {
            return;
        }
    }
    else
    {
        /* Number of bytes using for N_PCI */
        offset |= CAN_TRANSPORT_PCI_NON_EQ_FF_BYTES;
    }

    /* Calculate max payload size. offset already includes the First Frame PCI and length bytes, so the capacity is
     * what is left of the frame (rm_can_transport_payload_max() would subtract one more PCI byte). */
    uint8_t payload_max = rm_can_transport_ff_payload_max(p_rx_session->max_dlc, offset);

    /*Calculate available payload, include: PCI and FFDL */
    uint8_t available = (uint8_t) (dlc - (offset));
    uint8_t copy      = (available > payload_max) ? payload_max : available;

    /* FF_DL that fits within a single frame's first chunk is malformed (must be an SF) */
    if (total <= (uint32_t) payload_max)
    {
        rm_can_transport_invoke_cb(p_ctrl,
                                   CAN_TRANSPORT_EVENT_ERROR,
                                   p_can_connection->connection_id,
                                   CAN_TRANSPORT_ERR_PARAM);

        return;
    }

    /* Invoke call back when RX Streaming Mode enabled */
    if (CAN_TRANSPORT_RX_MODE_NON_STREAMING == p_rx_session->rx_buf_mode)
    {
        /* If total length is larger than buffer size, error overflow is detected */
        if (total > p_rx_session->buf_size)
        {
            (void) rm_can_transport_rx_send_fc(p_ctrl, p_rx_session, p_can_connection, CAN_TRANSPORT_FC_FS_OVFLW);

            rm_can_transport_invoke_cb(p_ctrl,
                                       CAN_TRANSPORT_EVENT_ERROR,
                                       p_can_connection->connection_id,
                                       CAN_TRANSPORT_ERR_OVERFLOW);
            rm_can_transport_rx_reset(p_rx_session);

            return;
        }
    }

    /* The first chunk is copied into the RX buffer: in streaming mode the buffer is only a one-frame staging area,
     * so check the chunk fits before copying. */
    if ((uint32_t) copy > p_rx_session->buf_size)
    {
        (void) rm_can_transport_rx_send_fc(p_ctrl, p_rx_session, p_can_connection, CAN_TRANSPORT_FC_FS_OVFLW);

        rm_can_transport_invoke_cb(p_ctrl,
                                   CAN_TRANSPORT_EVENT_ERROR,
                                   p_can_connection->connection_id,
                                   CAN_TRANSPORT_ERR_OVERFLOW);
        rm_can_transport_rx_reset(p_rx_session);

        return;
    }

    /* Update information of receive session */
    p_rx_session->total_len   = total;
    p_rx_session->rx_dl       = dlc;   ///< Store RX_DL from FF CAN_DL for later CF length validation
    p_rx_session->offset      = 0U;
    p_rx_session->expected_sn = 1U;
    p_rx_session->bs_cnt      = 0U;
    p_rx_session->state       = CAN_TRANSPORT_RX_STATE_WAIT_FC_TX;
    p_rx_session->n_ar_cnt    = p_rx_session->n_ar_tks;
    p_rx_session->wft_cnt     = 0U;
    p_rx_session->pre_offset  = 0U;

    /* Copy received frame to buffer stack */
    (void) memcpy(&p_rx_session->p_buf[0], &p_data[offset], copy);
    p_rx_session->offset = copy;

    /* If total fits within FF payload, complete immediately */
    if (p_rx_session->offset >= p_rx_session->total_len)
    {
        rm_can_transport_invoke_cb(p_ctrl,
                                   CAN_TRANSPORT_EVENT_RX_COMPLETE,
                                   p_can_connection->connection_id,
                                   CAN_TRANSPORT_ERR_NONE);

        return;
    }
    else
    {
        /* Invoke call back when RX Streaming Mode enabled */
        if (CAN_TRANSPORT_RX_MODE_STREAMING == p_rx_session->rx_buf_mode)
        {
            rm_can_transport_invoke_cb(p_ctrl,
                                       CAN_TRANSPORT_EVENT_RX_COMPLETE,
                                       p_can_connection->connection_id,
                                       CAN_TRANSPORT_ERR_NONE);
        }
    }

    /* Send FC (CTS if consumer ready, otherwise WAIT + start N_Br) */
    rm_can_transport_rx_request_cts(p_ctrl, p_rx_session, p_can_connection);
}

/*******************************************************************************************************************//**
 * Process to handle Consecutive frame
 *
 * @param[in]     p_ctrl                Pointer to CAN Transport instance control block.
 * @param[in]     p_rx_session          Pointer to transmission session of related connection.
 * @param[in]     p_can_connection      Pointer to CAN connection.
 * @param[in]     p_data                Pointer to frame data.
 * @param[in]     dlc                   Data length code of frame.
 **********************************************************************************************************************/
static void rm_can_transport_rx_handle_cf (can_transport_instance_ctrl_t        * p_ctrl,
                                           can_transport_rx_session_t           * p_rx_session,
                                           can_transport_connection_cfg_t const * p_can_connection,
                                           uint8_t const                        * p_data,
                                           uint8_t                                dlc)
{
    /* Calculate offset of addressing mode*/
    uint8_t offset = rm_can_transport_pci_offset(p_can_connection->addr_mode);
    p_rx_session->pre_offset = 0U;
    uint8_t pci = p_data[offset];
    uint8_t sn  = (uint8_t) (pci & CAN_TRANSPORT_NIBBLE_MASK);

    /* Calculate max payload size */
    uint8_t payload_max = rm_can_transport_payload_max(p_rx_session->max_dlc, offset);

    /*
     * Accept a CF when we are receiving CFs, or when we have already dispatched
     * FC CTS and are only awaiting our own FC TX-confirmation. The arrival of a
     * CF proves the FC reached the sender, so it is safe to start reception even
     * if the FC TX-confirmation has not been processed yet. This avoids stalling
     * reception when the lower layer does not deliver a usable FC TX-confirmation.
     */
    if ((CAN_TRANSPORT_RX_STATE_RECV_CF != p_rx_session->state) &&
        (CAN_TRANSPORT_RX_STATE_WAIT_FC_TX != p_rx_session->state))
    {
        return;
    }

    /* A CF carries the PCI byte and at least one payload byte: reject a shorter frame before computing the payload
     * length, otherwise the unsigned subtraction underflows and bytes that were never received are copied. */
    if (dlc < (uint8_t) (offset + 2U))
    {
        rm_can_transport_invoke_cb(p_ctrl,
                                   CAN_TRANSPORT_EVENT_ERROR,
                                   p_can_connection->connection_id,
                                   CAN_TRANSPORT_ERR_PARAM);
        rm_can_transport_rx_reset(p_rx_session);

        return;
    }

    uint8_t available = (uint8_t) (dlc - (offset + 1U));
    uint8_t copy      = (available > payload_max) ? payload_max : available;

    /* First CF after CTS: promote to RECV_CF and stop N_Ar */
    if (CAN_TRANSPORT_RX_STATE_WAIT_FC_TX == p_rx_session->state)
    {
        /* Only a CTS grant allows CF reception; WAIT/OVFL pending must not */
        if (CAN_TRANSPORT_FC_FS_CTS != p_rx_session->pending_fc_fs)
        {
            return;
        }

        p_rx_session->state         = CAN_TRANSPORT_RX_STATE_RECV_CF;
        p_rx_session->pending_fc_fs = 0U;
        p_rx_session->n_ar_cnt      = 0U;
        p_rx_session->n_cr_cnt      = p_rx_session->n_cr_tks;
    }

    /* Check if sequence number of frame is not expected sequence number */
    if ((p_rx_session->expected_sn & CAN_TRANSPORT_NIBBLE_MASK) != sn)
    {
        rm_can_transport_invoke_cb(p_ctrl,
                                   CAN_TRANSPORT_EVENT_SEQ_ERROR,
                                   p_can_connection->connection_id,
                                   CAN_TRANSPORT_ERR_SEQ);
        rm_can_transport_rx_reset(p_rx_session);

        return;
    }

    /* ISO 15765-2: every non-final Consecutive Frame must use the RX_DL established by the First Frame.
     * Only the final CF (the one that completes the N-SDU) may carry a smaller CAN_DL. A non-final CF whose
     * CAN_DL differs from RX_DL is malformed: report CAN_TRANSPORT_ERR_PARAM and abort the reception. */
    if (0U != p_rx_session->rx_dl)
    {
        uint32_t remain_before = p_rx_session->total_len - p_rx_session->offset;
        uint8_t  cf_capacity   = (uint8_t) (p_rx_session->rx_dl - (offset + 1U));

        if ((remain_before > (uint32_t) cf_capacity) && (dlc != p_rx_session->rx_dl))
        {
            rm_can_transport_invoke_cb(p_ctrl,
                                       CAN_TRANSPORT_EVENT_ERROR,
                                       p_can_connection->connection_id,
                                       CAN_TRANSPORT_ERR_PARAM);
            rm_can_transport_rx_reset(p_rx_session);

            return;
        }
    }

    /* Last CF: copy only the remaining bytes of the N-SDU, ignore padding */
    {
        uint32_t remain = p_rx_session->total_len - p_rx_session->offset;
        if ((uint32_t) copy > remain)
        {
            copy = (uint8_t) remain;
        }
    }

    /* Non-streaming mode assembles the whole N-SDU (offset + copy) in the RX buffer, streaming mode only stages one
     * frame (copy). Either way the copy must fit in the RX buffer, otherwise overflow error is returned. */
    uint32_t required_size = (CAN_TRANSPORT_RX_MODE_STREAMING == p_rx_session->rx_buf_mode) ?
                             (uint32_t) copy :
                             (p_rx_session->offset + (uint32_t) copy);

    if (required_size > p_rx_session->buf_size)
    {
        rm_can_transport_invoke_cb(p_ctrl,
                                   CAN_TRANSPORT_EVENT_ERROR,
                                   p_can_connection->connection_id,
                                   CAN_TRANSPORT_ERR_OVERFLOW);
        rm_can_transport_rx_reset(p_rx_session);

        return;
    }

    if (CAN_TRANSPORT_RX_MODE_STREAMING == p_rx_session->rx_buf_mode)
    {
        /* Copy received frame to buffer stack */
        (void) memcpy(&p_rx_session->p_buf[0], &p_data[offset + 1U], copy);
    }
    else
    {
        /* Copy received frame to buffer stack */
        (void) memcpy(&p_rx_session->p_buf[p_rx_session->offset], &p_data[offset + 1U], copy);
    }

    p_rx_session->pre_offset = p_rx_session->offset;

    /* Update information of received session */
    p_rx_session->offset      = p_rx_session->pre_offset + copy;
    p_rx_session->expected_sn = (uint8_t) ((p_rx_session->expected_sn + 1U) & CAN_TRANSPORT_NIBBLE_MASK);
    p_rx_session->bs_cnt++;
    p_rx_session->n_cr_cnt = p_rx_session->n_cr_tks;

    /* Return callback when all payload is received */
    if (p_rx_session->offset >= p_rx_session->total_len)
    {
        rm_can_transport_invoke_cb(p_ctrl,
                                   CAN_TRANSPORT_EVENT_RX_COMPLETE,
                                   p_can_connection->connection_id,
                                   CAN_TRANSPORT_ERR_NONE);

        return;
    }
    else
    {
        /* Invoke call back when RX Streaming Mode is configured */
        if (CAN_TRANSPORT_RX_MODE_STREAMING == p_rx_session->rx_buf_mode)
        {
            rm_can_transport_invoke_cb(p_ctrl,
                                       CAN_TRANSPORT_EVENT_RX_COMPLETE,
                                       p_can_connection->connection_id,
                                       CAN_TRANSPORT_ERR_NONE);
        }
    }

    /* If BS != 0 and reached BS, send next FC (CTS if consumer ready, otherwise WAIT + start N_Br) */
    if ((0U != p_can_connection->bs) &&
        (p_rx_session->bs_cnt >= p_can_connection->bs))
    {
        p_rx_session->bs_cnt = 0U;
        rm_can_transport_rx_request_cts(p_ctrl, p_rx_session, p_can_connection);
    }
}

/*******************************************************************************************************************//**
 * Handle to process transmission of Flow Control Frame completely
 *
 * @param[in]     p_rx_session          Pointer to transmission session of related connection.
 **********************************************************************************************************************/
static void rm_can_transport_handle_fc_tx_complete (can_transport_rx_session_t * p_rx_session)
{
    if (CAN_TRANSPORT_RX_STATE_WAIT_FC_TX != p_rx_session->state)
    {
        return;
    }

    /*
     * FC TX confirmation received.
     * Stop N_Ar.
     */
    p_rx_session->n_ar_cnt = 0U;

    switch (p_rx_session->pending_fc_fs)
    {
        case CAN_TRANSPORT_FC_FS_CTS:
        {
            /*
             * FC.CTS has been transmitted.
             * Sender is allowed to send CF now.
             * Start N_Cr here.
             */
            p_rx_session->state    = CAN_TRANSPORT_RX_STATE_RECV_CF;
            p_rx_session->n_cr_cnt = p_rx_session->n_cr_tks;
            break;
        }

        case CAN_TRANSPORT_FC_FS_WAIT:
        {
            /*
             * FC.WAIT has been transmitted.
             * Sender shall wait for next FC.
             * Do not start N_Cr.
             */
            p_rx_session->state = CAN_TRANSPORT_RX_STATE_WAIT_FC;
            break;
        }

        case CAN_TRANSPORT_FC_FS_OVFLW:
        {
            /*
             * FC.OVFL has been transmitted.
             * Now terminate RX session.
             */
            rm_can_transport_rx_reset(p_rx_session);
            break;
        }

        default:
        {
            rm_can_transport_rx_reset(p_rx_session);
            break;
        }
    }

    p_rx_session->pending_fc_fs = 0U;
}

/*******************************************************************************************************************//**
 * CAN Transport Callback function handle for transmit.
 *
 * @param[in]     p_can_args     Pointer to arguments on stack.
 **********************************************************************************************************************/
static void rm_can_transport_handle_tx (can_callback_args_t * p_can_args)                             /* PRQA S 3673 # Advisory R-8.13 */
{
    can_transport_instance_ctrl_t * p_ctrl = (can_transport_instance_ctrl_t *) p_can_args->p_context; /* PRQA S 0316 # Advisory R-11.5 */

    uint32_t label             = 0U;
    uint8_t  connection_id     = 0U;
    uint8_t  frame_type        = 0U;
    uint8_t  conn_index        = 0U;
    uint8_t  num_of_connection = 0U;

    /* Get TX history label from CAN driver callback */
    label = p_can_args->label;

    connection_id = CAN_TRANSPORT_TX_LABEL_GET_CONN(label); /* PRQA S 3469 # Advisory D-4.9 */
    frame_type    = CAN_TRANSPORT_TX_LABEL_GET_TYPE(label); /* PRQA S 3469 # Advisory D-4.9 */

    /* Find index of connection */
    conn_index = rm_can_transport_find_conn_index(p_ctrl, connection_id);

    num_of_connection = p_ctrl->p_connections_cfg->num_connection;

    if (num_of_connection <= conn_index)
    {
        return;
    }

    can_transport_connection_cfg_t const * p_can_connection = &p_ctrl->p_connections_cfg->p_connections[conn_index];

    /* If connection is not enabled, do not check anymore */
    if (CAN_TRANSPORT_CONNECTION_STATUS_ENABLE != p_can_connection->enable)
    {
        return;
    }

    /* If frame is FC, process to handle FC completed */
    if (CAN_TRANSPORT_TX_LABEL_TYPE_FC == frame_type)
    {
        can_transport_rx_session_t * p_rx_session = &p_ctrl->p_rx_session[conn_index];

        rm_can_transport_handle_fc_tx_complete(p_rx_session);

        return;
    }

    can_transport_tx_session_t * p_tx_session = &p_ctrl->p_tx_session[conn_index];

    /* Waiting CAN TX confirmation */
    if (CAN_TRANSPORT_TX_WAIT_CONFIRM != p_tx_session->waiting_fc)
    {
        return;
    }

    /* Check frame type of TX handle */
    switch (frame_type)
    {
        case CAN_TRANSPORT_TX_LABEL_TYPE_SF:
        {
            if (CAN_TRANSPORT_TX_STATE_SF_SENT != p_tx_session->state)
            {
                return;
            }

            p_tx_session->waiting_fc = CAN_TRANSPORT_TX_WAIT_NONE;
            p_tx_session->n_as_cnt   = 0U;

            rm_can_transport_invoke_cb(p_ctrl,
                                       CAN_TRANSPORT_EVENT_TX_COMPLETE,
                                       p_can_connection->connection_id,
                                       CAN_TRANSPORT_ERR_NONE);

            rm_can_transport_tx_reset(p_tx_session);
            break;
        }

        case CAN_TRANSPORT_TX_LABEL_TYPE_FF:
        {
            if (CAN_TRANSPORT_TX_STATE_FF_SENT != p_tx_session->state)
            {
                return;
            }

            p_tx_session->waiting_fc = CAN_TRANSPORT_TX_WAIT_NONE;
            p_tx_session->n_as_cnt   = 0U;

            /*
             * After FF is successfully transmitted,
             * start waiting for FC.
             */
            p_tx_session->state      = CAN_TRANSPORT_TX_STATE_WAIT_FC;
            p_tx_session->waiting_fc = CAN_TRANSPORT_TX_WAIT_FC;
            p_tx_session->n_bs_cnt   = p_tx_session->n_bs_tks;

            break;
        }

        case CAN_TRANSPORT_TX_LABEL_TYPE_CF:
        {
            if (CAN_TRANSPORT_TX_STATE_SEND_CF != p_tx_session->state)
            {
                return;
            }

            p_tx_session->waiting_fc = CAN_TRANSPORT_TX_WAIT_NONE;
            p_tx_session->n_as_cnt   = 0U;

            if (p_tx_session->offset >= p_tx_session->total_len)
            {
                rm_can_transport_invoke_cb(p_ctrl,
                                           CAN_TRANSPORT_EVENT_TX_COMPLETE,
                                           p_can_connection->connection_id,
                                           CAN_TRANSPORT_ERR_NONE);

                rm_can_transport_tx_reset(p_tx_session);
            }
            else
            {
                p_tx_session->stmin_cnt = rm_can_transport_stmin_to_ticks(p_ctrl, p_tx_session->stmin);
            }

            break;
        }

        default:
        {
            /* Unknown TX history label. Ignore. */
            break;
        }
    }
}

/*******************************************************************************************************************//**
 * Handle a received frame that is addressed to a connection's Flow Control RX ID (FC for an ongoing TX session).
 *
 * @param[in]     p_ctrl                Pointer to CAN Transport instance control block.
 * @param[in]     p_tx_session          Pointer to transmission session of related connection.
 * @param[in]     p_can_connection      Pointer to CAN connection.
 * @param[in]     p_frame               Pointer to the received CAN frame.
 *
 * @retval        true   Frame matched the FC RX ID and was consumed here; the caller should skip this connection.
 * @retval        false  Frame is not an FC for this session; the caller should continue processing it as data.
 **********************************************************************************************************************/
static bool rm_can_transport_rx_try_process_fc (can_transport_instance_ctrl_t        * p_ctrl,
                                                can_transport_tx_session_t           * p_tx_session,
                                                can_transport_connection_cfg_t const * p_can_connection,
                                                can_frame_t const                    * p_frame)
{
    /* Only frames on the FC RX ID can be Flow Control for this TX session */
    if (p_frame->id != p_tx_session->fc_rx_id)
    {
        return false;
    }

    uint8_t offset = rm_can_transport_pci_offset(p_can_connection->addr_mode);

    /* Not enough bytes to hold a PCI: consume (nothing else to do with it) */
    if (p_frame->data_length_code <= offset)
    {
        return true;
    }

    /* If it is a Flow Control frame, process it; otherwise let the caller treat it as data */
    if (CAN_TRANSPORT_FRAME_TYPE_FC == rm_can_transport_detect_ft(p_frame->data[offset]))
    {
        /* Flow Control is only expected once the First Frame is sent (its TX confirmation can still be pending when
         * the receiver's FC arrives), while waiting for it, or when a block of Consecutive Frames is complete and the
         * next one has not yet moved to WAIT_FC. Ignore anything else without touching the session. */
        bool fc_expected = (CAN_TRANSPORT_TX_STATE_FF_SENT == p_tx_session->state) ||
                           (CAN_TRANSPORT_TX_STATE_WAIT_FC == p_tx_session->state) ||
                           ((CAN_TRANSPORT_TX_STATE_SEND_CF == p_tx_session->state) &&
                            (0U != p_tx_session->bs) && (p_tx_session->bs_cnt >= p_tx_session->bs));

        if (!fc_expected)
        {
            return true;
        }

        /* A Flow Control frame carries PCI, BS and STmin: discard a truncated one without touching the session */
        if (p_frame->data_length_code < ((uint32_t) offset + CAN_TRANSPORT_FC_MIN_LEN))
        {
            return true;
        }

        rm_can_transport_tx_process_fc(p_ctrl, p_tx_session, p_can_connection, p_frame->data);

        return true;
    }

    return false;
}

/*******************************************************************************************************************//**
 * Validate and dispatch a received data frame (SF/FF/CF) to the matching RX session handler.
 *
 * @param[in]     p_ctrl                Pointer to CAN Transport instance control block.
 * @param[in]     p_extend              Pointer to the CAN Transport extended configuration.
 * @param[in]     p_rx_session          Pointer to receive session of related connection.
 * @param[in]     p_tx_session          Pointer to transmission session of related connection.
 * @param[in]     p_can_connection      Pointer to CAN connection.
 * @param[in]     p_frame               Pointer to the received CAN frame.
 *
 * @retval        CAN_TRANSPORT_RX_SCAN_CONTINUE   Frame did not match/was filtered; try the next connection.
 * @retval        CAN_TRANSPORT_RX_SCAN_BREAK      Frame was handled (or explicitly dropped); stop scanning.
 **********************************************************************************************************************/
static can_transport_rx_scan_action_t rm_can_transport_rx_dispatch_data (can_transport_instance_ctrl_t        * p_ctrl,
                                                                         can_transport_extended_cfg_t const   * p_extend,
                                                                         can_transport_rx_session_t           * p_rx_session,
                                                                         can_transport_tx_session_t const     * p_tx_session,
                                                                         can_transport_connection_cfg_t const * p_can_connection,
                                                                         can_frame_t const                    * p_frame)
{
    /* Data frames (SF/FF/CF) for RX session: must match RX ID or accept functional requests */
    if ((p_frame->id != p_rx_session->rx_id) &&
        (CAN_TRANSPORT_ACCEPT_FUNCTIONAL_DISABLED != p_can_connection->accept_functional))
    {
        return CAN_TRANSPORT_RX_SCAN_BREAK;
    }

    /* Half-duplex: if enabled and TX ongoing, ignore RX */
    if ((CAN_TRANSPORT_HALF_DUPLEX_MODE_DISABLE != p_extend->half_duplex) &&
        (CAN_TRANSPORT_TX_STATE_IDLE != p_tx_session->state))
    {
        return CAN_TRANSPORT_RX_SCAN_CONTINUE;
    }

    /* Direction check */
    if ((CAN_TRANSPORT_DIRECTION_RX != p_can_connection->direction) &&
        (CAN_TRANSPORT_DIRECTION_BIDIR != p_can_connection->direction))
    {
        return CAN_TRANSPORT_RX_SCAN_CONTINUE;
    }

    uint8_t offset = rm_can_transport_pci_offset(p_can_connection->addr_mode);
    if (offset >= p_frame->data_length_code)
    {
        return CAN_TRANSPORT_RX_SCAN_CONTINUE;
    }

    /* Validate address extension byte if used */
    if (0U != offset)
    {
        if (CAN_TRANSPORT_ADDR_MODE_MIXED == p_can_connection->addr_mode)
        {
            if (p_frame->data[0] != p_can_connection->rx_side.address_extension)
            {
                return CAN_TRANSPORT_RX_SCAN_CONTINUE;
            }
        }
        else
        {
            if (p_frame->data[0] != p_can_connection->rx_side.source_addr)
            {
                return CAN_TRANSPORT_RX_SCAN_CONTINUE;
            }
        }
    }

    can_transport_frame_type_t ft = rm_can_transport_detect_ft(p_frame->data[offset]);

    /* While waiting for a Flow Control, only a Consecutive Frame is valid */
    if (CAN_TRANSPORT_RX_STATE_WAIT_FC == p_rx_session->state)
    {
        if (CAN_TRANSPORT_FRAME_TYPE_CF != ft)
        {
            rm_can_transport_invoke_cb(p_ctrl,
                                       CAN_TRANSPORT_EVENT_ERROR,
                                       p_can_connection->connection_id,
                                       CAN_TRANSPORT_ERR_UNEXPECTED_PDU);

            rm_can_transport_rx_reset(p_rx_session);

            return CAN_TRANSPORT_RX_SCAN_CONTINUE;
        }
    }

    /* Functional addressing shall use Single Frame only; drop functional FF/CF/FC */
    if ((CAN_TRANSPORT_ACCEPT_FUNCTIONAL_DISABLED != p_can_connection->accept_functional) &&
        (CAN_TRANSPORT_FRAME_TYPE_SF != ft))
    {
        return CAN_TRANSPORT_RX_SCAN_BREAK;
    }

    switch (ft)
    {
        case CAN_TRANSPORT_FRAME_TYPE_SF:
        {
            rm_can_transport_rx_handle_sf(p_ctrl,
                                          p_rx_session,
                                          p_can_connection,
                                          p_frame->data,
                                          (uint8_t) p_frame->data_length_code);
            break;
        }

        case CAN_TRANSPORT_FRAME_TYPE_FF:
        {
            rm_can_transport_rx_handle_ff(p_ctrl,
                                          p_rx_session,
                                          p_can_connection,
                                          p_frame->data,
                                          (uint8_t) p_frame->data_length_code);
            break;
        }

        case CAN_TRANSPORT_FRAME_TYPE_CF:
        {
            rm_can_transport_rx_handle_cf(p_ctrl,
                                          p_rx_session,
                                          p_can_connection,
                                          p_frame->data,
                                          (uint8_t) p_frame->data_length_code);
            break;
        }

        default:
        {
            /* Unknown frame type */
            break;
        }
    }

    return CAN_TRANSPORT_RX_SCAN_BREAK;
}

/*******************************************************************************************************************//**
 * CAN Transport Callback function handle for receive.
 *
 * @param[in]     p_can_args     Pointer to arguments on stack.
 **********************************************************************************************************************/
static void rm_can_transport_handle_rx (can_callback_args_t * p_can_args)                                          /* PRQA S 3673 # Advisory R-8.13 */
{
    can_transport_instance_ctrl_t      * p_ctrl         = (can_transport_instance_ctrl_t *) p_can_args->p_context; /* PRQA S 0316 # Advisory R-11.5 */
    const can_instance_t               * p_can_instance = p_ctrl->p_can;
    can_transport_extended_cfg_t const * p_extend       =
        (can_transport_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;                                            /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t     err            = FSP_SUCCESS;
    can_frame_t * p_can_rx_frame = p_ctrl->p_can_rx_frame;

    err = p_can_instance->p_api->read(p_can_instance->p_ctrl, p_can_args->buffer, p_can_rx_frame);                 /* PRQA S 0662 # DP_MSR_R-1.2_UC1 & DP_MSR_D-1.1_UC1 */
    if (FSP_SUCCESS != err)
    {
        return;
    }

    can_transport_connection_table_t const * p_connections_cfg = p_ctrl->p_connections_cfg;

    for (uint8_t conn_index = 0; conn_index < p_connections_cfg->num_connection; conn_index++)
    {
        can_transport_connection_cfg_t const * p_can_connection = &p_connections_cfg->p_connections[conn_index];
        can_transport_tx_session_t           * p_tx_session     = &p_ctrl->p_tx_session[conn_index];
        can_transport_rx_session_t           * p_rx_session     = &p_ctrl->p_rx_session[conn_index];

        /* Skip disabled connections */
        if (CAN_TRANSPORT_CONNECTION_STATUS_ENABLE != p_can_connection->enable)
        {
            continue;
        }

        /* Reject unexpected ID if enabled */
        if (CAN_TRANSPORT_REJECT_UNEXPECTED_ID_DISABLED != p_can_connection->reject_unexpected)
        {
            if ((p_can_rx_frame->id != p_rx_session->rx_id) &&
                (p_can_rx_frame->id != p_tx_session->fc_rx_id) &&
                (CAN_TRANSPORT_ACCEPT_FUNCTIONAL_DISABLED == p_can_connection->accept_functional))
            {
                continue;
            }
        }

        /* Flow Control for an ongoing TX session */
        if (rm_can_transport_rx_try_process_fc(p_ctrl, p_tx_session, p_can_connection, p_can_rx_frame))
        {
            continue;
        }

        /* Data frames (SF/FF/CF) for RX session */
        if (CAN_TRANSPORT_RX_SCAN_CONTINUE ==
            rm_can_transport_rx_dispatch_data(p_ctrl, p_extend, p_rx_session, p_tx_session, p_can_connection,
                                              p_can_rx_frame))
        {
            continue;
        }

        break;
    }
}
