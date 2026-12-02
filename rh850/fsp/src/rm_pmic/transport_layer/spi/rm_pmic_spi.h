/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_PMIC_SPI_H
#define RM_PMIC_SPI_H

#include "bsp_api.h"
#include "r_spi_api.h"
#include "rm_pmic_transport.h"
#include "rm_pmic_cfg.h"

FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @defgroup RM_PMIC_SPI PMIC SPI Transport
 * @ingroup RM_PMIC_TRANSPORT
 *
 * @brief SPI transport for PMIC middleware drivers.
 *
 * @note The configured SPI instance must remain valid while the transport is open.
 *
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */
/** Default blocking transfer timeout in milliseconds. */
#define RM_PMIC_SPI_DEFAULT_TIMEOUT_MS    (10U)

/** PMIC SPI transport extended configuration. */
typedef struct st_pmic_spi_extended_cfg                /* PRQA S 1536 # Advisory R-2.4 */
{
    spi_instance_t const * p_spi_instance;             ///< SPI instance used for PMIC transfers.
    uint32_t               timeout_ms;                 ///< Transfer timeout in milliseconds. Set to 0 to use RM_PMIC_SPI_DEFAULT_TIMEOUT_MS.
} pmic_spi_extended_cfg_t;

/** PMIC SPI transport instance control block. */
typedef struct st_pmic_spi_instance_ctrl               /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;                                     ///< Module open state marker.
    pmic_transport_cfg_t const * p_cfg;                ///< Pointer to PMIC transport configuration.
    spi_instance_t const       * p_spi_instance;       ///< Pointer to SPI instance.
    volatile bool                transfer_done;        ///< Set by callback when a terminal SPI event is received.
    volatile bool                transfer_in_progress; ///< true while a PMIC SPI transfer is active.
    volatile bool                faulted;              ///< true after a transfer timeout or transport fault.
    volatile bool                closing;              ///< true while close is in progress.
    volatile spi_event_t         spi_event;            ///< Last terminal SPI event received by callback.
    uint32_t timeout_ms;                               ///< Active transfer timeout in milliseconds.
} pmic_spi_instance_ctrl_t;

/** PMIC SPI transport API instance. */
extern pmic_transport_api_t const g_pmic_transport_on_pmic_spi;

fsp_err_t RM_PMIC_SPI_Open(pmic_transport_ctrl_t * const p_api_ctrl, pmic_transport_cfg_t const * const p_cfg);
fsp_err_t RM_PMIC_SPI_Close(pmic_transport_ctrl_t * const p_api_ctrl);
fsp_err_t RM_PMIC_SPI_Transfer(pmic_transport_ctrl_t * const p_api_ctrl,
                               uint8_t const * const         p_tx,
                               uint32_t const                tx_length,
                               uint8_t * const               p_rx,
                               uint32_t const                rx_length);
void rm_pmic_spi_callback(spi_callback_args_t * p_args);

/*******************************************************************************************************************//**
 * @} (end defgroup RM_PMIC_SPI)
 **********************************************************************************************************************/

FSP_FOOTER

#endif                                 /* RM_PMIC_SPI_H */
