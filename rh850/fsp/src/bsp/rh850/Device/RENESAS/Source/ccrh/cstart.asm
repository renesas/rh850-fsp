;/*
; * Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
; *
; * SPDX-License-Identifier: BSD-3-Clause
; */

;-----------------------------------------------------------------------------------------------------------------------
;  Includes   <System Includes> , "Project Includes"
;-----------------------------------------------------------------------------------------------------------------------
    $include "memory_regions.inc"

;-----------------------------------------------------------------------------------------------------------------------
;  Macro definitions (Define MACRO as 0 if it is not already)
;-----------------------------------------------------------------------------------------------------------------------
    ; Local RAM self
    $ifndef LOCAL_RAM_SELF_LENGTH
        LOCAL_RAM_SELF_LENGTH           .set 0
    $endif

    ; Cluster RAM
    $ifndef CLUSTER_RAM_0_LENGTH
        CLUSTER_RAM_0_LENGTH            .set 0
    $endif
    $ifndef CLUSTER_RAM_1_LENGTH
        CLUSTER_RAM_1_LENGTH            .set 0
    $endif
    $ifndef CLUSTER_RAM_2_LENGTH
        CLUSTER_RAM_2_LENGTH            .set 0
    $endif
    $ifndef CLUSTER_RAM_3_LENGTH
        CLUSTER_RAM_3_LENGTH            .set 0
    $endif
    $ifndef RETENTION_RAM_LENGTH
        RETENTION_RAM_LENGTH            .set 0
    $endif

    BSP_WARM_START_RESET                .set 0
    BSP_WARM_START_POST_CLOCK           .set 1
    BSP_WARM_START_POST_C               .set 2
    MEV_ADDR                            .set MEV_ADDRESS_START

;-----------------------------------------------------------------------------------------------------------------------
;------------- Public function delaration
;-----------------------------------------------------------------------------------------------------------------------
    .public  _R_BSP_SpinLockRelease
    .public  _R_BSP_SpinlockGet
    .public __Ram_Init
    .public __clear_bss
    .public __cstart

    .extern _DummyIsr
    .weak   _bsp_init
    .weak   _fsp_error_log

    ; Weak default BSP initialization hook.
_bsp_init:
    jmp     [lp]

    ; Weak default error logging hook.
_fsp_error_log:
    jmp     [lp]

;-----------------------------------------------------------------------------------------------------------------------
; Used for sync between other core
;-----------------------------------------------------------------------------------------------------------------------
    .section  ".text", text
    .align  2
_R_BSP_SpinLockRelease:
    ; .mev_address section in cRAM_0 is used for Sync flags
    mov     r6, r20
    st.w    r0, 0[r20]
    jmp     [lp]

;-----------------------------------------------------------------------------------------------------------------------
; Sync PE0 Routine
;-----------------------------------------------------------------------------------------------------------------------
    .section  ".text", text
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

;-----------------------------------------------------------------------------------------------------------------------
;  startup
;-----------------------------------------------------------------------------------------------------------------------
    .section  ".text", text
    .align  2
__cstart:
$if (BSP_PE0_USED == 1)
    ;-- Initialization for RAM
    jarl __Ram_Init, lp

    ; Copy initialized RAM data from ROM to RAM
    ; Local RAM 0
    mov  #__pe0_data_start, r6
    mov  #__pe0_data_end, r7
    mov  #__stext_local_ram0, r8
    jarl  __copy_data, lp

    ; Zero out BSS for PE0
    mov  #__pe0_bss_start, r6
    mov  #__pe0_bss_end, r7
    jarl  __clear_bss, lp

    ; Zero out for Heap region
    mov  #__heap_start, r6
    mov  #__heap_end, r7
    jarl  __clear_bss, lp

    mov  #__pe0_stack_top, sp                   ;  set sp register
    mov  #__gp_data, gp                         ;  set gp register
    mov  #__ep_data, ep                         ;  set ep register

    ;-- Initialization of the interrupt base pointer
    mov   #_IntVectors_PE0, r6
    ldsr  r6, 4, 1                              ; set INTBP

  ;-- Compute RINT and DV bits
  mov   r0, r11                  ; Initialize r11 to 0 (clear all bits)
$if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD != 0) || (BSP_INTERRUPT_REDUCTION == 1))
  or    0x00000001, r11          ; Set RINT bit (bit 0) for interrupt reduction
