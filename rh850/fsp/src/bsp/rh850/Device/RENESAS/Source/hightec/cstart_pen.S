/* {REA_DISCLAIMER_PLACEHOLDER} */

#-----------------------------------------------------------------------------------------------------------------------
#  Includes   <System Includes> , "Project Includes"
#-----------------------------------------------------------------------------------------------------------------------
    #include "memory_regions.h"
    #include "bsp_common_cfg.h"

#-----------------------------------------------------------------------------------------------------------------------
#  Macro definitions (Define MACRO as 0 if it is not already)
#-----------------------------------------------------------------------------------------------------------------------
    /* Macro define */
    .equ  BSP_WARM_START_RESET                  , 0
    .equ  BSP_WARM_START_POST_CLOCK             , 1
    .equ  BSP_WARM_START_POST_C                 , 2

#if (USE_FREERTOS == 1)
    .equ  __ISR_ENABLED                         , 0
#else
    .equ  __ISR_ENABLED                         , 1
#endif

    .equ MEV_ADDR                               , MEV_ADDRESS_START

#-----------------------------------------------------------------------------------------------------------------------
#------------- Public function declaration
#-----------------------------------------------------------------------------------------------------------------------
    .global  _cstart_pen

    .extern _R_BSP_SpinlockGet
    .extern _R_BSP_SpinLockRelease
    .extern _exit
    .extern __copy_data
    .extern __clear_bss
    .extern __Ram_Init
    .extern _DummyIsr

#-----------------------------------------------------------------------------------------------------------------------
#  startup
#-----------------------------------------------------------------------------------------------------------------------
.section .text
.align 2

_cstart_pen:
    mov     r0, r10                             // initialize r10 to default value
    /* Waiting CPU0 startup */
    mov    MEV_ADDR, r6
    jarl   _R_BSP_SpinlockGet, lp
    mov    MEV_ADDR, r6
    jarl   _R_BSP_SpinLockRelease, lp

    /* This operation was performed on PE0 while running in SMP mode */
#if (BSP_CONFIG_USE_SMP_MODE == 0)
    jarl __Ram_Init, lp
#elif (BSP_PE0_USED != 1)
    mov    BSP_PE_USED, r11
    sch1r  r11, r11
    stsr   0, r10, 2                            // get PEID.PEID
    mov    1, r12
    shl    r10, r12
    cmp    r11, r12
    bnz    .L1.Ram_Init_Skip
    jarl   __Ram_Init, lp
    /* Release lock for other cores */
    mov    hilo(__MEV_CPU_SYNC_ADDR), r6
    jarl   _R_BSP_SpinLockRelease, lp

.L1.Ram_Init_Skip:
    /* Waiting CPUn Initial the common RAM */
    mov    hilo(__MEV_CPU_SYNC_ADDR), r6
    jarl   _R_BSP_SpinlockGet, lp
    mov    hilo(__MEV_CPU_SYNC_ADDR), r6
    jarl   _R_BSP_SpinLockRelease, lp
#endif

    // Initialization of the global pointer
    mov  hilo(__gp), gp                         //  set gp register

    // Initialization of the ep register
    mov  hilo(__ep), ep                         //  set ep register

    stsr    0, r10, 2                           // get PEID.PEID
#if (BSP_PE1_USED == 1)
    cmp     1, r10
    bz      _PE1_Initialization                 // if PEID.PEID is 1
#endif
#if (BSP_PE2_USED == 1)
    cmp     2, r10
    bz      _PE2_Initialization                 // if PEID.PEID is 2
#endif
#if (BSP_PE3_USED == 1)
    cmp     3, r10
    bz      _PE3_Initialization                 // if PEID.PEID is 3
#endif
#if (BSP_PE4_USED == 1)
    cmp     4, r10
    bz      _PE4_Initialization                 // if PEID.PEID is 4
#endif
#if (BSP_PE5_USED == 1)
    cmp     5, r10
    bz      _PE5_Initialization                 // if PEID.PEID is 5
