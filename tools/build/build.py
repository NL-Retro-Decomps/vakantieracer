# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The vakantieracer contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Build the C++ programs from src/ with Visual C++ 6.0 SP3 under Wine.

Usage: python3 -I tools/build/build.py [spel|vracer ...]     (default: both)
Output: build/spel/spel.exe, build/vracer/VRacer.exe with their PDBs, build/reccmp-build.yml

Compiles in parallel (BUILD_JOBS, default: the number of CPUs) and only what changed: a .cpp is
compiled again when it, or a header it includes from its own folder, is newer than its object.
Menu.exe is Delphi: see tools/delphi/.
"""
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / 'build'
MSVC = ROOT / 'tools' / 'build' / 'msvc.sh'

# docs/COMPILER.md has the evidence for each option.
CFLAGS = ['/O2', '/ML', '/W3', '/Zi', '/DWIN32', '/DNDEBUG', '/D_WINDOWS']
# Folders of src/ and single files that were not compiled with /O2, with the options that take its place; a
# file goes before its folder. The game's own files keep every copy of a string, and the libraries keep one: /O2
# is /Ox /Gy with /GF, which merges them. /Ob2 also puts the parts of a start-up function together. The files of
# those folders that do not have it yet, and why, are in docs/COMPILER.md.
OPTIMIZE = {
    'spel/game': ['/Ox', '/Gy'],
    'spel/davi_script': ['/O2', '/Ob2'],
    **{f'spel/engine/{name}.cpp': ['/O2', '/Ob2'] for name in (
        'bbox', 'cam_main', 'ifc_main', 'obj_dmg', 'obj_main', 'obj_mstx', 'obj_mstx_cache', 'obj_phys', 'rd_chunk',
        'rd_drmap', 'rd_main', 'rd_plane', 'rd_rail', 'rd_triangle', 'tmg_main', 'touch')},
}
LIBS = ['kernel32.lib', 'user32.lib', 'gdi32.lib', 'winmm.lib', 'advapi32.lib']
TARGETS = {
    'spel': {'exe': 'spel.exe', 'flags': [*CFLAGS, '/GX'],
             'libs': [*LIBS, 'ddraw.lib', 'dinput.lib', 'dsound.lib', 'dxguid.lib']},
    'vracer': {'exe': 'VRacer.exe', 'flags': [*CFLAGS, '/GX'], 'libs': LIBS},
}
INCLUDE_RE = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.M)


def winpath(p):
    # Wine maps drive Z: to the Unix root, so this is what `winepath -w` prints.
    return 'Z:' + str(Path(p).resolve()).replace('/', '\\')


def local_includes(path, src, seen):
    """The headers under src that `path` includes, directly or through other headers."""
    for name in INCLUDE_RE.findall(path.read_text(errors='replace')):
        for base in (path.parent, src):
            header = (base / name).resolve()
            if header.is_file():
                if header not in seen:
                    seen.add(header)
                    local_includes(header, src, seen)
                break
    return seen


def options(cpp, flags):
    """The compiler options of one source file."""
    file = cpp.relative_to(ROOT / 'src')
    option = OPTIMIZE.get(file.as_posix()) or OPTIMIZE.get(file.parent.as_posix(), ['/O2'])
    return [*option, *(f for f in flags if f != '/O2')]


def compile_one(cpp, src, out, flags):
    """Returns (object or None, message, was it compiled)."""
    rel = cpp.relative_to(src)
    obj = out / 'obj' / rel.with_suffix('.obj')
    obj.parent.mkdir(parents=True, exist_ok=True)
    newest = max(f.stat().st_mtime for f in [cpp, *local_includes(cpp, src, set())])
    if obj.exists() and obj.stat().st_mtime > newest:
        return obj, '', False
    # Each object gets its own program database: VC6 locks a shared one.
    r = subprocess.run([str(MSVC), 'CL', '/c', *options(cpp, flags), '/I' + winpath(src), '/Fd' + winpath(obj.with_suffix('.pdb')),
                        '/Fo' + winpath(obj), winpath(cpp)], capture_output=True, text=True)
    lines = [x for x in (r.stdout + r.stderr).splitlines() if x.strip() and x.strip() != cpp.name]
    msg = f'{rel}:\n' + '\n'.join(lines) if lines else ''
    if r.returncode:
        obj.unlink(missing_ok=True)
        return None, msg or f'{rel}: the compiler failed', True
    return obj, msg, True


def original_place(cpp):
    """Where the original has this file: the middle one of its addresses."""
    found = sorted(re.findall(r'^// FUNCTION: \w+ 0x([0-9a-f]{8})', cpp.read_text(errors='replace'), re.M))
    return found[len(found) // 2] if found else ''


def build(name):
    conf, src, out = TARGETS[name], ROOT / 'src' / name, BUILD / name
    if extra := os.environ.get('EXTRA_INCLUDE'):  # for tools/fragile.py --measure
        conf = {**conf, 'flags': [*conf['flags'], '/FI' + winpath(extra), f'/DEXTRA_{Path(extra).stat().st_size}']}
    sources = sorted(src.rglob('*.cpp'))
    if not sources:
        print(f'{name}: no sources yet')
        return True
    # Objects hold absolute paths: start clean when the folder or the options change.
    stamp, want = out / 'obj' / '.stamp', f'{ROOT}\n{conf["flags"]}\n{OPTIMIZE}'
    if not stamp.exists() or stamp.read_text() != want:
        shutil.rmtree(out / 'obj', ignore_errors=True)
        (out / 'obj').mkdir(parents=True)
        stamp.write_text(want)
    # The first compile runs alone: in a new Wine prefix parallel processes race to create it.
    results = [compile_one(sources[0], src, out, conf['flags'])]
    with ThreadPoolExecutor(int(os.environ.get('BUILD_JOBS', 0)) or os.cpu_count() or 1) as pool:
        results += pool.map(lambda c: compile_one(c, src, out, conf['flags']), sources[1:])
    for _, msg, _ in results:
        if msg:
            print(msg)
    if any(obj is None for obj, _, _ in results):
        return False
    exe = out / conf['exe']
    # Link in the order of the original. The constructors of global objects run in that order, and the game stops at
    # once when a log file is made before the one that it uses.
    place = {obj: original_place(cpp) for cpp, (obj, _, _) in zip(sources, results)}
    linked, objs = out / 'obj' / '.linked', sorted(place, key=place.get)
    listing = '\n'.join(map(str, objs))
    if exe.exists() and linked.exists() and linked.read_text() == listing and not any(c for _, _, c in results):
        print(f'{name}: up to date')
        return True
    linked.unlink(missing_ok=True)
    exe.unlink(missing_ok=True)
    r = subprocess.run([str(MSVC), 'LINK', '/SUBSYSTEM:WINDOWS', '/DEBUG', '/DEBUGTYPE:CV', '/INCREMENTAL:NO',
                        '/PDB:' + winpath(exe.with_suffix('.pdb')), '/OUT:' + winpath(exe),
                        *map(winpath, objs), *conf['libs']], capture_output=True, text=True)
    lines = [x for x in (r.stdout + r.stderr).splitlines() if x.strip()]
    if lines:
        print('\n'.join(lines))
    if r.returncode or not exe.exists():
        exe.unlink(missing_ok=True)
        print(f'{name}: the linker failed')
        return False
    linked.write_text(listing)
    print(f'{name}: built {exe.relative_to(ROOT)}')
    return True


def main():
    names = sys.argv[1:] or list(TARGETS)
    if bad := [n for n in names if n not in TARGETS]:
        sys.exit(f'unknown target {bad[0]}; choose from {", ".join(TARGETS)}')
    ok = all([build(n) for n in names])
    built = [n for n in TARGETS if (BUILD / n / TARGETS[n]['exe']).exists()]
    BUILD.mkdir(exist_ok=True)
    (BUILD / 'reccmp-build.yml').write_text('project: ..\ntargets:\n' + ''.join(
        f'  {n.upper()}:\n    path: {n}/{TARGETS[n]["exe"]}\n'
        f'    pdb: {n}/{Path(TARGETS[n]["exe"]).stem}.pdb\n' for n in built))
    sys.exit(not ok)


if __name__ == '__main__':
    main()
