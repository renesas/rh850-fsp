/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#ifndef R_FLASH_H
#define R_FLASH_H

#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

#include "r_flash_api.h"
#include "r_flash_cfg.h"

/* PRQA S 0292 ++ # DP_MSR_D-1.1 */

/*******************************************************************************************************************//**
 * @ingroup HAL_Library
 * @addtogroup FLASH
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* Data Area 0 size. Data Area 1 is a separate FACI-owned region and must not be
 * treated as contiguous with Area 0 for a single operation. */
#ifndef FLASH_DF_SIZE_BYTES
 #define FLASH_DF_SIZE_BYTES    (BSP_FEATURE_FLASH_DATA_FLASH_AREA0_SIZE)
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Possible Flash operation states */
typedef enum e_flash_bgo_operation        /* PRQA S 1536 # Advisory R-2.4 */
{
    FLASH_BGO_OPERATION_NON_BGO,          ///< Flash operation is not in BGO mode
    FLASH_BGO_OPERATION_DF_BGO_WRITE,     ///< Flash operation is a Data Flash write in BGO mode
    FLASH_BGO_OPERATION_DF_BGO_ERASE,     ///< Flash operation is a Data Flash erase in BGO mode
    FLASH_BGO_OPERATION_DF_BGO_BLANKCHECK ///< Flash operation is a Data Flash blank check in BGO mode
} flash_bgo_operation_t;

typedef struct st_flash_cf_bank           /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t start;                       ///< Bank base address.
    uint32_t length_bytes;                ///< Bank size in bytes.
} flash_cf_bank_t;                        /* PRQA S 1535 # Advisory R-2.3 */

/** Internal FACI sequencer descriptor */
struct st_flash_faci;

/** Flash instance control block. DO NOT INITIALIZE. */
typedef struct st_flash_instance_ctrl                          /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t                     opened;                       ///< To check whether api has been opened or not.
    flash_cfg_t const          * p_cfg;                        ///< Pointer to the flash_cfg_t configuration structure.
    uint32_t                     timeout_write_cf;             ///< Timeout value for Code Flash write operations
    uint32_t                     timeout_write_df;             ///< Timeout value for Data Flash write operations
    uint32_t                     timeout_blank_check;          ///< Timeout value for Data Flash blank check operations
    uint32_t                     timeout_erase_cf_small_block; ///< Timeout value for Code Flash small block erase operations
    uint32_t                     timeout_erase_cf_large_block; ///< Timeout value for Code Flash large block erase operations
    uint32_t                     timeout_erase_df_block;       ///< Timeout value for Data Flash block erase operations
    uint32_t                     source_start_address;         ///< Start address of source buffer for write operations
    uint32_t                     dest_end_address;             ///< End address of destination buffer for write operations
    uint32_t                     operations_remaining;         ///< Number of operations remaining
    struct st_flash_faci const * p_faci;                       ///< Active FACI sequencer descriptor
    flash_bgo_operation_t        current_operation;            ///< Flash operation currently in progress

    /* PRQA S 1336 ++ # DP_MSR_R-8.2_UC1 */
    void (* p_callback)(flash_callback_args_t *);              ///< Pointer to callback

    /* PRQA S 1336 -- */
    flash_callback_args_t * p_callback_memory;                 ///< Pointer to optional callback argument memory
    void const            * p_context;                         ///< Pointer to context to be passed into callback function
} flash_instance_ctrl_t;

/** RH850-specific extended configuration for r_flash. Referenced via flash_cfg_t::p_extend.
 *  Only devices with a second flash sequencer (FPSYS1/FACI1, e.g. U2Ax) populate these fields. */
typedef struct st_flash_extended_cfg                           /* PRQA S 1536 # Advisory R-2.4 */
{
    IRQn_Type fpsys1_irq;                                      ///< FPSYS1 flash ready interrupt (INTFL1ENDNM); FSP_INVALID_VECTOR if not present.
    uint8_t   fpsys1_ipl;                                      ///< FPSYS1 flash ready interrupt priority.
} flash_extended_cfg_t;                                        /* PRQA S 1535 # Advisory R-2.3 */

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const flash_api_t g_flash_on_flash;

/** @endcond */

fsp_err_t R_FLASH_Open(flash_ctrl_t * const p_api_ctrl, flash_cfg_t const * const p_cfg);

fsp_err_t R_FLASH_Write(flash_ctrl_t * const p_api_ctrl,
                        uint32_t const       src_address,
                        uint32_t             flash_address,
                        uint32_t const       num_bytes);

fsp_err_t R_FLASH_Erase(flash_ctrl_t * const p_api_ctrl, uint32_t const address, uint32_t const num_blocks);

fsp_err_t R_FLASH_BlankCheck(flash_ctrl_t * const p_api_ctrl,
                             uint32_t const       address,
                             uint32_t             num_bytes,
                             flash_result_t     * p_blank_check_result);

fsp_err_t R_FLASH_Close(flash_ctrl_t * const p_api_ctrl);

fsp_err_t R_FLASH_StatusGet(flash_ctrl_t * const p_api_ctrl, flash_status_t * const p_status);

fsp_err_t R_FLASH_Reset(flash_ctrl_t * const p_api_ctrl);

fsp_err_t R_FLASH_UpdateFlashClockFreq(flash_ctrl_t * const p_api_ctrl);

fsp_err_t R_FLASH_CallbackSet(flash_ctrl_t * const          p_api_ctrl,
                              void (                      * p_callback)(flash_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                              void const * const            p_context,
                              flash_callback_args_t * const p_callback_memory);
fsp_err_t R_FLASH_InfoGet(flash_ctrl_t * const p_api_ctrl, flash_info_t * const p_info);
fsp_err_t R_FLASH_AccessWindowSet(flash_ctrl_t * const p_api_ctrl, uint32_t const start_addr, uint32_t const end_addr);
fsp_err_t R_FLASH_AccessWindowClear(flash_ctrl_t * const p_api_ctrl);
fsp_err_t R_FLASH_IdCodeSet(flash_ctrl_t * const p_api_ctrl, uint8_t const * const p_id_bytes,
                            flash_id_code_mode_t mode);
fsp_err_t R_FLASH_StartupAreaSelect(flash_ctrl_t * const      p_api_ctrl,
                                    flash_startup_area_swap_t swap_type,
                                    bool                      is_temporary);
fsp_err_t R_FLASH_BankSwap(flash_ctrl_t * const p_api_ctrl);

/*******************************************************************************************************************//**
 * @} (end defgroup FLASH)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif
