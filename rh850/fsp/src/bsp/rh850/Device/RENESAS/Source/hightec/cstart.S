/* {REA_DISCLAIMER_PLACEHOLDER} */

#-----------------------------------------------------------------------------------------------------------------------
#  Includes   <System Includes> , "Project Includes"
#-----------------------------------------------------------------------------------------------------------------------
    #include "memory_regions.h"
    #include "bsp_common_cfg.h"

#-----------------------------------------------------------------------------------------------------------------------
#  Macro definitions (Define MACRO as 0 if it is not already)
#-----------------------------------------------------------------------------------------------------------------------
    /* Local RAM self */
#if !defined(LOCAL_RAM_SELF_LENGTH)
    .equ    LOCAL_RAM_SELF_LENGTH               , 0
#endif

    /* Cluster RAM */
#if !defined(CLUSTER_RAM_0_LENGTH)
    .equ    CLUSTER_RAM_0_LENGTH                , 0
#endif
#if !defined(CLUSTER_RAM_1_LENGTH)
    .equ    CLUSTER_RAM_1_LENGTH                , 0
#endif
#if !defined(CLUSTER_RAM_2_LENGTH)
    .equ    CLUSTER_RAM_2_LENGTH                , 0
#endif
#if !defined(CLUSTER_RAM_3_LENGTH)
    .equ    CLUSTER_RAM_3_LENGTH                , 0
#endif
#if !defined(RETENTION_RAM_LENGTH)
    .equ    RETENTION_RAM_LENGTH                , 0
#endif

    .equ  BSP_WARM_START_RESET                  , 0
    .equ  BSP_WARM_START_POST_CLOCK             , 1
    .equ  BSP_WARM_START_POST_C                 , 2
    .equ  MEV_ADDR                              , MEV_ADDRESS_START

#-----------------------------------------------------------------------------------------------------------------------
#------------- Public function declaration
#-----------------------------------------------------------------------------------------------------------------------
    .global  _R_BSP_SpinLockRelease
    .global  _R_BSP_SpinlockGet
    .global __Ram_Init
    .global __clear_bss
    .global __copy_data
    .global __cstart
    .global _FEINT_entry

    .extern _DummyIsr

#-----------------------------------------------------------------------------------------------------------------------
# Used for sync between other core
#-----------------------------------------------------------------------------------------------------------------------
.section  .text
.align  2
_R_BSP_SpinLockRelease:
    /* .mev_address section in cRAM_0 is used for Sync flags */
    mov     r6, r20
    st.w    r0, 0[r20]
    jmp     [lp]

#-----------------------------------------------------------------------------------------------------------------------
# Sync PE0 Routine
#-----------------------------------------------------------------------------------------------------------------------
.section  .text
.align  2
_R_BSP_SpinlockGet:
    mov     r6, r20
.R_BSP_SpinlockGet.Lock:
    ldl.w   [r20], r21
    cmp     r0, r21
    bnz     .R_BSP_SpinlockGet.Lock_wait
    mov     1, r21
    stc.w   r21, [r20]
    cmp     r0, r21
    bnz     .R_BSP_SpinlockGet.Lock_success
.R_BSP_SpinlockGet.Lock_wait:
    snooze
    br      .R_BSP_SpinlockGet.Lock
.R_BSP_SpinlockGet.Lock_success:
    jmp     [lp]

#-----------------------------------------------------------------------------------------------------------------------
#  startup
#-----------------------------------------------------------------------------------------------------------------------
.section  .text
.align  2
__cstart:
#if (BSP_PE0_USED == 1)
    /* Initialization for RAM */
    jarl __Ram_Init, lp

    /* Copy initialized RAM data from ROM to RAM */
    /* Local RAM 0 */
    mov  hilo(__pe0_data_start), r6
    mov  hilo(__pe0_data_end), r7
    mov  hilo(__stext_local_ram0), r8
    jarl  __copy_data, lp

    /* Zero out BSS for PE0 */
    mov  hilo(__pe0_bss_start), r6
    mov  hilo(__pe0_bss_end), r7
    jarl  __clear_bss, lp

    /* Zero out Heap region */
    mov  hilo(__heap_start), r6
    mov  hilo(__heap_end), r7
    jarl  __clear_bss, lp

    mov  hilo(__pe0_stack_top), sp              //  set sp register
    mov  hilo(__gp), gp                         //  set gp register
    mov  hilo(__ep), ep                         //  set ep register

    /* Initialization of the interrupt base pointer */
    mov   hilo(_IntVectors_PE0), r6
    ldsr  r6, 4, 1                              // set INTBP

    /* Compute RINT and DV bits */
    mov    r0, r11                              // Initialize r11 = 0 (clear all bits)
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD != 0) || (BSP_INTERRUPT_REDUCTION == 1))
    ori    0x00000001, r11, r11                 // Set RINT bit (bit 0) for interrupt reduction
#endif

#if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0)
    ori    0x00000002, r11, r11                 // Set DV bit (bit 1) for direct vector interrupt
#endif
    mov   hilo(_ex_entry_PE0), r10
    or    r11, r10
    ldsr  r10, 3, 1                             // EBASE
    synci

#if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
    /* Extend Priority Interrupt */
    mov   r0, r11                               // Initialize r11 to 0 (clear all bits)
    mov   r0, r12                               // Initialize r12 to 0 (clear all bits)

    stsr  13, r11, 2
    mov   0x00000002, r13
    or    r13, r11                              // Set EPL bit (bit 1) for interrupt priority level extension
    ldsr  r11, 13, 2                            // INTCFG
    synci

    stsr  13, r11, 2                            // Read INTCFG register
    andi  0x00000002, r11, r12                  // Extract EPL bit (check if extended priority is set)
    cmp r0, r12
    bz  _Use_Base_Priority                      // if EPL = 0, use base priority (16 levels)

    stsr  14, r11, 2
    mov   0x0000003F, r13
    or    r13, r11                              // Set PLM bit (bit 0:5) to acceptable priority is 0 to 62
    ldsr  r11, 14, 2                            // PLMR

    stsr  5, r11, 0
    mov   0x03F00000, r13
    or    r13, r11                              // Set EIMASK bit (bit 20:25) to acceptable priority is 0 to 62
    ldsr  r11, 5, 0                             // PSW
    synci

_Use_Base_Priority :
#endif

    /* then set 1 to PSW.EBV -> RBASE!=EBASE
       then set 1 to PSW.CU0 and CU1 */
    stsr  5, r10, 0                             // PSW
    mov   0x8000, r11                           // CUx_EBV
    or    r11, r10
    ldsr  r10, 5, 0                             // PSW
    synci

    /* Perform MCU initialization */
    jarl _SystemInit, lp

    /* Release lock for other cores */
    mov   MEV_ADDR, r6
    jarl  _R_BSP_SpinLockRelease, lp

    /* Set various flags to PSW via FEPSW */
    stsr  5, r10, 0                             // r10 <- PSW
    ldsr  r10, 3, 0                             // FEPSW <- r10
    mov  hilo(_exit), lp                        // lp <- #_exit
    mov  hilo(_main), r10
    ldsr  r10, 2, 0                             // FEPC <- #_main

    /* Apply PSW and PC to start user mode */
    feret

_exit:
    br  _exit                                   //  end of program
#endif

#-----------------------------------------------------------------------------------------------------------------------
#  FPU initialization
#-----------------------------------------------------------------------------------------------------------------------
    .global _R_BSP_FPU_Init
    .align 2
_R_BSP_FPU_Init:
    mov  lp, r12                                // save return address
    /* enable FPU */
    stsr  6, r10, 1                             // r10 <- PID
    shl  21, r10
    shr  30, r10
    bz  .L1                                     // detecting FPU
    stsr  5, r10, 0                             // r10 <- PSW
    movhi  0x0001, r0, r11
    or  r11, r10
    ldsr  r10, 5, 0                             // enable FPU
    synci

    movhi  0x0002, r0, r11
    ldsr  r11, 6, 0                             // initialize FPSR
    ldsr  r0, 7, 0                              // initialize FPEPC
.L1:
    mov  r12, lp
    jmp  [lp]

#-----------------------------------------------------------------------------------------------------------------------
#  FXU initialization
#-----------------------------------------------------------------------------------------------------------------------
    .global _R_BSP_FXU_Init
    .align 2
_R_BSP_FXU_Init:
    mov  lp, r12                                // save return address
    stsr  6, r10, 1                             // r10 <- PID
    shl  20, r10
    shr  31, r10
    bz  .L2                                     // detecting FXU
    stsr  5, r10, 0                             // r10 <- PSW
    movhi  0x0002, r0, r11
    or  r11, r10
    ldsr  r10, 5, 0                             // enable FXU
    synci

    movhi  0x0002, r0, r11
    ldsr  r11, 6, 10                            // initialize FXSR
    ldsr  r0, 8, 10                             // initialize FXST
    ldsr  r0, 10, 10                            // initialize FXCFG
.L2:
    mov  r12, lp
    jmp  [lp]

#-----------------------------------------------------------------------------------------------------------------------
#  Start Section for exception table (PE0)
#-----------------------------------------------------------------------------------------------------------------------
#if (BSP_PE0_USED == 1)
.section ex_entry_PE0, "ax", %progbits
.global _ex_entry_PE0
.align 4

_ex_entry_PE0:
#----RESET
    .align  4
    jr _DummyIsr

#----SYSERR
    .align  4
    jr _DummyIsr

#----R.F.U
    .align  4
    jr _DummyIsr

#----FETRAP
    .align  4
    jr _DummyIsr

#----TRAP0
    .align  4
    .extern _EITRAP0_PE0
#if (USE_FREERTOS == 1)
    .extern _vTRAP0_Handler
    jr _vTRAP0_Handler
#else
    jr _DummyIsr
#endif

#----TRAP1
    .align  4
    jr _DummyIsr

#----RIEX
    .align  4
    jr _DummyIsr

#----FPP/FPI
    .align  4
    jr _DummyIsr

#----UCPOP
    .align  4
    jr _DummyIsr

#----MIP_MDP
    .align  4
    jr _DummyIsr

#----PIE
    .align  4
    jr _DummyIsr

#----R.F.U
    .align  4
    jr _DummyIsr

#----MAE_MAEX
    .align  4
    jr _DummyIsr

#----R.F.U
    .align  4
    jr _DummyIsr

#----FENMI
    .align  4
    .extern _FENMI
    syncp
    jr _FENMI

#----FEINT
    .align  4
    .extern _FEINT_entry
    syncp
    jr _FEINT_entry                             // FEINT() is a plain C function on HighTec, see _FEINT_entry

#----EIINTn priority_0
    .align  4
    syncp
#if (USE_FREERTOS == 1)
    .extern _vIrq_Handler
    jr _vIrq_Handler
#else
    #if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
    jr  _DummyIsr                               // INTn(priority0)
    #else
    jr  _INTPR0_PE0                             // INTn(priority0)
    #endif
#endif

    /* Condition: Table reference method OFF and interrupt reduction OFF */
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_INTERRUPT_REDUCTION == 0))
#----EIINTn priority_1
    .align  4
    syncp
    jr _INTPR1_PE0

#----EIINTn priority_2
    .align  4
    syncp
    jr _INTPR2_PE0

#----EIINTn priority_3
    .align  4
    syncp
    jr _INTPR3_PE0

#----EIINTn priority_4
    .align  4
    syncp
    jr _INTPR4_PE0

#----EIINTn priority_5
    .align  4
    syncp
    jr _INTPR5_PE0

#----EIINTn priority_6
    .align  4
    syncp
    jr _INTPR6_PE0

#----EIINTn priority_7
    .align  4
    syncp
    jr _INTPR7_PE0

#----EIINTn priority_8
    .align  4
    syncp
    jr _INTPR8_PE0

#----EIINTn priority_9
    .align  4
    syncp
    jr _INTPR9_PE0

#----EIINTn priority_10
    .align  4
    syncp
    jr _INTPR10_PE0

#----EIINTn priority_11
    .align  4
    syncp
    jr _INTPR11_PE0

#----EIINTn priority_12
    .align  4
    syncp
    jr _INTPR12_PE0

#----EIINTn priority_13
    .align  4
    syncp
    jr _INTPR13_PE0

#----EIINTn priority_14
    .align  4
    syncp
    jr _INTPR14_PE0

#----EIINTn priority_15
    .align  4
    syncp
    jr _INTPR15_PE0

#endif
#endif
#---------------------------------------------- End of exception table ------------------------------------------------#

.section .text
.align  2
#-----------------------------------------------------------------------------------------------------------------------
#  RAM initialization
#-----------------------------------------------------------------------------------------------------------------------
__Ram_Init:
    mov  lp, r28                                // save return address

    /* Copy initialized RAM data from ROM to RAM */
#if (LOCAL_RAM_SELF_LENGTH != 0)
    /* Local RAM self */
    mov  hilo(__ram_self_data_start), r6
    mov  hilo(__ram_self_data_end), r7
    mov  hilo(__stext_local_ram_self), r8
    jarl  __copy_data, lp
#endif

#if (CLUSTER_RAM_0_LENGTH != 0)
    /* Cluster RAM 0 */
    mov  hilo(__cluster_ram0_data_start), r6
    mov  hilo(__cluster_ram0_data_end), r7
    mov  hilo(__stext_cluster_ram0), r8
    jarl  __copy_data, lp
#endif

#if (CLUSTER_RAM_1_LENGTH != 0)
    /* Cluster RAM 1 */
    mov  hilo(__cluster_ram1_data_start), r6
    mov  hilo(__cluster_ram1_data_end), r7
    mov  hilo(__stext_cluster_ram1), r8
    jarl  __copy_data, lp
#endif

#if (CLUSTER_RAM_2_LENGTH != 0)
    /* Cluster RAM 2 */
    mov  hilo(__cluster_ram2_data_start), r6
    mov  hilo(__cluster_ram2_data_end), r7
    mov  hilo(__stext_cluster_ram2), r8
    jarl  __copy_data, lp
#endif

#if (CLUSTER_RAM_3_LENGTH != 0)
    /* Cluster RAM 3 */
    mov  hilo(__cluster_ram3_data_start), r6
    mov  hilo(__cluster_ram3_data_end), r7
    mov  hilo(__stext_cluster_ram3), r8
    jarl  __copy_data, lp
#endif

#if (BSP_CYCLICRUN_MODE_ENABLE == 1)
    /* Copy code from ROM to RRAM */
    mov  hilo(__crun_ram_section_start), r6
    mov  hilo(__crun_ram_section_end), r7
    mov  hilo(__crun_code_rom_start), r8
    jarl  __copy_data, lp
#endif

#if (RETENTION_RAM_LENGTH != 0)
    /* Retention RAM */
    mov  hilo(__retention_ram_data_start), r6
    mov  hilo(__retention_ram_data_end), r7
    mov  hilo(__stext_retention_ram), r8
    jarl  __copy_data, lp
#endif

    /* Zero out BSS */
    /* MEV address (other than MEV_ADDR that is used in the bootup process) */

    mov  hilo(__mev_cpu_sync_start), r6
    mov  MEV_ADDR, r8
    cmp  r8, r6
    bnz  __Mev_skip
    add  0x04, r6
__Mev_skip:
    mov  hilo(__mev_cpu_sync_end), r7
    jarl  __clear_bss, lp

#if (LOCAL_RAM_SELF_LENGTH != 0)
    /* Local RAM self */
    mov  hilo(__ram_self_bss_start), r6
    mov  hilo(__ram_self_bss_end), r7
    jarl  __clear_bss, lp
#endif

#if (CLUSTER_RAM_0_LENGTH != 0)
    /* Cluster RAM 0 */
    mov  hilo(__cluster_ram0_bss_section_start), r6
    mov  hilo(__cluster_ram0_bss_section_end), r7
    jarl  __clear_bss, lp
#endif

#if (CLUSTER_RAM_1_LENGTH != 0)
    /* Cluster RAM 1 */
    mov  hilo(__cluster_ram1_bss_section_start), r6
    mov  hilo(__cluster_ram1_bss_section_end), r7
    jarl  __clear_bss, lp
#endif

#if (CLUSTER_RAM_2_LENGTH != 0)
    /* Cluster RAM 2 */
    mov  hilo(__cluster_ram2_bss_section_start), r6
    mov  hilo(__cluster_ram2_bss_section_end), r7
    jarl  __clear_bss, lp
#endif

#if (CLUSTER_RAM_3_LENGTH != 0)
    /* Cluster RAM 3 */
    mov  hilo(__cluster_ram3_bss_section_start), r6
    mov  hilo(__cluster_ram3_bss_section_end), r7
    jarl  __clear_bss, lp
#endif

#if (RETENTION_RAM_LENGTH != 0)
    /* Retention RAM */
    mov  hilo(__retention_ram_bss_start), r6
    mov  hilo(__retention_ram_bss_end), r7
    jarl  __clear_bss, lp
#endif

    mov  r28, lp
    jmp [lp]

