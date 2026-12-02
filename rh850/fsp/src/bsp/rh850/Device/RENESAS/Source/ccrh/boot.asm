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
    $ifndef LOCAL_RAM_SELF_START
      LOCAL_RAM_SELF_START              .set 0
    $endif
    $ifndef LOCAL_RAM_SELF_LENGTH
      LOCAL_RAM_SELF_LENGTH             .set 0
    $endif

    ; Local RAM CPUn
    $ifndef LOCAL_RAM_CPU0_START
      LOCAL_RAM_CPU0_START              .set 0
    $endif
    $ifndef LOCAL_RAM_CPU0_LENGTH
      LOCAL_RAM_CPU0_LENGTH             .set 0
    $endif
    $ifndef LOCAL_RAM_CPU1_START
      LOCAL_RAM_CPU1_START              .set 0
    $endif
    $ifndef LOCAL_RAM_CPU1_LENGTH
      LOCAL_RAM_CPU1_LENGTH             .set 0
    $endif
    $ifndef LOCAL_RAM_CPU2_START
      LOCAL_RAM_CPU2_START              .set 0
    $endif
    $ifndef LOCAL_RAM_CPU2_LENGTH
      LOCAL_RAM_CPU2_LENGTH             .set 0
    $endif
    $ifndef LOCAL_RAM_CPU3_START
      LOCAL_RAM_CPU3_START              .set 0
    $endif
    $ifndef LOCAL_RAM_CPU3_LENGTH
      LOCAL_RAM_CPU3_LENGTH             .set 0
    $endif
    $ifndef LOCAL_RAM_CPU4_START
      LOCAL_RAM_CPU4_START              .set 0
    $endif
    $ifndef LOCAL_RAM_CPU4_LENGTH
      LOCAL_RAM_CPU4_LENGTH             .set 0
    $endif
    $ifndef LOCAL_RAM_CPU5_START
      LOCAL_RAM_CPU5_START              .set 0
    $endif
    $ifndef LOCAL_RAM_CPU5_LENGTH
      LOCAL_RAM_CPU5_LENGTH             .set 0
    $endif
    $ifndef LOCAL_RAM_CPU6_START
      LOCAL_RAM_CPU6_START              .set 0
    $endif
    $ifndef LOCAL_RAM_CPU6_LENGTH
      LOCAL_RAM_CPU6_LENGTH             .set 0
    $endif
    $ifndef LOCAL_RAM_SELF_CPU6_START
      LOCAL_RAM_SELF_CPU6_START         .set 0
    $endif
    $ifndef LOCAL_RAM_SELF_CPU6_LENGTH
      LOCAL_RAM_SELF_CPU6_LENGTH        .set 0
    $endif

    ; Cluster RAM
    $ifndef CLUSTER_RAM_0_START
      CLUSTER_RAM_0_START               .set 0
    $endif
    $ifndef CLUSTER_RAM_0_LENGTH
      CLUSTER_RAM_0_LENGTH              .set 0
    $endif
    $ifndef CLUSTER_RAM_1_START
      CLUSTER_RAM_1_START               .set 0
    $endif
    $ifndef CLUSTER_RAM_1_LENGTH
      CLUSTER_RAM_1_LENGTH              .set 0
    $endif
    $ifndef CLUSTER_RAM_2_START
      CLUSTER_RAM_2_START               .set 0
    $endif
    $ifndef CLUSTER_RAM_2_LENGTH
      CLUSTER_RAM_2_LENGTH              .set 0
    $endif
    $ifndef CLUSTER_RAM_3_START
      CLUSTER_RAM_3_START               .set 0
    $endif
    $ifndef CLUSTER_RAM_3_LENGTH
      CLUSTER_RAM_3_LENGTH              .set 0
    $endif

    ; Retention RAM
    $ifndef RETENTION_RAM_START
      RETENTION_RAM_START               .set 0
    $endif
    $ifndef RETENTION_RAM_LENGTH
      RETENTION_RAM_LENGTH              .set 0
    $endif

    ; PEn_VTOR
    $ifndef PE1_VTOR
      PE1_VTOR                          .set 0
    $endif
    $ifndef PE2_VTOR
      PE2_VTOR                          .set 0
    $endif
    $ifndef PE3_VTOR
      PE3_VTOR                          .set 0
    $endif
    $ifndef PE4_VTOR
      PE4_VTOR                          .set 0
    $endif
    $ifndef PE5_VTOR
      PE5_VTOR                          .set 0
    $endif
    $ifndef PE6_VTOR
      PE6_VTOR                          .set 0
    $endif

    MEV_ADDR                            .set MEV_ADDRESS_START

