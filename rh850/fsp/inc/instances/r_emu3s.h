/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_EMU3S_H
#define R_EMU3S_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_emu3s_cfg.h"
#include "r_emu3s_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup EMU3S
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define EMU3S_MULT_1000                                (1000.0F)
#define EMU3S_DIV_1000                                 (1.0F / 1000.0F)
#define EMU3S_DIV_KHZ                                  (1000.0F)
#define EMU3S_ONE                                      (1U)
#define EMU3S_TWO                                      (2.0F)
#define EMU3S_ONEPI                                    (3.14159265359F)
#define EMU3S_TWOPI                                    (2.0F * EMU3S_ONEPI)
#define EMU3S_CLEAR_32BIT                              (0x00000000U)

#define EMU3S_INT_REG_OFFSET                           (0x04U)
#define EMU3S_ERR_REG_OFFSET                           (0x02U)
#define EMU3S_L_SHIFT_8BIT(x)    ((x) * 256.0F)                /* PRQA S 3472, 5209 EOF # Advisory D-4.9, Advisory D-4.6 */
#define EMU3S_INTERRUPT_LINE_MAX                       (7U)
#define EMU3S_ERROR_LINE_MAX                           (7U)    /* PRQA S 1534 EOF # Advisory R-2.5 */
#define EMU3S_MIN_12BIT                                (-2048) /* -2048 = 0xF800 - (Data signed integer, b15-11: sign part). */
#define EMU3S_MAX_12BIT                                (+2047) /* +2047 = 0x07FF - (Data signed integer, b15-11: sign part). */
#define EMU3S_12BIT                                    (4096.0F)
#define EMU3S_ANGLE_RAD_PER_CNT_12BIT                  (EMU3S_TWOPI / EMU3S_12BIT)
#define EMU3S_FULL_ROTATION                            (360.0F)
#define EMU3S_CLEAR_16BIT                              (0x0000)
#define EMU3S_MEM0_ADDR_LOAD                           ((uint32_t) 1U << 4U)
#define EMU3S_MEMORY_WRITE_INDEX_ADDRESS_MULTIPLIER    (3U)
#define EMU3S_HANDSHAKE_SLOT_COUNT                     (4U)
#define EMU3S_IP3_SAWTOOTH_WAVE_MODE                   (0U)
#define EMU3S_IP3_TRG_FETCH                            (1U)
#define EMU3S_BIT_15                                   (15U)
#define EMU3S_INT_ERROR_MASK                           ((uint32_t) 1U << 9U)
#define EMU3S_INT_IREC3_U_MASK                         ((uint32_t) 1U << 19U)
#define EMU3S_INT_IREC3_V_MASK                         ((uint32_t) 1U << 20U)
#define EMU3S_INT_IREC3_W_MASK                         ((uint32_t) 1U << 21U)
#define EMU3S_ERR_ZDEF_MASK                            ((uint32_t) 1U << 1U)
#define EMU3S_ERR_OVF_MASK                             ((uint32_t) 1U << 0U)
#define EMU3S_MASK_12BIT                               (0x0FFFU)
#define EMU3S_MASK_6BIT                                (0x003FU)
#define EMU3S_MASK_7BIT                                (0x007FU)
#define EMU3S_MASK_4BIT                                (0x0FU)
#define EMU3S_MASK_1BIT                                (0x01U)
#define EMU3S_BYTE1_POS                                (8U)
#define EMU3S_BYTE2_POS                                (16U)
#define EMU3S_IP3_VALID_ZONE_NUM_MIN                   (2U)
#define EMU3S_IP3_VALID_ZONE_NUM_MAX                   (96U)
#define EMU3S_IP3_PHASE_MASK(phase)    (1U << (phase))
#define EMU3S_IP3_CMP_REG_VALUE(level, cmp)              \
    ((uint16_t) ((((uint16_t) (level) & 0x01U) << 15U) | \
                 ((uint16_t) (cmp) & 0x0FFFU)))
#define EMU3S_IP3_ANY_REG_IN_BATCH_MODE(val) \
    (((val) & EMU3S_MASK_4BIT) != EMU3S_MASK_4BIT)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Design parameter structure. */
typedef struct st_emu3s_design_parameter /* PRQA S 1536, 3630 EOF # Advisory R-2.4, Advisory D-4.8 */
{
    float f_current_omega;               ///< Natural frequency [Hz] for current loop gain design.
    float f_current_zeta;                ///< Damping ratio for current loop gain design.
    float f_current_ctrl_period;         ///< Current control period [usec].
} emu3s_design_parameter_t;

/** Specifies the configuration of Motor parameters. */
typedef struct st_emu3s_motor_parameter
{
    uint16_t u2_mtr_pp;                ///< Pole pairs.
    float    f4_mtr_r;                 ///< Resistance [ohm].
    float    f4_mtr_ld;                ///< Inductance for d-axis [H].
    float    f4_mtr_lq;                ///< Inductance for q-axis [H].
    float    f4_mtr_m;                 ///< Magnet flux [Wb].
    float    f4_mtr_j;                 ///< Rotor inertia [kgm^2].
} emu3s_motor_parameter_t;

/** Specifies the configuration of Encoder parameters. */
typedef struct st_emu3s_encd_param
{
    uint16_t u2_encd_ppr;              ///< Encoder PPR number.
    uint16_t u2_encd_cpr;              ///< Encoder max value of counter.
    uint16_t u2_encd_max_cnt;          ///< Encoder software max counter value.
    float    f_encd_ratio;             ///< Ratio between the supported range of hardware and software.
} emu3s_encd_param_t;

