/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_FR_H
#define R_FR_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "bsp_api.h"
#include "r_fr_cfg.h"
#include "r_fr_api.h"
#include <stdbool.h>
#include <stdint.h>

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup FR
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** FlexRay Communication Controller commands */
typedef enum e_fr_chi_cmd                                           /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_CHI_CMD_NOT_ACCEPTED            = 0UL,                       ///< 0000
    FR_CHI_CMD_CONFIG                  = 1UL,                       ///< 0001
    FR_CHI_CMD_READY                   = 2UL,                       ///< 0010
    FR_CHI_CMD_WAKEUP                  = 3UL,                       ///< 0011
    FR_CHI_CMD_RUN                     = 4UL,                       ///< 0100
    FR_CHI_CMD_ALL_SLOTS               = 5UL,                       ///< 0101
    FR_CHI_CMD_HALT                    = 6UL,                       ///< 0110
    FR_CHI_CMD_FREEZE                  = 7UL,                       ///< 0111
    FR_CHI_CMD_ALLOW_COLDSTART         = 9UL,                       ///< 1001
    FR_CHI_CMD_RESET_STATUS_INDICATORS = 10UL,                      ///< 1010
    FR_CHI_CMD_CLEAR_RAMS              = 12UL,                      ///< 1100
} fr_chi_cmd_t;                                                     /* PRQA S 1535 # Advisory R-2.3 */

/** FLEXRAY error codes */
typedef enum e_fr_error                                             /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_ERROR_POC_ERROR_MODE_CHANGED   = 0x00000001U,                ///< POC Error Mode Changed
    FR_ERROR_SYNC_FRAME_BELOW         = 0x00000002U,                ///< Sync Frames Below
    FR_ERROR_SYNC_FRAME_OVERFLOW      = 0x00000004U,                ///< Sync Frame Overflow
    FR_ERROR_CLOCK_CORRECTION_FAILURE = 0x00000008U,                ///< Clock Correction Failure
    FR_ERROR_COMMAND                                 = 0x00000010U, ///< Command Clock - Command Not Accepted
    FR_ERROR_ACCESS_ERROR                            = 0x00000020U, ///< Access Error
    FR_ERROR_RECEIVE_FIFO_OVERRUN                    = 0x00000040U, ///< Receive FIFO Overrun
    FR_ERROR_EMPTY_FIFO_ACCESS                       = 0x00000080U, ///< Empty FIFO Access
    FR_ERROR_ILLEGAL_INPUT_BUFFER_ACCESS             = 0x00000100U, ///< Illegal Input Buffer Access
    FR_ERROR_ILLEGAL_OUTPUT_BUFFER_ACCESS            = 0x00000200U, ///< Illegal Output buffer Access
    FR_ERROR_MESSAGE_HANDLER_CONSTRAINT              = 0x00000400U, ///< Message Handler Constraints
    FR_ERROR_DETECTED_ON_CHANNEL_A                   = 0x00000800U, ///< Error Detected on Channel A
    FR_ERROR_LATEST_TRANSMISSION_VIOLATION_CHANNEL_A = 0x00001000U, ///< Latest Transmit Violation Channel A
    FR_ERROR_TRANSMISSION_ACROSS_BOUNDARY_CHANNEL_A  = 0x00002000U, ///< Transmission Across Boundary Channel A
    FR_ERROR_DETECTED_ON_CHANNEL_B                   = 0x00004000U, ///< Error Detected on Channel B
    FR_ERROR_LATEST_TRANSMISSION_VIOLATION_CHANNEL_B = 0x00008000U, ///< Latest Transmit Violation Channel B
    FR_ERROR_TRANSMISSION_ACROSS_BOUNDARY_CHANNEL_B  = 0x00010000U, ///< Transmission Across Boundary Channel B
    FR_ERROR_FIFO_TRANSFER_OVERWRITE                 = 0x00020000U, ///< Receive FIFO transfer warning
    FR_ERROR_OUTPUT_TRANSFER_OVERWRITE               = 0x00040000U, ///< Receive Output transfer warning
} fr_error_t;                                                       /* PRQA S 1535 # Advisory R-2.3 */

/** FLEXRAY status codes */
typedef enum e_fr_event_status                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_STATUS_WAKE_UP = 0x00000001U,                                ///< Wakeup Status
    FR_STATUS_COLLISION_AVOIDANCE_SYMBOL = 0x00000002U,             ///< Collision Avoidance Symbol
    FR_STATUS_CYCLE_START                = 0x00000004U,             ///< Cycle Start Interrupt
    FR_STATUS_TRANSMIT                         = 0x00000008U,       ///< Transmit Interrupt
    FR_STATUS_RECEIVE                          = 0x00000010U,       ///< Receive Interrupt
    FR_STATUS_RECEIVE_FIFO_NOT_EMPTY           = 0x00000020U,       ///< Receive FIFO Not Empty
    FR_STATUS_RECEIVE_FIFO_CRITICAL_LEVEL      = 0x00000040U,       ///< Receive FIFO Critical Level
    FR_STATUS_NM_VECTOR_CHANGED                = 0x00000080U,       ///< Network Management Vector Changed
    FR_STATUS_TIMER_0_EXECUTION                = 0x00000100U,       ///< Timer Interrupt 0
    FR_STATUS_TIMER_1_EXECUTION                = 0x00000200U,       ///< Timer Interrupt 1
    FR_STATUS_TRANSFER_INPUT_BUFFER_COMPLETED  = 0x00000400U,       ///< Transfer Input Buffer Completed
    FR_STATUS_TRANSFER_OUTPUT_BUFFER_COMPLETED = 0x00000800U,       ///< Transfer Output Buffer Completed
    FR_STATUS_STOP_WATCH_EVENT                 = 0x00001000U,       ///< Stop Watch Event
    FR_STATUS_STARTUP_COMPLETED_SUCCESSFULLY   = 0x00002000U,       ///< Startup Completed Successfully
    FR_STATUS_MESSAGE_BUFFER_STATUS            = 0x00004000U,       ///< Message Buffer Status Interrupt
    FR_STATUS_START_OF_DYNAMIC_SEGMENT         = 0x00008000U,       ///< Start of Dynamic Segment
    FR_STATUS_WAKEUP_PATTERN_CHANNEL_A         = 0x00010000U,       ///< Wakeup Pattern Channel A
    FR_STATUS_MTS_RECEIVED_CHANNEL_A           = 0x00020000U,       ///< MTS Received on Channel A
    FR_STATUS_WAKEUP_PATTERN_CHANNEL_B         = 0x00040000U,       ///< Wakeup Pattern Channel B
    FR_STATUS_MTS_RECEIVED_CHANNEL_B           = 0x00080000U,       ///< MTS Received on Channel B
    FR_STATUS_TIMER_2_EXECUTION                = 0x00100000U,       ///< Timer Interrupt 2
    FR_STATUS_FIFO_TRANSFER                    = 0x00200000U,       ///< Receive FIFO transfer
    FR_STATUS_OUTPUT_TRANSFER                  = 0x00400000U,       ///< Receive Output transfer
    FR_STATUS_INPUT_QUEUE_EMPTY                = 0x00800000U,       ///< Input Queue Empty
    FR_STATUS_INPUT_QUEUE_FULL                 = 0x01000000U,       ///< Input Queue Full
} fr_status_t;                                                      /* PRQA S 1535 # Advisory R-2.3 */

/** FLEXRAY transmission mode*/
typedef enum e_fr_transmission_mode                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_TRANSMISSION_MODE_CONTINUOUS  = 0U,                          ///< Transmission mode continuous
    FR_TRANSMISSION_MODE_SINGLE_SHOT = 1U,                          ///< Transmission mode single shot
} fr_transmission_mode_t;

