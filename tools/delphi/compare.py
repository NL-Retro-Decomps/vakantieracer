# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The vakantieracer contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Compile the units in src/menu and compare their functions with Menu.exe.

Usage: .venv/bin/python -I tools/delphi/compare.py [ADDRESS]
    without an address: the score of every function; also writes build/menu.json for tools/progress.py
    with one, such as 0x47ae10: where that function differs

A function has its address in the line above its implementation: // FUNCTION: MENU 0x0047ae10
With STUB: instead of FUNCTION: it is declared but not written yet, and is not compared.
Another line there, // KEEP: statement, gives a statement that uses it, for a routine that is overloaded
or not visible outside its unit. Lines that start with // are not compiled and do not count as lines.
A unit that Davilex did not have in D:\\aVak\\source starts with its folder: // FOLDER: d:\\entertainmentlib
or // FOLDER: d:\\avak\\components
Instructions have to be equal. What an address in them stands for is compared too:
  a call or a jump to a routine    the routine: one of ours by its annotation, one of Borland's by its name,
                                   and by its code when more routines have that name
  a string constant                its text
  a class or a type                its name
  another constant                 all of its bytes, and what the addresses in it stand for
  a variable without a value       that it is the same one everywhere in src/menu
"""
import difflib
import itertools
import json
import re
import subprocess
import sys
import zlib
from bisect import bisect_right
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
from image import Image, read_data_symbols, read_map  # noqa: E402
from inventory import pattern  # noqa: E402
from routine import MD, walk  # noqa: E402

SOURCE = ROOT / 'src' / 'menu'
BUILD = ROOT / 'build' / 'menu'
COPY = BUILD / 'source'  # tools/delphi/dcc.sh shows it to the compiler as D:\aVak\source
LIBRARY = BUILD / 'entertainmentlib'  # and this one as D:\entertainmentlib
COMPONENTS = BUILD / 'components'  # and this one as D:\avak\components
FOLDERS = {r'D:\aVak\source': COPY, r'd:\entertainmentlib': LIBRARY, r'd:\avak\components': COMPONENTS}
# Davilex's settings: no optimizer, stack frames, and checks of ranges, overflow and assertions.
OPTIONS = ['-$O-', '-$W+', '-$R+', '-$Q+', '-$C+']
HEADER = re.compile(r'\s*(?:class\s+)?(?:function|procedure|constructor|destructor)\s+([\w.]+)|\s*(?:initialization|finalization)\s*$', re.I)


def read_sources():
    """{address: (unit, name, statement or None, not written yet)} from the annotations, and a copy of the units to compile.

    The copy leaves out every line that starts with //. Those are ours, and an assertion stores its line."""
    out = {}
    for folder in FOLDERS.values():
        folder.mkdir(parents=True, exist_ok=True)
        for old in folder.glob('*'):
            old.unlink()
    for path in sorted(SOURCE.glob('*.pas')):
        lines = path.read_text(encoding='latin-1').splitlines()
        code = [line for line in lines if not line.lstrip().startswith('//')]
        folder = re.match(r'// FOLDER: (\S+)\s*$', lines[0]) if lines else None
        folder = folder[1] if folder else r'D:\aVak\source'
        if folder not in FOLDERS:
            sys.exit(f'{path.name}:1: the folder has to be one of {", ".join(FOLDERS)}')
        (FOLDERS[folder] / path.name).write_bytes('\r\n'.join(code).encode('latin-1') + b'\r\n')
        address = keep = None
        for i, line in enumerate(lines):
            if m := re.match(r'\s*// (FUNCTION|STUB): MENU (0x[0-9a-f]{8})\s*$', line):
                address, stub = int(m[2], 16), m[1] == 'STUB'
                if address in out:
                    sys.exit(f'{path.name}:{i + 1}: {m[2]} is annotated twice')
            elif m := re.match(r'\s*// KEEP: (.+)', line):
                keep = m[1].strip()
            elif address and not line.lstrip().startswith('//'):
                name = HEADER.match(line)
                if not name:
                    sys.exit(f'{path.name}:{i + 1}: no routine below the annotation')
                # In a .map, the initialization of a unit has the name of the unit.
                name = {'initialization': path.stem, 'finalization': 'Finalization'}.get(name[0].strip().lower(), name[1])
                out[address] = path.stem, name, keep, stub
                address = keep = None
    return out


def declared_classes():
    """(unit, class) of every class in the interface of a unit."""
    return [(path.stem, name) for path in sorted(SOURCE.glob('*.pas'))
            if '// FUNCTION:' in path.read_text(encoding='latin-1')
            for name in re.findall(r'^ +(\w+) = class(?:\(.*)?\s*$',
                                   re.split(r'(?mi)^implementation', path.read_text(encoding='latin-1'))[0], re.M)]


