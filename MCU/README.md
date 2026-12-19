# MCU (Cortex-M4, FreeRTOS)

Bare-metal firmware for the STM32MP157D-DK1 Cortex-M4. It is built with Arm GCC against the
STM32CubeMP1 HAL/BSP (vendored in `third_party/`) and runs FreeRTOS with a fixed-rate scheduler.

## Workflow

```
edit MCU/apps/<feature>  ->  just build-mcu  ->  just flash-mcu               (ST-LINK, engineering boot)
                                             ->  just flash-mcu remoteproc    (through Linux, SD boot)
                                             ->  F5 "MCU: load + debug"       (Cortex-Debug + OpenOCD)
```

| Command | What it does |
|---|---|
| `just build-mcu` | Cross-builds the firmware image -> `build_mcu/cm4-debug/bin/cm4_firmware.elf` (`BUILD_TYPE=release` for `-Os`) |
| `just attach-mcu` | Forwards the ST-LINK into WSL (run after each replug) |
| `just flash-mcu` | Loads the ELF into RAM over ST-LINK and starts it. Needs engineering boot |
| `just flash-mcu remoteproc` | Copies the ELF to `/lib/firmware` on the board and starts it through Linux remoteproc |
| `just test` / `just coverage` | Unit tests on x86 in `build_x86/host/mcu/` (`libs/`, plus the `apps/` and `platform/` code they compile against fakes) / again with gcov + ASan/UBSan, report in `build_x86/coverage/report/` |

There is one firmware image, `cm4_firmware.elf`, with every feature module in `apps/` linked in.
The M4 has no flash: in both cases the firmware runs from RAM, so it is lost at power-off.

## Layout

```
MCU/
├── apps/<feature>/              # feature modules (libraries), e.g. blinky: the application code
├── libs/<lib>/                  # hardware-independent code, built for the M4 and for x64
├── tests/                       # GoogleTest unit tests for libs/ (x64 only)
├── rtos/                        # FreeRTOSConfig.h + the 1/20/100/1000 ms scheduler
├── platform/stm32mp157d-dk1/    # the firmware image: main, task layer, IRQ handlers, MSP init,
│                                #   linker script, startup, HAL/BSP config, openocd.cfg
├── cmake/                       # Arm toolchain, STM32Cube targets, mcu_add_firmware, warnings/coverage/sanitizers, GoogleTest
└── third_party/STM32CubeMP1/    # ST package v1.7.0, vendored read-only (never edit)
```

## Writing a real-time app

The firmware is split in two:

- **`platform/stm32mp157d-dk1/`** is the firmware image itself. It holds the board files that every
  feature shares:

  | File (`src/`, headers in `include/`) | Holds |
  |---|---|
  | `main.c` | `HAL_Init`, clock setup (engineering boot only), `app_init()`, `scheduler_start()`. Rarely changes |
  | `app_tasks.c` | The task layer: `app_init()` and the periodic hooks, which call the feature modules |
  | `stm32mp1xx_hal_msp.c` | Per-peripheral clock, pin and NVIC setup (`HAL_<PPP>_MspInit`) |
  | `stm32mp1xx_it.c` | Fault handlers and peripheral IRQ handlers |

- **`apps/<feature>/`** are feature modules: libraries with an init function and a run function,
  called from `app_tasks.c`. `apps/blinky` (`blinky_init()`, `blinky_run()`) is the example.

### 1. Create a feature module

```
MCU/apps/motor/
├── CMakeLists.txt
├── include/motor/motor.h      # bool motor_init(void); void motor_run(uint32_t now_ms);
└── src/motor.c
```

```cmake
# apps/motor/CMakeLists.txt (every folder in apps/ with a CMakeLists.txt is built)
add_library(motor STATIC src/motor.c)
add_library(mcu::motor ALIAS motor)
target_include_directories(motor PUBLIC include)
target_link_libraries(motor PRIVATE stm32cube::hal ws::warnings)   # + stm32cube::bsp_disco, mcu::<lib>
```

A module gets the time as a parameter instead of reading the tick itself, which keeps it simple
to reason about and, if it has no HAL calls, easy to unit-test.

### 2. Wire it into the firmware

1. Link it: add `mcu::motor` to `LIBS` of `mcu_add_firmware(cm4_firmware ...)` in
   `platform/stm32mp157d-dk1/CMakeLists.txt`.
