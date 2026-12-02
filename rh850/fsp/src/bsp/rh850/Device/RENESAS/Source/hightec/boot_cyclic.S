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
    /* Local RAM self */
#if !defined(LOCAL_RAM_SELF_START)
    .equ    LOCAL_RAM_SELF_START                , 0
#endif
#if !defined(LOCAL_RAM_SELF_LENGTH)
    .equ    LOCAL_RAM_SELF_LENGTH               , 0
#endif

    /* Local RAM CPU0 */
#if !defined(LOCAL_RAM_CPU0_START)
    .equ    LOCAL_RAM_CPU0_START                , 0
#endif
#if !defined(LOCAL_RAM_CPU0_LENGTH)
    .equ    LOCAL_RAM_CPU0_LENGTH               , 0
#endif

#-----------------------------------------------------------------------------------------------------------------------
#  Exported global functions
#-----------------------------------------------------------------------------------------------------------------------
    .extern _DummyIsr_CyclicRun
    .extern _FENMI_CyclicRun
    .extern _FEINT_CyclicRun_entry

#-----------------------------------------------------------------------------------------------------------------------
#  Exception vector table
#-----------------------------------------------------------------------------------------------------------------------
.section .CRUN_RESET, "ax", %progbits

_Reset_Handler_CyclicRun:
    .align  4
    jr    __start_crun                          // RESET

    .align  4
    syncp
    jr    _DummyIsr_CyclicRun                   // SYSERR

    .align  4
    jr    _DummyIsr_CyclicRun                   // (R.F.U.)

    .align  4
    jr    _DummyIsr_CyclicRun                   // FETRAP

    .align  4
#if (USE_FREERTOS == 1)
    .extern _vTRAP0_Handler
    jr   _vTRAP0_Handler
#else
    jr    _DummyIsr_CyclicRun                   // TRAP0
#endif

    .align  4
    jr    _DummyIsr_CyclicRun                   // TRAP1

    .align  4
    jr    _DummyIsr_CyclicRun                   // RIE

    .align  4
    syncp
    jr    _DummyIsr_CyclicRun                   // FPP/FPI

    .align  4
    jr    _DummyIsr_CyclicRun                   // UCPOP

    .align  4
    jr    _DummyIsr_CyclicRun                   // MIP/MDP

    .align  4
    jr    _DummyIsr_CyclicRun                   // PIE

    .align  4
    jr    _DummyIsr_CyclicRun                   // (R.F.U.)

    .align  4
    jr    _DummyIsr_CyclicRun                   // MAE

    .align  4
    jr    _DummyIsr_CyclicRun                   // (R.F.U.)

    .align  4
    syncp
    jr    _FENMI_CyclicRun                      // FENMI

    .align  4
    syncp
    jr    _FEINT_CyclicRun_entry                // FEINT (C handler wrapped, see cstart_cyclic.S)

    .align  4
    syncp
#if (USE_FREERTOS == 1)
    jr    _vIrq_Handler                         // INT0 (priority0)
#else
    jr    _DummyIsr_CyclicRun                   // INT0 (priority0)
#endif

    .align  4
    syncp
    jr _DummyIsr_CyclicRun                      // INT1 (priority1)

    .align  4
    syncp
    jr _DummyIsr_CyclicRun                      // INT2 (priority2)

    .align  4
    syncp
    jr _DummyIsr_CyclicRun                      // INT3 (priority3)

    .align  4
    syncp
    jr _DummyIsr_CyclicRun                      // INT4 (priority4)

    .align  4
    syncp
    jr _DummyIsr_CyclicRun                      // INT5 (priority5)

    .align  4
    syncp
    jr _DummyIsr_CyclicRun                      // INT6 (priority6)

    .align  4
    syncp
    jr _DummyIsr_CyclicRun                      // INT7 (priority7)

    .align  4
    syncp
    jr _DummyIsr_CyclicRun                      // INT8 (priority8)

    .align  4
    syncp
    jr _DummyIsr_CyclicRun                      // INT9 (priority9)

    .align  4
    syncp
    jr _DummyIsr_CyclicRun                      // INT10 (priority10)

    .align  4
    syncp
    jr _DummyIsr_CyclicRun                      // INT11 (priority11)

    .align  4
    syncp
    jr _DummyIsr_CyclicRun                      // INT12 (priority12)

    .align  4
    syncp
    jr _DummyIsr_CyclicRun                      // INT13 (priority13)

    .align  4
    syncp
    jr _DummyIsr_CyclicRun                      // INT14 (priority14)

    .align  4
    syncp
    jr _DummyIsr_CyclicRun                      // INT15 (priority15)

