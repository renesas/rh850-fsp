/*
 * FreeRTOS Kernel V11.3.0
 * Copyright (C) 2021 Amazon.com, Inc. or its affiliates. All Rights Reserved.
 *
 * SPDX-License-Identifier: MIT
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
 * the Software, and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * https://www.FreeRTOS.org
 * https://github.com/FreeRTOS
 *
 */
        SECTION freertos_system_calls:CODE:NOROOT (2)

/*-----------------------------------------------------------*/

/* Scheduler includes. */
#include "FreeRTOSConfig.h"
#include "mpu_syscall_numbers.h"

/*-----------------------------------------------------------*/

#if ((configENABLE_MPU == 1) && (configUSE_MPU_WRAPPERS_V1 == 0))

#define portFIRST_RESERVED_SYSTEM_CALL_NUMBER    (100U)

/* Keep Wrapper V2 numbers below the port-reserved system-call range. */
#if (NUM_SYSTEM_CALLS > portFIRST_RESERVED_SYSTEM_CALL_NUMBER)
    #error NUM_SYSTEM_CALLS overlaps the RH850 port-reserved system-call range.
#endif

/*
 * Place all Wrapper V2 entry functions in one section.
 * Check that the saved return address in EIPC is within this section
 * before handling a system-call request.
 */
/*
 * Check PSW.UM before calling the API implementation.
 * Call the implementation directly from Supervisor mode.
 * Enter Supervisor mode through a system call from User mode.
 * Use a unique branch label name in each wrapper to avoid duplicate labels.
 */

/*-----------------------------------------------------------*/

#if (INCLUDE_xTaskDelayUntil == 1)
        EXTERN  _MPU_xTaskDelayUntilImpl
        PUBLIC  _MPU_xTaskDelayUntil
/* Route xTaskDelayUntil through MPU Wrapper V2. */
_MPU_xTaskDelayUntil:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskDelayUntil_Unpriv

MPU_xTaskDelayUntil_Priv:
        jr      _MPU_xTaskDelayUntilImpl

MPU_xTaskDelayUntil_Unpriv:
        syscall SYSTEM_CALL_xTaskDelayUntil

        jmp     [lp]
#endif /* if ( INCLUDE_xTaskDelayUntil == 1 ) */

/*-----------------------------------------------------------*/

#if (INCLUDE_xTaskAbortDelay == 1)
        EXTERN  _MPU_xTaskAbortDelayImpl
        PUBLIC  _MPU_xTaskAbortDelay
/* Route xTaskAbortDelay through MPU Wrapper V2. */
_MPU_xTaskAbortDelay:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskAbortDelay_Unpriv

MPU_xTaskAbortDelay_Priv:
        jr      _MPU_xTaskAbortDelayImpl

MPU_xTaskAbortDelay_Unpriv:
        syscall SYSTEM_CALL_xTaskAbortDelay

        jmp     [lp]
#endif /* if ( INCLUDE_xTaskAbortDelay == 1 ) */

/*-----------------------------------------------------------*/

#if (INCLUDE_vTaskDelay == 1)
        EXTERN  _MPU_vTaskDelayImpl
        PUBLIC  _MPU_vTaskDelay
/* Route vTaskDelay through MPU Wrapper V2. */
_MPU_vTaskDelay:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTaskDelay_Unpriv

MPU_vTaskDelay_Priv:
        jr      _MPU_vTaskDelayImpl

MPU_vTaskDelay_Unpriv:
        syscall SYSTEM_CALL_vTaskDelay

        jmp     [lp]
#endif /* if ( INCLUDE_vTaskDelay == 1 ) */

/*-----------------------------------------------------------*/

#if (INCLUDE_uxTaskPriorityGet == 1)
        EXTERN  _MPU_uxTaskPriorityGetImpl
        PUBLIC  _MPU_uxTaskPriorityGet
/* Route uxTaskPriorityGet through MPU Wrapper V2. */
_MPU_uxTaskPriorityGet:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxTaskPriorityGet_Unpriv

MPU_uxTaskPriorityGet_Priv:
        jr      _MPU_uxTaskPriorityGetImpl

MPU_uxTaskPriorityGet_Unpriv:
        syscall SYSTEM_CALL_uxTaskPriorityGet

        jmp     [lp]
#endif /* if ( INCLUDE_uxTaskPriorityGet == 1 ) */

/*-----------------------------------------------------------*/

#if (INCLUDE_eTaskGetState == 1)
        EXTERN  _MPU_eTaskGetStateImpl
        PUBLIC  _MPU_eTaskGetState
/* Route eTaskGetState through MPU Wrapper V2. */
_MPU_eTaskGetState:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_eTaskGetState_Unpriv

MPU_eTaskGetState_Priv:
        jr      _MPU_eTaskGetStateImpl

MPU_eTaskGetState_Unpriv:
        syscall SYSTEM_CALL_eTaskGetState

        jmp     [lp]
#endif /* if ( INCLUDE_eTaskGetState == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TRACE_FACILITY == 1)
        EXTERN  _MPU_vTaskGetInfoImpl
        PUBLIC  _MPU_vTaskGetInfo
/* Route vTaskGetInfo through MPU Wrapper V2. */
_MPU_vTaskGetInfo:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTaskGetInfo_Unpriv

MPU_vTaskGetInfo_Priv:
        jr      _MPU_vTaskGetInfoImpl

MPU_vTaskGetInfo_Unpriv:
        syscall SYSTEM_CALL_vTaskGetInfo

        jmp     [lp]
#endif /* if ( configUSE_TRACE_FACILITY == 1 ) */

/*-----------------------------------------------------------*/

#if (INCLUDE_xTaskGetIdleTaskHandle == 1)
        EXTERN  _MPU_xTaskGetIdleTaskHandleImpl
        PUBLIC  _MPU_xTaskGetIdleTaskHandle
/* Route xTaskGetIdleTaskHandle through MPU Wrapper V2. */
_MPU_xTaskGetIdleTaskHandle:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskGetIdleTaskHandle_Unpriv

MPU_xTaskGetIdleTaskHandle_Priv:
        jr      _MPU_xTaskGetIdleTaskHandleImpl

MPU_xTaskGetIdleTaskHandle_Unpriv:
        syscall SYSTEM_CALL_xTaskGetIdleTaskHandle

        jmp     [lp]
#endif /* if ( INCLUDE_xTaskGetIdleTaskHandle == 1 ) */

/*-----------------------------------------------------------*/

