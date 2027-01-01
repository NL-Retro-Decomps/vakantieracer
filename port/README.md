# The port

Vakantie Racer as a program for today's computers, built from the source in `src/`. The plan is in [docs/PLAN.md](../docs/PLAN.md#the-port).

**You can't play it yet.** All of `src/spel`, the race, compiles with today's GCC into a library. There is no program yet: the linker still misses 91 functions and constants of Windows and DirectX, which the port has to provide.

Please open an issue before you start on a part of it, so that two people don't make the same one.

## Build on Linux

You need CMake 3.24 or newer and a compiler for 32-bit programs (on Ubuntu `cmake` and `g++-multilib`). In this folder:

```sh
cmake --preset linux
cmake --build --preset linux -j 8
```

You don't need the game for this.

## How it is put together

It is made like [the port of Grachten Racer](https://github.com/NL-Retro-Decomps/grachtenracer/tree/main/port), and some files come from there; they say so at the top.

The files in `src/` have to stay as they are for Visual C++ 6.0, so the port doesn't change them to suit itself. The build copies `src/spel` to a folder of its own and puts the files of `port/src/` on top. Always edit the files in `src/` or `port/src/`, not the copies in `build/`. Where one line is all that has to change, `patch_source` in `CMakeLists.txt` changes it in the copy. When that line changes in `src/`, CMake stops and says so.

| Folder | What is in it |
|---|---|
| `src/` | our versions of files of the game |
| `compat/vc6.h` | what the code expects of its old compiler: the `vector` of Visual C++ 6.0. Every file of the game gets it |
| `compat/linux/` | the part of Windows and DirectX that the game uses. We wrote these headers ourselves; nothing of Microsoft's is in them |
| `cmake/` | the copying and changing of `src/spel` |

Files with a version of their own, and why:

| File | Why |
|---|---|
| `engine/float_to_int.h` | the one piece of assembly in the game, in C++ |

The DirectX headers only declare what the game uses. An interface such as `IDirect3DDevice2` has the methods that the game calls, in an order of our own, so these headers can't be used with the real DirectX.
