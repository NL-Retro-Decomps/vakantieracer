# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The vakantieracer contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Write data/menu.csv: every function of Menu.exe, its unit, and which ones count.

Usage: .venv/bin/python -I tools/delphi/inventory.py

The program has a table with the borders of its units. Borland's functions are named by compiling
borland.dpr, which uses every Borland unit that Menu.exe lists: equal bytes, apart from addresses.
Columns: address|size|region|hint|symbol
  region   "game", or "library" for code that does not count: Borland's and third-party units, and the
           empty initialization and finalization that Delphi adds to every unit
  hint     the unit; "unit_<address>" when its name is not known; "import" for the jump to a Windows
           function
The functions come from following the code: what is called or pointed to, from routine.py's walk.
"""
import re
import subprocess
import sys
from bisect import bisect_right
from pathlib import Path

import capstone

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
from image import PADDING, Image, read_map  # noqa: E402
from routine import MD, walk  # noqa: E402

# Units by others whose source can be had: both are DelphiX by Hiroyuki Hori (docs/COMPILER.md).
THIRD_PARTY = {'DIB', 'DXClass', 'DXSounds'}
# Units without a path or a class with type information, by address. The names are those that are left in
# the program's list of units; the contents say which is which.
NAMED_BY_HAND = {
    0x40ecc0: 'ActiveX',            # Succeeded, used by Forms and ComObj
    0x424d0c: 'Printers',           # frees one object at the end
    0x45aba8: 'MMSystem',           # used by MPlayer
    0x45f208: 'DIBUtils',           # 'Device Independent Bitmap'
    0x4605e8: 'DIBBltTransparent',  # draws, for DaviGraphicButton
    0x464bd0: 'IniStuff',           # TSafeIniFile, TIniObject
    0x465114: 'DXClass',            # DelphiX: FreeLibList, InitCosinTable
    0x465f78: 'DXSounds',           # DelphiX: frees the two driver lists
    0x465ffc: 'DataTuneUp',         # TTuneUp
    0x4664c8: 'DataRankResults',    # TRankResults
    0x466cb4: 'MenuSoundUtils',     # 'PlayWave', 'LoadMusic'
    0x4677fc: 'MenuUtils',          # helpers for the forms
    0x469638: 'DataGameIni',        # TGameIni
    0x469dd8: 'MenuStrings',        # the section 'MenuStrings'
    0x46c878: 'DataCharResult',     # TCharResult
    0x46d9f4: 'DataTrack',          # TTrack
    0x46e188: 'DataMenu',           # TMenuIni
    0x48b3f8: 'DsgnIntf',           # 'mrNone', 'mrOk': the property editor for modal results
    0x492280: 'GameMenuExceptionLogger',  # TExceptionLogger
}
BORLAND = {'ActiveX', 'Printers', 'MMSystem', 'DsgnIntf'}
MIN_BYTES = 12  # fewer bytes that are not addresses say too little


def pattern(md, image, start, end):
    """(regular expression, how many bytes it fixes, size, longest literal) of a function.

    Every address in it is left open."""
    size = end - start
    while size and any(image.bytes(start, size).endswith(p) for p in PADDING):
        size -= next(len(p) for p in PADDING if image.bytes(start, size).endswith(p))
    free = set()
    i = bisect_right(image.relocs, start - 1)
    while i < len(image.relocs) and image.relocs[i] < start + size:
        free.update(range(image.relocs[i] - start, image.relocs[i] - start + 4))
        i += 1
    # Past an `except` or a `case` only the walk stays in step with the instructions.
    routine = walk(image, start, end)
    for ins in routine[1] if routine else md.disasm(image.bytes(start, size), start):
        if ins.bytes[0] in (0xe8, 0xe9) and ins.size == 5:
            free.update(range(ins.address + 1 - start, ins.address + 5 - start))
    code = image.bytes(start, size)
    fixed = sum(1 for k in range(size) if k not in free)
    # The longest stretch without an address, to search for first: much faster than the expression.
    runs, begin = [], 0
    for k in [*sorted(free), size]:
        runs.append((k - begin, begin))
        begin = k + 1
    length, begin = max(runs)
    expr = b''.join(b'.' if k in free else re.escape(code[k:k + 1]) for k in range(size))
    return expr, fixed, size, (begin, code[begin:begin + length])


def search(expr, literal, code):
    """The offsets in `code` where the whole expression fits."""
    offset, text = literal
    whole, out = re.compile(expr, re.S), []
    at = code.find(text)
    while at >= 0:
        if at >= offset and whole.match(code, at - offset):
            out.append(at - offset)
        at = code.find(text, at + 1)
    return out


def find_borland(md, menu):
    """{address: (size, unit, name)} of Borland's functions in Menu.exe."""
    out = ROOT / 'build' / 'borland'
    r = subprocess.run([ROOT / 'tools' / 'delphi' / 'dcc.sh', ROOT / 'tools' / 'delphi' / 'borland.dpr', out],
                       capture_output=True, text=True)
    if r.returncode:
        sys.exit(f'borland.dpr does not compile:\n{r.stdout[-2000:]}{r.stderr[-2000:]}')
    probe = Image(str(out / 'borland.exe'))
    placed, missing, functions = {}, [], []
    for start, end, unit, name in read_map(out / 'borland.map', probe):
        expr, fixed, size, literal = pattern(md, probe, start, end)
        if unit == 'borland':
            continue
        functions.append([unit, name, expr, size, None])
        if fixed < MIN_BYTES:
            continue
        hits = [menu.start + at for at in search(expr, literal, menu.code)]
        if len(hits) == 1:
            placed[hits[0]] = (size, unit, name)
            functions[-1][4] = hits[0]
        elif not hits:
            missing.append(f'{unit}.{name}')
    return placed, missing, functions