#if (INCLUDE_vTaskSuspend == 1)
        EXTERN  _MPU_vTaskSuspendImpl
        PUBLIC  _MPU_vTaskSuspend
/* Route vTaskSuspend through MPU Wrapper V2. */
_MPU_vTaskSuspend:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTaskSuspend_Unpriv

MPU_vTaskSuspend_Priv:
        jr      _MPU_vTaskSuspendImpl

MPU_vTaskSuspend_Unpriv:
        syscall SYSTEM_CALL_vTaskSuspend

        jmp     [lp]
#endif /* if ( INCLUDE_vTaskSuspend == 1 ) */

/*-----------------------------------------------------------*/

#if (INCLUDE_vTaskSuspend == 1)
        EXTERN  _MPU_vTaskResumeImpl
        PUBLIC  _MPU_vTaskResume
/* Route vTaskResume through MPU Wrapper V2. */
_MPU_vTaskResume:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTaskResume_Unpriv

MPU_vTaskResume_Priv:
        jr      _MPU_vTaskResumeImpl

MPU_vTaskResume_Unpriv:
        syscall SYSTEM_CALL_vTaskResume

        jmp     [lp]
#endif /* if ( INCLUDE_vTaskSuspend == 1 ) */

/*-----------------------------------------------------------*/

        EXTERN  _MPU_xTaskGetTickCountImpl
        PUBLIC  _MPU_xTaskGetTickCount
/* Route xTaskGetTickCount through MPU Wrapper V2. */
_MPU_xTaskGetTickCount:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskGetTickCount_Unpriv

MPU_xTaskGetTickCount_Priv:
        jr      _MPU_xTaskGetTickCountImpl

MPU_xTaskGetTickCount_Unpriv:
        syscall SYSTEM_CALL_xTaskGetTickCount

        jmp     [lp]

/*-----------------------------------------------------------*/

        EXTERN  _MPU_uxTaskGetNumberOfTasksImpl
        PUBLIC  _MPU_uxTaskGetNumberOfTasks
/* Route uxTaskGetNumberOfTasks through MPU Wrapper V2. */
_MPU_uxTaskGetNumberOfTasks:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxTaskGetNumberOfTasks_Unpriv

MPU_uxTaskGetNumberOfTasks_Priv:
        jr      _MPU_uxTaskGetNumberOfTasksImpl

MPU_uxTaskGetNumberOfTasks_Unpriv:
        syscall SYSTEM_CALL_uxTaskGetNumberOfTasks

        jmp     [lp]

/*-----------------------------------------------------------*/

#if (configGENERATE_RUN_TIME_STATS == 1)
        EXTERN  _MPU_ulTaskGetRunTimeCounterImpl
        PUBLIC  _MPU_ulTaskGetRunTimeCounter
/* Route ulTaskGetRunTimeCounter through MPU Wrapper V2. */
_MPU_ulTaskGetRunTimeCounter:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_ulTaskGetRunTimeCounter_Unpriv

MPU_ulTaskGetRunTimeCounter_Priv:
        jr      _MPU_ulTaskGetRunTimeCounterImpl

MPU_ulTaskGetRunTimeCounter_Unpriv:
        syscall SYSTEM_CALL_ulTaskGetRunTimeCounter

        jmp     [lp]
#endif /* if ( configGENERATE_RUN_TIME_STATS == 1 ) */

/*-----------------------------------------------------------*/

#if (configGENERATE_RUN_TIME_STATS == 1)
        EXTERN  _MPU_ulTaskGetRunTimePercentImpl
        PUBLIC  _MPU_ulTaskGetRunTimePercent
/* Route ulTaskGetRunTimePercent through MPU Wrapper V2. */
_MPU_ulTaskGetRunTimePercent:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_ulTaskGetRunTimePercent_Unpriv

MPU_ulTaskGetRunTimePercent_Priv:
        jr      _MPU_ulTaskGetRunTimePercentImpl

MPU_ulTaskGetRunTimePercent_Unpriv:
        syscall SYSTEM_CALL_ulTaskGetRunTimePercent

        jmp     [lp]
#endif /* if ( configGENERATE_RUN_TIME_STATS == 1 ) */

/*-----------------------------------------------------------*/

#if ((configGENERATE_RUN_TIME_STATS == 1) && (INCLUDE_xTaskGetIdleTaskHandle == 1))
        EXTERN  _MPU_ulTaskGetIdleRunTimePercentImpl
        PUBLIC  _MPU_ulTaskGetIdleRunTimePercent
/* Route ulTaskGetIdleRunTimePercent through MPU Wrapper V2. */
_MPU_ulTaskGetIdleRunTimePercent:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_ulTaskGetIdleRunTimePercent_Unpriv

MPU_ulTaskGetIdleRunTimePercent_Priv:
        jr      _MPU_ulTaskGetIdleRunTimePercentImpl

MPU_ulTaskGetIdleRunTimePercent_Unpriv:
        syscall SYSTEM_CALL_ulTaskGetIdleRunTimePercent

        jmp     [lp]
#endif /* if ( ( configGENERATE_RUN_TIME_STATS == 1 ) && ( INCLUDE_xTaskGetIdleTaskHandle == 1 ) ) */

/*-----------------------------------------------------------*/

#if ((configGENERATE_RUN_TIME_STATS == 1) && (INCLUDE_xTaskGetIdleTaskHandle == 1))
        EXTERN  _MPU_ulTaskGetIdleRunTimeCounterImpl
        PUBLIC  _MPU_ulTaskGetIdleRunTimeCounter
/* Route ulTaskGetIdleRunTimeCounter through MPU Wrapper V2. */
_MPU_ulTaskGetIdleRunTimeCounter:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_ulTaskGetIdleRunTimeCounter_Unpriv

MPU_ulTaskGetIdleRunTimeCounter_Priv:
        jr      _MPU_ulTaskGetIdleRunTimeCounterImpl

MPU_ulTaskGetIdleRunTimeCounter_Unpriv:
        syscall SYSTEM_CALL_ulTaskGetIdleRunTimeCounter

        jmp     [lp]
#endif /* if ( ( configGENERATE_RUN_TIME_STATS == 1 ) && ( INCLUDE_xTaskGetIdleTaskHandle == 1 ) ) */

/*-----------------------------------------------------------*/

#if (configUSE_APPLICATION_TASK_TAG == 1)
        EXTERN  _MPU_vTaskSetApplicationTaskTagImpl
        PUBLIC  _MPU_vTaskSetApplicationTaskTag