#endif
#if (BSP_PE6_USED == 1)
    cmp     6, r10
    bz      _PE6_Initialization                 // if PEID.PEID is 6
#endif

#-----------------------------------------------------------------------------------------------------------------------
#  PEn Initialization
#-----------------------------------------------------------------------------------------------------------------------
#if (BSP_PE1_USED == 1)
_PE1_Initialization:
    /* Copy initialized RAM data from ROM to RAM */
    /* Local RAM 1 */
    mov  hilo(__pe1_data_start), r6
    mov  hilo(__pe1_data_end), r7
    mov  hilo(__stext_local_ram1), r8
    jarl  __copy_data, lp

    /* Initialization of the stack pointer */
    /* Zero out BSS for PE1 */
    mov  hilo(__pe1_bss_start), r6
    mov  hilo(__pe1_bss_end), r7
    jarl  __clear_bss, lp

    mov  hilo(__pe1_stack_top), sp              //  set sp register

    /* Initialization of the interrupt base pointer */
    mov  hilo(_IntVectors_PE1), r10
    ldsr  r10, 4, 1                             // INTBP
    /* Set EBASE register address to ex_entry_PE1 */
    mov  hilo(_ex_entry_PE1), r10
    br _skip
#endif

#if (BSP_PE2_USED == 1)
_PE2_Initialization:
    /* Copy initialized RAM data from ROM to RAM */
    /* Local RAM 2 */
    mov  hilo(__pe2_data_start), r6
    mov  hilo(__pe2_data_end), r7
    mov  hilo(__stext_local_ram2), r8
    jarl  __copy_data, lp

    /* Initialization of the stack pointer */
    /* Zero out BSS for PE2 */
    mov  hilo(__pe2_bss_start), r6
    mov  hilo(__pe2_bss_end), r7
    jarl  __clear_bss, lp

    mov  hilo(__pe2_stack_top), sp              //  set sp register

    /* Initialization of the interrupt base pointer */
    mov   hilo(_IntVectors_PE2), r10
    ldsr  r10, 4, 1                             // INTBP
    /* Set EBASE register address to ex_entry_PE2 */
    mov  hilo(_ex_entry_PE2), r10
    br _skip
#endif

#if (BSP_PE3_USED == 1)
_PE3_Initialization:
    /* Copy initialized RAM data from ROM to RAM */
    /* Local RAM 3 */
    mov  hilo(__pe3_data_start), r6
    mov  hilo(__pe3_data_end), r7
    mov  hilo(__stext_local_ram3), r8
    jarl  __copy_data, lp

    /* Initialization of the stack pointer */
    /* Zero out BSS for PE3 */
    mov  hilo(__pe3_bss_start), r6
    mov  hilo(__pe3_bss_end), r7
    jarl  __clear_bss, lp

    mov  hilo(__pe3_stack_top), sp              //  set sp register

    /* Initialization of the interrupt base pointer */
    mov   hilo(_IntVectors_PE3), r10
    ldsr  r10, 4, 1                             // INTBP
    /* Set EBASE register address to ex_entry_PE3 */
    mov  hilo(_ex_entry_PE3), r10
    br _skip
#endif

#if (BSP_PE4_USED == 1)
_PE4_Initialization:
    /* Copy initialized RAM data from ROM to RAM */
    /* Local RAM 4 */
    mov  hilo(__pe4_data_start), r6
    mov  hilo(__pe4_data_end), r7
    mov  hilo(__stext_local_ram4), r8
    jarl  __copy_data, lp

    /* Initialization of the stack pointer */
    /* Zero out BSS for PE4 */
    mov  hilo(__pe4_bss_start), r6
    mov  hilo(__pe4_bss_end), r7
    jarl  __clear_bss, lp

    mov  hilo(__pe4_stack_top), sp              //  set sp register

    /* Initialization of the interrupt base pointer */
    mov   hilo(_IntVectors_PE4), r10
    ldsr  r10, 4, 1                             // INTBP
    /* Set EBASE register address to ex_entry_PE4 */
    mov  hilo(_ex_entry_PE4), r10
    br _skip
#endif

