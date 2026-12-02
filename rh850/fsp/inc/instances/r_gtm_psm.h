/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_PSM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */
#ifndef R_GTM_PSM_H
#define R_GTM_PSM_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_gtm_psm_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define ARU_SAFE_ADDRESS           (0x000001FEU) /* PRQA S 1534 # Advisory R-2.5 */ /* ARU address that is safe for reads and writes, used for initialization of F2A ARU FIFOs. */
#define ARU_WRITE_ADDRESS          (0x001U)      /* PRQA S 1534 # Advisory R-2.5 */ /* ARU address used for writes in test code. */
#define GTM_PSM_ISR_MAX_ENTRIES    (3U)          /* PRQA S 1534 # Advisory R-2.5 */ /* up to 3 instances. */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

typedef volatile R_GTM0_FIFO_CLS_Type    gtm_fifo_cls_reg_t;
typedef volatile R_GTM0_FIFO_CLS_CH_Type gtm_fifo_cls_ch_reg_t;
typedef volatile R_GTM0_AFD_CLS_Type     gtm_afd_cls_reg_t;
typedef volatile R_GTM0_F2A_CLS_Type     gtm_f2a_cls_reg_t;

/** List for modes of FIFO operation. */
typedef enum e_gtm_psm_fifo_channel_mode                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_PSM_FIFO_CHANNEL_NORMAL_MODE      = 0,                            ///< Normal mode of operation */
    GTM_PSM_FIFO_CHANNEL_RING_BUFFER_MODE = 1                             ///< Ring Buffer Mode */
} gtm_psm_fifo_channel_mode_t;

/* GTM PSM interrupt mode */
typedef enum e_gtm_psm_interrupt_mode                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_PSM_INTERRUPT_LEVEL_MODE               = 0U,                      ///< Level mode
    GTM_PSM_INTERRUPT_PULSE_MODE               = 1U,                      ///< Pulse mode
    GTM_PSM_INTERRUPT_PULSE_NOTIFY_MODE        = 2U,                      ///< Pulse notify mode
    GTM_PSM_INTERRUPT_SINGLE_PULSE_NOTIFY_MODE = 3U,                      ///< Single pulse notify mode
} gtm_psm_interrupt_mode_t;

/** GTM PSM interrupt type */
typedef enum e_gtm_psm_intr_type                                          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_FIFO_IRQ_INT_FIFO_EMPTY = 0U,                                     ///< FIFO EMPTY interrupt
    GTM_FIFO_IRQ_INT_FIFO_FULL  = 1U,                                     ///< FIFO FULL interrupt
    GTM_FIFO_IRQ_INT_FIFO_LWM   = 2U,                                     ///< FIFO LOW WATERMARK interrupt
    GTM_FIFO_IRQ_INT_FIFO_UWM   = 3U,                                     ///< FIFO HIGH WATERMARK interrupt
} gtm_psm_intr_type_t;                                                    /* PRQA S 1535 # Advisory R-2.3 */

/** list of the DMA direction in hysteresis modes. */
typedef enum e_gtm_psm_fifo_channel_dma_hyst_dir                          /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_PSM_FIFO_CHANNEL_DMAHYSTDIR_READ  = 0,                            ///< DMA direction read in hysteresis mode */
    GTM_PSM_FIFO_CHANNEL_DMAHYSTDIR_WRITE = 1                             ///< DMA direction write in hysteresis mode */
} gtm_psm_fifo_channel_dma_hyst_dir_t;

/** list of the DMA enable in hysteresis modes. */
typedef enum e_gtm_psm_fifo_channel_dma_hyst_enable                       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_PSM_FIFO_CHANNEL_DMAHYSTENABLE_DISABLE = 0,                       ///< DMA hysteresis is disabled */
    GTM_PSM_FIFO_CHANNEL_DMAHYSTENABLE_ENABLE  = 1                        ///< DMA hysteresis is enabled */
} gtm_psm_fifo_channel_dma_hyst_enable_t;

/** listing the transfer direction of the F2a Streams. */
typedef enum e_gtm_psm_f2a_transfer_direction                             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_PSM_F2A_TRANSFER_DIRECTION_ARU_TO_FIFO = 0,                       ///< ARU to FIFO transfer */
    GTM_PSM_F2A_TRANSFER_DIRECTION_FIFO_TO_ARU = 1                        ///< FIFO to ARU transfer */
} gtm_psm_f2a_transfer_direction_t;

/** listing the Transfer Mode of the F2A. */
typedef enum e_gtm_psm_f2a_transfer_mode                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_PSM_F2A_TRANSFER_MODE_TRANSFER_LOW_WORD  = 0,                     ///< Transfer ARU bits 23:0 from/to FIFO */
    GTM_PSM_F2A_TRANSFER_MODE_TRANSFER_HIGH_WORD = 1,                     ///< Transfer ARU bits 47:24 from/to FIFO */
    GTM_PSM_F2A_TRANSFER_MODE_TRANSFER_BOTH_WORD = 2                      ///< Transfer Both words from/to FIFO */
} gtm_psm_f2a_transfer_mode_t;

/** listing the Stream control register channel 4. */
typedef enum e_gtm_psm_f2a_stream_control_channel_4                       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_PSM_F2A_STREAM_CONTROL_MAPPED_TO_BUFFER_4 = 1,                    ///< Stream 4 is mapped to buffer 4
    GTM_PSM_F2A_STREAM_CONTROL_MAPPED_TO_BUFFER_0 = 2                     ///< Stream 4 is mapped to buffer 0
} gtm_psm_f2a_stream_control_channel_4_t;

/** listing the Stream control register channel 5. */
typedef enum e_gtm_psm_f2a_stream_control_channel_5                       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_PSM_F2A_STREAM_CONTROL_MAPPED_TO_BUFFER_5 = 1,                    ///< Stream 5 is mapped to buffer 5
    GTM_PSM_F2A_STREAM_CONTROL_MAPPED_TO_BUFFER_1 = 2                     ///< Stream 5 is mapped to buffer 1
} gtm_psm_f2a_stream_control_channel_5_t;