/* Route vTaskSetApplicationTaskTag through MPU Wrapper V2. */
_MPU_vTaskSetApplicationTaskTag:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTaskSetApplicationTaskTag_Unpriv

MPU_vTaskSetApplicationTaskTag_Priv:
        jr      _MPU_vTaskSetApplicationTaskTagImpl

MPU_vTaskSetApplicationTaskTag_Unpriv:
        syscall SYSTEM_CALL_vTaskSetApplicationTaskTag

        jmp     [lp]
#endif /* if ( configUSE_APPLICATION_TASK_TAG == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_APPLICATION_TASK_TAG == 1)
        EXTERN  _MPU_xTaskGetApplicationTaskTagImpl
        PUBLIC  _MPU_xTaskGetApplicationTaskTag
/* Route xTaskGetApplicationTaskTag through MPU Wrapper V2. */
_MPU_xTaskGetApplicationTaskTag:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskGetApplicationTaskTag_Unpriv

MPU_xTaskGetApplicationTaskTag_Priv:
        jr      _MPU_xTaskGetApplicationTaskTagImpl

MPU_xTaskGetApplicationTaskTag_Unpriv:
        syscall SYSTEM_CALL_xTaskGetApplicationTaskTag

        jmp     [lp]
#endif /* if ( configUSE_APPLICATION_TASK_TAG == 1 ) */

/*-----------------------------------------------------------*/

#if (configNUM_THREAD_LOCAL_STORAGE_POINTERS != 0)
        EXTERN  _MPU_vTaskSetThreadLocalStoragePointerImpl
        PUBLIC  _MPU_vTaskSetThreadLocalStoragePointer
/* Route vTaskSetThreadLocalStoragePointer through MPU Wrapper V2. */
_MPU_vTaskSetThreadLocalStoragePointer:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTaskSetThreadLocalStoragePointer_Unpriv

MPU_vTaskSetThreadLocalStoragePointer_Priv:
        jr      _MPU_vTaskSetThreadLocalStoragePointerImpl

MPU_vTaskSetThreadLocalStoragePointer_Unpriv:
        syscall SYSTEM_CALL_vTaskSetThreadLocalStoragePointer

        jmp     [lp]
#endif /* if ( configNUM_THREAD_LOCAL_STORAGE_POINTERS != 0 ) */

/*-----------------------------------------------------------*/

#if (configNUM_THREAD_LOCAL_STORAGE_POINTERS != 0)
        EXTERN  _MPU_pvTaskGetThreadLocalStoragePointerImpl
        PUBLIC  _MPU_pvTaskGetThreadLocalStoragePointer
/* Route pvTaskGetThreadLocalStoragePointer through MPU Wrapper V2. */
_MPU_pvTaskGetThreadLocalStoragePointer:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_pvTaskGetThreadLocalStoragePointer_Unpriv

MPU_pvTaskGetThreadLocalStoragePointer_Priv:
        jr      _MPU_pvTaskGetThreadLocalStoragePointerImpl

MPU_pvTaskGetThreadLocalStoragePointer_Unpriv:
        syscall SYSTEM_CALL_pvTaskGetThreadLocalStoragePointer

        jmp     [lp]
#endif /* if ( configNUM_THREAD_LOCAL_STORAGE_POINTERS != 0 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TRACE_FACILITY == 1)
        EXTERN  _MPU_uxTaskGetSystemStateImpl
        PUBLIC  _MPU_uxTaskGetSystemState
/* Route uxTaskGetSystemState through MPU Wrapper V2. */
_MPU_uxTaskGetSystemState:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxTaskGetSystemState_Unpriv

MPU_uxTaskGetSystemState_Priv:
        jr      _MPU_uxTaskGetSystemStateImpl

MPU_uxTaskGetSystemState_Unpriv:
        syscall SYSTEM_CALL_uxTaskGetSystemState

        jmp     [lp]
#endif /* if ( configUSE_TRACE_FACILITY == 1 ) */

/*-----------------------------------------------------------*/

#if (INCLUDE_uxTaskGetStackHighWaterMark == 1)
        EXTERN  _MPU_uxTaskGetStackHighWaterMarkImpl
        PUBLIC  _MPU_uxTaskGetStackHighWaterMark
/* Route uxTaskGetStackHighWaterMark through MPU Wrapper V2. */
_MPU_uxTaskGetStackHighWaterMark:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxTaskGetStackHighWaterMark_Unpriv

MPU_uxTaskGetStackHighWaterMark_Priv:
        jr      _MPU_uxTaskGetStackHighWaterMarkImpl

MPU_uxTaskGetStackHighWaterMark_Unpriv:
        syscall SYSTEM_CALL_uxTaskGetStackHighWaterMark

        jmp     [lp]
#endif /* if ( INCLUDE_uxTaskGetStackHighWaterMark == 1 ) */

/*-----------------------------------------------------------*/

#if (INCLUDE_uxTaskGetStackHighWaterMark2 == 1)
        EXTERN  _MPU_uxTaskGetStackHighWaterMark2Impl
        PUBLIC  _MPU_uxTaskGetStackHighWaterMark2
/* Route uxTaskGetStackHighWaterMark2 through MPU Wrapper V2. */
_MPU_uxTaskGetStackHighWaterMark2:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxTaskGetStackHighWaterMark2_Unpriv

MPU_uxTaskGetStackHighWaterMark2_Priv:
        jr      _MPU_uxTaskGetStackHighWaterMark2Impl

MPU_uxTaskGetStackHighWaterMark2_Unpriv:
        syscall SYSTEM_CALL_uxTaskGetStackHighWaterMark2

        jmp     [lp]
#endif /* if ( INCLUDE_uxTaskGetStackHighWaterMark2 == 1 ) */

/*-----------------------------------------------------------*/

#if ((INCLUDE_xTaskGetCurrentTaskHandle == 1) || (configUSE_MUTEXES == 1))
        EXTERN  _MPU_xTaskGetCurrentTaskHandleImpl
        PUBLIC  _MPU_xTaskGetCurrentTaskHandle
/* Route xTaskGetCurrentTaskHandle through MPU Wrapper V2. */
_MPU_xTaskGetCurrentTaskHandle:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskGetCurrentTaskHandle_Unpriv

MPU_xTaskGetCurrentTaskHandle_Priv:
        jr      _MPU_xTaskGetCurrentTaskHandleImpl