;-----------------------------------------------------------------------------------------------------------------------
;------------- Public function delaration
;-----------------------------------------------------------------------------------------------------------------------
    .public _Reset_Handler

    .extern __cstart
    .extern _cstart_pen
    .extern _R_BSP_SpinlockGet
    .extern _R_BSP_SpinLockRelease
    .extern _DummyIsr

;-----------------------------------------------------------------------------------------------------------------------
;  Exception vector table
;-----------------------------------------------------------------------------------------------------------------------
    .section "RESET", text
    .align  512

_Reset_Handler:
    .align  512
    jr32  __start                               ; RESET

    .align  16
    syncp
    jr32  _DummyIsr                             ; SYSERR

    .align  16
    jr32  _DummyIsr                             ; (R.F.U.)

    .align  16
    jr32  _DummyIsr                             ; FETRAP

    .align  16
    jr32  _vTRAP0_Handler                       ; TRAP0

    .align  16
    jr32  _DummyIsr                             ; TRAP1

    .align  16
    jr32  _DummyIsr                             ; RIE

    .align  16
    syncp
    jr32  _DummyIsr                             ; FPP/FPI

    .align  16
    jr32  _DummyIsr                             ; UCPOP

    .align  16
    jr32  _DummyIsr                             ; MIP/MDP

    .align  16
    jr32  _DummyIsr                             ; PIE

    .align  16
    jr32  _DummyIsr                             ; (R.F.U.)

    .align  16
    jr32  _DummyIsr                             ; MAE

    .align  16
    jr32  _DummyIsr                             ; (R.F.U.)

    .align  16
    .extern _FENMI
    syncp
    jr32  _FENMI                                ; FENMI

    .align  16
    .extern _FEINT
    syncp
    jr32  _FEINT                                ; FEINT

    .align  16
    syncp
$if (USE_FREERTOS == 1)
    jr32  _vIrq_Handler                         ; INTn(priority0)
$else
	$if (BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 1)
  		jr32  _DummyIsr ; INTn(priority0)
	$else
  		jr32  _INTPR0_PE0 ; INTn(priority0)
  $endif
$endif

  ; Condition: Table reference method OFF and interrupt reduction OFF
$if ((BSP_INTERRUPT_TABLE_REFERENCE_METHOD == 0) && (BSP_INTERRUPT_REDUCTION == 0))
  .align  16
  syncp
  jr32  _INTPR1_PE0 ; INTn(priority1)

  .align  16
  syncp
  jr32  _INTPR2_PE0 ; INTn(priority2)

  .align  16
  syncp
  jr32  _INTPR3_PE0 ; INTn(priority3)

  .align  16
  syncp
  jr32  _INTPR4_PE0 ; INTn(priority4)

  .align  16
  syncp
  jr32  _INTPR5_PE0 ; INTn(priority5)

  .align  16
  syncp
  jr32  _INTPR6_PE0 ; INTn(priority6)

  .align  16
  syncp
  jr32  _INTPR7_PE0 ; INTn(priority7)

  .align  16
  syncp
  jr32  _INTPR8_PE0 ; INTn(priority8)

  .align  16
  syncp
  jr32  _INTPR9_PE0 ; INTn(priority9)

  .align  16
  syncp
  jr32  _INTPR10_PE0 ; INTn(priority10)

  .align  16
  syncp
  jr32  _INTPR11_PE0 ; INTn(priority11)

  .align  16
  syncp
  jr32  _INTPR12_PE0 ; INTn(priority12)

  .align  16
  syncp
  jr32  _INTPR13_PE0 ; INTn(priority13)

  .align  16
  syncp
  jr32  _INTPR14_PE0 ; INTn(priority14)

  .align  16
  syncp
  jr32  _INTPR15_PE0 ; INTn(priority15)

$endif

;-----------------------------------------------------------------------------------------------------------------------
;  Startup
;-----------------------------------------------------------------------------------------------------------------------
    .section  ".text", text
    .align  2
