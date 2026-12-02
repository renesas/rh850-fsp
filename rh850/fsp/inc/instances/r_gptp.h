/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # Advisory D-1.1 */

/*******************************************************************************************************************//**
 * @addtogroup GPTP
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */
#ifndef R_GPTP_H
#define R_GPTP_H

#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_gptp_cfg.h"
#include "r_gptp_api.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define GPTP_SW_FIFO_MAX_SIZE              (255U)
#define GPTP_ETNF_FIFO_COMPARE_MAX_UNIT    (4U)
#define GPTP_ETND_COMPARE_UNIT             (2U)
#define GPTP_ETND_COMPARE_FIFO_DEPTH       (8U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** GPTP timer state. */
typedef enum e_gptp_state                                           /* PRQA S 1536 # Advisory R-2.4 */
{
    GPTP_STATE_STOPPED  = 0,                                        ///< Timer is stopped
    GPTP_STATE_COUNTING = 1                                         ///< Timer is running
} gptp_state_t;

/** Ethernet register used for gPTP timer configuration. */
typedef enum e_gptp_eth_reg                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GPTP_ETH_REG_TSN    = 0,                                        ///< ETH TSN
    GPTP_ETH_REG_T1S    = 1,                                        ///< ETH T1S
    GPTP_ETH_REG_AVB    = 2,                                        ///< ETH AVB
    GPTP_ETH_REG_TSNSWA = 3,                                        ///< ETH TSNSWA
} gptp_eth_reg_t;

/** GPTP extension configures the buffer descriptor for GPTP. */
typedef struct st_gptp_extended_cfg                                 /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t        channel;                                         ///< Device channel number.
    gptp_eth_reg_t eth_reg;                                         ///< Ethernet register used.
    uint32_t       max_transit_time;                                ///< Maximum transit time
    uint32_t       avtp_time_match_isr;                             ///< Management related IRQ number interrupt priority
} gptp_extended_cfg_t;

/** Interface for ETNDn gPTP Timer A (GPTMA) Registers. */
typedef struct st_gptp_reg_tsn                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    volatile uint8_t        * p_reg_tme;                            ///< Pointer to GPTMAn.TME registers.
    volatile uint8_t        * p_reg_tmd;                            ///< Pointer to GPTMAn.TMD registers.
    const volatile uint32_t * p_reg_gct00;                          ///< Pointer to GPTMAn.GCT00 registers.
    const volatile uint32_t * p_reg_gct01;                          ///< Pointer to GPTMAn.GCT01 registers.
    const volatile uint16_t * p_reg_gct02;                          ///< Pointer to GPTMAn.GCT02 registers.
    const volatile uint32_t * p_reg_gct10;                          ///< Pointer to GPTMAn.GCT10 registers.
    const volatile uint32_t * p_reg_gct11;                          ///< Pointer to GPTMAn.GCT11 registers.
    const volatile uint16_t * p_reg_gct12;                          ///< Pointer to GPTMAn.GCT12 registers.
    volatile uint32_t       * p_reg_gtov00;                         ///< Pointer to GPTMAn.GTOV00 registers.
    volatile uint32_t       * p_reg_gtov01;                         ///< Pointer to GPTMAn.GTOV01 registers.
    volatile uint16_t       * p_reg_gtov02;                         ///< Pointer to GPTMAn.GTOV02 registers.
    volatile uint32_t       * p_reg_gtov10;                         ///< Pointer to GPTMAn.GTOV10 registers.
    volatile uint32_t       * p_reg_gtov11;                         ///< Pointer to GPTMAn.GTOV11 registers.
    volatile uint16_t       * p_reg_gtov12;                         ///< Pointer to GPTMAn.GTOV12 registers.
    volatile uint32_t       * p_reg_gtiv0;                          ///< Pointer to GPTMAn.GTIV0 registers.
    volatile uint32_t       * p_reg_gtiv1;                          ///< Pointer to GPTMAn.GTIV1 registers.
    volatile uint8_t        * p_reg_gie;                            ///< Pointer to GPTMAn.GIE registers.
    volatile uint8_t        * p_reg_gis;                            ///< Pointer to GPTMAn.GIS registers.
    volatile uint8_t        * p_reg_gid;                            ///< Pointer to GPTMAn.GID registers.
    volatile uint8_t        * p_reg_gtm[GPTP_ETND_COMPARE_UNIT];    ///< Pointer to GPTMAn.GTM registers.
    volatile uint8_t        * p_reg_tcm[GPTP_ETND_COMPARE_UNIT];    ///< Pointer to GPTMAn.TCM registers.
    const volatile uint8_t  * p_reg_tffcec[GPTP_ETND_COMPARE_UNIT]; ///< Pointer to GPTMAn.TFFCEC registers.
    volatile uint32_t       * p_reg_tcst[GPTP_ETND_COMPARE_UNIT];   ///< Pointer to GPTMAn.TCST registers.
    volatile uint32_t       * p_reg_tcd[GPTP_ETND_COMPARE_UNIT];    ///< Pointer to GPTMAn.TCD registers.
    const volatile uint32_t * p_reg_tpv[GPTP_ETND_COMPARE_UNIT];    ///< Pointer to GPTMAn.TPV registers.
} gptp_reg_tsn_t;

