; /* {REA_DISCLAIMER_PLACEHOLDER} */

;-----------------------------------------------------------------------------------------------------------------------
;  Includes   <System Includes>, "Project Includes"
;-----------------------------------------------------------------------------------------------------------------------
    #include "memory_regions.h"
    #include "bsp_common_cfg.h"

;-----------------------------------------------------------------------------------------------------------------------
;  Macro definitions (Define MACRO as 0 if it is not already)
;-----------------------------------------------------------------------------------------------------------------------
    /* Local RAM self */
#if !defined(LOCAL_RAM_SELF_LENGTH)
    #define    LOCAL_RAM_SELF_LENGTH              0
#endif

    /* Clsuter RAM */
#if !defined(CLUSTER_RAM_0_LENGTH)
    #define    CLUSTER_RAM_0_LENGTH               0
#endif
#if !defined(CLUSTER_RAM_1_LENGTH)
    #define    CLUSTER_RAM_1_LENGTH               0
#endif
#if !defined(CLUSTER_RAM_2_LENGTH)
    #define    CLUSTER_RAM_2_LENGTH               0
#endif
#if !defined(CLUSTER_RAM_3_LENGTH)
    #define    CLUSTER_RAM_3_LENGTH               0
#endif
#if !defined(RETENTION_RAM_LENGTH)
    #define    RETENTION_RAM_LENGTH               0
#endif

    #define  BSP_WARM_START_RESET                 0
    #define  BSP_WARM_START_POST_CLOCK            1
    #define  BSP_WARM_START_POST_C                2
    #define  MEV_ADDR                             MEV_ADDRESS_START

;-----------------------------------------------------------------------------------------------------------------------
;------------- Public function delaration
;-----------------------------------------------------------------------------------------------------------------------
    PUBLIC  _R_BSP_SpinLockRelease
    PUBLIC  _R_BSP_SpinlockGet
    PUBLIC __Ram_Init
    PUBLIC __clear_bss
    PUBLIC __cstart
    PUBLIC __copy_data

    EXTERN    ___iar_data_init2
    EXTERN    Region$$Table$$Base
    EXTERN    Region$$Table$$Limit

    EXTERN __iar_static_base$$GP
    EXTERN __iar_static_base$$TP
    EXTERN __iar_static_base$$EP
    EXTERN _IntVectors_PE0

    EXTERN  __ram_self_data_start
    EXTERN  __ram_self_data_end
    EXTERN  __stext_local_ram_self
    EXTERN  __cluster_ram0_data_start
    EXTERN  __cluster_ram0_data_end
    EXTERN  __stext_cluster_ram0
    EXTERN  __cluster_ram1_data_start
    EXTERN  __cluster_ram1_data_end
    EXTERN  __stext_cluster_ram1
    EXTERN  __cluster_ram2_data_start
    EXTERN  __cluster_ram2_data_end
    EXTERN  __stext_cluster_ram2
    EXTERN  __cluster_ram3_data_start
    EXTERN  __cluster_ram3_data_end
    EXTERN  __stext_cluster_ram3

    EXTERN  __crun_ram_section_start
    EXTERN  __crun_ram_section_end
    EXTERN  __crun_code_rom_start
    EXTERN  __retention_ram_data_start
    EXTERN  __retention_ram_data_end
    EXTERN  __stext_retention_ram

    EXTERN  __mev_cpu_sync_start
    EXTERN  __mev_cpu_sync_end
    EXTERN  __ram_self_bss_start
    EXTERN  __ram_self_bss_end

    EXTERN  __cluster_ram0_bss_section_start
    EXTERN  __cluster_ram0_bss_section_end
    EXTERN  __cluster_ram1_bss_section_start
    EXTERN  __cluster_ram1_bss_section_end
    EXTERN  __cluster_ram2_bss_section_start
    EXTERN  __cluster_ram2_bss_section_end
    EXTERN  __cluster_ram3_bss_section_start
    EXTERN  __cluster_ram3_bss_section_end
    EXTERN __retention_ram_bss_start
    EXTERN __retention_ram_bss_end

    EXTERN  __pe0_stack_top
    EXTERN  __pe0_bss_start
    EXTERN  __pe0_bss_end
    EXTERN  __pe0_data_end
    EXTERN  __pe0_data_start
    EXTERN  __stext_local_ram0
    EXTERN  __heap_start
    EXTERN  __heap_end

    EXTERN _INTPR0_PE0
    EXTERN _INTPR1_PE0
    EXTERN _INTPR2_PE0
    EXTERN _INTPR3_PE0
    EXTERN _INTPR4_PE0
    EXTERN _INTPR5_PE0
    EXTERN _INTPR6_PE0
    EXTERN _INTPR7_PE0
    EXTERN _INTPR8_PE0
    EXTERN _INTPR9_PE0
    EXTERN _INTPR10_PE0
    EXTERN _INTPR11_PE0
    EXTERN _INTPR12_PE0
    EXTERN _INTPR13_PE0
    EXTERN _INTPR14_PE0
    EXTERN _INTPR15_PE0

    EXTERN _DummyIsr
    EXTERN _SystemInit
    EXTERN _main
