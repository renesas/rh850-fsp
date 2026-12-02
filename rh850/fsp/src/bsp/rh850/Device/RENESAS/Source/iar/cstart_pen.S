;/* ${REA_DISCLAIMER_PLACEHOLDER} */

;-----------------------------------------------------------------------------------------------------------------------
;  Includes   <System Includes> , "Project Includes"
;-----------------------------------------------------------------------------------------------------------------------
    #include "memory_regions.h"
    #include "bsp_common_cfg.h"

;-----------------------------------------------------------------------------------------------------------------------
;  Macro definitions (Define MACRO as 0 if it is not already)
;-----------------------------------------------------------------------------------------------------------------------
    #define  BSP_WARM_START_RESET                 0
    #define  BSP_WARM_START_POST_CLOCK            1
    #define  BSP_WARM_START_POST_C                2

#if (USE_FREERTOS == 1)
    #define	__ISR_ENABLED                     0
#else
    #define	__ISR_ENABLED                     1
#endif

    #define  MEV_ADDR                             MEV_ADDRESS_START

;-----------------------------------------------------------------------------------------------------------------------
;------------- Public function delaration
;-----------------------------------------------------------------------------------------------------------------------
    PUBLIC  _cstart_pen

    EXTERN _R_BSP_SpinlockGet
    EXTERN _R_BSP_SpinLockRelease
    EXTERN __MEV_CPU_SYNC_ADDR

    EXTERN __iar_static_base$$GP
    EXTERN __iar_static_base$$TP
    EXTERN __iar_static_base$$EP

    EXTERN _IntVectors_PE1
    EXTERN _IntVectors_PE2
    EXTERN _IntVectors_PE3
    EXTERN _IntVectors_PE4
    EXTERN _IntVectors_PE5
    EXTERN _IntVectors_PE6

    EXTERN  __pe1_stack_top
    EXTERN  __pe1_bss_start
    EXTERN  __pe1_bss_end
    EXTERN  __pe1_data_end
    EXTERN  __pe1_data_start
    EXTERN  __stext_local_ram1

    EXTERN  __pe2_stack_top
    EXTERN  __pe2_bss_start
    EXTERN  __pe2_bss_end
    EXTERN  __pe2_data_end
    EXTERN  __pe2_data_start
    EXTERN  __stext_local_ram2

    EXTERN  __pe3_stack_top
    EXTERN  __pe3_bss_start
    EXTERN  __pe3_bss_end
    EXTERN  __pe3_data_end
    EXTERN  __pe3_data_start
    EXTERN  __stext_local_ram3

    EXTERN  __pe4_stack_top
    EXTERN  __pe4_bss_start
    EXTERN  __pe4_bss_end
    EXTERN  __pe4_data_end
    EXTERN  __pe4_data_start
    EXTERN  __stext_local_ram4

    EXTERN  __pe5_stack_top
    EXTERN  __pe5_bss_start
    EXTERN  __pe5_bss_end
    EXTERN  __pe5_data_end
    EXTERN  __pe5_data_start
    EXTERN  __stext_local_ram5

    EXTERN  __pe6_stack_top
    EXTERN  __pe6_bss_start
    EXTERN  __pe6_bss_end
    EXTERN  __pe6_data_end
    EXTERN  __pe6_data_start
    EXTERN  __stext_local_ram6

    EXTERN  __ram_self_pe6_bss_start
    EXTERN  __ram_self_pe6_bss_end
    EXTERN  __ram_self_pe6_data_end
    EXTERN  __ram_self_pe6_data_start
    EXTERN  __stext_local_ram_self_pe6

    EXTERN  _main_PE1
    EXTERN  _main_PE2
    EXTERN  _main_PE3
    EXTERN  _main_PE4
    EXTERN  _main_PE5
    EXTERN  _main_PE6

    EXTERN _INTPR0_PE1
    EXTERN _INTPR1_PE1
    EXTERN _INTPR2_PE1
    EXTERN _INTPR3_PE1
    EXTERN _INTPR4_PE1
    EXTERN _INTPR5_PE1
    EXTERN _INTPR6_PE1
    EXTERN _INTPR7_PE1
    EXTERN _INTPR8_PE1
    EXTERN _INTPR9_PE1
    EXTERN _INTPR10_PE1
    EXTERN _INTPR11_PE1
    EXTERN _INTPR12_PE1
    EXTERN _INTPR13_PE1
    EXTERN _INTPR14_PE1
    EXTERN _INTPR15_PE1

    EXTERN _INTPR0_PE2
    EXTERN _INTPR1_PE2
    EXTERN _INTPR2_PE2
    EXTERN _INTPR3_PE2
    EXTERN _INTPR4_PE2
    EXTERN _INTPR5_PE2
    EXTERN _INTPR6_PE2
    EXTERN _INTPR7_PE2
    EXTERN _INTPR8_PE2
    EXTERN _INTPR9_PE2
    EXTERN _INTPR10_PE2
    EXTERN _INTPR11_PE2
    EXTERN _INTPR12_PE2
    EXTERN _INTPR13_PE2
    EXTERN _INTPR14_PE2
    EXTERN _INTPR15_PE2

    EXTERN _INTPR0_PE3
    EXTERN _INTPR1_PE3
    EXTERN _INTPR2_PE3
    EXTERN _INTPR3_PE3
    EXTERN _INTPR4_PE3
    EXTERN _INTPR5_PE3
    EXTERN _INTPR6_PE3
    EXTERN _INTPR7_PE3
    EXTERN _INTPR8_PE3
    EXTERN _INTPR9_PE3
    EXTERN _INTPR10_PE3
    EXTERN _INTPR11_PE3
    EXTERN _INTPR12_PE3
    EXTERN _INTPR13_PE3
    EXTERN _INTPR14_PE3
    EXTERN _INTPR15_PE3

    EXTERN _INTPR0_PE4
    EXTERN _INTPR1_PE4
    EXTERN _INTPR2_PE4
    EXTERN _INTPR3_PE4
    EXTERN _INTPR4_PE4
    EXTERN _INTPR5_PE4
    EXTERN _INTPR6_PE4
    EXTERN _INTPR7_PE4
    EXTERN _INTPR8_PE4
    EXTERN _INTPR9_PE4
    EXTERN _INTPR10_PE4
    EXTERN _INTPR11_PE4
    EXTERN _INTPR12_PE4
    EXTERN _INTPR13_PE4
    EXTERN _INTPR14_PE4
    EXTERN _INTPR15_PE4

    EXTERN _INTPR0_PE5
    EXTERN _INTPR1_PE5
    EXTERN _INTPR2_PE5
    EXTERN _INTPR3_PE5
    EXTERN _INTPR4_PE5
    EXTERN _INTPR5_PE5
    EXTERN _INTPR6_PE5
    EXTERN _INTPR7_PE5
    EXTERN _INTPR8_PE5
    EXTERN _INTPR9_PE5
    EXTERN _INTPR10_PE5
    EXTERN _INTPR11_PE5
    EXTERN _INTPR12_PE5
    EXTERN _INTPR13_PE5
    EXTERN _INTPR14_PE5
    EXTERN _INTPR15_PE5

    EXTERN _INTPR0_PE6
    EXTERN _INTPR1_PE6
    EXTERN _INTPR2_PE6
    EXTERN _INTPR3_PE6
    EXTERN _INTPR4_PE6
    EXTERN _INTPR5_PE6
    EXTERN _INTPR6_PE6
    EXTERN _INTPR7_PE6
    EXTERN _INTPR8_PE6
    EXTERN _INTPR9_PE6
    EXTERN _INTPR10_PE6
    EXTERN _INTPR11_PE6
    EXTERN _INTPR12_PE6
    EXTERN _INTPR13_PE6
    EXTERN _INTPR14_PE6
    EXTERN _INTPR15_PE6

    EXTERN __copy_data
    EXTERN __clear_bss
    EXTERN __Ram_Init
    EXTERN _DummyIsr
    EXTERN _SystemInit
