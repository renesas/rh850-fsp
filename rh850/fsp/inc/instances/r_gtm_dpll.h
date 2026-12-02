/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_DPLL
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef R_GTM_DPLL_H
#define R_GTM_DPLL_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_gtm_dpll_cfg.h"
#include "r_timer_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define GTM_NDPLL                          (1U)  /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_NOAC                           (32U) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_DPLL_INTR_NUMBER               (28U)
#define GTM_DPLL_REGION_NUMBER             (6U)

/* DPLL_CTRL_1 bit masks */
#define DPLL_CTRL_1_SMC_Pos                (27U)
#define DPLL_CTRL_1_SGE1_Pos               (5U)
#define DPLL_CTRL_1_SGE2_Pos               (8U)
#define DPLL_CTRL_1_COA_Pos                (3U) /* PRQA S 1534 # Advisory R-2.5 */
#define DPLL_CTRL_1_TS0_HRT_Pos            (26U)
#define DPLL_CTRL_1_TS0_HRS_Pos            (25U)
#define DPLL_CTRL_1_DLM1_Pos               (6U) /* PRQA S 1534 # Advisory R-2.5 */

#define DPLL_CTRL_1_SMC_Msk                (1UL << DPLL_CTRL_1_SMC_Pos)
#define DPLL_CTRL_1_SGE1_Msk               (1UL << DPLL_CTRL_1_SGE1_Pos)
#define DPLL_CTRL_1_SGE2_Msk               (1UL << DPLL_CTRL_1_SGE2_Pos)
#define DPLL_CTRL_1_COA_Msk                (1UL << DPLL_CTRL_1_COA_Pos)  /* PRQA S 1534 # Advisory R-2.5 */
#define DPLL_CTRL_1_TS0_HRT_Msk            (1UL << DPLL_CTRL_1_TS0_HRT_Pos)
#define DPLL_CTRL_1_TS0_HRS_Msk            (1UL << DPLL_CTRL_1_TS0_HRS_Pos)
#define DPLL_CTRL_1_DLM1_Msk               (1UL << DPLL_CTRL_1_DLM1_Pos) /* PRQA S 1534 # Advisory R-2.5 */

/* DPLL_CTRL_12 */
#define DPLL_CTRL_12_SUBINC_MUX_SEL_Pos    (0U)
#define DPLL_CTRL_12_SUBINC_MUX_SEL_Msk    (1UL << DPLL_CTRL_12_SUBINC_MUX_SEL_Pos)

#define DPLL_TRIG_MLT_Msk                  (0x3FFUL)

/* ADD_IN limits per spec section 21.9.3.3 [1] */
#define GTM_DPLL_SUBPULSE_ADD_IN_MAX       (0x00800000UL) /* PRQA S 1534 # Advisory R-2.5 */
#define GTM_DPLL_SUBPULSE_ADD_IN_MASK      (0x00FFFFFFUL)

#define GTM_DPLL_SUBPULSE_OPEN             (0x44504C4CUL) /* PRQA S 1534 # Advisory R-2.5 */

#define GTM_DPLL_ISR_MAX_ENTRIES           (1U)           // up to 1 instances.
#define GTM_DPLL_RAM_INIT_TIMEOUT          (1000U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** GTM DPLL enable/disable */
typedef enum e_gtm_dpll_param                            /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DPLL_DISABLE = 0,                                ///< GTM DPLL disable
    GTM_DPLL_ENABLE  = 1,                                ///< GTM DPLL enable
} gtm_dpll_param_t;

/** GTM DPLL interrupt setting */
typedef enum e_gtm_dpll_intr_type                        /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DPLL_INTR_LEVEL_MODE        = 0,                 ///< Interrupt mode level
    GTM_DPLL_INTR_PULSE_MODE        = 1,                 ///< Interrupt mode pulse
    GTM_DPLL_INTR_PULSE_NOTIFY_MODE = 2,                 ///< Interrupt mode pulse notify
    GTM_DPLL_INTR_SINGLE_PULSE_MODE = 3,                 ///< Interrupt mode single pulse
} gtm_dpll_intr_type_t;