def compile_units(wanted):
    """Build a program that uses every routine and every class: Delphi leaves out what nothing uses."""
    units = sorted({u for u, _, _, _ in wanted.values()})
    text = ['program menu;', f'uses {", ".join(units)};', 'var P: Pointer;', 'begin',
            *(f'  {keep}' if keep else f'  P := @{u}.{n};' for u, n, keep, _ in wanted.values()
              if n not in (u, 'Finalization')),
            *(f'  P := Pointer({u}.{c});' for u, c in declared_classes()), 'end.']
    (BUILD / 'menu.dpr').write_bytes('\r\n'.join(text).encode() + b'\r\n')
    for old in ('menu.exe', 'menu.map'):
        (BUILD / old).unlink(missing_ok=True)
    r = subprocess.run([ROOT / 'tools' / 'delphi' / 'dcc.sh', BUILD / 'menu.dpr', BUILD, *OPTIONS,
                        '-U' + ';'.join(FOLDERS)], capture_output=True, text=True)
    if r.returncode or not (BUILD / 'menu.exe').exists():
        sys.exit(f'src/menu does not compile:\n{r.stdout[-3000:]}{r.stderr[-1000:]}')


class Side:
    """One of the two programs, with a name for every address that has one."""

    def __init__(self, image, names):
        # The code refers to a class by the pointer 76 bytes before its virtual methods.
        self.image, self.names = image, {t - 76: f'class {name}' for t, name in image.classes().items()} | names

    def lines(self, start, limit):
        """The code of a routine as text, and the variables and the typed constants in it."""
        routine = walk(self.image, start, limit)
        if routine is None:
            sys.exit(f'{start:#x}: cannot follow the code')
        end, instructions, tables, _ = routine
        out, variables, data = [], [], []
        for ins in instructions:
            ops = ins.op_str
            if (ins.mnemonic == 'call' or ins.mnemonic[0] == 'j') and re.fullmatch(r'0x[0-9a-f]+', ops):
                t = int(ops, 16)
                ops = f'+{t - start:#x}' if start <= t < end else self.name(t)
            for at, t in self.addresses(ins.address, ins.address + ins.size):
                ops = ops.replace(f'{t:#x}', f'<{self.describe(t, start, end, variables, data)}>')
            out.append(f'{ins.mnemonic} {ops}'.strip())
        for begin, stop in tables:
            pointers = dict(self.addresses(begin, stop))
            at = begin
            while at < stop:
                if at in pointers:
                    out.append(f'table <{self.describe(pointers[at], start, end, variables, data)}>')
                    at += 4
                else:
                    out.append(f'table {self.image.bytes(at, 1).hex()}')
                    at += 1
        return out, variables, data

    def name(self, t):
        if stub := self.image.import_stub(t):
            return f'Windows {stub}'
        return self.names.get(t, f'unknown {t:#x}')

    def addresses(self, start, end):
        relocs = self.image.relocs
        return [(a, self.image.pointers[a])
                for a in relocs[bisect_right(relocs, start - 1):bisect_right(relocs, end - 1)]]

    def describe(self, t, start, end, variables, constants):
        if start <= t < end:
            return f'+{t - start:#x}'
        if t in self.names:
            return self.names[t]
        behind = self.image.pointers.get(t, 0)
        if behind >= self.image.start + len(self.image.code):  # how Delphi reaches a variable of another unit
            return 'pointer to ' + self.describe(behind, start, end, variables, constants)
        data = self.image.any_bytes(t, 64)
        if data is None:
            variables.append(t)
            return 'variable'
        if behind == t + 4:  # the description of a type: a pointer to what follows, the kind, and the name
            return f'type {data[6:6 + data[5]].decode("latin-1")}'
        if self.image.any_bytes(t - 8, 4) == b'\xff\xff\xff\xff':  # a string constant: -1, length, text
            n = int.from_bytes(self.image.any_bytes(t - 4, 4), 'little')
            return repr(self.image.any_bytes(t, n))
        constants.append(t)
        return 'constant'


def tell_apart(left, right, sizes, our_sizes):
    """Some of Borland's routines share a name, such as both TObjectList.Create. Add their code to it, without addresses."""
    shared = {n for side in (left, right) for n, k in Counter(side.names.values()).items() if k > 1}
    for side, size in ((left, sizes), (right, our_sizes)):
        for a, n in side.names.items():
            if n in shared and a in size:
                side.names[a] = f'{n} {zlib.crc32(pattern(MD, side.image, a, a + size[a])[0]):08x}'


