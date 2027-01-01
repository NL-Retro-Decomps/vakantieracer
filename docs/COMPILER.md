# The compilers

| Program | Compiler | Status |
|---|---|---|
| `spel.dat`, `VRacer.exe` | Visual C++ 6.0 with Service Pack 3 | CONFIRMED: functions match |
| `Menu.exe` | Borland Delphi 5, without the update pack | CONFIRMED: functions match, and Borland's units are the same |

None of them is included here.

## Visual C++ 6.0 SP3

The Rich header of a program lists the build number of the compiler behind each object. In both programs the game's C++ has 8447, the runtime 8168, the assembler 7299 and the linker 8034. A test program built with SP3 has the same four numbers. The release version gives 8168 for C++, and Service Pack 4 gives 8799.

### Set-up

You need the Visual C++ 6.0 Professional or Enterprise CD (the Standard edition cannot optimize) and the Visual Studio 6.0 Service Pack 3 CD, the English one. No installation is needed:

1. Copy `VC98` and `COMMON` from the Visual C++ CD to `toolchain/vs6sp3/`.
2. Copy the service pack's `VC98` over it: `python3 -I tools/build/overlay.py <SP3>/enu/vc98 toolchain/vs6sp3/VC98`.
3. Copy the service pack's `enu/os/system/msvcep.dll` to `toolchain/vs6sp3/VC98/BIN/C2.DLL`. That is the optimizing back end.
4. The CD stores six C++ standard library headers under 8.3 short names (which the installer normally copies to their long names). In `toolchain/vs6sp3/VC98/INCLUDE/`, copy them to their long names (the short names may be lowercase on your copy):
   ```sh
   cp ALGRITHM algorithm
   cp XCEPTION exception
   cp FCTIONAL functional
   cp STDXCEPT stdexcept
   cp STREAMBF streambuf
   cp STRSTREM strstream
   ```

`tools/setup.sh` checks the result. `tools/build/msvc.sh CL ...` runs the compiler under Wine.

### Options

`cl /O2 /ML /GX`

| Option | Evidence |
|---|---|
| `/O2` | CONFIRMED for the functions that match. `/O1`, `/Od` and `/O2 /Oy-` give other code for them; `/Ox` gives the same, so it is not ruled out |
| `/Ox /Gy` for `src/spel/game` | CONFIRMED that `D:\Work\RED\Game\prog` was compiled without `/GF`, the part of `/O2` that keeps one copy of equal strings: `spel.dat` has the path of `Gm_ini.cpp` 25 times and that of `Ev_main.cpp` 24 times, as often as our source uses them, and `LoadRecords` (0x436550) uses four copies of `BEST TIMES`. The paths of the libraries (`dx3d`, `dxdraw`, `sound_lib`, `InputLib`, `Engine`) are there once per file, or twice. The option also changes code: five functions match only this way. SPECULATIVE: that the option was `/Ox`, and whether it had `/Gy`. We use `/Gy` because reccmp needs it to pair the start-up functions. `OPTIMIZE` in `tools/build/build.py` has the folders |
| `/Ob2` for `RED\Engine\prog` and `davi_script` | STRONGLY SUPPORTED: a start-up function there has the constructor, the call of `atexit` and the guard of a template's static member in one piece (0x476980, 0x4a0f20), and in `src/spel/game` each is a function. Of the options we tried only `/Ob2` does that; it copies functions into a caller without `inline`. `Object3d.cpp` and what follows it are from another library, without `/Ob2`. It does not copy a function above a certain size, so how a small function is written can decide whether its caller matches (`ClipStep`, 0x47df10), and a function it should have copied but that the original calls may be in another file (`ReadType`, called in 0x4afd10). `obj_main.cpp` needs `#pragma auto_inline(off)` below its variables as well: its start-up functions (0x472e30, 0x472e70) are in one piece, but `Object::Draw` and `Object::UpdateColor` call three small functions that `/Ob2` copies. With both everything in the file matches; that the original had the pragma is SPECULATIVE. |
| no `/G6` | CONFIRMED: `/G6` breaks `ChunkDistance` (`spel.dat` 0x4773c0) and `Road::GetRecord` (0x47b9f0) |
| `/ML` | CONFIRMED: 342 blocks of `LIBC.LIB` are in `spel.dat` and 90 in `VRacer.exe`; of the multithreaded `LIBCMT.LIB` 253 and 59 |
| `/GX` | CONFIRMED: functions with exception handling code match, such as `CHudPropString::Layout` (0x468b00) |
| no `/GR` | CONFIRMED: with `/GR` the compiler puts a pointer to type information before each vtable. Of the 137 vtables in `src/spel` 14 have one, all of classes of Microsoft's library; none of Davilex's classes has it |

### The order of linking

`tools/build/build.py` links the files of a program in the order that they have in the original, which it takes from the addresses in `src/`. CONFIRMED for `spel.dat`: its table of start-up functions has 143 of our files, each in one piece and in that order.

