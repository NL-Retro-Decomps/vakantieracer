# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2027 The vakantieracer contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Say on a pull request which of its functions and files someone else has claimed.

Usage: python3 -I tools/claim_warning.py [--print]        (.github/workflows/claims.yml runs it)

It only informs: it always exits with 0, also when the website or GitHub does not answer. It reads the pull
request through the API and runs nothing from it. It keeps one comment up to date, and writes none when there
is nothing to say. --print shows the comment instead.

Environment: GITHUB_TOKEN, GITHUB_REPOSITORY, PR (the number), and optionally GITHUB_API_URL.
"""
import json
import os
import re
import sys
import urllib.parse
import urllib.request
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import claim  # noqa: E402

API = os.environ.get('GITHUB_API_URL', 'https://api.github.com')
MARK = '<!-- claims -->'
HUNK = re.compile(r'^@@ -\d+(?:,\d+)? \+(\d+)')
SHOWN = 20


def github(path, body=None, method=None, raw=False):
    request = urllib.request.Request(API + path, data=json.dumps(body).encode() if body else None, method=method, headers={
        'Accept': 'application/vnd.github.raw+json' if raw else 'application/vnd.github+json',
        'Authorization': f"Bearer {os.environ['GITHUB_TOKEN']}",
        'X-GitHub-Api-Version': '2022-11-28', 'User-Agent': 'vakantieracer-ci'})
    with urllib.request.urlopen(request, timeout=30) as r:
        data = r.read()
    return data.decode('utf-8', 'replace') if raw else json.loads(data)


def pages(path):
    for page in range(1, 31):
        rows = github(f'{path}?per_page=100&page={page}')
        yield from rows
        if len(rows) < 100:
            return


def changed_lines(patch):
    """The line numbers, in the new file, of what a patch adds, and of the place where it removes something."""
    out, n = set(), 0
    for line in patch.splitlines():
        if m := HUNK.match(line):
            n = int(m[1])
        elif line.startswith('+'):
            out.add(n)
            n += 1
        elif line.startswith('-'):
            out.add(n)
        elif not line.startswith('\\'):
            n += 1
    return out


def touched(text, patch):
    """The functions a change touches: a function runs from its annotation to the next one."""
    functions = claim.functions_in(text)
    if patch is None:  # GitHub leaves out the patch of a very large change
        return {a for _, a in functions}
    lines = changed_lines(patch)
    ends = [n for n, _ in functions[1:]] + [float('inf')]
    return {a for (start, a), end in zip(functions, ends) if any(start <= n < end for n in lines)}


def findings(repo, number):
    """[(what, claim)] for everything in the pull request that someone else claimed."""
    pull = github(f'/repos/{repo}/pulls/{number}')
    author = pull['user']['login'].lower()
    others = [c for c in claim.call('/api/claims')['claims'] if c['login'].lower() != author and c['pull'] != pull['number']]
    if not others:
        return []
    files = {c['file'].lower(): [] for c in others if c['file']}
    for c in others:
        if c['file']:
            files[c['file'].lower()].append(c)
    owner = {f: c for c in others for f in c['functions']}
    out = []
    for f in pages(f'/repos/{repo}/pulls/{number}/files'):
        name = f['filename']
        in_file = files.get(name.lower(), [])
        out += [(name, c) for c in in_file]
        if not owner or f['status'] == 'removed' or not claim.SOURCE.fullmatch(name):
            continue
        text = github(f"/repos/{pull['head']['repo']['full_name']}/contents/{urllib.parse.quote(name)}"
                      f"?ref={pull['head']['sha']}", raw=True)
        out += [(a, owner[a]) for a in sorted(touched(text, f.get('patch'))) if a in owner and owner[a] not in in_file]
    return out


def comment(found):
    lines = [f'- `{what}`: {c["login"]}' + (f', in #{c["pull"]}' if c['pull'] else f', until {c["expires"][:16].replace("T", " ")} UTC')
             for what, c in found[:SHOWN]]
    if len(found) > SHOWN:
        lines.append(f'- and {len(found) - SHOWN} more')
    return '\n'.join([MARK, 'This pull request touches something that someone else has [claimed]'
                      f'({claim.SITE}/claims):', '', *lines, '',
                      'This is only a notice. It does not block anything, but have a word with each other: '
                      'you may be doing the same work.'])


def say(repo, number, mark, body, gone):
    """Keep one comment that starts with `mark` up to date. Without a body: none, or `gone` when there is one already."""
    mine = next((c for c in pages(f'/repos/{repo}/issues/{number}/comments')
                 if c['user']['login'] == 'github-actions[bot]' and c['body'].startswith(mark)), None)
    if mine and not body:
        body = f'{mark}\n{gone}'
    if mine and mine['body'] != body:
        github(f"/repos/{repo}/issues/comments/{mine['id']}", {'body': body}, 'PATCH')
    elif body and not mine:
        github(f'/repos/{repo}/issues/{number}/comments', {'body': body})


def main():
    repo, number = os.environ['GITHUB_REPOSITORY'], int(os.environ['PR'])
    found = findings(repo, number)
    body = comment(found) if found else None
    if '--print' in sys.argv[1:]:
        print(body or 'Nothing in this pull request is claimed by someone else.')
        return
    say(repo, number, MARK, body, 'Nothing in this pull request is claimed by someone else any more.')
    print(f'{len(found)} claimed by someone else.')


if __name__ == '__main__':
    try:
        main()
    except Exception as e:  # a notice must never fail a pull request
        print(f'::notice::Could not look up the claims: {type(e).__name__}: {e}')
