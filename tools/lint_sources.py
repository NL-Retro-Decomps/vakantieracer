# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The vakantieracer contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Reject source code that copies the original machine code instead of decompiling it.

Usage: python3 -I tools/lint_sources.py [src]
Inline assembly (__asm, _emit, __declspec(naked)) would let anyone paste the
original bytes and score a 100% match. So would bytes placed in the code section
by hand (#pragma code_seg, #pragma section, __declspec(allocate), linker options).

The check reads the code the way the compiler does, so the words can't be hidden:
- every file under src/ is checked, and only C/C++ source and header files may be
  there (an included .inc or .txt would otherwise go unread);
- trigraph ??/ counts as a backslash, and a backslash at the end of a line joins
  the next line, so `__a\\` + newline + `sm` is seen as __asm;
- token pasting (##) is refused: a macro could paste __asm together;
- an #include names a header of the library, or a C/C++ file in the same folder tree: another file
  would go unread.

It also refuses a number that is an address in the game, such as `return (void*)0x54cb8e;`. That scores 100%, but it
points at nothing in a program that is built from this source. Write the variable, function or class that is there.
Comments and texts don't count, and round numbers (0x4f0000, 5000000) are left alone.

If the original really needs one of these somewhere, a maintainer allows that
line in tools/lint_allowed.txt. The list lives outside src/ on purpose: a marker in
the source itself could be typed by anyone, and CODEOWNERS makes a maintainer
review every change in tools/. Builds of pull requests read it from main.
"""
import re
import sys
from pathlib import Path

SOURCE_SUFFIXES = ('.c', '.cpp', '.h', '.hpp', '.inl')
ALLOWED = Path(__file__).with_name('lint_allowed.txt')

CHECKS = [
    (re.compile(r'\b(__asm|_asm|_emit|__emit)\b'), 'inline assembly'),
    (re.compile(r'__declspec\s*\(\s*naked\s*\)'), 'inline assembly'),
    (re.compile(r'##'), 'token pasting'),
    (re.compile(r'#\s*pragma\s+(code_seg|data_seg|const_seg|bss_seg|section|alloc_text|init_seg)\b'),
     'a section pragma'),
    (re.compile(r'#\s*pragma\s+comment\s*\(\s*linker\b'), 'a linker option'),
    (re.compile(r'__declspec\s*\(\s*allocate\b'), 'a section placement'),
]


# From the code to the end of the last section with data of the original, per folder of src/.
FIRST, LAST = 0x401000, {'spel': 0x59d168, 'vracer': 0x40947c}
# A comment, a text or a character, or else a whole number.
NUMBER = re.compile(r'''//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'''
                    r'''|(?<![\w.])(0x[0-9a-f]+|\d+)[ul]*(?![\w.])''', re.S | re.I)


def addresses(text, last):
    """Yield (line number, line) for every number that is an address in the game."""
    lines = text.splitlines()
    for m in NUMBER.finditer(text):
        if not m[1]:
            continue
        digits = m[1].lower()
        value = int(digits, 16) if digits.startswith('0x') else int(digits)
        if FIRST <= value < last and value % (0x10000 if digits.startswith('0x') else 1000):
            n = text.count('\n', 0, m.start())
            yield n + 1, lines[n]


INCLUDE = re.compile(r'\s*#\s*include\s*(?:<([\w./]+)>|"([\w./]+)")\s*(?://.*)?$')


def bad_include(line, path, root):
    if not re.search(r'#\s*include\b|#\s*/\*', line):
        return False
    m = INCLUDE.match(line)
    if not m:
        return True
    if m[1]:
        return '..' in m[1] or m[1][0] == '/' or Path(m[1]).suffix.lower() not in ('', '.h')
    inside = [p for p in ((path.parent / m[2]).resolve(), (root / m[2]).resolve()) if p.is_relative_to(root.resolve())]
    return Path(m[2]).suffix.lower() not in SOURCE_SUFFIXES or not any(p.is_file() for p in inside)


def logical_lines(text):
    """Yield (first line number, text) per line as the preprocessor sees it."""
    text = text.replace('??/', '\\')
    start, parts = None, []
    for n, line in enumerate(text.splitlines(), 1):
        if start is None:
            start = n
        if line.endswith('\\'):
            parts.append(line[:-1])
            continue
        parts.append(line)
        yield start, ''.join(parts)
        start, parts = None, []
    if parts:
        yield start, ''.join(parts)


def load_allowed():
    """Entries are `path: line`, the path as given on the command line (src/...)
    and the line as this script prints it after joining and stripping."""
    allowed = set()
    if ALLOWED.exists():
        for entry in ALLOWED.read_text().splitlines():
            if entry.strip() and not entry.startswith('#'):
                path, _, line = entry.partition(': ')
                allowed.add((path.strip(), line.strip()))
    return allowed


def main():
    root = Path(sys.argv[1] if len(sys.argv) > 1 else 'src')
    allowed = load_allowed()
    bad, pointers = [], []
    last = LAST.get(root.name, max(LAST.values()))
    for path in sorted(root.rglob('*')):
        if path.is_dir():
            continue
        if path.suffix.lower() not in SOURCE_SUFFIXES:
            bad.append(f'{path}: only C/C++ files ({", ".join(SOURCE_SUFFIXES)}) may be in {root}/')
            continue
        text = path.read_text(errors='replace')
        pointers += [f'{path}:{n}: {line.strip()}' for n, line in addresses(text, last)
                     if (path.as_posix(), line.strip()) not in allowed]
        for n, line in logical_lines(text):
            if (path.as_posix(), line.strip()) in allowed:
                continue
            if bad_include(line, path, root):
                bad.append(f'{path}:{n}: an include from outside {root}/: {line.strip()}')
                continue
            for pattern, what in CHECKS:
                if pattern.search(line):
                    bad.append(f'{path}:{n}: {what}: {line.strip()}')
                    break
    if bad:
        print('Decompiled code may not copy machine code into the build (see tools/lint_sources.py):')
        print('\n'.join(bad))
    if pointers:
        print('An address of the game is written as a number. Name what is there instead (docs/MATCHING.md):')
        print('\n'.join(pointers))
    if bad or pointers:
        sys.exit(1)
    print('sources ok')


if __name__ == '__main__':
    main()
