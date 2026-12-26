"""Compile the units in src/menu and compare their functions with Menu.exe.

Usage: .venv/bin/python -I tools/delphi/compare.py [ADDRESS]
    without an address: the score of every function; also writes build/menu.json for tools/progress.py
    with one, such as 0x47ae10: where that function differs

A function has its address in the line above its implementation: // FUNCTION: MENU 0x0047ae10
Instructions have to be equal. What an address in them stands for is compared too:
  a call or a jump to a routine    the routine: one of ours by its annotation, one of Borland's by its name
  a string constant                its text
  a typed constant                 all of its bytes, but not the addresses in it
  a variable without a value       only that both are variables; a note says so
"""
import difflib
import json
import re
import subprocess
import sys
from bisect import bisect_right
from pathlib import Path

import capstone

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
from image import Image, read_data_symbols, read_map  # noqa: E402

SOURCE = ROOT / 'src' / 'menu'
BUILD = ROOT / 'build' / 'menu'
# Davilex's settings: no optimizer, stack frames, and checks of ranges, overflow and assertions.
OPTIONS = ['-$O-', '-$W+', '-$R+', '-$Q+', '-$C+']
HEADER = re.compile(r'\s*(?:class\s+)?(?:function|procedure|constructor|destructor)\s+([\w.]+)', re.I)


def annotations():
    """{address: (unit, name)} and the routines that the test program has to keep."""
    out = {}
    for path in sorted(SOURCE.glob('*.pas')):
        lines = path.read_text(encoding='latin-1').splitlines()
        for i, line in enumerate(lines):
            if m := re.match(r'\s*// FUNCTION: MENU (0x[0-9a-f]{8})\s*$', line):
                name = HEADER.match(lines[i + 1]) if i + 1 < len(lines) else None
                if not name:
                    sys.exit(f'{path.name}:{i + 1}: no routine below the annotation')
                addr = int(m[1], 16)
                if addr in out:
                    sys.exit(f'{path.name}:{i + 1}: {m[1]} is annotated twice')
                out[addr] = path.stem, name[1]
    return out


def compile_units(wanted):
    """Build a program that takes the address of every routine: Delphi leaves out what nothing uses."""
    BUILD.mkdir(parents=True, exist_ok=True)
    units = sorted({u for u, _ in wanted.values()})
    text = ['program menu;', f'uses {", ".join(units)};', 'var P: Pointer;', 'begin',
            *(f'  P := @{u}.{n};' for u, n in wanted.values()), 'end.']
    (BUILD / 'menu.dpr').write_bytes('\r\n'.join(text).encode() + b'\r\n')
    for old in ('menu.exe', 'menu.map'):
        (BUILD / old).unlink(missing_ok=True)
    r = subprocess.run([ROOT / 'tools' / 'delphi' / 'dcc.sh', BUILD / 'menu.dpr', BUILD, *OPTIONS,
                        '-UD:\\aVak\\source'], capture_output=True, text=True)
    if r.returncode or not (BUILD / 'menu.exe').exists():
        sys.exit(f'src/menu does not compile:\n{r.stdout[-3000:]}{r.stderr[-1000:]}')


class Side:
    """One of the two programs, with a name for every address that has one."""

    def __init__(self, image, names):
        self.image, self.names = image, names
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

    def lines(self, start, size):
        out, notes, data = [], set(), []
        for ins in self.md.disasm(self.image.bytes(start, size), start):
            ops = ins.op_str
            if (ins.mnemonic == 'call' or ins.mnemonic[0] == 'j') and re.fullmatch(r'0x[0-9a-f]+', ops):
                t = int(ops, 16)
                ops = f'+{t - start:#x}' if start <= t < start + size else self.names.get(t, f'unknown {t:#x}')
            i = bisect_right(self.image.relocs, ins.address - 1)
            while i < len(self.image.relocs) and self.image.relocs[i] < ins.address + ins.size:
                t = self.image.pointers[self.image.relocs[i]]
                label = self.describe(t, start, size, notes, data)
                ops = ops.replace(f'{t:#x}', f'<{label}>')
                i += 1
            out.append(f'{ins.mnemonic} {ops}'.strip())
        return out, notes, data

    def describe(self, t, start, size, notes, constants):
        if start <= t < start + size:
            return f'+{t - start:#x}'
        if t in self.names:
            return self.names[t]
        data = self.image.any_bytes(t, 64)
        if data is None:
            notes.add(f'a variable at {t:#x} is not checked')
            return 'variable'
        if self.image.any_bytes(t - 8, 4) == b'\xff\xff\xff\xff':  # a string constant: -1, length, text
            n = int.from_bytes(self.image.any_bytes(t - 4, 4), 'little')
            return repr(self.image.any_bytes(t, n))
        constants.append(t)
        return 'constant'