/** FLEXRAY initial transmission slot mode */
typedef enum e_fr_transmission_slot_mode                            /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_TRANSMISSION_SLOT_MODE_ALL    = 0U,                          ///< All slot mode
    FR_TRANSMISSION_SLOT_MODE_SINGLE = 1U,                          ///< Single slot mode
} fr_transmission_slot_mode_t;

/** FLEXRAY node channel is connected */
typedef enum e_fr_node_channel                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_NODE_CHANNEL_NONE = 0U,                                      ///< Not connected to Channel A and Channel B
    FR_NODE_CHANNEL_A    = 1U,                                      ///< Channel A
    FR_NODE_CHANNEL_B    = 2U,                                      ///< Channel B
    FR_NODE_CHANNEL_AB   = 3U,                                      ///< Channel A and Channel B
} fr_node_channel_t;

/** FLEXRAY FIFO channel is filtered */
typedef enum e_fr_fifo_channel_filter                               /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_FIFO_CHANNEL_FILTER_AB      = 0U,                            ///< Filtered Channel A and Channel B
    FR_FIFO_CHANNEL_FILTER_B       = 1U,                            ///< Filtered Channel B
    FR_FIFO_CHANNEL_FILTER_A       = 2U,                            ///< Filtered Channel A
    FR_FIFO_CHANNEL_FILTER_NONE_RX = 3U,                            ///< No Reception
} fr_fifo_channel_filter_t;

/** FLEXRAY transmit buffer or receive buffer */
typedef enum e_fr_buffer_direction                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_BUFFER_DIRECTION_RECEIVE  = 0U,                              ///< Buffer is configured as receive buffer
    FR_BUFFER_DIRECTION_TRANSMIT = 1U                               ///< Buffer is configured as transmit buffer
} fr_buffer_direction_t;

/** External offset correction control defined in FRGTUC11.EOCC */
typedef enum e_fr_external_offset                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_EXTERNAL_OFFSET_CORRECTION_PROHIBITED = 1U,                  ///< No external correction control
    FR_EXTERNAL_OFFSET_CORRECTION_SUBTRACTED = 2U,                  ///< External offset correction subtracted from calculated correction
    FR_EXTERNAL_OFFSET_CORRECTION_ADDED      = 3U                   ///< External offset correction added to calculated correction
} fr_external_offset_t;

/** External clock offset correction value defined in FRGTUC11.EOC */
typedef enum e_fr_external_offset_correction                        /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_EXTERNAL_OFFSET_CORRECTION_0 = 0U,                           ///< External clock offset correction value 0
    FR_EXTERNAL_OFFSET_CORRECTION_1 = 1U,                           ///< External clock offset correction value 1
    FR_EXTERNAL_OFFSET_CORRECTION_2 = 2U,                           ///< External clock offset correction value 2
    FR_EXTERNAL_OFFSET_CORRECTION_3 = 3U,                           ///< External clock offset correction value 3
    FR_EXTERNAL_OFFSET_CORRECTION_4 = 4U,                           ///< External clock offset correction value 4
    FR_EXTERNAL_OFFSET_CORRECTION_5 = 5U,                           ///< External clock offset correction value 5
    FR_EXTERNAL_OFFSET_CORRECTION_6 = 6U,                           ///< External clock offset correction value 6
    FR_EXTERNAL_OFFSET_CORRECTION_7 = 7U                            ///< External clock offset correction value 7
} fr_external_offset_correction_t;

/** External rate correction control FRGTUC11.ERCC */
typedef enum e_fr_external_rate                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_EXTERNAL_RATE_CORRECTION_PROHIBITED = 1U,                    ///< No external correction control
    FR_EXTERNAL_RATE_CORRECTION_SUBTRACTED = 2U,                    ///< External rate correction subtracted from calculated correction
    FR_EXTERNAL_RATE_CORRECTION_ADDED      = 3U                     ///< External rate correction added to calculated correction
} fr_external_rate_t;

/** External clock rate correction value defined in FRGTUC11.ERC */
typedef enum e_fr_external_rate_correction                          /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_EXTERNAL_RATE_CORRECTION_0 = 0U,                             ///< External clock rate correction value 0
    FR_EXTERNAL_RATE_CORRECTION_1 = 1U,                             ///< External clock rate correction value 1
    FR_EXTERNAL_RATE_CORRECTION_2 = 2U,                             ///< External clock rate correction value 2
    FR_EXTERNAL_RATE_CORRECTION_3 = 3U,                             ///< External clock rate correction value 3
    FR_EXTERNAL_RATE_CORRECTION_4 = 4U,                             ///< External clock rate correction value 4
    FR_EXTERNAL_RATE_CORRECTION_5 = 5U,                             ///< External clock rate correction value 5
    FR_EXTERNAL_RATE_CORRECTION_6 = 6U,                             ///< External clock rate correction value 6
    FR_EXTERNAL_RATE_CORRECTION_7 = 7U                              ///< External clock rate correction value 7
} fr_external_rate_correction_t;

/** Wakeup or Startup listen timeout in presence of noise, defined in FRSUCC2.LTN */
typedef enum e_fr_listen_time_out_noise                             /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_LISTEN_TIME_OUT_NOISE_2  = 1U,                               ///< Listen time-out noise 2
    FR_LISTEN_TIME_OUT_NOISE_3  = 2U,                               ///< Listen time-out noise 3
    FR_LISTEN_TIME_OUT_NOISE_4  = 3U,                               ///< Listen time-out noise 4
    FR_LISTEN_TIME_OUT_NOISE_5  = 4U,                               ///< Listen time-out noise 5
    FR_LISTEN_TIME_OUT_NOISE_6  = 5U,                               ///< Listen time-out noise 6
    FR_LISTEN_TIME_OUT_NOISE_7  = 6U,                               ///< Listen time-out noise 7
    FR_LISTEN_TIME_OUT_NOISE_8  = 7U,                               ///< Listen time-out noise 8
    FR_LISTEN_TIME_OUT_NOISE_9  = 8U,                               ///< Listen time-out noise 9
    FR_LISTEN_TIME_OUT_NOISE_10 = 9U,                               ///< Listen time-out noise 10
    FR_LISTEN_TIME_OUT_NOISE_11 = 10U,                              ///< Listen time-out noise 11
    FR_LISTEN_TIME_OUT_NOISE_12 = 11U,                              ///< Listen time-out noise 12
    FR_LISTEN_TIME_OUT_NOISE_13 = 12U,                              ///< Listen time-out noise 13
    FR_LISTEN_TIME_OUT_NOISE_14 = 13U,                              ///< Listen time-out noise 14
    FR_LISTEN_TIME_OUT_NOISE_15 = 14U,                              ///< Listen time-out noise 15
    FR_LISTEN_TIME_OUT_NOISE_16 = 15U                               ///< Listen time-out noise 16
} fr_listen_time_out_noise_t;

