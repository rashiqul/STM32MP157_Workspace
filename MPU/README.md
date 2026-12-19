# MPU (Cortex-A7, OpenSTLinux v7.0.0)

Linux userspace apps for the STM32MP157D-DK1, cross-built with the OpenSTLinux SDK and
deployed over SSH (the USB-C network link, board at `192.168.7.1`).

## Workflow

```
edit MPU/apps/<app>  ->  just build-mpu  ->  just run-mpu <app>     (deploy + run on the board)
                                         ->  F5 "MPU: debug hello"  (gdbserver on the board + SDK GDB)
edit MPU/libs/<lib>  ->  just test       ->  just coverage          (x64 unit tests + sanitizers)
```

| Command | What it does |
|---|---|
| `just build-mpu` | Cross-builds every `apps/*` -> `build_mpu/a7-debug/bin/` (`BUILD_TYPE=release` -> `a7-release`) |
| `just deploy-mpu <app>` | Builds, then copies the app to `/usr/local/bin/<app>` on the board |
| `just run-mpu <app> [args]` | Deploys and runs it, output in your terminal |
| `just debug-mpu <app>` | Deploys and starts it under `gdbserver :2345` |
| `just build` / `just test` | Builds `libs/`, `apps/` and the unit tests for x86 in `build_x86/host/mpu/` / and runs the tests (MCU and MPU) |
| `just coverage` | `just test`, then the tests again with gcov + ASan/UBSan; one HTML report for MCU and MPU in `build_x86/coverage/report/` |

## Layout

```
MPU/
├── apps/<app>/      # one folder per Linux app: CMakeLists.txt (mpu_add_app) + src/
├── libs/<lib>/      # hardware-independent code, built for the A7 and for x64
├── tests/           # GoogleTest unit tests for libs/ (x64 only)
├── cmake/           # SDK toolchain + pkg-config, mpu_add_app, warnings/coverage/sanitizers, GoogleTest
└── sdk/             # OpenSTLinux SDK, installed by `just install-mpu-sdk` (gitignored)
```

The same tree builds two ways. The `a7-*` presets cross-build `libs/` and `apps/` with the SDK;
the `host` presets build `libs/` and `tests/` for x64. Apps are never built for x64, so keep
logic you want to test in `libs/`.

## Creating an app

1. Make a folder with a `CMakeLists.txt` and sources. Every folder in `apps/` that has a
   `CMakeLists.txt` is picked up automatically:
   ```
   MPU/apps/sensor/
   ├── CMakeLists.txt
   └── src/main.c
   ```
   ```cmake
   mpu_add_app(sensor
       SOURCES  src/main.c
       INCLUDES include              # optional
       LIBS     mpu::rproc)          # optional: workspace libs and pkg-config targets
   ```
   `mpu_add_app` builds the executable into `bin/` with the workspace warning flags.
   Copying `apps/hello` is the quickest start.
2. Write ordinary Linux C (C11) or C++: POSIX, sysfs, `/dev` nodes, sockets. The board runs
   kernel 6.18 with glibc and systemd; the SDK sysroot has the headers and libraries that are on it.
3. Build, deploy and run:
   ```bash
   just build-mpu
   just run-mpu sensor --verbose     # arguments after the app name go to the app
   ```

### Using board libraries

Libraries installed on the board (libgpiod, libdrm, ALSA, Wayland, ...) are found with pkg-config,
which `cmake/ostl-sdk.cmake` points at the SDK sysroot:

```cmake
find_package(PkgConfig REQUIRED)
pkg_check_modules(GPIOD REQUIRED IMPORTED_TARGET libgpiod)
mpu_add_app(sensor SOURCES src/main.c LIBS PkgConfig::GPIOD)
```

To see what the SDK has: `ls MPU/sdk/sysroots/cortexa7t2hf-neon-vfpv4-ostl-linux-gnueabi/usr/lib/pkgconfig/`.
A library that exists only in the SDK must also be installed on the board, or the app fails to start.

### Talking to the hardware and to the M4

