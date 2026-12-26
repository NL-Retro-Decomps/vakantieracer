#!/usr/bin/env python3
"""Headers, sections, timestamps, MD5 and imports of one or more PE files.

Usage: peinfo.py <file>...   (needs pefile)"""
import sys, pefile, hashlib, datetime
for p in sys.argv[1:]:
    try: pe = pefile.PE(p)
    except Exception as e: print(p, "not PE:", e); continue
    d = open(p,'rb').read()
    ts = pe.FILE_HEADER.TimeDateStamp
    print(f"== {p} size={len(d)} md5={hashlib.md5(d).hexdigest()} ts=0x{ts:08X} ({datetime.datetime.fromtimestamp(ts, datetime.timezone.utc):%Y-%m-%d %H:%M:%S}) "
          f"entry=0x{pe.OPTIONAL_HEADER.AddressOfEntryPoint:X} base=0x{pe.OPTIONAL_HEADER.ImageBase:X} subsys={pe.OPTIONAL_HEADER.Subsystem} linker={pe.OPTIONAL_HEADER.MajorLinkerVersion}.{pe.OPTIONAL_HEADER.MinorLinkerVersion}")
    for s in pe.sections:
        print(f"   {s.Name.rstrip(b'\0').decode():8} VA=0x{s.VirtualAddress:X} VS=0x{s.Misc_VirtualSize:X} RS=0x{s.SizeOfRawData:X}")
    if hasattr(pe,'DIRECTORY_ENTRY_IMPORT'):
        for imp in pe.DIRECTORY_ENTRY_IMPORT:
            names=[(i.name.decode() if i.name else f"#{i.ordinal}") for i in imp.imports]
            print("   ", imp.dll.decode(), len(names), ", ".join(names[:60]))