/** Maximum number of sync frame in a cluster defined in FRGTUC2.SNM */
typedef enum e_fr_max_sync_frame                                    /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_MAX_SYNC_FRAME_2  = 2U,                                      ///< Maximum number of sync frame in a cluster are 2
    FR_MAX_SYNC_FRAME_3  = 3U,                                      ///< Maximum number of sync frame in a cluster are 3
    FR_MAX_SYNC_FRAME_4  = 4U,                                      ///< Maximum number of sync frame in a cluster are 4
    FR_MAX_SYNC_FRAME_5  = 5U,                                      ///< Maximum number of sync frame in a cluster are 5
    FR_MAX_SYNC_FRAME_6  = 6U,                                      ///< Maximum number of sync frame in a cluster are 6
    FR_MAX_SYNC_FRAME_7  = 7U,                                      ///< Maximum number of sync frame in a cluster are 7
    FR_MAX_SYNC_FRAME_8  = 8U,                                      ///< Maximum number of sync frame in a cluster are 8
    FR_MAX_SYNC_FRAME_9  = 9U,                                      ///< Maximum number of sync frame in a cluster are 9
    FR_MAX_SYNC_FRAME_10 = 10U,                                     ///< Maximum number of sync frame in a cluster are 10
    FR_MAX_SYNC_FRAME_11 = 11U,                                     ///< Maximum number of sync frame in a cluster are 11
    FR_MAX_SYNC_FRAME_12 = 12U,                                     ///< Maximum number of sync frame in a cluster are 12
    FR_MAX_SYNC_FRAME_13 = 13U,                                     ///< Maximum number of sync frame in a cluster are 13
    FR_MAX_SYNC_FRAME_14 = 14U,                                     ///< Maximum number of sync frame in a cluster are 14
    FR_MAX_SYNC_FRAME_15 = 15U                                      ///< Maximum number of sync frame in a cluster are 15
} fr_max_sync_frame_t;

/** Sync Frame Payload Multiplex is defined in FRMRC.SPLM */
typedef enum e_fr_sync_frame_payload                                /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_SYNC_FRAME_PAYLOAD_SINGLE = 0U,                              ///< Same payload on all channels
    FR_SYNC_FRAME_PAYLOAD_DUAL   = 1U,                              ///< Different payload on channel A and B
} fr_sync_frame_payload_t;

/** Baudrate on the flexray bus, defined in FRPRTC1.BRP */
typedef enum e_fr_baudrate                                          /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_BAUDRATE_10M  = 0U,                                          ///< Baudrate is 10MBits/Sec
    FR_BAUDRATE_5M   = 1U,                                          ///< Baudrate is 5MBits/Sec
    FR_BAUDRATE_2_5M = 2U                                           ///< Baudrate is 2.5MBits/Sec
} fr_baudrate_t;

/** Wake Up Symbol Receive Window Length */
typedef enum e_fr_wakeup_symbol_rx_window                           /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_WAKEUP_SYMBOL_RX_WINDOW_2_5 = 76U,                           ///< Wake Up Symbol Receive Window Length with baudrate = 2.5MBits/Sec
    FR_WAKEUP_SYMBOL_RX_WINDOW_5   = 151U,                          ///< Wake Up Symbol Receive Window Length with baudrate = 5MBits/Sec
    FR_WAKEUP_SYMBOL_RX_WINDOW_10  = 301U,                          ///< Wake Up Symbol Receive Window Length with baudrate = 10MBits/Sec
} fr_wakeup_symbol_rx_window_t;                                     /* PRQA S 1535 # Advisory R-2.3 */

/** Wake Up Symbol Transmit Low */
typedef enum e_fr_wakeup_symbol_tx_low                              /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_WAKEUP_SYMBOL_TX_LOW_2_5 = 15U,                              ///< Wake Up Symbol Transmit Low with baudrate = 2.5MBits/Sec
    FR_WAKEUP_SYMBOL_TX_LOW_5   = 30U,                              ///< Wake Up Symbol Transmit Low with baudrate = 5MBits/Sec
    FR_WAKEUP_SYMBOL_TX_LOW_10  = 60U,                              ///< Wake Up Symbol Transmit Low with baudrate = 10MBits/Sec
} fr_wakeup_symbol_tx_low_t;                                        /* PRQA S 1535 # Advisory R-2.3 */

/** Wake Up Symbol Transmit Idle */
typedef enum e_fr_wakeup_symbol_tx_idle                             /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_WAKEUP_SYMBOL_TX_IDLE_2_5 = 45U,                             ///< Wake Up Symbol Transmit Idle with baudrate = 2.5MBits/Sec
    FR_WAKEUP_SYMBOL_TX_IDLE_5   = 90U,                             ///< Wake Up Symbol Transmit Idle with baudrate = 5MBits/Sec
    FR_WAKEUP_SYMBOL_TX_IDLE_10  = 180U,                            ///< Wake Up Symbol Transmit Idle with baudrate = 10MBits/Sec
} fr_wakeup_symbol_tx_idle_t;                                       /* PRQA S 1535 # Advisory R-2.3 */

/** Wake Up Symbol Receive Idle */
typedef enum e_fr_wakeup_symbol_rx_idle                             /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_WAKEUP_SYMBOL_RX_IDLE_2_5 = 14U,                             ///< Wake Up Symbol Receive Idle with baudrate = 2.5MBits/Sec
    FR_WAKEUP_SYMBOL_RX_IDLE_5   = 29U,                             ///< Wake Up Symbol Receive Idle with baudrate = 5MBits/Sec
    FR_WAKEUP_SYMBOL_RX_IDLE_10  = 59U,                             ///< Wake Up Symbol Receive Idle with baudrate = 10MBits/Sec
} fr_wakeup_symbol_rx_idle_t;                                       /* PRQA S 1535 # Advisory R-2.3 */

/** Sample count value for strobe point position, defined in FRPRTC1.SPP */
typedef enum e_fr_strobe_position                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_STROBE_POSITION_5 = 0U,                                      ///< Sample count 5 for strobe point position
    FR_STROBE_POSITION_4 = 1U,                                      ///< Sample count 4 for strobe point position
    FR_STROBE_POSITION_6 = 2U                                       ///< Sample count 6 for strobe point position
} fr_strobe_position_t;

/** FLEXRAY Timer Trigger Edge */
typedef enum e_fr_timer_trigger_edge                                /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_TIMER_TRIGGER_EDGE_FALLING = 0U,                             ///< Trigger edge Falling
    FR_TIMER_TRIGGER_EDGE_RISING  = 1U,                             ///< Trigger edge Rising
} fr_timer_trigger_edge_t;                                          /* PRQA S 1535 # Advisory R-2.3 */

/** FLEXRAY Line Interrupt */
typedef enum e_fr_line_sel                                          /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_LINE_SEL_LINE_0 = 0U,                                        ///< Flexray Line 0 Interrupt
    FR_LINE_SEL_LINE_1 = 1U,                                        ///< Flexray Line 1 Interrupt
} fr_line_sel_t;

/** FlexRay Secure Buffers Configuration */
typedef enum e_fr_sec_buff                                          /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_SEC_BUFF_ALL_UNLOCK                = 0U,                     ///< All buffers unlocked
    FR_SEC_BUFF_STATIC_FIFO_LOCK_LIMIT_TX = 1U,                     ///< Static & FIFO locked, limited TX static frame in dynamic buffer
    FR_SEC_BUFF_ALL_LOCK          = 2U,                             ///< All buffers locked
    FR_SEC_BUFF_ALL_LOCK_LIMIT_TX = 3U                              ///< All locked, limited TX static frame in dynamic buffer
} fr_sec_buff_t;

/** FlexRay Byte Alignment Configuration */
typedef enum e_fr_byte_align                                        /* PRQA S 1536 # Advisory R-2.4 */
{
    FR_BYTE_ALIGN_LITTLE_ENDIAN = 0U,                               ///< Little Endian Alignment
    FR_BYTE_ALIGN_BIG_ENDIAN    = 1U,                               ///< Big Endian Alignment
} fr_byte_align_t;

/** FLEXRAY Line Interrupt Configuration */
typedef struct st_fr_line_irq_cfg                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    fr_line_sel_t line;                                             ///< Select interrupt line for this status/error bit
    bool          enable;                                           ///< Enable (true) or disable (false) interrupt for this status/error bit
} fr_line_irq_cfg_t;

