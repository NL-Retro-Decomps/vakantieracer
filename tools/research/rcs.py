#!/usr/bin/env python3
"""rcs.ind / rcs.IMG access (A2's named IND format) and a .d3d census.

  rcs.py list <data dir>                    name, offset, size per entry
  rcs.py extract <data dir> <name> <out>    one entry to a file
  rcs.py d3d <data dir>                     parse every .d3d with A2's layout

.d3d, two versions:
  A2 (v1):  u32 nv, nt; 33-byte vertices (x y z nx ny nz u v + 1 pad byte);
            9-byte triangles (u16 a b c + 3 pad bytes)
  v2:       u32 0xffffffff, nv, nt; 49-byte vertices (the same 8 floats,
            then float r g b a, then 1 pad byte); 9-byte triangles
"""
import os
import struct
import sys
from collections import Counter


def entries(data):
    d = open(os.path.join(data, 'rcs.ind'), 'rb').read()
    n = struct.unpack_from('<H', d)[0]
    out = []
    for i in range(n):
        name = d[2 + 24 * i:22 + 24 * i].split(b'\0')[0].decode('latin1')
        out.append([name, struct.unpack_from('<I', d, 22 + 24 * i)[0]])
    size = os.path.getsize(os.path.join(data, 'rcs.IMG'))
    for i, e in enumerate(out):
        e.append((out[i + 1][1] if i + 1 < n else size) - e[1])
    return out


def blob(data, e):
    with open(os.path.join(data, 'rcs.IMG'), 'rb') as f:
        f.seek(e[1])
        return f.read(e[2])


def d3d_layout(b):
    """(version, nv, nt, vertex offset, vertex size)"""
    if b[:4] == b'\xff\xff\xff\xff':
        nv, nt = struct.unpack_from('<II', b, 4)
        return 2, nv, nt, 12, 49
    nv, nt = struct.unpack_from('<II', b)
    return 1, nv, nt, 8, 33


def d3d_check(b):
    if len(b) < 12:
        return 'short'
    ver, nv, nt, vo, vs = d3d_layout(b)
    need = vo + vs * nv + 9 * nt
    if need != len(b):
        return f'v{ver} size {len(b)} != {need} (nv {nv}, nt {nt})'
    o = vo + vs * nv
    for k in range(nt):
        a, b2, c = struct.unpack_from('<3H', b, o + 9 * k)
        if max(a, b2, c) >= nv:
            return f'index out of range in tri {k}'
    return None


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    cmd, data = sys.argv[1], sys.argv[2]
    es = entries(data)
    if cmd == 'list':
        for i, (n, o, s) in enumerate(es):
            print(f'{i}\t{n}\t{o}\t{s}')
    elif cmd == 'extract':
        e = next(e for e in es if e[0].lower() == sys.argv[3].lower())
        open(sys.argv[4], 'wb').write(blob(data, e))
    elif cmd == 'd3d':
        ok, vers = 0, Counter()
        nv_tot = nt_tot = 0
        fails = []
        for e in es:
            if not e[0].lower().endswith('.d3d'):
                continue
            b = blob(data, e)
            r = d3d_check(b)
            if r is None:
                ok += 1
                ver, nv, nt, _, _ = d3d_layout(b)
                vers[ver] += 1
                nv_tot += nv
                nt_tot += nt
            else:
                fails.append((e[0], r))
        print(f'{ok} parse ({dict(vers)} by version; {nv_tot} vertices, {nt_tot} triangles); {len(fails)} do not')
        for n, r in fails[:30]:
            print('  ', n, r)


if __name__ == '__main__':
    main()