/** Callback arguments structure. */
typedef struct st_emu3s_callback_args_ctrl
{
    void (* p_callback)(emu3s_callback_args_t * p_arg); ///< Pointer to callback.
    emu3s_callback_args_t * p_callback_memory;          ///< Pointer to pre-allocated callback argument.
    void const            * p_context;                  ///< Pointer to context to be passed into callback function.
} emu3s_callback_args_ctrl_t;

/** Channel control block. DO NOT INITIALIZE.  Initialization occurs when @ref emu3s_api_t::open is called. */
typedef struct st_emu3s_instance_ctrl
{
    R_EMU3S0_Type * p_reg;                               ///< Base address of the EMU3S register block.
    uint32_t        open;                                ///< Open status of EMU3S.

    uint8_t u1_active;                                   ///< Flag to set active/inactive the current control.
    float   f_id_ref;                                    ///< Reference d-axis current [A].
    float   f_iq_ref;                                    ///< Reference q-axis current [A].
    float   f_iu_ad;                                     ///< U phase current [A].
    float   f_iv_ad;                                     ///< V phase current [A].
    float   f_iw_ad;                                     ///< W phase current [A].
    float   f_id_ad;                                     ///< d-axis current [A].
    float   f_iq_ad;                                     ///< q-axis current [A].
    float   f_vdc_ad;                                    ///< Main line voltage [V].
    float   f_speed_rad;                                 ///< Motor rotational speed [rad/s].
    float   f_rotor_angle;                               ///< Motor rotor angle [radian] (Electrical).
    float   f_position_rad;                              ///< Rotor position [radian] (Mechanical).

    /* For Speed Control Interface (to Angle module) */
    float    f_ed;                                       ///< Estimated d-axis component of flux due to the permanent magnet.
    float    f_eq;                                       ///< Estimated q-axis component of flux due to the permanent magnet.
    float    f_phase_err;                                ///< Error of motor phase.
    uint8_t  u1_flag_crnt_offset;                        ///< Finish flag to measure current offset.
    uint16_t theta_e;                                    ///< Electrical angle value.
    int32_t  id_fb;                                      ///< d-axis current feedback.
    int32_t  iq_fb;                                      ///< q-axis current feedback.
    int32_t  id_filt_fb;                                 ///< d-axis current feedback after using IIR filter.
    int32_t  iq_filt_fb;                                 ///< d-axis current feedback after using IIR filter.
    uint32_t angle_cnt_per_rev;                          ///< Angle count per a mechanical revolution.

    /* For current offset calculation */
    uint8_t  u1_flag_offset_calc;                        ///< The flag represents that the offset measurement is finished.
    uint16_t u2_offset_calc_times;                       ///< Calculation times for current offset.
    float    f_offset_iu;                                ///< U phase current offset value [A].
    float    f_offset_iv;                                ///< V phase current offset value [A].
    float    f_offset_iw;                                ///< W phase current offset value [A].
    float    f_sum_iu_ad;                                ///< U phase current summation value to calculate offset [A].
    float    f_sum_iv_ad;                                ///< V phase current summation value to calculate offset [A].
    float    f_sum_iw_ad;                                ///< W phase current summation value to calculate offset [A].

    emu3s_pi_params_t * p_pi_params;                     ///< Current PI controller.

    /* For IIR Filter */
    emu3s_iir_params_t * p_iir_ch0_params;               ///< IIR Filter channel 0 parameters configuration.
    emu3s_iir_params_t * p_iir_ch1_params;               ///< IIR Filter channel 1 parameters configuration.
    emu3s_iir_params_t * p_iir_ch2_params;               ///< IIR Filter channel 2 parameters configuration.

    const emu3s_cfg_t * p_cfg;                           ///< Pointer to initial configurations.

    emu3s_callback_args_ctrl_t st_callback_args_ctrl[8]; ///< Pointer to callback args data control.
    emu3s_state_t              emu3s_state;              ///< State of the EMU3S module.
} emu3s_instance_ctrl_t;