/** listing the Stream control register channel 6. */
typedef enum e_gtm_psm_f2a_stream_control_channel_6                       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_PSM_F2A_STREAM_CONTROL_MAPPED_TO_BUFFER_6 = 1,                    ///< Stream 6 is mapped to buffer 6
    GTM_PSM_F2A_STREAM_CONTROL_MAPPED_TO_BUFFER_2 = 2                     ///< Stream 6 is mapped to buffer 2
} gtm_psm_f2a_stream_control_channel_6_t;

/** listing the Stream control register channel 7. */
typedef enum e_gtm_psm_f2a_stream_control_channel_7                       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_PSM_F2A_STREAM_CONTROL_MAPPED_TO_BUFFER_7 = 1,                    ///< Stream 7 is mapped to buffer 7
    GTM_PSM_F2A_STREAM_CONTROL_MAPPED_TO_BUFFER_3 = 2                     ///< Stream 7 is mapped to buffer 3
} gtm_psm_f2a_stream_control_channel_7_t;

/** listing Fifo Channels. */
typedef enum e_gtm_psm_fifo_channel                                       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_PSM_FIFO_CHANNEL_0,                                               ///< FIFO  Channel 0  */
    GTM_PSM_FIFO_CHANNEL_1,                                               ///< FIFO  Channel 1  */
    GTM_PSM_FIFO_CHANNEL_2,                                               ///< FIFO  Channel 2  */
    GTM_PSM_FIFO_CHANNEL_3,                                               ///< FIFO  Channel 3  */
    GTM_PSM_FIFO_CHANNEL_4,                                               ///< FIFO  Channel 4  */
    GTM_PSM_FIFO_CHANNEL_5,                                               ///< FIFO  Channel 5  */
    GTM_PSM_FIFO_CHANNEL_6,                                               ///< FIFO  Channel 6  */
    GTM_PSM_FIFO_CHANNEL_7                                                ///< FIFO  Channel 7  */
} gtm_psm_fifo_channel_t;                                                 /* PRQA S 1535 # Advisory R-2.3 */

/** Interrupts of the Fifo Channel. */
typedef enum e_gtm_psm_fifo_channel_interrupt                             /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_PSM_FIFO_CHANNEL_INTERRUPT_EMPTY    = 0,                          ///< Empty Fifo Channel */
    GTM_PSM_FIFO_CHANNEL_INTERRUPT_FULL     = 1,                          ///< Full fifo channel */
    GTM_PSM_FIFO_CHANNEL_INTERRUPT_LOWER_WM = 2,                          ///< Lower watermark reached */
    GTM_PSM_FIFO_CHANNEL_INTERRUPT_UPPER_wm = 3                           ///< Upper watermark reached, */
} gtm_psm_fifo_channel_interrupt_t;                                       /* PRQA S 1535 # Advisory R-2.3 */

/** listing the Fifo Channel Status. */
typedef enum e_gtm_psm_fifo_channel_status                                /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_PSM_FIFO_CHANNEL_STATUS_EMPTY    = 0,                             ///< Empty */
    GTM_PSM_FIFO_CHANNEL_STATUS_FULL     = 1,                             ///< Full */
    GTM_PSM_FIFO_CHANNEL_STATUS_LOWER_WM = 2,                             ///< Lower Watermark reached */
    GTM_PSM_FIFO_CHANNEL_STATUS_UPPER_WM = 3,                             ///< Upper Watermark reached */
    GTM_PSM_FIFO_CHANNEL_STATUS_NORMAL   = 4                              ///< Normal running status */
} gtm_psm_fifo_channel_status_t;                                          /* PRQA S 1535 # Advisory R-2.3 */

/** Disable/Enable update shadow channel. */
typedef enum e_gtm_f2a_stream_activation                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_F2A_STREAM_ACTIVATION_DISABLE = 1U,                               ///< Disable Stream activation.
    GTM_F2A_STREAM_ACTIVATION_ENABLE  = 2U,                               ///< Enable Stream activation.
} gtm_f2a_stream_activation_t;

/** Set priority for access RAM */
typedef enum e_gtm_fifo_ram_access_priority                               /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_FIFO_FIFO_POST_HIGHER = 0,                                        ///< FIFO ports have higher access priority than AEI-IF
    GTM_FIFO_AEI_IF_HIGHER    = 1,                                        ///< AEI-IF has higher access priority than FIFO ports
} gtm_fifo_ram_access_priority_t;

/** Fifo flush control setting*/
typedef enum e_gtm_fifo_flush_control                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_FIFO_FLUSH_NORMAL_OPERATION = 0U,                                 ///< Normal operation
    GTM_FIFO_EXECUTE_FIFO_FLUSH     = 1U                                  ///< Enable FIFO flush
} gtm_fifo_flush_control_t;

/**  RAM write unlock setting */
typedef enum e_gtm_ram_write_unlock                                       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_RAM_WRITE_UNLOCK_DISABLE = 0U,                                    ///< Direct RAM write access disabled
    GTM_RAM_WRITE_UNLOCK_ENABLE  = 1U                                     ///< Direct RAM write access enabled
} gtm_ram_write_unlock_t;

/** GTM_FIFO Interrupt Control */
typedef enum e_gtm_fifo_interrupt_control                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_FIFO_INTERRUPT_CONTROL_DISABLE = 0U,                              ///< Interrupt is disabled
    GTM_FIFO_INTERRUPT_CONTROL_ENABLE  = 1U,                              ///< Interrupt is enabled
} gtm_fifo_interrupt_control_t;

/** GTM PSM Unit */
typedef enum e_gtm_psm_unit                                               /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_PSM_UNIT_0 = 0,                                                   ///< GTM_PSM Unit 0
    GTM_PSM_UNIT_1 = 1,                                                   ///< GTM_PSM Unit 1
    GTM_PSM_UNIT_2 = 2,                                                   ///< GTM_PSM Unit 2
} gtm_psm_unit_t;

