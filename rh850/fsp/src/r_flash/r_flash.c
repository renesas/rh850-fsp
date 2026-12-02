/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"                   /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include <string.h>
#include "r_flash.h"

/* Configuration for this package. */
#include "r_flash_cfg.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define FLASH_FENTRYR_PE_MODE_BITS    (0x0081U)

/* Round a frequency in Hz up to the nearest whole MHz. */
#define FLASH_CLOCK_ROUNDUP(freq)    (((freq) + 999999U) / 1000000U) /* PRQA S 3472 # Advisory D-4.9 */

/** "OPEN" in ASCII, used to avoid multiple open. */
#define FLASH_OPEN                                  (0x4f50454eU)
#define FLASH_CLOSE                                 (0U)

/** Worst-case command timeout expressed in decrement-loop iterations. */
#define FLASH_FRDY_CMD_TIMEOUT                      (19200U)
#define FLASH_FACI_CMD_PROGRAM                      (0xE8U)   /* Program command for both code and data flash. */

/* Unit code (N) written at the 2nd access of the programming command. */
#define FLASH_FACI_UNIT_CODE_CF                     (0x80U)   /* Code flash program unit */
#define FLASH_FACI_UNIT_CODE_DF                     (0x01U)   /* Data flash program unit */
#define FLASH_FACI_CMD_BLOCK_ERASE                  (0x20U)   /* Erase command for both code and data flash. */
#define FLASH_FACI_CMD_STATUS_CLEAR                 (0x50U)   /* Status clear command. */
#define FLASH_FACI_CMD_FORCED_STOP                  (0xB3U)   /* Forced stop command. */
#define FLASH_FACI_CMD_BLANK_CHECK                  (0x71U)   /* Blank check command for data flash. */ /* PRQA S 1534 # Advisory R-2.5 */
#define FLASH_FACI_CMD_FINAL                        (0xD0U)   /* Final command for both code and data flash. */

/** Register masks */
#define FLASH_FENTRYR_DF_PE_MODE                    (0x0080U) /* Bits indicating that Data Flash is in P/E mode. */ /* PRQA S 1534 # Advisory R-2.5 */
#define FLASH_FENTRYR_CF_PE_MODE                    (0x0001U) /* Bits indicating that Code Flash is in P/E mode. */
#define FLASH_FENTRYR_TRANSITION_TO_CF_PE           (0xAA01U) /* Key code to transition to Code Flash P/E mode. */ /* PRQA S 1534 # Advisory R-2.5 */
#define FLASH_FENTRYR_TRANSITION_TO_DF_PE           (0xAA80U) /* Key code to transition to Data Flash P/E mode. */
#define FLASH_FENTRYR_READ_MODE                     (0xAA00U) /* Key code to transition to Read mode. */

#define FLASH_CF_BLANK_CHECK_PAGE_SIZE              (32U)     /* PRQA S 1534 # Advisory R-2.5 */
#define FLASH_CF_BLANK_CHECK_BF_Msk                 (0x8000U) /* PRQA S 1534 # Advisory R-2.5 */
#define FLASH_FBCSTAT_NOT_BLANK                     (0x01U)

/* Code flash program: driver writes BSP_FEATURE_FLASH_CF_WRITE_SIZE (512 B) per call.
 * 512 B programming time MAX = 5.4 ms. */
#define FLASH_MAX_WRITE_CF_US                       (5400U)

/* Data flash program: driver writes BSP_FEATURE_FLASH_DF_WRITE_SIZE (4 B) per call.
 * 4 B programming time MAX = 1.1 ms. */
#define FLASH_MAX_WRITE_DF_US                       (1100U)

/* Data flash blank check (per 4-byte unit). */
#define FLASH_MAX_BLANK_CHECK_US                    (84U)

/* Data flash erase: block size 4 KB, erasure time MAX = 245 ms. */
#define FLASH_MAX_ERASE_DF_BLOCK_US                 (245000U)

/* Code flash erase, large block (REGION1) = 64 KB, erasure time MAX = 330 ms. */
#define FLASH_MAX_ERASE_CF_LARGE_BLOCK_US           (330000U)

/* Code flash erase, small block (REGION0) = 16 KB, erasure time MAX = 118 ms. */
#define FLASH_MAX_ERASE_CF_SMALL_BLOCK_US           (118000U)

/* Bitfield enable/disable values for FLMD, FHVE registers. */
#define FLASH_FLMDCNT_SFWE_ENABLE_BIT               (1U) /* FLMDCNT.SFWE = 1: enable software flash write */
#define FLASH_FHVE_CNT_ENABLE                       (1U) /* FHVE3CNT / FHVE15CNT = 1: P/E enabled */

/* The number of CPU cycles per each timeout loop. */
#ifndef R_FLASH_CYCLES_MINIMUM_PER_TIMEOUT_LOOP
 #define R_FLASH_CYCLES_MINIMUM_PER_TIMEOUT_LOOP    (6U)
#endif

/* Single CPU-accessible data flash region. */
#if defined(BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START)
 #define FLASH_DF_NUM_REGIONS                       (2)
#else
 #define FLASH_DF_NUM_REGIONS                       (1)
#endif

typedef struct st_flash_faci
{
    R_FACI0_Type      * p_reg;         /* FACIn register block. */
    R_FCMDAREA0_Type  * p_cmd_area;    /* FCMDAREAn command-issuing area. */
    volatile uint32_t * p_fhve3;       /* FHVE3FPn  gate for this sequencer (bit 0 = FHVE3CNT). */
    volatile uint32_t * p_fhve15;      /* FHVE15FPn gate for this sequencer (bit 0 = FHVE15CNT). */
} flash_faci_t;

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/*
 * FACI sequencer table.
 */

/* PRQA S 0306 ++ # Advisory R-11.4 */
static const flash_faci_t g_flash_faci[] =
{
    /* FACI0 - always present. FHVE gate FP0. */
    {
        R_FACI0,
        R_FCMDAREA0,
        (volatile uint32_t *) &R_FHVE->FHVE3FP0,  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        (volatile uint32_t *) &R_FHVE->FHVE15FP0, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    },
#if defined(R_FACI1_BASE)

    /* FACI1 - present on multi-sequencer devices. FHVE gate FP1. */
    {
        (R_FACI0_Type *) R_FACI1,                 /* PRQA S 0310 # DP_MSR_R-11.3_UC1 */
        (R_FCMDAREA0_Type *) R_FCMDAREA1,         /* PRQA S 0310 # DP_MSR_R-11.3_UC1 */
        (volatile uint32_t *) &R_FHVE->FHVE3FP1,  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        (volatile uint32_t *) &R_FHVE->FHVE15FP1, /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    },
#endif
};

/* PRQA S 0306 -- */

/* Code flash block layout returned by R_FLASH_InfoGet. */
static const flash_block_info_t g_code_flash_macro_info[] =
{
    /* Bank A - region 0 (small blocks) */
    {.block_section_st_addr  = BSP_FEATURE_FLASH_CF_BANK_A_START,
     .block_section_end_addr = BSP_FEATURE_FLASH_CF_BANK_A_START + BSP_FEATURE_FLASH_CF_REGION0_SIZE - 1U,
     .block_size             = BSP_FEATURE_FLASH_CF_REGION0_BLOCK_SIZE,
     .block_size_write       = BSP_FEATURE_FLASH_CF_WRITE_SIZE},

    /* Bank A - region 1 (large blocks) */
    {.block_section_st_addr  = BSP_FEATURE_FLASH_CF_BANK_A_START + BSP_FEATURE_FLASH_CF_REGION0_SIZE,
     .block_section_end_addr = BSP_FEATURE_FLASH_CF_BANK_A_START + BSP_FEATURE_FLASH_CF_BANK_A_SIZE - 1U,
     .block_size             = BSP_FEATURE_FLASH_CF_REGION1_BLOCK_SIZE,
     .block_size_write       = BSP_FEATURE_FLASH_CF_WRITE_SIZE},

    /* Bank B - region 0 (small blocks) */
    {.block_section_st_addr  = BSP_FEATURE_FLASH_CF_BANK_B_START,
     .block_section_end_addr = BSP_FEATURE_FLASH_CF_BANK_B_START + BSP_FEATURE_FLASH_CF_REGION0_SIZE - 1U,
     .block_size             = BSP_FEATURE_FLASH_CF_REGION0_BLOCK_SIZE,
     .block_size_write       = BSP_FEATURE_FLASH_CF_WRITE_SIZE},

    /* Bank B - region 1 (large blocks) */
    {.block_section_st_addr  = BSP_FEATURE_FLASH_CF_BANK_B_START + BSP_FEATURE_FLASH_CF_REGION0_SIZE,
     .block_section_end_addr = BSP_FEATURE_FLASH_CF_BANK_B_START + BSP_FEATURE_FLASH_CF_BANK_B_SIZE - 1U,
     .block_size             = BSP_FEATURE_FLASH_CF_REGION1_BLOCK_SIZE,
     .block_size_write       = BSP_FEATURE_FLASH_CF_WRITE_SIZE},

#if defined(BSP_FEATURE_FLASH_CF_BANK_C_START)

    /* Bank C - region 0 (small blocks) */
    {.block_section_st_addr  = BSP_FEATURE_FLASH_CF_BANK_C_START,
     .block_section_end_addr = BSP_FEATURE_FLASH_CF_BANK_C_START + BSP_FEATURE_FLASH_CF_REGION0_SIZE - 1U,
     .block_size             = BSP_FEATURE_FLASH_CF_REGION0_BLOCK_SIZE,
     .block_size_write       = BSP_FEATURE_FLASH_CF_WRITE_SIZE},

    /* Bank C - region 1 (large blocks) */
    {.block_section_st_addr  = BSP_FEATURE_FLASH_CF_BANK_C_START + BSP_FEATURE_FLASH_CF_REGION0_SIZE,
     .block_section_end_addr = BSP_FEATURE_FLASH_CF_BANK_C_START + BSP_FEATURE_FLASH_CF_BANK_C_SIZE - 1U,
     .block_size             = BSP_FEATURE_FLASH_CF_REGION1_BLOCK_SIZE,
     .block_size_write       = BSP_FEATURE_FLASH_CF_WRITE_SIZE},
#endif

#if defined(BSP_FEATURE_FLASH_CF_BANK_D_START)

    /* Bank D - region 0 (small blocks) */
    {.block_section_st_addr  = BSP_FEATURE_FLASH_CF_BANK_D_START,
     .block_section_end_addr = BSP_FEATURE_FLASH_CF_BANK_D_START + BSP_FEATURE_FLASH_CF_REGION0_SIZE - 1U,
     .block_size             = BSP_FEATURE_FLASH_CF_REGION0_BLOCK_SIZE,
     .block_size_write       = BSP_FEATURE_FLASH_CF_WRITE_SIZE},

    /* Bank D - region 1 (large blocks) */
    {.block_section_st_addr  = BSP_FEATURE_FLASH_CF_BANK_D_START + BSP_FEATURE_FLASH_CF_REGION0_SIZE,
     .block_section_end_addr = BSP_FEATURE_FLASH_CF_BANK_D_START + BSP_FEATURE_FLASH_CF_BANK_D_SIZE - 1U,
     .block_size             = BSP_FEATURE_FLASH_CF_REGION1_BLOCK_SIZE,
     .block_size_write       = BSP_FEATURE_FLASH_CF_WRITE_SIZE},
#endif

#if defined(BSP_FEATURE_FLASH_CF_BANK_E_START)

    /* Bank E - region 0 (small blocks) */
    {.block_section_st_addr  = BSP_FEATURE_FLASH_CF_BANK_E_START,
     .block_section_end_addr = BSP_FEATURE_FLASH_CF_BANK_E_START + BSP_FEATURE_FLASH_CF_REGION0_SIZE - 1U,
     .block_size             = BSP_FEATURE_FLASH_CF_REGION0_BLOCK_SIZE,
     .block_size_write       = BSP_FEATURE_FLASH_CF_WRITE_SIZE},

    /* Bank E - region 1 (large blocks) */
    {.block_section_st_addr  = BSP_FEATURE_FLASH_CF_BANK_E_START + BSP_FEATURE_FLASH_CF_REGION0_SIZE,
     .block_section_end_addr = BSP_FEATURE_FLASH_CF_BANK_E_START + BSP_FEATURE_FLASH_CF_BANK_E_SIZE - 1U,
     .block_size             = BSP_FEATURE_FLASH_CF_REGION1_BLOCK_SIZE,
     .block_size_write       = BSP_FEATURE_FLASH_CF_WRITE_SIZE},
#endif

#if defined(BSP_FEATURE_FLASH_CF_BANK_F_START)

    /* Bank F - region 0 (small blocks) */
    {.block_section_st_addr  = BSP_FEATURE_FLASH_CF_BANK_F_START,
     .block_section_end_addr = BSP_FEATURE_FLASH_CF_BANK_F_START + BSP_FEATURE_FLASH_CF_REGION0_SIZE - 1U,
     .block_size             = BSP_FEATURE_FLASH_CF_REGION0_BLOCK_SIZE,
     .block_size_write       = BSP_FEATURE_FLASH_CF_WRITE_SIZE},

    /* Bank F - region 1 (large blocks) */
    {.block_section_st_addr  = BSP_FEATURE_FLASH_CF_BANK_F_START + BSP_FEATURE_FLASH_CF_REGION0_SIZE,
     .block_section_end_addr = BSP_FEATURE_FLASH_CF_BANK_F_START + BSP_FEATURE_FLASH_CF_BANK_F_SIZE - 1U,
     .block_size             = BSP_FEATURE_FLASH_CF_REGION1_BLOCK_SIZE,
     .block_size_write       = BSP_FEATURE_FLASH_CF_WRITE_SIZE},
#endif

#if defined(BSP_FEATURE_FLASH_CF_BANK_G_START)

    /* Bank G - region 0 (small blocks) */
    {.block_section_st_addr  = BSP_FEATURE_FLASH_CF_BANK_G_START,
     .block_section_end_addr = BSP_FEATURE_FLASH_CF_BANK_G_START + BSP_FEATURE_FLASH_CF_REGION0_SIZE - 1U,
     .block_size             = BSP_FEATURE_FLASH_CF_REGION0_BLOCK_SIZE,
     .block_size_write       = BSP_FEATURE_FLASH_CF_WRITE_SIZE},

    /* Bank G - region 1 (large blocks) */
    {.block_section_st_addr  = BSP_FEATURE_FLASH_CF_BANK_G_START + BSP_FEATURE_FLASH_CF_REGION0_SIZE,
     .block_section_end_addr = BSP_FEATURE_FLASH_CF_BANK_G_START + BSP_FEATURE_FLASH_CF_BANK_G_SIZE - 1U,
     .block_size             = BSP_FEATURE_FLASH_CF_REGION1_BLOCK_SIZE,
     .block_size_write       = BSP_FEATURE_FLASH_CF_WRITE_SIZE},
#endif

#if defined(BSP_FEATURE_FLASH_CF_BANK_H_START)

    /* Bank H - region 0 (small blocks) */
    {.block_section_st_addr  = BSP_FEATURE_FLASH_CF_BANK_H_START,
     .block_section_end_addr = BSP_FEATURE_FLASH_CF_BANK_H_START + BSP_FEATURE_FLASH_CF_REGION0_SIZE - 1U,
     .block_size             = BSP_FEATURE_FLASH_CF_REGION0_BLOCK_SIZE,
     .block_size_write       = BSP_FEATURE_FLASH_CF_WRITE_SIZE},

    /* Bank H - region 1 (large blocks) */
    {.block_section_st_addr  = BSP_FEATURE_FLASH_CF_BANK_H_START + BSP_FEATURE_FLASH_CF_REGION0_SIZE,
     .block_section_end_addr = BSP_FEATURE_FLASH_CF_BANK_H_START + BSP_FEATURE_FLASH_CF_BANK_H_SIZE - 1U,
     .block_size             = BSP_FEATURE_FLASH_CF_REGION1_BLOCK_SIZE,
     .block_size_write       = BSP_FEATURE_FLASH_CF_WRITE_SIZE},
#endif
};