#if (USE_FREERTOS == 1)
    EXTERN _vIrq_Handler
#endif

;-----------------------------------------------------------------------------------------------------------------------
;  startup
;-----------------------------------------------------------------------------------------------------------------------
    SECTION  .text:CODE(2)

_cstart_pen:
    /* Initialize the stack pointer for the current PE before any function call. */
    stsr    0, r10, 2                           /* Read PEID.PEID. */

#if (BSP_PE1_USED == 1)
    cmp     1, r10
    bnz     _Try_PE2_Stack
    mov     __pe1_stack_top, SP
    jr      _Stack_Setup_Complete
_Try_PE2_Stack:
#endif

#if (BSP_PE2_USED == 1)
    cmp     2, r10
    bnz     _Try_PE3_Stack
    mov     __pe2_stack_top, SP
    jr      _Stack_Setup_Complete
_Try_PE3_Stack:
#endif

#if (BSP_PE3_USED == 1)
    cmp     3, r10
    bnz     _Try_PE4_Stack
    mov     __pe3_stack_top, SP
    jr      _Stack_Setup_Complete
_Try_PE4_Stack:
#endif

#if (BSP_PE4_USED == 1)
    cmp     4, r10
    bnz     _Try_PE5_Stack
    mov     __pe4_stack_top, SP
    jr      _Stack_Setup_Complete
_Try_PE5_Stack:
#endif

#if (BSP_PE5_USED == 1)
    cmp     5, r10
    bnz     _Try_PE6_Stack
    mov     __pe5_stack_top, SP
    jr      _Stack_Setup_Complete
_Try_PE6_Stack:
#endif

#if (BSP_PE6_USED == 1)
    cmp     6, r10
    bnz     _Stack_Pointer_Unavailable
    mov     __pe6_stack_top, SP
    jr      _Stack_Setup_Complete
#endif

_Stack_Pointer_Unavailable:
    jr      _Stack_Pointer_Unavailable          /* Prevent execution with an invalid SP. */

_Stack_Setup_Complete:

    /* Initialize compiler-reserved base registers. */
    mov     __iar_static_base$$GP, GP           /* Initialize the global pointer. */
    mov     __iar_static_base$$TP, TP           /* Initialize the text pointer (r5). */
    mov     __iar_static_base$$EP, EP           /* Initialize the element pointer. */

    mov     r0, r10                             /* initialize r10 to default value */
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
    stsr   0, r10, 2                            ; get PEID.PEID
    mov    1, r12
    shl    r10, r12
    cmp    r11, r12
    bnz    _L1_Ram_Init_Skip
    jarl   __Ram_Init, lp
    /* Release lock for other cores */
    mov    __MEV_CPU_SYNC_ADDR, r6
    jarl   _R_BSP_SpinLockRelease, lp

_L1_Ram_Init_Skip:
    /* Waiting CPUn Initial the common RAM */
    mov    __MEV_CPU_SYNC_ADDR, r6
    jarl   _R_BSP_SpinlockGet, lp
    mov    __MEV_CPU_SYNC_ADDR, r6
    jarl   _R_BSP_SpinLockRelease, lp
#endif

    stsr    0, r10, 2                           /*  get PEID.PEID */
#if (BSP_PE1_USED == 1)
    cmp     1, r10
    bz M:   _PE1_Initialization                 /*  if PEID.PEID is 1 */
#endif
#if (BSP_PE2_USED == 1)
    cmp     2, r10
    bz M:   _PE2_Initialization                 /*  if PEID.PEID is 2 */
#endif
#if (BSP_PE3_USED == 1)
    cmp     3, r10
    bz M:   _PE3_Initialization                 /*  if PEID.PEID is 3 */
#endif
#if (BSP_PE4_USED == 1)
    cmp     4, r10
    bz M:   _PE4_Initialization                 /*  if PEID.PEID is 4 */
#endif
#if (BSP_PE5_USED == 1)
    cmp     5, r10
    bz M:   _PE5_Initialization                 /*  if PEID.PEID is 5 */
#endif
#if (BSP_PE6_USED == 1)
    cmp     6, r10
    bz M:   _PE6_Initialization                 /*  if PEID.PEID is 6 */
#endif

;-----------------------------------------------------------------------------------------------------------------------
;  PEn Initialization
;-----------------------------------------------------------------------------------------------------------------------
#if (BSP_PE1_USED == 1)
_PE1_Initialization:
    /* Copy initialized RAM data from ROM to RAM */
    /* Local RAM 1 */
    mov  __pe1_data_start, r6
    mov  __pe1_data_end, r7
    mov  __stext_local_ram1, r8
    jarl  __copy_data, lp

    /* Initialization of the stack pointer */
    /* Zero out BSS for PE1 */
    mov  __pe1_bss_start, r6
    mov  __pe1_bss_end, r7
    jarl  __clear_bss, lp

    /* Initialization of the interrupt base pointer */
    mov    _IntVectors_PE1, r10
    ldsr  r10, 4, 1                             /* INTBP */
    /* First set EBASE register address (set to "ex_entry_PE1" function) */
    mov   _ex_entry_PE1, r10
    jr    _skip
#endif

#if (BSP_PE2_USED == 1)
_PE2_Initialization:
    /* Copy initialized RAM data from ROM to RAM */
    /* Local RAM 2 */
    mov  __pe2_data_start, r6
    mov  __pe2_data_end, r7
    mov  __stext_local_ram2, r8
    jarl  __copy_data, lp

    /* Initialization of the stack pointer */
    /* Zero out BSS for PE1 */
    mov  __pe2_bss_start, r6
    mov  __pe2_bss_end, r7
    jarl  __clear_bss, lp

    /* Initialization of the interrupt base pointer */
    mov    _IntVectors_PE2, r10
    ldsr  r10, 4, 1                             /* INTBP */
    /* First set EBASE register address (set to "ex_entry_PE2" function) */
    mov   _ex_entry_PE2, r10
    jr    _skip
#endif

#if (BSP_PE3_USED == 1)
_PE3_Initialization:
    /* Copy initialized RAM data from ROM to RAM */
    /* Local RAM 3 */
    mov  __pe3_data_start, r6
    mov  __pe3_data_end, r7
    mov  __stext_local_ram3, r8
    jarl  __copy_data, lp

    /* Initialization of the stack pointer */
    /* Zero out BSS for PE1 */
    mov  __pe3_bss_start, r6
    mov  __pe3_bss_end, r7
    jarl  __clear_bss, lp

    /* Initialization of the interrupt base pointer */
    mov    _IntVectors_PE3, r10
    ldsr  r10, 4, 1                             /* INTBP */
    /* First set EBASE register address (set to "ex_entry_PE3" function) */
    mov   _ex_entry_PE3, r10
    jr    _skip
#endif

#if (BSP_PE4_USED == 1)
_PE4_Initialization:
    /* Copy initialized RAM data from ROM to RAM */
    /* Local RAM 4 */
    mov  __pe4_data_start, r6
    mov  __pe4_data_end, r7
    mov  __stext_local_ram4, r8
    jarl  __copy_data, lp

    /* Initialization of the stack pointer */
    /* Zero out BSS for PE1 */
    mov  __pe4_bss_start, r6
    mov  __pe4_bss_end, r7
    jarl  __clear_bss, lp

    /* Initialization of the interrupt base pointer */
    mov    _IntVectors_PE4, r10
    ldsr  r10, 4, 1                             /* INTBP */
    /* First set EBASE register address (set to "ex_entry_PE4" function) */
    mov   _ex_entry_PE4, r10
    jr    _skip
#endif

#if (BSP_PE5_USED == 1)
_PE5_Initialization:
    /* Copy initialized RAM data from ROM to RAM */
    /* Local RAM 5 */
    mov  __pe5_data_start, r6
    mov  __pe5_data_end, r7
    mov  __stext_local_ram5, r8
    jarl  __copy_data, lp

    /* Initialization of the stack pointer */
    /* Zero out BSS for PE1 */
    mov  __pe5_bss_start, r6
    mov  __pe5_bss_end, r7
    jarl  __clear_bss, lp

    /* Initialization of the interrupt base pointer */
    mov    _IntVectors_PE5, r10
    ldsr  r10, 4, 1                             /* INTBP */
    /* First set EBASE register address (set to "ex_entry_PE5" function) */
    mov   _ex_entry_PE5, r10
    jr    _skip
#endif

#if (BSP_PE6_USED == 1)
_PE6_Initialization:
    /* Copy initialized RAM data from ROM to RAM */
    /* Local RAM CPU6 */
    mov  __pe6_data_start, r6
    mov  __pe6_data_end, r7
    mov  __stext_local_ram6, r8
    jarl  __copy_data, lp

    /* Local RAM self CPU6 */
    mov  __ram_self_pe6_data_start, r6
    mov  __ram_self_pe6_data_end, r7
    mov  __stext_local_ram_self_pe6, r8
    jarl  __copy_data, lp

    /* Initialization of the stack pointer */
    /* Zero out BSS for PE6 */
    mov  __pe6_bss_start, r6
    mov  __pe6_bss_end, r7
    jarl  __clear_bss, lp

    /* Zero out BSS for PE6 */
    mov  __ram_self_pe6_bss_start, r6
    mov  __ram_self_pe6_bss_end, r7
    jarl  __clear_bss, lp

    /* Initialization of the interrupt base pointer */
    mov    _IntVectors_PE6, r10
    ldsr  r10, 4, 1                             /* INTBP */
    /* First set EBASE register address (set to "ex_entry_PE6" function) */
    mov   _ex_entry_PE6, r10
    jr    _skip
#endif

_skip:
    /* Compute RINT and DV bits */
    mov   r0, r11                              ; Initialize r11 to 0 (clear all bits)
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD != 0) || (BSP_INTERRUPT_REDUCTION == 1))
    ori   0x00000001, r11, r11                           ; Set RINT bit (bit 0) for interrupt reduction
#endif

#if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0)
    ori   0x00000002, r11, r11                           ; Set DV bit (bit 1) for direct vector interrupt
#endif
    or    r11, r10
    ldsr  r10, 3, 1 ; EBASE
    synci

#if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
  /* Extend Priority Interrupt */
  mov r0, r11                   /* Initialize r11 to 0 (clear all bits) */
  mov r0, r12                   /* Initialize r12 to 0 (clear all bits) */

  stsr  13, r11, 2
  mov   0x00000002, r12
  or    r12, r11                /* Set EPL bit (bit 1) for interrupt priority level extension */
  ldsr  r11, 13, 2 /* INTCFG */
  synci

  stsr  13, r11, 2              /* Read INTCFG register */
  andi  0x00000002, r11,r12     /* Extract EPL bit (check if extended priority is set) */
  cmp r0, r12
  bz M: _Use_Base_Priority        /* if EPL = 0, use base priority (16 levels) */

  stsr  14, r11, 2
  mov   0x0000003F, r12
  or    r12, r11                /* Set PLM bit (bit 0:5) to acceptable priority is 0 to 62 */
  ldsr  r11, 14, 2 /* PLMR */

  stsr  5, r11, 0
  mov   0x03F00000, r12
  or    r12, r11                /* Set EIMASK bit (bit 20:25) to acceptable priority is 0 to 62 */
  ldsr  r11, 5, 0  /* PSW */
  synci

_Use_Base_Priority:
#endif

    /* then set 1 to PSW.EBV -> RBASE!=EBASE */
    stsr  5, r10, 0                             /* PSW */
    mov   0x8000, r11                           /* CUx_EBV */
    or    r11, r10
    ldsr  r10, 5, 0                             /* PSW */
    synci

    /* Perform MCU initialization */
    jarl _SystemInit, lp
    syncp

    /* enable interrupt */
#if (__ISR_ENABLED == 1)
    ei
#endif

    /* set various flags to PSW via FEPSW */
    stsr  5, r10, 0                             /* r10 <- PSW */
    ldsr  r10, 3, 0                             /* FEPSW <- r10 */
    mov  _exit, lp                             /* lp <- _exit */
    /* Jump to main()*/

;-----------------------------------------------------------------------------------------------------------------------
; jump to entry point of each PE main function
;-----------------------------------------------------------------------------------------------------------------------

    stsr    0, r10, 2                           /* get PEID.PEID */
#if (BSP_PE1_USED == 1)
    cmp     1, r10
    bz M:   _INIT_PE1                           /* if PEID.PEID is 1 */
#endif
#if (BSP_PE2_USED == 1)
    cmp     2, r10
    bz M:   _INIT_PE2                           /* if PEID.PEID is 2 */
#endif
#if (BSP_PE3_USED == 1)
    cmp     3, r10
    bz M:   _INIT_PE3                           /* if PEID.PEID is 3 */
#endif
#if (BSP_PE4_USED == 1)
    cmp     4, r10
    bz M:   _INIT_PE4                           /* if PEID.PEID is 4 */
#endif
#if (BSP_PE5_USED == 1)
    cmp     5, r10
    bz M:   _INIT_PE5                           /* if PEID.PEID is 5 */
#endif
#if (BSP_PE6_USED == 1)
    cmp     6, r10
    bz M:   _INIT_PE6                           /* if PEID.PEID is 6 */
#endif

_exit:
    br  _exit                                   /* end of program */

_loop:
    br    _loop

#if (BSP_PE1_USED == 1)
_INIT_PE1:
    mov  _main_PE1, r10
    ldsr  r10, 2, 0                             /* FEPC <- _main */
    /* apply PSW and PC to start user mode */
    feret
    jr   _exit
#endif

#if (BSP_PE2_USED == 1)
_INIT_PE2:
    mov  _main_PE2, r10
    ldsr  r10, 2, 0                             /* FEPC <- _main */
    /* apply PSW and PC to start user mode */
    feret
    jr   _exit
#endif

#if (BSP_PE3_USED == 1)
_INIT_PE3:
    mov  _main_PE3, r10
    ldsr  r10, 2, 0                             /* FEPC <- _main */
    /* apply PSW and PC to start user mode */
    feret
    jr   _exit
#endif

#if (BSP_PE4_USED == 1)
_INIT_PE4:
    mov  _main_PE4, r10
    ldsr  r10, 2, 0                             /* FEPC <- _main */
    /* apply PSW and PC to start user mode */
    feret
    jr   _exit
#endif

#if (BSP_PE5_USED == 1)
_INIT_PE5:
    mov  _main_PE5, r10
    ldsr  r10, 2, 0                             /* FEPC <- _main */
    /* apply PSW and PC to start user mode */
    feret
    jr   _exit
#endif

#if (BSP_PE6_USED == 1)
_INIT_PE6:
    mov  _main_PE6, r10
    ldsr  r10, 2, 0                             /* FEPC <- _main */
    /* apply PSW and PC to start user mode */
    feret
    jr   _exit
#endif

;-----------------------------------------------------------------------------------------------------------------------
;  Start Section for exception table (PE1)
;-----------------------------------------------------------------------------------------------------------------------
#if (BSP_PE1_USED == 1)
    PUBLIC _ex_entry_PE1
    SECTION `ex_entry_PE1`:CODE(2)


_ex_entry_PE1:
;----RESET
    ALIGN  4
    jr _DummyIsr

;----SYSERR
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----FETRAP
    ALIGN  4
    jr _DummyIsr

;----TRAP0
    ALIGN  4
#if (USE_FREERTOS == 1)
    EXTERN _vTRAP0_Handler
    jr _vTRAP0_Handler
#else
    jr _DummyIsr
#endif

;----TRAP1
    ALIGN  4
    jr _DummyIsr

;----RIEX
    ALIGN  4
    jr _DummyIsr

;----FPP/FPI
    ALIGN  4
    jr    _DummyIsr

;----UCPOP
    ALIGN  4
    jr _DummyIsr

;----MIP_MDP
    ALIGN  4
    jr _DummyIsr

;----PIE
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----MAE_MAEX
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----FENMI
    ALIGN  4
    EXTERN _FENMI
    syncp
    jr _FENMI

;----FEINT
    ALIGN  4
    EXTERN _FEINT
    syncp
    jr _FEINT

;----EIINTn priority_0
    ALIGN  4
    syncp
#if (USE_FREERTOS == 1)
    EXTERN _vIrq_Handler
    jr _vIrq_Handler
#else
	#if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
  	  jr  _DummyIsr ; INTn(priority0)
	#else
  	  jr  _INTPR0_PE1 ; INTn(priority0)
    #endif
#endif

    /* Condition: Table reference method OFF and interrupt reduction OFF */
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_INTERRUPT_REDUCTION == 0))
;----EIINTn priority_1
    ALIGN  4
    syncp
    jr _INTPR1_PE1

;----EIINTn priority_2
    ALIGN  4
    syncp
    jr _INTPR2_PE1

;----EIINTn priority_3
    ALIGN  4
    syncp
    jr _INTPR3_PE1

;----EIINTn priority_4
    ALIGN  4
    syncp
    jr _INTPR4_PE1

;----EIINTn priority_5
    ALIGN  4
    syncp
    jr _INTPR5_PE1

;----EIINTn priority_6
    ALIGN  4
    syncp
    jr _INTPR6_PE1

;----EIINTn priority_7
    ALIGN  4
    syncp
    jr _INTPR7_PE1

;----EIINTn priority_8
    ALIGN  4
    syncp
    jr _INTPR8_PE1

;----EIINTn priority_9
    ALIGN  4
    syncp
    jr _INTPR9_PE1

;----EIINTn priority_10
    ALIGN  4
    syncp
    jr _INTPR10_PE1

;----EIINTn priority_11
    ALIGN  4
    syncp
    jr _INTPR11_PE1

;----EIINTn priority_12
    ALIGN  4
    syncp
    jr _INTPR12_PE1

;----EIINTn priority_13
    ALIGN  4
    syncp
    jr _INTPR13_PE1

;----EIINTn priority_14
    ALIGN  4
    syncp
    jr _INTPR14_PE1

;----EIINTn priority_15
    ALIGN  4
    syncp
    jr _INTPR15_PE1
#endif
#endif

;------------------------------------------------- End of exception table ---------------------------------------------;

;-----------------------------------------------------------------------------------------------------------------------
;  Start Section for exception table (PE2)
;-----------------------------------------------------------------------------------------------------------------------
#if (BSP_PE2_USED == 1)
    PUBLIC _ex_entry_PE2
    SECTION `ex_entry_PE2`:CODE(2)

_ex_entry_PE2:
;----RESET
    ALIGN  4
    jr _DummyIsr

;----SYSERR
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----FETRAP
    ALIGN  4
    jr _DummyIsr

;----TRAP0
    ALIGN  4
#if (USE_FREERTOS == 1)
    EXTERN _vTRAP0_Handler
    jr _vTRAP0_Handler
#else
    jr _DummyIsr
#endif

;----TRAP1
    ALIGN  4
    jr _DummyIsr

