# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2027 The vakantieracer contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Name the fragile functions that a change can reach.

A fragile function matches, but can stop matching when a file it includes only gets a new declaration. They are in
data/fragile.txt.

Usage: python3 -I tools/fragile.py [FILE...]      the functions that these files reach. Without files: what your
                                                  branch and your uncommitted changes touch
       python3 -I tools/fragile.py --measure      build with extra declarations that nothing uses, and write
                                                  data/fragile.txt. Takes about 10 minutes
       python3 -I tools/fragile.py --notice       comment on a pull request (.github/workflows/claims.yml runs it)

--notice only informs: it always exits with 0. Environment: see tools/claim_warning.py.
"""
import json
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tools/build')]
import build  # noqa: E402

LIST = ROOT / 'data/fragile.txt'
PROGRAMS = ('spel', 'vracer')  # Menu.exe is Delphi, which has no headers
FUNCTION = 1  # reccmp's number for a function
MARK = '<!-- fragile -->'
GUIDE = 'https://github.com/NL-Retro-Decomps/vakantieracer/blob/main/docs/MATCHING.md#fragile-functions'
ANNOTATION = re.compile(r'//\s*(?:FUNCTION|TEMPLATE|SYNTHETIC|STUB|LIBRARY): (SPEL|VRACER) (0x[0-9a-f]+)', re.I)

CLASSES = '''class Extra# { public: Extra#(); ~Extra#(); int A(); int B(int p); virtual void C(); int m_a; char m_b[12]; };
class More# : public Extra# { public: virtual void C(); int D() const { return m_d; } int m_d; };
struct Plain# { float x, y, z; };
extern Extra# *g_extra#; extern More# g_more#; extern int g_number#;
int Take#(int p, const char* q); void Give#(Extra# *p, Plain#& q); inline int Next#(int p) { return p + 1; }
'''
TEMPLATES = '''template <class T> class Box# { public: T m_a; T Get() const { return m_a; } void Set(const T& p) { m_a = p; } };
inline int Open#(Box#<int>& p) { return p.Get(); }
'''
VARIABLES, FUNCTIONS = 'extern int g_number#;\n', 'int Take#(int p, const char* q);\n'
VARIANTS = [('1 template', TEMPLATES, 1), ('5 templates', TEMPLATES, 5), ('15 functions', FUNCTIONS, 15),
            ('40 variables', VARIABLES, 40), ('3 sets of classes', CLASSES, 3), ('6 sets of classes', CLASSES, 6),
            ('10 sets of classes', CLASSES, 10), ('30 sets of classes', CLASSES, 30)]


def fragile():
    """{(program, address): (name, what happened to it)}"""
    if not LIST.exists():
        return {}
    rows = [line.split('|') for line in LIST.read_text().splitlines() if line and not line.startswith('#')]
    return {tuple(key.split()): (name, result) for key, name, result in rows}


def reached(files):
    """[((program, address), name, its file, the changed files that it is or includes)]"""
    changed, out = {(ROOT / f).resolve() for f in files}, []
    known = fragile()
    for program in PROGRAMS:
        src = ROOT / 'src' / program
        for path in sorted(src.rglob('*')):
            if path.suffix not in ('.cpp', '.h'):
                continue
            found = ANNOTATION.findall(path.read_text(errors='replace'))
            here = {(p.lower(), a.lower()) for p, a in found} & set(known)
            hit = here and changed & {path.resolve(), *build.local_includes(path, src, set())}
            if hit:
                out += [(k, known[k][0], path.name, sorted(h.name for h in hit)) for k in sorted(here)]
    return out


def my_files():
    def git(*args):
        return subprocess.run(['git', *args], cwd=ROOT, capture_output=True, text=True, check=True).stdout.strip()
    return git('diff', '--name-only', git('merge-base', 'origin/main', 'HEAD')).splitlines()


def scores(extra=None):
    """{(program, address): (name, 2 matched or 1 effective or 0, text)}, of a build in which every file starts with `extra`."""
    env = dict(os.environ)
    env.pop('EXTRA_INCLUDE', None)
    if extra:
        env['EXTRA_INCLUDE'] = str(extra)
    subprocess.run([sys.executable, '-I', str(ROOT / 'tools/build/build.py')], env=env, check=True, stdout=subprocess.DEVNULL)
    reports = {p: ROOT / f'build/{p}.json' for p in PROGRAMS}
    for report in reports.values():
        report.unlink(missing_ok=True)
    runs = [subprocess.Popen([str(ROOT / 'tools/reccmp.sh'), p, '--json', str(report), '--silent'],
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL) for p, report in reports.items()]
    if any([r.wait() for r in runs]):
        sys.exit('reccmp failed: run tools/check.sh to see why')
    out = {}
    for program, report in reports.items():
        for f in json.loads(report.read_text())['data']:
            if f.get('type') == FUNCTION and not f.get('stub'):
                rank = 2 if f['matching'] >= 1 and not f.get('effective') else 1 if f.get('effective') else 0
                out[program, f'0x{int(f["address"], 16):08x}'] = (
                    f['name'], rank, 'effective' if rank == 1 else f'{100 * f["matching"]:.1f}%')
    return out


def measure():
    extra, found, better = ROOT / 'build/extra.h', {}, {}
    extra.parent.mkdir(exist_ok=True)
    normal = scores()
    try:
        for label, text, count in VARIANTS:
            extra.write_text(''.join(text.replace('#', str(i)) for i in range(count)))
            now = scores(extra)
            worse = 0
            for key, (name, rank, was) in normal.items():
                _, new, result = now.get(key, (name, -1, 'gone'))
                if rank == 2 and new < 2:
                    found.setdefault(key, (name, {}))[1].setdefault(result, []).append(label)
                    worse += 1
                elif rank < 2 and new == 2:
                    better.setdefault(key, (name, was, []))[2].append(label)
            print(f'{label}: {worse} stop matching', flush=True)
    finally:
        extra.unlink(missing_ok=True)
        scores()  # leave a normal build behind
    LIST.write_text('# Generated by tools/fragile.py --measure. Do not edit by hand.\n'
                    '# Functions that match, but not when every file gets extra declarations that nothing uses.\n'
                    '# program address|name|what it becomes, and with which declarations\n' + ''.join(
                        f'{" ".join(key)}|{name}|' + '; '.join(f'{r} with {", ".join(v)}' for r, v in sorted(results.items())) + '\n'
                        for key, (name, results) in sorted(found.items())))
    print(f'{len(found)} fragile functions, in {LIST.relative_to(ROOT)}')
    for key, (name, was, labels) in sorted(better.items()):
        print(f'Only matches with extra declarations: {" ".join(key)} {name} ({was} without), with {", ".join(labels)}')


def comment(found):
    return '\n'.join([MARK, 'This pull request changes a file that a [fragile function]'
                      f'({GUIDE}) is in, or includes:', '',
                      *(f'- `{" ".join(key)}` {name} in `{where}`, through {", ".join(f"`{h}`" for h in hits)}'
                        for key, name, where, hits in found), '',
                      'Such a function can stop matching although nobody touched its code. This is only a notice. '
                      'When the build says that one of these got worse, look at your new declarations first.'])


def main():
    args = sys.argv[1:]
    if '--measure' in args:
        return measure()
    if '--notice' in args:
        import claim_warning
        repo, number = os.environ['GITHUB_REPOSITORY'], int(os.environ['PR'])
        found = reached([f['filename'] for f in claim_warning.pages(f'/repos/{repo}/pulls/{number}/files')])
        claim_warning.say(repo, number, MARK, comment(found) if found else None,
                          'This pull request does not reach a fragile function any more.')
        print(f'{len(found)} fragile functions within reach.')
        return
    if any(a.startswith('-') for a in args):
        sys.exit(__doc__)
    found = reached(args or my_files())
    for key, name, where, hits in found:
        print(f'{" ".join(key)} {name} in {where}, through {", ".join(hits)}: {fragile()[key][1]}')
    print('These can stop matching although their code stays the same. See "Fragile functions" in docs/MATCHING.md.'
          if found else 'No fragile function within reach.')


if __name__ == '__main__':
    try:
        main()
    except Exception as e:
        if '--notice' not in sys.argv:
            raise
        print(f'::notice::Could not look up the fragile functions: {type(e).__name__}: {e}')