/** List of FIFO channel IRQ modes. */
typedef enum e_gtm_fifo_channel_irq_mode                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_FIFO_CHANNEL_LEVEL_MODE        = 0,                               ///< Level mode
    GTM_FIFO_CHANNEL_PULSE_MODE        = 1,                               ///< Pulse mode
    GTM_FIFO_CHANNEL_PULSE_NOTIFY_MODE = 2,                               ///< Pulse notify mode
    GTM_FIFO_CHANNEL_SINGLE_PULSE_MODE = 3                                ///< Single pulse mode
} gtm_fifo_channel_irq_mode_t;                                            /* PRQA S 1535 # Advisory R-2.3 */

/** GTM PSM Status check list */
typedef struct st_gtm_psm_status_check                                    /* PRQA S 3630, 1536 # Advisory D-4.8, Advisory R-2.4 */
{
    uint32_t fifo_empty_flag;                                             ///< Flag indicating if FIFO is empty
    uint32_t fifo_full_flag;                                              ///< Flag indicating if FIFO is full
    uint32_t fifo_lwm_flag;                                               ///< Flag indicating if FIFO has reached low watermark
    uint32_t fifo_uwm_flag;                                               ///< Flag indicating if FIFO has reached high watermark
} gtm_psm_status_check_t;

/** Configuration structure for F2A channel 0. */
typedef struct st_gtm_f2a_channel_0_cfg                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t aru_addr_fifo;                                               ///< Source address for the F2A transfer
    gtm_psm_f2a_transfer_direction_t transfer_direction;                  ///< Transfer direction of the F2A stream
    gtm_psm_f2a_transfer_mode_t      transfer_mode;                       ///< Transfer mode of the F2A stream
    gtm_f2a_stream_activation_t      stream_activation;                   ///< Whether or not to update the shadow channel after a transfer completes
} gtm_f2a_channel_0_cfg_t;

/** Configuration structure for F2A channel 1. */
typedef struct st_gtm_f2a_channel_1_cfg                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t aru_addr_fifo;                                               ///< Source address for the F2A transfer
    gtm_psm_f2a_transfer_direction_t transfer_direction;                  ///< Transfer direction of the F2A stream
    gtm_psm_f2a_transfer_mode_t      transfer_mode;                       ///< Transfer mode of the F2A stream
    gtm_f2a_stream_activation_t      stream_activation;                   ///< Whether or not to update the shadow channel after a transfer completes
} gtm_f2a_channel_1_cfg_t;

/** Configuration structure for F2A channel 2. */
typedef struct st_gtm_f2a_channel_2_cfg                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t aru_addr_fifo;                                               ///< Source address for the F2A transfer
    gtm_psm_f2a_transfer_direction_t transfer_direction;                  ///< Transfer direction of the F2A stream
    gtm_psm_f2a_transfer_mode_t      transfer_mode;                       ///< Transfer mode of the F2A stream
    gtm_f2a_stream_activation_t      stream_activation;                   ///< Whether or not to update the shadow channel after a transfer completes
} gtm_f2a_channel_2_cfg_t;

/** Configuration structure for F2A channel 3. */
typedef struct st_gtm_f2a_channel_3_cfg                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t aru_addr_fifo;                                               ///< Source address for the F2A transfer
    gtm_psm_f2a_transfer_direction_t transfer_direction;                  ///< Transfer direction of the F2A stream
    gtm_psm_f2a_transfer_mode_t      transfer_mode;                       ///< Transfer mode of the F2A stream
    gtm_f2a_stream_activation_t      stream_activation;                   ///< Whether or not to update the shadow channel after a transfer completes
} gtm_f2a_channel_3_cfg_t;

/** Configuration structure for F2A channel 4. */
typedef struct st_gtm_f2a_channel_4_cfg                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t aru_addr_fifo;                                               ///< Source address for the F2A transfer
    gtm_psm_f2a_transfer_direction_t       transfer_direction;            ///< Transfer direction of the F2A stream
    gtm_psm_f2a_transfer_mode_t            transfer_mode;                 ///< Transfer mode of the F2A stream
    gtm_f2a_stream_activation_t            stream_activation;             ///< Whether or not to update the shadow channel after a transfer completes
    gtm_psm_f2a_stream_control_channel_4_t stream_control;                ///< Whether or not to update the shadow channel after a transfer completes
} gtm_f2a_channel_4_cfg_t;

/** Configuration structure for F2A channel 5. */
typedef struct st_gtm_f2a_channel_5_cfg                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t aru_addr_fifo;                                               ///< Source address for the F2A transfer
    gtm_psm_f2a_transfer_direction_t       transfer_direction;            ///< Transfer direction of the F2A stream
    gtm_psm_f2a_transfer_mode_t            transfer_mode;                 ///< Transfer mode of the F2A stream
    gtm_f2a_stream_activation_t            stream_activation;             ///< Whether or not to update the shadow channel after a transfer completes
    gtm_psm_f2a_stream_control_channel_5_t stream_control;                ///< Whether or not to update the shadow channel after a transfer completes
} gtm_f2a_channel_5_cfg_t;

/** Configuration structure for F2A channel 6. */
typedef struct st_gtm_f2a_channel_6_cfg                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t aru_addr_fifo;                                               ///< Source address for the F2A transfer
    gtm_psm_f2a_transfer_direction_t       transfer_direction;            ///< Transfer direction of the F2A stream
    gtm_psm_f2a_transfer_mode_t            transfer_mode;                 ///< Transfer mode of the F2A stream
    gtm_f2a_stream_activation_t            stream_activation;             ///< Whether or not to update the shadow channel after a transfer completes
    gtm_psm_f2a_stream_control_channel_6_t stream_control;                ///< Whether or not to update the shadow channel after a transfer completes
} gtm_f2a_channel_6_cfg_t;

