/**
 * @file    heartbeat.c
 * @brief   Hardware-independent LED heartbeat pattern generator.
 */
#include "heartbeat/heartbeat.h"

#include <stddef.h>

bool heartbeat_init(heartbeat_t *hb, uint32_t on_ms, uint32_t off_ms, uint32_t now_ms)
{
    if (hb == NULL || (on_ms == 0U && off_ms == 0U)) {
        return false;
    }
    hb->on_ms = on_ms;
    hb->off_ms = off_ms;
    hb->start_ms = now_ms;
    hb->led_on = (on_ms != 0U);
    return true;
}

bool heartbeat_update(heartbeat_t *hb, uint32_t now_ms)
{
    if (hb == NULL) {
        return false;
    }
    if (hb->on_ms == 0U || hb->off_ms == 0U) {
        return hb->led_on; /* constant output */
    }

    /* Unsigned subtraction keeps this correct across the 32-bit tick wrap. */
    uint32_t phase_ms = hb->led_on ? hb->on_ms : hb->off_ms;
    while ((uint32_t)(now_ms - hb->start_ms) >= phase_ms) {
        hb->start_ms += phase_ms;
        hb->led_on = !hb->led_on;
        phase_ms = hb->led_on ? hb->on_ms : hb->off_ms;
    }
    return hb->led_on;
}
