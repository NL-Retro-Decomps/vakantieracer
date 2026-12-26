"""Write data/menu.csv: every function of Menu.exe, and which ones are Borland's.

Usage: .venv/bin/python -I tools/delphi/inventory.py

Compiles borland.dpr, which uses every Borland unit that Menu.exe lists, and looks for each function
of the result in Menu.exe: equal bytes, apart from addresses. Delphi links a unit as one block, so
what lies between two functions of the same unit is that unit's too.
Columns: address|size|region|hint|symbol
  region   "game", or "library" for Borland's units, which do not count
  hint     the unit, for Borland's code; "import" for the jump to a Windows function
"game" still includes third-party units (docs/PLAN.md). A function is found when something calls it
or points to it, so the list can still change a little.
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

MIN_BYTES = 12  # fewer bytes that are not addresses say too little


def disassemble(md, image, start, end):
    return md.disasm(image.bytes(start, end - start), start)


def pattern(md, image, start, end):
    """(regular expression, how many bytes it fixes) for a function, with every address left open."""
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
    return b''.join(b'.' if k in free else re.escape(code[k:k + 1]) for k in range(size)), fixed, size


def find_borland(md, menu):
    """{address: (size, unit, name)} of Borland's functions in Menu.exe."""
    out = ROOT / 'build' / 'borland'
    r = subprocess.run([ROOT / 'tools' / 'delphi' / 'dcc.sh', ROOT / 'tools' / 'delphi' / 'borland.dpr', out],
                       capture_output=True, text=True)
    if r.returncode:
        sys.exit(f'borland.dpr does not compile:\n{r.stdout[-2000:]}{r.stderr[-2000:]}')
    probe = Image(str(out / 'borland.exe'))
    placed, missing = {}, []
    for start, end, unit, name in read_map(out / 'borland.map', probe):
        expr, fixed, size = pattern(md, probe, start, end)
        if unit == 'borland' or fixed < MIN_BYTES:
            continue
        hits = [m.start() + menu.start for m in re.finditer(b'(?=' + expr + b')', menu.code, re.S)]
        if len(hits) == 1:
            placed[hits[0]] = (size, unit, name)
        elif not hits:
            missing.append(f'{unit}.{name}')
    return placed, missing


def unit_blocks(borland):
    """[(start, end, unit)]: where each unit lies in Menu.exe.

    A short function can equal one of another unit, so a unit's block is not simply everything
    between its first and last hit. It is the stretch with the most bytes of its own functions,
    where bytes of other units, and half of the bytes that are nobody's, count against it."""
    hits = sorted((a, size, unit) for a, (size, unit, _) in borland.items())
    out = []
    for unit in {u for _, _, u in hits}:
        best, score, lo, last = (0, 0, 0), 0, None, None
        for a, size, u in hits:
            if lo is not None:
                score -= max(0, a - last) / 2
            if u != unit:
                score -= size
            elif score <= 0:
                lo, score = a, size
            else:
                score += size
            if u == unit and score > best[0]:
                best = (score, lo, a + size)
            last = a + size
        out.append((best[1], best[2], unit))
    return sorted(out)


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
    borland, missing = find_borland(md, menu)
    ordered = unit_blocks(borland)
    for (_, h1, u1), (l2, _, u2) in zip(ordered, ordered[1:]):
        if l2 < h1:
            print(f'warning: the blocks of {u1} and {u2} overlap')
    inside = {u: (lo, hi) for lo, hi, u in ordered}
    borland = {a: f for a, f in borland.items() if inside[f[1]][0] <= a < inside[f[1]][1]}

    starts = sorted(set(find_functions(md, menu)) | set(borland))
    rows, count = [], {'game': [0, 0], 'library': [0, 0]}
    for a, limit in zip(starts, [*starts[1:], menu.end]):
        unit = next((u for lo, hi, u in ordered if lo <= a < hi), '')
        size = borland[a][0] if a in borland else extent(md, menu, a, limit) - a
        code = list(disassemble(md, menu, a, a + size))
        if a not in borland and (not code or code[-1].mnemonic not in ('ret', 'jmp')
                                 or sum(i.size for i in code) != size):
            continue  # data that something points to
        if not unit and size == 6 and code[0].mnemonic == 'jmp' and '[' in code[0].op_str:
            unit = 'import'  # the stub for a Windows function
        region = 'library' if unit else 'game'
        rows.append(f'{a:08x}|{size}|{region}|{unit}|{borland[a][2] if a in borland else ""}')
        count[region][0] += 1
        count[region][1] += size
    (ROOT / 'data' / 'menu.csv').write_text(
        '# Generated by tools/delphi/inventory.py. Do not edit by hand.\n'
        'address|size|region|hint|symbol\n' + '\n'.join(rows) + '\n')
    print(f'menu: {count["game"][0]} other functions, {count["game"][1]} bytes; '
          f'{count["library"][0]} functions in Borland units, {count["library"][1]} bytes, {len(borland)} of them named')
    print(f'{len(missing)} functions of the test program are not in Menu.exe (it leaves out what it does not use): '
          f'{", ".join(missing[:8])}...')


if __name__ == '__main__':
    main()
