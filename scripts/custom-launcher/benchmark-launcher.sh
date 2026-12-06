#!/usr/bin/env bash
set -euo pipefail

here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
if (( $# != 1 )); then
    echo "Usage: $0 OUTPUT_DIRECTORY" >&2
    exit 2
fi
mkdir -p -- "$1"
output=$(cd -- "$1" && pwd)
scratch=$(mktemp -d)
trap 'rm -f -- "$scratch/probe.so"; rmdir -- "$scratch"' EXIT
cc -O2 -Wall -Wextra -shared -fPIC "$here/benchmark-probe.c" \
    $(pkg-config --cflags --libs sdl2) -ldl -o "$scratch/probe.so"
python3 "$here/benchmark.py" "$here/run-simulator.sh" "$scratch/probe.so" "$output"