#-----------------------------------------------------------------------------------------------------------------------
#  Startup
#-----------------------------------------------------------------------------------------------------------------------
.section  .CRUN_CODE.text, "ax", %progbits
.align  2

__start_crun:
    mov     r0, r10                             // initialize r10 register
    stsr    0, r10, 2                           // get PEID.PEID

#if (BSP_PE0_USED == 1)
    cmp     0, r10
    bnz     __exit                              // if PEID.PEID is not 0
    bz      __INITIALIZE_SETTING                // if PEID.PEID is 0
#endif

#if 1
__INITIALIZE_SETTING:
    /* General purpose register */
    mov  r0, r1                                 // r1 Assembler reserved register
    mov  r0, r2                                 // r2 Register for address and data variables
    mov  r0, r3                                 // r3 Stack pointer (SP)
    mov  r0, r4                                 // r4 Global pointer (GP)
    mov  r0, r5                                 // r5 Text pointer (TP)
    mov  r0, r6                                 // r6 to r29 Register for addresses and data variables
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
    mov  r0, r30                                // r30 Element pointer (EP)
    mov  r0, r31                                // r31 Link pointer (LP)

    /* Basic system register */
    ldsr    r0,  0, 0                           // SR0,0  EIPC
    ldsr    r0,  2, 0                           // SR2,0  FEPC
    ldsr    r0, 16, 0                           // SR16,0 CTPC
    ldsr    r0, 28, 0                           // SR28,0 EIWR
    ldsr    r0, 29, 0                           // SR29,0 FEWR
    ldsr    r0,  3, 1                           // SR3,1  EBASE
    ldsr    r0,  4, 1                           // SR4,1  INTBP
    ldsr    r0,  6, 2                           // SR6,2  MEA
    ldsr    r0,  8, 2                           // SR8,2  MEI
    ldsr    r0, 18, 2                           // SR18,2 RBIP

    /* MPU function register */
    ldsr    r0,  8, 5                           // SR8,5  MCA
    ldsr    r0,  9, 5                           // SR9,5  MCS
    ldsr    r0, 11, 5                           // SR11,5 MCR

    mov     r0, r12
    /* Get total number of MPU's regions */
    stsr    2, r13, 5
    andi    31, r13, r13
    addi    1, r13, r13