MPU_xTaskGetCurrentTaskHandle_Unpriv:
        syscall SYSTEM_CALL_xTaskGetCurrentTaskHandle

        jmp     [lp]
#endif /* if ( ( INCLUDE_xTaskGetCurrentTaskHandle == 1 ) || ( configUSE_MUTEXES == 1 ) ) */

/*-----------------------------------------------------------*/

#if (INCLUDE_xTaskGetSchedulerState == 1)
        EXTERN  _MPU_xTaskGetSchedulerStateImpl
        PUBLIC  _MPU_xTaskGetSchedulerState
/* Route xTaskGetSchedulerState through MPU Wrapper V2. */
_MPU_xTaskGetSchedulerState:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskGetSchedulerState_Unpriv

MPU_xTaskGetSchedulerState_Priv:
        jr      _MPU_xTaskGetSchedulerStateImpl

MPU_xTaskGetSchedulerState_Unpriv:
        syscall SYSTEM_CALL_xTaskGetSchedulerState

        jmp     [lp]
#endif /* if ( INCLUDE_xTaskGetSchedulerState == 1 ) */

/*-----------------------------------------------------------*/

        EXTERN  _MPU_vTaskSetTimeOutStateImpl
        PUBLIC  _MPU_vTaskSetTimeOutState
/* Route vTaskSetTimeOutState through MPU Wrapper V2. */
_MPU_vTaskSetTimeOutState:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTaskSetTimeOutState_Unpriv

MPU_vTaskSetTimeOutState_Priv:
        jr      _MPU_vTaskSetTimeOutStateImpl

MPU_vTaskSetTimeOutState_Unpriv:
        syscall SYSTEM_CALL_vTaskSetTimeOutState

        jmp     [lp]

/*-----------------------------------------------------------*/

        EXTERN  _MPU_xTaskCheckForTimeOutImpl
        PUBLIC  _MPU_xTaskCheckForTimeOut
/* Route xTaskCheckForTimeOut through MPU Wrapper V2. */
_MPU_xTaskCheckForTimeOut:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskCheckForTimeOut_Unpriv

MPU_xTaskCheckForTimeOut_Priv:
        jr      _MPU_xTaskCheckForTimeOutImpl

MPU_xTaskCheckForTimeOut_Unpriv:
        syscall SYSTEM_CALL_xTaskCheckForTimeOut

        jmp     [lp]

/*-----------------------------------------------------------*/

#if (configUSE_TASK_NOTIFICATIONS == 1)
        EXTERN  _MPU_xTaskGenericNotifyImpl
        PUBLIC  _MPU_xTaskGenericNotifyEntry
/* Route xTaskGenericNotifyEntry through MPU Wrapper V2. */
_MPU_xTaskGenericNotifyEntry:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskGenericNotifyEntry_Unpriv

MPU_xTaskGenericNotifyEntry_Priv:
        jr      _MPU_xTaskGenericNotifyImpl

MPU_xTaskGenericNotifyEntry_Unpriv:
        syscall SYSTEM_CALL_xTaskGenericNotify

        jmp     [lp]
#endif /* if ( configUSE_TASK_NOTIFICATIONS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TASK_NOTIFICATIONS == 1)
        EXTERN  _MPU_xTaskGenericNotifyWaitImpl
        PUBLIC  _MPU_xTaskGenericNotifyWaitEntry
/* Route xTaskGenericNotifyWaitEntry through MPU Wrapper V2. */
_MPU_xTaskGenericNotifyWaitEntry:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskGenericNotifyWaitEntry_Unpriv

MPU_xTaskGenericNotifyWaitEntry_Priv:
        jr      _MPU_xTaskGenericNotifyWaitImpl

MPU_xTaskGenericNotifyWaitEntry_Unpriv:
        syscall SYSTEM_CALL_xTaskGenericNotifyWait

        jmp     [lp]
#endif /* if ( configUSE_TASK_NOTIFICATIONS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TASK_NOTIFICATIONS == 1)
        EXTERN  _MPU_ulTaskGenericNotifyTakeImpl
        PUBLIC  _MPU_ulTaskGenericNotifyTake
/* Route ulTaskGenericNotifyTake through MPU Wrapper V2. */
_MPU_ulTaskGenericNotifyTake:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_ulTaskGenericNotifyTake_Unpriv

MPU_ulTaskGenericNotifyTake_Priv:
        jr      _MPU_ulTaskGenericNotifyTakeImpl

MPU_ulTaskGenericNotifyTake_Unpriv:
        syscall SYSTEM_CALL_ulTaskGenericNotifyTake

        jmp     [lp]
#endif /* if ( configUSE_TASK_NOTIFICATIONS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TASK_NOTIFICATIONS == 1)
        EXTERN  _MPU_xTaskGenericNotifyStateClearImpl
        PUBLIC  _MPU_xTaskGenericNotifyStateClear
/* Route xTaskGenericNotifyStateClear through MPU Wrapper V2. */
_MPU_xTaskGenericNotifyStateClear:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskGenericNotifyStateClear_Unpriv

MPU_xTaskGenericNotifyStateClear_Priv:
        jr      _MPU_xTaskGenericNotifyStateClearImpl

MPU_xTaskGenericNotifyStateClear_Unpriv:
        syscall SYSTEM_CALL_xTaskGenericNotifyStateClear

        jmp     [lp]
#endif /* if ( configUSE_TASK_NOTIFICATIONS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TASK_NOTIFICATIONS == 1)
        EXTERN  _MPU_ulTaskGenericNotifyValueClearImpl
        PUBLIC  _MPU_ulTaskGenericNotifyValueClear
/* Route ulTaskGenericNotifyValueClear through MPU Wrapper V2. */
_MPU_ulTaskGenericNotifyValueClear:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_ulTaskGenericNotifyValueClear_Unpriv

MPU_ulTaskGenericNotifyValueClear_Priv:
        jr      _MPU_ulTaskGenericNotifyValueClearImpl

MPU_ulTaskGenericNotifyValueClear_Unpriv:
        syscall SYSTEM_CALL_ulTaskGenericNotifyValueClear

        jmp     [lp]
#endif /* if ( configUSE_TASK_NOTIFICATIONS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_QUEUE_SETS == 0)
        EXTERN  _MPU_xQueueGenericSendImpl
        PUBLIC  _MPU_xQueueGenericSend
/* Route xQueueGenericSend through MPU Wrapper V2. */
_MPU_xQueueGenericSend:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueueGenericSend_Unpriv

