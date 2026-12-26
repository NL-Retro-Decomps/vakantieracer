#!/usr/bin/env python3
"""Function map of an MSVC PE (spel.dat): starts, sizes, referenced strings,
source files and candidate names, plus the source file's address ranges.

  annotate.py <exe> <out_dir>

Writes <out_dir>/<exe>_funcs.tsv (addr, size, src, name, strings) and
<out_dir>/<exe>_srcmap.txt (contiguous address ranges per source file).
Needs capstone.

Function starts are call targets plus 16-aligned addresses that follow int3
or nop padding.  A function's source file comes from a path string it
references (assert and log calls pass __FILE__); names come from the debug
strings the engine prints ("Entry x", "x()", "x( )", "(x) ...",
"Function: %s" with a separate name string).  Both are evidence, not proof:
a function can reference another module's path, and a name string can belong
to a caller.  The srcmap marks a range only between functions that agree.
"""
import os
import re
import struct
import sys
from collections import Counter, defaultdict

from capstone import CS_ARCH_X86, CS_MODE_32, Cs
from capstone.x86 import X86_OP_IMM, X86_OP_MEM

IMG = 0x400000


class PE:
    def __init__(self, path):
        self.d = open(path, 'rb').read()
        d = self.d
        pe = struct.unpack_from('<I', d, 0x3c)[0]
        n = struct.unpack_from('<H', d, pe + 6)[0]
        opt = struct.unpack_from('<H', d, pe + 20)[0]
        self.entry = IMG + struct.unpack_from('<I', d, pe + 40)[0]
        self.secs = []
        for k in range(n):
            o = pe + 24 + opt + 40 * k
            name = d[o:o + 8].rstrip(b'\0').decode('latin1')
            vs, va, rs, ro = struct.unpack_from('<IIII', d, o + 8)
            self.secs.append((name, IMG + va, max(vs, rs), ro, rs))

    def sec(self, name):
        return next(s for s in self.secs if s[0] == name)

    def off(self, va):
        for _, v, size, ro, rs in self.secs:
            if v <= va < v + rs:
                return ro + va - v
        return None

    def cstr(self, va):
        o = self.off(va)
        if o is None:
            return None
        e = self.d.find(b'\0', o, o + 400)
        if e < 0 or e - o < 3:
            return None
        s = self.d[o:e]
        if not all(32 <= c < 127 or c in (9, 10, 13) for c in s):
            return None
        if sum(c >= 65 for c in s) < 2:
            return None
        return s.decode('latin1')


SRC = re.compile(r'([A-Za-z]:)?\\[^\s]*\\([^\\\s]+\.(?:cpp|c))$', re.I)
NAME_PATTERNS = [
    re.compile(r'^=*\s*Entry\s+([A-Za-z_]\w*)'),
    re.compile(r"^Calling '([A-Za-z_]\w*)'"),
    re.compile(r'^\(([A-Za-z_]\w*)\)'),
    re.compile(r'^([A-Za-z_]\w*)\s*\(\s*\)\s*$'),
    re.compile(r'^([A-Za-z_]\w*)\s*\(\s*\)\s*\n'),
    re.compile(r'^([A-Za-z_][\w:]*)\(\)\s*-'),
]


def main(path, outdir):
    pe = PE(path)
    _, tva, tsize, tro, trs = pe.sec('.text')
    code = pe.d[tro:tro + trs]
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True

    starts = {pe.entry}
    for i in range(16, len(code), 16):
        if code[i - 1] in (0xcc, 0x90, 0xc3) and code[i] not in (0xcc, 0x90, 0x00):
            starts.add(tva + i)
    # call targets, from a linear sweep (MSVC code with padding sweeps cleanly)
    insns = []
    off = 0
    while off < len(code):
        got = False
        for ins in md.disasm(code[off:off + 0x4000], tva + off):
            insns.append((ins.address, ins))
            if ins.mnemonic == 'call' and ins.operands and ins.operands[0].type == X86_OP_IMM:
                t = ins.operands[0].imm
                if tva <= t < tva + trs:
                    starts.add(t)
            off = ins.address + ins.size - tva
            got = True
        if not got:
            off += 1
    starts = sorted(starts)
    idx = {a: k for k, a in enumerate(starts)}

    import bisect
    refs = defaultdict(set)
    for addr, ins in insns:
        for op in ins.operands:
            v = op.imm if op.type == X86_OP_IMM else (op.mem.disp if op.type == X86_OP_MEM and op.mem.base == 0 else None)
            if v and IMG < v < IMG + 0x400000 and not (tva <= v < tva + trs):
                s = pe.cstr(v)
                if s is not None:
                    k = bisect.bisect_right(starts, addr) - 1
                    refs[starts[k]].add(s)

    rows = []
    for k, a in enumerate(starts):
        size = (starts[k + 1] if k + 1 < len(starts) else tva + trs) - a
        strs = sorted(refs.get(a, ()))
        srcs = Counter()
        names = []
        for s in strs:
            m = SRC.search(s.strip())
            if m:
                srcs[m.group(2)] += 1
            for p in NAME_PATTERNS:
                m = p.search(s)
                if m and m.group(1) not in names:
                    names.append(m.group(1))
        src = ','.join(x for x, _ in srcs.most_common())
        rows.append((a, size, src, ','.join(names), strs))

    base = os.path.basename(path).replace('.', '_')
    with open(os.path.join(outdir, base + '_funcs.tsv'), 'w') as f:
        f.write('# annotate.py: addr\tsize\tsrc\tname candidates\tstrings (truncated)\n')
        for a, size, src, name, strs in rows:
            s = ' | '.join(x.replace('\n', '\\n').replace('\t', ' ')[:60] for x in strs[:6])
            f.write(f'{a:#x}\t{size}\t{src}\t{name}\t{s}\n')

    # contiguous ranges: a run of functions whose only source attribution is
    # one file, with unattributed functions between two of the same file
    # folded in
    single = [(a, size, src) for a, size, src, _, _ in rows]
    ranges = []
    cur = None
    for a, size, src in single:
        s = src if src and ',' not in src else None
        if s is None:
            continue
        if cur and cur[2] == s:
            cur[1] = a + size
        else:
            if cur:
                ranges.append(cur)
            cur = [a, a + size, s]
    if cur:
        ranges.append(cur)
    with open(os.path.join(outdir, base + '_srcmap.txt'), 'w') as f:
        f.write('# annotate.py: address ranges per source file (from path strings; gaps unattributed)\n')
        for lo, hi, s in ranges:
            f.write(f'{lo:#x}-{hi:#x}\t{s}\n')

    named = sum(1 for r in rows if r[3])
    withsrc = sum(1 for r in rows if r[2])
    print(f'{len(rows)} functions, {withsrc} with a source file, {named} with a name candidate, {len(ranges)} ranges')


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
