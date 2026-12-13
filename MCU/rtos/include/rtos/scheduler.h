/**
 * @file    scheduler.h
 * @brief   Fixed-rate preemptive task framework on FreeRTOS.
 *
 * Four periodic tasks with rate-monotonic priorities (shorter period = higher priority):
 *
 *   task      period   priority   hook
 *   -------   ------   --------   -------------------
 *   T1ms        1 ms   4          app_task_1ms()
 *   T20ms      20 ms   3          app_task_20ms()
 *   T100ms    100 ms   2          app_task_100ms()
 *   T1000ms  1000 ms   1          app_task_1000ms()
 *
 * Applications implement only the hooks they need; the others default to empty
 * (weak) functions. Each task runs its hook, then blocks until its next release time
 * with xTaskDelayUntil(), so periods do not drift with execution time.
 */
#ifndef RTOS_SCHEDULER_H
#define RTOS_SCHEDULER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SCHED_TASK_1MS = 0,
    SCHED_TASK_20MS,
    SCHED_TASK_100MS,
    SCHED_TASK_1000MS,
    SCHED_TASK_COUNT
} sched_task_id_t;

/** Application hooks (weak, empty by default). Called from task context. */
void app_task_1ms(void);
void app_task_20ms(void);
void app_task_100ms(void);
void app_task_1000ms(void);

/** Create the periodic tasks and start the kernel. Never returns. */
void scheduler_start(void) __attribute__((noreturn));

/** Number of releases where the task overran its period (deadline miss). */
uint32_t scheduler_overruns(sched_task_id_t id);

#ifdef __cplusplus
}
#endif

#endif /* RTOS_SCHEDULER_H */
