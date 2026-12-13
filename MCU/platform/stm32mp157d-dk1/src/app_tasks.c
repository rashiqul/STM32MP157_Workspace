/**
 * @file    app_tasks.c
 * @brief   Task layer: wires the feature modules in MCU/apps into the fixed-rate scheduler.
 *
 * Each hook is called once per period from its own FreeRTOS task (see rtos/scheduler.h).
 * Shorter period = higher priority, so keep fast hooks short and never block in them.
 *
 *   app_task_1ms     1 ms   priority 4 (highest)
 *   app_task_20ms   20 ms   priority 3
 *   app_task_100ms 100 ms   priority 2
 *   app_task_1000ms   1 s   priority 1   blinky
 *
 * To add a feature: create MCU/apps/<feature> (a library), link it in this folder's
 * CMakeLists.txt, call its init from app_init() and its run function from a hook below.
 */
#include "app_tasks.h"

#include "FreeRTOS.h"
#include "task.h"

#include "blinky/blinky.h"
#include "rtos/scheduler.h"

static uint32_t now_ms(void)
{
    return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
}

bool app_init(void)
{
    return blinky_init();
}

void app_task_1ms(void)
{
    /* Fast control loops, sampling. Must finish well within 1 ms. */
}

void app_task_20ms(void)
{
    /* Medium-rate work: filtering, communication polling. */
}

void app_task_100ms(void)
{
    /* Slow work: state machines, monitoring. */
}

void app_task_1000ms(void)
{
    blinky_run(now_ms());
}
