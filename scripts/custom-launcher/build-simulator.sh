#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
cd "$root/projects/APPLaunch"
export CONFIG_DEFAULT_FILE=linux_x86_sdl2_config_defaults.mk
export CONFIG_REPO_AUTOMATION=y
unset CardputerZero

scons="${SCONS:-$root/.venv/bin/scons}"
if [[ ! -x "$scons" ]]; then
    echo "SCons is missing. Create .venv or set SCONS to an executable path." >&2
    exit 1
fi

if [[ ${1:-} == --clean ]]; then
    "$scons" distclean
    shift
fi
if (( $# != 0 )); then
    echo "Usage: $0 [--clean]" >&2
    exit 2
fi
"$scons" -j "${JOBS:-8}"
