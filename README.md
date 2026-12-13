# STM32MP157D-DK1 workspace

Firmware for the **Cortex-M4 (MCU)** and Linux userspace for the **Cortex-A7 (MPU)** on the
STM32MP157D-DK1. It uses VS Code, CMake, Ninja, `just` and `uv`, with no STM32CubeIDE or CubeMX.

## Quick start

```bash
just configure    # tools into ~/Tools (if missing), uv lock + sync .venv, configure all CMake presets
just build-mcu    # Cortex-M4 firmware -> build_mcu/cm4-debug/bin/blinky.elf
just coverage     # unit tests with gcov + ASan/UBSan on x64
just flash-mcu    # load + run the M4 firmware over ST-LINK (engineering boot)
```

## Commands

| Command | What it does |
|---|---|
| `just setup` | Installs the pinned toolchain (Arm GCC, OpenOCD, uv) into `~/Tools` if it's missing |
| `just configure` | Runs `setup`, then `uv lock` + `uv sync` (.venv: ninja, gcovr) and configures every CMake preset (fetches GoogleTest, writes compile DBs for clangd) |
| `just build` | Builds the hardware-independent code (MCU and MPU `libs/`, unit tests) for x64 |
| `just build-mcu` | Cross-builds the M4 firmware. `BUILD_TYPE=release` selects `cm4-release`, `APP=<name>` picks the app |
| `just build-mpu` | Cross-builds the A7 Linux apps (`MPU/apps/*`) with the OpenSTLinux SDK -> `build_mpu/a7-debug/bin/` (`BUILD_TYPE=release` for `a7-release`) |
| `just deploy-mpu [app]` | Builds and copies an app to `/usr/local/bin` on the board over SSH (default `hello`) |
| `just run-mpu [app] [args...]` | Deploys an app and runs it on the board, with its output in your terminal |
| `just debug-mpu [app]` | Deploys an app and starts it under `gdbserver :2345`; used by the *MPU: debug* launch configuration |
| `just test` | Runs the unit tests on x64 |
| `just coverage` | Runs the unit tests with coverage + sanitizers; HTML in `build_*/host-coverage/coverage/` |
| `just attach-mcu` | Forwards the board's ST-LINK into WSL with usbipd (binds once, with a UAC prompt) |
| `just console` | Serial console on the ST-LINK port (`/dev/ttyACM0`, 115200) via pyserial miniterm; exit with Ctrl+] |
| `just flash-mcu [jtag\|remoteproc]` | `jtag`: RAM load over ST-LINK. `remoteproc`: scp to the board and start through Linux (`BOARD=root@<ip>`) |
| `just flash-mpu` | Writes the OpenSTLinux Starter Package (v7.0.0) to the board's SD card over USB-C/DFU with STM32CubeProgrammer. Asks before erasing |
| `just clean` | Deletes `build_mcu/` and `build_mpu/` |
| `just clean-all` | `clean` plus `.venv`, caches and stray coverage files |

Debugging uses `.vscode/launch.json` (Cortex-Debug + OpenOCD + gdb-multiarch). Its configurations are
*MCU: load + debug* and *MCU: attach*, and both are FreeRTOS-aware.

## Layout

```
.
├── justfile               # every entry point (VS Code tasks call it too)
├── pyproject.toml uv.lock # host Python tools (ninja, gcovr) -> .venv
├── cmake/                 # shared CMake: warnings, coverage/sanitizers, GoogleTest
├── tools/                 # bootstrap.sh, versions.env (pinned tool versions)
├── MCU/                   # Cortex-M4
│   ├── apps/<app>/        #   firmware images (main.c, app hooks, IRQ handlers)
│   ├── libs/<lib>/        #   hardware-independent code, also builds for x64
│   ├── tests/             #   GoogleTest unit tests for libs/ (x64 only)
│   ├── rtos/              #   FreeRTOS config + fixed-rate scheduler (1/20/100/1000 ms)
│   ├── platform/stm32mp157d-dk1/  # linker script, startup, system, HAL/BSP config, openocd.cfg
│   ├── cmake/             #   arm-none-eabi toolchain, STM32Cube targets, firmware helper
│   └── third_party/STM32CubeMP1/  # ST package v1.7.0, vendored read-only
├── MPU/                   # Cortex-A7 Linux userspace
│   ├── apps/<app>/        #   Linux apps, cross-built with the OpenSTLinux SDK
│   ├── libs/<lib>/        #   hardware-independent code, also builds for x64
│   ├── tests/             #   GoogleTest unit tests for libs/ (x64 only)
│   └── cmake/             #   SDK toolchain wrapper, app helper
├── build_mcu/             # (generated) cm4-debug, cm4-release, host, host-coverage
└── build_mpu/             # (generated) a7-debug, a7-release, host, host-coverage
```