- **GPIO:** libgpiod (`gpiodetect`, `gpioinfo` on the board show the chips and lines).
- **I2C / SPI / UART:** `/dev/i2c-*`, `/dev/spidev*`, `/dev/tty*`, if the device tree enables them.
- **The Cortex-M4:** `/sys/class/remoteproc/remoteproc0/` (`state`, `firmware`). `libs/rproc` wraps
  this, and `hello` shows how to use it. Writing there needs root; `run-mpu` runs apps as root.

## Debugging

- **F5 → "MPU: debug hello on board"** deploys the app, starts `gdbserver` on the board and
  attaches the SDK's gdb with the SDK sysroot, so breakpoints work in your code and in libraries.
  To debug another app, change `hello` in `.vscode/launch.json` (`program`, `name`) and in the
  `debug-mpu (hello)` task in `.vscode/tasks.json`.
- **Command line:** `just debug-mpu <app>`, then in another terminal run
  `MPU/sdk/sysroots/x86_64-ostl_sdk-linux/usr/bin/arm-ostl-linux-gnueabi/arm-ostl-linux-gnueabi-gdb`
  on `build_mpu/a7-debug/bin/<app>` with `target remote 192.168.7.1:2345`.
- Use the `a7-debug` build (the default) for debugging; `a7-release` is optimised.

## Testing

Unit tests run on x64 with GoogleTest (fetched into the build folder), so they need no board.

1. Put the testable code in a library that does not depend on the board:
   ```
   MPU/libs/filter/
   ├── CMakeLists.txt
   ├── include/filter/filter.h
   └── src/filter.c
   ```
   ```cmake
   add_library(filter STATIC src/filter.c)
   add_library(mpu::filter ALIAS filter)
   target_include_directories(filter PUBLIC include)
   target_link_libraries(filter PRIVATE ws::warnings)
   ```
   It is built for the A7 too, so apps link it with `LIBS mpu::filter`.
2. Add a test in `tests/filter/test_filter.cpp`:
   ```cpp
   #include <gtest/gtest.h>
   #include "filter/filter.h"

   TEST(Filter, AveragesSamples)
   {
       filter_t f;
       filter_init(&f);
       EXPECT_EQ(filter_update(&f, 10), 10);
   }
   ```
   and register it in `tests/CMakeLists.txt`:
   ```cmake
   add_unit_test(test_filter filter/test_filter.cpp LIBS mpu::filter)
   ```
   `add_unit_test` links GoogleTest and GoogleMock and registers each `TEST` with CTest.
3. Run:
   ```bash
   just test                                              # all unit tests, MCU and MPU
   just coverage                                          # + coverage, ASan, UBSan
   cd MPU && ctest --preset host -R Filter                # only the matching tests
   build_x86/host/mpu/tests/test_filter --gtest_filter='Filter.*'
   ```

For code that touches files or sysfs, pass the path in (as `libs/rproc` does with its sysfs
directory) so a test can point it at a temporary file instead of the real device.

Code in `apps/` is tested on the board: `just run-mpu <app>` and check the output.

## One-time setup

1. **SD card image**: `just flash-mpu` writes ST's Starter Package (see the root README for the boot switches).
2. **SDK**: download ST's *MP1-DEV-x86* package (OpenSTLinux v7.0.0,
   `SDK-x86_64-stm32mp1-openstlinux-6.18-yocto-wrynose-mpu-v26.11.06.tar.gz`) and run
   ```bash
   just install-mpu-sdk /mnt/c/Users/<you>/Downloads/SDK-x86_64-stm32mp1-openstlinux-*.tar.gz
   ```
   It installs into `MPU/sdk/` (about 5.5 GB, gitignored). ST's installer writes that path
   into the SDK binaries, so the SDK only works where it was installed: after moving or
   re-cloning the workspace, delete `MPU/sdk/` and run the command again.
   No environment script needs sourcing: `cmake/ostl-sdk.cmake` uses the SDK's own
   CMake toolchain file.

The SDK, the SD card image and `OSTL_DISTRO` in `tools/versions.env` must be the same
OpenSTLinux release.

---

Owner: Mohammad Rashiqul Alam
