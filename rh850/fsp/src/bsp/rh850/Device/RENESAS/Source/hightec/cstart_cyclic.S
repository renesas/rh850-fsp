/* {REA_DISCLAIMER_PLACEHOLDER} */

#-----------------------------------------------------------------------------------------------------------------------
#  Includes   <System Includes> , "Project Includes"
#-----------------------------------------------------------------------------------------------------------------------
    #include "memory_regions.h"
    #include "bsp_common_cfg.h"

#if (BSP_CYCLICRUN_MODE_ENABLE == 1)

#-----------------------------------------------------------------------------------------------------------------------
#  Macro definitions (Define MACRO as 0 if it is not already)
#-----------------------------------------------------------------------------------------------------------------------
    .equ  BSP_WARM_START_RESET                  , 0
    .equ  BSP_WARM_START_POST_CLOCK             , 1
    .equ  BSP_WARM_START_POST_C                 , 2

#-----------------------------------------------------------------------------------------------------------------------
#------------- Public function declaration
#-----------------------------------------------------------------------------------------------------------------------
    .global __cstart_crun
    .global _FEINT_CyclicRun_entry
    .extern _FEINT_CyclicRun

#-----------------------------------------------------------------------------------------------------------------------
#  Setting startup for cyclic RUN
#-----------------------------------------------------------------------------------------------------------------------
.section  .CRUN_CODE.text, "ax", %progbits
.align  2

__cstart_crun:
#if (BSP_PE0_USED == 1)
    /* Initialization of the global pointer */
    mov  hilo(__pe0_stack_top), sp              //  set sp register
    mov  hilo(__gp), gp                         //  set gp register
    mov  hilo(__ep), ep                         //  set ep register

    /* Initialization of the interrupt base pointer */
    mov   hilo(_CRUN_IntVectors_PE0), r6
    ldsr  r6, 4, 1                              // set INTBP

    /* Perform MCU initialization */
    jarl _CRUN_SystemInit, lp

    /* Only RBASE is supported in Cyclic RUN mode, EBASE cannot be used.
       Do not set the PSW.EBV bit to 1 in Cyclic RUN mode. */

    /* Set various flags to PSW via FEPSW */
    stsr  5, r10, 0                             // r10 <- PSW
    ldsr  r10, 3, 0                             // FEPSW <- r10
    mov  hilo(_exit), lp                        // lp <- #_exit
    mov  hilo(_CyclicRun_main), r10
    ldsr  r10, 2, 0                             // FEPC <- #_CyclicRun_main

    /* Apply PSW and PC to start user mode */
    feret

_exit:
    br  _exit                                   //  end of program

#-----------------------------------------------------------------------------------------------------------------------
#  FEINT entry wrapper for Cyclic RUN (HighTec LLVM only)
#  Same WA as _FEINT_entry in cstart.S, FEINT_CyclicRun() is built as a normal C function,
#  this wrapper saves/restores the context and returns with feret. Located in CRUN RAM like FEINT_CyclicRun().
#-----------------------------------------------------------------------------------------------------------------------
.align  2
_FEINT_CyclicRun_entry:
    pushsp  r1, r19
    pushsp  r30, r31                            // save ep and lp of the interrupted code
    stsr    16, r6, 0                           // r6 <- CTPC
    stsr    17, r7, 0                           // r7 <- CTPSW
    stsr    6, r8, 0                            // r8 <- FPSR
    stsr    7, r9, 0                            // r9 <- FPEPC
    pushsp  r6, r9
#if defined(__RH850GENERIC_G4MH_FXU__)
    /* FXU registers are accessed only when PSW.CU1 = 1 (CU1 = 0 -> UCPOP), same as _FEINT_entry in cstart.S.
       The 2 stack slots are always used to keep the frame size the same. */
    mov     r0, r10
    mov     r0, r11
    stsr    5, r12, 0                           // r12 <- PSW
    movhi   0x0002, r0, r13                     // r13 <- PSW.CU1 mask (bit 17)
    tst     r13, r12                            // Z <- 1 if (PSW & CU1 mask) == 0, i.e. PSW.CU1 = 0
    bz      .L.FEINT_CyclicRun_entry.fxu_save_end   // FXU not enabled
    stsr    6, r10, 10                          // r10 <- FXSR
    stsr    13, r11, 10                         // r11 <- FXXP
.L.FEINT_CyclicRun_entry.fxu_save_end:
    pushsp  r10, r11
#endif

    jarl    _FEINT_CyclicRun, lp

#if defined(__RH850GENERIC_G4MH_FXU__)
    popsp   r10, r11
    stsr    5, r12, 0                           // r12 <- PSW
    movhi   0x0002, r0, r13                     // r13 <- PSW.CU1 mask (bit 17)
    tst     r13, r12                            // Z <- 1 if (PSW & CU1 mask) == 0, i.e. PSW.CU1 = 0
    bz      .L.FEINT_CyclicRun_entry.fxu_restore_end    // FXU not enabled
    ldsr    r10, 6, 10                          // r10 -> FXSR
    ldsr    r11, 13, 10                         // r11 -> FXXP
.L.FEINT_CyclicRun_entry.fxu_restore_end:
#endif
    popsp   r6, r9
    ldsr    r6, 16, 0                           // r6 -> CTPC
    ldsr    r7, 17, 0                           // r7 -> CTPSW
    ldsr    r8, 6, 0                            // r8 -> FPSR
    ldsr    r9, 7, 0                            // r9 -> FPEPC
    popsp r30, r31
    popsp r1, r19
    feret
#endif

#--------------------------------------------- end of start up module -------------------------------------------------#
#endif