#if (BSP_PE5_USED == 1)
_PE5_Initialization:
    /* Copy initialized RAM data from ROM to RAM */
    /* Local RAM 5 */
    mov  hilo(__pe5_data_start), r6
    mov  hilo(__pe5_data_end), r7
    mov  hilo(__stext_local_ram5), r8
    jarl  __copy_data, lp

    /* Initialization of the stack pointer */
    /* Zero out BSS for PE5 */
    mov  hilo(__pe5_bss_start), r6
    mov  hilo(__pe5_bss_end), r7
    jarl  __clear_bss, lp

    mov  hilo(__pe5_stack_top), sp              //  set sp register

    /* Initialization of the interrupt base pointer */
    mov   hilo(_IntVectors_PE5), r10
    ldsr  r10, 4, 1                             // INTBP
    /* Set EBASE register address to ex_entry_PE5 */
    mov  hilo(_ex_entry_PE5), r10
    br _skip
#endif

#if (BSP_PE6_USED == 1)
_PE6_Initialization:
    /* Copy initialized RAM data from ROM to RAM */
    /* Local RAM 6 */
    mov  hilo(__pe6_data_start), r6
    mov  hilo(__pe6_data_end), r7
    mov  hilo(__stext_local_ram6), r8
    jarl  __copy_data, lp

    /* Local RAM self CPU6 */
    mov  hilo(__ram_self_pe6_data_start), r6
    mov  hilo(__ram_self_pe6_data_end), r7
    mov  hilo(__stext_local_ram_self_pe6), r8
    jarl  __copy_data, lp

    /* Initialization of the stack pointer */
    /* Zero out BSS for PE6 */
    mov  hilo(__pe6_bss_start), r6
    mov  hilo(__pe6_bss_end), r7
    jarl  __clear_bss, lp

    /* Zero out BSS for PE6 local RAM self */
    mov  hilo(__ram_self_pe6_bss_start), r6
    mov  hilo(__ram_self_pe6_bss_end), r7
    jarl  __clear_bss, lp

    mov  hilo(__pe6_stack_top), sp              //  set sp register

    /* Initialization of the interrupt base pointer */
    mov  hilo(_IntVectors_PE6), r10
    ldsr  r10, 4, 1                             // INTBP
    /* Set EBASE register address to ex_entry_PE6 */
    mov  hilo(_ex_entry_PE6), r10
    br _skip
#endif

_skip:
    /* Compute RINT and DV bits */
    mov    r0, r11                              // Initialize r11 = 0 (clear all bits)
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD != 0) || (BSP_INTERRUPT_REDUCTION == 1))
    ori    0x00000001, r11, r11                 // Set RINT bit (bit 0) for interrupt reduction
#endif
#if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0)
    ori    0x00000002, r11, r11                 // Set DV bit (bit 1) for direct vector interrupt
#endif
    or    r11, r10
    ldsr  r10, 3, 1                             // EBASE
    synci

#if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
    /* Extend Priority Interrupt */
    mov r0, r11                                 // Initialize r11 to 0 (clear all bits)
    mov r0, r12                                 // Initialize r12 to 0 (clear all bits)

    stsr  13, r11, 2
    mov   0x00000002, r12
    or    r12, r11                              // Set EPL bit (bit 1) for interrupt priority level extension
    ldsr  r11, 13, 2                            // INTCFG
    synci

    stsr  13, r11, 2                            // Read INTCFG register
    andi  0x00000002, r11, r12                  // Extract EPL bit (check if extended priority is set)
    cmp r0, r12
    bz  _Use_Base_Priority                      // if EPL = 0, use base priority (16 levels)

    stsr  14, r11, 2
    mov   0x0000003F, r12
    or    r12, r11                              // Set PLM bit (bit 0:5) to acceptable priority is 0 to 62
    ldsr  r11, 14, 2                            // PLMR

    stsr  5, r11, 0
    mov   0x03F00000, r12
    or    r12, r11                              // Set EIMASK bit (bit 20:25) to acceptable priority is 0 to 62
    ldsr  r11, 5, 0                             // PSW
    synci