/** Optional EMU3S extension data structure.*/
typedef struct st_emu3s_extended_cfg
{
    /* Sensor Input Select. */
    emu3s_adc_input_t adc_input_sel;                                                                       ///< ADC Input Selection.
    emu3s_rdc_input_t rdc_input_sel;                                                                       ///< RDC Input Selection.

    /* EMU3S Startup. */
    emu3s_write_protection_t       write_protection;                                                       ///< EMU3S Write Protection.
    emu3s_table_address_transfer_t table_address_transfer;                                                 ///< EMU3S Table Address Transfer.

    /* IP Startup Trigger Control. */
    emu3s_ip_startup_trigger_skip_en_t ip_startup_trigger_skip_en;                                         ///< Enable/Disable skipping the IP startup trigger.
    uint8_t num_skip_pwm_ip_trigger;                                                                       ///< PWM IP trigger skip number.
    uint8_t num_skip_pi_control_trigger;                                                                   ///< PI control trigger skip number.
    uint8_t num_skip_input_ip_trigger;                                                                     ///< Input IP trigger skip number.
    uint8_t num_skip_ad_startup_trigger;                                                                   ///< A/D startup trigger skip number.

    emu3s_rectangle_startup_trigger_t rectangle_ip_startup_src;                                            ///< Rectangle IP startup trigger source select.

    /* Error detection check settings. */
    emu3s_edc_control_t err_detection_check;                                                               ///< Enable/Disable EDC

    /* Function safety error notification. */
    emu3s_func_safety_notify_t edc_1bit_err;                                                               ///< EDC 1-bit error notification
    emu3s_func_safety_notify_t edc_2bit_err;                                                               ///< EDC 2-bit error notification
    emu3s_func_safety_notify_t clk_hsb_cmp_err;                                                            ///< CLK_HSB comparison error notification
    emu3s_func_safety_notify_t clk_hbus_cmp_err;                                                           ///< CLK_HBUS comparison error notification

    /* A/D Conversion Control & Angle Value Latch Control. */
    uint16_t ad_startup_src_select;                                                                        ///< A/D Conversion Start Trigger Source Select.
    uint8_t  ad_sampling_start_select;                                                                     ///< A/D Sampling Start Control.
    uint32_t mofs_counter;                                                                                 ///< Specifies the 20 bits counter for sampling start offset.
    uint32_t mtrg_counter;                                                                                 ///< Specifies the 20 bits counter for sampling interval.
    uint8_t  number_of_startup;                                                                            ///< Number of AD startup time per period.
    uint16_t ad_startup_trigger_mask;                                                                      ///< Mask for AD startup trigger.
    uint32_t angle_latch_delay_counter;                                                                    ///< Specifies the 18 bits counter for A/D conversion trigger delay.
    uint32_t ad_conversion_delay_counter;                                                                  ///< Specifies the 18 bits counter for latch angle trigger delay.
    emu3s_ad_completion_resume_select_t ad_completion_resume_select;                                       ///< Choose AD completion source.
    float f_ad_resolution;                                                                                 ///< A/D resolution.
    emu3s_ad_completion_trigger_control_t ad_completion_trigger_mask_ctrl;                                 ///< AD completion trigger skip control.
    uint16_t ad_completion_trigger_mask;                                                                   ///< Mask for AD completion skipping.
    emu3s_ad_completion_trigger_skip_t ad_completion_trigger_skip;                                         ///< Enable/Disable the A/D completion skip control.
    uint8_t adtrg0_skip_cycles;                                                                            ///< Specifies the number of cycles during which the ADTRG0 triggers are skipped.
    uint8_t adtrg1_skip_cycles;                                                                            ///< Specifies the number of cycles during which the ADTRG1 triggers are skipped.
    emu3s_adtrg0_trigger_source_use_t    adtrg0_trigger_source_use;                                        ///< ADTRG0 trigger source select.
    emu3s_ad_completion_trigger_output_t ad_completion_trigger_output;                                     ///< A/D completion trigger output.
    emu3s_ad_data0_input_t               ad_data0_input;                                                   ///< Phase U current input value for Input IP.
    emu3s_ad_data1_input_t               ad_data1_input;                                                   ///< Phase V current input value for Input IP.
    emu3s_ad_data2_input_t               ad_data2_input;                                                   ///< Phase W current input value for Input IP.

    /* ABZ Encoder counter. */
    emu3s_abz_signal_select_t abz_signal;                                                                  ///< ABZ signal select for ABZ Encoder counter.

    /* Resolver Angle Measure Timer. */
    emu3s_resolver_timer_interval_cfg_t resolver_measure_timer_interval_setting;                           ///< Resolver Angle Measure Timer Interval Setting.

    /* Angle Generation IP. */
    emu3s_angle_info_select_t angle_ip_src_select;                                                         ///< Angle information select.
    int16_t input_mech_angle_offset;                                                                       ///< Offset for mechanical angle in angle generation IP.
    uint8_t resolver_pole_pairs;                                                                           ///< Pole pairs of resolver angle minus 1.

    /* IIR Filter. */
    emu3s_input_ip_iir_filter_select_t input_ip_iir_filter_select;                                         ///< Specifies the Input IP IIR filter select.

    emu3s_iir_filter_ch0_currents_startup_trigger_select_t iir_filter_ch0_currents_startup_trigger_select; ///< Startup trigger on completion of IIR filter channel 0.
    emu3s_iir_filter_ch0_currents_data_select_t            iir_filter_ch0_currents_data_select;            ///< Specifies the IIR filter data for channel 0.
    emu3s_iir_filter_ch1_currents_startup_trigger_select_t iir_filter_ch1_currents_startup_trigger_select; ///< Startup trigger on completion of IIR filter channel 1.
    emu3s_iir_filter_ch1_currents_data_select_t            iir_filter_ch1_currents_data_select;            ///< Specifies the IIR filter data for channel 1.

    emu3s_iir_filter_ad_startup_trigger_select_t iir_filter_ad0_startup_trigger_select;                    ///< Startup on completion of an INPUT IP startup trigger (from A/D conversion channel 0).
    emu3s_iir_filter_ad_data_select_t            iir_filter_ad0_data_select;                               ///< Specifies the IIR filter data for A/D channel 0.
    emu3s_iir_filter_ad_startup_trigger_select_t iir_filter_ad1_startup_trigger_select;                    ///< Startup on completion of an INPUT IP startup trigger (from A/D conversion channel 1).
    emu3s_iir_filter_ad_data_select_t            iir_filter_ad1_data_select;                               ///< Specifies the IIR filter data for A/D channel 1.
    emu3s_iir_filter_ad_startup_trigger_select_t iir_filter_ad2_startup_trigger_select;                    ///< Startup on completion of an INPUT IP startup trigger (from A/D conversion channel 2).
    emu3s_iir_filter_ad_data_select_t            iir_filter_ad2_data_select;                               ///< Specifies the IIR filter data for A/D channel 2.

    emu3s_iir_params_t * p_iir_ch0_params;                                                                 ///< IIR Filter channel 0 parameters configuration.
    emu3s_iir_params_t * p_iir_ch1_params;                                                                 ///< IIR Filter channel 1 parameters configuration.
    emu3s_iir_params_t * p_iir_ch2_params;                                                                 ///< IIR Filter channel 2 parameters configuration.

    /* Input IP. */
    emu3s_input_ip_startup_trigger_t        input_ip_startup_trigger_select;                               ///< Input IP startup trigger source select.
    emu3s_ad_conversion_completion_timing_t ad_conversion_completion_event;                                ///< A/D conversion completion timing select.
    emu3s_phase_measure_select_t            phase_measure_select;                                          ///< Choose current phases to measure.
    emu3s_extended_phase_measure_select_t   extended_phase_measure_select;                                 ///< Choose extended option for current phases to measure.
    emu3s_input_ip_elec_angle_input_t       input_ip_elec_angle_input;                                     ///< Electrical angle input selection for Input IP.
    emu3s_input_ip_startup_trigger_timing_t input_ip_startup_trigger_timing_select;                        ///< Input IP startup trigger event timing select.
    uint16_t                 input_ip_angle_response_delay;                                                ///< Offset delay value for angle value in angle generation IP.
    int16_t                  current_u_offset;                                                             ///< U phase current offset in AD count.
    int16_t                  current_v_offset;                                                             ///< V phase current offset in AD count.
    int16_t                  current_w_offset;                                                             ///< W phase current offset in AD count.
    float                    current_conversion_gain;                                                      ///< 3-phase Current Conversion Coefficient.
    emu3s_kirchhoff_select_t kirchhoff_law_enable;                                                         ///< Kirchhoff's current law violation detection select.

    /* PI Control IP. */
    emu3s_pi_control_ip_startup_trigger_t pi_control_ip_startup_trigger;                                   ///< PI Control IP startup trigger source select.
    emu3s_pi_control_ip_buffer_en_t       pi_control_ip_internal_buffer_en;                                ///< PI control IP internal input buffer function setting.
    emu3s_input_current_value_t           pi_control_ip_d_axis_input;                                      ///< PI Control IP d-axis input current value select.
    emu3s_input_current_value_t           pi_control_ip_q_axis_input;                                      ///< PI Control IP q-axis input current value select.
    emu3s_integral_value_t                id_src_select;                                                   ///< d-axis integral value source select.
    emu3s_integral_value_t                iq_src_select;                                                   ///< q-axis integral value source select.
    int32_t                id_sw_input;                                                                    ///< Value of EMU3nSUMID in case of SW Input.
    int32_t                iq_sw_input;                                                                    ///< Value of EMU3nSUMIQ in case of SW Input.
    emu3s_pi_gain_select_t pi_gains_select;                                                                ///< PI Gain Controller value select.

    emu3s_pi_params_t * p_pi_params;                                                                       ///< PI parameters configuration.

    /* PWM IP. */
    emu3s_pwm_ip_startup_trigger_t    pwm_ip_startup_trigger;                                              ///< PWM IP startup trigger source select.
    emu3s_pwm_ip_internal_buffer_en_t pwm_ip_internal_buffer_en;                                           ///< PWM IP internal input buffer function set.
    uint32_t carrier_cycle_count;                                                                          ///< The carrier cycle value for use in producing the PWM value.
    emu3s_decoupling_control_select_t                decoupling_control_select;                            ///< Decoupling control option select.
    emu3s_pwm_ip_angle_velocity_input_t              pwm_ip_angle_velocity_input;                          ///< PWM IP angle velocity input select for decoupling control.
    emu3s_decoupling_voltage_dq_axis_current_input_t decoupling_voltage_dq_axis_current_input;             ///< dq-axis voltage input select for decoupling control.
    uint32_t elec_angle_vel_gain;                                                                          ///< Gain value for angle velocity use in decoupling control.
    uint32_t vd_axis_max;                                                                                  ///< The maximum d-axis voltage value for the results of decoupling control.
    uint32_t vq_axis_max;                                                                                  ///< The maximum q-axis voltage value for the results of decoupling control.
    int32_t  d_axis_correction_voltage;                                                                    ///< The correction value for the d-axis voltage. No use decoupling control.
    int32_t  q_axis_correction_voltage;                                                                    ///< The correction value for the q-axis voltage. No use decoupling control.
    emu3s_pwm_ip_elec_angle_select_t pwm_ip_elec_angle_select;                                             ///< Electrical angle input for PWM IP select source.
    int16_t  pwm_ip_elec_angle_offset;                                                                     ///< Electrical angle offset in PWM IP.
    uint32_t pwm_ip_angle_gain;                                                                            ///< The coefficient of the multiplication to be executed for the electrical angle (EMU3nGTHT).

    emu3s_dq_axis_voltage_input_select_t dq_axis_voltage_input;                                            ///< dq-axis voltage input source select for PWM IP.
    uint32_t three_phases_vol_scale;                                                                       ///< The coefficient for use in inverse Clark-Park conversion.
    emu3s_pwm_modulation_mode_select_t pwm_modulation_mode;                                                ///< PWM modulation mode.
    int16_t  vbus_input;                                                                                   ///< Vbus input value.
    uint32_t duty_voltage_scale;                                                                           ///< The coefficient value to be applied to the scaling adjustment processing of the 3-phase voltage.
    int16_t  u_phase_duty_offset;                                                                          ///< Offset value in carrier count unit for U phase comparision value.
    int16_t  v_phase_duty_offset;                                                                          ///< Offset value in carrier count unit for V phase comparision value.
    int16_t  w_phase_duty_offset;                                                                          ///< Offset value in carrier count unit for W phase comparision value.

    int32_t                                duty_upper_lim;                                                 ///< Upper limit of the duty cycle.
    int32_t                                duty_lower_lim;                                                 ///< Lower limit of the duty cycle.
    emu3s_pwm_ref_select_t                 pwm_ref_value_select;                                           ///< PWM arithmetic ref value.
    emu3s_pwm_directive_val_select_t       pwm_directive_value_select;                                     ///< Directive value operation type.
    uint32_t                               pwm_ip_pos_align2;                                              ///< Multiplication coefficient for use in producing the PWM value.
    emu3s_pwm_deadtime_compensation_t      pwm_deadtime_compensation_en;                                   ///< Deadtime compensation set.
    uint32_t                               pwm_deadtime_count;                                             ///< Deadtime for use in producing the PWM value.
    uint32_t                               deadtime_current_threshold;                                     ///< Current threshold for deadtime compensation.
    int32_t                                deadtime_add_pos;                                               ///< Addend value into phase compare value when positive current.
    int32_t                                deadtime_add_neg;                                               ///< Addend value into phase compare value when negative current.
    uint32_t                               pwm_count_upper_lim;                                            ///< Upper limit for PWM compare value.
    uint32_t                               pwm_count_lower_lim;                                            ///< Lower limit for PWM compare value.
    emu3s_pwm_compare_value_select_t       pwm_compare_val_select;                                         ///< Compare value to TSG3 from PWM IP.
    emu3s_pwm_compare_value_shift_select_t pwm_compare_value_shift;                                        ///< Final PWM compare value shift option.

    /* Rectangle IP and Batch Rectangle IP. */
    emu3s_rectangle_control_mode_t       rect_wave_output;                                                 ///< Rectangle wave output mode
    emu3s_rectangle_rotation_direction_t rect_rotation_dir;                                                ///< Rotation direction
    emu3s_rectangle_switch_source_t      rect_switch_source;                                               ///< Switch instruction select
    emu3s_rectangle_compare0_source_t    rect_cmp0_source;                                                 ///< Angle comparison 0 value source select
    emu3s_rectangle_batch_select_t       rect_batch_select;                                                ///< Batch rectangle select

    /* Independent Rectangle IP3. */
    emu3s_ip3_compare_mode_t               ip3_comp_mode;                                                  ///< Compare value set mode
    emu3s_ip3_zone_transition_inv_detect_t ip3_inv_zone_transition_detect;                                 ///< Zone transition detection (inverse rotation)
    emu3s_ip3_transfer_mode_t              ip3_ad_conv_int_transfer_mode;                                  ///< A/D conversion interrupt register transfer mode
    emu3s_ip3_transfer_mode_t              ip3_int_transfer_mode;                                          ///< Interrupt register transfer mode
    emu3s_ip3_transfer_mode_t              ip3_offset_reg_transfer_mode;                                   ///< Offset register transfer mode
    emu3s_ip3_transfer_mode_t              ip3_comp_val_transfer_mode;                                     ///< Compare setting value transfer mode
    emu3s_ip3_phase_t ip3_int_phase_select;                                                                ///< Interrupt output phase selection in 3-phase common mode

    /* Verification Buffers. */
    emu3s_buffering_type_t buffering_type;                                                                 ///< Buffering type for verification buffers.
    uint16_t               buffering_timing;                                                               ///< Buffering timing event.

    /* Memory Write Interface. */
    emu3s_memory_write_trigger_t      memory_write_trigger;                                                ///< Trigger source for memory write.
    emu3s_memory_write_angle_select_t memory_write_angle_select;                                           ///< Angle to write into RAM.
    uint32_t memory_write_base_address;                                                                    ///< Base address for memory write (Sampling area 1).
    uint16_t memory_write_offset_address;                                                                  ///< Offset address for memory write (Sampling area 2).
    uint16_t memory_write_number_of_times_write;                                                           ///< Number of times the sampled data are written to memory.

    /* Motor Configuration. */
    emu3s_motor_parameter_t  * p_motor_parameter;                                                          ///< Motor parameters.
    emu3s_design_parameter_t * p_design_parameter;                                                         ///< PI control designed parameters.

    /* Encoder Configuration. */
    emu3s_encd_param_t * p_encd_params;                                                                    ///< Encoder sensor specific parameters.

    /* Interrupt source select. */
    uint32_t int_src_sel_0;                                                                                ///< EMU3n Interrupt Source Select 0 Register.
    uint32_t int_src_sel_1;                                                                                ///< EMU3n Interrupt Source Select 1 Register.
    uint32_t int_src_sel_2;                                                                                ///< EMU3n Interrupt Source Select 2 Register.
    uint32_t int_src_sel_3;                                                                                ///< EMU3n Interrupt Source Select 3 Register.
    uint32_t int_src_sel_4;                                                                                ///< EMU3n Interrupt Source Select 4 Register.
    uint32_t int_src_sel_5;                                                                                ///< EMU3n Interrupt Source Select 5 Register.
    uint32_t int_src_sel_6;                                                                                ///< EMU3n Interrupt Source Select 6 Register.
    uint32_t int_src_sel_7;                                                                                ///< EMU3n Interrupt Source Select 7 Register.

    /* Error interrupt source select. */
    uint32_t err_int_src_sel_0;                                                                            ///< EMU3n Error Interrupt Source Select 0 Register.
    uint32_t err_int_src_sel_1;                                                                            ///< EMU3n Error Interrupt Source Select 1 Register.
    uint32_t err_int_src_sel_2;                                                                            ///< EMU3n Error Interrupt Source Select 2 Register.
    uint32_t err_int_src_sel_3;                                                                            ///< EMU3n Error Interrupt Source Select 3 Register.
    uint32_t err_int_src_sel_4;                                                                            ///< EMU3n Error Interrupt Source Select 4 Register.
    uint32_t err_int_src_sel_5;                                                                            ///< EMU3n Error Interrupt Source Select 5 Register.
    uint32_t err_int_src_sel_6;                                                                            ///< EMU3n Error Interrupt Source Select 6 Register.
    uint32_t err_int_src_sel_7;                                                                            ///< EMU3n Error Interrupt Source Select 7 Register.

    /* Interlinked operation select. */
    emu3s_sw_startup_select_t    idle_startup_mode[3];                                                     ///< Select startup mode for Input, PI control, PWM IP.
    emu3s_specify_block_enable_t idle_block_enable[3];                                                     ///< Select enable block for Input, PI control, PWM IP.
    emu3s_ip_idle_block_t        idle_ip_block;                                                            ///< Select block ip for Input, PI control, PWM IP.

    emu3s_block_transition_t input_ip_transition_mode[4];                                                  ///< Select transition mode for hardware block in Input IP.
    emu3s_block_transition_t pi_control_ip_transition_mode[2];                                             ///< Select transition mode for hardware block in PI Control IP.
    emu3s_block_transition_t pwm_ip_transition_mode[11];                                                   ///< Select transition mode for hardware block in PWM IP.
} emu3s_extended_cfg_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */

extern const emu3s_api_t g_emu3s_on_emu3s;

/** @endcond */

fsp_err_t R_EMU3S_Open(emu3s_ctrl_t * const p_ctrl, emu3s_cfg_t const * const p_cfg);
fsp_err_t R_EMU3S_Close(emu3s_ctrl_t * const p_ctrl);
fsp_err_t R_EMU3S_Start(emu3s_ctrl_t * const p_ctrl);
fsp_err_t R_EMU3S_Stop(emu3s_ctrl_t * const p_ctrl);
fsp_err_t R_EMU3S_CallbackSet(emu3s_ctrl_t * const          p_ctrl,
                              emu3s_hw_core_interrupt_src_t interrupt_line,
                              void (                      * p_callback)(emu3s_callback_args_t * p_arg),
                              void const * const            p_context,
                              emu3s_callback_args_t * const p_callback_memory);

fsp_err_t R_EMU3S_StatusGet(emu3s_ctrl_t * const p_ctrl, emu3s_status_t * const p_status);
fsp_err_t R_EMU3S_ErrStatusGet(emu3s_ctrl_t * const p_ctrl, emu3s_err_status_t * const p_status);
fsp_err_t R_EMU3S_InfoGet(emu3s_ctrl_t * const p_ctrl, emu3s_info_t * const p_info);
fsp_err_t R_EMU3S_IpSkipStatusGet(emu3s_ctrl_t * const p_ctrl, emu3s_ip_skip_status_t * p_status);