#if (USE_FREERTOS == 1)
    EXTERN _vIrq_Handler
#endif

;-----------------------------------------------------------------------------------------------------------------------
; Used for sync between other core
;-----------------------------------------------------------------------------------------------------------------------
    SECTION  .text:CODE(2)

_R_BSP_SpinLockRelease:
    /* .mev_address section in cRAM_0 is used for Sync flags */
    mov     r6, r20
    st.w    r0, 0[r20]
    jmp     [lp]

;-----------------------------------------------------------------------------------------------------------------------
; Sync PE0 Routine
;-----------------------------------------------------------------------------------------------------------------------
    SECTION  .text:CODE(2)
_R_BSP_SpinlockGet:
    mov     r6, r20
_R_BSP_SpinlockGet_Lock:
    ldl.w   [r20], r21
    cmp     r0, r21
    bnz     _R_BSP_SpinlockGet_Lock_wait
    mov     1, r21
    stc.w   r21, [r20]
    cmp     r0, r21
    bnz     _R_BSP_SpinlockGet_Lock_success
_R_BSP_SpinlockGet_Lock_wait:
    snooze
    br      _R_BSP_SpinlockGet_Lock
_R_BSP_SpinlockGet_Lock_success:
    jmp     [lp]

;-----------------------------------------------------------------------------------------------------------------------
;  startup
;-----------------------------------------------------------------------------------------------------------------------
    SECTION  .text:CODE(2)
__cstart:
#if (BSP_PE0_USED == 1)
    ; Initialization of the global pointer
    mov   __pe0_stack_top, SP               /* set sp */
    mov   __iar_static_base$$GP, GP         /* set gp */

    ; Initialization of the text pointer
    mov   __iar_static_base$$TP, TP         /* set tp */
    mov   __iar_static_base$$EP, EP         /* set ep */

    /* Initialization for RAM */
    jarl __Ram_Init, lp

    /* Copy initialized RAM data from ROM to RAM */
    /* Local RAM 0 */
    mov  __pe0_data_start, r6
    mov  __pe0_data_end, r7
    mov  __stext_local_ram0, r8
    jarl  __copy_data, lp

    /* Zero out BSS for PE0 */
    mov  __pe0_bss_start, r6
    mov  __pe0_bss_end, r7
    jarl  __clear_bss, lp

    /* Zero out for Heap region */
    mov  __heap_start, r6
    mov  __heap_end, r7
    jarl  __clear_bss, lp

    /* Initialization of the interrupt base pointer */
    mov   _IntVectors_PE0, r6
    ldsr  r6, 4, 1                              ; set INTBP

    /* Compute RINT and DV bits */
    mov   r0, r11                               ; Initialize r11 to 0 (clear all bits)
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD != 0) || (BSP_INTERRUPT_REDUCTION == 1))
    ori   0x00000001, r11, r11                           ; Set RINT bit (bit 0) for interrupt reduction