MPU_xQueueGenericSend_Priv:
        jr      _MPU_xQueueGenericSendImpl

MPU_xQueueGenericSend_Unpriv:
        syscall SYSTEM_CALL_xQueueGenericSend

        jmp     [lp]
#endif /* if ( configUSE_QUEUE_SETS == 0 ) */

/*-----------------------------------------------------------*/

        EXTERN  _MPU_uxQueueMessagesWaitingImpl
        PUBLIC  _MPU_uxQueueMessagesWaiting
/* Route uxQueueMessagesWaiting through MPU Wrapper V2. */
_MPU_uxQueueMessagesWaiting:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxQueueMessagesWaiting_Unpriv

MPU_uxQueueMessagesWaiting_Priv:
        jr      _MPU_uxQueueMessagesWaitingImpl

MPU_uxQueueMessagesWaiting_Unpriv:
        syscall SYSTEM_CALL_uxQueueMessagesWaiting

        jmp     [lp]

/*-----------------------------------------------------------*/

        EXTERN  _MPU_uxQueueSpacesAvailableImpl
        PUBLIC  _MPU_uxQueueSpacesAvailable
/* Route uxQueueSpacesAvailable through MPU Wrapper V2. */
_MPU_uxQueueSpacesAvailable:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxQueueSpacesAvailable_Unpriv

MPU_uxQueueSpacesAvailable_Priv:
        jr      _MPU_uxQueueSpacesAvailableImpl

MPU_uxQueueSpacesAvailable_Unpriv:
        syscall SYSTEM_CALL_uxQueueSpacesAvailable

        jmp     [lp]

/*-----------------------------------------------------------*/

        EXTERN  _MPU_xQueueReceiveImpl
        PUBLIC  _MPU_xQueueReceive
/* Route xQueueReceive through MPU Wrapper V2. */
_MPU_xQueueReceive:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueueReceive_Unpriv

MPU_xQueueReceive_Priv:
        jr      _MPU_xQueueReceiveImpl

MPU_xQueueReceive_Unpriv:
        syscall SYSTEM_CALL_xQueueReceive

        jmp     [lp]

/*-----------------------------------------------------------*/

        EXTERN  _MPU_xQueuePeekImpl
        PUBLIC  _MPU_xQueuePeek
/* Route xQueuePeek through MPU Wrapper V2. */
_MPU_xQueuePeek:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueuePeek_Unpriv

MPU_xQueuePeek_Priv:
        jr      _MPU_xQueuePeekImpl

MPU_xQueuePeek_Unpriv:
        syscall SYSTEM_CALL_xQueuePeek

        jmp     [lp]

/*-----------------------------------------------------------*/

        EXTERN  _MPU_xQueueSemaphoreTakeImpl
        PUBLIC  _MPU_xQueueSemaphoreTake
/* Route xQueueSemaphoreTake through MPU Wrapper V2. */
_MPU_xQueueSemaphoreTake:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueueSemaphoreTake_Unpriv

MPU_xQueueSemaphoreTake_Priv:
        jr      _MPU_xQueueSemaphoreTakeImpl

MPU_xQueueSemaphoreTake_Unpriv:
        syscall SYSTEM_CALL_xQueueSemaphoreTake

        jmp     [lp]

/*-----------------------------------------------------------*/

#if ((configUSE_MUTEXES == 1) && (INCLUDE_xSemaphoreGetMutexHolder == 1))
        EXTERN  _MPU_xQueueGetMutexHolderImpl
        PUBLIC  _MPU_xQueueGetMutexHolder
/* Route xQueueGetMutexHolder through MPU Wrapper V2. */
_MPU_xQueueGetMutexHolder:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueueGetMutexHolder_Unpriv

MPU_xQueueGetMutexHolder_Priv:
        jr      _MPU_xQueueGetMutexHolderImpl

MPU_xQueueGetMutexHolder_Unpriv:
        syscall SYSTEM_CALL_xQueueGetMutexHolder

        jmp     [lp]
#endif /* if ( ( configUSE_MUTEXES == 1 ) && ( INCLUDE_xSemaphoreGetMutexHolder == 1 ) ) */

/*-----------------------------------------------------------*/

#if (configUSE_RECURSIVE_MUTEXES == 1)
        EXTERN  _MPU_xQueueTakeMutexRecursiveImpl
        PUBLIC  _MPU_xQueueTakeMutexRecursive
/* Route xQueueTakeMutexRecursive through MPU Wrapper V2. */
_MPU_xQueueTakeMutexRecursive:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueueTakeMutexRecursive_Unpriv

MPU_xQueueTakeMutexRecursive_Priv:
        jr      _MPU_xQueueTakeMutexRecursiveImpl

MPU_xQueueTakeMutexRecursive_Unpriv:
        syscall SYSTEM_CALL_xQueueTakeMutexRecursive

        jmp     [lp]
#endif /* if ( configUSE_RECURSIVE_MUTEXES == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_RECURSIVE_MUTEXES == 1)
        EXTERN  _MPU_xQueueGiveMutexRecursiveImpl
        PUBLIC  _MPU_xQueueGiveMutexRecursive
/* Route xQueueGiveMutexRecursive through MPU Wrapper V2. */
_MPU_xQueueGiveMutexRecursive:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueueGiveMutexRecursive_Unpriv

MPU_xQueueGiveMutexRecursive_Priv:
        jr      _MPU_xQueueGiveMutexRecursiveImpl

MPU_xQueueGiveMutexRecursive_Unpriv:
        syscall SYSTEM_CALL_xQueueGiveMutexRecursive

        jmp     [lp]
#endif /* if ( configUSE_RECURSIVE_MUTEXES == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_QUEUE_SETS == 1)
        EXTERN  _MPU_xQueueSelectFromSetImpl
        PUBLIC  _MPU_xQueueSelectFromSet
/* Route xQueueSelectFromSet through MPU Wrapper V2. */
_MPU_xQueueSelectFromSet:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueueSelectFromSet_Unpriv

MPU_xQueueSelectFromSet_Priv:
        jr      _MPU_xQueueSelectFromSetImpl

MPU_xQueueSelectFromSet_Unpriv:
        syscall SYSTEM_CALL_xQueueSelectFromSet

        jmp     [lp]
#endif /* if ( configUSE_QUEUE_SETS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_QUEUE_SETS == 1)
        EXTERN  _MPU_xQueueAddToSetImpl
        PUBLIC  _MPU_xQueueAddToSet
