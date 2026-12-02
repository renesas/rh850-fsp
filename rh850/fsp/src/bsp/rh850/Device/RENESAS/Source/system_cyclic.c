/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup BSP_STANDBY_CRUN
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes   <System Includes> , "Project Includes"
 **********************************************************************************************************************/
#include "bsp_api.h"                   /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

#if (BSP_CYCLICRUN_MODE_ENABLE) && (BSP_PE0_USED)

BSP_PRAGMA_PLACE_IN_SECTION(BSP_PRAGMA_SECTION_TEXT, BSP_PRAGMA_SECTION_CRUN_CODE_TEXT)

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Exported global variables (to be accessed by other files)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private global variables and functions
 **********************************************************************************************************************/

void R_BSP_CyclicRunWarmStart(bsp_warm_start_event_t event); /* PRQA S 1753 # DP_MSR_R-8.6_UC1 */
void R_BSP_CyclicRunFPUInit(void);                           /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */
void R_BSP_CyclicRunFXUInit(void);                           /* PRQA S 3449, 3451 # DP_MSR_R-8.5_UC1, DP_MSR_R-8.5_UC1 */

/*******************************************************************************************************************//**
 * Initialize the MCU and the runtime environment.
 **********************************************************************************************************************/
void CRUN_SystemInit (void)                                  /* PRQA S 3408, 1503 # DP_MSR_R-8.4_UC1, DP_MSR_R-2.1_UC1 */
{
    /* Call Post C runtime initialization hook for RESET stage */
    R_BSP_CyclicRunWarmStart(BSP_WARM_START_RESET);

    /* Configure system clocks. */
    R_BSP_CyclicRunInitClock();

    /* Call Post C runtime initialization hook for POST CLOCK stage */
    R_BSP_CyclicRunWarmStart(BSP_WARM_START_POST_CLOCK);

    /* Call Post C runtime initialization hook. */
    R_BSP_CyclicRunWarmStart(BSP_WARM_START_POST_C);

 #if (!BSP_MPU_INSTRUCTION_CACHE_ENABLED)

    /* Instruction cache is enabled by default; disable it by changing Instruction Cache Enable option in BSP tab */
    R_BSP_CyclicRunMPUInstructionCacheDisable();
 #endif

    R_BSP_CyclicRunFPUInit();

 #if (BSP_ENABLE_FXU)
    R_BSP_CyclicRunFXUInit();
 #endif

    /* Initialize interrupt merge group. */
    bsp_cyclicrun_irq_cfg();
}

BSP_PRAGMA_PLACE_IN_SECTION(BSP_PRAGMA_SECTION_TEXT, BSP_PRAGMA_SECTION_DEFAULT)
#endif                                 /* #if (BSP_CYCLICRUN_MODE_ENABLE) && (BSP_PE0_USED) */ /* PRQA S 2053 # Advisory D-4.4 */
/** @} (end addtogroup BSP_STANDBY_CRUN) */
