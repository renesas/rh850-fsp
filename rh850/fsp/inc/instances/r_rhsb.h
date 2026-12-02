/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_RHSB_H
#define R_RHSB_H

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RHSB
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_rhsb_api.h"
#include "r_rhsb_cfg.h"
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Type definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Enumeration definitions
 **********************************************************************************************************************/

/* PRQA S 1536 ++ # Advisory R-2.4 */

/** Hardware communication state reported by an MSC Plus RHSB unit. */
typedef enum e_rhsb_state
{
    RHSB_STATE_RESET      = 0x0U,      ///< Reset state
    RHSB_STATE_MSC_CONFIG = 0x1U,      ///< CONFIG state (MSC Standard mode)
    RHSB_STATE_MSC_ACTIVE = 0x2U,      ///< ACTIVE state (MSC Standard mode)
    RHSB_STATE_MSC_TEST   = 0x3U,      ///< TEST state (MSC Standard mode)
    RHSB_STATE_CONFIG     = 0x5U,      ///< CONFIG state (MSC Plus mode)
    RHSB_STATE_ACTIVE     = 0x6U,      ///< ACTIVE state (MSC Plus mode)
    RHSB_STATE_TEST       = 0x7U       ///< TEST state (MSC Plus mode)
} rhsb_state_t;

/** Protocol used by one RHSB instance. */
typedef enum e_rhsb_protocol_mode
{
    RHSB_PROTOCOL_MODE_MSC_STANDARD = 0U, ///< MSC Standard protocol configuration
    RHSB_PROTOCOL_MODE_MSC_PLUS     = 1U  ///< MSC Plus protocol configuration
} rhsb_protocol_mode_t;

/** Selects internal loopback or normal external-pin operation. */
typedef enum e_rhsb_loopback
{
    RHSB_LOOPBACK_ENABLE  = 0U,        ///< Enable internal loopback mode
    RHSB_LOOPBACK_DISABLE = 1U         ///< Disable internal loopback mode
} rhsb_loopback_t;

/***********************************************************************************************************************
 * MSC Plus downstream definitions
 **********************************************************************************************************************/

/** Determines whether downstream frames repeat automatically or wait for a trigger. */
typedef enum e_rhsb_downstream_mode
{
    RHSB_DOWNSTREAM_MODE_REPETITION = 0U, ///< Repetition mode
    RHSB_DOWNSTREAM_MODE_TRIGGERED  = 1U  ///< Triggered mode
} rhsb_downstream_mode_t;

/** Active level or edge polarity used to detect a downstream emergency input. */
typedef enum e_rhsb_emergency_polarity
{
    RHSB_EMERGENCY_POLARITY_HIGH_RISING = 0U, ///< Active level is high / Rising edge
    RHSB_EMERGENCY_POLARITY_LOW_FALLING = 1U  ///< Active level is low / Falling edge
} rhsb_emergency_polarity_t;

/** Selects level-sensitive or edge-sensitive downstream emergency detection. */
typedef enum e_rhsb_emergency_trigger
{
    RHSB_EMERGENCY_TRIGGER_EDGE  = 0U, ///< Edge sensing detection
    RHSB_EMERGENCY_TRIGGER_LEVEL = 1U  ///< Level sensing detection
} rhsb_emergency_trigger_t;

/** Enables or disables downstream emergency detection. */
typedef enum e_rhsb_emergency_enable
{
    RHSB_EMERGENCY_FUNC_DISABLED = 0U, ///< Disable the emergency function
    RHSB_EMERGENCY_FUNC_ENABLED  = 1U  ///< Enable the emergency function
} rhsb_emergency_enable_t;

/** Selects whether a detected emergency stops downstream transmission automatically. */
typedef enum e_rhsb_emergency_auto_stop
{
    RHSB_EMERGENCY_AUTO_STOP_DISABLED = 0U, ///< Disable automatic stopping
    RHSB_EMERGENCY_AUTO_STOP_ENABLED  = 1U  ///< Enable automatic stopping
} rhsb_emergency_auto_stop_t;

/** Controls the downstream clock during passive phases. */
typedef enum e_rhsb_clock_active
{
    RHSB_CLOCK_ACTIVE_INACTIVE_PASSIVE = 0U, ///< Clock is inactive during passive phases
    RHSB_CLOCK_ACTIVE_ALWAYS           = 1U  ///< Clock is always active
} rhsb_clock_active_t;

/** Selects the downstream clock edge used for serial-data changes. */
typedef enum e_rhsb_clock_phase
{
    RHSB_CLOCK_PHASE_RISING  = 0U,     ///< Change on rising edge
    RHSB_CLOCK_PHASE_FALLING = 1U      ///< Change on falling edge
} rhsb_clock_phase_t;

