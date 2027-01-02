# The port

Vakantie Racer as a program for today's computers, built from the source in `src/`. The plan is in [docs/PLAN.md](../docs/PLAN.md#the-port).

**You can drive a race, but there is no menu yet.** The program shows a stage and you race on it with the keyboard. After the finish you see the results, and then it stops.

Please open an issue before you start on a part of it, so that two people don't make the same one.

## Build on Linux

You need CMake 3.24 or newer, a compiler for 32-bit programs, and the 32-bit files for windows and sound. On Ubuntu:

```sh
sudo dpkg --add-architecture i386
sudo apt update
sudo apt install cmake g++-multilib pkg-config libx11-dev:i386 libxext-dev:i386 libxcursor-dev:i386 \
    libxi-dev:i386 libxfixes-dev:i386 libxrandr-dev:i386 libxss-dev:i386 libasound2-dev:i386 \
    libpulse-dev libpulse0:i386
```

Look at what `apt` wants to remove before you say yes. Then, in this folder:

```sh
cmake --preset linux
cmake --build --preset linux -j 8
ctest --preset linux
```

The first command downloads SDL 3.4.22 and checks that it is the right file. You don't need the game for this. To start it you do: an installed copy of Vakantie Racer. You also need a graphics card with Vulkan and its 32-bit driver (on Ubuntu `mesa-vulkan-drivers:i386`, or the one of NVIDIA).

```sh
../build/port/vakantieracer --game /path/to/the/game
```

It starts on the stage that is in the game's `game.ini`. The keys are those of the game's settings. P pauses, Esc asks whether you want to stop, and Alt+Enter changes between the window and the whole screen. `--help` shows the options. The game's own folder is never written to. Settings, records and the log go to `~/.local/share/vakantieracer/save`, and a file that is there comes before the one of the game.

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

For the picture, `--hidden` draws without a window and `--screenshot` saves the last picture of `--frames`:

```sh
../build/port/vakantieracer --game /path/to/the/game --seed 1 --hidden --hold Up --frames 1200 --screenshot picture.bmp
```

On the first stage we put such a picture next to one of the original under Wine, both at the start of the race. The colors of nine places differed by at most 5 of 255. The port draws with 8 bits for each color, the original with 5 or 6.

The sound can be written to a file instead of played: 32-bit floats, left and right in turns, 48,000 a second.

```sh
SDL_AUDIO_DRIVER=disk SDL_AUDIO_DISK_OUTPUT_FILE=sound.raw ../build/port/vakantieracer --game /path/to/the/game --hidden --hold Up --frames 1500
```

In such a file the music starts with the race, and it is as loud as the game's setting says. We have not put it next to a recording of the original.

Whole races were driven by a test driver: a few lines, not in the repository, that press the arrow keys to follow the lanes. It finished all six stages without opponents, traffic and police, and stages 0 and 4 with opponents. The clock ran 40 ms for each picture. The results are in `game.ini` after each race, and the results screen has the same parts in the same places as a picture of the original. With traffic and police on, it drove 9,000 pictures on stages 0 and 4, but not to the finish.

## How it is put together

It is made like [the port of Grachten Racer](https://github.com/NL-Retro-Decomps/grachtenracer/tree/main/port), and some files come from there; they say so at the top.

The files in `src/` have to stay as they are for Visual C++ 6.0, so the port doesn't change them to suit itself. The build copies `src/spel` to a folder of its own and puts the files of `port/src/` on top. Always edit the files in `src/` or `port/src/`, not the copies in `build/`. Where one line is all that has to change, `patch_source` in `CMakeLists.txt` changes it in the copy. When that line changes in `src/`, CMake stops and says so.

| Folder | What is in it |
|---|---|
| `src/` | our versions of files of the game |
| `compat/vc6.h` | what the code expects of its old compiler: the `vector` of Visual C++ 6.0. Every file of the game gets it |
| `compat/linux/` | the part of Windows and DirectX that the game uses. We wrote these headers ourselves; nothing of Microsoft's is in them |
| `platform/` | what does the work of Windows and DirectX: files, settings, the window and the keys, and the picture: `direct3d.cpp` puts everything in its place on the screen, `renderer.cpp` has the graphics card draw it, with the programs in `shaders/`. `mixer.cpp` adds up the sounds; the game itself works out how loud each one is, from which side it comes and how high it sounds |
| `tests/` | tests of `platform/`, without the game |
| `cmake/` | the copying and changing of `src/spel` |

Files with a version of their own, and why:

| File | Why |
|---|---|
| `engine/float_to_int.h` | the one piece of assembly in the game, in C++ |

One thing differs on purpose. When two cars hit each other, the original works with the height of a few vectors that it never set (`TurnVector` in `engine/obj_phys.cpp`), so with whatever was left in memory there. In our build with memory checks (GCC 11) that was a huge number, and the first bump threw the car off the road. In the port every vector starts at zero, so the height doesn't count. What the original finds there we don't know.

The DirectX headers only declare what the game uses. An interface such as `IDirect3DDevice2` has the methods that the game calls, in an order of our own, so these headers can't be used with the real DirectX.
