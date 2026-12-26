"""Write data/menu.csv: every function of Menu.exe, its unit, and which ones count.

Usage: .venv/bin/python -I tools/delphi/inventory.py

The program has a table with the borders of its units. Borland's functions are named by compiling
borland.dpr, which uses every Borland unit that Menu.exe lists: equal bytes, apart from addresses.
Columns: address|size|region|hint|symbol
  region   "game", or "library" for code that does not count: Borland's and third-party units, and the
           empty initialization and finalization that Delphi adds to every unit
  hint     the unit; "unit_<address>" when its name is not known; "import" for the jump to a Windows
           function
A function is found when something calls it or points to it.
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

# Units by others whose source can be had: both are DelphiX by Hiroyuki Hori (docs/COMPILER.md).
THIRD_PARTY = {'DIB', 'unit_00465114'}
MIN_BYTES = 12  # fewer bytes that are not addresses say too little


def disassemble(md, image, start, end):
    return md.disasm(image.bytes(start, end - start), start)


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
    for ins in disassemble(md, image, start, start + size):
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
        functions.append((unit, name, expr, size))
        if fixed < MIN_BYTES:
            continue
        hits = [menu.start + at for at in search(expr, literal, menu.code)]
        if len(hits) == 1:
            placed[hits[0]] = (size, unit, name)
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
        out.append((start, end, named.pop() if named else max(votes, key=votes.get) if votes else f'unit_{start:08x}'))
    return out


def find_short(borland, inside, functions, menu):
    """Borland's functions that are too short to recognise anywhere.

    A unit keeps the order of its source, so a short function has to lie between the neighbours that
    were found. It counts when exactly one place there fits, behind a border between functions."""
    placed = {(unit, name): a for a, (_, unit, name) in borland.items()}
    found = {}
    for i, (unit, name, expr, size) in enumerate(functions):
        if (unit, name) in placed or unit not in inside or not size:
            continue
        low, high = inside[unit]
        before = [placed[f[:2]] + f[3] for f in functions[:i] if f[0] == unit and f[:2] in placed]
        after = [placed[f[:2]] for f in functions[i + 1:] if f[0] == unit and f[:2] in placed]
        low, high = max([low, *before]), min([high, *after])
        hits = [low + m.start() for m in re.finditer(b'(?=' + expr + b')', menu.bytes(low, max(0, high - low)), re.S)
                if (low + m.start()) % 4 == 0]
        if len(hits) == 1:
            found[hits[0]] = size, unit, name
            placed[unit, name] = hits[0]
    return found


def is_empty(menu, a):
    """Is this the initialization or finalization that Delphi makes for a unit that has none itself?"""
    code = menu.bytes(a, 48)
    return bool(re.match(rb'\x83\x2d....\x01\xc3', code, re.S) or re.match(
        rb'\x55\x8b\xec\x33\xc0\x55\x68....\x64\xff\x30\x64\x89\x20\xff\x05....\x33\xc0\x5a\x59\x59\x64\x89\x10\x68....\xc3',
        code, re.S))


def find_functions(md, menu):
    """Addresses that code calls or that a relocated address points to, where a function can start."""
    called = {menu.entry}
    for m in re.finditer(rb'\xe8(....)', menu.code, re.S):
        at = menu.start + m.start()
        target = at + 5 + int.from_bytes(m[1], 'little', signed=True)
        if menu.start <= target < menu.end and target % 4 == 0:
            called.add(target)
    # Between procedures lie string constants (behind -1 and their length) and type information
    # (behind a pointer): what only a pointer leads to is code only when it is neither of those.
    pointed = {t for t in menu.pointers.values() if menu.start <= t < menu.end and t % 4 == 0
               and menu.bytes(t - 8, 4) != b'\xff\xff\xff\xff' and t - 4 not in menu.pointers}

    def plausible(a):
        before = menu.bytes(a - 8, 8) if a - 8 >= menu.start else b'\xc3'
        for p in PADDING:
            if before.endswith(p):
                before = before[:-len(p)]
                break
        # behind a ret, a jump or the text of a string constant's zero
        return before[-1:] == b'\xc3' or before[-3:-2] == b'\xc2' or before[-5:-4] == b'\xe9' or before[-1:] == b'\x00'
    out = {}
    for a in sorted(called | pointed):
        ins = next(disassemble(md, menu, a, min(a + 16, menu.end)), None)
        if ins and plausible(a) and menu.bytes(a, 2) != b'\x00\x00' and a not in menu.pointers:
            out[a] = None
    return out


def extent(md, menu, start, limit):
    """The end of the code that starts at `start`: follow it over branches to its last ret."""
    reach = start
    at = start
    while at < limit:
        for ins in disassemble(md, menu, at, limit):
            at = ins.address + ins.size
            m = ins.mnemonic
            if m[0] == 'j' and re.fullmatch(r'0x[0-9a-f]+', ins.op_str):
                t = int(ins.op_str, 16)
                if start <= t < limit:
                    reach = max(reach, t)
            if m == 'ret' and at > reach:
                return at
            if m == 'jmp' and at > reach:
                return at
        else:
            return at if at > start else limit
    return min(at, limit)


def main():
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    menu = Image(str(ROOT / 'orig' / 'Menu.exe'))
    borland, missing, functions = find_borland(md, menu)
    ordered = name_units(menu, borland)
    inside = {u: (lo, hi) for lo, hi, u in ordered}
    borland = {a: f for a, f in borland.items() if f[1] in inside and inside[f[1]][0] <= a < inside[f[1]][1]}
    borland |= find_short(borland, inside, functions, menu)
    borland_units = {f[0] for f in functions}
    generated = {a for _, _, init, final in menu.units() for a in (init, final) if a and is_empty(menu, a)}

    starts = sorted(set(find_functions(md, menu)) | set(borland))
    rows, count = [], {'game': [0, 0], 'library': [0, 0]}
    for a, limit in zip(starts, [*starts[1:], menu.end]):
        unit = next((u for lo, hi, u in ordered if lo <= a < hi), '')
        size = borland[a][0] if a in borland else extent(md, menu, a, limit) - a
        code = list(disassemble(md, menu, a, a + size))
        if a not in borland and (not code or code[-1].mnemonic not in ('ret', 'jmp')
                                 or sum(i.size for i in code) != size):
            continue  # data that something points to
        if size == 6 and code[0].mnemonic == 'jmp' and '[' in code[0].op_str:
            unit = 'import'  # the stub for a Windows function
        name = borland[a][2] if a in borland else ''
        if a in generated:
            region, name = 'library', name or 'generated'
        elif unit == 'import' or unit in borland_units | THIRD_PARTY:
            region = 'library'
        else:
            region = 'game'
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