/** GTM DPLL interrupt source enumeration - maps to DPLL_IRQ_NOTIFY bits [1] */
typedef enum e_gtm_dpll_intr_src                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DPLL_PDI_INTR  = 0,                              ///< DPLL disable interrupt
    GTM_DPLL_PEI_INTR  = 1,                              ///< DPLL enable interrupt
    GTM_DPLL_TINI_INTR = 2,                              ///< TRIGGER minimum hold time violation (ALWAYS BLOCK A) [1]
    GTM_DPLL_TAXI_INTR = 3,                              ///< TRIGGER maximum hold time violation (ALWAYS BLOCK A) [1]
    GTM_DPLL_SISI_INTR = 4,                              ///< STATE inactive slope interrupt (ALWAYS BLOCK A) [1]
    GTM_DPLL_TISI_INTR = 5,                              ///< TRIGGER inactive slope interrupt (ALWAYS BLOCK A) [1]
    GTM_DPLL_MSI_INTR  = 6,                              ///< Missing STATE interrupt (Step 21) [1]
    GTM_DPLL_MTI_INTR  = 7,                              ///< Missing TRIGGER interrupt (Step 1) [1]
    GTM_DPLL_SASI_INTR = 8,                              ///< STATE active slope interrupt (Step 21) [1]
    GTM_DPLL_TASI_INTR = 9,                              ///< TRIGGER active slope interrupt (Step 1) [1]
    GTM_DPLL_PWI_INTR  = 10,                             ///< Plausibility window violation (Step 1) [1]
    GTM_DPLL_W2I_INTR  = 11,                             ///< RAM region 2 write access interrupt
    GTM_DPLL_W1I_INTR  = 12,                             ///< RAM region 1b/1c write access interrupt
    GTM_DPLL_GL1I_INTR = 13,                             ///< Get lock SUB_INC1 (Step 1/17) [1]
    GTM_DPLL_LL1I_INTR = 14,                             ///< Loss of lock SUB_INC1 [1]
    GTM_DPLL_EI_INTR   = 15,                             ///< Error interrupt [1]
    GTM_DPLL_GL2I_INTR = 16,                             ///< Get lock SUB_INC2 (Step 21/37) [1]
    GTM_DPLL_LL2I_INTR = 17,                             ///< Loss of lock SUB_INC2 [1]
    GTM_DPLL_TE0I_INTR = 18,                             ///< TRIGGER event interrupt 0 (profile IRQ) [1]
    GTM_DPLL_TE1I_INTR = 19,                             ///< TRIGGER event interrupt 1
    GTM_DPLL_TE2I_INTR = 20,                             ///< TRIGGER event interrupt 2
    GTM_DPLL_TE3I_INTR = 21,                             ///< TRIGGER event interrupt 3
    GTM_DPLL_TE4I_INTR = 22,                             ///< TRIGGER event interrupt 4
    GTM_DPLL_CDTI_INTR = 23,                             ///< TRIGGER duration calculated (Step 3) [1]
    GTM_DPLL_CDSI_INTR = 24,                             ///< STATE duration calculated (Step 23) [1]
    GTM_DPLL_TORI_INTR = 25,                             ///< TRIGGER out of range [1]
    GTM_DPLL_SORI_INTR = 26,                             ///< STATE out of range [1]
    GTM_DPLL_DCGI_INTR = 27,                             ///< Direction change interrupt (ALWAYS BLOCK B) [1]
    GTM_DPLL_INTR_NONE                                   ///< No interrupt
} gtm_dpll_intr_src_t;

/** GTM DPLL RAM regions */
typedef enum e_gtm_dpll_ram_region                       /* PRQA S 1536 # Advisory R-2.4 */
{
    DPLL_RAM_REGION_2A  = 0,                             ///< RAM region 2a (TRIGGER - timestamp with gaps)
    DPLL_RAM_REGION_2B  = 1,                             ///< RAM region 2b (TRIGGER - duration)
    DPLL_RAM_REGION_2D  = 2,                             ///< RAM region 2d (TRIGGER - timestamp with gaps)
    DPLL_RAM_REGION_1C1 = 3,                             ///< RAM region 1c1 (STATE - timestamp with gaps)
    DPLL_RAM_REGION_1C2 = 4,                             ///< RAM region 1c2 (STATE - duration)
    DPLL_RAM_REGION_1C4 = 5,                             ///< RAM region 1c4 (STATE - timestamp with gaps)
} gtm_dpll_ram_region_t;

