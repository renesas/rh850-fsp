/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_FR_API_H
#define R_FR_API_H

/*******************************************************************************************************************//**
 * @ingroup RENESAS_CONNECTIVITY_INTERFACES
 * @defgroup FR_API FlexRay Interface
 * @brief Interface for FlexRay peripheral
 *
 * @section FR_INTERFACE_SUMMARY Summary
 * The FlexRay interface provides common APIs for FlexRay HAL drivers.
 * The FlexRay IP-module performs communication according to the FlexRay protocol specification
 * v2.1. With maximum specified sample clock the bitrate is 10 MBit/s. Additional bus driver (BD)
 * hardware is required for connection to the physical layer.
 *
 * @{
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Includes board and MCU related header files. */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define FR_PAYLOAD_LENGTH                              64U ///< 32-bit words

/** Protocol Operation Control Status : POCS of FRCCSV */
#define FR_POC_DEFAULT_CONFIG_STATE                    0U  ///< 00 0000
#define FR_POC_READY_STATE                             1U  ///< 00 0001
#define FR_POC_NORMAL_ACTIVE_STATE                     2U  ///< 00 0010
#define FR_POC_NORMAL_PASSIVE_STATE                    3U  ///< 00 0011
#define FR_POC_HALT_STATE                              4U  ///< 00 0100
#define FR_POC_CONFIG_STATE                            15U ///< 00 1111

#define FR_POC_WAKEUP_STATE                            16U ///< 01 xxxx
#define FR_POC_STARTUP_STATE                           32U ///< 1x xxxx

#define FR_POC_WAKEUP_STANDBY_STATE                    16U ///< 01 0000
#define FR_POC_WAKEUP_LISTEN_STATE                     17U ///< 01 0001
#define FR_POC_WAKEUP_SEND_STATE                       18U ///< 01 0010
#define FR_POC_WAKEUP_DETECT_STATE                     19U ///< 01 0011

#define FR_POC_STARTUP_PREPARE_STATE                   32U ///< 10 0000
#define FR_POC_COLDSTART_LISTEN_STATE                  33U ///< 10 0001
#define FR_POC_COLDSTART_COLLISION_RESOLUTION_STATE    34U ///< 10 0010
#define FR_POC_COLDSTART_CONSISTENCY_CHECK_STATE       35U ///< 10 0011
#define FR_POC_COLDSTART_GAP_STATE                     36U ///< 10 0100
#define FR_POC_COLDSTART_JOIN_STATE                    37U ///< 10 0101
#define FR_POC_INTEGRATION_COLDSTART_CHECK_STATE       38U ///< 10 0110
#define FR_POC_INTEGRATION_LISTEN_STATE                39U ///< 10 0111
#define FR_POC_INTEGRATION_CONSISTENCY_CHECK_STATE     40U ///< 10 1000
#define FR_POC_INITIALIZE_SCHEDULE_STATE               41U ///< 10 1001
#define FR_POC_ABORT_STARTUP_STATE                     42U ///< 10 1010

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** FLEXRAY Wakeup Status */
typedef enum e_fr_wakeup_status
{
    FR_WAKEUP_STATUS_UNDEFINED         = 0U,
    FR_WAKEUP_STATUS_RECEIVED_HEADER   = 1U,
    FR_WAKEUP_STATUS_RECEIVED_WUP      = 2U,
    FR_WAKEUP_STATUS_COLLISION_HEADER  = 3U,
    FR_WAKEUP_STATUS_COLLISION_WUP     = 4U,
    FR_WAKEUP_STATUS_COLLISION_UNKNOWN = 5U,
    FR_WAKEUP_STATUS_TRANSMITTED       = 6U,
} fr_wakeup_status_t;

/** FLEXRAY Error Mode Status */
typedef enum e_fr_errormode
{
    FR_ERRORMODE_ACTIVE    = 0U,
    FR_ERRORMODE_PASSIVE   = 1U,
    FR_ERRORMODE_COMM_HALT = 2U,
} fr_errormode_t;

/** FLEXRAY Slot Mode Status */
typedef enum e_fr_slotmode
{
    FR_SLOTMODE_KEYSLOT     = 0U,
    FR_SLOTMODE_ALL_PENDING = 2U,
    FR_SLOTMODE_ALL         = 3U,
} fr_slotmode_t;

/** FLEXRAY node types */
typedef enum e_fr_node
{
    FR_NODE_NONE_COLDSTART = 0U,       ///< Non - coldstart node.
    FR_NODE_COLDSTART,                 ///< Lead coldstart node or Follow coldstart node.
} fr_node_t;