#endif

#if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0)
    ori   0x00000002, r11, r11                           ; Set DV bit (bit 1) for direct vector interrupt
#endif
    mov   _ex_entry_PE0, r10
    or    r11, r10
    ldsr  r10, 3, 1 ; EBASE
    synci

#if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
    /* Extend Priority Interrupt */
    mov   r0, r11                               ; Initialize r11 to 0 (clear all bits)
    mov   r0, r12                               ; Initialize r12 to 0 (clear all bits)
    stsr  13, r11, 2
    mov   0x00000002, r13
    or    r13, r11                              ; Set EPL bit (bit 1) for interrupt priority level extension
    ldsr  r11, 13, 2 ; INTCFG
    synci

    stsr  13, r11, 2                            ; Read INTCFG register
    andi  0x00000002, r11, r12                  ; Extract EPL bit (check if extended priority is set)
    cmp r0, r12
    bz M: _Use_Base_Priority                      ; if EPL = 0, use base priority (16 levels)

    stsr  14, r11, 2
    mov   0x0000003F, r13
    or    r13, r11                              ; Set PLM bit (bit 0:5) to acceptable priority is 0 to 62
    ldsr  r11, 14, 2 ; PLMR

    stsr  5, r11, 0
    mov   0x03F00000, r13
    or    r13, r11                              ; Set EIMASK bit (bit 20:25) to acceptable priority is 0 to 62
    ldsr  r11, 5, 0  ; PSW
    synci

_Use_Base_Priority:
#endif

    /* then set 1 to PSW.EBV -> RBASE!=EBASE
       then set 1 to PSW.CU0 and CU1 */
    stsr  5, r10, 0                             ; PSW
    mov   0x8000, r11                           ; CUx_EBV
    or    r11, r10
    ldsr  r10, 5, 0                             ; PSW
    synci

    /* Perform MCU initialization */
    jarl _SystemInit, lp

    /* Release lock for other cores */
    mov   MEV_ADDR, r6
    jarl  _R_BSP_SpinLockRelease, lp

    /* Set various flags to PSW via FEPSW */
    stsr  5, r10, 0                             ; r10 <- PSW
    ldsr  r10, 3, 0                             ; FEPSW <- r10
    mov   _exit, lp                             ; lp <- #_exit
    mov   _main, r10
    ldsr  r10, 2, 0                             ; FEPC <- #_main

    /* Apply PSW and PC to start user mode */
    feret

_exit:
    br  _exit                                   ;  end of program
#endif

;-----------------------------------------------------------------------------------------------------------------------
;  FPU initialization
;-----------------------------------------------------------------------------------------------------------------------
    PUBLIC _R_BSP_FPU_Init
_R_BSP_FPU_Init:
    mov  lp, r12                                ; save return address
    ; enable FPU
    stsr  6, r10, 1                             ; r10 <- PID
    shl  21, r10
    shr  30, r10
    bz M: _L1                                   ; detecting FPU
    stsr  5, r10, 0                             ; r10 <- PSW
    movhi  0x0001, r0, r11
    or  r11, r10
    ldsr  r10, 5, 0                             ; enable FPU
    synci

    movhi  0x0002, r0, r11
    ldsr  r11, 6, 0                             ; initialize FPSR
    ldsr  r0, 7, 0                              ; initialize FPEPC
_L1:
    mov  r12, lp
    jmp  [lp]

;-----------------------------------------------------------------------------------------------------------------------
;  FXU initialization
;-----------------------------------------------------------------------------------------------------------------------
    PUBLIC _R_BSP_FXU_Init
_R_BSP_FXU_Init:
    mov  lp, r12                                ; save return address
    stsr  6, r10, 1                             ; r10 <- PID
    shl  20, r10
    shr  31, r10
    bz M: _L2                                   ; detecting FXU
    stsr  5, r10, 0                             ; r10 <- PSW
    movhi  0x0002, r0, r11
    or  r11, r10
    ldsr  r10, 5, 0                             ; enable FXU
    synci

    movhi  0x0002, r0, r11
    ldsr  r11, 6, 10                            ; initialize FXSR
    ldsr  r0, 8, 10                             ; initialize FXST
    ldsr  r0, 10, 10                            ; initialize FXCFG
    _L2:
    mov  r12, lp
    mov  r12, lp
    jmp  [lp]