/** Divider applied to the downstream protocol clock. */
typedef enum e_rhsb_downstream_bit_rate
{
    RHSB_DOWNSTREAM_BIT_RATE_DIV_2  = 0U, ///< Divides the downstream protocol clock by 2.
    RHSB_DOWNSTREAM_BIT_RATE_DIV_4  = 1U, ///< Divides the downstream protocol clock by 4.
    RHSB_DOWNSTREAM_BIT_RATE_DIV_8  = 2U, ///< Divides the downstream protocol clock by 8.
    RHSB_DOWNSTREAM_BIT_RATE_DIV_16 = 3U  ///< Divides the downstream protocol clock by 16.
} rhsb_downstream_bit_rate_t;

/** Defines the downstream data value when no new payload is available. */
typedef enum e_rhsb_data_bit_control
{
    RHSB_DATA_BIT_CONTROL_RETRANSMIT = 0U, ///< Retransmits previous frame data
    RHSB_DATA_BIT_CONTROL_INACTIVE   = 1U  ///< Transmits inactive value
} rhsb_data_bit_control_t;

/** Encoding used on the downstream serial line. */
typedef enum e_rhsb_encoding_type
{
    RHSB_ENCODING_TYPE_MANCHESTER     = 0U, ///< Manchester encoding
    RHSB_ENCODING_TYPE_NON_MANCHESTER = 1U  ///< Non Manchester encoding
} rhsb_encoding_type_t;

/** Active polarity of the downstream enable line. */
typedef enum e_rhsb_enable_polarity
{
    RHSB_ENABLE_POLARITY_ACTIVE_LOW  = 0U, ///< Active Low
    RHSB_ENABLE_POLARITY_ACTIVE_HIGH = 1U  ///< Active High
} rhsb_enable_polarity_t;

/** Inversion applied to the downstream serial output. */
typedef enum e_rhsb_serial_polarity
{
    RHSB_SERIAL_POLARITY_NON_INVERTED = 0U, ///< Non inverted
    RHSB_SERIAL_POLARITY_INVERTED     = 1U  ///< Inverted
} rhsb_serial_polarity_t;

/** Number of stop bits appended to a downstream command. */
typedef enum e_rhsb_command_stop_bit
{
    RHSB_COMMAND_STOP_BIT_1 = 0U,      ///< 1 stop bit
    RHSB_COMMAND_STOP_BIT_2 = 1U,      ///< 2 stop bits
    RHSB_COMMAND_STOP_BIT_3 = 2U       ///< 3 stop bits
} rhsb_command_stop_bit_t;

/** Parity convention used by a downstream command. */
typedef enum e_rhsb_parity_type
{
    RHSB_PARITY_TYPE_EVEN = 0U,        ///< Even parity
    RHSB_PARITY_TYPE_ODD  = 1U         ///< Odd parity
} rhsb_parity_type_t;

/** Selects whether a downstream command includes a parity bit. */
typedef enum e_rhsb_parity_enable
{
    RHSB_PARITY_ENABLE_ON  = 0U,       ///< Parity bits included (Enabled)
    RHSB_PARITY_ENABLE_OFF = 1U        ///< No parity bits (Disabled)
} rhsb_parity_enable_t;

/***********************************************************************************************************************
 * MSC Plus upstream definitions
 **********************************************************************************************************************/

/** Enables an upstream data-bit-match external interrupt source. */
typedef enum e_rhsb_upstream_ext_int
{
    RHSB_UPSTREAM_EXT_INT_DISABLED = 0U, ///< External interrupt disabled
    RHSB_UPSTREAM_EXT_INT_ENABLED  = 1U  ///< External interrupt enabled
} rhsb_upstream_ext_int_t;

/** Number of samples used to recover one upstream bit. */
typedef enum e_rhsb_upstream_sampling_time
{
    RHSB_UPSTREAM_SAMPLING_TIME_8  = 0x00U, ///< 8 samples per bit.
    RHSB_UPSTREAM_SAMPLING_TIME_10 = 0x01U, ///< 10 samples per bit.
    RHSB_UPSTREAM_SAMPLING_TIME_12 = 0x02U, ///< 12 samples per bit.
    RHSB_UPSTREAM_SAMPLING_TIME_16 = 0x03U  ///< 16 samples per bit.
} rhsb_upstream_sampling_time_t;

/** Enables detection of a missing or late upstream frame. */
typedef enum e_rhsb_upstream_timeout_enable
{
    RHSB_UPSTREAM_TIMEOUT_DISABLED = 0U, ///< Disable reception timeout function
    RHSB_UPSTREAM_TIMEOUT_ENABLED  = 1U  ///< Enable reception timeout function
} rhsb_upstream_timeout_enable_t;