/** Configuration structure for GTM_F2A channel 7. */
typedef struct st_gtm_f2a_channel_7_cfg                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t aru_addr_fifo;                                               ///< Source address for the GTM_F2A transfer
    gtm_psm_f2a_transfer_direction_t       transfer_direction;            ///< Transfer direction of the GTM_F2A stream
    gtm_psm_f2a_transfer_mode_t            transfer_mode;                 ///< Transfer mode of the GTM_F2A stream
    gtm_f2a_stream_activation_t            stream_activation;             ///< Whether or not to update the shadow channel after a transfer completes
    gtm_psm_f2a_stream_control_channel_7_t stream_control;                ///< Whether or not to update the shadow channel after a transfer completes
} gtm_f2a_channel_7_cfg_t;

/** Configuration structure for GTM_AFD channel 0-7. */
typedef struct st_gtm_afd_channel_cfg                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t afd_data_buffer_channel_0;                                   ///< Data buffer for GTM_AFD transfer
    uint32_t afd_data_buffer_channel_1;                                   ///< Data buffer for GTM_AFD transfer
    uint32_t afd_data_buffer_channel_2;                                   ///< Data buffer for GTM_AFD transfer
    uint32_t afd_data_buffer_channel_3;                                   ///< Data buffer for GTM_AFD transfer
    uint32_t afd_data_buffer_channel_4;                                   ///< Data buffer for GTM_AFD transfer
    uint32_t afd_data_buffer_channel_5;                                   ///< Data buffer for GTM_AFD transfer
    uint32_t afd_data_buffer_channel_6;                                   ///< Data buffer for GTM_AFD transfer
    uint32_t afd_data_buffer_channel_7;                                   ///< Data buffer for GTM_AFD transfer
} gtm_afd_channel_cfg_t;

/** Configuration structure for GTM_FIFO channel 0. */
typedef struct st_gtm_fifo_channel_0_cfg                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t fifo_data_buffer_channel_0;                                  ///< Data buffer for GTM_FIFO transfer

    gtm_psm_fifo_channel_mode_t    fifo_ring_buffer_mode;                 ///< Whether the channel operates in normal mode or ring buffer mode
    gtm_fifo_ram_access_priority_t fifo_ram_access_priority;              ///< Whether the FIFO or the AEI-IF has higher access priority to the FIFO RAM
    gtm_fifo_flush_control_t       fifo_flush_control;                    ///< Whether or not to flush the FIFO
    gtm_ram_write_unlock_t         fifo_ram_write_unlock;                 ///< Whether or not to allow

    uint32_t fifo_start_addr;                                             ///< Start address for the FIFO
    uint32_t fifo_end_addr;                                               ///< End address for the FIFO

    uint32_t fifo_upper_watermark;                                        ///< Upper watermark: fill level relative to fifo_start_addr (lower watermark .. fifo_end_addr - fifo_start_addr)
    uint32_t fifo_lower_watermark;                                        ///< Lower watermark: fill level relative to fifo_start_addr (0 .. upper watermark)

    gtm_fifo_interrupt_control_t fifo_empty_interrupt;                    ///< Whether or not to enable the FIFO empty interrupt
    gtm_fifo_interrupt_control_t fifo_full_interrupt;                     ///< Whether or not to enable the FIFO full interrupt
    gtm_fifo_interrupt_control_t fifo_lower_watermark_interrupt;          ///< Whether or not to enable the FIFO lower watermark interrupt
    gtm_fifo_interrupt_control_t fifo_upper_watermark_interrupt;          ///< Whether or not to enable the FIFO upper watermark interrupt

    gtm_fifo_interrupt_control_t fifo_empty_error_interrupt;              ///< Whether or not to enable the FIFO empty error interrupt
    gtm_fifo_interrupt_control_t fifo_full_error_interrupt;               ///< Whether or not to enable the FIFO full error interrupt
    gtm_fifo_interrupt_control_t fifo_lower_watermark_error_interrupt;    ///< Whether or not to enable the FIFO lower watermark error interrupt
    gtm_fifo_interrupt_control_t fifo_upper_watermark_error_interrupt;    ///< Whether or not to enable the FIFO upper watermark error interrupt

    gtm_psm_fifo_channel_dma_hyst_dir_t    fifo_dma_hysteresis_direction; ///< Direction of DMA transfer in hysteresis mode
    gtm_psm_fifo_channel_dma_hyst_enable_t fifo_dma_hysteresis_enable;    ///< Whether or not to enable hysteresis mode for DMA transfers
    gtm_psm_interrupt_mode_t               fifo_irq_mode;                 ///< IRQ mode for the FIFO channel
} gtm_fifo_channel_0_cfg_t;

