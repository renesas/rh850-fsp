/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_CXPI_H
#define R_CXPI_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_cxpi_cfg.h"
#include "r_cxpi_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */

FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup CXPI
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** CXPI Error codes */
typedef enum e_cxpi_error                       /* PRQA S 1536 # Advisory R-2.4 */
{
    CXPI_ERROR_NONE               = 0UL,        ///< No error
    CXPI_ERROR_BIT                = 1UL << 0,   ///< Bit error
    CXPI_ERROR_CRC                = 1UL << 1,   ///< CRC Error
    CXPI_ERROR_PARITY             = 1UL << 2,   ///< Parity Error
    CXPI_ERROR_DATA_LENGTH        = 1UL << 4,   ///< Data Length Error
    CXPI_ERROR_OVERRUN            = 1UL << 6,   ///< Overrun Error
    CXPI_ERROR_FRAMING            = 1UL << 7,   ///< Framing Error
    CXPI_ERROR_STATE              = 1UL << 13,  ///< State Error
    CXPI_ERROR_FATAL              = 1UL << 14,  ///< Fatal Error
    CXPI_ERROR_FAILURE_MANAGEMENT = 1UL << 15,  ///< Failure Management Error
} cxpi_error_t;

/** CXPI Interrupt Mask */
typedef enum e_cxpi_int_mask                    /* PRQA S 1536 # Advisory R-2.4 */
{
    CXPI_INT_MASK_NONE             = 0UL,       ///< No interrupt mask
    CXPI_INT_MASK_PID_TX           = 1UL << 0,  ///< PID transmission completion interrupt mask
    CXPI_INT_MASK_FRAME_TX         = 1UL << 1,  ///< Frame transmission completion interrupt mask
    CXPI_INT_MASK_PTYPE_TX         = 1UL << 3,  ///< PTYPE transmission completion interrupt mask
    CXPI_INT_MASK_REQUEST_TXDATA   = 1UL << 4,  ///< Transmission data setting request interrupt mask
    CXPI_INT_MASK_PID_RX           = 1UL << 8,  ///< PID reception completion interrupt mask
    CXPI_INT_MASK_FRAME_RX         = 1UL << 9,  ///< Frame reception completion interrupt mask
    CXPI_INT_MASK_PTYPE_RX         = 1UL << 11, ///< PTYPE reception completion interrupt mask
    CXPI_INT_MASK_REQUEST_RXDATA   = 1UL << 12, ///< Received data save request interrupt mask
    CXPI_INT_MASK_PTYPE_VALID      = 1UL << 13, ///< PTYPE valid period completion interrupt mask
    CXPI_INT_MASK_SLEEP_TRANSITION = 1UL << 14, ///< Sleep transition completion interrupt mask
    CXPI_INT_MASK_ERROR_DETECT     = 1UL << 15, ///< Error detection interrupt mask
} cxpi_int_mask_t;                              /* PRQA S 1535 # Advisory R-2.3*/

/** CXPI Automatic Response  */
typedef enum e_cxpi_auto_res                    /* PRQA S 1536 # Advisory R-2.4 */
{
    CXPI_AUTO_RES_DISABLE = 0U,                 ///< Disables automatic response
    CXPI_AUTO_RES_ENABLE  = 1U,                 ///< Enables automatic response
} cxpi_auto_res_t;

/** CXPI Select Retransmission setting  */
typedef enum e_cxpi_retransmission              /* PRQA S 1536 # Advisory R-2.4 */
{
    CXPI_RETRANSMISSION_DISABLE   = 0U,         ///< No Retransmission
    CXPI_RETRANSMISSION_SETTING_1 = 1U,         ///< Use Retransmission setting 1
    CXPI_RETRANSMISSION_SETTING_2 = 2U,         ///< Use Retransmission setting 2
} cxpi_retransmission_t;

