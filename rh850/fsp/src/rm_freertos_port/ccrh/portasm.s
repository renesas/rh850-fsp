;/*
; * FreeRTOS Kernel V11.3.0
; * Copyright (C) 2021 Amazon.com, Inc. or its affiliates.  All Rights Reserved.
; *
; * SPDX-License-Identifier: MIT
; *
; * Permission is hereby granted, free of charge, to any person obtaining a copy of
; * this software and associated documentation files (the "Software"), to deal in
; * the Software without restriction, including without limitation the rights to
; * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
; * the Software, and to permit persons to whom the Software is furnished to do so,
; * subject to the following conditions:
; *
; * The above copyright notice and this permission notice shall be included in all
; * copies or substantial portions of the Software.
; *
; * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
; * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
; * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
; * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
; * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
; * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
; *
; * https://www.FreeRTOS.org
; * https://github.com/FreeRTOS
; *
; */

$include "memory_regions.inc"

;------------------------------------------------------------------------------
; Extern symbols.
;------------------------------------------------------------------------------
.extern _uxInterruptNesting
.extern _xPortScheduleStatus
.extern _vTaskSwitchContext
.extern _pvPortGetCurrentTCB
.extern _xPortGET_CORE_ID
.extern _uxInterruptStack

$if (1 == configENABLE_MPU)
.extern _vPortApplyTaskMPUSettings
.extern _prvSetupMPU

$if (0 == configUSE_MPU_WRAPPERS_V1)
.extern _pvPortSystemCallEnter
.extern _ulPortSystemCallGetCallerLP
.extern _vRequestSystemCallExit
$endif ; (0 == configUSE_MPU_WRAPPERS_V1)
$endif ; (1 == configENABLE_MPU)

;------------------------------------------------------------------------------
; Public symbols.
;------------------------------------------------------------------------------
.public _vIrq_Handler
.public _vPortStartFirstTask
.public _vPortYield
.public _vPortSYSCALL_Handler
.public _vSYSCALL_YIELD_Handler
.public _vTRAP0_Handler

;------------------------------------------------------------------------------
; Macro definitions.
;------------------------------------------------------------------------------
EIPC  .set 0
EIPSW .set 1
PSW   .set 5
FPSR  .set 6
FPEPC .set 7
FXSR  .set 6
FXXP  .set 13
EIIC  .set 13
CTPC  .set 16
CTPSW .set 17
EIWR  .set 28
EIIC_MSK .set 0x00000FFF

; SYSCALL number used to start the scheduler.
portSYSCALL_START_SCHEDULER             .set 102

; SYSCALL number used to request a context switch.
portSYSCALL_YIELD                       .set 105

; Mask used to extract the SYSCALL number from EIIC.
EIIC_vSYSCALL_MSK                       .set 0x00FF

$if (1 == configENABLE_MPU)
; SYSCALL number used to enter Supervisor mode.
portSYSCALL_RAISE_PRIVILEGE             .set 103

; SYSCALL number used to return to User mode.
portSYSCALL_RESET_PRIVILEGE             .set 106

; EIPSW bit used to select User or Supervisor mode.
EIPSW_UM                                .set 0x40000000

$if (0 == configUSE_MPU_WRAPPERS_V1)
; SYSCALL number used to exit a Wrapper V2 system call.
portSYSCALL_SYSTEM_CALL_EXIT            .set 104

; Number of system calls handled by the Wrapper V2 entry path.
NUM_SYSTEM_CALLS                        .set 70

; Offset in words * 4, from the base of the SAVE_REGISTER frame, to each register.
STACK_OFFSET_TO_EIPSW                   .set 0
STACK_OFFSET_TO_EIPC                    .set 4
STACK_OFFSET_TO_LP                      .set 12
$endif ; (0 == configUSE_MPU_WRAPPERS_V1)
$endif ; (1 == configENABLE_MPU)