$endif

$if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0)
  or    0x00000002, r11          ; Set DV bit (bit 1) for direct vector interrupt
$endif
  mov   #_ex_entry_PE0, r10
  or    r11, r10
  ldsr  r10, 3, 1 ; EBASE
  synci

$if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
  ;-- Extend Priority Interrupt
  mov r0, r11                   ; Initialize r11 to 0 (clear all bits)
  mov r0, r12                   ; Initialize r12 to 0 (clear all bits)

  stsr  13, r11, 2
  mov   0x00000002, r12
  or    r12, r11                ; Set EPL bit (bit 1) for interrupt priority level extension
  ldsr  r11, 13, 2 ; INTCFG
  synci

  stsr  13, r11, 2              ; Read INTCFG register
  andi  0x00000002, r11,r12     ; Extract EPL bit (check if extended priority is set)
  cmp r0, r12
  bz  _Use_Base_Priority        ; if EPL = 0, use base priority (16 levels)

  stsr  14, r11, 2
  mov   0x0000003F, r12
  or    r12, r11                ; Set PLM bit (bit 0:5) to acceptable priority is 0 to 62
  ldsr  r11, 14, 2 ; PLMR

  stsr  5, r11, 0
  mov   0x03F00000, r12
  or    r12, r11                ; Set EIMASK bit (bit 20:25) to acceptable priority is 0 to 62
  ldsr  r11, 5, 0  ; PSW
  synci

_Use_Base_Priority :
$endif

    ;-- then set 1 to PSW.EBV -> RBASE!=EBASE
    ;-- then set 1 to PSW.CU0 and CU1
    stsr  5, r10, 0                             ; PSW
    mov   0x8000, r11                           ; CUx_EBV
    or    r11, r10
    ldsr  r10, 5, 0                             ; PSW
    synci

    ; Perform MCU initialization
    jarl _SystemInit, lp

    ; Release lock for other cores
    mov   MEV_ADDR, r6
    jarl  _R_BSP_SpinLockRelease, lp

    ; set various flags to PSW via FEPSW
    stsr  5, r10, 0                             ; r10 <- PSW
    ldsr  r10, 3, 0                             ; FEPSW <- r10
    mov  #_exit, lp                             ; lp <- #_exit
    mov  #_main, r10
    ldsr  r10, 2, 0                             ; FEPC <- #_main

    ; apply PSW and PC to start user mode
    feret

_exit:
    br  _exit                                   ;  end of program
$endif

;-----------------------------------------------------------------------------------------------------------------------
;  FPU initialization
;-----------------------------------------------------------------------------------------------------------------------
    .public _R_BSP_FPU_Init
    .align 2
_R_BSP_FPU_Init:
    mov  lp, r12                                ; save return address
    ; enable FPU
    stsr  6, r10, 1                             ; r10 <- PID
    shl  21, r10
    shr  30, r10
    bz  .L1                                     ; detecting FPU
    stsr  5, r10, 0                             ; r10 <- PSW
    movhi  0x0001, r0, r11
    or  r11, r10
    ldsr  r10, 5, 0                             ; enable FPU
    synci

    movhi  0x0002, r0, r11
    ldsr  r11, 6, 0                             ; initialize FPSR
    ldsr  r0, 7, 0                              ; initialize FPEPC
.L1:
    mov  r12, lp
    jmp  [lp]

;-----------------------------------------------------------------------------------------------------------------------
;  FXU initialization
;-----------------------------------------------------------------------------------------------------------------------
  .public _R_BSP_FXU_Init
  .align 2
_R_BSP_FXU_Init:
    mov  lp, r12                                ; save return address
    stsr  6, r10, 1                             ; r10 <- PID
    shl  20, r10
    shr  31, r10
    bz  .L2                                     ; detecting FXU
    stsr  5, r10, 0                             ; r10 <- PSW
    movhi  0x0002, r0, r11
    or  r11, r10
    ldsr  r10, 5, 0                             ; enable FXU
    synci

    movhi  0x0002, r0, r11
    ldsr  r11, 6, 10                            ; initialize FXSR
    ldsr  r0, 8, 10                             ; initialize FXST
    ldsr  r0, 10, 10                            ; initialize FXCFG
