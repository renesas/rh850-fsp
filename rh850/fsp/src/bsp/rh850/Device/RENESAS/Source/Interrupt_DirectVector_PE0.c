/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes   <System Includes> , "Project Includes"
 **********************************************************************************************************************/
#include "bsp_api.h"                   /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

/**********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* PRQA S 0342, 1534 ++ # Advisory R-20.10, Advisory R-2.5 */
#define INTPR_n_PE0(n)            \
    FSP_CONTEXT_SAVE              \
    INTPR ## n ## _PE0_HANDLER(); \
    FSP_CONTEXT_RESTORE

/* PRQA S 0342, 1534 -- */

/***********************************************************************************************************************
 * Private functions
 **********************************************************************************************************************/

#if ((BSP_PE0_USED) && (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_CFG_RTOS == 0))

/***********************************************************************************************************************
 * Pragma Interrupt functions
 **********************************************************************************************************************/

 #if defined(__CCRH__)
  #if (BSP_NESTED_INTERRUPT == 1)

/* enable = manual */
   #pragma interrupt INTPR0_PE0  (enable = manual, callt = true, fpu = auto)
   #if (BSP_INTERRUPT_REDUCTION == 0)
    #pragma interrupt INTPR1_PE0  (enable = manual, callt = true, fpu = auto)
    #pragma interrupt INTPR2_PE0  (enable = manual, callt = true, fpu = auto)
    #pragma interrupt INTPR3_PE0  (enable = manual, callt = true, fpu = auto)
    #pragma interrupt INTPR4_PE0  (enable = manual, callt = true, fpu = auto)
    #pragma interrupt INTPR5_PE0  (enable = manual, callt = true, fpu = auto)
    #pragma interrupt INTPR6_PE0  (enable = manual, callt = true, fpu = auto)
    #pragma interrupt INTPR7_PE0  (enable = manual, callt = true, fpu = auto)
    #pragma interrupt INTPR8_PE0  (enable = manual, callt = true, fpu = auto)
    #pragma interrupt INTPR9_PE0  (enable = manual, callt = true, fpu = auto)
    #pragma interrupt INTPR10_PE0 (enable = manual, callt = true, fpu = auto)
    #pragma interrupt INTPR11_PE0 (enable = manual, callt = true, fpu = auto)
    #pragma interrupt INTPR12_PE0 (enable = manual, callt = true, fpu = auto)
    #pragma interrupt INTPR13_PE0 (enable = manual, callt = true, fpu = auto)
    #pragma interrupt INTPR14_PE0 (enable = manual, callt = true, fpu = auto)
    #pragma interrupt INTPR15_PE0 (enable = manual, callt = true, fpu = auto)
   #endif
  #else

/* enable = false */
   #pragma interrupt INTPR0_PE0  (enable = false, callt = true, fpu = auto)
   #if (BSP_INTERRUPT_REDUCTION == 0)
    #pragma interrupt INTPR1_PE0  (enable = false, callt = true, fpu = auto)
    #pragma interrupt INTPR2_PE0  (enable = false, callt = true, fpu = auto)
    #pragma interrupt INTPR3_PE0  (enable = false, callt = true, fpu = auto)
    #pragma interrupt INTPR4_PE0  (enable = false, callt = true, fpu = auto)
    #pragma interrupt INTPR5_PE0  (enable = false, callt = true, fpu = auto)
    #pragma interrupt INTPR6_PE0  (enable = false, callt = true, fpu = auto)
    #pragma interrupt INTPR7_PE0  (enable = false, callt = true, fpu = auto)
    #pragma interrupt INTPR8_PE0  (enable = false, callt = true, fpu = auto)
    #pragma interrupt INTPR9_PE0  (enable = false, callt = true, fpu = auto)
    #pragma interrupt INTPR10_PE0 (enable = false, callt = true, fpu = auto)
    #pragma interrupt INTPR11_PE0 (enable = false, callt = true, fpu = auto)
    #pragma interrupt INTPR12_PE0 (enable = false, callt = true, fpu = auto)
    #pragma interrupt INTPR13_PE0 (enable = false, callt = true, fpu = auto)
    #pragma interrupt INTPR14_PE0 (enable = false, callt = true, fpu = auto)
    #pragma interrupt INTPR15_PE0 (enable = false, callt = true, fpu = auto)
   #endif
  #endif

 #endif

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR0_PE0(void);

 #if (BSP_INTERRUPT_REDUCTION == 0)
BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR1_PE0(void);
BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR2_PE0(void);
BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR3_PE0(void);
BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR4_PE0(void);
BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR5_PE0(void);
BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR6_PE0(void);
BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR7_PE0(void);
BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR8_PE0(void);
BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR9_PE0(void);
BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR10_PE0(void);
BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR11_PE0(void);
BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR12_PE0(void);
BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR13_PE0(void);
BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR14_PE0(void);
BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR15_PE0(void);

 #endif

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR0_PE0 (void)
{
    INTPR_n_PE0(0);
}

 #if (BSP_INTERRUPT_REDUCTION == 0)

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR1_PE0 (void)
{
    INTPR_n_PE0(1);
}

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR2_PE0 (void)
{
    INTPR_n_PE0(2);
}

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR3_PE0 (void)
{
    INTPR_n_PE0(3);
}

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR4_PE0 (void)
{
    INTPR_n_PE0(4);
}

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR5_PE0 (void)
{
    INTPR_n_PE0(5);
}

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR6_PE0 (void)
{
    INTPR_n_PE0(6);
}

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR7_PE0 (void)
{
    INTPR_n_PE0(7);
}

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR8_PE0 (void)
{
    INTPR_n_PE0(8);
}

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR9_PE0 (void)
{
    INTPR_n_PE0(9);
}

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR10_PE0 (void)
{
    INTPR_n_PE0(10);
}

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR11_PE0 (void)
{
    INTPR_n_PE0(11);
}

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR12_PE0 (void)
{
    INTPR_n_PE0(12);
}

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR13_PE0 (void)
{
    INTPR_n_PE0(13);
}

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR14_PE0 (void)
{
    INTPR_n_PE0(14);
}

BSP_DIRECT_INTERRUPT_ATTRIBUTE void INTPR15_PE0 (void)
{
    INTPR_n_PE0(15);
}

 #endif
#endif