/** Register settings for achieving a desired baud rate. */
typedef union u_cxpi_baud_setting               /* PRQA S 1536 # Advisory R-2.4 */
{                                               /* PRQA S 0750 # Advisory R-19.2 */
    uint32_t baud_u32;
    struct
    {
        uint32_t basic_divisor   : 3;           ///< CXPI basic division ratio setting
        uint32_t                 : 1;
        uint32_t nominal_bittime : 11;          ///< CXPI nominal bit time setting (1 Tbit width)
        uint32_t                 : 17;
    } baud_b;
} cxpi_baudrate_setting_t;

/** CXPI Inter-Frame Setting  */
typedef union u_cxpi_inter_frame       /* PRQA S 1536 # Advisory R-2.4 */
{                                      /* PRQA S 0750 # Advisory R-19.2 */
    uint32_t inter_frame_u32;
    struct
    {
        uint32_t ibs1 : 4;             ///< Inter-byte space between the PID frame and response frame transmission
        uint32_t ibs2 : 4;             ///< Inter-byte space between response frames
        uint32_t ifs  : 5;             ///< Inter-frame time between transmission and reception .
        uint32_t      : 19;
    } inter_frame_b;
} cxpi_inter_frame_t;

/** CXPI Retransmission Setting  */
typedef struct st_cxpi_retx_cfg                  /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t              custom_retransmission; ///< Retransmission setting: Unlimited = 0 or Customize = 1.
    cxpi_retransmission_t retransmission_set;    ///< Retransmission setting flag : No retransmission = 0 or setting 1 = 1 or setting 2 = 2.
    union
    {                                            /* PRQA S 0750 # Advisory R-19.2 */
        uint32_t retransmission_count_u32;
        struct
        {
            uint32_t error1     : 2;             ///< Error retransmission count setting 1
            uint32_t error2     : 2;             ///< Error retransmission count setting 2
            uint32_t loss_arbi1 : 2;             ///< Loss-of-arbitration retransmission count setting 1
            uint32_t loss_arbi2 : 2;             ///< Loss-of-arbitration retransmission count setting 2
            uint32_t            : 24;
        } retransmission_count_b;
    } retransmission_count_u;
} cxpi_retx_cfg_t;

/** Logical value width setting for PWM mode. */
typedef struct st_cxpi_pwm_value           /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t logic_value_1;                ///< Logical value 1 low width setting
    uint32_t logic_value_0;                ///< Logical value 0 low width setting
    union
    {                                      /* PRQA S 0750 # Advisory R-19.2 */
        uint32_t sampling_u32;
        struct
        {
            uint32_t sampling_timing : 11; ///< Sampling timing setting
            uint32_t                 : 4;
            uint32_t timing_method   : 1;  ///< Sampling timing method setting
            uint32_t                 : 16;
        } sampling_b;
    }        sampling_u;
    uint32_t noise_filter;
} cxpi_pwm_value_t;

/**  CXPI Wakeup and Sleep setting  */
typedef struct st_cxpi_state                            /* PRQA S 1536 # Advisory R-2.4 */
{
    union
    {                                                   /* PRQA S 0750 # Advisory R-19.2 */
        uint32_t wakeup_pulse_u32;
        struct
        {
            uint32_t recessive : 8;                     ///< Wakeup pulse transmission recessive setting
            uint32_t dominant  : 4;                     ///< Wakeup pulse transmission dominant setting
            uint32_t           : 20;
        } wakeup_pulse_b;
    }        wakeup_pulse_u;
    uint32_t sleep_transition_time;                     ///< Sleep transition time setting
} cxpi_state_t;

/**  CXPI Receive ID setting  */
typedef struct st_cxpi_rxid                             /* PRQA S 1536 # Advisory R-2.4 */
{
/* PRQA S 1710 ++ # Advisory D-4.5 */
    uint8_t id[16];                                     ///< Frame id setting

/* PRQA S 1710 -- */
    uint8_t id_range[4];                                ///< Set ID range for id[0...3]
    uint8_t auto_id;                                    ///< Auto Response Frame id setting
} cxpi_rxid_t;

