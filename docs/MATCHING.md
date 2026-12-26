# Matching a function

[How matching works](https://github.com/NL-Retro-Decomps/.github/blob/main/docs/HOW-MATCHING-WORKS.md) explains the idea. This page is about the C++ programs; for `Menu.exe` see [PLAN.md](PLAN.md#menuexe).

## The function lists

`data/spel.csv` and `data/vracer.csv` list every function: address, size, region, and the original source file where a path in the program gives it away. Only region `game` counts. `tools/inventory.py` writes them.

The lists come from following the code. If you find a function that is missing or has the wrong size, fix the tool, not the list.

## Where code goes

`src/spel/` follows the original source files, in lower case: `engine/cam_main.cpp` for `RED\Engine\prog\cam_main.cpp`. `data/spel_source_files.txt` gives the address range of each. A function between two ranges can belong to either: say so in a comment.

## Annotations

`reccmp` reads the address from the line above a function or a variable:

```cpp
// GLOBAL: SPEL 0x00565aec
int g_chunkCount;

// FUNCTION: SPEL 0x004773c0
int ChunkDistance(int a, int b)
```

- The targets are `SPEL` and `VRACER`.
- Define a variable instead of declaring it `extern`: `reccmp` only knows variables that exist in our build.
- Unknown members are called `m_unk0x<offset>` and unknown globals `g_unk0x<address>`. Add a comment when a name is a guess.

## Compare

```sh
.venv/bin/python -I tools/build/build.py                            # tools/check.sh runs it for you
tools/reccmp.sh spel --verbose 0x4773c0
```

A line with `-` is the original, a line with `+` is ours. Our build links with `/FORCE:UNRESOLVED`, so code that calls functions nobody has written yet still compares.

- Look at constants too. A comparison that skips addresses also skips the constants that are read from memory.
- `effective` means that only registers or the order differ. It does not count as a match.
- When the instructions are right but the shape is not, try another form of the same source: `else` against an early `return`, `break` against `return`, a temporary more or less. [COMPILER.md](COMPILER.md) lists what helped.

## Finish

`tools/check.sh` prints `NEW` for each new match and fails with `LOST` when an old one broke. `tools/check.sh --update` records the new ones in `data/matched.txt` and the README.

## Bugs of the original

Keep them, with a comment. `ReadMenuExitCode` in `VRacer.exe` forgets the first argument of a `sprintf`.