/** Selects the clock edge used to sample upstream data in non-Manchester loopback. */
typedef enum e_rhsb_upstream_clock_phase
{
    RHSB_UPSTREAM_CLOCK_PHASE_RISING  = 0U, ///< Change at the rising edge of serial clock
    RHSB_UPSTREAM_CLOCK_PHASE_FALLING = 1U  ///< Change at the falling edge of serial clock
} rhsb_upstream_clock_phase_t;

/** Divider applied to the upstream protocol clock. Combines with sampling_time to set the upstream bit rate. */
typedef enum e_rhsb_upstream_clock_ratio
{
    RHSB_UPSTREAM_CLOCK_RATIO_DIV_1 = 0U, ///< Divides the upstream protocol clock by 1.
    RHSB_UPSTREAM_CLOCK_RATIO_DIV_2 = 1U, ///< Divides the upstream protocol clock by 2.
    RHSB_UPSTREAM_CLOCK_RATIO_DIV_4 = 2U, ///< Divides the upstream protocol clock by 4.
    RHSB_UPSTREAM_CLOCK_RATIO_DIV_8 = 3U  ///< Divides the upstream protocol clock by 8.
} rhsb_upstream_clock_ratio_t;

/** Inversion applied to the upstream serial input. */
typedef enum e_rhsb_upstream_serial_polarity
{
    RHSB_UPSTREAM_SERIAL_POLARITY_NON_INVERTED = 0U, ///< Non inverted
    RHSB_UPSTREAM_SERIAL_POLARITY_INVERTED     = 1U  ///< Inverted
} rhsb_upstream_serial_polarity_t;

/** Active polarity of the upstream enable line in non-Manchester mode. */
typedef enum e_rhsb_upstream_enable_polarity
{
    RHSB_UPSTREAM_ENABLE_POLARITY_ACTIVE_LOW  = 0U, ///< Active Low
    RHSB_UPSTREAM_ENABLE_POLARITY_ACTIVE_HIGH = 1U  ///< Active High
} rhsb_upstream_enable_polarity_t;

/** Decoding used for upstream data. Non-Manchester is available only in loopback. */
typedef enum e_rhsb_upstream_decoding_type
{
    RHSB_UPSTREAM_DECODING_MANCHESTER     = 0U, ///< Manchester decoding
    RHSB_UPSTREAM_DECODING_NON_MANCHESTER = 1U  ///< Non Manchester decoding (Loopback only)
} rhsb_upstream_decoding_type_t;

/** Number of stop bits expected in an upstream command. */
typedef enum e_rhsb_upstream_stop_bit
{
    RHSB_UPSTREAM_STOP_BIT_1 = 0U,     ///< 1 stop bit
    RHSB_UPSTREAM_STOP_BIT_2 = 1U,     ///< 2 stop bits
    RHSB_UPSTREAM_STOP_BIT_3 = 2U      ///< 3 stop bits
} rhsb_upstream_stop_bit_t;

/** Parity convention expected in an upstream command. */
typedef enum e_rhsb_upstream_parity_type
{
    RHSB_UPSTREAM_PARITY_TYPE_EVEN = 0U, ///< Even parity
    RHSB_UPSTREAM_PARITY_TYPE_ODD  = 1U  ///< Odd parity
} rhsb_upstream_parity_type_t;

/** Selects whether an upstream command includes a parity bit. */
typedef enum e_rhsb_upstream_parity_enable
{
    RHSB_UPSTREAM_PARITY_ENABLE_ON  = 0U, ///< Parity bits included (Enabled)
    RHSB_UPSTREAM_PARITY_ENABLE_OFF = 1U  ///< No parity bits (Disabled)
} rhsb_upstream_parity_enable_t;

/***********************************************************************************************************************
 * MSC Standard upstream definitions
 **********************************************************************************************************************/

/** Width of the data field received from an MSC Standard upstream channel. */
typedef enum e_rhsb_msc_standard_upstream_frame_type
{
    RHSB_MSC_STANDARD_UPSTREAM_FRAME_TYPE_8_BIT  = 0U, ///< Receive an 8-bit data field.
    RHSB_MSC_STANDARD_UPSTREAM_FRAME_TYPE_12_BIT = 1U  ///< Receive a 12-bit data field.
} rhsb_msc_standard_upstream_frame_type_t;

