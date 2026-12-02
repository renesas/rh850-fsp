/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/
#ifndef RM_LIN_STACK_H
#define RM_LIN_STACK_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "rm_lin_stack_api.h"
#include "rm_lin_stack_cfg.h"
#include "r_lin_api.h"
#include "r_rlin3_lin.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup LIN_STACK
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Transport layer
 **********************************************************************************************************************/

/** LIN Stack transport layer pci type */
typedef enum e_lin_stack_tp_pci                                    /* PRQA S 1536 # Advisory R-2.4 */
{
    LIN_STACK_TP_PCI_SF = 0U,                                      ///< LIN Stack single frame pci type
    LIN_STACK_TP_PCI_FF = 1U,                                      ///< LIN Stack first frame pci type
    LIN_STACK_TP_PCI_CF = 2U                                       ///< LIN Stack consecutive frame pci type
} lin_stack_tp_pci_t;

/** LIN Stack transport layer state */
typedef enum e_lin_stack_tp_state                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    LIN_STACK_TP_STATE_IDLE         = 0U,                          ///< The transmission is idle
    LIN_STACK_TP_STATE_IN_PROGRESS  = 1U,                          ///< The transmission is not yet completed
    LIN_STACK_TP_STATE_FAILED       = 2U,                          ///< The transmission has failed
    LIN_STACK_TP_STATE_N_CR_TIMEOUT = 3U,                          ///< The reception N_CR timeout error
    LIN_STACK_TP_STATE_N_AS_TIMEOUT = 4U,                          ///< The transmission N_AS timeout error
    LIN_STACK_TP_STATE_SN_WRONG     = 5U                           ///< The reception sequence number error
} lin_stack_tp_state_t;

/** LIN Stack sdu receive state */
typedef enum e_lin_stack_tp_sdu_rx_prepare                         /* PRQA S 1536 # Advisory R-2.4 */
{
    LIN_STACK_TP_SDU_RX_PREPARE_NO_AVAILABLE = 0U,                 ///< RX sdu is not ready to receive
    LIN_STACK_TP_SDU_RX_PREPARE_READY        = 1U                  ///< RX sdu ready to receive
} lin_stack_tp_sdu_rx_prepare_t;

/** LIN Stack transport layer message state */
typedef enum e_lin_stack_tp_msg_state                              /* PRQA S 1536 # Advisory R-2.4 */
{
    LIN_STACK_TP_MSG_STATE_RX_PASS   = 0U,                         ///< State of the rx pdu message ready to receive
    LIN_STACK_TP_MSG_STATE_RX_ABORT  = 1U,                         ///< State of the rx pdu message abort
    LIN_STACK_TP_MSG_STATE_TX_ABORT  = 2U,                         ///< State of the tx pdu message abort
    LIN_STACK_TP_MSG_STATE_RX_IGNORE = 3U                          ///< State of the rx pdu message ignore
} lin_stack_tp_msg_state_t;

/** LIN Stack Configure node status */
typedef enum e_lin_stack_ld_configure_set                          /* PRQA S 1536 # Advisory R-2.4 */
{
    LIN_STACK_LD_CONFIGURE_SET_OK             = 0U,                ///< LIN Stack If the service was successful
    LIN_STACK_LD_CONFIGURE_LENGTH_NOT_CORRECT = 1U,                ///< LIN Stack If the required size of the configuration is not equal to the given length
    LIN_STACK_LD_CONFIGURE_DATA_ERROR         = 2U                 ///< LIN Stack The set of configuration could not be made
} lin_stack_ld_configure_t;

/** LIN Stack service identifier */
typedef enum e_lin_stack_ld_service_id                             /* PRQA S 1536 # Advisory R-2.4 */
{
    LIN_STACK_LD_SERVICE_ID_ASSIGN_NAD                    = 0xB0U, ///< Service Assign node address
    LIN_STACK_LD_SERVICE_ID_SAVE_CONFIGURATION            = 0xB6U, ///< Service Save configuration service
    LIN_STACK_LD_SERVICE_ID_ASSIGN_FRAME_IDENTIFIER_RANGE = 0xB7U  ///< Service Assign frame identifier range
} lin_stack_ld_service_id_t;