/* Aggregated code flash region descriptor exposed via R_FLASH_InfoGet. */
static const flash_regions_t g_flash_code_region = /* PRQA S 3218 # Advisory R-8.9 */
{
    .num_regions   = (sizeof(g_code_flash_macro_info) / sizeof(g_code_flash_macro_info[0])),
    .p_block_array = g_code_flash_macro_info
};

/* Data flash block layout returned by R_FLASH_InfoGet. */
static const flash_block_info_t g_data_flash_macro_info[] =
{
    {
        .block_section_st_addr  = DATA_FLASH_DATA_AREA_START,                                                /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
        .block_section_end_addr = DATA_FLASH_DATA_AREA_START + BSP_FEATURE_FLASH_DATA_FLASH_AREA0_SIZE - 1U, /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
        .block_size             = BSP_FEATURE_FLASH_DF_BLOCK_SIZE,
        .block_size_write       = BSP_FEATURE_FLASH_DF_WRITE_SIZE
    },
#if defined(BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START)
    {
        .block_section_st_addr  = BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START,
        .block_section_end_addr = BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START +
                                  BSP_FEATURE_FLASH_DATA_FLASH_AREA1_SIZE - 1U,
        .block_size       = BSP_FEATURE_FLASH_DF_BLOCK_SIZE,
        .block_size_write = BSP_FEATURE_FLASH_DF_WRITE_SIZE
    },
#endif
};

/* Aggregated data flash region descriptor exposed via R_FLASH_InfoGet. */
static const flash_regions_t g_flash_data_region = /* PRQA S 3218 # Advisory R-8.9 */
{
    .num_regions   = FLASH_DF_NUM_REGIONS,
    .p_block_array = g_data_flash_macro_info
};

#if (FLASH_CFG_CODE_FLASH_PROGRAMMING_ENABLE == 1)

/* Code Flash bank map. */
static const flash_cf_bank_t g_flash_cf_banks[] = /* PRQA S 3218 # Advisory R-8.9 */
{
    {BSP_FEATURE_FLASH_CF_BANK_A_START, BSP_FEATURE_FLASH_CF_BANK_A_SIZE},
    {BSP_FEATURE_FLASH_CF_BANK_B_START, BSP_FEATURE_FLASH_CF_BANK_B_SIZE},
 #if defined(BSP_FEATURE_FLASH_CF_BANK_C_START)
    {BSP_FEATURE_FLASH_CF_BANK_C_START, BSP_FEATURE_FLASH_CF_BANK_C_SIZE},
 #endif
 #if defined(BSP_FEATURE_FLASH_CF_BANK_D_START)
    {BSP_FEATURE_FLASH_CF_BANK_D_START, BSP_FEATURE_FLASH_CF_BANK_D_SIZE},
 #endif
 #if defined(BSP_FEATURE_FLASH_CF_BANK_E_START)
    {BSP_FEATURE_FLASH_CF_BANK_E_START, BSP_FEATURE_FLASH_CF_BANK_E_SIZE},
 #endif
 #if defined(BSP_FEATURE_FLASH_CF_BANK_F_START)
    {BSP_FEATURE_FLASH_CF_BANK_F_START, BSP_FEATURE_FLASH_CF_BANK_F_SIZE},
 #endif
 #if defined(BSP_FEATURE_FLASH_CF_BANK_G_START)
    {BSP_FEATURE_FLASH_CF_BANK_G_START, BSP_FEATURE_FLASH_CF_BANK_G_SIZE},
 #endif
 #if defined(BSP_FEATURE_FLASH_CF_BANK_H_START)
    {BSP_FEATURE_FLASH_CF_BANK_H_START, BSP_FEATURE_FLASH_CF_BANK_H_SIZE},
 #endif
};

 #define FLASH_CF_NUM_BANKS    (sizeof(g_flash_cf_banks) / sizeof(g_flash_cf_banks[0]))
#endif

/* Number of FACI sequencers compiled into the descriptor table. */
#define FLASH_NUM_FACI         (sizeof(g_flash_faci) / sizeof(g_flash_faci[0]))

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

BSP_INTERRUPT_ATTRIBUTE void fcu_frdyi_isr(void); /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/* Internal functions. */
static fsp_err_t flash_init(flash_instance_ctrl_t * p_ctrl);
static fsp_err_t flash_enter_pe_df_mode(flash_instance_ctrl_t * const p_ctrl);
static fsp_err_t flash_pe_permission_enable(const flash_faci_t * p_faci);
static fsp_err_t flash_pe_mode_exit(flash_instance_ctrl_t * const p_ctrl);
static fsp_err_t flash_reset(flash_instance_ctrl_t * p_ctrl);
static fsp_err_t flash_stop(flash_instance_ctrl_t * const p_ctrl);
static fsp_err_t flash_status_clear(flash_instance_ctrl_t * const p_ctrl);
static fsp_err_t flash_erase_block(flash_instance_ctrl_t * const p_ctrl,
                                   uint32_t                      block_size,
                                   uint32_t                      timeout);
static fsp_err_t flash_write_data(flash_instance_ctrl_t * const p_ctrl, uint32_t write_size,
                                  uint32_t timeout);
static const flash_faci_t * flash_faci_get(uint32_t address);
static IRQn_Type            flash_active_irq(flash_instance_ctrl_t * const p_ctrl);

#if defined(R_FACI1_BASE)
static IRQn_Type flash_get_fpsys1_irq(flash_cfg_t const * const p_cfg);

#endif

#if (FLASH_CFG_CODE_FLASH_PROGRAMMING_ENABLE == 1) || (FLASH_CFG_DATA_FLASH_PROGRAMMING_ENABLE == 1)
static fsp_err_t flash_check_errors(flash_instance_ctrl_t * const p_ctrl,
                                    fsp_err_t                     previous_error,
                                    uint32_t                      error_bits,
                                    fsp_err_t                     return_error);

#endif

static void r_flash_call_callback(flash_instance_ctrl_t * p_ctrl, flash_event_t event);

#if (FLASH_CFG_DATA_FLASH_PROGRAMMING_ENABLE == 1)
static fsp_err_t flash_df_blank_check(flash_instance_ctrl_t * const p_ctrl,
                                      uint32_t const                address,
                                      uint32_t                      num_bytes,
                                      flash_result_t              * p_blank_check_result);
static fsp_err_t flash_df_write(flash_instance_ctrl_t * const p_ctrl);
static fsp_err_t flash_df_erase(flash_instance_ctrl_t * p_ctrl, uint32_t block_address, uint32_t num_blocks);

#endif

#if (FLASH_CFG_CODE_FLASH_PROGRAMMING_ENABLE == 1)
static fsp_err_t       flash_cf_write(flash_instance_ctrl_t * const p_ctrl);
static fsp_err_t       flash_cf_erase(flash_instance_ctrl_t * p_ctrl, uint32_t block_address, uint32_t num_blocks);
static fsp_err_t       flash_enter_pe_cf_mode(flash_instance_ctrl_t * const p_ctrl);
static inline uint32_t flash_cf_bank_offset(uint32_t address);
static inline uint32_t flash_cf_bank_start(uint32_t address);

 #if (FLASH_CFG_PARAM_CHECKING_ENABLE == 1)
static inline uint32_t flash_cf_bank_size(uint32_t address);
static inline uint32_t flash_cf_executing_bank_start(void);

 #endif
#endif

#if (FLASH_CFG_PARAM_CHECKING_ENABLE == 1)
static fsp_err_t r_flash_common_parameter_checking(flash_instance_ctrl_t * const p_ctrl);
static fsp_err_t r_flash_write_bc_parameter_checking(flash_instance_ctrl_t * const p_ctrl,
                                                     uint32_t                      flash_address,
                                                     uint32_t const                num_bytes,
                                                     bool                          check_write);

#endif

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

