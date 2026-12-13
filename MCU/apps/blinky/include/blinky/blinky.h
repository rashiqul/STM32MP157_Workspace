/**
 * @file    blinky.h
 * @brief   Blinky feature: LED7 heartbeat, 1 s ON / 1 s OFF.
 *
 * Called from the platform task layer (platform/.../src/app_tasks.c):
 * blinky_init() once from app_init(), blinky_run() from a periodic task.
 */
#ifndef BLINKY_BLINKY_H
#define BLINKY_BLINKY_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Initialise LED7 and the blink pattern. @return false on failure. */
bool blinky_init(void);

/**
 * @brief Drive LED7 for the current time. Call periodically (it runs in the 1000 ms task).
 * @param now_ms  current time in milliseconds (wrap-around safe)
 */
void blinky_run(uint32_t now_ms);

#ifdef __cplusplus
}
#endif

#endif /* BLINKY_BLINKY_H */