_loop:                                          // Initialize MPU Areas
    ldsr    r12, 16, 5                          // SR16,5 MPIDX
    ldsr    r0, 20, 5                           // SR20,5 MPLA
    ldsr    r0, 21, 5                           // SR21,5 MPUA
    ldsr    r0, 22, 5                           // SR22,5 MPAT
    add     0x1, r12
    cmp     r13, r12
    bne     _loop

    ldsr    r0, 24, 5                           // SR24,5 MPID0
    ldsr    r0, 25, 5                           // SR25,5 MPID1
    ldsr    r0, 26, 5                           // SR26,5 MPID2
    ldsr    r0, 27, 5                           // SR27,5 MPID3
    ldsr    r0, 28, 5                           // SR28,5 MPID4
    ldsr    r0, 29, 5                           // SR29,5 MPID5
    ldsr    r0, 30, 5                           // SR30,5 MPID6
    ldsr    r0, 31, 5                           // SR31,5 MPID7
    ldsr    r0, 12, 5                           // SR12,5 MCI

    /* Cache Operation Function Registers */
    ldsr    r0, 16, 4                           // SR16,4 ICTAGL
    ldsr    r0, 17, 4                           // SR17,4 ICTAGH
    ldsr    r0, 18, 4                           // SR18,4 ICDATL
    ldsr    r0, 19, 4                           // SR19,4 ICDATH
    ldsr    r0, 28, 4                           // SR28,4 ICERR

    /* Virtualization support function system register */
    ldsr    r0, 20, 1                           // SR20,1 HVSB

    /* Guest Context Register */
    ldsr    r0,  0, 9                           // SR0,9  GMEIPC
    ldsr    r0,  2, 9                           // SR2,9  GMFEPC
    ldsr    r0, 19, 9                           // SR19,9 GMEBASE
    ldsr    r0, 20, 9                           // SR20,9 GMINTBP
    ldsr    r0, 28, 9                           // SR28,9 GMEIWR
    ldsr    r0, 29, 9                           // SR29,9 GMFEWR
    ldsr    r0,  6, 9                           // SR6,9  GMMEA
    ldsr    r0,  8, 9                           // SR8,9  GMMEI
#endif

#if (BSP_PE0_USED == 1)
    stsr    0, r10, 2                           // get PEID.PEID
    cmp     0, r10
    bz     .L.entry_PE0

_BOOTCTRL_SETTING_PE0:
    mov     0xfffb2000, r12
    ld.w    0[r12], r10                         // get BOOTCTRL
    mov     1, r11                              // enabled PE0 by default, disable all other PEn
    st.w    r11, 0[r12]                         // set BOOTCTRL
    mov     0x0, r2                             // wait for 100us (0x9c40 = 40,000 count)
    br     .L.start_PE0.1
.L.start_PE0.0:
    add     0x1, r2
.L.start_PE0.1:
    andi    0xffff, r2, tp
    ori     0x9c40, r0, r6
    cmp     r6, tp
    blt    .L.start_PE0.0

#endif

#if (BSP_PE0_USED == 1)
.L.entry_PE0:
    jarl  _hdwinit_PE0, lp                      // initialize hardware
    jr    __cstart_crun
#endif

__exit:
    br  __exit

#-----------------------------------------------------------------------------------------------------------------------
# hdwinit
# Specify RAM addresses suitable to your system if needed.
#-----------------------------------------------------------------------------------------------------------------------
    .align  2
#if (BSP_PE0_USED == 1)
_hdwinit_PE0:
    mov  lp, r14                                // save return address

    /* Clear Local RAM Self */
#if (LOCAL_RAM_SELF_LENGTH != 0)
    mov  LOCAL_RAM_SELF_START, r6
    mov  LOCAL_RAM_SELF_LENGTH, r7
    add  r6, r7
    jarl  _initRam, lp
#endif

    /* Clear Local RAM CPU0 */
#if (LOCAL_RAM_CPU0_LENGTH != 0)
    mov  LOCAL_RAM_CPU0_START, r6
    mov  LOCAL_RAM_CPU0_LENGTH, r7
    add  r6, r7
    jarl  _initRam, lp
#endif

    mov  r14, lp
    jmp  [lp]
#endif

#-----------------------------------------------------------------------------------------------------------------------
#  initRam
#-----------------------------------------------------------------------------------------------------------------------
    .align  2
_initRam:
    mov 0xAAAAAAAA, r8
    br  .L.initRam.2
.L.initRam.1:
    st.w  r8, 0[r6]
    add  4, r6
.L.initRam.2:
    cmp  r6, r7
    bh  .L.initRam.1
    jmp  [lp]

#------------------------------------------------ end of start up module ----------------------------------------------#
#endif
