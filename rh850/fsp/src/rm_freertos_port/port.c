/*
 * FreeRTOS Kernel V11.3.0
 * Copyright (C) 2021 Amazon.com, Inc. or its affiliates.  All Rights Reserved.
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

/* Defining MPU_WRAPPERS_INCLUDED_FROM_API_FILE prevents task.h from redefining
 * all the API functions to use the MPU wrappers. That should only be done when
 * task.h is included from an application file. */
#define MPU_WRAPPERS_INCLUDED_FROM_API_FILE

/* Scheduler includes. */
#include "FreeRTOS.h"
#include "task.h"

#undef MPU_WRAPPERS_INCLUDED_FROM_API_FILE

/* This port uses xTaskGetCurrentTaskHandle to get TCB stack, it is required to enable this API. */
#if ((INCLUDE_xTaskGetCurrentTaskHandle != 1) && (configNUMBER_OF_CORES == 1))
 #error INCLUDE_xTaskGetCurrentTaskHandle must be set to 1 in single core.
#endif

/***********************************************************
 * Macro definitions
 ***********************************************************/

/* Hardware specific macros */
#define portPSW_REGISTER_ID          (5)
#define portFPSR_REGISTER_ID         (6)
#define portFXSR_REGISTER_ID         (6)
#define portFXSR_REGISTER_SEL        (10)

/* PSW.EBV and PSW.CUx bits are kept as current status */
#define portINITIAL_PSW_MASK         (0x00078000)
#define portCURRENT_PSW_VALUE        (portSTSR(portPSW_REGISTER_ID, portREGISTER_SEL_0))
#define portCURRENT_SR_ZERO_VALUE    ((StackType_t) 0x00000000)
#define portCURRENT_FPSR_VALUE       (portSTSR(portFPSR_REGISTER_ID, portREGISTER_SEL_0))
#define portCURRENT_FXSR_VALUE       (portSTSR(portFXSR_REGISTER_ID, portFXSR_REGISTER_SEL))

/* Mask for FPU configuration bits (FN, PEM, RM, FS) */
#define portINITIAL_FPSR_MASK        (0x00ae0000)
#define portINITIAL_FXSR_MASK        (0x00ee0000)
#define portPSW_ID_MASK              (0x00000020)

#if (configENABLE_MPU == 1)

/* PSW.UM controls the CPU privilege level: 0 = Supervisor mode, 1 = User mode. */
 #define portPSW_UM_MASK             (0x40000000UL)
#endif                                 /* configENABLE_MPU == 1 */

/* Define necessary hardware IO for OSTM timer.
 * OSTM0 is used by default for U2x devices.
 * If it conflicts with the application, the application should implement another timer. */
#define portOSTM_EIC_ADDR            BSP_FEATURE_FREERTOS_PORT_OSTM0_EIC_ADDRESS
#define portOSTMCMP_ADDR             BSP_FEATURE_FREERTOS_PORT_OSTM0_CMP_ADDRESS
#define portOSTMCTL_ADDR             BSP_FEATURE_FREERTOS_PORT_OSTM0_CTL_ADDRESS
#define portOSTMTS_ADDR              BSP_FEATURE_FREERTOS_PORT_OSTM0_TS_ADDRESS

/* Macro value of PE0. */
#define CORE_PE0                     (BaseType_t) (0)

#if (configNUMBER_OF_CORES > 1)

/* Macro value of PEn. */
 #define CORE_PE1                    (BaseType_t) (1)
 #define CORE_PE6                    (BaseType_t) (6)

/* Base address of IPIR registers (Channel 1). */
 #define portIPI1ENS_REGISTER        (*((volatile uint8_t *) 0xfffb9020UL))
 #define portIPI1FLGS_REGISTER       (*((volatile uint8_t *) 0xfffb9024UL))
 #define portIPI1FCLRS_REGISTER      (*((volatile uint8_t *) 0xfffb9028UL))
 #define portIPI1REQS_REGISTER       (*((volatile uint8_t *) 0xfffb9030UL))

/* Clear interrupt requests received from other PEn. */
 #define IPI1FCLRS_CLEAR             (0x0FU)

/* Shift bit 1 to the left by 'bit' positions, each 'bit' position corresponds to a specific PEn. */
 #define FREERTOS_BITSHIFT(bit)    (1U << (bit))

/* Calculate the bit shift value for each configured PEn. */
 #if BSP_PE0_USED
  #define IPIR_TRIGGER_PE0               FREERTOS_BITSHIFT(0)
 #else
  #define IPIR_TRIGGER_PE0               (0U)
 #endif

 #if BSP_PE1_USED
  #define IPIR_TRIGGER_PE1               FREERTOS_BITSHIFT(1)
 #else
  #define IPIR_TRIGGER_PE1               (0U)
 #endif

 #if BSP_PE2_USED
  #define IPIR_TRIGGER_PE2               FREERTOS_BITSHIFT(2)
 #else
  #define IPIR_TRIGGER_PE2               (0U)
 #endif

 #if BSP_PE3_USED
  #define IPIR_TRIGGER_PE3               FREERTOS_BITSHIFT(3)
 #else
  #define IPIR_TRIGGER_PE3               (0U)
 #endif

 #if BSP_PE4_USED
  #define IPIR_TRIGGER_PE4               FREERTOS_BITSHIFT(4)
 #else
  #define IPIR_TRIGGER_PE4               (0U)
 #endif

 #if BSP_PE5_USED
  #define IPIR_TRIGGER_PE5               FREERTOS_BITSHIFT(5)
 #else
  #define IPIR_TRIGGER_PE5               (0U)
 #endif

 #if BSP_PE6_USED
  #define IPIR_TRIGGER_PE6               FREERTOS_BITSHIFT(6)
 #else
  #define IPIR_TRIGGER_PE6               (0U)
 #endif

/* IPIR PEn notify cores in SMP use case.
 * Each IPIR_PEn_NOTIFY_CORES_IN_SMP mask lists all other cores that core PEn must trigger via IPIR. */
 #define IPIR_PE0_NOTIFY_CORES_IN_SMP    (uint8_t) (IPIR_TRIGGER_PE1   \
                                                    | IPIR_TRIGGER_PE2 \
                                                    | IPIR_TRIGGER_PE3 \
                                                    | IPIR_TRIGGER_PE4 \
                                                    | IPIR_TRIGGER_PE5 \
                                                    | IPIR_TRIGGER_PE6)

 #define IPIR_PE1_NOTIFY_CORES_IN_SMP    (uint8_t) (IPIR_TRIGGER_PE0   \
                                                    | IPIR_TRIGGER_PE2 \
                                                    | IPIR_TRIGGER_PE3 \
                                                    | IPIR_TRIGGER_PE4 \
                                                    | IPIR_TRIGGER_PE5 \
                                                    | IPIR_TRIGGER_PE6)

 #define IPIR_PE2_NOTIFY_CORES_IN_SMP    (uint8_t) (IPIR_TRIGGER_PE0   \
                                                    | IPIR_TRIGGER_PE1 \
                                                    | IPIR_TRIGGER_PE3 \
                                                    | IPIR_TRIGGER_PE4 \
                                                    | IPIR_TRIGGER_PE5 \
                                                    | IPIR_TRIGGER_PE6)

 #define IPIR_PE3_NOTIFY_CORES_IN_SMP    (uint8_t) (IPIR_TRIGGER_PE0   \
                                                    | IPIR_TRIGGER_PE1 \
                                                    | IPIR_TRIGGER_PE2 \
                                                    | IPIR_TRIGGER_PE4 \
                                                    | IPIR_TRIGGER_PE5 \
                                                    | IPIR_TRIGGER_PE6)

 #define IPIR_PE4_NOTIFY_CORES_IN_SMP    (uint8_t) (IPIR_TRIGGER_PE0   \
                                                    | IPIR_TRIGGER_PE1 \
                                                    | IPIR_TRIGGER_PE2 \
                                                    | IPIR_TRIGGER_PE3 \
                                                    | IPIR_TRIGGER_PE5 \
                                                    | IPIR_TRIGGER_PE6)

 #define IPIR_PE5_NOTIFY_CORES_IN_SMP    (uint8_t) (IPIR_TRIGGER_PE0   \
                                                    | IPIR_TRIGGER_PE1 \
                                                    | IPIR_TRIGGER_PE2 \
                                                    | IPIR_TRIGGER_PE3 \
                                                    | IPIR_TRIGGER_PE4 \
                                                    | IPIR_TRIGGER_PE6)

 #define IPIR_PE6_NOTIFY_CORES_IN_SMP    (uint8_t) (IPIR_TRIGGER_PE0   \
                                                    | IPIR_TRIGGER_PE1 \
                                                    | IPIR_TRIGGER_PE2 \
                                                    | IPIR_TRIGGER_PE3 \
                                                    | IPIR_TRIGGER_PE4 \
                                                    | IPIR_TRIGGER_PE5)

/* Base address of PEn EIC1. */
 #define portPE0_EIC1_ADDR               (0xfffc4002)
 #define portPE1_EIC1_ADDR               (0xfffc8002)
 #define portPE2_EIC1_ADDR               (0xfffcc002)
 #define portPE3_EIC1_ADDR               (0xfffd0002)
 #define portPE4_EIC1_ADDR               (0xfffd4002)
 #define portPE5_EIC1_ADDR               (0xfffd8002)
 #define portPE6_EIC1_ADDR               (0xfffdc002)

/* Set EICTn to Detection by level, EITBn to Table reference method. */
 #define PEn_EIC1_TAB_REF                (0x8000)

#endif                                 /* if ( configNUMBER_OF_CORES > 1 ) */

/* Gets the current TP (Text Pointer - r5) value. */
#if defined(__CCRH__)
static uint32_t __get_TP(void);

#elif defined(__ghs__) || defined(__ICCRH850__) || (defined(__HIGHTEC__) && defined(__clang__))
__STATIC_FORCEINLINE uint32_t __get_TP(void);

#endif

