/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup BSP_MCU
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Includes   <System Includes> , "Project Includes"
 **********************************************************************************************************************/
#include "bsp_api.h"                   /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Exported global variables (to be accessed by other files)
 **********************************************************************************************************************/
#if defined(__ghs__)

/* Heap boundaries provided by the linker script */
extern uint32_t __ghsbegin_heap;
extern uint32_t __ghsend_heap;

/* Variables that store heap start/end addresses as uint32_t values */
const uint32_t __heap_start = (uint32_t) &__ghsbegin_heap;
const uint32_t __heap_end   = (uint32_t) &__ghsend_heap;
#endif

/***********************************************************************************************************************
 * Private global variables and functions
 **********************************************************************************************************************/

/* Address Access Mutual Exclusion Mechanism */

/* Used in baremetal pack */
BSP_DONT_REMOVE uint32_t g_mev_cpusync_address BSP_PLACE_IN_SECTION(".mev_address"); /* PRQA S 1502, 2071 # Advisory R-2.8, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

/* Used in FreeRTOS pack */
#if (BSP_CFG_RTOS != 0)
BSP_DONT_REMOVE uint32_t g_mev_rtos_cpusync_address BSP_PLACE_IN_SECTION(".mev_address");

#endif

#if (BSP_CFG_MEV_SIZE_BYTES > 0)

/* Used in baremetal pack */
BSP_DONT_REMOVE uint32_t g_mev_address[BSP_CFG_MEV_SIZE_BYTES >> 2] BSP_PLACE_IN_SECTION(".mev_address");
#endif

/* Main stack definition section */
#if (BSP_PE0_USED)
BSP_DONT_REMOVE uint32_t g_main_stack_pe0[BSP_CFG_STACK_MAIN_BYTES >> 2] /* PRQA S 4543, 1502 # DP_MSR_R-10.1_UC1, Advisory R-2.8 */
BSP_PLACE_IN_SECTION(BSP_SECTION_STACK_PE0_BSS);                         /* PRQA S 2071 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
#endif

#if (BSP_PE1_USED)
BSP_DONT_REMOVE uint32_t g_main_stack_pe1[BSP_CFG_STACK_MAIN_BYTES >> 2]
BSP_PLACE_IN_SECTION(BSP_SECTION_STACK_PE1_BSS);
#endif

#if (BSP_PE2_USED)
BSP_DONT_REMOVE uint32_t g_main_stack_pe2[BSP_CFG_STACK_MAIN_BYTES >> 2]
BSP_PLACE_IN_SECTION(BSP_SECTION_STACK_PE2_BSS);
#endif

#if (BSP_PE3_USED)
BSP_DONT_REMOVE uint32_t g_main_stack_pe3[BSP_CFG_STACK_MAIN_BYTES >> 2]
BSP_PLACE_IN_SECTION(BSP_SECTION_STACK_PE3_BSS);
#endif

#if (BSP_PE4_USED)
BSP_DONT_REMOVE uint32_t g_main_stack_pe4[BSP_CFG_STACK_MAIN_BYTES >> 2]
BSP_PLACE_IN_SECTION(BSP_SECTION_STACK_PE4_BSS);
#endif

#if (BSP_PE5_USED)
BSP_DONT_REMOVE uint32_t g_main_stack_pe5[BSP_CFG_STACK_MAIN_BYTES >> 2]
BSP_PLACE_IN_SECTION(BSP_SECTION_STACK_PE5_BSS);
#endif

#if (BSP_PE6_USED)
BSP_DONT_REMOVE uint32_t g_main_stack_pe6[BSP_CFG_STACK_MAIN_BYTES >> 2]
BSP_PLACE_IN_SECTION(BSP_SECTION_STACK_PE6_BSS);
#endif

/* Heap definition section (only if heap size is greater than 0) */
#if (BSP_CFG_HEAP_SIZE_BYTES > 0)
BSP_DONT_REMOVE uint32_t _REL_sysheap[BSP_CFG_HEAP_SIZE_BYTES >> 2] /* PRQA S 0602, 3408, 4543, 1502 # DP_MSR_R-1.3_UC1 & DP_MSR_R-21.2_UC1, DP_MSR_R-8.4_UC1, DP_MSR_R-10.1_UC1, Advisory R-2.8 */
BSP_PLACE_IN_SECTION(BSP_SECTION_HEAP);                             /* PRQA S 2071 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
uint32_t _REL_sizeof_sysheap = BSP_CFG_HEAP_SIZE_BYTES;             /* PRQA S 0602, 3408, 1502 # DP_MSR_R-1.3_UC1 & DP_MSR_R-21.2_UC1, DP_MSR_R-8.4_UC1, Advisory R-2.8 */
#endif

