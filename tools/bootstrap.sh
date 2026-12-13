#!/usr/bin/env bash
# ******************************************************************************
#  bootstrap.sh — install the pinned host toolchain for this workspace.
#
#  Installs (only if missing):
#    - uv                        -> ~/.local/bin
#    - Arm GNU Toolchain         -> $STM32MP_TOOLS_DIR
#    - xPack OpenOCD             -> $STM32MP_TOOLS_DIR
#    - Python env (ninja, gcovr) -> <repo>/.venv  (via `uv sync`)
#
#  Nothing needs root. USB access rules (udev) are printed at the end.
#  Usage: tools/bootstrap.sh       (normally via `just setup`)
# ******************************************************************************
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck source=versions.env
source "${repo_root}/tools/versions.env"

tools_dir="${STM32MP_TOOLS_DIR:-${HOME}/Tools}"
mkdir -p "${tools_dir}" "${HOME}/.local/bin"

tmp="$(mktemp -d)"
trap 'rm -rf "${tmp}"' EXIT

log() { printf '\033[1;34m==>\033[0m %s\n' "$*"; }

# --- uv -----------------------------------------------------------------------
if ! command -v uv >/dev/null 2>&1 && [ ! -x "${HOME}/.local/bin/uv" ]; then
    log "Installing uv ${UV_VERSION} -> ~/.local/bin"
    base="https://github.com/astral-sh/uv/releases/download/${UV_VERSION}"
    pkg="uv-x86_64-unknown-linux-gnu.tar.gz"
    curl -fsSL -o "${tmp}/${pkg}" "${base}/${pkg}"
    curl -fsSL -o "${tmp}/${pkg}.sha256" "${base}/${pkg}.sha256"
    (cd "${tmp}" && sha256sum -c "${pkg}.sha256")
    tar -xzf "${tmp}/${pkg}" -C "${tmp}"
    install -m 0755 "${tmp}/uv-x86_64-unknown-linux-gnu/uv" "${tmp}/uv-x86_64-unknown-linux-gnu/uvx" "${HOME}/.local/bin/"
else
    log "uv already installed: $(command -v uv || echo "${HOME}/.local/bin/uv")"
fi
export PATH="${HOME}/.local/bin:${PATH}"

# --- Arm GNU Toolchain ----------------------------------------------------------
gcc_dir="${tools_dir}/arm-gnu-toolchain-${ARM_GCC_VERSION}-x86_64-arm-none-eabi"
if [ ! -x "${gcc_dir}/bin/arm-none-eabi-gcc" ]; then
    log "Installing Arm GNU Toolchain ${ARM_GCC_VERSION} -> ${gcc_dir}"
    base="https://developer.arm.com/-/media/Files/downloads/gnu/${ARM_GCC_VERSION}/binrel"
    pkg="arm-gnu-toolchain-${ARM_GCC_VERSION}-x86_64-arm-none-eabi.tar.xz"
    curl -fSL --progress-bar -o "${tmp}/${pkg}" "${base}/${pkg}"
    curl -fsSL -o "${tmp}/${pkg}.sha256asc" "${base}/${pkg}.sha256asc"
    (cd "${tmp}" && sha256sum -c "${pkg}.sha256asc")
    tar -xJf "${tmp}/${pkg}" -C "${tools_dir}"
else
    log "Arm GNU Toolchain present: ${gcc_dir}"
fi

# --- xPack OpenOCD ------------------------------------------------------------------
ocd_dir="${tools_dir}/xpack-openocd-${OPENOCD_VERSION}"
if [ ! -x "${ocd_dir}/bin/openocd" ]; then
    log "Installing xPack OpenOCD ${OPENOCD_VERSION} -> ${ocd_dir}"
    base="https://github.com/xpack-dev-tools/openocd-xpack/releases/download/v${OPENOCD_VERSION}"
    pkg="xpack-openocd-${OPENOCD_VERSION}-linux-x64.tar.gz"
    curl -fSL --progress-bar -o "${tmp}/${pkg}" "${base}/${pkg}"
    curl -fsSL -o "${tmp}/${pkg}.sha" "${base}/${pkg}.sha"
    (cd "${tmp}" && sha256sum -c "${pkg}.sha")
    tar -xzf "${tmp}/${pkg}" -C "${tools_dir}"
else
    log "OpenOCD present: ${ocd_dir}"
fi

# --- Python env (.venv) -------------------------------------------------------------
log "Syncing Python environment (.venv)"
(cd "${repo_root}" && uv sync --quiet)

# --- Host prerequisites check ----------------------------------------------------------
missing=()
for t in cmake gcc g++ gdb-multiarch; do command -v "$t" >/dev/null || missing+=("$t"); done
if [ ${#missing[@]} -gt 0 ]; then
    printf '\033[1;33mMissing system packages:\033[0m %s  (sudo apt install ...)\n' "${missing[*]}"
fi

if [ ! -f /etc/udev/rules.d/60-openocd.rules ]; then
    cat <<EOF

$(printf '\033[1;33m')One-time USB setup (needs sudo, run yourself):$(printf '\033[0m')
  sudo cp ${ocd_dir}/openocd/contrib/60-openocd.rules /etc/udev/rules.d/
  sudo udevadm control --reload-rules && sudo udevadm trigger
  sudo usermod -aG plugdev,dialout \$USER

  WSL2: attach the ST-LINK from Windows (admin PowerShell, once per bind):
    usbipd list                       # find VID 0483:374b (ST-LINK/V2-1)
    usbipd bind   --busid <BUSID>
    usbipd attach --wsl --busid <BUSID>
EOF
fi

log "Bootstrap complete."