def name_units(menu, borland):
    """[(start, end, unit)]: every unit of Menu.exe. The borders are exact (Image.units).

    The name comes from the type information of a class, from Borland's functions, or from the path
    of the source file that an assertion keeps. A unit that has none of these is called
    unit_<address>."""
    code, out = menu.code, []
    classes = {}
    for m in re.finditer(rb'\x07([\x01-\x3f])', code):
        end = m.end() + m[1][0]
        if menu.start + end in menu.pointers and re.fullmatch(rb'[A-Za-z_]\w*', code[m.end():end]):
            unit = code[end + 11:end + 11 + code[end + 10]]
            if re.fullmatch(rb'[A-Za-z_]\w*', unit):
                classes[menu.start + m.start()] = unit.decode()
    paths = {menu.start + m.start(): m[1].decode()
             for m in re.finditer(rb'D:\\aVak\\source\\(\w+)\.pas\0', code)}
    for start, end, init, _ in menu.units():
        if not init:
            out.append((start, end, 'Menu'))
            continue
        votes = {}
        for a, (size, unit, _) in borland.items():
            if start <= a < end:
                votes[unit] = votes.get(unit, 0) + size
        named = {n for found in (classes, paths) for a, n in found.items() if start <= a < end}
        if len(named) > 1:
            sys.exit(f'{start:#x}: one unit with the names {sorted(named)}')
        out.append((start, end, named.pop() if named else max(votes, key=votes.get) if votes else
                    next((n for a, n in NAMED_BY_HAND.items() if start <= a < end), f'unit_{start:08x}')))
    return out


def find_short(borland, inside, functions, menu):
    """Borland's functions that are too short to recognise anywhere, or that have a twin.

    A unit keeps the order of its source, so such a function has to lie between the neighbours that were
    found. It counts when that gap has as many places that fit as there are functions like it."""
    found = {}
    placed = [f[4] if borland.get(f[4], ('', '', ''))[1:] == tuple(f[:2]) else None for f in functions]
    for i, (unit, name, expr, size, _) in enumerate(functions):
        if placed[i] is not None or unit not in inside or not size:
            continue
        first = last = i
        while first and functions[first - 1][0] == unit and placed[first - 1] is None:
            first -= 1
        while last + 1 < len(functions) and functions[last + 1][0] == unit and placed[last + 1] is None:
            last += 1
        low, high = inside[unit]
        if first and functions[first - 1][0] == unit:
            low = placed[first - 1] + functions[first - 1][3]
        if last + 1 < len(functions) and functions[last + 1][0] == unit:
            high = placed[last + 1]
        hits = [low + m.start() for m in re.finditer(b'(?=' + expr + b')', menu.bytes(low, max(0, high - low)), re.S)
                if (low + m.start()) % 4 == 0 or unit == 'System']  # System has routines in assembly
        twins = [k for k in range(first, last + 1) if functions[k][2] == expr]
        if len(hits) == len(twins):
            for k, a in zip(twins, hits):
                found[a] = size, unit, functions[k][1]
                placed[k] = a
    return found


def is_empty(menu, a):
    """Is this the initialization or finalization that Delphi makes for a unit that has none itself?"""
    code = menu.bytes(a, 48)
    return bool(re.match(rb'\x83\x2d....\x01\xc3', code, re.S) or re.match(
        rb'\x55\x8b\xec\x33\xc0\x55\x68....\x64\xff\x30\x64\x89\x20\xff\x05....\x33\xc0\x5a\x59\x59\x64\x89\x10\x68....\xc3',
        code, re.S))