/* Macros required to set up the initial stack. */
#define portSTACK_INITIAL_VALUE_R1          ((StackType_t) 0x01010101)
#define portSTACK_INITIAL_VALUE_R2          ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x02)
#define portSTACK_INITIAL_VALUE_R3          ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x03)
#define portSTACK_INITIAL_VALUE_R4          ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x04)
#define portSTACK_INITIAL_VALUE_R5          ((StackType_t) __get_TP())
#define portSTACK_INITIAL_VALUE_R6          ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x06)
#define portSTACK_INITIAL_VALUE_R7          ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x07)
#define portSTACK_INITIAL_VALUE_R8          ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x08)
#define portSTACK_INITIAL_VALUE_R9          ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x09)
#define portSTACK_INITIAL_VALUE_R10         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x10)
#define portSTACK_INITIAL_VALUE_R11         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x11)
#define portSTACK_INITIAL_VALUE_R12         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x12)
#define portSTACK_INITIAL_VALUE_R13         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x13)
#define portSTACK_INITIAL_VALUE_R14         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x14)
#define portSTACK_INITIAL_VALUE_R15         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x15)
#define portSTACK_INITIAL_VALUE_R16         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x16)
#define portSTACK_INITIAL_VALUE_R17         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x17)
#define portSTACK_INITIAL_VALUE_R18         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x18)
#define portSTACK_INITIAL_VALUE_R19         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x19)
#define portSTACK_INITIAL_VALUE_R20         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x20)
#define portSTACK_INITIAL_VALUE_R21         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x21)
#define portSTACK_INITIAL_VALUE_R22         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x22)
#define portSTACK_INITIAL_VALUE_R23         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x23)
#define portSTACK_INITIAL_VALUE_R24         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x24)
#define portSTACK_INITIAL_VALUE_R25         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x25)
#define portSTACK_INITIAL_VALUE_R26         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x26)
#define portSTACK_INITIAL_VALUE_R27         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x27)
#define portSTACK_INITIAL_VALUE_R28         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x28)
#define portSTACK_INITIAL_VALUE_R29         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x29)
#define portSTACK_INITIAL_VALUE_R30         ((StackType_t) portSTACK_INITIAL_VALUE_R1 * 0x30)

/***********************************************************
 * Typedef definitions
 ***********************************************************/

/* OSTM Count Start Trigger Register (OSTMnTS) */
#define portOSTM_COUNTER_START              (0x01U) /* Starts the counter */

/* OSTM Count Stop Trigger Register (OSTMnTT) */
#define portOSTM_COUNTER_STOP               (0x01U) /* Stops the counter */

/* OSTM Control Register (OSTMnCTL) */
#define portOSTM_MODE_INTERVAL_TIMER        (0x00U)
#define portOSTM_MODE_FREE_RUNNING          (0x02U)

/* Disables or Enable the interrupts when counting starts */
#define portOSTM_START_INTERRUPT_DISABLE    (0x00U)
#define portOSTM_START_INTERRUPT_ENABLE     (0x01U)

/* Enable OSTM Interrupt*/
#define portOSTM_INTERRUPT_ENABLE           (0x80U)

/* Interrupt vector method select (TBxxx) */
#define portINT_DIRECT_VECTOR               (0x00U)
#define portINT_TABLE_VECTOR                (0x40U)

/* Macros indicatings status of scheduler request */
#define PORT_SCHEDULER_NOREQUEST            (0UL)
#define PORT_SCHEDULER_TASKSWITCH           (1UL) /* Do not modify */
#define PORT_SCHEDULER_STARTFIRSTTASK       (2UL) /* Do not modify */

#ifndef configSETUP_TICK_INTERRUPT

/* The user has not provided their own tick interrupt configuration so use
 * the definition in this file (which uses the interval timer). */
 #define configSETUP_TICK_INTERRUPT()    prvSetupTimerInterrupt()
#endif                                 /* configSETUP_TICK_INTERRUPT */

/* Number of entries in the RH850 system-call branch table. */
#define portSC_TABLE_ENTRY_COUNT        (256U)

/* Highest system-call channel configured in SCCFG. */
#define portSC_TABLE_HIGHEST_CHANNEL    (255U)

/* Mask used to extract the system-call channel from EIIC. */
#define EIIC_SYSCALL_MSK                (0x00FFU)

#if (configENABLE_MPU == 1)

/* Converts a macro's value into a string for use in inline asm. */
 #define portSYSCALL_TO_STRING(x)    #x
 #define portSYSCALL_STRINGIFY(x)    portSYSCALL_TO_STRING(x)

/* Requests Supervisor mode through the common system-call handler. */
/* Must match portSYSCALL_RAISE_PRIVILEGE in portasm. */
 #define portSYSCALL_RAISE_PRIVILEGE    (103)

/* Requests Supervisor mode through the common system-call handler. */
/* Must match portSYSCALL_RESET_PRIVILEGE in portasm. */
 #define portSYSCALL_RESET_PRIVILEGE    (106)

 #if (configUSE_MPU_WRAPPERS_V1 == 0)

/* Requests completion of the active MPU Wrapper V2 system call, restoring the caller context. */
/* Must match portSYSCALL_SYSTEM_CALL_EXIT in portasm. */
  #define portSYSCALL_SYSTEM_CALL_EXIT    (104)
 #endif                                /* configUSE_MPU_WRAPPERS_V1 == 0 */
#endif                                 /* configENABLE_MPU == 1 */

/*
 * Used to catch tasks that attempt to return from their implementing function.
 */
static void prvTaskExitError(void);

/*
 * Sets up the periodic ISR used for the RTOS tick using the OSTM.
 * The application writer can define configSETUP_TICK_INTERRUPT() (in
 * FreeRTOSConfig.h) such that their own tick interrupt configuration is used
 * in place of prvSetupTimerInterrupt().
 */
static void prvSetupTimerInterrupt(void);

/*
 * RH850 system-call branch table.
 * Each entry contains the relative displacement from the table base to the common system-call handler.
 * The table is referenced through the SCBP register when a syscall instruction is executed.
 */
#if (configENABLE_MPU == 1)
PRIVILEGED_DATA volatile uint32_t SCTable[portSC_TABLE_ENTRY_COUNT];
#else
volatile uint32_t SCTable[portSC_TABLE_ENTRY_COUNT];
#endif                                 /* configENABLE_MPU == 1 */

/* Common handler entered for system-call requests. */
extern void vPortSYSCALL_Handler(void);

/* Initializes and selects the RH850 system-call branch table. */
void vPortSetSCBTable(void);

#if (configENABLE_MPU == 1)

/* Configures fixed FreeRTOS MPU regions on the calling core. */
void prvSetupMPU(void);

/* Checks whether the calling code is running in Supervisor mode. */
BaseType_t xIsPrivileged(void);

/* Requests a transition to Supervisor mode through the system-call handler. */
void vRaisePrivilege(void);

/* Returns the current task to User mode after a privileged operation. */
void vResetPrivilege(void);

/* Applies the current task's MPU settings to the hardware. */
void vPortApplyTaskMPUSettings(void);

/* Restores FreeRTOS MPU regions after a BSP MPU reset. */
void vPortReclaimMPUAfterBSPReset(void);

/* Stores the MPU settings assigned to a task. */
void vPortStoreTaskMPUSettings(xMPU_SETTINGS                     * pxMPUSettings,
                               const struct xMEMORY_REGION * const pxRegions,
                               StackType_t                       * pxBottomOfStack,
                               configSTACK_DEPTH_TYPE              uxStackDepth);

/* Creates an MPU range from a start address and size. */
static BaseType_t prvBuildMPURange(uint32_t   ulStartAddress,
                                   uint32_t   ulLengthInBytes,
                                   uint32_t * pulLowerAddress,
                                   uint32_t * pulUpperAddress);

/* Converts the standard FreeRTOS region flags to RH850 MPAT attributes. */
static uint32_t prvBuildTaskRegionAttributes(uint32_t ulParameters);

/* Returns the first hardware MPU region reserved for the current core. */
static uint8_t prvGetCurrentCoreMPUBaseRegion(void);

/* Clears and disables an unused task MPU region. */
static void prvDisableTaskRegion(MPURegionSettings_t * pxRegion);

/* Configures one fixed hardware MPU region and validates the result. */
static void prvConfigureFixedMPURegion(const char * pcName,
                                       uint32_t     ulStartAddress,
                                       uint32_t     ulEndAddress,
                                       uint32_t     ulAttribute,
                                       uint8_t      ucRegionNumber);

/* Reserves and configures the fixed MPU regions owned by FreeRTOS. */
static void prvClaimPortMPURegions(void);

 #if (configUSE_MPU_WRAPPERS_V1 == 0)

/* Requests the system-call handler to restore the original task context. */
void vRequestSystemCallExit(void);     /* __attribute__( ( naked ) ) PRIVILEGED_FUNCTION */

/* Validates a system call and saves the caller context. */
void * pvPortSystemCallEnter(uint32_t ulSyscallNumber, uint32_t ulCallerLP, uint32_t ulCallerSP, uint32_t ulEIPSW);

/* Returns the system-call stack pointer of the current task. */
uint32_t * pulPortSystemCallGetStackTop(void);

/* Returns the saved return address of the system-call caller. */
uint32_t ulPortSystemCallGetCallerLP(void);

/* Returns the saved task stack pointer and clears the active call state. */
uint32_t * pulPortSystemCallGetCallerSPAndClear(void);

/* Converts RH850 User-mode MPAT settings to FreeRTOS access flags. */
static uint32_t prvGetRegionAccessPermissions(uint32_t ulMPAT);

/* Returns whether the current task is privileged. */
BaseType_t xPortIsTaskPrivileged(void);

/* Checks whether the current task may access the complete buffer. */
BaseType_t xPortIsAuthorizedToAccessBuffer(const void * pvBuffer, uint32_t ulBufferLength, uint32_t ulAccessRequested);

/* Checks whether the current task may access a kernel object. */
BaseType_t xPortIsAuthorizedToAccessKernelObject(int32_t lObjectIndex);

/* Tracks whether the scheduler is running for Wrapper V2 access checks. */
PRIVILEGED_DATA static volatile BaseType_t xSchedulerRunning = pdFALSE;
 #endif                                /* configUSE_MPU_WRAPPERS_V1 == 0 */
#endif                                 /* configENABLE_MPU == 1 */

/*
 * Function to start the first task executing
 */
extern void vPortStartFirstTask(void);

/* Scheduler request on each cores which are starting first task and switching context */
volatile BaseType_t xPortScheduleStatus[configNUMBER_OF_CORES] = {0};

