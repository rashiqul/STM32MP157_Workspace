# MPU (Cortex-A7, OpenSTLinux): placeholder

Only the x64 host build is wired up (`just build`, `just coverage`). Put
hardware-independent code in `libs/<name>/` and its tests in `tests/`, and they build
straight away.

`just build-mpu` and `just flash-mpu` stop with a message until these steps are done:

1. **Starter Package:** flash ST's prebuilt image (STM32CubeProgrammer over USB DFU via usbipd).
2. **SDK:** add `a7-*` presets that use the SDK toolchain -> `build_mpu/a7-*`.
3. **Developer Package:** kernel, device tree (A7/M4 peripheral split), U-Boot, TF-A.

The OpenSTLinux release has to match STM32CubeMP1 v1.7.0 in `MCU/third_party/`.
