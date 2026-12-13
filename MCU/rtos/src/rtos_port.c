/**
 * @file    rtos_port.c
 * @brief   FreeRTOS integration for the STM32MP157 Cortex-M4:
 *          shared SysTick, static kernel task memory, and fault hooks.
 */
#include "FreeRTOS.h"
#include "task.h"

#include "stm32mp1xx_hal.h"

/* Provided by the FreeRTOS ARM_CM4F port. */
extern void xPortSysTickHandler(void);
void SysTick_Handler(void); /* CMSIS vector, see startup_stm32mp15xx.s */

/**
 * SysTick at 1 kHz drives both time bases:
 *  - HAL_IncTick(): HAL_GetTick()/HAL_Delay() and HAL timeouts, before and after the
 *    scheduler starts.
 *  - xPortSysTickHandler(): the kernel tick, once the scheduler is running.
 * vTaskStartScheduler() reprograms SysTick to configTICK_RATE_HZ (also 1 kHz) at the
 * lowest priority, which is what the HAL tick (TICK_INT_PRIORITY = 15) expects too.
 */
void SysTick_Handler(void)
{
    HAL_IncTick();
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
        xPortSysTickHandler();
    }
}

/* Idle task memory (configSUPPORT_STATIC_ALLOCATION = 1). */
void vApplicationGetIdleTaskMemory(StaticTask_t **tcb, StackType_t **stack, uint32_t *stack_words)
{
    static StaticTask_t idle_tcb;
    static StackType_t idle_stack[configMINIMAL_STACK_SIZE];
    *tcb = &idle_tcb;
    *stack = idle_stack;
    *stack_words = configMINIMAL_STACK_SIZE;
}

/* Fatal kernel errors: stop here so an attached debugger shows the cause. */
void rtos_assert_failed(const char *file, int line)
{
    (void)file;
    (void)line;
    taskDISABLE_INTERRUPTS();
    for (;;) {
    }
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task;
    (void)name;
    rtos_assert_failed(__FILE__, __LINE__);
}

void vApplicationMallocFailedHook(void)
{
    rtos_assert_failed(__FILE__, __LINE__);
}