/** FLEXRAY Line Interrupt Configuration */
typedef struct st_fr_global_line_irq_cfg                            /* PRQA S 1536 # Advisory R-2.4 */
{
    bool line_0;                                                    ///< Value: true (enable) or false (disable) for FLXA_INT0
    bool line_1;                                                    ///< Value: true (enable) or false (disable) for FLXA_INT1
} fr_global_line_irq_cfg_t;

/** FLEXRAY Error Interrupt Configuration */
typedef struct st_fr_error_irq_cfg                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    fr_line_irq_cfg_t poc_error_mode;                               ///< POC Error Mode Changed Interrupt Line
    fr_line_irq_cfg_t cmd_error;                                    ///< Command Error Interrupt Line
    fr_line_irq_cfg_t sync_frames_below_minimum;                    ///< Sync Frames Below Minimum Interrupt Line
    fr_line_irq_cfg_t sync_frames_overflow;                         ///< Sync Frame Overflow Interrupt Line
    fr_line_irq_cfg_t clock_correction_failed;                      ///< Clock Correction Failure Interrupt Line
    fr_line_irq_cfg_t access_control;                               ///< Access Error Interrupt Line
    fr_line_irq_cfg_t empty_fifo_access;                            ///< Empty FIFO Access Interrupt Line
    fr_line_irq_cfg_t receive_fifo_overrun;                         ///< Receive FIFO Overrun
    fr_line_irq_cfg_t illegal_input_buffer_access;                  ///< Illegal Input Buffer Access Interrupt Line
    fr_line_irq_cfg_t illegal_output_buffer_access;                 ///< Illegal Output Buffer Access Interrupt Line
    fr_line_irq_cfg_t msg_handle_constraints_flag;                  ///< Message Handler Constraints Flag Interrupt Line
    fr_line_irq_cfg_t error_detect_channel_a;                       ///< Error Detected on Channel A Interrupt Line
    fr_line_irq_cfg_t latest_tx_violation_channel_a;                ///< Latest Transmit Violation Channel A Interrupt Line
    fr_line_irq_cfg_t tx_across_boundary_channel_a;                 ///< Transmission Across Boundary Channel A Interrupt Line
    fr_line_irq_cfg_t error_detect_channel_b;                       ///< Error Detected on Channel B Interrupt Line
    fr_line_irq_cfg_t latest_tx_violation_channel_b;                ///< Latest Transmit Violation Channel B Interrupt Line
    fr_line_irq_cfg_t tx_across_boundary_channel_b;                 ///< Transmission Across Boundary Channel B Interrupt Line
} fr_error_irq_cfg_t;

/** FLEXRAY Status Interrupt Configuration */
typedef struct st_fr_status_irq_cfg                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    fr_line_irq_cfg_t collision_avoidance_symbol;                   ///< Collision Avoidance Symbol Interrupt Line
    fr_line_irq_cfg_t cycle_start;                                  ///< Cycle Start Interrupt Line
    fr_line_irq_cfg_t media_access_symbol_channel_a;                ///< Media Access Test Symbol Channel A Interrupt Line
    fr_line_irq_cfg_t media_access_symbol_channel_b;                ///< Media Access Test Symbol Channel B Interrupt Line
    fr_line_irq_cfg_t message_buffer;                               ///< Message Buffer Status Interrupt Line
    fr_line_irq_cfg_t nm_vector_change;                             ///< Network Management Vector Changed Interrupt Line
    fr_line_irq_cfg_t receive;                                      ///< Receive Interrupt Line
    fr_line_irq_cfg_t start_of_dynamic_segment;                     ///< Start of Dynamic Segment Interrupt Line
    fr_line_irq_cfg_t startup_complete_success;                     ///< Startup Completed Successfully Interrupt Line
    fr_line_irq_cfg_t stop_watch_event;                             ///< Stop Watch Event Interrupt Line
    fr_line_irq_cfg_t transfer_input_buff_complete;                 ///< Transfer Input Buffer Completed Interrupt Line
    fr_line_irq_cfg_t transfer_output_buff_complete;                ///< Transfer Output Buffer Completed Interrupt Line
    fr_line_irq_cfg_t transmit;                                     ///< Transmit Interrupt Line
    fr_line_irq_cfg_t wakeup_pattern_channel_a;                     ///< Wakeup Pattern Channel A Interrupt Line
    fr_line_irq_cfg_t wakeup_pattern_channel_b;                     ///< Wakeup Pattern Channel B Interrupt Line
    fr_line_irq_cfg_t wakeup_status;                                ///< Wakeup Status Interrupt Line
    fr_line_irq_cfg_t timer_interrupt_0;                            ///< Timer Interrupt 0 Line
    fr_line_irq_cfg_t timer_interrupt_1;                            ///< Timer Interrupt 1 Line
    fr_line_irq_cfg_t receive_fifo_critical_level;                  ///< Receive FIFO Critical Level Interrupt Line
    fr_line_irq_cfg_t receive_fifo_not_empty;                       ///< Receive FIFO Not Empty Line
} fr_status_irq_cfg_t;

/** FLEXRAY Input Transfer Interrupt Configuration */
typedef struct st_fr_input_transfer_irq_cfg                         /* PRQA S 1536 # Advisory R-2.4 */
{
    bool queue_empty;                                               ///< Enable interrupt on input queue empty
    bool queue_full;                                                ///< Enable interrupt on input queue full
} fr_input_transfer_irq_cfg_t;

/** FLEXRAY Output Transfer Interrupt Configuration */
typedef struct st_fr_output_transfer_irq_cfg                        /* PRQA S 1536 # Advisory R-2.4 */
{
    bool transfer;                                                  ///< Enable interrupt on output transfer complete
    bool transfer_warning;                                          ///< Enable interrupt on output transfer warning
    bool fifo_transfer;                                             ///< Enable interrupt on output FIFO data available
    bool fifo_transfer_warning;                                     ///< Enable interrupt on output FIFO transfer warning
} fr_output_transfer_irq_cfg_t;

/** FLEXRAY interrupt control configuration */
typedef struct st_fr_irq_control_cfg                                /* PRQA S 1536 # Advisory R-2.4 */
{
    fr_global_line_irq_cfg_t     global_line_irq_cfg;               ///< Global interrupt line configuration
    fr_error_irq_cfg_t           error_irq_cfg;                     ///< Error-related interrupt configuration
    fr_status_irq_cfg_t          status_irq_cfg;                    ///< Status/notification interrupt configuration
    fr_input_transfer_irq_cfg_t  input_transfer_irg_cfg;            ///< Input transfer interrupt configuration
    fr_output_transfer_irq_cfg_t output_transfer_irg_cfg;           ///< Output transfer interrupt configuration
} fr_irq_control_cfg_t;

/** FLEXRAY SUCC1 Register Configuration */
typedef struct st_fr_succ1_cfg                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    fr_transmission_slot_mode_t transmission_slot_mode;             ///< Initial transmission mode
    fr_node_channel_t           node_channel;                       ///< Channels to which the node is connected
    fr_wakeup_channel_t         wakeup_channel;                     ///< Channel used by the node to send a wakeup pattern
    uint8_t coldstart_attempts;                                     ///< Maximum number of attempts that a cold starting node is permitted
    uint8_t allow_passive_to_active;                                ///< Number of even / odd cycle pairs that must have valid clock correction terms
    bool    key_slot_used_for_startup;                              ///< The key slot is used to transmit startup Frames
    bool    key_slot_used_for_sync;                                 ///< The key slot is used to transmit SYNC Frames
    bool    allow_halt_due_to_clock;                                ///< Transition to HALT state due to a clock synchronization error
    bool    channel_a_symbol_transmitted;                           ///< Selects channel A for MTS symbol transmission
    bool    channel_b_symbol_transmitted;                           ///< Selects channel B for MTS symbol transmission
} fr_succ1_cfg_t;