/* Route xQueueAddToSet through MPU Wrapper V2. */
_MPU_xQueueAddToSet:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueueAddToSet_Unpriv

MPU_xQueueAddToSet_Priv:
        jr      _MPU_xQueueAddToSetImpl

MPU_xQueueAddToSet_Unpriv:
        syscall SYSTEM_CALL_xQueueAddToSet

        jmp     [lp]
#endif /* if ( configUSE_QUEUE_SETS == 1 ) */

/*-----------------------------------------------------------*/

#if (configQUEUE_REGISTRY_SIZE > 0)
        EXTERN  _MPU_vQueueAddToRegistryImpl
        PUBLIC  _MPU_vQueueAddToRegistry
/* Route vQueueAddToRegistry through MPU Wrapper V2. */
_MPU_vQueueAddToRegistry:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vQueueAddToRegistry_Unpriv

MPU_vQueueAddToRegistry_Priv:
        jr      _MPU_vQueueAddToRegistryImpl

MPU_vQueueAddToRegistry_Unpriv:
        syscall SYSTEM_CALL_vQueueAddToRegistry

        jmp     [lp]
#endif /* if ( configQUEUE_REGISTRY_SIZE > 0 ) */

/*-----------------------------------------------------------*/

#if (configQUEUE_REGISTRY_SIZE > 0)
        EXTERN  _MPU_vQueueUnregisterQueueImpl
        PUBLIC  _MPU_vQueueUnregisterQueue
/* Route vQueueUnregisterQueue through MPU Wrapper V2. */
_MPU_vQueueUnregisterQueue:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vQueueUnregisterQueue_Unpriv

MPU_vQueueUnregisterQueue_Priv:
        jr      _MPU_vQueueUnregisterQueueImpl

MPU_vQueueUnregisterQueue_Unpriv:
        syscall SYSTEM_CALL_vQueueUnregisterQueue

        jmp     [lp]
#endif /* if ( configQUEUE_REGISTRY_SIZE > 0 ) */

/*-----------------------------------------------------------*/

#if (configQUEUE_REGISTRY_SIZE > 0)
        EXTERN  _MPU_pcQueueGetNameImpl
        PUBLIC  _MPU_pcQueueGetName
/* Route pcQueueGetName through MPU Wrapper V2. */
_MPU_pcQueueGetName:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_pcQueueGetName_Unpriv

MPU_pcQueueGetName_Priv:
        jr      _MPU_pcQueueGetNameImpl

MPU_pcQueueGetName_Unpriv:
        syscall SYSTEM_CALL_pcQueueGetName

        jmp     [lp]
#endif /* if ( configQUEUE_REGISTRY_SIZE > 0 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TIMERS == 1)
        EXTERN  _MPU_pvTimerGetTimerIDImpl
        PUBLIC  _MPU_pvTimerGetTimerID
/* Route pvTimerGetTimerID through MPU Wrapper V2. */
_MPU_pvTimerGetTimerID:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_pvTimerGetTimerID_Unpriv

MPU_pvTimerGetTimerID_Priv:
        jr      _MPU_pvTimerGetTimerIDImpl

MPU_pvTimerGetTimerID_Unpriv:
        syscall SYSTEM_CALL_pvTimerGetTimerID

        jmp     [lp]
#endif /* if ( configUSE_TIMERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TIMERS == 1)
        EXTERN  _MPU_vTimerSetTimerIDImpl
        PUBLIC  _MPU_vTimerSetTimerID
/* Route vTimerSetTimerID through MPU Wrapper V2. */
_MPU_vTimerSetTimerID:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTimerSetTimerID_Unpriv

MPU_vTimerSetTimerID_Priv:
        jr      _MPU_vTimerSetTimerIDImpl

MPU_vTimerSetTimerID_Unpriv:
        syscall SYSTEM_CALL_vTimerSetTimerID

        jmp     [lp]
#endif /* if ( configUSE_TIMERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TIMERS == 1)
        EXTERN  _MPU_xTimerIsTimerActiveImpl
        PUBLIC  _MPU_xTimerIsTimerActive
/* Route xTimerIsTimerActive through MPU Wrapper V2. */
_MPU_xTimerIsTimerActive:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTimerIsTimerActive_Unpriv

MPU_xTimerIsTimerActive_Priv:
        jr      _MPU_xTimerIsTimerActiveImpl

MPU_xTimerIsTimerActive_Unpriv:
        syscall SYSTEM_CALL_xTimerIsTimerActive

        jmp     [lp]
#endif /* if ( configUSE_TIMERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TIMERS == 1)
        EXTERN  _MPU_xTimerGetTimerDaemonTaskHandleImpl
        PUBLIC  _MPU_xTimerGetTimerDaemonTaskHandle
/* Route xTimerGetTimerDaemonTaskHandle through MPU Wrapper V2. */
_MPU_xTimerGetTimerDaemonTaskHandle:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTimerGetTimerDaemonTaskHandle_Unpriv

MPU_xTimerGetTimerDaemonTaskHandle_Priv:
        jr      _MPU_xTimerGetTimerDaemonTaskHandleImpl

MPU_xTimerGetTimerDaemonTaskHandle_Unpriv:
        syscall SYSTEM_CALL_xTimerGetTimerDaemonTaskHandle

        jmp     [lp]
#endif /* if ( configUSE_TIMERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TIMERS == 1)
        EXTERN  _MPU_xTimerGenericCommandFromTaskImpl
        PUBLIC  _MPU_xTimerGenericCommandFromTaskEntry
/* Route xTimerGenericCommandFromTaskEntry through MPU Wrapper V2. */
_MPU_xTimerGenericCommandFromTaskEntry:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTimerGenericCommandFromTaskEntry_Unpriv

MPU_xTimerGenericCommandFromTaskEntry_Priv:
        jr      _MPU_xTimerGenericCommandFromTaskImpl

MPU_xTimerGenericCommandFromTaskEntry_Unpriv:
        syscall SYSTEM_CALL_xTimerGenericCommandFromTask

        jmp     [lp]
#endif /* if ( configUSE_TIMERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TIMERS == 1)
        EXTERN  _MPU_pcTimerGetNameImpl
        PUBLIC  _MPU_pcTimerGetName
/* Route pcTimerGetName through MPU Wrapper V2. */
_MPU_pcTimerGetName:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_pcTimerGetName_Unpriv

MPU_pcTimerGetName_Priv:
        jr      _MPU_pcTimerGetNameImpl

