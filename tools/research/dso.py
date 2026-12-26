#!/usr/bin/env python3
"""Davi-Script object file (.dso) reader and disassembler.

  dso.py <file.dso>          symbol table and disassembly

Layout from spel.dat's runtime (docs/reference/file-formats.md
"Script: Bonus.dso"): loader 0x4a4300, symbol reader 0x4a17c0, instruction
factory 0x4adf90.  Little-endian.

  header   u32 version (11), u32 compile time (time_t), then three lists
  list     u32 count, count x symbol
  symbol   u8 tag, u16 len, name, type, then a tag-specific body
  type     u8 base (0 double, 1 int, 2 string, 3 object, 4 void), path
  path     u8 n (0xff: none), n x (u8 tag, u16 index), innermost first
  value    u8 base, then double / u32 / u16-len string / u32 / nothing
"""
import struct
import sys

BASE = {0: 'double', 1: 'int', 2: 'string', 3: 'object', 4: 'void'}
TAG = {0x32: 'member', 0x33: 'const', 0x34: 'param', 0x35: 'var', 0x36: 'tag36',
       0x37: 'func', 0x38: 'native_method', 0x39: 'method', 0x3a: 'native_func',
       0x3b: 'class'}
OPS = {0: 'JP/RET', 1: 'CALL', 2: 'PUSHCONST', 3: 'POP', 4: 'PUSHVAR', 5: 'ASSIGN',
       6: 'BINOP', 7: 'UNOP'}
# operator codes, from the runtime's BINOP printer (switch at 0x4afdba); an
# ASSIGN's mode byte uses the same codes (14, unnamed there, is a plain store)
OPER = {0: '<no op>', 1: '+', 2: '*', 3: '-', 4: '/', 5: '>=', 6: '<=', 7: '>', 8: '<',
        9: '==', 10: '<>', 11: 'OR', 12: 'AND', 15: 'MOD', 16: 'DIV', 17: '^'}


class Reader:
    def __init__(self, data):
        self.d = data
        self.o = 0

    def u8(self):
        v = self.d[self.o]
        self.o += 1
        return v

    def u16(self):
        v = struct.unpack_from('<H', self.d, self.o)[0]
        self.o += 2
        return v

    def u32(self):
        v = struct.unpack_from('<I', self.d, self.o)[0]
        self.o += 4
        return v

    def i32(self):
        v = struct.unpack_from('<i', self.d, self.o)[0]
        self.o += 4
        return v

    def f64(self):
        v = struct.unpack_from('<d', self.d, self.o)[0]
        self.o += 8
        return v

    def name(self):
        n = self.u16()
        s = self.d[self.o:self.o + n].decode('latin1')
        self.o += n
        return s

    def path(self):
        n = self.u8()
        if n == 0xff:
            return None
        return [(self.u8(), self.u16()) for _ in range(n)]

    def type(self):
        return (self.u8(), self.path())

    def value(self):
        b = self.u8()
        if b == 0:
            return b, self.f64()
        if b in (1, 3):
            return b, self.i32()
        if b == 2:
            return b, self.name()
        return b, None


class Unit:
    """Symbols indexed as the paths address them: per scope, per tag."""

    def __init__(self, data):
        r = Reader(data)
        self.version = r.u32()
        self.time = r.u32()
        self.lists = [[self.symbol(r) for _ in range(r.u32())] for _ in range(3)]
        self.left = len(data) - r.o

    def symbol(self, r):
        start = r.o
        tag = r.u8()
        s = dict(tag=tag, name=r.name(), type=r.type(), at=start)
        if tag == 0x3b:
            s['members'] = [self.symbol(r) for _ in range(r.u32())]
            s['methods'] = [self.symbol(r) for _ in range(r.u32())]
        elif 0x37 <= tag <= 0x3a:
            s['params'] = [self.symbol(r) for _ in range(r.u32())]
            if tag in (0x37, 0x39):
                s['locals'] = [self.symbol(r) for _ in range(r.u32())]
                s['code'] = [self.insn(r) for _ in range(r.u16())]
        elif tag == 0x33:
            s['value'] = r.value()
        elif not 0x32 <= tag <= 0x36:
            raise ValueError(f'unknown symbol tag {tag:#x} at {start:#x}')
        return s

    def insn(self, r):
        at = r.o
        op = r.u8()
        if op == 0:
            a = (r.u8(), r.u8(), r.u8(), r.i32())
        elif op in (1, 4):
            a = (r.path(),)
        elif op == 2:
            a = (r.value(),)
        elif op == 3:
            a = (r.u8(),)
        elif op == 5:
            a = (r.u8(), r.value(), r.path())
        elif op in (6, 7):
            a = (r.u8(), r.u8())
        else:
            raise ValueError(f'unknown opcode {op} at {at:#x}')
        return at, op, a


def fmt_type(t):
    base, path = t
    s = BASE.get(base, f'?{base}')
    return s + (f' {fmt_path(path)}' if path else '')


def fmt_path(p):
    if p is None:
        return '-'
    return '/'.join(f'{TAG.get(t, hex(t))}[{i}]' for t, i in p)


def fmt_value(v):
    b, x = v
    if b == 2:
        return repr(x)
    if b == 4:
        return 'void'
    return f'{BASE[b]} {x:g}' if b == 0 else f'{BASE[b]} {x}'


def dump(u):
    import datetime
    t = datetime.datetime.fromtimestamp(u.time, datetime.timezone.utc)
    print(f'version {u.version}, compiled {t:%Y-%m-%d %H:%M:%S} UTC, bytes left {u.left}')
    for k, lst in enumerate(u.lists):
        print(f'== list {k}: {len(lst)} symbols')
        for s in lst:
            dump_sym(s, '  ')


def dump_sym(s, ind):
    tag = TAG.get(s['tag'], hex(s['tag']))
    extra = f" = {fmt_value(s['value'])}" if 'value' in s else ''
    print(f"{ind}{tag} {s['name']!r} : {fmt_type(s['type'])}{extra}")
    for key in ('members', 'params', 'locals', 'methods'):
        for i, m in enumerate(s.get(key, [])):
            dump_sym(m, ind + f'  {key[:-1]}[{i}] ')
    for at, op, a in s.get('code', []):
        if op in (1, 4):
            arg = fmt_path(a[0])
        elif op == 2:
            arg = fmt_value(a[0])
        elif op == 5:
            mode = '=' if a[0] == 14 else OPER.get(a[0], f'?{a[0]}') + '='
            arg = f'{fmt_path(a[2])} {mode} {fmt_value(a[1])}'
        elif op == 6:
            arg = f'{OPER.get(a[0], a[0])} ({BASE.get(a[1], a[1])})'
        else:
            arg = ' '.join(str(x) for x in a)
        print(f'{ind}    {at:05x}  {OPS[op]:9} {arg}')


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    dump(Unit(open(sys.argv[1], 'rb').read()))