__start:
    mov     r0, r10                             ; initialize r10 register
    stsr    0, r10, 2                           ; get PEID.PEID

    $if (BSP_PE0_USED == 1)
    cmp     0, r10
    bz      __INITIALIZE_SETTING                ; if PEID.PEID is 0
    $endif

    $if (BSP_PE1_USED == 0)
    cmp 1, r10
    bz  .L.Reset_Handler_PE1
    $endif

    $if (BSP_PE2_USED == 0)
    cmp 2, r10
    bz  .L.Reset_Handler_PE2
    $endif

    $if (BSP_PE3_USED == 0)
    cmp 3, r10
    bz  .L.Reset_Handler_PE3
    $endif

    $if (BSP_PE4_USED == 0)
    cmp 4, r10
    bz  .L.Reset_Handler_PE4
    $endif

    $if (BSP_PE5_USED == 0)
    cmp 5, r10
    bz  .L.Reset_Handler_PE5
    $endif

    $if (BSP_PE6_USED == 0)
    cmp 6, r10
    bz  .L.Reset_Handler_PE6
    $endif

$if 1                                           ; initialize register
__INITIALIZE_SETTING:
    ; General purpose register
    $nowarning
    mov  r0, r1                                 ; r1 Assembler reserved register
    $warning
    mov  r0, r2                                 ; r2 Register for address and data variables
    mov  r0, r3                                 ; r3 Stack pointer (SP)
    mov  r0, r4                                 ; r4 Global pointer (GP)
    mov  r0, r5                                 ; r5 Text pointer (TP)
    mov  r0, r6                                 ; r6 to r29 Register for addresses and data variables
    mov  r0, r7
    mov  r0, r8
    mov  r0, r9
    mov  r0, r10
    mov  r0, r11
    mov  r0, r12
    mov  r0, r13
    mov  r0, r14
    mov  r0, r15
    mov  r0, r16
    mov  r0, r17
    mov  r0, r18
    mov  r0, r19
    mov  r0, r20
    mov  r0, r21
    mov  r0, r22
    mov  r0, r23
    mov  r0, r24
    mov  r0, r25
    mov  r0, r26
    mov  r0, r27
    mov  r0, r28
    mov  r0, r29
    mov  r0, r30                                ; r30 Element pointer (EP)
    mov  r0, r31                                ; r31 Link pointer (LP)

  ; Basic system register
    ldsr    r0,  0, 0                           ; SR0,0  EIPC
    ldsr    r0,  2, 0                           ; SR2,0  FEPC
    ldsr    r0, 16, 0                           ; SR16,0 CTPC
    ldsr    r0, 28, 0                           ; SR28,0 EIWR
    ldsr    r0, 29, 0                           ; SR29,0 FEWR
    ldsr    r0,  3, 1                           ; SR3,1  EBASE
    ldsr    r0,  4, 1                           ; SR4,1  INTBP
    ldsr    r0,  6, 2                           ; SR6,2  MEA
    ldsr    r0,  8, 2                           ; SR8,2  MEI
    ldsr    r0, 18, 2                           ; SR18,2 RBIP

    ;- MPU function register
    ldsr    r0,  8, 5                           ; SR8,5  MCA
    ldsr    r0,  9, 5                           ; SR9,5  MCS
    ldsr    r0, 11, 5                           ; SR11,5 MCR

    mov     r0, r12
    ; Get total number of MPU's regions
    stsr    2, r13, 5
    andi    31, r13, r13
    addi    1, r13, r13