/** FLEXRAY Timer Mode */
typedef enum e_fr_timer_mode
{
    FR_TIMER_MODE_SINGLE_SHOT = 0U,    ///< Timer mode single shot.
    FR_TIMER_MODE_CONTINUOUS,          ///< Timer mode continuous.
} fr_timer_mode_t;

/** FLEXRAY Absolute Timer Selection */
typedef enum e_fr_abs_timer
{
    FR_ABS_TIMER_0 = 0U,               ///< Timer Absolute 0.
    FR_ABS_TIMER_2                     ///< Timer Absolute 2.
} fr_abs_timer_t;

/** FLEXRAY STATIC - DYNAMIC channel is filtered */
typedef enum e_fr_channel_filter
{
    FR_CHANNEL_FILTER_NONE_OP = 0U,    ///< No Reception / No transmission.
    FR_CHANNEL_FILTER_A       = 1U,    ///< Filtered Channel A.
    FR_CHANNEL_FILTER_B       = 2U,    ///< Filtered Channel B.
    FR_CHANNEL_FILTER_AB      = 3U,    ///< Filtered Channel AB.
} fr_channel_filter_t;

/** FLEXRAY wakeup channel is sent WUP */
typedef enum e_fr_wakeup_channel
{
    FR_WAKEUP_CHANNEL_A = 0U,          ///< Send WUP on channel A.
    FR_WAKEUP_CHANNEL_B = 1U,          ///< Send WUP on channel B.
} fr_wakeup_channel_t;