/** LIN Stack diagnostic response type */
typedef enum e_lin_stack_ld_response                               /* PRQA S 1536 # Advisory R-2.4 */
{
    LIN_STACK_LD_RESPONSE_POSITIVE = 0U,                           ///< Positive response for diagnostic service
    LIN_STACK_LD_RESPONSE_NEGATIVE = 1U                            ///< Negative response for diagnostic service
} lin_stack_ld_response_t;

/** LIN Stack product identifier */
typedef struct st_lin_stack_product_id                             /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t supplier_id;                                          ///< Supplier identifier information of LIN node
    uint16_t function_id;                                          ///< Function identifier information of LIN node
    uint8_t  variant_id;                                           ///< Variant identifier information
} lin_stack_product_id_t;

/** LIN Stack Serial number */
typedef struct st_lin_stack_serial_num                             /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t serial_1;                                              ///< Serial number data 1 of LIN node
    uint8_t serial_2;                                              ///< Serial number data 2 of LIN node
    uint8_t serial_3;                                              ///< Serial number data 3 of LIN node
    uint8_t serial_4;                                              ///< Serial number data 4 of LIN node
} lin_stack_serial_num_t;

/** LIN Stack node configure */
typedef struct st_lin_stack_node_config                            /* PRQA S 1536 # Advisory R-2.4 */
{
    const lin_stack_product_id_t product_id;                       ///< Product identifier information
    const uint8_t                initial_nad;                      ///< Node address initialize
    const lin_stack_serial_num_t serial_num;                       ///< Serial number information
} lin_stack_node_config_t;

/** LIN Stack transport layer buffer */
typedef struct st_lin_stack_tp_buffer                              /* PRQA S 1536 # Advisory R-2.4 */
{
    const uint16_t tp_tx_size;                                     ///< Size of Tx transport layer buffer
    const uint16_t tp_rx_size;                                     ///< Size of Rx transport layer buffer
    uint8_t      * tp_tx_buffer;                                   ///< Tx transport layer buffer
    uint8_t      * tp_rx_buffer;                                   ///< Rx transport layer buffer
} lin_stack_tp_buffer_t;

/** LIN Stack transport layer information */
typedef struct st_lin_stack_tp_info                                /* PRQA S 1536 # Advisory R-2.4 */
{
    lin_stack_tp_state_t tp_tx_state;                              ///< Transport layer transmission state
    lin_stack_tp_state_t tp_rx_state;                              ///< Transport layer reception state
    uint16_t             tp_msg_size;                              ///< Transport layer message size
    volatile uint16_t    tp_tx_current_msg;                        ///< Transport layer current tx message
    volatile uint16_t    tp_rx_current_msg;                        ///< Transport layer current rx message
    volatile uint16_t    bytes_received;                           ///< Transport layer number of byte received
    volatile uint8_t     tp_current_sn;                            ///< Transport layer current sequence number
} lin_stack_tp_info_t;                                             /* PRQA S 1535 # Advisory R-2.3 */

/** Transport layer receive information*/
typedef struct st_lin_stack_tp_receive                             /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t   tp_length_pdu;                                      ///< Length of data protocol unit
    uint8_t  * p_tp_receive_data;                                  ///< Pointer to buffer receive data
    uint8_t  * p_tp_receive_nad;                                   ///< Pointer to Node address
    uint16_t * p_tp_receive_length;                                ///< Pointer to length data receive
    lin_stack_tp_sdu_rx_prepare_t tp_prepare_receive;              ///< Transport layer prepare receive data state
} lin_stack_tp_receive_t;                                          /* PRQA S 1535 # Advisory R-2.3 */