/** FLEXRAY SUCC2 Register Configuration */
typedef struct st_fr_succ2_cfg                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t listen_timeout;                                        ///< Wakeup or startup listen timeout in microticks
    fr_listen_time_out_noise_t listen_noise;                        ///< Upper limit for startup and wakeup listen timeout in the presence of noise
} fr_succ2_cfg_t;

/** FLEXRAY SUCC3 Register Configuration */
typedef struct st_fr_succ3_cfg                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t max_without_clock_correction_passive;                   ///< Maximum number of cycles missing clock correction that leads from active to passive state
    uint8_t max_without_clock_correction_fatal;                     ///< Maximum number of cycles missing clock correction that leads from active or passive to halt
} fr_succ3_cfg_t;

/** FLEXRAY PRTC1 Register Configuration */
typedef struct st_fr_prtc1_cfg                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    fr_baudrate_t        baudrate;                                  ///< Baudrate on the flexray bus
    fr_strobe_position_t strobe_position;                           ///< Sample count value for strobe position
    uint16_t             wakeup_symbol_rx_window;                   ///< Duration of received wakeup pattern in bit times
    uint8_t              tss_transmitter;                           ///< Duration of the Transmission Start in terms of bit times
    uint8_t              cas_rx_low_max;                            ///< Accepted duration of collision avoidance symbol
    uint8_t              wakeup_pattern;                            ///< Number of repetitions of the transmitted wakeup pattern
} fr_prtc1_cfg_t;

/** FLEXRAY PRTC2 Register Configuration */
typedef struct st_fr_prtc2_cfg                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t wakeup_symbol_rx_idle;                                  ///< Duration of received wakeup symbol idle phase
    uint8_t wakeup_symbol_rx_low;                                   ///< Duration of received wakeup symbol low phase
    uint8_t wakeup_symbol_tx_idle;                                  ///< Duration of transmitted wakeup symbol idle phase
    uint8_t wakeup_symbol_tx_low;                                   ///< Duration of transmitted wakeup symbol low phase
} fr_prtc2_cfg_t;

/** FLEXRAY MHDC Register Configuration */
typedef struct st_fr_mhdc_cfg                                       /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t latest_tx;                                             ///< Number of dynamic slots before inhibit frame transmission in dynamic segment
    uint8_t  payload_length_static;                                 ///< Payload length of static frame in double bytes
} fr_mhdc_cfg_t;

/** FLEXRAY GTUC1 Register Configuration */
typedef struct st_fr_gtuc01_cfg                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t micro_per_cycle;                                       ///< Duration of the communication cycle in Microticks
} fr_gtuc01_cfg_t;

/** FLEXRAY GTUC2 Register Configuration */
typedef struct st_fr_gtuc02_cfg                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    fr_max_sync_frame_t max_sync_frame;                             ///< Maximum number of sync frames in a cluster
    uint16_t            macro_per_cycle;                            ///< Duration of the communication cycle in Macroticks
} fr_gtuc02_cfg_t;

/** FLEXRAY GTUC3 Register Configuration */
typedef struct st_fr_gtuc03_cfg                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t macro_initial_offset_a;                                 ///< Difference between adjacent time reference points on channel A in microticks
    uint8_t macro_initial_offset_b;                                 ///< Difference between adjacent time reference points on channel B in microticks
    uint8_t micro_initial_offset_a;                                 ///< Difference between adjacent time reference points on channel A in macroticks
    uint8_t micro_initial_offset_b;                                 ///< Difference between adjacent time reference points on channel B in macroticks
} fr_gtuc03_cfg_t;

/** FLEXRAY GTUC4 Register Configuration */
typedef struct st_fr_gtuc04_cfg                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t offset_correction_start;                               ///< Offset correction start point
    uint16_t network_idle_time_start;                               ///< Starting point of Network Idle Time Phase
} fr_gtuc04_cfg_t;

/** FLEXRAY GTUC5 Register Configuration */
typedef struct st_fr_gtuc05_cfg                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t decoding_correction;                                    ///< Decoding correction to determine the primary time reference point
    uint8_t cluster_drift_damping;                                  ///< Cluster drift damping value used in clock synchronization
    uint8_t delay_compensation_a;                                   ///< Reception delay on channel A
    uint8_t delay_compensation_b;                                   ///< Reception delay on channel B
} fr_gtuc05_cfg_t;

/** FLEXRAY GTUC6 Register Configuration */
typedef struct st_fr_gtuc06_cfg                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t accepted_startup_range;                                ///< Expanded range of  measured deviation for startup Frames during integration
    uint16_t max_drift;                                             ///< Maximum drift offset between two nodes
} fr_gtuc06_cfg_t;

/** FLEXRAY GTUC7 Register Configuration */
typedef struct st_fr_gtuc07_cfg                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t number_static_slots;                                   ///< Number of static slots in a cycle
    uint16_t static_slot_length;                                    ///< Length of a static slot in macroticks
} fr_gtuc07_cfg_t;

/** FLEXRAY GTUC8 Register Configuration */
typedef struct st_fr_gtuc08_cfg                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t  minislot_length;                                       ///< Length of a minislot in macroticks
    uint16_t number_minislots;                                      ///< Number of minislots within the dynamic segment of a cycle
} fr_gtuc08_cfg_t;

/** FLEXRAY GTUC9 Register Configuration */
typedef struct st_fr_gtuc09_cfg                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t dynamic_slot_idle_phase;                                ///< Duration of dynamic slot idle phase
    uint8_t dynamic_action_point;                                   ///< Dynamic slots action point
    uint8_t static_action_point;                                    ///< Static slots and symbol window action point
} fr_gtuc09_cfg_t;

/** FLEXRAY GTUC10 Register Configuration */
typedef struct st_fr_gtuc10_cfg                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    uint16_t rate_correction_out;                                   ///< Maximum rate correction to be applied by the internal clock synchronization algorithm
    uint16_t offset_correction_out;                                 ///< Maximum offset correction to be applied by the internal clock synchronization algorithm
} fr_gtuc10_cfg_t;

/** FLEXRAY GTUC11 Register Configuration */
typedef struct st_fr_gtuc11_cfg                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    fr_external_offset_correction_t external_offset_correction;     ///< External clock offset correction value
    fr_external_rate_correction_t   external_rate_correction;       ///< External clock rate correction value
    fr_external_offset_t            external_offset;                ///< External offset correction control
    fr_external_rate_t              external_rate;                  ///< External rate correction control
} fr_gtuc11_cfg_t;

/** FLEXRAY Global Timing Unit Configuration */
typedef struct st_fr_gtu_cfg                                        /* PRQA S 1536 # Advisory R-2.4 */
{
    fr_gtuc01_cfg_t gtuc01_cfg;                                     ///< GTU01 configuration
    fr_gtuc02_cfg_t gtuc02_cfg;                                     ///< GTU02 configuration
    fr_gtuc03_cfg_t gtuc03_cfg;                                     ///< GTU03 configuration
    fr_gtuc04_cfg_t gtuc04_cfg;                                     ///< GTU04 configuration
    fr_gtuc05_cfg_t gtuc05_cfg;                                     ///< GTU05 configuration
    fr_gtuc06_cfg_t gtuc06_cfg;                                     ///< GTU06 configuration
    fr_gtuc07_cfg_t gtuc07_cfg;                                     ///< GTU07 configuration
    fr_gtuc08_cfg_t gtuc08_cfg;                                     ///< GTU08 configuration
    fr_gtuc09_cfg_t gtuc09_cfg;                                     ///< GTU09 configuration
    fr_gtuc10_cfg_t gtuc10_cfg;                                     ///< GTU10 configuration
    fr_gtuc11_cfg_t gtuc11_cfg;                                     ///< GTU11 configuration
} fr_gtu_cfg_t;