#-----------------------------------------------------------------------------------------------------------------------
#  Copy initialized RAM data from ROM to RAM
#-----------------------------------------------------------------------------------------------------------------------

__copy_data:
    br      .L.copy_data_section.2
.L.copy_data_section.1:
    ld.bu   0[r8], r10
    st.b    r10, 0[r6]
    add     1, r6
    add     1, r8
.L.copy_data_section.2:
    cmp     r6, r7
    bh      .L.copy_data_section.1
    jmp     [lp]

#-----------------------------------------------------------------------------------------------------------------------
#  Zero out BSS
#-----------------------------------------------------------------------------------------------------------------------
__clear_bss:
    mov     r0, r8
    br      .L.clear_bss_section.2
.L.clear_bss_section.1:
    st.b    r8, 0[r6]
    add     1, r6
.L.clear_bss_section.2:
    cmp     r6, r7
    bh      .L.clear_bss_section.1
    jmp     [lp]


#-----------------------------------------------------------------------------------------------------------------------
#  FEINT entry wrapper (HighTec LLVM only)
#
#  WA for HighTec LLVM defect: __attribute__((interrupt_handler("feint"))) generates a wrong prologue/epilogue. Because of this,
#  BSP_FEINT_INTERRUPT_ATTRIBUTE is left empty for HighTec (bsp_exceptions.h) and FEINT() is built as a normal C
#  function. The FEINT vector reaches this wrapper with "jr" (lp is not modified), the wrapper saves the full
#  caller-saved context including lp, calls FEINT() and returns with feret.
#  Remove this wrapper and go back to interrupt_handler("feint") once the toolchain defect is fixed.
#-----------------------------------------------------------------------------------------------------------------------
.section FEINT.text, "ax", %progbits
.align  2
_FEINT_entry:
    pushsp  r1, r19
    pushsp  r30, r31                            // save ep and lp of the interrupted code
    stsr    16, r6, 0                           // r6 <- CTPC
    stsr    17, r7, 0                           // r7 <- CTPSW
    stsr    6, r8, 0                            // r8 <- FPSR
    stsr    7, r9, 0                            // r9 <- FPEPC
    pushsp  r6, r9
#if defined(__RH850GENERIC_G4MH_FXU__)
    /* FXU registers are accessed only when PSW.CU1 = 1 (CU1 = 0 -> UCPOP). The wrapper is shared by all PEs and not
       every PE has an FXU or has it enabled. FE acceptance does not change PSW.CU, so CU1 is the interrupted state.
       The 2 stack slots are always used to keep the frame size the same. */
    mov     r0, r10
    mov     r0, r11
    stsr    5, r12, 0                           // r12 <- PSW
    movhi   0x0002, r0, r13                     // r13 <- PSW.CU1 mask (bit 17)
    tst     r13, r12                            // Z <- 1 if (PSW & CU1 mask) == 0, i.e. PSW.CU1 = 0
    bz      .L.FEINT_entry.fxu_save_end         // FXU not enabled
    stsr    6, r10, 10                          // r10 <- FXSR
    stsr    13, r11, 10                         // r11 <- FXXP
.L.FEINT_entry.fxu_save_end:
    pushsp  r10, r11
#endif

    jarl    _FEINT, lp

#if defined(__RH850GENERIC_G4MH_FXU__)
    popsp   r10, r11
    stsr    5, r12, 0                           // r12 <- PSW
    movhi   0x0002, r0, r13                     // r13 <- PSW.CU1 mask (bit 17)
    tst     r13, r12                            // Z <- 1 if (PSW & CU1 mask) == 0, i.e. PSW.CU1 = 0
    bz      .L.FEINT_entry.fxu_restore_end      // FXU not enabled
    ldsr    r10, 6, 10                          // r10 -> FXSR
    ldsr    r11, 13, 10                         // r11 -> FXXP
.L.FEINT_entry.fxu_restore_end:
#endif
    popsp   r6, r9
    ldsr    r6, 16, 0                           // r6 -> CTPC
    ldsr    r7, 17, 0                           // r7 -> CTPSW
    ldsr    r8, 6, 0                            // r8 -> FPSR
    ldsr    r9, 7, 0                            // r9 -> FPEPC
    popsp r30, r31
    popsp r1, r19
    feret

#--------------------------------------------- end of start up module -------------------------------------------------#