void R_BSP_WarmStart(bsp_warm_start_event_t event);                 /* PRQA S 1753 # DP_MSR_R-8.6_UC1 */
void R_BSP_FPU_Init(void);                                          /* PRQA S 1753 # DP_MSR_R-8.6_UC1 */
void R_BSP_FXU_Init(void);                                          /* PRQA S 1753 # DP_MSR_R-8.6_UC1 */
void SystemInit(void);

/*******************************************************************************************************************//**
 * Initialize the MCU and the runtime environment.
 **********************************************************************************************************************/
void SystemInit (void)                                              /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    uint8_t coreID = R_BSP_GetCoreID();

    /* Call Post C runtime initialization hook for RESET stage */
    R_BSP_WarmStart(BSP_WARM_START_RESET);

#if (BSP_PE0_USED)
    if (0U == coreID)
    {
        /* Configure system clocks. */
        R_BSP_InitClock();

        /* Call Post C runtime initialization hook for POST CLOCK stage */
        R_BSP_WarmStart(BSP_WARM_START_POST_CLOCK);
    }
#endif

    /* Call Post C runtime initialization hook. */
    R_BSP_WarmStart(BSP_WARM_START_POST_C);

#if (BSP_MPU_CONFIG_ENABLE)

    /* Configure MPID register */
    R_BSP_MPUSetMPIDx(0, BSP_MPU_MPID0_VALUE);
    R_BSP_MPUSetMPIDx(1, BSP_MPU_MPID1_VALUE);
    R_BSP_MPUSetMPIDx(2, BSP_MPU_MPID2_VALUE);
    R_BSP_MPUSetMPIDx(3, BSP_MPU_MPID3_VALUE);
    R_BSP_MPUSetMPIDx(4, BSP_MPU_MPID4_VALUE);
    R_BSP_MPUSetMPIDx(5, BSP_MPU_MPID5_VALUE);
    R_BSP_MPUSetMPIDx(6, BSP_MPU_MPID6_VALUE);
    R_BSP_MPUSetMPIDx(7, BSP_MPU_MPID7_VALUE);

    /* Configure MPU */
    R_BSP_MPUEnable(&g_bsp_mpu_config); /* PRQA S 3200 # DP_MSR_R-17.7_UC1 */
#endif

#if (!BSP_MPU_INSTRUCTION_CACHE_ENABLED)

    /* Instruction cache is enabled by default; disable it by changing Instruction Cache Enable option in BSP tab */
    R_BSP_InstructionCacheDisable();
#endif

    R_BSP_FPU_Init();

#if (BSP_ENABLE_FXU)
    R_BSP_FXU_Init();
#endif

#if (BSP_FEATURE_QOS_IS_AVAILABLE && BSP_PE0_USED)
    if (0U == coreID)
    {
        R_BSP_QoSEnableAll();
    }
#endif

    /* Initialize interrupt merge group. */
    bsp_irq_cfg();

    /* Call any BSP specific code. No arguments are needed so NULL is sent. */
    bsp_init(NULL);
}

/** @} (end addtogroup BSP_MCU) */
