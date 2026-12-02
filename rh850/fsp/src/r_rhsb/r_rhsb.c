/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_rhsb.h"                    /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "bsp_api.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* RHSB in ASCII */
#define RHSB_OPEN                                         (0x52485342U)

/* Bit mask of the RHSB channels/units implemented on this device, one bit per channel index (bit n set means
 * channel n exists). */
#define RHSB_VALID_CHANNEL_MASK                           (BSP_FEATURE_RHSB_VALID_CHANNEL_MASK)

/* Width, in bits, of RHSB_VALID_CHANNEL_MASK. A channel index at or beyond this width cannot be represented in
 * the mask, so it is rejected before forming the (1UL << channel) selector to avoid an undefined shift. */
#define RHSB_CHANNEL_MASK_WIDTH                           (32U)

/* GC.OPS operating-state encodings shared by both protocols. */
#define RHSB_OPS_RESET                                    (0U)
#define RHSB_OPS_MSC_CONFIG                               (1U)
#define RHSB_OPS_CONFIG                                   (5U)
#define RHSB_OPS_ACTIVE                                   (6U)
#define RHSB_OPS_TEST                                     (7U)

/* Bit that distinguishes the MSC Standard OPS encodings (RESET/MSC_CONFIG) from the MSC Plus OPS encodings
 * (CONFIG/ACTIVE/TEST); used to detect a mode change that requires passing back through RESET. */
#define RHSB_OPS_MODE_MASK                                (4U)

/* Iteration budgets for polling loops that wait on a hardware state-change acknowledgment. */
#define RHSB_STOP_TIMEOUT_LOOPS                           (0x10000U)
#define RHSB_STATE_TRANSITION_TIMEOUT_LOOPS               (RHSB_STOP_TIMEOUT_LOOPS)

/* Common bit-width constants used when sizing and masking data/command payloads. */
#define RHSB_UINT8_BITS                                   (8U)
#define RHSB_UINT16_BITS                                  (16U)
#define RHSB_UINT32_BITS                                  (32U)
#define RHSB_UINT64_BITS                                  (64U)
#define RHSB_COMMAND_BITS_MAX                             (RHSB_UINT32_BITS)
#define RHSB_DATA_BITS_MAX                                (RHSB_UINT64_BITS)

/* Mask of the low 32 bits of a 64-bit payload */
#define RHSB_UINT32_MASK                                  (0xFFFFFFFFU)

/* PIC bits for every MSC Plus upstream frame-level error source, used to enable/clear the whole group at once. */
#define RHSB_UPSTREAM_ERROR_PIC_MASK                      (R_RHSB0_PIC_UCRCIE_Msk | \
                                                           R_RHSB0_PIC_UCLEIE_Msk | \
                                                           R_RHSB0_PIC_UCPEIE_Msk | \
                                                           R_RHSB0_PIC_UCFEIE_Msk | \
                                                           R_RHSB0_PIC_UFLEIE_Msk | \
                                                           R_RHSB0_PIC_UFMEIE_Msk | \
                                                           R_RHSB0_PIC_UFLNEIE_Msk)

/* PIC bit for the MSC Plus upstream timeout error source, kept separate from RHSB_UPSTREAM_ERROR_PIC_MASK because
 * it is only enabled when the config's upstream timeout is enabled. */
#define RHSB_UPSTREAM_TIMEOUT_ERROR_PIC_MASK              (R_RHSB0_PIC_UFTEIE_Msk)

/* PSC clear bits matching RHSB_UPSTREAM_ERROR_PIC_MASK, used to acknowledge the same error group in the status
 * register. */
#define RHSB_UPSTREAM_ERROR_PSC_MASK                      (R_RHSB0_PSC_UCRCC_Msk | \
                                                           R_RHSB0_PSC_UCLEC_Msk | \
                                                           R_RHSB0_PSC_UCPEC_Msk | \
                                                           R_RHSB0_PSC_UCFEC_Msk | \
                                                           R_RHSB0_PSC_UFLEC_Msk | \
                                                           R_RHSB0_PSC_UFMEC_Msk | \
                                                           R_RHSB0_PSC_UFLNEC_Msk)

/* PSC clear bit matching RHSB_UPSTREAM_TIMEOUT_ERROR_PIC_MASK. */
#define RHSB_UPSTREAM_TIMEOUT_ERROR_PSC_MASK              (R_RHSB0_PSC_UFTEC_Msk)

/* Reserved-bit masks applied to MSC Standard configuration register values before they are written, so an
 * out-of-range field cannot corrupt an adjacent bitfield. */
#define RHSB_MSC_STANDARD_DEC_CFG_MASK                    (0x3F3F3F3FUL)
#define RHSB_MSC_STANDARD_SDC0_CFG_MASK                   (0x073F073FUL)
#define RHSB_MSC_STANDARD_DDC0_CFG_MASK                   (0x1F1F1F1FUL)
#define RHSB_MSC_STANDARD_DDC2_CFG_MASK                   (0x1F1F0001UL)
#define RHSB_MSC_STANDARD_DECC_CFG_MASK                   (0x0F0F00FFUL)
#define RHSB_MSC_STANDARD_DECS_CFG_MASK                   (0x0000003FUL)

/* DCR.DMS downstream-mode encodings for MSC Standard. */
#define RHSB_MSC_STANDARD_DMS_SINGLE_PERIOD_REPETITION    (0U)
#define RHSB_MSC_STANDARD_DMS_TRIGGERED                   (1U)
#define RHSB_MSC_STANDARD_DMS_MULTI_PERIOD_REPETITION     (2U)

/* Width, in bits, of one DFTE payload field packed into a DDR register. */
#define RHSB_MSC_STANDARD_DFTE_DDR_FIELD_BITS             (16U)

/* Number of DFTE data-element slots (also embedded-command slots) in an MSC Standard downstream frame. */
#define RHSB_MSC_STANDARD_DFTE_SLOT_COUNT                 (4U)

/* Number of DFTE slots packed into DDR0 (slots 0 and 1); slots 2 and 3 use DDR1. */
#define RHSB_MSC_STANDARD_DDR0_SLOT_COUNT                 (2U)

/* Number of MSC Standard upstream channels, and the highest valid upstream channel index. */
#define RHSB_MSC_STANDARD_UPSTREAM_CHANNEL_COUNT          (2U)
#define RHSB_MSC_STANDARD_UPSTREAM_CHANNEL_MAX            (1U)

/* Maximum valid encoding for a single-bit MSC Standard upstream channel field (frame type, stop bit, polarity,
 * parity). */
#define RHSB_MSC_STANDARD_UPSTREAM_FIELD_MAX              (1U)

/* Highest valid MSC Standard upstream bit-rate encoding. */
#define RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_MAX           (15U)

/* Maximum number of embedded-command enable bits (DENB) in one DFTE slot. */
#define RHSB_MSC_STANDARD_DENB_MAX                        (8U)

/* MSC Standard data-source select: width per data bit, the field mask, and the value that selects the DFTE
 * register (rather than the timer input) as the data source. */
#define RHSB_MSC_STANDARD_DATA_SRC_FIELD_BITS             (2U)
#define RHSB_MSC_STANDARD_DATA_SRC_MASK                   (0x03U)
#define RHSB_MSC_STANDARD_DATA_SRC_DFTE                   (3U)

/* MSC Standard data-element-config image layout: NDB sub-field mask, per-element field width, and the shift of
 * the most-significant element (element 0 occupies the top field). */
#define RHSB_MSC_STANDARD_NDB_FIELD_MASK                  (0x0FU)
#define RHSB_MSC_STANDARD_DEC_ELEMENT_FIELD_BITS          (RHSB_UINT8_BITS)
#define RHSB_MSC_STANDARD_DEC_ELEMENT_MSB_SHIFT \
    ((RHSB_MSC_STANDARD_DFTE_SLOT_COUNT - 1U) * RHSB_MSC_STANDARD_DEC_ELEMENT_FIELD_BITS)

/* MSC Standard upstream frame delivered byte counts for an 8-bit and a 12-bit frame. */
#define RHSB_MSC_STANDARD_UPSTREAM_8BIT_BYTES             (1U)
#define RHSB_MSC_STANDARD_UPSTREAM_12BIT_BYTES            (2U)

/* IS bits that report an MSC Standard upstream condition (frame received, error, timeout, data lost). */
#define RHSB_MSC_STANDARD_UPSTREAM_IS_MASK                (R_RHSB0_IS_DRF_Msk | \
                                                           R_RHSB0_IS_UEF_Msk | \
                                                           R_RHSB0_IS_TOF_Msk | \
                                                           R_RHSB0_IS_DLF_Msk)

/* IS bits that report an MSC Standard downstream/embedded-command condition (frame start/done, emergency,
 * per-DFTE embedded-command start/done). */
#define RHSB_MSC_STANDARD_DOWNSTREAM_IS_MASK              (R_RHSB0_IS_DTSF_Msk |  \
                                                           R_RHSB0_IS_DTF_Msk |   \
                                                           R_RHSB0_IS_CTF_Msk |   \
                                                           R_RHSB0_IS_TSF_Msk |   \
                                                           R_RHSB0_IS_ETF_Msk |   \
                                                           R_RHSB0_IS_ERF_Msk |   \
                                                           R_RHSB0_IS_E0TDF_Msk | \
                                                           R_RHSB0_IS_E0TSF_Msk | \
                                                           R_RHSB0_IS_E1TDF_Msk | \
                                                           R_RHSB0_IS_E1TSF_Msk | \
                                                           R_RHSB0_IS_E2TDF_Msk | \
                                                           R_RHSB0_IS_E2TSF_Msk | \
                                                           R_RHSB0_IS_E3TDF_Msk | \
                                                           R_RHSB0_IS_E3TSF_Msk)

/* Every IS bit owned by MSC Standard, used to clear the whole status register in one write. */
#define RHSB_MSC_STANDARD_IS_CLEAR_MASK                   (RHSB_MSC_STANDARD_UPSTREAM_IS_MASK | \
                                                           RHSB_MSC_STANDARD_DOWNSTREAM_IS_MASK)

/* Downstream bit-rate divider (DCR.DBR) mandated for MSC Standard test-mode loopback (fDW = fPE/8). */
#define RHSB_MSC_STANDARD_LOOPBACK_DBR                    (7U)

/* GC bits that indicate a DMA/DTC channel currently owns a data path; used to reject a CPU-side operation while
 * DMA has ownership. */
#define RHSB_DMA_ENABLE_MASK                              (R_RHSB0_GC_UCDE_Msk |   \
                                                           R_RHSB0_GC_DDDE_Msk |   \
                                                           R_RHSB0_GC_DCDDE_Msk |  \
                                                           R_RHSB0_GC_DCSDE_Msk |  \
                                                           R_RHSB0_GC_UDDE_Msk |   \
                                                           R_RHSB0_GC_UEI1DE_Msk | \
                                                           R_RHSB0_GC_UEI0DE_Msk | \
                                                           R_RHSB0_GC_DE3SDE_Msk | \
                                                           R_RHSB0_GC_DE3DDE_Msk | \
                                                           R_RHSB0_GC_DE2SDE_Msk | \
                                                           R_RHSB0_GC_DE2DDE_Msk | \
                                                           R_RHSB0_GC_DE1SDE_Msk | \
                                                           R_RHSB0_GC_DE1DDE_Msk | \
                                                           R_RHSB0_GC_DE0SDE_Msk | \
                                                           R_RHSB0_GC_DE0DDE_Msk)

/***********************************************************************************************************************
 * Private helper (inline) functions
 **********************************************************************************************************************/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * Computes the register base pointer for an RHSB channel.
 *
 * @param[in] channel Channel index.
 *
 * @return Pointer to the register map for the requested channel.
 **********************************************************************************************************************/

/* PRQA S 0292 -- */
static inline R_RHSB0_Type * r_rhsb_base_reg_get (uint32_t const channel)
{
    /* Nontrivial cast: the arithmetic yields an integer address that is reinterpreted as the register-map struct
     * pointer used for all register access on this channel. */
    uintptr_t const base = (uintptr_t) R_RHSB1 +                                                                /* PRQA S 0306 # Advisory R-11.4 */
                           ((1U - (channel & 1U)) * ((uintptr_t) R_RHSB0 - (uintptr_t) R_RHSB1)) +              /* PRQA S 0306 # Advisory R-11.4 */
                           ((channel >> 1U) * (((uintptr_t) R_RHSB2 - (uintptr_t) R_RHSB0) >> (channel & 1U))); /* PRQA S 0306 # Advisory R-11.4 */

    return (R_RHSB0_Type *) base;
}

/*******************************************************************************************************************//**
 * Recovers the MSC Plus sub-configuration pointer stored in the extended config's void-pointer union.
 *
 * @param[in] p_extend Pointer to the RHSB extended configuration.
 *
 * @return Pointer to the MSC Plus configuration.
 **********************************************************************************************************************/
static inline rhsb_msc_plus_cfg_t const * r_rhsb_msc_plus_cfg_get (rhsb_extended_cfg_t const * const p_extend)
{
    return (rhsb_msc_plus_cfg_t const *) p_extend->mode_cfg.p_cfg; /* PRQA S 0316 # Advisory R-11.5 */
}

/*******************************************************************************************************************//**
 * Recovers the MSC Standard sub-configuration pointer stored in the extended config's void-pointer union.
 *
 * @param[in] p_extend Pointer to the RHSB extended configuration.
 *
 * @return Pointer to the MSC Standard configuration.
 **********************************************************************************************************************/
static inline rhsb_msc_standard_cfg_t const * r_rhsb_msc_standard_cfg_get (rhsb_extended_cfg_t const * const p_extend)
{
    return (rhsb_msc_standard_cfg_t const *) p_extend->mode_cfg.p_cfg; /* PRQA S 0316 # Advisory R-11.5 */
}

/*******************************************************************************************************************//**
 * Shifts a configuration value into its register bit position and masks it to that field's width, so it can be
 * OR'd directly into a register-value accumulator.
 *
 * @param[in] value    Field value.
 * @param[in] mask     Field mask.
 * @param[in] position Field bit position.
 *
 * @return The value shifted and masked into its register field.
 **********************************************************************************************************************/
static inline uint32_t r_rhsb_field_prep (uint32_t const value, uint32_t const mask, uint32_t const position)
{
    return (value << position) & mask;
}

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
#if RHSB_CFG_PARAM_CHECKING_ENABLE
static fsp_err_t r_rhsb_cfg_validate(rhsb_cfg_t const * const p_cfg);
static fsp_err_t r_rhsb_msc_standard_embedded_cfg_validate(rhsb_msc_standard_cfg_t const * const p_msc_cfg);

#endif
static fsp_err_t r_rhsb_msc_standard_upstream_channels_validate(
    rhsb_msc_standard_upstream_frame_type_t const * const     p_frame_type,
    rhsb_msc_standard_upstream_stop_bit_t const * const       p_stop_bits,
    rhsb_msc_standard_upstream_input_polarity_t const * const p_polarity,
    rhsb_msc_standard_upstream_parity_t const * const         p_parity,
    rhsb_msc_standard_upstream_bit_rate_t const * const       p_bit_rate);
static fsp_err_t r_rhsb_state_transition(rhsb_instance_ctrl_t * const p_instance_ctrl, rhsb_state_t const target_state);
static void      r_rhsb_interrupt_cfg(rhsb_instance_ctrl_t * const p_instance_ctrl);
static void      r_rhsb_interrupt_disable(rhsb_instance_ctrl_t const * const p_instance_ctrl);
static void      r_rhsb_runtime_state_reset(rhsb_instance_ctrl_t * const p_instance_ctrl);
static void      r_rhsb_runtime_state_sync(rhsb_instance_ctrl_t * const p_instance_ctrl);
static void      r_rhsb_call_callback(rhsb_instance_ctrl_t const * const p_ctrl, rhsb_event_t const event);
static fsp_err_t r_rhsb_config(rhsb_instance_ctrl_t * const p_ctrl);
static fsp_err_t r_rhsb_downstream_preload(rhsb_instance_ctrl_t * const p_instance_ctrl,
                                           void const * const           p_data,
                                           uint32_t const               length);
static fsp_err_t r_rhsb_downstream_runtime_write(rhsb_instance_ctrl_t * const p_instance_ctrl,
                                                 void const * const           p_data,
                                                 uint32_t const               length);