fsp_err_t R_EMU3S_DisableInterrupt(emu3s_ctrl_t * const          p_ctrl,
                                   emu3s_hw_core_interrupt_src_t interrupt_line,
                                   emu3s_interrupt_event_t       source);
fsp_err_t R_EMU3S_EnableInterrupt(emu3s_ctrl_t * const          p_ctrl,
                                  emu3s_hw_core_interrupt_src_t interrupt_line,
                                  emu3s_interrupt_event_t       source);
fsp_err_t R_EMU3S_DisableErrDetection(emu3s_ctrl_t * const      p_ctrl,
                                      emu3s_hw_core_error_src_t error_line,
                                      emu3s_error_event_t       source);
fsp_err_t R_EMU3S_EnableErrDetection(emu3s_ctrl_t * const      p_ctrl,
                                     emu3s_hw_core_error_src_t error_line,
                                     emu3s_error_event_t       source);
fsp_err_t R_EMU3S_InputSelectionSet(emu3s_ctrl_t * const p_ctrl,
                                    emu3s_adc_input_t    adc_input,
                                    emu3s_rdc_input_t    rdc_input);
fsp_err_t R_EMU3S_InputCurrentGet(emu3s_ctrl_t * const p_ctrl, emu3s_current_get_t * const p_current);
fsp_err_t R_EMU3S_InputCurrentOffsetSet(emu3s_ctrl_t * const p_ctrl,
                                        int16_t              s2_offset_iu,
                                        int16_t              s2_offset_iv,
                                        int16_t              s2_offset_iw);