def same_constant(left, there, right, here, symbols):
    """Does the constant that `here` lies in have the same contents in the original?

    `here` can lie halfway, such as a field of the first record of a table. For an address in it,
    what it stands for is compared, and the text there when that has no name, as of a PChar.
    Numbers, sets and short strings lie behind the code of their routine: then all up to the next routine is compared."""
    original, ours = left.image, right.image
    start, end = next(((a, b) for a, b in symbols if a <= here < b), (0, 0))
    if not end:
        return False
    if ours.start <= here < ours.end:
        start = here
    a, b = original.any_bytes(there - (here - start), end - start), ours.any_bytes(start, end - start)
    if a is None or len(a) != len(b):
        return False
    skip = set()
    for at, t in right.addresses(start, end):
        other = original.pointers.get(there - here + at)
        if other is None:
            return False
        skip.update(range(at - start, at - start + 4))
        names = [side.describe(x, 0, 0, [], []) for side, x in ((left, other), (right, t))]
        if names[0] != names[1] or names[0] == 'constant' and len(
                {image.any_bytes(x, 256).split(b'\0')[0] for image, x in ((original, other), (ours, t))}) > 1:
            return False
    return all(x == y for k, (x, y) in enumerate(zip(a, b)) if k not in skip)


def compare_classes(left, right):
    """What differs between our classes and the originals: size, parent, strings, virtual methods."""
    known, ours = left.image.classes(), right.image.classes()
    theirs, built = ({name: vmt for vmt, name in c.items()} for c in (known, ours))
    wrong = []
    for _, name in declared_classes():
        if name not in theirs or name not in built:
            wrong.append(f'{name}: not in ' + ('Menu.exe' if name not in theirs else 'the program that was built'))
            continue
        a = left.image.class_layout(theirs[name], known)
        b = right.image.class_layout(built[name], ours)
        if a[0] != b[0]:
            wrong.append(f'{name}: an object is {a[0]:#x} bytes, ours {b[0]:#x}')
        if a[1] != b[1]:
            wrong.append(f'{name}: the parent is {a[1]}, ours {b[1]}')
        if a[3] != b[3]:
            wrong.append(f'{name}: the strings and interfaces are at {a[3]}, ours at {b[3]}')
        x, y = [left.name(t) for t in a[2]], [right.name(t) for t in b[2]]
        if x != y:
            wrong.append(f'{name}: other virtual methods: ' + ', '.join(
                f'{4 * i - 32} {p} / {q}' for i, (p, q) in enumerate(itertools.zip_longest(x, y)) if p != q))
    return wrong


def main():
    wanted = read_sources()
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
    # Overloaded routines share a name: both sides have them in the order of the source.
    counts, keys = {}, {}
    for addr, (unit, name, _, _) in sorted(wanted.items()):
        key = f'{unit}.{name}'.lower()
        counts[key] = counts.get(key, 0) + 1
        keys[addr] = f'{key}#{counts[key]}'
    names |= keys
    built, counts = {}, {}
    for start, end, unit, name in read_map(BUILD / 'menu.map', ours):
        key = f'{unit}.{name}'.lower()
        counts[key] = counts.get(key, 0) + 1
        built[f'{key}#{counts[key]}'] = start, end
    symbols = [*read_data_symbols(BUILD / 'menu.map', ours), *built.values()]
    left = Side(original, names)
    right = Side(ours, {start: name if name in keys.values() else name.split('#')[0] for name, (start, _) in built.items()})
    tell_apart(left, right, listed, {start: end - start for start, end in built.values()})

    show = int(sys.argv[1], 16) if len(sys.argv) > 1 else None
    if show is not None and show not in wanted:
        sys.exit(f'{show:#x} is not annotated in src/menu')
    report, pairs, pairs_back = [], {}, {}
    for addr, (unit, name, _, stub) in sorted(wanted.items()):
        if stub or show not in (None, addr):
            continue
        if addr not in listed:
            sys.exit(f'{addr:#x} is not a function in data/menu.csv')
        key = keys[addr]
        if key not in built:
            sys.exit(f'{unit}.{name} is not in the program that was built')
        a, variables, data = left.lines(addr, addr + listed[addr])
        b, our_variables, our_data = right.lines(*built[key])
        wrong = [f'the constant at {x:#x} has other contents' for x, y in zip(data, our_data)
                 if a == b and not same_constant(left, x, right, y, symbols)]
        if a == b:
            for x, y in zip(variables, our_variables):
                if pairs.setdefault(x, y) != y or pairs_back.setdefault(y, x) != x:
                    wrong.append(f'the variable at {x:#x} is not the one it is elsewhere')
        ratio = 1.0 if a == b and not wrong else min(difflib.SequenceMatcher(None, a, b, autojunk=False).ratio(), 0.9999)
        report.append({'address': f'{addr:#x}', 'name': f'{unit}.{name}', 'matching': ratio, 'type': 1})
        print(f'{addr:#x} {unit}.{name}: {100 * ratio:.2f}%' + ''.join(f'\n    note: {n}' for n in sorted(set(wrong))))
        if show is not None and a != b:
            print('\n'.join(difflib.unified_diff(a, b, 'original', 'ours', lineterm='', n=3)))
    if show is None:
        (ROOT / 'build' / 'menu.json').write_text(json.dumps({'data': report}, indent=1))
        wrong = compare_classes(left, right)
        print('\n'.join(f'class {w}' for w in wrong) or f'{len(declared_classes())} classes are the same')
        if wrong:
            sys.exit(1)


if __name__ == '__main__':
    main()