MPU_pcTimerGetName_Unpriv:
        syscall SYSTEM_CALL_pcTimerGetName

        jmp     [lp]
#endif /* if ( configUSE_TIMERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TIMERS == 1)
        EXTERN  _MPU_vTimerSetReloadModeImpl
        PUBLIC  _MPU_vTimerSetReloadMode
/* Route vTimerSetReloadMode through MPU Wrapper V2. */
_MPU_vTimerSetReloadMode:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTimerSetReloadMode_Unpriv

MPU_vTimerSetReloadMode_Priv:
        jr      _MPU_vTimerSetReloadModeImpl

MPU_vTimerSetReloadMode_Unpriv:
        syscall SYSTEM_CALL_vTimerSetReloadMode

        jmp     [lp]
#endif /* if ( configUSE_TIMERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TIMERS == 1)
        EXTERN  _MPU_xTimerGetReloadModeImpl
        PUBLIC  _MPU_xTimerGetReloadMode
/* Route xTimerGetReloadMode through MPU Wrapper V2. */
_MPU_xTimerGetReloadMode:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTimerGetReloadMode_Unpriv

MPU_xTimerGetReloadMode_Priv:
        jr      _MPU_xTimerGetReloadModeImpl

MPU_xTimerGetReloadMode_Unpriv:
        syscall SYSTEM_CALL_xTimerGetReloadMode

        jmp     [lp]
#endif /* if ( configUSE_TIMERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TIMERS == 1)
        EXTERN  _MPU_uxTimerGetReloadModeImpl
        PUBLIC  _MPU_uxTimerGetReloadMode
/* Route uxTimerGetReloadMode through MPU Wrapper V2. */
_MPU_uxTimerGetReloadMode:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxTimerGetReloadMode_Unpriv

MPU_uxTimerGetReloadMode_Priv:
        jr      _MPU_uxTimerGetReloadModeImpl

MPU_uxTimerGetReloadMode_Unpriv:
        syscall SYSTEM_CALL_uxTimerGetReloadMode

        jmp     [lp]
#endif /* if ( configUSE_TIMERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TIMERS == 1)
        EXTERN  _MPU_xTimerGetPeriodImpl
        PUBLIC  _MPU_xTimerGetPeriod
/* Route xTimerGetPeriod through MPU Wrapper V2. */
_MPU_xTimerGetPeriod:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTimerGetPeriod_Unpriv

MPU_xTimerGetPeriod_Priv:
        jr      _MPU_xTimerGetPeriodImpl

MPU_xTimerGetPeriod_Unpriv:
        syscall SYSTEM_CALL_xTimerGetPeriod

        jmp     [lp]
#endif /* if ( configUSE_TIMERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TIMERS == 1)
        EXTERN  _MPU_xTimerGetExpiryTimeImpl
        PUBLIC  _MPU_xTimerGetExpiryTime
/* Route xTimerGetExpiryTime through MPU Wrapper V2. */
_MPU_xTimerGetExpiryTime:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTimerGetExpiryTime_Unpriv

MPU_xTimerGetExpiryTime_Priv:
        jr      _MPU_xTimerGetExpiryTimeImpl

MPU_xTimerGetExpiryTime_Unpriv:
        syscall SYSTEM_CALL_xTimerGetExpiryTime

        jmp     [lp]
#endif /* if ( configUSE_TIMERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_EVENT_GROUPS == 1)
        EXTERN  _MPU_xEventGroupWaitBitsImpl
        PUBLIC  _MPU_xEventGroupWaitBitsEntry
/* Route xEventGroupWaitBitsEntry through MPU Wrapper V2. */
_MPU_xEventGroupWaitBitsEntry:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xEventGroupWaitBitsEntry_Unpriv

MPU_xEventGroupWaitBitsEntry_Priv:
        jr      _MPU_xEventGroupWaitBitsImpl

MPU_xEventGroupWaitBitsEntry_Unpriv:
        syscall SYSTEM_CALL_xEventGroupWaitBits

        jmp     [lp]
#endif /* if ( configUSE_EVENT_GROUPS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_EVENT_GROUPS == 1)
        EXTERN  _MPU_xEventGroupClearBitsImpl
        PUBLIC  _MPU_xEventGroupClearBits
/* Route xEventGroupClearBits through MPU Wrapper V2. */
_MPU_xEventGroupClearBits:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xEventGroupClearBits_Unpriv

MPU_xEventGroupClearBits_Priv:
        jr      _MPU_xEventGroupClearBitsImpl

MPU_xEventGroupClearBits_Unpriv:
        syscall SYSTEM_CALL_xEventGroupClearBits

        jmp     [lp]
#endif /* if ( configUSE_EVENT_GROUPS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_EVENT_GROUPS == 1)
        EXTERN  _MPU_xEventGroupSetBitsImpl
        PUBLIC  _MPU_xEventGroupSetBits
/* Route xEventGroupSetBits through MPU Wrapper V2. */
_MPU_xEventGroupSetBits:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xEventGroupSetBits_Unpriv

MPU_xEventGroupSetBits_Priv:
        jr      _MPU_xEventGroupSetBitsImpl

MPU_xEventGroupSetBits_Unpriv:
        syscall SYSTEM_CALL_xEventGroupSetBits

        jmp     [lp]
#endif /* if ( configUSE_EVENT_GROUPS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_EVENT_GROUPS == 1)
        EXTERN  _MPU_xEventGroupSyncImpl
        PUBLIC  _MPU_xEventGroupSync
/* Route xEventGroupSync through MPU Wrapper V2. */
_MPU_xEventGroupSync:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xEventGroupSync_Unpriv

MPU_xEventGroupSync_Priv:
        jr      _MPU_xEventGroupSyncImpl

MPU_xEventGroupSync_Unpriv:
        syscall SYSTEM_CALL_xEventGroupSync

        jmp     [lp]
#endif /* if ( configUSE_EVENT_GROUPS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TRACE_FACILITY == 1)
        EXTERN  _MPU_uxEventGroupGetNumberImpl
        PUBLIC  _MPU_uxEventGroupGetNumber
/* Route uxEventGroupGetNumber through MPU Wrapper V2. */
_MPU_uxEventGroupGetNumber:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxEventGroupGetNumber_Unpriv

MPU_uxEventGroupGetNumber_Priv:
        jr      _MPU_uxEventGroupGetNumberImpl

MPU_uxEventGroupGetNumber_Unpriv:
        syscall SYSTEM_CALL_uxEventGroupGetNumber

        jmp     [lp]