_Use_Base_Priority :
#endif

    /* Then set 1 to PSW.EBV -> RBASE!=EBASE */
    stsr  5, r10, 0                             // PSW
    /* Then set 1 to PSW.CU0 and CU1 */
    mov   0x8000, r11                           // CUx_EBV
    or    r11, r10
    ldsr  r10, 5, 0                             // PSW
    synci

    /* Perform MCU initialization */
    jarl _SystemInit, lp
    syncp

    /* Enable interrupt */
#if (__ISR_ENABLED == 1)
    ei
#endif

    /* Set various flags to PSW via FEPSW */
    stsr  5, r10, 0                             // r10 <- PSW
    ldsr  r10, 3, 0                             // FEPSW <- r10
    mov   hilo(_exit), lp                       // lp <- #_exit
    /* Jump to main() */

#-----------------------------------------------------------------------------------------------------------------------
# Jump to entry point of each PE main function
#-----------------------------------------------------------------------------------------------------------------------

    stsr    0, r10, 2                           // get PEID.PEID
#if (BSP_PE1_USED == 1)
    cmp     1, r10
    bz      _INIT_PE1                           // if PEID.PEID is 1
#endif
#if (BSP_PE2_USED == 1)
    cmp     2, r10
    bz      _INIT_PE2                           // if PEID.PEID is 2
#endif
#if (BSP_PE3_USED == 1)
    cmp     3, r10
    bz      _INIT_PE3                           // if PEID.PEID is 3
#endif
#if (BSP_PE4_USED == 1)
    cmp     4, r10
    bz      _INIT_PE4                           // if PEID.PEID is 4
#endif
#if (BSP_PE5_USED == 1)
    cmp     5, r10
    bz      _INIT_PE5                           // if PEID.PEID is 5
#endif
#if (BSP_PE6_USED == 1)
    cmp     6, r10
    bz      _INIT_PE6                           // if PEID.PEID is 6
#endif

_exit:
    br  _exit                                   //  end of program

_loop:
    br    _loop

#if (BSP_PE1_USED == 1)
_INIT_PE1:
    mov  hilo(_main_PE1), r10
    ldsr  r10, 2, 0                             // FEPC <- #_main
    /* Apply PSW and PC to start user mode */
    feret
    br  _exit
#endif

#if (BSP_PE2_USED == 1)
_INIT_PE2:
    mov  hilo(_main_PE2), r10
    ldsr  r10, 2, 0                             // FEPC <- #_main
    /* Apply PSW and PC to start user mode */
    feret
    br  _exit
#endif

#if (BSP_PE3_USED == 1)
_INIT_PE3:
    mov  hilo(_main_PE3), r10
    ldsr  r10, 2, 0                             // FEPC <- #_main
    /* Apply PSW and PC to start user mode */
    feret
    br  _exit
#endif

#if (BSP_PE4_USED == 1)
_INIT_PE4:
    mov  hilo(_main_PE4), r10
    ldsr  r10, 2, 0                             // FEPC <- #_main
    /* Apply PSW and PC to start user mode */
    feret
    br  _exit
#endif

#if (BSP_PE5_USED == 1)
_INIT_PE5:
    mov  hilo(_main_PE5), r10
    ldsr  r10, 2, 0                             // FEPC <- #_main
    /* Apply PSW and PC to start user mode */
    feret
    br  _exit
#endif

#if (BSP_PE6_USED == 1)
_INIT_PE6:
    mov  hilo(_main_PE6), r10
    ldsr  r10, 2, 0                             // FEPC <- #_main
    /* Apply PSW and PC to start user mode */
    feret
    br  _exit
#endif

#-----------------------------------------------------------------------------------------------------------------------
#  Start Section for exception table (PE1)
#-----------------------------------------------------------------------------------------------------------------------
#if (BSP_PE1_USED == 1)
.section ex_entry_PE1, "ax", %progbits
.global _ex_entry_PE1
.align 4

_ex_entry_PE1:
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
    .extern _EITRAP0_PE1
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
    jr  _INTPR0_PE1                             // INTn(priority0)
    #endif
