#!/bin/sh
# Check what this computer has for the matching decompilation. Changes nothing.
# Exit 0 when everything is there. docs/COMPILER.md explains how to get what is missing.
set -u
cd "$(dirname "$0")/.."
missing=0
ok()   { echo "  ok       $1"; }
miss() { echo "  MISSING  $1"; echo "           $2"; missing=1; }
file() { if [ -e "$1" ]; then ok "$1"; else miss "$1" "$2"; fi; }

echo "Tools:"
if command -v wine >/dev/null 2>&1; then ok wine; else miss wine "it runs the compilers (32-bit)"; fi
if .venv/bin/python -c 'import reccmp, capstone, pefile' 2>/dev/null; then ok "Python packages in .venv"
else miss "Python packages in .venv" "python3 -m venv .venv && .venv/bin/pip install -r requirements.txt"; fi
file reccmp-user.yml ".venv/bin/reccmp-project detect --search-path orig"
echo "Compilers:"
file toolchain/vs6sp3/VC98/BIN/CL.EXE "Visual C++ 6.0 with Service Pack 3"
if [ -f toolchain/vs6sp3/VC98/BIN/C2.DLL ]; then
    if [ "$(sha256sum toolchain/vs6sp3/VC98/BIN/C2.DLL | cut -d' ' -f1)" = a0cc45f83fd0ed009aa4f43df5598105a1049ad9675de0b1089be7cce7d3c153 ]; then ok "Service Pack 3's C2.DLL"
    else miss "Service Pack 3's C2.DLL" "this is another version: it gives different code"; fi
fi
file toolchain/delphi5/Bin/DCC32.EXE "Borland Delphi 5 (only for Menu.exe)"
echo "The game (data/original.sha256):"
while read -r sum name; do
    if [ ! -f "$name" ]; then miss "$name" "copy it from your CD (README.md, Setup)"
    elif [ "$(sha256sum "$name" | cut -d' ' -f1)" = "$sum" ]; then ok "$name"
    else miss "$name" "this is another version, or it was changed: copy it again from the CD"; fi
done < data/original.sha256
[ $missing -eq 0 ] && echo "Everything is there."
exit $missing
