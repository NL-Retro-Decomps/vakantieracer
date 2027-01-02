# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The vakantieracer contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Compare two build/progress.json files and fail if a function got worse.

Usage: python3 -I tools/regressions.py BASE.json NEW.json
Worse: a function that matched and no longer does, one that scores lower, or one that is gone.
Two "effective" matches count as equal: their percentage only says how many registers differ.
"""
import json
import sys
from pathlib import Path

FRAGILE = Path(__file__).resolve().parents[1] / 'data/fragile.txt'


def load(path):
    programs = json.load(open(path))['programs']
    return {(p, f['address']): f for p in programs for f in programs[p]['list'] if f['status'] != 'todo'}


def score(f):
    return {'matched': (2, 0), 'effective': (1, 0)}.get(f['status'], (0, f['matching'] or 0))


def label(f):
    return f['status'] if f['status'] != 'partial' else f'{100 * f["matching"]:.1f}%'


def main():
    fragile = {line.split('|')[0] for line in FRAGILE.read_text().splitlines()} if FRAGILE.exists() else set()
    base, new = load(sys.argv[1]), load(sys.argv[2])
    worse = 0
    for key in sorted({*base, *new}):
        old, now = base.get(key), new.get(key)
        where = ' '.join(key)
        if now is None:
            print(f'REMOVED    {where} {old["name"]} (was {label(old)})')
            worse += 1
        elif old is None:
            print(f'new        {where} {now["name"]}: {label(now)}')
        elif score(now) < score(old):
            note = ' (fragile: a new declaration in a header can do this, see docs/MATCHING.md)' if where in fragile else ''
            print(f'REGRESSED  {where} {now["name"]}: {label(old)} -> {label(now)}{note}')
            worse += 1
        elif score(now) > score(old):
            print(f'improved   {where} {now["name"]}: {label(old)} -> {label(now)}')
    print(f'{worse} functions got worse' if worse else 'no regressions')
    sys.exit(1 if worse else 0)


if __name__ == '__main__':
    main()
