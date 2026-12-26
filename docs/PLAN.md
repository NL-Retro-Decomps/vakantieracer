# Plan

Where the project stands and what is next. History is in git.

## State

- **`VRacer.exe`:** finished. Its six functions and its variables match.
- **`spel.dat`:** the build and the comparison work, and the first functions match. `data/matched.txt` lists them.
- **`Menu.exe`:** the compiler and its settings are known, the functions are listed by unit, and the first unit, `DisplayModeUtils`, matches.
- **Port:** not started.
- **Research:** the driving, the race, the AI racers, the police, the traffic, the trailers and the file formats are described in `docs/reference/`, so much of `spel.dat` can be named while it is being matched.

## What is left

1. **`spel.dat`:** about 4,000 functions. The functions described in `docs/reference/` are a good start, because their purpose is known. A2 Racer II's source helps for the files that both games have; it was built with Visual C++ 5.0, so expect differences.
2. **CI:** build and compare every pull request on our own server, as Grachten Racer does.
3. **The site:** progress, scoreboard and claims at vakantieracer.retrodecomps.nl.
4. **`Menu.exe`**, below.
5. **The port.**

## Menu.exe

`data/menu.csv` has 735 functions to write, in 73 units. What helps:

- The optimizer was off, so the code follows the source line by line.
- The forms are in the program. `tools/research/dfm.py` writes them as text, and `data/menu_handlers.tsv` has the address of every event handler.
- Assertions keep the name and the line number of the source file.

What is open:

1. Eighteen of those units have no name in the list yet and are called `unit_<address>`. Their names are among those in the program's unit list; the strings in them give good hints.
2. Most units use other units of Davilex. Those have to exist, at least their interface, before such a unit compiles. Starting at the bottom works best: units that only use Borland's.
3. A few small functions in nameless units may still be Borland's.
4. The game's `DIB` differs from the DelphiX we have. Davilex may have added to it ([COMPILER.md](COMPILER.md#delphix)).

## Decisions

- All three programs count towards 100%, weighted by bytes.
- Code of Microsoft, Borland and third parties whose source is available does not count. Davilex's script engine and input library do. `DIB` and `unit_00465114` in `Menu.exe` are DelphiX's, so they do not.
- The port is built from `src/`, not from a separate engine.