/** GTM DPLL RAM2 offset size - controls DPLL_OSW.OSS [1] */
typedef enum e_gtm_dpll_ram2_offset                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DPLL_RAM2_OFFSET_128  = 0,                       ///< 128 entries per section (1.5KB total)
    GTM_DPLL_RAM2_OFFSET_256  = 1,                       ///< 256 entries per section (3KB total)
    GTM_DPLL_RAM2_OFFSET_512  = 2,                       ///< 512 entries per section (6KB total)
    GTM_DPLL_RAM2_OFFSET_1024 = 3,                       ///< 1024 entries per section (12KB total)
} gtm_dpll_ram2_offset_t;                                /* PRQA S 1535 # Advisory R-2.3 */

/** GTM DPLL Trigger/State slope mode - maps to TSL/SSL bits in DPLL_CTRL_1 [1] */
typedef enum e_gtm_dpll_slope_mode                       /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DPLL_NO_SLOPE           = 0,                     ///< No slope used
    GTM_DPLL_SLOPE_LOW          = 1,                     ///< Low-high slope (rising edge)
    GTM_DPLL_SLOPE_HIGH         = 2,                     ///< High-low slope (falling edge) - used in AN011 [4]
    GTM_DPLL_SLOPE_HIGH_AND_LOW = 3,                     ///< Both slopes
} gtm_dpll_slope_mode_t;                                 /* PRQA S 1535 # Advisory R-2.3 */

/** GTM DPLL Trigger plausibility type - maps to DPLL_CTRL_1.PIT [1] */
typedef enum e_gtm_dpll_plausibility_type                /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DPLL_POSITION_RELATED_PLAUSIBILITY = 0,          ///< Position related (SUB_INC1 pulses)
    GTM_DPLL_TIME_RELATED_PLAUSIBILITY     = 1,          ///< Time related (DT_T_ACT * PVT / 1024)
} gtm_dpll_plausibility_type_t;                          /* PRQA S 1535 # Advisory R-2.3 */

/** Input event type for SW trigger and pointer setting */
typedef enum e_dpll_input_event                          /* PRQA S 1536 # Advisory R-2.4 */
{
    DPLL_INPUT_EVENT_TRIGGER = 0,                        ///< TRIGGER stream (APT_2C, TRIG_EVENT)
    DPLL_INPUT_EVENT_STATE   = 1,                        ///< STATE stream (APS_1C3, STATE_EVENT)
    DPLL_INPUT_EVENT_DUAL    = 2,                        ///< Both streams simultaneously
} dpll_input_event_t;

/** GTM DPLL sub-pulse generation operating modes */
typedef enum e_gtm_dpll_subpulse_mode                    /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DPLL_SUBPULSE_MODE_SMC0_NORMAL    = 0,           ///< SMC=0, RMO=0: TRIGGER->SUB_INC1 [4]
    GTM_DPLL_SUBPULSE_MODE_SMC0_EMERGENCY = 1,           ///< SMC=0, RMO=1: STATE->SUB_INC1 [4]
    GTM_DPLL_SUBPULSE_MODE_SMC1_DUAL      = 2,           ///< SMC=1, RMO=1: dual generators [5]
} gtm_dpll_subpulse_mode_t;

/** GTM DPLL ADD_IN source - maps to DPLL_CTRL_1.DLM1/DLM2 [1] */
typedef enum e_gtm_dpll_subpulse_add_in_source           /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DPLL_SUBPULSE_ADD_IN_SOURCE_CALCULATED = 0,      ///< DLM1/2=0: DPLL calculates ADD_IN (Step 10/30) [1]
    GTM_DPLL_SUBPULSE_ADD_IN_SOURCE_CPU_LOADED = 1,      ///< DLM1/2=1: CPU provides ADD_IN_LD1/2 [1]
} gtm_dpll_subpulse_add_in_source_t;

/** GTM DPLL correction pulse strategy - maps to DPLL_CTRL_1.COA [1] */
typedef enum e_gtm_dpll_subpulse_correction_strategy     /* PRQA S 1536 # Advisory R-2.4 */
{
    GTM_DPLL_SUBPULSE_CORRECTION_STRATEGY_ASAP  = 0,     ///< COA=0: Missing pulses sent immediately at CMU_CLK0 [4]
    GTM_DPLL_SUBPULSE_CORRECTION_STRATEGY_DEFER = 1,     ///< COA=1: Distribute missing pulses over next increment [4]
} gtm_dpll_subpulse_correction_strategy_t;