/** Number of stop bits expected from an MSC Standard upstream channel. */
typedef enum e_rhsb_msc_standard_upstream_stop_bit
{
    RHSB_MSC_STANDARD_UPSTREAM_STOP_BIT_2 = 0U, ///< Expect two stop bits.
    RHSB_MSC_STANDARD_UPSTREAM_STOP_BIT_3 = 1U  ///< Expect three stop bits.
} rhsb_msc_standard_upstream_stop_bit_t;

/** Inversion applied to an MSC Standard upstream serial input. */
typedef enum e_rhsb_msc_standard_upstream_input_polarity
{
    RHSB_MSC_STANDARD_UPSTREAM_INPUT_POLARITY_NON_INVERTED = 0U, ///< Sample the input without inversion.
    RHSB_MSC_STANDARD_UPSTREAM_INPUT_POLARITY_INVERTED     = 1U  ///< Invert the input before sampling.
} rhsb_msc_standard_upstream_input_polarity_t;

/** Parity convention expected from an MSC Standard upstream channel. */
typedef enum e_rhsb_msc_standard_upstream_parity
{
    RHSB_MSC_STANDARD_UPSTREAM_PARITY_EVEN = 0U, ///< Use even parity.
    RHSB_MSC_STANDARD_UPSTREAM_PARITY_ODD  = 1U  ///< Use odd parity.
} rhsb_msc_standard_upstream_parity_t;

/** Ratio between an MSC Standard upstream bit rate and the downstream bit rate. */
typedef enum e_rhsb_msc_standard_upstream_bit_rate
{
    RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_1      = 0U,  ///< Upstream rate is 1/1 of downstream rate.
    RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_2      = 1U,  ///< Upstream rate is 1/2 of downstream rate.
    RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_4      = 2U,  ///< Upstream rate is 1/4 of downstream rate.
    RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_8      = 3U,  ///< Upstream rate is 1/8 of downstream rate.
    RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_16     = 4U,  ///< Upstream rate is 1/16 of downstream rate.
    RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_32     = 5U,  ///< Upstream rate is 1/32 of downstream rate.
    RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_64     = 6U,  ///< Upstream rate is 1/64 of downstream rate.
    RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_128    = 7U,  ///< Upstream rate is 1/128 of downstream rate.
    RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_256    = 8U,  ///< Upstream rate is 1/256 of downstream rate.
    RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_512_9  = 9U,  ///< Hardware encoding for a 1/512 upstream rate.
    RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_512_10 = 10U, ///< Hardware encoding for a 1/512 upstream rate.
    RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_512_11 = 11U, ///< Hardware encoding for a 1/512 upstream rate.
    RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_512_12 = 12U, ///< Hardware encoding for a 1/512 upstream rate.
    RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_512_13 = 13U, ///< Hardware encoding for a 1/512 upstream rate.
    RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_512_14 = 14U, ///< Hardware encoding for a 1/512 upstream rate.
    RHSB_MSC_STANDARD_UPSTREAM_BIT_RATE_DIV_512_15 = 15U  ///< Hardware encoding for a 1/512 upstream rate.
} rhsb_msc_standard_upstream_bit_rate_t;

/***********************************************************************************************************************
 * MSC Plus configuration definitions
 **********************************************************************************************************************/

/** Selects the received upstream data bits that generate application interrupts. */
typedef struct st_rhsb_upstream_ext_int_cfg
{
    rhsb_upstream_ext_int_t ext_int0_enable;       ///< Enables the callback/IRQ source for external interrupt 0.
    rhsb_upstream_ext_int_t ext_int1_enable;       ///< Enables the callback/IRQ source for external interrupt 1.
    uint8_t                 ext_int0_bit_position; ///< Received-frame bit observed by external interrupt 0.
    uint8_t                 ext_int1_bit_position; ///< Received-frame bit observed by external interrupt 1.
} rhsb_upstream_ext_int_cfg_t;

/** Configures timing, payload size, and emergency behavior for MSC Plus downstream frames. */
typedef struct st_rhsb_downstream_cfg
{
    rhsb_downstream_mode_t     mode;               ///< Starts frames periodically or only when triggered.
    rhsb_emergency_polarity_t  emergency_polarity; ///< Active polarity of the emergency input.
    rhsb_emergency_trigger_t   emergency_mode;     ///< Detects an emergency level or transition.
    rhsb_emergency_enable_t    emergency_enable;   ///< Enables emergency-frame generation.
    rhsb_emergency_auto_stop_t emergency_stop;     ///< Stops downstream communication after an emergency.
    rhsb_clock_active_t        clock_active;       ///< Keeps the clock active or suppresses it during passive time.
    rhsb_clock_phase_t         clock_phase;        ///< Selects the serial-data transition edge.
    rhsb_downstream_bit_rate_t bit_rate;           ///< Selects the downstream clock divider.
    uint8_t command_bit_count;                     ///< Command bits in one frame; valid range: 0 to 32.
    uint8_t data_bit_count;                        ///< Data bits in one frame; valid range: 0 to 64.

    /** Encoded repeat interval; valid range: 4 to 511, representing 5 to 512 bit periods. */
    uint16_t repetition_period;

    /** Encoded passive duration; valid range: 1 to 31, representing 2 to 32 bit periods. */
    uint8_t  passive_length;
    uint32_t data_source_configuration[4]; ///< Two-bit source selection for each of 64 transmitted bits.
    uint32_t emergency_bit_enable[2];      ///< Selects data bits that participate in emergency detection.
    uint32_t emergency_data[2];            ///< Emergency payload values for the 64 transmitted data bits.
} rhsb_downstream_cfg_t;