const flash_api_t g_flash_on_flash =   /* PRQA S 1502 # Advisory R-2.8 */
{
    /* PRQA S 3635 ++ # Advisory R-17.2 */
    .open                 = R_FLASH_Open,
    .close                = R_FLASH_Close,
    .write                = R_FLASH_Write,
    .erase                = R_FLASH_Erase,
    .blankCheck           = R_FLASH_BlankCheck,
    .statusGet            = R_FLASH_StatusGet,
    .infoGet              = R_FLASH_InfoGet,
    .reset                = R_FLASH_Reset,
    .updateFlashClockFreq = R_FLASH_UpdateFlashClockFreq,
    .callbackSet          = R_FLASH_CallbackSet,
    .accessWindowSet      = R_FLASH_AccessWindowSet,
    .accessWindowClear    = R_FLASH_AccessWindowClear,
    .idCodeSet            = R_FLASH_IdCodeSet,
    .startupAreaSelect    = R_FLASH_StartupAreaSelect,
    .bankSwap             = R_FLASH_BankSwap,

    /* PRQA S 3635 -- */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1 */

/*******************************************************************************************************************//**
 * @addtogroup FLASH
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

#if defined(R_FACI1_BASE)

/*******************************************************************************************************************//**
 * Returns the FPSYS1 flash ready interrupt (INTFL1ENDNM) from the RH850 extended configuration.
 *
 * The second flash sequencer (FACI1/FPSYS1) exists only on devices such as U2Ax. Its interrupt is passed
 * through flash_cfg_t::p_extend (flash_extended_cfg_t) rather than the hardware-agnostic interface, so this
 * helper reads it defensively and returns FSP_INVALID_VECTOR when no extended configuration is provided.
 *
 * @param[in]  p_cfg    Pointer to the flash configuration structure.
 *
 * @return     The FPSYS1 flash ready interrupt number, or FSP_INVALID_VECTOR if not configured.
 **********************************************************************************************************************/
static IRQn_Type flash_get_fpsys1_irq (flash_cfg_t const * const p_cfg)
{
    flash_extended_cfg_t const * p_ext = (flash_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    return (NULL != p_ext) ? p_ext->fpsys1_irq : FSP_INVALID_VECTOR;
}

#endif

/*******************************************************************************************************************//**
 * Resolves the flash-ready interrupt vector owned by the FACI sequencer that is currently active for the
 * in-progress operation.
 *
 * @param[in]  p_ctrl  Pointer to the flash instance control block.
 *
 * @return     The flash-ready interrupt number for the active FACI, or FSP_INVALID_VECTOR if none is configured.
 **********************************************************************************************************************/
static IRQn_Type flash_active_irq (flash_instance_ctrl_t * const p_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
#if defined(R_FACI1_BASE)

    /* FACI1 is the second entry in the descriptor table; compare by pointer. */
    if ((const flash_faci_t *) p_ctrl->p_faci == &g_flash_faci[1])
    {
        return flash_get_fpsys1_irq(p_ctrl->p_cfg);
    }

#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
#endif

    return p_ctrl->p_cfg->irq;
}

/*******************************************************************************************************************//**
 * Initializes the flash peripheral. Implements @ref flash_api_t::open.
 *
 * @param[in]  p_api_ctrl                Pointer to the flash instance control block.
 * @param[in]  p_cfg                     Pointer to the flash configuration structure.
 *
 * @retval     FSP_SUCCESS               Flash peripheral initialized successfully.
 * @retval     FSP_ERR_ALREADY_OPEN      The flash control block is already open.
 * @retval     FSP_ERR_ASSERTION         NULL provided for p_ctrl or p_cfg.
 * @retval     FSP_ERR_IRQ_BSP_DISABLED  Caller is requesting BGO but the Flash interrupts are not enabled.
 **********************************************************************************************************************/
fsp_err_t R_FLASH_Open (flash_ctrl_t * const p_api_ctrl, flash_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    flash_instance_ctrl_t * p_ctrl = (flash_instance_ctrl_t *) p_api_ctrl;                /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t               err    = FSP_SUCCESS;

#if (FLASH_CFG_PARAM_CHECKING_ENABLE)

    /* If null pointers return error. */
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_ctrl);

    /* If open return error. */
    FSP_ERROR_RETURN((FLASH_OPEN != p_ctrl->opened), FSP_ERR_ALREADY_OPEN);

    /* Background operations for data flash are enabled but the flash interrupt is disabled. */
    if (p_cfg->data_flash_bgo)
    {
        FSP_ERROR_RETURN(p_cfg->irq != FSP_INVALID_VECTOR, FSP_ERR_IRQ_BSP_DISABLED);
 #if defined(R_FACI1_BASE)
        FSP_ERROR_RETURN(flash_get_fpsys1_irq(p_cfg) != FSP_INVALID_VECTOR, FSP_ERR_IRQ_BSP_DISABLED);
 #endif
    }
#endif

    /* Set the parameters struct based on the user supplied settings */
    p_ctrl->p_cfg             = p_cfg;
    p_ctrl->p_callback        = p_cfg->p_callback;
    p_ctrl->p_context         = p_cfg->p_context;
    p_ctrl->p_callback_memory = NULL;
    p_ctrl->p_faci            = (void const *) &g_flash_faci[0]; /* PRQA S 0317 # Advisory R-11.5 */
    p_ctrl->current_operation = FLASH_BGO_OPERATION_NON_BGO;

    if (true == p_cfg->data_flash_bgo)
    {
        /* Enable the FRDYI interrupt for FPSYS0 (INTFL0ENDNM). */
        R_BSP_IrqCfgEnable(p_cfg->irq, p_cfg->ipl, p_ctrl);

#if defined(R_FACI1_BASE)
        IRQn_Type irq1 = flash_get_fpsys1_irq(p_cfg);
        if (irq1 != FSP_INVALID_VECTOR)
        {
            flash_extended_cfg_t const * p_ext = (flash_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
            R_BSP_IrqCfgEnable(irq1, p_ext->fpsys1_ipl, p_ctrl);
        }
#endif
    }

    err = flash_init(p_ctrl);
    if (FSP_SUCCESS != err)
    {
        /* Roll back the interrupt configuration performed above on failure. */
        if (true == p_cfg->data_flash_bgo)
        {
            R_BSP_IrqDisable(p_cfg->irq);
#if defined(R_FACI1_BASE)
            IRQn_Type irq1 = flash_get_fpsys1_irq(p_cfg);
            if (irq1 != FSP_INVALID_VECTOR)
            {
                R_BSP_IrqDisable(irq1);
            }
#endif
        }
    }
    else
    {
        /* If successful mark the control block as open. Otherwise release the hardware lock. */
        p_ctrl->opened = FLASH_OPEN;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Writes to the specified Code or Data Flash memory area. Implements @ref flash_api_t::write.
 *
 * @warning For Code Flash operations, the driver executes directly from Code Flash while the target bank is in P/E mode.
 *          The CPU cannot fetch instructions from a bank that is in P/E mode. Therefore, the flash_address MUST
 *          target the bank OPPOSITE to the one from which this driver code is executing/linked (e.g. if the driver
 *          runs from Bank A, Code Flash operations are only permitted on Bank B). Same-bank Code Flash programming is
 *          NOT supported and will hang the CPU / cause a machine exception.
 *
 * @param[in]  p_api_ctrl               Pointer to the flash instance control block.
 * @param[in]  src_address              Source address of the data to program.
 * @param[in]  flash_address            Code or Data Flash address to program.
 * @param[in]  num_bytes                Number of bytes to program (multiple of the programming size).
 *
 * @retval     FSP_SUCCESS              Operation successful. If BGO is enabled this means the operation was started
 *                                      successfully.
 * @retval     FSP_ERR_IN_USE           The Flash peripheral is busy with a prior on-going transaction.
 * @retval     FSP_ERR_NOT_OPEN         The Flash API is not Open.
 * @retval     FSP_ERR_CMD_LOCKED       FCU is in locked state, typically as a result of having received
 *                                      an illegal command.
 * @retval     FSP_ERR_WRITE_FAILED     Status is indicating a Programming error for the requested operation. This may
 *                                      be returned if the requested Flash area is not blank.
 * @retval     FSP_ERR_TIMEOUT          Timed out waiting for FCU operation to complete.
 * @retval     FSP_ERR_INVALID_SIZE     Number of bytes provided was not a multiple of the programming size or exceeded
 *                                      the maximum range.
 * @retval     FSP_ERR_INVALID_ADDRESS  Invalid address was input or address not on programming boundary.
 * @retval     FSP_ERR_ASSERTION        NULL provided for p_ctrl.
 * @retval     FSP_ERR_PE_FAILURE       Failed to enter or exit P/E mode.
 **********************************************************************************************************************/
fsp_err_t R_FLASH_Write (flash_ctrl_t * const p_api_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                         uint32_t const       src_address,
                         uint32_t             flash_address,
                         uint32_t const       num_bytes)
{
    flash_instance_ctrl_t * p_ctrl = (flash_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t               err    = FSP_SUCCESS;

#if (FLASH_CFG_PARAM_CHECKING_ENABLE == 1)

    /* Verify write parameters. If failure return error. */
    err = r_flash_write_bc_parameter_checking(p_ctrl, flash_address, num_bytes, true);
    FSP_ERROR_RETURN((err == FSP_SUCCESS), err);
#endif

    /* operations_remaining counts the number of write-size chunks to program. */
    p_ctrl->source_start_address = src_address;
    p_ctrl->dest_end_address     = flash_address;
    p_ctrl->current_operation    = FLASH_BGO_OPERATION_NON_BGO;

    /* Bind the correct FACI for this operation. */
    p_ctrl->p_faci = flash_faci_get(flash_address);

    if (flash_address < DATA_FLASH_DATA_AREA_START) /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
    {
#if (FLASH_CFG_CODE_FLASH_PROGRAMMING_ENABLE == 1)

        /* Only the target bank goes unreadable during CF P/E mode; the other bank stays readable (BGO).
         * Reject the source only when it lies in the SAME bank as the target. */
        uint32_t target_bank_start = flash_cf_bank_start(flash_address);
        uint32_t src_bank_start    = flash_cf_bank_start(src_address);

        /* Invalid only if the source is in code flash AND in the same bank being programmed. */
        FSP_ERROR_RETURN((UINT32_MAX == flash_cf_bank_offset(src_address)) || /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
                         (src_bank_start != target_bank_start),
                         FSP_ERR_INVALID_ADDRESS);

        /* Each call to flash_write_data() writes exactly BSP_FEATURE_FLASH_CF_WRITE_SIZE bytes. */
        p_ctrl->operations_remaining = num_bytes / BSP_FEATURE_FLASH_CF_WRITE_SIZE;

        /* Initiate the write operation */
        err = flash_cf_write(p_ctrl);
#else
        err = FSP_ERR_INVALID_ADDRESS;
#endif
    }
    else
    {
#if (FLASH_CFG_DATA_FLASH_PROGRAMMING_ENABLE == 1)
 #if (BSP_FEATURE_FLASH_DF_WRITE_SIZE == 1)
        p_ctrl->operations_remaining = num_bytes; /* Since one byte will be written at a time */
 #else

        /* Each call to flash_write_data() writes exactly BSP_FEATURE_FLASH_DF_WRITE_SIZE bytes. */
        p_ctrl->operations_remaining = num_bytes / BSP_FEATURE_FLASH_DF_WRITE_SIZE;
 #endif

        /* Initiate the write operation. */
        err = flash_df_write(p_ctrl);
#else
        FSP_PARAMETER_NOT_USED(p_ctrl);
        err = FSP_ERR_INVALID_ADDRESS;
#endif
    }

    return err;
}

/*******************************************************************************************************************//**
 * Erases the specified Code or Data Flash blocks. Implements @ref flash_api_t::erase by the block_erase_address.
 *
 * @warning For Code Flash operations, the driver executes directly from Code Flash while the target bank is in P/E mode.
 *          The CPU cannot fetch instructions from a bank that is in P/E mode. Therefore, the flash_address MUST
 *          target the bank OPPOSITE to the one from which this driver code is executing/linked (e.g. if the driver
 *          runs from Bank A, Code Flash operations are only permitted on Bank B). Same-bank Code Flash programming is
 *          NOT supported and will hang the CPU / cause a machine exception.
 *
 * @note       Code flash may contain blocks of different sizes. When erasing code flash it is important to take this
 *             into consideration to prevent erasing a larger address space than desired.
 *
 * @param[in]  p_api_ctrl               Pointer to the flash instance control block.
 * @param[in]  address                  Address of the first block to erase.
 * @param[in]  num_blocks               Number of blocks to erase.
 *
 * @retval     FSP_SUCCESS              Successful Erase.
 * @retval     FSP_ERR_INVALID_BLOCKS   Invalid number of blocks specified
 * @retval     FSP_ERR_INVALID_ADDRESS  Invalid address specified. If the address is in code flash then code flash
 *                                      programming must be enabled.
 * @retval     FSP_ERR_IN_USE           Other flash operation in progress, or API not initialized
 * @retval     FSP_ERR_CMD_LOCKED       FCU is in locked state, typically as a result of having received
 *                                      an illegal command.
 * @retval     FSP_ERR_ASSERTION        NULL provided for p_ctrl
 * @retval     FSP_ERR_NOT_OPEN         The Flash API is not Open.
 * @retval     FSP_ERR_ERASE_FAILED     Status is indicating a Erase error.
 * @retval     FSP_ERR_TIMEOUT          Timed out waiting for the FCU to become ready.
 * @retval     FSP_ERR_PE_FAILURE       Failed to enter or exit P/E mode.
 **********************************************************************************************************************/
fsp_err_t R_FLASH_Erase (flash_ctrl_t * const p_api_ctrl, uint32_t const address, uint32_t const num_blocks) /* PRQA S 1505 # Advisory R-8.7 */
{
    flash_instance_ctrl_t * p_ctrl = (flash_instance_ctrl_t *) p_api_ctrl;                                   /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t               err    = FSP_SUCCESS;

#if (FLASH_CFG_PARAM_CHECKING_ENABLE == 1)

    /* Verify the control block is not null and is opened. */
    err = r_flash_common_parameter_checking(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    if (true == p_ctrl->p_cfg->data_flash_bgo)
    {
        FSP_ASSERT(NULL != p_ctrl->p_callback);
    }

    /* If invalid number of blocks return error. */
    FSP_ERROR_RETURN(num_blocks != 0U, FSP_ERR_INVALID_BLOCKS);
#endif

    if (address < DATA_FLASH_DATA_AREA_START) /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
    {
#if (FLASH_CFG_CODE_FLASH_PROGRAMMING_ENABLE == 1)
        uint32_t start_address = 0;
 #if (FLASH_CFG_PARAM_CHECKING_ENABLE == 1)
        uint32_t bank_size      = flash_cf_bank_size(address);
        uint32_t region0_blocks = 0U;
 #endif
        if (flash_cf_bank_offset(address) < BSP_FEATURE_FLASH_CF_REGION0_SIZE)
        {
            start_address = address & ~(BSP_FEATURE_FLASH_CF_REGION0_BLOCK_SIZE - 1U);
 #if (FLASH_CFG_PARAM_CHECKING_ENABLE == 1)
            region0_blocks = (BSP_FEATURE_FLASH_CF_REGION0_SIZE - flash_cf_bank_offset(start_address)) /
                             BSP_FEATURE_FLASH_CF_REGION0_BLOCK_SIZE;
 #endif
        }
        else
        {
            start_address = address & ~(BSP_FEATURE_FLASH_CF_REGION1_BLOCK_SIZE - 1U);
        }

 #if (FLASH_CFG_PARAM_CHECKING_ENABLE == 1)
        uint32_t bank_offset = flash_cf_bank_offset(address);
        FSP_ERROR_RETURN(bank_offset != UINT32_MAX, FSP_ERR_INVALID_ADDRESS); /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
        uint32_t target_bank_start = flash_cf_bank_start(address);
        FSP_ERROR_RETURN(target_bank_start != flash_cf_executing_bank_start(), FSP_ERR_INVALID_ADDRESS);
        uint32_t r0_blocks = (num_blocks < region0_blocks) ? num_blocks : region0_blocks;
        uint32_t num_bytes = r0_blocks * BSP_FEATURE_FLASH_CF_REGION0_BLOCK_SIZE;
        if (num_blocks > r0_blocks)
        {
            num_bytes += (num_blocks - r0_blocks) * BSP_FEATURE_FLASH_CF_REGION1_BLOCK_SIZE;
        }
        FSP_ERROR_RETURN((bank_offset + num_bytes) <= bank_size, FSP_ERR_INVALID_SIZE);
 #endif
        p_ctrl->current_operation = FLASH_BGO_OPERATION_NON_BGO;
        p_ctrl->p_faci            = flash_faci_get(start_address);
        err = flash_cf_erase(p_ctrl, start_address, num_blocks);
#else
        err = FSP_ERR_INVALID_ADDRESS;
#endif
    }
    else
    {
#if (FLASH_CFG_DATA_FLASH_PROGRAMMING_ENABLE == 1)
        uint32_t start_address = address & ~(BSP_FEATURE_FLASH_DF_BLOCK_SIZE - 1U);

 #if (FLASH_CFG_PARAM_CHECKING_ENABLE == 1)
        uint32_t num_bytes = num_blocks * BSP_FEATURE_FLASH_DF_BLOCK_SIZE;

        /* Validate that the start address is within a known data flash area. */
        bool start_in_area0 = (start_address >= DATA_FLASH_DATA_AREA_START) &&                          /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
                              (start_address <
                               (DATA_FLASH_DATA_AREA_START + BSP_FEATURE_FLASH_DATA_FLASH_AREA0_SIZE)); /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
  #if defined(BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START)
        bool start_in_area1 = (start_address >= BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START) &&
                              (start_address <
                               (BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START +
                                BSP_FEATURE_FLASH_DATA_FLASH_AREA1_SIZE));
  #else
        bool start_in_area1 = false;
  #endif
        FSP_ERROR_RETURN(start_in_area0 || start_in_area1, FSP_ERR_INVALID_ADDRESS);

        /* Validate that the range does not exceed the last known data flash area.
         * Cross-area erase (Area 0 -> Area 1) is supported: the driver switches
         * FACI sequencers at the area boundary. The range must not extend beyond
         * the end of the last area it touches. */
  #if defined(BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START)
        uint32_t total_end = start_address + num_bytes;
        uint32_t area0_end = DATA_FLASH_DATA_AREA_START + BSP_FEATURE_FLASH_DATA_FLASH_AREA0_SIZE; /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
        uint32_t area1_end = BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START + BSP_FEATURE_FLASH_DATA_FLASH_AREA1_SIZE;

        /* Range must not cross into an address gap between areas or exceed area1 end. */
        if (start_in_area0)
        {
            /* May extend into Area 1 but must not exceed Area 1 end. */
            if (total_end > area0_end)
            {
                /* Crossing into Area 1: the portion in Area 1 must start at Area 1 start. */
                FSP_ERROR_RETURN(area0_end == BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START, FSP_ERR_INVALID_BLOCKS);
                FSP_ERROR_RETURN(total_end <= area1_end, FSP_ERR_INVALID_BLOCKS);
            }
        }
        else
        {
            /* Starts in Area 1: must not exceed Area 1 end. */
            FSP_ERROR_RETURN(total_end <= area1_end, FSP_ERR_INVALID_BLOCKS);
        }

  #else
        FSP_ERROR_RETURN(start_address + num_bytes <=
                         (DATA_FLASH_DATA_AREA_START + BSP_FEATURE_FLASH_DATA_FLASH_AREA0_SIZE),
                         FSP_ERR_INVALID_BLOCKS);
  #endif
 #endif                                /* FLASH_CFG_PARAM_CHECKING_ENABLE */
        p_ctrl->current_operation = FLASH_BGO_OPERATION_NON_BGO;
        p_ctrl->p_faci            = flash_faci_get(start_address);
        err = flash_df_erase(p_ctrl, start_address, num_blocks);
        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#else
        FSP_PARAMETER_NOT_USED(p_ctrl);
        err = FSP_ERR_INVALID_ADDRESS;
#endif
    }

    return err;
}

/*******************************************************************************************************************//**
 * Performs a blank check on the specified address area. Implements @ref flash_api_t::blankCheck.
 *
 * @note       Code flash blank check reads the Blank Check Area mirror and does NOT place the flash
 *             controller in program/erase mode. It is safe to blank-check the executing bank.
 *             Same-bank code flash blank check is permitted and will not hang the CPU.
 *
 * @param[in]  p_api_ctrl                  Pointer to the flash instance control block.
 * @param[in]  address                     Start address of the range to blank check.
 * @param[in]  num_bytes                   Number of bytes to blank check.
 * @param[out] p_blank_check_result        Pointer to the location that receives the blank check result.
 *
 * @retval     FSP_SUCCESS                 Blank check operation completed with result in p_blank_check_result, or
 *                                         blank check started and in-progess (BGO mode).
 * @retval     FSP_ERR_INVALID_ADDRESS     Invalid data flash address was input.
 * @retval     FSP_ERR_INVALID_SIZE        'num_bytes' was either too large or not aligned for the CF/DF boundary size.
 * @retval     FSP_ERR_IN_USE              Other flash operation in progress or API not initialized.
 * @retval     FSP_ERR_ASSERTION           NULL provided for p_ctrl.
 * @retval     FSP_ERR_CMD_LOCKED          FCU is in locked state, typically as a result of having received
 *                                         an illegal command.
 * @retval     FSP_ERR_NOT_OPEN            The Flash API is not Open.
 * @retval     FSP_ERR_TIMEOUT             Timed out waiting for the FCU to become ready.
 * @retval     FSP_ERR_PE_FAILURE          Failed to enter or exit P/E mode.
 * @retval     FSP_ERR_BLANK_CHECK_FAILED  Blank check operation failed.
 **********************************************************************************************************************/
fsp_err_t R_FLASH_BlankCheck (flash_ctrl_t * const p_api_ctrl,             /* PRQA S 1505 # Advisory R-8.7 */
                              uint32_t const       address,
                              uint32_t             num_bytes,
                              flash_result_t     * p_blank_check_result)   /* PRQA S 1330 # DP_MSR_R-8.3_UC1 */
{
    flash_instance_ctrl_t * p_ctrl = (flash_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    fsp_err_t               err    = FSP_SUCCESS;

#if (FLASH_CFG_PARAM_CHECKING_ENABLE == 1)
    err = r_flash_write_bc_parameter_checking(p_ctrl, address, num_bytes, false);
    FSP_ERROR_RETURN((err == FSP_SUCCESS), err);
    FSP_ASSERT(NULL != p_blank_check_result);
#endif

    p_ctrl->p_faci = flash_faci_get(address);

    if (address < DATA_FLASH_DATA_AREA_START) /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
    {
#if (FLASH_CFG_CODE_FLASH_PROGRAMMING_ENABLE == 1)
        uint32_t offset     = address - BSP_FEATURE_FLASH_CF_BANK_A_START;
        uint32_t start_page = offset / FLASH_CF_BLANK_CHECK_PAGE_SIZE;
        uint32_t end_page   = (offset + num_bytes + FLASH_CF_BLANK_CHECK_PAGE_SIZE - 1U) /
                              FLASH_CF_BLANK_CHECK_PAGE_SIZE;
        uint32_t num_pages = end_page - start_page;
        p_ctrl->current_operation = FLASH_BGO_OPERATION_NON_BGO;
        *p_blank_check_result     = FLASH_RESULT_BLANK;

        uint32_t bc_base = ((uint32_t) CODE_FLASH_BLANK_CHECK_AREA_START) +
                           (start_page * FLASH_CF_BLANK_CHECK_PAGE_SIZE);

        for (uint32_t page = 0U; page < num_pages; page++)
        {
            uint32_t status = *(volatile uint32_t const *) /* PRQA S 0303 # Advisory R-11.4 */
                              (bc_base + (page * FLASH_CF_BLANK_CHECK_PAGE_SIZE));
            if (0U == (status & FLASH_CF_BLANK_CHECK_BF_Msk))
            {
                *p_blank_check_result = FLASH_RESULT_NOT_BLANK;
                break;
            }
        }

#else
        FSP_PARAMETER_NOT_USED(p_ctrl);
        err = FSP_ERR_INVALID_ADDRESS;
#endif
    }
    else
    {
#if (FLASH_CFG_DATA_FLASH_PROGRAMMING_ENABLE == 1)
        err = flash_df_blank_check(p_ctrl, address, num_bytes, p_blank_check_result);
#else
        FSP_PARAMETER_NOT_USED(p_ctrl);
        err = FSP_ERR_INVALID_ADDRESS;
#endif
    }

    return err;
}

/*******************************************************************************************************************//**
 * Query the FLASH peripheral for its status. Implements @ref flash_api_t::statusGet.
 *
 * @param[in]  p_api_ctrl         Pointer to the flash instance control block.
 * @param[out] p_status           Pointer to the location that receives the flash status.
 *
 * @retval     FSP_SUCCESS        FLASH peripheral is ready to use.
 * @retval     FSP_ERR_ASSERTION  NULL provided for p_ctrl.
 * @retval     FSP_ERR_NOT_OPEN   The Flash API is not Open.
 **********************************************************************************************************************/
fsp_err_t R_FLASH_StatusGet (flash_ctrl_t * const p_api_ctrl, flash_status_t * const p_status) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
#if (FLASH_CFG_PARAM_CHECKING_ENABLE == 1)
    flash_instance_ctrl_t * p_ctrl = (flash_instance_ctrl_t *) p_api_ctrl;                     /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

    /* If null pointer return error. */
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_status);

    /* If control block is not open return error. */
    FSP_ERROR_RETURN(!(FLASH_OPEN != p_ctrl->opened), FSP_ERR_NOT_OPEN);
#else

    /* Eliminate warning if parameter checking is disabled. */
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
#endif

    /* Check all FACI sequencers in the table - if any is in P/E mode the peripheral is busy.
     * This avoids hardcoding R_FACI1_BASE and works regardless of how many sequencers the
     * device has. */
    bool busy = false;
    for (uint32_t faci_idx = 0U; faci_idx < FLASH_NUM_FACI; faci_idx++)
    {
        if ((g_flash_faci[faci_idx].p_reg->FENTRYR & FLASH_FENTRYR_PE_MODE_BITS) != 0U) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            busy = true;
            break;
        }
    }

    *p_status = busy ? FLASH_STATUS_BUSY : FLASH_STATUS_IDLE;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reset the FLASH peripheral. Implements @ref flash_api_t::reset.
 *
 * No attempt is made to check if the flash is busy before executing the reset since the assumption is that a reset will
 * terminate any existing operation.
 *
 * @param[in]  p_api_ctrl          Pointer to the flash instance control block.
 *
 * @retval     FSP_SUCCESS         Flash circuit successfully reset.
 * @retval     FSP_ERR_ASSERTION   NULL provided for p_ctrl.
 * @retval     FSP_ERR_NOT_OPEN    The control block is not open.
 * @retval     FSP_ERR_PE_FAILURE  Failed to enter or exit P/E mode.
 * @retval     FSP_ERR_TIMEOUT     Timed out waiting for the FCU to become ready.
 * @retval     FSP_ERR_CMD_LOCKED  FCU is in locked state, typically as a result of having received an illegal command.
 **********************************************************************************************************************/
fsp_err_t R_FLASH_Reset (flash_ctrl_t * const p_api_ctrl)                  /* PRQA S 1505 # Advisory R-8.7 */
{
    flash_instance_ctrl_t * p_ctrl = (flash_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    /* Eliminate warning if parameter checking is disabled. */
    FSP_PARAMETER_NOT_USED(p_ctrl);
#if (FLASH_CFG_PARAM_CHECKING_ENABLE)

    /* If null pointer return error. */
    FSP_ASSERT(NULL != p_ctrl);

    /* If control block not open return error. */
    FSP_ERROR_RETURN(FLASH_OPEN == p_ctrl->opened, FSP_ERR_NOT_OPEN);
#endif

    /* Reset the flash. */
    return flash_reset(p_ctrl);
}

/*******************************************************************************************************************//**
 * Indicate to the already open Flash API that the FCLK has changed. Implements @ref flash_api_t::updateFlashClockFreq.
 *
 * This could be the case if the application has changed the system clock, and therefore the FCLK. Failure to call this
 * function subsequent to changing the FCLK could result in damage to the flash macro.
 *
 * @param[in]  p_api_ctrl         Pointer to the flash instance control block.
 *
 * @retval     FSP_SUCCESS        Flash clock frequency updated.
 * @retval     FSP_ERR_IN_USE     Flash is busy with an on-going operation.
 * @retval     FSP_ERR_ASSERTION  NULL provided for p_ctrl
 * @retval     FSP_ERR_NOT_OPEN   Flash API has not yet been opened.
 **********************************************************************************************************************/
fsp_err_t R_FLASH_UpdateFlashClockFreq (flash_ctrl_t * const p_api_ctrl)   /* PRQA S 1505 # Advisory R-8.7 */
{
    flash_instance_ctrl_t * p_ctrl = (flash_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#if (FLASH_CFG_PARAM_CHECKING_ENABLE)
    fsp_err_t err = r_flash_common_parameter_checking(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
#endif

    /* Calculate timeout values */
    return flash_init(p_ctrl);
}

/*******************************************************************************************************************//**
 * Returns the information about the flash regions. Implements @ref flash_api_t::infoGet.
 *
 * @param[in]  p_api_ctrl         Pointer to the flash instance control block.
 * @param[out] p_info             Pointer to the structure that receives the flash region information.
 *
 * @retval     FSP_SUCCESS        Successfully retrieved the requested information.
 * @retval     FSP_ERR_NOT_OPEN   The control block is not open.
 * @retval     FSP_ERR_ASSERTION  NULL provided for p_ctrl or p_info.
 **********************************************************************************************************************/
fsp_err_t R_FLASH_InfoGet (flash_ctrl_t * const p_api_ctrl, flash_info_t * const p_info) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
#if FLASH_CFG_PARAM_CHECKING_ENABLE

    /* If null pointers return error. */
    FSP_ASSERT(NULL != p_api_ctrl);
    FSP_ASSERT(NULL != p_info);
    flash_instance_ctrl_t * p_ctrl = (flash_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

    /* If the flash api is not open return an error. */
    FSP_ERROR_RETURN(FLASH_OPEN == p_ctrl->opened, FSP_ERR_NOT_OPEN);
#else

    /* Eliminate warning if parameter checking is disabled. */
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
#endif

    /* Copy information about the code and data flash to the user structure. */
    p_info->code_flash = g_flash_code_region;
    p_info->data_flash = g_flash_data_region;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Releases any resources that were allocated by the Open() or any subsequent Flash operations. Implements
 * @ref flash_api_t::close.
 *
 * @param[in]  p_api_ctrl         Pointer to the flash instance control block.
 *
 * @retval     FSP_SUCCESS        Successful close.
 * @retval     FSP_ERR_NOT_OPEN   The control block is not open.
 * @retval     FSP_ERR_ASSERTION  NULL provided for p_ctrl.
 **********************************************************************************************************************/
fsp_err_t R_FLASH_Close (flash_ctrl_t * const p_api_ctrl)                  /* PRQA S 1505 # Advisory R-8.7 */
{
    flash_instance_ctrl_t * p_ctrl = (flash_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    /* Eliminate warning if parameter checking is disabled. */
    FSP_PARAMETER_NOT_USED(p_ctrl);
    fsp_err_t err = FSP_SUCCESS;
#if FLASH_CFG_PARAM_CHECKING_ENABLE

    /* If null pointer return error. */
    FSP_ASSERT(NULL != p_ctrl);

    /* If the flash api is not open return an error. */
    FSP_ERROR_RETURN(FLASH_OPEN == p_ctrl->opened, FSP_ERR_NOT_OPEN);
#endif

    /* Close the API */
    p_ctrl->opened = FLASH_CLOSE;

    /* Disable the flash ready interrupt only if it was assigned a valid vector. */
    if (FSP_INVALID_VECTOR != p_ctrl->p_cfg->irq)
    {
        R_BSP_IrqDisable(p_ctrl->p_cfg->irq);
    }

    /* Disable the FPSYS1 flash ready interrupt (FACI1, INTFL1ENDNM) if present and valid.
     * The FPSYS1 interrupt is supplied through the RH850 extended configuration; only devices
     * with a second flash sequencer (R_FACI1_BASE) compile this in. */
#if defined(R_FACI1_BASE)
    IRQn_Type irq1 = flash_get_fpsys1_irq(p_ctrl->p_cfg);
    if (FSP_INVALID_VECTOR != irq1)
    {
        R_BSP_IrqDisable(irq1);
    }
#endif

    return err;
}

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref flash_api_t::callbackSet.
 *
 * @param[in]  p_api_ctrl                  Pointer to the flash instance control block.
 * @param[in]  p_callback                  Pointer to the user callback function.
 * @param[in]  p_context                   Pointer to a user-defined context passed to the callback.
 * @param[in]  p_callback_memory           Pointer to memory for the callback argument structure (may be NULL).
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t R_FLASH_CallbackSet (flash_ctrl_t * const          p_api_ctrl,                           /* PRQA S 1505 # Advisory R-8.7 */
                               void (                      * p_callback)(flash_callback_args_t *), /* PRQA S 1336 # DP_MSR_R-8.2_UC1 */
                               void const * const            p_context,
                               flash_callback_args_t * const p_callback_memory)
{
    flash_instance_ctrl_t * p_ctrl = (flash_instance_ctrl_t *) p_api_ctrl;                         /* PRQA S 0316 # Advisory R-11.5 */
#if FLASH_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(FLASH_OPEN == p_ctrl->opened, FSP_ERR_NOT_OPEN);
#endif

    /* Store callback and context */
    p_ctrl->p_callback        = p_callback;
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Access window set is not supported on RH850. Implements @ref flash_api_t::accessWindowSet.
 *
 * @param[in]  p_api_ctrl                   Pointer to the flash instance control block.
 * @param[in]  start_addr               Start address of the access window (unused).
 * @param[in]  end_addr                 End address of the access window (unused).
 *
 * @retval     FSP_ERR_UNSUPPORTED      API not supported by RH850 FLASH.
 **********************************************************************************************************************/
fsp_err_t R_FLASH_AccessWindowSet (flash_ctrl_t * const p_api_ctrl, uint32_t const start_addr, uint32_t const end_addr) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
    FSP_PARAMETER_NOT_USED(start_addr);
    FSP_PARAMETER_NOT_USED(end_addr);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Access window clear is not supported on RH850. Implements @ref flash_api_t::accessWindowClear.
 *
 * @param[in]  p_api_ctrl                   Pointer to the flash instance control block.
 *
 * @retval     FSP_ERR_UNSUPPORTED      API not supported by RH850 FLASH.
 **********************************************************************************************************************/
fsp_err_t R_FLASH_AccessWindowClear (flash_ctrl_t * const p_api_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * ID code set is not supported on RH850. Implements @ref flash_api_t::idCodeSet.
 *
 * @param[in]  p_api_ctrl                   Pointer to the flash instance control block.
 * @param[in]  p_id_bytes               Pointer to the ID code bytes (unused).
 * @param[in]  mode                     ID code mode (unused).
 *
 * @retval     FSP_ERR_UNSUPPORTED      API not supported by RH850 FLASH.
 **********************************************************************************************************************/
fsp_err_t R_FLASH_IdCodeSet (flash_ctrl_t * const  p_api_ctrl, /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
                             uint8_t const * const p_id_bytes,
                             flash_id_code_mode_t  mode)
{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
    FSP_PARAMETER_NOT_USED(p_id_bytes);
    FSP_PARAMETER_NOT_USED(mode);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Startup area select is not supported on RH850. Implements @ref flash_api_t::startupAreaSelect.
 *
 * @param[in]  p_api_ctrl                   Pointer to the flash instance control block.
 * @param[in]  swap_type                Startup area swap type (unused).
 * @param[in]  is_temporary             Whether the swap is temporary (unused).
 *
 * @retval     FSP_ERR_UNSUPPORTED      API not supported by RH850 FLASH.
 **********************************************************************************************************************/
fsp_err_t R_FLASH_StartupAreaSelect (flash_ctrl_t * const      p_api_ctrl, /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
                                     flash_startup_area_swap_t swap_type,
                                     bool                      is_temporary)
{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
    FSP_PARAMETER_NOT_USED(swap_type);
    FSP_PARAMETER_NOT_USED(is_temporary);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * Bank swap is not supported on RH850 via this generic API. Implements @ref flash_api_t::bankSwap.
 *
 * @param[in]  p_api_ctrl                   Pointer to the flash instance control block.
 *
 * @retval     FSP_ERR_UNSUPPORTED      API not supported by RH850 FLASH.
 **********************************************************************************************************************/
fsp_err_t R_FLASH_BankSwap (flash_ctrl_t * const p_api_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    FSP_PARAMETER_NOT_USED(p_api_ctrl);

    return FSP_ERR_UNSUPPORTED;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup FLASH)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Writes one programming unit (write_size bytes) to the flash at the current destination address.
 *
 * @param[in]  p_ctrl              Pointer to the flash instance control block.
 * @param[in]  write_size          Number of bytes to program in this call.
 * @param[in]  timeout             Timeout loop count. A value of 0 selects BGO (interrupt-driven) completion.
 *
 * @retval     FSP_SUCCESS         Write completed successfully, or BGO write started successfully.
 * @retval     FSP_ERR_PE_FAILURE  Failed to enable P/E permissions.
 * @retval     FSP_ERR_TIMEOUT     Flash timed out during the write operation.
 **********************************************************************************************************************/
static fsp_err_t flash_write_data (flash_instance_ctrl_t * const p_ctrl, uint32_t write_size, uint32_t timeout)
{
    const flash_faci_t * p_faci = (const flash_faci_t *) p_ctrl->p_faci;
    fsp_err_t            err    = FSP_SUCCESS;

    /* Resolve the flash-ready interrupt owned by the active FACI (FACI0 or FACI1). */
    IRQn_Type irq = flash_active_irq(p_ctrl);

    if (timeout == 0U)
    {
        R_BSP_IrqDisable(irq);
    }

    /* Set block start address */
    p_faci->p_reg->FSADDR = p_ctrl->dest_end_address; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint32_t word_count = write_size >> 2U;
    uint8_t  unit_code  = (write_size == BSP_FEATURE_FLASH_DF_WRITE_SIZE) ?
                          FLASH_FACI_UNIT_CODE_DF : FLASH_FACI_UNIT_CODE_CF;

    /* Re-enable P/E permissions before the command; the hardware clears the protection
     * gates after every completed FACI command. Pass the active FACI descriptor so that
     * only the correct sequencer's gate is opened. */
    err = flash_pe_permission_enable(p_faci);
    if (FSP_SUCCESS != err)
    {
        /* Restore the FRDY interrupt. */
        if (0U == timeout)
        {
            R_BSP_IrqEnable(irq);
        }

        return err;
    }

    /* 1st access: Programming command (E8H) for both code and data flash. */
    *(volatile uint8_t *) &p_faci->p_cmd_area->FACI_CMD32 = FLASH_FACI_CMD_PROGRAM;      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* 2nd access: unit code (N). */
    *(volatile uint8_t *) &p_faci->p_cmd_area->FACI_CMD32 = unit_code;                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* 3rd..(N+2)th access: programming data in 4-byte units. */
    volatile uint32_t * p_src_word = (volatile uint32_t *) p_ctrl->source_start_address; /* PRQA S 0303, 3678 # Advisory R-11.4, Advisory R-8.13 */
    for (uint32_t word_idx = 0U; word_idx < word_count; word_idx++)
    {
        p_faci->p_cmd_area->FACI_CMD32 = *p_src_word;                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        p_src_word++;
    }

    /* Advance pointers by write_size bytes, decrement remaining count by 1 chunk */
    p_ctrl->source_start_address += write_size;
    p_ctrl->dest_end_address     += write_size;
    p_ctrl->operations_remaining--;

    /* Final access: D0H triggers command processing. */
    *(volatile uint8_t *) &p_faci->p_cmd_area->FACI_CMD32 = FLASH_FACI_CMD_FINAL; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait for FRDY if timeout supplied */
    if (timeout != 0U)
    {
        while (1U != p_faci->p_reg->FSTATR_b.FRDY) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            if (timeout == 0U)
            {
                return FSP_ERR_TIMEOUT;
            }

            timeout--;                 /* PRQA S 1338 # Advisory R-17.8 */
        }
    }
    else
    {
        /* Enable flash interrupts following write sequence. */
        R_BSP_IrqEnable(irq);
    }

    return FSP_SUCCESS;
}

#if (FLASH_CFG_CODE_FLASH_PROGRAMMING_ENABLE == 1) || (FLASH_CFG_DATA_FLASH_PROGRAMMING_ENABLE == 1)

/*******************************************************************************************************************//**
 * Checks the FACI status registers for errors after a flash operation and stops the flash on failure.
 *
 * @param[in]  p_ctrl              Pointer to the flash instance control block.
 * @param[in]  previous_error      Error code returned by the preceding operation; returned if not FSP_SUCCESS.
 * @param[in]  error_bits          FSTATR error bit mask to test for this operation.
 * @param[in]  return_error        Error code to return when a bit in error_bits is set.
 *
 * @retval     FSP_SUCCESS         Command completed successfully.
 * @retval     FSP_ERR_CMD_LOCKED  Flash entered command locked state.
 * @return     return_error / previous_error on failure (see parameters).
 **********************************************************************************************************************/
static fsp_err_t flash_check_errors (flash_instance_ctrl_t * const p_ctrl,
                                     fsp_err_t                     previous_error,
                                     uint32_t                      error_bits,
                                     fsp_err_t                     return_error)
{
    const flash_faci_t * p_faci = (const flash_faci_t *) p_ctrl->p_faci;
    fsp_err_t            err    = FSP_SUCCESS;

    if (1U == p_faci->p_reg->FASTAT_b.CMDLK)       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* If an illegal error occurred read and clear CFAE and DFAE in FASTAT. */
        if (1U == p_faci->p_reg->FSTATR_b.ILGLERR) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            p_faci->p_reg->FASTAT;                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            p_faci->p_reg->FASTAT = 0;             /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        }

        err = FSP_ERR_CMD_LOCKED;
    }

    /* If a programming error occurred return error. */
    if ((p_faci->p_reg->FSTATR & error_bits) != 0U) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        err = return_error;
    }

    /* Return the first error code that was encountered. */
    if (FSP_SUCCESS != previous_error)
    {
        err = previous_error;
    }

    if (FSP_SUCCESS != err)
    {
        /* Stop the flash and return the previous error. */
        (void) flash_stop(p_ctrl);
    }

    return err;
}

#endif

#if (FLASH_CFG_CODE_FLASH_PROGRAMMING_ENABLE == 1)

/*******************************************************************************************************************//**
 * Initiates the Code Flash write sequence for the R_FLASH_Write() function.
 *
 * @param[in]  p_ctrl                Pointer to the flash instance control block.
 *
 * @retval     FSP_SUCCESS           The write completed successfully.
 * @retval     FSP_ERR_PE_FAILURE    Failed to enter or exit Code Flash P/E mode.
 * @retval     FSP_ERR_CMD_LOCKED    Flash entered command locked state.
 * @retval     FSP_ERR_TIMEOUT       Flash timed out during write operation.
 * @retval     FSP_ERR_WRITE_FAILED  Flash write operation failed.
 **********************************************************************************************************************/
static fsp_err_t flash_cf_write (flash_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = flash_enter_pe_cf_mode(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Iterate through the number of data bytes. */
    while ((p_ctrl->operations_remaining != 0U) && (err == FSP_SUCCESS))
    {
        if (flash_faci_get(p_ctrl->dest_end_address) != p_ctrl->p_faci)
        {
            err = FSP_ERR_INVALID_SIZE;
            break;
        }

        err = flash_write_data(p_ctrl, BSP_FEATURE_FLASH_CF_WRITE_SIZE, p_ctrl->timeout_write_cf);
        err = flash_check_errors(p_ctrl,
                                 err,
                                 (uint32_t) (R_FACI0_FSTATR_PRGERR_Msk | R_FACI0_FSTATR_ILGLERR_Msk),
                                 FSP_ERR_WRITE_FAILED);
    }

    /* Return to read mode. */
    fsp_err_t pe_exit_err = flash_pe_mode_exit(p_ctrl);
    if (FSP_SUCCESS == err)
    {
        err = pe_exit_err;
    }

    /* Return status. */
    return err;
}

#endif

#if (FLASH_CFG_DATA_FLASH_PROGRAMMING_ENABLE == 1)

/*******************************************************************************************************************//**
 * Initiates the Data Flash write sequence for the R_FLASH_Write() function.
 *
 * @param[in]  p_ctrl                Pointer to the flash instance control block.
 *
 * @retval     FSP_SUCCESS           The write completed successfully, or the BGO write started successfully.
 * @retval     FSP_ERR_PE_FAILURE    Failed to enter or exit Data Flash P/E mode.
 * @retval     FSP_ERR_CMD_LOCKED    Flash entered command locked state.
 * @retval     FSP_ERR_TIMEOUT       Flash timed out during write operation.
 * @retval     FSP_ERR_WRITE_FAILED  Flash write operation failed.
 **********************************************************************************************************************/
static fsp_err_t flash_df_write (flash_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = flash_enter_pe_df_mode(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    uint32_t wait_count;

    /* If in BGO mode, exit here; remaining processing if any will be done in ISR */
    if (p_ctrl->p_cfg->data_flash_bgo == true)
    {
        p_ctrl->current_operation = FLASH_BGO_OPERATION_DF_BGO_WRITE;
        wait_count                = 0;
    }
    else
    {
        wait_count = p_ctrl->timeout_write_df;
    }

    do
    {
        if (flash_faci_get(p_ctrl->dest_end_address) != p_ctrl->p_faci)
        {
            err = FSP_ERR_INVALID_SIZE;
            break;
        }

        err = flash_write_data(p_ctrl, BSP_FEATURE_FLASH_DF_WRITE_SIZE, wait_count);
        if (p_ctrl->p_cfg->data_flash_bgo)
        {

            /* Errors will be handled in the error interrupt when using BGO. */
            return err;
        }

        err = flash_check_errors(p_ctrl, err, (uint32_t) R_FACI0_FSTATR_PRGERR_Msk, FSP_ERR_WRITE_FAILED);
    } while ((p_ctrl->operations_remaining != 0U) && (err == FSP_SUCCESS));

    /* Return to read mode. */
    fsp_err_t pe_exit_err = flash_pe_mode_exit(p_ctrl);
    if (FSP_SUCCESS == err)
    {
        err = pe_exit_err;
    }

    return err;
}

#endif

#if (FLASH_CFG_PARAM_CHECKING_ENABLE == 1)

/*******************************************************************************************************************//**
 * Performs the parameter checking required by the write and blank check functions.
 *
 * @param[in]  p_ctrl                   Pointer to the flash instance control block.
 * @param[in]  flash_address            The flash address to be written to or blank checked.
 * @param[in]  num_bytes                The number of bytes.
 * @param[in]  check_write              True to check parameters for a write; false for a blank check.
 *
 * @retval     FSP_SUCCESS              Parameter checking completed without error.
 * @retval     FSP_ERR_IN_USE           The Flash peripheral is busy with a prior on-going transaction.
 * @retval     FSP_ERR_NOT_OPEN         The Flash API is not Open.
 * @retval     FSP_ERR_ASSERTION        Null pointer
 * @retval     FSP_ERR_INVALID_SIZE     Number of bytes provided was not a multiple of the programming size or exceeded
 *                                      the maximum range.
 * @retval     FSP_ERR_INVALID_ADDRESS  Invalid address was input or address not on programming boundary.
 **********************************************************************************************************************/
static fsp_err_t r_flash_write_bc_parameter_checking (flash_instance_ctrl_t * const p_ctrl,
                                                      uint32_t                      flash_address,
                                                      uint32_t const                num_bytes,
                                                      bool                          check_write)
{
    /* Verify the control block is not null and is opened. Verify the flash isn't in use. */
    fsp_err_t err = r_flash_common_parameter_checking(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* If invalid number of bytes return error. */
    FSP_ERROR_RETURN((0 != num_bytes), FSP_ERR_INVALID_SIZE); /* PRQA S 1843 # DP_MSR_R-10.4_UC1 */

    uint32_t write_size;

    if (p_ctrl->p_cfg->data_flash_bgo == true)
    {
        FSP_ASSERT(NULL != p_ctrl->p_callback);
    }

    /* If invalid address or number of bytes return error. */
 #if (FLASH_CFG_CODE_FLASH_PROGRAMMING_ENABLE == 1)
    if (flash_address < DATA_FLASH_DATA_AREA_START)                           /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
    {
        uint32_t bank_offset = flash_cf_bank_offset(flash_address);
        FSP_ERROR_RETURN(bank_offset != UINT32_MAX, FSP_ERR_INVALID_ADDRESS); /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
        if (check_write)
        {
            /* Reject CF operations targeting the same bank the driver executes from. */
            uint32_t target_bank_start = flash_cf_bank_start(flash_address);
            FSP_ERROR_RETURN(target_bank_start != flash_cf_executing_bank_start(), FSP_ERR_INVALID_ADDRESS);
        }

        uint32_t bank_size = flash_cf_bank_size(flash_address);
        FSP_ERROR_RETURN((bank_offset + num_bytes) <= bank_size, FSP_ERR_INVALID_SIZE);
        write_size = BSP_FEATURE_FLASH_CF_WRITE_SIZE;
    }
    else
 #endif
    {
 #if (FLASH_CFG_DATA_FLASH_PROGRAMMING_ENABLE == 1)
        uint32_t start = DATA_FLASH_DATA_AREA_START;                                           /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
        uint32_t end   = DATA_FLASH_DATA_AREA_START + BSP_FEATURE_FLASH_DATA_FLASH_AREA0_SIZE; /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
        write_size = BSP_FEATURE_FLASH_DF_WRITE_SIZE;

  #if defined(BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START)
        if ((flash_address >= BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START) &&
            (flash_address < (BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START +
                              BSP_FEATURE_FLASH_DATA_FLASH_AREA1_SIZE)))
        {
            start = BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START;
            end   = start + BSP_FEATURE_FLASH_DATA_FLASH_AREA1_SIZE;
        }
        else
  #endif
        {
            FSP_ERROR_RETURN((flash_address >= start) && (flash_address < end), FSP_ERR_INVALID_ADDRESS);
        }

        FSP_ERROR_RETURN(((flash_address + num_bytes) <= end), FSP_ERR_INVALID_SIZE);

        /* FACI HW rule: Blank Check must NOT cross a Data Area boundary. */
  #if !defined(BSP_FEATURE_FLASH_USER_LOCKABLE_AREA_SIZE) || (BSP_FEATURE_FLASH_USER_LOCKABLE_AREA_SIZE == 0)
        if (!check_write)              /* blank check only - write is per-block so no cross-area issue */
        {
            FSP_ERROR_RETURN((flash_address + num_bytes) <= end, FSP_ERR_INVALID_SIZE);
        }
  #endif
 #else
        err = FSP_ERR_INVALID_ADDRESS;
 #endif
    }

    if (check_write)
    {
        FSP_ERROR_RETURN((flash_address & (write_size - 1U)) == 0U, FSP_ERR_INVALID_ADDRESS);
        FSP_ERROR_RETURN((num_bytes & (write_size - 1U)) == 0U, FSP_ERR_INVALID_SIZE);
    }

    return err;
}

#endif

#if (FLASH_CFG_PARAM_CHECKING_ENABLE == 1)

/*******************************************************************************************************************//**
 * Performs the common parameter checking required by top level API functions.
 *
 * @param[in]  p_ctrl             Pointer to the flash instance control block.
 *
 * @retval     FSP_SUCCESS        Parameter checking completed without error.
 * @retval     FSP_ERR_ASSERTION  Null pointer
 * @retval     FSP_ERR_NOT_OPEN   The flash module is not open.
 * @retval     FSP_ERR_IN_USE     The Flash peripheral is busy with a prior on-going transaction.
 **********************************************************************************************************************/
static fsp_err_t r_flash_common_parameter_checking (flash_instance_ctrl_t * const p_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    /* If null control block return error. */
    FSP_ASSERT(p_ctrl);

    /* If control block is not open return error. */
    FSP_ERROR_RETURN((FLASH_OPEN == p_ctrl->opened), FSP_ERR_NOT_OPEN);

    /* Check all FACI sequencers in the table for busy state.
     * This avoids hardcoding R_FACI1_BASE and works regardless of how many sequencers
     * the device has. */
    for (uint32_t faci_idx = 0U; faci_idx < FLASH_NUM_FACI; faci_idx++)
    {
        FSP_ERROR_RETURN((g_flash_faci[faci_idx].p_reg->FENTRYR & FLASH_FENTRYR_PE_MODE_BITS) == 0U, FSP_ERR_IN_USE); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    return FSP_SUCCESS;
}

#endif

#if (FLASH_CFG_DATA_FLASH_PROGRAMMING_ENABLE == 1)

/*******************************************************************************************************************//**
 * Performs the Data Flash blank check required by the R_FLASH_BlankCheck() function.
 *
 * @param[in]  p_ctrl                      Pointer to the flash instance control block.
 * @param[in]  address                     The start address of the range to blank check.
 * @param[in]  num_bytes                   The number of bytes to blank check.
 * @param[out] p_blank_check_result        Pointer to the location that receives the blank check result.
 *
 * @retval     FSP_SUCCESS                 Blank check completed (result in p_blank_check_result) or BGO blank
 *                                         check started successfully.
 * @retval     FSP_ERR_PE_FAILURE          Failed to enter P/E mode
 * @retval     FSP_ERR_CMD_LOCKED          Peripheral in command locked state.
 * @retval     FSP_ERR_TIMEOUT             Timed out waiting for the FCU to become ready.
 * @retval     FSP_ERR_BLANK_CHECK_FAILED  Blank check operation failed.
 **********************************************************************************************************************/
static fsp_err_t flash_df_blank_check (flash_instance_ctrl_t * const p_ctrl,
                                       uint32_t const                address,
                                       uint32_t                      num_bytes,
                                       flash_result_t              * p_blank_check_result)
{
    const flash_faci_t * p_faci = (const flash_faci_t *) p_ctrl->p_faci;

    /* This is a request to Blank check Data Flash */
    fsp_err_t err = flash_enter_pe_df_mode(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Start the blank check operation. In BGO mode the result is delivered via callback;
     * p_blank_check_result is set to FLASH_RESULT_BGO_ACTIVE and the function returns immediately.
     * Set the mode to incremental. */
    p_faci->p_reg->FBCCNT = 0x00U;                                                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set the start address for blank checking*/
    p_faci->p_reg->FSADDR = address;                                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Set the end address for blank checking*/
    p_faci->p_reg->FEADDR = (address + num_bytes) - 1U;                                 /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Issue two part Blank Check command*/
    *(volatile uint8_t *) &p_faci->p_cmd_area->FACI_CMD32 = FLASH_FACI_CMD_BLANK_CHECK; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    *(volatile uint8_t *) &p_faci->p_cmd_area->FACI_CMD32 = FLASH_FACI_CMD_FINAL;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* If in DF BGO mode, exit here; remaining processing if any will be done in ISR */
    if (p_ctrl->p_cfg->data_flash_bgo == true)
    {
        p_ctrl->current_operation = FLASH_BGO_OPERATION_DF_BGO_BLANKCHECK;
        *p_blank_check_result     = FLASH_RESULT_BGO_ACTIVE;

        return FSP_SUCCESS;
    }

    /* timeout_blank_check specifies the wait time for a 4 byte blank check,
     * num_bytes is divided by 4 and then multiplied to calculate the wait time for the entire operation*/

    /* Configure the timeout value. */
    uint32_t wait_count = (p_ctrl->timeout_blank_check * ((num_bytes >> 2) + 1U));

    /* Wait for the operation to complete or timeout. If timeout stop the module and return error. */

    /* Read FRDY bit until it has been set to 1 indicating that the current
     * operation is complete. */
    while (1U != p_faci->p_reg->FSTATR_b.FRDY) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Wait until FRDY is 1 unless timeout occurs. */
        if (wait_count == 0U)
        {
            err = FSP_ERR_TIMEOUT;
            break;
        }

        wait_count--;
    }

    /* Check the status of the Blank Check operation. */
    err = flash_check_errors(p_ctrl, err, 0, FSP_ERR_BLANK_CHECK_FAILED);

    /* Set the result to blank or not blank. */
    if (p_faci->p_reg->FBCSTAT == FLASH_FBCSTAT_NOT_BLANK) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        *p_blank_check_result = FLASH_RESULT_NOT_BLANK;
    }
    else
    {
        *p_blank_check_result = FLASH_RESULT_BLANK;
    }

    /* Return to read mode. */
    fsp_err_t pe_exit_err = flash_pe_mode_exit(p_ctrl);
    if (FSP_SUCCESS == err)
    {
        err = pe_exit_err;
    }

    /* Return status. */
    return err;
}

#endif

/*******************************************************************************************************************//**
 * Computes the operation timeout loop counts based on the current FCLK frequency.
 *
 * @param[in]  p_ctrl        Pointer to the flash instance control block.
 *
 * @retval     FSP_SUCCESS   Timeouts configured successfully.
 **********************************************************************************************************************/
static fsp_err_t flash_init (flash_instance_ctrl_t * p_ctrl)
{
    uint32_t flash_clock_freq_hz = R_FSP_SystemClockHzGet(FSP_PRIV_CLOCK_CLK_LSB);

    /* Round up the frequency to a whole number */
    uint32_t system_clock_freq_mhz = FLASH_CLOCK_ROUNDUP(flash_clock_freq_hz); /* PRQA S 3469 # Advisory D-4.9 */

    /* Each timeout below is derived from the worst-case operation time (in us) scaled by the
     * clock frequency and divided by the minimum cycles per timeout loop. */
    p_ctrl->timeout_write_cf =
        (uint32_t) (FLASH_MAX_WRITE_CF_US * system_clock_freq_mhz) / R_FLASH_CYCLES_MINIMUM_PER_TIMEOUT_LOOP;
    p_ctrl->timeout_write_df =
        (uint32_t) (FLASH_MAX_WRITE_DF_US * system_clock_freq_mhz) / R_FLASH_CYCLES_MINIMUM_PER_TIMEOUT_LOOP;
    p_ctrl->timeout_blank_check =
        (uint32_t) (FLASH_MAX_BLANK_CHECK_US * system_clock_freq_mhz) / R_FLASH_CYCLES_MINIMUM_PER_TIMEOUT_LOOP;
    p_ctrl->timeout_erase_df_block =
        (uint32_t) (FLASH_MAX_ERASE_DF_BLOCK_US * system_clock_freq_mhz) / R_FLASH_CYCLES_MINIMUM_PER_TIMEOUT_LOOP;
    p_ctrl->timeout_erase_cf_large_block =
        (uint32_t) (FLASH_MAX_ERASE_CF_LARGE_BLOCK_US * system_clock_freq_mhz) /
        R_FLASH_CYCLES_MINIMUM_PER_TIMEOUT_LOOP;
    p_ctrl->timeout_erase_cf_small_block =
        (uint32_t) (FLASH_MAX_ERASE_CF_SMALL_BLOCK_US * system_clock_freq_mhz) /
        R_FLASH_CYCLES_MINIMUM_PER_TIMEOUT_LOOP;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Erases the block at the source start address held in the control block.
 *
 * @param[in]  p_ctrl              Pointer to the flash instance control block.
 * @param[in]  block_size          Size of the block being erased (used to advance the address).
 * @param[in]  timeout             Timeout loop count. A value of 0 selects BGO (interrupt-driven) completion.
 *
 * @retval     FSP_SUCCESS         The erase completed successfully, or the BGO erase started successfully.
 * @retval     FSP_ERR_PE_FAILURE  Failed to enable P/E permissions.
 * @retval     FSP_ERR_TIMEOUT     The erase operation timed out.
 **********************************************************************************************************************/
static fsp_err_t flash_erase_block (flash_instance_ctrl_t * const p_ctrl, uint32_t block_size, uint32_t timeout)
{
    const flash_faci_t * p_faci = (const flash_faci_t *) p_ctrl->p_faci;

    /* Re-enable P/E permissions before each command; the hardware clears the protection
     * gates after every completed FACI command. Pass the active FACI descriptor so that
     * only the correct sequencer's gate is opened. */
    fsp_err_t err = flash_pe_permission_enable(p_faci);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Set block start address*/
    p_faci->p_reg->FSADDR = p_ctrl->source_start_address;                               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Issue two part Block Erase commands */
    *(volatile uint8_t *) &p_faci->p_cmd_area->FACI_CMD32 = FLASH_FACI_CMD_BLOCK_ERASE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    *(volatile uint8_t *) &p_faci->p_cmd_area->FACI_CMD32 = FLASH_FACI_CMD_FINAL;       /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    p_ctrl->source_start_address += block_size;
    p_ctrl->operations_remaining--;

    /* Wait until the operation has completed or timeout. If timeout stop the flash and return error. */

    /* Read FRDY bit until it has been set to 1 indicating that the current
     * operation is complete.*/
    if (timeout != 0U)
    {
        while (1U != p_faci->p_reg->FSTATR_b.FRDY) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            /* Wait until FRDY is 1 unless timeout occurs. */
            if (timeout == 0U)
            {
                return FSP_ERR_TIMEOUT;
            }

            timeout--;                 /* PRQA S 1338 # Advisory R-17.8 */
        }
    }

    return FSP_SUCCESS;
}

#if (FLASH_CFG_CODE_FLASH_PROGRAMMING_ENABLE == 1)

/*******************************************************************************************************************//**
 * Erases a specified number of Code Flash blocks.
 *
 * @param[in]  p_ctrl                Pointer to the flash instance control block.
 * @param[in]  block_address         The starting address of the first block to erase.
 * @param[in]  num_blocks            The number of blocks to erase.
 *
 * @retval     FSP_SUCCESS           Blocks erased successfully.
 * @retval     FSP_ERR_INVALID_ADDRESS  A block address fell in the gap between banks.
 * @retval     FSP_ERR_ERASE_FAILED  Status is indicating an erase error.
 * @retval     FSP_ERR_CMD_LOCKED    FCU is in locked state, typically as a result of having received
 *                                   an illegal command.
 * @retval     FSP_ERR_TIMEOUT       Timed out waiting for the FCU to become ready.
 * @retval     FSP_ERR_PE_FAILURE    Failed to enter or exit Code Flash P/E mode.
 **********************************************************************************************************************/
static fsp_err_t flash_cf_erase (flash_instance_ctrl_t * p_ctrl, uint32_t block_address, uint32_t num_blocks)
{
    /* Set current operation parameters */
    p_ctrl->source_start_address = block_address;
    p_ctrl->operations_remaining = num_blocks;

    /* p_faci already set by caller (R_FLASH_Erase). */

    fsp_err_t err = flash_enter_pe_cf_mode(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    uint32_t wait_count;
    uint32_t block_size;

    while ((p_ctrl->operations_remaining != 0U) && (FSP_SUCCESS == err)) /* PRQA S 0771 # Advisory R-15.4 */
    {
        uint32_t bank_offset = flash_cf_bank_offset(p_ctrl->source_start_address);

        if (flash_faci_get(p_ctrl->source_start_address) != p_ctrl->p_faci)
        {
            err = FSP_ERR_INVALID_SIZE;
            break;
        }

        /* Reject addresses that fall in the gap between banks. */
        if (UINT32_MAX == bank_offset) /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
        {
            err = FSP_ERR_INVALID_ADDRESS;
            break;
        }

        if (bank_offset < BSP_FEATURE_FLASH_CF_REGION0_SIZE)
        {
            wait_count = p_ctrl->timeout_erase_cf_small_block;
            block_size = BSP_FEATURE_FLASH_CF_REGION0_BLOCK_SIZE;
        }
        else
        {
            wait_count = p_ctrl->timeout_erase_cf_large_block;
            block_size = BSP_FEATURE_FLASH_CF_REGION1_BLOCK_SIZE;
        }

        err = flash_erase_block(p_ctrl, block_size, wait_count);
        err = flash_check_errors(p_ctrl,
                                 err,
                                 (uint32_t) (R_FACI0_FSTATR_ERSERR_Msk | R_FACI0_FSTATR_ILGLERR_Msk),
                                 FSP_ERR_ERASE_FAILED);
    }

    /* Return to read mode. */
    fsp_err_t pe_exit_err = flash_pe_mode_exit(p_ctrl);
    if (FSP_SUCCESS == err)
    {
        err = pe_exit_err;
    }

    return err;
}

#endif

#if (FLASH_CFG_DATA_FLASH_PROGRAMMING_ENABLE == 1)

/*******************************************************************************************************************//**
 * Erases a specified number of Data Flash blocks, switching FACI sequencers when the range crosses a
 * Data Area boundary (FACI0 -> FACI1 on U2Ax). Only one sequencer is in P/E mode at a time.
 *
 * @param[in]  p_ctrl                Pointer to the flash instance control block.
 * @param[in]  block_address         The starting address of the first block to erase.
 * @param[in]  num_blocks            The number of blocks to erase.
 *
 * @retval     FSP_SUCCESS           Blocks erased successfully (non-BGO), or the BGO erase started successfully.
 * @retval     FSP_ERR_ERASE_FAILED  Status is indicating an erase error.
 * @retval     FSP_ERR_CMD_LOCKED    FCU is in locked state, typically as a result of having received
 *                                   an illegal command.
 * @retval     FSP_ERR_TIMEOUT       Timed out waiting for the FCU to become ready.
 * @retval     FSP_ERR_PE_FAILURE    Failed to enter or exit P/E mode.
 **********************************************************************************************************************/
static fsp_err_t flash_df_erase (flash_instance_ctrl_t * p_ctrl, uint32_t block_address, uint32_t num_blocks)
{
    /* Set current operation parameters */
    p_ctrl->source_start_address = block_address;
    p_ctrl->operations_remaining = num_blocks;

    /* p_faci already set by caller (R_FLASH_Erase) for the starting address. */

    fsp_err_t err = flash_enter_pe_df_mode(p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* If in BGO mode, exit here; remaining processing if any will be done in ISR */
    uint32_t wait_count;
    if (p_ctrl->p_cfg->data_flash_bgo)
    {
        p_ctrl->current_operation = FLASH_BGO_OPERATION_DF_BGO_ERASE;
        wait_count                = 0;
    }
    else
    {
        wait_count = p_ctrl->timeout_erase_df_block;
    }

    do                                 /* PRQA S 0771 # Advisory R-15.4 */
    {
 #if defined(R_FACI1_BASE) && defined(BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START)

        /* Re-bind the correct FACI for the current block address.
         * Data Area 0 uses FACI0; Data Area 1 uses FACI1 on U2Ax.
         * When crossing the area boundary in non-BGO mode, exit P/E mode on the
         * current sequencer, then enter P/E mode on the new one. Only one FACI
         * is in P/E mode at a time. */
        const flash_faci_t * p_faci_next = flash_faci_get(p_ctrl->source_start_address);
        if (p_faci_next != (const flash_faci_t *) p_ctrl->p_faci)
        {
            /* Exit P/E mode on the current sequencer. */
            fsp_err_t exit_err = flash_pe_mode_exit(p_ctrl);
            if (FSP_SUCCESS != exit_err)
            {
                err = exit_err;
                break;
            }

            /* Switch to the new sequencer and enter its P/E mode. */
            p_ctrl->p_faci = p_faci_next;
            err            = flash_enter_pe_df_mode(p_ctrl);
            if (FSP_SUCCESS != err)
            {
                break;
            }
        }
 #endif

        err = flash_erase_block(p_ctrl, BSP_FEATURE_FLASH_DF_BLOCK_SIZE, wait_count);
        if (p_ctrl->p_cfg->data_flash_bgo)
        {
            return err;
        }

        err = flash_check_errors(p_ctrl, err, (uint32_t) R_FACI0_FSTATR_ERSERR_Msk, FSP_ERR_ERASE_FAILED);
    } while ((p_ctrl->operations_remaining != 0U) && (err == FSP_SUCCESS));

    /* Return to read mode. */
    fsp_err_t pe_exit_err = flash_pe_mode_exit(p_ctrl);
    if (FSP_SUCCESS == err)
    {
        err = pe_exit_err;
    }

    return err;
}

#endif

/*******************************************************************************************************************//**
 * Switches the peripheral from Code Flash or Data Flash P/E mode back to Read mode on every FACI sequencer
 * that is still in P/E mode.
 *
 * @param[in]  p_ctrl              Pointer to the flash instance control block.
 *
 * @retval     FSP_SUCCESS         Successfully exited P/E mode.
 * @retval     FSP_ERR_PE_FAILURE  Failed to exit P/E mode.
 * @retval     FSP_ERR_CMD_LOCKED  Flash entered command locked state.
 **********************************************************************************************************************/
static fsp_err_t flash_pe_mode_exit (flash_instance_ctrl_t * const p_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    const flash_faci_t * p_faci     = (const flash_faci_t *) p_ctrl->p_faci;
    fsp_err_t            err        = FSP_SUCCESS;
    uint32_t             pe_mode    = p_faci->p_reg->FENTRYR;              /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    uint32_t             wait_count = FLASH_FRDY_CMD_TIMEOUT;

    /* Transition to Read mode */
    p_faci->p_reg->FENTRYR = FLASH_FENTRYR_READ_MODE;                      /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait until the flash is in read mode or timeout. If timeout return error. */
    /* Read FENTRYR until it has been set to 0x0000 indicating that successfully exited P/E mode.*/
    while (0U != p_faci->p_reg->FENTRYR)                                   /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Wait until FENTRYR is 0x0000 unless timeout occurs. */
        if (wait_count == 0U)
        {
            /* If FENTRYR is not set after max timeout, FSP_ERR_PE_FAILURE*/
            err = FSP_ERR_PE_FAILURE;
            break;
        }

        wait_count--;
    }

    /* Also exit PE mode on any other sequencer that may still be in PE mode. */
    for (uint32_t faci_idx = 0U; faci_idx < FLASH_NUM_FACI; faci_idx++)
    {
        if (&g_flash_faci[faci_idx] == p_faci)
        {
            continue;                                                                   /* already exited above */
        }

        if ((g_flash_faci[faci_idx].p_reg->FENTRYR & FLASH_FENTRYR_PE_MODE_BITS) != 0U) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            g_flash_faci[faci_idx].p_reg->FENTRYR = FLASH_FENTRYR_READ_MODE;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            wait_count = FLASH_FRDY_CMD_TIMEOUT;
            while (0U != g_flash_faci[faci_idx].p_reg->FENTRYR)                         /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            {
                if (wait_count == 0U)
                {
                    if (FSP_SUCCESS == err)
                    {
                        err = FSP_ERR_PE_FAILURE;
                    }

                    break;
                }

                wait_count--;
            }
        }
    }

    /* Synchronize so subsequent reads return the newly programmed values. */
    __SYNCP();                         /* PRQA S 3469 # Advisory D-4.9 */

    /* If the device is coming out of code flash P/E mode restore the flash cache state. */
    if (FLASH_FENTRYR_CF_PE_MODE == pe_mode)
    {
        RH850_ICache_Clear();
        R_BSP_InstructionCacheEnable();

        /* Re-synchronize after re-enabling the cache to discard stale lines. */
        __SYNCP();                           /* PRQA S 3469 # Advisory D-4.9 */
        volatile uint8_t dummy_read = *(volatile uint8_t const *) CODE_FLASH_START;
        (void) dummy_read;
        __SYNCP();                           /* PRQA S 3469 # Advisory D-4.9 */
    }

    /* If a command locked state was detected earlier, then return that error. */
    if (0U != p_faci->p_reg->FASTAT_b.CMDLK) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        err = FSP_ERR_CMD_LOCKED;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Resets the Flash peripheral, stopping any ongoing operation and clearing command-lock on every FACI.
 *
 * @param[in]  p_ctrl              Pointer to the flash instance control block.
 *
 * @retval     FSP_SUCCESS         Reset completed.
 * @retval     FSP_ERR_PE_FAILURE  Failed to enter or exit P/E mode.
 * @retval     FSP_ERR_TIMEOUT     Timed out waiting for the FCU to become ready.
 * @retval     FSP_ERR_CMD_LOCKED  FCU is in locked state, typically as a result of having received an illegal command.
 **********************************************************************************************************************/
static fsp_err_t flash_reset (flash_instance_ctrl_t * p_ctrl)
{
    if (p_ctrl->p_cfg->data_flash_bgo)
    {
        R_BSP_IrqDisable(p_ctrl->p_cfg->irq);
#if defined(R_FACI1_BASE)
        IRQn_Type irq1 = flash_get_fpsys1_irq(p_ctrl->p_cfg);
        if (FSP_INVALID_VECTOR != irq1)
        {
            R_BSP_IrqDisable(irq1);
        }
#endif
    }

    /* Ensure p_faci is valid for reset - default to FACI0 if not yet set. */
    if (NULL == p_ctrl->p_faci)
    {
        p_ctrl->p_faci = &g_flash_faci[0];
    }

    const flash_faci_t * p_faci = (const flash_faci_t *) p_ctrl->p_faci;
    fsp_err_t            err    = FSP_SUCCESS;

    /* If not in PE mode enter PE mode. */
    if (p_faci->p_reg->FENTRYR == 0x0000U) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        err = flash_enter_pe_df_mode(p_ctrl);
        if (FSP_SUCCESS != err)
        {
            /* Cannot proceed with stop/clear/exit if PE mode entry failed. */
            p_ctrl->current_operation = FLASH_BGO_OPERATION_NON_BGO;

            return err;
        }
    }

    /* Issue a Flash Stop to stop any ongoing operation on the active sequencer. */
    fsp_err_t stop_err = flash_stop(p_ctrl);
    if (FSP_SUCCESS == err)
    {
        err = stop_err;
    }

    /* Issue a status clear to clear the locked-command state on the active sequencer. */
    fsp_err_t clear_err = flash_status_clear(p_ctrl);
    if (FSP_SUCCESS == err)
    {
        err = clear_err;
    }

    /* On multi-FACI devices, stop and clear any additional FACI that is still command-locked. */
    {
        const flash_faci_t * p_active = (const flash_faci_t *) p_ctrl->p_faci;
        for (uint32_t faci_idx = 0U; faci_idx < FLASH_NUM_FACI; faci_idx++)
        {
            if (&g_flash_faci[faci_idx] == p_active)
            {
                continue;                                           /* already handled above */
            }

            if (0U != g_flash_faci[faci_idx].p_reg->FASTAT_b.CMDLK) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            {
                p_ctrl->p_faci = &g_flash_faci[faci_idx];
                fsp_err_t stop_i  = flash_stop(p_ctrl);
                fsp_err_t clear_i = flash_status_clear(p_ctrl);
                if (FSP_SUCCESS == err)
                {
                    err = (FSP_SUCCESS != stop_i) ? stop_i : clear_i;
                }
            }
        }

        p_ctrl->p_faci = p_active;
    }

    /* Transition back to Read mode (flash_pe_mode_exit loops over all FACI). */
    fsp_err_t pe_exit_err = flash_pe_mode_exit(p_ctrl);
    if (FSP_SUCCESS == err)
    {
        err = pe_exit_err;
    }

    /* Cancel any in progress background operation. */
    p_ctrl->current_operation = FLASH_BGO_OPERATION_NON_BGO;

    p_ctrl->p_faci = &g_flash_faci[0];

    return err;
}

/*******************************************************************************************************************//**
 * Force-stops the flash during an ongoing operation on the active FACI sequencer.
 *
 * @param[in]  p_ctrl              Pointer to the flash instance control block.
 *
 * @retval     FSP_SUCCESS         Successful stop.
 * @retval     FSP_ERR_TIMEOUT     Timeout executing flash_stop.
 * @retval     FSP_ERR_CMD_LOCKED  Peripheral in command locked state.
 **********************************************************************************************************************/
static fsp_err_t flash_stop (flash_instance_ctrl_t * const p_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    const flash_faci_t * p_faci     = (const flash_faci_t *) p_ctrl->p_faci;
    volatile uint32_t    wait_count = FLASH_FRDY_CMD_TIMEOUT;

    *(volatile uint8_t *) &p_faci->p_cmd_area->FACI_CMD32 = (uint8_t) FLASH_FACI_CMD_FORCED_STOP; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    while (1U != p_faci->p_reg->FSTATR_b.FRDY)                                                    /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        if (wait_count == 0U)
        {
            return FSP_ERR_TIMEOUT;
        }

        wait_count--;                        /* PRQA S 3387 # Advisory R-13.3 */
    }

    if (0U != p_faci->p_reg->FASTAT_b.CMDLK) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        return FSP_ERR_CMD_LOCKED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Clears the command-locked state on the active FACI sequencer.
 *
 * @param[in]  p_ctrl              Pointer to the flash instance control block.
 *
 * @retval     FSP_SUCCESS         Command-locked state cleared.
 * @retval     FSP_ERR_TIMEOUT     Timeout executing the status clear command.
 * @retval     FSP_ERR_CMD_LOCKED  Peripheral in command locked state.
 **********************************************************************************************************************/
static fsp_err_t flash_status_clear (flash_instance_ctrl_t * const p_ctrl) /* PRQA S 3673 # Advisory R-8.13 */
{
    const flash_faci_t * p_faci = (const flash_faci_t *) p_ctrl->p_faci;

    /* Timeout counter. */
    volatile uint32_t wait_count = FLASH_FRDY_CMD_TIMEOUT;

    /*Issue stop command to flash command area*/
    *(volatile uint8_t *) &p_faci->p_cmd_area->FACI_CMD32 = (uint8_t) FLASH_FACI_CMD_STATUS_CLEAR; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Read FRDY bit until it has been set to 1 indicating that the current
     * operation is complete.*/
    while (1U != p_faci->p_reg->FSTATR_b.FRDY)                                                     /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Wait until FRDY is 1 unless timeout occurs. */
        if (wait_count == 0U)
        {

            /* This should not happen normally; FRDY is set within a few cycles of a stop command. */
            return FSP_ERR_TIMEOUT;
        }

        wait_count--;                        /* PRQA S 3387 # Advisory R-13.3 */
    }

    /*Check that Command Lock bit is cleared*/
    if (0U != p_faci->p_reg->FASTAT_b.CMDLK) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        return FSP_ERR_CMD_LOCKED;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * FLASH ready interrupt routine.
 *
 * Implements the FLASH ready (processing-end) ISR. It clears the interrupt request source, advances or completes
 * the in-progress BGO operation, and, when the operation completes, exits P/E mode and calls the user callback
 * with the relevant event.
 **********************************************************************************************************************/
BSP_INTERRUPT_ATTRIBUTE void fcu_frdyi_isr (void) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    FSP_CONTEXT_SAVE
    bool                    operation_completed = false;
    flash_event_t           event               = FLASH_EVENT_ERR_FAILURE;
    IRQn_Type               irq                 = R_FSP_CurrentIrqGet();
    flash_instance_ctrl_t * p_ctrl              = (flash_instance_ctrl_t *) R_FSP_IsrContextGet(irq); /* PRQA S 0316 # Advisory R-11.5 */

    /* Clear the Interrupt Request*/
    R_BSP_IrqStatusClear(irq);

    /* Use the FACI that was active when the BGO operation was started. */
    const flash_faci_t * p_faci = (const flash_faci_t *) p_ctrl->p_faci;

    /* Continue the current operation. If unknown operation set callback event to failure. */
    if (FLASH_BGO_OPERATION_DF_BGO_WRITE == p_ctrl->current_operation)
    {
        if ((p_faci->p_reg->FSTATR & (R_FACI0_FSTATR_PRGERR_Msk | R_FACI0_FSTATR_ILGLERR_Msk)) != 0U) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            (void) flash_reset(p_ctrl);
            event               = FLASH_EVENT_ERR_FAILURE;
            operation_completed = true;
        }
        /* If there are still bytes to write */
        else if (p_ctrl->operations_remaining != 0U)
        {
            fsp_err_t err = flash_write_data(p_ctrl, BSP_FEATURE_FLASH_DF_WRITE_SIZE, 0);
            if (FSP_SUCCESS != err)
            {
                (void) flash_reset(p_ctrl);
                event               = FLASH_EVENT_ERR_FAILURE;
                operation_completed = true;
            }
        }
        /*Done writing all bytes*/
        else
        {
            event               = FLASH_EVENT_WRITE_COMPLETE;
            operation_completed = true;
        }
    }
    else if (FLASH_BGO_OPERATION_DF_BGO_ERASE == p_ctrl->current_operation)
    {
        if ((p_faci->p_reg->FSTATR & (R_FACI0_FSTATR_ERSERR_Msk | R_FACI0_FSTATR_ILGLERR_Msk)) != 0U) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            (void) flash_reset(p_ctrl);
            event               = FLASH_EVENT_ERR_FAILURE;
            operation_completed = true;
        }
        else if (p_ctrl->operations_remaining != 0U)
        {
            fsp_err_t err = FSP_SUCCESS;

#if defined(R_FACI1_BASE) && defined(BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START)

            /* Check whether the next block belongs to a different FACI sequencer */
            const flash_faci_t * p_faci_next = flash_faci_get(p_ctrl->source_start_address);
            if ((FSP_SUCCESS == err) && (p_faci_next != p_faci))
            {
                /* Exit P/E mode on the current sequencer before switching. */
                err = flash_pe_mode_exit(p_ctrl);

                if (FSP_SUCCESS == err)
                {
                    /* Switch to the new sequencer and enter its P/E mode.
                     * flash_enter_pe_df_mode() enables the new FACI's ready interrupt
                     * (fpsys1_irq for FACI1) so the next completion fires the correct vector. */
                    p_ctrl->p_faci = p_faci_next;
                    p_faci         = p_faci_next;
                    err            = flash_enter_pe_df_mode(p_ctrl);
                }
            }
#endif
            if (FSP_SUCCESS == err)
            {
                err = flash_erase_block(p_ctrl, BSP_FEATURE_FLASH_DF_BLOCK_SIZE, 0);
            }

            if (FSP_SUCCESS != err)
            {
                (void) flash_reset(p_ctrl);
                event               = FLASH_EVENT_ERR_FAILURE;
                operation_completed = true;
            }
        }
        else
        {
            event               = FLASH_EVENT_ERASE_COMPLETE;
            operation_completed = true;
        }
    }
    else if (FLASH_BGO_OPERATION_DF_BGO_BLANKCHECK == p_ctrl->current_operation)
    {
        /* Blank check is a single operation */
        operation_completed = true;
        if (p_faci->p_reg->FBCSTAT == FLASH_FBCSTAT_NOT_BLANK) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
        {
            event = FLASH_EVENT_NOT_BLANK;
        }
        else
        {
            event = FLASH_EVENT_BLANK;
        }
    }
    else
    {
        /* No BGO operation is in progress (FLASH_BGO_OPERATION_NON_BGO). */
        operation_completed = false;
    }

    /* If the current operation has completed exit P/E mode, release the software lock and call the user callback if used. */
    if (operation_completed == true)
    {
        /* finished current operation. Exit P/E mode */
        fsp_err_t pe_exit_err = flash_pe_mode_exit(p_ctrl);
        if (FSP_SUCCESS != pe_exit_err)
        {
            event = FLASH_EVENT_ERR_FAILURE;
        }

        /* Release lock and Set current state to Idle*/
        p_ctrl->current_operation = FLASH_BGO_OPERATION_NON_BGO;

        /* Set data to identify callback to user, then call user callback. */
        r_flash_call_callback(p_ctrl, event);
    }

    FSP_CONTEXT_RESTORE
}

/*******************************************************************************************************************//**
 * Calls the user callback.
 *
 * @param[in]  p_ctrl     Pointer to the flash instance control block.
 * @param[in]  event      Event code passed to the user callback.
 **********************************************************************************************************************/
static void r_flash_call_callback (flash_instance_ctrl_t * p_ctrl, flash_event_t event) /* PRQA S 3673 # Advisory R-8.13 */
{
    flash_callback_args_t args;

    /* Store callback arguments in memory provided by user if available.  This allows callback arguments to be
     * stored in non-secure memory so they can be accessed by a non-secure callback function. */
    flash_callback_args_t * p_args = p_ctrl->p_callback_memory;
    if (NULL == p_args)
    {
        /* Store on stack */
        p_args = &args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args;
    }

    p_args->event     = event;
    p_args->p_context = p_ctrl->p_context;

    /* Call the user callback. */
    if (NULL != p_ctrl->p_callback)
    {
        p_ctrl->p_callback(p_args);
    }

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * Switches the peripheral to P/E mode for Data Flash on the active FACI sequencer.
 *
 * @param[in]  p_ctrl              Pointer to the flash instance control block.
 *
 * @retval     FSP_SUCCESS         Successfully entered Data Flash P/E mode.
 * @retval     FSP_ERR_PE_FAILURE  Failed to enter Data Flash P/E mode.
 **********************************************************************************************************************/
static fsp_err_t flash_enter_pe_df_mode (flash_instance_ctrl_t * const p_ctrl)
{
    const flash_faci_t * p_faci = (const flash_faci_t *) p_ctrl->p_faci;

    /* Ensure P/E protection gates are open before mode transition. Pass the active FACI
     * descriptor so that only the correct sequencer's FHVE gate is opened. */
    fsp_err_t err = flash_pe_permission_enable(p_faci);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* If BGO mode is enabled and interrupts are being used then enable interrupts. */
    if (p_ctrl->p_cfg->data_flash_bgo == true)
    {
        /* We are supporting Flash Rdy interrupts for Data Flash operations. Enable the ready
         * interrupt owned by the active FACI (FACI0 or FACI1). */
        R_BSP_IrqEnable(flash_active_irq(p_ctrl));
    }

    p_faci->p_reg->FENTRYR = FLASH_FENTRYR_TRANSITION_TO_DF_PE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    volatile uint32_t wait_count = FLASH_FRDY_CMD_TIMEOUT;

    /* Wait for the operation to complete or timeout. If timeout return error. */
    /* Read FENTRYR until it has been set to 0x0080 indicating that we have successfully entered P/E mode.*/
    while (FLASH_FENTRYR_DF_PE_MODE != p_faci->p_reg->FENTRYR) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Wait until FENTRYR is 0x0080 unless timeout occurs. */
        if (wait_count == 0U)
        {

            /* if FENTRYR is not set after max timeout return an error. */
            return FSP_ERR_PE_FAILURE;
        }

        wait_count--;                  /* PRQA S 3387 # Advisory R-13.3 */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Enables the flash P/E permissions required before issuing FACI program/erase commands.
 *
 * Sequence:
 *  1. Request software flash write enable (FLMDCNT.SFWE = 1).
 *  2. Poll FPMON.SFWE on the active sequencer until set; FHVE writes are only accepted once it is set.
 *  3. Open only this sequencer's FHVE3FPn and FHVE15FPn protection gates.
 *  4. Dummy-read to flush the peripheral bus write.
 *
 * @param[in]  p_faci              Pointer to the active FACI sequencer descriptor.
 *
 * @retval     FSP_SUCCESS         P/E permissions enabled successfully.
 * @retval     FSP_ERR_PE_FAILURE  Timed out waiting for FPMON.SFWE to be set.
 **********************************************************************************************************************/
static fsp_err_t flash_pe_permission_enable (const flash_faci_t * p_faci)
{
    /* Request software flash write enable (FLMDCNT.SFWE = 1). */
    R_FLMD->FLMDCNT_b.SFWE = FLASH_FLMDCNT_SFWE_ENABLE_BIT; /* PRQA S 0306, 0662 # Advisory R-11.4, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Wait until FPMON.SFWE on the active sequencer reflects the FLMDCNT write.
     * FHVE register writes are silently rejected if FPMON.SFWE is still 0. */
    uint32_t wait = FLASH_FRDY_CMD_TIMEOUT;
    while (0U == p_faci->p_reg->FPMON_b.SFWE)               /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        if (0U == wait)
        {
            return FSP_ERR_PE_FAILURE;
        }

        wait--;
    }

    /* Open only this sequencer's FHVE protection gate (bit 0 of each register).
     * Other sequencers' gates (and non-existent ones such as FP1 on U2Bx/U5L4)
     * are never touched. A dummy read flushes the write to the peripheral bus. */
    *p_faci->p_fhve3  = FLASH_FHVE_CNT_ENABLE;
    *p_faci->p_fhve15 = FLASH_FHVE_CNT_ENABLE;
    volatile uint32_t dummy = *p_faci->p_fhve15;
    FSP_PARAMETER_NOT_USED(dummy);

    return FSP_SUCCESS;
}

#if (FLASH_CFG_CODE_FLASH_PROGRAMMING_ENABLE == 1)

/*******************************************************************************************************************//**
 * Switches the peripheral to P/E mode for Code Flash on the active FACI sequencer.
 *
 * @param[in]  p_ctrl              Pointer to the flash instance control block.
 *
 * @retval     FSP_SUCCESS         Successfully entered Code Flash P/E mode.
 * @retval     FSP_ERR_PE_FAILURE  Failed to enter Code Flash P/E mode.
 **********************************************************************************************************************/
static fsp_err_t flash_enter_pe_cf_mode (flash_instance_ctrl_t * const p_ctrl)
{
    const flash_faci_t * p_faci = (const flash_faci_t *) p_ctrl->p_faci;

    /* Ensure P/E protection gates are open before mode transition. Pass the active FACI
     * descriptor so that only the correct sequencer's FHVE gate is opened. */
    fsp_err_t err = flash_pe_permission_enable(p_faci);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* If interrupts are being used then disable interrupts. */
    if (p_ctrl->p_cfg->data_flash_bgo == true)
    {
        /* We are not supporting Flash Rdy interrupts for Code Flash operations. Disable the ready
         * interrupt owned by the active FACI (FACI0 or FACI1). */
        R_BSP_IrqDisable(flash_active_irq(p_ctrl));
    }

    /* Enter code flash PE mode */
    p_faci->p_reg->FENTRYR = FLASH_FENTRYR_TRANSITION_TO_CF_PE; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    volatile uint32_t wait_count = FLASH_FRDY_CMD_TIMEOUT;

    /* Wait for the operation to complete or timeout. If timeout return error. */
    /* Read FENTRYR until it has been set to 0x0001 indicating that we have successfully entered CF P/E mode.*/
    while (FLASH_FENTRYR_CF_PE_MODE != p_faci->p_reg->FENTRYR) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Wait until FENTRYR is 0x0001UL unless timeout occurs. */
        if (wait_count == 0U)
        {

            /* if FENTRYR is not set after max timeout, FSP_ERR_PE_FAILURE*/
            return FSP_ERR_PE_FAILURE;
        }

        wait_count--;                  /* PRQA S 3387 # Advisory R-13.3 */
    }

    return err;
}

/*******************************************************************************************************************//**
 * Returns the Code Flash bank descriptor that contains 'address', or NULL if the address is in no bank.
 *
 * @param[in]  address   Code Flash address to look up.
 *
 * @return     Pointer to the matching bank descriptor, or NULL if the address is in no bank.
 **********************************************************************************************************************/
static const flash_cf_bank_t * flash_cf_bank_find (uint32_t address)
{
    for (uint32_t bank_idx = 0U; bank_idx < FLASH_CF_NUM_BANKS; bank_idx++)
    {
        if ((address >= g_flash_cf_banks[bank_idx].start) &&
            (address < (g_flash_cf_banks[bank_idx].start + g_flash_cf_banks[bank_idx].length_bytes)))
        {
            return &g_flash_cf_banks[bank_idx];
        }
    }

    return NULL;
}

/*******************************************************************************************************************//**
 * Calculates the offset within a Code Flash bank for a given address.
 *
 * @param[in]  address   Code Flash address to look up.
 *
 * @return     Offset of the address within its bank, or UINT32_MAX if the address is in no bank.
 **********************************************************************************************************************/
static inline uint32_t flash_cf_bank_offset (uint32_t address)
{
    const flash_cf_bank_t * p_bank = flash_cf_bank_find(address);

    return (NULL != p_bank) ? (address - p_bank->start) : UINT32_MAX; /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
}

/*******************************************************************************************************************//**
 * Returns the start address of the Code Flash bank containing 'address'.
 *
 * @param[in]  address   Code Flash address to look up.
 *
 * @return     Start address of the containing bank, or UINT32_MAX if the address is in no bank.
 **********************************************************************************************************************/
static inline uint32_t flash_cf_bank_start (uint32_t address)
{
    const flash_cf_bank_t * p_bank = flash_cf_bank_find(address);

    return (NULL != p_bank) ? p_bank->start : UINT32_MAX; /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
}

 #if (FLASH_CFG_PARAM_CHECKING_ENABLE == 1)

/*******************************************************************************************************************//**
 * Returns the size in bytes of the Code Flash bank containing 'address'.
 *
 * @param[in]  address   Code Flash address to look up.
 *
 * @return     Size in bytes of the containing bank, or 0 if the address is in no bank.
 **********************************************************************************************************************/
static inline uint32_t flash_cf_bank_size (uint32_t address)
{
    const flash_cf_bank_t * p_bank = flash_cf_bank_find(address);

    return (NULL != p_bank) ? p_bank->length_bytes : 0U;
}

/*******************************************************************************************************************//**
 * Determines which Code Flash bank this driver code is linked into.
 *
 * @return     Start address of the bank the driver executes from, or Bank A if not linked into a recognised bank.
 **********************************************************************************************************************/
static inline uint32_t flash_cf_executing_bank_start (void)
{
    uint32_t start = flash_cf_bank_start((uint32_t) &flash_cf_bank_offset);   /* PRQA S 0305 # DP_MSR_R-11.1_UC1 */

    return (UINT32_MAX != start) ? start : BSP_FEATURE_FLASH_CF_BANK_A_START; /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
}

 #endif                                                                       /* FLASH_CFG_PARAM_CHECKING_ENABLE */
#endif                                                                        /* FLASH_CFG_CODE_FLASH_PROGRAMMING_ENABLE */

/*******************************************************************************************************************//**
 * Returns the FACI descriptor that owns the given flash address. Falls back to FACI0 for any unrecognised
 * address or on single-sequencer devices.
 *
 * @param[in]  address   Code or Data Flash address to look up.
 *
 * @return     Pointer to the FACI sequencer descriptor that owns the address.
 **********************************************************************************************************************/
static const flash_faci_t * flash_faci_get (uint32_t address)
{
#if defined(R_FACI1_BASE)
    if (address < DATA_FLASH_DATA_AREA_START) /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
    {
        /* Code flash: FACI1 owns banks from BSP_FEATURE_FLASH_CF_FACI1_BANK_START and above. */
 #if defined(BSP_FEATURE_FLASH_CF_FACI1_BANK_START)
        if (address >= BSP_FEATURE_FLASH_CF_FACI1_BANK_START)
        {
            return &g_flash_faci[1];
        }
 #endif
    }
    else
    {
        /* Data flash: FACI1 owns Data Area 1 only. Data Area 2 belongs to the
         * security unit and is outside this CPU-accessible driver. */
 #if defined(BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START)
        if ((address >= BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START) &&
            (address < (BSP_FEATURE_FLASH_DATA_FLASH_AREA1_START + BSP_FEATURE_FLASH_DATA_FLASH_AREA1_SIZE)))
        {
            return &g_flash_faci[1];
        }
 #endif
    }

#else
    FSP_PARAMETER_NOT_USED(address);
#endif

    return &g_flash_faci[0];
}