/** FLEXRAY frame index */
typedef enum e_fr_frame_index
{
    FR_FRAME_INDEX_0              = 0U,   ///< Frame index 0 for static - dynamic buffer.
    FR_FRAME_INDEX_1              = 1U,   ///< Frame index 1 for static - dynamic buffer.
    FR_FRAME_INDEX_2              = 2U,   ///< Frame index 2 for static - dynamic buffer.
    FR_FRAME_INDEX_3              = 3U,   ///< Frame index 3 for static - dynamic buffer.
    FR_FRAME_INDEX_4              = 4U,   ///< Frame index 4 for static - dynamic buffer.
    FR_FRAME_INDEX_5              = 5U,   ///< Frame index 5 for static - dynamic buffer.
    FR_FRAME_INDEX_6              = 6U,   ///< Frame index 6 for static - dynamic buffer.
    FR_FRAME_INDEX_7              = 7U,   ///< Frame index 7 for static - dynamic buffer.
    FR_FRAME_INDEX_8              = 8U,   ///< Frame index 8 for static - dynamic buffer.
    FR_FRAME_INDEX_9              = 9U,   ///< Frame index 9 for static - dynamic buffer.
    FR_FRAME_INDEX_10             = 10U,  ///< Frame index 10 for static - dynamic buffer.
    FR_FRAME_INDEX_11             = 11U,  ///< Frame index 11 for static - dynamic buffer.
    FR_FRAME_INDEX_12             = 12U,  ///< Frame index 12 for static - dynamic buffer.
    FR_FRAME_INDEX_13             = 13U,  ///< Frame index 13 for static - dynamic buffer.
    FR_FRAME_INDEX_14             = 14U,  ///< Frame index 14 for static - dynamic buffer.
    FR_FRAME_INDEX_15             = 15U,  ///< Frame index 15 for static - dynamic buffer.
    FR_FRAME_INDEX_16             = 16U,  ///< Frame index 16 for static - dynamic buffer.
    FR_FRAME_INDEX_17             = 17U,  ///< Frame index 17 for static - dynamic buffer.
    FR_FRAME_INDEX_18             = 18U,  ///< Frame index 18 for static - dynamic buffer.
    FR_FRAME_INDEX_19             = 19U,  ///< Frame index 19 for static - dynamic buffer.
    FR_FRAME_INDEX_20             = 20U,  ///< Frame index 20 for static - dynamic buffer.
    FR_FRAME_INDEX_21             = 21U,  ///< Frame index 21 for static - dynamic buffer.
    FR_FRAME_INDEX_22             = 22U,  ///< Frame index 22 for static - dynamic buffer.
    FR_FRAME_INDEX_23             = 23U,  ///< Frame index 23 for static - dynamic buffer.
    FR_FRAME_INDEX_24             = 24U,  ///< Frame index 24 for static - dynamic buffer.
    FR_FRAME_INDEX_25             = 25U,  ///< Frame index 25 for static - dynamic buffer.
    FR_FRAME_INDEX_26             = 26U,  ///< Frame index 26 for static - dynamic buffer.
    FR_FRAME_INDEX_27             = 27U,  ///< Frame index 27 for static - dynamic buffer.
    FR_FRAME_INDEX_28             = 28U,  ///< Frame index 28 for static - dynamic buffer.
    FR_FRAME_INDEX_29             = 29U,  ///< Frame index 29 for static - dynamic buffer.
    FR_FRAME_INDEX_30             = 30U,  ///< Frame index 30 for static - dynamic buffer.
    FR_FRAME_INDEX_31             = 31U,  ///< Frame index 31 for static - dynamic buffer.
    FR_FRAME_INDEX_32             = 32U,  ///< Frame index 32 for static - dynamic buffer.
    FR_FRAME_INDEX_33             = 33U,  ///< Frame index 33 for static - dynamic buffer.
    FR_FRAME_INDEX_34             = 34U,  ///< Frame index 34 for static - dynamic buffer.
    FR_FRAME_INDEX_35             = 35U,  ///< Frame index 35 for static - dynamic buffer.
    FR_FRAME_INDEX_36             = 36U,  ///< Frame index 36 for static - dynamic buffer.
    FR_FRAME_INDEX_37             = 37U,  ///< Frame index 37 for static - dynamic buffer.
    FR_FRAME_INDEX_38             = 38U,  ///< Frame index 38 for static - dynamic buffer.
    FR_FRAME_INDEX_39             = 39U,  ///< Frame index 39 for static - dynamic buffer.
    FR_FRAME_INDEX_40             = 40U,  ///< Frame index 40 for static - dynamic buffer.
    FR_FRAME_INDEX_41             = 41U,  ///< Frame index 41 for static - dynamic buffer.
    FR_FRAME_INDEX_42             = 42U,  ///< Frame index 42 for static - dynamic buffer.
    FR_FRAME_INDEX_43             = 43U,  ///< Frame index 43 for static - dynamic buffer.
    FR_FRAME_INDEX_44             = 44U,  ///< Frame index 44 for static - dynamic buffer.
    FR_FRAME_INDEX_45             = 45U,  ///< Frame index 45 for static - dynamic buffer.
    FR_FRAME_INDEX_46             = 46U,  ///< Frame index 46 for static - dynamic buffer.
    FR_FRAME_INDEX_47             = 47U,  ///< Frame index 47 for static - dynamic buffer.
    FR_FRAME_INDEX_48             = 48U,  ///< Frame index 48 for static - dynamic buffer.
    FR_FRAME_INDEX_49             = 49U,  ///< Frame index 49 for static - dynamic buffer.
    FR_FRAME_INDEX_50             = 50U,  ///< Frame index 50 for static - dynamic buffer.
    FR_FRAME_INDEX_51             = 51U,  ///< Frame index 51 for static - dynamic buffer.
    FR_FRAME_INDEX_52             = 52U,  ///< Frame index 52 for static - dynamic buffer.
    FR_FRAME_INDEX_53             = 53U,  ///< Frame index 53 for static - dynamic buffer.
    FR_FRAME_INDEX_54             = 54U,  ///< Frame index 54 for static - dynamic buffer.
    FR_FRAME_INDEX_55             = 55U,  ///< Frame index 55 for static - dynamic buffer.
    FR_FRAME_INDEX_56             = 56U,  ///< Frame index 56 for static - dynamic buffer.
    FR_FRAME_INDEX_57             = 57U,  ///< Frame index 57 for static - dynamic buffer.
    FR_FRAME_INDEX_58             = 58U,  ///< Frame index 58 for static - dynamic buffer.
    FR_FRAME_INDEX_59             = 59U,  ///< Frame index 59 for static - dynamic buffer.
    FR_FRAME_INDEX_60             = 60U,  ///< Frame index 60 for static - dynamic buffer.
    FR_FRAME_INDEX_61             = 61U,  ///< Frame index 61 for static - dynamic buffer.
    FR_FRAME_INDEX_62             = 62U,  ///< Frame index 62 for static - dynamic buffer.
    FR_FRAME_INDEX_63             = 63U,  ///< Frame index 63 for static - dynamic buffer.
    FR_FRAME_INDEX_64             = 64U,  ///< Frame index 64 for static - dynamic buffer.
    FR_FRAME_INDEX_65             = 65U,  ///< Frame index 65 for static - dynamic buffer.
    FR_FRAME_INDEX_66             = 66U,  ///< Frame index 66 for static - dynamic buffer.
    FR_FRAME_INDEX_67             = 67U,  ///< Frame index 67 for static - dynamic buffer.
    FR_FRAME_INDEX_68             = 68U,  ///< Frame index 68 for static - dynamic buffer.
    FR_FRAME_INDEX_69             = 69U,  ///< Frame index 69 for static - dynamic buffer.
    FR_FRAME_INDEX_70             = 70U,  ///< Frame index 70 for static - dynamic buffer.
    FR_FRAME_INDEX_71             = 71U,  ///< Frame index 71 for static - dynamic buffer.
    FR_FRAME_INDEX_72             = 72U,  ///< Frame index 72 for static - dynamic buffer.
    FR_FRAME_INDEX_73             = 73U,  ///< Frame index 73 for static - dynamic buffer.
    FR_FRAME_INDEX_74             = 74U,  ///< Frame index 74 for static - dynamic buffer.
    FR_FRAME_INDEX_75             = 75U,  ///< Frame index 75 for static - dynamic buffer.
    FR_FRAME_INDEX_76             = 76U,  ///< Frame index 76 for static - dynamic buffer.
    FR_FRAME_INDEX_77             = 77U,  ///< Frame index 77 for static - dynamic buffer.
    FR_FRAME_INDEX_78             = 78U,  ///< Frame index 78 for static - dynamic buffer.
    FR_FRAME_INDEX_79             = 79U,  ///< Frame index 79 for static - dynamic buffer.
    FR_FRAME_INDEX_80             = 80U,  ///< Frame index 80 for static - dynamic buffer.
    FR_FRAME_INDEX_81             = 81U,  ///< Frame index 81 for static - dynamic buffer.
    FR_FRAME_INDEX_82             = 82U,  ///< Frame index 82 for static - dynamic buffer.
    FR_FRAME_INDEX_83             = 83U,  ///< Frame index 83 for static - dynamic buffer.
    FR_FRAME_INDEX_84             = 84U,  ///< Frame index 84 for static - dynamic buffer.
    FR_FRAME_INDEX_85             = 85U,  ///< Frame index 85 for static - dynamic buffer.
    FR_FRAME_INDEX_86             = 86U,  ///< Frame index 86 for static - dynamic buffer.
    FR_FRAME_INDEX_87             = 87U,  ///< Frame index 87 for static - dynamic buffer.
    FR_FRAME_INDEX_88             = 88U,  ///< Frame index 88 for static - dynamic buffer.
    FR_FRAME_INDEX_89             = 89U,  ///< Frame index 89 for static - dynamic buffer.
    FR_FRAME_INDEX_90             = 90U,  ///< Frame index 90 for static - dynamic buffer.
    FR_FRAME_INDEX_91             = 91U,  ///< Frame index 91 for static - dynamic buffer.
    FR_FRAME_INDEX_92             = 92U,  ///< Frame index 92 for static - dynamic buffer.
    FR_FRAME_INDEX_93             = 93U,  ///< Frame index 93 for static - dynamic buffer.
    FR_FRAME_INDEX_94             = 94U,  ///< Frame index 94 for static - dynamic buffer.
    FR_FRAME_INDEX_95             = 95U,  ///< Frame index 95 for static - dynamic buffer.
    FR_FRAME_INDEX_96             = 96U,  ///< Frame index 96 for static - dynamic buffer.
    FR_FRAME_INDEX_97             = 97U,  ///< Frame index 97 for static - dynamic buffer.
    FR_FRAME_INDEX_98             = 98U,  ///< Frame index 98 for static - dynamic buffer.
    FR_FRAME_INDEX_99             = 99U,  ///< Frame index 99 for static - dynamic buffer.
    FR_FRAME_INDEX_100            = 100U, ///< Frame index 100 for static - dynamic buffer.
    FR_FRAME_INDEX_101            = 101U, ///< Frame index 101 for static - dynamic buffer.
    FR_FRAME_INDEX_102            = 102U, ///< Frame index 102 for static - dynamic buffer.
    FR_FRAME_INDEX_103            = 103U, ///< Frame index 103 for static - dynamic buffer.
    FR_FRAME_INDEX_104            = 104U, ///< Frame index 104 for static - dynamic buffer.
    FR_FRAME_INDEX_105            = 105U, ///< Frame index 105 for static - dynamic buffer.
    FR_FRAME_INDEX_106            = 106U, ///< Frame index 106 for static - dynamic buffer.
    FR_FRAME_INDEX_107            = 107U, ///< Frame index 107 for static - dynamic buffer.
    FR_FRAME_INDEX_108            = 108U, ///< Frame index 108 for static - dynamic buffer.
    FR_FRAME_INDEX_109            = 109U, ///< Frame index 109 for static - dynamic buffer.
    FR_FRAME_INDEX_110            = 110U, ///< Frame index 110 for static - dynamic buffer.
    FR_FRAME_INDEX_111            = 111U, ///< Frame index 111 for static - dynamic buffer.
    FR_FRAME_INDEX_112            = 112U, ///< Frame index 112 for static - dynamic buffer.
    FR_FRAME_INDEX_113            = 113U, ///< Frame index 113 for static - dynamic buffer.
    FR_FRAME_INDEX_114            = 114U, ///< Frame index 114 for static - dynamic buffer.
    FR_FRAME_INDEX_115            = 115U, ///< Frame index 115 for static - dynamic buffer.
    FR_FRAME_INDEX_116            = 116U, ///< Frame index 116 for static - dynamic buffer.
    FR_FRAME_INDEX_117            = 117U, ///< Frame index 117 for static - dynamic buffer.
    FR_FRAME_INDEX_118            = 118U, ///< Frame index 118 for static - dynamic buffer.
    FR_FRAME_INDEX_119            = 119U, ///< Frame index 119 for static - dynamic buffer.
    FR_FRAME_INDEX_120            = 120U, ///< Frame index 120 for static - dynamic buffer.
    FR_FRAME_INDEX_121            = 121U, ///< Frame index 121 for static - dynamic buffer.
    FR_FRAME_INDEX_122            = 122U, ///< Frame index 122 for static - dynamic buffer.
    FR_FRAME_INDEX_123            = 123U, ///< Frame index 123 for static - dynamic buffer.
    FR_FRAME_INDEX_124            = 124U, ///< Frame index 124 for static - dynamic buffer.
    FR_FRAME_INDEX_125            = 125U, ///< Frame index 125 for static - dynamic buffer.
    FR_FRAME_INDEX_126            = 126U, ///< Frame index 126 for static - dynamic buffer.
    FR_FRAME_INDEX_127            = 127U, ///< Frame index 127 for static - dynamic buffer.
    FR_FRAME_INDEX_FIFO           = 128U, ///< Frame index for FIFO buffer.
    FR_FRAME_INDEX_TX_QUEUE_TABLE = 129U, ///< Frame index for static - dynamic buffer use tx queue table.
} fr_frame_index_t;

