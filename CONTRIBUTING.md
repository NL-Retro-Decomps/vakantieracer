# Contributing

Thanks for helping. The [general guide](https://github.com/NL-Retro-Decomps/.github/blob/main/CONTRIBUTING.md) has the rules for all our repositories: no game or compiler files, no pasted machine code, and only claim what you have checked. This page has what is particular to Vakantie Racer.

## Match a function

This needs the game, Wine and Visual C++ 6.0 with Service Pack 3 ([README, Setup](README.md#setup)).

1. Pick a function with region `game` from `data/spel.csv`. Small ones without calls are the easiest start.
2. Read its disassembly: `.venv/bin/python -I tools/analysis/disasm.py orig/spel.dat 0x4773c0`.
3. Write it in the file it belongs to, with its address above it ([docs/MATCHING.md](docs/MATCHING.md)).
4. Run `tools/check.sh`. When it reports your function as `NEW`, run `tools/check.sh --update` and commit the result with your change.

Delphi programmers: the menu needs you. `Menu.exe` has 735 functions to write, the compiler's settings are known and the first unit matches: see [docs/MATCHING.md](docs/MATCHING.md#menuexe).

## Research

Give each finding a label (CONFIRMED, STRONGLY SUPPORTED, LIKELY or SPECULATIVE) and the address or experiment it rests on. What is known about A2 Racer II is a good lead, but this is a later version of that engine: check it against this game.

## Pull requests

Fork the repository, make a branch from `main` and open a pull request. CI runs `tools/lint.sh`; a maintainer runs `tools/check.sh`. By opening it you agree to publish your contribution under the [MIT license](LICENSE).

We encourage using AI, and you stay responsible for the result: see [Using AI](https://github.com/NL-Retro-Decomps/.github/blob/main/CONTRIBUTING.md#using-ai). [AGENTS.md](AGENTS.md) has the instructions for your assistant.
