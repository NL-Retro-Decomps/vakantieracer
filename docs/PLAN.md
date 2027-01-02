# Plan

Where the project stands and what is next. History is in git.

## State

**Every function that counts matches, in all three programs: 4,804 functions, 839,184 bytes.** `data/matched.txt` lists them. The tag `1.0-matching` (1 January 2027) marks the 4,793 that were on the list then. Eleven functions of `spel.dat` were missing from it, because the tool that makes the list did not find them: five were in `src/` already, six were written after the tag.

- **`VRacer.exe`:** 6 functions.
- **`spel.dat`:** 4,090 functions.
- **`Menu.exe`:** 708 functions, in 69 units.
- **CI:** our own server builds and compares every pull request ([CI.md](CI.md)).
- **The site:** progress, scoreboard and claims at [vakantieracer.retrodecomps.nl](https://vakantieracer.retrodecomps.nl), updated by every build of `main`.
- **Port:** the menu and the races work on Linux ([port/README.md](../port/README.md)).
- **Research:** the driving, the race, the AI racers, the police, the traffic, the trailers and the file formats are described in `docs/reference/`, which helps to name what is in `src/`.

A match says that our source compiles to the same code. It does not say that the original source looked like ours: most names are ours, and where the form is a guess a comment says so. The programs that we build are not compared as a whole. They link with nothing missing. Our `spel.dat` runs the race under Wine, and our `VRacer.exe` starts the menu. Our `Menu.exe` was not tried: the forms are not in it, and DelphiX's `DIB` has only its declarations.

## What is left

1. **Keep it at 100%.** CI fails when a function gets worse.
2. **Names.** Replace `g_unk0x…` and `m_unk0x…` by what the variable does, where the code or a capture shows it.
3. **The questions** in [open-questions.md](research/open-questions.md), and those about `Menu.exe` below.
4. **The port**, see below.

## The port

It is made like [Grachten Racer's](https://github.com/NL-Retro-Decomps/grachtenracer/tree/main/port). `src/` stays as it is and keeps matching; what has to differ is in `port/`.

| Subject | Decision |
|---|---|
| Code | The files of `src/spel` as they are. The build copies them, puts the port's own versions on top and changes single lines in the copy |
| Build | CMake, with GCC; for Windows with MinGW-w64, which is GCC too; for the browser with Emscripten |
| Libraries | SDL3 for the window, the input and the sound; SDL_GPU for the picture, and WebGL 2 in a browser |
| Where the game ends | The game draws through DirectDraw and Direct3D 5, and reads keys and plays sounds through DirectInput and DirectSound. The port has its own classes behind those interfaces, with only the methods that the game calls |
| Menu | `Menu.exe` is Delphi. The port has its menu written again in C++, after `src/menu`, which also suits a browser. What the screens look like comes from the player's own `Menu.exe` |
| Program type | 32-bit with the maths of the x87 processor; the browser has no x87 |
| Game files | The player's own. Nothing of the game is distributed |

The steps:

1. **Done:** everything compiles.
2. **Done:** it starts, reads the game's files and settings, and writes the same log as the original until the race begins, without a picture ([how that was compared](../port/README.md#compare-with-the-original)).
3. **Done:** the picture and the keys. Every stage can be driven on.
4. **Done:** the sound, and a whole race on every stage ([what was compared with the original](../port/README.md#compare-with-the-original)).
5. **Done:** the menu ([what was compared with the original](../port/README.md#the-menu)), with its help file.
6. Windows: it builds and works under Wine ([what was tried](../port/README.md#windows)). Still to do: a real Windows.
7. The browser: it works in Chromium, Firefox and WebKit ([what was tried](../port/README.md#build-for-a-browser)). Still to do: a page for players, and trying it with a real graphics card and a controller.

## Menu.exe

What helps to read it:

- The optimizer was off, so the code follows the source line by line.
- The program keeps the names of classes and of event handlers. `tools/delphi/disasm.py UNIT` shows a unit with its classes and all names that are known.
- The forms are in the program. `tools/research/dfm.py` writes them as text, and `data/menu_handlers.tsv` has the address of every event handler.
- Assertions keep the name and the line number of the source file.

What is open:

1. The game's `DIB` differs from the DelphiX we have. Davilex may have added to it ([COMPILER.md](COMPILER.md#delphix)). An older DelphiX would tell.
2. `unit_0045b77c` has one function, 224 bytes, that draws a `TDIB`. It is written, but the name of the unit is not known. Only `DIB` calls it. By the order of the units it is `DXUtils` or a neighbour (LIKELY), so it belongs to the same question.

## Decisions

- All three programs count towards 100%, weighted by bytes.
- Code of Microsoft, Borland and third parties whose source is available does not count. Davilex's script engine and input library do. `DIB`, `DXClass` and `DXSounds` in `Menu.exe` are DelphiX's, so they do not.
- The port is built from `src/`, not from a separate engine.
