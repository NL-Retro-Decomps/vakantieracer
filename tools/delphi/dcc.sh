#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The vakantieracer contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
# Compile a Delphi 5 project under Wine, linked with Borland's debug units as Menu.exe was.
# Usage: tools/delphi/dcc.sh PROJECT.dpr OUTPUT_FOLDER [dcc32 options...]
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
T="${DELPHI5_ROOT:-$ROOT/toolchain/delphi5}"
export WINEDEBUG=-all WINEARCH=win32
export WINEPREFIX="${WINEPREFIX:-$HOME/.local/share/vakantieracer/wineprefix}"
mkdir -p "$WINEPREFIX" "$2"
if [ ! -d "$WINEPREFIX/dosdevices" ]; then wineboot -i > /dev/null 2>&1; fi
# An assertion stores the path of its source file: Davilex had the menu in D:\aVak\source
# and its own components in D:\entertainmentlib and D:\avak\components.
mkdir -p "$ROOT/build/drive_d/aVak"
mkdir -p "$ROOT/build/menu/source" "$ROOT/build/menu/entertainmentlib" "$ROOT/build/menu/components"
ln -sfn "$ROOT/build/menu/source" "$ROOT/build/drive_d/aVak/source"
ln -sfn "$ROOT/build/menu/components" "$ROOT/build/drive_d/aVak/components"
ln -sfn "$ROOT/build/menu/entertainmentlib" "$ROOT/build/drive_d/entertainmentlib"
ln -sfn "$ROOT/build/drive_d" "$WINEPREFIX/dosdevices/d:"
w() { local p; p="$(cd "$1" && pwd -P)"; printf 'Z:%s' "${p//\//\\}"; }
PROJECT="$(w "$(dirname "$1")")\\$(basename "$1")"
OUT="$(w "$2")"
shift 2
# -GD writes a .map with every symbol: the comparison reads the addresses from it.
exec wine "$T/Bin/DCC32.EXE" -B -Q -GD "-E$OUT" "-N$OUT" \
    "-U$(w "$T/Lib/Debug");$(w "$T/Lib");$(w "$T/Source/Toolsapi")" "-R$(w "$T/Lib")" "$@" "$PROJECT"