/* Counts the interrupt nesting depth. A context switch is only performed if
 * the nesting depth is 0. In addition, the interrupt shares same stack allocated
 * for each tasks. With supporting nesting interrupt, the stack may be overflowed.
 * It is necessary to control maximum stack depth.
 */
volatile UBaseType_t uxInterruptNesting[configNUMBER_OF_CORES] = {0};

#ifndef configPORT_ISR_STACK_TOPS
 #error "Define configPORT_ISR_STACK_TOPS in FreeRTOSConfig.h"
#endif
const UBaseType_t uxInterruptStack[configNUMBER_OF_CORES] = configPORT_ISR_STACK_TOPS;

/* Count number of nested locks by same cores. The lock is completely released
 * only if this count is decreased to 0, the lock is separated for task and isr */
volatile UBaseType_t uxLockNesting[configNUMBER_OF_CORES][2] = {0};

/* Interrupt handler for OSTM timer which handling tick increment and resulting
 * to switch context. */
extern void vPortTickISR(void);

#if (configNUMBER_OF_CORES > 1)

/* Init the EIC1 Port for IPIR (Inter-Processor Interrupt). PEn notify cores in SMP use case. */
void vPortEIC1(void);

/* Setup the Interrupt Vector EIC1 for IPIR (Inter-Processor Interrupt) in each PEn. */
void vSetupEIC1(void);

/* Yield specific cores by send inter-processor interrupt */
void vPortYieldCore(uint32_t xCoreID);

/*
 * Functions implement spin-lock between cores by atomic accesses to Exclusive
 * Control. There are separated access path between CPU cores,
 * but they should wait if access to same register
 */
static void prvExclusiveLock(BaseType_t xBitPosition);
static void prvExclusiveRelease(BaseType_t xBitPosition);

/*
 * inter-processor interrupt handler. The interrupt is triggered by portYIELD_CORE().
 */
extern void vPortIPIHandler(void);
void        vPortIPIRClearRequest(void);

/* These below functions implement recursive spinlock for exclusive access among
 * cores. The core will wait until lock will be available, whilst the core which
 * already had lock can acquire lock without waiting. This function could be
 * call from task and interrupt context, the critical section is called as in ISR */
void vPortRecursiveLockAcquire(BaseType_t xCoreID, BaseType_t xFromIsr);
void vPortRecursiveLockRelease(BaseType_t xCoreID, BaseType_t xFromIsr);

#endif                                 /* (configNUMBER_OF_CORES > 1) */

/*-----------------------------------------------------------*/

/**
 * @brief Get TP (Text Pointer - r5).
 * @details Reads the current value of the TP general-purpose register.
 * @return uint32_t register value.
 *
 */
#if defined(__CCRH__)
 #pragma inline_asm  __get_TP
static uint32_t __get_TP (void)
{
    mov r5, r10
}

#elif defined(__ghs__) || defined(__ICCRH850__) || (defined(__HIGHTEC__) && defined(__clang__))
__STATIC_FORCEINLINE uint32_t __get_TP (void)
{
    uint32_t result;

    __ASM volatile ("mov r5, %0" : "=r" (result));

    return result;
}

#endif

/*-----------------------------------------------------------*/

/*
 * Initializes the RH850 system-call branch table.
 * Every system-call channel is routed to the common system-call handler.
 * Each table entry stores the handler address as a displacement relative to the base address of SCTable.
 */
void vPortSetSCBTable (void)
{
    for (uint32_t ulIndex = 0U; ulIndex < portSC_TABLE_ENTRY_COUNT; ulIndex++)
    {
        /* Calculate the handler displacement from the SC table base. */
        SCTable[ulIndex] = (uint32_t) vPortSYSCALL_Handler - (uint32_t) SCTable;
    }

    /* Select SCTable as the system-call branch table. */
    __set_SCBP((uint32_t) SCTable);

    /* Enable system-call channels 0 through 255. */
    __set_SCCFG(portSC_TABLE_HIGHEST_CHANNEL);
}

/*-----------------------------------------------------------*/

/*
 * These below functions implement interrupt mask from interrupt. They are not
 * called in nesting, it is protected by FreeRTOS kernel.
 */
portLONG xPortSetInterruptMask (void)
{
    portLONG ulPSWValue = (portLONG) portSTSR(portPSW_REGISTER_ID, portREGISTER_SEL_0);

    portDISABLE_INTERRUPTS();

    /* It returns current value of Program Status Word register */
    return ulPSWValue;
}

/*-----------------------------------------------------------*/

void vPortClearInterruptMask (portLONG uxSavedInterruptStatus)
{
    portLONG ulPSWValue = (portLONG) portSTSR(portPSW_REGISTER_ID, portREGISTER_SEL_0);

    /* Interrupt Disable status is indicates by bit#5 of PSW
     * (1: Interrupt is disabled; 0: Interrupt is enabled) */

    /* Revert to the status before interrupt mask. */
    ulPSWValue &= (~(portPSW_ID_MASK));
    ulPSWValue |= (portPSW_ID_MASK & uxSavedInterruptStatus);
    portLDSR(portPSW_REGISTER_ID, portREGISTER_SEL_0, ulPSWValue);
}

/*-----------------------------------------------------------*/

/*
 * Using CC-RH / GHS / IAR RH850 intrinsic function to get PEID (regID, selID) = (0,2)
 * Core ID is indicates by bits PEID.PEID.
 */
BaseType_t xPortGET_CORE_ID (void)
{
#if (configNUMBER_OF_CORES > 1)

    return portSTSR(0, 2);             /* Get PEID value */
#else

    /*  In single core, xPortGET_CORE_ID is used in this port only. The dummy
     * core ID could be controlled inside this port. */
    return 0;
#endif
}

/*-----------------------------------------------------------*/

/*
 * This port supports both multi-cores and single-core, whilst TCB stack
 * variables are different which are respectively pxCurrentTCB (single-core)
 * and pxCurrentTCBs[] (multiple-cores). This function is defined to obtains
 * TCBs of current cores. Also, the C function could switch to corresponding
 * pointer by pre-compile conditions.
 */
void * pvPortGetCurrentTCB (void)
{
    void * pvCurrentTCB = (void *) xTaskGetCurrentTaskHandle();

    configASSERT(pvCurrentTCB != NULL);

    return pvCurrentTCB;
}

/*-----------------------------------------------------------*/

/*
 * This function checks if a context switch is required and, if so, updates
 * the scheduler status for the core on which the function is called. The
 * scheduler status is set to indicate that a task switch should occur.
 */
void vPortSetSwitch (BaseType_t xSwitchRequired)
{
    if (xSwitchRequired != pdFALSE)
    {
        xPortScheduleStatus[xPortGET_CORE_ID()] = PORT_SCHEDULER_TASKSWITCH;
    }
}

/*-----------------------------------------------------------*/

#if (configENABLE_MPU == 1)

/*
 * Setup the stack of a new task so it is ready to be placed under the scheduler control.
 * The registers have to be placed on the stack in the order that the port expects to find them.
 *
 * @param[in]  pxTopOfStack  Pointer to top of this task's stack
 * @param[in]  pxCode        Task function, stored as initial PC for the task
 * @param[in]  pvParameters  Parameters for task
 * @param[in]  xRunPrivileged Selects the initial task privilege level
 * @param[out] pxMPUSettings  MPU and system-call settings for the task
 *
 * @return Updated stack pointer after the initial context is stored
 */
StackType_t * pxPortInitialiseStack (StackType_t   * pxTopOfStack,
                                     TaskFunction_t  pxCode,
                                     void          * pvParameters,
                                     BaseType_t      xRunPrivileged,
                                     xMPU_SETTINGS * pxMPUSettings)
#else

/*
 * Setup the stack of a new task so it is ready to be placed under the scheduler control.
 * The registers have to be placed on the stack in the order that the port expects to find them.
 *
 * @param[in]  pxTopOfStack  Pointer to top of this task's stack
 * @param[in]  pxCode        Task function, stored as initial PC for the task
 * @param[in]  pvParameters  Parameters for task
 *
 * @return Updated stack pointer after the initial context is stored
 */
StackType_t * pxPortInitialiseStack(StackType_t * pxTopOfStack, TaskFunction_t pxCode, void * pvParameters)
#endif                                 /* configENABLE_MPU == 1 */
{
    /*
     * Preserve the required system-control bits from the current PSW.
     * The task privilege bit is updated below when MPU support is enabled.
     */
    StackType_t ulInitialPSW =
        (StackType_t) (portCURRENT_PSW_VALUE & portINITIAL_PSW_MASK);

#if (configENABLE_MPU == 1)

    /* Ensure that valid MPU settings are provided for the new task. */
    configASSERT(pxMPUSettings != NULL);

    if (xRunPrivileged == pdTRUE)
    {
        /* Mark the task as privileged in its MPU settings. */
        pxMPUSettings->ulTaskFlags = portTASK_IS_PRIVILEGED_FLAG;

        /* Clear PSW.UM so the task starts in Supervisor mode. */
        ulInitialPSW &= (StackType_t) ~portPSW_UM_MASK;
    }
    else
    {
        /* Mark the task as unprivileged in its MPU settings. */
        pxMPUSettings->ulTaskFlags = portTASK_IS_UNPRIVILEGED_FLAG;

        /* Set PSW.UM so the task starts in User mode. */
        ulInitialPSW |= (StackType_t) portPSW_UM_MASK;
    }

 #if (configUSE_MPU_WRAPPERS_V1 == 0)
    {
        /*
         * Start from the first address after the system-call stack buffer.
         * The RH850 stack grows toward lower addresses.
         */
        uintptr_t uxSystemCallStackTop = (uintptr_t)
                                         &pxMPUSettings->xSystemCallStackInfo
                                         .ulSystemCallStackBuffer[configSYSTEM_CALL_STACK_SIZE];

        /* Align the system-call stack top to the boundary required by the selected compiler ABI. */
        uxSystemCallStackTop &= ~portSYSTEM_CALL_STACK_ALIGNMENT_MASK;

        /* Store the aligned stack pointer used while privileged system-call implementations are running. */
        pxMPUSettings->xSystemCallStackInfo.pulSystemCallStack =
            (uint32_t *) uxSystemCallStackTop;

        /*
         * No system call is active when the task is created.
         * This field becomes non-NULL when Wrapper V2 saves the task SP.
         */
        pxMPUSettings->xSystemCallStackInfo.pulTaskStack = NULL;

        /* No caller return address has been saved yet. */
        pxMPUSettings->xSystemCallStackInfo.ulLinkRegisterAtSystemCallEntry = 0UL;
    }
 #endif                                                        /* configUSE_MPU_WRAPPERS_V1 == 0 */
#endif /* configENABLE_MPU == 1 */

    /* Simulate the stack frame as it would be created by a context switch interrupt. */
    *pxTopOfStack = (StackType_t) prvTaskExitError;            /* R31 (LP) */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R5;  /* R5 (TP)  */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) pvParameters;                /* R6       */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R7;  /* R7       */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R8;  /* R8       */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R9;  /* R9       */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R10; /* R10      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R11; /* R11      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R12; /* R12      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R13; /* R13      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R14; /* R14      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R15; /* R15      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R16; /* R16      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R17; /* R17      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R18; /* R18      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R19; /* R19      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R20; /* R20      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R21; /* R21      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R22; /* R22      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R23; /* R23      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R24; /* R24      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R25; /* R25      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R26; /* R26      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R27; /* R27      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R28; /* R28      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R29; /* R29      */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R30; /* R30 (EP) */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R1;  /* R1       */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portSTACK_INITIAL_VALUE_R2;  /* R2       */

    pxTopOfStack--;

    /* Keep System pre-configuration (HV, CUx, EBV) as current setting in PSW register */
    *pxTopOfStack = ulInitialPSW;                            /* EIPSW */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) pxCode;                    /* EIPC */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portCURRENT_SR_ZERO_VALUE; /* EIIC */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portCURRENT_SR_ZERO_VALUE; /* EIWR */
    pxTopOfStack--;
    *pxTopOfStack = ulInitialPSW;                            /* CTPSW */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portCURRENT_SR_ZERO_VALUE; /* CTPC */

    /* if FPU is enabled, initialize the FPU registers in Stack */