;------------------------------------------------------------------------------
; portSAVE_CONTEXT
; Context saving.
;------------------------------------------------------------------------------
portSAVE_CONTEXT .macro
    prepare lp, 0

    ; Save general-purpose registers and EIPSW, EIPC, EIIC, CTPSW, CTPC into stack.
    pushsp  r5, r30
    $nowarning
    pushsp  r1, r2
    $warning

    stsr    EIPSW, r15
    stsr    EIPC, r16
    stsr    EIIC, r17
    stsr    EIWR, r18
    stsr    CTPSW, r19
    stsr    CTPC, r20
    pushsp  r15, r20

    ldsr    r17, EIWR        ; Save the current interrupt cause in EIWR.

    ; Save FPU registers to stack if FPU is enabled.
    $if (1 == configENABLE_FPU)
    stsr    FPSR, r18
    stsr    FPEPC, r19
    pushsp  r18, r19
    $endif

    ; Save FXU registers to stack if FXU is enabled.
    $if (1 == configENABLE_FXU)
    mov     r0, r20
    mov     r0, r21
    stsr    0, r19, 2        ; Get PEID
    cmp     r19, r0          ; Confirm PEID value is PE0
    bne     10               ; Branch 2 instructions if is not PE0
                             ; to avoid unprivileged access
    stsr    FXSR, r20, 10    ; If PE0, save FXU register
    stsr    FXXP, r21, 10    ; If PE0, save FXU register
    pushsp  r20, r21
    $endif

    ; Get current TCB, the return value is stored in r10 (CCRH compiler).
    jarl    _pvPortGetCurrentTCB, lp
    st.w    sp, 0[r10]

.endm

;------------------------------------------------------------------------------
; portRESTORE_CONTEXT
; Context restoring.
;------------------------------------------------------------------------------
portRESTORE_CONTEXT .macro
    ; Current TCB is returned by r10 (CCRH compiler).
    jarl    _pvPortGetCurrentTCB, lp
    ld.w    0[r10], sp       ; Restore the stack pointer from the TCB.

    ; Restore FXU registers if FXU is enabled.
    $if (1 == configENABLE_FXU)
    popsp   r20, r21
    stsr    0, r19, 2        ; Get PEID
    cmp     r19, r0          ; Confirm PEID value is PE0
    bne     10               ; Branch 2 instructions if is not PE0
                             ; to avoid unprivileged access
    ldsr    r21, FXXP, 10    ; If PE0, restore FXU register
    ldsr    r20, FXSR, 10    ; If PE0, restore FXU register
    $endif

    ; Restore FPU registers if FPU is enabled.
    $if (1 == configENABLE_FPU)
    popsp   r18, r19
    ldsr    r19, FPEPC
    ldsr    r18, FPSR
    $endif

    ; Restore general-purpose registers and EIPSW, EIPC, EIWR, EIIC, CTPSW, CTPC.
    popsp   r15, r20
    ldsr    r20, CTPC
    ldsr    r19, CTPSW
    ldsr    r18, EIIC
    ldsr    r18, EIWR        ; Restore the previous EIWR value.
    ldsr    r16, EIPC
    ldsr    r15, EIPSW

    $nowarning
    popsp   r1, r2
    $warning
    popsp   r5, r30

    dispose 0, lp

.endm

;------------------------------------------------------------------------------
; Save used registers.
;------------------------------------------------------------------------------
SAVE_REGISTER .macro
    ; Save general-purpose registers and EIPSW, EIPC, EIIC, EIWR, CTPSW, CTPC into stack.
    ; Callee-Save registers (r20 to r30) are not used in interrupt handler and
    ; guaranteed no change after function call. So, do not need to save register
    ; to optimize the used stack memory.
    pushsp  r5, r19
    $nowarning
    pushsp  r1, r2
    $warning

    stsr    EIPSW, r19
    stsr    EIPC, r18
    stsr    EIIC, r17
    mov     lp, r16
    mov     ep, r15
    stsr    CTPSW, r14
    stsr    CTPC, r13
    stsr    EIWR, r12        ; Copy EIWR to r12 for saving to the stack.

    ; Save general-purpose registers and the interrupt context to the stack.
    pushsp  r12, r19
    ldsr    r17, EIWR        ; Save the current interrupt cause in EIWR.

    ; Save FPU registers to stack if FPU is enabled.
    $if (1 == configENABLE_FPU)
    stsr    FPSR, r18
    stsr    FPEPC, r19
    pushsp  r18, r19
    $endif

    ; Save FXU registers to stack if FXU is enabled.
    $if (1 == configENABLE_FXU)
    mov     r0, r17
    mov     r0, r18
    stsr    0, r19, 2        ; Get PEID
    cmp     r19, r0          ; Confirm PEID value is PE0
    bne     10               ; Branch 2 instructions if is not PE0
                             ; to avoid unprivileged access
    stsr    FXSR, r17, 10    ; If PE0, save FXU register
    stsr    FXXP, r18, 10    ; If PE0, save FXU register
    pushsp  r17, r18
    $endif

