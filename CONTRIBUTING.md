# Contributing

Thanks for helping. The [general guide](https://github.com/NL-Retro-Decomps/.github/blob/main/CONTRIBUTING.md) has the rules for all our repositories: no game or compiler files, no pasted machine code, and only claim what you have checked. This page has what is particular to Vakantie Racer.

## Match a function

This needs the game, Wine and Visual C++ 6.0 with Service Pack 3 ([README, Setup](README.md#setup)).

1. Pick a function. `python3 -I tools/starters.py` lists small ones whose purpose or source file is known. Add a word to filter: `python3 -I tools/starters.py timer`. `--all` lists everything that is left.
2. Read its disassembly: `.venv/bin/python -I tools/analysis/disasm.py orig/spel.dat 0x4773c0`.
3. Write it in the file it belongs to, with its address above it ([docs/MATCHING.md](docs/MATCHING.md)).
   `src/spel/game/gm_clock.cpp` (functions that work on a table), `game/plr_main.cpp` (very small ones) and `dxdraw/inifile.cpp` (Windows calls and texts) are examples.
4. Run `tools/check.sh`. When it reports your function as `NEW`, run `tools/check.sh --update` and commit the result with your change.

Delphi programmers: the menu needs you. The compiler's settings are known, the optimizer was off, and the first units match: see [docs/MATCHING.md](docs/MATCHING.md#menuexe).

## Research

Give each finding a label (CONFIRMED, STRONGLY SUPPORTED, LIKELY or SPECULATIVE) and the address or experiment it rests on. What is known about A2 Racer II is a good lead, but this is a later version of that engine: check it against this game.

## Pull requests

Fork the repository, make a branch from `main` and open a pull request. CI runs `tools/lint.sh`; a maintainer runs `tools/check.sh`. By opening it you agree to publish your contribution under the [MIT license](LICENSE).

We encourage using AI, and you stay responsible for the result: see [Using AI](https://github.com/NL-Retro-Decomps/.github/blob/main/CONTRIBUTING.md#using-ai). [AGENTS.md](AGENTS.md) has the instructions for your assistant.
