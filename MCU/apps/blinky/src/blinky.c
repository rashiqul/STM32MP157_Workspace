/**
 * @file    blinky.c
 * @brief   Blinky feature: LED7 (orange, PH7) heartbeat, 1 s ON / 1 s OFF.
 *
 * The pattern logic is the hardware-independent libs/heartbeat (unit-tested on x64);
 * this module only binds it to the board LED.
 */
#include "blinky/blinky.h"

#include "heartbeat/heartbeat.h"
#include "stm32mp15xx_disco.h"

#define BLINK_LED    LED7 /* orange, PH7: not used by Linux on DK1/DK2 */
#define BLINK_ON_MS  1000U
#define BLINK_OFF_MS 1000U

static heartbeat_t blink;

bool blinky_init(void)
{
    if (BSP_LED_Init(BLINK_LED) != BSP_ERROR_NONE) {
        return false;
    }
    /* Starts in the ON phase at t = 0. */
    return heartbeat_init(&blink, BLINK_ON_MS, BLINK_OFF_MS, 0U);
}

void blinky_run(uint32_t now_ms)
{
    if (heartbeat_update(&blink, now_ms)) {
        (void)BSP_LED_On(BLINK_LED);
    } else {
        (void)BSP_LED_Off(BLINK_LED);
    }
}
