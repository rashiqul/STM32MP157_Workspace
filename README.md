# STM32MP157D-DK1 workspace

Development workspace for the STM32MP157D-DK1: a dual Cortex-A7 running Linux, next to a
Cortex-M4 for real-time firmware.

| Folder | Core | What it holds |
|---|---|---|
| [MCU/](MCU/README.md) | Cortex-M4 | FreeRTOS firmware: platform, feature modules, unit-tested libraries |
| [MPU/](MPU/README.md) | Cortex-A7 | OpenSTLinux apps, cross-built with ST's SDK and deployed over SSH |

Everything is driven from the command line with `just`, CMake and `uv`, and debugged in VS Code.

## Commands

| Command | What it does |
|---|---|
| `just configure` | Installs the pinned tools into `~/Tools` if missing, syncs `.venv` with uv, configures all CMake presets |
| `just install-mpu-sdk <archive>` | One time: installs ST's OpenSTLinux SDK (MP1-DEV-x86 `.tar.gz`) into `MPU/sdk/` (gitignored) |
| `just build` | Builds the hardware-independent code and unit tests for x64 |
| `just build-mcu` / `just build-mpu` | Cross-builds the M4 firmware / the A7 Linux apps (`BUILD_TYPE=release` for release) |
| `just test` / `just coverage` | Runs the unit tests / with gcov and ASan/UBSan |
| `just attach-mcu` | Forwards the board's ST-LINK into WSL (usbipd) |
| `just flash-mcu [jtag\|remoteproc]` | Loads the M4 firmware over ST-LINK, or through Linux remoteproc |
| `just flash-mpu` | Writes OpenSTLinux v7.0.0 to the SD card over USB DFU (asks before erasing) |
| `just deploy-mpu` / `run-mpu` / `debug-mpu [app]` | Copies an A7 app to the board over SSH, runs it, or starts it under gdbserver |
| `just console` | Serial console on the ST-LINK port (`/dev/ttyACM0`, 115200); exit with Ctrl+] |
| `just clean` / `just clean-all` | Deletes the build folders / also `.venv` and caches (keeps `MPU/sdk/`) |

`just --list` shows every command. To debug, use the configurations in `.vscode/launch.json`:
*MCU: load + debug*, *MCU: attach* and *MPU: debug hello on board*.

## WSL2 setup

The ST-LINK (USB `0483:3752`) is forwarded from Windows into WSL with **usbipd-win**. The USB DFU
device used by `flash-mpu` stays on Windows, so that command calls the Windows STM32CubeProgrammer CLI.

1. One time, with sudo: install OpenOCD's udev rule and join `dialout` for the serial port.
   ```bash
   sudo cp ~/Tools/xpack-openocd-*/openocd/contrib/60-openocd.rules /etc/udev/rules.d/
   sudo udevadm control --reload-rules && sudo udevadm trigger
   sudo usermod -aG dialout $USER   # then restart WSL (wsl --shutdown)
   ```
2. Run `just attach-mcu` after each replug or WSL restart. The first run asks for UAC approval in Windows (one time).

## Board

Boot mode is set with switch SW1 (see the boot-mode table in UM2637). Power-cycle after changing it.

| Mode | BOOT0 | BOOT2 | Used for |
|---|---|---|---|
| Engineering | OFF | ON | `flash-mcu jtag`, MCU debugging |
| SD card | ON | ON | Linux: `flash-mcu remoteproc`, MPU apps |
| USB DFU | OFF | OFF | `flash-mpu` |

- **CN7 (USB-C)** connects the board to the PC. It carries DFU for `flash-mpu`, and under Linux a USB
  network where the board is `root@192.168.7.1` (SSH, no password). To use a different address, set `BOARD=root@<ip>`.
- **ST-LINK (micro-USB)** handles SWD and the serial console.
- The MPU SDK installer writes its absolute path into the SDK, so it only works where it was installed.
  After moving or re-cloning the workspace, delete `MPU/sdk/` and run `just install-mpu-sdk` again.
- The 157D is the DK1 variant without the CRYP block. ST's DK2 examples and BSP (`STM32MP15xx_DISCO`) still apply.

---

Owner: Mohammad Rashiqul Alam
