/**
 * @file    heartbeat.h
 * @brief   Hardware-independent LED heartbeat pattern generator.
 *
 * Pure logic, no HAL dependency: builds for the Cortex-M4 firmware and for the
 * x64 host (unit tests, coverage, sanitizers).
 */
#ifndef HEARTBEAT_HEARTBEAT_H
#define HEARTBEAT_HEARTBEAT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t on_ms;    /**< LED on duration per period */
    uint32_t off_ms;   /**< LED off duration per period */
    uint32_t start_ms; /**< timestamp of the current phase start */
    bool led_on;       /**< current output state */
} heartbeat_t;

/**
 * @brief Initialise a heartbeat. A zero on_ms keeps the LED off, a zero off_ms keeps it on.
 * @return false if @p hb is NULL or both durations are zero.
 */
bool heartbeat_init(heartbeat_t *hb, uint32_t on_ms, uint32_t off_ms, uint32_t now_ms);

/**
 * @brief Advance the pattern to @p now_ms (wrap-around safe).
 * @return the LED state the caller should apply.
 */
bool heartbeat_update(heartbeat_t *hb, uint32_t now_ms);

#ifdef __cplusplus
}
#endif

#endif /* HEARTBEAT_HEARTBEAT_H */