/** SMC=0 Normal mode (TRIGGER->SUB_INC1) configuration - per AN011 [4] */
typedef struct st_gtm_dpll_subpulse_smc0_normal_cfg      /* PRQA S 1536 # Advisory R-2.4 */
{
    bool ts0_hrt;                                        ///< DPLL_CTRL_1.TS0_HRT: 8x timestamp resolution
    gtm_dpll_subpulse_add_in_source_t add_in_source_ch1; ///< DPLL_CTRL_1.DLM1
    uint32_t mlt;                                        ///< DPLL_CTRL_0.MLT: MLT+1 = SUB_INC1 pulses per TRIGGER [4]
    uint32_t mpval1;                                     ///< DPLL_MPVAL1: pulse correction value (PCM1=1 only)
    uint32_t inc_cnt1_init;                              ///< DPLL_INC_CNT1: initial counter value
    bool     amt_enable;                                 ///< DPLL_CTRL_0.AMT: use PD_store for pulse correction
    bool     pcm1_enable;                                ///< DPLL_CTRL_1.PCM1: use MPVAL1 once
    uint32_t add_in_ld1;                                 ///< DPLL_ADD_IN_LD1: CPU-loaded value (DLM1=1 only)
} gtm_dpll_subpulse_smc0_normal_cfg_t;

/** SMC=0 Emergency mode (STATE->SUB_INC1) configuration - per AN011 [4] */
typedef struct st_gtm_dpll_subpulse_smc0_emergency_cfg   /* PRQA S 1536 # Advisory R-2.4 */
{
    bool ts0_hrs;                                        ///< DPLL_CTRL_1.TS0_HRS
    gtm_dpll_subpulse_add_in_source_t add_in_source_ch1; ///< DPLL_CTRL_1.DLM1
    uint32_t mls1;                                       ///< DPLL_MLS1: = (MLT+1)*(TNU+1)/(SNU+1) [4]
    uint32_t mpval1;                                     ///< DPLL_MPVAL1: pulse correction value
    uint32_t inc_cnt1_init;                              ///< DPLL_INC_CNT1: initial counter value
    bool     ams_enable;                                 ///< DPLL_CTRL_0.AMS: use PD_S_store
    bool     pcm1_enable;                                ///< DPLL_CTRL_1.PCM1
    uint32_t add_in_ld1;                                 ///< DPLL_ADD_IN_LD1
} gtm_dpll_subpulse_smc0_emergency_cfg_t;

/** SMC=1 Dual mode (TRIGGER->SUB_INC1, STATE->SUB_INC2) configuration - per AN013 [5] */
typedef struct st_gtm_dpll_subpulse_smc1_dual_cfg        /* PRQA S 1536 # Advisory R-2.4 */
{
    bool ts0_hrt;                                        ///< DPLL_CTRL_1.TS0_HRT
    bool ts0_hrs;                                        ///< DPLL_CTRL_1.TS0_HRS
    gtm_dpll_subpulse_add_in_source_t add_in_source_ch1; ///< DLM1 for SUB_INC1
    gtm_dpll_subpulse_add_in_source_t add_in_source_ch2; ///< DLM2 for SUB_INC2
    uint32_t mls1;                                       ///< DPLL_MLS1: SUB_INC1 pulses per TRIGGER nominal increment [5]
    uint32_t mls2;                                       ///< DPLL_MLS2: SUB_INC2 pulses per STATE nominal increment [5]
    uint32_t mpval1;                                     ///< DPLL_MPVAL1
    uint32_t mpval2;                                     ///< DPLL_MPVAL2
    uint32_t inc_cnt1_init;                              ///< DPLL_INC_CNT1 initial value
    uint32_t inc_cnt2_init;                              ///< DPLL_INC_CNT2 initial value
    bool     amt_enable;                                 ///< DPLL_CTRL_0.AMT
    bool     ams_enable;                                 ///< DPLL_CTRL_0.AMS
    bool     pcm1_enable;                                ///< DPLL_CTRL_1.PCM1
    bool     pcm2_enable;                                ///< DPLL_CTRL_1.PCM2
    uint32_t add_in_ld1;                                 ///< DPLL_ADD_IN_LD1
    uint32_t add_in_ld2;                                 ///< DPLL_ADD_IN_LD2
} gtm_dpll_subpulse_smc1_dual_cfg_t;