;-----------------------------------------------------------------------------------------------------------------------
;  Start Section for exception table (PE0)
;-----------------------------------------------------------------------------------------------------------------------
#if (BSP_PE0_USED == 1)
    PUBLIC _ex_entry_PE0
    SECTION `ex_entry_PE0`:CODE(2)

_ex_entry_PE0:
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
    EXTERN _EITRAP0_PE0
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
    jr  _DummyIsr                               ; INTn(priority0)
    #else
    jr  _INTPR0_PE0                             ; INTn(priority0)
  #endif
#endif

    /* Condition: Table reference method OFF and interrupt reduction OFF */
#if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_INTERRUPT_REDUCTION == 0))
;----EIINTn priority_1
    ALIGN  4
    syncp
   jr _INTPR1_PE0

;----EIINTn priority_2
    ALIGN  4
    syncp
   jr _INTPR2_PE0

;----EIINTn priority_3
    ALIGN  4
    syncp
   jr _INTPR3_PE0

;----EIINTn priority_4
    ALIGN  4
    syncp
   jr _INTPR4_PE0

;----EIINTn priority_5
    ALIGN  4
    syncp
   jr _INTPR5_PE0

;----EIINTn priority_6
    ALIGN  4
    syncp
   jr _INTPR6_PE0

;----EIINTn priority_7
    ALIGN  4
    syncp
   jr _INTPR7_PE0

;----EIINTn priority_8
    ALIGN  4
    syncp
   jr _INTPR8_PE0

;----EIINTn priority_9
    ALIGN  4
    syncp
   jr _INTPR9_PE0

;----EIINTn priority_10
    ALIGN  4
    syncp
    jr _INTPR10_PE0

;----EIINTn priority_11
    ALIGN  4
    syncp
    jr _INTPR11_PE0

;----EIINTn priority_12
    ALIGN  4
    syncp
    jr _INTPR12_PE0

;----EIINTn priority_13
    ALIGN  4
    syncp
    jr _INTPR13_PE0

;----EIINTn priority_14
    ALIGN  4
    syncp
    jr _INTPR14_PE0

;----EIINTn priority_15
    ALIGN  4
    syncp
    jr _INTPR15_PE0

#endif
#endif
;---------------------------------------------- End of exception table -------------------------------------------------

;-----------------------------------------------------------------------------------------------------------------------
;  RAM initialization
;-----------------------------------------------------------------------------------------------------------------------
    SECTION .text:CODE(2)

__Ram_Init:

    mov  lp, r28                                  ; save return address

    ; Initialize the standard/default data/bss section
    mov  Region$$Table$$Limit, r7
    mov  Region$$Table$$Base, r6
    jarl ___iar_data_init2, lp

    /* Copy initialized RAM data from ROM to RAM */

#if (LOCAL_RAM_SELF_LENGTH != 0)
    /* Local RAM self */
    mov  __ram_self_data_start, r6
    mov  __ram_self_data_end, r7
    mov  __stext_local_ram_self, r8
    jarl  __copy_data, lp
#endif

#if (CLUSTER_RAM_0_LENGTH != 0)
    /* Cluster RAM 0 */
    mov  __cluster_ram0_data_start, r6
    mov  __cluster_ram0_data_end, r7
    mov  __stext_cluster_ram0, r8
    jarl  __copy_data, lp
#endif

#if (CLUSTER_RAM_1_LENGTH != 0)
    /* Cluster RAM 1 */
    mov  __cluster_ram1_data_start, r6
    mov  __cluster_ram1_data_end, r7
    mov  __stext_cluster_ram1, r8
    jarl  __copy_data, lp
#endif

