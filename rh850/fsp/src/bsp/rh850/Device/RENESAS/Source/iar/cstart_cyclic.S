;/* ${REA_DISCLAIMER_PLACEHOLDER} */

;-----------------------------------------------------------------------------------------------------------------------
;  Includes   <System Includes> , "Project Includes"
;-----------------------------------------------------------------------------------------------------------------------
    #include "memory_regions.h"
    #include "bsp_common_cfg.h"

#if (BSP_CYCLICRUN_MODE_ENABLE == 1)

;-----------------------------------------------------------------------------------------------------------------------
;  Macro definitions (Define MACRO as 0 if it is not already)
;-----------------------------------------------------------------------------------------------------------------------
    #define  BSP_WARM_START_RESET                 0
    #define  BSP_WARM_START_POST_CLOCK            1
    #define  BSP_WARM_START_POST_C                2

;-----------------------------------------------------------------------------------------------------------------------
;------------- Public function delaration
;-----------------------------------------------------------------------------------------------------------------------
    PUBLIC __cstart_crun
    EXTERN _CRUN_SystemInit
    EXTERN _CyclicRun_main

    EXTERN __iar_static_base$$GP
    EXTERN __iar_static_base$$TP
    EXTERN __iar_static_base$$EP
    EXTERN _CRUN_IntVectors_PE0
    EXTERN _IntVectors_PE0
    EXTERN __pe0_stack_top
#if (USE_FREERTOS == 1)
    EXTERN _vIrq_Handler
#endif
;-----------------------------------------------------------------------------------------------------------------------
;  Setting startup for cylic RUN
;-----------------------------------------------------------------------------------------------------------------------
    SECTION `.CRUN_CODE.text`:CODE(4)

__cstart_crun:
#if (BSP_PE0_USED == 1)
    ; Initialization of the global pointer
    mov   __pe0_stack_top, SP               /* set sp */
    mov   __iar_static_base$$GP, GP         /* set gp */

    ; Initialization of the text pointer
    mov   __iar_static_base$$TP, TP         /* set tp */
    mov   __iar_static_base$$EP, EP         /* set ep */

    ; Initialization of the interrupt base pointer
    mov   _CRUN_IntVectors_PE0, r6
    ldsr  r6, 4, 1                              ; set INTBP

    ; Perform MCU initialization
    jarl _CRUN_SystemInit, lp

    ; Only RBASE that supported in Cyclic RUN mode, EBASE cannot be used
    ; Do not set the PSW.EBV bit to 1 in Cyclic RUN mode

    ; Set various flags to PSW via FEPSW
    stsr  5, r10, 0                             ; r10 <- PSW
    ldsr  r10, 3, 0                             ; FEPSW <- r10
    mov  _exit, lp                             ; lp <- _exit
    mov  _CyclicRun_main, r10
    ldsr  r10, 2, 0                             ; FEPC <- _main

    ; Apply PSW and PC to start user mode
    feret

_exit:
    br  _exit                                   ;  end of program
#endif

#endif

    SECTION `.dummy`:CODE:NOROOT(0)
_dummy:
    NOP
    END

;--------------------------------------------- end of start up module -------------------------------------------------;