/** CXPI extended configuration */
typedef struct st_cxpi_extended_cfg                     /* PRQA S 1536 # Advisory R-2.4 */
{
    cxpi_auto_res_t           auto_response;            ///< Automatic response enable
    cxpi_baudrate_setting_t * p_baudrate_cfg;           ///< Baudrate setting
    cxpi_inter_frame_t        inter_frame_cfg;          ///< Inter-frame setting (IFS)
    cxpi_pwm_value_t        * p_pwm_value;              ///< Setting Logic Width in PWM mode
    uint16_t        int_mask;                           ///< Interrupt mask
    cxpi_state_t    state_cfg;                          ///< Wakeup and Sleep setting
    cxpi_retx_cfg_t retransmission_cfg;                 ///< Retransmission Setting
    cxpi_rxid_t   * p_id_list;                          ///< Receive ID setting
} cxpi_extended_cfg_t;

/** CXPI Instance Control Block. DO NOT INITIALIZE.  */
typedef struct st_cxpi_instance_ctrl                    /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t           open;                            ///< Used to determine if the channel is configured
    cxpi_cfg_t const * p_cfg;                           ///< Pointer to the configuration block
    R_CXP10_Type     * p_reg;                           ///< Base register for this channel
    void (* p_callback)(cxpi_callback_args_t * p_args); ///< Pointer to callback
    cxpi_callback_args_t * p_callback_memory;           ///< Pointer to optional working memory
    void const           * p_context;                   ///< Pointer to context to be passed into callback function
    cxpi_event_t           event;                       ///< Used to distinguish between start frame and information frame transmission completion events
    cxpi_error_t           error;                       ///< Store the last error code
    cxpi_frame_info_t      frame_inf;                   ///< Store frame information
    uint8_t                last_pid;                    ///< Store PID of last frame
    uint8_t              * p_tx_buff;                   ///< Information frame buffer pointer (used for transmission)
    uint8_t              * p_rx_buff;                   ///< Information frame buffer pointer (used for reception)
    uint8_t                remain;                      ///< Track number of remaining transmission bytes
    uint8_t                long_frame_cnt;              ///< Track Odd or Even Transmission in Long Frame Transmission
    uint8_t                rx_isr_cnt;                  ///< Track the First Reception to store Data remain
    uint16_t               crc;                         ///< Stores the last transfer crc1 and crc2
} cxpi_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Interface Structure for user access */
extern const cxpi_api_t g_cxpi_on_cxpi;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_CXPI_Open(cxpi_ctrl_t * const p_api_ctrl, cxpi_cfg_t const * const p_cfg);
fsp_err_t R_CXPI_Wake(cxpi_ctrl_t * const p_api_ctrl);
fsp_err_t R_CXPI_Write(cxpi_ctrl_t * const p_api_ctrl, const cxpi_transfer_params_t * const p_transfer_params);
fsp_err_t R_CXPI_Read(cxpi_ctrl_t * const p_api_ctrl, const cxpi_transfer_params_t * const p_transfer_params);
fsp_err_t R_CXPI_CommunicationAbort(cxpi_ctrl_t * const p_api_ctrl);
fsp_err_t R_CXPI_CallbackSet(cxpi_ctrl_t * const          p_api_ctrl,
                             void (                     * p_callback)(cxpi_callback_args_t * p_args),
                             void const * const           p_context,
                             cxpi_callback_args_t * const p_callback_memory);
fsp_err_t R_CXPI_Close(cxpi_ctrl_t * const p_api_ctrl);
fsp_err_t R_CXPI_Sleep(cxpi_ctrl_t * const p_api_ctrl);
fsp_err_t R_CXPI_UpdateIDTable(cxpi_ctrl_t * const p_api_ctrl, cxpi_rxid_t * p_id_table);
fsp_err_t R_CXPI_RetransmissionCancel(cxpi_ctrl_t * const p_api_ctrl);

/*******************************************************************************************************************//**
 * @} (end addtogroup CXPI)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /*R_CXPI_H*/
