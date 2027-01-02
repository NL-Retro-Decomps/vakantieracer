# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The vakantieracer contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Combine the function lists in data/ with reccmp's reports into the progress.

Usage: python3 -I tools/progress.py [--update]      (tools/check.sh runs it)
       python3 -I tools/progress.py --record REPORT

Reads data/<program>.csv and build/<program>.json, and writes build/progress.json. Fails when a
function in data/matched.txt no longer matches. --update rewrites that file and the README's status.
--record does only that, from the progress.json of a build that already ran (.github/workflows/record.yml).
Status per function:
  matched    the same code
  effective  the same behaviour: only registers or the order of instructions differ
  partial    written, but it still differs
  todo       not written
Progress is weighted by size in bytes. Microsoft's and Borland's own code does not count.
"""
import json
import re
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PROGRAMS = {'spel': 'spel.dat', 'vracer': 'VRacer.exe', 'menu': 'Menu.exe'}
MATCHED = ROOT / 'data' / 'matched.txt'
REPORTED_FUNCTION = 1  # reccmp's number for a function


def load_functions(name):
    out = {}
    for line in (ROOT / 'data' / f'{name}.csv').read_text().splitlines():
        if re.match(r'[0-9a-f]{8}\|', line):
            addr, size, region, hint = line.split('|')[:4]
            if region == 'game':
                out[int(addr, 16)] = (int(size), hint)
    return out


def load_report(name):
    path = ROOT / 'build' / f'{name}.json'
    if not path.exists():
        sys.exit(f'{path.relative_to(ROOT)} is missing: run tools/check.sh')
    return {int(e['address'], 16): e for e in json.loads(path.read_text())['data']
            if e.get('type') == REPORTED_FUNCTION}


def status_of(entry):
    if entry is None or entry.get('stub'):
        return 'todo'
    if entry.get('effective'):
        return 'effective'
    return 'matched' if entry['matching'] >= 1.0 else 'partial'


def status_percent(part, whole):
    """The percentage with two decimals, rounded down: 100.00% only when everything matches."""
    hundredths = 10000 * part // whole if whole else 0
    return f'{hundredths // 100}.{hundredths % 100:02}%'


def record(matched, total):
    MATCHED.write_text('# Functions that match, written by CI or tools/check.sh --update. Do not edit by hand.\n'
                       + ''.join(f'{x}\n' for x in sorted(matched)))
    readme = ROOT / 'README.md'
    row = (f'| {total["matched_functions"]:,} of {total["functions"]:,} functions, '
           f'{status_percent(total["matched_bytes"], total["bytes"])} of the bytes ')
    readme.write_text(re.sub(r'(<!-- status -->\n.*\n.*\n)\|[^|]*', lambda m: m[1] + row, readme.read_text(), count=1))


def record_report(path):
    report = json.loads(Path(path).read_text())
    matched = {f'{name} {f["address"]} {f["name"]}' for name, program in report['programs'].items()
               for f in program['list'] if f['status'] == 'matched'}
    if not matched:
        sys.exit(f'{path} has no function that matches')
    record(matched, report['total'])


def main():
    if sys.argv[1:2] == ['--record']:
        if len(sys.argv) != 3:
            sys.exit('usage: progress.py --record REPORT')
        return record_report(sys.argv[2])
    update = '--update' in sys.argv[1:]
    programs, matched = {}, set()
    for name, file in PROGRAMS.items():
        report, functions = load_report(name), []
        for addr, (size, hint) in sorted(load_functions(name).items()):
            entry = report.get(addr)
            status = status_of(entry)
            functions.append({'address': f'0x{addr:08x}', 'size': size, 'status': status, 'hint': hint or None,
                              'name': entry['name'] if entry else None,
                              'matching': round(entry['matching'], 4) if entry else None})
            if status == 'matched':
                matched.add(f'{name} 0x{addr:08x} {entry["name"]}')
        done = [f for f in functions if f['status'] == 'matched']
        programs[name] = {'file': file, 'functions': len(functions), 'bytes': sum(f['size'] for f in functions),
                          'matched_functions': len(done), 'matched_bytes': sum(f['size'] for f in done),
                          'list': functions}
    total = {k: sum(p[k] for p in programs.values())
             for k in ('functions', 'bytes', 'matched_functions', 'matched_bytes')}
    commit = subprocess.run(['git', '-C', str(ROOT), 'rev-parse', 'HEAD'], capture_output=True, text=True).stdout.strip()
    (ROOT / 'build' / 'progress.json').write_text(json.dumps(
        {'generated': time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime()), 'commit': commit or None,
         'total': total, 'programs': programs}, indent=1))

    for label, p in [*((p['file'], p) for p in programs.values()), ('Total', total)]:
        print(f'{label:11}{p["matched_functions"]:5} of {p["functions"]:5} functions  '
              f'{p["matched_bytes"]:7} of {p["bytes"]:7} bytes  {status_percent(p["matched_bytes"], p["bytes"]):>7}')

    before = {line for line in MATCHED.read_text().splitlines() if line and line[0] != '#'} if MATCHED.exists() else set()
    key = lambda line: tuple(line.split()[:2])  # noqa: E731  a new name is not a new match
    matched_keys, before_keys = set(map(key, matched)), set(map(key, before))
    lost = [x for x in sorted(before) if key(x) not in matched_keys]
    new = [x for x in sorted(matched) if key(x) not in before_keys]
    for x in new:
        print(f'NEW   {x}')
    for x in lost:
        print(f'LOST  {x}')
    if lost:
        sys.exit(1)
    if update:
        record(matched, total)
    elif new:
        print('CI records the new ones after the merge.')


if __name__ == '__main__':
    main()