typedef struct st_lin_stack_tp_ctrl                                /* PRQA S 1536 # Advisory R-2.4 */
{
    lin_stack_tp_state_t tx_state;                                 ///< Transport layer transmission state
    lin_stack_tp_state_t rx_state;                                 ///< Transport layer reception state

    volatile uint8_t tx_seq_num;                                   ///< Sequence number for transport layer
    volatile uint8_t rx_seq_num;                                   ///< Sequence number for transport layer

    volatile uint16_t tx_buffer_index;                             ///< Index of the current byte in the Tx buffer
    volatile uint16_t rx_buffer_index;                             ///< Index of the current byte in the Rx buffer

    uint16_t msg_size;                                             ///< Size of the current message

    volatile uint16_t remain_tx_bytes;                             ///< Data length for current TP transmission
    volatile uint16_t remain_rx_bytes;                             ///< Data length for current TP reception

    bool positive_response;                                        ///< Flag to indicate if a positive response is expected
} lin_stack_tp_ctrl_t;

/** LIN Stack control block used to maintain runtime state and configurations */
typedef struct lin_stack_instance_ctrl                             /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t                     open;                             ///< Whether or not this control block is initialized
    lin_stack_cfg_t const      * p_cfg;                            ///< Initial configurations
    lin_instance_t const       * p_lin;                            ///< Pointer to LIN driver instance
    lin_stack_schedule_table_t * p_schedule_tbl;                   ///< Pointer to schedule table for LIN Stack
    uint8_t num_schedule_tbl;                                      ///< Number of schedule in schedule table
    uint8_t frame_slot_idx;                                        ///< Current frame index inside that schedule
    uint8_t start_frame_idx;                                       ///< Index of the first frame in the schedule
    lin_stack_schedule_handle_t          current_schedule_handle;  ///< Index of the current schedule table handle
    volatile lin_stack_schedule_handle_t next_schedule_handle;     ///< Select schedule frames to switch
    volatile uint8_t  next_frame_slot_idx;                         ///< Select frame start in the schedule frame
    volatile bool     schedule_pending;                            ///< Flag to process switch schedule
    volatile bool     schedule_active;                             ///< Indicates current schedule status
    volatile bool     pre_schedule_active;                         ///< Indicates previous schedule status
    volatile bool     sleep_request;                               ///< Flag to indicate if sleep is requested
    volatile uint16_t tick_counter;                                ///< Scheduler tick counter
    lin_stack_sch_t   schedule_mode;                               ///< Transfer mode operation

    /* Transport layer*/
    volatile uint16_t n_as_timeout;                                ///< Indicates N_AS timeout
    volatile uint16_t n_cr_timeout;                                ///< Indicates N_CR timeout
    volatile uint32_t st_min;                                      ///< STmin
    bool              n_cr_timeout_start;                          ///< Indicates whether N_CR timeout counter is active

    lin_stack_tp_ctrl_t tp_ctrl;                                   ///< Transport layer control information

    uint8_t configured_nad;                                        ///< Node address in runtime
    lin_stack_ld_configure_t ld_configure_set_state;               ///< LIN diagnostic configuration set state

    /* List ids configure */
    uint8_t   num_pids;                                            ///< Number of protected identifier frames
    uint8_t * p_list_pids_ram;                                     ///< Buffer storing protected identifiers in RAM

    uint16_t read_success;
    uint16_t read_inuse;

    /* Pointer to callback and optional working memory */
    void (* p_callback)(lin_stack_callback_args_t * p_args); ///< Pointer to user callback function
    lin_stack_callback_args_t * p_callback_memory;           ///< Pointer to optional callback argument memory
    void * p_context;                                        ///< User defined context passed into callback function
} lin_stack_instance_ctrl_t;

