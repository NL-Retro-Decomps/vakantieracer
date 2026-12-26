#!/usr/bin/env python3
"""Inventories of the extracted CD and of the source paths in the binaries.

  inventory.py files <cd dir>          TSV: path, size, mtime, md5 (sorted)
  inventory.py srcpaths <exe>...       unique embedded source paths (*.cpp, *.h)
"""
import hashlib
import os
import re
import sys
import time


def files(root):
    print('path\tsize\tmtime\tmd5')
    for dirpath, _, names in os.walk(root):
        for n in names:
            p = os.path.join(dirpath, n)
            st = os.stat(p)
            md5 = hashlib.md5(open(p, 'rb').read()).hexdigest()
            rel = os.path.relpath(p, root)
            mtime = time.strftime('%Y-%m-%d %H:%M', time.gmtime(st.st_mtime))
            yield f'{rel}\t{st.st_size}\t{mtime}\t{md5}'


def srcpaths(paths):
    pat = re.compile(rb'[A-Za-z]:\\[\x20-\x7e]+?\.(?:cpp|CPP|c|h|hpp)\b|\.\\[\x20-\x7e]+?\.h\b')
    found = set()
    for p in paths:
        found.update(m.group().decode('latin1') for m in pat.finditer(open(p, 'rb').read()))
    return sorted(found, key=str.lower)


if __name__ == '__main__':
    if len(sys.argv) < 3 or sys.argv[1] not in ('files', 'srcpaths'):
        sys.exit(__doc__)
    if sys.argv[1] == 'files':
        print('\n'.join(sorted(files(sys.argv[2]))))
    else:
        print('\n'.join(srcpaths(sys.argv[2:])))