_loop:                                          ; Initialize MPU Areas
    ldsr    r12, 16, 5                          ; SR16,5 MPIDX
    ldsr    r0, 20, 5                           ; SR20,5 MPLA
    ldsr    r0, 21, 5                           ; SR21,5 MPUA
    ldsr    r0, 22, 5                           ; SR22,5 MPAT
    add     0x1, r12                            ;
    cmp     r13, r12
    bne     _loop

    ldsr    r0, 24, 5                           ; SR24,5 MPID0
    ldsr    r0, 25, 5                           ; SR25,5 MPID1
    ldsr    r0, 26, 5                           ; SR26,5 MPID2
    ldsr    r0, 27, 5                           ; SR27,5 MPID3
    ldsr    r0, 28, 5                           ; SR28,5 MPID4
    ldsr    r0, 29, 5                           ; SR29,5 MPID5
    ldsr    r0, 30, 5                           ; SR30,5 MPID6
    ldsr    r0, 31, 5                           ; SR31,5 MPID7
    ldsr    r0, 12, 5                           ; SR12,5 MCI

    ;- Cache Operation Function Registers
    ldsr    r0, 16, 4                           ; SR16,4 ICTAGL
    ldsr    r0, 17, 4                           ; SR17,4 ICTAGH
    ldsr    r0, 18, 4                           ; SR18,4 ICDATL
    ldsr    r0, 19, 4                           ; SR19,4 ICDATH
    ldsr    r0, 28, 4                           ; SR28,4 ICERR

    ;- Virtualization support function system register
    ldsr    r0, 20, 1                           ; SR20,1 HVSB

    ;- Guest Context Register
    ldsr    r0,  0, 9                           ; SR0,9  GMEIPC
    ldsr    r0,  2, 9                           ; SR2,9  GMFEPC
    ldsr    r0, 19, 9                           ; SR19,9 GMEBASE
    ldsr    r0, 20, 9                           ; SR20,9 GMINTBP
    ldsr    r0, 28, 9                           ; SR28,9 GMEIWR
    ldsr    r0, 29, 9                           ; SR29,9 GMFEWR
    ldsr    r0,  6, 9                           ; SR6,9  GMMEA
    ldsr    r0, 8, 9                            ; SR8,9 GMMEI
$endif

$if (BSP_PE0_USED == 1)
    stsr    0, r10, 2                           ; get PEID.PEID
    cmp     0, r10
    bnz     .L1.entry_PEx
_BOOTCTRL_SETTING_PE0:
    ld.w    0xfffb2000[r0], r10                 ; get BOOTCTRL
    ori     1, r10, r11                         ; set 1 in BOOTCTRL.BC0 for enabled PE0
    st.w    r11, 0xfffb2000[r0]                 ; set BOOTCTRL
    mov     0x0, r2                             ; wait for 100us(0x9c40(40,000)count)
    br     .L.start_PE0.1
.L.start_PE0.0:
    add     0x1, r2
.L.start_PE0.1:
    andi    0xffff, r2, tp
    ori     0x9c40, r0, r6
    cmp     r6, tp
    blt    .L.start_PE0.0

    ; Perform initialization of all configured memory regions on PE0 ;
    jarl  _hdwinit_PE0, lp                      ; initialize hardware

    ; Multual Exclusive Control PE0 and PEn
    mov     MEV_ADDR, r6
    st.w    r0, 0[r6]
    jarl   _R_BSP_SpinlockGet, lp
$if (BSP_PE1_BOOT == 1)
    ld.w    0xfffb2000[r0], r10                 ; get BOOTCTRL
    ori     2, r10, r11                         ; set 1 in BOOTCTRL.BC1 for enabled PE1
    st.w    r11, 0xfffb2000[r0]                 ; set BOOTCTRL
    mov     0x0, r2                             ; wait for 100us(0x9c40(40,000)count)
    br     .L.start_PE1.1
.L.start_PE1.0:
    add     0x1, r2
.L.start_PE1.1:
    andi    0xffff, r2, tp
    ori     0x9c40, r0, r6
    cmp     r6, tp
    blt    .L.start_PE1.0
$endif

$if (BSP_PE2_BOOT == 1)
    ld.w    0xfffb2000[r0], r10                 ; get BOOTCTRL
    ori     4, r10, r11                         ; set 1 in BOOTCTRL.BC2 for enabled PE2
    st.w    r11, 0xfffb2000[r0]                 ; set BOOTCTRL
    mov     0x0, r2                             ; wait for 100us(0x9c40(40,000)count)
    br     .L.start_PE2.1
.L.start_PE2.0:
    add     0x1, r2
.L.start_PE2.1:
    andi    0xffff, r2, tp
    ori     0x9c40, r0, r6
    cmp     r6, tp
    blt    .L.start_PE2.0
$endif

