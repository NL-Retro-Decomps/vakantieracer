"""A Delphi program's code section with its relocations, and the functions a .map file lists."""
import re

import pefile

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
        self.entry = base + pe.OPTIONAL_HEADER.AddressOfEntryPoint
        # Every absolute address in the program: Delphi keeps the relocations.
        self.relocs = sorted(base + e.rva for block in pe.DIRECTORY_ENTRY_BASERELOC for e in block.entries if e.type == 3)
        self.pointers = {a: pe.get_dword_at_rva(a - base) for a in self.relocs}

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
