# Plan

Where the project stands and what is next. History is in git.

## State

- **`VRacer.exe`:** finished. Its six functions and its variables match.
- **`spel.dat`:** the build and the comparison work, and the first functions match. `data/matched.txt` lists them.
- **`Menu.exe`:** the compiler and its settings are known, the functions are listed by unit, and all but 8 functions match.
- **CI:** our own server builds and compares every pull request ([CI.md](CI.md)).
- **The site:** progress, scoreboard and claims at [vakantieracer.retrodecomps.nl](https://vakantieracer.retrodecomps.nl), updated by every build of `main`.
- **Port:** not started.
- **Research:** the driving, the race, the AI racers, the police, the traffic, the trailers and the file formats are described in `docs/reference/`, so much of `spel.dat` can be named while it is being matched.

## What is left

1. **`spel.dat`:** about 4,000 functions. `data/spel_names.txt` has the purpose of 363 of them, and `tools/starters.py` lists good ones to start with. A2 Racer II's source helps for the files that both games have; it was built with Visual C++ 5.0, so expect differences.
2. **`Menu.exe`**, below.
3. **The port.**

## Menu.exe

`data/menu.csv` has 709 functions to write, in 69 units. What helps:

- The optimizer was off, so the code follows the source line by line.
- The program keeps the names of classes and of event handlers. `tools/delphi/disasm.py UNIT` shows a unit with its classes and all names that are known.
- The forms are in the program. `tools/research/dfm.py` writes them as text, and `data/menu_handlers.tsv` has the address of every event handler.
- Assertions keep the name and the line number of the source file.

What is next and what is open:

1. What is left needs a change in `tools/` first. `RacerAnimatedImage` was in a third folder, `d:\avak\components`, which `compare.py` does not know; the one function of it with assertions waits for that. The program itself, `Menu.dpr`, is not a unit, and `compare.py` only compiles units. `data/menu.csv` has the start of `TfrmMain.FormCreate` at 0x48d884, where the names of two window classes are; the code starts at 0x48d89c.
2. The game's `DIB` differs from the DelphiX we have. Davilex may have added to it ([COMPILER.md](COMPILER.md#delphix)). An older DelphiX would tell.
3. `unit_0045b77c` has one function, 224 bytes, that draws a `TDIB`. It is written, but the name of the unit is not known. Only `DIB` calls it. By the order of the units it is `DXUtils` or a neighbour (LIKELY), so it belongs to the same question.

## Decisions

- All three programs count towards 100%, weighted by bytes.
- Code of Microsoft, Borland and third parties whose source is available does not count. Davilex's script engine and input library do. `DIB`, `DXClass` and `DXSounds` in `Menu.exe` are DelphiX's, so they do not.
- The port is built from `src/`, not from a separate engine.
