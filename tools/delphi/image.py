# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The vakantieracer contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""A Delphi program's code section with its relocations, and the functions a .map file lists."""
import re

import pefile

from routine import walk

# The end of a procedure that Delphi aligns to 4 bytes: padding is `mov eax, eax` or `lea eax, [eax]`.
PADDING = (b'\x8b\xc0', b'\x8d\x40\x00', b'\x90')


class Image:
    def __init__(self, path):
        pe = pefile.PE(path)
        sec = pe.sections[0]
        self.start = pe.OPTIONAL_HEADER.ImageBase + sec.VirtualAddress
        self.code = sec.get_data()[:sec.Misc_VirtualSize]
        self.end = self.start + len(self.code)
        base = pe.OPTIONAL_HEADER.ImageBase
        # Sections with contents: code, typed constants. Plain variables have none.
        self.contents = [(base + s.VirtualAddress, s.get_data()[:s.Misc_VirtualSize])
                         for s in pe.sections if s.SizeOfRawData and s.Name.startswith((b'CODE', b'DATA'))]
        self.entry = base + pe.OPTIONAL_HEADER.AddressOfEntryPoint
        # Where the address of each Windows function is kept
        self.imports = {i.address: i.name.decode() if i.name else f'{d.dll.decode()}#{i.ordinal}'
                        for d in pe.DIRECTORY_ENTRY_IMPORT for i in d.imports}
        # Every absolute address in the program: Delphi keeps the relocations.
        self.relocs = sorted(base + e.rva for block in pe.DIRECTORY_ENTRY_BASERELOC for e in block.entries if e.type == 3)
        self.pointers = {a: pe.get_dword_at_rva(a - base) for a in self.relocs}

    def import_stub(self, addr):
        """The Windows function that the routine at `addr` jumps to, if that is all it does."""
        return self.imports.get(self.pointers.get(addr + 2)) if self.bytes(addr, 2) == b'\xff\x25' else None

    def classes(self):
        """{start of the virtual methods: name} of every class: a pointer 76 bytes before leads there."""
        out = {}
        for at, target in self.pointers.items():
            if target == at + 76 and self.dword(target - 44) >= target and (
                    text := self.any_bytes(self.dword(target - 44), 64)):
                out[target] = text[1:1 + text[0]].decode('latin-1')
        return out

    def class_layout(self, vmt, known):
        """(size of an object, parent, addresses of the virtual methods, fields that Delphi frees) of a class.

        The eight methods of TObject lie before the start, from -32; the class's own follow it."""
        parent = self.dword(vmt - 36)
        methods = [self.dword(vmt + off) for off in range(-32, 0, 4)]
        at = vmt
        # The table ends where the first of the data behind it starts: at least the name of the class.
        end = min(t for off in range(-72, -40, 4) if (t := self.dword(vmt + off)) >= vmt)
        while at < end and at in self.pointers:
            methods.append(self.dword(at))
            at += 4
        # Strings, interfaces and the like: {offset: kind of type}
        fields, table = {}, self.dword(vmt - 64)
        for i in range(self.dword(table + 6) if table else 0):
            kind, offset = self.dword(table + 10 + 8 * i), self.dword(table + 14 + 8 * i)
            fields[offset] = self.bytes(self.dword(kind), 1)[0]
        return self.dword(vmt - 40), known.get(self.dword(parent), '?') if parent else None, methods, fields

    def any_bytes(self, addr, size):
        """Bytes of the code or of a typed constant, or None for a variable without a value."""
        for start, data in self.contents:
            if start <= addr < start + len(data):
                return data[addr - start:addr - start + size]
        return None

    def dword(self, addr):
        return int.from_bytes(self.bytes(addr, 4), 'little')

    def units(self):
        """[(start, end, initialization, finalization)] of every unit, in the order of the code.

        The program starts with `mov eax, table`: how many units there are, and a pointer to a pair of
        addresses for each. Delphi puts those two routines last in a unit, initialization at the end,
        so they give the exact borders. The main program has no initialization."""
        table = next(self.pointers[a] for a in self.relocs if a >= self.entry)
        first = self.dword(table + 4)
        pairs = [(self.dword(first + 8 * i), self.dword(first + 8 * i + 4)) for i in range(self.dword(table))]
        out, at = [], self.start
        for init, final in sorted(p for p in pairs if p[0]):
            end = (walk(self, init, self.end)[0] + 3) // 4 * 4
            out.append((at, end, init, final))
            at = end
        return [*out, (at, self.end, 0, 0)]

    def bytes(self, addr, size):
        return self.code[addr - self.start:addr - self.start + size]


def read_map(path, image):
    """[(address, end, unit, name)] of every code symbol in a detailed map."""
    units, names = [], {}
    for line in open(path, errors='replace'):
        if m := re.match(r'\s+0001:([0-9A-F]{8})\s+([0-9A-F]{8})\s+C=CODE\s.*\sM=(\S+)', line):
            units.append((int(m[1], 16), int(m[2], 16), m[3]))
        elif m := re.match(r'\s+0001:([0-9A-F]{8})\s+(\S+)\s*$', line):
            names.setdefault(int(m[1], 16), m[2])
    out, order = [], sorted(names)
    for off, size, unit in sorted(units):
        inside = [a for a in order if off <= a < off + size]
        for a, nxt in zip(inside, [*inside[1:], off + size]):
            out.append((image.start + a, image.start + nxt, unit, names[a]))
    return out


def read_data_symbols(path, image):
    """[(address, end)] of every typed constant in a detailed map."""
    data = image.contents[1]
    text = open(path, errors='replace').read()
    found = {int(m[1], 16) for m in re.finditer(r'^\s+0002:([0-9A-F]{8})\s+\S+\s*$', text, re.M)}
    # The last one of a unit ends where the unit's part does.
    found |= {int(m[1], 16) + int(m[2], 16) for m in re.finditer(r'^\s+0002:([0-9A-F]{8})\s+([0-9A-F]{8})\s+C=DATA\s', text, re.M)}
    starts = sorted(data[0] + a for a in found if a < len(data[1]))
    return list(zip(starts, [*starts[1:], data[0] + len(data[1])]))
