# ******************************************************************************
#
#     Project:     STM32MP157D-DK1 workspace (MCU: Cortex-M4, MPU: Cortex-A7 Linux)
#     Description: Build, test, flash recipes. Run `just` to list them.
#
#     Build output:  build_mcu/<preset>   build_mpu/<preset>   (cross builds)
#                    build_x86/host/{mcu,mpu}                  (x86: just build / just test)
#                    build_x86/coverage/{mcu,mpu,report}       (x86 gcov + ASan/UBSan: just coverage)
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

# Cortex-M4 firmware image (MCU/platform/stm32mp157d-dk1), build type, and Linux target for remoteproc.
firmware   := "cm4_firmware"
build_type := env_var_or_default("BUILD_TYPE", "debug")
board      := env_var_or_default("BOARD", "root@192.168.7.1")

# On-board ST-LINK/V2-1 of the DK1 (USB VID:PID) and the Windows-side usbipd-win CLI.
stlink_id := env_var_or_default("STLINK_ID", "0483:3752")
usbipd    := env_var_or_default("USBIPD", "/mnt/c/Program Files/usbipd-win/usbipd.exe")

cm4_preset := "cm4-" + build_type
cm4_elf    := root / "build_mcu" / cm4_preset / "bin" / firmware + ".elf"

# OpenSTLinux SDK (Cortex-A7 cross toolchain): installed inside the workspace, not tracked by git.
export OSTL_SDK_DIR := env_var_or_default("OSTL_SDK_DIR", root / "MPU/sdk")
a7_preset := "a7-" + build_type
a7_bin    := root / "build_mpu" / a7_preset / "bin"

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
    @if [ -d "{{OSTL_SDK_DIR}}" ]; then cd {{root}}/MPU && cmake --preset a7-debug --log-level=WARNING; \
     else echo "OpenSTLinux SDK not installed ({{OSTL_SDK_DIR}}): skipping build_mpu/a7-debug"; fi
    @echo "Configured: build_mcu/cm4-debug, build_mpu/a7-debug, build_x86/{host,coverage}/{mcu,mpu}"

[private]
venv:
    @[ -x "{{root}}/.venv/bin/ninja" ] || uv sync --locked --quiet

[private]
cmake-build project preset: venv
    cd {{root}}/{{project}} && cmake --preset {{preset}} --log-level=WARNING
    cd {{root}}/{{project}} && cmake --build --preset {{preset}} --parallel

