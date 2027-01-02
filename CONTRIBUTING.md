# Contributing

Thanks for helping. The [general guide](https://github.com/NL-Retro-Decomps/.github/blob/main/CONTRIBUTING.md) has the rules for all our repositories: no game or compiler files, no pasted machine code, and only claim what you have checked. This page has what is particular to Vakantie Racer.

## Match a function

This needs the game, Wine and Visual C++ 6.0 with Service Pack 3 ([README, Setup](README.md#setup)). New to this? The [worked example](docs/EXAMPLE.md) goes through one function step by step.

1. Pick a function. `python3 -I tools/starters.py` lists small ones whose purpose or source file is known. Add a word to filter: `python3 -I tools/starters.py timer`. `--all` lists everything that is left.
2. Read its disassembly: `.venv/bin/python -I tools/analysis/disasm.py orig/spel.dat 0x4773c0`.
3. Write it in the file it belongs to, with its address above it ([docs/MATCHING.md](docs/MATCHING.md)).
   `src/spel/game/gm_clock.cpp` (functions that work on a table), `game/plr_main.cpp` (very small ones) and `dxdraw/inifile.cpp` (Windows calls and texts) are examples.
4. Run `tools/check.sh`. It reports your function as `NEW`. CI records it in `data/matched.txt` after the merge, so leave that file out of your pull request.

Delphi programmers: the menu needs you. The compiler's settings are known, the optimizer was off, and the first units match: see [docs/MATCHING.md](docs/MATCHING.md#menuexe).

## Claim what you work on

Tell the others which files you are changing, so nobody does the same work: `python3 -I tools/claim.py take src/spel/game/gm_clock.cpp`. This is optional, and needs a token from the website once ([docs/CLAIMS.md](docs/CLAIMS.md)).

## Research

Give each finding a label (CONFIRMED, STRONGLY SUPPORTED, LIKELY or SPECULATIVE) and the address or experiment it rests on. What is known about A2 Racer II is a good lead, but this is a later version of that engine: check it against this game.

## Pull requests

Fork the repository, make a branch from `main` and open a pull request. CI builds it on our server and fails when a function got worse ([docs/CI.md](docs/CI.md)). Change only `src/`, `docs/` and `data/spel_names.txt`; ask first when something else is needed. By opening it you agree to publish your contribution under the [GNU General Public License, version 3 or later](LICENSE) with the section 7(b) attribution term in [NOTICE.md](NOTICE.md).

We encourage using AI, and you stay responsible for the result: see [Using AI](https://github.com/NL-Retro-Decomps/.github/blob/main/CONTRIBUTING.md#using-ai). [AGENTS.md](AGENTS.md) has the instructions for your assistant.
