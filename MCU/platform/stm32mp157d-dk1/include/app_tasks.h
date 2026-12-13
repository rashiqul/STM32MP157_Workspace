/**
 * @file    app_tasks.h
 * @brief   Task layer: one-time init of all feature modules, called before the scheduler starts.
 */
#ifndef APP_TASKS_H
#define APP_TASKS_H

#include <stdbool.h>

/** Initialise every feature module. @return false on failure. */
bool app_init(void);

#endif /* APP_TASKS_H */