/** Interface for ETNFn gPTP Registers. */
typedef struct st_gptp_reg_t1s                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    volatile uint32_t       * p_reg_ccc;                            ///< Pointer to ETNFn peripheral registers.
    volatile uint32_t       * p_reg_gccr;                           ///< Pointer to ETNFn peripheral registers.
    volatile uint32_t       * p_reg_gti;                            ///< Pointer to ETNFn peripheral registers.
    volatile uint32_t       * p_reg_gct0;                           ///< Pointer to ETNFn peripheral registers.
    volatile uint32_t       * p_reg_gct1;                           ///< Pointer to ETNFn peripheral registers.
    volatile uint32_t       * p_reg_gct2;                           ///< Pointer to ETNFn peripheral registers.
    volatile uint32_t       * p_reg_gto0;                           ///< Pointer to ETNFn peripheral registers.
    volatile uint32_t       * p_reg_gto1;                           ///< Pointer to ETNFn peripheral registers.
    volatile uint32_t       * p_reg_gto2;                           ///< Pointer to ETNFn peripheral registers.
    volatile uint32_t       * p_reg_gmtt;                           ///< Pointer to ETNFn peripheral registers.
    volatile uint32_t       * p_reg_gptc;                           ///< Pointer to ETNFn peripheral registers.
    volatile uint32_t       * p_reg_gic;                            ///< Pointer to ETNFn peripheral registers.
    volatile uint32_t       * p_reg_gis;                            ///< Pointer to ETNFn peripheral registers.
    const volatile uint32_t * p_reg_gsr;                            ///< Pointer to ETNFn peripheral registers.
    volatile uint32_t       * p_reg_gptf[4];                        ///< Pointer to ETNFn peripheral registers.
} gptp_reg_t1s_t;

/** Interface for ETNBn gPTP Registers. */
typedef struct st_gptp_reg_avb                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    volatile uint32_t * p_reg_ccc;                                  ///< Pointer to ETNBn peripheral registers.
    volatile uint32_t * p_reg_gccr;                                 ///< Pointer to ETNBn peripheral registers.
    volatile uint32_t * p_reg_gti;                                  ///< Pointer to ETNBn peripheral registers.
    volatile uint32_t * p_reg_gct0;                                 ///< Pointer to ETNBn peripheral registers.
    volatile uint32_t * p_reg_gct1;                                 ///< Pointer to ETNBn peripheral registers.
    volatile uint32_t * p_reg_gct2;                                 ///< Pointer to ETNBn peripheral registers.
    volatile uint32_t * p_reg_gto0;                                 ///< Pointer to ETNBn peripheral registers.
    volatile uint32_t * p_reg_gto1;                                 ///< Pointer to ETNBn peripheral registers.
    volatile uint32_t * p_reg_gto2;                                 ///< Pointer to ETNBn peripheral registers.
} gptp_reg_avb_t;