/** FLEXRAY Type of Stop Watch Timer */
typedef enum e_fr_type_stpwt
{
    FR_TYPE_STPWT_HARDWARE = 1U,       ///< Hardware Stop Watch Timer
    FR_TYPE_STPWT_SOFTWARE = 8U,       ///< Software Stop Watch Timer
} fr_type_stpwt_t;

/** FLEXRAY Interrupt source of Stop Watch Timer */
typedef enum e_fr_interrupt_trig
{
    FR_INTERRUPT_TRIG_EXTERNAL = 1U,   ///< External Pin Trigger
    FR_INTERRUPT_TRIG_0        = 2U,   ///< FlexRay 0 Interrupt Trigger
    FR_INTERRUPT_TRIG_1        = 4U,   ///< FlexRay 1 Interrupt Trigger
} fr_interrupt_trig_t;

/** FLEXRAY Edge trigger of Stop Watch Timer */
typedef enum e_fr_edge_trig
{
    FR_EDGE_TRIG_FALLING = 0U,         ///< Falling edge
    FR_EDGE_TRIG_RISING,               ///< Rising edge
} fr_edge_trig_t;

/** FLEXRAY Mode of Stop Watch Timer */
typedef enum e_fr_mode_stpwt
{
    FR_MODE_STPWT_SINGLE_SHOT = 0U,    ///< Single-shot mode
    FR_MODE_STPWT_CONTINUOUS,          ///< Continuous mode
} fr_mode_stpwt_t;