2. Call it from `platform/stm32mp157d-dk1/src/app_tasks.c`:
   ```c
   #include "motor/motor.h"

   bool app_init(void)
   {
       return blinky_init() && motor_init();
   }

   void app_task_1ms(void)
   {
       motor_run(now_ms());
   }
   ```
3. `just build-mcu`, then `just flash-mcu` (or F5).

### 3. Put the work in the right task

`app_init()` runs once before the scheduler starts. Then each hook is called once per period
from its own task, released with `xTaskDelayUntil()` so periods do not drift:

| Hook | Period | Priority | Typical work |
|---|---|---|---|
| `app_task_1ms()` | 1 ms | 4 (highest) | control loops, sampling, debouncing |
| `app_task_20ms()` | 20 ms | 3 | filtering, protocol handling |
| `app_task_100ms()` | 100 ms | 2 | state machines, monitoring |
| `app_task_1000ms()` | 1 s | 1 | housekeeping, heartbeat LED |

Hooks you leave out of `app_tasks.c` are weak no-ops. Rules for code called from a hook:

- **Never block** (no `HAL_Delay`, no polling loops, no `portMAX_DELAY` waits). A hook that runs
  past its period counts as an overrun: check `scheduler_overruns(SCHED_TASK_1MS)` in the debugger.
- A faster hook preempts a slower one. Data shared between hooks needs a critical section
  (`taskENTER_CRITICAL()` / `taskEXIT_CRITICAL()`), a mutex, or a queue.
- Time comes from `xTaskGetTickCount()` (1 tick = 1 ms).
- Each task has 512 words (2 KB) of stack (`STACK_WORDS_*` in `rtos/src/scheduler.c`). Check
  headroom with `uxTaskGetStackHighWaterMark(NULL)` from inside a hook.

### 4. Keep the logic testable

Put pure logic (filters, state machines, protocol parsers) in `libs/<name>/` with no HAL includes.
It then builds for both the M4 and x86, and `just coverage` unit-tests it with sanitizers.
`libs/heartbeat` and `tests/heartbeat` are the pattern:

```cmake
# libs/pid/CMakeLists.txt
add_library(pid STATIC src/pid.c)
add_library(mcu::pid ALIAS pid)
target_include_directories(pid PUBLIC include)
target_link_libraries(pid PRIVATE ws::warnings)

# tests/CMakeLists.txt (add a line)
add_unit_test(test_pid pid/test_pid.cpp LIBS mcu::pid)
```

Then link `mcu::pid` in the feature module that uses it.

## Driver configuration (HAL)

There is no CubeMX: a peripheral is set up by hand in four places. The UART7 example below follows
ST's `Projects/STM32MP157C-DK2/Examples/UART/UART_TwoBoards_ComIT`, which you can copy from.

1. **Enable the HAL module** in `platform/stm32mp157d-dk1/include/stm32mp1xx_hal_conf.h`
   by uncommenting its line, for example `#define HAL_UART_MODULE_ENABLED`. All HAL sources are
   compiled; unused ones are dropped at link time.
2. **Clock, pins and NVIC** in `platform/stm32mp157d-dk1/src/stm32mp1xx_hal_msp.c`:
   ```c
   void HAL_UART_MspInit(UART_HandleTypeDef *huart)
   {
       if (huart->Instance == UART7) {
           __HAL_RCC_UART7_CLK_ENABLE();

           GPIO_InitTypeDef gpio = {
               .Pin = GPIO_PIN_7 | GPIO_PIN_8,          /* PE7 RX, PE8 TX */
               .Mode = GPIO_MODE_AF_PP, .Pull = GPIO_PULLUP,
               .Speed = GPIO_SPEED_FREQ_LOW, .Alternate = GPIO_AF7_UART7,
           };
           PERIPH_LOCK(GPIOE);                          /* GPIO banks are shared with Linux */
           HAL_GPIO_Init(GPIOE, &gpio);
           PERIPH_UNLOCK(GPIOE);

           HAL_NVIC_SetPriority(UART7_IRQn, 6, 0);      /* >= 5: may call FreeRTOS ...FromISR() */
           HAL_NVIC_EnableIRQ(UART7_IRQn);
       }
   }
   ```
