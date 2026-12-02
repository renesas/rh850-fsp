/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_PMIC_TRANSPORT_H
#define RM_PMIC_TRANSPORT_H

#include "bsp_api.h"

FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @defgroup RM_PMIC_TRANSPORT PMIC Transport Interface
 * @ingroup RENESAS_PMIC_INTERFACES
 * @brief Transport abstraction interface for PMIC middleware drivers.
 *
 * This interface defines a common transport layer used by PMIC device implementations. A transport implementation may
 * use I2C, SPI, or another device-specific communication method, depending on the selected PMIC and board design.
 *
 * @note Transfer framing, register address format, read/write command format, timeout handling, and bus recovery are
 *       transport- and device-specific. The implementation must follow the selected PMIC datasheet/manual and the
 *       selected MCU peripheral driver requirements.
 *
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */
/** PMIC transport control block. Allocate an instance of the transport-specific control block and cast to this type. */
typedef void pmic_transport_ctrl_t;

/** PMIC transport configuration. */
typedef struct st_pmic_transport_cfg   /* PRQA S 3630, 1536 # Advisory R-4.8, Advisory R-2.4 */
{
    void const * p_extend;             ///< Pointer to transport-specific extended configuration.
} pmic_transport_cfg_t;

/** PMIC transport API table. */
typedef struct st_pmic_transport_api   /* PRQA S 3630, 1536 # Advisory R-4.8, Advisory R-2.4 */
{
    /** Open and initialize the PMIC transport instance.
     *
     * @param[in,out] p_ctrl Pointer to a transport-specific control block.
     * @param[in]     p_cfg  Pointer to PMIC transport configuration.
     *
     * @retval FSP_SUCCESS              Transport successfully opened.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_ALREADY_OPEN     Transport instance is already open.
     * @retval FSP_ERR_INVALID_ARGUMENT Transport configuration is invalid.
     * @return                          Other transport implementation-specific FSP error code.
     *
     * @note The configuration structure passed to this function must remain valid while the transport instance is open.
     */
    fsp_err_t (* open)(pmic_transport_ctrl_t * const p_ctrl, pmic_transport_cfg_t const * const p_cfg);

    /** Close the PMIC transport instance.
     *
     * @param[in,out] p_ctrl Pointer to a transport-specific control block.
     *
     * @retval FSP_SUCCESS              Transport successfully closed.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_NOT_OPEN         Transport instance is not open.
     * @return                          Other transport implementation-specific FSP error code.
     */
    fsp_err_t (* close)(pmic_transport_ctrl_t * const p_ctrl);

    /** Transfer data through the PMIC transport.
     *
     * This function sends and/or receives a transport frame. The meaning of the transmit and receive buffers is defined
     * by the selected transport implementation and PMIC device implementation.
     *
     * @param[in,out] p_ctrl    Pointer to a transport-specific control block.
     * @param[in]     p_tx      Pointer to transmit buffer, or NULL if no transmit data is required.
     * @param[in]     tx_length Number of bytes to transmit.
     * @param[out]    p_rx      Pointer to receive buffer, or NULL if no receive data is required.
     * @param[in]     rx_length Number of bytes to receive.
     *
     * @retval FSP_SUCCESS              Transfer completed successfully.
     * @retval FSP_ERR_ASSERTION        A required pointer argument is NULL.
     * @retval FSP_ERR_NOT_OPEN         Transport instance is not open.
     * @retval FSP_ERR_INVALID_ARGUMENT Transfer parameters are invalid.
     * @return                          Other transport implementation-specific FSP error code.
     *
     * @note This API does not define whether the transfer is blocking, non-blocking, half-duplex, or full-duplex.
     *       That behavior is transport implementation-specific.
     * @note Register access command formatting must be handled by the caller or the transport implementation according
     *       to the selected PMIC device requirements.
     */
    fsp_err_t (* transfer)(pmic_transport_ctrl_t * const p_ctrl, uint8_t const * const p_tx, uint32_t const tx_length,
                           uint8_t * const p_rx, uint32_t const rx_length);
} pmic_transport_api_t;

/** PMIC transport instance. */
typedef struct st_pmic_transport_instance /* PRQA S 3630, 1536 # Advisory R-4.8, Advisory R-2.4 */
{
    pmic_transport_ctrl_t      * p_ctrl;  ///< Pointer to a transport-specific control block.
    pmic_transport_cfg_t const * p_cfg;   ///< Pointer to PMIC transport configuration.
    pmic_transport_api_t const * p_api;   ///< Pointer to PMIC transport API table.
} pmic_transport_instance_t;

/*******************************************************************************************************************//**
 * @} (end defgroup RM_PMIC_TRANSPORT)
 **********************************************************************************************************************/

FSP_FOOTER

#endif                                 /* RM_PMIC_TRANSPORT_H */