def same_constant(original, there, ours, here, symbols):
    """Does the typed constant that `here` lies in have the same contents in the original?

    `here` can lie halfway, such as a field of the first record of a table. Addresses in it are left out."""
    start, end = next(((a, b) for a, b in symbols if a <= here < b), (here, here + 1))
    a, b = original.any_bytes(there - (here - start), end - start), ours.any_bytes(start, end - start)
    if a is None or len(a) != len(b):
        return False
    skip = {r + k - start for r in ours.relocs[bisect_right(ours.relocs, start - 1):bisect_right(ours.relocs, end - 1)]
            for k in range(4)}
    return all(x == y for k, (x, y) in enumerate(zip(a, b)) if k not in skip)


def main():
    wanted = annotations()
    if not wanted:
        sys.exit('nothing in src/menu is annotated')
    compile_units(wanted)
    original, ours = Image(str(ROOT / 'orig' / 'Menu.exe')), Image(str(BUILD / 'menu.exe'))
    listed, names = {}, {}
    for line in (ROOT / 'data' / 'menu.csv').read_text().splitlines():
        if re.match(r'[0-9a-f]{8}\|', line):
            addr, size, _, unit, symbol = line.split('|')
            listed[int(addr, 16)] = int(size)
            if symbol:
                names[int(addr, 16)] = f'{unit}.{symbol}'.lower()
    names |= {a: f'{u}.{n}'.lower() for a, (u, n) in wanted.items()}
    built = {f'{unit}.{name}'.lower(): (start, end) for start, end, unit, name in read_map(BUILD / 'menu.map', ours)}
    symbols = read_data_symbols(BUILD / 'menu.map', ours)
    left = Side(original, names)
    right = Side(ours, {start: name for name, (start, _) in built.items()})

    show = int(sys.argv[1], 16) if len(sys.argv) > 1 else None
    if show is not None and show not in wanted:
        sys.exit(f'{show:#x} is not annotated in src/menu')
    report = []
    for addr, (unit, name) in sorted(wanted.items()):
        if show not in (None, addr):
            continue
        if addr not in listed:
            sys.exit(f'{addr:#x} is not a function in data/menu.csv')
        key = f'{unit}.{name}'.lower()
        if key not in built:
            sys.exit(f'{unit}.{name} is not in the program that was built')
        a, notes, data = left.lines(addr, listed[addr])
        b, _, our_data = right.lines(built[key][0], code_size(ours, *built[key]))
        wrong = [f'the constant at {x:#x} has other contents' for x, y in zip(data, our_data)
                 if a == b and not same_constant(original, x, ours, y, symbols)]
        notes |= set(wrong)
        ratio = 1.0 if a == b and not wrong else min(difflib.SequenceMatcher(None, a, b, autojunk=False).ratio(), 0.9999)
        report.append({'address': f'{addr:#x}', 'name': f'{unit}.{name}', 'matching': ratio, 'type': 1})
        print(f'{addr:#x} {unit}.{name}: {100 * ratio:.2f}%' + ''.join(f'\n    note: {n}' for n in sorted(notes)))
        if show is not None and a != b:
            print('\n'.join(difflib.unified_diff(a, b, 'original', 'ours', lineterm='', n=3)))
    if show is None:
        (ROOT / 'build' / 'menu.json').write_text(json.dumps({'data': report}, indent=1))


def code_size(image, start, end):
    """The size of a routine without the constants and the padding behind it."""
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    reach = start
    for ins in md.disasm(image.bytes(start, end - start), start):
        after = ins.address + ins.size
        if ins.mnemonic[0] == 'j' and re.fullmatch(r'0x[0-9a-f]+', ins.op_str):
            t = int(ins.op_str, 16)
            if start <= t < end:
                reach = max(reach, t)
        if ins.mnemonic in ('ret', 'jmp') and after > reach:
            return after - start
    return end - start


if __name__ == '__main__':
    main()