/** FLEXRAY POC Status */
typedef struct st_fr_poc_status
{
    uint32_t           state;            ///< Current POC state
    fr_wakeup_status_t wakeup_status;    ///< Wakeup status
    fr_errormode_t     error_mode;       ///< Error mode
    fr_slotmode_t      slot_mode;        ///< Slot mode
    bool               chi_halt_request; ///< Halt request flag
    bool               coldstart_noise;  ///< Coldstart noise detected
    bool               freeze;           ///< Freeze flag
} fr_poc_status_t;

/** FLEXRAY frame information for write/read */
typedef struct st_fr_infor
{
    uint32_t            data[FR_PAYLOAD_LENGTH]; ///< Payload buffer
    fr_channel_filter_t channel;                 ///< Channel selection for the frame
    uint16_t            frame_id;                ///< Frame identifier
    uint16_t            header_crc;              ///< Frame header CRC
    uint8_t             cycle_code;              ///< Cycle code
    uint8_t             payload_length;          ///< Payload length in double bytes
    bool                user_transfer;           ///< Enable user-level transfer
    bool                load_header;             ///< Enable header reconfiguration (TX only)
    bool                ppit;                    ///< Payload preamble indicator (TX only)
} fr_infor_t;

/** FLEXRAY Absolute Timer Configuration */
typedef struct st_fr_abs_timer_cfg
{
    fr_abs_timer_t  timer;             ///< Selected absolute timer
    fr_timer_mode_t mode;              ///< Timer operating mode
    uint16_t        macro_offset;      ///< Macrotick offset from cycle start
    uint8_t         cycle_code;        ///< Cycle code filter
    bool            use_timer_isr;     ///< Enable FlexRay timer interrupt
} fr_abs_timer_cfg_t;

