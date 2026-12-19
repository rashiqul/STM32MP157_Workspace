/**
 * @file    FreeRTOSConfig.h
 * @brief   FreeRTOS kernel configuration for the STM32MP157 Cortex-M4.
 *
 * Based on STM32CubeMP1 Applications/FreeRTOS/FreeRTOS_ThreadCreation, trimmed to the
 * native FreeRTOS API (no CMSIS-RTOS wrapper).
 *
 * Tick: SysTick at 1 kHz, shared with the HAL time base (see rtos_tick.c), so no
 * TIMx peripheral has to be assigned to the M4 in the Linux device tree.
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#if defined(__GNUC__) && !defined(__ASSEMBLER__)
#include <stdint.h>
extern uint32_t SystemCoreClock;
void rtos_assert_failed(const char *file, int line);
#endif

/* --- Scheduler ------------------------------------------------------------- */
#define configUSE_PREEMPTION                    1
#define configUSE_TIME_SLICING                  1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 1
#define configCPU_CLOCK_HZ                      (SystemCoreClock)
#define configTICK_RATE_HZ                      ((TickType_t)1000)
#define configMAX_PRIORITIES                    (8)
#define configMINIMAL_STACK_SIZE                ((uint16_t)256)
#define configMAX_TASK_NAME_LEN                 (16)
#define configUSE_16_BIT_TICKS                  0
#define configIDLE_SHOULD_YIELD                 1

/* --- Memory -------------------------------------------------------------------- */
#define configSUPPORT_STATIC_ALLOCATION  1 /* scheduler tasks are static */
#define configSUPPORT_DYNAMIC_ALLOCATION 1 /* heap_4 for application objects */
#define configTOTAL_HEAP_SIZE            ((size_t)(16U * 1024U))

/* --- Synchronisation ----------------------------------------------------------- */
#define configUSE_MUTEXES             1
#define configUSE_RECURSIVE_MUTEXES   1
#define configUSE_COUNTING_SEMAPHORES 1
#define configUSE_TASK_NOTIFICATIONS  1
#define configQUEUE_REGISTRY_SIZE     8
#define configUSE_TIMERS              0
#define configUSE_CO_ROUTINES         0

/* --- Hooks and checks ---------------------------------------------------------- */
#define configUSE_IDLE_HOOK            0
#define configUSE_TICK_HOOK            0
#define configUSE_MALLOC_FAILED_HOOK   1
#define configCHECK_FOR_STACK_OVERFLOW 2
#define configUSE_TRACE_FACILITY       1
#define configRECORD_STACK_HIGH_ADDRESS 1

#define configASSERT(x)                                 \
    do {                                                \
        if ((x) == 0) {                                 \
            rtos_assert_failed(__FILE__, __LINE__);     \
        }                                               \
    } while (0)

/* --- Optional API ------------------------------------------------------------------ */
#define INCLUDE_vTaskPrioritySet            1
#define INCLUDE_uxTaskPriorityGet           1
#define INCLUDE_vTaskDelete                 1
#define INCLUDE_vTaskSuspend                1
#define INCLUDE_xTaskDelayUntil             1
#define INCLUDE_vTaskDelay                  1
#define INCLUDE_xTaskGetSchedulerState      1
#define INCLUDE_xTaskGetCurrentTaskHandle   1
#define INCLUDE_uxTaskGetStackHighWaterMark 1
#define INCLUDE_eTaskGetState               1
#define INCLUDE_xSemaphoreGetMutexHolder    1 /* libmetal's FreeRTOS mutex (OpenAMP) */

/* --- Cortex-M4 interrupt priorities -------------------------------------------------
 * 4 priority bits on the STM32MP1 M4. ISRs that call FreeRTOS *FromISR() APIs must use
 * a priority numerically >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY (5..15).    */
#ifdef __NVIC_PRIO_BITS
#define configPRIO_BITS __NVIC_PRIO_BITS
#else
#define configPRIO_BITS 4
#endif
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY      15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5
#define configKERNEL_INTERRUPT_PRIORITY \
    (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

/* Map the port handlers onto the CMSIS vector names. SysTick_Handler is NOT mapped:
 * rtos_tick.c owns it to drive both the HAL tick and the kernel tick. */
#define vPortSVCHandler    SVC_Handler
#define xPortPendSVHandler PendSV_Handler

#endif /* FREERTOS_CONFIG_H */