.endm

;------------------------------------------------------------------------------
; Restore used registers.
;------------------------------------------------------------------------------
RESTORE_REGISTER .macro
    ; Restore FXU registers if FXU is enabled.
    $if (1 == configENABLE_FXU)
    popsp   r17, r18
    stsr    0, r19, 2        ; Get PEID
    cmp     r19, r0          ; Confirm PEID value is PE0
    bne     10               ; Branch 2 instructions if is not PE0
                             ; to avoid unprivileged access
    ldsr    r18, FXXP, 10    ; If PE0, restore FXU register
    ldsr    r17, FXSR, 10    ; If PE0, restore FXU register
    $endif

    ; Restore FPU registers if FPU is enabled.
    $if (1 == configENABLE_FPU)
    popsp   r18, r19
    ldsr    r19, FPEPC
    ldsr    r18, FPSR
    $endif

    ; Load the saved system context from the stack into r12 to r19.
    popsp   r12, r19
    ldsr    r13, CTPC
    ldsr    r14, CTPSW
    mov     r15, ep
    mov     r16, lp

    ; Skip r17 because it contains the current interrupt cause.
    ldsr    r12, EIIC        ; Restore the previous interrupt cause from the saved EIWR.
    ldsr    r12, EIWR        ; Restore the previous EIWR value.
    ldsr    r18, EIPC
    ldsr    r19, EIPSW

    $nowarning
    popsp   r1, r2
    $warning
    popsp   r5, r19

.endm

;------------------------------------------------------------------------------
; Start the first task.
;------------------------------------------------------------------------------
_vPortStartFirstTask:
    syscall portSYSCALL_START_SCHEDULER
    jmp     [lp]

;------------------------------------------------------------------------------
; Configure the local MPU regions and restore the first task on a slave core.
; Reached from _vIrq_Handler_StartFirstTask.
;------------------------------------------------------------------------------
_vPortStartFirstTask_SlaveCores:
    $if (1 == configENABLE_MPU)
    jarl    _prvSetupMPU, lp

    ; Apply the selected task memory permissions before restoring its context.
    jarl    _vPortApplyTaskMPUSettings, lp
    $endif ; (1 == configENABLE_MPU)

    portRESTORE_CONTEXT
    eiret

;------------------------------------------------------------------------------
; Configure the local MPU regions and restore the first task
; on the primary core.
; Reached through the shared SYSCALL handler on portSYSCALL_START_SCHEDULER.
;------------------------------------------------------------------------------
_vRestoreContextOfFirstTask:
    popsp   r6, r7           ; Restore r6, r7 used in SYSCALL_Handler.

    $if (1 == configENABLE_MPU)
    jarl    _prvSetupMPU, lp

    ; Apply the selected task memory permissions before restoring its context.
    jarl    _vPortApplyTaskMPUSettings, lp
    $endif ; (1 == configENABLE_MPU)

    portRESTORE_CONTEXT
    eiret

;------------------------------------------------------------------------------
; Request a task yield through the shared vSYSCALL_handler.
;------------------------------------------------------------------------------
_vPortYield:
    syscall portSYSCALL_YIELD
    jmp     [lp]             ; Return to caller function.

$if (1 == configENABLE_MPU)
$if (1 == configUSE_MPU_WRAPPERS_V1)
;------------------------------------------------------------------------------
; Request Supervisor mode through the shared SYSCALL handler.
; Grant privilege only when the request comes from _vRaisePrivilege.
;------------------------------------------------------------------------------
_vPortRaisePrivilege_ASM:
_vPortCheck_syscalls_flash_start__:
    stsr    EIPC, r6
    mov     #__syscalls_flash_start__, r7
    cmp     r6, r7
    bnh     _vPortCheck_syscalls_flash_end__

_vPortExitRaisePrivilege:
    popsp   r6, r7           ; Restore r6, r7 used in SYSCALL_Handler.
    eiret                    ; Return to caller function.

_vPortCheck_syscalls_flash_end__:
    mov     #__syscalls_flash_end__, r7
    cmp     r6, r7
    bnl     _vPortAllowRaisePrivilege
    br      _vPortExitRaisePrivilege

_vPortAllowRaisePrivilege:
    stsr    EIPSW, r6
    mov     EIPSW_UM, r7
    not     r7, r7
    and     r7, r6
    ldsr    r6, EIPSW
    br      _vPortExitRaisePrivilege