/** Configuration structure for GTM_FIFO channel 1. */
typedef struct st_gtm_fifo_channel_1_cfg                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t fifo_data_buffer_channel_1;                                  ///< Data buffer for GTM_FIFO transfer

    gtm_psm_fifo_channel_mode_t    fifo_ring_buffer_mode;                 ///< Whether the channel operates in normal mode or ring buffer mode
    gtm_fifo_ram_access_priority_t fifo_ram_access_priority;              ///< Whether the FIFO or the AEI-IF has higher access priority to the FIFO RAM
    gtm_fifo_flush_control_t       fifo_flush_control;                    ///< Whether or not to flush the FIFO
    gtm_ram_write_unlock_t         fifo_ram_write_unlock;                 ///< Whether or not to allow

    uint32_t fifo_start_addr;                                             ///< Start address for the FIFO
    uint32_t fifo_end_addr;                                               ///< End address for the FIFO

    uint32_t fifo_upper_watermark;                                        ///< Upper watermark: fill level relative to fifo_start_addr (lower watermark .. fifo_end_addr - fifo_start_addr)
    uint32_t fifo_lower_watermark;                                        ///< Lower watermark: fill level relative to fifo_start_addr (0 .. upper watermark)

    gtm_fifo_interrupt_control_t fifo_empty_interrupt;                    ///< Whether or not to enable the FIFO empty interrupt
    gtm_fifo_interrupt_control_t fifo_full_interrupt;                     ///< Whether or not to enable the FIFO full interrupt
    gtm_fifo_interrupt_control_t fifo_lower_watermark_interrupt;          ///< Whether or not to enable the FIFO lower watermark interrupt
    gtm_fifo_interrupt_control_t fifo_upper_watermark_interrupt;          ///< Whether or not to enable the FIFO upper watermark interrupt

    gtm_fifo_interrupt_control_t fifo_empty_error_interrupt;              ///< Whether or not to enable the FIFO empty error interrupt
    gtm_fifo_interrupt_control_t fifo_full_error_interrupt;               ///< Whether or not to enable the FIFO full error interrupt
    gtm_fifo_interrupt_control_t fifo_lower_watermark_error_interrupt;    ///< Whether or not to enable the FIFO lower watermark error interrupt
    gtm_fifo_interrupt_control_t fifo_upper_watermark_error_interrupt;    ///< Whether or not to enable the FIFO upper watermark error interrupt

    gtm_psm_fifo_channel_dma_hyst_dir_t    fifo_dma_hysteresis_direction; ///< Direction of DMA transfer in hysteresis mode
    gtm_psm_fifo_channel_dma_hyst_enable_t fifo_dma_hysteresis_enable;    ///< Whether or not to enable hysteresis mode for DMA transfers
    gtm_psm_interrupt_mode_t               fifo_irq_mode;                 ///< IRQ mode for the FIFO channel
} gtm_fifo_channel_1_cfg_t;

/** Configuration structure for GTM_FIFO channel 2. */
typedef struct st_gtm_fifo_channel_2_cfg                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t fifo_data_buffer_channel_2;                                  ///< Data buffer for GTM_FIFO transfer

    gtm_psm_fifo_channel_mode_t    fifo_ring_buffer_mode;                 ///< Whether the channel operates in normal mode or ring buffer mode
    gtm_fifo_ram_access_priority_t fifo_ram_access_priority;              ///< Whether the FIFO or the AEI-IF has higher access priority to the FIFO RAM
    gtm_fifo_flush_control_t       fifo_flush_control;                    ///< Whether or not to flush the FIFO
    gtm_ram_write_unlock_t         fifo_ram_write_unlock;                 ///< Whether or not to allow

    uint32_t fifo_start_addr;                                             ///< Start address for the FIFO
    uint32_t fifo_end_addr;                                               ///< End address for the FIFO

    uint32_t fifo_upper_watermark;                                        ///< Upper watermark: fill level relative to fifo_start_addr (lower watermark .. fifo_end_addr - fifo_start_addr)
    uint32_t fifo_lower_watermark;                                        ///< Lower watermark: fill level relative to fifo_start_addr (0 .. upper watermark)

    gtm_fifo_interrupt_control_t fifo_empty_interrupt;                    ///< Whether or not to enable the FIFO empty interrupt
    gtm_fifo_interrupt_control_t fifo_full_interrupt;                     ///< Whether or not to enable the FIFO full interrupt
    gtm_fifo_interrupt_control_t fifo_lower_watermark_interrupt;          ///< Whether or not to enable the FIFO lower watermark interrupt
    gtm_fifo_interrupt_control_t fifo_upper_watermark_interrupt;          ///< Whether or not to enable the FIFO upper watermark interrupt

    gtm_fifo_interrupt_control_t fifo_empty_error_interrupt;              ///< Whether or not to enable the FIFO empty error interrupt
    gtm_fifo_interrupt_control_t fifo_full_error_interrupt;               ///< Whether or not to enable the FIFO full error interrupt
    gtm_fifo_interrupt_control_t fifo_lower_watermark_error_interrupt;    ///< Whether or not to enable the FIFO lower watermark error interrupt
    gtm_fifo_interrupt_control_t fifo_upper_watermark_error_interrupt;    ///< Whether or not to enable the FIFO upper watermark error interrupt

    gtm_psm_fifo_channel_dma_hyst_dir_t    fifo_dma_hysteresis_direction; ///< Direction of DMA transfer in hysteresis mode
    gtm_psm_fifo_channel_dma_hyst_enable_t fifo_dma_hysteresis_enable;    ///< Whether or not to enable hysteresis mode for DMA transfers
    gtm_psm_interrupt_mode_t               fifo_irq_mode;                 ///< IRQ mode for the FIFO channel
} gtm_fifo_channel_2_cfg_t;

/** Configuration structure for GTM_FIFO channel 3. */
typedef struct st_gtm_fifo_channel_3_cfg                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t fifo_data_buffer_channel_3;                                  ///< Data buffer for GTM_FIFO transfer

    gtm_psm_fifo_channel_mode_t    fifo_ring_buffer_mode;                 ///< Whether the channel operates in normal mode or ring buffer mode
    gtm_fifo_ram_access_priority_t fifo_ram_access_priority;              ///< Whether the FIFO or the AEI-IF has higher access priority to the FIFO RAM
    gtm_fifo_flush_control_t       fifo_flush_control;                    ///< Whether or not to flush the FIFO
    gtm_ram_write_unlock_t         fifo_ram_write_unlock;                 ///< Whether or not to allow

    uint32_t fifo_start_addr;                                             ///< Start address for the FIFO
    uint32_t fifo_end_addr;                                               ///< End address for the FIFO

    uint32_t fifo_upper_watermark;                                        ///< Upper watermark: fill level relative to fifo_start_addr (lower watermark .. fifo_end_addr - fifo_start_addr)
    uint32_t fifo_lower_watermark;                                        ///< Lower watermark: fill level relative to fifo_start_addr (0 .. upper watermark)

    gtm_fifo_interrupt_control_t fifo_empty_interrupt;                    ///< Whether or not to enable the FIFO empty interrupt
    gtm_fifo_interrupt_control_t fifo_full_interrupt;                     ///< Whether or not to enable the FIFO full interrupt
    gtm_fifo_interrupt_control_t fifo_lower_watermark_interrupt;          ///< Whether or not to enable the FIFO lower watermark interrupt
    gtm_fifo_interrupt_control_t fifo_upper_watermark_interrupt;          ///< Whether or not to enable the FIFO upper watermark interrupt

    gtm_fifo_interrupt_control_t fifo_empty_error_interrupt;              ///< Whether or not to enable the FIFO empty error interrupt
    gtm_fifo_interrupt_control_t fifo_full_error_interrupt;               ///< Whether or not to enable the FIFO full error interrupt
    gtm_fifo_interrupt_control_t fifo_lower_watermark_error_interrupt;    ///< Whether or not to enable the FIFO lower watermark error interrupt
    gtm_fifo_interrupt_control_t fifo_upper_watermark_error_interrupt;    ///< Whether or not to enable the FIFO upper watermark error interrupt

    gtm_psm_fifo_channel_dma_hyst_dir_t    fifo_dma_hysteresis_direction; ///< Direction of DMA transfer in hysteresis mode
    gtm_psm_fifo_channel_dma_hyst_enable_t fifo_dma_hysteresis_enable;    ///< Whether or not to enable hysteresis mode for DMA transfers
    gtm_psm_interrupt_mode_t               fifo_irq_mode;                 ///< IRQ mode for the FIFO channel
} gtm_fifo_channel_3_cfg_t;