/** Configures the physical downstream signal format for MSC Plus. */
typedef struct st_rhsb_downstream_device_cfg
{
    /** Bit periods in the non-Manchester deassertion phase; valid range: 0 to 7. */
    uint8_t                deassertion_length;
    rhsb_serial_polarity_t serial_polarity; ///< Selects normal or inverted serial output.
    rhsb_enable_polarity_t enable_polarity; ///< Selects the active level of the enable signal.

    /** Bit periods in the non-Manchester assertion phase; valid range: 0 to 7. */
    uint8_t                 assertion_length;
    rhsb_encoding_type_t    encoding_type;  ///< Selects Manchester or non-Manchester frame encoding.
    rhsb_data_bit_control_t data_control;   ///< Selects retransmission or inactive data when not updated.
} rhsb_downstream_device_cfg_t;

/** Configures the command field appended to an MSC Plus downstream frame. */
typedef struct st_rhsb_downstream_command_cfg
{
    uint8_t                 cmd_data_bit;  ///< Payload bits in one command; valid range: 8 to 32.
    rhsb_command_stop_bit_t stop_bits;     ///< Number of stop bits after the command payload.
    rhsb_parity_type_t      parity_type;   ///< Even or odd parity convention.
    rhsb_parity_enable_t    parity_enable; ///< Includes or suppresses the command parity bit.
} rhsb_downstream_command_cfg_t;

/** Configures MSC Plus upstream frame reception and bit-to-output mapping. */
typedef struct st_rhsb_upstream_cfg
{
    uint8_t number_of_cmd_bit;                     ///< Command bits in one received frame; valid range: 0 to 32.
    uint8_t number_of_data_bit;                    ///< Data bits in one received frame; valid range: 0 to 64.
    rhsb_upstream_ext_int_cfg_t    ext_int;        ///< Data-bit-match interrupt settings.
    rhsb_upstream_timeout_enable_t timeout_enable; ///< Enables upstream reception timeout detection.
    rhsb_upstream_clock_phase_t    clock_phase;    ///< Sampling edge for non-Manchester loopback only.
    rhsb_upstream_clock_ratio_t    clock_ratio;    ///< Selects the upstream clock divider.
    rhsb_upstream_sampling_time_t  sampling_time;  ///< Samples used to recover one upstream bit.

    /** Encoded passive duration; valid range: 1 to 31, representing 2 to 32 bit periods. */
    uint8_t  passive_length;
    uint32_t data_destination_cfg[2];              ///< One-bit destination selection for each of 64 received bits.
} rhsb_upstream_cfg_t;

/** Configures the physical upstream signal format for MSC Plus. */
typedef struct st_rhsb_upstream_device_cfg
{
    rhsb_upstream_serial_polarity_t serial_polarity; ///< Selects normal or inverted serial input.
    rhsb_upstream_enable_polarity_t enable_polarity; ///< Selects enable polarity in non-Manchester mode.
    rhsb_upstream_decoding_type_t   decoding_type;   ///< Selects Manchester or loopback-only non-Manchester decoding.
} rhsb_upstream_device_cfg_t;

/** Configures the command field expected in an MSC Plus upstream frame. */
typedef struct st_rhsb_upstream_command_cfg
{
    uint8_t cmd_data_bit;                        ///< Payload bits in one command; valid range: 8 to 32.
    rhsb_upstream_stop_bit_t      stop_bits;     ///< Number of stop bits expected after the command payload.
    rhsb_upstream_parity_type_t   parity_type;   ///< Even or odd parity convention.
    rhsb_upstream_parity_enable_t parity_enable; ///< Expects or suppresses a command parity bit.
} rhsb_upstream_command_cfg_t;