3. **Own the handle in the feature module** (link it to `stm32cube::hal`): define
   `UART_HandleTypeDef huart7;` in its `.c`, declare it `extern` in its header, and call
   `HAL_UART_Init(&huart7)` from its init function.
4. **IRQ handler** in `platform/stm32mp157d-dk1/src/stm32mp1xx_it.c`, named as in the vector table in
   `platform/stm32mp157d-dk1/startup/startup_stm32mp15xx.s`. Include the module's header there:
   ```c
   void UART7_IRQHandler(void) { HAL_UART_IRQHandler(&huart7); }
   ```

Rules specific to the STM32MP1:

- **Wrap GPIO configuration in `PERIPH_LOCK()` / `PERIPH_UNLOCK()`.** The A7 (Linux) and the M4 share
  the GPIO banks and RCC, and the lock (a hardware semaphore, HSEM) stops them writing at the same time.
- **Use a peripheral only if Linux does not.** In engineering boot the M4 owns everything. In SD boot
  Linux owns whatever its device tree enables, so check first: on the board,
  `cat /proc/device-tree/soc/<node>/status` must not be `okay`. Freeing a peripheral that Linux uses means
  changing the Linux device tree.
- **Peripheral kernel clocks:** in engineering boot, choose the source with `HAL_RCCEx_PeriphCLKConfig()`
  in `MspInit`, under `if (IS_ENGINEERING_BOOT_MODE())`, as ST's examples do. In SD boot Linux has
  already set the clock tree, so leave it alone.
- **Interrupt priorities:** 0 is the highest priority and 15 the lowest. A handler that calls a FreeRTOS
  `...FromISR()` API must have a priority of 5 to 15 (`configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY`).
  Priorities 0 to 4 are never masked by the kernel, so they give the lowest latency, but they must not
  call FreeRTOS. `DEFAULT_IRQ_PRIO` (1) in `main.h`, from ST's template, is in that never-masked range.
- **BSP:** LEDs and buttons come from the `STM32MP15xx_DISCO` BSP (`BSP_LED_Init(LED7)` etc.),
  configured in `platform/stm32mp157d-dk1/include/stm32mp15xx_disco_conf.h`.

### Interrupt to task

Keep handlers short: acknowledge the interrupt, then hand the data to a task. A queue is the usual
way. All of this lives in the feature module, for example `apps/console/src/console.c`:

```c
static QueueHandle_t rx_q;                      /* created in console_init(): xQueueCreate(64, 1) */

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *h)     /* called from UART7_IRQHandler */
{
    BaseType_t woken = pdFALSE;
    xQueueSendFromISR(rx_q, &rx_byte, &woken);
    HAL_UART_Receive_IT(h, &rx_byte, 1);
    portYIELD_FROM_ISR(woken);
}

void console_run(void)                                  /* called from app_task_20ms() */
{
    uint8_t b;
    while (xQueueReceive(rx_q, &b, 0) == pdTRUE) {      /* 0 timeout: never block in a hook */
        parser_feed(&parser, b);
    }
}
```

A job that has to react to events rather than run on a period can be its own task:
`xTaskCreate()` it in the module's init function at a priority between the scheduler's
(for example `tskIDLE_PRIORITY + 3`), with a blocking `xQueueReceive(..., portMAX_DELAY)` loop.

## OS configuration (FreeRTOS)

FreeRTOS V10.6.2 comes from the Cube package. Its settings are in `rtos/include/FreeRTOSConfig.h`:

| Setting | Value | Change it to... |
|---|---|---|
| `configTICK_RATE_HZ` | 1000 | Keep at 1000: the HAL tick and the task periods assume 1 ms |
| `configMAX_PRIORITIES` | 8 | Add priorities for your own tasks (scheduler uses 1 to 4) |
| `configTOTAL_HEAP_SIZE` | 16 KB | Size the heap for `xTaskCreate` / `xQueueCreate` (data RAM is 128 KB) |
| `configUSE_TIMERS` | 0 | Set to 1 for software timers (adds the timer service task) |
| `configCHECK_FOR_STACK_OVERFLOW` | 2 | Overflows trap in `vApplicationStackOverflowHook` |
| `configUSE_MALLOC_FAILED_HOOK` | 1 | Allocation failures trap in `vApplicationMallocFailedHook` |
| `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY` | 5 | The highest IRQ priority that may call FreeRTOS |
| `INCLUDE_*` | various | Enable more API functions as you need them |

