/**
 * @file    app_tasks.c
 * @brief   Blinky application hooks for the fixed-rate scheduler.
 *
 * Each hook is called once per period from its own FreeRTOS task (see rtos/scheduler.h).
 * Shorter period = higher priority, so keep fast hooks short and never block in them.
 *
 *   app_task_1ms     1 ms   priority 4 (highest)
 *   app_task_20ms   20 ms   priority 3
 *   app_task_100ms 100 ms   priority 2
 *   app_task_1000ms   1 s   priority 1   LED7 (orange, PH7): 1 s ON / 1 s OFF
 */
#include "app_tasks.h"

#include "FreeRTOS.h"
#include "task.h"

#include "heartbeat/heartbeat.h"
#include "rtos/scheduler.h"
#include "stm32mp15xx_disco.h"

#define BLINK_LED    LED7 /* orange, PH7 — not used by Linux on DK1/DK2 */
#define BLINK_ON_MS  1000U
#define BLINK_OFF_MS 1000U

static heartbeat_t blink;

bool app_init(void)
{
    if (BSP_LED_Init(BLINK_LED) != BSP_ERROR_NONE) {
        return false;
    }
    /* Starts in the ON phase; the 1000 ms task is released at t = 0, 1000, 2000 ms... */
    return heartbeat_init(&blink, BLINK_ON_MS, BLINK_OFF_MS, 0U);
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
    const uint32_t now_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);

    if (heartbeat_update(&blink, now_ms)) {
        (void)BSP_LED_On(BLINK_LED);
    } else {
        (void)BSP_LED_Off(BLINK_LED);
    }
}