.L2:
    mov  r12, lp
    mov  r12, lp
    jmp  [lp]

;-----------------------------------------------------------------------------------------------------------------------
;  Start Section for exception table (PE0)
;-----------------------------------------------------------------------------------------------------------------------
$if (BSP_PE0_USED == 1)
    .section "ex_entry_PE0", text
    .public _ex_entry_PE0

_ex_entry_PE0:
;----RESET
    .offset 0x0000
    jr _DummyIsr

;----SYSERR
    .offset 0x0010
    jr _DummyIsr

;----FETRAP
    .offset 0x0030
    jr _DummyIsr

;----TRAP0
    .offset 0x0040
    .extern _EITRAP0_PE0
$if (USE_FREERTOS == 1)
    .extern _vTRAP0_Handler
    jr _vTRAP0_Handler
$else
    jr _DummyIsr
$endif

;----TRAP1
    .offset 0x0050
    jr _DummyIsr

;----RIEX
    .offset 0x0060
    jr _DummyIsr

;----UCPOP
    .offset 0x0080
    jr _DummyIsr

;----MIP_MDP
    .offset 0x0090
    jr _DummyIsr

;----PIE
    .offset 0x00a0
    jr _DummyIsr

;----MAE_MAEX
    .offset 0x00c0
    jr _DummyIsr

;----FENMI
    .offset 0x00e0
    .extern _FENMI
    syncp
    jr _FENMI

;----FEINT
    .offset 0x00f0
    .extern _FEINT
    syncp
    jr _FEINT

;----EIINTn priority_0
    .offset 0x0100
    syncp
$if (USE_FREERTOS == 1)
    .extern _vIrq_Handler
    jr _vIrq_Handler
$else
    $if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
    jr  _DummyIsr ; INTn(priority0)
    $else
      jr  _INTPR0_PE0 ; INTn(priority0)
  $endif
$endif

  ; Condition: Table reference method OFF and interrupt reduction OFF
$if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_INTERRUPT_REDUCTION == 0))
;----EIINTn priority_1
    .offset 0x0110
    syncp
   jr _INTPR1_PE0

;----EIINTn priority_2
    .offset 0x0120
    syncp
   jr _INTPR2_PE0

;----EIINTn priority_3
    .offset 0x0130
    syncp
   jr _INTPR3_PE0

;----EIINTn priority_4
    .offset 0x0140
    syncp
   jr _INTPR4_PE0

;----EIINTn priority_5
    .offset 0x0150
    syncp
   jr _INTPR5_PE0

;----EIINTn priority_6
    .offset 0x0160
    syncp
   jr _INTPR6_PE0

;----EIINTn priority_7
    .offset 0x0170
    syncp
   jr _INTPR7_PE0

;----EIINTn priority_8
    .offset 0x0180
    syncp
   jr _INTPR8_PE0

;----EIINTn priority_9
    .offset 0x0190
    syncp
   jr _INTPR9_PE0

;----EIINTn priority_10
    .offset 0x01a0
    syncp
    jr _INTPR10_PE0

;----EIINTn priority_11
    .offset 0x01b0
    syncp
    jr _INTPR11_PE0

;----EIINTn priority_12
    .offset 0x01c0
    syncp
    jr _INTPR12_PE0

;----EIINTn priority_13
    .offset 0x01d0
    syncp
    jr _INTPR13_PE0

;----EIINTn priority_14
    .offset 0x01e0
    syncp
    jr _INTPR14_PE0

;----EIINTn priority_15
    .offset 0x01f0
    syncp
    jr _INTPR15_PE0

$endif
$endif


;-----------------------------------------------------------------------------------------------------------------------
;  RAM initialization
;-----------------------------------------------------------------------------------------------------------------------
    .section  ".text", text
    .align  2

__Ram_Init:
    mov  lp, r14                                ; save return address

    ; Copy initialized RAM data from ROM to RAM
$if (LOCAL_RAM_SELF_LENGTH != 0)
    ; Local RAM self
    mov  #__ram_self_data_start, r6
    mov  #__ram_self_data_end, r7
    mov  #__stext_local_ram_self, r8
    jarl  __copy_data, lp
$endif

$if (CLUSTER_RAM_0_LENGTH != 0)
    ; Cluster RAM 0
    mov  #__cluster_ram0_data_start, r6
    mov  #__cluster_ram0_data_end, r7
    mov  #__stext_cluster_ram0, r8
    jarl  __copy_data, lp