/** Sub-pulse common configuration */
typedef struct st_gtm_dpll_subpulse_cfg                  /* PRQA S 1536 # Advisory R-2.4 */
{
    gtm_dpll_subpulse_mode_t                mode;
    gtm_dpll_subpulse_correction_strategy_t correction_strategy;
    gtm_dpll_subpulse_smc0_normal_cfg_t     gtm_dpll_subpulse_smc0_normal_cfg;
    gtm_dpll_subpulse_smc0_emergency_cfg_t  gtm_dpll_subpulse_smc0_emergency_cfg;
    gtm_dpll_subpulse_smc1_dual_cfg_t       gtm_dpll_subpulse_smc1_dual_cfg;
    bool automatic_end_mode;                                         ///< DMO=0: Automatic End Mode [4]
    bool mux_subinc2_to_subinc1;                                     ///< DPLL_CTRL_12.SUBINC_MUX_SEL [1]
} gtm_dpll_subpulse_cfg_t;

/** DPLL status - readable by user via R_GTM_DPLL_ModuleStatusGet */
typedef struct st_gtm_dpll_status                                    /* PRQA S 1536, 3630 # Advisory R-2.4, Advisory D-4.8 */
{
    bool ram_init_status;                                            ///< true = RAM init complete (DPLL_RAM_INI = 0) [4]
    bool smc;                                                        ///< DPLL_CTRL_1.SMC current value
    bool gen1_enabled;                                               ///< DPLL_CTRL_1.SGE1 current value
    bool gen2_enabled;                                               ///< DPLL_CTRL_1.SGE2 current value
    bool ftd;                                                        ///< DPLL_STATUS.FTD: first TRIGGER detected (Step 1) [1]
    bool fsd;                                                        ///< DPLL_STATUS.FSD: first STATE detected (Step 21) [1]
    bool err;                                                        ///< DPLL_STATUS.ERR: error flag [1]
    bool rct;                                                        ///< DPLL_STATUS.RCT: resolution conflict TRIGGER [1]
    bool rcs;                                                        ///< DPLL_STATUS.RCS: resolution conflict STATE [1]
    bool lock1;                                                      ///< DPLL_STATUS.LOCK1: SUB_INC1 locked (Step 1/17) [1]
    bool lock2;                                                      ///< DPLL_STATUS.LOCK2: SUB_INC2 locked (Step 21/37) [1]
    bool bwd1;                                                       ///< DPLL_STATUS.BWD1: backward direction SUB_INC1 [1]
    bool bwd2;                                                       ///< DPLL_STATUS.BWD2: backward direction SUB_INC2 [1]
    bool syt;                                                        ///< DPLL_STATUS.SYT: TRIGGER synchronized (APT_2C written) [1]
    bool sys;                                                        ///< DPLL_STATUS.SYS: STATE synchronized (APS_1C3 written) [1]
} gtm_dpll_status_t;

/** DPLL info - ADD_IN values and counters */
typedef struct st_gtm_dpll_info                                      /* PRQA S 1536, 3630 # Advisory R-2.4, Advisory D-4.8 */
{
    uint32_t gtm_dpll_past_values[GTM_DPLL_REGION_NUMBER];           ///< Past values per RAM region
    uint32_t gtm_dpll_sub_inc1_add_in;                               ///< ADD_IN_CAL1 or ADD_IN_LD1 (Step 10) [1]
    uint32_t gtm_dpll_sub_inc2_add_in;                               ///< ADD_IN_CAL2 or ADD_IN_LD2 (Step 30) [1]
    uint32_t gtm_dpll_inc_cnt1;                                      ///< DPLL_INC_CNT1: remaining SUB_INC1 pulses [1]
    uint32_t gtm_dpll_inc_cnt2;                                      ///< DPLL_INC_CNT2: remaining SUB_INC2 pulses [1]
} gtm_dpll_info_t;

/** Extended DPLL configuration structure */
typedef struct st_gtm_dpll_extended_cfg                              /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t                 gtm_dpll_unit;
    gtm_dpll_intr_type_t    gtm_dpll_intr_type;                      ///< Interrupt type GTM DPLL
    gtm_dpll_subpulse_cfg_t gtm_dpll_subpulse_cfg;                   ///< DPLL subpulse mode configure
    gtm_dpll_param_t        gtm_dpll_intf_en[GTM_DPLL_INTR_NUMBER];  ///< GTM DPLL interrupt enable
    gtm_dpll_param_t        gtm_dpll_eintf_en[GTM_DPLL_INTR_NUMBER]; ///< GTM DPLL error interrupt enable
} gtm_dpll_extended_cfg_t;