def find_functions(menu, borland, units):
    """{address: size} of every routine that is not in `borland`.

    What a routine calls is a routine. So is what the tables of a class point to, and any other address
    that is kept somewhere, as long as it does not lie inside a routine and the code there makes sense."""
    library = sorted((a, a + size) for a, (size, _, _) in borland.items())
    ends = [end for _, end, _ in units]

    def limit(a):
        return ends[bisect_right(ends, a)]

    def in_library(a):
        i = bisect_right(library, (a, 1 << 32)) - 1
        return i >= 0 and library[i][0] <= a < library[i][1]

    found, calls = {}, {}

    def follow(todo):
        while todo:
            a = todo.pop()
            if a in found or a in borland or not menu.start <= a < menu.end or in_library(a):
                continue
            routine = walk(menu, a, limit(a))
            if routine is None:
                sys.exit(f'{a:#x}: cannot follow the code')
            found[a], calls[a] = routine[0] - a, routine[3]
            todo += routine[3]

    follow([menu.entry, *(x for _, _, init, final in menu.units() for x in (init, final) if x)])
    for a, (size, _, _) in borland.items():
        for ins in MD.disasm(menu.bytes(a, size), a):
            if ins.mnemonic == 'call' and re.fullmatch(r'0x[0-9a-f]+', ins.op_str):
                t = int(ins.op_str, 16)
                if t % 4 == 0 and menu.start <= t < menu.end and walk(menu, t, limit(t)):
                    follow([t])
    # Now what is only pointed to. Strings lie behind -1 and their length, class data behind a pointer.
    for t in sorted(set(menu.pointers.values())):
        if not menu.start <= t < menu.end or t % 4 or t in found or t in borland or in_library(t):
            continue
        if any(a < t < a + found[a] for a in found if t - 20000 < a < t) or t in menu.pointers:
            continue
        if menu.bytes(t - 8, 4) == b'\xff\xff\xff\xff' or not re.match(rb'[\x50-\x57\xff\x33\x8b\x83\xc3\xb0-\xbf\xe8\xe9]', menu.bytes(t, 1)):
            continue
        if re.match(rb'[\x20-\x7e]{4,}\0', menu.bytes(t, 64)):  # the text of a PChar constant
            continue
        routine = walk(menu, t, limit(t))
        if routine and all(menu.start <= c < menu.end for c in routine[3]):
            follow([t])
    # A handler of a routine that was found later is a part of it.
    out, last = {}, 0
    for a in sorted(set(found) | set(borland)):
        if a in borland:
            last = max(last, a + borland[a][0])
        elif a >= last:
            out[a], last = found[a], a + found[a]
    return out


def main():
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    menu = Image(str(ROOT / 'orig' / 'Menu.exe'))
    borland, missing, functions = find_borland(md, menu)
    ordered = name_units(menu, borland)
    inside = {u: (lo, hi) for lo, hi, u in ordered}
    borland = {a: f for a, f in borland.items() if f[1] in inside and inside[f[1]][0] <= a < inside[f[1]][1]}
    short = find_short(borland, inside, functions, menu)
    borland_units = {f[0] for f in functions}
    generated = {a for _, _, init, final in menu.units() for a in (init, final) if a and is_empty(menu, a)}

    found = find_functions(menu, borland, ordered)
    for a, routine in short.items():
        before = max((b for b in found if b < a), default=0)
        if before + found.get(before, 0) <= a or routine[1] == 'System':  # else a coincidence inside a routine
            found.pop(a, None)
            borland[a] = routine
    rows, count = [], {'game': [0, 0], 'library': [0, 0]}
    last = 0
    for a in sorted(set(found) | set(borland)):
        unit = next(u for lo, hi, u in ordered if lo <= a < hi)
        size, name = (borland[a][0], borland[a][2]) if a in borland else (found[a], '')
        code = menu.bytes(a, size)
        if size == 6 and code[:2] == b'\xff\x25':
            unit, name = 'import', menu.import_stub(a) or ''
        if a in generated:
            region, name = 'library', name or 'generated'
        elif unit == 'import' or unit in borland_units | BORLAND | THIRD_PARTY:
            region = 'library'
        else:
            region = 'game'
        if a < last and region == 'game':
            print(f'warning: {a:#x} lies inside the routine before it')
        last = a + size
        rows.append(f'{a:08x}|{size}|{region}|{unit}|{name}')
        count[region][0] += 1
        count[region][1] += size
    (ROOT / 'data' / 'menu.csv').write_text(
        '# Generated by tools/delphi/inventory.py. Do not edit by hand.\n'
        'address|size|region|hint|symbol\n' + '\n'.join(rows) + '\n')
    print(f'menu: {count["game"][0]} functions that count, {count["game"][1]} bytes; '
          f'{count["library"][0]} library functions, {count["library"][1]} bytes, {len(borland)} of them named')
    print(f'{len(missing)} functions of the test program are not in Menu.exe (it leaves out what it does not use): '
          f'{", ".join(missing[:8])}...')


if __name__ == '__main__':
    main()