_vPortResetPrivilege_ASM:
_vPortAllowDropRaisePrivilege:
    stsr    EIPSW, r6
    mov     EIPSW_UM, r7
    or      r7, r6
    ldsr    r6, EIPSW
    br      _vPortExitRaisePrivilege
$endif ; (1 == configUSE_MPU_WRAPPERS_V1)
$endif ; (1 == configENABLE_MPU)

;------------------------------------------------------------------------------
; Handle all SYSCALL exceptions and route by channel number encoded in EIIC.
;------------------------------------------------------------------------------
_vPortSYSCALL_Handler:
    ; Call the interrupt handler.
    pushsp  r6, r7           ; Save r6, r7 before using r6, r7 in SYSCALL_Handler.
    stsr    EIIC, r6
    andi    EIIC_vSYSCALL_MSK, r6, r6

$if (1 == configENABLE_MPU)
$if (0 == configUSE_MPU_WRAPPERS_V1)
    mov     NUM_SYSTEM_CALLS, r7
    cmp     r7, r6
    bl      _vSYSCALL_Enter_MPUv2_Handler

    mov     portSYSCALL_SYSTEM_CALL_EXIT, r7
    cmp     r6, r7
    be      _vSYSCALL_Exit_MPUv2_Handler
$endif ; (0 == configUSE_MPU_WRAPPERS_V1)
$endif ; (1 == configENABLE_MPU)

;------------------------------------------------------------------------------
; Handle the yield and scheduler-start channels reached from _vPortSYSCALL_Handler.
; Also handle the privilege-change channels when the MPU is enabled.
;------------------------------------------------------------------------------
_vSYSCALL_PORT_Handler:
    mov     portSYSCALL_YIELD, r7
    cmp     r7, r6
    be      _vSYSCALL_YIELD_Handler

    mov     portSYSCALL_START_SCHEDULER, r7
    cmp     r7, r6
    be      _vRestoreContextOfFirstTask

$if (1 == configENABLE_MPU)
$if (1 == configUSE_MPU_WRAPPERS_V1)
    mov     portSYSCALL_RAISE_PRIVILEGE, r7
    cmp     r7, r6
    be      _vPortRaisePrivilege_ASM

    mov     portSYSCALL_RESET_PRIVILEGE, r7
    cmp     r7, r6
    be      _vPortResetPrivilege_ASM
$endif ; (1 == configUSE_MPU_WRAPPERS_V1)
$endif ; (1 == configENABLE_MPU)

    ; ERROR: Unknown Syscall
    popsp r6, r7 ; restore r6, r7 used in SYSCALL_Handler.
    eiret

$if (1 == configENABLE_MPU)
$if (0 == configUSE_MPU_WRAPPERS_V1)
;------------------------------------------------------------------------------
; Validate the caller and save the context on the privileged system-call stack
; for MPU Wrapper V2 system calls (channel NUM_SYSTEM_CALLS or higher).
; Schedule _vRequestSystemCallExit to run once the call completes.
;------------------------------------------------------------------------------
_vSYSCALL_Enter_MPUv2_Handler:
    popsp   r6, r7           ; Restore r6, r7 used in SYSCALL_Handler.

    ; Call the interrupt handler.
    SAVE_REGISTER

_vSYSCALL_Enter_MPUv2_Handler_UnPri_Impl:
    jarl    _vSYSCALL_GetPositionOfRegInStack, lp
    ld.w    STACK_OFFSET_TO_EIPSW[r10], r9                   ; Arg4
    mov     sp, r8                                           ; Arg3
    ld.w    STACK_OFFSET_TO_LP[r10], r7                      ; Arg2

    stsr    EIIC, r6
    andi    EIIC_vSYSCALL_MSK, r6, r6   ; Arg1
    jarl    _pvPortSystemCallEnter, lp  ; In this, it shall update the EIPC, LP.
    cmp     r0, r10
    be      _vSYSCALL_Enter_MPUv2_Handler_Return

    mov     r10, r7
    jarl    _vSYSCALL_GetPositionOfRegInStack, lp
    st.w    r7, STACK_OFFSET_TO_EIPC[r10]                     ; From SAVE_REGISTER, EIPC position.

    stsr    EIPSW, r6        ; Set Supervisor for EIPSW.
    mov     EIPSW_UM, r7
    not     r7, r7
    and     r7, r6
    st.w    r6, STACK_OFFSET_TO_EIPSW[r10]                    ; From SAVE_REGISTER, EIPSW position.

    mov     #_vRequestSystemCallExit, lp
    st.w    lp, STACK_OFFSET_TO_LP[r10]                       ; From SAVE_REGISTER, LP position.