#if (CLUSTER_RAM_2_LENGTH != 0)
    /* Cluster RAM 2 */
    mov  __cluster_ram2_data_start, r6
    mov  __cluster_ram2_data_end, r7
    mov  __stext_cluster_ram2, r8
    jarl  __copy_data, lp
#endif

#if (CLUSTER_RAM_3_LENGTH != 0)
    /* Cluster RAM 3 */
    mov  __cluster_ram3_data_start, r6
    mov  __cluster_ram3_data_end, r7
    mov  __stext_cluster_ram3, r8
    jarl  __copy_data, lp
#endif

#if (BSP_CYCLICRUN_MODE_ENABLE == 1)
    ; Copy code from ROM to RRAM
    mov  __crun_ram_section_start, r6
    mov  __crun_ram_section_end, r7
    mov  __crun_code_rom_start, r8
    jarl  __copy_data, lp
#endif

#if (RETENTION_RAM_LENGTH != 0)
    /* Retention RAM */
    mov  __retention_ram_data_start, r6
    mov  __retention_ram_data_end, r7
    mov  __stext_retention_ram, r8
    jarl  __copy_data, lp
#endif

    /* Zero out BSS */
    /* MEV address (other than MEV_ADDR that is used in the bootup process) */

    mov  __mev_cpu_sync_start, r6
    mov  MEV_ADDR, r8
    cmp  r8, r6
    bnz  __Mev_skip
    add  0x04, r6
__Mev_skip:
    mov  __mev_cpu_sync_end, r7
    jarl  __clear_bss, lp

#if (LOCAL_RAM_SELF_LENGTH != 0)
    /* Local RAM self */
    mov  __ram_self_bss_start, r6
    mov  __ram_self_bss_end, r7
    jarl  __clear_bss, lp
#endif

#if (CLUSTER_RAM_0_LENGTH != 0)
    /* Cluster RAM 0 */
    mov  __cluster_ram0_bss_section_start, r6
    mov  __cluster_ram0_bss_section_end, r7
    jarl  __clear_bss, lp
#endif

#if (CLUSTER_RAM_1_LENGTH != 0)
    /* Cluster RAM 1 */
    mov  __cluster_ram1_bss_section_start, r6
    mov  __cluster_ram1_bss_section_end, r7
    jarl  __clear_bss, lp
#endif

#if (CLUSTER_RAM_2_LENGTH != 0)
    /* Cluster RAM 2 */
    mov  __cluster_ram2_bss_section_start, r6
    mov  __cluster_ram2_bss_section_end, r7
    jarl  __clear_bss, lp
#endif

#if (CLUSTER_RAM_3_LENGTH != 0)
    /* Cluster RAM 3 */
    mov  __cluster_ram3_bss_section_start, r6
    mov  __cluster_ram3_bss_section_end, r7
    jarl  __clear_bss, lp
#endif

#if (RETENTION_RAM_LENGTH != 0)
    /* Retention RAM */
    mov  __retention_ram_bss_start, r6
    mov  __retention_ram_bss_end, r7
    jarl  __clear_bss, lp
#endif

    mov  r28, lp
    jmp [lp]
;-----------------------------------------------------------------------------------------------------------------------
;  Copy initialized RAM data from ROM to RAM
;-----------------------------------------------------------------------------------------------------------------------
__copy_data:
    br      _L_copy_data_section_2
_L_copy_data_section_1:
    ld.bu   0[r8], r10
    st.b    r10, 0[r6]
    add     1, r6
    add     1, r8
_L_copy_data_section_2:
    cmp     r6, r7
    bh      _L_copy_data_section_1
    jmp     [lp]

;-----------------------------------------------------------------------------------------------------------------------
;  Zero out BSS
;-----------------------------------------------------------------------------------------------------------------------
__clear_bss:
    mov     r0, r8
    br      _L_clear_bss_section_2
_L_clear_bss_section_1:
    st.b    r8, 0[r6]
    add     1, r6
_L_clear_bss_section_2:
    cmp     r6, r7
    bh      _L_clear_bss_section_1
    jmp     [lp]

;--------------------------------------------- end of start up module -------------------------------------------------#
