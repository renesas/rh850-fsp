/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_TIMERS_INTERFACES
 * @defgroup GTM_MCS_API GTM_MCS Interface
 *
 * @brief Interface for the Multi Channel Sequencer.
 *
 * Defines the API and data structures for the MCS implementation of the Multi Channel Sequencer (MCS) interface.
 *
 * @section GTM_MCS_API_SUMMARY Summary
 * @brief This module implements the GTM_MCS_API using the Multi Channel Sequencer (MCS).
 *
 *
 * @{
 **********************************************************************************************************************/

#ifndef R_GTM_MCS_API_H
#define R_GTM_MCS_API_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Includes board and MCU related header files. */
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** MCS channel selection. */
typedef enum e_gtm_mcs_channel
{
    GTM_MCS_CHANNEL_0 = 0U,            ///< MCS channel 0.
    GTM_MCS_CHANNEL_1 = 1U,            ///< MCS channel 1.
    GTM_MCS_CHANNEL_2 = 2U,            ///< MCS channel 2.
    GTM_MCS_CHANNEL_3 = 3U,            ///< MCS channel 3.
    GTM_MCS_CHANNEL_4 = 4U,            ///< MCS channel 4.
    GTM_MCS_CHANNEL_5 = 5U,            ///< MCS channel 5.
    GTM_MCS_CHANNEL_6 = 6U,            ///< MCS channel 6.
    GTM_MCS_CHANNEL_7 = 7U,            ///< MCS channel 7.
} gtm_mcs_channel_t;

/** RAM status. */
typedef enum e_gtm_mcs_ram_rst
{
    GTM_MCS_RAM_RST_NO_ACTIVE = 0U,    ///< No RAM reset is active; No action.
    GTM_MCS_RAM_RST_RUNNING   = 1U,    ///< MCS currently resets RAM content.
    GTM_MCS_RAM_RST_INITIATE  = 1U,    ///< Initiate RAM reset.
} gtm_mcs_ram_rst_t;

/** MCS error source identifier. */
typedef enum e_gtm_mcs_err_src_id
{
    GTM_MCS_ERR_NONE                     = 0U, ///< No HW generated Error occurred.
    GTM_MCS_ERR_DETECT_ECC               = 1U, ///< Detected ECC error.
    GTM_MCS_ERR_DETECT_MEMORY_OVERFLOW   = 2U, ///< Detected memory overflow.
    GTM_MCS_ERR_DETECT_INVALID_OPCODE    = 3U, ///< Detected invalid opcode.
    GTM_MCS_ERR_DIV_BY_ZERO              = 4U, ///< Divide by zero.
    GTM_MCS_ERR_INVALID_REG_WRITE_ACCESS = 5U, ///< Invalid register write access to GPR of write-protected channel.
    GTM_MCS_ERR_INVALID_MEM_WRITE_ACCESS = 6U, ///< Invalid memory write access to protected memory region.
    GTM_MCS_ERR_INVALID_AEIM_ACCESS      = 7U, ///< Invalid AEI bus master access.
    GTM_MCS_ERR_BY_SOFTWARE              = 8U, ///< Software set the bit STA.ERR.
} gtm_mcs_err_src_id_t;

/** MCS scheduling mode. */
typedef enum e_gtm_mcs_scd_mode
{
    GTM_MCS_SCD_MODE_ACCELERATED = 0U, ///< Accelerated Scheduling.
    GTM_MCS_SCD_MODE_ROUND_ROBIN = 1U, ///< Round-robin Scheduling.
    GTM_MCS_SCD_MODE_SINGLE_PRIO = 2U, ///< Single Priority Scheduling.
    GTM_MCS_SCD_MODE_MULTI_PRIO  = 3U, ///< Multiple Priority Scheduling.
} gtm_mcs_scd_mode_t;

/** Routing of TIMn_CHm_F_OUT signal. */
typedef enum e_gtm_mcs_en_tim_fout
{
    GTM_MCS_TIM_FOUT_DISABLED = 0U,    ///< Read access to register CTRG/MCSn_CTRG provides state of the internal trigger register bits.
    GTM_MCS_TIM_FOUT_ENABLE   = 1U,    ///< Read access to register CTRG/MCSn_CTRG provides state of the external signal F_OUT of TIMm_CHn.
} gtm_mcs_en_tim_fout_t;

/** Extended register sets XOREG, BAREG, and WXREG. */
typedef enum e_gtm_mcs_en_xoreg
{
    GTM_MCS_XOREG_DISABLED = 0U,       ///< Extended operation register sets XOREG, BAREG, and WXREG are disabled.
    GTM_MCS_XOREG_ENABLED  = 1U,       ///< Extended operation register sets XOREG, BAREG, and WXREG are enabled.
} gtm_mcs_en_xoreg_t;

/** Modified Harvard architecture. */
typedef enum e_gtm_mcs_en_hvd
{
    GTM_MCS_HVD_DISABLED = 0U,         ///< Modified Harvard architecture is disabled.
    GTM_MCS_HVD_ENABLED  = 1U,         ///< Modified Harvard architecture is enabled.
} gtm_mcs_en_hvd_t;

/** Invalid AEI bus master access. */
typedef enum e_gtm_mcs_hlt_aeim_err
{
    GTM_MCS_AEIM_ERR_IGNORE = 0U,      ///< Ignore invalid AEI bus master access.
    GTM_MCS_AEIM_ERR_HALT   = 1U,      ///< Halt MCS channel on invalid AEI bus master access.
} gtm_mcs_hlt_aeim_err_t;

/** MCS channel status. */
typedef struct st_gtm_mcs_ch_status
{
    uint32_t en;                       ///< Channel is enabled or disabled.
    uint32_t irq;                      ///< Trigger IRQ bit is pending or not.
    uint32_t err;                      ///< Error signal bit is set or not.
    uint32_t cy;                       ///< Carry bit is set or cleared.
    uint32_t z;                        ///< Zero bit is set or cleared.
    uint32_t v;                        ///< Overflow bit is set or cleared.
    uint32_t n;                        ///< Negative bit is set or cleared.
    uint32_t cat;                      ///< Cancel ARU transfer is requested by CPU or not.
    uint32_t cwt;                      ///< Cancel waiting instruction is requested by CPU or not.
    uint32_t sat;                      ///< Latest ARU data transfer is failed or finished successfully.
    uint32_t sp_cnt;                   ///< Stack pointer counter value.
    uint32_t pc;                       ///< Program counter.
    uint32_t acb;                      ///< ARU control register.
    uint32_t mhb;                      ///< Memory high bit register.
    uint32_t r0;                       ///< Data of general-purpose register R0.
    uint32_t r1;                       ///< Data of general-purpose register R1.
    uint32_t r2;                       ///< Data of general-purpose register R2.
    uint32_t r3;                       ///< Data of general-purpose register R3.
    uint32_t r4;                       ///< Data of general-purpose register R4.
    uint32_t r5;                       ///< Data of general-purpose register R5.
    uint32_t r6;                       ///< Data of general-purpose register R6.
    uint32_t r7;                       ///< Data of general-purpose register R7.
} gtm_mcs_ch_status_t;

/** MCS instance status. */
typedef struct st_gtm_mcs_status
{
    gtm_mcs_ram_rst_t    ram_rst;                                       ///< Current status of resetting ram.
    gtm_mcs_err_src_id_t err_src_id;                                    ///< Current error source identifier.
    uint8_t              trigger[BSP_FEATURE_GTM_MCS_NUMBER_TRIGGER];   ///< Current status of the corresponding trigger.
    gtm_mcs_ch_status_t  ch_status[BSP_FEATURE_GTM_MCS_NUMBER_CHANNEL]; ///< Current status of the corresponding channel.
} gtm_mcs_status_t;

/** MCS callback event type. */
typedef enum e_gtm_mcs_event
{
    GTM_MCS_EVENT_CH_IRQ  = 0U,        ///< Callback event was raised by a channel interrupt.
    GTM_MCS_EVENT_CH_EIRQ = 1U,        ///< Callback event was raised by a channel error interrupt.
    GTM_MCS_EVENT_S_IRQ   = 2U,        ///< Callback event was raised by a share interrupt.
} gtm_mcs_event_t;

/** Callback function parameter definition. */
typedef struct st_gtm_mcs_callback_args
{
    gtm_mcs_event_t      cb_event;     ///< Callback event was raised by an occurrence of channel interrupt or share interrupt.
    uint8_t              factor;       ///< MCS channel or share interrupt source which raised interrupt.
    gtm_mcs_err_src_id_t error;        ///< Error source id in case an MCS channel raised interrupt.
    void               * p_context;    ///< Placeholder for user data. Set in @ref gtm_mcs_api_t::open function in @ref gtm_mcs_cfg_t.
} gtm_mcs_callback_args_t;

/** MCS control block. Allocate an instance specific control block to pass into the MCS API calls. */
typedef void gtm_mcs_ctrl_t;

/** User configuration structure, used in the open function. */
typedef struct st_gtm_mcs_cfg
{
    uint8_t                instance;                       ///< MCS instance.
    gtm_mcs_scd_mode_t     scd_mode;                       ///< Scheduling mode for the MCS task scheduler.
    uint8_t                scd_ch;                         ///< MCS channels which are prioritized for scheduling mode.
    gtm_mcs_en_tim_fout_t  en_tim_fout;                    ///< Routing of TIMn_CHm_F_OUT signal.
    gtm_mcs_en_xoreg_t     en_xoreg;                       ///< Extended register sets XOREG, BAREG, and WXREG.
    gtm_mcs_en_hvd_t       en_hvd;                         ///< Modified Harvard architecture.
    gtm_mcs_hlt_aeim_err_t hlt_aeim_err;                   ///< Invalid AEI bus master access.
    void (* p_callback)(gtm_mcs_callback_args_t * p_args); ///< Callback function. Set to NULL for none.
    void       * p_context;                                ///< Placeholder for user data. Passed to the user callback in @ref gtm_mcs_callback_args_t.
    void const * p_extend;                                 ///< Pointer to the extended configuration structure.
} gtm_mcs_cfg_t;

/** Multi Channel Sequencer (MCS) API structure. MCS functions implemented at the HAL layer will follow this API. */
typedef struct st_gtm_mcs_api
{
    /** Initial configuration.
     *
     * @param[in]   p_ctrl              Pointer to MCS control block. Must be declared by user. Values are set here.
     * @param[in]   p_cfg               Pointer to MCS configuration structure. All elements of this structure must be set by user.
     */
    fsp_err_t (* open)(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_cfg_t const * const p_cfg);

    /** Allow the driver to be re-configured and may reduce power consumption.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_mcs_api_t::open call.
     */
    fsp_err_t (* close)(gtm_mcs_ctrl_t * const p_ctrl);

    /** Specify callback function, optional context pointer and working memory pointer.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_mcs_api_t::open call.
     * @param[in]   p_callback          Pointer to the callback function.
     * @param[in]   p_context           Pointer to send to callback function.
     * @param[in]   p_working_memory    Pointer to volatile memory where callback structure can be allocated.
     *                                  Callback arguments allocated here are only valid during the callback.
     */
    fsp_err_t (* callbackSet)(gtm_mcs_ctrl_t * const p_ctrl, void (* p_callback)(gtm_mcs_callback_args_t *),
                              void * const p_context, gtm_mcs_callback_args_t * const p_callback_memory);

    /** Initialize MCS memory content with zeros.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_mcs_api_t::open call.
     */
    fsp_err_t (* ramReset)(gtm_mcs_ctrl_t * const p_ctrl);

    /** Load MCS program in form of C-array into MCS RAM.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_mcs_api_t::open.
     * @param[in]   p_program           Pointer to MCS program C-array.
     * @param[in]   offset              Address offset in byte of MCS program C-array.
     * @param[in]   size                Code size in byte of MCS program C-array.
     */
    fsp_err_t (* programLoad)(gtm_mcs_ctrl_t * const p_ctrl, uint32_t * const p_program, uint32_t offset,
                              uint32_t size);

    /** Verify MCS program in form of C-array against the content of MCS RAM.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_mcs_api_t::open.
     * @param[in]   p_program           Pointer to MCS program C-array.
     * @param[in]   offset              Address offset in byte of MCS program C-array.
     * @param[in]   size                Code size in byte of MCS program C-array.
     */
    fsp_err_t (* programVerify)(gtm_mcs_ctrl_t * const p_ctrl, uint32_t * const p_program, uint32_t offset,
                                uint32_t size);

    /** Get current status of MCS instance.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_mcs_api_t::open.
     * @param[in]   p_status            Pointer to current status of MCS instance.
     */
    fsp_err_t (* statusGet)(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_status_t * const p_status);

    /** Set trigger bit of trigger register.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_mcs_api_t::open.
     * @param[in]   trigger_bit         Trigger bit to be set.
     */
    fsp_err_t (* triggerSet)(gtm_mcs_ctrl_t * const p_ctrl, uint32_t trigger_bit);

    /** Clear trigger bit of trigger register.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_mcs_api_t::open.
     * @param[in]   trigger_bit         Trigger bit to be cleared.
     */
    fsp_err_t (* triggerClear)(gtm_mcs_ctrl_t * const p_ctrl, uint32_t trigger_bit);

    /** Enable MCS channel.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_mcs_api_t::open.
     * @param[in]   channel             Channel to be enabled.
     */
    fsp_err_t (* channelEnable)(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel);

    /** Disable MCS channel.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_mcs_api_t::open.
     * @param[in]   channel             Channel to be disabled.
     */
    fsp_err_t (* channelDisable)(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel);

    /** Reset channel by software.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_mcs_api_t::open.
     * @param[in]   channel             Channel to be reset.
     */
    fsp_err_t (* channelReset)(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel);

    /** Cancel ARU transfer for channel.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_mcs_api_t::open.
     * @param[in]   channel             Channel to be cancelled its ARU transfer.
     */
    fsp_err_t (* channelAruCancel)(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel);

    /** Cancel waiting instruction for channel.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_mcs_api_t::open.
     * @param[in]   channel             Channel to be cancelled its waiting instruction.
     */
    fsp_err_t (* channelWaitCancel)(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel);

    /** Clear error state for channel.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_mcs_api_t::open.
     * @param[in]   channel             Channel to be cleared its error state.
     */
    fsp_err_t (* channelErrClear)(gtm_mcs_ctrl_t * const p_ctrl, gtm_mcs_channel_t channel);
} gtm_mcs_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_gtm_mcs_instance
{
    gtm_mcs_ctrl_t      * p_ctrl;      ///< Pointer to the control structure for this instance.
    gtm_mcs_cfg_t const * p_cfg;       ///< Pointer to the configuration structure for this instance.
    gtm_mcs_api_t const * p_api;       ///< Pointer to the API structure for this instance.
} gtm_mcs_instance_t;

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_GTM_MCS_API_H */

/*******************************************************************************************************************//**
 * @} (end defgroup GTM_MCS_API)
 **********************************************************************************************************************/
