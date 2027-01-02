# The port

Vakantie Racer as a program for today's computers, built from the source in `src/`. The plan is in [docs/PLAN.md](../docs/PLAN.md#the-port).

**The whole game works on Linux, on Windows and in a browser:** the menu, the players, the quick race and the vacation race with its prizes, with the keyboard, a gamepad, a joystick or a steering wheel. The Windows version was tried only under Wine so far, see [below](#windows).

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

The first command downloads SDL 3.4.22 and FreeType 2.14.1 and checks that they are the right files. You don't need the game for this. To start it you do: an installed copy of Vakantie Racer. You also need a graphics card with Vulkan and its 32-bit driver (on Ubuntu `mesa-vulkan-drivers:i386`, or the one of NVIDIA).

```sh
../build/port/vakantieracer --game /path/to/the/game
```

The folder can be one where the game is installed, or a copy of the CD's files with a folder `MenuData` in it. `Menu.exe` has to be there: the port takes the looks of the menu and its letters from it. The film at the start and the music of the races are on the CD; `--cd` says where its files are. P pauses a race, Esc asks whether you want to stop it, and Alt+Enter changes between the window and the whole screen. `--help` shows the options. The game's own folder is never written to. Without `--game` the port looks in the folder where it is itself. Settings, players, records and the log go to `~/.local/share/vakantieracer/save` (on Windows `%APPDATA%\vakantieracer\save`), and a file that is there comes before the one of the game. The first time, the port copies the players of the original (`SaveGame0.rcr` and so on) from the game's folder. The files are the same, so you can also copy them back.

`--only race` starts a race without the menu, on the stage that is in `game.ini`; `--only menu` is the menu alone. The options for tests below also start only a race.

## Original or enhanced

A race is drawn in the size of the window, and on a wide window it shows more at both sides, with the instruments at the right edge and the map at the left one. During a race **F5** goes to the look of 2000 and back. The choices are in the options of the menu, under "Weergave", "Gevorderd", on the page "Verbeterd":

| Choice | What it does |
|---|---|
| Verbeterd beeld | the picture has the size of the window. Off, it has the size that is chosen in the same window (640 by 480 at first) and the shape of 4 by 3, and nothing below counts |
| Breedbeeld | a wide window is filled |
| Scherpe texturen | smaller versions of the textures, and 16 times anisotropic filtering: the road and the walls stay sharp, and quiet, in the distance |
| Randen | as in the original, smooth (4 samples in each pixel), or extra smooth: that also smooths trees and fences, but draws the picture twice as wide and twice as high |
| Zicht | how much of the road is drawn: as in the original, 2 times or 4 times as far. Other cars appear at the distance of the original |

It starts with everything on, smooth edges and 2 times the view. Only the picture changes: with a clock that goes equally fast, a race was at the same place with each view. With "Verbeterd beeld" off the picture of a race was the same as before these choices were there, to the last pixel. The menu keeps its 4 by 3. The choices are in `window.ini`, in the folder with the settings.

For tests, `--hidden --size 1920x1080` draws as in a window of that size. Without `--size` a hidden race has the look of the original.

## Windows

The program for Windows is made on Linux, with MinGW-w64: the same compiler as for Linux, so that the game's code gets the same options and the maths of the x87 processor. On Ubuntu:

```sh
sudo apt install cmake g++-mingw-w64-i686-posix
cmake --preset windows
cmake --build --preset windows -j 8
```

That gives `../build/port-windows/vakantieracer.exe`, one file that needs nothing else. Put it in the folder where the game is installed, under another name than the files there, and open it. Or name the folder with `--game`. It needs a graphics card with Vulkan and the normal driver of its maker. It isn't signed, so Windows can warn you the first time.

The port uses its own headers for Windows and DirectX on Windows too, so both versions are the same program. Only where the files are, and how the program finds itself and the CD, is different.

What was tried, with Wine 9 on Linux: the tests; the same race next to the Linux version, with the same picture at the start; the same 53 screens of the menu that are [compared with the original](#the-menu); and from the menu into a race and back, with the program in a folder with an accent in its name. On GitHub the tests run on a real Windows, without a graphics card. Not tried: the game itself on a real Windows, its sound there, and a real controller.

## Build for a browser

You need [Emscripten](https://emscripten.org) 7.0.5. In this folder:

```sh
emcmake cmake -S . -B ../build/web -DCMAKE_BUILD_TYPE=Release
cmake --build ../build/web -j 8
ctest --test-dir ../build/web
python3 -m http.server --bind 127.0.0.1 --directory ../build/web/site 8000
```

Then open <http://127.0.0.1:8000> and choose your game: the folder where it is installed, the CD, or an image of the CD (`.iso`, or the `.bin` with the data). The page copies the files into the storage of your browser, about 250 MB, and sends nothing anywhere. Your players, settings and records are kept there too. `?options=--seed 1` behind the address gives the program the options of the other versions.

- `web/game.js` keeps the files, starts the game and does full screen. A page needs that file, `cd.js`, `savedgames.js`, `vakantieracer.js` and `vakantieracer.wasm`; the comment at the top says how. A page for everybody also has to show the credit and the licence, see [NOTICE.md](../NOTICE.md).
- `web/cd.js` reads the CD images.
- `web/savedgames.js` packs the saved games into a `.zip` file and reads them back. The files in it are the ones of the save folder, so they work in the other versions too.
- `web/index.html` is a bare page to try it with.
- The browser draws with WebGL 2 (`platform/renderer_web.cpp`).
- Alt+Enter is full screen here too. In Firefox and Safari Escape leaves full screen before the game gets it.

What differs from the other versions:

- A program in a browser can't wait: the browser calls it for each picture. So the loop of the race is cut into steps (`PortRunLoop`), and the pause, the question whether you want to stop, and the end of a race wait in steps of their own (`PortWaitFor`). While you look at another tab the race stands still.
- The menus for the makers of the game (`TWEAK_MODE` in `raser.ini`) are off, as they wait for keys everywhere.
- There is no x87 processor, so numbers are rounded differently and a race slowly drifts away from the same race on Linux.

What was tried, with the browsers of Playwright (Chromium, Firefox, WebKit) on Linux and without a graphics card: the tests; the film, a new player, a race, the pause, stopping and back to the menu; the results after a finish that was forced; reloading the page; sound in the menu and the race; images of a CD that were made from the files of the game; and twelve parts after each other, for the memory. The first picture of a race is the same as on Linux to the last pixel. With a clock that goes equally fast in both, and Linux without the x87, 0.1% of the picture clearly differs before the start and 1% after 600 pictures with the gas down. Not tried: a whole race, a real graphics card, a controller, Safari itself, and a phone.

## Gamepads, joysticks and wheels

Choose one under "Besturing" in the options. Connect it before the race starts.

| | Gamepad (Xbox names) | Joystick or wheel |
|---|---|---|
| Steer | left stick or cross | first axis, or the hat |
| Gas | right trigger, A or cross up | stick forward, or the gas pedal |
| Brake and reverse | left trigger, B or cross down | stick back, or the brake pedal |
| Turbo | X | button 1 |
| Horn | Y | button 2 |
| Handbrake | LB or RB | button 3 |

With "Gamepad" the game steers step by step, like with the keys, as in the original. Choose "Joystick" to steer as far as you push the stick; that also works with a gamepad, and "Instellen" then sets how strongly. With "Gamepad" and a real joystick, button 3 is the gas and button 4 the handbrake, as in the original.

Wheels differ in which axis is which pedal. The port takes axis 2 for the gas and 3 for the brake (counted from 0). If yours is different, make `controller.ini` in the folder with the settings:

```ini
[AXES]
STEER=0
GAS=2
BRAKE=3
```

With nothing connected the arrow keys, Ctrl, Alt and the space bar keep working. The original doesn't start the race then.

We tested this with controllers made in software: a gamepad, a joystick and a wheel each finished the first stage, and a gamepad that Linux showed like an Xbox 360 one did everything in the table except the horn. Nobody has tried it with a real one yet.

## The menu

`menu/` is `Menu.exe` written again in C++, after the Delphi source in `src/menu`. Nothing of the game is in it: the places of the buttons, their pictures, the two fonts and the small sounds are read from the player's own `Menu.exe`, and the texts from `menu.ini`, `static.ini` and `MenuCaps.ini`.

In the original, `VRacer.exe` starts the menu, then the race, then the menu again. The port does the same with itself: it starts once more for each part. They talk through the same files as in the original.

We went through the original under Wine and through the port with the same clicks, and compared 53 pictures of the screens. Apart from the edges of the letters they differ in what moves (the light bulbs, the pictures of the stages, the film, the wheel), the blue of selected text, and the window with the display settings, which has the colors of Windows itself. After four vacation races with made-up results the port had written the same `menu.ini`, `game.ini`, `raser.ini` and saved game as the original, apart from the prize of the wheel, which is a matter of luck. The five films of the winners were the same as what ffmpeg makes of them, in every picture. The sound is [below](#compare-with-the-original).

What differs on purpose:

- The help opens in front of the menu and has to be closed first, see [below](#the-help). In the original Windows shows it in a window of its own.
- The display settings have a third page, for [the enhanced picture](#original-or-enhanced).
- In the display settings there is one video card, "SDL", with all sizes. "3D kaart" in the options stays on, as the port doesn't draw in 256 colors.
- Closing the window stops the whole game. The player is saved.
- A damaged saved game is skipped; the original stops with an error.

### The help

The button Help shows the page about the screen you are on. The pages come from the game's own `VRacer.hlp`, a help file of Windows 95, which today's Windows can't open any more. `help_file.cpp` reads the parts of that format that this file uses; `help.cpp` shows them. The port looks for the file in the game's folder and then on the CD. Without it the button is gray, as in the original.

The arrow keys, Page Up, Page Down, Home, End and the mouse wheel move the page. "Help-onderwerpen" gives the list of all pages, from `VRacer.cnt`, and Esc closes the help.

All 24 pages of that list were opened, and the button was tried on each screen and popup that has one. The page of the main menu was compared with what the viewer of Wine shows when the original `Menu.exe` asks for it: the same text, pictures and columns. Which page belongs to which screen comes from the code of the original. That has two of them the wrong way around, and the port keeps that: after a quick race you get the page about the results of the vacation race, and after the vacation race the one about the quick race.

The bold letters are made from the normal ones, as `Menu.exe` has only those. The other help file on the CD, `LEESMIJ.HLP`, is not shown: no button of the menu opens it.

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

We put the sound next to recordings of the original under Wine, with Wine's log of every call to DirectSound:

- **The race**, on the first stage with opponents: as long as the cars stand still, the game asks for the same volume, side and pitch for each sound in both (the side of a car at most 3 of 10,000 apart). The music is as loud to within 1%. We also gave the 55,000 calls of the original to `mixer.cpp` and compared half seconds: both sides were nearly always within 0.3 dB. Two engines that play the same sound at nearly the same pitch make it louder or softer together, depending on a shift of a few milliseconds; there it was up to 1.5 dB.
- **The menu:** the music and its volume, and the sounds of the buttons in the part we compared, are the same. The original spreads some clicks over 50 ms, as it draws more slowly.
- **The film at the start**, next to what ffmpeg makes of it: the same, at 98% of the loudness.

What stays different: above 11,000 Hz the port lets through a little more hiss than Wine, as it makes the steps between samples in a simpler way, and it bends what gets too loud where Wine cuts it off. We don't know how Windows 98 sounded with a sound card of the time. The sound of a whole race, with police and traffic, was not compared.

Whole races were driven by a test driver: a few lines, not in the repository, that press the arrow keys to follow the lanes. It finished all six stages without opponents, traffic and police, and stages 0 and 4 with opponents. The clock ran 40 ms for each picture. The results are in `game.ini` after each race, and the results screen has the same parts in the same places as a picture of the original. 
The same driver played the vacation race through the real window, from the menu, against the four opponents but without traffic and police. It had to drive stages 3 and 4 again until it qualified, and won the last one; then came the winner's film, and the menu showed six finished stages. That was one saved player in two sittings. With traffic and police on, it finished stages 0 and 1.

A car can get stuck against another car or a sign, and then moves neither forward nor back. That is a bug of the original, and the port keeps it on purpose: see "A car that gets stuck" in [discoveries.md](../docs/research/discoveries.md).

## How it is put together

It is made like [the port of Grachten Racer](https://github.com/NL-Retro-Decomps/grachtenracer/tree/main/port), and some files come from there; they say so at the top.

The files in `src/` have to stay as they are for Visual C++ 6.0, so the port doesn't change them to suit itself. The build copies `src/spel` to a folder of its own and puts the files of `port/src/` on top. Always edit the files in `src/` or `port/src/`, not the copies in `build/`. Where one line is all that has to change, `patch_source` in `CMakeLists.txt` changes it in the copy. When that line changes in `src/`, CMake stops and says so.

| Folder | What is in it |
|---|---|
| `src/` | our versions of files of the game |
| `compat/vc6.h` | what the code expects of its old compiler: the `vector` of Visual C++ 6.0. Every file of the game gets it |
| `compat/linux/` | the part of Windows and DirectX that the game uses. We wrote these headers ourselves; nothing of Microsoft's is in them. The Windows version uses them too |
| `menu/` | the menu, see [above](#the-menu). `forms.cpp` reads the screens from `Menu.exe`, `controls.cpp` has the buttons and the other parts, `screens.cpp` and `results.cpp` have what each screen does, `help_file.cpp` and `help.cpp` are the help |
| `third_party/` | code of others: [what it is](third_party/README.md) |
| `platform/` | what does the work of Windows and DirectX: files, settings, the window and the keys, the controllers (`controller.cpp`), and the picture: `direct3d.cpp` puts everything in its place on the screen, `renderer.cpp` has the graphics card draw it, with the programs in `shaders/`, or `renderer_web.cpp` in a browser; `commands.cpp` keeps for both what has to be drawn, and `enhanced.cpp` has the choices for [the enhanced picture](#original-or-enhanced). `mixer.cpp` adds up the sounds; the game itself works out how loud each one is, from which side it comes and how high it sounds |
| `web/` | the browser version around the program, see [above](#build-for-a-browser) |
| `tests/` | tests of `platform/`, `menu/` and `web/`, without the game |
| `cmake/` | the copying and changing of `src/spel`, and the compiler for Windows |

Files with a version of their own, and why:

| File | Why |
|---|---|
| `engine/float_to_int.h` | the one piece of assembly in the game, in C++ |

One thing differs on purpose. When two cars hit each other, the original works with the height of a few vectors that it never set (`TurnVector` in `engine/obj_phys.cpp`), so with whatever was left in memory there. In our build with memory checks (GCC 11) that was a huge number, and the first bump threw the car off the road. In the port every vector starts at zero, so the height doesn't count. What the original finds there we don't know.

The DirectX headers only declare what the game uses. An interface such as `IDirect3DDevice2` has the methods that the game calls, in an order of our own, so these headers can't be used with the real DirectX.