#endif

    /* Condition: Table reference method OFF and interrupt reduction OFF */
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_INTERRUPT_REDUCTION == 0))
#----EIINTn priority_1
    .align  4
    syncp
    jr _INTPR1_PE1

#----EIINTn priority_2
    .align  4
    syncp
    jr _INTPR2_PE1

#----EIINTn priority_3
    .align  4
    syncp
    jr _INTPR3_PE1

#----EIINTn priority_4
    .align  4
    syncp
    jr _INTPR4_PE1

#----EIINTn priority_5
    .align  4
    syncp
    jr _INTPR5_PE1

#----EIINTn priority_6
    .align  4
    syncp
    jr _INTPR6_PE1

#----EIINTn priority_7
    .align  4
    syncp
    jr _INTPR7_PE1

#----EIINTn priority_8
    .align  4
    syncp
    jr _INTPR8_PE1

#----EIINTn priority_9
    .align  4
    syncp
    jr _INTPR9_PE1

#----EIINTn priority_10
    .align  4
    syncp
    jr _INTPR10_PE1

#----EIINTn priority_11
    .align  4
    syncp
    jr _INTPR11_PE1

#----EIINTn priority_12
    .align  4
    syncp
    jr _INTPR12_PE1

#----EIINTn priority_13
    .align  4
    syncp
    jr _INTPR13_PE1

#----EIINTn priority_14
    .align  4
    syncp
    jr _INTPR14_PE1

#----EIINTn priority_15
    .align  4
    syncp
    jr _INTPR15_PE1
#endif
#endif
#---------------------------------------------- End of exception table ------------------------------------------------#

#-----------------------------------------------------------------------------------------------------------------------
#  Start Section for exception table (PE2)
#-----------------------------------------------------------------------------------------------------------------------
#if (BSP_PE2_USED == 1)
.section ex_entry_PE2, "ax", %progbits
.global _ex_entry_PE2
.align 4

_ex_entry_PE2:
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
    .extern _EITRAP0_PE2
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
    jr  _INTPR0_PE2                             // INTn(priority0)
    #endif
#endif

    /* Condition: Table reference method OFF and interrupt reduction OFF */
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_INTERRUPT_REDUCTION == 0))
#----EIINTn priority_1
    .align  4
    syncp
    jr _INTPR1_PE2

#----EIINTn priority_2
    .align  4
    syncp
    jr _INTPR2_PE2

#----EIINTn priority_3
    .align  4
    syncp
    jr _INTPR3_PE2

#----EIINTn priority_4
    .align  4
    syncp
    jr _INTPR4_PE2

#----EIINTn priority_5
    .align  4
    syncp
    jr _INTPR5_PE2

#----EIINTn priority_6
    .align  4
    syncp
    jr _INTPR6_PE2

#----EIINTn priority_7
    .align  4
    syncp
    jr _INTPR7_PE2

#----EIINTn priority_8
    .align  4
    syncp
    jr _INTPR8_PE2

#----EIINTn priority_9
    .align  4
    syncp
    jr _INTPR9_PE2

#----EIINTn priority_10
    .align  4
    syncp
    jr _INTPR10_PE2

#----EIINTn priority_11
    .align  4
    syncp
    jr _INTPR11_PE2

#----EIINTn priority_12
    .align  4
    syncp
    jr _INTPR12_PE2

#----EIINTn priority_13
    .align  4
    syncp
    jr _INTPR13_PE2

#----EIINTn priority_14
    .align  4
    syncp
    jr _INTPR14_PE2

#----EIINTn priority_15
    .align  4
    syncp
    jr _INTPR15_PE2
#endif
#endif
#---------------------------------------------- End of exception table ------------------------------------------------#

#-----------------------------------------------------------------------------------------------------------------------
#  Start Section for exception table (PE3)
#-----------------------------------------------------------------------------------------------------------------------
#if (BSP_PE3_USED == 1)
.section ex_entry_PE3, "ax", %progbits
.global _ex_entry_PE3
.align 4

