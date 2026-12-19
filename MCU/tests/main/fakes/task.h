/**
 * @file    task.h
 * @brief   Host fake of the FreeRTOS task API, covering what platform/.../src/app_tasks.c
 *          uses, for unit tests. test_app_tasks.cpp implements it on top of a gmock mock.
 */
#ifndef FAKE_TASK_H
#define FAKE_TASK_H

#include "FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

TickType_t xTaskGetTickCount(void);

#ifdef __cplusplus
}
#endif

#endif /* FAKE_TASK_H */