Other places to change:

- **Task periods, priorities and stacks:** `task_cfg[]` and `STACK_WORDS_*` in `rtos/src/scheduler.c`.
- **Heap scheme:** `HEAP heap_4` in `rtos/CMakeLists.txt` (`heap_1` to `heap_5` from FreeRTOS).
- **Hooks and failure traps:** `rtos/src/rtos_port.c` (`SysTick_Handler`, stack-overflow, malloc-failed
  and `configASSERT` handlers). All traps disable interrupts and loop, so the debugger stops at the cause.

SysTick serves both the HAL and FreeRTOS: `SVC_Handler`, `PendSV_Handler` and `SysTick_Handler` belong
to the kernel, so do not define them in `stm32mp1xx_it.c`.

## MCU operations

- **Engineering boot vs SD boot:** in engineering boot (BOOT0 = OFF, BOOT2 = ON) only the M4 runs,
  loaded over ST-LINK: best for bring-up and debugging. In SD boot Linux runs and loads the M4 with
  remoteproc (`just flash-mcu remoteproc`). Code that differs between the two checks
  `IS_ENGINEERING_BOOT_MODE()`.
- **Controlling the M4 from Linux:**
  ```bash
  cat  /sys/class/remoteproc/remoteproc0/state            # offline | running | crashed
  echo stop  > /sys/class/remoteproc/remoteproc0/state
  echo cm4_firmware.elf > /sys/class/remoteproc/remoteproc0/firmware   # a file in /lib/firmware
  echo start > /sys/class/remoteproc/remoteproc0/state
  ```
- **Debugging:** *MCU: load + debug* loads and halts at `main`. *MCU: attach* connects to firmware
  that is already running, including firmware started by Linux. Both show FreeRTOS tasks in the
  Cortex-Debug RTOS view.
- **Faults:** `Error_Handler()`, the FreeRTOS traps and `HardFault_Handler` all loop forever. Pause
  in the debugger and read the call stack. For a HardFault, read the fault status registers in the
  debug console: `x/wx 0xE000ED28` (CFSR) and `x/wx 0xE000ED2C` (HFSR).
- **Memory use:** every build prints RAM usage per region, and the map file is next to the ELF
  (`build_mcu/cm4-debug/bin/cm4_firmware.map`). Use `BUILD_TYPE=release` (`-Os`) when the 128 KB code region
  gets full.
- **printf:** `platform/.../src/syscalls.c` sends `_write` to a weak `__io_putchar()`. Implement
  `__io_putchar()` on a UART to make `printf` work.
- **Communicating with Linux:** the linker script reserves 32 KB at `0x10040000` for OpenAMP/RPMsg.
  OpenAMP is not wired up yet; it needs a resource table in the firmware (see ST's
  `Applications/OpenAMP` examples).

## Runtime reference

- **Clock:** 208.875 MHz from PLL3, the M4 maximum (209 MHz). In engineering boot the M4 sets
  it in `SystemClock_Config()`. In SD boot TF-A/Linux own the clock tree and the M4 leaves it
  alone (the `IS_ENGINEERING_BOOT_MODE()` guard).
- **Tick:** SysTick at 1 kHz drives both the HAL tick and the FreeRTOS tick, so no TIMx has to
  be assigned to the M4 in the Linux device tree.
- **Memory** (from the CubeIDE linker script): vectors in RETRAM at `0x00000000`, code in
  MCUSRAM at `0x10000000` (128 KB), data at `0x10020000` (128 KB), OpenAMP shared memory at
  `0x10040000` (32 KB).
- **blinky:** `blinky_run()` toggles LED7 (PH7) from the 1000 ms task (1 s on, 1 s off).

## Notes

- ST's examples (`third_party/STM32CubeMP1/Projects/STM32MP157C-DK2/Examples/`, by peripheral) target
  the DK2 and the 157C. The DK1 uses the same `STM32MP15xx_DISCO` BSP; the device define here is
  `STM32MP157Dxx`. The 157D has no CRYP block.
- OpenOCD uses ST's `stm32mp157f-dk2.cfg` board file. `platform/stm32mp157d-dk1/openocd.cfg`
  disables the GDB ports of the A7 cores and selects the M4, so GDB always talks to the M4.

---

Owner: Mohammad Rashiqul Alam
