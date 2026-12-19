/**
 * @file    app_tasks.h
 * @brief   Task layer: one-time init of all feature modules, called before the scheduler starts.
 */
#ifndef APP_TASKS_H
#define APP_TASKS_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Initialise every feature module. @return false on failure. */
bool app_init(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_TASKS_H */