;----RIEX
    ALIGN  4
    jr _DummyIsr

;----FPP/FPI
    ALIGN  4
    jr    _DummyIsr

;----UCPOP
    ALIGN  4
    jr _DummyIsr

;----MIP_MDP
    ALIGN  4
    jr _DummyIsr

;----PIE
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----MAE_MAEX
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----FENMI
    ALIGN  4
    EXTERN _FENMI
    syncp
    jr _FENMI

;----FEINT
    ALIGN  4
    EXTERN _FEINT
    syncp
    jr _FEINT

;----EIINTn priority_0
    ALIGN  4
    syncp
#if (USE_FREERTOS == 1)
    EXTERN _vIrq_Handler
    jr _vIrq_Handler
#else
	#if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
  	  jr  _DummyIsr ; INTn(priority0)
	#else
  	  jr  _INTPR0_PE2 ; INTn(priority0)
    #endif
#endif

  ; Condition: Table reference method OFF and interrupt reduction OFF
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_INTERRUPT_REDUCTION == 0))
;----EIINTn priority_1
    ALIGN  4
    syncp
    jr _INTPR1_PE2

;----EIINTn priority_2
    ALIGN  4
    syncp
    jr _INTPR2_PE2

;----EIINTn priority_3
    ALIGN  4
    syncp
    jr _INTPR3_PE2

;----EIINTn priority_4
    ALIGN  4
    syncp
    jr _INTPR4_PE2

;----EIINTn priority_5
    ALIGN  4
    syncp
    jr _INTPR5_PE2

;----EIINTn priority_6
    ALIGN  4
    syncp
    jr _INTPR6_PE2

;----EIINTn priority_7
    ALIGN  4
    syncp
    jr _INTPR7_PE2

;----EIINTn priority_8
    ALIGN  4
    syncp
    jr _INTPR8_PE2

;----EIINTn priority_9
    ALIGN  4
    syncp
    jr _INTPR9_PE2

;----EIINTn priority_10
    ALIGN  4
    syncp
    jr _INTPR10_PE2

;----EIINTn priority_11
    ALIGN  4
    syncp
    jr _INTPR11_PE2

;----EIINTn priority_12
    ALIGN  4
    syncp
    jr _INTPR12_PE2

;----EIINTn priority_13
    ALIGN  4
    syncp
    jr _INTPR13_PE2

;----EIINTn priority_14
    ALIGN  4
    syncp
    jr _INTPR14_PE2

;----EIINTn priority_15
    ALIGN  4
    syncp
    jr _INTPR15_PE2
#endif
#endif

;------------------------------------------------- End of exception table ---------------------------------------------;

;-----------------------------------------------------------------------------------------------------------------------
;  Start Section for exception table (PE3)
;-----------------------------------------------------------------------------------------------------------------------
#if (BSP_PE3_USED == 1)
    PUBLIC _ex_entry_PE3
    SECTION `ex_entry_PE3`:CODE(2)

_ex_entry_PE3:
;----RESET
    ALIGN  4
    jr _DummyIsr

;----SYSERR
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----FETRAP
    ALIGN  4
    jr _DummyIsr

;----TRAP0
    ALIGN  4
#if (USE_FREERTOS == 1)
    EXTERN _vTRAP0_Handler
    jr _vTRAP0_Handler
#else
    jr _DummyIsr
#endif

;----TRAP1
    ALIGN  4
    jr _DummyIsr

;----RIEX
    ALIGN  4
    jr _DummyIsr

;----FPP/FPI
    ALIGN  4
    jr _DummyIsr

;----UCPOP
    ALIGN  4
    jr _DummyIsr

;----MIP_MDP
    ALIGN  4
    jr _DummyIsr

;----PIE
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----MAE_MAEX
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----FENMI
    ALIGN  4
    EXTERN _FENMI
    syncp
    jr _FENMI

;----FEINT
    ALIGN  4
    EXTERN _FEINT
    syncp
    jr _FEINT

;----EIINTn priority_0
    ALIGN  4
    syncp
#if (USE_FREERTOS == 1)
    EXTERN _vIrq_Handler
    jr _vIrq_Handler
#else
	#if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
  	  jr  _DummyIsr ; INTn(priority0)
	#else
  	  jr  _INTPR0_PE3 ; INTn(priority0)
    #endif
#endif

    /* Condition: Table reference method OFF and interrupt reduction OFF */
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_INTERRUPT_REDUCTION == 0))
;----EIINTn priority_1
    ALIGN  4
    syncp
    jr _INTPR1_PE3

;----EIINTn priority_2
    ALIGN  4
    syncp
    jr _INTPR2_PE3

;----EIINTn priority_3
    ALIGN  4
    syncp
    jr _INTPR3_PE3

;----EIINTn priority_4
    ALIGN  4
    syncp
    jr _INTPR4_PE3

;----EIINTn priority_5
    ALIGN  4
    syncp
    jr _INTPR5_PE3

;----EIINTn priority_6
    ALIGN  4
    syncp
    jr _INTPR6_PE3

;----EIINTn priority_7
    ALIGN  4
    syncp
    jr _INTPR7_PE3

;----EIINTn priority_8
    ALIGN  4
    syncp
    jr _INTPR8_PE3

;----EIINTn priority_9
    ALIGN  4
    syncp
    jr _INTPR9_PE3

;----EIINTn priority_10
    ALIGN  4
    syncp
    jr _INTPR10_PE3

