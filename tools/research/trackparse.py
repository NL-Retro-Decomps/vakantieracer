#!/usr/bin/env python3
"""Parse the per-stage track files with A2 Racer II's layouts and report
whether each one is consumed byte-exactly, plus A2's cross-checks (.pmp's
rail and waypoint indices partition .cmp and .dmp).

  trackparse.py <data dir> [stage...]

Layouts (A2 docs/reference/file-formats.md), with the Vakantie Racer
change found in session 3: .rmp starts with ff ff ff ff and a total plane
count before the chunk count.
"""
import os
import struct
import sys


class R:
    def __init__(self, path):
        self.d = open(path, 'rb').read()
        self.o = 0

    def u32(self):
        v = struct.unpack_from('<I', self.d, self.o)[0]
        self.o += 4
        return v

    def i32(self):
        v = struct.unpack_from('<i', self.d, self.o)[0]
        self.o += 4
        return v

    def f(self, n=1):
        v = struct.unpack_from('<%df' % n, self.d, self.o)
        self.o += 4 * n
        return v

    def skip(self, n):
        self.o += n

    def left(self):
        return len(self.d) - self.o


def rmp(path):
    r = R(path)
    marker = r.u32()
    hint = r.u32()
    n = r.u32()
    totals = [0, 0, 0, 0]
    maxes = [0, 0, 0, 0]
    for _ in range(n):
        for k in range(4):
            c = r.u32()
            if c > 64:
                raise ValueError(f'list {k} count {c} at {r.o - 4:#x}')
            totals[k] += c
            maxes[k] = max(maxes[k], c)
            r.skip(120 * c)
    return dict(marker=f'{marker:#x}', plane_hint=hint, chunks=n, planes=totals,
                max_per_chunk=maxes, total=sum(totals), left=r.left())


def pmp(path):
    r = R(path)
    n = r.u32()
    rails, wps, trig = [], [], set()
    for _ in range(n):
        r.f(3)
        t0, t1 = r.u32(), r.u32()
        trig.update((t0, t1))
        k = r.u32()
        rails += [r.u32() for _ in range(k)]
        for _side in range(2):
            k = r.u32()
            if k > 64:
                raise ValueError(f'waypoint count {k} at {r.o - 4:#x}')
            wps += [r.u32() for _ in range(k)]
    return dict(chunks=n, rails=rails, wps=wps, triggers=sorted(trig), left=r.left())


def counted(path, rec):
    r = R(path)
    n = r.u32()
    return dict(count=n, left=r.left() - n * rec)


def main(data, stages):
    for e in stages:
        p = lambda ext: os.path.join(data, f'etappe{e}.{ext}')
        print(f'== etappe{e}')
        try:
            m = rmp(p('rmp'))
            print(f"  .rmp marker {m['marker']}, chunks {m['chunks']}, planes road/land/l2/l3 {m['planes']} = {m['total']} "
                  f"(hint {m['plane_hint']}), max per chunk {m['max_per_chunk']}, bytes left {m['left']}")
        except Exception as ex:
            print('  .rmp FAILED:', ex)
            m = None
        try:
            c = pmp(p('pmp'))
            print(f"  .pmp chunks {c['chunks']}, bytes left {c['left']}, trigger values {c['triggers']}")
        except Exception as ex:
            print('  .pmp FAILED:', ex)
            c = None
        cm = counted(p('cmp'), 24)
        dm = counted(p('dmp'), 36)
        om = counted(p('omp'), 68)
        print(f"  .cmp {cm['count']} x 24 B, bytes left {cm['left']}")
        print(f"  .dmp {dm['count']} x 36 B, bytes left {dm['left']}")
        print(f"  .omp {om['count']} x 68 B, bytes left {om['left']} ({om['left'] / 68:+.2f} records)")
        if c:
            ok_r = sorted(c['rails']) == list(range(cm['count']))
            ok_w = sorted(c['wps']) == list(range(dm['count']))
            print(f"  .pmp rails partition .cmp: {ok_r} ({len(c['rails'])}/{cm['count']}); "
                  f"waypoints partition .dmp: {ok_w} ({len(c['wps'])}/{dm['count']})")
            if m:
                print(f"  .rmp chunks == .pmp chunks: {m['chunks'] == c['chunks']}")


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2:] or range(6))
