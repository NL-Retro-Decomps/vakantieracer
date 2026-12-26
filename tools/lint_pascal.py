"""Reject Delphi source that copies the original machine code instead of decompiling it.

Usage: python3 -I tools/lint_pascal.py [src/menu]
Refuses assembly (asm, assembler, inline) and directives that bring in another file ({$L}, {$I name},
{$R name}). The text is read as the compiler does, without its comments and strings; what follows
"// KEEP:" is code, because tools/delphi/compare.py compiles it. Only .pas and .dpr files may be there.
"""
import re
import sys
from pathlib import Path

TOKEN = re.compile(r"\{.*?\}|\(\*.*?\*\)|//[^\n]*|'[^'\n]*'", re.S)
CODE = re.compile(r'\b(asm|assembler|inline)\b', re.I)
# A switch such as {$I-} or {$R+} is fine. One directive can hold several: {$R-,L x.obj}.
FILES = re.compile(r'(?:^|,)\s*(?!(?:IFDEF|IFNDEF|IFOPT)\b)(?:(?:L|LINK|INCLUDE|RESOURCE)\b|[IR]\s*(?![-+\s]))|(?:^|,)\s*[IR]\s+[^-+\s]', re.I)


def problems(text):
    found, out, at = [], [], 0
    for m in TOKEN.finditer(text):
        out.append(text[at:m.start()])
        token, at = m[0], m.end()
        line = text.count('\n', 0, m.start()) + 1
        directive = re.match(r'(?:\{|\(\*)\$(.*?)(?:\}|\*\))\Z', token, re.S)
        if directive and FILES.search(directive[1]):
            found.append((line, 'a directive that brings in a file'))
        keep = re.match(r'//\s*KEEP:(.*)', token)
        if keep:
            found += [(line, what) for _, what in problems(keep[1])]
        out.append(' ' + '\n' * token.count('\n'))
    out.append(text[at:])
    code = ''.join(out)
    found += [(code.count('\n', 0, m.start()) + 1, 'assembly') for m in CODE.finditer(code)]
    return found


def main():
    root, bad = Path(sys.argv[1] if len(sys.argv) > 1 else 'src/menu'), 0
    for path in sorted(p for p in root.rglob('*') if not p.is_dir() or p.is_symlink()):
        if path.is_symlink() or path.suffix.lower() not in ('.pas', '.dpr') and path.name != 'README.md':
            print(f'{path}: only .pas and .dpr files may be here')
            bad = 1
            continue
        if path.name == 'README.md':
            continue
        for line, what in sorted(problems(path.read_text(encoding='latin-1').replace('\r\n', '\n').replace('\r', '\n'))):
            print(f'{path}:{line}: {what}')
            bad = 1
    print('sources ok' if not bad else 'A maintainer has to look at this.')
    sys.exit(bad)


if __name__ == '__main__':
    main()
