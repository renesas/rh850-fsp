/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef BSP_EXCEPTIONS_H
 #define BSP_EXCEPTIONS_H

 #ifdef __cplusplus
extern "C" {
 #endif

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup BSP_MCU
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
 #if defined(__CCRH__)

/** Pragma to support for interrupt function */
  #define BSP_INTERRUPT_ATTRIBUTE                                              ///< Interrupt attribute placeholder for CCRH
  #define BSP_FEINT_INTERRUPT_ATTRIBUTE                                        ///< FEINT interrupt attribute placeholder for CCRH
  #define BSP_FENMI_INTERRUPT_ATTRIBUTE                                        ///< FENMI interrupt attribute placeholder for CCRH
  #define BSP_DIRECT_INTERRUPT_ATTRIBUTE    /* PRQA S 1534 # Advisory R-2.5 */ ///< Direct Vector Interrupt attribute placeholder for CCRH

 #elif defined(__ghs__)

/** Pragma to support for interrupt function */
  #if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
   #define BSP_INTERRUPT_ATTRIBUTE           __interrupt                                 ///< Interrupt attribute placeholder for GHS
   #define BSP_DIRECT_INTERRUPT_ATTRIBUTE                                                ///< Direct Vector Interrupt attribute placeholder for GHS
  #else
   #define BSP_INTERRUPT_ATTRIBUTE                                                       ///< Interrupt attribute placeholder for GHS
   #define BSP_DIRECT_INTERRUPT_ATTRIBUTE    __interrupt                                 ///< Direct Vector Interrupt attribute placeholder for GHS
  #endif

  #define BSP_FEINT_INTERRUPT_ATTRIBUTE      _Pragma("ghs interrupt(FE)")                ///< FEINT interrupt attribute placeholder for GHS
  #define BSP_FENMI_INTERRUPT_ATTRIBUTE      _Pragma("ghs interrupt(FE)")                ///< FENMI interrupt attribute placeholder for GHS

 #elif (defined(__HIGHTEC__) && defined(__clang__))
  #if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
   #define BSP_INTERRUPT_ATTRIBUTE           __attribute__((interrupt_handler("eiint"))) ///< EI-level maskable interrupt attribute for HighTec LLVM
   #define BSP_DIRECT_INTERRUPT_ATTRIBUTE                                                ///< Direct-vector EI-level interrupt attribute for HighTec LLVM
  #else
   #define BSP_INTERRUPT_ATTRIBUTE                                                       ///< EI-level maskable interrupt attribute for HighTec LLVM
   #define BSP_DIRECT_INTERRUPT_ATTRIBUTE    __attribute__((interrupt_handler("eiint"))) ///< Direct-vector EI-level interrupt attribute for HighTec LLVM
  #endif

/* WA for HighTec LLVM defect in interrupt_handler("feint") prologue/epilogue.
 * FEINT handlers are built as normal C functions; the context save/restore and feret are done by the startup wrappers
 * _FEINT_entry (cstart.S) and _FEINT_CyclicRun_entry (cstart_cyclic.S). Restore interrupt_handler("feint") here and
 * remove the wrappers once the toolchain defect is fixed. */
  #define BSP_FEINT_INTERRUPT_ATTRIBUTE                                                  ///< Empty: FEINT context save is done by the startup wrapper
  #define BSP_FENMI_INTERRUPT_ATTRIBUTE      __attribute__((interrupt_handler("fenmi"))) ///< FE-level NMI attribute for HighTec LLVM.

 #elif (__ICCRH850__)

/** Pragma to support for interrupt function */
  #if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
   #define BSP_INTERRUPT_ATTRIBUTE           __ei_int __interrupt ///< Interrupt attribute placeholder for IAR
   #define BSP_DIRECT_INTERRUPT_ATTRIBUTE                         ///< Direct Vector Interrupt attribute placeholder for IAR
  #else
   #define BSP_INTERRUPT_ATTRIBUTE                                ///< Interrupt attribute placeholder for IAR
   #define BSP_DIRECT_INTERRUPT_ATTRIBUTE    __ei_int __interrupt ///< Direct Vector Interrupt attribute placeholder for IAR
  #endif

  #define BSP_FEINT_INTERRUPT_ATTRIBUTE      __fe_int __interrupt ///< FEINT interrupt attribute placeholder for IAR
  #define BSP_FENMI_INTERRUPT_ATTRIBUTE      __fe_int __interrupt ///< FENMI interrupt attribute placeholder for IAR

 #endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** This list includes only Arm standard exceptions. Renesas interrupts are defined in vector_data.h. */
typedef enum IRQn                                                           /* PRQA S 1536 # Advisory R-2.4 */
{
    SHARED_PERIPHERAL_INTERRUPTS_MAX_ENTRIES = BSP_VECTOR_TABLE_MAX_ENTRIES ///< Max IRQ number
} IRQn_Type;

/** @} (end addtogroup BSP_MCU) */

 #ifdef __cplusplus
}
 #endif

#endif
