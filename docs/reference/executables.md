# Executable analysis (initial, session 1)

Headers, imports and hashes come from `tools/research/peinfo.py`; source paths from
`tools/research/inventory.py srcpaths` (output in `data/`). Confidence levels per
AGENTS.md.

## data/spel.dat — game engine (renamed PE)

- Size 1,126,400; timestamp 0x38E4C10F (2000-03-31 15:15); MD5 `85823cd52c982c66bf992a3bf60c46a0`.
- MSVC, linker 6.0. ImageBase 0x400000, entry RVA 0xC9338.
- Sections: `.text` VA 0x1000 VSize 0xDE832 (911 KB of code, A2's was 512 KB), `.rdata` VA 0xE0000 VSize 0xF5BC, `.data` VA 0xF0000 VSize 0xAD168. Raw offsets equal RVAs. No `.idata` section (imports live in `.rdata`), no resources.
- Imports: USER32 (window, messages, GetAsyncKeyState, wsprintfA), KERNEL32 (files, private-profile INI, heap, QueryPerformanceCounter, GetDriveTypeA, GlobalMemoryStatus, GetComputerNameA), GDI32 (text), DDRAW (DirectDrawCreate, DirectDrawEnumerateA, DirectDrawCreateClipper), DINPUT (DirectInputCreateA), DSOUND (DirectSoundCreate, DirectSoundEnumerateA), WINMM (mixer*, timeGetTime), ADVAPI32 (GetUserNameA).
- DirectX GUIDs in `.rdata` (VA): IID_IDirect3DTexture2 0x4E1518, IID_IDirect3DRGBDevice 0x4E1538, IID_IDirect3DHALDevice 0x4E1548, IID_IDirect3D2 0x4E1558, IID_IDirectDraw2 0x4E1578, IID_IDirectInputDevice2A 0x4E15B8.
- MSVC C++ with RTTI (`.?AVios_base@std@@`), so class names can be recovered from the type descriptors.
- 156 embedded source paths: `data/spel_src.txt`. Modules are listed in `spel-architecture.md`.

## data/MenuData/Menu.exe — front end (Delphi)

- Size 6,444,544; timestamp 0x2A425E19 (the constant Delphi linkers wrote, so no build date); MD5 `51b6519500c405d487ee6123430cd683`.
- Borland Delphi (linker 2.25; `Portions Copyright (c) 1983,99 Borland`, so Delphi 5: see [COMPILER.md](../COMPILER.md)). Sections CODE (VA 0x1000, 0x9272C), DATA, BSS, .idata, .tls, .rdata, .reloc, `.rsrc` (VA 0xA7000, 0x584E00 = 5.5 MB).
- Imports: kernel32, user32 (157 functions: a full VCL application), gdi32, advapi32 (registry), ole32 (CoInitialize), oleaut32, comctl32, winmm (sndPlaySoundA, mciSendCommandA), DSound (DirectSoundCreate), DDraw (DirectDrawCreate, DirectDrawEnumerateA).
- Forms seen in strings: `TfrmNoCd` / `FormNoCd` (the no-CD popup, art `POP_NOCD.bmp`). Strings `game.ini`, `raser.ini`, `EXITCODE`.
- Not MSVC, so none of A2's menu.dat analysis (winlib, Forms.cpp, Menuanim.cpp) applies. Delphi RTTI and DFM resources should give form, control and event-handler names.

## data/VRacer.exe — shell

- Size 36,864; timestamp 0x38D5F1CE (2000-03-20 09:39); MD5 `4286a97d18e00f1a4f14bdbc459b1342`. MSVC, linker 6.0, entry RVA 0x173E, has `.rsrc` (the game icon).
- Imports CreateProcessA, WaitForSingleObject, GetExitCodeProcess, GetPrivateProfileIntA, RegisterClassExA, CreateWindowExA.
- Strings: `spel.dat`, `menu.exe`, `Menu.ini`, `%s (%d) No value specified for menu exit!`, `C:\work\M25\Motor\main.cpp`, `MOTOR`, `WinMain(): RegisterClass() failed`.
- The same project (`M25\Motor`) as A2 Racer II's `a2_II.exe`. See hypotheses "Launch flow".

## autorun.exe

- 77,824 bytes, Delphi. Imports ShellExecuteA, CreateMutexA, FindWindowA. `autorun.inf` sets `Execute=setup.exe`.

## setup.exe / service/Setup.exe — installer

- `setup.exe`: 2,140,603 bytes, timestamp 0x353F53CA (1998-04-23), MSVC linker 5.10, a small stub (`.text` 0x1CF1) with a large overlay. Imports `_lopen`/`_lread`/`_lcreat`/`WinExec`: it unpacks and runs the real installer. Not analysed further.

## dxmedia/DXMEDIA.exe

- 4,703,784 bytes, DirectX Media runtime installer (DirectShow), for the menu's video playback (LIKELY; see hypotheses "Rendering").
