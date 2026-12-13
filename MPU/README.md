# MPU (Cortex-A7, OpenSTLinux): placeholder

Only the x64 host build is wired up (`just build`, `just coverage`). Put
hardware-independent code in `libs/<name>/` and its tests in `tests/`, and they build
straight away.

`just flash-mpu` writes ST's prebuilt Starter Package to the SD card in the board:

1. One time: install STM32CubeProgrammer for **Windows** (default folder), then extract the
   STM32MP1 Starter Package (OpenSTLinux v7.0.0) into `~/Tools`.
2. Connect USB-C to **CN7** (USB OTG). Set SW1 to BOOT0 = OFF, BOOT2 = OFF and press RESET.
3. Run `just flash-mpu`. Afterwards set BOOT0 = BOOT2 = ON and press RESET to boot Linux.
   The console is on `/dev/ttyACM0` at 115200.

`just build-mpu` stops with a message until these steps are done:

1. **SDK:** add `a7-*` presets that use the SDK toolchain -> `build_mpu/a7-*`.
2. **Developer Package:** kernel, device tree (A7/M4 peripheral split), U-Boot, TF-A.

The OpenSTLinux release has to match STM32CubeMP1 v1.7.0 in `MCU/third_party/`.