/** Owns the component configurations needed to open an MSC Plus instance. */
typedef struct st_rhsb_msc_plus_cfg
{
    const rhsb_downstream_cfg_t         * p_downstream_cfg;         ///< Timing, frame-size, and emergency configuration.
    const rhsb_downstream_device_cfg_t  * p_downstream_device_cfg;  ///< Downstream physical-layer configuration.
    const rhsb_downstream_command_cfg_t * p_downstream_command_cfg; ///< Downstream command-field configuration.
    const rhsb_upstream_cfg_t           * p_upstream_cfg;           ///< Upstream reception and data-routing configuration.
    const rhsb_upstream_device_cfg_t    * p_upstream_device_cfg;    ///< Upstream physical-layer configuration.
    const rhsb_upstream_command_cfg_t   * p_upstream_command_cfg;   ///< Upstream command-field configuration.
} rhsb_msc_plus_cfg_t;

/***********************************************************************************************************************
 * MSC Standard configuration definitions
 **********************************************************************************************************************/

/**
 * Configuration used to open an MSC Standard instance.
 *
 * @warning Fields that carry an encoded hardware image must use the format defined by the RH850/U2x RHSB datasheet.
 */
typedef struct st_rhsb_msc_standard_cfg
{
    /** Encoded downstream scheduling mode; valid range: 0 to 2. */
    uint8_t downstream_mode;

    /** Encoded active polarity of the emergency input; valid range: 0 to 1. */
    uint8_t emergency_polarity;

    /** Encoded edge or level emergency detection mode; valid range: 0 to 1. */
    uint8_t emergency_mode;

    /** Emergency behavior: 0 disables, 1 reports, and 3 reports then stops communication. */
    uint8_t emergency_enable;

    /** Keeps the downstream clock active during passive time when set to 1. */
    uint8_t clock_active;

    /** Encoded downstream serial-data transition edge; valid range: 0 to 1. */
    uint8_t clock_phase;

    /** Bit periods between repeated downstream frames; valid range: 1 to 512. */
    uint16_t repetition_period;

    /** Enables the documented command-frame delay; valid range: 0 to 1. */
    uint8_t command_transmission_delay;

    /** Selects the documented command insertion method; valid range: 0 to 2. */
    uint8_t command_insertion_method;

    /** Encoded downstream bit rate; valid encodings are 1, 3, 4, and 7 to 15. */
    uint8_t bit_rate;

    /** Passive bit periods following a downstream frame; valid range: 1 to 64. */
    uint8_t passive_length;

    /** Number of data elements in period 0; valid range: 1 to 4. */
    uint8_t sequence_length;

    /** Number of data elements in period 1; valid range: 1 to sequence_length. */
    uint8_t sequence_length_period1;

    /** Command bits in one downstream frame; valid range: 1 to 32. */
    uint8_t command_bit_count;

    /** Upstream bit periods before timeout; valid range: 1 to 32. */
    uint8_t upstream_timeout_period;

    /** Enables upstream reception timeout detection; valid range: 0 to 1. */
    uint8_t upstream_timeout_enable;

    /** Encoded upstream operating mode; valid range: 0 to 1. */
    uint8_t upstream_mode;

    /** Encoded method used to retain received upstream frames; valid range: 0 to 1. */
    uint8_t frame_storing_method;

    /** Selects upstream channel 0 or channel 1. */
    uint8_t active_channel_config;
    rhsb_msc_standard_upstream_frame_type_t     upstream_frame_type[2];     ///< Data-field width for channels 0/1.
    rhsb_msc_standard_upstream_stop_bit_t       upstream_stop_bits[2];      ///< Stop-bit count for channels 0/1.
    rhsb_msc_standard_upstream_input_polarity_t upstream_input_polarity[2]; ///< Input inversion for channels 0/1.
    rhsb_msc_standard_upstream_parity_t         upstream_parity[2];         ///< Parity convention for channels 0/1.
    rhsb_msc_standard_upstream_bit_rate_t       upstream_bit_rate[2];       ///< Bit-rate ratio for channels 0/1.

    /** Encoded data-element widths and source selection for the four downstream elements. */
    uint32_t data_element_config;

    /** Encoded slave-device selection and assignment used by downstream communication. */
    uint32_t slave_device_config;

    /** Encoded source assignment for transmitted data bits in elements 0 through 3. */
    uint32_t data_source_configuration[4];

    /** Encoded emergency-detection enable mask for all downstream data bits. */
    uint32_t emergency_bit_enable[2];

    /** Encoded emergency payload for all downstream data bits. */
    uint32_t emergency_data[2];

    /** Encoded downstream delay settings for the supported frame phases. */
    uint32_t delay_control0;

    /** Additional encoded downstream delay settings for the supported frame phases. */
    uint32_t delay_control2;

    /** Encoded DECC0-3 configuration for elements 0 through 3. */
    uint32_t embedded_command_config[4];

    /** DECS0-3 total sizes; must be zero when the corresponding DECC command is disabled. */
    uint8_t embedded_command_size[4];

    /** DECD0-3 embedded-command payloads loaded by R_RHSB_Start(). */
    uint32_t embedded_command_data[4];
} rhsb_msc_standard_cfg_t;