_ex_entry_PE3:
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
    .extern _EITRAP0_PE3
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
    jr  _INTPR0_PE3                             // INTn(priority0)
    #endif
#endif

    /* Condition: Table reference method OFF and interrupt reduction OFF */
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_INTERRUPT_REDUCTION == 0))
#----EIINTn priority_1
    .align  4
    syncp
    jr _INTPR1_PE3

#----EIINTn priority_2
    .align  4
    syncp
    jr _INTPR2_PE3

#----EIINTn priority_3
    .align  4
    syncp
    jr _INTPR3_PE3

#----EIINTn priority_4
    .align  4
    syncp
    jr _INTPR4_PE3

#----EIINTn priority_5
    .align  4
    syncp
    jr _INTPR5_PE3

#----EIINTn priority_6
    .align  4
    syncp
    jr _INTPR6_PE3

#----EIINTn priority_7
    .align  4
    syncp
    jr _INTPR7_PE3

#----EIINTn priority_8
    .align  4
    syncp
    jr _INTPR8_PE3

#----EIINTn priority_9
    .align  4
    syncp
    jr _INTPR9_PE3

#----EIINTn priority_10
    .align  4
    syncp
    jr _INTPR10_PE3

#----EIINTn priority_11
    .align  4
    syncp
    jr _INTPR11_PE3

#----EIINTn priority_12
    .align  4
    syncp
    jr _INTPR12_PE3

#----EIINTn priority_13
    .align  4
    syncp
    jr _INTPR13_PE3

#----EIINTn priority_14
    .align  4
    syncp
    jr _INTPR14_PE3

#----EIINTn priority_15
    .align  4
    syncp
    jr _INTPR15_PE3
#endif
#endif
#---------------------------------------------- End of exception table ------------------------------------------------#

#-----------------------------------------------------------------------------------------------------------------------
#  Start Section for exception table (PE4)
#-----------------------------------------------------------------------------------------------------------------------
#if (BSP_PE4_USED == 1)
.section ex_entry_PE4, "ax", %progbits
.global _ex_entry_PE4
.align 4

_ex_entry_PE4:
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
    .extern _EITRAP0_PE4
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
    jr  _INTPR0_PE4                             // INTn(priority0)
    #endif
#endif

    /* Condition: Table reference method OFF and interrupt reduction OFF */
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_INTERRUPT_REDUCTION == 0))
#----EIINTn priority_1
    .align  4
    syncp
    jr _INTPR1_PE4

#----EIINTn priority_2
    .align  4
    syncp
    jr _INTPR2_PE4

#----EIINTn priority_3
    .align  4
    syncp
    jr _INTPR3_PE4

#----EIINTn priority_4
    .align  4
    syncp
    jr _INTPR4_PE4

#----EIINTn priority_5
    .align  4
    syncp
    jr _INTPR5_PE4

#----EIINTn priority_6
    .align  4
    syncp
    jr _INTPR6_PE4

#----EIINTn priority_7
    .align  4
    syncp
    jr _INTPR7_PE4

#----EIINTn priority_8
    .align  4
    syncp
    jr _INTPR8_PE4

#----EIINTn priority_9
    .align  4
    syncp
    jr _INTPR9_PE4

#----EIINTn priority_10
    .align  4
    syncp
    jr _INTPR10_PE4

#----EIINTn priority_11
    .align  4
    syncp
    jr _INTPR11_PE4

#----EIINTn priority_12
    .align  4
    syncp
    jr _INTPR12_PE4

#----EIINTn priority_13
    .align  4
    syncp
    jr _INTPR13_PE4

#----EIINTn priority_14
    .align  4
    syncp
    jr _INTPR14_PE4

#----EIINTn priority_15
    .align  4
    syncp
    jr _INTPR15_PE4
#endif
#endif
#---------------------------------------------- End of exception table ------------------------------------------------#

#-----------------------------------------------------------------------------------------------------------------------
#  Start Section for exception table (PE5)
#-----------------------------------------------------------------------------------------------------------------------
#if (BSP_PE5_USED == 1)
.section ex_entry_PE5, "ax", %progbits
.global _ex_entry_PE5
.align 4

