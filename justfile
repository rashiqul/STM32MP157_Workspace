# ******************************************************************************
#
#     Project:     STM32MP157D-DK1 workspace (MCU: Cortex-M4, MPU: Cortex-A7 Linux)
#     Description: Build, test, flash recipes. Run `just` to list them.
#
#     Build output:  build_mcu/<preset>   build_mpu/<preset>
#     Host tools:    ~/Tools (override STM32MP_TOOLS_DIR), versions in tools/versions.env
#
# ******************************************************************************

set dotenv-load := true
set dotenv-path := "tools/versions.env"
set shell := ["bash", "-euo", "pipefail", "-c"]

root      := justfile_directory()
tools_dir := env_var_or_default("STM32MP_TOOLS_DIR", home_directory() / "Tools")

export ARM_TOOLCHAIN_DIR := tools_dir / "arm-gnu-toolchain-" + env_var("ARM_GCC_VERSION") + "-x86_64-arm-none-eabi"
openocd     := tools_dir / "xpack-openocd-" + env_var("OPENOCD_VERSION") / "bin/openocd"
openocd_cfg := root / "MCU/platform/stm32mp157d-dk1/openocd.cfg"

# .venv provides ninja + gcovr; ~/.local/bin provides uv.
# Point uv/python at the project env even if the shell has another venv (e.g. pyenv) active.
export VIRTUAL_ENV := root / ".venv"
export PATH := root / ".venv/bin" + ":" + home_directory() / ".local/bin" + ":" + env_var("PATH")

# Firmware to build/flash (MCU/apps/<APP>), Cortex-M4 build type, and Linux target for remoteproc.
app        := env_var_or_default("APP", "blinky")
build_type := env_var_or_default("BUILD_TYPE", "debug")
board      := env_var_or_default("BOARD", "root@192.168.7.1")

# On-board ST-LINK/V2-1 of the DK1 (USB VID:PID) and the Windows-side usbipd-win CLI.
stlink_id := env_var_or_default("STLINK_ID", "0483:3752")
usbipd    := env_var_or_default("USBIPD", "/mnt/c/Program Files/usbipd-win/usbipd.exe")

cm4_preset := "cm4-" + build_type
cm4_elf    := root / "build_mcu" / cm4_preset / "bin" / app + ".elf"

# List available recipes
default:
    @just --list --unsorted

# ── Setup ──────────────────────────────────────────────────────────────────────

# Install pinned toolchain (Arm GCC, OpenOCD, uv) into ~/Tools and sync .venv
setup:
    {{root}}/tools/bootstrap.sh

# Lock + sync Python deps (uv), then configure all CMake presets (fetches GoogleTest, writes compile DBs)
configure: setup
    cd {{root}} && uv lock
    cd {{root}} && uv sync --locked
    cd {{root}}/MCU && cmake --preset cm4-debug --log-level=WARNING
    cd {{root}}/MCU && cmake --preset host --log-level=WARNING
    cd {{root}}/MCU && cmake --preset host-coverage --log-level=WARNING
    cd {{root}}/MPU && cmake --preset host --log-level=WARNING
    cd {{root}}/MPU && cmake --preset host-coverage --log-level=WARNING
    @echo "Configured: build_mcu/{cm4-debug,host,host-coverage}, build_mpu/{host,host-coverage}"

[private]
venv:
    @[ -x "{{root}}/.venv/bin/ninja" ] || uv sync --locked --quiet

[private]
cmake-build project preset: venv
    cd {{root}}/{{project}} && cmake --preset {{preset}} --log-level=WARNING
    cd {{root}}/{{project}} && cmake --build --preset {{preset}} --parallel

# ── Build ────────────────────────────────────────────────────────────────────────

# Build hardware-independent app code (MCU + MPU libs and unit tests) for x64
build: (cmake-build "MCU" "host") (cmake-build "MPU" "host")

# Cross-build the Cortex-M4 firmware (BUILD_TYPE=debug|release)
build-mcu: (cmake-build "MCU" cm4_preset)

# Cross-build the Cortex-A7 Linux side (placeholder until the OpenSTLinux SDK is set up)
build-mpu:
    @echo "MPU cross-build is not set up yet: install the OpenSTLinux SDK (see MPU/README.md)." >&2
    @exit 1

# ── Test ───────────────────────────────────────────────────────────────────────────

# Run unit tests on x64 (no instrumentation)
test: build
    cd {{root}}/MCU && ctest --preset host
    cd {{root}}/MPU && ctest --preset host

# Run unit tests with gcov coverage + ASan/UBSan; HTML report in build_*/host-coverage/coverage/
coverage: (cmake-build "MCU" "host-coverage") (cmake-build "MPU" "host-coverage")
    #!/usr/bin/env bash
    set -euo pipefail
    export ASAN_OPTIONS=detect_leaks=1:abort_on_error=1 UBSAN_OPTIONS=print_stacktrace=1
    for side in MCU MPU; do
        build="{{root}}/build_${side,,}/host-coverage"
        find "$build" -name '*.gcda' -delete
        (cd "{{root}}/$side" && ctest --preset host-coverage)
        if ! find "$build" -name '*.gcda' -print -quit | grep -q .; then
            echo "$side: no instrumented code yet, skipping report"
            continue
        fi
        mkdir -p "$build/coverage"
        gcovr --root "{{root}}/$side" --filter "{{root}}/$side/libs/" \
              --object-directory "$build" \
              --html-details "$build/coverage/index.html" \
              --print-summary --txt "$build/coverage/summary.txt"
        cat "$build/coverage/summary.txt"
        echo "$side report: $build/coverage/index.html"
    done