/** FLEXRAY CC Control Configuration */
typedef struct st_fr_cc_cfg                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    fr_mhdc_cfg_t  mhdc_cfg;                                        ///< Message Handler configuration for static payload and transmission timing
    fr_prtc1_cfg_t prtc1_cfg;                                       ///< Protocol operation control properties
    fr_prtc2_cfg_t prtc2_cfg;                                       ///< Wakeup symbol control properties
    fr_gtu_cfg_t   gtu_cfg;                                         ///< Global timing unit configuration structure
    fr_succ1_cfg_t succ1_cfg;                                       ///< Communication controller control properties
    fr_succ2_cfg_t succ2_cfg;                                       ///< Communication listen timeout properties
    fr_succ3_cfg_t succ3_cfg;                                       ///< Clock correction fail properties
    uint8_t        nm_vector_length;                                ///< Length of network management vector
} fr_cc_cfg_t;

/** FLEXRAY frame header configuration structure */
typedef struct st_fr_frame_header                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    fr_channel_filter_t    channel_filter;                          ///< Channel filter for the frame
    fr_buffer_direction_t  buffer_direction;                        ///< Transmit or receive frame selection
    fr_transmission_mode_t transmission_mode;                       ///< Transmission mode (TX only)
    uint16_t               frame_id;                                ///< Frame identifier
    uint16_t               header_crc;                              ///< Header CRC (not configuration)
    uint16_t               data_pointer;                            ///< Message RAM data pointer
    uint8_t                msg_buffer;                              ///< Associated message buffer (not configuration)
    uint8_t                cycle_code;                              ///< Cycle code
    uint8_t                payload_length;                          ///< Payload length in double bytes
    bool ppit;                                                      ///< Payload pre-amble indication (TX only)
    bool msg_buffer_interrupt;                                      ///< Enable message buffer interrupt
    bool queue_table_enable;                                        ///< Enable input queue table (RX only)
} fr_frame_header_t;

/** FLEXRAY FIFO Configuration */
typedef struct st_fr_fifo_cfg                                       /* PRQA S 1536 # Advisory R-2.4 */
{
    fr_fifo_channel_filter_t channel_filter;                        ///< Channel Filter control for the frame
    uint16_t                 frame_id;                              ///< Frame ID filter
    uint16_t                 frame_id_mask;                         ///< Mask Frame ID filter
    uint8_t critical_level;                                         ///< Critical Level
    uint8_t cycle_code;                                             ///< Cycle code filter
    uint8_t payload_length;                                         ///< Payload Length Configured in double bytes
    bool    reject_null_frame;                                      ///< Reject Null Frames (in static segment)
    bool    reject_static_segment;                                  ///< Reject in Static Segment
} fr_fifo_cfg_t;

/** FLEXRAY Message RAM Configuration */
typedef struct st_fr_msg_ram_cfg                                    /* PRQA S 1536 # Advisory R-2.4 */
{
    fr_fifo_cfg_t           fifo_cfg;                               ///< FIFO config: filter and payload length
    fr_frame_header_t     * p_static_dynamic_header;                ///< Pointer to static/dynamic frame buffers in Message RAM
    fr_sync_frame_payload_t sync_frame_payload;                     ///< Payload configuration for sync frames
    fr_sec_buff_t           sec_buff;                               ///< Secure buffer configuration for Message RAM
    uint8_t                 number_static_dynamic_buff;             ///< Number of buffers for static/dynamic frames
    uint8_t                 number_fifo_buff;                       ///< Number of buffers for FIFO reception
} fr_msg_ram_cfg_t;

/* Input data section structure */
typedef struct st_fr_input_transfer_data                            /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t data[FR_PAYLOAD_LENGTH];                               ///< Input payload buffer
} fr_input_transfer_data_t;

/* Output data section structure */
typedef struct st_fr_output_transfer_data                           /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t data[FR_PAYLOAD_LENGTH];                               ///< Output payload buffer
} fr_output_transfer_data_t;

/* Input data structure (Header and data) */
typedef struct st_fr_input_transfer_header_data                     /* PRQA S 1536 # Advisory R-2.4 */
{
    /* Input header section */
    union
    {                                                               /* PRQA S 0750 # Advisory R-19.2 */
        volatile uint32_t FRWRHS1;                                  ///< FlexRay Write Header Section Register 1

        struct
        {
            volatile uint32_t frame_id             : 11;            ///< Frame ID of the selected message buffer
            volatile          uint32_t             : 5;
            volatile uint32_t cycle_code           : 7;             ///< The cycle set used for cycle counter filtering
            volatile          uint32_t             : 1;
            volatile uint32_t channel_filter       : 2;             ///< Channel Filter Control
            volatile uint32_t buffer_direction     : 1;             ///< Message Buffer Direction Configuration
            volatile uint32_t ppit                 : 1;             ///< Payload Preamble Indicator Transmit
            volatile uint32_t transmission_mode    : 1;             ///< Transmission Mode Setting
            volatile uint32_t msg_buffer_interrupt : 1;             ///< Message Buffer Interrupt Enable
            volatile          uint32_t             : 2;
        } FRWRHS1_b;
    };                                                              /* PRQA S 0660 # DP_MSR_D-1.1_UC3 & DP_MSR_R-1.2_UC1 */
    union
    {                                                               /* PRQA S 0750 # Advisory R-19.2 */
        volatile uint32_t FRWRHS2;                                  ///< FlexRay Write Header Section Register 2

        struct
        {
            volatile uint32_t header_crc     : 11;                  ///< The Header CRC of the frame
            volatile          uint32_t       : 5;
            volatile uint32_t payload_length : 7;                   ///< The payload length of the frame
            volatile          uint32_t       : 9;
        } FRWRHS2_b;
    };                                                              /* PRQA S 0660 # DP_MSR_D-1.1_UC3 & DP_MSR_R-1.2_UC1 */
    union
    {                                                               /* PRQA S 0750 # Advisory R-19.2 */
        volatile uint32_t FRWRHS3;                                  ///< FlexRay Write Header Section Register 3

        struct
        {
            volatile uint32_t data_pointer : 11;                    ///< The pointer to the first 32-bit word of the data section
            volatile          uint32_t     : 21;
        } FRWRHS3_b;
    };                                                              /* PRQA S 0660 # DP_MSR_D-1.1_UC3 & DP_MSR_R-1.2_UC1 */

    /* Pointer to input data section */
    volatile fr_input_transfer_data_t * p_data_section;             ///< Pointer to data section
} fr_input_transfer_header_data_t;