_vSYSCALL_Enter_MPUv2_Handler_Return:
    RESTORE_REGISTER
    eiret

;------------------------------------------------------------------------------
; Get the stack address of a register saved by SAVE_REGISTER.
; Skip the FXU/FPU slots first, since SAVE_REGISTER puts them before the rest.
; Output r10: Stack address of that register.
; Uses r11 as a scratch register.
;------------------------------------------------------------------------------
_vSYSCALL_GetPositionOfRegInStack:
    mov     sp, r10

$if (1 == configENABLE_FXU)
    mov     8, r11           ; Skip 2 stack slots (4 bytes each) for FXU.
    add     r11, r10         ; r10 += r11.
$endif ; (1 == configENABLE_FXU)

$if (1 == configENABLE_FPU)
    mov     8, r11           ; Skip 2 stack slots (4 bytes each) for FPU.
    add     r11, r10         ; r10 += r11.
$endif ; (1 == configENABLE_FPU)
    jmp     [lp]


;------------------------------------------------------------------------------
; Restore the caller context saved by _vSYSCALL_Enter_MPUv2_Handler and
; return the system-call result to User mode,
; for channel portSYSCALL_SYSTEM_CALL_EXIT.
;------------------------------------------------------------------------------
_vSYSCALL_Exit_MPUv2_Handler:
    popsp   r6, r7           ; Restore r6, r7 used in SYSCALL_Handler

    ; Call the interrupt handler.
    SAVE_REGISTER

_vSYSCALL_Exit_MPUv2_Handler_UnPriv_Impl:
    jarl    _ulPortSystemCallGetCallerLP, lp ; In this, it shall update the EIPC, LP.
    cmp     r0, r10
    be      _vSYSCALL_Exit_MPUv2_Handler_Return

    mov     r10, r7
    jarl    _vSYSCALL_GetPositionOfRegInStack, lp
    st.w    r7, STACK_OFFSET_TO_LP[r10]           ; From SAVE_REGISTER, LP position.
    st.w    r7, STACK_OFFSET_TO_EIPC[r10]         ; From SAVE_REGISTER, EIPC position. (LP == EIPC)
    stsr    EIPSW, r6        ; Set User mode in the saved EIPSW.
    mov     EIPSW_UM, r7
    or      r7, r6
    st.w    r6, STACK_OFFSET_TO_EIPSW[r10]        ; From SAVE_REGISTER, EIPSW position.

_vSYSCALL_Exit_MPUv2_Handler_Return:
    RESTORE_REGISTER
    eiret

$endif ; (0 == configUSE_MPU_WRAPPERS_V1)
$endif ; (1 == configENABLE_MPU)

;------------------------------------------------------------------------------
; Handle task yield through the shared system-call flow.
;------------------------------------------------------------------------------
_vSYSCALL_YIELD_Handler:
    popsp   r6, r7           ; Restore r6, r7 used in SYSCALL_Handler.

    ; Save the context of the current task.
    portSAVE_CONTEXT

    ; The use case that portYield() is called from interrupt context as nested interrupt.
    ; Context switch should be executed at the most outer of interrupt tree.
    ; In that case, set xPortScheduleStatus to flag context switch in interrupt handler.
    jarl    _xPortGET_CORE_ID, lp       ; return value is contained in r10 (CCRH compiler).
    mov     r10, r11
    shl     2, r11
    mov     #_uxInterruptNesting, r19
    add     r11, r19
    ld.w    0[r19], r18
    cmp     r0, r18
    be      _vSYSCALL_YIELD_Handler_ContextSwitch

    mov     #_xPortScheduleStatus, r19
    add     r11, r19

    ; Set xPortScheduleStatus[coreID]=PORT_SCHEDULER_TASKSWITCH
    mov     1, r17
    st.w    r17, 0[r19]
    br      _vSYSCALL_YIELD_Handler_Exit