$endif

$if (CLUSTER_RAM_1_LENGTH != 0)
    ; Cluster RAM 1
    mov  #__cluster_ram1_data_start, r6
    mov  #__cluster_ram1_data_end, r7
    mov  #__stext_cluster_ram1, r8
    jarl  __copy_data, lp
$endif

$if (CLUSTER_RAM_2_LENGTH != 0)
    ; Cluster RAM 2
    mov  #__cluster_ram2_data_start, r6
    mov  #__cluster_ram2_data_end, r7
    mov  #__stext_cluster_ram2, r8
    jarl  __copy_data, lp
$endif

$if (CLUSTER_RAM_3_LENGTH != 0)
    ; Cluster RAM 3
    mov  #__cluster_ram3_data_start, r6
    mov  #__cluster_ram3_data_end, r7
    mov  #__stext_cluster_ram3, r8
    jarl  __copy_data, lp
$endif

$if (BSP_CYCLICRUN_MODE_ENABLE == 1)
    ; Copy code from ROM to RRAM
    mov  #__crun_ram_section_start, r6
    mov  #__crun_ram_section_end, r7
    mov  #__crun_code_rom_start, r8
    jarl  __copy_data, lp
$endif

$if (RETENTION_RAM_LENGTH != 1)
    ; Retention RAM
    mov  #__retention_ram_data_start, r6
    mov  #__retention_ram_data_end, r7
    mov  #__stext_retention_ram, r8
    jarl  __copy_data, lp
$endif

    ; Zero out BSS
    ; MEV address (other than MEV_ADDR that is used in the bootup process)
    mov  #__mev_cpu_sync_start, r6
    mov  MEV_ADDR, r8
    cmp  r8, r6
    bnz  __Mev_skip
    add  0x04, r6
__Mev_skip:
    mov  #__mev_cpu_sync_end, r7
    jarl  __clear_bss, lp

$if (LOCAL_RAM_SELF_LENGTH != 0)
    ; Local RAM self
    mov  #__ram_self_bss_start, r6
    mov  #__ram_self_bss_end, r7
    jarl  __clear_bss, lp
$endif

$if (CLUSTER_RAM_0_LENGTH != 0)
    ; Cluster RAM 0
    mov  #__cluster_ram0_bss_section_start, r6
    mov  #__cluster_ram0_bss_section_end, r7
    jarl  __clear_bss, lp
$endif

$if (CLUSTER_RAM_1_LENGTH != 0)
    ; Cluster RAM 1
    mov  #__cluster_ram1_bss_section_start, r6
    mov  #__cluster_ram1_bss_section_end, r7
    jarl  __clear_bss, lp
$endif

$if (CLUSTER_RAM_2_LENGTH != 0)
    ; Cluster RAM 2
    mov  #__cluster_ram2_bss_section_start, r6
    mov  #__cluster_ram2_bss_section_end, r7
    jarl  __clear_bss, lp
$endif

$if (CLUSTER_RAM_3_LENGTH != 0)
    ; Cluster RAM 3
    mov  #__cluster_ram3_bss_section_start, r6
    mov  #__cluster_ram3_bss_section_end, r7
    jarl  __clear_bss, lp
$endif

$if (RETENTION_RAM_LENGTH != 0)
    ; Retention RAM
    mov  #__retention_ram_bss_start, r6
    mov  #__retention_ram_bss_end, r7
    jarl  __clear_bss, lp
$endif

    mov  r14, lp
    jmp [lp]
;-----------------------------------------------------------------------------
;  Copy initialized RAM data from ROM to RAM
;-----------------------------------------------------------------------------------------------------------------------
  .public __copy_data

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

;-----------------------------------------------------------------------------------------------------------------------
;  Zero out BSS
;-----------------------------------------------------------------------------------------------------------------------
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

;-----------------------------------------------------------------------------------------------------------------------
;  dummy section
;-----------------------------------------------------------------------------------------------------------------------
    .section  ".data", data
.L.dummy.data:
    .section  ".bss", bss
.L.dummy.bss:
    .section  ".const", const
.L.dummy.const:
    .section  ".text", text
.L.dummy.text:
;--------------------------------------------- end of start up module -------------------------------------------------;
