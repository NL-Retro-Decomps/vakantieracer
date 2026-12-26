# Plan

Where the project stands and what is next. History is in git.

## State

- **`VRacer.exe`:** finished. Its six functions and its variables match.
- **`spel.dat`:** the build and the comparison work, and the first functions match. `data/matched.txt` lists them.
- **`Menu.exe`:** the compiler is known and the functions are listed. There is no comparison yet.
- **Port:** not started.
- **Research:** the driving, the race, the AI racers, the police, the traffic, the trailers and the file formats are described in `docs/reference/`, so much of `spel.dat` can be named while it is being matched.

## What is left

1. **`spel.dat`:** about 4,000 functions. The functions described in `docs/reference/` are a good start, because their purpose is known. A2 Racer II's source helps for the files that both games have; it was built with Visual C++ 5.0, so expect differences.
2. **CI:** build and compare every pull request on our own server, as Grachten Racer does.
3. **The site:** progress, scoreboard and claims at vakantieracer.retrodecomps.nl.
4. **`Menu.exe`**, below.
5. **The port.**

## Menu.exe

`data/menu.csv` has the functions that are not Borland's. The list is a first version: it still includes third-party units, and a function that nothing refers to is missing.

1. Tell Davilex's units from third-party ones. The unit names suggest that `DIB`, `DXClass`, `DXSounds`, `DXUtils`, `DXConsts`, `DXTypes`, `Wave`, `DirectX` and `DirectSound` come from a DirectX package for Delphi (LIKELY, by name only). Third-party units whose source we can get do not count.
2. Give every function its unit. Delphi links units one after another, and the program lists their names.
3. Write the comparison: compile a unit, read the addresses from the `.map` file, and compare with the original. `tools/delphi/inventory.py` already compares Borland's functions that way.
4. Find the compiler options with a few small functions. Davilex linked Borland's debug units, so the optimizer may have been off for their own code too (SPECULATIVE).

## Decisions

- All three programs count towards 100%, weighted by bytes.
- Code of Microsoft, Borland and third parties whose source is available does not count. Davilex's script engine and input library do.
- The port is built from `src/`, not from a separate engine.
