/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_PMIC_I2C_H
#define RM_PMIC_I2C_H

#include "bsp_api.h"
#include "r_i2c_master_api.h"
#include "rm_pmic_transport.h"
#include "rm_pmic_cfg.h"

FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @defgroup RM_PMIC_I2C PMIC I2C Transport
 * @ingroup RM_PMIC_TRANSPORT
 *
 * @brief I2C transport for PMIC middleware drivers.
 *
 * @note The configured I2C instance must remain valid while the transport is open.
 *
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */
/** Default blocking transfer timeout in milliseconds. */
#define RM_PMIC_I2C_DEFAULT_TIMEOUT_MS    (10U)

/** PMIC I2C transport extended configuration. */
typedef struct st_pmic_i2c_extended_cfg                 /* PRQA S 1536 # Advisory R-2.4 */
{
    i2c_master_instance_t const * p_i2c_instance;       ///< I2C master instance used for PMIC transfers.
    uint32_t timeout_ms;                                ///< Transfer timeout in milliseconds. Set to 0 for default timeout.
} pmic_i2c_extended_cfg_t;

/** PMIC I2C transport instance control block. */
typedef struct st_pmic_i2c_instance_ctrl                /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;                                      ///< Module open state marker.
    pmic_transport_cfg_t const  * p_cfg;                ///< Pointer to PMIC transport configuration.
    i2c_master_instance_t const * p_i2c_instance;       ///< Pointer to I2C master instance.
    volatile bool                 transfer_done;        ///< Set by callback when a transfer completes or aborts.
    volatile bool                 transfer_in_progress; ///< true while a PMIC I2C transfer is active.
    volatile bool                 faulted;              ///< true after a transfer timeout or transport fault.
    volatile bool                 closing;              ///< true while close is in progress.
    volatile i2c_master_event_t   i2c_event;            ///< Last I2C event received by callback.
    uint32_t timeout_ms;                                ///< Active transfer timeout in milliseconds.
} pmic_i2c_instance_ctrl_t;

/** PMIC I2C transport API instance. */
extern pmic_transport_api_t const g_pmic_transport_on_pmic_i2c;

fsp_err_t RM_PMIC_I2C_Open(pmic_transport_ctrl_t * const p_api_ctrl, pmic_transport_cfg_t const * const p_cfg);
fsp_err_t RM_PMIC_I2C_Close(pmic_transport_ctrl_t * const p_api_ctrl);
fsp_err_t RM_PMIC_I2C_Transfer(pmic_transport_ctrl_t * const p_api_ctrl,
                               uint8_t const * const         p_tx,
                               uint32_t const                tx_length,
                               uint8_t * const               p_rx,
                               uint32_t const                rx_length);

/*******************************************************************************************************************//**
 * @} (end defgroup RM_PMIC_I2C)
 **********************************************************************************************************************/

FSP_FOOTER

#endif                                 /* RM_PMIC_I2C_H */
