#!/usr/bin/env python3
"""Inflate the raw-deflate streams in a Wise installer (the CD's setup.exe).

  wiseinflate.py <setup.exe> <out_dir>

Wise appends its files as raw deflate streams; this walks the file from the
end of the PE headers, inflating a stream where one starts and skipping a
byte where none does.  The install script is the stream holding the
`%TOURDIR%\\...` / `%INST%\\data\\...` path pairs (003_*.bin on the
Vakantie Racer disc); run `strings` on it.  Stream names are
<index>_<file offset>.bin.
"""
import os
import struct
import sys
import zlib


def main(path, out):
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    n = struct.unpack_from('<H', d, pe + 6)[0]
    so = pe + 24 + struct.unpack_from('<H', d, pe + 20)[0]
    o = max(sum(struct.unpack_from('<II', d, so + 40 * k + 16)) for k in range(n))
    found = 0
    while o < len(d) - 8:
        z = zlib.decompressobj(-15)
        try:
            data = z.decompress(d[o:])
            if z.eof and data:
                open(os.path.join(out, f'{found:03d}_{o:07x}.bin'), 'wb').write(data)
                found += 1
                o = len(d) - len(z.unused_data)
                continue
        except zlib.error:
            pass
        o += 1
    print(f'{found} streams')


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