$if (BSP_PE3_BOOT == 1)
    ld.w    0xfffb2000[r0], r10                 ; get BOOTCTRL
    ori     8, r10, r11                         ; set 1 in BOOTCTRL.BC3 for enabled PE3
    st.w    r11, 0xfffb2000[r0]                 ; set BOOTCTRL
    mov     0x0, r2                             ; wait for 100us(0x9c40(40,000)count)
    br     .L.start_PE3.1
.L.start_PE3.0:
    add     0x1, r2
.L.start_PE3.1:
    andi    0xffff, r2, tp
    ori     0x9c40, r0, r6
    cmp     r6, tp
    blt    .L.start_PE3.0
$endif

$if (BSP_PE4_BOOT == 1)
    ld.w    0xfffb2000[r0], r10                 ; get BOOTCTRL
    ori     16, r10, r11                        ; set 1 in BOOTCTRL.BC4 for enabled PE4
    st.w    r11, 0xfffb2000[r0]                 ; set BOOTCTRL
    mov     0x0, r2                             ; wait for 100us(0x9c40(40,000)count)
    br     .L.start_PE4.1
.L.start_PE4.0:
    add     0x1, r2
.L.start_PE4.1:
    andi    0xffff, r2, tp
    ori     0x9c40, r0, r6
    cmp     r6, tp
    blt    .L.start_PE4.0
$endif

$if (BSP_PE5_BOOT == 1)
    ld.w    0xfffb2000[r0], r10                 ; get BOOTCTRL
    ori     32, r10, r11                        ; set 1 in BOOTCTRL.BC5 for enabled PE5
    st.w    r11, 0xfffb2000[r0]                 ; set BOOTCTRL
    mov     0x0, r2                             ; wait for 100us(0x9c40(40,000)count)
    br     .L.start_PE5.1
.L.start_PE5.0:
    add     0x1, r2
.L.start_PE5.1:
    andi    0xffff, r2, tp
    ori     0x9c40, r0, r6
    cmp     r6, tp
    blt    .L.start_PE5.0
$endif

$if (BSP_PE6_BOOT == 1)
    ld.w    0xfffb2000[r0], r10                 ; get BOOTCTRL
    ori     64, r10, r11                        ; set 1 in BOOTCTRL.BC6 for enabled PE6
    st.w    r11, 0xfffb2000[r0]                 ; set BOOTCTRL
    mov     0x0, r2                             ; wait for 100us(0x9c40(40,000)count)
    br     .L.start_PE6.1
.L.start_PE6.0:
    add     0x1, r2
.L.start_PE6.1:
    andi    0xffff, r2, tp
    ori     0x9c40, r0, r6
    cmp     r6, tp
    blt    .L.start_PE6.0
$endif
$endif

$if 1
.L1.entry_PEx:

$if ((BSP_CONFIG_USE_SMP_MODE == 1) && (BSP_PE0_USED != 1))
    mov     BSP_PE_USED, r11
    sch1r   r11, r11
    stsr    0, r10, 2                           ; get PEID.PEID
    mov     1, r12
    shl     r10, r12
    cmp     r11, r12
    bnz    .L1.Mul_Setting_Skip

    ; Multual Exclusive Control between PEn
    mov     #__MEV_CPU_SYNC_ADDR, r6
    st.w    r0, 0[r6]
    jarl    _R_BSP_SpinlockGet, lp
.L1.Mul_Setting_Skip:
$endif

    ; jump to entry point of each PE
    stsr  0, r10, 2                             ; get PEID or HTCFG0
    stsr  6, r11, 1                             ; get PID
    shr  24, r11
    cmp  6, r11
    bnl  .L1
    shr  16, r10                                ; get PEID (for G3)
.L1:
$if (BSP_PE0_USED == 1)
    cmp  0, r10
    bz  .L.entry_PE0
$endif

$if (BSP_PE1_USED == 1)
    cmp  1, r10
    bz  .L.entry_PE1
$endif

$if (BSP_PE2_USED == 1)
    cmp  2, r10
    bz  .L.entry_PE2
$endif

$if (BSP_PE3_USED == 1)
    cmp  3, r10
    bz  .L.entry_PE3
$endif

$if (BSP_PE4_USED == 1)
    cmp  4, r10
    bz  .L.entry_PE4
$endif

$if (BSP_PE5_USED == 1)
    cmp  5, r10
    bz  .L.entry_PE5
$endif

