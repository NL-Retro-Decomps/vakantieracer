# The port

Vakantie Racer as a program for today's computers, built from the source in `src/`. The plan is in [docs/PLAN.md](../docs/PLAN.md#the-port).

**You can't play it yet.** The program starts, loads a stage and runs the race, but there is no picture, no sound, and it doesn't read the keyboard.

Please open an issue before you start on a part of it, so that two people don't make the same one.

## Build on Linux

You need CMake 3.24 or newer and a compiler for 32-bit programs (on Ubuntu `cmake` and `g++-multilib`). In this folder:

```sh
cmake --preset linux
cmake --build --preset linux -j 8
ctest --preset linux
```

You don't need the game for this. To start it you do: an installed copy of Vakantie Racer.

```sh
../build/port/vakantieracer --game /path/to/the/game --frames 300
```

Without a window it can only be stopped with Ctrl+C, or by itself after a number of pictures (`--frames`). `--help` shows the other options. The game's own folder is never written to. Settings, records and the log go to `~/.local/share/vakantieracer/save`, and a file that is there comes before the one of the game.

## Compare with the original

With `DEBUGON=1` in `raser.ini`, both the original and the port write what they do in `debug.txt`. The game starts its random numbers with the time in seconds, so a race goes the same when the port gets the second in which the original started:

```sh
../build/port/vakantieracer --game /path/to/the/game --frames 3 --seed $(date -d '2027-01-01 23:41:38' +%s)
```

On the first stage, two recordings of the original under Wine and the port's log were the same from the start to the first picture of the race, about 76,800 lines. That includes every file and every place and choice of the other cars. What differed:

- the names and sizes of the computer, its screen modes, its 3D and its sound drivers, and addresses in memory;
- the last digit of some numbers, because Visual C++ rounds a 5 up when it prints and today's C library doesn't;
- the music: each race plays the piece after the last one.

After the first picture the time between two pictures counts too, so from there on the logs can't be compared this way.

## How it is put together

It is made like [the port of Grachten Racer](https://github.com/NL-Retro-Decomps/grachtenracer/tree/main/port), and some files come from there; they say so at the top.

The files in `src/` have to stay as they are for Visual C++ 6.0, so the port doesn't change them to suit itself. The build copies `src/spel` to a folder of its own and puts the files of `port/src/` on top. Always edit the files in `src/` or `port/src/`, not the copies in `build/`. Where one line is all that has to change, `patch_source` in `CMakeLists.txt` changes it in the copy. When that line changes in `src/`, CMake stops and says so.

| Folder | What is in it |
|---|---|
| `src/` | our versions of files of the game |
| `compat/vc6.h` | what the code expects of its old compiler: the `vector` of Visual C++ 6.0. Every file of the game gets it |
| `compat/linux/` | the part of Windows and DirectX that the game uses. We wrote these headers ourselves; nothing of Microsoft's is in them |
| `platform/` | what does the work of Windows and DirectX: files, settings, messages, pictures in memory |
| `tests/` | tests of `platform/`, without the game |
| `cmake/` | the copying and changing of `src/spel` |

Files with a version of their own, and why:

| File | Why |
|---|---|
| `engine/float_to_int.h` | the one piece of assembly in the game, in C++ |

The DirectX headers only declare what the game uses. An interface such as `IDirect3DDevice2` has the methods that the game calls, in an order of our own, so these headers can't be used with the real DirectX.
