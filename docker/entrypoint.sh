#!/usr/bin/env bash
# Container entry: checks what is mounted and runs the command (default: tools/check.sh).
set -euo pipefail
cd /work
[ -f "$MSVC6_ROOT/VC98/BIN/CL.EXE" ] || { echo "Visual C++ 6.0 SP3 is not mounted at $MSVC6_ROOT" >&2; exit 2; }
[ -f "$DELPHI5_ROOT/Bin/DCC32.EXE" ] || { echo "Delphi 5 is not mounted at $DELPHI5_ROOT" >&2; exit 2; }
sha256sum -c --quiet data/original.sha256

# Wine only accepts a prefix that belongs to the current user, so copy the prepared one.
if [ "$(stat -c %u "$WINEPREFIX")" != "$(id -u)" ]; then
    cp -r "$WINEPREFIX" /tmp/wineprefix
    export WINEPREFIX=/tmp/wineprefix
fi

# reccmp-user.yml is different for everyone and not in git.
[ -f reccmp-user.yml ] || printf 'targets:\n  SPEL:\n    path: orig/spel.dat\n  VRACER:\n    path: orig/VRacer.exe\n' > reccmp-user.yml
exec "$@"