$if (BSP_PE6_USED == 1)
    cmp  6, r10
    bz  .L.entry_PE6
$endif

__exit:
    br  __exit

$if (BSP_PE0_USED == 1)
.L.entry_PE0:
    jr32  __cstart
$endif

$if (BSP_PE1_USED == 1)
.L.entry_PE1:
    jarl  _hdwinit_PE1, lp                      ; initialize hardware
    jr32  _cstart_pen
    br  __exit
$else
.L.Reset_Handler_PE1:
    mov PE1_VTOR, r10
    jmp [r10]
$endif

$if (BSP_PE2_USED == 1)
.L.entry_PE2:
    jarl  _hdwinit_PE2, lp                      ; initialize hardware
    jr32  _cstart_pen
    br  __exit
$else
.L.Reset_Handler_PE2:
    mov PE2_VTOR, r10
    jmp [r10]
$endif

$if (BSP_PE3_USED == 1)
.L.entry_PE3:
    jarl  _hdwinit_PE3, lp                      ; initialize hardware
    jr32  _cstart_pen
    br  __exit
$else
.L.Reset_Handler_PE3:
    mov PE3_VTOR, r10
    jmp [r10]
$endif

$if (BSP_PE4_USED == 1)
.L.entry_PE4:
    jarl  _hdwinit_PE4, lp                      ; initialize hardware
    jr32  _cstart_pen
    br  __exit
$else
.L.Reset_Handler_PE4:
    mov PE4_VTOR, r10
    jmp [r10]
$endif  ; BSP_PE4_USED

$if (BSP_PE5_USED == 1)
.L.entry_PE5:
    jarl  _hdwinit_PE5, lp                      ; initialize hardware
    jr32  _cstart_pen
    br  __exit
$else
.L.Reset_Handler_PE5:
    mov PE5_VTOR, r10
    jmp [r10]
$endif

$if (BSP_PE6_USED == 1)
.L.entry_PE6:
    jarl  _hdwinit_PE6, lp                      ; initialize hardware
    jr32  _cstart_pen
    br  __exit
$else
.L.Reset_Handler_PE6:
    mov PE6_VTOR, r10
    jmp [r10]
$endif
$endif

;-----------------------------------------------------------------------------------------------------------------------
; hdwinit
; Specify RAM addresses suitable to your system if needed.
;-----------------------------------------------------------------------------------------------------------------------
  .align  2
$if (BSP_PE0_USED == 1)
_hdwinit_PE0:
    mov  lp, r14                                ; save return address

    ; clear Local RAM Self
$if (LOCAL_RAM_SELF_LENGTH != 0)
    mov  LOCAL_RAM_SELF_START, r6
    mov  LOCAL_RAM_SELF_LENGTH, r7
    add  r6, r7
    jarl  _initRam, lp
$endif

    ; clear Local RAM CPU0
$if (LOCAL_RAM_CPU0_LENGTH != 0)
    mov  LOCAL_RAM_CPU0_START, r6
    mov  LOCAL_RAM_CPU0_LENGTH, r7
    add  r6, r7
    jarl  _initRam, lp
$endif

    ; clear Cluster RAM
$if (CLUSTER_RAM_0_LENGTH != 0)
    mov  CLUSTER_RAM_0_START, r6
    mov  CLUSTER_RAM_0_LENGTH, r7
    add  r6, r7
    jarl  _initRam, lp
$endif

$if (CLUSTER_RAM_1_LENGTH != 0)
    mov  CLUSTER_RAM_1_START, r6
    mov  CLUSTER_RAM_1_LENGTH, r7
    add  r6, r7
    jarl  _initRam, lp
$endif

$if (CLUSTER_RAM_2_LENGTH != 0)
    mov  CLUSTER_RAM_2_START, r6
    mov  CLUSTER_RAM_2_LENGTH, r7
    add  r6, r7
    jarl  _initRam, lp
$endif

$if (CLUSTER_RAM_3_LENGTH != 0)
    mov  CLUSTER_RAM_3_START, r6
    mov  CLUSTER_RAM_3_LENGTH, r7
    add  r6, r7
    jarl  _initRam, lp
$endif

    ; Retention RAM
$if (RETENTION_RAM_LENGTH != 0)
    mov  RETENTION_RAM_START, r6
    mov  RETENTION_RAM_LENGTH, r7
    add  r6, r7
    jarl  _initRam, lp
