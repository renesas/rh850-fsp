/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_SCI3_SPI_H
#define R_SCI3_SPI_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_spi_api.h"
#include "r_sci3_spi_cfg.h"
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup SCI3_SPI
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* PRQA S 1536 ++ # Advisory R-2.4 */
/** SCI3 SPI serial clock divider settings. */
typedef struct st_sci3_spi_div_setting
{
    uint8_t brme;                      ///< Bit-rate modulation enable setting.
    uint8_t brr;                       ///< Bit-rate register setting.
    uint8_t mddr;                      ///< Modulation duty register setting.

/* PRQA S 0635 ++ # DP_MSR_R-6.1_UC1 & DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint8_t cks : 2;                   ///< Clock select setting for SCI3nSMR.CKS[1:0].

/* PRQA S 0635 -- */
} sci3_spi_div_setting_t;

/** SCI3 SPI extended configuration. */
typedef struct st_sci3_spi_extended_cfg
{
    sci3_spi_div_setting_t * p_clk_div; ///< Pointer to SCI3 serial clock divider settings.
} sci3_spi_extended_cfg_t;

/** SCI3 SPI instance control block. */
typedef struct st_sci3_spi_instance_ctrl
{
    uint32_t          open;                            ///< Open state used to validate the control block.
    spi_cfg_t const * p_cfg;                           ///< Pointer to the user configuration.
    R_SCI30_Type    * p_reg;                           ///< Base register address for the selected SCI3 channel.
    void const      * p_src;                           ///< Pointer to the active transmit buffer.
    void            * p_dest;                          ///< Pointer to the active receive buffer.
    uint32_t          tx_count;                        ///< Number of data units loaded into SCI3nTDR.
    uint32_t          rx_count;                        ///< Number of data units read from SCI3nRDR.
    uint32_t          count;                           ///< Number of data units requested by the user.
    uint8_t           bytes_per_transfer;              ///< Number of bytes in each SPI data unit.
    bool              tx_transfer_active;              ///< True when TX data is handled by a transfer instance.
    bool              rx_transfer_active;              ///< True when RX data is handled by a transfer instance.
    bool              tx_complete;                     ///< True when all transmit data has been loaded.
    bool              rx_complete;                     ///< True when all receive data has been read.

    void (* p_callback)(spi_callback_args_t * p_args); ///< User callback invoked from interrupt context.
    spi_callback_args_t * p_callback_memory;           ///< Optional callback argument memory supplied by the user.
    void                * p_context;                   ///< User context passed to the callback.
} sci3_spi_instance_ctrl_t;

/* PRQA S 1536 -- */

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */

/** SPI implementation of the SCI3 SPI interface. */
extern const spi_api_t g_spi_on_sci3;

/** @endcond */

/**********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/

fsp_err_t R_SCI3_SPI_Open(spi_ctrl_t * p_api_ctrl, spi_cfg_t const * const p_cfg);
fsp_err_t R_SCI3_SPI_Read(spi_ctrl_t * const    p_api_ctrl,
                          void                * p_dest,
                          uint32_t const        length,
                          spi_bit_width_t const bit_width);
fsp_err_t R_SCI3_SPI_Write(spi_ctrl_t * const    p_api_ctrl,
                           void const          * p_src,
                           uint32_t const        length,
                           spi_bit_width_t const bit_width);
fsp_err_t R_SCI3_SPI_WriteRead(spi_ctrl_t * const    p_api_ctrl,
                               void const          * p_src,
                               void                * p_dest,
                               uint32_t const        length,
                               spi_bit_width_t const bit_width);
fsp_err_t R_SCI3_SPI_Close(spi_ctrl_t * const p_api_ctrl);
fsp_err_t R_SCI3_SPI_CalculateBitrate(uint32_t bitrate, sci3_spi_div_setting_t * sclk_div, bool use_mddr);
fsp_err_t R_SCI3_SPI_CallbackSet(spi_ctrl_t * const          p_api_ctrl,
                                 void (                    * p_callback)(spi_callback_args_t * p_args),
                                 void * const                p_context,
                                 spi_callback_args_t * const p_callback_memory);

/*******************************************************************************************************************//**
 * @} (end addtogroup SCI3_SPI)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_SCI3_SPI_H */