_vSYSCALL_YIELD_Handler_ContextSwitch:
    ; Pass coreID (r10) as parameter by r6 (CCRH compiler) in SMP support.
    mov     r10, r6

    ; Call the scheduler to select the next task.
    ; vPortYield may be called to current core again at the end of vTaskSwitchContext.
    ; This may cause nested interrupt, however, it is not necessary to set
    ; uxInterruptNesting (currently 0) for a nested SYSCALL exception. The user interrupt
    ; (EI level interrupt) is not accepted inside of a SYSCALL exception.
    jarl    _vTaskSwitchContext, lp

    $if (1 == configENABLE_MPU)
    ; Apply the selected task memory permissions before restoring its context.
    jarl    _vPortApplyTaskMPUSettings, lp
    $endif ; (1 == configENABLE_MPU)

_vSYSCALL_YIELD_Handler_Exit:
    ; Restore the context of the next task to run.
    portRESTORE_CONTEXT
    eiret

;------------------------------------------------------------------------------
; _vIrq_Handler
; Common interrupt handler.
;------------------------------------------------------------------------------
_vIrq_Handler:
    ; Save used registers.
    SAVE_REGISTER

    ; Get core ID by PEID, thread configuration register.
    ; Then, increase nesting count for current core.
    jarl    _xPortGET_CORE_ID, lp       ; return value is contained in r10 (CCRH compiler).
    mov     r10, r17
    shl     2, r17

    mov     #_uxInterruptNesting, r19
    add     r17, r19
    ld.w    0[r19], r18
    addi    0x1, r18, r16
    st.w    r16, 0[r19]

    ; Check and switch to interrupt stack if task stack is currently used.
    cmp     r0, r18
    bne     _vIrq_Handler_Entry_End
    mov     #_uxInterruptStack, r14
    add     r17, r14
    ld.w    0[r14], r14
    mov     sp, r16
    mov     r14, sp

_vIrq_Handler_Entry_End:
    pushsp  r16, r19

    ; Call the interrupt handler.
    stsr    EIIC, r6
    andi    EIIC_MSK, r6, r6

    ; Enable nested interrupts, invoke ISR functions from reference table.
    ei
    stsr    4, r16, 1        ; Load based address of Interrupt Reference Table.
    andi    0xfff, r6, r17
    shl     2, r17
    add     r17, r16
    ld.w    0[r16], r16

    ; Invoke registered ISR function.
    jarl    [r16], lp

    di
    synce

    popsp   r16, r19
    st.w    r18, 0[r19]      ; Restore the old nesting count.

    ; A context switch if no nesting interrupt.
    cmp     0x0, r18
    bne     _vIrq_Handler_NotSwitchContext
    mov     r16, sp          ; Restore to task stack.

    ; Check if context switch is requested.
    mov     #_xPortScheduleStatus, r19
    add     r17, r19
    ld.w    0[r19], r18
    cmp     r0, r18
    bne     _vIrq_Handler_SwitchContext

_vIrq_Handler_NotSwitchContext:
    ; No context switch. Return to caller and exit interrupt.
    RESTORE_REGISTER
    eiret

; This sequence is executed for primary core only to switch context.
_vIrq_Handler_SwitchContext:
    ; Clear the context switch pending flag.
    st.w    r0, 0[r19]
    add     -1, r18
    bnz     _vIrq_Handler_StartFirstTask

    ; Restore used registers before saving the context to the task stack.
    RESTORE_REGISTER
    portSAVE_CONTEXT

    ; Get Core ID and pass to vTaskSwitchContext as parameter (CCRH compiler).
    ; The parameter is unused in single core, no problem with this redundant setting.
    jarl    _xPortGET_CORE_ID, lp       ; return value is contained in r10 (CCRH compiler).
    mov     r10, r6

    ; vPortYield may be called to current core again at the end of vTaskSwitchContext.
    ; This may cause nested interrupt, however, it is not necessary to set
    ; uxInterruptNesting (currently 0) for a SYSCALL exception. The user interrupt
    ; (EI level interrupt) is not accepted inside of a SYSCALL exception.
    jarl    _vTaskSwitchContext, lp

    $if (1 == configENABLE_MPU)
    ; Apply the selected task memory permissions before restoring its context.
    jarl    _vPortApplyTaskMPUSettings, lp
    $endif ; (1 == configENABLE_MPU)

    portRESTORE_CONTEXT
    eiret

_vIrq_Handler_StartFirstTask:
    ; The stack is switched to the task stack when starting the first task.
    ; Save address of interrupt stack.
    RESTORE_REGISTER
    jr      _vPortStartFirstTask_SlaveCores

;------------------------------------------------------------------------------
; Reserved handler for the TRAP0 exception vector.
;------------------------------------------------------------------------------
_vTRAP0_Handler:
    br      _vTRAP0_Handler

