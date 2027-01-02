#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2027 The vakantieracer contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Tell the website what you are working on, so nobody does the same work. docs/CLAIMS.md is the guide.

Usage: python3 -I tools/claim.py COMMAND

  login                     save your token (make it at https://vakantieracer.retrodecomps.nl/tokens)
  list [--login NAME]       who is working on what
  take WHAT...              claim files (src/spel/game/gm_clock.cpp, with the functions in it that don't match
                            yet), functions (spel:0x4773c0) and ranges (spel:0x4773c0-0x477500).
                            You get all of it, or nothing
  free [WORD] [--program NAME] [--count N] [--min BYTES] [--max BYTES]
                            claim functions that nobody has. WORD is a part of a name
  renew [ID...]             give your claims, or only these, a day from now
  release ID... | --all     let go of claims

  --hours N      how long, 1 to 168 (take, free, renew). 24 when left out
  --branch NAME  the branch the work is on (take, free, renew): a claim stays while the pull request from it is
                 open. Your current branch when left out, unless that is main
  --json         print the website's answer as it came

Exit code: 0 done, 1 refused (someone else has it, or you are over a limit), 2 wrong usage or no working token,
3 the website did not answer. Claims are a courtesy: after a 3, go on without one.
"""
import argparse
import getpass
import json
import os
import re
import subprocess
import sys
import urllib.error
import urllib.parse
import urllib.request
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GAME = 'vakantieracer'
# The name in an annotation -> how the website calls that program, before the address: spel:0x4773c0
PROGRAMS = {'SPEL': 'spel', 'MENU': 'menu', 'VRACER': 'vracer'}
SITE = os.environ.get('CLAIMS_URL', f'https://{GAME}.retrodecomps.nl').rstrip('/')
# Every game's website has its own tokens. CLAIM_TOKEN_FILE is for a computer where several people or assistants
# work: with it, the token in the usual place is never used.
TOKEN_FILE = Path(os.environ.get('CLAIM_TOKEN_FILE') or Path.home() / '.config' / 'nl-retro-decomps' / f'{GAME}.token')
ADDRESS = re.compile(r'(?:([a-z]+):)?(0x[0-9a-fA-F]{1,8})')
RANGE = re.compile(r'((?:[a-z]+:)?)(0x[0-9a-fA-F]{1,8})(?:-|\.\.)(?:\1)?(0x[0-9a-fA-F]{1,8})')
SOURCE = re.compile(r'src/.*\.(?:cpp|h|pas|dpr)')
ANNOTATION = re.compile(rf'^\s*// (?:FUNCTION|STUB|TEMPLATE|SYNTHETIC): ({"|".join(PROGRAMS)}) (0x[0-9a-fA-F]+)')
REFUSED, USAGE, NO_ANSWER = 1, 2, 3


class Problem(Exception):
    def __init__(self, text, code):
        super().__init__(text)
        self.code = code


class KeepToken(urllib.request.HTTPRedirectHandler):
    """A redirect is an error, so the token only ever goes to the website itself."""

    def redirect_request(self, *args):
        return None


def call(path, body=None, token=None, timeout=20):
    """The website's answer to GET, or to POST when there is a body."""
    headers = {'User-Agent': f'{GAME}-claim', 'Accept': 'application/json'}
    if token:
        headers['Authorization'] = f'Bearer {token}'
    data = None
    if body is not None:
        data = json.dumps(body).encode()
        headers['Content-Type'] = 'application/json'
    try:
        request = urllib.request.Request(SITE + path, data=data, headers=headers)
        with urllib.request.build_opener(KeepToken).open(request, timeout=timeout) as r:
            return json.load(r)
    except urllib.error.HTTPError as e:
        try:
            answer = json.loads(e.read())
            error = str(answer['error'])
        except (ValueError, KeyError, TypeError, OSError):
            raise Problem(f'{SITE} gave an error ({e.code}).', NO_ANSWER) from None
        if e.code >= 500 or e.code == 404 and error == 'Not Found':
            raise Problem(f'{SITE} gave an error ({e.code}).', NO_ANSWER) from None
        conflicts = [f"  {c.get('function') or c.get('file')}: {c['login']}, "
                     + (f"pull request #{c['pull']}" if c.get('pull') else f"until {local(c['expires'])}")
                     for c in answer.get('conflicts', [])]
        raise Problem('\n'.join([error, *conflicts]), USAGE if e.code in (400, 401, 422) else REFUSED) from None
    except (OSError, ValueError) as e:
        raise Problem(f'{SITE} did not answer: {getattr(e, "reason", e)}', NO_ANSWER) from None


def token():
    try:
        text = TOKEN_FILE.read_text().strip()
    except OSError:
        text = ''
    if not text:
        raise Problem(f'There is no token in {TOKEN_FILE}. Sign in at {SITE}/tokens, make one, and run this yourself:\n'
                      '  python3 -I tools/claim.py login', USAGE)
    return text


def login():
    if not sys.stdin.isatty():
        raise Problem('Run this in a terminal yourself, so that your token stays out of chats and logs.', USAGE)
    text = getpass.getpass(f'Your token from {SITE}/tokens (it stays hidden): ').strip()
    call('/api/claims/renew', {'ids': []}, text)  # changes nothing, and fails when the token does not work
    TOKEN_FILE.parent.mkdir(parents=True, exist_ok=True)
    TOKEN_FILE.unlink(missing_ok=True)
    with open(os.open(TOKEN_FILE, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), 'w') as f:
        f.write(text + '\n')
    print(f'The token works. Saved in {TOKEN_FILE}, which only you can read.')


def local(text):
    return datetime.strptime(text, '%Y-%m-%dT%H:%M:%SZ').replace(tzinfo=timezone.utc).astimezone().strftime('%a %d %b %H:%M')


def describe(c):
    """One line for a claim."""
    functions = c['functions']
    what = [c['file']] if c['file'] else []
    if functions:
        what.append(' '.join(functions) if len(functions) <= 4 else
                    f'{len(functions)} functions, {functions[0]} to {functions[-1]}')
    until = f"while pull request #{c['pull']} is open" if c['pull'] else f"until {local(c['expires'])}"
    also = f" (also claimed by {', '.join(c['shared_with'])})" if c['shared_with'] else ''
    return f"{c['id']:5}  {c['login']}: {', '.join(what)}{also}, {until}"


def short(program, address):
    """spel:0x4773c0, as the website writes it; the source has SPEL 0x004773c0."""
    return f'{program}:{int(address, 16):#x}' if program else hex(int(address, 16))


def functions_in(text):
    """[(line number, function)] of every annotated function in a source file."""
    return [(n, short(PROGRAMS[m[1]], m[2])) for n, line in enumerate(text.splitlines(), 1) if (m := ANNOTATION.match(line))]


def blocks(what):
    """The claim's blocks for the command's words: one for all loose functions, one for each range and file."""
    out, loose, in_files = [], [], set()
    for word in what:
        if m := ADDRESS.fullmatch(word):
            loose.append(short(m[1], m[2]))
        elif m := RANGE.fullmatch(word):
            out.append({'range': [m[1] + m[2], m[1] + m[3]]})
        else:
            path = Path(os.path.abspath(word))
            if not path.is_file() and (ROOT / word).is_file():  # from another folder: the path from the top of the repository
                path = Path(os.path.abspath(ROOT / word))
            if not path.is_relative_to(ROOT) or not path.suffix:
                raise Problem(f'{word} is not a function, a range or a file of this repository.', USAGE)
            if not path.is_file():
                print(f'{word} does not exist yet; claiming it as a new file.', file=sys.stderr)
            name = path.relative_to(ROOT).as_posix()
            inside = functions_in(path.read_text(encoding='utf-8', errors='replace')) if path.is_file() and SOURCE.fullmatch(name) else []
            in_files.update(a for _, a in inside)
            out.append({'file': name, 'functions': list(dict.fromkeys(a for _, a in inside))})
    loose = [a for a in dict.fromkeys(loose) if a not in in_files]
    return ([{'functions': loose}] if loose else []) + out


def current_branch():
    r = subprocess.run(['git', 'branch', '--show-current'], cwd=ROOT, capture_output=True, text=True)
    name = r.stdout.strip()
    return name if name not in ('', 'main') else None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter, usage=argparse.SUPPRESS)
    sub = ap.add_subparsers(dest='command', required=True, metavar='COMMAND', help=argparse.SUPPRESS)
    ps = {n: sub.add_parser(n) for n in ('login', 'list', 'take', 'free', 'renew', 'release')}
    for n, p in ps.items():
        if n != 'login':
            p.add_argument('--json', action='store_true')
        if n in ('take', 'free', 'renew'):
            p.add_argument('--hours', type=int)
            p.add_argument('--branch')
    ps['list'].add_argument('--login')
    ps['take'].add_argument('what', nargs='+')
    ps['free'].add_argument('word', nargs='?')
    ps['free'].add_argument('--program', choices=PROGRAMS.values())
    for option in ('--count', '--min', '--max'):
        ps['free'].add_argument(option, type=int)
    ps['renew'].add_argument('ids', nargs='*', type=int)
    ps['release'].add_argument('ids', nargs='*', type=int)
    ps['release'].add_argument('--all', action='store_true')
    a = ap.parse_args()

    if a.command == 'login':
        return login()
    if a.command == 'list':
        answer = call('/api/claims' + (f'?login={urllib.parse.quote(a.login)}' if a.login else ''))
    elif a.command == 'release':
        if bool(a.ids) == a.all:
            raise Problem('Give the numbers of the claims to release, or --all. `list` shows the numbers.', USAGE)
        answer = call('/api/claims/release', {'ids': a.ids} if a.ids else {}, token())
    else:
        body = {'hours': a.hours, 'branch': a.branch or current_branch()}
        if a.command == 'take':
            body['blocks'] = blocks(a.what)
        elif a.command == 'free':
            body.update(q=a.word, program=a.program, count=a.count, min=a.min, max=a.max)
        elif a.ids:
            body['ids'] = a.ids
        path = {'take': '', 'free': '/free', 'renew': '/renew'}[a.command]
        answer = call('/api/claims' + path, {k: v for k, v in body.items() if v is not None}, token())

    if a.json:
        print(json.dumps(answer, indent=1))
    elif a.command == 'release':
        print('Released: ' + (', '.join(map(str, answer['released'])) or 'you had no claims') + '.')
    else:
        print('\n'.join(describe(c) for c in answer['claims']) or 'No open claims.')
        if a.command in ('take', 'free') and 'branch' not in body:
            print('You are not on a branch for this yet. Make one, then run `renew` from it: the claim then stays while '
                  'your pull request is open.')


if __name__ == '__main__':
    try:
        main()
    except Problem as e:
        print(e, file=sys.stderr)
        sys.exit(e.code)