/** LIN Stack configuration extension. This extension is optional. */
typedef struct st_lin_stack_extended_cfg                     /* PRQA S 1536 # Advisory R-2.4 */
{
    /** To use LIN driver during play, link a LIN driver instance here.  Set to NULL if unused. */
    lin_instance_t const * p_lin;

    lin_stack_sch_t schedule_mode;                                           ///< Transfer mode operation

    lin_stack_schedule_table_t * p_sleep_schedule_tbl;                       ///< Pointer to sleep schedule table

    /* transport layer buffer */
    lin_stack_tp_buffer_t tp_buffer;                                         ///< Buffer for transport layer

    /* Node configure */
    lin_stack_node_config_t node_config;                                     ///< Node configure information

    /* List ids configure */
    uint8_t               num_pids;                                          ///< Number of protected identifier frames
    uint8_t             * p_list_pids_ram;                                   ///< Buffer storing protected identifiers in RAM
    const uint8_t * const p_list_pids_rom;                                   ///< Buffer number of protected identifier frames store in ROM

    /* User define save node configuration */
    void (* p_node_cfg_handle)(lin_stack_instance_ctrl_t * p_instance_ctrl); ///< User define function to handle save node configuration
} lin_stack_extended_cfg_t;

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const lin_stack_api_t g_lin_stack_api;

/** @endcond */

/***********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_LIN_STACK_Open(lin_stack_ctrl_t * const p_ctrl, lin_stack_cfg_t const * const p_cfg);

fsp_err_t RM_LIN_STACK_ScheduleTableAssign(lin_stack_ctrl_t * const           p_ctrl,
                                           lin_stack_schedule_table_t * const p_schedule_tbl,
                                           uint8_t                            num_schedule);

fsp_err_t RM_LIN_STACK_Write(lin_stack_ctrl_t * const    p_ctrl,
                             lin_stack_schedule_handle_t schedule_handle,
                             uint8_t                     frame_slot_idx);

fsp_err_t RM_LIN_STACK_Read(lin_stack_ctrl_t * const    p_ctrl,
                            lin_stack_schedule_handle_t schedule_handle,
                            uint8_t                     frame_slot_idx);

fsp_err_t RM_LIN_STACK_ScheduleTick(lin_stack_ctrl_t * const p_ctrl);

fsp_err_t RM_LIN_STACK_TimeoutService(lin_stack_ctrl_t * const p_ctrl);

fsp_err_t RM_LIN_STACK_ScheduleSet(lin_stack_ctrl_t * const    p_ctrl,
                                   lin_stack_schedule_handle_t schedule_handle,
                                   uint8_t                     frame_slot_idx);

fsp_err_t RM_LIN_STACK_Close(lin_stack_ctrl_t * const p_ctrl);

fsp_err_t RM_LIN_STACK_CallbackSet(lin_stack_ctrl_t * const          p_api_ctrl,
                                   void (                          * p_callback)(lin_stack_callback_args_t * p_args),
                                   void * const                      p_context,
                                   lin_stack_callback_args_t * const p_callback_memory);

fsp_err_t RM_LIN_STACK_LdConfigurationSet(lin_stack_ctrl_t * const p_ctrl, const uint8_t * const p_data,
                                          uint16_t length);

fsp_err_t RM_LIN_STACK_LdAssignNad(lin_stack_ctrl_t * const p_ctrl,
                                   uint8_t                  initial_nad,
                                   uint16_t                 supplier_id,
                                   uint16_t                 function_id,
                                   uint8_t                  new_nad);

fsp_err_t RM_LIN_STACK_LdSaveConfiguration(lin_stack_ctrl_t * const p_ctrl, uint8_t nad);

fsp_err_t RM_LIN_STACK_LdAssignFrameIdRange(lin_stack_ctrl_t * const p_ctrl,
                                            uint8_t                  nad,
                                            uint8_t                  start_index,
                                            const uint8_t * const    p_pids);

fsp_err_t RM_LIN_STACK_Sleep(lin_stack_ctrl_t * const p_ctrl);

fsp_err_t RM_LIN_STACK_Wake(lin_stack_ctrl_t * const p_ctrl);

/*******************************************************************************************************************//**
 * @} (end defgroup LIN_STACK)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER
#endif