#if (configENABLE_FPU == 1)
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) (portCURRENT_FPSR_VALUE & portINITIAL_FPSR_MASK); /* FPSR */
    pxTopOfStack--;
    *pxTopOfStack = (StackType_t) portCURRENT_SR_ZERO_VALUE;                        /* FPEPC */
#endif                                                                              /* (configENABLE_FPU == 1) */

    /* if FXU is enabled, initialize the FXU registers in Stack */
#if (configENABLE_FXU == 1)

    /* FXU Unit is available in PE0 only */
    if (CORE_PE0 == xPortGET_CORE_ID())
    {
        pxTopOfStack--;
        *pxTopOfStack = (StackType_t) (portCURRENT_FXSR_VALUE & portINITIAL_FXSR_MASK); /* FXSR */
        pxTopOfStack--;
        *pxTopOfStack = (StackType_t) portCURRENT_SR_ZERO_VALUE;                        /* FXXP */
    }
    else
    {
        /* Do nothing */
    }
#endif                                 /* (configENABLE_FXU == 1) */

    return pxTopOfStack;
}

/*-----------------------------------------------------------*/

/*
 * Configures the tick frequency and starts the first task.
 */
BaseType_t xPortStartScheduler (void)
{
#if (configNUMBER_OF_CORES > 1)
    BaseType_t xCurrentCore = xPortGET_CORE_ID();
#endif

    /* Prevent interrupt by timer interrupt during starting first task. The
     * interrupt shall be enabled automatically by being restored from task stack */
    portDISABLE_INTERRUPTS();

#if (configENABLE_MPU == 1)
 #if (configUSE_MPU_WRAPPERS_V1 == 0)

    /* Enable MPU Wrapper V2 access checks after the MPU is initialized. */
    xSchedulerRunning = pdTRUE;
 #endif                                /* configUSE_MPU_WRAPPERS_V1 == 0 */
#endif /* configENABLE_MPU == 1 */

    /* Setup the tick interrupt */
    configSETUP_TICK_INTERRUPT();

#if (configNUMBER_OF_CORES > 1)

    /* Start scheduler on other cores */
    for (uint16_t xCoreID = 0U; xCoreID < configNUMBER_OF_CORES; xCoreID++)
    {
        if (xCoreID != xCurrentCore)
        {
            /* Send yielding request to other cores with flag to start
             * first task. TaskContextSwitch is not executed */
            xPortScheduleStatus[xCoreID] = PORT_SCHEDULER_STARTFIRSTTASK;
            vPortYieldCore(xCoreID);
        }
        else
        {
            /* Nothing to do. The first task is started in this call by
             * below vPortStartFirstTask() */
            xPortScheduleStatus[xCoreID] = PORT_SCHEDULER_NOREQUEST;
        }
    }
#endif                                 /* if ( configNUMBER_OF_CORES > 1 ) */

    /* Start first task in primary core */
    vPortStartFirstTask();

    /* Should never get here as the tasks will now be executing! */
    prvTaskExitError();

    /* To prevent compiler warnings in the case that the application writer
     * overrides this functionality by defining configTASK_RETURN_ADDRESS.
     * Call vTaskSwitchContext() so link time optimization does not remove
     * the symbol. */
    vTaskSwitchContext(
#if (configNUMBER_OF_CORES > 1)
        xCurrentCore
#endif
        );

    return pdFALSE;
}

/*-----------------------------------------------------------*/

/*
 * Used to catch tasks that attempt to return from their implementing function.
 */
static void prvTaskExitError (void)
{
    /* A function that implements a task must not exit or attempt to return to
     * its caller as there is nothing to return to.  If a task wants to exit it
     * should instead call vTaskDelete( NULL ).
     *
     * Artificially force an assert() to be triggered if configASSERT() is
     * defined, then stop here so application writers can catch the error.
     *
     * This statement will always fail, triggering the assert.
     */
    configASSERT(pdFALSE);

    /*
     * The following statement may be unreachable because configASSERT(pdFALSE)
     * always triggers an assertion failure, which typically halts program execution.
     * The warning may be reported to indicate to indicate that the compiler
     * detects the subsequent code will not be executed. The warning is acceptable
     * to ensure program is halt regardless of configASSERT(pdFALSE) implementation
     */
    portDISABLE_INTERRUPTS();

    for ( ; ; )
    {
        /* Infinite loop to ensure the function does not return. */
    }
}

/*-----------------------------------------------------------*/

void vPortEndScheduler (void)
{
    /* Not implemented in ports where there is nothing to return to.
     * Artificially force an assert. */
    configASSERT(pdFALSE);
}

#if (configENABLE_MPU == 1)

 #include "bsp_mpu.h"

 #if defined(__CCRH__) || defined(__ICCRH850__) || (defined(__HIGHTEC__) && defined(__clang__))

/* Linker-defined boundaries of the privileged kernel code region. */
extern uint32_t _privileged_functions_start__[];
extern uint32_t _privileged_functions_end__[];

/* Linker-defined boundaries of the unprivileged application code region. */
extern uint32_t _unprivileged_flash_start__[];
extern uint32_t _unprivileged_flash_end__[];

/* Linker-defined boundaries of the privileged kernel data region. */
extern uint32_t _privileged_ram_start__[];
extern uint32_t _privileged_ram_end__[];

/* Convert the linker-defined boundaries to addresses used by the MPU setup. */
  #define portPRIVILEGED_FLASH_START_ADDRESS      ((uint32_t) _privileged_functions_start__)
  #define portPRIVILEGED_FLASH_END_ADDRESS        ((uint32_t) _privileged_functions_end__)
  #define portUNPRIVILEGED_FLASH_START_ADDRESS    ((uint32_t) _unprivileged_flash_start__)
  #define portUNPRIVILEGED_FLASH_END_ADDRESS      ((uint32_t) _unprivileged_flash_end__)
  #define portPRIVILEGED_RAM_START_ADDRESS        ((uint32_t) _privileged_ram_start__)
  #define portPRIVILEGED_RAM_END_ADDRESS          ((uint32_t) _privileged_ram_end__)

 #elif defined(__ghs__)

/* Linker-defined boundaries of the privileged kernel code region. */
extern uint32_t __privileged_functions_start__[];
extern uint32_t __privileged_functions_end__[];

/* Linker-defined boundaries of the unprivileged application code region. */
extern uint32_t __unprivileged_flash_start__[];
extern uint32_t __unprivileged_flash_end__[];

/* Linker-defined boundaries of the privileged kernel data region. */
extern uint32_t __privileged_ram_start__[];
extern uint32_t __privileged_ram_end__[];

/* Convert the linker-defined boundaries to addresses used by the MPU setup. */
  #define portPRIVILEGED_FLASH_START_ADDRESS      ((uint32_t) __privileged_functions_start__)
  #define portPRIVILEGED_FLASH_END_ADDRESS        ((uint32_t) __privileged_functions_end__)
  #define portUNPRIVILEGED_FLASH_START_ADDRESS    ((uint32_t) __unprivileged_flash_start__)
  #define portUNPRIVILEGED_FLASH_END_ADDRESS      ((uint32_t) __unprivileged_flash_end__)
  #define portPRIVILEGED_RAM_START_ADDRESS        ((uint32_t) __privileged_ram_start__)
  #define portPRIVILEGED_RAM_END_ADDRESS          ((uint32_t) __privileged_ram_end__)
 #endif

/* First hardware MPU region reserved for FreeRTOS on each core. */
PRIVILEGED_DATA static BaseType_t xPortMPUBaseRegion[configNUMBER_OF_CORES] = {0};

/* Indicates whether fixed FreeRTOS MPU regions are ready on each core. */
PRIVILEGED_DATA static BaseType_t xPortMPUInitialized[configNUMBER_OF_CORES] = {pdFALSE};

/*
 * Gets the first MPU region number reserved for the current core.
 * Callers add a fixed offset to reach a specific region.
 */
static uint8_t prvGetCurrentCoreMPUBaseRegion (void)
{
    UBaseType_t const uxCoreID            = (UBaseType_t) portGET_CORE_ID();
    BaseType_t const  xCoreMPUInitialized = xPortMPUInitialized[uxCoreID];

    configASSERT(xCoreMPUInitialized == pdTRUE);

    return (uint8_t) xPortMPUBaseRegion[uxCoreID];
}

