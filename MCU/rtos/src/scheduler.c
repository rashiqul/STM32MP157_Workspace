/**
 * @file    scheduler.c
 * @brief   Fixed-rate preemptive task framework on FreeRTOS (see scheduler.h).
 */
#include "rtos/scheduler.h"

#include "FreeRTOS.h"
#include "task.h"

#define STACK_WORDS_1MS    (512U)
#define STACK_WORDS_20MS   (512U)
#define STACK_WORDS_100MS  (512U)
#define STACK_WORDS_1000MS (512U)

typedef struct {
    const char *name;
    TickType_t period;
    UBaseType_t priority;
    void (*hook)(void);
    StackType_t *stack;
    uint32_t stack_words;
} sched_task_cfg_t;

/* --- Weak default hooks -------------------------------------------------------- */
__attribute__((weak)) void app_task_1ms(void) {}
__attribute__((weak)) void app_task_20ms(void) {}
__attribute__((weak)) void app_task_100ms(void) {}
__attribute__((weak)) void app_task_1000ms(void) {}

/* --- Static task storage ----------------------------------------------------------- */
static StackType_t stack_1ms[STACK_WORDS_1MS];
static StackType_t stack_20ms[STACK_WORDS_20MS];
static StackType_t stack_100ms[STACK_WORDS_100MS];
static StackType_t stack_1000ms[STACK_WORDS_1000MS];
static StaticTask_t tcb[SCHED_TASK_COUNT];
static volatile uint32_t overruns[SCHED_TASK_COUNT];

static const sched_task_cfg_t task_cfg[SCHED_TASK_COUNT] = {
    [SCHED_TASK_1MS]    = {"T1ms",    pdMS_TO_TICKS(1),    tskIDLE_PRIORITY + 4, app_task_1ms,    stack_1ms,    STACK_WORDS_1MS},
    [SCHED_TASK_20MS]   = {"T20ms",   pdMS_TO_TICKS(20),   tskIDLE_PRIORITY + 3, app_task_20ms,   stack_20ms,   STACK_WORDS_20MS},
    [SCHED_TASK_100MS]  = {"T100ms",  pdMS_TO_TICKS(100),  tskIDLE_PRIORITY + 2, app_task_100ms,  stack_100ms,  STACK_WORDS_100MS},
    [SCHED_TASK_1000MS] = {"T1000ms", pdMS_TO_TICKS(1000), tskIDLE_PRIORITY + 1, app_task_1000ms, stack_1000ms, STACK_WORDS_1000MS},
};

static void periodic_task(void *arg)
{
    const sched_task_id_t id = (sched_task_id_t)(uintptr_t)arg;
    const sched_task_cfg_t *cfg = &task_cfg[id];
    TickType_t next_release = xTaskGetTickCount();

    for (;;) {
        cfg->hook();
        /* pdFALSE: the next release time had already passed -> deadline miss. */
        if (xTaskDelayUntil(&next_release, cfg->period) == pdFALSE) {
            overruns[id]++;
        }
    }
}

void scheduler_start(void)
{
    for (uint32_t i = 0U; i < (uint32_t)SCHED_TASK_COUNT; i++) {
        const sched_task_cfg_t *cfg = &task_cfg[i];
        TaskHandle_t handle = xTaskCreateStatic(periodic_task, cfg->name, cfg->stack_words,
                                                (void *)(uintptr_t)i, cfg->priority,
                                                cfg->stack, &tcb[i]);
        configASSERT(handle != NULL);
    }

    vTaskStartScheduler();

    /* Only reached if the idle task could not be created. */
    configASSERT(0);
    for (;;) {
    }
}

uint32_t scheduler_overruns(sched_task_id_t id)
{
    return ((uint32_t)id < (uint32_t)SCHED_TASK_COUNT) ? overruns[id] : 0U;
}
