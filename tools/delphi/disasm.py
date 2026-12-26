"""Show the functions of Menu.exe with the names that are known.

Usage: .venv/bin/python -I tools/delphi/disasm.py ADDRESS|UNIT...
    tools/delphi/disasm.py 0x47ae10      one function
    tools/delphi/disasm.py IniStuff      every function of a unit, and its classes
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
from image import Image  # noqa: E402
from routine import walk  # noqa: E402

# The fixed part of a class: offsets from the start of its table of virtual methods.
CLASS_NAME, CLASS_SIZE, CLASS_PARENT, SELF = -44, -40, -36, -76
FIXED = {-32: 'SafeCallException', -28: 'AfterConstruction', -24: 'BeforeDestruction', -20: 'Dispatch',
         -16: 'DefaultHandler', -12: 'NewInstance', -8: 'FreeInstance', -4: 'Destroy'}


def load_names():
    rows, names = [], {}
    for line in (ROOT / 'data' / 'menu.csv').read_text().splitlines():
        if re.match(r'[0-9a-f]{8}\|', line):
            addr, size, _, unit, symbol = line.split('|')
            rows.append((int(addr, 16), int(size), unit))
            names[int(addr, 16)] = f'{unit}.{symbol or addr}'
    return rows, names


def classes(image):
    """{start of the virtual methods: name} of every class: a pointer at -76 leads to it."""
    out = {}
    for at, target in image.pointers.items():
        if target == at - SELF and (text := image.any_bytes(image.dword(target + CLASS_NAME), 64)):
            out[target] = text[1:1 + text[0]].decode('latin-1')
    return out


def show_class(image, names, known, vmt):
    parent = image.dword(vmt + CLASS_PARENT)
    parent = known.get(image.dword(parent), '?') if parent else 'nothing'
    print(f'\nclass {known[vmt]}({parent})  size {image.dword(vmt + CLASS_SIZE):#x}  table {vmt:#x}')
    for off in sorted(FIXED):
        print(f'  {off:4}  {FIXED[off]:18} {names.get(image.dword(vmt + off), "?")}')
    off = 0
    while vmt + off in image.pointers and image.dword(vmt + off) in names:
        print(f'  {off:4}  {"":18} {names[image.dword(vmt + off)]}')
        off += 4


def show(image, names, known, start, size):
    print(f'\n{names[start]}  {start:#x}, {size} bytes')
    _, instructions, tables, _ = walk(image, start, start + size)
    for ins in instructions:
        note = ''
        for m in re.finditer(r'0x[0-9a-f]{6,}', ins.op_str):
            t = int(m[0], 16)
            data = image.any_bytes(t, 64)
            if t in names:
                note = names[t]
            elif t in known:
                note = 'class ' + known[t]
            elif data and image.any_bytes(t - 8, 4) == b'\xff\xff\xff\xff':
                note = repr(image.any_bytes(t, image.dword(t - 4)).decode('latin-1'))
            elif data and int.from_bytes(data[:4], 'little') in known:
                note = 'class ' + known[int.from_bytes(data[:4], 'little')]
        note = note or image.import_stub(int(ins.op_str, 16)) if re.fullmatch(r'0x4[0-9a-f]{5}', ins.op_str) else note
        print(f'  {ins.address:08x}  {ins.mnemonic:6} {ins.op_str:38} {"; " + note if note else ""}'.rstrip())

    for begin, end in tables:
        print(f'  {begin:08x}  list   ' + ' '.join(f'{image.dword(a):#x}' for a in range(begin, end - 3, 4)))


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    image = Image(str(ROOT / 'orig' / 'Menu.exe'))
    rows, names = load_names()
    known = classes(image)
    for what in sys.argv[1:]:
        if what.lower().startswith('0x'):
            chosen = [r for r in rows if r[0] == int(what, 16)]
        else:
            chosen = [r for r in rows if r[2].lower() == what.lower()]
            for lo, hi, _, _ in image.units():
                if any(lo <= r[0] < hi for r in chosen):
                    for vmt in sorted(v for v in known if lo <= v < hi):
                        show_class(image, names, known, vmt)
        if not chosen:
            sys.exit(f'{what}: no such function or unit in data/menu.csv')
        for addr, size, _ in chosen:
            show(image, names, known, addr, size)


if __name__ == '__main__':
    main()