fsp_err_t R_EMU3S_InputCurrentConvGainSet(emu3s_ctrl_t * const p_ctrl, float f_curr_gain);
fsp_err_t R_EMU3S_InputAngleDataSelect(emu3s_ctrl_t * const p_ctrl, emu3s_input_ip_elec_angle_input_t mode);
fsp_err_t R_EMU3S_InputSoftwareAngleSet(emu3s_ctrl_t * const p_ctrl, float f_angle);
fsp_err_t R_EMU3S_InputElecAngleOffsetSet(emu3s_ctrl_t * const p_ctrl, uint16_t angle_offset);

fsp_err_t R_EMU3S_AngGenRslvSoftwareAngleSet(emu3s_ctrl_t * const p_ctrl, uint16_t angle);
fsp_err_t R_EMU3S_AngGenDataSelect(emu3s_ctrl_t * const p_ctrl, emu3s_angle_info_select_t src);
fsp_err_t R_EMU3S_AngGenRslvAngleOffsetSet(emu3s_ctrl_t * const p_ctrl, int16_t offset);
fsp_err_t R_EMU3S_AngGenDataGet(emu3s_ctrl_t * const p_ctrl, emu3s_angle_gen_data_get_t * p_angle);
fsp_err_t R_EMU3S_AngleCmp0Set(emu3s_ctrl_t * const p_ctrl, uint16_t cmp0_val);
fsp_err_t R_EMU3S_AngleCmp0CorrSet(emu3s_ctrl_t * const p_ctrl, uint8_t cmp0_corr_val);