/** FLEXRAY Relative Timer Configuration */
typedef struct st_fr_rel_timer_cfg
{
    fr_timer_mode_t mode;              ///< Timer operating mode
    uint16_t        macro_count;       ///< Macrotick Count
    bool            use_timer_isr;     ///< Enable FlexRay timer interrupt
} fr_rel_timer_cfg_t;

/** FLEXRAY callback parameter definition */
typedef struct st_fr_callback_args
{
    uint32_t     unit;                 ///< Device unit number
    uint32_t     status;               ///< Status code
    uint32_t     error;                ///< Error code
    void const * p_context;            ///< Pointer to user-provided context
} fr_callback_args_t;

/** FLEXRAY Stop Watch Timer Configuration */
typedef struct st_fr_stop_watch_timer_cfg
{
    fr_type_stpwt_t type;              ///< Type of Stop Watch Timer
    fr_edge_trig_t  edge;              ///< Edge trigger (Only Type Hardware)
    fr_mode_stpwt_t mode;              ///< Mode Operation (Only Type Hardware)
    uint8_t         interrupt;         ///< Interrupt source trigger (Only Type Hardware)
} fr_stop_watch_timer_cfg_t;

/** FLEXRAY Stop Watch Timer Status */
typedef struct st_fr_stop_watch_timer_sts
{
    uint16_t macro_tick;               ///< Macrotick Value is Captured
    uint16_t slot_counter_a;           ///< Slot Counter Value Channel A is Captured
    uint16_t slot_counter_b;           ///< Slot Counter Value Channel B is Captured
    uint8_t  cycle_counter;            ///< Cycle Counter Value is Captured
} fr_stop_watch_timer_sts_t;

/** FLEXRAY configuration block */
typedef struct st_fr_cfg
{
    /* FLEXRAY generic configuration */
    uint32_t  unit;                            ///< FLEXRAY unit
    fr_node_t node_type;                       ///< FLEXRAY Type of node

    /* Configuration for FLEXRAY Event processing */
    void (* p_callback)(fr_callback_args_t *); ///< Pointer to callback
    void const * p_context;                    ///< Pointer to context to be passed into callback function

    /* Pointer to FLEXRAY peripheral specific configuration */
    void const * p_extend;                     ///< FLEXRAY hardware dependent configuration

    uint8_t   line_0_ipl;                      ///< Line 0 interrupt priority
    uint8_t   line_1_ipl;                      ///< Line 1 interrupt priority
    uint8_t   timer_0_ipl;                     ///< Timer 0 interrupt priority
    uint8_t   timer_1_ipl;                     ///< Timer 1 interrupt priority
    uint8_t   timer_2_ipl;                     ///< Timer 2 interrupt priority
    uint8_t   fifo_data_available_ipl;         ///< FIFO data available interrupt priority
    uint8_t   fifo_trans_warning_ipl;          ///< FIFO transfer warning interrupt priority
    uint8_t   out_trans_warning_ipl;           ///< Output transfer warning interrupt priority
    uint8_t   out_trans_done_ipl;              ///< Output transfer done  interrupt priority
    uint8_t   input_queue_full_ipl;            ///< Input queue full interrupt priority
    uint8_t   input_queue_empty_ipl;           ///< Input queue empty interrupt priority
    IRQn_Type line_0_irq;                      ///< Line 0 interrupt
    IRQn_Type line_1_irq;                      ///< Line 1 interrupt
    IRQn_Type timer_0_irq;                     ///< Timer 0 interrupt
    IRQn_Type timer_1_irq;                     ///< Timer 1 interrupt
    IRQn_Type timer_2_irq;                     ///< Timer 2 interrupt
    IRQn_Type fifo_data_available_irq;         ///< FIFO data available interrupt
    IRQn_Type fifo_trans_warning_irq;          ///< FIFO transfer warning interrupt
    IRQn_Type out_trans_warning_irq;           ///< Output transfer warning interrupt
    IRQn_Type out_trans_done_irq;              ///< Output transfer done  interrupt
    IRQn_Type input_queue_full_irq;            ///< Input queue full interrupt
    IRQn_Type input_queue_empty_irq;           ///< Input queue empty interrupt
} fr_cfg_t;

