#!/usr/bin/env bash
# Compatibility entry point. Autostart now requires --autostart explicitly.
set -euo pipefail
root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
if [[ $# -gt 0 && "$1" != --* ]]; then
    binary_path="$1";shift
    exec bash "$root/scripts/install.sh" --build-dir "$(dirname -- "$binary_path")" "$@"
fi
exec bash "$root/scripts/install.sh" "$@"
