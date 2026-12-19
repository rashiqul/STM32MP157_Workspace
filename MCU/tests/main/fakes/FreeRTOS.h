/**
 * @file    FreeRTOS.h
 * @brief   Host fake of the FreeRTOS kernel header, covering what platform/.../src/app_tasks.c
 *          uses, for unit tests. 1 kHz tick, as configured in rtos/include/FreeRTOSConfig.h.
 */
#ifndef FAKE_FREERTOS_H
#define FAKE_FREERTOS_H

#include <stdint.h>

typedef uint32_t TickType_t;

#define portTICK_PERIOD_MS ((TickType_t)1)

#endif /* FAKE_FREERTOS_H */
