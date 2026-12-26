#!/bin/sh
# Run the original under Wine on a private Xvfb, the way it starts once
# installed: VRacer.exe (the shell) runs menu.exe, a race start makes the menu
# write EXITCODE=40 into Menu.ini, the shell runs spel.dat, and the menu comes
# back after the race.  See docs/reference/runtime-wine.md.
#
#   tools/research/play-original.sh            full game (shell)
#   tools/research/play-original.sh spel       spel.dat alone
#
# Needs the disc extracted in .work/cd (7z x -o.work/cd VRACER.iso).
#
# The full game runs from .work/play, a writable copy of data/ with MenuData/
# flattened into it: the shell starts menu.exe and spel.dat by bare name and
# reads Menu.ini from its current directory.  spel.dat alone runs from
# .work/game.  Wine drive D: is the extracted disc as a CD-ROM drive, which
# satisfies the menu's CD check; spel.dat is given NOCD=D, its own bypass.
#
# It runs on a private Xvfb, :95, started here.  To watch and play it on your
# own screen, set VR_DISPLAY (e.g. VR_DISPLAY=$DISPLAY).  The Wine virtual
# desktop is 800x600, so the menu (800x600) and the race (640x480) can each
# set their mode.
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
W="$ROOT/.work"
export WINEPREFIX="$W/wp" WINEDEBUG=${WINEDEBUG:--all}

[ -d "$W/cd/data" ] || { echo "extract the disc into $W/cd first" >&2; exit 1; }

if [ ! -d "$WINEPREFIX" ]; then
    WINEARCH=win32 wineboot -i >/dev/null 2>&1
fi
ln -sfn ../../cd "$WINEPREFIX/dosdevices/d:"
wine reg add 'HKLM\Software\Wine\Drives' /v d: /d cdrom /f >/dev/null 2>&1
wine reg add 'HKCU\Software\Wine\Explorer' /v Desktop /d Default /f >/dev/null 2>&1
wine reg add 'HKCU\Software\Wine\Explorer\Desktops' /v Default /d 800x600 /f >/dev/null 2>&1
wineserver -w

if [ ! -d "$W/play" ]; then
    cp -r "$W/cd/data" "$W/play"
    cp "$W/play/MenuData/"* "$W/play/"
    chmod -R u+w "$W/play"
    sed -i 's/^DEBUGON=0/DEBUGON=1/' "$W/play/raser.ini"
fi
if [ ! -d "$W/game" ]; then
    cp -r "$W/cd/data" "$W/game"
    chmod -R u+w "$W/game"
    sed -i 's/^DEBUGON=0/DEBUGON=1/' "$W/game/raser.ini"
fi

export DISPLAY=${VR_DISPLAY:-:95}
if [ "$DISPLAY" = :95 ] && ! pgrep -f "Xvfb :95 " >/dev/null; then
    Xvfb :95 -screen 0 1024x768x24 >/dev/null 2>&1 &
    sleep 1
fi

if [ "$1" = spel ]; then
    cd "$W/game" && exec env NOCD=D wine ./spel.dat
fi
cd "$W/play" && exec wine VRacer.exe