/** Interface for ETNEn gPTP Registers. */
typedef struct st_gptp_reg_tsnswa                                   /* PRQA S 1536 # Advisory R-2.4 */
{
    volatile uint32_t       * p_reg_ptptmec;                        ///< Pointer to ETNEn peripheral registers.
    volatile uint32_t       * p_reg_ptptmdc;                        ///< Pointer to ETNEn peripheral registers.
    const volatile uint32_t * p_reg_ptpgptptm00;                    ///< Pointer to ETNEn peripheral registers.
    const volatile uint32_t * p_reg_ptpgptptm01;                    ///< Pointer to ETNEn peripheral registers.
    const volatile uint32_t * p_reg_ptpgptptm10;                    ///< Pointer to ETNEn peripheral registers.
    const volatile uint32_t * p_reg_ptpgptptm11;                    ///< Pointer to ETNEn peripheral registers.
    const volatile uint32_t * p_reg_ptpgptptm20;                    ///< Pointer to ETNEn peripheral registers.
    const volatile uint32_t * p_reg_ptpgptptm21;                    ///< Pointer to ETNEn peripheral registers.
    volatile uint32_t       * p_reg_ptptivc0;                       ///< Pointer to ETNEn peripheral registers.
    volatile uint32_t       * p_reg_ptptivc1;                       ///< Pointer to ETNEn peripheral registers.
    volatile uint32_t       * p_reg_ptptovc00;                      ///< Pointer to ETNEn peripheral registers.
    volatile uint32_t       * p_reg_ptptovc10;                      ///< Pointer to ETNEn peripheral registers.
    volatile uint32_t       * p_reg_ptptovc20;                      ///< Pointer to ETNEn peripheral registers.
    volatile uint32_t       * p_reg_ptptovc01;                      ///< Pointer to ETNEn peripheral registers.
    volatile uint32_t       * p_reg_ptptovc11;                      ///< Pointer to ETNEn peripheral registers.
    volatile uint32_t       * p_reg_ptptovc21;                      ///< Pointer to ETNEn peripheral registers.
} gptp_reg_tsnswa_t;

/* GPTP compare mode */
typedef enum e_gptp_compare_mode                                    /* PRQA S 1536 # Advisory R-2.4 */
{
    GPTP_COMPARE_MODE_SINGLE_SHOT = 0,                              ///< Single shot compare mode
    GPTP_COMPARE_MODE_PERIODIC    = 1                               ///< Periodic compare mode
} gptp_compare_mode_t;

/* GPTP phase relation */
typedef enum e_gptp_phase_relation                                  /* PRQA S 1536 # Advisory R-2.4 */
{
    GPTP_PHASE_RELATION_DISABLE = 0,
    GPTP_PHASE_RELATION_ENABLE  = 1,
} gptp_phase_relation_t;

/** GPTP timer compare match isr . */
typedef enum e_gptp_cmp_match_isr                                         /* PRQA S 1536 # Advisory R-2.4 */
{
    GPTP_CMP_MATCH_ISR_DISABLE = 0,                                       ///< Disable compare match isr
    GPTP_CMP_MATCH_ISR_ENABLE  = 1,                                       ///< Enable compare match isr
} gptp_cmp_match_isr_t;

/** GPTP GPTMA comparator source */
typedef enum e_gptp_comparator_source                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    GPTP_COMPARATOR_SOURCE_AVTP_TIMER = 0,                                ///< Source AVTP
    GPTP_COMPARATOR_SOURCE_GPTP_TIMER = 1,                                ///< Source GPTP
} gptp_comparator_source_t;

/** GPTP GPTMA comparator timer */
typedef enum e_gptp_comparator_timer                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    GPTP_COMPARATOR_TIMER_0 = 0,                                          ///< Comparator timer unit 0
    GPTP_COMPARATOR_TIMER_1 = 1,                                          ///< Comparator timer unit 1
} gptp_comparator_timer_t;

