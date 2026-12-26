#!/usr/bin/env python3
"""Dump the Delphi forms (binary DFM, "TPF0") in a PE's RCDATA as text.

  dfm.py <exe> <out_dir>      one <FORM>.txt per form
  dfm.py <exe>                list the forms

The text follows Delphi's own .dfm text layout.  Binary properties (bitmaps,
pictures, Delphi's DefineProperties data) are shown as their byte count and
first bytes, not dumped.  Needs pefile.
"""
import os
import struct
import sys

import pefile


class Stream:
    def __init__(self, d):
        self.d = d
        self.o = 0

    def u8(self):
        v = self.d[self.o]
        self.o += 1
        return v

    def unpack(self, fmt):
        v = struct.unpack_from('<' + fmt, self.d, self.o)
        self.o += struct.calcsize('<' + fmt)
        return v[0]

    def sstr(self):
        n = self.u8()
        s = self.d[self.o:self.o + n].decode('cp1252')
        self.o += n
        return s

    def take(self, n):
        b = self.d[self.o:self.o + n]
        self.o += n
        return b


def quote(s):
    out, plain = [], None
    for ch in s:
        if 32 <= ord(ch) < 127 and ch != "'":
            if plain is None:
                plain = []
            plain.append(ch)
        else:
            if plain is not None:
                out.append("'" + ''.join(plain) + "'")
                plain = None
            out.append("''''" if ch == "'" else f'#{ord(ch)}')
    if plain is not None:
        out.append("'" + ''.join(plain) + "'")
    return ''.join(out) or "''"


def value(s, ind):
    t = s.u8()
    if t == 0:
        return 'nil?'
    if t == 1:  # list
        items = []
        while s.d[s.o] != 0:
            items.append(value(s, ind + '  '))
        s.o += 1
        return '(' + ' '.join(items) + ')'
    if t == 2:
        return str(s.unpack('b'))
    if t == 3:
        return str(s.unpack('h'))
    if t == 4:
        return str(s.unpack('i'))
    if t == 5:  # 80-bit extended
        b = s.take(10)
        mant = int.from_bytes(b[:8], 'little')
        exp = int.from_bytes(b[8:], 'little')
        sign = -1 if exp & 0x8000 else 1
        exp &= 0x7fff
        v = 0.0 if exp == 0 and mant == 0 else sign * mant * 2.0 ** (exp - 16383 - 63)
        return f'{v:g}'
    if t in (6, 7):
        v = s.sstr()
        return quote(v) if t == 6 else v
    if t == 8:
        return 'False'
    if t == 9:
        return 'True'
    if t == 10:
        n = s.unpack('I')
        b = s.take(n)
        return f'{{binary {n} B: {b[:16].hex()}}}'
    if t == 11:  # set
        items = []
        while True:
            x = s.sstr()
            if not x:
                break
            items.append(x)
        return '[' + ', '.join(items) + ']'
    if t == 12:
        n = s.unpack('I')
        return quote(s.take(n).decode('cp1252'))
    if t == 13:
        return 'nil'
    if t == 14:  # collection
        items = []
        while s.d[s.o] != 0:
            if s.d[s.o] in (2, 3, 4):
                value(s, ind)
            s.u8()  # vaList marker of the item
            props = []
            while s.d[s.o] != 0:
                props.append(prop(s, ind + '    '))
            s.o += 1
            items.append(f'\n{ind}  item\n' + '\n'.join(props) + f'\n{ind}  end')
        s.o += 1
        return '<' + ''.join(items) + '>'
    if t == 15:
        return f"{s.unpack('f'):g}"
    if t == 16:
        return f"{s.unpack('q') / 10000:g}"
    if t == 17:
        return f"{s.unpack('d'):g}"
    if t == 18:
        n = s.unpack('I')
        return quote(s.take(2 * n).decode('utf-16-le'))
    if t == 19:
        return str(s.unpack('q'))
    if t == 20:
        n = s.unpack('I')
        return quote(s.take(n).decode('utf-8'))
    raise ValueError(f'value type {t} at {s.o - 1:#x}')


def prop(s, ind):
    name = s.sstr()
    return f'{ind}{name} = {value(s, ind)}'


def component(s, ind, out):
    flags = ''
    if s.d[s.o] & 0xf0 == 0xf0:
        f = s.u8() & 0x0f
        if f & 2:
            value(s, ind)  # child position
        flags = 'inherited' if f & 1 else ''
        if f & 4:
            flags = 'inline'
    cls = s.sstr()
    name = s.sstr()
    out.append(f"{ind}{flags or 'object'} {name}: {cls}")
    while s.d[s.o] != 0:
        out.append(prop(s, ind + '  '))
    s.o += 1
    while s.d[s.o] != 0:
        component(s, ind + '  ', out)
    s.o += 1
    out.append(f'{ind}end')


def forms(path):
    pe = pefile.PE(path)
    for t in pe.DIRECTORY_ENTRY_RESOURCE.entries:
        if t.id != pefile.RESOURCE_TYPE['RT_RCDATA']:
            continue
        for e in t.directory.entries:
            de = e.directory.entries[0].data.struct
            data = pe.get_data(de.OffsetToData, de.Size)
            if data[:4] == b'TPF0':
                yield str(e.name), data


def main(path, outdir=None):
    for name, data in forms(path):
        s = Stream(data)
        s.o = 4
        out = []
        component(s, '', out)
        left = len(data) - s.o
        if outdir:
            with open(os.path.join(outdir, name + '.txt'), 'w') as f:
                f.write('\n'.join(out) + '\n')
        print(f'{name}: {len(data)} B, {len(out)} lines, {left} bytes left')


if __name__ == '__main__':
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    main(*sys.argv[1:])
