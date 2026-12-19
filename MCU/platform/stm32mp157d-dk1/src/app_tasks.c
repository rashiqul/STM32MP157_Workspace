/**
 * @file    app_tasks.c
 * @brief   Task layer: wires the feature modules in MCU/apps into the fixed-rate scheduler.
 *
 * Each hook is called once per period from its own FreeRTOS task (see rtos/scheduler.h).
 * Shorter period = higher priority, so keep fast hooks short and never block in them.
 *
 *   app_task_1ms      1 ms    priority 4   
 *   app_task_20ms     20 ms   priority 3
 *   app_task_100ms    100 ms  priority 2  sampler
 *   app_task_1000ms   1 s     priority 1  blinky
 */

#ifdef __cplusplus
extern "C"{
#endif

/*************************************************************************************************
 *                 Includes
 ************************************************************************************************/
#include "app_tasks.h"

#include "FreeRTOS.h"
#include "task.h"

#include "blinky.h"
#include "sampler.h"
#include "rtos/scheduler.h"

/*************************************************************************************************
 *                 Function Definitions
 ************************************************************************************************/
/*-----------------------------------------------------------------------------------------------
 *
 * FUNCTION NAME: now_ms
 *
 * FUNCTION ARGUMENTS:
 * void
 *
 * RETURN VALUE:
 * uint32_t
 *
 * FUNCTION DESCRIPTION AND RESTRICTIONS:
 * Returns the current time in milliseconds since the scheduler started.
 *
 *----------------------------------------------------------------------------------------------*/
static uint32_t now_ms(void)
{
    return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
}

/*-----------------------------------------------------------------------------------------------
 *
 * FUNCTION NAME: app_init
 *
 * FUNCTION ARGUMENTS:
 * void
 *
 * RETURN VALUE:
 * void
 *
 * FUNCTION DESCRIPTION AND RESTRICTIONS:
 * Initializes the application modules.
 *
 *----------------------------------------------------------------------------------------------*/
bool app_init(void)
{
    uint8_t init_status = 0; /* Bitmask for initialization status */
    
    /* Initialize application modules and update init_status bitmask */
    init_status |= blinky_init()  ? 1 : 0;
    init_status |= sampler_init() ? 2 : 0;

    return (init_status == 3);
}

/*-----------------------------------------------------------------------------------------------
 *
 * FUNCTION NAME: app_task_1ms
 *
 * FUNCTION ARGUMENTS:
 * void
 *
 * RETURN VALUE:
 * void
 *
 * FUNCTION DESCRIPTION AND RESTRICTIONS:
 * RTOS task that runs every 1 ms.
 *
 *----------------------------------------------------------------------------------------------*/
void app_task_1ms(void)
{

}

/*-----------------------------------------------------------------------------------------------
 *
 * FUNCTION NAME: app_task_20ms
 *
 * FUNCTION ARGUMENTS:
 * void
 *
 * RETURN VALUE:
 * void
 *
 * FUNCTION DESCRIPTION AND RESTRICTIONS:
 * RTOS task that runs every 20 ms.
 *
 *----------------------------------------------------------------------------------------------*/
void app_task_20ms(void)
{

}

/*-----------------------------------------------------------------------------------------------
 *
 * FUNCTION NAME: app_task_100ms
 *
 * FUNCTION ARGUMENTS:
 * void
 *
 * RETURN VALUE:
 * void
 *
 * FUNCTION DESCRIPTION AND RESTRICTIONS:
 * RTOS task that runs every 100 ms.
 *
 *----------------------------------------------------------------------------------------------*/
void app_task_100ms(void)
{
    /* Sample and send data to Linux over RPMsg (VIRT_UART) */
    sampler_run(now_ms());
}

/*-----------------------------------------------------------------------------------------------
 *
 * FUNCTION NAME: app_task_1000ms
 *
 * FUNCTION ARGUMENTS:
 * void
 *
 * RETURN VALUE:
 * void
 *
 * FUNCTION DESCRIPTION AND RESTRICTIONS:
 * RTOS task that runs every 1000 ms.
 *
 *----------------------------------------------------------------------------------------------*/
void app_task_1000ms(void)
{
    /* Blink RED LED on board */
    blinky_run(now_ms());
}

#ifdef __cplusplus
}
#endif