/* Output data structure (Header and data) */
typedef struct st_fr_output_transfer_header_data                    /* PRQA S 1536 # Advisory R-2.4 */
{
    /* Output header section */
    union
    {                                                               /* PRQA S 0750 # Advisory R-19.2 */
        volatile uint32_t FRRDHS1;                                  ///< FlexRay Read Header Section Register 1

        struct
        {
            volatile uint32_t frame_id             : 11;            ///< Frame ID of the selected message buffer
            volatile          uint32_t             : 5;
            volatile uint32_t cycle_code           : 7;             ///< The cycle set used for cycle counter filtering
            volatile          uint32_t             : 1;
            volatile uint32_t channel_filter       : 2;             ///< Channel Filter Control
            volatile uint32_t buffer_direction     : 1;             ///< Message Buffer Direction Configuration
            volatile uint32_t ppit                 : 1;             ///< Payload Preamble Indicator Transmit
            volatile uint32_t transmission_mode    : 1;             ///< Transmission Mode Setting
            volatile uint32_t msg_buffer_interrupt : 1;             ///< Message Buffer Interrupt Enable
            volatile          uint32_t             : 2;
        } FRRDHS1_b;
    };                                                              /* PRQA S 0660 # DP_MSR_D-1.1_UC3 & DP_MSR_R-1.2_UC1 */
    union
    {                                                               /* PRQA S 0750 # Advisory R-19.2 */
        volatile uint32_t FRRDHS2;                                  ///< FlexRay Read Header Section Register 2

        struct
        {
            volatile uint32_t header_crc        : 11;               ///< The Header CRC of the frame
            volatile          uint32_t          : 5;
            volatile uint32_t payload_length    : 7;                ///< Payload Length Configuration
            volatile          uint32_t          : 1;
            volatile uint32_t payload_length_rx : 7;                ///< Payload Length Received
            volatile          uint32_t          : 1;
        } FRRDHS2_b;
    };                                                              /* PRQA S 0660 # DP_MSR_D-1.1_UC3 & DP_MSR_R-1.2_UC1 */
    union
    {                                                               /* PRQA S 0750 # Advisory R-19.2 */
        volatile uint32_t FRRDHS3;                                  ///< FlexRay Read Header Section Register 3

        struct
        {
            volatile uint32_t data_pointer      : 11;               ///< The pointer to the first 32-bit word of the data section
            volatile          uint32_t          : 5;
            volatile uint32_t rx_cycle_counter  : 6;                ///< Receive Cycle Counter
            volatile          uint32_t          : 2;
            volatile uint32_t rx_ch_ind         : 1;                ///< Received on Channel Indicator
            volatile uint32_t startup_frame_ind : 1;                ///< Startup Frame Indicator
            volatile uint32_t sync_frame_ind    : 1;                ///< Sync Frame Indicator
            volatile uint32_t null_frame_ind    : 1;                ///< Null Frame Indicator
            volatile uint32_t ppi_ind           : 1;                ///< Payload Preamble Indicator
            volatile uint32_t reserved_status   : 1;                ///< Reserved Bit Flag
            volatile          uint32_t          : 2;
        } FRRDHS3_b;
    };                                                              /* PRQA S 0660 # DP_MSR_D-1.1_UC3 & DP_MSR_R-1.2_UC1 */

    union
    {                                                               /* PRQA S 0750 # Advisory R-19.2 */
        volatile uint32_t FRMBS;

        struct
        {
            volatile uint32_t valid_frame_a             : 1;            ///< Valid Frame Received on Channel A
            volatile uint32_t valid_frame_b             : 1;            ///< Valid Frame Received on Channel B
            volatile uint32_t syntax_error_a            : 1;            ///< Syntax Error Observed on Channel A
            volatile uint32_t syntax_error_b            : 1;            ///< Syntax Error Observed on Channel B
            volatile uint32_t content_error_a           : 1;            ///< Content Error Observed on Channel A
            volatile uint32_t content_error_b           : 1;            ///< Content Error Observed on Channel B
            volatile uint32_t slot_boundary_violation_a : 1;            ///< Slot Boundary Violation Observed on Channel A
            volatile uint32_t slot_boundary_violation_b : 1;            ///< Slot Boundary Violation Observed on Channel B
            volatile uint32_t transmission_conflict_a   : 1;            ///< Transmission Conflict Indication Channel A
            volatile uint32_t transmission_conflict_b   : 1;            ///< Transmission Conflict Indication Channel B
            volatile uint32_t empty_slot_a              : 1;            ///< Empty Slot Channel A
            volatile uint32_t empty_slot_b              : 1;            ///< Empty Slot Channel B
            volatile uint32_t msg_lost                  : 1;            ///< Message Lost
            volatile          uint32_t                  : 1;
            volatile uint32_t frame_transmitted_a       : 1;            ///< Frame Transmitted on Channel A
            volatile uint32_t frame_transmitted_b       : 1;            ///< Frame Transmitted on Channel B
            volatile uint32_t cycle_count               : 6;            ///< Cycle Count Status
            volatile          uint32_t                  : 2;
            volatile uint32_t rx_ch_ind                 : 1;            ///< Received on Channel Indicator Status
            volatile uint32_t startup_frame_ind         : 1;            ///< Startup Frame Indicator Status
            volatile uint32_t sync_frame_ind            : 1;            ///< Sync Frame Indicator Status
            volatile uint32_t null_frame_ind            : 1;            ///< Null Frame Indicator Status
            volatile uint32_t ppi_ind                   : 1;            ///< Payload Preamble Indicator Status
            volatile uint32_t reserved_status           : 1;            ///< Reserved Bit Status
            volatile          uint32_t                  : 2;
        } FRMBS_b;
    };                                                                  /* PRQA S 0660 # DP_MSR_D-1.1_UC3 & DP_MSR_R-1.2_UC1 */

    /* Pointer to output data section */
    volatile fr_output_transfer_data_t * p_data_section;                ///< Pointer to data section
} fr_output_transfer_header_data_t;

/* Input queue table structure */
typedef struct st_fr_input_pointer_table                                /* PRQA S 1536 # Advisory R-2.4 */
{
    union
    {                                                                   /* PRQA S 0750 # Advisory R-19.2 */
        volatile uint32_t FRWRHS4;                                      ///< FlexRay Write Header Section Register 4

        struct
        {
            volatile uint32_t msg_buffer           : 7;                 ///< Message buffer number to be updated
            volatile          uint32_t             : 1;
            volatile uint32_t load_header_section  : 1;                 ///< Load header section
            volatile uint32_t load_data_section    : 1;                 ///< Load data section
            volatile uint32_t transmission_request : 1;                 ///< Set transmission request
            volatile uint32_t invalidate_entry     : 1;                 ///< Invalidate entry
            volatile          uint32_t             : 4;
            volatile uint32_t data_section_length  : 6;                 ///< Data Section Length
            volatile          uint32_t             : 10;
        } FRWRHS4_b;
    };                                                                  /* PRQA S 0660 # DP_MSR_D-1.1_UC3 & DP_MSR_R-1.2_UC1 */
    volatile void * p_transfer_str;                                     ///< Pointer to header + data section or only data section
} fr_input_pointer_table_t;

/* Output queue table structure */
typedef struct st_fr_output_pointer_table                               /* PRQA S 1536 # Advisory R-2.4 */
{
    volatile fr_output_transfer_header_data_t * p_transfer_str;         ///< Pointer to output transfer header + data
} fr_output_pointer_table_t;

/** FLEXRAY Input Transfer Configuration */
typedef struct st_fr_input_transfer_cfg                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    volatile fr_input_pointer_table_t        * p_pointer_table;         ///< Pointer to input pointer table
    volatile fr_input_transfer_header_data_t * p_transfer_str;          ///< Pointer to input transfer header/data
    volatile fr_input_transfer_data_t        * p_data_section;          ///< Pointer to input transfer data section
    uint8_t number_entry_queue_table;                                   ///< Number of entries in input queue table
    bool    enable;                                                     ///< Enable input transfer
    bool    enable_user_transfer;                                       ///< Enable user input transfer
} fr_input_transfer_cfg_t;