All generated files go in `build_mcu/`, `build_mpu/` or `.venv/`, including compile databases,
the clangd index, GoogleTest sources and coverage reports. The toolchains (Arm GCC, OpenOCD, OpenSTLinux SDK) live in `~/Tools`.

## Cortex-M4 runtime

- **Clock:** 208.875 MHz from PLL3, the M4 maximum (209 MHz). In engineering boot the M4 sets
  it in `SystemClock_Config()`. In production boot TF-A/Linux own the clock tree and the M4
  leaves it alone (the `IS_ENGINEERING_BOOT_MODE()` guard).
- **Scheduler:** preemptive FreeRTOS with four static tasks at rate-monotonic priorities.
  Apps implement only the hooks they need:

  | Task | Period | Priority | Hook |
  |---|---|---|---|
  | T1ms | 1 ms | 4 | `app_task_1ms()` |
  | T20ms | 20 ms | 3 | `app_task_20ms()` |
  | T100ms | 100 ms | 2 | `app_task_100ms()` |
  | T1000ms | 1000 ms | 1 | `app_task_1000ms()` |

  Missed deadlines are counted, and `scheduler_overruns()` returns the count.
- **Tick:** SysTick at 1 kHz drives both the HAL tick and the FreeRTOS tick, so no TIMx has to
  be assigned to the M4 in the Linux device tree.
- **Memory** (from the CubeIDE linker script): vectors in RETRAM at `0x00000000`, code in
  MCUSRAM at `0x10000000` (128 KB), data at `0x10020000` (128 KB), OpenAMP shared memory at
  `0x10040000` (32 KB).

## Board setup (WSL2)

The on-board ST-LINK/V2-1 (USB `0483:3752`) is forwarded from Windows into WSL by
**usbipd-win**. OpenOCD then talks to it over USB (libusb) and drives **SWD** to the M4:

```
OpenOCD --libusb--> ST-LINK (USB, forwarded by usbipd) --SWD--> STM32MP157 Cortex-M4
```

1. One time, with sudo: install OpenOCD's udev rule and join `dialout` for the ST-LINK serial port.
   ```bash
   sudo cp ~/Tools/xpack-openocd-*/openocd/contrib/60-openocd.rules /etc/udev/rules.d/
   sudo udevadm control --reload-rules && sudo udevadm trigger
   sudo usermod -aG dialout $USER   # log out of WSL and back in (wsl --shutdown)
   ```
2. `just attach-mcu` after each replug or WSL restart. The first run binds the device and
   shows a Windows UAC prompt (one time). It also exposes the ST-LINK serial port as `/dev/ttyACM0`.
   To give the ST-LINK back to Windows, run `usbipd detach --hardware-id 0483:3752` and then `usbipd unbind ...`.
3. For `flash-mcu jtag` and debugging, set **engineering boot**: SW1 BOOT0 = OFF, BOOT2 = ON
   (UM2637 boot-mode table). Power-cycle after changing the switches.
4. For `flash-mcu remoteproc`, boot Linux from SD (BOOT0 = BOOT2 = ON). The board must be
   reachable over SSH (`BOARD=root@<ip>`, default `root@192.168.7.1` over USB-C gadget networking).

## Notes for the STM32MP157D

- The ST examples target the DK2/EV1 and the 157C. DK1 uses the same `STM32MP15xx_DISCO` BSP.
  The device define here is `STM32MP157Dxx`.
- The 157D has no CRYP block, so the CRYP examples do not apply.