/** MSC Standard downstream fields that can be changed by R_RHSB_Reconfiguration. */
typedef struct st_rhsb_msc_standard_downstream_reconfiguration
{
    uint32_t data_element_config;      ///< New encoded data-element widths and source selection.
    uint8_t  command_bit_count;        ///< New downstream command width; valid range: 1 to 32 bits.
} rhsb_msc_standard_downstream_reconfiguration_t;

/** MSC Standard upstream fields that can be changed by R_RHSB_Reconfiguration. */
typedef struct st_rhsb_msc_standard_upstream_reconfiguration
{
    rhsb_msc_standard_upstream_frame_type_t     upstream_frame_type[2];     ///< New data-field width for ch 0/1.
    rhsb_msc_standard_upstream_stop_bit_t       upstream_stop_bits[2];      ///< New stop-bit count for ch 0/1.
    rhsb_msc_standard_upstream_input_polarity_t upstream_input_polarity[2]; ///< New input inversion for ch 0/1.
    rhsb_msc_standard_upstream_parity_t         upstream_parity[2];         ///< New parity convention for ch 0/1.
    rhsb_msc_standard_upstream_bit_rate_t       upstream_bit_rate[2];       ///< New bit-rate ratio for ch 0/1.
} rhsb_msc_standard_upstream_reconfiguration_t;

/** Payload referenced by rhsb_reconfiguration_t::p_msc_standard_reconfig for MSC Standard instances. */
typedef struct st_rhsb_msc_standard_reconfiguration
{
    rhsb_msc_standard_downstream_reconfiguration_t downstream; ///< Applied when reconfigure_downstream is true.
    rhsb_msc_standard_upstream_reconfiguration_t   upstream;   ///< Applied when reconfigure_upstream is true.
} rhsb_msc_standard_reconfiguration_t;

/** RHSB frame bit count reconfiguration settings. */
typedef struct st_rhsb_frame_bit_count
{
    uint8_t command_bit_count;         ///< Command bit count in one frame. Valid range: 0 to 32 bits.
    uint8_t data_bit_count;            ///< Data bit count in one frame. Valid range: 0 to 64 bits.
} rhsb_frame_bit_count_t;

/** RHSB dynamic reconfiguration settings. Passed to R_RHSB_Reconfiguration through the protocol-agnostic
 * rhsb_api_t::reconfiguration slot as a void const * payload. */
typedef struct st_rhsb_reconfiguration
{
    bool reconfigure_downstream;       ///< Set to true to reconfigure downstream command/data bit count.
    bool reconfigure_upstream;         ///< Set to true to reconfigure upstream command/data bit count.

    rhsb_frame_bit_count_t downstream; ///< MSC Plus only: downstream command/data bit count configuration.
    rhsb_frame_bit_count_t upstream;   ///< MSC Plus only: upstream command/data bit count configuration.

    /** MSC Standard only: pointer to an rhsb_msc_standard_reconfiguration_t. Ignored for MSC Plus. Must be
     * non-NULL when the instance protocol is MSC Standard and reconfigure_downstream or reconfigure_upstream
     * is true. */
    void const * p_msc_standard_reconfig;
} rhsb_reconfiguration_t;

/***********************************************************************************************************************
 * Extended configuration/mode definitions
 **********************************************************************************************************************/

/* PRQA S 0750 ++ # Advisory R-19.2 */
/** Holds the configuration pointer that corresponds to rhsb_extended_cfg_t::protocol_mode. */
typedef union st_rhsb_mode_cfg
{
    const void * p_cfg;                             ///< Generic access to the selected protocol configuration.
    const rhsb_msc_standard_cfg_t * p_msc_standard; ///< Use when protocol_mode is RHSB_PROTOCOL_MODE_MSC_STANDARD.
    const rhsb_msc_plus_cfg_t     * p_msc_plus;     ///< Use when protocol_mode is RHSB_PROTOCOL_MODE_MSC_PLUS.
} rhsb_mode_cfg_t;

/* PRQA S 0750 -- */