fsp_err_t R_EMU3S_PiCurrentRefSet(emu3s_ctrl_t * const p_ctrl, float const id_cmd, float const iq_cmd);
fsp_err_t R_EMU3S_PiVdVqModeSet(emu3s_ctrl_t * const   p_ctrl,
                                emu3s_integral_value_t vd_mode,
                                emu3s_integral_value_t vq_mode);
fsp_err_t R_EMU3S_PiSoftwareVdVqSet(emu3s_ctrl_t * const p_ctrl, float vd_val, float vq_val);
fsp_err_t R_EMU3S_PiUpdateGainsAndLimits(emu3s_ctrl_t * const p_ctrl, emu3s_pi_params_t * const p_pi_param);

fsp_err_t R_EMU3S_PwmSoftwareAngularSpeedSet(emu3s_ctrl_t * const p_ctrl, float speed_reference_rad);
fsp_err_t R_EMU3S_PwmAngularSpeedGet(emu3s_ctrl_t * const p_ctrl, float * p_speed_rad);
fsp_err_t R_EMU3S_PwmSoftwareDutyCycleSet(emu3s_ctrl_t * const p_ctrl, float f_duty_u, float f_duty_v, float f_duty_w);
fsp_err_t R_EMU3S_PwmOutputModeSet(emu3s_ctrl_t * const p_ctrl, emu3s_pwm_compare_value_select_t mode);
fsp_err_t R_EMU3S_PwmSoftwareDataTransfer(emu3s_ctrl_t * const p_ctrl);
fsp_err_t R_EMU3S_PwmDecouplingModeSet(emu3s_ctrl_t * const p_ctrl, emu3s_decoupling_control_select_t mode);
fsp_err_t R_EMU3S_PwmElecAngleSelect(emu3s_ctrl_t * const p_ctrl, emu3s_pwm_ip_elec_angle_select_t mode);
fsp_err_t R_EMU3S_PwmSoftwareElecAngleSet(emu3s_ctrl_t * const p_ctrl, uint16_t angle);
fsp_err_t R_EMU3S_IdleBlockStartupSet(emu3s_ctrl_t * const         p_ctrl,
                                      emu3s_ip_idle_state_select_t ip,
                                      emu3s_sw_startup_select_t    startup_mode,
                                      emu3s_specify_block_enable_t block_enable,
                                      emu3s_ip_idle_block_t        ip_block);
fsp_err_t R_EMU3S_WaitBlockStartupSet(emu3s_ctrl_t * const         p_ctrl,
                                      emu3s_ip_wait_state_select_t ip,
                                      emu3s_ip_wait_block_t        ip_block);
fsp_err_t R_EMU3S_BlockTransitionSet(emu3s_ctrl_t * const        p_ctrl,
                                     emu3s_ip_trans_select_t     ip,
                                     emu3s_ip_block_transition_t ip_block,
                                     emu3s_block_transition_t    transition_mode);
fsp_err_t R_EMU3S_BlockOperationStatusGet(emu3s_ctrl_t * const p_ctrl, emu3s_operation_status_t * const p_status);
fsp_err_t R_EMU3S_IirResetDelayValues(emu3s_ctrl_t * const p_ctrl);
fsp_err_t R_EMU3S_IirOutputGet(emu3s_ctrl_t * const p_ctrl, emu3s_iir_data_get_t * const p_data_out);
fsp_err_t R_EMU3S_IirSoftwareStart(emu3s_ctrl_t * const                       p_ctrl,
                                   emu3s_iir_filter_channel_t                 startup_channel,
                                   emu3s_iir_filter_software_startup_option_t startup_option);
fsp_err_t R_EMU3S_IirCoeffReload(emu3s_ctrl_t * const             p_ctrl,
                                 emu3s_iir_filter_channel_t       reload_channel,
                                 emu3s_iir_filter_reload_option_t reload_option);
fsp_err_t R_EMU3S_IirSoftwareDataSet(emu3s_ctrl_t * const       p_ctrl,
                                     emu3s_iir_filter_channel_t input_channel,
                                     int32_t                    input_value);
fsp_err_t R_EMU3S_IirUpdateCoeffValue(emu3s_ctrl_t * const       p_ctrl,
                                      emu3s_iir_filter_channel_t input_channel,
                                      emu3s_iir_params_t * const p_iir_param);
fsp_err_t R_EMU3S_RslvTimerStartCounter(emu3s_ctrl_t * const p_ctrl);
fsp_err_t R_EMU3S_RslvTimerStopCounter(emu3s_ctrl_t * const p_ctrl);
fsp_err_t R_EMU3S_RslvTimerResetCounter(emu3s_ctrl_t * const p_ctrl);
fsp_err_t R_EMU3S_RslvTimerStatusGet(emu3s_ctrl_t * const p_ctrl, emu3s_rslv_status_t * p_status);
fsp_err_t R_EMU3S_RslvTimerSoftwareCaptureTrigger(emu3s_ctrl_t * const p_ctrl);
fsp_err_t R_EMU3S_RslvTimerChangeIntervalSetting(emu3s_ctrl_t * const                p_ctrl,
                                                 emu3s_resolver_timer_interval_cfg_t capture_interval_setting);