#endif /* if ( configUSE_TRACE_FACILITY == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_TRACE_FACILITY == 1)
        EXTERN  _MPU_vEventGroupSetNumberImpl
        PUBLIC  _MPU_vEventGroupSetNumber
/* Route vEventGroupSetNumber through MPU Wrapper V2. */
_MPU_vEventGroupSetNumber:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vEventGroupSetNumber_Unpriv

MPU_vEventGroupSetNumber_Priv:
        jr      _MPU_vEventGroupSetNumberImpl

MPU_vEventGroupSetNumber_Unpriv:
        syscall SYSTEM_CALL_vEventGroupSetNumber

        jmp     [lp]
#endif /* if ( configUSE_TRACE_FACILITY == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_STREAM_BUFFERS == 1)
        EXTERN  _MPU_xStreamBufferSendImpl
        PUBLIC  _MPU_xStreamBufferSend
/* Route xStreamBufferSend through MPU Wrapper V2. */
_MPU_xStreamBufferSend:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xStreamBufferSend_Unpriv

MPU_xStreamBufferSend_Priv:
        jr      _MPU_xStreamBufferSendImpl

MPU_xStreamBufferSend_Unpriv:
        syscall SYSTEM_CALL_xStreamBufferSend

        jmp     [lp]
#endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_STREAM_BUFFERS == 1)
        EXTERN  _MPU_xStreamBufferReceiveImpl
        PUBLIC  _MPU_xStreamBufferReceive
/* Route xStreamBufferReceive through MPU Wrapper V2. */
_MPU_xStreamBufferReceive:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xStreamBufferReceive_Unpriv

MPU_xStreamBufferReceive_Priv:
        jr      _MPU_xStreamBufferReceiveImpl

MPU_xStreamBufferReceive_Unpriv:
        syscall SYSTEM_CALL_xStreamBufferReceive

        jmp     [lp]
#endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_STREAM_BUFFERS == 1)
        EXTERN  _MPU_xStreamBufferIsFullImpl
        PUBLIC  _MPU_xStreamBufferIsFull
/* Route xStreamBufferIsFull through MPU Wrapper V2. */
_MPU_xStreamBufferIsFull:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xStreamBufferIsFull_Unpriv

MPU_xStreamBufferIsFull_Priv:
        jr      _MPU_xStreamBufferIsFullImpl

MPU_xStreamBufferIsFull_Unpriv:
        syscall SYSTEM_CALL_xStreamBufferIsFull

        jmp     [lp]
#endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_STREAM_BUFFERS == 1)
        EXTERN  _MPU_xStreamBufferIsEmptyImpl
        PUBLIC  _MPU_xStreamBufferIsEmpty
/* Route xStreamBufferIsEmpty through MPU Wrapper V2. */
_MPU_xStreamBufferIsEmpty:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xStreamBufferIsEmpty_Unpriv

MPU_xStreamBufferIsEmpty_Priv:
        jr      _MPU_xStreamBufferIsEmptyImpl

MPU_xStreamBufferIsEmpty_Unpriv:
        syscall SYSTEM_CALL_xStreamBufferIsEmpty

        jmp     [lp]
#endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_STREAM_BUFFERS == 1)
        EXTERN  _MPU_xStreamBufferSpacesAvailableImpl
        PUBLIC  _MPU_xStreamBufferSpacesAvailable
/* Route xStreamBufferSpacesAvailable through MPU Wrapper V2. */
_MPU_xStreamBufferSpacesAvailable:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xStreamBufferSpacesAvailable_Unpriv

MPU_xStreamBufferSpacesAvailable_Priv:
        jr      _MPU_xStreamBufferSpacesAvailableImpl

MPU_xStreamBufferSpacesAvailable_Unpriv:
        syscall SYSTEM_CALL_xStreamBufferSpacesAvailable

        jmp     [lp]
#endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_STREAM_BUFFERS == 1)
        EXTERN  _MPU_xStreamBufferBytesAvailableImpl
        PUBLIC  _MPU_xStreamBufferBytesAvailable
/* Route xStreamBufferBytesAvailable through MPU Wrapper V2. */
_MPU_xStreamBufferBytesAvailable:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xStreamBufferBytesAvailable_Unpriv

MPU_xStreamBufferBytesAvailable_Priv:
        jr      _MPU_xStreamBufferBytesAvailableImpl

MPU_xStreamBufferBytesAvailable_Unpriv:
        syscall SYSTEM_CALL_xStreamBufferBytesAvailable

        jmp     [lp]
#endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_STREAM_BUFFERS == 1)
        EXTERN  _MPU_xStreamBufferSetTriggerLevelImpl
        PUBLIC  _MPU_xStreamBufferSetTriggerLevel
/* Route xStreamBufferSetTriggerLevel through MPU Wrapper V2. */
_MPU_xStreamBufferSetTriggerLevel:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xStreamBufferSetTriggerLevel_Unpriv

MPU_xStreamBufferSetTriggerLevel_Priv:
        jr      _MPU_xStreamBufferSetTriggerLevelImpl

MPU_xStreamBufferSetTriggerLevel_Unpriv:
        syscall SYSTEM_CALL_xStreamBufferSetTriggerLevel

        jmp     [lp]
#endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */

/*-----------------------------------------------------------*/

#if (configUSE_STREAM_BUFFERS == 1)
        EXTERN  _MPU_xStreamBufferNextMessageLengthBytesImpl
        PUBLIC  _MPU_xStreamBufferNextMessageLengthBytes
/* Route xStreamBufferNextMessageLengthBytes through MPU Wrapper V2. */
_MPU_xStreamBufferNextMessageLengthBytes:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xStreamBufferNextMessageLengthBytes_Unpriv

MPU_xStreamBufferNextMessageLengthBytes_Priv:
        jr      _MPU_xStreamBufferNextMessageLengthBytesImpl

MPU_xStreamBufferNextMessageLengthBytes_Unpriv:
        syscall SYSTEM_CALL_xStreamBufferNextMessageLengthBytes

        jmp     [lp]
#endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */

/*-----------------------------------------------------------*/

/* Remove the macro used only by this Wrapper V2 implementation. */
#undef portFIRST_RESERVED_SYSTEM_CALL_NUMBER

#endif /* if ( ( configENABLE_MPU == 1 ) && ( configUSE_MPU_WRAPPERS_V1 == 0 ) ) */
        END