/** Selects protocol mode and enables the communication directions for one RHSB instance. */
typedef struct st_rhsb_extended_cfg
{
    rhsb_protocol_mode_t protocol_mode;     ///< Chooses the active protocol and mode_cfg member.
    bool                 enable_upstream;   ///< Enables the upstream receiver.
    bool                 enable_downstream; ///< Enables the downstream transmitter.
    rhsb_loopback_t      loopback_mode;     ///< Routes signals internally for loopback testing when enabled.
    rhsb_mode_cfg_t      mode_cfg;          ///< Supplies configuration for the selected protocol.
} rhsb_extended_cfg_t;

/***********************************************************************************************************************
 * Instance control block
 **********************************************************************************************************************/

/** Runtime state allocated by the application for one RHSB instance. Do not modify while the driver is open. */
typedef struct st_rhsb_instance_ctrl
{
    uint32_t              open;                         ///< Internal marker that records whether the driver owns this block.
    rhsb_cfg_t const    * p_cfg;                        ///< Configuration supplied when the driver was opened.
    R_RHSB0_Type        * p_rhsb_reg;                   ///< Base address of the assigned RHSB peripheral.
    rhsb_state_t          rhsb_state;                   ///< Last observed RHSB communication state.
    void const * volatile p_command_tx_buffer;          ///< Pending downstream command payloads.
    volatile uint32_t     command_tx_count;             ///< Commands already submitted from the current request.
    uint32_t              cmd_bit_length;               ///< Active command width in bits.
    volatile uint32_t     command_count;                ///< Commands requested by the current operation.
    volatile bool         upstream_command_available;   ///< Indicates that an unread upstream command is available.
    volatile uint32_t     upstream_command;             ///< Storage for the most recently received upstream command.
    volatile uint8_t      upstream_command_bit_len;     ///< Valid bit count in upstream_command.
    void const * volatile p_data_tx_buffer;             ///< Pending downstream data payloads.
    volatile uint32_t     data_tx_count;                ///< Data frames already submitted from the current request.
    volatile uint32_t     data_count;                   ///< Data frames requested by the current operation.
    volatile uint64_t     upstream_rx_data;             ///< Storage for the most recently received upstream data frame.
    volatile uint8_t      upstream_rx_data_bytes;       ///< Valid byte count in upstream_rx_data.
    uint32_t              data_rx_count;                ///< Data frames received during the current operation.
    void (* p_callback)(rhsb_callback_args_t * p_args); ///< Callback invoked for RHSB events.
    rhsb_callback_args_t * p_callback_memory;           ///< Optional storage used while issuing a callback.
    void                 * p_context;                   ///< User context passed to the callback.
    bool          started;                              ///< Indicates that communication has been started.
    volatile bool data_tx_busy;                         ///< Indicates an active downstream data write.

    /** MSC Standard batch frames finish before their start interrupt is serviced. */
    volatile bool data_tx_no_overlap;
    volatile bool command_tx_busy;                      ///< Indicates an active downstream command write.
    volatile bool upstream_rx_ready;                    ///< Indicates that an upstream data frame can be read.
    volatile bool emergency_pending;                    ///< Indicates an emergency awaiting downstream transmission.
} rhsb_instance_ctrl_t;

/* PRQA S 1536 -- */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/

/** Interface table for the RHSB driver instance. */
extern const rhsb_api_t g_rhsb_on_rhsb;

fsp_err_t R_RHSB_Open(rhsb_ctrl_t * const p_api_ctrl, rhsb_cfg_t const * const p_cfg);
fsp_err_t R_RHSB_Close(rhsb_ctrl_t * const p_ctrl);
fsp_err_t R_RHSB_Start(rhsb_ctrl_t * const p_ctrl);
fsp_err_t R_RHSB_Stop(rhsb_ctrl_t * const p_ctrl);
fsp_err_t R_RHSB_Reconfiguration(rhsb_ctrl_t * const p_ctrl, void const * const p_reconfig);
fsp_err_t R_RHSB_DownstreamWrite(rhsb_ctrl_t * const p_ctrl, void const * p_data, uint32_t const length);
fsp_err_t R_RHSB_DownstreamCommandWrite(rhsb_ctrl_t * const p_ctrl, void const * const p_command,
                                        uint32_t const length);
fsp_err_t R_RHSB_UpstreamCommandRead(rhsb_ctrl_t * const p_ctrl, void * const p_command);
fsp_err_t R_RHSB_UpstreamRead(rhsb_ctrl_t * const p_ctrl, void * const p_data);
fsp_err_t R_RHSB_CallbackSet(rhsb_ctrl_t * const          p_ctrl,
                             void (                     * p_callback)(rhsb_callback_args_t * p_args),
                             void const * const           p_context,
                             rhsb_callback_args_t * const p_callback_memory);

/*******************************************************************************************************************//**
 * @} (end addtogroup RHSB)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_RHSB_H */