# Install ST's OpenSTLinux SDK archive (MP1-DEV-x86 .tar.gz) into MPU/sdk (gitignored)
install-mpu-sdk archive:
    #!/usr/bin/env bash
    set -euo pipefail
    dest="{{OSTL_SDK_DIR}}"
    [ -f "{{archive}}" ] || { echo "No such file: {{archive}}" >&2; exit 1; }
    case "$(basename "{{archive}}")" in
        *"${OSTL_DISTRO}"*) ;;
        *) echo "Archive does not match OSTL_DISTRO=${OSTL_DISTRO} (tools/versions.env)" >&2; exit 1 ;;
    esac
    [ ! -e "$dest" ] || { echo "$dest already exists; remove it first to reinstall" >&2; exit 1; }
    tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
    echo "Extracting {{archive}}..."
    tar -xzf "{{archive}}" -C "$tmp"
    # The installer writes $dest into the binaries: the SDK only works at this path.
    sh "$tmp"/*/sdk/*-toolchain-*.sh -y -d "$dest"
    echo "SDK installed: $dest"

# ── Build ────────────────────────────────────────────────────────────────────────

# Build the user code and unit tests for x86 (MCU libs + tested apps/platform, MPU libs + apps) -> build_x86/host/
build: (cmake-build "MCU" "host") (cmake-build "MPU" "host")

# Cross-build the Cortex-M4 firmware (BUILD_TYPE=debug|release)
build-mcu: (cmake-build "MCU" cm4_preset)

# Cross-build the Cortex-A7 Linux apps with the OpenSTLinux SDK (BUILD_TYPE=debug|release)
build-mpu: _sdk (cmake-build "MPU" a7_preset)

[private]
_sdk:
    @[ -d "{{OSTL_SDK_DIR}}" ] || { echo "OpenSTLinux SDK not found: {{OSTL_SDK_DIR}} (run: just install-mpu-sdk <archive>)" >&2; exit 1; }

# ── Test ───────────────────────────────────────────────────────────────────────────

# Build for x86 and run all unit tests (no instrumentation)
test: build (_ctest "host")

# just test, then unit tests again with gcov + ASan/UBSan; gcovr HTML report in build_x86/coverage/report/
coverage:
    #!/usr/bin/env bash
    set -euo pipefail
    just="{{just_executable()}} --justfile {{justfile()}}"
    cov="{{root}}/build_x86/coverage"
    report="$cov/report"

    echo "==> [1/4] x86 build (build_x86/host)"
    $just build

    echo "==> [2/4] unit tests"
    $just _ctest host

    echo "==> [3/4] coverage + ASan/UBSan build (build_x86/coverage) and tests"
    $just cmake-build MCU host-coverage
    $just cmake-build MPU host-coverage
    find "$cov" -name '*.gcda' -delete
    ASAN_OPTIONS=detect_leaks=1:abort_on_error=1 UBSAN_OPTIONS=print_stacktrace=1 \
        $just _ctest host-coverage

    echo "==> [4/4] gcovr report (build_x86/coverage/report)"
    rm -rf "$report" && mkdir -p "$report"
    gcovr --root "{{root}}" \
          --filter "{{root}}/MCU/(libs|apps|platform/stm32mp157d-dk1/src)/" \
          --filter "{{root}}/MPU/(libs|apps)/" \
          --html-details "$report/index.html" \
          --print-summary --txt "$report/summary.txt" \
          "$cov/mcu" "$cov/mpu"
    cat "$report/summary.txt"
    echo "Coverage report: $report/index.html"

# Run the MCU and MPU unit tests of an already built x86 preset (host | host-coverage)
[private]
_ctest preset:
    cd {{root}}/MCU && ctest --preset {{preset}}
    cd {{root}}/MPU && ctest --preset {{preset}}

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

# Serial console of the board (ST-LINK VCP, 115200). Exit with Ctrl+]
console port="/dev/ttyACM0" baud="115200": attach-mcu venv
    python -m serial.tools.miniterm --eol CR --raw --exit-char 29 {{port}} {{baud}}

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

# Copy a Cortex-A7 app to the board (/usr/local/bin) over SSH
deploy-mpu app="hello": build-mpu
    @[ -x "{{a7_bin}}/{{app}}" ] || { echo "No app '{{app}}' in {{a7_bin}} (MPU/apps/<name>)" >&2; exit 1; }
    ssh {{board}} 'mkdir -p /usr/local/bin'
    scp -q "{{a7_bin}}/{{app}}" "{{board}}:/usr/local/bin/{{app}}"
    @echo "Deployed {{app}} -> {{board}}:/usr/local/bin/{{app}}"

# Deploy a Cortex-A7 app and run it on the board (extra args are passed to the app)
run-mpu app="hello" *args: (deploy-mpu app)
    ssh -t {{board}} /usr/local/bin/{{app}} {{args}}

# Deploy an app and start it under gdbserver on the board (port 2345); used by launch.json
debug-mpu app="hello": (deploy-mpu app)
    ssh {{board}} 'killall -q gdbserver; exec gdbserver :2345 /usr/local/bin/{{app}}'

# Write the OpenSTLinux Starter Package to the board's SD card over USB-C (DFU)
[confirm("This ERASES the SD card in the board and writes OpenSTLinux. Continue? [y/N]")]
flash-mpu:
    #!/usr/bin/env bash
    set -euo pipefail

    # 1. STM32CubeProgrammer CLI. Default: the Windows install, which handles the DFU
    #    device natively (it disconnects and reconnects during flashing, which usbipd
    #    forwarding into WSL does not follow well). Override with CUBEPROG=<path>.
    cli="${CUBEPROG:-}"
    if [ -z "$cli" ]; then
        for c in "/mnt/c/Program Files/STMicroelectronics/STM32Cube/STM32CubeProgrammer/bin/STM32_Programmer_CLI.exe" \
                 "{{tools_dir}}/STM32CubeProgrammer/bin/STM32_Programmer_CLI" \
                 "$(command -v STM32_Programmer_CLI || true)"; do
            [ -n "$c" ] && [ -x "$c" ] && { cli="$c"; break; }
        done
    fi
    [ -n "$cli" ] || { cat >&2 <<'MSG'
    STM32CubeProgrammer not found. Install the Windows version (it also installs the USB DFU driver):
      https://www.st.com/en/development-tools/stm32cubeprog.html  (default install folder)
    MSG
    exit 1; }

    # 2. Flash layout from the Starter Package in {{tools_dir}}.
    tsv="$(find "{{tools_dir}}" -path '*openstlinux*' -name "${MPU_FLASHLAYOUT}" -print -quit 2>/dev/null || true)"
    [ -n "$tsv" ] || { cat >&2 <<MSG
    ${MPU_FLASHLAYOUT} not found under {{tools_dir}}.
    Download the STM32MP1 Starter Package ${OSTL_RELEASE} (${OSTL_DISTRO}) and extract it there:
      https://www.st.com/en/embedded-software/stm32mp1starter.html
      tar -xzf en.flash-stm32mp1-*.tar.gz -C {{tools_dir}}
    MSG
    exit 1; }
    images="$(cd "$(dirname "$tsv")/../.." && pwd)"   # .../images/stm32mp1 (tsv paths are relative to it)
    rel="${tsv#"$images"/}"

    # 3. The board must be in USB boot mode and connected on the USB OTG port.
    if ! "$cli" -l usb 2>/dev/null | tr -d '\r' | grep -q 'USB1'; then
        cat >&2 <<'MSG'
    No STM32 device in DFU mode. On the DK1:
      - USB-C cable on CN7 (USB OTG), not only on CN6 (power)
      - SW1: BOOT0 = OFF, BOOT2 = OFF (USB/UART boot), then press RESET (B2)
    Then run: just flash-mpu
    MSG
        exit 1
    fi

    # 4. Flash. The CLI runs from the images folder because the .tsv uses relative paths.
    echo "Flashing $rel"
    echo "  from $images"
    cd "$images"
    "$cli" -c port=usb1 -w "$rel"

    cat <<'MSG'

    Done. To boot Linux from the SD card:
      - SW1: BOOT0 = ON, BOOT2 = ON, then press RESET (B2)
      - Console: /dev/ttyACM0 at 115200 (ST-LINK serial port; run `just attach-mcu` first)
    MSG

# ── Clean ─────────────────────────────────────────────────────────────────────────────

# Remove build outputs (build_mcu/, build_mpu/, build_x86/)
clean:
    rm -rf {{root}}/build_mcu {{root}}/build_mpu {{root}}/build_x86

# clean + Python env, caches and stray tool artifacts
clean-all: clean
    rm -rf {{root}}/.venv {{root}}/.cache
    find {{root}} \( -path {{root}}/.git -o -path {{root}}/MPU/sdk \) -prune -o \
        \( -name __pycache__ -o -name '*.gcda' -o -name '*.gcno' \) -prune -exec rm -rf {} +