;----EIINTn priority_11
    ALIGN  4
    syncp
    jr _INTPR11_PE3

;----EIINTn priority_12
    ALIGN  4
    syncp
    jr _INTPR12_PE3

;----EIINTn priority_13
    ALIGN  4
    syncp
    jr _INTPR13_PE3

;----EIINTn priority_14
    ALIGN  4
    syncp
    jr _INTPR14_PE3

;----EIINTn priority_15
    ALIGN  4
    syncp
    jr _INTPR15_PE3
#endif
#endif

;------------------------------------------------- End of exception table ---------------------------------------------;

;-----------------------------------------------------------------------------------------------------------------------
;  Start Section for exception table (PE4)
;-----------------------------------------------------------------------------------------------------------------------
#if (BSP_PE4_USED == 1)
    PUBLIC _ex_entry_PE4
    SECTION `ex_entry_PE4`:CODE(2)

_ex_entry_PE4:
;----RESET
    ALIGN  4
    jr _DummyIsr

;----SYSERR
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----FETRAP
    ALIGN  4
    jr _DummyIsr

;----TRAP0
    ALIGN  4
#if (USE_FREERTOS == 1)
    EXTERN _vTRAP0_Handler
    jr _vTRAP0_Handler
#else
    jr _DummyIsr
#endif

;----TRAP1
    ALIGN  4
    jr _DummyIsr

;----RIEX
    ALIGN  4
    jr _DummyIsr

;----FPP/FPI
    ALIGN  4
    jr _DummyIsr

;----UCPOP
    ALIGN  4
    jr _DummyIsr

;----MIP_MDP
    ALIGN  4
    jr _DummyIsr

;----PIE
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----MAE_MAEX
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----FENMI
    ALIGN  4
    EXTERN _FENMI
    syncp
    jr _FENMI

;----FEINT
    ALIGN  4
    EXTERN _FEINT
    syncp
    jr _FEINT

;----EIINTn priority_0
    ALIGN  4
    syncp
#if (USE_FREERTOS == 1)
    EXTERN _vIrq_Handler
    jr _vIrq_Handler
#else
	#if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
  	  jr  _DummyIsr ; INTn(priority0)
	#else
  	  jr  _INTPR0_PE4 ; INTn(priority0)
    #endif
#endif

    /* Condition: Table reference method OFF and interrupt reduction OFF */
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_INTERRUPT_REDUCTION == 0))
;----EIINTn priority_1
    ALIGN  4
    syncp
    jr _INTPR1_PE4

;----EIINTn priority_2
    ALIGN  4
    syncp
    jr _INTPR2_PE4

;----EIINTn priority_3
    ALIGN  4
    syncp
    jr _INTPR3_PE4

;----EIINTn priority_4
    ALIGN  4
    syncp
    jr _INTPR4_PE4

;----EIINTn priority_5
    ALIGN  4
    syncp
    jr _INTPR5_PE4

;----EIINTn priority_6
    ALIGN  4
    syncp
    jr _INTPR6_PE4

;----EIINTn priority_7
    ALIGN  4
    syncp
    jr _INTPR7_PE4

;----EIINTn priority_8
    ALIGN  4
    syncp
    jr _INTPR8_PE4

;----EIINTn priority_9
    ALIGN  4
    syncp
    jr _INTPR9_PE4

;----EIINTn priority_10
    ALIGN  4
    syncp
    jr _INTPR10_PE4

;----EIINTn priority_11
    ALIGN  4
    syncp
    jr _INTPR11_PE4

;----EIINTn priority_12
    ALIGN  4
    syncp
    jr _INTPR12_PE4

;----EIINTn priority_13
    ALIGN  4
    syncp
    jr _INTPR13_PE4

;----EIINTn priority_14
    ALIGN  4
    syncp
    jr _INTPR14_PE4

;----EIINTn priority_15
    ALIGN  4
    syncp
    jr _INTPR15_PE4
#endif
#endif

;------------------------------------------------- End of exception table ---------------------------------------------;

;-----------------------------------------------------------------------------------------------------------------------
;  Start Section for exception table (PE5)
;-----------------------------------------------------------------------------------------------------------------------
#if (BSP_PE5_USED == 1)
    PUBLIC _ex_entry_PE5
    SECTION `ex_entry_PE5`:CODE(2)

_ex_entry_PE5:
;----RESET
    ALIGN  4
    jr _DummyIsr

;----SYSERR
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----FETRAP
    ALIGN  4
    jr _DummyIsr

;----TRAP0
    ALIGN  4
#if (USE_FREERTOS == 1)
    EXTERN _vTRAP0_Handler
    jr _vTRAP0_Handler
#else
    jr _DummyIsr
#endif

;----TRAP1
    ALIGN  4
    jr _DummyIsr

;----RIEX
    ALIGN  4
    jr _DummyIsr

;----FPP/FPI
    ALIGN  4
    jr _DummyIsr

;----UCPOP
    ALIGN  4
    jr _DummyIsr

;----MIP_MDP
    ALIGN  4
    jr _DummyIsr

;----PIE
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----MAE_MAEX
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----FENMI
    ALIGN  4
    EXTERN _FENMI
    syncp
    jr _FENMI

;----FEINT
    ALIGN  4
    EXTERN _FEINT
    syncp
    jr _FEINT

;----EIINTn priority_0
    ALIGN  4
    syncp
#if (USE_FREERTOS == 1)
    EXTERN _vIrq_Handler
    jr _vIrq_Handler