The order matters when the program runs, because the global objects are made in it. In alphabetical order `spel.dat` stops before its first line of `debug.txt`: a log copies a stream that is not there yet. Linked like the original it starts under Wine and drives a race.

### What we learned about its output

- **The order of globals.** Globals that are explicitly set to zero lie in memory in the order of the source. Without the initializer the compiler picks another order. `VRacer.exe` has the order of the source, including 856 bytes that nothing uses (`src/vracer/main.cpp`).
- **`return` in an `else`.** `if (x) { ... } else return 0;` followed by other `return 0;` lines makes them share one exit. With `if (!x) return 0;` at the top each gets its own (`WinMain`, `VRacer.exe` 0x401250).
- **`break` or `return 0` in a `switch`.** When every case ends in `break` and `return 0` follows the `switch`, the zero is loaded after the registers are restored (`WndProc`, 0x401440).
- **`__max` is not the same as writing it out.** `m_maxWidth = __max(m_maxWidth, w)` from `stdlib.h` loads both floats and compares with `fcompp`; `m_maxWidth = m_maxWidth > w ? m_maxWidth : w` compares against memory with `fcomp` and `test ah, 0x41`. The macro only adds parentheses, `(((a) > (b)) ? (a) : (b))`, but only the macro matches (`CHudFont::RecalculateMaxWidth`, 0x460ec0: macro matched, written out 70.3%).
- **Where a source file ends.** Every file that includes `<string>`, also through `<iostream>` or a header, gets two start-up functions of 25 and 12 bytes for `std::ctype<unsigned short>::id`. The compiler puts them behind the functions of the file. In `spel.dat` a destructor that it made itself can still follow, such as the one of `Controls` (0x004575d0). `spel.dat` has 149 of these pairs (0x004167f0 and the twins of 0x00401d70), so each marks the end of an original file. Between 0x0043cf70 and 0x004404d0 there are 19: `tob_main.cpp` had a file beside it for almost every type of object. A file without `<string>` has no pair, so between two pairs there can be more than one.
- **Packed classes.** `Road::GetRecord` reads 4-byte members at 0x8a and 0x8e, so part of the engine was compiled with a packing of 2 or 1.
- **A product of two numbers is folded.** `3.1415927f * 0.5f`, `(float)(PI * 0.5)` with `#define PI`, and a local set to a number then multiplied are all pushed as one number. So `fld [x]` followed by `fmul [0.5]` means that `x` is a variable, such as an `extern const float`. The same goes for a float that is loaded from memory and stored as it is (`CHudManager::Init`, `spel.dat` 0x466530; tested with a scratch file).
- **A struct returned by value.** `m = F();` for a plain struct (no constructor) copies the result twice, into a temporary and then into `m`. With an empty constructor `S() {}` it copies once, from the address in `eax` (`CHudManager::Init`, 0x466530).
- **Inline functions change what else is inlined.** In a function that builds `std::string` temporaries, our own small inline functions decide how much of the string code is inlined, and with that which registers are free. `(*m_items)[i]` written out matches where an inline `Get(i)` that returns by value does not (`CHudManager::FindString`, 0x4681c0). In `FindFont` (0x4675e0) `m_fonts[i]->m_name == name` matches, but the inline `GetName()`, which returns `const std::string&`, stops `_Eos` from being inlined in `std::string(SOURCE)` (92%). In `Draw` (0x467430) a catch block with `e.m_message.c_str()` makes both strings call `assign`; an inline function that returns `const std::string&`, followed by `.c_str()`, gives the game's code (scratch tests).
- **A function has room for so much inlining.** Each inline call and its size count, also in parts that the compiler removes later. `Camera::Camera` (0x0047ec20) calls `T_ARRAY::Init` for its second array only when `Init` logs `m_count` instead of `0`, and copies the constructor of `D3DMATRIX` only with `Vector3(1.0f)` instead of three numbers.
- **The number of names.** When two loads or the two sides of a sum can go in either order, the order depends on how many names the compiler has seen in the function before that place. One or a few local variables more, used or not, turn it round, and more of them can turn it back. In `Object::IntegrateRk4` (0x4762b0) three variables such as a reference to a member do it: 98.4% without, 100% with them. So with only such a swap left, look for a value that the original kept in a variable.
- **Variables that are declared first and get their value later.** The compiler knows a variable from its declaration on, so where it is declared counts as well. `CollideWithObject` (0x47a6c0) matches with all its variables at the top, without a value; with `Vector3 push = ...` halfway it stayed at 85%. A pair of brackets around one inline call, or one `D3DVAL(...)`, can also turn a sum round, elsewhere in the same function.
- **A copy made later can turn a product round.** In `CHudIniFiller::FillStringPosition` (0x00462980) both products loaded `position` first. Copying the other factor into a new variable just before the product, after the call in between, gives the order of the original. The same copy before that call does not, and neither did unused variables (17 counts between 1 and 100; scratch tests).
- **A null check before `delete` can change register allocation.** CONFIRMED in `CHudString::~CHudString` (0x00469370): with `if (m_items) delete m_items;` in the inlined `CHudList` destructor, VC6 keeps `this` in edi and the vector pointer in esi. With just `delete m_items;` it swaps them. Both versions check the pointer once.
- **How a local is written decides whether a destructor is copied.** CONFIRMED in `CHudIniFiller::FillColor` (0x004630a0): `std::string text(ReadIniString(...))` together with `int count = ...; if (count != 4)` copies the destructor of `text` into the end of the function. With `std::string text = ...`, or with the call inside the `if`, VC6 calls `_Tidy` there (94.60%, scratch tests).
- **A `double` local can keep the order of a sum.** CONFIRMED in `CHudElement::Draw` (0x0045f200): `double depth = a; depth += b; c = depth + 1.0;` loads `a` first and keeps the addition in its place. With a `float` local one `fadd` moves (99.15%), and `a + b + 1.0` in one expression loads `b` first (96.58%).
- **Variables of one object.** Inline member functions of a global object keep the order of the source: a member is read after a matrix is copied into another member. Separate global variables let the compiler read the pointer first (`CHudManager::EndDraw`, 0x468590, with `D3dDevice`; scratch test).

