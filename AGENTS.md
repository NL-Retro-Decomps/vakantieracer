# Instructions for AI coding assistants

For the assistant that helps someone with this repository. [CONTRIBUTING.md](CONTRIBUTING.md) has the rules for everybody. Explain what you do to people who are new to this.

## What this project is

A matching decompilation of the Windows game Vakantie Racer (Davilex, 2000, Dutch release v1.00): `spel.dat` and `VRacer.exe` in C++, `Menu.exe` in Delphi. A port follows later, built from `src/`. [docs/PLAN.md](docs/PLAN.md) says where it stands and what is next.

## Rules that are never broken

1. **No game or compiler files in git.** `orig/`, `toolchain/`, `.work/` and anything extracted from the game stay out. So does Ghidra's pseudo-code.
2. **Every function keeps matching.** After a change in `src/`, `tools/check.sh` has to pass. Changing a declaration counts: it can change the code of other functions in the file.
3. **No inline assembly and no pasted bytes** to force a match.
4. **Never claim a result you have not seen.** Run the check and quote it. A test that ignores addresses is not enough: a wrong constant passes it. `reccmp` decides.
5. **Never present an inference as fact.** Label findings CONFIRMED, STRONGLY SUPPORTED, LIKELY or SPECULATIVE, and give the address, capture or experiment they rest on. Evidence from the programs and from running them comes before outside documentation.
6. **A finding about A2 Racer II is not a finding about this game.** The engines share much code, but a carried-over fact is at most LIKELY until it is checked here.
7. **Never change the originals** in `orig/`.
8. **Generated files are never edited by hand:** `data/spel.csv`, `data/vracer.csv`, `data/menu.csv`, `data/matched.txt` and the README's status block.
9. **Say which names are ours.** The original names of functions and variables are not known, except where a string in the program gives one.

## Before you start

1. `git status --short`: an interrupted run may have left work behind.
2. [docs/PLAN.md](docs/PLAN.md); for matching also [docs/MATCHING.md](docs/MATCHING.md).
3. For research: search `docs/research/` and `docs/reference/` first, then look at how A2 Racer II solved the same subsystem.

## Where things go

| What | Where |
|---|---|
| Established facts, with evidence | `docs/research/discoveries.md` |
| Ideas, open questions | `docs/research/hypotheses.md`, `docs/research/open-questions.md` |
| Descriptions by subject | `docs/reference/` |
| What a compiler does with a piece of source | `docs/COMPILER.md` |
| Recordings of the running original | `data/captures/` |

Do not duplicate a finding; link to it.

## Commands

```sh
tools/setup.sh                                  # what is missing on this computer
tools/check.sh                                  # build, compare, progress
tools/lint.sh                                   # what CI checks
tools/reccmp.sh spel --verbose 0x4773c0         # how one function differs
.venv/bin/python -I tools/delphi/compare.py 0x47ae10    # the same for Menu.exe
.venv/bin/python -I tools/delphi/disasm.py IniStuff      # a unit of Menu.exe, with names
.venv/bin/python -I tools/analysis/disasm.py orig/spel.dat 0x4773c0
```

## Pull requests

Keep them small. Say that an assistant helped, what you ran and what it printed. Do not upload the game's files or a compiler anywhere.
