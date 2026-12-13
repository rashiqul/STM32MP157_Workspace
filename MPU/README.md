# MPU (Cortex-A7, OpenSTLinux v7.0.0)

Linux userspace apps for the STM32MP157D-DK1, cross-built with the OpenSTLinux SDK and
deployed over SSH (the USB-C network link, board at `192.168.7.1`).

## Workflow

```
edit MPU/apps/<app>  ->  just build-mpu  ->  just run-mpu <app>     (deploy + run on the board)
                                         ->  F5 "MPU: debug hello"  (gdbserver on the board + SDK GDB)
```

| Command | What it does |
|---|---|
| `just build-mpu` | Cross-builds every `apps/*` -> `build_mpu/a7-debug/bin/` |
| `just deploy-mpu <app>` | Copies the app to `/usr/local/bin/<app>` on the board |
| `just run-mpu <app> [args]` | Deploys and runs it, output in your terminal |
| `just debug-mpu <app>` | Deploys and starts it under `gdbserver :2345` |
| `just test` / `just coverage` | `libs/` unit tests on x64 (coverage + ASan/UBSan) |

## Layout

```
MPU/
├── apps/<app>/      # one folder per Linux app: CMakeLists.txt (mpu_add_app) + src/
├── libs/<lib>/      # hardware-independent code, built for the A7 and for x64
├── tests/           # GoogleTest unit tests for libs/ (x64 only)
└── cmake/           # ostl-sdk.cmake (SDK toolchain + pkg-config), app.cmake (mpu_add_app)
```

New app: copy `apps/hello`, rename it, and change the name in its `CMakeLists.txt`.
Board libraries come through pkg-config, for example:

```cmake
find_package(PkgConfig REQUIRED)
pkg_check_modules(GPIOD REQUIRED IMPORTED_TARGET libgpiod)
mpu_add_app(myapp SOURCES src/main.c LIBS PkgConfig::GPIOD)
```

## One-time setup

1. **SD card image**: `just flash-mpu` writes ST's Starter Package (see the root README).
2. **SDK**: ST's *MP1-DEV-x86* package (OpenSTLinux v7.0.0,
   `SDK-x86_64-stm32mp1-openstlinux-6.18-yocto-wrynose-mpu-v26.11.06.tar.gz`), installed with
   ST's installer into `~/Tools/ostl-sdk-6.18-yocto-wrynose-mpu-v26.11.06`:
   ```bash
   tar -xzf SDK-x86_64-*.tar.gz -C /tmp
   sh /tmp/stm32mp1-openstlinux-*/sdk/*-toolchain-*.sh -y -d ~/Tools/ostl-sdk-6.18-yocto-wrynose-mpu-v26.11.06
   ```
   No environment script needs sourcing: `cmake/ostl-sdk.cmake` uses the SDK's own
   CMake toolchain file.

The SDK, the SD card image and `OSTL_DISTRO` in `tools/versions.env` must be the same
OpenSTLinux release.
