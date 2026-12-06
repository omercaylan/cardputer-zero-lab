#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
cd "$root/projects/APPLaunch/dist"
exec ./M5CardputerZero-APPLaunch "$@"