_ex_entry_PE5:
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
    .extern _EITRAP0_PE5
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
    jr  _INTPR0_PE5                             // INTn(priority0)
    #endif
#endif

    /* Condition: Table reference method OFF and interrupt reduction OFF */
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_INTERRUPT_REDUCTION == 0))
#----EIINTn priority_1
    .align  4
    syncp
    jr _INTPR1_PE5

#----EIINTn priority_2
    .align  4
    syncp
    jr _INTPR2_PE5

#----EIINTn priority_3
    .align  4
    syncp
    jr _INTPR3_PE5

#----EIINTn priority_4
    .align  4
    syncp
    jr _INTPR4_PE5

#----EIINTn priority_5
    .align  4
    syncp
    jr _INTPR5_PE5

#----EIINTn priority_6
    .align  4
    syncp
    jr _INTPR6_PE5

#----EIINTn priority_7
    .align  4
    syncp
    jr _INTPR7_PE5

#----EIINTn priority_8
    .align  4
    syncp
    jr _INTPR8_PE5

#----EIINTn priority_9
    .align  4
    syncp
    jr _INTPR9_PE5

#----EIINTn priority_10
    .align  4
    syncp
    jr _INTPR10_PE5

#----EIINTn priority_11
    .align  4
    syncp
    jr _INTPR11_PE5

#----EIINTn priority_12
    .align  4
    syncp
    jr _INTPR12_PE5

#----EIINTn priority_13
    .align  4
    syncp
    jr _INTPR13_PE5

#----EIINTn priority_14
    .align  4
    syncp
    jr _INTPR14_PE5

#----EIINTn priority_15
    .align  4
    syncp
    jr _INTPR15_PE5
#endif
#endif
#---------------------------------------------- End of exception table ------------------------------------------------#

#-----------------------------------------------------------------------------------------------------------------------
#  Start Section for exception table (PE6)
#-----------------------------------------------------------------------------------------------------------------------
#if (BSP_PE6_USED == 1)
.section ex_entry_PE6, "ax", %progbits
.global _ex_entry_PE6
.align 4

_ex_entry_PE6:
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
    .extern _EITRAP0_PE6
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
    jr  _INTPR0_PE6                             // INTn(priority0)
    #endif
#endif

    /* Condition: Table reference method OFF and interrupt reduction OFF */
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_INTERRUPT_REDUCTION == 0))
#----EIINTn priority_1
    .align  4
    syncp
    jr _INTPR1_PE6

#----EIINTn priority_2
    .align  4
    syncp
    jr _INTPR2_PE6

#----EIINTn priority_3
    .align  4
    syncp
    jr _INTPR3_PE6

#----EIINTn priority_4
    .align  4
    syncp
    jr _INTPR4_PE6

#----EIINTn priority_5
    .align  4
    syncp
    jr _INTPR5_PE6

#----EIINTn priority_6
    .align  4
    syncp
    jr _INTPR6_PE6

#----EIINTn priority_7
    .align  4
    syncp
    jr _INTPR7_PE6

#----EIINTn priority_8
    .align  4
    syncp
    jr _INTPR8_PE6

#----EIINTn priority_9
    .align  4
    syncp
    jr _INTPR9_PE6

#----EIINTn priority_10
    .align  4
    syncp
    jr _INTPR10_PE6

#----EIINTn priority_11
    .align  4
    syncp
    jr _INTPR11_PE6

#----EIINTn priority_12
    .align  4
    syncp
    jr _INTPR12_PE6

#----EIINTn priority_13
    .align  4
    syncp
    jr _INTPR13_PE6

#----EIINTn priority_14
    .align  4
    syncp
    jr _INTPR14_PE6

#----EIINTn priority_15
    .align  4
    syncp
    jr _INTPR15_PE6
#endif
#endif
#---------------------------------------------- End of exception table ------------------------------------------------#

#---------------------------------------- End of start up module ------------------------------------------------------#