/* Converts a start address and byte length to the inclusive address boundaries required by the BSP MPU API. */
static BaseType_t prvBuildMPURange (uint32_t   ulStartAddress,
                                    uint32_t   ulLengthInBytes,
                                    uint32_t * pulLowerAddress,
                                    uint32_t * pulUpperAddress)
{
    /* Mask used to check the required MPU address alignment. */
    uint32_t const ulAlignmentMask = portMPU_ADDRESS_ALIGNMENT - 1UL;

    /* Ensure that valid output pointers are provided. */
    configASSERT(pulLowerAddress != NULL);
    configASSERT(pulUpperAddress != NULL);

    /* Reject an empty range or an address calculation that would overflow. */
    if ((ulLengthInBytes == 0UL) ||
        portADD_UINT32_WILL_OVERFLOW(ulStartAddress, ulLengthInBytes - 1UL))
    {
        return pdFALSE;
    }

    /* The start address must be aligned and the length must be a multiple of the MPU address alignment. */
    if (((ulStartAddress & ulAlignmentMask) != 0UL) ||
        ((ulLengthInBytes & ulAlignmentMask) != 0UL))
    {
        return pdFALSE;
    }

    /*
     * The MPU ranges use an inclusive upper address.
     * For example, a 4-byte region is starting at 0x1000, and ends at 0x1003.
     */
    uint32_t const ulUpperAddress = ulStartAddress + ulLengthInBytes - 1UL;

    /* Return the validated inclusive MPU address boundaries. */
    *pulLowerAddress = ulStartAddress;
    *pulUpperAddress = ulUpperAddress;

    return pdTRUE;
}

/*
 * Converts FreeRTOS MPU settings to RH850 MPAT settings.
 *
 * MemoryRegion_t.ulParameters stores the access settings selected by
 * the application, such as read-only, read/write, and execute-never.
 *
 * FreeRTOS settings cannot be written directly to the RH850 MPAT register
 * because FreeRTOS and RH850 use different bit definitions.
 *
 * This function converts the FreeRTOS settings into the RH850 settings
 * used to control User-mode and Supervisor-mode access.
 *
 * The caller adds the region-enable bit after this function returns.
 *
 * Usage note:
 * - Select either tskMPU_REGION_READ_ONLY or tskMPU_REGION_READ_WRITE
 *   for each configured region.
 *
 * - Add tskMPU_REGION_EXECUTE_NEVER for regions that contain only data,
 *   such as buffers, task data, or peripheral registers.
 *
 * - Do not add tskMPU_REGION_EXECUTE_NEVER when code must run from the region.
 * - Execute-never does not change the region's read or write access.
 *
 * Examples:
 * 1/ Read-only code region:
 *      tskMPU_REGION_READ_ONLY
 *
 * 2/ Read-only data region:
 *      tskMPU_REGION_READ_ONLY |
 *      tskMPU_REGION_EXECUTE_NEVER
 *
 * 3/ Read/write data region:
 *      tskMPU_REGION_READ_WRITE |
 *      tskMPU_REGION_EXECUTE_NEVER
 *
 * 4/ Read/write executable region:
 *    (Use this setting only when code must run from a writable region)
 *      tskMPU_REGION_READ_WRITE
 *
 * 5/ Invalid settings:
 *    5.1/ No read or write permission is selected:
 *           tskMPU_REGION_EXECUTE_NEVER
 *
 *    5.2/ Conflicting read/write permissions are selected:
 *           tskMPU_REGION_READ_ONLY |
 *           tskMPU_REGION_READ_WRITE
 *
 * 6/ tskMPU_REGION_EXECUTE_NEVER must be combined with either
 *    tskMPU_REGION_READ_ONLY or tskMPU_REGION_READ_WRITE.
 */
static uint32_t prvBuildTaskRegionAttributes (uint32_t ulParameters)
{
    uint32_t ulAttributes;

    /*
     * Get the read-only or read/write setting.
     * The execute-never setting is handled separately below.
     */
    uint32_t const ulAccessPermissions = ulParameters &
                                         (tskMPU_REGION_READ_ONLY | tskMPU_REGION_READ_WRITE);

    /*
     * A configured region must be either read-only or read/write.
     * Setting both options, or neither option, is not valid.
     */
    configASSERT((ulAccessPermissions == tskMPU_REGION_READ_ONLY) ||
                 (ulAccessPermissions == tskMPU_REGION_READ_WRITE));

    if (ulAccessPermissions == tskMPU_REGION_READ_WRITE)
    {
        /*
         * Allow User-mode tasks and Supervisor-mode code
         * to read from and write to this region.
         */
        ulAttributes = portMPU_REGION_READ_WRITE;
    }
    else
    {
        /*
         * Allow User-mode tasks and Supervisor-mode code
         * to read this region, but do not allow write access.
         */
        ulAttributes = portMPU_REGION_READ_ONLY;
    }

    /*
     * Add execute permission only when the region is not marked as execute-never.
     * Read and write permissions are handled separately.
     */
    if ((ulParameters & tskMPU_REGION_EXECUTE_NEVER) == 0UL)
    {
        ulAttributes |= portMPU_REGION_EXECUTABLE;
    }

    return ulAttributes;
}

/* Clears the settings of an unused task MPU region. */
static void prvDisableTaskRegion (MPURegionSettings_t * pxRegion)
{
    /* Ensure that a valid region setting is provided. */
    configASSERT(pxRegion != NULL);

    /* Clear the region boundaries and disable all access permissions. */
    pxRegion->ulMPLA = 0UL;
    pxRegion->ulMPUA = 0UL;
    pxRegion->ulMPAT = 0UL;
}

/*
 * Configures one fixed hardware MPU region and validates the result.
 * Centralizes the size/result checks shared by every fixed region below.
 */
static void prvConfigureFixedMPURegion (const char * pcName,
                                        uint32_t     ulStartAddress,
                                        uint32_t     ulEndAddress,
                                        uint32_t     ulAttribute,
                                        uint8_t      ucRegionNumber)
{
    bsp_mpu_region_t xRegion = {0};

    xRegion.name          = pcName;
    xRegion.start_address = ulStartAddress;

    /*
     * The linker end symbol is inclusive.
     * The BSP MPU API calculates MPUA as the start address plus the size, so the size is end minus start.
     */
    xRegion.size = ulEndAddress - ulStartAddress;
    configASSERT(xRegion.size > 0UL);

    xRegion.region_attr.attribute = ulAttribute;
    xRegion.no_of_region          = ucRegionNumber;

    fsp_err_t const xResult = R_BSP_MPURegionSet(&xRegion);
    configASSERT(FSP_SUCCESS == xResult);
}

/*
 * Reserves the highest-numbered hardware MPU regions for FreeRTOS and
 * configures the fixed kernel code, application code, and kernel data regions.
 */
static void prvClaimPortMPURegions (void)
{
    UBaseType_t const uxCoreID = (UBaseType_t) portGET_CORE_ID();

    /* Get the number of MPU regions implemented by the current core. */
    uint8_t const ucMaxRegions = RH850_MPU_NumberofRegionsGet();
    configASSERT(ucMaxRegions >= configTOTAL_MPU_REGIONS);

    /* FreeRTOS owns one continuous block of the highest region IDs. */
    xPortMPUBaseRegion[uxCoreID] =
        (uint8_t) (ucMaxRegions - configTOTAL_MPU_REGIONS);

    /* BSP region IDs must remain below the FreeRTOS-owned block. */
    for (uint8_t ucIndex = 0U;
         ucIndex < g_bsp_mpu_config.num_of_regions;
         ucIndex++)
    {
        configASSERT(g_bsp_mpu_config.mpu_region[ucIndex].no_of_region <
                     xPortMPUBaseRegion[uxCoreID]);
    }

    uint8_t const ucCurrentCoreMPUBaseRegion = (uint8_t) xPortMPUBaseRegion[uxCoreID];

    /*
     * Privileged flash region for FreeRTOS kernel code.
     * Only Supervisor mode can read and execute this region.
     */
    prvConfigureFixedMPURegion("FreeRTOS privileged flash",
                               portPRIVILEGED_FLASH_START_ADDRESS,
                               portPRIVILEGED_FLASH_END_ADDRESS,
                               portMPU_REGION_ENABLE |
                               portMPU_REGION_PRIVILEGED_READ_ONLY |
                               portMPU_REGION_PRIVILEGED_EXECUTABLE,
                               (uint8_t) (ucCurrentCoreMPUBaseRegion + portPRIVILEGED_FLASH_REGION_OFFSET));

    /*
     * Unprivileged flash region for application code.
     * Both User and Supervisor modes can read and execute this region.
     */
    prvConfigureFixedMPURegion("FreeRTOS unprivileged flash",
                               portUNPRIVILEGED_FLASH_START_ADDRESS,
                               portUNPRIVILEGED_FLASH_END_ADDRESS,
                               portMPU_REGION_ENABLE |
                               portMPU_REGION_READ_ONLY |
                               portMPU_REGION_EXECUTABLE,
                               (uint8_t) (ucCurrentCoreMPUBaseRegion + portUNPRIVILEGED_FLASH_REGION_OFFSET));

    /*
     * Privileged RAM region for FreeRTOS kernel data.
     * Only Supervisor mode can read and write this region.
     */
    prvConfigureFixedMPURegion("FreeRTOS privileged RAM",
                               portPRIVILEGED_RAM_START_ADDRESS,
                               portPRIVILEGED_RAM_END_ADDRESS,
                               portMPU_REGION_ENABLE |
                               portMPU_REGION_PRIVILEGED_READ_WRITE,
                               (uint8_t) (ucCurrentCoreMPUBaseRegion + portPRIVILEGED_RAM_REGION_OFFSET));

    portSYNCI();
    xPortMPUInitialized[uxCoreID] = pdTRUE;
}

/* Configures the fixed FreeRTOS MPU regions before the first task runs. */
void prvSetupMPU (void)
{
    /* Reserve and configure the MPU regions owned by FreeRTOS. */
    prvClaimPortMPURegions();
}

/* Restores the FreeRTOS MPU regions after the BSP MPU is reset. */
void vPortReclaimMPUAfterBSPReset (void)
{
    UBaseType_t const uxCoreID = (UBaseType_t) portGET_CORE_ID();

    /* Reclaim only the local MPU of the calling core. */
    xPortMPUInitialized[uxCoreID] = pdFALSE;
    prvClaimPortMPURegions();
    vPortApplyTaskMPUSettings();
}