$endif

    mov  r14, lp                                ; load return address back
    jmp  [lp]                                   ; jump to return address
$endif

    .align  2
$if (BSP_PE1_USED == 1)
_hdwinit_PE1:
    mov  lp, r14                                ; save return address

    ; clear Local RAM PE1
$if (LOCAL_RAM_CPU1_LENGTH != 0)
    mov  LOCAL_RAM_CPU1_START, r6
    mov  LOCAL_RAM_CPU1_LENGTH, r7
    add  r6, r7
    jarl  _initRam, lp
$endif

    mov  r14, lp                                ; load return address back
    jmp  [lp]                                   ; jump to return address
$endif

    .align  2
$if (BSP_PE2_USED == 1)
_hdwinit_PE2:
    mov  lp, r14                                ; save return address

    ; clear Local RAM PE2
$if (LOCAL_RAM_CPU2_LENGTH != 0)
    mov  LOCAL_RAM_CPU2_START, r6
    mov  LOCAL_RAM_CPU2_LENGTH, r7
    add  r6, r7
    jarl  _initRam, lp
$endif

    mov  r14, lp                                ; load return address back
    jmp  [lp]                                   ; jump to return address
$endif

  .align  2
$if (BSP_PE3_USED == 1)
_hdwinit_PE3:
    mov  lp, r14                                ; save return address

    ; clear Local RAM PE3
$if (LOCAL_RAM_CPU3_LENGTH != 0)
    mov  LOCAL_RAM_CPU3_START, r6
    mov  LOCAL_RAM_CPU3_LENGTH, r7
    add  r6, r7
    jarl  _initRam, lp
$endif

    mov  r14, lp                                ; load return address back
    jmp  [lp]                                   ; jump to return address
$endif

  .align  2
$if (BSP_PE4_USED == 1)
_hdwinit_PE4:
    mov  lp, r14                                ; save return address

    ; clear Local RAM PE4
$if (LOCAL_RAM_CPU4_LENGTH != 0)
    mov  LOCAL_RAM_CPU4_START, r6
    mov  LOCAL_RAM_CPU4_LENGTH, r7
    add  r6, r7
    jarl  _initRam, lp
$endif

    mov  r14, lp                                ; load return address back
    jmp  [lp]                                   ; jump to return address
$endif

    .align  2
$if (BSP_PE5_USED == 1)
_hdwinit_PE5:
    mov  lp, r14                                ; save return address

    ; clear Local RAM PE5
$if (LOCAL_RAM_CPU5_LENGTH != 0)
    mov  LOCAL_RAM_CPU5_START, r6
    mov  LOCAL_RAM_CPU5_LENGTH, r7
    add  r6, r7
    jarl  _initRam, lp
$endif

    mov  r14, lp                                ; load return address back
    jmp  [lp]                                   ; jump to return address
$endif

    .align  2
$if (BSP_PE6_USED == 1)
_hdwinit_PE6:
    mov  lp, r14                                ; save return address

    ; clear Local RAM PE6
$if (LOCAL_RAM_CPU6_LENGTH != 0)
    mov  LOCAL_RAM_CPU6_START, r6
    mov  LOCAL_RAM_CPU6_LENGTH, r7
    add  r6, r7
    jarl  _initRam, lp
$endif

    ; clear Local RAM self PE6
$if (LOCAL_RAM_SELF_CPU6_LENGTH != 0)
    mov  LOCAL_RAM_SELF_CPU6_START, r6
    mov  LOCAL_RAM_SELF_CPU6_LENGTH, r7
    add  r6, r7
    jarl  _initRam, lp
$endif

    mov  r14, lp                                ; load return address back
    jmp  [lp]                                   ; jump to return address
$endif

;-----------------------------------------------------------------------------------------------------------------------
;  initRam
;-----------------------------------------------------------------------------------------------------------------------
  .align  2
_initRam:
    mov 0xAAAAAAAA, r8
    br  .L.initRam.2
.L.initRam.1:
    st.w  r8, [r6]
    add  4, r6
.L.initRam.2:
    cmp  r6, r7
    bh  .L.initRam.1
    jmp  [lp]

;----------------------------------------- end of start up module -----------------------------------------------------;