/* MSC Plus */
static fsp_err_t r_rhsb_msc_plus_config(rhsb_instance_ctrl_t * const p_ctrl);
static void      r_rhsb_msc_plus_downstream_config(rhsb_instance_ctrl_t const * const p_ctrl);
static void      r_rhsb_msc_plus_upstream_config(rhsb_instance_ctrl_t const * const p_ctrl);
static fsp_err_t r_rhsb_msc_plus_start(rhsb_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t r_rhsb_msc_plus_stop(rhsb_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t r_rhsb_msc_plus_close(rhsb_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t r_rhsb_msc_plus_downstream_preload(rhsb_instance_ctrl_t const * const p_instance_ctrl,
                                                    void const * const                 p_data);
static fsp_err_t r_rhsb_msc_plus_downstream_write(rhsb_instance_ctrl_t * const p_instance_ctrl,
                                                  void const * const           p_data,
                                                  uint32_t const               length);
static fsp_err_t r_rhsb_msc_plus_downstream_command_write(rhsb_instance_ctrl_t * const p_instance_ctrl,
                                                          void const * const           p_command,
                                                          uint32_t const               length);
static fsp_err_t r_rhsb_msc_plus_upstream_read(rhsb_instance_ctrl_t * const p_instance_ctrl, void * const p_data);
static fsp_err_t r_rhsb_msc_plus_upstream_command_read(rhsb_instance_ctrl_t * const p_instance_ctrl,
                                                       void * const                 p_command);
static fsp_err_t r_rhsb_msc_plus_reconfiguration(rhsb_instance_ctrl_t * const         p_instance_ctrl,
                                                 rhsb_reconfiguration_t const * const p_reconfig);
static uint32_t r_rhsb_msc_plus_persistent_upstream_pic_mask(rhsb_instance_ctrl_t const * const p_instance_ctrl);
static uint32_t r_rhsb_msc_plus_persistent_downstream_pic_mask(rhsb_instance_ctrl_t const * const p_instance_ctrl);
static uint64_t r_rhsb_msc_plus_downstream_data_get(void const * const p_data,
                                                    uint32_t const     index,
                                                    uint32_t const     data_bit_len);
static uint32_t r_rhsb_msc_plus_downstream_command_get(void const * const p_command,
                                                       uint32_t const     command_index,
                                                       uint32_t const     command_bit_len);
static uint64_t r_rhsb_msc_plus_upstream_frame_get(R_RHSB0_Type const * const p_reg, uint32_t const total_bits);
static void     r_rhsb_msc_plus_downstream_frame_write(R_RHSB0_Type * const p_reg,
                                                       void const * const   p_data,
                                                       uint32_t const       frame_index,
                                                       uint32_t const       data_bit_len,
                                                       uint32_t const       cmd_bit_len,
                                                       uint32_t const       total_bits);

/* MSC Standard */
static fsp_err_t r_rhsb_msc_standard_config(rhsb_instance_ctrl_t * const p_ctrl);
static void      r_rhsb_msc_standard_downstream_config(rhsb_instance_ctrl_t const * const p_ctrl);
static void      r_rhsb_msc_standard_upstream_config(rhsb_instance_ctrl_t const * const p_ctrl);
static fsp_err_t r_rhsb_msc_standard_start(rhsb_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t r_rhsb_msc_standard_embedded_commands_load(rhsb_instance_ctrl_t const * const p_instance_ctrl);
static fsp_err_t r_rhsb_msc_standard_stop(rhsb_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t r_rhsb_msc_standard_close(rhsb_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t r_rhsb_msc_standard_reconfiguration(rhsb_instance_ctrl_t * const         p_instance_ctrl,
                                                     rhsb_reconfiguration_t const * const p_reconfig);
static uint32_t  r_rhsb_msc_standard_dec_data_bits_get(uint32_t const data_element_config, uint32_t const dfte_index);
static fsp_err_t r_rhsb_msc_standard_downstream_preload(rhsb_instance_ctrl_t const * const p_instance_ctrl,
                                                        void const * const                 p_data);
static fsp_err_t r_rhsb_msc_standard_downstream_write(rhsb_instance_ctrl_t * const p_instance_ctrl,
                                                      void const * const           p_data,
                                                      uint32_t const               length);
static fsp_err_t r_rhsb_msc_standard_downstream_command_write(rhsb_instance_ctrl_t * const p_instance_ctrl,
                                                              void const * const           p_command,
                                                              uint32_t const               length);
static fsp_err_t r_rhsb_msc_standard_upstream_read(rhsb_instance_ctrl_t * const p_instance_ctrl, void * const p_data);
static uint32_t  r_rhsb_msc_standard_ic_mask(rhsb_instance_ctrl_t const * const p_instance_ctrl);
static uint32_t  r_rhsb_msc_standard_data_bits_get(R_RHSB0_Type const * const p_reg, uint32_t const dfte_index);
static uint32_t  r_rhsb_msc_standard_dfte_count_get(R_RHSB0_Type const * const p_reg, uint32_t const period);
static uint32_t  r_rhsb_msc_standard_next_dfte_count(R_RHSB0_Type const * const p_reg, uint32_t const downstream_mode);
static uint32_t  r_rhsb_msc_standard_frame_bits_get(R_RHSB0_Type const * const p_reg, uint32_t const used_dfte_count);
static uint32_t  r_rhsb_msc_standard_buffer_bits_get(R_RHSB0_Type const * const p_reg, uint32_t const downstream_mode);
static bool      r_rhsb_msc_standard_frame_bits_valid(R_RHSB0_Type const * const p_reg,
                                                      uint32_t const             used_dfte_count,
                                                      uint32_t const             total_bits);
static void r_rhsb_msc_standard_downstream_frame_write(R_RHSB0_Type * const p_reg,
                                                       void const * const   p_data,
                                                       uint32_t const       frame_index,
                                                       uint32_t const       total_bits,
                                                       uint32_t const       used_dfte_count,
                                                       uint32_t const       buffer_bits);
static uint32_t r_rhsb_msc_standard_command_read(void const * const p_command,
                                                 uint32_t const     command_index,
                                                 uint32_t const     command_bit_len);
static bool     r_rhsb_msc_standard_command_request_next(rhsb_instance_ctrl_t * const p_instance_ctrl);
static void     r_rhsb_msc_standard_embedded_command_service(rhsb_instance_ctrl_t const * const p_instance_ctrl);
static uint32_t r_rhsb_msc_standard_decc_get(R_RHSB0_Type const * const p_reg, uint32_t const dfte_index);

/* ISR process */
static void     r_rhsb_msc_standard_downstream_data_isr_process(rhsb_instance_ctrl_t * const p_instance_ctrl);
static void     r_rhsb_msc_plus_downstream_data_isr_process(rhsb_instance_ctrl_t * const p_instance_ctrl);
static void     r_rhsb_msc_standard_downstream_command_isr_process(rhsb_instance_ctrl_t * const p_instance_ctrl);
static void     r_rhsb_msc_plus_downstream_command_isr_process(rhsb_instance_ctrl_t * const p_instance_ctrl);
static void     r_rhsb_msc_standard_downstream_emergency_isr_process(rhsb_instance_ctrl_t * const p_instance_ctrl);
static void     r_rhsb_msc_plus_downstream_emergency_isr_process(rhsb_instance_ctrl_t * const p_instance_ctrl);
static void     r_rhsb_msc_standard_upstream_data_isr_process(rhsb_instance_ctrl_t * const p_instance_ctrl);
static void     r_rhsb_msc_plus_upstream_data_isr_process(rhsb_instance_ctrl_t * const p_instance_ctrl);
static void     r_rhsb_msc_standard_upstream_data_received_isr_process(rhsb_instance_ctrl_t * const p_instance_ctrl);
static void     r_rhsb_msc_plus_upstream_command_isr_process(rhsb_instance_ctrl_t * const p_instance_ctrl);
static void     r_rhsb_msc_standard_upstream_error_isr_process(rhsb_instance_ctrl_t * const p_instance_ctrl);
static void     r_rhsb_msc_plus_upstream_error_isr_process(rhsb_instance_ctrl_t * const p_instance_ctrl);
static uint32_t r_rhsb_msc_plus_upstream_error_flags_get(uint32_t const   status_reg,
                                                         uint32_t const   pic_reg,
                                                         uint32_t * const p_clear_flags);
static void r_rhsb_msc_plus_upstream_error_callback(rhsb_instance_ctrl_t * const p_instance_ctrl,
                                                    uint32_t const               error_flags);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

/* PRQA S 3449, 3451 ++ # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
BSP_INTERRUPT_ATTRIBUTE void rhsb_int_line0_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rhsb_int_line1_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rhsb_int_line2_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rhsb_int_line5_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rhsb_int_line3_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rhsb_int_line4_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rhsb_int_line6_isr(void);
BSP_INTERRUPT_ATTRIBUTE void rhsb_int_line7_isr(void);

/* PRQA S 3449, 3451 -- */

/*******************************************************************************************************************//**
 * @addtogroup RHSB
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/

/* PRQA S 1502, 3635 ++ # Advisory R-2.8 & Advisory R-17.12 */
/** RHSB implementation of RHSB Driver */
const rhsb_api_t g_rhsb_on_rhsb =
{
    .open                   = R_RHSB_Open,
    .start                  = R_RHSB_Start,
    .stop                   = R_RHSB_Stop,
    .reconfiguration        = R_RHSB_Reconfiguration,
    .downstreamWrite        = R_RHSB_DownstreamWrite,
    .downstreamCommandWrite = R_RHSB_DownstreamCommandWrite,
    .upstreamCommandRead    = R_RHSB_UpstreamCommandRead,
    .upstreamRead           = R_RHSB_UpstreamRead,
    .callbackSet            = R_RHSB_CallbackSet,
    .close                  = R_RHSB_Close,
};

/* PRQA S 1502, 3635 -- */

/***********************************************************************************************************************
 * Public API Functions
 **********************************************************************************************************************/

/* PRQA S 0662 ++ # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
/* PRQA S 1257 ++ # DP_MSR_R-10.3_UC1 */
/* PRQA S 1505 ++ # Advisory R-8.7 */

/*******************************************************************************************************************//**
 * Opens the RHSB driver and initializes the hardware.
 *
 * @param[in] p_api_ctrl Pointer to driver control structure.
 * @param[in] p_cfg      Pointer to driver configuration structure.
 *
 * @retval FSP_SUCCESS              Driver opened successfully.
 * @retval FSP_ERR_ASSERTION        p_api_ctrl or p_cfg or p_extend is NULL.
 * @retval FSP_ERR_ALREADY_OPEN     The driver has already been opened.
 * @retval FSP_ERR_INVALID_ARGUMENT Channel is unavailable, embedded-command geometry is invalid, or MSC Standard
 *                                  loopback divider settings do not match the required test-mode ratio.
 * @retval FSP_ERR_TIMEOUT          Hardware state transition timed out.
 **********************************************************************************************************************/
fsp_err_t R_RHSB_Open (rhsb_ctrl_t * const p_api_ctrl, rhsb_cfg_t const * const p_cfg)
{
#if RHSB_CFG_PARAM_CHECKING_ENABLE

    /* Reject a NULL control block, NULL configuration, or a configuration missing its protocol extension. */
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
#endif

    fsp_err_t              err    = FSP_SUCCESS;
    rhsb_instance_ctrl_t * p_ctrl = (rhsb_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    /* Reject a second Open on an already-open instance. */
    FSP_ERROR_RETURN(RHSB_OPEN != p_ctrl->open, FSP_ERR_ALREADY_OPEN);

#if RHSB_CFG_PARAM_CHECKING_ENABLE

    /* Validate the channel number and protocol-specific sub-configuration before touching hardware. */
    err = r_rhsb_cfg_validate(p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#endif

    /* Seed the control block: bind the configuration and register base, install the user callback, and clear
     * every runtime data/command transfer and cache field to a known idle state. */
    p_ctrl->p_cfg             = p_cfg;
    p_ctrl->p_rhsb_reg        = r_rhsb_base_reg_get(p_cfg->channel);
    p_ctrl->p_callback        = p_cfg->p_callback;
    p_ctrl->p_callback_memory = NULL;
    p_ctrl->p_context         = p_cfg->p_context;
    p_ctrl->started           = false;
    p_ctrl->rhsb_state        = RHSB_STATE_RESET;

    /* Downstream data transfer state. */
    p_ctrl->p_data_tx_buffer   = NULL;
    p_ctrl->data_count         = 0U;
    p_ctrl->data_tx_count      = 0U;
    p_ctrl->data_tx_busy       = false;
    p_ctrl->data_tx_no_overlap = false;

    /* Downstream command transfer state. */
    p_ctrl->p_command_tx_buffer = NULL;
    p_ctrl->command_count       = 0U;
    p_ctrl->command_tx_count    = 0U;
    p_ctrl->cmd_bit_length      = 0U;
    p_ctrl->command_tx_busy     = false;

    /* Upstream data reception state. */
    p_ctrl->upstream_rx_data       = 0ULL;
    p_ctrl->upstream_rx_data_bytes = 0U;
    p_ctrl->upstream_rx_ready      = false;
    p_ctrl->data_rx_count          = 0U;

    /* Upstream command reception state. */
    p_ctrl->upstream_command           = 0U;
    p_ctrl->upstream_command_bit_len   = 0U;
    p_ctrl->upstream_command_available = false;

    /* Emergency handling state. */
    p_ctrl->emergency_pending = false;

    /* Program the protocol-specific configuration registers, taking the hardware through RESET first if the
     * protocol mode is changing. */
    err = r_rhsb_config(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Enable the BSP interrupt lines this configuration declares. */
    r_rhsb_interrupt_cfg(p_ctrl);

    /* Capture the state hardware actually landed in after configuration. Nontrivial cast: the GC.OPS register
     * field encodes exactly the rhsb_state_t enumeration values. */
    p_ctrl->rhsb_state = (rhsb_state_t) p_ctrl->p_rhsb_reg->GC_b.OPS; /* PRQA S 4342 # Advisory R-10.5 */

    /* Mark the instance open only after every prior step has succeeded. */
    p_ctrl->open = RHSB_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * Starts the RHSB module.
 *
 * This function transitions the module from the CONFIG state to the ACTIVE/TEST state and enables downstream
 * transmission and/or upstream reception, using the sequence for the configured protocol mode.
 *
 * @param[in] p_ctrl Pointer to the control block for the RHSB channel.
 *
 * @retval FSP_SUCCESS          Module started successfully.
 * @retval FSP_ERR_ASSERTION    p_ctrl, p_cfg, p_rhsb_reg, or p_extend is NULL (parameter checking enabled).
 * @retval FSP_ERR_NOT_OPEN     The module has not been opened (parameter checking enabled).
 * @retval FSP_ERR_IN_USE       The module is already started, or an enabled embedded-command register is not empty.
 * @retval FSP_ERR_INVALID_MODE Hardware is not in the CONFIG state that Start can handle.
 * @retval FSP_ERR_TIMEOUT      Hardware state transition timed out.
 **********************************************************************************************************************/
fsp_err_t R_RHSB_Start (rhsb_ctrl_t * const p_ctrl)
{
#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
#endif
    fsp_err_t              err             = FSP_SUCCESS;
    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if RHSB_CFG_PARAM_CHECKING_ENABLE

    /* Driver must be open, with a valid configuration, register base, and protocol extension. */
    FSP_ERROR_RETURN(RHSB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_rhsb_reg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
#endif

    /* Reject a second Start while the module is already running. */
    FSP_ERROR_RETURN(false == p_instance_ctrl->started, FSP_ERR_IN_USE);

    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Dispatch the hardware start sequence to the selected protocol. */
    if (RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode)
    {
        err = r_rhsb_msc_plus_start(p_instance_ctrl);
    }
    else
    {
        err = r_rhsb_msc_standard_start(p_instance_ctrl);
    }

    /* Only latch the started flag once the hardware transition actually succeeded. */
    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->started = true;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Stops upstream reception and downstream transmission, and returns the driver state to CONFIG.
 *
 * @param[in] p_ctrl Pointer to the control block.
 *
 * @retval FSP_SUCCESS           Channels stopped successfully.
 * @retval FSP_ERR_ASSERTION     p_ctrl, p_cfg, p_extend, or p_rhsb_reg is NULL (parameter checking enabled).
 * @retval FSP_ERR_NOT_OPEN      Driver is not open.
 * @retval FSP_ERR_INVALID_STATE The module is not started.
 * @retval FSP_ERR_IN_USE        A transfer, unread cached receive data, or DMA-owned operation is active.
 * @retval FSP_ERR_INVALID_MODE  Current state is invalid.
 * @retval FSP_ERR_TIMEOUT       Hardware state transition timed out.
 **********************************************************************************************************************/
fsp_err_t R_RHSB_Stop (rhsb_ctrl_t * const p_ctrl)
{
#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
#endif

    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ASSERT(NULL != p_instance_ctrl->p_rhsb_reg);
#endif
    FSP_ERROR_RETURN(RHSB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    /* Stop only applies to a running module. */
    FSP_ERROR_RETURN(true == p_instance_ctrl->started, FSP_ERR_INVALID_STATE);

    /* Reject Stop while a downstream data or command transmission is still in flight. */
    FSP_ERROR_RETURN(false == p_instance_ctrl->data_tx_busy, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(false == p_instance_ctrl->command_tx_busy, FSP_ERR_IN_USE);

    /* Reject Stop while received data or a command sits unread in the cache, so the caller cannot silently
     * lose it. */
    FSP_ERROR_RETURN(false == p_instance_ctrl->upstream_rx_ready, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(false == p_instance_ctrl->upstream_command_available, FSP_ERR_IN_USE);

    rhsb_cfg_t const          * p_cfg    = p_instance_ctrl->p_cfg;
    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    fsp_err_t err = FSP_SUCCESS;

    /* Dispatch the hardware stop sequence to the selected protocol. */
    if (RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode)
    {
        err = r_rhsb_msc_plus_stop(p_instance_ctrl);
    }
    else
    {
        err = r_rhsb_msc_standard_stop(p_instance_ctrl);
    }

    /* On success, record the CONFIG state for the stopped protocol and release the started latch so the module
     * can be started again. */
    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->rhsb_state = (RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode) ?
                                      RHSB_STATE_CONFIG : RHSB_STATE_MSC_CONFIG;
        p_instance_ctrl->started = false;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Reconfigures command and data bit lengths for the downstream and/or upstream channels dynamically.
 *
 * @param[in] p_ctrl     Pointer to the control block.
 * @param[in] p_reconfig Pointer to the reconfiguration settings.
 *
 * @retval FSP_SUCCESS              Reconfiguration completed successfully.
 * @retval FSP_ERR_ASSERTION        p_ctrl, p_reconfig, p_cfg, p_extend, or p_rhsb_reg is NULL (checking enabled).
 * @retval FSP_ERR_NOT_OPEN         Driver is not open.
 * @retval FSP_ERR_UNSUPPORTED      Selected protocol does not support this API.
 * @retval FSP_ERR_INVALID_MODE     Reconfiguration target is not enabled or hardware state is invalid.
 * @retval FSP_ERR_IN_USE           Runtime transfer or unread cached data is active.
 * @retval FSP_ERR_INVALID_ARGUMENT Reconfiguration target flags are false, or configured bit widths are invalid.
 * @retval FSP_ERR_TIMEOUT          Transmission stop timed out.
 **********************************************************************************************************************/
fsp_err_t R_RHSB_Reconfiguration (rhsb_ctrl_t * const p_ctrl, void const * const p_reconfig)
{
#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_reconfig);
#endif

    /* The API passes the reconfiguration payload as an opaque void const *; recover the concrete type. */
    rhsb_reconfiguration_t const * const p_reconfig_cfg = (rhsb_reconfiguration_t const *) p_reconfig; /* PRQA S 0316 # Advisory R-11.5 */

    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) p_ctrl;                          /* PRQA S 0316 # Advisory R-11.5 */

#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ASSERT(NULL != p_instance_ctrl->p_rhsb_reg);
#endif

    /* At least one direction must be selected for reconfiguration. */
    FSP_ERROR_RETURN((true == p_reconfig_cfg->reconfigure_downstream) ||
                     (true == p_reconfig_cfg->reconfigure_upstream),
                     FSP_ERR_INVALID_ARGUMENT);

    FSP_ERROR_RETURN(RHSB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    /* Changing bit widths mid-transfer or mid-cache would corrupt in-flight or unread data. */
    FSP_ERROR_RETURN(false == p_instance_ctrl->data_tx_busy, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(false == p_instance_ctrl->command_tx_busy, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(false == p_instance_ctrl->upstream_rx_ready, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(false == p_instance_ctrl->upstream_command_available, FSP_ERR_IN_USE);

    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    fsp_err_t err = FSP_SUCCESS;

    /* Dispatch to the protocol-specific reconfiguration routine. */
    if (RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode)
    {
        err = r_rhsb_msc_plus_reconfiguration(p_instance_ctrl, p_reconfig_cfg);
    }
    else if (RHSB_PROTOCOL_MODE_MSC_STANDARD == p_extend->protocol_mode)
    {
        err = r_rhsb_msc_standard_reconfiguration(p_instance_ctrl, p_reconfig_cfg);
    }
    else
    {
        err = FSP_ERR_UNSUPPORTED;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Writes a data array to the downstream data registers.
 *
 * If called before Start, this API preloads one frame and does not start transmission, set busy state, enable
 * transaction interrupts, or call back. If called after Start, this API queues a runtime write and reports
 * completion through RHSB_EVENT_DOWNSTREAM_DATA_TX_COMPLETE.
 *
 * @param[in] p_ctrl Pointer to the control block.
 * @param[in] p_data Pointer to TX source data. Each array element is one logical downstream payload frame. MSC Plus
 *                   uses the configured downstream data-bit count; MSC Standard uses the total width of the active
 *                   downstream frame transmission elements. Element type is
 *                   uint8_t for 1..8 bits, uint16_t for 9..16 bits, uint32_t for 17..32 bits, or uint64_t for
 *                   33..64 bits. MSC Standard multi-period mode uses one fixed element type selected from the larger
 *                   of the period-0 and period-1 payload widths.
 * @param[in] length Number of frames to write. Preload before Start accepts exactly one frame.
 *
 * @retval FSP_SUCCESS              Transmission initiated successfully.
 * @retval FSP_ERR_ASSERTION        p_ctrl, p_data, p_cfg, p_extend, or p_rhsb_reg is NULL (checking enabled).
 * @retval FSP_ERR_NOT_OPEN         Driver is not open.
 * @retval FSP_ERR_UNSUPPORTED      The selected protocol or Standard downstream mode is unsupported.
 * @retval FSP_ERR_INVALID_ARGUMENT length is 0.
 * @retval FSP_ERR_INVALID_MODE     Downstream is disabled or state is invalid.
 * @retval FSP_ERR_IN_USE           Downstream transmission is busy or registers locked.
 * @retval FSP_ERR_INVALID_SIZE     Configured downstream data bit width is invalid.
 **********************************************************************************************************************/
fsp_err_t R_RHSB_DownstreamWrite (rhsb_ctrl_t * const p_ctrl, void const * p_data, uint32_t const length)
{
#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_data);
#endif

    FSP_ERROR_RETURN(0U != length, FSP_ERR_INVALID_ARGUMENT);

    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(RHSB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ASSERT(NULL != p_instance_ctrl->p_rhsb_reg);
#endif

    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(true == p_extend->enable_downstream, FSP_ERR_INVALID_MODE);

    /* Reject an overlapping data or command transmission. */
    FSP_ERROR_RETURN(false == p_instance_ctrl->data_tx_busy, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(false == p_instance_ctrl->command_tx_busy, FSP_ERR_IN_USE);

    fsp_err_t err;

    /* Before Start, take the CONFIG-state preload path; after Start, take the runtime write path. */
    if (false == p_instance_ctrl->started)
    {
        err = r_rhsb_downstream_preload(p_instance_ctrl, p_data, length);
    }
    else
    {
        err = r_rhsb_downstream_runtime_write(p_instance_ctrl, p_data, length);
    }

    return err;
}

/*******************************************************************************************************************//**
 * Initiates a downstream command transmission sequence.
 *
 * @param[in] p_ctrl    Pointer to the control block.
 * @param[in] p_command Pointer to the downstream command source buffer.
 * @param[in] length    Number of commands to transmit.
 *
 * @retval FSP_SUCCESS              Transmission initiated successfully.
 * @retval FSP_ERR_ASSERTION        p_ctrl, p_command, p_cfg, p_extend, or p_rhsb_reg is NULL (checking enabled).
 * @retval FSP_ERR_NOT_OPEN         Driver is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT length is 0.
 * @retval FSP_ERR_INVALID_STATE    The module is not started.
 * @retval FSP_ERR_INVALID_MODE     Not in ACTIVE/TEST state, the command field is absent, or downstream is disabled.
 * @retval FSP_ERR_INVALID_SIZE     Configured downstream command bit length is invalid.
 * @retval FSP_ERR_IN_USE           Command transmission request is busy.
 * @retval FSP_ERR_UNSUPPORTED      The mode or command transmit interrupt is unavailable.
 **********************************************************************************************************************/
fsp_err_t R_RHSB_DownstreamCommandWrite (rhsb_ctrl_t * const p_ctrl, void const * const p_command,
                                         uint32_t const length)
{
#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_command);
#endif

    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(0U != length, FSP_ERR_INVALID_ARGUMENT);

    FSP_ERROR_RETURN(RHSB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ASSERT(NULL != p_instance_ctrl->p_rhsb_reg);
#endif

    /* Command transmission is only meaningful after Start. */
    FSP_ERROR_RETURN(true == p_instance_ctrl->started, FSP_ERR_INVALID_STATE);

    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(true == p_extend->enable_downstream, FSP_ERR_INVALID_MODE);

    /* Reject an overlapping command or data transmission. */
    FSP_ERROR_RETURN(false == p_instance_ctrl->command_tx_busy, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(false == p_instance_ctrl->data_tx_busy, FSP_ERR_IN_USE);

    fsp_err_t err;

    /* Dispatch to the protocol-specific command-write routine. */
    if (RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode)
    {
        err = r_rhsb_msc_plus_downstream_command_write(p_instance_ctrl, p_command, length);
    }
    else
    {
        err = r_rhsb_msc_standard_downstream_command_write(p_instance_ctrl, p_command, length);
    }

    return err;
}

/*******************************************************************************************************************//**
 * Reads the latest received upstream data frame.
 *
 * @param[in]  p_ctrl Pointer to the control block.
 * @param[out] p_data Pointer to the destination data buffer. For MSC Standard, this buffer receives the latest
 *                    cached upstream data payload as 1 byte for an 8-bit frame or 2 little-endian bytes for a
 *                    12-bit frame.
 *
 * @retval FSP_SUCCESS           Data read successfully.
 * @retval FSP_ERR_ASSERTION     p_ctrl, p_data, p_cfg, p_extend, or p_rhsb_reg is NULL (checking enabled).
 * @retval FSP_ERR_NOT_OPEN      Driver is not open.
 * @retval FSP_ERR_INVALID_STATE The module is not started.
 * @retval FSP_ERR_UNSUPPORTED   The selected protocol or DMA receive mode is unsupported.
 * @retval FSP_ERR_INVALID_MODE  Upstream engine is disabled.
 * @retval FSP_ERR_INVALID_SIZE  Configured upstream data bit width is invalid.
 * @retval FSP_ERR_NOT_FOUND     No new data available.
 **********************************************************************************************************************/
fsp_err_t R_RHSB_UpstreamRead (rhsb_ctrl_t * const p_ctrl, void * const p_data)
{
#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_data);
#endif

    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(RHSB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    /* Reading is only meaningful once the module is running. */
    FSP_ERROR_RETURN(true == p_instance_ctrl->started, FSP_ERR_INVALID_STATE);

#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ASSERT(NULL != p_instance_ctrl->p_rhsb_reg);
#endif

    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(true == p_extend->enable_upstream, FSP_ERR_INVALID_MODE);

    fsp_err_t err;

    /* Dispatch to the protocol-specific upstream data read routine. */
    if (RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode)
    {
        err = r_rhsb_msc_plus_upstream_read(p_instance_ctrl, p_data);
    }
    else
    {
        err = r_rhsb_msc_standard_upstream_read(p_instance_ctrl, p_data);
    }

    return err;
}

/*******************************************************************************************************************//**
 * Reads the latest received upstream command frame.
 *
 * @param[in]  p_ctrl    Pointer to the control block.
 * @param[out] p_command Pointer to the destination command storage.
 *
 * @retval FSP_SUCCESS           Command read successfully.
 * @retval FSP_ERR_ASSERTION     p_ctrl, p_command, p_cfg, p_extend, or p_rhsb_reg is NULL (checking enabled).
 * @retval FSP_ERR_NOT_OPEN      Driver is not open.
 * @retval FSP_ERR_INVALID_STATE The module is not started.
 * @retval FSP_ERR_INVALID_MODE  Upstream engine is disabled.
 * @retval FSP_ERR_UNSUPPORTED   The selected protocol has no upstream command receive path.
 * @retval FSP_ERR_NOT_FOUND     No new command available.
 * @retval FSP_ERR_INVALID_SIZE  Configured upstream command bit length is invalid.
 **********************************************************************************************************************/
fsp_err_t R_RHSB_UpstreamCommandRead (rhsb_ctrl_t * const p_ctrl, void * const p_command)
{
#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_command);
#endif

    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(RHSB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(true == p_instance_ctrl->started, FSP_ERR_INVALID_STATE);

#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg);
    FSP_ASSERT(NULL != p_instance_ctrl->p_cfg->p_extend);
    FSP_ASSERT(NULL != p_instance_ctrl->p_rhsb_reg);
#endif

    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(true == p_extend->enable_upstream, FSP_ERR_INVALID_MODE);

    fsp_err_t err = FSP_ERR_UNSUPPORTED;

    /* Only MSC Plus has an upstream command receive path; MSC Standard has no command channel to read. */
    if (RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode)
    {
        err = r_rhsb_msc_plus_upstream_command_read(p_instance_ctrl, p_command);
    }

    return err;
}

/*******************************************************************************************************************//**
 * Sets the user callback function.
 *
 * This API updates the callback function, callback context, and optional callback memory used by RHSB events.
 *
 * @param[in]     p_ctrl            Pointer to the control block.
 * @param[in]     p_callback        Callback function to register. Set to NULL to disable callbacks.
 * @param[in]     p_context         User context passed to the callback.
 * @param[in,out] p_callback_memory Optional memory for callback arguments. Can be NULL.
 *
 * @retval FSP_SUCCESS       Callback configuration updated successfully.
 * @retval FSP_ERR_ASSERTION p_ctrl is NULL (parameter checking enabled).
 * @retval FSP_ERR_NOT_OPEN  Driver is not opened.
 **********************************************************************************************************************/
fsp_err_t R_RHSB_CallbackSet (rhsb_ctrl_t * const          p_ctrl,
                              void (                     * p_callback)(rhsb_callback_args_t * p_args),
                              void const * const           p_context,
                              rhsb_callback_args_t * const p_callback_memory)
{
#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
#endif

    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(RHSB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);

    /* Update the callback function, its context, and its optional argument-storage pointer. Passing NULL for
     * p_callback disables event delivery. */
    p_instance_ctrl->p_callback = p_callback;

    /* The control block stores the context as non-const so it can be passed back to the callback; the caller
     * retains ownership and the driver never modifies the pointed-to data (deliberate const removal). */
    p_instance_ctrl->p_context = (void *) p_context; /* PRQA S 0311 # DP_MSR_R-11.8_UC1 */

    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes the RHSB driver, disables interrupts, and resets the control structure.
 *
 * @param[in] p_ctrl Pointer to the control block.
 *
 * @retval FSP_SUCCESS          Driver closed successfully.
 * @retval FSP_ERR_ASSERTION    p_ctrl, p_rhsb_reg, p_cfg, or p_extend is NULL (parameter checking enabled).
 * @retval FSP_ERR_NOT_OPEN     Driver is not open (parameter checking enabled).
 * @retval FSP_ERR_INVALID_MODE Hardware state is not valid for the selected protocol close flow.
 * @retval FSP_ERR_IN_USE       DMA ownership is enabled while hardware is active.
 * @retval FSP_ERR_UNSUPPORTED  Protocol mode is not supported.
 * @retval FSP_ERR_TIMEOUT      Hardware engine stop timed out.
 **********************************************************************************************************************/
fsp_err_t R_RHSB_Close (rhsb_ctrl_t * const p_ctrl)
{
#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
#endif

    fsp_err_t              err             = FSP_SUCCESS;
    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ERROR_RETURN(RHSB_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    rhsb_cfg_t const          * p_cfg = p_instance_ctrl->p_cfg;
    rhsb_extended_cfg_t const * p_extend;

#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl->p_rhsb_reg);
    FSP_ASSERT(NULL != p_cfg);
#endif
    p_extend = (rhsb_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_extend);
#endif

    /* Dispatch the hardware close/drain sequence to the selected protocol. */
    if (RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode)
    {
        err = r_rhsb_msc_plus_close(p_instance_ctrl);
    }
    else if (RHSB_PROTOCOL_MODE_MSC_STANDARD == p_extend->protocol_mode)
    {
        err = r_rhsb_msc_standard_close(p_instance_ctrl);
    }
    else
    {
        err = FSP_ERR_UNSUPPORTED;
    }

    /* Leave the control block untouched if the hardware close failed, so the driver stays open and usable. */
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Hardware is stopped; tear down interrupts and reset every control-block field back to the not-open state. */
    r_rhsb_interrupt_disable(p_instance_ctrl);
    r_rhsb_runtime_state_reset(p_instance_ctrl);
    p_instance_ctrl->p_callback        = NULL;
    p_instance_ctrl->p_callback_memory = NULL;
    p_instance_ctrl->p_context         = NULL;
    p_instance_ctrl->p_cfg             = NULL;
    p_instance_ctrl->p_rhsb_reg        = NULL;
    p_instance_ctrl->rhsb_state        = RHSB_STATE_RESET;
    p_instance_ctrl->open              = 0U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup RHSB)
 **********************************************************************************************************************/

/* PRQA S 1505 -- */

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

#if RHSB_CFG_PARAM_CHECKING_ENABLE

/*******************************************************************************************************************//**
 * Validates the common RHSB configuration and the selected protocol extension before Open changes driver state.
 *
 * @param[in] p_cfg Pointer to the RHSB configuration.
 *
 * @retval FSP_SUCCESS              Configuration is valid.
 * @retval FSP_ERR_ASSERTION        Required protocol configuration is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT A configuration value is invalid or inconsistent.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_cfg_validate (rhsb_cfg_t const * const p_cfg)
{
    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* The unit population is device-specific and not necessarily contiguous (e.g. only RHSB0/RHSB3 exist on some
     * variants), so validate the requested channel against the per-channel implemented-unit mask. The channel
     * index must be representable in the mask before forming the selector to avoid an undefined shift. */
    FSP_ERROR_RETURN(RHSB_CHANNEL_MASK_WIDTH > p_cfg->channel, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(0U != (RHSB_VALID_CHANNEL_MASK & (1UL << p_cfg->channel)), FSP_ERR_INVALID_ARGUMENT);

    if (RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode)
    {
        rhsb_msc_plus_cfg_t const * p_msc_plus_cfg = r_rhsb_msc_plus_cfg_get(p_extend);

        FSP_ASSERT(NULL != p_msc_plus_cfg);

        /* Each enabled direction must supply its full set of three sub-configuration structures. */
        if (p_extend->enable_downstream)
        {
            FSP_ASSERT(NULL != p_msc_plus_cfg->p_downstream_cfg);
            FSP_ASSERT(NULL != p_msc_plus_cfg->p_downstream_device_cfg);
            FSP_ASSERT(NULL != p_msc_plus_cfg->p_downstream_command_cfg);
        }

        if (p_extend->enable_upstream)
        {
            FSP_ASSERT(NULL != p_msc_plus_cfg->p_upstream_cfg);
            FSP_ASSERT(NULL != p_msc_plus_cfg->p_upstream_device_cfg);
            FSP_ASSERT(NULL != p_msc_plus_cfg->p_upstream_command_cfg);
        }
    }
    else if (RHSB_PROTOCOL_MODE_MSC_STANDARD == p_extend->protocol_mode)
    {
        rhsb_msc_standard_cfg_t const * p_msc_cfg = r_rhsb_msc_standard_cfg_get(p_extend);

        FSP_ASSERT(NULL != p_msc_cfg);

        /* Fields stored as (count - 1) must be at least 1 at the API boundary; a value of 0 would underflow to the
         * all-ones field value after the "- 1U" in the config path and silently program the maximum instead. */
        FSP_ERROR_RETURN(p_msc_cfg->repetition_period >= 1U, FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_msc_cfg->passive_length >= 1U, FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_msc_cfg->sequence_length >= 1U, FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(p_msc_cfg->command_bit_count >= 1U, FSP_ERR_INVALID_ARGUMENT);

        /* Embedded-command geometry only needs checking when downstream is enabled. */
        if (p_extend->enable_downstream)
        {
            fsp_err_t const err = r_rhsb_msc_standard_embedded_cfg_validate(p_msc_cfg);

            FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
        }

        if (RHSB_LOOPBACK_ENABLE == p_extend->loopback_mode)
        {
            /* Test mode requires the downstream divider fPE/8 (DCR.DBR = 7) and both upstream channels at the
             * downstream rate (UCC.UBRv = 0). See hardware manual section 27.5.2.4, Test Mode Operation. */
            FSP_ERROR_RETURN(RHSB_MSC_STANDARD_LOOPBACK_DBR == p_msc_cfg->bit_rate, FSP_ERR_INVALID_ARGUMENT);
            FSP_ERROR_RETURN(RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_1 == p_msc_cfg->upstream_bit_rate[0],
                             FSP_ERR_INVALID_ARGUMENT);
            FSP_ERROR_RETURN(RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_1 == p_msc_cfg->upstream_bit_rate[1],
                             FSP_ERR_INVALID_ARGUMENT);
        }
    }
    else
    {

        /* Neither MSC Plus nor MSC Standard was selected. */
        return FSP_ERR_INVALID_ARGUMENT;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Validates the MSC Standard embedded-command geometry, payload size, and DEBA source assignments.
 *
 * @param[in] p_msc_cfg Pointer to the MSC Standard configuration.
 *
 * @retval FSP_SUCCESS              Embedded-command configuration is valid.
 * @retval FSP_ERR_INVALID_ARGUMENT A field is out of range or cross-field requirements are not met.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_standard_embedded_cfg_validate (rhsb_msc_standard_cfg_t const * const p_msc_cfg)
{
    /* Check each of the four embedded-command slots (DECC0..DECC3) independently. */
    for (uint32_t slot = 0U; slot < RHSB_MSC_STANDARD_DFTE_SLOT_COUNT; slot++)
    {
        /* Extract this slot's embedded-command enable count (DENB) and start position (DEP) from its DECCw
         * register value, the data-element width (NDBw + 1) it must fit inside, and its configured command
         * payload size in bits. */
        uint32_t const decc = p_msc_cfg->embedded_command_config[slot];
        uint32_t const denb = (decc & R_RHSB0_DECC0_DENB_Msk) >> R_RHSB0_DECC0_DENB_Pos;
        uint32_t const dep  = (decc & R_RHSB0_DECC0_DEP_Msk) >> R_RHSB0_DECC0_DEP_Pos;
        uint32_t const ndb  = ((p_msc_cfg->data_element_config >>
                                (RHSB_MSC_STANDARD_DEC_ELEMENT_MSB_SHIFT -
                                 (RHSB_MSC_STANDARD_DEC_ELEMENT_FIELD_BITS * slot))) &
                               RHSB_MSC_STANDARD_NDB_FIELD_MASK) + 1U;
        uint32_t const size = p_msc_cfg->embedded_command_size[slot];

        FSP_ERROR_RETURN(0U == (decc & ~RHSB_MSC_STANDARD_DECC_CFG_MASK), FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(RHSB_MSC_STANDARD_DENB_MAX >= denb, FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((dep + denb) <= ndb, FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(RHSB_COMMAND_BITS_MAX >= size, FSP_ERR_INVALID_ARGUMENT);

        if (0U == denb)
        {
            /* An embedded command that occupies zero bits must not declare a nonzero payload size. */
            FSP_ERROR_RETURN(0U == size, FSP_ERR_INVALID_ARGUMENT);
        }
        else
        {
            /* A nonzero embedded command must have a nonzero size that divides evenly across its enabled bits. */
            FSP_ERROR_RETURN((0U < size) && (0U == (size % denb)), FSP_ERR_INVALID_ARGUMENT);

            /* Every bit position the embedded command occupies must select the DFTE register as its data
             * source (encoding 3), not the timer input. */
            for (uint32_t bit = dep; bit < (dep + denb); bit++)
            {
                uint32_t const source = (p_msc_cfg->data_source_configuration[slot] >>
                                         (RHSB_MSC_STANDARD_DATA_SRC_FIELD_BITS * bit)) &
                                        RHSB_MSC_STANDARD_DATA_SRC_MASK;

                FSP_ERROR_RETURN(RHSB_MSC_STANDARD_DATA_SRC_DFTE == source, FSP_ERR_INVALID_ARGUMENT);
            }
        }
    }

    return FSP_SUCCESS;
}

#endif

/*******************************************************************************************************************//**
 * Validates MSC Standard upstream channel encodings.
 *
 * @param[in] p_frame_type Upstream frame type array.
 * @param[in] p_stop_bits  Upstream stop-bit array.
 * @param[in] p_polarity   Upstream polarity array.
 * @param[in] p_parity     Upstream parity array.
 * @param[in] p_bit_rate   Upstream bit-rate array.
 *
 * @retval FSP_SUCCESS              Encodings are valid.
 * @retval FSP_ERR_INVALID_ARGUMENT An encoding is invalid.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_standard_upstream_channels_validate (
    rhsb_msc_standard_upstream_frame_type_t const * const     p_frame_type,
    rhsb_msc_standard_upstream_stop_bit_t const * const       p_stop_bits,
    rhsb_msc_standard_upstream_input_polarity_t const * const p_polarity,
    rhsb_msc_standard_upstream_parity_t const * const         p_parity,
    rhsb_msc_standard_upstream_bit_rate_t const * const       p_bit_rate)
{
    /* Check both upstream channels (0 and 1) against their respective field widths. */
    for (uint32_t channel = 0U; channel < RHSB_MSC_STANDARD_UPSTREAM_CHANNEL_COUNT; channel++)
    {
        FSP_ERROR_RETURN(RHSB_MSC_STANDARD_UPSTREAM_FIELD_MAX >= (uint32_t) p_frame_type[channel],
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(RHSB_MSC_STANDARD_UPSTREAM_FIELD_MAX >= (uint32_t) p_stop_bits[channel],
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(RHSB_MSC_STANDARD_UPSTREAM_FIELD_MAX >= (uint32_t) p_polarity[channel],
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(RHSB_MSC_STANDARD_UPSTREAM_FIELD_MAX >= (uint32_t) p_parity[channel],
                         FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_MAX >= (uint32_t) p_bit_rate[channel],
                         FSP_ERR_INVALID_ARGUMENT);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Requests an RHSB hardware state transition.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 * @param[in]     target_state    Target RHSB state.
 *
 * @retval FSP_SUCCESS     Transition completed.
 * @retval FSP_ERR_TIMEOUT Hardware did not acknowledge the state transition.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_state_transition (rhsb_instance_ctrl_t * const p_instance_ctrl, rhsb_state_t const target_state)
{
    R_RHSB0_Type * p_reg         = p_instance_ctrl->p_rhsb_reg;
    uint32_t       current_state = (uint32_t) p_reg->GC_b.OPS;
    uint32_t       timeout_count;

    /* Already in the requested state; just sync the cached state field. */
    if (current_state == (uint32_t) target_state)
    {
        p_instance_ctrl->rhsb_state = target_state;

        return FSP_SUCCESS;
    }

    if ((RHSB_STATE_ACTIVE == target_state) ||
        (RHSB_STATE_TEST == target_state))
    {
        /* Entering ACTIVE/TEST needs no drain, so write OPS directly. */
        p_reg->GC_b.OPS = (uint8_t) target_state;
        timeout_count   = RHSB_STATE_TRANSITION_TIMEOUT_LOOPS;

        /* Poll GC.OPS until hardware reports the new state or the timeout budget runs out. */
        while (((uint32_t) target_state != (uint32_t) p_reg->GC_b.OPS) &&
               (0U < timeout_count))
        {
            timeout_count--;
        }

        /* Confirm the hardware actually reached the target state before reporting success. */
        if ((uint32_t) target_state != (uint32_t) p_reg->GC_b.OPS)
        {
            return FSP_ERR_TIMEOUT;
        }

        p_instance_ctrl->started    = true;
        p_instance_ctrl->rhsb_state = target_state;

        return FSP_SUCCESS;
    }

    /* Leaving ACTIVE/TEST for any other state requires draining downstream transmission and upstream reception
     * first, since OPS cannot move on while either engine is still running. */
    if (((uint32_t) RHSB_STATE_ACTIVE == current_state) ||
        ((uint32_t) RHSB_STATE_TEST == current_state))
    {
        if (0U != p_reg->PDTC_b.DTE)
        {
            /* Request a downstream transmission stop, then wait for DTE to self-clear. */
            p_reg->PDTC_b.DTSR = 1U;
            timeout_count      = RHSB_STATE_TRANSITION_TIMEOUT_LOOPS;

            while ((0U != p_reg->PDTC_b.DTE) && (0U < timeout_count))
            {
                timeout_count--;
            }

            /* Confirm downstream transmission has actually stopped. */
            if (0U != p_reg->PDTC_b.DTE)
            {
                return FSP_ERR_TIMEOUT;
            }
        }

        if (0U != p_reg->PURC_b.URE)
        {
            /* Request an upstream reception stop, then wait for URE to self-clear. */
            p_reg->PURC_b.URSR = 1U;
            timeout_count      = RHSB_STATE_TRANSITION_TIMEOUT_LOOPS;

            while ((0U != p_reg->PURC_b.URE) && (0U < timeout_count))
            {
                timeout_count--;
            }

            /* Confirm upstream reception has actually stopped. */
            if (0U != p_reg->PURC_b.URE)
            {
                return FSP_ERR_TIMEOUT;
            }
        }
    }

    /* Both engines are drained (or were never running); request the target OPS value and wait for hardware to
     * acknowledge it. */
    p_reg->GC_b.OPS = (uint8_t) target_state;
    timeout_count   = RHSB_STATE_TRANSITION_TIMEOUT_LOOPS;

    while (((uint32_t) target_state != (uint32_t) p_reg->GC_b.OPS) &&
           (0U < timeout_count))
    {
        timeout_count--;
    }

    /* Confirm the hardware actually reached the target state before reporting success. */
    if ((uint32_t) target_state != (uint32_t) p_reg->GC_b.OPS)
    {
        return FSP_ERR_TIMEOUT;
    }

    /* Clear started only for the stopped-engine states. */
    if ((RHSB_STATE_MSC_CONFIG == target_state) ||
        (RHSB_STATE_CONFIG == target_state) ||
        (RHSB_STATE_RESET == target_state))
    {
        p_instance_ctrl->started = false;
    }

    p_instance_ctrl->rhsb_state = target_state;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Configures BSP interrupt lines for the RHSB channel.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_interrupt_cfg (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    rhsb_cfg_t const          * p_cfg    = p_instance_ctrl->p_cfg;
    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Each IRQ line is optional: FSP_INVALID_VECTOR means that interrupt is unused by this configuration, so
     * skip enabling it. p_instance_ctrl is registered as the BSP callback context so the ISR can recover the
     * owning control block. */
    if (FSP_INVALID_VECTOR != p_cfg->int_line0_irq)
    {
        R_BSP_IrqCfgEnable(p_cfg->int_line0_irq, p_cfg->int_line0_ipl, p_instance_ctrl);
    }

    if (FSP_INVALID_VECTOR != p_cfg->int_line1_irq)
    {
        R_BSP_IrqCfgEnable(p_cfg->int_line1_irq, p_cfg->int_line1_ipl, p_instance_ctrl);
    }

    if (FSP_INVALID_VECTOR != p_cfg->int_line2_irq)
    {
        R_BSP_IrqCfgEnable(p_cfg->int_line2_irq, p_cfg->int_line2_ipl, p_instance_ctrl);
    }

    if (FSP_INVALID_VECTOR != p_cfg->int_line3_irq)
    {
        R_BSP_IrqCfgEnable(p_cfg->int_line3_irq, p_cfg->int_line3_ipl, p_instance_ctrl);
    }

    if (FSP_INVALID_VECTOR != p_cfg->int_line4_irq)
    {
        R_BSP_IrqCfgEnable(p_cfg->int_line4_irq, p_cfg->int_line4_ipl, p_instance_ctrl);
    }

    if (FSP_INVALID_VECTOR != p_cfg->int_line5_irq)
    {
        R_BSP_IrqCfgEnable(p_cfg->int_line5_irq, p_cfg->int_line5_ipl, p_instance_ctrl);
    }

    /* The external-interrupt lines only exist for MSC Plus. */
    if ((RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode) &&
        (FSP_INVALID_VECTOR != p_cfg->int_line6_irq))
    {
        R_BSP_IrqCfgEnable(p_cfg->int_line6_irq, p_cfg->int_line6_ipl, p_instance_ctrl);
    }

    if ((RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode) &&
        (FSP_INVALID_VECTOR != p_cfg->int_line7_irq))
    {
        R_BSP_IrqCfgEnable(p_cfg->int_line7_irq, p_cfg->int_line7_ipl, p_instance_ctrl);
    }
}

/*******************************************************************************************************************//**
 * Disables BSP interrupt lines configured for the RHSB channel.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_interrupt_disable (rhsb_instance_ctrl_t const * const p_instance_ctrl)
{
    rhsb_cfg_t const          * p_cfg    = p_instance_ctrl->p_cfg;
    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Mirror of r_rhsb_interrupt_cfg: disable each line this configuration enabled, and clear its pending status
     * so a stale interrupt cannot fire after Close. */
    if (FSP_INVALID_VECTOR != p_cfg->int_line0_irq)
    {
        R_BSP_IrqDisable(p_cfg->int_line0_irq);
        R_BSP_IrqStatusClear(p_cfg->int_line0_irq);
    }

    if (FSP_INVALID_VECTOR != p_cfg->int_line1_irq)
    {
        R_BSP_IrqDisable(p_cfg->int_line1_irq);
        R_BSP_IrqStatusClear(p_cfg->int_line1_irq);
    }

    if (FSP_INVALID_VECTOR != p_cfg->int_line2_irq)
    {
        R_BSP_IrqDisable(p_cfg->int_line2_irq);
        R_BSP_IrqStatusClear(p_cfg->int_line2_irq);
    }

    if (FSP_INVALID_VECTOR != p_cfg->int_line3_irq)
    {
        R_BSP_IrqDisable(p_cfg->int_line3_irq);
        R_BSP_IrqStatusClear(p_cfg->int_line3_irq);
    }

    if (FSP_INVALID_VECTOR != p_cfg->int_line4_irq)
    {
        R_BSP_IrqDisable(p_cfg->int_line4_irq);
        R_BSP_IrqStatusClear(p_cfg->int_line4_irq);
    }

    if (FSP_INVALID_VECTOR != p_cfg->int_line5_irq)
    {
        R_BSP_IrqDisable(p_cfg->int_line5_irq);
        R_BSP_IrqStatusClear(p_cfg->int_line5_irq);
    }

    if ((RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode) &&
        (FSP_INVALID_VECTOR != p_cfg->int_line6_irq))
    {
        R_BSP_IrqDisable(p_cfg->int_line6_irq);
        R_BSP_IrqStatusClear(p_cfg->int_line6_irq);
    }

    if ((RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode) &&
        (FSP_INVALID_VECTOR != p_cfg->int_line7_irq))
    {
        R_BSP_IrqDisable(p_cfg->int_line7_irq);
        R_BSP_IrqStatusClear(p_cfg->int_line7_irq);
    }
}

/*******************************************************************************************************************//**
 * Clears transient software runtime state after hardware has stopped successfully.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_runtime_state_reset (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    /* Lifecycle flag and downstream data/command transfer bookkeeping. */
    p_instance_ctrl->started             = false;
    p_instance_ctrl->data_tx_busy        = false;
    p_instance_ctrl->data_tx_no_overlap  = false;
    p_instance_ctrl->command_tx_busy     = false;
    p_instance_ctrl->data_count          = 0U;
    p_instance_ctrl->data_tx_count       = 0U;
    p_instance_ctrl->command_count       = 0U;
    p_instance_ctrl->command_tx_count    = 0U;
    p_instance_ctrl->cmd_bit_length      = 0U;
    p_instance_ctrl->p_data_tx_buffer    = NULL;
    p_instance_ctrl->p_command_tx_buffer = NULL;

    /* Cached upstream data reception state. */
    p_instance_ctrl->upstream_rx_data       = 0ULL;
    p_instance_ctrl->upstream_rx_data_bytes = 0U;
    p_instance_ctrl->upstream_rx_ready      = false;
    p_instance_ctrl->data_rx_count          = 0U;

    /* Cached upstream command reception state. */
    p_instance_ctrl->upstream_command           = 0U;
    p_instance_ctrl->upstream_command_bit_len   = 0U;
    p_instance_ctrl->upstream_command_available = false;

    /* Emergency handling state. */
    p_instance_ctrl->emergency_pending = false;
}

/*******************************************************************************************************************//**
 * Synchronizes software lifecycle state with the hardware OPS field after a failed transition.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_runtime_state_sync (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    /* Read the hardware's actual OPS state rather than trusting the last requested target, since the caller of
     * this function is on a path where a transition may not have completed as requested. Nontrivial cast: the
     * GC.OPS register field encodes exactly the rhsb_state_t enumeration values. */
    rhsb_state_t const state = (rhsb_state_t) p_instance_ctrl->p_rhsb_reg->GC_b.OPS; /* PRQA S 4342 # Advisory R-10.5 */

    p_instance_ctrl->rhsb_state = state;

    /* started is true only for the four running states (both protocols' ACTIVE/TEST). */
    p_instance_ctrl->started = (RHSB_STATE_ACTIVE == state) ||
                               (RHSB_STATE_TEST == state) ||
                               (RHSB_STATE_MSC_ACTIVE == state) ||
                               (RHSB_STATE_MSC_TEST == state);
}

/*******************************************************************************************************************//**
 * Calls the registered RHSB user callback.
 *
 * @param[in,out] p_ctrl Pointer to the RHSB instance control block.
 * @param[in]     event  Callback event to report.
 **********************************************************************************************************************/
static void r_rhsb_call_callback (rhsb_instance_ctrl_t const * const p_ctrl, rhsb_event_t const event)
{
    rhsb_callback_args_t   args;
    rhsb_callback_args_t * p_args;
    rhsb_callback_args_t * p_callback_memory;
    void                 * p_context;
    void (* p_callback)(rhsb_callback_args_t * p_cb_args);

    /* Read the callback function, context, and memory pointer into locals to work from a consistent view for
     * the duration of this dispatch. */
    p_callback        = p_ctrl->p_callback;
    p_context         = p_ctrl->p_context;
    p_callback_memory = p_ctrl->p_callback_memory;

    /* No callback registered; nothing to report. */
    if (NULL == p_callback)
    {
        return;
    }

    /* Use the caller-supplied callback-memory buffer if one was registered, preserving its previous contents;
     * otherwise fall back to a local stack buffer. */
    p_args = p_callback_memory;

    if (NULL == p_args)
    {
        p_args = &args;
    }
    else
    {
        args = *p_args;
    }

    /* Fill in the fields this event dispatch owns and invoke the user callback. */
    p_args->channel   = p_ctrl->p_cfg->channel;
    p_args->p_context = p_context;
    p_args->event     = event;

    p_callback(p_args);

    /* Write the (possibly user-modified) local copy back into the caller-supplied callback memory. */
    if (NULL != p_callback_memory)
    {
        *p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * Dispatches Open-time RHSB configuration by protocol mode.
 *
 * @param[in,out] p_ctrl Pointer to the RHSB instance control block.
 *
 * @retval FSP_SUCCESS     Configuration completed.
 * @retval FSP_ERR_TIMEOUT Hardware state transition timed out.
 * @note   Any error returned by the protocol-specific configuration routine is propagated to the caller.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_config (rhsb_instance_ctrl_t * const p_ctrl)
{
    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    R_RHSB0_Type const        * p_reg    = p_ctrl->p_rhsb_reg;

    /* The CONFIG encoding this Open call is heading toward, per the selected protocol. */
    uint32_t const target_config = (RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode) ?
                                   RHSB_OPS_CONFIG : RHSB_OPS_MSC_CONFIG;
    uint32_t const current_state = (uint32_t) p_reg->GC_b.OPS;

    fsp_err_t err;

    /* OPS[2] can only change in RESET. Direct MSC <-> MSC-Plus transitions are ignored by hardware. */
    if ((RHSB_OPS_RESET != current_state) &&
        (((current_state & RHSB_OPS_MODE_MASK) != (target_config & RHSB_OPS_MODE_MASK))))
    {
        err = r_rhsb_state_transition(p_ctrl, RHSB_STATE_RESET);

        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    /* Hardware is now in RESET or already in the matching protocol family; apply the protocol-specific register
     * configuration. */
    if (RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode)
    {
        err = r_rhsb_msc_plus_config(p_ctrl);
    }
    else
    {
        err = r_rhsb_msc_standard_config(p_ctrl);
    }

    return err;
}

/*******************************************************************************************************************//**
 * Writes one downstream payload frame in CONFIG/PRELOAD phase without starting a transfer.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 * @param[in]     p_data          Pointer to downstream frame data.
 * @param[in]     length          Number of frames supplied.
 *
 * @retval FSP_SUCCESS          One frame was preloaded.
 * @retval FSP_ERR_INVALID_SIZE The preload request is not exactly one frame, or the configured frame width is invalid.
 * @retval FSP_ERR_IN_USE       Software or DMA ownership prevents a preload.
 * @retval FSP_ERR_INVALID_MODE Hardware state does not allow preload.
 * @retval FSP_ERR_UNSUPPORTED  Protocol or mode is unsupported.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_downstream_preload (rhsb_instance_ctrl_t * const p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                            void const * const           p_data,
                                            uint32_t const               length)
{
    /* A preload accepts exactly one frame; it cannot queue a runtime batch before the module has started. */
    FSP_ERROR_RETURN(1U == length, FSP_ERR_INVALID_SIZE);
    FSP_ERROR_RETURN(false == p_instance_ctrl->data_tx_busy, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(false == p_instance_ctrl->command_tx_busy, FSP_ERR_IN_USE);

    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    fsp_err_t err;

    /* Dispatch the single-frame preload to the protocol-specific routine. */
    switch (p_extend->protocol_mode)
    {
        case RHSB_PROTOCOL_MODE_MSC_PLUS:
        {
            err = r_rhsb_msc_plus_downstream_preload(p_instance_ctrl, p_data);
            break;
        }

        case RHSB_PROTOCOL_MODE_MSC_STANDARD:
        {
            err = r_rhsb_msc_standard_downstream_preload(p_instance_ctrl, p_data);
            break;
        }

        default:
        {
            err = FSP_ERR_UNSUPPORTED;
            break;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * Queues a downstream runtime write after Start.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 * @param[in]     p_data          Pointer to downstream frame data.
 * @param[in]     length          Number of frames to transmit.
 *
 * @retval FSP_SUCCESS          Runtime write was queued.
 * @retval FSP_ERR_IN_USE       A runtime data write is already active.
 * @retval FSP_ERR_INVALID_MODE Hardware state does not allow the operation.
 * @retval FSP_ERR_INVALID_SIZE Configured frame width is invalid.
 * @retval FSP_ERR_UNSUPPORTED  Protocol or mode is unsupported.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_downstream_runtime_write (rhsb_instance_ctrl_t * const p_instance_ctrl,
                                                  void const * const           p_data,
                                                  uint32_t const               length)
{
    /* Reject an overlapping runtime write; the protocol-specific routine below owns further state checks. */
    FSP_ERROR_RETURN(false == p_instance_ctrl->data_tx_busy, FSP_ERR_IN_USE);

    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    fsp_err_t err;

    /* Dispatch the runtime write to the protocol-specific routine. */
    switch (p_extend->protocol_mode)
    {
        case RHSB_PROTOCOL_MODE_MSC_PLUS:
        {
            err = r_rhsb_msc_plus_downstream_write(p_instance_ctrl, p_data, length);
            break;
        }

        case RHSB_PROTOCOL_MODE_MSC_STANDARD:
        {
            err = r_rhsb_msc_standard_downstream_write(p_instance_ctrl, p_data, length);
            break;
        }

        default:
        {
            err = FSP_ERR_UNSUPPORTED;
            break;
        }
    }

    return err;
}

/* MSC Plus */

/*******************************************************************************************************************//**
 * Configures RHSB for MSC Plus mode.
 *
 * @param[in,out] p_ctrl Pointer to the RHSB instance control block.
 *
 * @retval FSP_SUCCESS     Configuration completed.
 * @retval FSP_ERR_TIMEOUT Hardware state transition timed out.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_plus_config (rhsb_instance_ctrl_t * const p_ctrl)
{
    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Move hardware into the MSC Plus CONFIG state before touching any protocol register. */
    fsp_err_t err = r_rhsb_state_transition(p_ctrl, RHSB_STATE_CONFIG);

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Start with every MSC Plus interrupt source disabled; Start() enables the ones this run needs. */
    p_ctrl->p_rhsb_reg->PIC = 0U;

    /* Program only the directions this configuration enables. */
    if (p_extend->enable_downstream)
    {
        r_rhsb_msc_plus_downstream_config(p_ctrl);
    }

    if (p_extend->enable_upstream)
    {
        r_rhsb_msc_plus_upstream_config(p_ctrl);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Applies MSC Plus downstream configuration registers.
 *
 * @param[in,out] p_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_plus_downstream_config (rhsb_instance_ctrl_t const * const p_ctrl)
{
    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    rhsb_msc_plus_cfg_t const * p_msc_plus_cfg = r_rhsb_msc_plus_cfg_get(p_extend);

    rhsb_downstream_cfg_t const         * p_down_cfg = p_msc_plus_cfg->p_downstream_cfg;
    rhsb_downstream_device_cfg_t const  * p_dev_cfg  = p_msc_plus_cfg->p_downstream_device_cfg;
    rhsb_downstream_command_cfg_t const * p_cmd_cfg  = p_msc_plus_cfg->p_downstream_command_cfg;

    R_RHSB0_Type * p_reg = p_ctrl->p_rhsb_reg;

    /* Downstream Mode Select */
    uint32_t pdcr_val = r_rhsb_field_prep((uint32_t) p_down_cfg->mode, R_RHSB0_PDCR_DMS_Msk, R_RHSB0_PDCR_DMS_Pos);

    /* Downstream Emergency Input Polarity */
    pdcr_val |= r_rhsb_field_prep((uint32_t) p_down_cfg->emergency_polarity,
                                  R_RHSB0_PDCR_DEIP_Msk,
                                  R_RHSB0_PDCR_DEIP_Pos);

    /* Downstream Emergency Input Mode */
    pdcr_val |= r_rhsb_field_prep((uint32_t) p_down_cfg->emergency_mode, R_RHSB0_PDCR_DEIM_Msk, R_RHSB0_PDCR_DEIM_Pos);

    /* Downstream Emergency Function Enable */
    pdcr_val |=
        r_rhsb_field_prep((uint32_t) p_down_cfg->emergency_enable, R_RHSB0_PDCR_DEFE_Msk, R_RHSB0_PDCR_DEFE_Pos);

    /* Downstream Emergency Automatic Stop Enable */
    pdcr_val |= r_rhsb_field_prep((uint32_t) p_down_cfg->emergency_stop, R_RHSB0_PDCR_DEAS_Msk, R_RHSB0_PDCR_DEAS_Pos);

    /* Downstream Clock Active Control */
    pdcr_val |= r_rhsb_field_prep((uint32_t) p_down_cfg->clock_active, R_RHSB0_PDCR_DCAC_Msk, R_RHSB0_PDCR_DCAC_Pos);

    /* Downstream Clock Line Polarity */
    pdcr_val |= r_rhsb_field_prep((uint32_t) p_down_cfg->clock_phase, R_RHSB0_PDCR_DCLP_Msk, R_RHSB0_PDCR_DCLP_Pos);

    /* Downstream Repetition Period Length */
    pdcr_val |=
        r_rhsb_field_prep((uint32_t) p_down_cfg->repetition_period, R_RHSB0_PDCR_DRPL_Msk, R_RHSB0_PDCR_DRPL_Pos);

    /* Downstream Bit Rate */
    pdcr_val |= r_rhsb_field_prep((uint32_t) p_down_cfg->bit_rate, R_RHSB0_PDCR_DBR_Msk, R_RHSB0_PDCR_DBR_Pos);

    /* Downstream Data Frame Passive Length */
    pdcr_val |= r_rhsb_field_prep((uint32_t) p_down_cfg->passive_length, R_RHSB0_PDCR_DFPL_Msk, R_RHSB0_PDCR_DFPL_Pos);

    /* Commit the fully assembled downstream control register. */
    p_reg->PDCR = pdcr_val;

    /* Downstream Number of Data Bits */
    uint32_t pdec_val = r_rhsb_field_prep((uint32_t) p_down_cfg->data_bit_count,
                                          R_RHSB0_PDEC_DNDB_Msk,
                                          R_RHSB0_PDEC_DNDB_Pos);

    /* Downstream Command Bit Number */
    pdec_val |=
        r_rhsb_field_prep((uint32_t) p_down_cfg->command_bit_count, R_RHSB0_PDEC_DCBN_Msk, R_RHSB0_PDEC_DCBN_Pos);

    /* Commit the downstream element-count register (data-bit width plus command-bit width). */
    p_reg->PDEC = pdec_val;

    /* Downstream Deassertion Phase Length */
    uint32_t pddc_val = r_rhsb_field_prep((uint32_t) p_dev_cfg->deassertion_length,
                                          R_RHSB0_PDDC_DDPL_Msk,
                                          R_RHSB0_PDDC_DDPL_Pos);

    /* Downstream Serial Output Line Polarity */
    pddc_val |= r_rhsb_field_prep((uint32_t) p_dev_cfg->serial_polarity, R_RHSB0_PDDC_DSLP_Msk, R_RHSB0_PDDC_DSLP_Pos);

    /* Downstream Enable Line Polarity */
    pddc_val |= r_rhsb_field_prep((uint32_t) p_dev_cfg->enable_polarity, R_RHSB0_PDDC_DELP_Msk, R_RHSB0_PDDC_DELP_Pos);

    /* Downstream Assertion Phase Length */
    pddc_val |= r_rhsb_field_prep((uint32_t) p_dev_cfg->assertion_length, R_RHSB0_PDDC_DAPL_Msk, R_RHSB0_PDDC_DAPL_Pos);

    /* Downstream Encoding Type */
    pddc_val |= r_rhsb_field_prep((uint32_t) p_dev_cfg->encoding_type, R_RHSB0_PDDC_DET_Msk, R_RHSB0_PDDC_DET_Pos);

    /* Downstream Transmission Data Bit Control */
    pddc_val |= r_rhsb_field_prep((uint32_t) p_dev_cfg->data_control, R_RHSB0_PDDC_DTDC_Msk, R_RHSB0_PDDC_DTDC_Pos);

    /* Commit the downstream device/line-encoding register. */
    p_reg->PDDC = pddc_val;

    /* Downstream Command Frame Stop Bit Number */
    uint32_t pdcc_val =
        r_rhsb_field_prep((uint32_t) p_cmd_cfg->stop_bits, R_RHSB0_PDCC_DSBN_Msk, R_RHSB0_PDCC_DSBN_Pos);

    /* Downstream Command Frame Parity Control */
    pdcc_val |= r_rhsb_field_prep((uint32_t) p_cmd_cfg->parity_type, R_RHSB0_PDCC_DPC_Msk, R_RHSB0_PDCC_DPC_Pos);

    /* Downstream Command Frame Parity Enable */
    pdcc_val |= r_rhsb_field_prep((uint32_t) p_cmd_cfg->parity_enable, R_RHSB0_PDCC_DPE_Msk, R_RHSB0_PDCC_DPE_Pos);

    /* Commit the downstream command-frame format register. */
    p_reg->PDCC = pdcc_val;

    /* Program which DFTE bit-source (timer or PDDR) feeds each of the four 16-bit downstream data-source groups. */
    /* Downstream Data Source Select 0 */
    p_reg->PDEBA0 = p_down_cfg->data_source_configuration[0];

    /* Downstream Data Source Select 1 */
    p_reg->PDEBA1 = p_down_cfg->data_source_configuration[1];

    /* Downstream Data Source Select 2 */
    p_reg->PDEBA2 = p_down_cfg->data_source_configuration[2];

    /* Downstream Data Source Select 3 */
    p_reg->PDEBA3 = p_down_cfg->data_source_configuration[3];

    /* Downstream Emergency Data 0 */
    p_reg->PDED0 = p_down_cfg->emergency_data[0];

    /* Downstream Emergency Data 1 */
    p_reg->PDED1 = p_down_cfg->emergency_data[1];

    /* Downstream Emergency Bit Enable 0 */
    p_reg->PDEE0 = p_down_cfg->emergency_bit_enable[0];

    /* Downstream Emergency Bit Enable 1 */
    p_reg->PDEE1 = p_down_cfg->emergency_bit_enable[1];

    /* Preserve every other PDTC field (transmit-enable, stop-request, etc.) and update only the command-bit-count
     * field; the register stores count minus one. */
    uint32_t pdtc_val = p_reg->PDTC & (~R_RHSB0_PDTC_DNCB_Msk);
    pdtc_val |= r_rhsb_field_prep(((uint32_t) p_cmd_cfg->cmd_data_bit - 1U),
                                  R_RHSB0_PDTC_DNCB_Msk,
                                  R_RHSB0_PDTC_DNCB_Pos);

    p_reg->PDTC = pdtc_val;
}

/*******************************************************************************************************************//**
 * Applies MSC Plus upstream configuration registers.
 *
 * @param[in,out] p_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_plus_upstream_config (rhsb_instance_ctrl_t const * const p_ctrl)
{
    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    rhsb_msc_plus_cfg_t const * p_msc_plus_cfg = r_rhsb_msc_plus_cfg_get(p_extend);

    rhsb_upstream_cfg_t const         * p_up_cfg  = p_msc_plus_cfg->p_upstream_cfg;
    rhsb_upstream_device_cfg_t const  * p_dev_cfg = p_msc_plus_cfg->p_upstream_device_cfg;
    rhsb_upstream_command_cfg_t const * p_cmd_cfg = p_msc_plus_cfg->p_upstream_command_cfg;

    R_RHSB0_Type * p_reg = p_ctrl->p_rhsb_reg;

    /* Upstream Timeout Enable */
    uint32_t pucr_val = r_rhsb_field_prep((uint32_t) p_up_cfg->timeout_enable,
                                          R_RHSB0_PUCR_UTE_Msk,
                                          R_RHSB0_PUCR_UTE_Pos);

    /* Upstream Clock Line Polarity */
    pucr_val |= r_rhsb_field_prep((uint32_t) p_up_cfg->clock_phase, R_RHSB0_PUCR_UCLP_Msk, R_RHSB0_PUCR_UCLP_Pos);

    /* Upstream Bit Rate Clock Ratio */
    pucr_val |= r_rhsb_field_prep((uint32_t) p_up_cfg->clock_ratio, R_RHSB0_PUCR_UBRC_Msk, R_RHSB0_PUCR_UBRC_Pos);

    /* Upstream Bit Rate Sampling Time */
    pucr_val |= r_rhsb_field_prep((uint32_t) p_up_cfg->sampling_time, R_RHSB0_PUCR_UBRS_Msk, R_RHSB0_PUCR_UBRS_Pos);

    /* Upstream Data Frame Passive Length */
    pucr_val |= r_rhsb_field_prep((uint32_t) p_up_cfg->passive_length, R_RHSB0_PUCR_UFPL_Msk, R_RHSB0_PUCR_UFPL_Pos);

    /* Commit the fully assembled upstream control register. */
    p_reg->PUCR = pucr_val;

    /* Upstream Command Bit Number */
    uint32_t puec_val = r_rhsb_field_prep((uint32_t) p_up_cfg->number_of_cmd_bit,
                                          R_RHSB0_PUEC_UCBN_Msk,
                                          R_RHSB0_PUEC_UCBN_Pos);

    /* Upstream Number of Data Bits */
    puec_val |=
        r_rhsb_field_prep((uint32_t) p_up_cfg->number_of_data_bit, R_RHSB0_PUEC_UNDB_Msk, R_RHSB0_PUEC_UNDB_Pos);

    /* Commit the upstream element-count register (command-bit width plus data-bit width). */
    p_reg->PUEC = puec_val;

    /* Upstream Serial Input Line Polarity */
    uint32_t pudc_val = r_rhsb_field_prep((uint32_t) p_dev_cfg->serial_polarity,
                                          R_RHSB0_PUDC_USLP_Msk,
                                          R_RHSB0_PUDC_USLP_Pos);

    /* Upstream Enable Line Polarity */
    pudc_val |= r_rhsb_field_prep((uint32_t) p_dev_cfg->enable_polarity, R_RHSB0_PUDC_UELP_Msk, R_RHSB0_PUDC_UELP_Pos);

    /* Upstream Decoding Type */
    pudc_val |= r_rhsb_field_prep((uint32_t) p_dev_cfg->decoding_type, R_RHSB0_PUDC_UDT_Msk, R_RHSB0_PUDC_UDT_Pos);

    /* Commit the upstream device/line-decoding register. */
    p_reg->PUDC = pudc_val;

    /* Upstream Command Frame Stop Bit Number */
    uint32_t pucc_val =
        r_rhsb_field_prep((uint32_t) p_cmd_cfg->stop_bits, R_RHSB0_PUCC_USBN_Msk, R_RHSB0_PUCC_USBN_Pos);

    /* Upstream Command Frame Parity Control */
    pucc_val |= r_rhsb_field_prep((uint32_t) p_cmd_cfg->parity_type, R_RHSB0_PUCC_UPC_Msk, R_RHSB0_PUCC_UPC_Pos);

    /* Upstream Command Frame Parity Enable */
    pucc_val |= r_rhsb_field_prep((uint32_t) p_cmd_cfg->parity_enable, R_RHSB0_PUCC_UPE_Msk, R_RHSB0_PUCC_UPE_Pos);

    /* Commit the upstream command-frame format register. */
    p_reg->PUCC = pucc_val;

    /* Program which upstream channel (0 or 1) each of the two data-destination groups is captured from. */
    /* Upstream Data Destination Select 0 */
    p_reg->PUEBA0 = p_up_cfg->data_destination_cfg[0];

    /* Upstream Data Destination Select 1 */
    p_reg->PUEBA1 = p_up_cfg->data_destination_cfg[1];

    /* Upstream External Interrupt 0 Select */
    uint32_t pueic_val = r_rhsb_field_prep((uint32_t) p_up_cfg->ext_int.ext_int0_bit_position,
                                           R_RHSB0_PUEIC_UEI0S_Msk,
                                           R_RHSB0_PUEIC_UEI0S_Pos);

    /* Upstream External Interrupt 1 Select */
    pueic_val |= r_rhsb_field_prep((uint32_t) p_up_cfg->ext_int.ext_int1_bit_position,
                                   R_RHSB0_PUEIC_UEI1S_Msk,
                                   R_RHSB0_PUEIC_UEI1S_Pos);

    /* Commit the external-interrupt bit-position select register. */
    p_reg->PUEIC = pueic_val;

    /* Preserve every other PURC field (receive-enable, stop-request, etc.) and update only the command-bit-count
     * field; the register stores count minus one. */
    uint32_t purc_val = p_reg->PURC & (~R_RHSB0_PURC_UNCB_Msk);
    purc_val |= r_rhsb_field_prep(((uint32_t) p_cmd_cfg->cmd_data_bit - 1U),
                                  R_RHSB0_PURC_UNCB_Msk,
                                  R_RHSB0_PURC_UNCB_Pos);

    p_reg->PURC = purc_val;
}

/*******************************************************************************************************************//**
 * Starts MSC Plus downstream and upstream operation based on the enabled directions.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 *
 * @retval FSP_SUCCESS       Operation started.
 * @retval FSP_ERR_ASSERTION The MSC Plus sub-configuration is NULL (parameter checking enabled).
 * @retval FSP_ERR_TIMEOUT   Hardware state transition timed out.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_plus_start (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    R_RHSB0_Type              * p_reg    = p_instance_ctrl->p_rhsb_reg;
    rhsb_cfg_t const          * p_cfg    = p_instance_ctrl->p_cfg;
    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    rhsb_msc_plus_cfg_t const * p_msc_plus_cfg = r_rhsb_msc_plus_cfg_get(p_extend);

#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_msc_plus_cfg);
#endif

    fsp_err_t err = FSP_SUCCESS;

    /* Loopback configurations enter TEST; everything else enters ACTIVE. */
    if (RHSB_LOOPBACK_ENABLE == p_extend->loopback_mode)
    {
        err = r_rhsb_state_transition(p_instance_ctrl, RHSB_STATE_TEST);
    }
    else
    {
        err = r_rhsb_state_transition(p_instance_ctrl, RHSB_STATE_ACTIVE);
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    uint32_t pic_mask = 0U;
    uint32_t psc_mask = 0U;

    if (p_extend->enable_upstream)
    {
        rhsb_upstream_cfg_t const * p_upstream_cfg = p_msc_plus_cfg->p_upstream_cfg;

#if RHSB_CFG_PARAM_CHECKING_ENABLE
        FSP_ASSERT(NULL != p_upstream_cfg);
#endif

        pic_mask |= r_rhsb_msc_plus_persistent_upstream_pic_mask(p_instance_ctrl);

        psc_mask |= R_RHSB0_PSC_UFRC_Msk |
                    R_RHSB0_PSC_UCRC_Msk |
                    RHSB_UPSTREAM_ERROR_PSC_MASK;

        if ((RHSB_UPSTREAM_EXT_INT_ENABLED == p_upstream_cfg->ext_int.ext_int0_enable) &&
            (FSP_INVALID_VECTOR != p_cfg->int_line6_irq))
        {
            psc_mask |= R_RHSB0_PSC_UEI0C_Msk;
        }

        if ((RHSB_UPSTREAM_EXT_INT_ENABLED == p_upstream_cfg->ext_int.ext_int1_enable) &&
            (FSP_INVALID_VECTOR != p_cfg->int_line7_irq))
        {
            psc_mask |= R_RHSB0_PSC_UEI1C_Msk;
        }

        if ((FSP_INVALID_VECTOR != p_cfg->int_line4_irq) &&
            (RHSB_UPSTREAM_TIMEOUT_ENABLED == p_upstream_cfg->timeout_enable))
        {
            psc_mask |= RHSB_UPSTREAM_TIMEOUT_ERROR_PSC_MASK;
        }
    }

    if (p_extend->enable_downstream)
    {
        rhsb_downstream_cfg_t const * p_down_cfg = p_msc_plus_cfg->p_downstream_cfg;

#if RHSB_CFG_PARAM_CHECKING_ENABLE
        FSP_ASSERT(NULL != p_down_cfg);
#endif

        pic_mask |= r_rhsb_msc_plus_persistent_downstream_pic_mask(p_instance_ctrl);

        psc_mask |= R_RHSB0_PSC_DFTDC_Msk;

        if ((FSP_INVALID_VECTOR != p_cfg->int_line2_irq) &&
            (RHSB_EMERGENCY_FUNC_ENABLED == p_down_cfg->emergency_enable))
        {
            psc_mask |= R_RHSB0_PSC_DEDC_Msk |
                        R_RHSB0_PSC_DETDC_Msk;
        }
    }

    /* Clear stale MSC-Plus status flags before enabling interrupt sources. */
    p_reg->PSC = psc_mask;

    /* Enable persistent MSC-Plus interrupt sources. */
    p_reg->PIC = pic_mask;

    /* Enable each engine only for the direction this configuration turned on. */
    if (p_extend->enable_upstream)
    {
        /* Upstream Reception Enable */
        p_reg->PURC_b.URE = 1U;
    }

    if (p_extend->enable_downstream)
    {
        /* Downstream Transmission Enable */
        p_reg->PDTC_b.DTE = 1U;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops MSC Plus downstream and upstream operation and returns hardware to CONFIG.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 *
 * @retval FSP_SUCCESS          Operation stopped.
 * @retval FSP_ERR_INVALID_MODE Hardware is not in an MSC Plus state Stop can handle.
 * @retval FSP_ERR_IN_USE       DMA ownership is enabled while hardware is active.
 * @retval FSP_ERR_TIMEOUT      Hardware did not acknowledge the stop sequence.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_plus_stop (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    R_RHSB0_Type * p_reg         = p_instance_ctrl->p_rhsb_reg;
    uint32_t       timeout_count = RHSB_STOP_TIMEOUT_LOOPS;
    uint32_t const current_state = (uint32_t) p_reg->GC_b.OPS;

    /* Every upstream status bit this driver owns, cleared once the engines have actually stopped. */
    uint32_t const upstream_psc_mask =
        R_RHSB0_PSC_UFRC_Msk |
        R_RHSB0_PSC_UCRC_Msk |
        R_RHSB0_PSC_UEI0C_Msk |
        R_RHSB0_PSC_UEI1C_Msk |
        RHSB_UPSTREAM_ERROR_PSC_MASK |
        RHSB_UPSTREAM_TIMEOUT_ERROR_PSC_MASK;

    /* Every downstream status bit this driver owns. */
    uint32_t const downstream_psc_mask =
        R_RHSB0_PSC_DFTSC_Msk |
        R_RHSB0_PSC_DFTDC_Msk |
        R_RHSB0_PSC_DCTSC_Msk |
        R_RHSB0_PSC_DCTDC_Msk |
        R_RHSB0_PSC_DEDC_Msk |
        R_RHSB0_PSC_DETDC_Msk;

    /* Stop only makes sense from a running or already-CONFIG state. */
    FSP_ERROR_RETURN(((uint32_t) RHSB_STATE_ACTIVE == current_state) ||
                     ((uint32_t) RHSB_STATE_TEST == current_state) ||
                     ((uint32_t) RHSB_STATE_CONFIG == current_state),
                     FSP_ERR_INVALID_MODE);

    /* Reject Stop while a DMA channel still owns any data path, except when already in CONFIG (nothing to
     * drain there). */
    if ((uint32_t) RHSB_STATE_CONFIG != current_state)
    {
        FSP_ERROR_RETURN(0U == (p_reg->GC & RHSB_DMA_ENABLE_MASK), FSP_ERR_IN_USE);
    }

    /* Hardware reports CONFIG but an engine is still enabled; this is an inconsistent state Stop cannot resolve. */
    if (((uint32_t) RHSB_STATE_CONFIG == current_state) &&
        ((0U != p_reg->PDTC_b.DTE) || (0U != p_reg->PURC_b.URE)))
    {
        return FSP_ERR_INVALID_MODE;
    }

    /* Save PIC so it can be restored if the stop sequence times out below. */
    uint32_t const saved_pic = p_reg->PIC;

    /* Every interrupt source this driver enables, disabled up front so no completion ISR can fire mid-stop. */
    uint32_t const driver_pic_mask =
        R_RHSB0_PIC_UFRIE_Msk |
        R_RHSB0_PIC_UCRIE_Msk |
        R_RHSB0_PIC_UEI0E_Msk |
        R_RHSB0_PIC_UEI1E_Msk |
        RHSB_UPSTREAM_ERROR_PIC_MASK |
        RHSB_UPSTREAM_TIMEOUT_ERROR_PIC_MASK |
        R_RHSB0_PIC_DFTSIE_Msk |
        R_RHSB0_PIC_DFTDIE_Msk |
        R_RHSB0_PIC_DCTSIE_Msk |
        R_RHSB0_PIC_DCTDIE_Msk |
        R_RHSB0_PIC_DEDIE_Msk |
        R_RHSB0_PIC_DETDIE_Msk;

    p_reg->PIC &= (uint32_t) ~driver_pic_mask;

    /* Request a downstream transmission stop if it is currently enabled. */
    if (1U == p_reg->PDTC_b.DTE)
    {
        p_reg->PDTC_b.DTSR = 1U;
    }

    /* Request an upstream reception stop if it is currently enabled. */
    if (1U == p_reg->PURC_b.URE)
    {
        p_reg->PURC_b.URSR = 1U;
    }

    /* Wait for downstream transmission to self-clear its enable bit. */
    while ((1U == p_reg->PDTC_b.DTE) && (0U < timeout_count))
    {
        timeout_count--;
    }

    /* Confirm downstream transmission has actually stopped. */
    if (1U == p_reg->PDTC_b.DTE)
    {
        p_reg->PIC = saved_pic;

        return FSP_ERR_TIMEOUT;
    }

    timeout_count = RHSB_STOP_TIMEOUT_LOOPS;

    /* Wait for upstream reception to self-clear its enable bit. */
    while ((1U == p_reg->PURC_b.URE) && (0U < timeout_count))
    {
        timeout_count--;
    }

    /* Confirm upstream reception has actually stopped. */
    if (1U == p_reg->PURC_b.URE)
    {
        p_reg->PIC = saved_pic;

        return FSP_ERR_TIMEOUT;
    }

    /* Both engines are drained; if hardware is not already in CONFIG, request the transition and wait for
     * acknowledgment. */
    if ((uint32_t) RHSB_STATE_CONFIG != (uint32_t) p_reg->GC_b.OPS)
    {
        p_reg->GC_b.OPS = (uint8_t) RHSB_STATE_CONFIG;
        timeout_count   = RHSB_STOP_TIMEOUT_LOOPS;

        while (((uint32_t) RHSB_STATE_CONFIG != (uint32_t) p_reg->GC_b.OPS) &&
               (0U < timeout_count))
        {
            timeout_count--;
        }

        /* Confirm the hardware actually reached CONFIG. */
        if ((uint32_t) RHSB_STATE_CONFIG != (uint32_t) p_reg->GC_b.OPS)
        {
            p_reg->PIC = saved_pic;

            return FSP_ERR_TIMEOUT;
        }
    }

    /* Skip clearing status while a DMA channel still owns the transfer. */
    if (0U == (p_reg->GC & RHSB_DMA_ENABLE_MASK))
    {
        p_reg->PSC = upstream_psc_mask | downstream_psc_mask;
    }

    /* Hardware is fully stopped; clear the software-side transfer/cache bookkeeping to match. */
    r_rhsb_runtime_state_reset(p_instance_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes MSC Plus hardware operation and returns hardware to MSC Plus CONFIG.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 *
 * @retval FSP_SUCCESS          Hardware closed.
 * @retval FSP_ERR_INVALID_MODE Hardware is not in a state Close can handle.
 * @retval FSP_ERR_IN_USE       A DMA channel still owns a data path.
 * @retval FSP_ERR_TIMEOUT      Hardware did not acknowledge the close sequence.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_plus_close (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    R_RHSB0_Type * p_reg         = p_instance_ctrl->p_rhsb_reg;
    uint32_t       timeout_count = RHSB_STOP_TIMEOUT_LOOPS;

    /* Every MSC Plus status bit this driver owns, cleared once hardware has actually stopped. */
    uint32_t const plus_psc_mask =
        R_RHSB0_PSC_UFRC_Msk |
        R_RHSB0_PSC_UCRC_Msk |
        R_RHSB0_PSC_UEI0C_Msk |
        R_RHSB0_PSC_UEI1C_Msk |
        RHSB_UPSTREAM_ERROR_PSC_MASK |
        RHSB_UPSTREAM_TIMEOUT_ERROR_PSC_MASK |
        R_RHSB0_PSC_DFTSC_Msk |
        R_RHSB0_PSC_DFTDC_Msk |
        R_RHSB0_PSC_DCTSC_Msk |
        R_RHSB0_PSC_DCTDC_Msk |
        R_RHSB0_PSC_DEDC_Msk |
        R_RHSB0_PSC_DETDC_Msk;
    uint32_t const current_state = (uint32_t) p_reg->GC_b.OPS;

    /* Close only makes sense from a running or already-CONFIG state. */
    FSP_ERROR_RETURN(((uint32_t) RHSB_STATE_ACTIVE == current_state) ||
                     ((uint32_t) RHSB_STATE_TEST == current_state) ||
                     ((uint32_t) RHSB_STATE_CONFIG == current_state),
                     FSP_ERR_INVALID_MODE);

    /* Reject Close while any DMA channel still owns a data path, regardless of state. */
    FSP_ERROR_RETURN(0U == (p_reg->GC & RHSB_DMA_ENABLE_MASK), FSP_ERR_IN_USE);

    uint32_t const saved_pic = p_reg->PIC;

    /* Disable every interrupt source up front so no completion ISR can fire mid-close. */
    p_reg->PIC = 0U;

    /* Only running states need to be drained; CONFIG has no active engine to stop. */
    if ((uint32_t) RHSB_STATE_CONFIG != current_state)
    {
        /* Request a downstream transmission stop if it is currently enabled, then wait for DTE to self-clear. */
        if (1U == p_reg->PDTC_b.DTE)
        {
            p_reg->PDTC_b.DTSR = 1U;
        }

        while ((1U == p_reg->PDTC_b.DTE) && (0U < timeout_count))
        {
            timeout_count--;
        }

        /* Confirm downstream transmission has actually stopped. */
        if (1U == p_reg->PDTC_b.DTE)
        {
            /* Restore interrupts and resync software state from hardware before reporting the timeout, since
             * Close is expected to leave the instance in a consistent, still-usable state on failure. */
            p_reg->PIC = saved_pic;
            r_rhsb_runtime_state_sync(p_instance_ctrl);

            return FSP_ERR_TIMEOUT;
        }

        timeout_count = RHSB_STOP_TIMEOUT_LOOPS;

        /* Request an upstream reception stop if it is currently enabled, then wait for URE to self-clear. */
        if (1U == p_reg->PURC_b.URE)
        {
            p_reg->PURC_b.URSR = 1U;
        }

        while ((1U == p_reg->PURC_b.URE) && (0U < timeout_count))
        {
            timeout_count--;
        }

        /* Confirm upstream reception has actually stopped. */
        if (1U == p_reg->PURC_b.URE)
        {
            p_reg->PIC = saved_pic;
            r_rhsb_runtime_state_sync(p_instance_ctrl);

            return FSP_ERR_TIMEOUT;
        }

        /* Both engines are drained; request CONFIG and wait for hardware to acknowledge it. */
        p_reg->GC_b.OPS = (uint8_t) RHSB_STATE_CONFIG;
        timeout_count   = RHSB_STOP_TIMEOUT_LOOPS;

        while (((uint32_t) RHSB_STATE_CONFIG != (uint32_t) p_reg->GC_b.OPS) &&
               (0U < timeout_count))
        {
            timeout_count--;
        }

        /* Confirm the hardware actually reached CONFIG. */
        if ((uint32_t) RHSB_STATE_CONFIG != (uint32_t) p_reg->GC_b.OPS)
        {
            p_reg->PIC = saved_pic;
            r_rhsb_runtime_state_sync(p_instance_ctrl);

            return FSP_ERR_TIMEOUT;
        }
    }

    /* Hardware is in CONFIG; acknowledge every driver-owned status bit before the caller tears down the rest of
     * the control block. */
    p_reg->PSC = plus_psc_mask;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Preloads one MSC Plus downstream data frame in CONFIG state.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 * @param[in]     p_data          Pointer to one downstream frame.
 *
 * @retval FSP_SUCCESS          Frame was preloaded.
 * @retval FSP_ERR_INVALID_MODE Hardware state does not allow preload.
 * @retval FSP_ERR_INVALID_SIZE Configured frame width is invalid.
 * @retval FSP_ERR_IN_USE       DMA owns downstream data registers.
 * @retval FSP_ERR_UNSUPPORTED  Downstream mode is not supported.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_plus_downstream_preload (rhsb_instance_ctrl_t const * const p_instance_ctrl,
                                                     void const * const                 p_data)
{
    R_RHSB0_Type * p_reg = p_instance_ctrl->p_rhsb_reg;

    /* Read the configured downstream data/command widths directly from hardware, since preload runs before
     * Start and the control block does not cache them. */
    uint32_t const data_bit_len    = (uint32_t) p_reg->PDEC_b.DNDB;
    uint32_t const cmd_bit_len     = (uint32_t) p_reg->PDEC_b.DCBN;
    uint32_t const total_bits      = data_bit_len + cmd_bit_len;
    uint32_t const downstream_mode = (uint32_t) p_reg->PDCR_b.DMS;

    /* Preload is only valid in CONFIG state, before transmission is enabled, and while no DMA channel owns the
     * downstream data path. */
    FSP_ERROR_RETURN((uint32_t) RHSB_STATE_CONFIG == (uint32_t) p_reg->GC_b.OPS, FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(0U == p_reg->PDTC_b.DTE, FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(0U == p_reg->GC_b.DDDE, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(((uint32_t) RHSB_DOWNSTREAM_MODE_REPETITION == downstream_mode) ||
                     ((uint32_t) RHSB_DOWNSTREAM_MODE_TRIGGERED == downstream_mode),
                     FSP_ERR_UNSUPPORTED);
    FSP_ERROR_RETURN((1U <= data_bit_len) && (RHSB_DATA_BITS_MAX >= data_bit_len), FSP_ERR_INVALID_SIZE);
    FSP_ERROR_RETURN(RHSB_COMMAND_BITS_MAX >= cmd_bit_len, FSP_ERR_INVALID_SIZE);
    FSP_ERROR_RETURN(RHSB_DATA_BITS_MAX >= total_bits, FSP_ERR_INVALID_SIZE);

    /* Write the one preload frame directly into PDDR0/PDDR1 without touching any transfer bookkeeping or
     * interrupt enables, since transmission has not started yet. */
    r_rhsb_msc_plus_downstream_frame_write(p_reg, p_data, 0U, data_bit_len, cmd_bit_len, total_bits);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Queues MSC Plus downstream data frames.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 * @param[in]     p_data          Pointer to downstream frame data.
 * @param[in]     length          Number of frames to write.
 *
 * @retval FSP_SUCCESS          Data was queued.
 * @retval FSP_ERR_INVALID_MODE Hardware state does not allow the operation.
 * @retval FSP_ERR_IN_USE       DMA owns the downstream data path, or the repetition update window has closed.
 * @retval FSP_ERR_UNSUPPORTED  Downstream mode is unsupported, or the data-start interrupt is unavailable.
 * @retval FSP_ERR_INVALID_SIZE Configured frame width is invalid.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_plus_downstream_write (rhsb_instance_ctrl_t * const p_instance_ctrl,
                                                   void const * const           p_data,
                                                   uint32_t const               length)
{
    R_RHSB0_Type     * p_reg = p_instance_ctrl->p_rhsb_reg;
    rhsb_cfg_t const * p_cfg = p_instance_ctrl->p_cfg;

    uint32_t const data_bit_len    = (uint32_t) p_reg->PDEC_b.DNDB;
    uint32_t const cmd_bit_len     = (uint32_t) p_reg->PDEC_b.DCBN;
    uint32_t const total_bits      = data_bit_len + cmd_bit_len;
    uint32_t const ops_reg         = (uint32_t) p_reg->GC_b.OPS;
    uint32_t const status_reg      = p_reg->PCS;
    uint32_t const downstream_mode = (uint32_t) p_reg->PDCR_b.DMS;

    /* A runtime write requires the module to be running, hardware to actually be in ACTIVE/TEST, downstream
     * transmission enabled, and no DMA channel owning the data path. */
    FSP_ERROR_RETURN(true == p_instance_ctrl->started, FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(((uint32_t) RHSB_STATE_ACTIVE == ops_reg) ||
                     ((uint32_t) RHSB_STATE_TEST == ops_reg),
                     FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(1U == p_reg->PDTC_b.DTE, FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(0U == p_reg->GC_b.DDDE, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(((uint32_t) RHSB_DOWNSTREAM_MODE_REPETITION == downstream_mode) ||
                     ((uint32_t) RHSB_DOWNSTREAM_MODE_TRIGGERED == downstream_mode),
                     FSP_ERR_UNSUPPORTED);
    FSP_ERROR_RETURN((1U <= data_bit_len) && (RHSB_DATA_BITS_MAX >= data_bit_len), FSP_ERR_INVALID_SIZE);
    FSP_ERROR_RETURN(RHSB_COMMAND_BITS_MAX >= cmd_bit_len, FSP_ERR_INVALID_SIZE);
    FSP_ERROR_RETURN(RHSB_DATA_BITS_MAX >= total_bits, FSP_ERR_INVALID_SIZE);
    FSP_ERROR_RETURN(FSP_INVALID_VECTOR != p_cfg->int_line0_irq, FSP_ERR_UNSUPPORTED);

    /* In repetition mode, DFTSF is the update window for the next periodic frame. In triggered
     * mode, the first PDDR write after DTE enable is itself a documented trigger source, so DFTSF
     * may still be clear before the first runtime write. */
    if ((uint32_t) RHSB_DOWNSTREAM_MODE_REPETITION == downstream_mode)
    {
        FSP_ERROR_RETURN(0U != (status_reg & R_RHSB0_PCS_DFTSF_Msk), FSP_ERR_IN_USE);
    }

    /* Latch the transfer request: remember the source buffer/length and mark downstream transmission busy before
     * touching any register, so a completion interrupt arriving mid-setup still sees consistent state. */
    p_instance_ctrl->p_data_tx_buffer = p_data;
    p_instance_ctrl->data_count       = length;
    p_instance_ctrl->data_tx_count    = 0U;
    p_instance_ctrl->data_tx_busy     = true;

    /* Disable both frame-start and frame-done interrupts while the first frame is written, then clear the
     * frame-done status bit so a stale flag cannot be misread as this frame's completion. */
    p_reg->PIC &= (uint32_t) ~(R_RHSB0_PIC_DFTSIE_Msk | R_RHSB0_PIC_DFTDIE_Msk);
    p_reg->PSC  = R_RHSB0_PSC_DFTDC_Msk;

    /* A single-frame write only needs the frame-done interrupt; a multi-frame write below re-arms the correct
     * interrupt once the first frame is on the wire. */
    if (1U == length)
    {
        p_reg->PIC |= R_RHSB0_PIC_DFTDIE_Msk;
    }

    /* Write the first frame into PDDR0/PDDR1 and count it as transmitted. */
    r_rhsb_msc_plus_downstream_frame_write(p_reg,
                                           p_data,
                                           p_instance_ctrl->data_tx_count,
                                           data_bit_len,
                                           cmd_bit_len,
                                           total_bits);
    p_instance_ctrl->data_tx_count = p_instance_ctrl->data_tx_count + 1U;

    /* For a multi-frame batch, arm the frame-start interrupt if more frames remain to be queued, or the
     * frame-done interrupt if the frame just written is the last one. */
    if (1U < length)
    {
        uint32_t data_count    = p_instance_ctrl->data_count;
        uint32_t data_tx_count = p_instance_ctrl->data_tx_count;

        p_reg->PIC |= (data_tx_count < data_count) ?
                      R_RHSB0_PIC_DFTSIE_Msk : R_RHSB0_PIC_DFTDIE_Msk;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Queues MSC Plus downstream command frames.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 * @param[in]     p_command       Pointer to downstream command data.
 * @param[in]     length          Number of commands to write.
 *
 * @retval FSP_SUCCESS          Command was queued.
 * @retval FSP_ERR_INVALID_MODE Hardware state does not allow the operation.
 * @retval FSP_ERR_INVALID_SIZE Command sizing is invalid.
 * @retval FSP_ERR_IN_USE       Command transmission or DMA is already active.
 * @retval FSP_ERR_UNSUPPORTED  The command transmit interrupt is unavailable.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_plus_downstream_command_write (rhsb_instance_ctrl_t * const p_instance_ctrl,
                                                           void const * const           p_command,
                                                           uint32_t const               length)
{
    R_RHSB0_Type     * p_reg = p_instance_ctrl->p_rhsb_reg;
    rhsb_cfg_t const * p_cfg = p_instance_ctrl->p_cfg;

    uint32_t const command_bit_len = ((uint32_t) p_reg->PDTC_b.DNCB) + 1U;
    uint32_t const ops_reg         = (uint32_t) p_reg->GC_b.OPS;

    /* Command transmission requires hardware to actually be in ACTIVE/TEST. */
    if ((RHSB_OPS_ACTIVE != ops_reg) && (RHSB_OPS_TEST != ops_reg))
    {
        return FSP_ERR_INVALID_MODE;
    }

    if ((RHSB_UINT8_BITS > command_bit_len) || (RHSB_COMMAND_BITS_MAX < command_bit_len))
    {
        return FSP_ERR_INVALID_SIZE;
    }

    /* A command field must be configured (DCBN nonzero) and downstream transmission must be enabled. */
    if ((0U == p_reg->PDEC_b.DCBN) || (1U != p_reg->PDTC_b.DTE))
    {
        return FSP_ERR_INVALID_MODE;
    }

    /* Reject an overlapping command transmission request or a command path owned by DMA. */
    if ((0U != p_reg->PDTC_b.DCTR) || (0U != p_reg->GC_b.DCDDE))
    {
        return FSP_ERR_IN_USE;
    }

    if (FSP_INVALID_VECTOR == p_cfg->int_line1_irq)
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* Pack only the first command element now; any remaining elements are packed by the ISR as each prior one
     * completes. */
    uint32_t const raw_command = r_rhsb_msc_plus_downstream_command_get(p_command, 0U, command_bit_len);

    /* Latch the transfer request before touching hardware, so the ISR sees consistent state as soon as
     * transmission starts. */
    p_instance_ctrl->p_command_tx_buffer = p_command;
    p_instance_ctrl->command_count       = length;
    p_instance_ctrl->command_tx_count    = 1U;
    p_instance_ctrl->cmd_bit_length      = command_bit_len;
    p_instance_ctrl->command_tx_busy     = true;

    /* Clear the command start and done status flags. */
    p_reg->PSC = R_RHSB0_PSC_DCTSC_Msk | R_RHSB0_PSC_DCTDC_Msk;

    /* Arm only the command-start interrupt for now; the ISR re-arms command-done once the last element has been
     * written. */
    p_reg->PIC &= (uint32_t) ~(R_RHSB0_PIC_DCTSIE_Msk | R_RHSB0_PIC_DCTDIE_Msk);
    p_reg->PIC |= R_RHSB0_PIC_DCTSIE_Msk;

    p_reg->PDCD = raw_command;

    /* Request downstream command transmission start. */
    p_reg->PDTC_b.DCTR = 1U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reads cached MSC Plus upstream data.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 * @param[out]    p_data          Pointer to the destination buffer.
 *
 * @retval FSP_SUCCESS          Data was read.
 * @retval FSP_ERR_UNSUPPORTED  Selected protocol is not MSC Plus (parameter checking enabled).
 * @retval FSP_ERR_INVALID_SIZE Configured upstream data bit width is invalid (parameter checking enabled).
 * @retval FSP_ERR_NOT_FOUND    No unread data is available.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_plus_upstream_read (rhsb_instance_ctrl_t * const p_instance_ctrl, void * const p_data)
{
    R_RHSB0_Type const * p_reg        = p_instance_ctrl->p_rhsb_reg;
    uint32_t const       data_bit_len = (uint32_t) p_reg->PUEC_b.UNDB;

#if RHSB_CFG_PARAM_CHECKING_ENABLE
    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode, FSP_ERR_UNSUPPORTED);
    FSP_ERROR_RETURN((1U <= data_bit_len) && (RHSB_DATA_BITS_MAX >= data_bit_len), FSP_ERR_INVALID_SIZE);
#endif

    bool     has_data = false;
    uint64_t raw_data = 0ULL;

    /* Snapshot and consume the cached frame atomically with respect to the upstream data ISR, which writes these
     * same fields. */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    has_data = p_instance_ctrl->upstream_rx_ready;

    if (has_data)
    {
        raw_data = p_instance_ctrl->upstream_rx_data;
        p_instance_ctrl->upstream_rx_ready = false;
    }

    FSP_CRITICAL_SECTION_EXIT;

    FSP_ERROR_RETURN(has_data, FSP_ERR_NOT_FOUND);

    /* Mask to the configured data width in case any stray high bits were cached. */
    if (RHSB_DATA_BITS_MAX > data_bit_len)
    {
        raw_data &= ((1ULL << data_bit_len) - 1ULL);
    }

    /* Store the value into the smallest container type that fits the configured width, matching the element
     * type the caller is expected to have allocated. */
    if (RHSB_UINT8_BITS >= data_bit_len)
    {
        *((uint8_t *) p_data) = (uint8_t) raw_data;   /* PRQA S 0316 # Advisory R-11.5 */
    }
    else if (RHSB_UINT16_BITS >= data_bit_len)
    {
        *((uint16_t *) p_data) = (uint16_t) raw_data; /* PRQA S 0316 # Advisory R-11.5 */
    }
    else if (RHSB_UINT32_BITS >= data_bit_len)
    {
        *((uint32_t *) p_data) = (uint32_t) raw_data; /* PRQA S 0316 # Advisory R-11.5 */
    }
    else
    {
        *((uint64_t *) p_data) = raw_data;            /* PRQA S 0316 # Advisory R-11.5 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reads cached MSC Plus upstream command data.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 * @param[out]    p_command       Pointer to the destination buffer.
 *
 * @retval FSP_SUCCESS          Command was read.
 * @retval FSP_ERR_NOT_FOUND    No unread command is available.
 * @retval FSP_ERR_INVALID_SIZE Captured command sizing is invalid.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_plus_upstream_command_read (rhsb_instance_ctrl_t * const p_instance_ctrl,
                                                        void * const                 p_command)
{
    bool     has_command     = false;
    uint32_t command         = 0U;
    uint8_t  command_bit_len = 0U;

    /* Snapshot and consume the cached command atomically with respect to the upstream command ISR, which writes
     * these same fields. */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    has_command = p_instance_ctrl->upstream_command_available;

    if (has_command)
    {
        command         = p_instance_ctrl->upstream_command;
        command_bit_len = p_instance_ctrl->upstream_command_bit_len;
        p_instance_ctrl->upstream_command_available = false;
    }

    FSP_CRITICAL_SECTION_EXIT;

    FSP_ERROR_RETURN(has_command, FSP_ERR_NOT_FOUND);
    FSP_ERROR_RETURN((RHSB_UINT8_BITS <= command_bit_len) &&
                     (RHSB_COMMAND_BITS_MAX >= command_bit_len),
                     FSP_ERR_INVALID_SIZE);

    /* Store the value into the smallest container type that fits the captured command width; unlike the data
     * path, this is a direct cast, not a mask, since the command register already holds only valid bits. */
    if (RHSB_UINT8_BITS >= command_bit_len)
    {
        *((uint8_t *) p_command) = (uint8_t) command;   /* PRQA S 0316 # Advisory R-11.5 */
    }
    else if (RHSB_UINT16_BITS >= command_bit_len)
    {
        *((uint16_t *) p_command) = (uint16_t) command; /* PRQA S 0316 # Advisory R-11.5 */
    }
    else
    {
        *((uint32_t *) p_command) = (uint32_t) command; /* PRQA S 0316 # Advisory R-11.5 */
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Applies MSC Plus frame bit-count reconfiguration.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 * @param[in]     p_reconfig      Pointer to the reconfiguration settings.
 *
 * @retval FSP_SUCCESS              Reconfiguration completed.
 * @retval FSP_ERR_ASSERTION        The protocol extension is NULL.
 * @retval FSP_ERR_UNSUPPORTED      Selected protocol is not MSC Plus.
 * @retval FSP_ERR_INVALID_MODE     Hardware state does not allow the operation.
 * @retval FSP_ERR_IN_USE           A runtime transfer or unread cached data is active for a requested direction.
 * @retval FSP_ERR_INVALID_ARGUMENT Reconfiguration values are invalid.
 * @retval FSP_ERR_TIMEOUT          Hardware did not stop within the timeout.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_plus_reconfiguration (rhsb_instance_ctrl_t * const         p_instance_ctrl,
                                                  rhsb_reconfiguration_t const * const p_reconfig)
{
    R_RHSB0_Type              * p_reg    = p_instance_ctrl->p_rhsb_reg;
    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t   ops         = (uint32_t) p_reg->GC_b.OPS;
    bool const was_started = p_instance_ctrl->started;

    FSP_ERROR_RETURN(NULL != p_extend, FSP_ERR_ASSERTION);
    FSP_ERROR_RETURN(RHSB_PROTOCOL_MODE_MSC_PLUS == p_extend->protocol_mode, FSP_ERR_UNSUPPORTED);

    /* Reconfiguration is only valid from CONFIG, ACTIVE, or TEST. */
    FSP_ERROR_RETURN(((uint32_t) RHSB_STATE_CONFIG == ops) ||
                     ((uint32_t) RHSB_STATE_ACTIVE == ops) ||
                     ((uint32_t) RHSB_STATE_TEST == ops),
                     FSP_ERR_INVALID_MODE);

    /* If the module was started, hardware must actually be in ACTIVE/TEST (not a stale started flag). */
    FSP_ERROR_RETURN((false == was_started) ||
                     ((uint32_t) RHSB_STATE_ACTIVE == ops) ||
                     ((uint32_t) RHSB_STATE_TEST == ops),
                     FSP_ERR_INVALID_MODE);

    /* Each requested direction must be enabled by configuration and have no in-flight transfer or unread cache
     * that reconfiguration would corrupt. */
    if (p_reconfig->reconfigure_downstream)
    {
        FSP_ERROR_RETURN(true == p_extend->enable_downstream, FSP_ERR_INVALID_MODE);
        FSP_ERROR_RETURN(false == p_instance_ctrl->data_tx_busy, FSP_ERR_IN_USE);
        FSP_ERROR_RETURN(false == p_instance_ctrl->command_tx_busy, FSP_ERR_IN_USE);
    }

    if (p_reconfig->reconfigure_upstream)
    {
        FSP_ERROR_RETURN(true == p_extend->enable_upstream, FSP_ERR_INVALID_MODE);
        FSP_ERROR_RETURN(false == p_instance_ctrl->upstream_rx_ready, FSP_ERR_IN_USE);
        FSP_ERROR_RETURN(false == p_instance_ctrl->upstream_command_available, FSP_ERR_IN_USE);
    }

    uint32_t downstream_command_bits = 0U;
    uint32_t downstream_data_bits    = 0U;
    uint32_t upstream_command_bits   = 0U;
    uint32_t upstream_data_bits      = 0U;

    /* Validate the new downstream widths: each field within its own limit, and the combined frame within the
     * 64-bit maximum with at least one bit used. */
    if (p_reconfig->reconfigure_downstream)
    {
        downstream_command_bits = (uint32_t) p_reconfig->downstream.command_bit_count;
        downstream_data_bits    = (uint32_t) p_reconfig->downstream.data_bit_count;

        FSP_ERROR_RETURN(RHSB_COMMAND_BITS_MAX >= downstream_command_bits, FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(RHSB_DATA_BITS_MAX >= downstream_data_bits, FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((1U <= (downstream_command_bits + downstream_data_bits)) &&
                         (RHSB_DATA_BITS_MAX >= (downstream_command_bits + downstream_data_bits)),
                         FSP_ERR_INVALID_ARGUMENT);
    }

    /* Validate the new upstream widths the same way. */
    if (p_reconfig->reconfigure_upstream)
    {
        upstream_command_bits = (uint32_t) p_reconfig->upstream.command_bit_count;
        upstream_data_bits    = (uint32_t) p_reconfig->upstream.data_bit_count;

        FSP_ERROR_RETURN(RHSB_COMMAND_BITS_MAX >= upstream_command_bits, FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(RHSB_DATA_BITS_MAX >= upstream_data_bits, FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((1U <= (upstream_command_bits + upstream_data_bits)) &&
                         (RHSB_DATA_BITS_MAX >= (upstream_command_bits + upstream_data_bits)),
                         FSP_ERR_INVALID_ARGUMENT);
    }

    uint32_t saved_pic              = p_reg->PIC;
    uint32_t downstream_irq_mask    = 0U;
    uint32_t upstream_irq_mask      = 0U;
    bool     downstream_was_enabled = false;
    bool     upstream_was_enabled   = false;

    /* Build the interrupt masks for the directions being reconfigured, so they can be disabled during the
     * register update and selectively restored afterward. */
    if (p_reconfig->reconfigure_downstream)
    {
        downstream_irq_mask =
            R_RHSB0_PIC_DFTSIE_Msk |
            R_RHSB0_PIC_DFTDIE_Msk |
            R_RHSB0_PIC_DCTSIE_Msk |
            R_RHSB0_PIC_DCTDIE_Msk;
    }

    if (p_reconfig->reconfigure_upstream)
    {
        upstream_irq_mask =
            R_RHSB0_PIC_UFRIE_Msk |
            R_RHSB0_PIC_UCRIE_Msk;
    }

    p_reg->PIC &= (uint32_t) ~(downstream_irq_mask | upstream_irq_mask);

    /* If the module is running and downstream is being reconfigured, request a downstream stop and remember
     * whether it was actually enabled so it can be re-armed afterward. */
    if (was_started && p_reconfig->reconfigure_downstream)
    {
        if (1U == p_reg->PDTC_b.DTE)
        {
            downstream_was_enabled = true;
            p_reg->PDTC_b.DTSR     = 1U;
        }
    }

    /* Do the same for upstream reception. */
    if (was_started && p_reconfig->reconfigure_upstream)
    {
        if (1U == p_reg->PURC_b.URE)
        {
            upstream_was_enabled = true;
            p_reg->PURC_b.URSR   = 1U;
        }
    }

    /* Wait for the downstream engine to actually stop before touching its width fields. */
    if (was_started && p_reconfig->reconfigure_downstream)
    {
        uint32_t timeout_count = RHSB_STOP_TIMEOUT_LOOPS;

        while ((1U == p_reg->PDTC_b.DTE) && (0U < timeout_count))
        {
            timeout_count--;
        }

        /* Confirm downstream transmission has actually stopped. */
        if (1U == p_reg->PDTC_b.DTE)
        {
            p_reg->PIC = saved_pic;

            return FSP_ERR_TIMEOUT;
        }
    }

    /* Wait for the upstream engine to actually stop before touching its width fields. On timeout, also restore
     * the downstream engine (already stopped above) back to running before reporting failure, so a partial
     * reconfiguration does not leave downstream silently disabled. */
    if (was_started && p_reconfig->reconfigure_upstream)
    {
        uint32_t timeout_count = RHSB_STOP_TIMEOUT_LOOPS;

        while ((1U == p_reg->PURC_b.URE) && (0U < timeout_count))
        {
            timeout_count--;
        }

        /* Confirm upstream reception has actually stopped. */
        if (1U == p_reg->PURC_b.URE)
        {
            if (downstream_was_enabled)
            {
                p_reg->PDTC_b.DTE = 1U;

                if ((uint32_t) RHSB_DOWNSTREAM_MODE_TRIGGERED == (uint32_t) p_reg->PDCR_b.DMS)
                {
                    p_reg->PSC = R_RHSB0_PSC_DFTSC_Msk;
                }
            }

            p_reg->PIC = saved_pic;

            return FSP_ERR_TIMEOUT;
        }
    }

    /* Both drained engines are now idle; clear the software-side transfer/cache state for each direction being
     * reconfigured, atomically with respect to the ISRs that would otherwise touch the same fields. */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    if (p_reconfig->reconfigure_downstream)
    {
        p_instance_ctrl->p_data_tx_buffer    = NULL;
        p_instance_ctrl->data_count          = 0U;
        p_instance_ctrl->data_tx_count       = 0U;
        p_instance_ctrl->data_tx_busy        = false;
        p_instance_ctrl->p_command_tx_buffer = NULL;
        p_instance_ctrl->command_count       = 0U;
        p_instance_ctrl->command_tx_count    = 0U;
        p_instance_ctrl->cmd_bit_length      = 0U;
        p_instance_ctrl->command_tx_busy     = false;
    }

    if (p_reconfig->reconfigure_upstream)
    {
        p_instance_ctrl->upstream_rx_data           = 0ULL;
        p_instance_ctrl->upstream_rx_data_bytes     = 0U;
        p_instance_ctrl->upstream_rx_ready          = false;
        p_instance_ctrl->upstream_command           = 0U;
        p_instance_ctrl->upstream_command_bit_len   = 0U;
        p_instance_ctrl->upstream_command_available = false;
    }

    FSP_CRITICAL_SECTION_EXIT;

    /* Write the validated new bit-width fields into the element-count registers. */
    if (p_reconfig->reconfigure_downstream)
    {
        p_reg->PDEC_b.DCBN = downstream_command_bits;
        p_reg->PDEC_b.DNDB = downstream_data_bits;
    }

    if (p_reconfig->reconfigure_upstream)
    {
        p_reg->PUEC_b.UCBN = upstream_command_bits;
        p_reg->PUEC_b.UNDB = upstream_data_bits;
    }

    /* Re-enable each engine that was running before reconfiguration and belonged to a direction that was
     * touched. Downstream in triggered mode also needs its frame-start status flag re-armed, since re-enabling
     * DTE alone does not restore it. */
    if (was_started && upstream_was_enabled)
    {
        p_reg->PURC_b.URE = 1U;
    }

    if (was_started && downstream_was_enabled)
    {
        p_reg->PDTC_b.DTE = 1U;

        if ((uint32_t) RHSB_DOWNSTREAM_MODE_TRIGGERED == (uint32_t) p_reg->PDCR_b.DMS)
        {
            p_reg->PSC = R_RHSB0_PSC_DFTSC_Msk;
        }
    }

    /* Restore every interrupt-enable bit except the downstream sources, which the next DownstreamWrite/
     * DownstreamCommandWrite call re-arms as needed. */
    saved_pic               &= (uint32_t) ~downstream_irq_mask;
    p_reg->PIC               = saved_pic;
    p_instance_ctrl->started = was_started;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Returns MSC Plus persistent upstream protocol interrupt sources for Start.
 *
 * @param[in] p_instance_ctrl Pointer to the RHSB instance control block.
 *
 * @return PIC mask for upstream receive, error, timeout, and external interrupt sources.
 **********************************************************************************************************************/
static uint32_t r_rhsb_msc_plus_persistent_upstream_pic_mask (rhsb_instance_ctrl_t const * const p_instance_ctrl)
{
    rhsb_cfg_t const          * p_cfg          = p_instance_ctrl->p_cfg;
    rhsb_extended_cfg_t const * p_extend       = (rhsb_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    rhsb_msc_plus_cfg_t const * p_msc_plus_cfg = r_rhsb_msc_plus_cfg_get(p_extend);
    rhsb_upstream_cfg_t const * p_upstream_cfg = p_msc_plus_cfg->p_upstream_cfg;

    uint32_t mask = 0U;

    if ((FSP_INVALID_VECTOR != p_cfg->int_line5_irq) &&
        (0U < p_upstream_cfg->number_of_data_bit))
    {
        /* Enable the data-frame-received interrupt only if its line is wired and a data field is configured. */
        mask |= R_RHSB0_PIC_UFRIE_Msk;
    }

    if ((FSP_INVALID_VECTOR != p_cfg->int_line3_irq) &&
        (0U < p_upstream_cfg->number_of_cmd_bit))
    {
        /* Enable the command-received interrupt only if its line is wired and a command field is configured. */
        mask |= R_RHSB0_PIC_UCRIE_Msk;
    }

    if ((RHSB_UPSTREAM_EXT_INT_ENABLED == p_upstream_cfg->ext_int.ext_int0_enable) &&
        (FSP_INVALID_VECTOR != p_cfg->int_line6_irq))
    {
        mask |= R_RHSB0_PIC_UEI0E_Msk;
    }

    if ((RHSB_UPSTREAM_EXT_INT_ENABLED == p_upstream_cfg->ext_int.ext_int1_enable) &&
        (FSP_INVALID_VECTOR != p_cfg->int_line7_irq))
    {
        mask |= R_RHSB0_PIC_UEI1E_Msk;
    }

    if (FSP_INVALID_VECTOR != p_cfg->int_line4_irq)
    {
        /* Enable the whole upstream error group, plus the timeout source if the config enables the upstream
         * timeout feature. */
        mask |= RHSB_UPSTREAM_ERROR_PIC_MASK;

        if (RHSB_UPSTREAM_TIMEOUT_ENABLED == p_upstream_cfg->timeout_enable)
        {
            mask |= RHSB_UPSTREAM_TIMEOUT_ERROR_PIC_MASK;
        }
    }

    return mask;
}

/*******************************************************************************************************************//**
 * Returns MSC Plus persistent downstream protocol interrupt sources for Start.
 *
 * @param[in] p_instance_ctrl Pointer to the RHSB instance control block.
 *
 * @return PIC mask for downstream emergency sources.
 **********************************************************************************************************************/
static uint32_t r_rhsb_msc_plus_persistent_downstream_pic_mask (rhsb_instance_ctrl_t const * const p_instance_ctrl)
{
    rhsb_cfg_t const            * p_cfg          = p_instance_ctrl->p_cfg;
    rhsb_extended_cfg_t const   * p_extend       = (rhsb_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    rhsb_msc_plus_cfg_t const   * p_msc_plus_cfg = r_rhsb_msc_plus_cfg_get(p_extend);
    rhsb_downstream_cfg_t const * p_down_cfg     = p_msc_plus_cfg->p_downstream_cfg;

    uint32_t mask = 0U;

    if ((FSP_INVALID_VECTOR != p_cfg->int_line2_irq) &&
        (RHSB_EMERGENCY_FUNC_ENABLED == p_down_cfg->emergency_enable))
    {
        /* The detected-edge interrupt only applies in edge-trigger mode; the transmission-done interrupt applies
         * whenever the emergency function is enabled, regardless of trigger mode. */
        if (RHSB_EMERGENCY_TRIGGER_EDGE == p_down_cfg->emergency_mode)
        {
            /* Downstream Emergency Detected Interrupt Enable */
            mask |= R_RHSB0_PIC_DEDIE_Msk;
        }

        /* Downstream Emergency Transmission Done Interrupt Enable */
        mask |= R_RHSB0_PIC_DETDIE_Msk;
    }

    return mask;
}

/*******************************************************************************************************************//**
 * Reads one queued downstream data value out of the caller's transmit buffer.
 *
 * @param[in] p_data       Pointer to the caller's downstream transmit buffer.
 * @param[in] index        Index of the frame to read from the buffer.
 * @param[in] data_bit_len Configured downstream data width in bits.
 *
 * @return The queued data value, masked to the configured width.
 **********************************************************************************************************************/
static uint64_t r_rhsb_msc_plus_downstream_data_get (void const * const p_data,
                                                     uint32_t const     index,
                                                     uint32_t const     data_bit_len)
{
    uint64_t raw_data;

    /* Index the source array using the element type matching the configured data width. */
    if (RHSB_UINT8_BITS >= data_bit_len)
    {
        raw_data = (uint64_t) ((uint8_t const *) p_data)[index];  /* PRQA S 0316 # Advisory R-11.5 */
    }
    else if (RHSB_UINT16_BITS >= data_bit_len)
    {
        raw_data = (uint64_t) ((uint16_t const *) p_data)[index]; /* PRQA S 0316 # Advisory R-11.5 */
    }
    else if (RHSB_UINT32_BITS >= data_bit_len)
    {
        raw_data = (uint64_t) ((uint32_t const *) p_data)[index]; /* PRQA S 0316 # Advisory R-11.5 */
    }
    else
    {
        raw_data = ((uint64_t const *) p_data)[index];            /* PRQA S 0316 # Advisory R-11.5 */
    }

    /* Mask to the configured width in case the caller's element holds unused high bits. */
    if (RHSB_DATA_BITS_MAX > data_bit_len)
    {
        raw_data &= ((1ULL << data_bit_len) - 1ULL);
    }

    return raw_data;
}

/*******************************************************************************************************************//**
 * Reads one queued downstream command value out of the caller's command buffer.
 *
 * @param[in] p_command       Pointer to the caller's downstream command buffer.
 * @param[in] command_index   Index of the command to read from the buffer.
 * @param[in] command_bit_len Configured downstream command width in bits.
 *
 * @return The queued command value, masked to the configured width.
 **********************************************************************************************************************/
static uint32_t r_rhsb_msc_plus_downstream_command_get (void const * const p_command,
                                                        uint32_t const     command_index,
                                                        uint32_t const     command_bit_len)
{
    uint32_t raw_command;

    /* Index the source array using the element type matching the configured command width. */
    if (RHSB_UINT8_BITS >= command_bit_len)
    {
        raw_command = (uint32_t) ((uint8_t const *) p_command)[command_index];  /* PRQA S 0316 # Advisory R-11.5 */
    }
    else if (RHSB_UINT16_BITS >= command_bit_len)
    {
        raw_command = (uint32_t) ((uint16_t const *) p_command)[command_index]; /* PRQA S 0316 # Advisory R-11.5 */
    }
    else
    {
        raw_command = ((uint32_t const *) p_command)[command_index];            /* PRQA S 0316 # Advisory R-11.5 */
    }

    /* Mask to the configured width in case the caller's element holds unused high bits. */
    if (RHSB_COMMAND_BITS_MAX > command_bit_len)
    {
        raw_command &= ((1UL << command_bit_len) - 1UL);
    }

    return raw_command;
}

/*******************************************************************************************************************//**
 * Reads one received upstream frame out of the hardware data registers.
 *
 * @param[in] p_reg      Pointer to the RHSB peripheral register block.
 * @param[in] total_bits Configured upstream frame width in bits.
 *
 * @return The reassembled upstream frame value.
 **********************************************************************************************************************/
static uint64_t r_rhsb_msc_plus_upstream_frame_get (R_RHSB0_Type const * const p_reg, uint32_t const total_bits)
{
    uint64_t raw_frame;

    if (RHSB_UINT32_BITS >= total_bits)
    {
        raw_frame = (uint64_t) p_reg->PUDR0;
    }
    else
    {
        /* PUDR1 only holds valid data above 32 bits. */
        uint32_t const low_data  = p_reg->PUDR0;
        uint32_t const high_data = p_reg->PUDR1;

        /* Reassemble the 64-bit frame from the two 32-bit halves. */
        raw_frame = ((uint64_t) high_data << RHSB_UINT32_BITS) | (uint64_t) low_data;
    }

    return raw_frame;
}

/*******************************************************************************************************************//**
 * Writes one packed MSC Plus downstream frame into PDDR registers.
 *
 * @param[in,out] p_reg        Pointer to RHSB registers.
 * @param[in]     p_data       Pointer to downstream frame data.
 * @param[in]     frame_index  Frame index in the source array.
 * @param[in]     data_bit_len MSC Plus timer-data payload width in bits.
 * @param[in]     cmd_bit_len  MSC Plus command-bit field width in the downstream frame.
 * @param[in]     total_bits   Total configured downstream frame width.
 **********************************************************************************************************************/
static void r_rhsb_msc_plus_downstream_frame_write (R_RHSB0_Type * const p_reg,
                                                    void const * const   p_data,
                                                    uint32_t const       frame_index,
                                                    uint32_t const       data_bit_len,
                                                    uint32_t const       cmd_bit_len,
                                                    uint32_t const       total_bits)
{
    uint64_t raw_data = 0ULL;

    /* Index the source array using the element type matching the configured data width. */
    if (RHSB_UINT8_BITS >= data_bit_len)
    {
        raw_data = (uint64_t) ((uint8_t const *) p_data)[frame_index];  /* PRQA S 0316 # Advisory R-11.5 */
    }
    else if (RHSB_UINT16_BITS >= data_bit_len)
    {
        raw_data = (uint64_t) ((uint16_t const *) p_data)[frame_index]; /* PRQA S 0316 # Advisory R-11.5 */
    }
    else if (RHSB_UINT32_BITS >= data_bit_len)
    {
        raw_data = (uint64_t) ((uint32_t const *) p_data)[frame_index]; /* PRQA S 0316 # Advisory R-11.5 */
    }
    else
    {
        raw_data = ((uint64_t const *) p_data)[frame_index];            /* PRQA S 0316 # Advisory R-11.5 */
    }

    /* Mask to the configured width in case the caller's element holds unused high bits. */
    if (RHSB_DATA_BITS_MAX > data_bit_len)
    {
        raw_data &= ((1ULL << data_bit_len) - 1ULL);
    }

    /* Shift the data payload above the command-bit field, so it lands in the DFTE bit range the data source
     * select registers were configured for (above the command field). */
    uint64_t const payload = raw_data << cmd_bit_len;

    /* Write the low 32 bits into PDDR0 unconditionally. */
    p_reg->PDDR0 = (uint32_t) (payload & RHSB_UINT32_MASK);

    /* Only write PDDR1 when the frame is wider than 32 bits; writing it otherwise would touch a register field
     * this frame does not use. */
    if (RHSB_UINT32_BITS < total_bits)
    {
        p_reg->PDDR1 = (uint32_t) ((payload >> RHSB_UINT32_BITS) & RHSB_UINT32_MASK);
    }
}

/* MSC Standard */

/*******************************************************************************************************************//**
 * Configures RHSB for MSC Standard mode.
 *
 * @param[in,out] p_ctrl Pointer to the RHSB instance control block.
 *
 * @retval FSP_SUCCESS     Configuration completed.
 * @retval FSP_ERR_TIMEOUT Hardware state transition timed out.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_standard_config (rhsb_instance_ctrl_t * const p_ctrl)
{
    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Move hardware into the MSC Standard CONFIG state before touching any protocol register. */
    fsp_err_t err = r_rhsb_state_transition(p_ctrl, RHSB_STATE_MSC_CONFIG);

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Start with every MSC Standard interrupt source disabled; Start() enables the ones this run needs. */
    p_ctrl->p_rhsb_reg->IC = 0U;

    /* Program only the directions this configuration enables. */
    if (p_extend->enable_downstream)
    {
        r_rhsb_msc_standard_downstream_config(p_ctrl);
    }

    if (p_extend->enable_upstream)
    {
        r_rhsb_msc_standard_upstream_config(p_ctrl);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Applies MSC Standard downstream configuration registers.
 *
 * @param[in,out] p_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_standard_downstream_config (rhsb_instance_ctrl_t const * const p_ctrl)
{
    rhsb_extended_cfg_t const     * p_extend           = (rhsb_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    rhsb_msc_standard_cfg_t const * p_msc_standard_cfg = r_rhsb_msc_standard_cfg_get(p_extend);
    R_RHSB0_Type * p_reg = p_ctrl->p_rhsb_reg;

    /* Downstream Mode Select */
    uint32_t dcr_val = r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->downstream_mode,
                                         R_RHSB0_DCR_DMS_Msk,
                                         R_RHSB0_DCR_DMS_Pos);

    /* Emergency Input Polarity */
    dcr_val |= r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->emergency_polarity,
                                 R_RHSB0_DCR_EIP_Msk,
                                 R_RHSB0_DCR_EIP_Pos);

    /* Emergency Input Mode */
    dcr_val |=
        r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->emergency_mode, R_RHSB0_DCR_EIM_Msk, R_RHSB0_DCR_EIM_Pos);

    /* Emergency Enable */
    dcr_val |=
        r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->emergency_enable, R_RHSB0_DCR_EE_Msk, R_RHSB0_DCR_EE_Pos);

    /* Clock Active Control */
    dcr_val |= r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->clock_active, R_RHSB0_DCR_CAC_Msk, R_RHSB0_DCR_CAC_Pos);

    /* Clock Line Polarity */
    dcr_val |= r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->clock_phase, R_RHSB0_DCR_CLP_Msk, R_RHSB0_DCR_CLP_Pos);

    /* Repetition Period */
    dcr_val |= r_rhsb_field_prep(((uint32_t) p_msc_standard_cfg->repetition_period - 1U),
                                 R_RHSB0_DCR_REP_Msk,
                                 R_RHSB0_DCR_REP_Pos);

    /* Command Transmission Delay */
    dcr_val |= r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->command_transmission_delay,
                                 R_RHSB0_DCR_CTD_Msk,
                                 R_RHSB0_DCR_CTD_Pos);

    /* Command Insertion Method */
    dcr_val |= r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->command_insertion_method,
                                 R_RHSB0_DCR_CIM_Msk,
                                 R_RHSB0_DCR_CIM_Pos);

    /* Downstream Bit Rate */
    dcr_val |= r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->bit_rate, R_RHSB0_DCR_DBR_Msk, R_RHSB0_DCR_DBR_Pos);

    /* Downstream Frame Passive Length */
    dcr_val |= r_rhsb_field_prep(((uint32_t) p_msc_standard_cfg->passive_length - 1U),
                                 R_RHSB0_DCR_DFP_Msk,
                                 R_RHSB0_DCR_DFP_Pos);

    /* Sequence Length Select */
    dcr_val |= r_rhsb_field_prep(((uint32_t) p_msc_standard_cfg->sequence_length - 1U),
                                 R_RHSB0_DCR_SLS_Msk,
                                 R_RHSB0_DCR_SLS_Pos);

    /* Commit the fully assembled downstream control register. */
    p_reg->DCR = dcr_val;

    /* Remaining registers are written directly (not through field_prep) since each holds a single logical value;
     * reserved-bit masks are applied where the field does not span the whole register. */

    /* Data Element Configuration */
    p_reg->DEC = p_msc_standard_cfg->data_element_config & RHSB_MSC_STANDARD_DEC_CFG_MASK;

    /* Slave Device Configuration */
    p_reg->SDC0 = p_msc_standard_cfg->slave_device_config & RHSB_MSC_STANDARD_SDC0_CFG_MASK;

    /* Data Source Configuration 0 */
    p_reg->DEBA0 = p_msc_standard_cfg->data_source_configuration[0];

    /* Data Source Configuration 1 */
    p_reg->DEBA1 = p_msc_standard_cfg->data_source_configuration[1];

    /* Data Source Configuration 2 */
    p_reg->DEBA2 = p_msc_standard_cfg->data_source_configuration[2];

    /* Data Source Configuration 3 */
    p_reg->DEBA3 = p_msc_standard_cfg->data_source_configuration[3];

    /* Emergency Bit Enable 0 */
    p_reg->EBE0 = p_msc_standard_cfg->emergency_bit_enable[0];

    /* Emergency Bit Enable 1 */
    p_reg->EBE1 = p_msc_standard_cfg->emergency_bit_enable[1];

    /* Emergency Data 0 */
    p_reg->DED0 = p_msc_standard_cfg->emergency_data[0];

    /* Emergency Data 1 */
    p_reg->DED1 = p_msc_standard_cfg->emergency_data[1];

    /* Number of Command Bits */
    p_reg->DTC = r_rhsb_field_prep(((uint32_t) p_msc_standard_cfg->command_bit_count - 1U),
                                   R_RHSB0_DTC_NCB_Msk,
                                   R_RHSB0_DTC_NCB_Pos);

    /* Sequence Length Select Period 1 */
    p_reg->DCR1 = r_rhsb_field_prep(((uint32_t) p_msc_standard_cfg->sequence_length_period1 - 1U),
                                    R_RHSB0_DCR1_SLS1_Msk,
                                    R_RHSB0_DCR1_SLS1_Pos);

    /* Delay Control 0 */
    p_reg->DDC0 = p_msc_standard_cfg->delay_control0 & RHSB_MSC_STANDARD_DDC0_CFG_MASK;

    /* Delay Control 2 */
    p_reg->DDC2 = p_msc_standard_cfg->delay_control2 & RHSB_MSC_STANDARD_DDC2_CFG_MASK;

    /* Embedded Command Configuration 0 */
    p_reg->DECC0 = p_msc_standard_cfg->embedded_command_config[0] & RHSB_MSC_STANDARD_DECC_CFG_MASK;

    /* Embedded Command Configuration 1 */
    p_reg->DECC1 = p_msc_standard_cfg->embedded_command_config[1] & RHSB_MSC_STANDARD_DECC_CFG_MASK;

    /* Embedded Command Configuration 2 */
    p_reg->DECC2 = p_msc_standard_cfg->embedded_command_config[2] & RHSB_MSC_STANDARD_DECC_CFG_MASK;

    /* Embedded Command Configuration 3 */
    p_reg->DECC3 = p_msc_standard_cfg->embedded_command_config[3] & RHSB_MSC_STANDARD_DECC_CFG_MASK;
}

/*******************************************************************************************************************//**
 * Applies MSC Standard upstream configuration registers.
 *
 * @param[in,out] p_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_standard_upstream_config (rhsb_instance_ctrl_t const * const p_ctrl)
{
    rhsb_extended_cfg_t const     * p_extend           = (rhsb_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    rhsb_msc_standard_cfg_t const * p_msc_standard_cfg = r_rhsb_msc_standard_cfg_get(p_extend);
    R_RHSB0_Type * p_reg = p_ctrl->p_rhsb_reg;

    /* Frame Storing Method */
    uint32_t ucr_val = r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->frame_storing_method,
                                         R_RHSB0_UCR_FSM_Msk,
                                         R_RHSB0_UCR_FSM_Pos);

    /* Upstream Mode Select */
    ucr_val |=
        r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->upstream_mode, R_RHSB0_UCR_UMS_Msk, R_RHSB0_UCR_UMS_Pos);

    /* Upstream Timeout Enable */
    ucr_val |= r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->upstream_timeout_enable,
                                 R_RHSB0_UCR_TOE_Msk,
                                 R_RHSB0_UCR_TOE_Pos);

    /* Upstream Timeout Period */
    ucr_val |= r_rhsb_field_prep(((uint32_t) p_msc_standard_cfg->upstream_timeout_period - 1U),
                                 R_RHSB0_UCR_RTO_Msk,
                                 R_RHSB0_UCR_RTO_Pos);

    /* Upstream Frame Type 0 */
    uint32_t ucc_val = r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->upstream_frame_type[0],
                                         R_RHSB0_UCC_UFT0_Msk,
                                         R_RHSB0_UCC_UFT0_Pos);

    /* Upstream Stop Bit Number 0 */
    ucc_val |= r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->upstream_stop_bits[0],
                                 R_RHSB0_UCC_SBN0_Msk,
                                 R_RHSB0_UCC_SBN0_Pos);

    /* Upstream Input Line Polarity 0 */
    ucc_val |= r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->upstream_input_polarity[0],
                                 R_RHSB0_UCC_ILP0_Msk,
                                 R_RHSB0_UCC_ILP0_Pos);

    /* Upstream Parity Control 0 */
    ucc_val |= r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->upstream_parity[0],
                                 R_RHSB0_UCC_PC0_Msk,
                                 R_RHSB0_UCC_PC0_Pos);

    /* Upstream Bit Rate 0 */
    ucc_val |= r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->upstream_bit_rate[0],
                                 R_RHSB0_UCC_UBR0_Msk,
                                 R_RHSB0_UCC_UBR0_Pos);

    /* Upstream Frame Type 1 */
    ucc_val |= r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->upstream_frame_type[1],
                                 R_RHSB0_UCC_UFT1_Msk,
                                 R_RHSB0_UCC_UFT1_Pos);

    /* Upstream Stop Bit Number 1 */
    ucc_val |= r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->upstream_stop_bits[1],
                                 R_RHSB0_UCC_SBN1_Msk,
                                 R_RHSB0_UCC_SBN1_Pos);

    /* Upstream Input Line Polarity 1 */
    ucc_val |= r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->upstream_input_polarity[1],
                                 R_RHSB0_UCC_ILP1_Msk,
                                 R_RHSB0_UCC_ILP1_Pos);

    /* Upstream Parity Control 1 */
    ucc_val |= r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->upstream_parity[1],
                                 R_RHSB0_UCC_PC1_Msk,
                                 R_RHSB0_UCC_PC1_Pos);

    /* Upstream Bit Rate 1 */
    ucc_val |= r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->upstream_bit_rate[1],
                                 R_RHSB0_UCC_UBR1_Msk,
                                 R_RHSB0_UCC_UBR1_Pos);

    /* Commit the fully assembled upstream channel-configuration register (covers both upstream channels 0/1). */
    p_reg->UCC = ucc_val;

    /* Active Channel Configuration */
    p_reg->UCS = r_rhsb_field_prep((uint32_t) p_msc_standard_cfg->active_channel_config,
                                   R_RHSB0_UCS_ACC_Msk,
                                   R_RHSB0_UCS_ACC_Pos);

    /* Commit the upstream control register last, since UE (enable) is part of it and the channel/mode registers
     * above must already hold their final values before reception can start. */
    p_reg->UCR = ucr_val;

    /* Interrupt Control */
    p_reg->IC = 0U;
}

/*******************************************************************************************************************//**
 * Starts MSC Standard downstream and upstream operation based on the enabled directions.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 *
 * @retval FSP_SUCCESS          Operation started.
 * @retval FSP_ERR_ASSERTION    The MSC Standard sub-configuration is NULL (parameter checking enabled).
 * @retval FSP_ERR_INVALID_MODE Hardware is not in the MSC_CONFIG state.
 * @retval FSP_ERR_IN_USE       An enabled embedded-command data register is not empty.
 * @retval FSP_ERR_TIMEOUT      Hardware state transition timed out.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_standard_start (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    R_RHSB0_Type              * p_reg    = p_instance_ctrl->p_rhsb_reg;
    rhsb_cfg_t const          * p_cfg    = p_instance_ctrl->p_cfg;
    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

#if RHSB_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != r_rhsb_msc_standard_cfg_get(p_extend));
    FSP_ERROR_RETURN((uint32_t) RHSB_STATE_MSC_CONFIG == (uint32_t) p_reg->GC_b.OPS, FSP_ERR_INVALID_MODE);
#endif

    /* Repeat the same state check without param checking, so Start still rejects an unexpected hardware state
     * when RHSB_CFG_PARAM_CHECKING_ENABLE is off. */
    if ((uint32_t) RHSB_STATE_MSC_CONFIG != (uint32_t) p_reg->GC_b.OPS)
    {
        return FSP_ERR_INVALID_MODE;
    }

    uint32_t const persistent_ic_mask = r_rhsb_msc_standard_ic_mask(p_instance_ctrl);

    /* Enable the upstream receiver before the state transition below, since entering MSC_ACTIVE/MSC_TEST is what
     * actually starts the hardware sampling upstream data. */
    if (p_extend->enable_upstream)
    {
        /* Upstream Enable */
        p_reg->UCR_b.UE = 1U;
    }

    fsp_err_t err = FSP_SUCCESS;

    /* Loopback configurations enter MSC_TEST; everything else enters MSC_ACTIVE. */
    if (RHSB_LOOPBACK_ENABLE == p_extend->loopback_mode)
    {
        err = r_rhsb_state_transition(p_instance_ctrl, RHSB_STATE_MSC_TEST);
    }
    else
    {
        err = r_rhsb_state_transition(p_instance_ctrl, RHSB_STATE_MSC_ACTIVE);
    }

    if (FSP_SUCCESS != err)
    {
        /* Clears UCR.UE */
        p_reg->UCR_b.UE = 0U;
    }

    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Clear stale MSC Standard status flags before enabling interrupt sources. */
    p_reg->IS = ~RHSB_MSC_STANDARD_IS_CLEAR_MASK;

    /* Enable persistent MSC interrupt sources. */
    p_reg->IC = persistent_ic_mask;

    if (p_extend->enable_downstream)
    {
        /* Downstream Transmission Enable */
        p_reg->DTC_b.DTE = 1U;

        /* Load any configured one-shot embedded commands now that downstream is enabled and hardware has
         * entered ACTIVE/TEST; if a target register was not empty, undo the partial start by stopping again. */
        err = r_rhsb_msc_standard_embedded_commands_load(p_instance_ctrl);

        if (FSP_SUCCESS != err)
        {
            /* Clears UCR.UE */
            p_reg->UCR_b.UE = 0U;

            fsp_err_t const stop_err = r_rhsb_msc_standard_stop(p_instance_ctrl);

            return (FSP_SUCCESS == stop_err) ? err : stop_err;
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Loads configured MSC Standard embedded commands after ACTIVE/TEST entry and downstream enable.
 *
 * Writing DECD starts the corresponding one-shot embedded-command transmission, so each DECS/DECD pair is written
 * only after all enabled command data registers have been confirmed empty.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 *
 * @retval FSP_SUCCESS    All enabled embedded commands were loaded.
 * @retval FSP_ERR_IN_USE At least one enabled embedded-command data register was not empty.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_standard_embedded_commands_load (rhsb_instance_ctrl_t const * const p_instance_ctrl)
{
    rhsb_extended_cfg_t const     * p_extend  = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    rhsb_msc_standard_cfg_t const * p_msc_cfg = r_rhsb_msc_standard_cfg_get(p_extend);
    R_RHSB0_Type * p_reg = p_instance_ctrl->p_rhsb_reg;
    uint32_t const condition_masks[RHSB_MSC_STANDARD_DFTE_SLOT_COUNT] =
    {
        R_RHSB0_IS_ED0CF_Msk,
        R_RHSB0_IS_ED1CF_Msk,
        R_RHSB0_IS_ED2CF_Msk,
        R_RHSB0_IS_ED3CF_Msk,
    };

    /* First pass: verify every enabled slot's data register is empty before writing any of them, so a mid-load
     * failure never leaves some commands loaded and others rejected. */
    for (uint32_t i = 0U; i < RHSB_MSC_STANDARD_DFTE_SLOT_COUNT; i++)
    {
        uint32_t const denb = (p_msc_cfg->embedded_command_config[i] & R_RHSB0_DECC0_DENB_Msk) >>
                              R_RHSB0_DECC0_DENB_Pos;

        if (0U != denb)
        {
            FSP_ERROR_RETURN(0U == (p_reg->IS & condition_masks[i]), FSP_ERR_IN_USE);
        }
    }

    /* Second pass: every slot has been verified, so load the size and data registers for each enabled slot.
     * Writing DECDi is what triggers that slot's one-shot embedded-command transmission. */
    for (uint32_t i = 0U; i < RHSB_MSC_STANDARD_DFTE_SLOT_COUNT; i++)
    {
        uint32_t const denb = (p_msc_cfg->embedded_command_config[i] & R_RHSB0_DECC0_DENB_Msk) >>
                              R_RHSB0_DECC0_DENB_Pos;

        if (0U == denb)
        {
            continue;
        }

        uint32_t const size = (uint32_t) p_msc_cfg->embedded_command_size[i] & RHSB_MSC_STANDARD_DECS_CFG_MASK;

        switch (i)
        {
            case 0U:
            {
                p_reg->DECS0 = size;
                p_reg->DECD0 = p_msc_cfg->embedded_command_data[0];
                break;
            }

            case 1U:
            {
                p_reg->DECS1 = size;
                p_reg->DECD1 = p_msc_cfg->embedded_command_data[1];
                break;
            }

            case 2U:
            {
                p_reg->DECS2 = size;
                p_reg->DECD2 = p_msc_cfg->embedded_command_data[2];
                break;
            }

            default:
            {
                p_reg->DECS3 = size;
                p_reg->DECD3 = p_msc_cfg->embedded_command_data[3];
                break;
            }
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Stops MSC Standard communication and returns hardware to MSC CONFIG.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 *
 * @retval FSP_SUCCESS          Operation stopped.
 * @retval FSP_ERR_INVALID_MODE Hardware is not in an MSC Standard state Stop can handle.
 * @retval FSP_ERR_IN_USE       DMA ownership is enabled while hardware is active.
 * @retval FSP_ERR_TIMEOUT      Hardware did not acknowledge the stop sequence.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_standard_stop (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    R_RHSB0_Type * p_reg         = p_instance_ctrl->p_rhsb_reg;
    uint32_t       timeout_count = RHSB_STOP_TIMEOUT_LOOPS;
    uint32_t const current_state = (uint32_t) p_reg->GC_b.OPS;

    /* Stop only makes sense from a running or already-MSC_CONFIG state. */
    FSP_ERROR_RETURN(((uint32_t) RHSB_STATE_MSC_ACTIVE == current_state) ||
                     ((uint32_t) RHSB_STATE_MSC_TEST == current_state) ||
                     ((uint32_t) RHSB_STATE_MSC_CONFIG == current_state),
                     FSP_ERR_INVALID_MODE);

    /* Reject Stop while a DMA channel still owns any data path, except when already in MSC_CONFIG (nothing to
     * drain there). */
    if ((uint32_t) RHSB_STATE_MSC_CONFIG != current_state)
    {
        FSP_ERROR_RETURN(0U == (p_reg->GC & RHSB_DMA_ENABLE_MASK), FSP_ERR_IN_USE);
    }

    uint32_t const saved_ic = p_reg->IC;

    /* Disable every interrupt source this driver owns so no completion ISR can fire mid-stop. */
    p_reg->IC &= (uint32_t) ~(R_RHSB0_IC_DLIE_Msk |
                              R_RHSB0_IC_TOIE_Msk |
                              R_RHSB0_IC_UEIE_Msk |
                              R_RHSB0_IC_DRIE_Msk |
                              R_RHSB0_IC_TSIE_Msk |
                              R_RHSB0_IC_ETIE_Msk |
                              R_RHSB0_IC_CTIE_Msk |
                              R_RHSB0_IC_DTIE_Msk |
                              R_RHSB0_IC_DTSIE_Msk |
                              R_RHSB0_IC_E0TDIE_Msk |
                              R_RHSB0_IC_E0TSIE_Msk |
                              R_RHSB0_IC_E1TDIE_Msk |
                              R_RHSB0_IC_E1TSIE_Msk |
                              R_RHSB0_IC_E2TDIE_Msk |
                              R_RHSB0_IC_E2TSIE_Msk |
                              R_RHSB0_IC_E3TDIE_Msk |
                              R_RHSB0_IC_E3TSIE_Msk);

    /* Only running states need to be drained; MSC_CONFIG has no active engine to stop. */
    if ((uint32_t) RHSB_STATE_MSC_CONFIG != current_state)
    {
        /* Request a downstream transmission stop if it is currently enabled. */
        if (1U == p_reg->DTC_b.DTE)
        {
            p_reg->DTC_b.TSR = 1U;
        }

        /* Wait for both transmission-enable and command-transmit-request to self-clear. */
        while (((0U != p_reg->DTC_b.DTE) || (0U != p_reg->DTC_b.CTR)) &&
               (0U < timeout_count))
        {
            timeout_count--;
        }

        /* Confirm both downstream engines have actually stopped. */
        if ((0U != p_reg->DTC_b.DTE) || (0U != p_reg->DTC_b.CTR))
        {
            p_reg->IC = saved_ic;

            return FSP_ERR_TIMEOUT;
        }

        /* Downstream is drained; request MSC_CONFIG and wait for hardware to acknowledge it. */
        p_reg->GC_b.OPS = (uint8_t) RHSB_STATE_MSC_CONFIG;
        timeout_count   = RHSB_STOP_TIMEOUT_LOOPS;

        while (((uint32_t) RHSB_STATE_MSC_CONFIG != (uint32_t) p_reg->GC_b.OPS) &&
               (0U < timeout_count))
        {
            timeout_count--;
        }

        /* Confirm the hardware actually reached MSC_CONFIG. */
        if ((uint32_t) RHSB_STATE_MSC_CONFIG != (uint32_t) p_reg->GC_b.OPS)
        {
            p_reg->IC = saved_ic;

            return FSP_ERR_TIMEOUT;
        }

        /* Clears UCR.UE */
        p_reg->UCR_b.UE = 0U;
    }

    /* Skip clearing status while a DMA channel still owns the transfer. */
    if (0U == (p_reg->GC & RHSB_DMA_ENABLE_MASK))
    {
        p_reg->IS = ~RHSB_MSC_STANDARD_IS_CLEAR_MASK;
    }

    /* Hardware is fully stopped; clear the software-side transfer/cache bookkeeping to match. */
    r_rhsb_runtime_state_reset(p_instance_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes MSC Standard hardware operation and returns hardware to MSC CONFIG.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 *
 * @retval FSP_SUCCESS          Hardware closed.
 * @retval FSP_ERR_INVALID_MODE Hardware is not in an MSC Standard state Close can handle.
 * @retval FSP_ERR_IN_USE       DMA ownership is enabled while hardware is active.
 * @retval FSP_ERR_TIMEOUT      Hardware did not acknowledge the close sequence.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_standard_close (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    R_RHSB0_Type * p_reg         = p_instance_ctrl->p_rhsb_reg;
    uint32_t       timeout_count = RHSB_STOP_TIMEOUT_LOOPS;
    uint32_t const current_state = (uint32_t) p_reg->GC_b.OPS;

    /* Close only makes sense from a running or already-MSC_CONFIG state. */
    FSP_ERROR_RETURN(((uint32_t) RHSB_STATE_MSC_ACTIVE == current_state) ||
                     ((uint32_t) RHSB_STATE_MSC_TEST == current_state) ||
                     ((uint32_t) RHSB_STATE_MSC_CONFIG == current_state),
                     FSP_ERR_INVALID_MODE);

    /* Reject Close while any DMA channel still owns a data path, regardless of state. */
    FSP_ERROR_RETURN(0U == (p_reg->GC & RHSB_DMA_ENABLE_MASK), FSP_ERR_IN_USE);

    uint32_t const saved_ic = p_reg->IC;

    /* Disable every interrupt source up front so no completion ISR can fire mid-close. */
    p_reg->IC = 0U;

    /* Only running states need to be drained; MSC_CONFIG has no active engine to stop. */
    if ((uint32_t) RHSB_STATE_MSC_CONFIG != current_state)
    {
        /* Request a downstream transmission stop if it is currently enabled. */
        if (1U == p_reg->DTC_b.DTE)
        {
            p_reg->DTC_b.TSR = 1U;
        }

        /* Wait for both transmission-enable and command-transmit-request to self-clear. */
        while (((0U != p_reg->DTC_b.DTE) || (0U != p_reg->DTC_b.CTR)) &&
               (0U < timeout_count))
        {
            timeout_count--;
        }

        /* Confirm both downstream engines have actually stopped. */
        if ((0U != p_reg->DTC_b.DTE) || (0U != p_reg->DTC_b.CTR))
        {
            /* Restore interrupts and resync software state from hardware before reporting the timeout, since
             * Close is expected to leave the instance in a consistent, still-usable state on failure. */
            p_reg->IC = saved_ic;
            r_rhsb_runtime_state_sync(p_instance_ctrl);

            return FSP_ERR_TIMEOUT;
        }

        /* Downstream is drained; request MSC_CONFIG and wait for hardware to acknowledge it. */
        p_reg->GC_b.OPS = (uint8_t) RHSB_STATE_MSC_CONFIG;
        timeout_count   = RHSB_STOP_TIMEOUT_LOOPS;

        while (((uint32_t) RHSB_STATE_MSC_CONFIG != (uint32_t) p_reg->GC_b.OPS) &&
               (0U < timeout_count))
        {
            timeout_count--;
        }

        /* Confirm the hardware actually reached MSC_CONFIG. */
        if ((uint32_t) RHSB_STATE_MSC_CONFIG != (uint32_t) p_reg->GC_b.OPS)
        {
            p_reg->IC = saved_ic;
            r_rhsb_runtime_state_sync(p_instance_ctrl);

            return FSP_ERR_TIMEOUT;
        }
    }

    /* Hardware is in MSC_CONFIG; disable the upstream receiver and acknowledge every status bit before the
     * caller tears down the rest of the control block. */
    p_reg->UCR_b.UE = 0U;

    p_reg->IS = ~RHSB_MSC_STANDARD_IS_CLEAR_MASK;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Extracts one MSC Standard DFTE data width from a candidate DEC register value that has not yet been written to
 * hardware (mirrors r_rhsb_msc_standard_data_bits_get, which reads the live register instead).
 *
 * @param[in] data_element_config Candidate DEC register value.
 * @param[in] dfte_index          DFTE index (0 to 3).
 *
 * @return Data width in bits (1 to 16).
 **********************************************************************************************************************/
static uint32_t r_rhsb_msc_standard_dec_data_bits_get (uint32_t const data_element_config, uint32_t const dfte_index)
{
    uint32_t ndb;

    /* Select the NDBn sub-field matching this DFTE slot; each slot's width lives in a different DEC bit range. */
    switch (dfte_index)
    {
        case 0U:
        {
            ndb = (data_element_config & R_RHSB0_DEC_NDB0_Msk) >> R_RHSB0_DEC_NDB0_Pos;
            break;
        }

        case 1U:
        {
            ndb = (data_element_config & R_RHSB0_DEC_NDB1_Msk) >> R_RHSB0_DEC_NDB1_Pos;
            break;
        }

        case 2U:
        {
            ndb = (data_element_config & R_RHSB0_DEC_NDB2_Msk) >> R_RHSB0_DEC_NDB2_Pos;
            break;
        }

        default:
        {
            ndb = (data_element_config & R_RHSB0_DEC_NDB3_Msk) >> R_RHSB0_DEC_NDB3_Pos;
            break;
        }
    }

    return ndb + 1U;
}

/*******************************************************************************************************************//**
 * Reads one retained MSC Standard embedded-command configuration (DECCw) register.
 *
 * @param[in] p_reg      Pointer to the RHSB register block.
 * @param[in] dfte_index DFTE index (0 to 3).
 *
 * @return Retained DECCw register value.
 **********************************************************************************************************************/
static uint32_t r_rhsb_msc_standard_decc_get (R_RHSB0_Type const * const p_reg, uint32_t const dfte_index)
{
    uint32_t decc;

    /* Select the DECCw register matching this DFTE slot; there is one physically separate register per slot. */
    switch (dfte_index)
    {
        case 0U:
        {
            decc = p_reg->DECC0;
            break;
        }

        case 1U:
        {
            decc = p_reg->DECC1;
            break;
        }

        case 2U:
        {
            decc = p_reg->DECC2;
            break;
        }

        default:
        {
            decc = p_reg->DECC3;
            break;
        }
    }

    return decc;
}

/*******************************************************************************************************************//**
 * Reconfigures MSC Standard downstream frame structure (DEC/DTC.NCB) and/or upstream channel configuration (UCC).
 *
 * Unlike MSC Plus, RHSBjDEC and RHSBjUCC can only be written while RHSBjGC.OPS is CONFIG (datasheet Section 27.5),
 * and OPS is a single state machine shared by both directions -- there is no independent per-channel drain like
 * MSC Plus's PDTC/PURC. So reconfiguring either direction here always interrupts BOTH downstream and upstream (an
 * internal ACTIVE/TEST -> CONFIG -> ACTIVE/TEST round trip) whenever the hardware is currently running, regardless
 * of which of reconfigure_downstream/reconfigure_upstream was requested.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 * @param[in]     p_reconfig      Pointer to reconfiguration settings. p_msc_standard_reconfig must point to a
 *                                valid rhsb_msc_standard_reconfiguration_t.
 *
 * @retval FSP_SUCCESS              Reconfiguration completed successfully.
 * @retval FSP_ERR_ASSERTION        p_reconfig->p_msc_standard_reconfig is NULL.
 * @retval FSP_ERR_INVALID_MODE     Hardware state or requested direction is invalid.
 * @retval FSP_ERR_IN_USE           A transfer or unread cached receive data is active.
 * @retval FSP_ERR_INVALID_ARGUMENT Requested frame widths are out of range.
 * @retval FSP_ERR_TIMEOUT          Hardware state transition timed out.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_standard_reconfiguration (rhsb_instance_ctrl_t * const         p_instance_ctrl,
                                                      rhsb_reconfiguration_t const * const p_reconfig)
{
    R_RHSB0_Type              * p_reg    = p_instance_ctrl->p_rhsb_reg;
    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t const              ops      = (uint32_t) p_reg->GC_b.OPS;
    bool const was_started               = p_instance_ctrl->started;

    FSP_ERROR_RETURN(NULL != p_reconfig->p_msc_standard_reconfig, FSP_ERR_ASSERTION);

    /* Reconfiguration is only valid from MSC_CONFIG, MSC_ACTIVE, or MSC_TEST. */
    FSP_ERROR_RETURN(((uint32_t) RHSB_STATE_MSC_CONFIG == ops) ||
                     ((uint32_t) RHSB_STATE_MSC_ACTIVE == ops) ||
                     ((uint32_t) RHSB_STATE_MSC_TEST == ops),
                     FSP_ERR_INVALID_MODE);

    /* If the module was started, hardware must actually be in MSC_ACTIVE/MSC_TEST (not a stale started flag). */
    FSP_ERROR_RETURN((false == was_started) ||
                     ((uint32_t) RHSB_STATE_MSC_ACTIVE == ops) ||
                     ((uint32_t) RHSB_STATE_MSC_TEST == ops),
                     FSP_ERR_INVALID_MODE);

    rhsb_msc_standard_reconfiguration_t const * p_msc_standard_reconfig =
        (rhsb_msc_standard_reconfiguration_t const *) p_reconfig->p_msc_standard_reconfig; /* PRQA S 0316 # Advisory R-11.5 */

    /* Each requested direction must be enabled by configuration. */
    if (p_reconfig->reconfigure_downstream)
    {
        FSP_ERROR_RETURN(true == p_extend->enable_downstream, FSP_ERR_INVALID_MODE);
    }

    if (p_reconfig->reconfigure_upstream)
    {
        FSP_ERROR_RETURN(true == p_extend->enable_upstream, FSP_ERR_INVALID_MODE);

        /* Validate the new per-channel upstream encodings before touching any register. */
        rhsb_msc_standard_upstream_reconfiguration_t const * p_up = &p_msc_standard_reconfig->upstream;
        fsp_err_t const validation_err =
            r_rhsb_msc_standard_upstream_channels_validate(p_up->upstream_frame_type,
                                                           p_up->upstream_stop_bits,
                                                           p_up->upstream_input_polarity,
                                                           p_up->upstream_parity,
                                                           p_up->upstream_bit_rate);

        FSP_ERROR_RETURN(FSP_SUCCESS == validation_err, validation_err);
    }

    /* Reject reconfiguration while any transfer is in flight or unread data/command is cached. */
    FSP_ERROR_RETURN(false == p_instance_ctrl->data_tx_busy, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(false == p_instance_ctrl->command_tx_busy, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(false == p_instance_ctrl->upstream_rx_ready, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(false == p_instance_ctrl->upstream_command_available, FSP_ERR_IN_USE);

    uint32_t new_dec               = 0U;
    uint32_t new_command_bit_count = 0U;

    /* Validate the new downstream data-element layout for every period this downstream mode uses (both periods
     * for multi-period repetition, one period otherwise) before writing any register. */
    if (p_reconfig->reconfigure_downstream)
    {
        uint32_t const downstream_mode = (uint32_t) p_reg->DCR_b.DMS;
        uint32_t const period_count    =
            (RHSB_MSC_STANDARD_DMS_MULTI_PERIOD_REPETITION == downstream_mode) ? 2U : 1U;

        new_dec               = p_msc_standard_reconfig->downstream.data_element_config;
        new_command_bit_count = (uint32_t) p_msc_standard_reconfig->downstream.command_bit_count;

        FSP_ERROR_RETURN(0U == (new_dec & ~RHSB_MSC_STANDARD_DEC_CFG_MASK), FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN((1U <= new_command_bit_count) && (RHSB_COMMAND_BITS_MAX >= new_command_bit_count),
                         FSP_ERR_INVALID_ARGUMENT);

        for (uint32_t period = 0U; period < period_count; period++)
        {
            uint32_t const used_dfte_count = r_rhsb_msc_standard_dfte_count_get(p_reg, period);
            uint32_t       total_bits      = 0U;

            FSP_ERROR_RETURN((1U <= used_dfte_count) && (RHSB_MSC_STANDARD_DFTE_SLOT_COUNT >= used_dfte_count),
                             FSP_ERR_INVALID_ARGUMENT);

            /* Check every DFTE slot this period actually uses. */
            for (uint32_t i = 0U; i < used_dfte_count; i++)
            {
                uint32_t const dfte_bits = r_rhsb_msc_standard_dec_data_bits_get(new_dec, i);

                FSP_ERROR_RETURN((1U <= dfte_bits) &&
                                 (RHSB_MSC_STANDARD_DFTE_DDR_FIELD_BITS >= dfte_bits),
                                 FSP_ERR_INVALID_ARGUMENT);

                /* A retained embedded command must still fit inside its data element (DEP + DENB <= NDB);
                 * shrinking the element below the geometry validated at Open would corrupt the command on
                 * the wire. Reject before any register is written. */
                uint32_t const retained_decc = r_rhsb_msc_standard_decc_get(p_reg, i);
                uint32_t const retained_denb = (retained_decc & R_RHSB0_DECC0_DENB_Msk) >>
                                               R_RHSB0_DECC0_DENB_Pos;
                uint32_t const retained_dep = (retained_decc & R_RHSB0_DECC0_DEP_Msk) >>
                                              R_RHSB0_DECC0_DEP_Pos;

                FSP_ERROR_RETURN(dfte_bits >= (retained_dep + retained_denb), FSP_ERR_INVALID_ARGUMENT);

                total_bits += dfte_bits;
            }

            FSP_ERROR_RETURN((1U <= total_bits) && (RHSB_DATA_BITS_MAX >= total_bits), FSP_ERR_INVALID_ARGUMENT);
        }
    }

    /* Determined from the OPS snapshot taken at entry (hardware truth), not from was_started, so an already-CONFIG
     * instance (never started) simply rewrites registers below without any state churn. */
    bool const     needs_config_round_trip = ((uint32_t) RHSB_STATE_MSC_CONFIG != ops);
    uint32_t const saved_ic                = p_reg->IC;
    uint32_t const saved_dte               = (uint32_t) p_reg->DTC_b.DTE;

    /* DEC/UCC can only be written while OPS is MSC_CONFIG, and OPS is one state machine shared by both
     * directions, so a running instance must round-trip through MSC_CONFIG here regardless of which direction
     * was requested. An already-CONFIG instance skips straight to the register writes below. */
    if (needs_config_round_trip)
    {
        p_reg->IC = 0U;

        /* Drain downstream transmission if it is currently enabled. */
        if (1U == p_reg->DTC_b.DTE)
        {
            uint32_t timeout_count = RHSB_STOP_TIMEOUT_LOOPS;

            p_reg->DTC_b.TSR = 1U;

            while (((0U != p_reg->DTC_b.DTE) || (0U != p_reg->DTC_b.CTR)) && (0U < timeout_count))
            {
                timeout_count--;
            }

            /* Confirm both downstream engines have actually stopped. */
            if ((0U != p_reg->DTC_b.DTE) || (0U != p_reg->DTC_b.CTR))
            {
                /* Restore the transmission-enable bit and interrupt mask before reporting failure, so this
                 * timeout leaves the instance exactly as it was found. */
                p_reg->DTC_b.DTE = (uint8_t) saved_dte;
                p_reg->IC        = saved_ic;

                return FSP_ERR_TIMEOUT;
            }
        }

        /* Downstream is drained; request MSC_CONFIG and wait for hardware to acknowledge it. */
        p_reg->GC_b.OPS = (uint8_t) RHSB_STATE_MSC_CONFIG;

        uint32_t timeout_count = RHSB_STOP_TIMEOUT_LOOPS;

        while (((uint32_t) RHSB_STATE_MSC_CONFIG != (uint32_t) p_reg->GC_b.OPS) && (0U < timeout_count))
        {
            timeout_count--;
        }

        /* Confirm the hardware actually reached MSC_CONFIG. */
        if ((uint32_t) RHSB_STATE_MSC_CONFIG != (uint32_t) p_reg->GC_b.OPS)
        {
            /* Hardware never left its original state; restore the saved fields. If it moved somewhere else
             * entirely, leave the (already-cleared) fields alone and just resync software to match. */
            if ((uint32_t) p_reg->GC_b.OPS == ops)
            {
                p_reg->DTC_b.DTE = (uint8_t) saved_dte;
                p_reg->IC        = saved_ic;
            }

            p_instance_ctrl->rhsb_state = (rhsb_state_t) p_reg->GC_b.OPS; /* PRQA S 4342 # Advisory R-10.5 */
            p_instance_ctrl->started    =
                ((uint32_t) RHSB_STATE_MSC_ACTIVE == (uint32_t) p_reg->GC_b.OPS) ||
                ((uint32_t) RHSB_STATE_MSC_TEST == (uint32_t) p_reg->GC_b.OPS);

            return FSP_ERR_TIMEOUT;
        }

        p_instance_ctrl->rhsb_state = RHSB_STATE_MSC_CONFIG;
        p_instance_ctrl->started    = false;
    }

    /* Hardware is now in MSC_CONFIG (either just arrived, or was already there); clear the software-side
     * transfer/cache state atomically with respect to the ISRs that would otherwise touch the same fields. */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    p_instance_ctrl->p_data_tx_buffer           = NULL;
    p_instance_ctrl->data_count                 = 0U;
    p_instance_ctrl->data_tx_count              = 0U;
    p_instance_ctrl->data_tx_busy               = false;
    p_instance_ctrl->p_command_tx_buffer        = NULL;
    p_instance_ctrl->command_count              = 0U;
    p_instance_ctrl->command_tx_count           = 0U;
    p_instance_ctrl->cmd_bit_length             = 0U;
    p_instance_ctrl->command_tx_busy            = false;
    p_instance_ctrl->upstream_rx_data           = 0ULL;
    p_instance_ctrl->upstream_rx_data_bytes     = 0U;
    p_instance_ctrl->upstream_rx_ready          = false;
    p_instance_ctrl->upstream_command           = 0U;
    p_instance_ctrl->upstream_command_bit_len   = 0U;
    p_instance_ctrl->upstream_command_available = false;

    FSP_CRITICAL_SECTION_EXIT;

    /* Write the validated new downstream element layout and command-bit width. */
    if (p_reconfig->reconfigure_downstream)
    {
        p_reg->DEC       = new_dec & RHSB_MSC_STANDARD_DEC_CFG_MASK;
        p_reg->DTC_b.NCB = new_command_bit_count - 1U;
    }

    /* Assemble and write the new upstream channel-configuration register (both channels). */
    if (p_reconfig->reconfigure_upstream)
    {
        rhsb_msc_standard_upstream_reconfiguration_t const * p_up = &p_msc_standard_reconfig->upstream;

        uint32_t ucc_val = r_rhsb_field_prep((uint32_t) p_up->upstream_frame_type[0],
                                             R_RHSB0_UCC_UFT0_Msk,
                                             R_RHSB0_UCC_UFT0_Pos);
        ucc_val |=
            r_rhsb_field_prep((uint32_t) p_up->upstream_stop_bits[0], R_RHSB0_UCC_SBN0_Msk, R_RHSB0_UCC_SBN0_Pos);
        ucc_val |= r_rhsb_field_prep((uint32_t) p_up->upstream_input_polarity[0],
                                     R_RHSB0_UCC_ILP0_Msk,
                                     R_RHSB0_UCC_ILP0_Pos);
        ucc_val |= r_rhsb_field_prep((uint32_t) p_up->upstream_parity[0], R_RHSB0_UCC_PC0_Msk, R_RHSB0_UCC_PC0_Pos);
        ucc_val |= r_rhsb_field_prep((uint32_t) p_up->upstream_bit_rate[0], R_RHSB0_UCC_UBR0_Msk, R_RHSB0_UCC_UBR0_Pos);
        ucc_val |=
            r_rhsb_field_prep((uint32_t) p_up->upstream_frame_type[1], R_RHSB0_UCC_UFT1_Msk, R_RHSB0_UCC_UFT1_Pos);
        ucc_val |=
            r_rhsb_field_prep((uint32_t) p_up->upstream_stop_bits[1], R_RHSB0_UCC_SBN1_Msk, R_RHSB0_UCC_SBN1_Pos);
        ucc_val |= r_rhsb_field_prep((uint32_t) p_up->upstream_input_polarity[1],
                                     R_RHSB0_UCC_ILP1_Msk,
                                     R_RHSB0_UCC_ILP1_Pos);
        ucc_val |= r_rhsb_field_prep((uint32_t) p_up->upstream_parity[1], R_RHSB0_UCC_PC1_Msk, R_RHSB0_UCC_PC1_Pos);
        ucc_val |= r_rhsb_field_prep((uint32_t) p_up->upstream_bit_rate[1], R_RHSB0_UCC_UBR1_Msk, R_RHSB0_UCC_UBR1_Pos);

        p_reg->UCC = ucc_val;
    }

    /* If hardware was taken through MSC_CONFIG above, bring it back to its running state now that the new
     * register values are in place. */
    if (needs_config_round_trip)
    {
        p_reg->UCR_b.UE = p_extend->enable_upstream ? 1U : 0U;

        fsp_err_t const err = r_rhsb_state_transition(p_instance_ctrl,
                                                      (RHSB_LOOPBACK_ENABLE == p_extend->loopback_mode) ?
                                                      RHSB_STATE_MSC_TEST : RHSB_STATE_MSC_ACTIVE);

        if (FSP_SUCCESS != err)
        {
            p_reg->IC = 0U;
            p_instance_ctrl->rhsb_state = (rhsb_state_t) p_reg->GC_b.OPS; /* PRQA S 4342 # Advisory R-10.5 */
            p_instance_ctrl->started    = false;

            return err;
        }

        p_reg->IS = ~RHSB_MSC_STANDARD_IS_CLEAR_MASK;

        if (p_extend->enable_downstream)
        {
            p_reg->DTC_b.DTE = 1U;
        }

        p_reg->IC = saved_ic;
    }

    p_instance_ctrl->started = was_started;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Preloads one MSC Standard downstream data frame in MSC CONFIG state.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 * @param[in]     p_data          Pointer to one downstream frame.
 *
 * @retval FSP_SUCCESS          Frame was preloaded.
 * @retval FSP_ERR_INVALID_MODE Hardware state does not allow preload.
 * @retval FSP_ERR_INVALID_SIZE Configured frame width is invalid.
 * @retval FSP_ERR_IN_USE       DMA owns downstream data registers.
 * @retval FSP_ERR_UNSUPPORTED  Downstream mode is not supported.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_standard_downstream_preload (rhsb_instance_ctrl_t const * const p_instance_ctrl,
                                                         void const * const                 p_data)
{
    R_RHSB0_Type * p_reg = p_instance_ctrl->p_rhsb_reg;

    /* Derive the preload frame's geometry from the currently-configured registers: how many DFTE slots period 0
     * uses, the resulting total bit width, the physical DDR buffer width, and whether that geometry is valid. */
    uint32_t const downstream_mode  = (uint32_t) p_reg->DCR_b.DMS;
    uint32_t const used_dfte_count  = r_rhsb_msc_standard_dfte_count_get(p_reg, 0U);
    uint32_t const total_bits       = r_rhsb_msc_standard_frame_bits_get(p_reg, used_dfte_count);
    uint32_t const buffer_bits      = r_rhsb_msc_standard_buffer_bits_get(p_reg, downstream_mode);
    bool const     frame_bits_valid = r_rhsb_msc_standard_frame_bits_valid(p_reg, used_dfte_count, total_bits);

    /* Preload is only valid in MSC_CONFIG state, before transmission is enabled, and while no DMA channel owns
     * the downstream data path. */
    FSP_ERROR_RETURN((uint32_t) RHSB_STATE_MSC_CONFIG == (uint32_t) p_reg->GC_b.OPS, FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(0U == p_reg->DTC_b.DTE, FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(0U == p_reg->GC_b.DDDE, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN((RHSB_MSC_STANDARD_DMS_SINGLE_PERIOD_REPETITION == downstream_mode) ||
                     (RHSB_MSC_STANDARD_DMS_TRIGGERED == downstream_mode) ||
                     (RHSB_MSC_STANDARD_DMS_MULTI_PERIOD_REPETITION == downstream_mode),
                     FSP_ERR_UNSUPPORTED);
    FSP_ERROR_RETURN(frame_bits_valid, FSP_ERR_INVALID_SIZE);

    /* Write the one preload frame directly into the DDR registers without touching any transfer bookkeeping or
     * interrupt enables, since transmission has not started yet. */
    r_rhsb_msc_standard_downstream_frame_write(p_reg, p_data, 0U, total_bits, used_dfte_count, buffer_bits);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Queues MSC Standard downstream data frames.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 * @param[in]     p_data          Pointer to downstream frame data.
 * @param[in]     length          Number of frames to write.
 *
 * @retval FSP_SUCCESS          Data was queued.
 * @retval FSP_ERR_INVALID_MODE Hardware state or transfer mode does not allow the operation.
 * @retval FSP_ERR_IN_USE       DMA owns the downstream data path, or the frame-start window has closed.
 * @retval FSP_ERR_INVALID_SIZE Frame sizing is invalid.
 * @retval FSP_ERR_UNSUPPORTED  Downstream mode is unsupported, or the data-transmit interrupt is unavailable.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_standard_downstream_write (rhsb_instance_ctrl_t * const p_instance_ctrl,
                                                       void const * const           p_data,
                                                       uint32_t const               length)
{
    R_RHSB0_Type     * p_reg = p_instance_ctrl->p_rhsb_reg;
    rhsb_cfg_t const * p_cfg = p_instance_ctrl->p_cfg;

    /* Derive the geometry for the next frame this write will queue, using the next-in-sequence DFTE count rather
     * than always period 0, since multi-period repetition alternates geometry between periods. */
    uint32_t const current_state    = (uint32_t) p_reg->GC_b.OPS;
    uint32_t const downstream_mode  = (uint32_t) p_reg->DCR_b.DMS;
    uint32_t const used_dfte_count  = r_rhsb_msc_standard_next_dfte_count(p_reg, downstream_mode);
    uint32_t const total_bits       = r_rhsb_msc_standard_frame_bits_get(p_reg, used_dfte_count);
    uint32_t const buffer_bits      = r_rhsb_msc_standard_buffer_bits_get(p_reg, downstream_mode);
    bool const     frame_bits_valid = r_rhsb_msc_standard_frame_bits_valid(p_reg, used_dfte_count, total_bits);

    /* A runtime write requires the module to be running, hardware to actually be in MSC_ACTIVE/MSC_TEST,
     * downstream transmission enabled, and no DMA channel owning the data path. */
    FSP_ERROR_RETURN(true == p_instance_ctrl->started, FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(((uint32_t) RHSB_STATE_MSC_ACTIVE == current_state) ||
                     ((uint32_t) RHSB_STATE_MSC_TEST == current_state),
                     FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(1U == p_reg->DTC_b.DTE, FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(0U == p_reg->GC_b.DDDE, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(frame_bits_valid, FSP_ERR_INVALID_SIZE);
    FSP_ERROR_RETURN(FSP_INVALID_VECTOR != p_cfg->int_line0_irq, FSP_ERR_UNSUPPORTED);

    if (RHSB_MSC_STANDARD_DMS_TRIGGERED != downstream_mode)
    {
        FSP_ERROR_RETURN(0U != (p_reg->IS & R_RHSB0_IS_DTSF_Msk), FSP_ERR_IN_USE);
    }

    if ((RHSB_MSC_STANDARD_DMS_SINGLE_PERIOD_REPETITION != downstream_mode) &&
        (RHSB_MSC_STANDARD_DMS_TRIGGERED != downstream_mode) &&
        (RHSB_MSC_STANDARD_DMS_MULTI_PERIOD_REPETITION != downstream_mode))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* Latch the transfer request: remember the source buffer/length and mark downstream transmission busy before
     * touching any register, so a completion interrupt arriving mid-setup still sees consistent state. */
    p_instance_ctrl->p_data_tx_buffer   = p_data;
    p_instance_ctrl->data_count         = length;
    p_instance_ctrl->data_tx_count      = 0U;
    p_instance_ctrl->data_tx_no_overlap = false;
    p_instance_ctrl->data_tx_busy       = true;

    /* Disable both frame-start and frame-done interrupts while the first frame is written. */
    p_reg->IC &= (uint32_t) ~(R_RHSB0_IC_DTSIE_Msk | R_RHSB0_IC_DTIE_Msk);

    /* Writing DDR clears DTSF/DTF, but clear a stale done flag before the new request for a clean completion edge. */
    p_reg->IS = ~R_RHSB0_IS_DTF_Msk;

    /* A single-frame write only needs the frame-done interrupt; a multi-frame write below re-arms the
     * frame-start interrupt once the first frame is on the wire. */
    if (1U == length)
    {
        p_reg->IC |= R_RHSB0_IC_DTIE_Msk;
    }

    /* Write the first frame into the DDR registers and count it as transmitted. */
    r_rhsb_msc_standard_downstream_frame_write(p_reg,
                                               p_data,
                                               p_instance_ctrl->data_tx_count,
                                               total_bits,
                                               used_dfte_count,
                                               buffer_bits);
    p_instance_ctrl->data_tx_count = p_instance_ctrl->data_tx_count + 1U;

    /* Arm the frame-start interrupt only if more frames remain to be queued for this batch. */
    uint32_t data_tx_count = p_instance_ctrl->data_tx_count;
    uint32_t data_count    = p_instance_ctrl->data_count;

    if (data_tx_count < data_count)
    {
        p_reg->IC |= R_RHSB0_IC_DTSIE_Msk;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Queues MSC Standard downstream command frames.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 * @param[in]     p_command       Pointer to downstream command data.
 * @param[in]     length          Number of commands to write.
 *
 * @retval FSP_SUCCESS          Command was queued.
 * @retval FSP_ERR_INVALID_MODE Hardware state or transfer mode does not allow the operation.
 * @retval FSP_ERR_INVALID_SIZE Command sizing is invalid.
 * @retval FSP_ERR_IN_USE       Command transmission or DMA is already active.
 * @retval FSP_ERR_UNSUPPORTED  The mode or command transmit interrupt is unavailable.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_standard_downstream_command_write (rhsb_instance_ctrl_t * const p_instance_ctrl,
                                                               void const * const           p_command,
                                                               uint32_t const               length)
{
    R_RHSB0_Type     * p_reg = p_instance_ctrl->p_rhsb_reg;
    rhsb_cfg_t const * p_cfg = p_instance_ctrl->p_cfg;

    uint32_t const command_bit_len = ((uint32_t) p_reg->DTC_b.NCB) + 1U;
    uint32_t const current_state   = (uint32_t) p_reg->GC_b.OPS;
    uint32_t const downstream_mode = (uint32_t) p_reg->DCR_b.DMS;

    /* Command transmission requires hardware to actually be in MSC_ACTIVE/MSC_TEST. */
    if (((uint32_t) RHSB_STATE_MSC_ACTIVE != current_state) &&
        ((uint32_t) RHSB_STATE_MSC_TEST != current_state))
    {
        return FSP_ERR_INVALID_MODE;
    }

    if ((RHSB_MSC_STANDARD_DMS_SINGLE_PERIOD_REPETITION != downstream_mode) &&
        (RHSB_MSC_STANDARD_DMS_TRIGGERED != downstream_mode) &&
        (RHSB_MSC_STANDARD_DMS_MULTI_PERIOD_REPETITION != downstream_mode))
    {
        return FSP_ERR_UNSUPPORTED;
    }

    if ((1U > command_bit_len) || (RHSB_COMMAND_BITS_MAX < command_bit_len))
    {
        return FSP_ERR_INVALID_SIZE;
    }

    /* Reject an overlapping command transmission request or a command path owned by DMA. */
    if ((0U != p_reg->DTC_b.CTR) || (0U != p_reg->GC_b.DCDDE))
    {
        return FSP_ERR_IN_USE;
    }

    if (FSP_INVALID_VECTOR == p_cfg->int_line1_irq)
    {
        return FSP_ERR_UNSUPPORTED;
    }

    /* Pack only the first command element now; any remaining elements are packed by the ISR as each prior one
     * completes. */
    uint32_t const raw_command = r_rhsb_msc_standard_command_read(p_command, 0U, command_bit_len);

    /* Latch the transfer request before touching hardware, so the ISR sees consistent state as soon as
     * transmission starts. */
    p_instance_ctrl->p_command_tx_buffer = p_command;
    p_instance_ctrl->command_count       = length;
    p_instance_ctrl->command_tx_count    = 1U;
    p_instance_ctrl->cmd_bit_length      = command_bit_len;
    p_instance_ctrl->command_tx_busy     = true;

    /* Disable the command-done interrupt and clear its status flag before starting the new transmission. */
    p_reg->IC &= (uint32_t) ~R_RHSB0_IC_CTIE_Msk;
    p_reg->IS  = ~R_RHSB0_IS_CTF_Msk;

    /* Load the first command element, re-enable the command-done interrupt, and request transmission start. */
    p_reg->DCD       = raw_command;
    p_reg->IC       |= R_RHSB0_IC_CTIE_Msk;
    p_reg->DTC_b.CTR = 1U;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reads cached MSC Standard upstream payload data.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 * @param[out]    p_data          Pointer to the destination buffer.
 *
 * @retval FSP_SUCCESS          Data was read.
 * @retval FSP_ERR_NOT_FOUND    No unread data is available.
 * @retval FSP_ERR_INVALID_SIZE Cached data size is invalid.
 * @retval FSP_ERR_INVALID_MODE Hardware state does not allow the operation.
 * @retval FSP_ERR_UNSUPPORTED  DMA owns the upstream data path.
 **********************************************************************************************************************/
static fsp_err_t r_rhsb_msc_standard_upstream_read (rhsb_instance_ctrl_t * const p_instance_ctrl, void * const p_data)
{
    R_RHSB0_Type const * p_reg         = p_instance_ctrl->p_rhsb_reg;
    uint32_t const       current_state = (uint32_t) p_reg->GC_b.OPS;

    /* Reading is only valid while the module is running, hardware is actually in MSC_ACTIVE/MSC_TEST, upstream
     * reception is enabled, and DMA does not own the upstream data path. */
    FSP_ERROR_RETURN(true == p_instance_ctrl->started, FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(((uint32_t) RHSB_STATE_MSC_ACTIVE == current_state) ||
                     ((uint32_t) RHSB_STATE_MSC_TEST == current_state),
                     FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(1U == p_reg->UCR_b.UE, FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(0U == p_reg->GC_b.UDDE, FSP_ERR_UNSUPPORTED);

    bool     has_data   = false;
    uint64_t rx_data    = 0ULL;
    uint8_t  data_bytes = 0U;

    /* Snapshot and consume the cached frame atomically with respect to the upstream data ISR, which writes these
     * same fields. */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    has_data = p_instance_ctrl->upstream_rx_ready;

    if (has_data)
    {
        rx_data    = p_instance_ctrl->upstream_rx_data;
        data_bytes = p_instance_ctrl->upstream_rx_data_bytes;
        p_instance_ctrl->upstream_rx_ready      = false;
        p_instance_ctrl->upstream_rx_data_bytes = 0U;
    }

    FSP_CRITICAL_SECTION_EXIT;

    FSP_ERROR_RETURN(has_data, FSP_ERR_NOT_FOUND);
    FSP_ERROR_RETURN((RHSB_MSC_STANDARD_UPSTREAM_8BIT_BYTES == data_bytes) ||
                     (RHSB_MSC_STANDARD_UPSTREAM_12BIT_BYTES == data_bytes),
                     FSP_ERR_INVALID_SIZE);

    /* 8-bit frames deliver one byte; 12-bit frames deliver a second byte holding the high nibble. */
    uint8_t * const p_dest = (uint8_t *) p_data; /* PRQA S 0316 # Advisory R-11.5 */

    p_dest[0] = (uint8_t) rx_data;

    if (RHSB_MSC_STANDARD_UPSTREAM_12BIT_BYTES == data_bytes)
    {
        p_dest[1] = (uint8_t) (rx_data >> RHSB_UINT8_BITS);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Returns MSC Standard persistent protocol interrupt sources for Start.
 *
 * @param[in] p_instance_ctrl Pointer to the RHSB instance control block.
 *
 * @return IC mask for receive, error, timeout, data-lost, and emergency sources.
 **********************************************************************************************************************/
static uint32_t r_rhsb_msc_standard_ic_mask (rhsb_instance_ctrl_t const * const p_instance_ctrl)
{
    rhsb_cfg_t const              * p_cfg     = p_instance_ctrl->p_cfg;
    rhsb_extended_cfg_t const     * p_extend  = (rhsb_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    rhsb_msc_standard_cfg_t const * p_msc_cfg = r_rhsb_msc_standard_cfg_get(p_extend);
    uint32_t mask = 0U;

    /* Enable the data-received interrupt when its line is wired, plus the error/data-lost group and optional
     * timeout source when the error line is wired. */
    if (p_extend->enable_upstream)
    {
        if (FSP_INVALID_VECTOR != p_cfg->int_line3_irq)
        {
            mask |= R_RHSB0_IC_DRIE_Msk;
        }

        if (FSP_INVALID_VECTOR != p_cfg->int_line4_irq)
        {
            mask |= R_RHSB0_IC_UEIE_Msk | R_RHSB0_IC_DLIE_Msk;

            if (0U != p_msc_cfg->upstream_timeout_enable)
            {
                mask |= R_RHSB0_IC_TOIE_Msk;
            }
        }
    }

    /* Enable the emergency-transmission-done interrupt only if its line is wired and the emergency function is
     * configured. */
    if (p_extend->enable_downstream &&
        (FSP_INVALID_VECTOR != p_cfg->int_line2_irq) &&
        (0U != p_msc_cfg->emergency_enable))
    {
        mask |= R_RHSB0_IC_ETIE_Msk;
    }

    return mask;
}

/*******************************************************************************************************************//**
 * Returns the configured MSC Standard DFTE data width.
 *
 * @param[in] p_reg      Pointer to RHSB registers.
 * @param[in] dfte_index DFTE index.
 *
 * @return Configured DFTE data width in bits.
 **********************************************************************************************************************/
static uint32_t r_rhsb_msc_standard_data_bits_get (R_RHSB0_Type const * const p_reg, uint32_t const dfte_index)
{
    uint32_t ndb = 0U;

    switch (dfte_index)
    {
        case 0U:
        {
            ndb = (uint32_t) p_reg->DEC_b.NDB0;
            break;
        }

        case 1U:
        {
            ndb = (uint32_t) p_reg->DEC_b.NDB1;
            break;
        }

        case 2U:
        {
            ndb = (uint32_t) p_reg->DEC_b.NDB2;
            break;
        }

        default:
        {
            ndb = (uint32_t) p_reg->DEC_b.NDB3;
            break;
        }
    }

    return ndb + 1U;
}

/*******************************************************************************************************************//**
 * Returns the configured DFTE count for a transmission period.
 *
 * Multi-Period Repetition mode alternates between period 0 (RHSBjDCR.SLS) and period 1 (RHSBjDCR1.SLS1), each
 * potentially using a different sequence length. RHSBjMSR.TPS reports which period is currently active; it is only
 * valid in Multi-Period Repetition mode.
 *
 * @param[in] p_reg  Pointer to RHSB registers.
 * @param[in] period Transmission period (0 or 1).
 *
 * @return Configured DFTE count.
 **********************************************************************************************************************/
static uint32_t r_rhsb_msc_standard_dfte_count_get (R_RHSB0_Type const * const p_reg, uint32_t const period)
{
    /* Period 1 reads DCR1.SLS1; period 0 reads DCR.SLS. Both fields store count minus one. */
    if (0U != period)
    {
        return ((uint32_t) p_reg->DCR1_b.SLS1) + 1U;
    }

    return ((uint32_t) p_reg->DCR_b.SLS) + 1U;
}

/*******************************************************************************************************************//**
 * Returns the DFTE count for the next frame queued through DDR.
 *
 * @param[in] p_reg           Pointer to RHSB registers.
 * @param[in] downstream_mode Current RHSBjDCR.DMS value.
 *
 * @return DFTE count for the frame being queued.
 **********************************************************************************************************************/
static uint32_t r_rhsb_msc_standard_next_dfte_count (R_RHSB0_Type const * const p_reg, uint32_t const downstream_mode)
{
    uint32_t period = 0U;

    /* MSR.TPS reports the period currently transmitting; the frame this write queues belongs to the other
     * period, hence the XOR to flip 0<->1. Non-multi-period modes always use period 0. */
    if (RHSB_MSC_STANDARD_DMS_MULTI_PERIOD_REPETITION == downstream_mode)
    {
        period = ((uint32_t) p_reg->MSR_b.TPS) ^ 1U;
    }

    return r_rhsb_msc_standard_dfte_count_get(p_reg, period);
}

/*******************************************************************************************************************//**
 * Returns the total MSC Standard downstream payload width for the used DFTEs.
 *
 * @param[in] p_reg           Pointer to RHSB registers.
 * @param[in] used_dfte_count Number of DFTE entries used by the frame.
 *
 * @return Total frame payload width in bits.
 **********************************************************************************************************************/
static uint32_t r_rhsb_msc_standard_frame_bits_get (R_RHSB0_Type const * const p_reg, uint32_t const used_dfte_count)
{
    uint32_t total_bits = 0U;

    for (uint32_t i = 0U; i < used_dfte_count; i++)
    {
        total_bits += r_rhsb_msc_standard_data_bits_get(p_reg, i);
    }

    return total_bits;
}

/*******************************************************************************************************************//**
 * Returns the fixed source-buffer element width for an MSC Standard downstream request.
 *
 * @param[in] p_reg           Pointer to RHSB registers.
 * @param[in] downstream_mode Current RHSBjDCR.DMS value.
 *
 * @return Maximum configured period width in bits.
 **********************************************************************************************************************/
static uint32_t r_rhsb_msc_standard_buffer_bits_get (R_RHSB0_Type const * const p_reg, uint32_t const downstream_mode)
{
    uint32_t const period0_bits =
        r_rhsb_msc_standard_frame_bits_get(p_reg, r_rhsb_msc_standard_dfte_count_get(p_reg, 0U));
    uint32_t buffer_bits = period0_bits;

    /* Multi-period repetition can use two different frame widths; the caller's source array must use one fixed
     * element type sized to the wider of the two, so both periods can be read from the same buffer layout. */
    if (RHSB_MSC_STANDARD_DMS_MULTI_PERIOD_REPETITION == downstream_mode)
    {
        uint32_t const period1_bits =
            r_rhsb_msc_standard_frame_bits_get(p_reg, r_rhsb_msc_standard_dfte_count_get(p_reg, 1U));

        if (period1_bits > buffer_bits)
        {
            buffer_bits = period1_bits;
        }
    }

    return buffer_bits;
}

/*******************************************************************************************************************//**
 * Checks whether MSC Standard DFTE widths fit the DDR halfword fields.
 *
 * @param[in] p_reg           Pointer to RHSB registers.
 * @param[in] used_dfte_count Number of DFTE entries used by the frame.
 * @param[in] total_bits      Total frame payload width in bits.
 *
 * @return True if the frame width is valid, false otherwise.
 **********************************************************************************************************************/
static bool r_rhsb_msc_standard_frame_bits_valid (R_RHSB0_Type const * const p_reg,
                                                  uint32_t const             used_dfte_count,
                                                  uint32_t const             total_bits)
{
    /* Reject an out-of-range slot count or an overall frame width outside the supported 1..64 bits. */
    if ((0U == used_dfte_count) || (RHSB_MSC_STANDARD_DFTE_SLOT_COUNT < used_dfte_count) ||
        (0U == total_bits) || (RHSB_DATA_BITS_MAX < total_bits))
    {
        return false;
    }

    /* Each individual DFTE slot must also fit within one 16-bit DDR halfword field. */
    for (uint32_t i = 0U; i < used_dfte_count; i++)
    {
        uint32_t const dfte_bits = r_rhsb_msc_standard_data_bits_get(p_reg, i);

        if ((0U == dfte_bits) || (RHSB_MSC_STANDARD_DFTE_DDR_FIELD_BITS < dfte_bits))
        {
            return false;
        }
    }

    return true;
}

/*******************************************************************************************************************//**
 * Writes one packed MSC Standard downstream frame into DDR registers.
 *
 * @param[in,out] p_reg           Pointer to RHSB registers.
 * @param[in]     p_data          Pointer to downstream frame data.
 * @param[in]     frame_index     Frame index in the source array.
 * @param[in]     total_bits      Total frame payload width in bits.
 * @param[in]     used_dfte_count Number of DFTE entries used by the frame.
 * @param[in]     buffer_bits     Fixed source-buffer element width for the request.
 **********************************************************************************************************************/
static void r_rhsb_msc_standard_downstream_frame_write (R_RHSB0_Type * const p_reg,
                                                        void const * const   p_data,
                                                        uint32_t const       frame_index,
                                                        uint32_t const       total_bits,
                                                        uint32_t const       used_dfte_count,
                                                        uint32_t const       buffer_bits)
{
    uint64_t raw_data = 0ULL;
    uint32_t ddr0     = 0U;
    uint32_t ddr1     = 0U;
    uint32_t bit_pos  = 0U;

    /* Index the source array using the fixed buffer element type sized to fit the widest period. */
    if (RHSB_UINT8_BITS >= buffer_bits)
    {
        raw_data = (uint64_t) ((uint8_t const *) p_data)[frame_index];  /* PRQA S 0316 # Advisory R-11.5 */
    }
    else if (RHSB_UINT16_BITS >= buffer_bits)
    {
        raw_data = (uint64_t) ((uint16_t const *) p_data)[frame_index]; /* PRQA S 0316 # Advisory R-11.5 */
    }
    else if (RHSB_UINT32_BITS >= buffer_bits)
    {
        raw_data = (uint64_t) ((uint32_t const *) p_data)[frame_index]; /* PRQA S 0316 # Advisory R-11.5 */
    }
    else
    {
        raw_data = ((uint64_t const *) p_data)[frame_index];            /* PRQA S 0316 # Advisory R-11.5 */
    }

    /* Mask to this frame's actual total width in case the caller's element holds unused high bits. */
    if (RHSB_DATA_BITS_MAX > total_bits)
    {
        raw_data &= ((1ULL << total_bits) - 1ULL);
    }

    /* Split the payload across the DFTE slots this frame uses, packing each slot into its half of the
     * appropriate DDR register (even/odd 16-bit halves of DDR0 for slots 0/1, DDR1 for slots 2/3). */
    for (uint32_t i = 0U; i < used_dfte_count; i++)
    {
        uint32_t const dfte_bits = r_rhsb_msc_standard_data_bits_get(p_reg, i);

        /* Guard against a shift by >= 64 bits (undefined behaviour) if the total width is misconfigured. */
        if (RHSB_DATA_BITS_MAX <= bit_pos)
        {
            break;
        }

        uint64_t const dfte_mask = (RHSB_MSC_STANDARD_DFTE_DDR_FIELD_BITS == dfte_bits) ?
                                   (uint64_t) UINT16_MAX : ((1ULL << dfte_bits) - 1ULL);
        uint32_t const dfte_data = (uint32_t) ((raw_data >> bit_pos) & dfte_mask);

        switch (i)
        {
            case 0U:
            {
                ddr0 |= (dfte_data << R_RHSB0_DDR0_DB_EVEN_Pos) & R_RHSB0_DDR0_DB_EVEN_Msk;
                break;
            }

            case 1U:
            {
                ddr0 |= (dfte_data << R_RHSB0_DDR0_DB_ODD_Pos) & R_RHSB0_DDR0_DB_ODD_Msk;
                break;
            }

            case 2U:
            {
                ddr1 |= (dfte_data << R_RHSB0_DDR1_DB_EVEN_Pos) & R_RHSB0_DDR1_DB_EVEN_Msk;
                break;
            }

            default:
            {
                ddr1 |= (dfte_data << R_RHSB0_DDR1_DB_ODD_Pos) & R_RHSB0_DDR1_DB_ODD_Msk;
                break;
            }
        }

        bit_pos += dfte_bits;
    }

    /* DDR0 always holds slots 0/1, so it is always written. DDR1 (slots 2/3) is written only when this
     * frame actually uses more than 2 DFTE slots; use the same count as the packing loop for consistency. */
    p_reg->DDR0 = ddr0;

    if (RHSB_MSC_STANDARD_DDR0_SLOT_COUNT < used_dfte_count)
    {
        p_reg->DDR1 = ddr1;
    }
}

/*******************************************************************************************************************//**
 * Reads one packed MSC Standard downstream command from the source buffer.
 *
 * @param[in] p_command       Pointer to downstream command data.
 * @param[in] command_index   Command index in the source array.
 * @param[in] command_bit_len Command width in bits.
 *
 * @return Packed command value.
 **********************************************************************************************************************/
static uint32_t r_rhsb_msc_standard_command_read (void const * const p_command,
                                                  uint32_t const     command_index,
                                                  uint32_t const     command_bit_len)
{
    /* Commands are packed as ceil(command_bit_len / 8) bytes, little-endian. */
    uint8_t const * p_command_bytes   = (uint8_t const *) p_command; /* PRQA S 0316 # Advisory R-11.5 */
    uint32_t const  bytes_per_command = (command_bit_len + (RHSB_UINT8_BITS - 1U)) / RHSB_UINT8_BITS;
    uint32_t const  offset            = command_index * bytes_per_command;
    uint32_t        raw_command       = 0U;

    for (uint32_t i = 0U; i < bytes_per_command; i++)
    {
        raw_command |= ((uint32_t) p_command_bytes[offset + i]) << (RHSB_UINT8_BITS * i);
    }

    if (RHSB_COMMAND_BITS_MAX > command_bit_len)
    {
        raw_command &= ((1UL << command_bit_len) - 1UL);
    }

    return raw_command;
}

/*******************************************************************************************************************//**
 * Requests transmission of the next queued MSC Standard downstream command.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 *
 * @return True if a command request was written, false otherwise.
 **********************************************************************************************************************/
static bool r_rhsb_msc_standard_command_request_next (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    R_RHSB0_Type * p_reg           = p_instance_ctrl->p_rhsb_reg;
    uint32_t const command_bit_len = p_instance_ctrl->cmd_bit_length;

    /* Refuse to request the next command if there is no active batch, the cached width is invalid, or a
     * transmission/DMA request is already in flight. */
    if ((NULL == p_instance_ctrl->p_command_tx_buffer) ||
        (1U > command_bit_len) ||
        (RHSB_COMMAND_BITS_MAX < command_bit_len) ||
        (0U != p_reg->DTC_b.CTR) ||
        (0U != p_reg->GC_b.DCDDE))
    {
        return false;
    }

    /* Pack the next command element from the batch buffer using the current transmit count as its index. */
    void const * const p_command_tx_buffer = p_instance_ctrl->p_command_tx_buffer;
    uint32_t const     command_tx_count    = p_instance_ctrl->command_tx_count;

    uint32_t const raw_command =
        r_rhsb_msc_standard_command_read(p_command_tx_buffer, command_tx_count, command_bit_len);

    p_instance_ctrl->command_tx_count = p_instance_ctrl->command_tx_count + 1U;

    p_reg->DCD       = raw_command;
    p_reg->DTC_b.CTR = 1U;

    return true;
}

/*******************************************************************************************************************//**
 * Services MSC Standard downstream embedded command status on interrupt line 5.
 *
 * The public callback API has no embedded-command events, so this handler only services the module source to prevent
 * a pending interrupt from retriggering if embedded-command interrupt bits are enabled outside the normal flow.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_standard_embedded_command_service (rhsb_instance_ctrl_t const * const p_instance_ctrl)
{
    R_RHSB0_Type * p_reg = p_instance_ctrl->p_rhsb_reg;

    uint32_t const status_reg = p_reg->IS;
    uint32_t const ic_reg     = p_reg->IC;
    uint32_t       clear_mask = 0U;
    uint32_t       disable_ic = 0U;

    /* Check each of the 8 embedded-command start/done flags (4 DFTE slots x start/done) the same way: if the
     * flag is pending and its interrupt is enabled, queue it for clearing and its source for disabling. */
    if ((0U != (status_reg & R_RHSB0_IS_E0TSF_Msk)) &&
        (0U != (ic_reg & R_RHSB0_IC_E0TSIE_Msk)))
    {
        clear_mask |= R_RHSB0_IS_E0TSF_Msk;
        disable_ic |= R_RHSB0_IC_E0TSIE_Msk;
    }

    if ((0U != (status_reg & R_RHSB0_IS_E0TDF_Msk)) &&
        (0U != (ic_reg & R_RHSB0_IC_E0TDIE_Msk)))
    {
        clear_mask |= R_RHSB0_IS_E0TDF_Msk;
        disable_ic |= R_RHSB0_IC_E0TDIE_Msk;
    }

    if ((0U != (status_reg & R_RHSB0_IS_E1TSF_Msk)) &&
        (0U != (ic_reg & R_RHSB0_IC_E1TSIE_Msk)))
    {
        clear_mask |= R_RHSB0_IS_E1TSF_Msk;
        disable_ic |= R_RHSB0_IC_E1TSIE_Msk;
    }

    if ((0U != (status_reg & R_RHSB0_IS_E1TDF_Msk)) &&
        (0U != (ic_reg & R_RHSB0_IC_E1TDIE_Msk)))
    {
        clear_mask |= R_RHSB0_IS_E1TDF_Msk;
        disable_ic |= R_RHSB0_IC_E1TDIE_Msk;
    }

    if ((0U != (status_reg & R_RHSB0_IS_E2TSF_Msk)) &&
        (0U != (ic_reg & R_RHSB0_IC_E2TSIE_Msk)))
    {
        clear_mask |= R_RHSB0_IS_E2TSF_Msk;
        disable_ic |= R_RHSB0_IC_E2TSIE_Msk;
    }

    if ((0U != (status_reg & R_RHSB0_IS_E2TDF_Msk)) &&
        (0U != (ic_reg & R_RHSB0_IC_E2TDIE_Msk)))
    {
        clear_mask |= R_RHSB0_IS_E2TDF_Msk;
        disable_ic |= R_RHSB0_IC_E2TDIE_Msk;
    }

    if ((0U != (status_reg & R_RHSB0_IS_E3TSF_Msk)) &&
        (0U != (ic_reg & R_RHSB0_IC_E3TSIE_Msk)))
    {
        clear_mask |= R_RHSB0_IS_E3TSF_Msk;
        disable_ic |= R_RHSB0_IC_E3TSIE_Msk;
    }

    if ((0U != (status_reg & R_RHSB0_IS_E3TDF_Msk)) &&
        (0U != (ic_reg & R_RHSB0_IC_E3TDIE_Msk)))
    {
        clear_mask |= R_RHSB0_IS_E3TDF_Msk;
        disable_ic |= R_RHSB0_IC_E3TDIE_Msk;
    }

    /* Only touch the registers if at least one source actually needs servicing. */
    if (0U != clear_mask)
    {
        p_reg->IS  = ~clear_mask;
        p_reg->IC &= (uint32_t) ~disable_ic;
    }
}

/* ISR process helpers */

/*******************************************************************************************************************//**
 * Services the MSC Standard downstream data-frame transmission interrupt.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_standard_downstream_data_isr_process (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    R_RHSB0_Type * p_reg = p_instance_ctrl->p_rhsb_reg;

    uint32_t status_reg = p_reg->IS;
    uint32_t ic_reg     = p_reg->IC;

    if ((0U != (status_reg & R_RHSB0_IS_DTSF_Msk)) &&
        (0U != (ic_reg & R_RHSB0_IC_DTSIE_Msk)))
    {
        uint32_t data_tx_count = p_instance_ctrl->data_tx_count;
        uint32_t data_count    = p_instance_ctrl->data_count;

        if (data_tx_count < data_count)
        {
            uint32_t const downstream_mode = (uint32_t) p_reg->DCR_b.DMS;
            uint32_t const used_dfte_count = r_rhsb_msc_standard_next_dfte_count(p_reg, downstream_mode);
            uint32_t const total_bits      = r_rhsb_msc_standard_frame_bits_get(p_reg, used_dfte_count);
            uint32_t const buffer_bits     = r_rhsb_msc_standard_buffer_bits_get(p_reg, downstream_mode);

            if (r_rhsb_msc_standard_frame_bits_valid(p_reg, used_dfte_count, total_bits))
            {
                if (1U == p_instance_ctrl->data_tx_count)
                {
                    p_instance_ctrl->data_tx_no_overlap = (0U != (p_reg->IS & R_RHSB0_IS_DTF_Msk));
                }

                void const * const p_data_tx_buffer = p_instance_ctrl->p_data_tx_buffer;

                r_rhsb_msc_standard_downstream_frame_write(p_reg,
                                                           p_data_tx_buffer,
                                                           data_tx_count,
                                                           total_bits,
                                                           used_dfte_count,
                                                           buffer_bits);

                p_instance_ctrl->data_tx_count = p_instance_ctrl->data_tx_count + 1U;

                uint32_t next_data_tx_count = p_instance_ctrl->data_tx_count;
                uint32_t next_data_count    = p_instance_ctrl->data_count;

                if (p_instance_ctrl->data_tx_no_overlap &&
                    (next_data_tx_count >= next_data_count))
                {
                    p_reg->IC &= (uint32_t) ~R_RHSB0_IC_DTSIE_Msk;
                    p_reg->IC |= R_RHSB0_IC_DTIE_Msk;
                }
            }
            else
            {
                p_reg->IC &= (uint32_t) ~(R_RHSB0_IC_DTSIE_Msk | R_RHSB0_IC_DTIE_Msk);
                p_instance_ctrl->data_tx_busy = false;
            }
        }
        else
        {
            p_reg->IS  = ~R_RHSB0_IS_DTF_Msk;
            p_reg->IC &= (uint32_t) ~R_RHSB0_IC_DTSIE_Msk;
            p_reg->IC |= R_RHSB0_IC_DTIE_Msk;
        }
    }

    /* Re-read: handling DTSF above may have just set DTF. */
    status_reg = p_reg->IS;
    ic_reg     = p_reg->IC;

    /* Frame-done: the final frame in this batch has completed transmission. */
    if ((0U != (status_reg & R_RHSB0_IS_DTF_Msk)) &&
        (0U != (ic_reg & R_RHSB0_IC_DTIE_Msk)))
    {
        p_reg->IS  = ~R_RHSB0_IS_DTF_Msk;
        p_reg->IC &= (uint32_t) ~R_RHSB0_IC_DTIE_Msk;

        p_instance_ctrl->data_tx_busy = false;

        if (NULL != p_instance_ctrl->p_callback)
        {
            r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_DOWNSTREAM_DATA_TX_COMPLETE);
        }
    }
}

/*******************************************************************************************************************//**
 * Services the MSC Plus downstream data-frame transmission interrupt.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_plus_downstream_data_isr_process (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    R_RHSB0_Type * p_reg = p_instance_ctrl->p_rhsb_reg;

    uint32_t status_reg = p_reg->PCS;
    uint32_t pic_reg    = p_reg->PIC;
    bool     handled    = false;       /* Set once DFTSF is serviced, so DFTDF is skipped this pass. */

    /* Frame-start: the previous frame has begun transmitting, so PDDR is free to load the next one. */
    if ((0U != (status_reg & R_RHSB0_PCS_DFTSF_Msk)) &&
        (0U != (pic_reg & R_RHSB0_PIC_DFTSIE_Msk)))
    {
        uint32_t const data_bit_len  = (uint32_t) p_reg->PDEC_b.DNDB;
        uint32_t const cmd_bit_len   = (uint32_t) p_reg->PDEC_b.DCBN;
        uint32_t const total_bits    = data_bit_len + cmd_bit_len;
        uint32_t       data_tx_count = p_instance_ctrl->data_tx_count;
        uint32_t       data_count    = p_instance_ctrl->data_count;

        /* Configured width became invalid (e.g. via a race with reconfiguration); abandon the transfer rather
         * than write a corrupt frame. */
        if ((0U == data_bit_len) ||
            (RHSB_DATA_BITS_MAX < data_bit_len) ||
            (RHSB_COMMAND_BITS_MAX < cmd_bit_len) ||
            (RHSB_DATA_BITS_MAX < total_bits))
        {
            p_reg->PIC &= (uint32_t) ~(R_RHSB0_PIC_DFTSIE_Msk |
                                       R_RHSB0_PIC_DFTDIE_Msk);

            p_instance_ctrl->data_tx_busy = false;

            p_reg->PSC = R_RHSB0_PSC_DFTSC_Msk;
            handled    = true;
        }
        else if (data_tx_count < data_count)
        {
            void const * const p_data_tx_buffer = p_instance_ctrl->p_data_tx_buffer;

            uint64_t const raw_data =
                r_rhsb_msc_plus_downstream_data_get(p_data_tx_buffer, data_tx_count, data_bit_len);

            uint64_t const full_data = raw_data << cmd_bit_len;

            p_instance_ctrl->data_tx_count = p_instance_ctrl->data_tx_count + 1U;
            p_reg->PDDR0 = (uint32_t) (full_data & RHSB_UINT32_MASK);

            if (RHSB_UINT32_BITS < total_bits)
            {
                p_reg->PDDR1 = (uint32_t) ((full_data >> RHSB_UINT32_BITS) & RHSB_UINT32_MASK);
            }

            handled = true;
        }
        else
        {
            p_reg->PSC  = R_RHSB0_PSC_DFTDC_Msk;
            p_reg->PIC &= (uint32_t) ~R_RHSB0_PIC_DFTSIE_Msk;
            p_reg->PIC |= R_RHSB0_PIC_DFTDIE_Msk;

            handled = true;
        }
    }

    /* Frame-done: only checked if the frame-start branch above did not already handle this interrupt. */
    if (false == handled)
    {
        status_reg = p_reg->PCS;
        pic_reg    = p_reg->PIC;

        if ((0U != (status_reg & R_RHSB0_PCS_DFTDF_Msk)) &&
            (0U != (pic_reg & R_RHSB0_PIC_DFTDIE_Msk)))
        {
            p_reg->PSC  = R_RHSB0_PSC_DFTDC_Msk;
            p_reg->PIC &= (uint32_t) ~R_RHSB0_PIC_DFTDIE_Msk;

            p_instance_ctrl->data_tx_busy = false;

            if (NULL != p_instance_ctrl->p_callback)
            {
                r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_DOWNSTREAM_DATA_TX_COMPLETE);
            }
        }
    }
}

/*******************************************************************************************************************//**
 * Services the MSC Standard downstream command-transmission interrupt.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_standard_downstream_command_isr_process (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    R_RHSB0_Type * p_reg = p_instance_ctrl->p_rhsb_reg;

    uint32_t const status_reg = p_reg->IS;

    if ((0U != (status_reg & R_RHSB0_IS_CTF_Msk)) &&
        (0U != (p_reg->IC & R_RHSB0_IC_CTIE_Msk)))
    {
        p_reg->IS = ~R_RHSB0_IS_CTF_Msk;

        uint32_t command_tx_count = p_instance_ctrl->command_tx_count;
        uint32_t command_count    = p_instance_ctrl->command_count;

        if (command_tx_count < command_count)
        {
            if (!r_rhsb_msc_standard_command_request_next(p_instance_ctrl))
            {
                p_reg->IC &= (uint32_t) ~R_RHSB0_IC_CTIE_Msk;
                p_instance_ctrl->command_tx_busy = false;
            }
        }
        else
        {
            p_reg->IC &= (uint32_t) ~R_RHSB0_IC_CTIE_Msk;
            p_instance_ctrl->command_tx_busy = false;

            if (NULL != p_instance_ctrl->p_callback)
            {
                r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_DOWNSTREAM_COMMAND_TX_COMPLETE);
            }
        }
    }

    /* Sequence-start flag: no public event exists for it, so just acknowledge it to prevent retrigger. */
    if ((0U != (status_reg & R_RHSB0_IS_TSF_Msk)) &&
        (0U != (p_reg->IC & R_RHSB0_IC_TSIE_Msk)))
    {
        p_reg->IS = ~R_RHSB0_IS_TSF_Msk;
    }
}

/*******************************************************************************************************************//**
 * Services the MSC Plus downstream command-transmission interrupt.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_plus_downstream_command_isr_process (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    R_RHSB0_Type * p_reg = p_instance_ctrl->p_rhsb_reg;

    uint32_t status_reg = p_reg->PCS;

    /* Command-start: the previous command element has begun transmitting, so PDCD is free to load the next
     * one. */
    if ((0U != (status_reg & R_RHSB0_PCS_DCTSF_Msk)) &&
        (0U != (p_reg->PIC & R_RHSB0_PIC_DCTSIE_Msk)))
    {
        uint32_t command_tx_count = p_instance_ctrl->command_tx_count;
        uint32_t command_count    = p_instance_ctrl->command_count;

        if (command_tx_count < command_count)
        {
            uint32_t     command_bit_len = p_instance_ctrl->cmd_bit_length;
            void const * p_command       = p_instance_ctrl->p_command_tx_buffer;

            /* Fall back to the live register if the cached width looks stale. */
            if ((RHSB_UINT8_BITS > command_bit_len) || (RHSB_COMMAND_BITS_MAX < command_bit_len))
            {
                command_bit_len = ((uint32_t) p_reg->PDTC_b.DNCB) + 1U;
            }

            if ((RHSB_UINT8_BITS > command_bit_len) || (RHSB_COMMAND_BITS_MAX < command_bit_len))
            {
                p_reg->PIC &= (uint32_t) ~(R_RHSB0_PIC_DCTSIE_Msk |
                                           R_RHSB0_PIC_DCTDIE_Msk);

                p_instance_ctrl->command_tx_busy = false;
                p_reg->PSC = R_RHSB0_PSC_DCTSC_Msk;
            }
            else
            {
                uint32_t const raw_command =
                    r_rhsb_msc_plus_downstream_command_get(p_command, p_instance_ctrl->command_tx_count,
                                                           command_bit_len);

                p_instance_ctrl->command_tx_count = p_instance_ctrl->command_tx_count + 1U;

                /* Writing 1 to DCTR clears both DCTSF and DCTDF in hardware. */
                p_reg->PDCD        = raw_command;
                p_reg->PDTC_b.DCTR = 1U;
                p_reg->PSC         = R_RHSB0_PSC_DCTSC_Msk;
            }
        }
        else
        {
            p_reg->PSC  = R_RHSB0_PSC_DCTSC_Msk;
            p_reg->PIC &= (uint32_t) ~R_RHSB0_PIC_DCTSIE_Msk;
            p_reg->PIC |= R_RHSB0_PIC_DCTDIE_Msk;
        }
    }

    status_reg = p_reg->PCS;

    /* Command-done: the last command element in this batch has completed transmission. */
    if ((0U != (status_reg & R_RHSB0_PCS_DCTDF_Msk)) &&
        (0U != (p_reg->PIC & R_RHSB0_PIC_DCTDIE_Msk)))
    {
        p_reg->PSC  = R_RHSB0_PSC_DCTDC_Msk;
        p_reg->PIC &= (uint32_t) ~R_RHSB0_PIC_DCTDIE_Msk;

        p_instance_ctrl->command_tx_busy = false;

        if (NULL != p_instance_ctrl->p_callback)
        {
            r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_DOWNSTREAM_COMMAND_TX_COMPLETE);
        }
    }
}

/*******************************************************************************************************************//**
 * Services the MSC Standard downstream emergency-frame interrupt.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_standard_downstream_emergency_isr_process (rhsb_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    R_RHSB0_Type * p_reg = p_instance_ctrl->p_rhsb_reg;

    uint32_t const status_reg = p_reg->IS;
    uint32_t const ic_reg     = p_reg->IC;

    if ((0U != (status_reg & R_RHSB0_IS_ETF_Msk)) &&
        (0U != (ic_reg & R_RHSB0_IC_ETIE_Msk)))
    {
        p_reg->IS = (uint32_t) ~(R_RHSB0_IS_ETF_Msk | R_RHSB0_IS_ERF_Msk);

        if (NULL != p_instance_ctrl->p_callback)
        {
            r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_DOWNSTREAM_EMERGENCY_TX_COMPLETE);
        }
    }
}

/*******************************************************************************************************************//**
 * Services the MSC Plus downstream emergency-frame interrupt.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_plus_downstream_emergency_isr_process (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    R_RHSB0_Type * p_reg = p_instance_ctrl->p_rhsb_reg;

    uint32_t const status_reg = p_reg->PCS;
    uint32_t const pic_reg    = p_reg->PIC;

    if ((0U != (status_reg & R_RHSB0_PCS_DEDF_Msk)) &&
        (0U != (pic_reg & R_RHSB0_PIC_DEDIE_Msk)) &&
        (!p_instance_ctrl->emergency_pending))
    {
        p_instance_ctrl->emergency_pending = true;

        if (NULL != p_instance_ctrl->p_callback)
        {
            r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_DOWNSTREAM_EMERGENCY_DETECTED);
        }
    }

    /* Emergency-transmission-done: the emergency frame has finished transmitting. */
    if ((0U != (status_reg & R_RHSB0_PCS_DETDF_Msk)) &&
        (0U != (pic_reg & R_RHSB0_PIC_DETDIE_Msk)))
    {
        p_reg->PSC = R_RHSB0_PSC_DETDC_Msk;

        /* Clear the detected flag too if it is still pending, since it and the done flag can arrive on the same
         * pass. */
        if (p_instance_ctrl->emergency_pending || (0U != (status_reg & R_RHSB0_PCS_DEDF_Msk)))
        {
            p_reg->PSC = R_RHSB0_PSC_DEDC_Msk;
            p_instance_ctrl->emergency_pending = false;
        }

        if (NULL != p_instance_ctrl->p_callback)
        {
            r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_DOWNSTREAM_EMERGENCY_TX_COMPLETE);
        }
    }
}

/*******************************************************************************************************************//**
 * Services the MSC Standard interrupt line shared with embedded-command status (interrupt line 5).
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_standard_upstream_data_isr_process (rhsb_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    r_rhsb_msc_standard_embedded_command_service(p_instance_ctrl);
}

/*******************************************************************************************************************//**
 * Services the MSC Plus upstream data-frame reception interrupt.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_plus_upstream_data_isr_process (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    R_RHSB0_Type * p_reg = p_instance_ctrl->p_rhsb_reg;

    uint32_t const status_reg = p_reg->PCS;
    uint32_t const pic_reg    = p_reg->PIC;

    /* Upstream-frame-received: hardware has captured a full frame; extract the data portion, cache it, and
     * notify the callback. */
    if ((0U != (status_reg & R_RHSB0_PCS_UFRF_Msk)) &&
        (0U != (pic_reg & R_RHSB0_PIC_UFRIE_Msk)) && (0U == p_reg->GC_b.UDDE))
    {
        uint32_t const data_bit_len = (uint32_t) p_reg->PUEC_b.UNDB;
        uint32_t const cmd_bit_len  = (uint32_t) p_reg->PUEC_b.UCBN;
        uint32_t const total_bits   = data_bit_len + cmd_bit_len;

        if ((0U == total_bits) || (RHSB_DATA_BITS_MAX < total_bits) ||
            (RHSB_COMMAND_BITS_MAX < cmd_bit_len))
        {
            /* Invalid width configured; clear the flag and drop the frame. */
            p_reg->PSC = R_RHSB0_PSC_UFRC_Msk;
        }
        else
        {
            uint64_t const raw_frame = r_rhsb_msc_plus_upstream_frame_get(p_reg, total_bits);

            p_reg->PSC = R_RHSB0_PSC_UFRC_Msk;

            /* Only cache and report the data portion; a zero-width data field means this frame is command-only. */
            if (0U != data_bit_len)
            {
                uint64_t raw_data = raw_frame >> cmd_bit_len;

                if (RHSB_DATA_BITS_MAX > data_bit_len)
                {
                    raw_data &= ((1ULL << data_bit_len) - 1ULL);
                }

                p_instance_ctrl->upstream_rx_data  = raw_data;
                p_instance_ctrl->upstream_rx_ready = true;

                if (NULL != p_instance_ctrl->p_callback)
                {
                    r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_DATA_RX_COMPLETE);
                }
            }
        }
    }
}

/*******************************************************************************************************************//**
 * Services the MSC Standard upstream data-reception interrupt (interrupt line 3).
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_standard_upstream_data_received_isr_process (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    R_RHSB0_Type const * p_reg = p_instance_ctrl->p_rhsb_reg;

    uint32_t const status_reg = p_reg->IS;
    uint32_t const ic_reg     = p_reg->IC;

    /* Data-received, only when a DMA channel does not own the upstream data path. */
    if ((0U != (status_reg & R_RHSB0_IS_DRF_Msk)) &&
        (0U != (ic_reg & R_RHSB0_IC_DRIE_Msk)) &&
        (0U == p_reg->GC_b.UDDE))
    {
        uint32_t const raw_frame = p_reg->UDR;

        /* LUD selects the upstream channel that supplied this frame. */
        uint32_t const lud = (raw_frame & R_RHSB0_UDR_LUD_Msk) >> R_RHSB0_UDR_LUD_Pos;

        if ((0U != (raw_frame & R_RHSB0_UDR_ND_Msk)) && (RHSB_MSC_STANDARD_UPSTREAM_CHANNEL_MAX >= lud))
        {
            /* Read UCC once into a local; a ternary that reads the volatile register twice would trip a
             * multiple-volatile-access diagnostic and only one branch is ever needed. */
            uint32_t const ucc        = p_reg->UCC;
            uint32_t const frame_type = (0U == lud) ?
                                        ((ucc & R_RHSB0_UCC_UFT0_Msk) >> R_RHSB0_UCC_UFT0_Pos) :
                                        ((ucc & R_RHSB0_UCC_UFT1_Msk) >> R_RHSB0_UCC_UFT1_Pos);
            uint32_t const data = (raw_frame & R_RHSB0_UDR_DF_Msk) >> R_RHSB0_UDR_DF_Pos;

            if ((uint32_t) RHSB_MSC_STANDARD_UPSTREAM_FRAME_TYPE_12_BIT == frame_type)
            {
                /* 12-bit frame: DF holds the low 8 bits, EDF the high 4. */
                uint32_t const extended_data = (raw_frame & R_RHSB0_UDR_EDF_Msk) >> R_RHSB0_UDR_EDF_Pos;

                p_instance_ctrl->upstream_rx_data =
                    (uint64_t) data | ((uint64_t) extended_data << RHSB_UINT8_BITS);
                p_instance_ctrl->upstream_rx_data_bytes = RHSB_MSC_STANDARD_UPSTREAM_12BIT_BYTES;
            }
            else
            {
                p_instance_ctrl->upstream_rx_data       = (uint64_t) data;
                p_instance_ctrl->upstream_rx_data_bytes = RHSB_MSC_STANDARD_UPSTREAM_8BIT_BYTES;
            }

            p_instance_ctrl->upstream_rx_ready = true;

            if (NULL != p_instance_ctrl->p_callback)
            {
                r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_DATA_RX_COMPLETE);
            }
        }
    }
}

/*******************************************************************************************************************//**
 * Services the MSC Plus upstream command-reception interrupt.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_plus_upstream_command_isr_process (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    R_RHSB0_Type * p_reg = p_instance_ctrl->p_rhsb_reg;

    uint32_t const status_reg = p_reg->PCS;
    uint32_t const pic_reg    = p_reg->PIC;

    /* Upstream-command-received: cache the command payload and its captured width, then notify the callback. */
    if ((0U != (status_reg & R_RHSB0_PCS_UCRF_Msk)) &&
        (0U != (pic_reg & R_RHSB0_PIC_UCRIE_Msk)))
    {
        uint32_t const command_bit_len =
            ((p_reg->PURC & R_RHSB0_PURC_UNCB_Msk) >> R_RHSB0_PURC_UNCB_Pos) + 1U;

        p_instance_ctrl->upstream_command           = p_reg->PUCD;
        p_instance_ctrl->upstream_command_bit_len   = (uint8_t) command_bit_len;
        p_instance_ctrl->upstream_command_available = true;

        p_reg->PSC = R_RHSB0_PSC_UCRC_Msk;

        if (NULL != p_instance_ctrl->p_callback)
        {
            r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_COMMAND_RX_COMPLETE);
        }
    }
}

/*******************************************************************************************************************//**
 * Services the MSC Standard upstream error-event interrupt.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_standard_upstream_error_isr_process (rhsb_instance_ctrl_t * const p_instance_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    R_RHSB0_Type * p_reg = p_instance_ctrl->p_rhsb_reg;

    /* Take a single coherent snapshot of every register used for the clear decision. A root flag
     * that hardware raises after this point is preserved for the next interrupt, because only the
     * bits captured here are written back. */
    uint32_t const status_reg = p_reg->IS;
    uint32_t const ic_reg     = p_reg->IC;
    uint32_t const ud0_reg    = p_reg->UD0;
    uint32_t const ud1_reg    = p_reg->UD1;

    uint32_t ud0_clear_mask = 0U;
    uint32_t ud1_clear_mask = 0U;
    uint32_t is_clear_mask  = 0U;

    bool call_frame_lost    = false;
    bool call_timeout       = false;
    bool call_parity_error  = false;
    bool call_framing_error = false;

    /* Upstream frame-lost: the aggregate DLF only clears once every per-channel UDv.DL root flag
     * is zero, so schedule both channel root flags for clearing. */
    if ((0U != (status_reg & R_RHSB0_IS_DLF_Msk)) &&
        (0U != (ic_reg & R_RHSB0_IC_DLIE_Msk)))
    {
        ud0_clear_mask |= R_RHSB0_UD0_DL_Msk;
        ud1_clear_mask |= R_RHSB0_UD1_DL_Msk;
        is_clear_mask  |= R_RHSB0_IS_DLF_Msk;
        call_frame_lost = true;
    }

    /* Upstream timeout: the aggregate TOF only clears once every per-channel UDv.TO root flag is
     * zero, so schedule both channel root flags for clearing. */
    if ((0U != (status_reg & R_RHSB0_IS_TOF_Msk)) &&
        (0U != (ic_reg & R_RHSB0_IC_TOIE_Msk)))
    {
        ud0_clear_mask |= R_RHSB0_UD0_TO_Msk;
        ud1_clear_mask |= R_RHSB0_UD1_TO_Msk;
        is_clear_mask  |= R_RHSB0_IS_TOF_Msk;
        call_timeout    = true;
    }

    /* Upstream error: evaluate parity and framing from the same snapshot and schedule the matching
     * root flags for clearing. */
    if ((0U != (status_reg & R_RHSB0_IS_UEF_Msk)) &&
        (0U != (ic_reg & R_RHSB0_IC_UEIE_Msk)))
    {
        call_parity_error =
            (0U != (ud0_reg & R_RHSB0_UD0_PERR_Msk)) || (0U != (ud1_reg & R_RHSB0_UD1_PERR_Msk));
        call_framing_error =
            (0U != (ud0_reg & R_RHSB0_UD0_FERR_Msk)) || (0U != (ud1_reg & R_RHSB0_UD1_FERR_Msk));

        ud0_clear_mask |= (R_RHSB0_UD0_PERR_Msk | R_RHSB0_UD0_FERR_Msk);
        ud1_clear_mask |= (R_RHSB0_UD1_PERR_Msk | R_RHSB0_UD1_FERR_Msk);
        is_clear_mask  |= R_RHSB0_IS_UEF_Msk;
    }

    /* Notify the application before touching any hardware flag. */
    if (NULL != p_instance_ctrl->p_callback)
    {
        if (call_frame_lost)
        {
            r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_FRAME_LOST_ERROR);
        }

        if (call_timeout)
        {
            r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_TIMEOUT);
        }

        if (call_parity_error)
        {
            r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_PARITY_ERROR);
        }

        if (call_framing_error)
        {
            r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_FRAMING_ERROR);
        }
    }

    /* Clear every scheduled root flag with a single write per register, so a new root flag that
     * arrives between passes can no longer be dropped. */
    if (0U != ud0_clear_mask)
    {
        p_reg->UD0 = ud0_reg & (uint32_t) ~ud0_clear_mask;
    }

    if (0U != ud1_clear_mask)
    {
        p_reg->UD1 = ud1_reg & (uint32_t) ~ud1_clear_mask;
    }

    if (0U != is_clear_mask)
    {
        p_reg->IS = ~is_clear_mask;
    }
}

/*******************************************************************************************************************//**
 * Collects the pending, interrupt-enabled MSC Plus upstream error events for the caller to clear and report.
 *
 * @param[in]  status_reg    Snapshot of the upstream communication status register (PCS).
 * @param[in]  pic_reg       Snapshot of the interrupt-enable register (PIC).
 * @param[out] p_clear_flags Receives the set of PSC clear bits for the collected error sources.
 *
 * @return Set of pending, enabled upstream error status flags to report.
 **********************************************************************************************************************/
static uint32_t r_rhsb_msc_plus_upstream_error_flags_get (uint32_t const   status_reg,
                                                          uint32_t const   pic_reg,
                                                          uint32_t * const p_clear_flags)
{
    uint32_t error_flags = 0U;
    uint32_t clear_flags = 0U;

    /* Check each of the 7 upstream error sources the same way: if the flag is pending and its interrupt is
     * enabled, record it in the reportable set and queue its PSC bit for clearing. */
    if ((0U != (status_reg & R_RHSB0_PCS_UCRCF_Msk)) &&
        (0U != (pic_reg & R_RHSB0_PIC_UCRCIE_Msk)))
    {
        error_flags |= R_RHSB0_PCS_UCRCF_Msk;
        clear_flags |= R_RHSB0_PSC_UCRCC_Msk;
    }

    if ((0U != (status_reg & R_RHSB0_PCS_UCLEF_Msk)) &&
        (0U != (pic_reg & R_RHSB0_PIC_UCLEIE_Msk)))
    {
        error_flags |= R_RHSB0_PCS_UCLEF_Msk;
        clear_flags |= R_RHSB0_PSC_UCLEC_Msk;
    }

    if ((0U != (status_reg & R_RHSB0_PCS_UCPEF_Msk)) &&
        (0U != (pic_reg & R_RHSB0_PIC_UCPEIE_Msk)))
    {
        error_flags |= R_RHSB0_PCS_UCPEF_Msk;
        clear_flags |= R_RHSB0_PSC_UCPEC_Msk;
    }

    if ((0U != (status_reg & R_RHSB0_PCS_UCFEF_Msk)) &&
        (0U != (pic_reg & R_RHSB0_PIC_UCFEIE_Msk)))
    {
        error_flags |= R_RHSB0_PCS_UCFEF_Msk;
        clear_flags |= R_RHSB0_PSC_UCFEC_Msk;
    }

    if ((0U != (status_reg & R_RHSB0_PCS_UFLEF_Msk)) &&
        (0U != (pic_reg & R_RHSB0_PIC_UFLEIE_Msk)))
    {
        error_flags |= R_RHSB0_PCS_UFLEF_Msk;
        clear_flags |= R_RHSB0_PSC_UFLEC_Msk;
    }

    if ((0U != (status_reg & R_RHSB0_PCS_UFMEF_Msk)) &&
        (0U != (pic_reg & R_RHSB0_PIC_UFMEIE_Msk)))
    {
        error_flags |= R_RHSB0_PCS_UFMEF_Msk;
        clear_flags |= R_RHSB0_PSC_UFMEC_Msk;
    }

    if ((0U != (status_reg & R_RHSB0_PCS_UFLNEF_Msk)) &&
        (0U != (pic_reg & R_RHSB0_PIC_UFLNEIE_Msk)))
    {
        error_flags |= R_RHSB0_PCS_UFLNEF_Msk;
        clear_flags |= R_RHSB0_PSC_UFLNEC_Msk;
    }

    if ((0U != (status_reg & R_RHSB0_PCS_UFTEF_Msk)) &&
        (0U != (pic_reg & R_RHSB0_PIC_UFTEIE_Msk)))
    {
        /* UFTEF is multi-bit (one per upstream channel), unlike the single-bit flags above. */
        uint32_t const timeout_flags = status_reg & R_RHSB0_PCS_UFTEF_Msk;

        error_flags |= timeout_flags;
        clear_flags |= timeout_flags & R_RHSB0_PSC_UFTEC_Msk;
    }

    *p_clear_flags = clear_flags;

    return error_flags;
}

/*******************************************************************************************************************//**
 * Reports each pending MSC Plus upstream error to the user callback, one event at a time.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 * @param[in]     error_flags     Set of pending upstream error status flags to report.
 **********************************************************************************************************************/
static void r_rhsb_msc_plus_upstream_error_callback (rhsb_instance_ctrl_t * const p_instance_ctrl, /* PRQA S 3673 # Advisory R-8.13 */
                                                     uint32_t const               error_flags)
{
    if (NULL == p_instance_ctrl->p_callback)
    {
        return;
    }

    if (0U != (error_flags & R_RHSB0_PCS_UCRCF_Msk))
    {
        r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_COMMAND_RX_CANCELLED);
    }

    if (0U != (error_flags & R_RHSB0_PCS_UCLEF_Msk))
    {
        r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_COMMAND_LOST_ERROR);
    }

    if (0U != (error_flags & R_RHSB0_PCS_UCPEF_Msk))
    {
        r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_COMMAND_PARITY_ERROR);
    }

    if (0U != (error_flags & R_RHSB0_PCS_UCFEF_Msk))
    {
        r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_COMMAND_FRAMING_ERROR);
    }

    if (0U != (error_flags & R_RHSB0_PCS_UFLEF_Msk))
    {
        r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_FRAME_LOST_ERROR);
    }

    if (0U != (error_flags & R_RHSB0_PCS_UFMEF_Msk))
    {
        r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_MANCHESTER_ERROR);
    }

    if (0U != (error_flags & R_RHSB0_PCS_UFLNEF_Msk))
    {
        r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_FRAME_LENGTH_ERROR);
    }

    if (0U != (error_flags & R_RHSB0_PCS_UFTEF_Msk))
    {
        r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_TIMEOUT);
    }
}

/*******************************************************************************************************************//**
 * Services the MSC Plus upstream error-event interrupt.
 *
 * @param[in,out] p_instance_ctrl Pointer to the RHSB instance control block.
 **********************************************************************************************************************/
static void r_rhsb_msc_plus_upstream_error_isr_process (rhsb_instance_ctrl_t * const p_instance_ctrl)
{
    R_RHSB0_Type * p_reg = p_instance_ctrl->p_rhsb_reg;

    uint32_t const status_reg = p_reg->PCS;
    uint32_t const pic_reg    = p_reg->PIC;

    uint32_t clear_flags = 0U;
    uint32_t error_flags = r_rhsb_msc_plus_upstream_error_flags_get(status_reg, pic_reg, &clear_flags);

    if (0U != clear_flags)
    {
        p_reg->PSC = clear_flags;
    }

    if (0U != error_flags)
    {
        r_rhsb_msc_plus_upstream_error_callback(p_instance_ctrl, error_flags);
    }
}

/***********************************************************************************************************************
 * Interrupt Service Routines
 **********************************************************************************************************************/

/* PRQA S 1503 ++ # DP_MSR_R-2.1_UC1 */

/*******************************************************************************************************************//**
 * Interrupt line 0 ISR. Downstream Data Frame Transmission.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsb_int_line0_isr (void)
{
    /* Save the interrupted context, recover which channel fired via the BSP-registered context pointer (set in
     * r_rhsb_interrupt_cfg), then dispatch to the protocol-specific handler for this line. Every ISR entry point
     * below follows this same save/recover/dispatch/clear/restore pattern. */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) R_FSP_IsrContextGet(irq);            /* PRQA S 0316 # Advisory R-11.5 */

    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if (RHSB_PROTOCOL_MODE_MSC_STANDARD == p_extend->protocol_mode)
    {
        r_rhsb_msc_standard_downstream_data_isr_process(p_instance_ctrl);
    }
    else
    {
        r_rhsb_msc_plus_downstream_data_isr_process(p_instance_ctrl);
    }

    /* Clear the BSP-level pending flag for this IRQ line after the module-level status has been serviced. */
    R_BSP_IrqStatusClear(irq);

    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * Interrupt line 1 ISR. Downstream Command Frame Transmission.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsb_int_line1_isr (void)
{
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) R_FSP_IsrContextGet(irq);            /* PRQA S 0316 # Advisory R-11.5 */

    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if (RHSB_PROTOCOL_MODE_MSC_STANDARD == p_extend->protocol_mode)
    {
        r_rhsb_msc_standard_downstream_command_isr_process(p_instance_ctrl);
    }
    else
    {
        r_rhsb_msc_plus_downstream_command_isr_process(p_instance_ctrl);
    }

    R_BSP_IrqStatusClear(irq);

    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * Interrupt line 2 ISR. Downstream Emergency Status Event.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsb_int_line2_isr (void)
{
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) R_FSP_IsrContextGet(irq);            /* PRQA S 0316 # Advisory R-11.5 */

    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if (RHSB_PROTOCOL_MODE_MSC_STANDARD == p_extend->protocol_mode)
    {
        r_rhsb_msc_standard_downstream_emergency_isr_process(p_instance_ctrl);
    }
    else
    {
        r_rhsb_msc_plus_downstream_emergency_isr_process(p_instance_ctrl);
    }

    R_BSP_IrqStatusClear(irq);

    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * Interrupt line 5 ISR. Handles MSC Plus upstream data frames and MSC Standard embedded command status.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsb_int_line5_isr (void)
{
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) R_FSP_IsrContextGet(irq);            /* PRQA S 0316 # Advisory R-11.5 */

    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if (RHSB_PROTOCOL_MODE_MSC_STANDARD == p_extend->protocol_mode)
    {
        r_rhsb_msc_standard_upstream_data_isr_process(p_instance_ctrl);
    }
    else
    {
        r_rhsb_msc_plus_upstream_data_isr_process(p_instance_ctrl);
    }

    R_BSP_IrqStatusClear(irq);

    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * Interrupt line 3 ISR. Handles MSC Plus upstream commands and MSC Standard upstream data received status.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsb_int_line3_isr (void)
{
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) R_FSP_IsrContextGet(irq);            /* PRQA S 0316 # Advisory R-11.5 */

    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if (RHSB_PROTOCOL_MODE_MSC_STANDARD == p_extend->protocol_mode)
    {
        r_rhsb_msc_standard_upstream_data_received_isr_process(p_instance_ctrl);
    }
    else
    {
        r_rhsb_msc_plus_upstream_command_isr_process(p_instance_ctrl);
    }

    R_BSP_IrqStatusClear(irq);

    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * Interrupt line 4 ISR. Upstream Error Event.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsb_int_line4_isr (void)
{
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) R_FSP_IsrContextGet(irq);            /* PRQA S 0316 # Advisory R-11.5 */

    rhsb_extended_cfg_t const * p_extend = (rhsb_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    if (RHSB_PROTOCOL_MODE_MSC_STANDARD == p_extend->protocol_mode)
    {
        r_rhsb_msc_standard_upstream_error_isr_process(p_instance_ctrl);
    }
    else
    {
        r_rhsb_msc_plus_upstream_error_isr_process(p_instance_ctrl);
    }

    R_BSP_IrqStatusClear(irq);

    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * Interrupt line 6 ISR. Upstream External Interrupt 0 Event.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsb_int_line6_isr (void)
{
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

    R_RHSB0_Type * p_reg = p_instance_ctrl->p_rhsb_reg;

    uint32_t status_reg = p_reg->PCS;
    uint32_t pic_reg    = p_reg->PIC;

    /* This line exists only for MSC Plus, so the handler is inlined here rather than dispatched by protocol.
     * Acknowledge the source and report the event. */
    if ((0U != (status_reg & R_RHSB0_PCS_UEI0F_Msk)) &&
        (0U != (pic_reg & R_RHSB0_PIC_UEI0E_Msk)))
    {
        p_reg->PSC = R_RHSB0_PSC_UEI0C_Msk;

        if (NULL != p_instance_ctrl->p_callback)
        {
            r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_EXT_INT_0);
        }
    }

    R_BSP_IrqStatusClear(irq);

    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * Interrupt line 7 ISR. Upstream External Interrupt 1 Event.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void rhsb_int_line7_isr (void)
{
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    rhsb_instance_ctrl_t * p_instance_ctrl = (rhsb_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

    R_RHSB0_Type * p_reg = p_instance_ctrl->p_rhsb_reg;

    uint32_t status_reg = p_reg->PCS;
    uint32_t pic_reg    = p_reg->PIC;

    /* Mirror of ext_int0 above for the second external-interrupt line. */
    if ((0U != (status_reg & R_RHSB0_PCS_UEI1F_Msk)) &&
        (0U != (pic_reg & R_RHSB0_PIC_UEI1E_Msk)))
    {
        p_reg->PSC = R_RHSB0_PSC_UEI1C_Msk;

        if (NULL != p_instance_ctrl->p_callback)
        {
            r_rhsb_call_callback(p_instance_ctrl, RHSB_EVENT_UPSTREAM_EXT_INT_1);
        }
    }

    R_BSP_IrqStatusClear(irq);

    FSP_CONTEXT_RESTORE
}

/* PRQA S 0662 -- */
/* PRQA S 1257 -- */
/* PRQA S 1503 -- */
