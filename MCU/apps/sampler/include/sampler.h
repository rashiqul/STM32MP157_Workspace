/**
 * @file    sampler.h
 * @brief   Sampler feature: samples data every 100 ms and sends it to Linux over RPMsg (VIRT_UART).
 */

#ifndef SAMPLER_SAMPLER_H
#define SAMPLER_SAMPLER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Initialise the sampler. @return false on failure. */
bool sampler_init(void);
/**
 * @brief Run the sampler: handle RPMsg and send one frame of sampled data.
 * @param now_ms  current time in milliseconds (wrap-around safe)
 */         
void sampler_run(uint32_t now_ms);// from app_task_100ms(): handle RPMsg, then send one frame

#ifdef __cplusplus
}
#endif

#endif // SAMPLER_SAMPLER_H