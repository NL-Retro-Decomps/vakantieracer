"""List functions of spel.dat that nobody has matched and that are good to start with.

Usage: python3 -I tools/starters.py [--all] [WORD]
Good to start with: 16 to 160 bytes, calls at most one other function of the game, and either
data/spel_names.txt says what it is for or its source file is known. --all lists every function that
does not match yet. WORD keeps the lines with that text, for example a file name or "timer".
A function with the same code as an earlier one is left out: match that one and copy it.
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def main():
    args = sys.argv[1:]
    everything = '--all' in args
    words = [a.lower() for a in args if a != '--all']
    matched = {x.split()[1][2:] for x in (ROOT / 'data' / 'matched.txt').read_text().splitlines()
               if x.startswith('spel ')}
    lines = [x for x in (ROOT / 'data' / 'spel.csv').read_text().splitlines() if x[:1] != '#']
    columns = lines[0].split('|')
    rows = []
    for line in lines[1:]:
        f = dict(zip(columns, line.split('|')))
        if f['region'] != 'game' or f['address'] in matched:
            continue
        size, calls = int(f['size']), int(f['calls'])
        easy = 16 <= size <= 160 and calls <= 1 and (f['purpose'] or f['hint']) and not f['twin']
        where = f['hint'] or (f['near'] + '?' if f['near'] else '')
        text = f'0x{f["address"]}  {size:5}  {calls:5}  {where:32} {f["suggested"] or "-":28} {f["purpose"]}'.rstrip()
        if (everything or easy) and all(w in text.lower() for w in words):
            rows.append((not f['purpose'], size, text))
    print(f'{"address":10}  bytes  calls  {"file":32} {"suggested name":28} purpose')
    for _, _, text in sorted(rows):
        print(text)
    print(f'{len(rows)} functions')


if __name__ == '__main__':
    main()
