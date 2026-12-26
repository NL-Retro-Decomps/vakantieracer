#!/usr/bin/env bash
# Run a reccmp tool on a C++ program that tools/build/build.py built.
# Usage: tools/reccmp.sh spel|vracer [vtable|datacmp|decomplint|stackcmp] [arguments...]
#   tools/reccmp.sh spel --nolib                 score every function in src/spel
#   tools/reccmp.sh spel --verbose 0x4773c0      show how one function differs
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
export WINEDEBUG=-all
export WINEPREFIX="${WINEPREFIX:-$HOME/.local/share/vakantieracer/wineprefix}"
TARGET="${1:?usage: tools/reccmp.sh spel|vracer [arguments...]}"; shift
TOOL=reccmp
if [[ "${1:-}" =~ ^(vtable|datacmp|decomplint|stackcmp)$ ]]; then TOOL="$1"; shift; fi
cd "$ROOT/build"
exec "${RECCMP_VENV:-$ROOT/.venv}/bin/reccmp-$TOOL" --target "${TARGET^^}" "$@" 2> >(grep -vE 'winediag|systray|explorer' >&2)