/** FLEXRAY control block.  Allocate an instance specific control block to pass into the FR API calls */
typedef void fr_ctrl_t;

/** Interface definition for FLEXRAY */
typedef struct st_fr_api
{
    /** Open the FLEXRAY device.
     *
     * @param[in] p_ctrl                Pointer to control block. Must be declared by user.
     * @param[in] p_cfg                 Pointer to configuration structure.
     */
    fsp_err_t (* open)(fr_ctrl_t * const p_ctrl, fr_cfg_t const * const p_cfg);

    /** Gets the POC status for FLEXRAY device.
     *
     * @param[in]   p_ctrl              Pointer to the FLEXRAY control block.
     * @param[out]  p_poc_status        Pointer to the status of POCs.
     */
    fsp_err_t (* pocsStatusGet)(fr_ctrl_t * const p_ctrl, fr_poc_status_t * p_poc_status);

    /** Send WUP for FLEXRAY device.
     *
     * @param[in] p_ctrl                Pointer to the FLEXRAY control block.
     */
    fsp_err_t (* wupSend)(fr_ctrl_t * const p_ctrl, fr_wakeup_channel_t wakeup_channel);

    /** Start communication function for FLEXRAY device.
     *
     * @param[in] p_ctrl                Pointer to the FLEXRAY control block.
     */
    fsp_err_t (* communicationStart)(fr_ctrl_t * const p_ctrl);

    /** Wait communication active function for FLEXRAY device.
     *
     * @param[in] p_ctrl                Pointer to the FLEXRAY control block.
     */
    fsp_err_t (* communicationActiveWait)(fr_ctrl_t * const p_ctrl);

    /** Write function for FLEXRAY device.
     *
     * @param[in]       p_ctrl          Pointer to the FLEXRAY control block.
     * @param[in]       frame_index     Index of frame configuration to transmit information.
     * @param[in, out]  p_info          Pointer to the information frame transmitted.
     */
    fsp_err_t (* write)(fr_ctrl_t * const p_api_ctrl, fr_frame_index_t frame_index, fr_infor_t * p_info);

    /** Check transmission function for FLEXRAY device.
     *
     * @param[in]   p_ctrl              Pointer to the FLEXRAY control block.
     * @param[in]   frame_index         Index of frame configuration to check status transmission.
     */
    fsp_err_t (* transmissionCheck)(fr_ctrl_t * const p_ctrl, fr_frame_index_t frame_index);

    /** Cancel transmission function for FLEXRAY device.
     *
     * @param[in]   p_ctrl              Pointer to the FLEXRAY control block.
     * @param[in]   frame_index         Index of frame configuration to cancel transmit.
     */
    fsp_err_t (* transmissionCancel)(fr_ctrl_t * const p_ctrl, fr_frame_index_t frame_index);

    /** Read function for FLEXRAY device.
     *
     * @param[in]       p_ctrl          Pointer to the FLEXRAY control block.
     * @param[in]       frame_index     Index of frame configuration to read information.
     * @param[in, out]  p_info          Pointer to the information frame received.
     */
    fsp_err_t (* read)(fr_ctrl_t * const p_api_ctrl, fr_frame_index_t frame_index, fr_infor_t * p_info);

    /** Start timer absolute function for FLEXRAY device.
     *
     * @param[in]   p_ctrl              Pointer to the FLEXRAY control block.
     * @param[in]   p_timer_cfg         Pointer to timer absolute configure.
     */
    fsp_err_t (* timerAbsoluteStart)(fr_ctrl_t * const p_ctrl, fr_abs_timer_cfg_t * p_timer_cfg);

    /** Stop timer absolute function for FLEXRAY device.
     *
     * @param[in]   p_ctrl              Pointer to the FLEXRAY control block.
     * @param[in]   p_timer_cfg         Pointer to timer absolute configure.
     */
    fsp_err_t (* timerAbsoluteStop)(fr_ctrl_t * const p_ctrl, fr_abs_timer_cfg_t * p_timer_cfg);

    /** Start timer relative function for FLEXRAY device.
     *
     * @param[in]   p_ctrl              Pointer to the FLEXRAY control block.
     * @param[in]   p_timer_cfg         Pointer to timer relative configure.
     */
    fsp_err_t (* timerRelativeStart)(fr_ctrl_t * const p_ctrl, fr_rel_timer_cfg_t * p_timer_cfg);

    /** Stop timer relative function for FLEXRAY device.
     *
     * @param[in]   p_ctrl              Pointer to the FLEXRAY control block.
     */
    fsp_err_t (* timerRelativeStop)(fr_ctrl_t * const p_ctrl);

    /** Start timer stop watch function for FLEXRAY device.
     *
     * @param[in]   p_ctrl              Pointer to the FLEXRAY control block.
     * @param[in]   p_timer_cfg         Pointer to timer stop watch configure.
     */
    fsp_err_t (* timerStopWatchStart)(fr_ctrl_t * const p_ctrl, fr_stop_watch_timer_cfg_t * p_timer_cfg);

    /** Get status of timer stop watch function for FLEXRAY device.
     *
     * @param[in]   p_ctrl              Pointer to the FLEXRAY control block.
     * @param[out]  p_timer_cfg         Pointer to timer stop watch status.
     */
    fsp_err_t (* timerStopWatchStatusGet)(fr_ctrl_t * const p_ctrl, fr_stop_watch_timer_sts_t * p_timer_cfg);

    /** Stop timer stop watch function for FLEXRAY device.
     *
     * @param[in]   p_ctrl              Pointer to the FLEXRAY control block.
     */
    fsp_err_t (* timerStopWatchStop)(fr_ctrl_t * const p_ctrl);

    /** Get global time function for FLEXRAY device.
     *
     * @param[in]   p_ctrl              Pointer to the FLEXRAY control block.
     * @param[out]  p_cycle             Pointer to store the current cycle counter value.
     * @param[out]  p_macro_tick        Pointer to store the current macrotick value within the cycle.
     */
    fsp_err_t (* globalTimeGet)(fr_ctrl_t * const p_ctrl, uint8_t * p_cycle, uint16_t * p_macro_tick);

    /** Halt input queue table function for FLEXRAY device.
     *
     * @param[in]   p_ctrl              Pointer to the FLEXRAY control block.
     * @param[in]   frame_index         Index of frame configuration to halt in input queue table.
     */
    fsp_err_t (* inputQueueTableHalt)(fr_ctrl_t * const p_ctrl, fr_frame_index_t frame_index);

    /** Get network management vector data.
     *
     * @param[in]   p_ctrl              Pointer to the FLEXRAY control block.
     * @param[out]  p_nm_vector         Pointer to array stored data.
     */
    fsp_err_t (* nmVectorGet)(fr_ctrl_t * const p_ctrl, uint8_t * p_nm_vector);

    /** Re-Config specified Message Buffer in Message RAM.
     *
     * @param[in]   p_ctrl              Pointer to the FLEXRAY control block.
     * @param[in]   frame_index         Index of frame configuration to reconfiguration.
     * @param[in]   frame_id            Frame identifier.
     * @param[in]   channel             Channel selection for the frame.
     * @param[in]   cycle_code          Cycle code filter for the frame.
     * @param[in]   payload_length      Payload Length (double bytes) for the frame.
     */
    fsp_err_t (* messageBufferReConfig)(fr_ctrl_t * const p_ctrl, fr_frame_index_t frame_index, uint16_t frame_id,
                                        fr_channel_filter_t channel, uint8_t cycle_code, uint8_t payload_length);

    /** Specify callback function and optional context pointer and working memory pointer.
     *
     * @param[in]   p_ctrl              Control block set in @ref fr_api_t::open call.
     * @param[in]   p_callback          Callback function
     * @param[in]   p_context           Pointer to send to callback function
     * @param[in]   p_callback_memory   Pointer to volatile memory where callback structure can be allocated.
     *                                  Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(fr_ctrl_t * const p_ctrl, void (* p_callback)(fr_callback_args_t *),
                              void const * const p_context, fr_callback_args_t * const p_callback_memory);

    /** Close the FLEXRAY device.
     *
     * @param[in] p_ctrl    Pointer to the FLEXRAY control block.
     */
    fsp_err_t (* close)(fr_ctrl_t * const p_ctrl);
} fr_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_fr_instance
{
    fr_ctrl_t      * p_ctrl;           ///< Pointer to the control structure for this instance
    fr_cfg_t const * p_cfg;            ///< Pointer to the configuration structure for this instance
    fr_api_t const * p_api;            ///< Pointer to the API structure for this instance
} fr_instance_t;

/*******************************************************************************************************************//**
 * @} (end addtogroup FR_API)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_FR_API_H */