#else
	#if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
      jr  _DummyIsr ; INTn(priority0)
	#else
  	  jr  _INTPR0_PE5 ; INTn(priority0)
    #endif
#endif

    /* Condition: Table reference method OFF and interrupt reduction OFF */
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_INTERRUPT_REDUCTION == 0))
;----EIINTn priority_1
    ALIGN  4
    syncp
    jr _INTPR1_PE5

;----EIINTn priority_2
    ALIGN  4
    syncp
    jr _INTPR2_PE5

;----EIINTn priority_3
    ALIGN  4
    syncp
    jr _INTPR3_PE5

;----EIINTn priority_4
    ALIGN  4
    syncp
    jr _INTPR4_PE5

;----EIINTn priority_5
    ALIGN  4
    syncp
    jr _INTPR5_PE5

;----EIINTn priority_6
    ALIGN  4
    syncp
    jr _INTPR6_PE5

;----EIINTn priority_7
    ALIGN  4
    syncp
    jr _INTPR7_PE5

;----EIINTn priority_8
    ALIGN  4
    syncp
    jr _INTPR8_PE5

;----EIINTn priority_9
    ALIGN  4
    syncp
    jr _INTPR9_PE5

;----EIINTn priority_10
    ALIGN  4
    syncp
    jr _INTPR10_PE5

;----EIINTn priority_11
    ALIGN  4
    syncp
    jr _INTPR11_PE5

;----EIINTn priority_12
    ALIGN  4
    syncp
    jr _INTPR12_PE5

;----EIINTn priority_13
    ALIGN  4
    syncp
    jr _INTPR13_PE5

;----EIINTn priority_14
    ALIGN  4
    syncp
    jr _INTPR14_PE5

;----EIINTn priority_15
    ALIGN  4
    syncp
    jr _INTPR15_PE5
#endif
#endif

;------------------------------------------------- End of exception table ---------------------------------------------;

;-----------------------------------------------------------------------------------------------------------------------
;  Start Section for exception table (PE6)
;-----------------------------------------------------------------------------------------------------------------------
#if (BSP_PE6_USED == 1)
    PUBLIC _ex_entry_PE6
    SECTION `ex_entry_PE6`:CODE(2)

_ex_entry_PE6:
;----RESET
    ALIGN  4
    jr _DummyIsr

;----SYSERR
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----FETRAP
    ALIGN  4
    jr _DummyIsr

;----TRAP0
    ALIGN  4
#if (USE_FREERTOS == 1)
    EXTERN _vTRAP0_Handler
    jr _vTRAP0_Handler
#else
    jr _DummyIsr
#endif

;----TRAP1
    ALIGN  4
    jr _DummyIsr

;----RIEX
    ALIGN  4
    jr _DummyIsr

;----FPP/FPI
    ALIGN  4
    jr _DummyIsr

;----UCPOP
    ALIGN  4
    jr _DummyIsr

;----MIP_MDP
    ALIGN  4
    jr _DummyIsr

;----PIE
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----MAE_MAEX
    ALIGN  4
    jr _DummyIsr

;----R.F.U.
    ALIGN  4
    jr _DummyIsr

;----FENMI
    ALIGN  4
    EXTERN _FENMI
    syncp
    jr _FENMI

;----FEINT
    ALIGN  4
    EXTERN _FEINT
    syncp
    jr _FEINT

;----EIINTn priority_0
    ALIGN  4
    syncp
#if (USE_FREERTOS == 1)
    EXTERN _vIrq_Handler
    jr _vIrq_Handler
#else
	#if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
  	  jr  _DummyIsr ; INTn(priority0)
	#else
  	  jr  _INTPR0_PE6 ; INTn(priority0)
    #endif
#endif

    /* Condition: Table reference method OFF and interrupt reduction OFF */
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_INTERRUPT_REDUCTION == 0))
;----EIINTn priority_1
    ALIGN  4
    syncp
    jr _INTPR1_PE6

;----EIINTn priority_2
    ALIGN  4
    syncp
    jr _INTPR2_PE6

;----EIINTn priority_3
    ALIGN  4
    syncp
    jr _INTPR3_PE6

;----EIINTn priority_4
    ALIGN  4
    syncp
    jr _INTPR4_PE6

;----EIINTn priority_5
    ALIGN  4
    syncp
    jr _INTPR5_PE6

;----EIINTn priority_6
    ALIGN  4
    syncp
    jr _INTPR6_PE6

;----EIINTn priority_7
    ALIGN  4
    syncp
    jr _INTPR7_PE6

;----EIINTn priority_8
    ALIGN  4
    syncp
    jr _INTPR8_PE6

;----EIINTn priority_9
    ALIGN  4
    syncp
    jr _INTPR9_PE6

;----EIINTn priority_10
    ALIGN  4
    syncp
    jr _INTPR10_PE6

;----EIINTn priority_11
    ALIGN  4
    syncp
    jr _INTPR11_PE6

;----EIINTn priority_12
    ALIGN  4
    syncp
    jr _INTPR12_PE6

;----EIINTn priority_13
    ALIGN  4
    syncp
    jr _INTPR13_PE6

;----EIINTn priority_14
    ALIGN  4
    syncp
    jr _INTPR14_PE6

;----EIINTn priority_15
    ALIGN  4
    syncp
    jr _INTPR15_PE6
#endif
#endif

;------------------------------------------------- End of exception table ---------------------------------------------;

;------------------------------------------- end of start up module ---------------------------------------------------;