/** GPTP extension configures the buffer descriptor for GPTP. */
typedef struct st_gptp_comparator_cfg                                     /* PRQA S 1536 # Advisory R-2.4 */
{
    gptp_comparator_source_t comparator_source;                           ///< Comparator source .
    gptp_comparator_timer_t  comparator_timer;                            ///< Comparator timer.
    gptp_compare_mode_t      timer_compare_mode;                          ///< Timer compare mode.
    uint32_t                 timer_compare_start_time;                    ///< Start time in periodic compare
    uint32_t                 compare_value[GPTP_ETND_COMPARE_FIFO_DEPTH]; ///< For the timer compare data list: if periodic compare mode is used, compare_value[0] defines the periodic compare time.
    uint8_t              num_entries;                                     ///< Number of compare values to load
    gptp_cmp_match_isr_t enable_cmp_match_isr;                            ///< Comapare match interrupt
} gptp_comparator_cfg_t;

/** AVTP Software FIFO */
typedef struct st_gptp_sw_fifo                                            /* PRQA S 1536 # Advisory R-2.4 */
{
    uint8_t  head;
    uint8_t  tail;
    uint8_t  count;
    uint32_t list_compare_value[GPTP_SW_FIFO_MAX_SIZE];
} gptp_sw_fifo_t;

/** Select presentation time match interrupt unit */
typedef enum e_gptp_presentation_time_match_unit                          /* PRQA S 1536 # Advisory R-2.4 */
{
    GPTP_PRESENTATION_TIME_MATCH_UNIT_0 = (1U << 2),                      ///< Presentation time match interrupt unit 0
    GPTP_PRESENTATION_TIME_MATCH_UNIT_1 = (1U << 3),                      ///< Presentation time match interrupt unit 1
    GPTP_PRESENTATION_TIME_MATCH_UNIT_2 = (1U << 4),                      ///< Presentation time match interrupt unit 2
    GPTP_PRESENTATION_TIME_MATCH_UNIT_3 = (1U << 5),                      ///< Presentation time match interrupt unit 3
    GPTP_PRESENTATION_TIME_MATCH_UNIT_4 = (1U << 6),                      ///< Presentation time match interrupt unit 4
    GPTP_PRESENTATION_TIME_MATCH_UNIT_5 = (1U << 7),                      ///< Presentation time match interrupt unit 5
    GPTP_PRESENTATION_TIME_MATCH_UNIT_6 = (1UL << 8),                     ///< Presentation time match interrupt unit 6
    GPTP_PRESENTATION_TIME_MATCH_UNIT_7 = (1UL << 9),                     ///< Presentation time match interrupt unit 7
} gptp_presentation_time_match_unit_t;                                    /* PRQA S 1535 # Advisory R-2.3*/