/** Configuration structure for GTM_FIFO channel 4. */
typedef struct st_gtm_fifo_channel_4_cfg                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t fifo_data_buffer_channel_4;                                  ///< Data buffer for GTM_FIFO transfer

    gtm_psm_fifo_channel_mode_t    fifo_ring_buffer_mode;                 ///< Whether the channel operates in normal mode or ring buffer mode
    gtm_fifo_ram_access_priority_t fifo_ram_access_priority;              ///< Whether the FIFO or the AEI-IF has higher access priority to the FIFO RAM
    gtm_fifo_flush_control_t       fifo_flush_control;                    ///< Whether or not to flush the FIFO
    gtm_ram_write_unlock_t         fifo_ram_write_unlock;                 ///< Whether or not to allow

    uint32_t fifo_start_addr;                                             ///< Start address for the FIFO
    uint32_t fifo_end_addr;                                               ///< End address for the FIFO

    uint32_t fifo_upper_watermark;                                        ///< Upper watermark: fill level relative to fifo_start_addr (lower watermark .. fifo_end_addr - fifo_start_addr)
    uint32_t fifo_lower_watermark;                                        ///< Lower watermark: fill level relative to fifo_start_addr (0 .. upper watermark)

    gtm_fifo_interrupt_control_t fifo_empty_interrupt;                    ///< Whether or not to enable the FIFO empty interrupt
    gtm_fifo_interrupt_control_t fifo_full_interrupt;                     ///< Whether or not to enable the FIFO full interrupt
    gtm_fifo_interrupt_control_t fifo_lower_watermark_interrupt;          ///< Whether or not to enable the FIFO lower watermark interrupt
    gtm_fifo_interrupt_control_t fifo_upper_watermark_interrupt;          ///< Whether or not to enable the FIFO upper watermark interrupt

    gtm_fifo_interrupt_control_t fifo_empty_error_interrupt;              ///< Whether or not to enable the FIFO empty error interrupt
    gtm_fifo_interrupt_control_t fifo_full_error_interrupt;               ///< Whether or not to enable the FIFO full error interrupt
    gtm_fifo_interrupt_control_t fifo_lower_watermark_error_interrupt;    ///< Whether or not to enable the FIFO lower watermark error interrupt
    gtm_fifo_interrupt_control_t fifo_upper_watermark_error_interrupt;    ///< Whether or not to enable the FIFO upper watermark error interrupt

    gtm_psm_fifo_channel_dma_hyst_dir_t    fifo_dma_hysteresis_direction; ///< Direction of DMA transfer in hysteresis mode
    gtm_psm_fifo_channel_dma_hyst_enable_t fifo_dma_hysteresis_enable;    ///< Whether or not to enable hysteresis mode for DMA transfers
    gtm_psm_interrupt_mode_t               fifo_irq_mode;                 ///< IRQ mode for the FIFO channel
} gtm_fifo_channel_4_cfg_t;

/** Configuration structure for GTM_FIFO channel 5. */
typedef struct st_gtm_fifo_channel_5_cfg                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t fifo_data_buffer_channel_5;                                  ///< Data buffer for GTM_FIFO transfer

    gtm_psm_fifo_channel_mode_t    fifo_ring_buffer_mode;                 ///< Whether the channel operates in normal mode or ring buffer mode
    gtm_fifo_ram_access_priority_t fifo_ram_access_priority;              ///< Whether the FIFO or the AEI-IF has higher access priority to the FIFO RAM
    gtm_fifo_flush_control_t       fifo_flush_control;                    ///< Whether or not to flush the FIFO
    gtm_ram_write_unlock_t         fifo_ram_write_unlock;                 ///< Whether or not to allow

    uint32_t fifo_start_addr;                                             ///< Start address for the FIFO
    uint32_t fifo_end_addr;                                               ///< End address for the FIFO

    uint32_t fifo_upper_watermark;                                        ///< Upper watermark: fill level relative to fifo_start_addr (lower watermark .. fifo_end_addr - fifo_start_addr)
    uint32_t fifo_lower_watermark;                                        ///< Lower watermark: fill level relative to fifo_start_addr (0 .. upper watermark)

    gtm_fifo_interrupt_control_t fifo_empty_interrupt;                    ///< Whether or not to enable the FIFO empty interrupt
    gtm_fifo_interrupt_control_t fifo_full_interrupt;                     ///< Whether or not to enable the FIFO full interrupt
    gtm_fifo_interrupt_control_t fifo_lower_watermark_interrupt;          ///< Whether or not to enable the FIFO lower watermark interrupt
    gtm_fifo_interrupt_control_t fifo_upper_watermark_interrupt;          ///< Whether or not to enable the FIFO upper watermark interrupt

    gtm_fifo_interrupt_control_t fifo_empty_error_interrupt;              ///< Whether or not to enable the FIFO empty error interrupt
    gtm_fifo_interrupt_control_t fifo_full_error_interrupt;               ///< Whether or not to enable the FIFO full error interrupt
    gtm_fifo_interrupt_control_t fifo_lower_watermark_error_interrupt;    ///< Whether or not to enable the FIFO lower watermark error interrupt
    gtm_fifo_interrupt_control_t fifo_upper_watermark_error_interrupt;    ///< Whether or not to enable the FIFO upper watermark error interrupt

    gtm_psm_fifo_channel_dma_hyst_dir_t    fifo_dma_hysteresis_direction; ///< Direction of DMA transfer in hysteresis mode
    gtm_psm_fifo_channel_dma_hyst_enable_t fifo_dma_hysteresis_enable;    ///< Whether or not to enable hysteresis mode for DMA transfers
    gtm_psm_interrupt_mode_t               fifo_irq_mode;                 ///< IRQ mode for the FIFO channel
} gtm_fifo_channel_5_cfg_t;

