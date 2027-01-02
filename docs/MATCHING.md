# Matching a function

[How matching works](https://github.com/NL-Retro-Decomps/.github/blob/main/docs/HOW-MATCHING-WORKS.md) explains the idea, and the [worked example](EXAMPLE.md) follows one function from the first attempt to a match. Most of this page is about the C++ programs; [Menu.exe](#menuexe) is at the end.

## The function lists

`data/spel.csv` and `data/vracer.csv` list every function: address, size, region, and the original source file where a path in the program gives it away. Only region `game` counts. `tools/inventory.py` writes them. For the game's functions there is more:

- `near`: without a source file, the known files before and after the function. The linker kept each file together, so it is in one of the two or in a file between them.
- `calls`: how many other functions of the game it calls.
- `twin`: an earlier function with the same code, apart from addresses. Match one and the others follow. The groups of a hundred and more are small functions that the compiler made to set up global variables; they come along when those variables are written.
- `suggested` and `purpose`: from `data/spel_names.txt`, which is written by hand. The purpose comes from our research in `docs/reference/`. A name with origin `game` is printed by the program, the others are ours. When you learn what a function does, add it there.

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
- `FatalError` gets the path and the line of the original source. Write both out, as `gm_clock.cpp` does: `__LINE__` would change with every edit.
- Define a variable instead of declaring it `extern`: `reccmp` only knows variables that exist in our build.
- `// SYNTHETIC: SPEL 0x...` with `// $CRT_CPP_Initializer` below it gives a start-up function to a file. For the pair at the end of each file that includes `<string>` ([COMPILER.md](COMPILER.md)), `reccmp` takes the file of the first function behind it, usually the next file, unless an annotation says otherwise. So put the annotation in the file that the function is from, and do that for the whole row of files: else the next one is taken already. All these pairs have the same code. A file can also have several start-up functions with the same code, for example for two global objects of the same class. Annotate all of them: `reccmp` pairs them in order, and pairs none if the numbers differ.
- Unknown members are called `m_unk0x<offset>` and unknown globals `g_unk0x<address>`. Add a comment when a name is a guess.

## Compare

```sh
.venv/bin/python -I tools/build/build.py                            # tools/check.sh runs it for you
tools/reccmp.sh spel --verbose 0x4773c0
```

A line with `-` is the original, a line with `+` is ours. The build fails when something is declared and used but not written.

- Look at constants too. A comparison that skips addresses also skips the constants that are read from memory.
- `effective` means that only registers or the order differ. It does not count as a match.
- When the instructions are right but the shape is not, try another form of the same source: `else` against an early `return`, `break` against `return`, a temporary more or less. [COMPILER.md](COMPILER.md) lists what helped.

## Addresses are not numbers

`return (void*)0x54cb8e;` scores 100%, but it only works in the original program: in ours, and in a port, something else is at that address. The lint refuses it. Write what is there:

- **A variable:** define it with `// GLOBAL: SPEL 0x...`, and take its address.
- **The table of a class** (`*(int*)this = 0x4e0404;`): this is a constructor. Write the class with virtual functions.
- **A function:** declare it and use its name.

A number that only looks like an address, such as a colour, can go in `tools/lint_allowed.txt`. Ask a maintainer.

## Fragile functions

```sh
python3 -I tools/fragile.py                 # which fragile functions your changes reach
```

Some functions match, but stop matching when a file they include only gets a new declaration, such as a class that nothing in them uses (CONFIRMED by adding such declarations to every file). `data/fragile.txt` lists them. A pull request that changes such a file gets a comment, and when the build says that one got worse, it adds `(fragile: ...)`.

When that happens, look at your new declarations, not at the function. This helped before:

- a header of its own for a new class, so that fewer files include it
- a function outside the class in place of a new member
- merging in another order, when two pull requests only fail together

The list comes from `python3 -I tools/fragile.py --measure`, and only has what its experiments found: a function that is not in it can be fragile too. A maintainer runs it again now and then.

## Finish

`tools/check.sh` prints `NEW` for each new match and fails with `LOST` when an old one broke. After the merge CI records the new ones in `data/matched.txt` and the README; a maintainer can do it by hand with `tools/check.sh --update`.

## Menu.exe

One file per unit in `src/menu`, with the unit's own name. The program itself is `Menu.dpr`. `data/menu.csv` has the unit of each function. Files have Windows line endings.

```pascal
// FUNCTION: MENU 0x0047ae10
function GetDisplayMode(Index: Integer): TDisplayModeInfo;
```

```sh
.venv/bin/python -I tools/delphi/disasm.py IniStuff      # read a unit, with the names that are known
.venv/bin/python -I tools/delphi/compare.py              # the score of every function
.venv/bin/python -I tools/delphi/compare.py 0x47ae10     # where one differs
```

- Everything has to be equal: the instructions, which routine, class or type is used, the text of strings and the contents of a constant. A variable without a value has to be the same one everywhere.
- **Lines that start with `//` are ours.** The tool leaves them out before it compiles, because an assertion stores its line number. Use `//` lines for annotations and comments, and blank lines to put an `Assert` on its line.
- Delphi leaves out what nothing uses, so the tool takes the address of every annotated routine. It cannot do that for one that is overloaded or not visible outside its unit. Give those a statement that uses them, below the address: `// KEEP: Debug.InProc('', []);`
- Every class in the interface is compared too: the size of an object, the parent, where its strings are and the virtual methods. That finds a field you missed, which the code alone does not show.
- A unit can need another one that is not written yet. Give that one an interface with empty routines, start it with `DECLARATIONS ONLY`, and put `// STUB: MENU 0x...` above each routine. A stub has a name in the comparison but never counts as matched. `DIB.pas` is an example.
- Davilex's own components, such as `DaviWave`, were in `d:\entertainmentlib`, not with the menu. Start such a unit with `// FOLDER: d:\entertainmentlib`, because an assertion stores the path too. `RacerAnimatedImage` was in `d:\avak\components`.
- Put `// FUNCTION:` above `initialization` and `finalization` too when they have code.
- `call unknown 0x...` is a routine without a name in `data/menu.csv`. If it is Borland's, add a call to it to `tools/delphi/borland.dpr` and run `tools/delphi/inventory.py`.

What the code tells about the source:

| In the code | In the source |
|---|---|
| `@LStrAddRef` at the start | a string parameter without `const` |
| the result goes straight into the last argument | a function that returns a string |
| `@LStrLAsg` / `@LStrAsg` | a string is assigned to a local variable / to something else |
| for two string arguments, `edx` is loaded before `ecx` from the second use of a text on | that text is a named constant; for a text written out in the call, `ecx` comes first |
| `mov eax, [x]` and then `mov eax, [eax]` for a variable | the variable is in another unit |
| parameters in `eax`, `edx`, `ecx`, then the stack | that is their order; an open array takes two places |

## Bugs of the original

Keep them, with a comment. `ReadMenuExitCode` in `VRacer.exe` forgets the first argument of a `sprintf`.
