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

TOBJECT = ('SafeCallException', 'AfterConstruction', 'BeforeDestruction', 'Dispatch', 'DefaultHandler',
           'NewInstance', 'FreeInstance', 'Destroy')


def load_names():
    rows, names = [], {}
    for line in (ROOT / 'data' / 'menu.csv').read_text().splitlines():
        if re.match(r'[0-9a-f]{8}\|', line):
            addr, size, _, unit, symbol = line.split('|')
            rows.append((int(addr, 16), int(size), unit))
            names[int(addr, 16)] = f'{unit}.{symbol or addr}'
    return rows, names


def show_class(image, names, known, vmt):
    size, parent, methods, _ = image.class_layout(vmt, known)
    print(f'\nclass {known[vmt]}({parent})  size {size:#x}  table {vmt:#x}')
    for i, address in enumerate(methods):
        name = names.get(address, hex(address))
        if i >= len(TOBJECT) or not name.startswith('System.'):
            print(f'  {4 * (i - len(TOBJECT)):4}  {TOBJECT[i] if i < len(TOBJECT) else "":18} {name}')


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
    known = image.classes()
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