/** Configuration structure for GTM_FIFO channel 6. */
typedef struct st_gtm_fifo_channel_6_cfg                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t fifo_data_buffer_channel_6;                                  ///< Data buffer for GTM_FIFO transfer

    gtm_psm_fifo_channel_mode_t    fifo_ring_buffer_mode;                 ///< Whether the channel operates in normal mode or ring buffer mode
    gtm_fifo_ram_access_priority_t fifo_ram_access_priority;              ///< Whether the FIFO or the AEI-IF has higher access priority to the FIFO RAM
    gtm_fifo_flush_control_t       fifo_flush_control;                    ///< Whether or not to flush the FIFO
    gtm_ram_write_unlock_t         fifo_ram_write_unlock;                 ///< Whether or not to allow

    uint32_t fifo_start_addr;                                             ///< Start address for the FIFO
    uint32_t fifo_end_addr;                                               ///< End address for the FIFO

    uint32_t fifo_upper_watermark;                                        ///< Upper watermark: fill level relative to fifo_start_addr (lower watermark .. fifo_end_addr - fifo_start_addr)
    uint32_t fifo_lower_watermark;                                        ///< Lower watermark: fill level relative to fifo_start_addr (0 .. upper watermark)

    gtm_fifo_interrupt_control_t fifo_empty_interrupt;                    ///< Whether or not to enable the FIFO empty interrupt
    gtm_fifo_interrupt_control_t fifo_full_interrupt;                     ///< Whether or not to enable the FIFO full interrupt
    gtm_fifo_interrupt_control_t fifo_lower_watermark_interrupt;          ///< Whether or not to enable the FIFO lower watermark interrupt
    gtm_fifo_interrupt_control_t fifo_upper_watermark_interrupt;          ///< Whether or not to enable the FIFO upper watermark interrupt

    gtm_fifo_interrupt_control_t fifo_empty_error_interrupt;              ///< Whether or not to enable the FIFO empty error interrupt
    gtm_fifo_interrupt_control_t fifo_full_error_interrupt;               ///< Whether or not to enable the FIFO full error interrupt
    gtm_fifo_interrupt_control_t fifo_lower_watermark_error_interrupt;    ///< Whether or not to enable the FIFO lower watermark error interrupt
    gtm_fifo_interrupt_control_t fifo_upper_watermark_error_interrupt;    ///< Whether or not to enable the FIFO upper watermark error interrupt

    gtm_psm_fifo_channel_dma_hyst_dir_t    fifo_dma_hysteresis_direction; ///< Direction of DMA transfer in hysteresis mode
    gtm_psm_fifo_channel_dma_hyst_enable_t fifo_dma_hysteresis_enable;    ///< Whether or not to enable hysteresis mode for DMA transfers
    gtm_psm_interrupt_mode_t               fifo_irq_mode;                 ///< IRQ mode for the FIFO channel
} gtm_fifo_channel_6_cfg_t;

/** Configuration structure for GTM_FIFO channel 7. */
typedef struct st_gtm_fifo_channel_7_cfg                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t fifo_data_buffer_channel_7;                                  ///< Data buffer for GTM_FIFO transfer

    gtm_psm_fifo_channel_mode_t    fifo_ring_buffer_mode;                 ///< Whether the channel operates in normal mode or ring buffer mode
    gtm_fifo_ram_access_priority_t fifo_ram_access_priority;              ///< Whether the FIFO or the AEI-IF has higher access priority to the FIFO RAM
    gtm_fifo_flush_control_t       fifo_flush_control;                    ///< Whether or not to flush the FIFO
    gtm_ram_write_unlock_t         fifo_ram_write_unlock;                 ///< Whether or not to allow

    uint32_t fifo_start_addr;                                             ///< Start address for the FIFO
    uint32_t fifo_end_addr;                                               ///< End address for the FIFO

    uint32_t fifo_upper_watermark;                                        ///< Upper watermark: fill level relative to fifo_start_addr (lower watermark .. fifo_end_addr - fifo_start_addr)
    uint32_t fifo_lower_watermark;                                        ///< Lower watermark: fill level relative to fifo_start_addr (0 .. upper watermark)

    gtm_fifo_interrupt_control_t fifo_empty_interrupt;                    ///< Whether or not to enable the FIFO empty interrupt
    gtm_fifo_interrupt_control_t fifo_full_interrupt;                     ///< Whether or not to enable the FIFO full interrupt
    gtm_fifo_interrupt_control_t fifo_lower_watermark_interrupt;          ///< Whether or not to enable the FIFO lower watermark interrupt
    gtm_fifo_interrupt_control_t fifo_upper_watermark_interrupt;          ///< Whether or not to enable the FIFO upper watermark interrupt

    gtm_fifo_interrupt_control_t fifo_empty_error_interrupt;              ///< Whether or not to enable the FIFO empty error interrupt
    gtm_fifo_interrupt_control_t fifo_full_error_interrupt;               ///< Whether or not to enable the FIFO full error interrupt
    gtm_fifo_interrupt_control_t fifo_lower_watermark_error_interrupt;    ///< Whether or not to enable the FIFO lower watermark error interrupt
    gtm_fifo_interrupt_control_t fifo_upper_watermark_error_interrupt;    ///< Whether or not to enable the FIFO upper watermark error interrupt

    gtm_psm_fifo_channel_dma_hyst_dir_t    fifo_dma_hysteresis_direction; ///< Direction of DMA transfer in hysteresis mode
    gtm_psm_fifo_channel_dma_hyst_enable_t fifo_dma_hysteresis_enable;    ///< Whether or not to enable hysteresis mode for DMA transfers
    gtm_psm_interrupt_mode_t               fifo_irq_mode;                 ///< IRQ mode for the FIFO channel
} gtm_fifo_channel_7_cfg_t;

