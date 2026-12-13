/**
 * @file    app_tasks.h
 * @brief   Blinky application: one-time init, called before the scheduler starts.
 */
#ifndef APP_TASKS_H
#define APP_TASKS_H

#include <stdbool.h>

/** Initialise application peripherals and state. @return false on failure. */
bool app_init(void);

#endif /* APP_TASKS_H */