## Delphi 5

`Menu.exe` contains the text `Portions Copyright (c) 1983,99 Borland` and lists 129 units by name. `Contnrs` is among them, which Delphi 4 does not have, and `DsgnIntf`, which Delphi 6 replaced.

A program that uses the same Borland units was compiled with Delphi 5 and its functions were looked up in `Menu.exe`, with every address left open:

| Units | Found |
|---|---|
| Release version, `Lib` | 291 of 1,644 |
| **Release version, `Lib\Debug`** | **2,003 of 2,004** |
| Update Pack 1, `Lib\Debug` | 1,996 of 2,006 |

So Davilex linked Borland's debug units, and had not installed the update. The one function that is missing, `System.@VarFromWStr`, differs in every version we tried: OPEN.

### Options

`dcc32 -$O- -$W+ -$R+ -$Q+ -$C+`: no optimizer, stack frames, and checks of ranges, overflow and assertions.

CONFIRMED for the units in `src/menu` that match with them, such as `DisplayModeUtils` (0x47ad6c). Its code has the calls to `@BoundErr`, `@IntOver` and `@Assert`, and keeps every variable in memory. For the other units it is STRONGLY SUPPORTED: they come from the same project, and their code looks the same, but a unit can set its own options.

The source was in `D:\aVak\source`: assertions store the path. Davilex's own components were in `d:\entertainmentlib`, except `RacerAnimatedImage`, which was in `d:\avak\components`. `tools/delphi/dcc.sh` gives the compiler the same paths.

### The borders of the units

The program starts with a table that has two routines for each of its 129 units, initialization and finalization. Delphi puts them last in the unit, so each function belongs to exactly one unit (`Image.units` in `tools/delphi/image.py`).

### DelphiX

DelphiX is a free DirectX library by Hiroyuki Hori. Version 2000.07.17, his own release, was compiled with `-$O- -$W+` and compared with `Menu.exe`:

| Unit in `Menu.exe` | Result |
|---|---|
| `DIB` | CONFIRMED: 49 of 82 functions, 6,200 bytes, are the same apart from addresses |
| `DXClass` | CONFIRMED: `FreeLibList` (0x465e8c) and `InitCosinTable` (0x465e38) are the same. The unit also has 110 names of DirectDraw errors, which 2000.07.17 keeps in `DXETable` |
| `DXSounds` | STRONGLY SUPPORTED: only its end is in the program (0x465f78), which frees two objects as `DXSounds.pas` does |

So these units do not count. No code of `Wave` was found. The names of `DXClass` and `DXSounds` follow from the order in which the program starts its units.

**The game has another version of `DIB`.** `TDIB` is 8 bytes larger: it has a transparent color (0x84, `clDefault` from `TDIB.Create`) and a transparent mode (0x88). 0x45de28, 0x45e904 and 0x45e958 get and set them as `GetTransparentColor`, `SetTransparentColor` and `SetTransparentMode` of Delphi's `TBitmap` do (CONFIRMED). The other fields have the order of DelphiX (`SetImage`, 0x45e62c, copies them one by one); for the five `FProgress…` only their number and place say so (STRONGLY SUPPORTED). Functions such as 0x45ea24, 0x45eaf8, 0x45ec9c and 0x45ef40 have no counterpart. `Menu.exe` is dated 30 March 2000, so it is an earlier release, or Davilex changed it: OPEN. An older DelphiX would tell. If Davilex wrote those functions, they should count.

The later [unDelphiX](https://github.com/danielmarschall/unDelphiX) is further away: 42 of 84 functions.

### Set-up

Copy `Runimage/Delphi50` from the Delphi 5 Professional or Enterprise CD to `toolchain/delphi5/`. `tools/delphi/dcc.sh` runs the compiler under Wine. It needs source files with Windows line endings; `.gitattributes` takes care of that.
