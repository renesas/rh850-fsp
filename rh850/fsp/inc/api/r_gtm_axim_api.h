/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @ingroup RENESAS_TIMERS_INTERFACES
 * @defgroup GTM_AXIM_API GTM_AXIM Interface
 *
 * @brief Interface for the AXI Master.
 *
 * Defines the API and data structures for the AXIM implementation of the AXI Master (AXIM) interface.
 *
 * @section GTM_AXIM_API_SUMMARY Summary
 * @brief This module implements the GTM_AXIM_API using the AXI Master (AXIM).
 *
 *
 * @{
 **********************************************************************************************************************/

#ifndef R_GTM_AXIM_API_H
#define R_GTM_AXIM_API_H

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

/** AXI Slot occupation indication */
typedef enum e_gtm_axim_slot_occupation_indication
{
    GTM_AXIM_SLOT_OCCUPATION_INDICATION_FREE      = 0, ///< Slot is free.
    GTM_AXIM_SLOT_OCCUPATION_INDICATION_ALLOCATED = 1  ///< Slot is allocated.
} gtm_axim_slot_occupation_indication_t;

/** AXI request is queued for arbitration */
typedef enum e_gtm_axim_arbitration
{
    GTM_AXIM_ARBITRATION_NOT_QUEUED = 0, ///< AXI request is not queued for arbitration.
    GTM_AXIM_ARBITRATION_QUEUED     = 1  ///< AXI request is queued for arbitration.
} gtm_axim_arbitration_t;

/** AXI request is accepted by arbiter */
typedef enum e_gtm_axim_started
{
    GTM_AXIM_STARTED_NOT_ACCEPTED = 0, ///< AXI request is not accepted by arbiter.
    GTM_AXIM_STARTED_ACCEPTED     = 1  ///< AXI request is accepted by arbiter.
} gtm_axim_started_t;

/** AXI request is accepted by arbiter */
typedef enum e_gtm_axim_ready
{
    GTM_AXIM_READY_NOT_FINISHED = 0,   ///< AXI Transaction Generator has not finished request.
    GTM_AXIM_READY_FINISHED     = 1    ///< AXI Transaction Generator has finished request.
} gtm_axim_ready_t;

/** The response of a transaction on AXIM */
typedef enum e_gtm_axim_response
{
    GTM_AXIM_RESP_OK     = 0,          ///< Transaction completed successfully with OKAY response.
    GTM_AXIM_RESP_EXOKAY = 1,          ///< Transaction completed with EXOKAY response.
    GTM_AXIM_RESP_SLVERR = 2,          ///< Transaction failed with SLVERR response (Slave Error).
    GTM_AXIM_RESP_DECERR = 3           ///< Transaction failed with DECERR response (Decode Error).
} gtm_axim_response_t;

/** AXI Auto increment mode */
typedef enum e_gtm_axim_auto_increment
{
    GTM_AXIM_AUTO_INCREMENT_DISABLE = 0, ///< Auto increment disabled. Address remains the same for each beat.
    GTM_AXIM_AUTO_INCREMENT_ENABLE  = 1  ///< Auto increment enabled. Address increments by the size of the transaction for each beat.
} gtm_axim_auto_increment_t;

/** Slot priority. Priority used for slot arbitration. Lowest priority is 0, highest priority is 3. */
typedef enum e_gtm_axim_slot_priority
{
    GTM_AXIM_SLOT_PRIORITY_0 = 0,      ///< Priority is 0.
    GTM_AXIM_SLOT_PRIORITY_1 = 1,      ///< Priority is 1.
    GTM_AXIM_SLOT_PRIORITY_2 = 2,      ///< Priority is 2.
    GTM_AXIM_SLOT_PRIORITY_3 = 3,      ///< Priority is 3.
} gtm_axim_slot_priority_t;

/** AXI data size */
typedef enum e_gtm_axim_data_size
{
    GTM_AXIM_DATA_SIZE_1_BYTE = 0,     ///< Transmit 1 data byte (8 bits).
    GTM_AXIM_DATA_SIZE_2_BYTE = 1,     ///< Transmit 2 data bytes (16 bits).
    GTM_AXIM_DATA_SIZE_4_BYTE = 2,     ///< Transmit 4 data bytes (32 bits).
} gtm_axim_data_size_t;

/** AXIM instance status. */
typedef struct st_gtm_axim_status
{
    gtm_axim_slot_occupation_indication_t alloc;  ///< Current state of Slot.
    gtm_axim_arbitration_t                queued; ///< Current state of Slot.
    gtm_axim_started_t  started;                  ///< Current state of Slot.
    gtm_axim_ready_t    ready;                    ///< Current state of Slot.
    gtm_axim_response_t response;                 ///< Transaction response from AXI
    uint32_t            read_data;                ///< Data read back (only valid when Read function is called and state = READY)
} gtm_axim_status_t;

typedef struct st_gtm_axim_transaction_info
{
    uint8_t increment_step;                   ///< Address increment for auto increment mode. (4 bits)
    gtm_axim_slot_priority_t  slot_priority;  ///< Slot priority (0 to 3)
    gtm_axim_data_size_t      data_size;      ///< Data size (1, 2, or 4 bytes)
    gtm_axim_auto_increment_t auto_increment; ///< Whether to enable auto-increment mode for this AXIM instance.
} gtm_axim_transaction_info_t;

/** AXIM control block. Allocate an instance specific control block to pass into the AXIM API calls. */
typedef void gtm_axim_ctrl_t;

/** User configuration structure, used in the open function. */
typedef struct st_gtm_axim_cfg
{
    uint8_t      instance;             ///< AXIM instance.
    void const * p_extend;             ///< Pointer to the extended configuration structure.
} gtm_axim_cfg_t;

/** AXI Master (AXIM) API structure. AXIM functions implemented at the HAL layer will follow this API. */
typedef struct st_gtm_axim_api
{
    /** Initial configuration.
     *
     * @param[in]   p_ctrl              Pointer to AXIM control block. Must be declared by user. Values are set here.
     * @param[in]   p_cfg               Pointer to AXIM configuration structure. All elements of this structure must be set by user.
     */
    fsp_err_t (* open)(gtm_axim_ctrl_t * const p_ctrl, gtm_axim_cfg_t const * const p_cfg);

    /** Allow the driver to be re-configured and may reduce power consumption..
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_axim_api_t::open call.
     */
    fsp_err_t (* close)(gtm_axim_ctrl_t * const p_ctrl);

    /** Allocate a slot for AXIM transaction.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_axim_api_t::open call.
     * @param[out]  p_slot_id           Pointer to the slot ID.
     */
    fsp_err_t (* slotAllocate)(gtm_axim_ctrl_t * const p_ctrl, uint8_t * const p_slot_id);

    /** Return slot to free state.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_axim_api_t::open call.
     * @param[in]   slot_id             Slot ID to release.
     */
    fsp_err_t (* slotRelease)(gtm_axim_ctrl_t * const p_ctrl, uint8_t const slot_id);

    /** Initialize transaction form AXI Matser into GTM.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_axim_api_t::open call.
     * @param[in]   slot_id             Slot ID to use for the read operation.
     * @param[in]   axi_source_addr     Source address for the read operation.
     * @param[in]   p_info              Pointer to transaction information structure.
     */
    fsp_err_t (* read)(gtm_axim_ctrl_t * const p_ctrl, uint8_t const slot_id, uint32_t const axi_source_addr,
                       gtm_axim_transaction_info_t const * const p_info);

    /** Initialize transaction form AXI Matser into GTM.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_axim_api_t::open call.
     * @param[in]   slot_id             Slot ID to use for the write operation.
     * @param[in]   axi_dest_addr       Destination address for the write operation.
     * @param[in]   data                Data to write.
     * @param[in]   p_info              Pointer to transaction information structure.
     */
    fsp_err_t (* write)(gtm_axim_ctrl_t * const p_ctrl, uint8_t const slot_id, uint32_t const axi_dest_addr,
                        uint32_t const data, gtm_axim_transaction_info_t const * const p_info);

    /** Get current status of AXIM instance.
     *
     * @param[in]   p_ctrl              Control block set in @ref gtm_axim_api_t::open.
     * @param[in]   p_status            Pointer to current status of AXIM instance.
     */
    fsp_err_t (* statusGet)(gtm_axim_ctrl_t * const p_ctrl, uint8_t const slot_id, gtm_axim_status_t * const p_status);
} gtm_axim_api_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_gtm_axim_instance
{
    gtm_axim_ctrl_t      * p_ctrl;     ///< Pointer to the control structure for this instance.
    gtm_axim_cfg_t const * p_cfg;      ///< Pointer to the configuration structure for this instance.
    gtm_axim_api_t const * p_api;      ///< Pointer to the API structure for this instance.
} gtm_axim_instance_t;

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_GTM_AXIM_API_H */

/*******************************************************************************************************************//**
 * @} (end defgroup GTM_AXIM_API)
 **********************************************************************************************************************/