/* Checks whether the current code is running in Supervisor mode. */
BaseType_t xIsPrivileged (void)
{

    /* PSW.UM is cleared in Supervisor mode and set in User mode. */
    return (BaseType_t) ((portCURRENT_PSW_VALUE & portPSW_UM_MASK) == 0UL);
}

/*
 * Requests Supervisor mode through the common system-call handler.
 * System-call channel portSYSCALL_RAISE_PRIVILEGE is reserved for raising task privilege.
 */
FREERTOS_SYSTEM_CALL void vRaisePrivilege (void)
{
    __asm__ volatile ("syscall " portSYSCALL_STRINGIFY(portSYSCALL_RAISE_PRIVILEGE));
}

/* Returns the current task to User mode after a privileged operation. */
void vResetPrivilege (void)
{
    __asm__ volatile ("syscall " portSYSCALL_STRINGIFY(portSYSCALL_RESET_PRIVILEGE));
}

/* Loads the current task's MPU settings into the MPU registers. */
void vPortApplyTaskMPUSettings (void)
{
    /* Get the MPU settings stored in the current task's TCB. */
    const xMPU_SETTINGS * const pxMPUSettings = xTaskGetMPUSettings(NULL);

    /* Ensure that valid MPU settings are available for the current task. */
    configASSERT(pxMPUSettings != NULL);

    /* Ensure that the hardware MPU is enabled before updating its regions. */
    rh850_mpu_state_t const xMPUState = RH850_MPU_StateGet();
    configASSERT(xMPUState == RH850_MPU_STATE_ENABLE);

    uint8_t volatile ucCurrentCoreMPUBaseRegion = prvGetCurrentCoreMPUBaseRegion();

    /* Preserve the current Supervisor-mode access setting across the disable/enable below. */
    rh850_mpu_sv_mode_access_t const xSvMode = RH850_MPU_SvStateGet();

    /* Disable the MPU while its regions are reprogrammed for the next task. */
    RH850_MPU_Disable();

    /* Apply the stack and configurable MPU regions of the current task. */
    for (uint32_t ulRegion = 0UL; ulRegion < portTOTAL_NUM_REGIONS; ulRegion++)
    {
        /* Program the local MPU of the core that resumes this task. */
        __RH850_MPU_MpuIdSet((uint8_t) (ucCurrentCoreMPUBaseRegion +
                                        portTASK_STACK_REGION_OFFSET +
                                        ulRegion));

        /* Set the inclusive lower and upper addresses of the region. */
        __set_MPLA(pxMPUSettings->xRegionsSettings[ulRegion].ulMPLA);
        __set_MPUA(pxMPUSettings->xRegionsSettings[ulRegion].ulMPUA);

        /* Set the region permissions and enable the region if configured. */
        __set_MPAT(pxMPUSettings->xRegionsSettings[ulRegion].ulMPAT);
    }

    /* Re-enable the MPU now that all of the task's regions are programmed. */
    RH850_MPU_Enable(xSvMode);

    /* Ensure that all MPU region updates take effect before continuing. */
    portSYNCI();
}

/* Builds and stores the stack and user-defined MPU regions for one task. */
void vPortStoreTaskMPUSettings (xMPU_SETTINGS                     * pxMPUSettings,
                                const struct xMEMORY_REGION * const pxRegions,
                                StackType_t                       * pxBottomOfStack,
                                configSTACK_DEPTH_TYPE              uxStackDepth)
{
    /* Ensure that valid task MPU settings are provided. */
    configASSERT(pxMPUSettings != NULL);

    /*
     * Update the task stack region when a new stack size is provided.
     * A zero stack depth keeps the existing stack region unchanged.
     */
    if (uxStackDepth > 0U)
    {
        uint32_t ulLower;
        uint32_t ulUpper;

        /* Ensure that a valid stack address is provided. */
        configASSERT(pxBottomOfStack != NULL);

        /* Ensure that converting the stack depth to bytes does not overflow. */
        configASSERT((uint32_t) uxStackDepth <= (portUINT32_MAX / (uint32_t) sizeof(StackType_t)));

        /* Convert the stack depth from StackType_t entries to bytes. */
        uint32_t const ulStackSize = (uint32_t) uxStackDepth * (uint32_t) sizeof(StackType_t);

        /* Build the inclusive MPU boundaries for the task stack. */
        BaseType_t const xStackRangeValid =
            prvBuildMPURange((uint32_t) pxBottomOfStack, ulStackSize, &ulLower, &ulUpper);
        configASSERT(pdTRUE == xStackRangeValid);

        /* Store the inclusive lower address of the task stack region. */
        pxMPUSettings->xRegionsSettings[portTASK_STACK_SETTINGS_INDEX].ulMPLA = ulLower;

        /* Store the inclusive upper address of the task stack region. */
        pxMPUSettings->xRegionsSettings[portTASK_STACK_SETTINGS_INDEX].ulMPUA = ulUpper;

        /*
         * Enable read and write access to the task stack.
         * Execute access is not enabled.
         */
        pxMPUSettings->xRegionsSettings[portTASK_STACK_SETTINGS_INDEX].ulMPAT = portMPU_REGION_ENABLE |
                                                                                portMPU_REGION_READ_WRITE;
    }

    /* Configure each user-defined MPU region assigned to the task. */
    for (uint32_t ulSlot = 0UL; ulSlot < portNUM_CONFIGURABLE_REGIONS; ulSlot++)
    {
        /* The stack uses settings index 0,
         * so user-defined regions start at portFIRST_CONFIGURABLE_SETTINGS_INDEX. */
        MPURegionSettings_t * const pxTarget =
            &pxMPUSettings->xRegionsSettings[portFIRST_CONFIGURABLE_SETTINGS_INDEX + ulSlot];

        /* Configure the region only when a valid region list and a non-zero region length are provided. */
        if ((pxRegions != NULL) && (pxRegions[ulSlot].ulLengthInBytes > 0UL))
        {
            uint32_t ulLower;
            uint32_t ulUpper;

            /* Build the inclusive MPU boundaries for this user region. */
            BaseType_t const xRegionRangeValid =
                prvBuildMPURange((uint32_t) pxRegions[ulSlot].pvBaseAddress,
                                 pxRegions[ulSlot].ulLengthInBytes,
                                 &ulLower,
                                 &ulUpper);
            configASSERT(pdTRUE == xRegionRangeValid);

            /* Ensure that the user region does not overlap privileged kernel code. */
            configASSERT((ulUpper < (uint32_t) portPRIVILEGED_FLASH_START_ADDRESS) ||
                         (ulLower > (uint32_t) portPRIVILEGED_FLASH_END_ADDRESS));

            /* Ensure that the user region does not overlap privileged kernel data. */
            configASSERT((ulUpper < (uint32_t) portPRIVILEGED_RAM_START_ADDRESS) ||
                         (ulLower > (uint32_t) portPRIVILEGED_RAM_END_ADDRESS));

            /* Store the inclusive lower address of the user region. */
            pxTarget->ulMPLA = ulLower;

            /* Store the inclusive upper address of the user region. */
            pxTarget->ulMPUA = ulUpper;

            /*
             * Translate the standard FreeRTOS region flags to RH850 MPAT bits.
             * The FreeRTOS flag values are not the hardware MPAT bit encoding.
             */
            pxTarget->ulMPAT = portMPU_REGION_ENABLE |
                               prvBuildTaskRegionAttributes(pxRegions[ulSlot].ulParameters);
        }
        else
        {
            /* Clear the settings of an unused task MPU region. */
            prvDisableTaskRegion(pxTarget);
        }
    }
}

 #if (configUSE_MPU_WRAPPERS_V1 == 0)

  #include "mpu_syscall_numbers.h"

/*
 * Requests completion of the active MPU Wrapper V2 system call.
 * System-call channel portSYSCALL_SYSTEM_CALL_EXIT is reserved for restoring the caller context.
 *
 * Control is expected to be transferred by the system-call handler,
 * so this function must not add processing that modifies the caller context.
 */
void vRequestSystemCallExit (void)     /* __attribute__( ( naked ) ) PRIVILEGED_FUNCTION */
{
    __asm volatile ("syscall " portSYSCALL_STRINGIFY(portSYSCALL_SYSTEM_CALL_EXIT));
}

/* Validates a Wrapper V2 system call and saves the caller context. */
void * pvPortSystemCallEnter (uint32_t ulSyscallNumber, uint32_t ulCallerLP, uint32_t ulCallerSP, uint32_t ulEIPSW)
{
    /* Table containing the privileged implementation address for each supported FreeRTOS system call. */
    extern UBaseType_t uxSystemCallImplementations[NUM_SYSTEM_CALLS];

    /* Get the MPU settings stored in the current task's TCB. */
    xMPU_SETTINGS * const pxMPUSettings = xTaskGetMPUSettings(NULL);

    /*
     * Reject the system call if:
     * - The current task MPU settings are unavailable.
     * - The system-call number is outside the supported range.
     * - The requested system call has no registered implementation.
     * - Another system call is already active for this task.
     * - The task system-call stack has not been initialized.
     */
    if ((pxMPUSettings == NULL) ||
        (ulSyscallNumber >= (uint32_t) NUM_SYSTEM_CALLS) ||
        (uxSystemCallImplementations[ulSyscallNumber] == (UBaseType_t) 0) ||
        (pxMPUSettings->xSystemCallStackInfo.pulTaskStack != NULL) ||
        (pxMPUSettings->xSystemCallStackInfo.pulSystemCallStack == NULL))
    {

        /* Return NULL to indicate that the system call was rejected. */
        return NULL;
    }

    /* Save the caller return address so execution can resume after the privileged system call completes. */
    pxMPUSettings->xSystemCallStackInfo.ulLinkRegisterAtSystemCallEntry = ulCallerLP;

    /*
     * Save the task stack pointer before switching to the system-call stack.
     * A non-NULL value also marks the call as active.
     */
    pxMPUSettings->xSystemCallStackInfo.pulTaskStack = (uint32_t *) ulCallerSP;

    /* Record if the hardware used padding to force the stack pointer to be double word aligned. */
    if ((ulEIPSW & portPSW_UM_MASK) == 0UL)
    {
        pxMPUSettings->ulTaskFlags = portTASK_IS_PRIVILEGED_FLAG;
    }
    else
    {
        pxMPUSettings->ulTaskFlags = 0UL;
    }

    /* Return the privileged implementation address for this system call. */
    return (void *) uxSystemCallImplementations[ulSyscallNumber];
}