fsp_err_t R_EMU3S_VerifBufStatusGet(emu3s_ctrl_t * const p_ctrl, emu3s_buffering_status_t * p_state);
fsp_err_t R_EMU3S_VerifBufTypeConfig(emu3s_ctrl_t * const p_ctrl, emu3s_buffering_type_t buffering_type);
fsp_err_t R_EMU3S_VerifBufTimingSelect(emu3s_ctrl_t * const           p_ctrl,
                                       emu3s_buffering_timing_event_t timing_event,
                                       emu3s_buffering_option_t       buffering_option);
fsp_err_t R_EMU3S_VerifBufSoftwareEnable(emu3s_ctrl_t * const p_ctrl);
fsp_err_t R_EMU3S_VerifBufDataGet(emu3s_ctrl_t * const p_ctrl, emu3s_buffered_data_t * p_buffered_data);
fsp_err_t R_EMU3S_MemWriteEnable(emu3s_ctrl_t * const p_ctrl);
fsp_err_t R_EMU3S_MemWriteDisable(emu3s_ctrl_t * const p_ctrl);
fsp_err_t R_EMU3S_MemWriteStatusGet(emu3s_ctrl_t * const p_ctrl, emu3s_memory_write_status_t * p_status);
fsp_err_t R_EMU3S_MemWriteDataGet(emu3s_ctrl_t * const        p_ctrl,
                                  emu3s_memory_write_area_t   write_area,
                                  uint16_t                    mem_sample_index,
                                  emu3s_memory_write_data_t * p_written_data);

fsp_err_t R_EMU3S_RectCtrlSet(emu3s_ctrl_t * const p_ctrl, emu3s_rectangle_control_t rect_ctrl);
fsp_err_t R_EMU3S_RectSwPatternSet(emu3s_ctrl_t * const p_ctrl, emu3s_rect_pattern_t pattern);
fsp_err_t R_EMU3S_RectPatternSet(emu3s_ctrl_t * const p_ctrl, emu3s_rect_pattern_table_t pattern_table);
fsp_err_t R_EMU3S_RectSwSwitchInstrSet(emu3s_ctrl_t * const p_ctrl, emu3s_switch_instrucion_t sw_instr);
fsp_err_t R_EMU3S_RectCmp0CorrSet(emu3s_ctrl_t * const p_ctrl, int16_t cmp0_corr_val);
fsp_err_t R_EMU3S_RectOutputModeSet(emu3s_ctrl_t * const p_ctrl, emu3s_rectangle_control_mode_t mode);

fsp_err_t R_EMU3S_Ip3Start(emu3s_ctrl_t * const p_ctrl);
fsp_err_t R_EMU3S_Ip3Stop(emu3s_ctrl_t * const p_ctrl);
fsp_err_t R_EMU3S_Ip3InvTransDetectDisable(emu3s_ctrl_t * const p_ctrl);
fsp_err_t R_EMU3S_Ip3DirectionSet(emu3s_ctrl_t * const p_ctrl, emu3s_ip3_direction_t direction);
fsp_err_t R_EMU3S_Ip3InterruptSet(emu3s_ctrl_t * const         p_ctrl,
                                  emu3s_ip3_phase_t            phase,
                                  emu3s_ip3_zone_cfg_t const * p_zone);
fsp_err_t R_EMU3S_Ip3ADConvTriggerSet(emu3s_ctrl_t * const         p_ctrl,
                                      emu3s_ip3_phase_t            phase,
                                      emu3s_ip3_zone_cfg_t const * p_zone);
fsp_err_t R_EMU3S_Ip3OffsetSet(emu3s_ctrl_t * const p_ctrl, emu3s_ip3_offset_cfg_t const * p_offset);
fsp_err_t R_EMU3S_Ip3CompareValueSet(emu3s_ctrl_t * const          p_ctrl,
                                     emu3s_ip3_phase_t             phase,
                                     emu3s_ip3_cmp_table_t const * p_table);
fsp_err_t R_EMU3S_Ip3CompareValueGet(emu3s_ctrl_t * const    p_ctrl,
                                     emu3s_ip3_phase_t       phase,
                                     emu3s_ip3_cmp_table_t * p_table);
fsp_err_t R_EMU3S_Ip3ValidZoneSet(emu3s_ctrl_t * const p_ctrl, emu3s_ip3_valid_zone_t const * p_zone);
fsp_err_t R_EMU3S_Ip3ReflectTrigger(emu3s_ctrl_t * const p_ctrl);

fsp_err_t R_EMU3S_HandshakeDataSet(emu3s_ctrl_t * const   p_ctrl,
                                   emu3s_handshake_set_t  set_id,
                                   emu3s_handshake_slot_t slot_id,
                                   uint16_t               data);
fsp_err_t R_EMU3S_HandshakeTrigger(emu3s_ctrl_t * const           p_ctrl,
                                   emu3s_handshake_set_t          set_id,
                                   emu3s_handshake_trigger_type_t trigger_type);
fsp_err_t R_EMU3S_HandshakeDataGet(emu3s_ctrl_t * const   p_ctrl,
                                   emu3s_handshake_set_t  set_id,
                                   emu3s_handshake_slot_t slot_id,
                                   uint16_t             * p_data);

fsp_err_t R_EMU3S_SoftwareStart(emu3s_ctrl_t * const p_ctrl, emu3s_software_startup_t ip_start);

/*******************************************************************************************************************//**
 * @} (end defgroup EMU3S)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_EMU3S_H */