/** FLEXRAY Output Transfer Configuration */
typedef struct st_fr_output_transfer_cfg                                /* PRQA S 1536 # Advisory R-2.4 */
{
    volatile fr_output_pointer_table_t * p_pointer_table;               ///< Pointer to output pointer table
    volatile fr_output_pointer_table_t * p_fifo_pointer_table;          ///< Pointer to output FIFO pointer table
    uint8_t number_entry_fifo_table;                                    ///< Number of entries in output FIFO table
    bool    enable;                                                     ///< Enable output transfer
} fr_output_transfer_cfg_t;

/** FLEXRAY extended configuration */
typedef struct st_fr_extended_cfg                                       /* PRQA S 1536 # Advisory R-2.4 */
{
    fr_irq_control_cfg_t   * p_irq_control_cfg;                         ///< Interrupt control configuration
    fr_cc_cfg_t            * p_cc_cfg;                                  ///< FlexRay controller configuration
    fr_msg_ram_cfg_t       * p_msg_ram_cfg;                             ///< Message RAM configuration
    fr_input_transfer_cfg_t  input_transfer_cfg;                        ///< Input transfer configuration
    fr_output_transfer_cfg_t output_transfer_cfg;                       ///< Output transfer configuration
#if (BSP_FEATURE_DEVICE_HAS_INTSEL_IRQ)                                 /* PRQA S 3332 # DP_MSR_R-20.9_UC1 */
    bsp_intsel_t intsel_line_0_cfg;                                     ///< Interrupt Number Selection for Line 0 Interrupt
    bsp_intsel_t intsel_line_1_cfg;                                     ///< Interrupt Number Selection for Line 1 Interrupt
    bsp_intsel_t intsel_timer_0_cfg;                                    ///< Interrupt Number Selection for Timer 0 Interrupt
    bsp_intsel_t intsel_timer_1_cfg;                                    ///< Interrupt Number Selection for Timer 1 Interrupt
    bsp_intsel_t intsel_timer_2_cfg;                                    ///< Interrupt Number Selection for Timer 2 Interrupt
    bsp_intsel_t intsel_fda_cfg;                                        ///< Interrupt Number Selection for FIFO Data Available Interrupt
    bsp_intsel_t intsel_fw_cfg;                                         ///< Interrupt Number Selection for FIFO Transfer Warning Interrupt
    bsp_intsel_t intsel_ow_cfg;                                         ///< Interrupt Number Selection for Output Transfer Warning Interrupt
    bsp_intsel_t intsel_ot_cfg;                                         ///< Interrupt Number Selection for Output Transfer Done Interrupt
    bsp_intsel_t intsel_iqf_cfg;                                        ///< Interrupt Number Selection for Input Queue Full Interrupt
    bsp_intsel_t intsel_iqe_cfg;                                        ///< Interrupt Number Selection for Input Queue Empty Interrupt
#endif
    fr_byte_align_t byte_align;                                         ///< Byte alignment for data section and NMV
} fr_extended_cfg_t;

/** FLEXRAY control structure */
typedef struct st_fr_instance_ctrl                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    /* Parameters to control FLEXRAY peripheral device */
    volatile R_FLXA0_Type * p_fr_reg;                                   ///< Base register for this unit
    fr_cfg_t const        * p_cfg;                                      ///< Pointer to the configuration structure
    uint32_t                open;                                       ///< Open status of unit

    fr_frame_header_t                        * p_static_dynamic_header; ///< Pointer to static/dynamic frame buffers in Message RAM
    volatile fr_input_pointer_table_t        * p_input_pointer_table;   ///< Pointer to input pointer table
    volatile fr_input_transfer_header_data_t * p_input_transfer_str;    ///< Pointer to input transfer header/data
    volatile fr_input_transfer_data_t        * p_input_data_section;    ///< Pointer to input transfer data section

    void (* p_callback)(fr_callback_args_t * p_args);                   ///< Pointer to callback
    fr_callback_args_t * p_callback_memory;                             ///< Pointer to optional callback argument memory
    void const         * p_context;                                     ///< Pointer to context to be passed into callback function
} fr_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Interface Structure for user access */
extern fr_api_t const g_fr_on_fr;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/

fsp_err_t R_FR_Open(fr_ctrl_t * const p_api_ctrl, fr_cfg_t const * const p_cfg);
fsp_err_t R_FR_POCStatusGet(fr_ctrl_t * const p_api_ctrl, fr_poc_status_t * p_poc_status); /* PRQA S 1710 # Advisory D-4.5 */
fsp_err_t R_FR_WUPSend(fr_ctrl_t * const p_api_ctrl, fr_wakeup_channel_t wakeup_channel);
fsp_err_t R_FR_CommunicationStart(fr_ctrl_t * const p_api_ctrl);
fsp_err_t R_FR_CommunicationActiveWait(fr_ctrl_t * const p_api_ctrl);
fsp_err_t R_FR_Close(fr_ctrl_t * const p_api_ctrl);

fsp_err_t R_FR_Write(fr_ctrl_t * const p_api_ctrl, fr_frame_index_t frame_index, fr_infor_t * p_info);
fsp_err_t R_FR_TransmissionCheck(fr_ctrl_t * const p_api_ctrl, fr_frame_index_t frame_index);
fsp_err_t R_FR_TransmissionCancel(fr_ctrl_t * const p_api_ctrl, fr_frame_index_t frame_index);
fsp_err_t R_FR_Read(fr_ctrl_t * const p_api_ctrl, fr_frame_index_t frame_index, fr_infor_t * p_info);

fsp_err_t R_FR_TimerAbsoluteStart(fr_ctrl_t * const p_api_ctrl, fr_abs_timer_cfg_t * p_timer_cfg);
fsp_err_t R_FR_TimerAbsoluteStop(fr_ctrl_t * const p_api_ctrl, fr_abs_timer_cfg_t * p_timer_cfg);

fsp_err_t R_FR_TimerRelativeStart(fr_ctrl_t * const p_api_ctrl, fr_rel_timer_cfg_t * p_timer_cfg);
fsp_err_t R_FR_TimerRelativeStop(fr_ctrl_t * const p_api_ctrl);

fsp_err_t R_FR_TimerStopWatchStart(fr_ctrl_t * const p_api_ctrl, fr_stop_watch_timer_cfg_t * p_timer_cfg);
fsp_err_t R_FR_TimerStopWatchStatusGet(fr_ctrl_t * const p_api_ctrl, fr_stop_watch_timer_sts_t * p_timer_sts);
fsp_err_t R_FR_TimerStopWatchStop(fr_ctrl_t * const p_api_ctrl);

fsp_err_t R_FR_GlobalTimeGet(fr_ctrl_t * const p_api_ctrl, uint8_t * p_cycle, uint16_t * p_macro_tick);

fsp_err_t R_FR_InputQueueTableHalt(fr_ctrl_t * const p_api_ctrl, fr_frame_index_t frame_index);

fsp_err_t R_FR_NMVectorGet(fr_ctrl_t * const p_api_ctrl, uint8_t * p_nm_vector);

fsp_err_t R_FR_MessageBufferReConfig(fr_ctrl_t * const   p_api_ctrl,
                                     fr_frame_index_t    frame_index,
                                     uint16_t            frame_id,
                                     fr_channel_filter_t channel,
                                     uint8_t             cycle_code,
                                     uint8_t             payload_length);

fsp_err_t R_FR_CallbackSet(fr_ctrl_t * const          p_api_ctrl,
                           void (                   * p_callback)(fr_callback_args_t * p_args),
                           void const * const         p_context,
                           fr_callback_args_t * const p_callback_memory);

/*******************************************************************************************************************//**
 * @} (end addtogroup FR)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_FR_H */