/** Channel control block */
typedef struct st_gtm_dpll_instance_ctrl                             /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t               open;                                     ///< Whether or not channel is open
    const timer_cfg_t    * p_cfg;                                    ///< Pointer to initial configurations
    R_GTM0_1_Type        * p_gtm0_1_reg;                             ///< Base register for this channel
    R_GTM0_Type          * p_gtm0_reg;                               ///< Base register for this channel
    R_GTM0_DPLL_Type     * p_dpll_reg;                               ///< Base register for this channel
    R_GTM0_DPLL_RR2_Type * p_dpll_rr2;                               ///< Base register for this channel
    R_GTM0_TBU_Type      * p_tbu_reg;                                ///< Base register for this channel
    R_GTM0_CCM_Type      * p_ccm0_reg;                               ///< Base register for this channel
    uint32_t               period;                                   ///< Current timer period (counts)
    void (* p_callback)(timer_callback_args_t * p_arg);              ///< Pointer to callback
    timer_callback_args_t * p_callback_memory;                       ///< Pointer to pre-allocated callback argument
    void const            * p_context;                               ///< Pointer to context to be passed into callback function
} gtm_dpll_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/
extern void * gp_gtm_dpll_isr_context[GTM_DPLL_ISR_MAX_ENTRIES];

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const timer_api_t g_timer_on_gtm_dpll;

/** @endcond */

/***********************************************************************************************************************
 * Public API - User Control APIs (kept)
 **********************************************************************************************************************/
fsp_err_t R_GTM_DPLL_Open(timer_ctrl_t * const p_ctrl, timer_cfg_t const * const p_cfg);
fsp_err_t R_GTM_DPLL_Close(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_DPLL_Start(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_DPLL_Stop(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_DPLL_Enable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_DPLL_Disable(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_DPLL_Reset(timer_ctrl_t * const p_ctrl);
fsp_err_t R_GTM_DPLL_ModuleInfoGet(timer_ctrl_t * const p_ctrl, gtm_dpll_info_t * const p_info);
fsp_err_t R_GTM_DPLL_ModuleStatusGet(timer_ctrl_t * const p_ctrl, gtm_dpll_status_t * const p_status);
fsp_err_t R_GTM_DPLL_SetPointer(timer_ctrl_t * const p_ctrl, dpll_input_event_t input_event, uint32_t pointer_val);
fsp_err_t R_GTM_DPLL_SetSwInputEvent(timer_ctrl_t * const p_ctrl, dpll_input_event_t input_event, bool active);
fsp_err_t R_GTM_DPLL_Clear(timer_ctrl_t * const p_ctrl, gtm_dpll_intr_src_t intr_source);
fsp_err_t R_GTM_DPLL_GeneratePseudoIntr(timer_ctrl_t * const p_ctrl, gtm_dpll_intr_src_t intr_source);
fsp_err_t R_GTM_DPLL_CallbackSet(timer_ctrl_t * const          p_ctrl,
                                 void (                      * p_callback)(timer_callback_args_t * const p_args),
                                 void * const                  p_context,
                                 timer_callback_args_t * const p_callback_memory);

/* Unsupported (return FSP_ERR_UNSUPPORTED) */
fsp_err_t R_GTM_DPLL_PeriodSet(timer_ctrl_t * const p_ctrl, uint32_t const period_counts);
fsp_err_t R_GTM_DPLL_DutyCycleSet(timer_ctrl_t * const p_ctrl, uint32_t const duty_cycle_counts, uint32_t const pin);
fsp_err_t R_GTM_DPLL_InfoGet(timer_ctrl_t * const p_ctrl, timer_info_t * const p_info);
fsp_err_t R_GTM_DPLL_StatusGet(timer_ctrl_t * const p_ctrl, timer_status_t * const p_status);
fsp_err_t R_GTM_DPLL_CompareMatchSet(timer_ctrl_t * const        p_ctrl,
                                     uint32_t const              compare_match_value,
                                     timer_compare_match_t const match_channel);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file */
FSP_FOOTER

#endif                                 /* R_GTM_DPLL_H */

/*******************************************************************************************************************//**
 * @} (end addtogroup GTM_DPLL)
 **********************************************************************************************************************/