/** GTM F2A configuration */
typedef struct st_gtm_f2a                                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_f2a_channel_0_cfg_t f2a_channel_0_cfg;
    gtm_f2a_channel_1_cfg_t f2a_channel_1_cfg;
    gtm_f2a_channel_2_cfg_t f2a_channel_2_cfg;
    gtm_f2a_channel_3_cfg_t f2a_channel_3_cfg;
    gtm_f2a_channel_4_cfg_t f2a_channel_4_cfg;
    gtm_f2a_channel_5_cfg_t f2a_channel_5_cfg;
    gtm_f2a_channel_6_cfg_t f2a_channel_6_cfg;
    gtm_f2a_channel_7_cfg_t f2a_channel_7_cfg;
} gtm_f2a_t;

/** GTM FIFO configuration */
typedef struct st_gtm_fifo             /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_fifo_channel_0_cfg_t fifo_channel_0_cfg;
    gtm_fifo_channel_1_cfg_t fifo_channel_1_cfg;
    gtm_fifo_channel_2_cfg_t fifo_channel_2_cfg;
    gtm_fifo_channel_3_cfg_t fifo_channel_3_cfg;
    gtm_fifo_channel_4_cfg_t fifo_channel_4_cfg;
    gtm_fifo_channel_5_cfg_t fifo_channel_5_cfg;
    gtm_fifo_channel_6_cfg_t fifo_channel_6_cfg;
    gtm_fifo_channel_7_cfg_t fifo_channel_7_cfg;
} gtm_fifo_t;

/** Channel control block. DO NOT INITIALIZE.  Initialization occurs when @ref timer_api_t::open is called. */
typedef struct st_gtm_psm_instance_ctrl                 /* PRQA S 3630, 1536 # Advisory D-4.8, Advisory R-2.4 */
{
    uint32_t                open;                       ///< Whether or not channel is open.
    const timer_cfg_t     * p_cfg;                      ///< Pointer to initial configurations.
    R_GTM0_FIFO_Type      * p_fifo_reg;                 ///< Base register for this channel.
    gtm_afd_cls_reg_t     * p_afd_reg;                  ///< Base register for this channel.
    gtm_f2a_cls_reg_t     * p_f2a_reg;                  ///< Base register for this channel.
    gtm_fifo_cls_reg_t    * p_fifo_unit_cls;            ///< Cached pointer to fifo CLS register block for the configured unit.
    gtm_fifo_cls_ch_reg_t * p_fifo_channel_cls;         ///< Cached pointer to mapped fifo channel register block for the configured channel.
    uint32_t                period;                     ///< Current timer period (counts).
    void (* p_callback)(timer_callback_args_t * p_arg); ///< Pointer to callback.
    timer_callback_args_t * p_callback_memory;          ///< Pointer to pre-allocated callback argument.
    void const            * p_context;                  ///< Pointer to context to be passed into callback function.
} gtm_psm_instance_ctrl_t;

typedef struct st_gtm_psm_extended_cfg                  /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_psm_unit_t        PSM_unit;                     ///< GTM PSM Unit number
    gtm_fifo_t            fifo_cfg;                     ///< GTM FIFO configuration
    gtm_f2a_t             f2a_cfg;                      ///< GTM F2A
    gtm_afd_channel_cfg_t afd_cfg;                      ///< GTM AFD channel configuration
} gtm_psm_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/
extern void * gp_gtm_psm_isr_context[GTM_PSM_ISR_MAX_ENTRIES];

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_timer_on_gtm_psm;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_GTM_PSM_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_GTM_PSM_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_PSM_Close(timer_ctrl_t * const p_ctrl);

fsp_err_t R_GTM_PSM_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_PSM_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_PSM_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_F2A_Enable(timer_ctrl_t * const p_ctrl, uint32_t channel);
fsp_err_t R_GTM_F2A_Disable(timer_ctrl_t * const p_ctrl, uint32_t channel);
fsp_err_t R_GTM_PSM_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_AFD_Write_Data(timer_ctrl_t * const p_ctrl, uint32_t channel, uint32_t data);
fsp_err_t R_GTM_PSM_CommonStatusGet(timer_ctrl_t * const           p_ctrl,
                                    gtm_psm_status_check_t * const status_check,
                                    uint32_t                       channel);
fsp_err_t R_GTM_PSM_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_GTM_PSM_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_GTM_PSM_CallbackSet(timer_ctrl_t * const          p_ctrl,
                                void (                      * p_callback)(timer_callback_args_t * p_args),
                                void * const                  p_context,
                                timer_callback_args_t * const p_callback_memory);
fsp_err_t R_GTM_PSM_Clear(timer_ctrl_t * const p_ctrl, gtm_psm_intr_type_t psm_intr);
fsp_err_t R_GTM_PSM_GeneratePseudoIntr(timer_ctrl_t * const p_ctrl, gtm_psm_intr_type_t intr_source, uint32_t channel);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_GTM_PSM_H */

/*******************************************************************************************************************//**
 * @} (end defgroup GTM_PSM)
 ****************** ****************************************************************************************************/