/* Returns the system-call stack pointer of the current task. */
uint32_t * pulPortSystemCallGetStackTop (void)
{
    /* Get the MPU settings stored in the current task's TCB. */
    xMPU_SETTINGS * const pxMPUSettings = xTaskGetMPUSettings(NULL);

    /* Ensure that valid MPU settings are available for the current task. */
    configASSERT(pxMPUSettings != NULL);

    /* Ensure that the system-call stack has been initialized. */
    configASSERT(pxMPUSettings->xSystemCallStackInfo.pulSystemCallStack != NULL);

    /* Return the stack used while running a privileged system call. */
    return pxMPUSettings->xSystemCallStackInfo.pulSystemCallStack;
}

/* Returns the saved return address of the system-call caller. */
uint32_t ulPortSystemCallGetCallerLP (void)
{
    /* Get the MPU settings stored in the current task's TCB. */
    xMPU_SETTINGS * const pxMPUSettings = xTaskGetMPUSettings(NULL);

    /* Ensure that valid MPU settings are available for the current task. */
    configASSERT(pxMPUSettings != NULL);

    /* Clear the saved task stack pointer to mark the system call as inactive. */
    pxMPUSettings->xSystemCallStackInfo.pulTaskStack = NULL;

    /* Return the address used to resume the original caller. */
    return pxMPUSettings->xSystemCallStackInfo.ulLinkRegisterAtSystemCallEntry;
}

/* Returns the saved task stack pointer and clears the active system-call state. */
uint32_t * pulPortSystemCallGetCallerSPAndClear (void)
{
    /* Get the MPU settings stored in the current task's TCB. */
    xMPU_SETTINGS * const pxMPUSettings = xTaskGetMPUSettings(NULL);

    uint32_t * pulCallerSP;

    /* Ensure that valid MPU settings are available for the current task. */
    configASSERT(pxMPUSettings != NULL);

    /* Get the task stack pointer saved when the system call started. */
    pulCallerSP = pxMPUSettings->xSystemCallStackInfo.pulTaskStack;

    /* Ensure that a system call is currently active. */
    configASSERT(pulCallerSP != NULL);

    /* Clear the saved task stack pointer to mark the system call as inactive. */
    pxMPUSettings->xSystemCallStackInfo.pulTaskStack = NULL;

    /* Return the stack pointer used to resume the original task. */
    return pulCallerSP;
}

/* Converts the enabled User-mode permissions in MPAT to FreeRTOS access flags. */
static uint32_t prvGetRegionAccessPermissions (uint32_t ulMPAT)
{
    /* Start with no access permissions. */
    uint32_t ulPermissions = 0UL;

    /* A disabled MPU region does not grant any access permission. */
    if ((ulMPAT & portMPU_REGION_ENABLE) == 0UL)
    {
        return 0UL;
    }

    /* Grant FreeRTOS read access when User-mode read access is enabled. */
    if ((ulMPAT & RH850_MPU_MPAT_UR_EN) != 0UL)
    {
        ulPermissions |= tskMPU_READ_PERMISSION;
    }

    /* Grant FreeRTOS write access when User-mode write access is enabled. */
    if ((ulMPAT & RH850_MPU_MPAT_UW_EN) != 0UL)
    {
        ulPermissions |= tskMPU_WRITE_PERMISSION;
    }

    /* Return the FreeRTOS permissions provided by this MPU region. */
    return ulPermissions;
}

/*
 * Get the privilege level assigned to the current task.
 * Read the privilege flag from the task's MPU settings.
 * Treat the task as privileged when the MPU settings are not available.
 */
BaseType_t xPortIsTaskPrivileged (void)
{
    /* Get the MPU settings stored in the current task's TCB. */
    const xMPU_SETTINGS * const pxMPUSettings = xTaskGetMPUSettings(NULL);

    /* Return privileged when the current task has no MPU settings. */
    if (pxMPUSettings == NULL)
    {
        return pdTRUE;
    }

    /* Return pdTRUE when the task privilege flag is set. */
    return ((pxMPUSettings->ulTaskFlags & portTASK_IS_PRIVILEGED_FLAG) != 0UL) ? pdTRUE : pdFALSE;
}

/* Checks whether the current task can access the entire buffer. */
BaseType_t xPortIsAuthorizedToAccessBuffer (const void * pvBuffer, uint32_t ulBufferLength, uint32_t ulAccessRequested)
{
    /* Allow access before the scheduler starts or for a privileged task. */
    if ((xSchedulerRunning == pdFALSE) || (portIS_TASK_PRIVILEGED() == pdTRUE))
    {
        return pdTRUE;
    }

    /* A zero-length buffer does not access any memory. */
    if (ulBufferLength == 0UL)
    {
        return pdTRUE;
    }

    /* Reject a NULL buffer or a range that exceeds the 32-bit address space. */
    if ((pvBuffer == NULL) ||
        portADD_UINT32_WILL_OVERFLOW((uint32_t) pvBuffer, ulBufferLength - 1UL))
    {
        return pdFALSE;
    }

    /* Calculate the inclusive start and end addresses of the buffer. */
    uint32_t const ulStart = (uint32_t) pvBuffer;
    uint32_t const ulEnd   = ulStart + ulBufferLength - 1UL;

    /* Get the MPU settings stored in the current task's TCB. */
    const xMPU_SETTINGS * const pxSettings = xTaskGetMPUSettings(NULL);

    /* Deny access if the current task has no valid MPU settings. */
    if (pxSettings == NULL)
    {
        return pdFALSE;
    }

    /*
     * Check whether one enabled task MPU region contains the entire buffer and
     * provides all requested access permissions.
     */
    for (uint32_t ulRegion = 0UL; ulRegion < portTOTAL_NUM_REGIONS; ulRegion++)
    {
        /* Get the current task MPU region settings. */
        const MPURegionSettings_t * const pxRegion = &pxSettings->xRegionsSettings[ulRegion];

        /* Convert the region MPAT bits to FreeRTOS access flags. */
        uint32_t const ulPermissions = prvGetRegionAccessPermissions(pxRegion->ulMPAT);

        /*
         * Grant access only when the entire buffer is inside one MPU region and
         * all requested permissions are allowed.
         */
        if (portIS_ADDRESS_WITHIN_RANGE(ulStart, pxRegion->ulMPLA, pxRegion->ulMPUA) &&
            portIS_ADDRESS_WITHIN_RANGE(ulEnd, pxRegion->ulMPLA, pxRegion->ulMPUA) &&
            portIS_AUTHORIZED(ulAccessRequested, ulPermissions))
        {
            return pdTRUE;
        }
    }

    /* Deny access when no task MPU region satisfies the request. */
    return pdFALSE;
}

  #if (configENABLE_ACCESS_CONTROL_LIST == 1)

/* Checks whether the current task ACL allows access to a kernel object. */
BaseType_t xPortIsAuthorizedToAccessKernelObject (int32_t lObjectIndex)
{
    /* Allow access before the scheduler starts or for a privileged task. */
    if ((xSchedulerRunning == pdFALSE) || (portIS_TASK_PRIVILEGED() == pdTRUE))
    {
        return pdTRUE;
    }

    /* Reject an invalid or out-of-range kernel object index. */
    if ((lObjectIndex < 0) ||
        ((uint32_t) lObjectIndex >= configPROTECTED_KERNEL_OBJECT_POOL_SIZE))
    {
        return pdFALSE;
    }

    /* Get the MPU settings stored in the current task's TCB. */
    const xMPU_SETTINGS * const pxSettings = xTaskGetMPUSettings(NULL);

    /* Deny access if the current task has no valid MPU settings. */
    if (pxSettings == NULL)
    {
        return pdFALSE;
    }

    /* Find the ACL word and bit assigned to the requested kernel object. */
    uint32_t const ulWord = (uint32_t) lObjectIndex / portACL_ENTRY_SIZE_BITS;
    uint32_t const ulBit  = (uint32_t) lObjectIndex % portACL_ENTRY_SIZE_BITS;

    /* Allow access when the object's bit is set in the current task ACL. */
    return (BaseType_t) ((pxSettings->ulAccessControlList[ulWord] & (1UL << ulBit)) != 0UL);
}

  #else

/* Allows access to all kernel objects when ACL support is disabled. */
BaseType_t xPortIsAuthorizedToAccessKernelObject (int32_t lObjectIndex)
{
    /* The object index is not used when ACL checking is disabled. */
    (void) lObjectIndex;

    return pdTRUE;
}

  #endif                               /* configENABLE_ACCESS_CONTROL_LIST == 1 */

 #endif                                /* configUSE_MPU_WRAPPERS_V1 == 0 */
#endif                                 /* configENABLE_MPU == 1 */

/*-----------------------------------------------------------*/

#if (configNUMBER_OF_CORES > 1)

 #if (configNUMBER_OF_CORES > 7)
  #error \
    "xIPIRNotifyValues/xEIC1RegisterAddresses only cover PE0-PE6; extend both tables before raising configNUMBER_OF_CORES."
 #endif

void vPortEIC1 (void)
{
    /* Lookup table for IPIR notification values per Core. */
    static const uint8_t xIPIRNotifyValues[] =
    {
        IPIR_PE0_NOTIFY_CORES_IN_SMP,
        IPIR_PE1_NOTIFY_CORES_IN_SMP,
        IPIR_PE2_NOTIFY_CORES_IN_SMP,
        IPIR_PE3_NOTIFY_CORES_IN_SMP,
        IPIR_PE4_NOTIFY_CORES_IN_SMP,
        IPIR_PE5_NOTIFY_CORES_IN_SMP,
        IPIR_PE6_NOTIFY_CORES_IN_SMP
    };

    BaseType_t xCurrentCore = xPortGET_CORE_ID();

    /* Configure IPIR for the current core within the configured core range. */
    if ((xCurrentCore >= CORE_PE0) && (xCurrentCore < configNUMBER_OF_CORES))
    {
        /* Clear any pending IPIR flags. */
        portIPI1FCLRS_REGISTER = (uint8_t) IPI1FCLRS_CLEAR;

        /* Enable the IPIR receive interrupt for the corresponding core. */
        portIPI1ENS_REGISTER = xIPIRNotifyValues[xCurrentCore];
    }
}