# ── Board connection (WSL2) ─────────────────────────────────────────────────────────

# Forward the board's ST-LINK (USB) from Windows into WSL with usbipd-win
attach-mcu:
    #!/usr/bin/env bash
    set -euo pipefail
    usbipd="{{usbipd}}"; id="{{stlink_id}}"
    [ -x "$usbipd" ] || { echo "usbipd-win not found at $usbipd (winget install usbipd)" >&2; exit 1; }
    state() { "$usbipd" list 2>/dev/null | tr -d '\r' | grep -i " ${id} " | head -1 || true; }

    line="$(state)"
    [ -n "$line" ] || { echo "ST-LINK $id not seen by Windows: is the ST-LINK USB port (CN11) connected?" >&2; exit 1; }

    # One-time: share the device. Needs admin, so Windows shows a UAC prompt.
    # --force: a USB filter driver (USBPcap) on this host blocks a normal bind.
    if grep -q "Not shared" <<<"$line"; then
        echo "Binding ST-LINK $id (one-time): accept the UAC prompt on Windows..."
        powershell.exe -NoProfile -Command \
            "Start-Process -Verb RunAs -Wait -WindowStyle Hidden -FilePath '$(wslpath -w "$usbipd")' -ArgumentList 'bind','--force','--hardware-id','$id'"
        line="$(state)"
        grep -q "Not shared" <<<"$line" && { echo "Bind failed or was cancelled." >&2; exit 1; }
    fi

    if grep -q "Attached" <<<"$line"; then
        echo "ST-LINK $id already attached to WSL."
    else
        "$usbipd" attach --wsl --hardware-id "$id"
    fi

    # Wait for the device to enumerate inside WSL.
    dev=""
    for _ in $(seq 20); do
        for d in /sys/bus/usb/devices/*; do
            [ -f "$d/idVendor" ] || continue
            if [ "$(cat "$d/idVendor"):$(cat "$d/idProduct")" = "${id,,}" ]; then dev="$d"; break; fi
        done
        [ -n "$dev" ] && break
        sleep 0.25
    done
    [ -n "$dev" ] || { echo "ST-LINK attached but not visible in WSL yet; retry in a moment." >&2; exit 1; }
    node="/dev/bus/usb/$(printf %03d "$(cat "$dev/busnum")")/$(printf %03d "$(cat "$dev/devnum")")"
    echo "ST-LINK ready: $node $(ls /dev/ttyACM* 2>/dev/null | tr '\n' ' ')"

    if [ ! -w "$node" ]; then
        echo "No permission on $node. Install OpenOCD's udev rule once:" >&2
        echo "  sudo cp {{tools_dir}}/xpack-openocd-${OPENOCD_VERSION}/openocd/contrib/60-openocd.rules /etc/udev/rules.d/" >&2
        echo "  sudo udevadm control --reload-rules && sudo udevadm trigger" >&2
        echo "then run: just attach-mcu" >&2
        exit 1
    fi

# ── Flash / deploy ─────────────────────────────────────────────────────────────────

# Load M4 firmware. method=jtag: RAM load over ST-LINK (engineering boot); method=remoteproc: via Linux
flash-mcu method="jtag": build-mcu
    #!/usr/bin/env bash
    set -euo pipefail
    elf="{{cm4_elf}}"
    case "{{method}}" in
    jtag)
        # The M4 has no flash: load the ELF into RETRAM/MCUSRAM, then start it from its
        # vector table (word 0 = initial SP, word 1 = Reset_Handler).
        "{{openocd}}" -f "{{openocd_cfg}}" \
            -c "init" \
            -c "targets stm32mp15x.cm4" \
            -c "halt" \
            -c "load_image $elf" \
            -c "verify_image $elf" \
            -c "reg msp [read_memory 0x0 32 1]" \
            -c "reg pc [read_memory 0x4 32 1]" \
            -c "reg xpsr 0x01000000" \
            -c "resume" \
            -c "shutdown"
        ;;
    remoteproc)
        fw="$(basename "$elf")"
        scp -q "$elf" "{{board}}:/lib/firmware/$fw"
        ssh "{{board}}" "set -e; r=/sys/class/remoteproc/remoteproc0; \
            [ \"\$(cat \$r/state)\" = running ] && echo stop > \$r/state; \
            echo $fw > \$r/firmware; echo start > \$r/state; echo \"M4: \$(cat \$r/state) ($fw)\""
        ;;
    *)
        echo "unknown method '{{method}}' (use: jtag | remoteproc)" >&2; exit 1 ;;
    esac

# Flash the Linux image to the board (placeholder until STM32CubeProgrammer + images are set up)
flash-mpu:
    @echo "MPU flashing is not set up yet: needs STM32CubeProgrammer + OpenSTLinux images (see MPU/README.md)." >&2
    @exit 1

# ── Clean ─────────────────────────────────────────────────────────────────────────────

# Remove build outputs (build_mcu/, build_mpu/)
clean:
    rm -rf {{root}}/build_mcu {{root}}/build_mpu

# clean + Python env, caches and stray tool artifacts
clean-all: clean
    rm -rf {{root}}/.venv {{root}}/.cache
    find {{root}} -path {{root}}/.git -prune -o \
        \( -name __pycache__ -o -name '*.gcda' -o -name '*.gcno' \) -prune -exec rm -rf {} +