/** GPTP control block. DO NOT INITIALIZE.  Initialization occurs when @ref gptp_api_t::open is called. */
typedef struct st_gptp_instance_ctrl                                      /* PRQA S 1536 # Advisory R-2.4 */
{
    uint32_t open;                                                        ///< Used to determine if the channel is configured

    /* Configuration of GPTP module. */
    const gptp_cfg_t * p_cfg;                                             ///< Pointer to initial configurations.

    /* Interface for ETNDn gPTP Timer A (GPTMA) Registers. */
    gptp_reg_tsn_t gptp_reg_tsn;                                          ///< Structure to GPTMAn peripheral registers.

    /* Interface for ETNFn gPTP Registers. */
    gptp_reg_t1s_t gptp_reg_t1s;                                          ///< Structure to ETNFn peripheral registers.

    /* Interface for ETNBn gPTP Registers. */
    gptp_reg_avb_t gptp_reg_avb;                                          ///< Structure to ETNBn peripheral registers.

    /* Interface for ETNEn gPTP Registers. */
    gptp_reg_tsnswa_t gptp_reg_tsnswa;                                    ///< Structure to ETNEn peripheral registers.

    void (* p_callback)(gptp_callback_args_t * p_arg);                    ///< Pointer to callback
    gptp_callback_args_t * p_callback_memory;                             ///< Pointer to pre-allocated callback argument
    void const           * p_context;                                     ///< Pointer to context to be passed into callback function
    gptp_sw_fifo_t         list_sw_fifo[GPTP_ETNF_FIFO_COMPARE_MAX_UNIT]; ///< SW FIFO compare value
} gptp_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const gptp_api_t g_gptp_on_gptp;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 ***********************************************************************************************************************/

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t R_GPTP_Open(gptp_ctrl_t * const p_ctrl, gptp_cfg_t const * const p_cfg);
fsp_err_t R_GPTP_Close(gptp_ctrl_t * const p_ctrl);
fsp_err_t R_GPTP_TimerCfg(gptp_ctrl_t * const p_ctrl, uint8_t timer, gptp_timer_cfg_t const * const p_timer_cfg);
fsp_err_t R_GPTP_Start(gptp_ctrl_t * const p_ctrl, uint8_t timer);
fsp_err_t R_GPTP_Stop(gptp_ctrl_t * const p_ctrl, uint8_t timer);
fsp_err_t R_GPTP_TimerValueGet(gptp_ctrl_t * const p_ctrl, uint8_t timer, gptp_timer_value_t * const p_timer_value);
fsp_err_t R_GPTP_TimerOffsetSet(gptp_ctrl_t * const p_ctrl, uint8_t timer, int64_t offset);
fsp_err_t R_GPTP_TimerRateSet(gptp_ctrl_t * const p_ctrl, uint8_t timer, uint32_t rate);
fsp_err_t R_GPTP_CallbackSet(gptp_ctrl_t * const          p_ctrl,
                             void (                     * p_callback)(gptp_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                             void * const                 p_context,
                             gptp_callback_args_t * const p_callback_memory);
fsp_err_t R_GPTP_GPTMACompareSet(gptp_ctrl_t * const           p_ctrl,
                                 gptp_comparator_cfg_t * const comparator_cfg_unit0,
                                 gptp_comparator_cfg_t * const comparator_cfg_unit1);
fsp_err_t R_GPTP_GPTMAGetMatchedValue(gptp_ctrl_t * const p_ctrl, uint8_t compare_unit, uint32_t * p_value);
fsp_err_t R_GPTP_GPTMAGetAVTPValue(gptp_ctrl_t * const p_ctrl, uint8_t timer, uint32_t * p_timer_value);
fsp_err_t R_GPTP_AVTPTimerValueGetOnce(gptp_ctrl_t * const p_ctrl, uint32_t * const p_timer_value);
fsp_err_t R_GPTP_EnterContinuousAVTPCaptureMode(gptp_ctrl_t * const p_ctrl);
fsp_err_t R_GPTP_StopContinuousAVTPCaptureMode(gptp_ctrl_t * const p_ctrl);
fsp_err_t R_GPTP_AVTPTimerContinuousValueGet(gptp_ctrl_t * const p_ctrl, uint32_t * const p_timer_value);
fsp_err_t R_GPTP_AVTPSingleShotCompare(gptp_ctrl_t * const p_ctrl,
                                       uint8_t             number_of_compare_unit,
                                       uint32_t            compare_value);
fsp_err_t R_GPTP_StartAVTPPeriodicCompare(gptp_ctrl_t * const   p_ctrl,
                                          uint8_t               number_of_compare_unit,
                                          uint32_t              periodic_value,
                                          uint32_t              phase_value,
                                          gptp_phase_relation_t phase_relation);
fsp_err_t R_GPTP_StopAVTPPeriodicCompare(gptp_ctrl_t * const p_ctrl, uint8_t number_of_compare_unit);
fsp_err_t R_GPTP_AVTPFIFOSingleShotCompare(gptp_ctrl_t * const p_ctrl,
                                           uint8_t             number_of_compare_unit,
                                           uint32_t          * p_list_compare_value,
                                           uint32_t            num_entries);
fsp_err_t R_GPTP_AVTPFlushSoftwareFIFO(gptp_ctrl_t * const p_ctrl, uint8_t number_of_compare_unit);
fsp_err_t R_GPTP_AVTPGetFIFOFillLevel(gptp_ctrl_t * const p_ctrl,
                                      uint8_t             number_of_compare_unit,
                                      uint32_t          * p_fill_level);

/*******************************************************************************************************************//**
 * @} (end addtogroup GPTP)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_GPTP_H */