void vSetupEIC1 (void)
{
    /* Lookup table for EIC1 register addresses per Core. */
    static const uint32_t xEIC1RegisterAddresses[] =
    {
        portPE0_EIC1_ADDR,             /* PE0 EIC1 base address. */
        portPE1_EIC1_ADDR,             /* PE1 EIC1 base address. */
        portPE2_EIC1_ADDR,             /* PE2 EIC1 base address. */
        portPE3_EIC1_ADDR,             /* PE3 EIC1 base address. */
        portPE4_EIC1_ADDR,             /* PE4 EIC1 base address. */
        portPE5_EIC1_ADDR,             /* PE5 EIC1 base address. */
        portPE6_EIC1_ADDR              /* PE6 EIC1 base address. */
    };

    BaseType_t xCurrentCore = xPortGET_CORE_ID();

    /* Configure EIC1 for the current core within the configured core range. */
    if ((xCurrentCore >= CORE_PE0) && (xCurrentCore < configNUMBER_OF_CORES))
    {
        /* Get the base address of EIC1 corresponding to the current PEn. */
        volatile uint16_t * portPEn_EIC1_REGISTER;
        portPEn_EIC1_REGISTER = (volatile uint16_t *) xEIC1RegisterAddresses[xCurrentCore];

        /* Initialize interrupt vector method and enable interrupt. */
        *portPEn_EIC1_REGISTER = PEn_EIC1_TAB_REF;

        /* Dummy read and sync. */
        BSP_INT_IOREG_DUMMY_READ_SYNCP((uint32_t) portPEn_EIC1_REGISTER);
    }
}

void vPortIPIRClearRequest (void)
{
    uint8_t IPInFLGValue = portIPI1FLGS_REGISTER;

    /* Clear IPI requests from requested PEs. */
    portIPI1FCLRS_REGISTER = IPInFLGValue;
}

void vPortYieldCore (uint32_t xCoreID)
{
    /* Check if we need to yield on a different core */
    if (xCoreID != xPortGET_CORE_ID())
    {
        /* Inter-processor interrupt generates an interrupt request by
         * writing the corresponding to applicable bits of PEs. The interrupt
         * should be enabled by application in  corresponding cores
         * including PSW.ID (EI instruction) and interrupt control setting
         * for ICIPIRn channel (interrupt mask, vector method)
         */
        portIPI1REQS_REGISTER = (uint8_t) (1U << xCoreID);
        SYNCP();
    }
    else
    {
        /* Yielding current core */
        vPortYield();
    }
}

/*-----------------------------------------------------------*/

/*
 * Handler for inter-processor interrupt in second cores. The interrupt is
 * triggered by portYIELD_CORE(). vTaskSwitchContext() is invoked to switch tasks
 */
void vPortIPIHandler (void)
{
    /* In case of multicore with SMP,  xTaskIncrementTick is required to
     * called in critical section to avoid conflict resource as this function
     * could be called by xTaskResumeAll() from any cores. */
 #if (configNUMBER_OF_CORES > 1)
    BaseType_t xSavedInterruptStatus;
    xSavedInterruptStatus = portENTER_CRITICAL_FROM_ISR();
 #endif
    {
        BaseType_t xCurrentCore = xPortGET_CORE_ID();

        /* 1st execution starts 1st task, TaskSwitchContext is not executed */
        if (PORT_SCHEDULER_STARTFIRSTTASK != xPortScheduleStatus[xCurrentCore])
        {
            xPortScheduleStatus[xCurrentCore] = PORT_SCHEDULER_TASKSWITCH;
        }

        vPortIPIRClearRequest();
    }
 #if (configNUMBER_OF_CORES > 1)
    portEXIT_CRITICAL_FROM_ISR(xSavedInterruptStatus);
 #endif
}

/*-----------------------------------------------------------*/

#endif                                 /* (configNUMBER_OF_CORES > 1) */

void vPortTickISR (void)
{
    /* In case of multicore with SMP,  xTaskIncrementTick is required to
     * called in critical section to avoid conflict resource as this function
     * could be called by xTaskResumeAll() from any cores. */
#if (configNUMBER_OF_CORES > 1)
    BaseType_t xSavedInterruptStatus;

    xSavedInterruptStatus = portENTER_CRITICAL_FROM_ISR();
#endif
    {
        /* Increment the RTOS tick. */
        if (xTaskIncrementTick() != pdFALSE)
        {
            /* Pend a context switch. */
            xPortScheduleStatus[xPortGET_CORE_ID()] = PORT_SCHEDULER_TASKSWITCH;
        }
    }
#if (configNUMBER_OF_CORES > 1)
    portEXIT_CRITICAL_FROM_ISR(xSavedInterruptStatus);
#endif
}

/*-----------------------------------------------------------*/

static void prvSetupTimerInterrupt (void)
{
    volatile uint16_t * pulOSTMIntReg;

    /* Interrupt configuration for OSTM Timer */
    pulOSTMIntReg  = (volatile uint16_t *) portOSTM_EIC_ADDR;
    *pulOSTMIntReg = (portINT_TABLE_VECTOR | configTIMER_INT_PRIORITY);

    /* Dummy read and sync. */
    BSP_INT_IOREG_DUMMY_READ_SYNCP((uint32_t) pulOSTMIntReg);

    /* Set OSTM0 control setting */
    *((volatile uint32_t *) portOSTMCTL_ADDR) =
        (portOSTM_INTERRUPT_ENABLE | portOSTM_MODE_INTERVAL_TIMER | portOSTM_START_INTERRUPT_DISABLE);
    *((volatile uint32_t *) portOSTMCMP_ADDR) = ((configTIMER_CLOCK_HZ / configTICK_RATE_HZ)) - 1;

    /* Enable OSTM0 operation */
    *((volatile uint32_t *) portOSTMTS_ADDR) = portOSTM_COUNTER_START;
}

/*-----------------------------------------------------------*/

#if (configNUMBER_OF_CORES > 1)

/*
 * These functions implement spin-lock mechanism among cores using hardware
 * exclusive control with atomic access by CLR1 and SET1 instruction.
 * Nesting calls to these APIs are possible.
 */
 #if defined(__CCRH__)
  #pragma inline_asm prvExclusiveLock
static void prvExclusiveLock (BaseType_t xBitPosition)
{
    /* No problem with r20, CCRH does not required to restore same value
     * before and after function call. */
    push r20
        mov     # _g_mev_rtos_cpusync_address, r20

    /* r6 is xBitPosition */
Lock:   set1 r6, [r20]
    bz Lock_success
    snooze
    br Lock
Lock_success:
    pop r20
}

/*-----------------------------------------------------------*/

  #pragma inline_asm prvExclusiveRelease
static void prvExclusiveRelease (BaseType_t xBitPosition)
{
    push r20
        mov     # _g_mev_rtos_cpusync_address, r20

    /* r6 is xBitPosition */
    clr1 r6, [r20]
    pop r20
}

 #elif defined(__ghs__) || defined(__ICCRH850__) || (defined(__HIGHTEC__) && defined(__clang__))
extern uint32_t g_mev_rtos_cpusync_address;

__STATIC_FORCEINLINE void prvExclusiveLock (BaseType_t xBitPosition)
{
    __ASM volatile (
        "_L_ExclusiveLock_Lock_Loop:                                \n"
        "    set1       %0, [%1]                                    \n" /* try to set the bit; Z = original bit value */
        "    bz         _L_ExclusiveLock_Lock_Success               \n" /* Z = 1 => bit was 0 => lock acquired */
        "                                                           \n"
        "_L_ExclusiveLock_Lock_Wait:                                \n"
        "    snooze                                                 \n"
        "    br         _L_ExclusiveLock_Lock_Loop                  \n"
        "                                                           \n"
        "_L_ExclusiveLock_Lock_Success:                             \n"
        :
        : "r" (xBitPosition), "r" (&g_mev_rtos_cpusync_address)
        : "memory"
        );
}

/*-----------------------------------------------------------*/

__STATIC_FORCEINLINE void prvExclusiveRelease (BaseType_t xBitPosition)
{
    __ASM volatile (
        "    clr1       %0, [%1]                                    \n" /* release the lock */
        :
        : "r" (xBitPosition), "r" (&g_mev_rtos_cpusync_address)
        : "memory"
        );
}

 #endif

/*-----------------------------------------------------------*/

void vPortRecursiveLockAcquire (BaseType_t xCoreID, BaseType_t xFromIsr)
{
    BaseType_t xSavedInterruptStatus;
    BaseType_t xBitPosition = (xFromIsr == pdTRUE);

    xSavedInterruptStatus = portSET_INTERRUPT_MASK_FROM_ISR();

    if (uxLockNesting[xCoreID][xBitPosition] == 0)
    {
        prvExclusiveLock(xBitPosition);
    }

    uxLockNesting[xCoreID][xBitPosition]++;
    portCLEAR_INTERRUPT_MASK_FROM_ISR(xSavedInterruptStatus);
}

void vPortRecursiveLockRelease (BaseType_t xCoreID, BaseType_t xFromIsr)
{
    BaseType_t xSavedInterruptStatus;
    BaseType_t xBitPosition = (xFromIsr == pdTRUE);

    xSavedInterruptStatus = portSET_INTERRUPT_MASK_FROM_ISR();

    /* Sync memory */
    portSYNCM();

    /* Error check whether vPortRecursiveLockRelease() is not called in
     * pair with vPortRecursiveLockAcquire() */
    configASSERT((uxLockNesting[xCoreID][xBitPosition] > 0));
    uxLockNesting[xCoreID][xBitPosition]--;

    if (uxLockNesting[xCoreID][xBitPosition] == 0)
    {
        prvExclusiveRelease(xBitPosition);
    }

    portCLEAR_INTERRUPT_MASK_FROM_ISR(xSavedInterruptStatus);
}

/*-----------------------------------------------------------*/

#endif                                 /* (configNUMBER_OF_CORES > 1) */
