;/*
; * Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
; *
; * SPDX-License-Identifier: BSD-3-Clause
; */

;-----------------------------------------------------------------------------------------------------------------------
;  Includes   <System Includes> , "Project Includes"
;-----------------------------------------------------------------------------------------------------------------------
    $include "memory_regions.inc"

$if (BSP_CYCLICRUN_MODE_ENABLE == 1)

;-----------------------------------------------------------------------------------------------------------------------
;  Macro definitions (Define MACRO as 0 if it is not already)
;-----------------------------------------------------------------------------------------------------------------------
    BSP_WARM_START_RESET                .set 0
    BSP_WARM_START_POST_CLOCK           .set 1
    BSP_WARM_START_POST_C               .set 2

;-----------------------------------------------------------------------------------------------------------------------
;------------- Public function delaration
;-----------------------------------------------------------------------------------------------------------------------
    .public __cstart_crun

;-----------------------------------------------------------------------------------------------------------------------
;  Setting startup for cylic RUN
;-----------------------------------------------------------------------------------------------------------------------
    .section  ".CRUN_CODE.text", text
    .align  2
__cstart_crun:
$if (BSP_PE0_USED == 1)
    mov  #__pe0_stack_top, sp                   ;  set sp register
    mov  #__gp_data, gp                         ;  set gp register
    mov  #__ep_data, ep                         ;  set ep register

    ; Initialization of the interrupt base pointer
    mov   #_CRUN_IntVectors_PE0, r6
    ldsr  r6, 4, 1                              ; set INTBP

    ; Perform MCU initialization
    jarl _CRUN_SystemInit, lp

    ; Only RBASE that supported in Cyclic RUN mode, EBASE cannot be used
    ; Do not set the PSW.EBV bit to 1 in Cyclic RUN mode

    ; Set various flags to PSW via FEPSW
    stsr  5, r10, 0                             ; r10 <- PSW
    ldsr  r10, 3, 0                             ; FEPSW <- r10
    mov  #_exit, lp                             ; lp <- #_exit
    mov  #_CyclicRun_main, r10
    ldsr  r10, 2, 0                             ; FEPC <- #_main

    ; Apply PSW and PC to start user mode
    feret

_exit:
    br  _exit                                   ;  end of program
$endif

;--------------------------------------------- end of start up module -------------------------------------------------;
$endif
