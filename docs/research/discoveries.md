# Confirmed discoveries

Evidence-backed findings from the Vakantie Racer (Netherlands, v1.00) CD. Confidence levels per AGENTS.md.

## Source media (session 1)

- CONFIRMED: Project input is `VRACER.iso`: 597,082,112 bytes, ISO9660 volume label `VRACER`, MD5 `2ae86b851a2ccd17ecabd33a45537b6e`. Extracted with `7z x` into `.work/cd`: 1,363 files, 108 directories. Full listing with sizes, dates and MD5s: `data/cd-file-inventory.tsv`.
- CONFIRMED: `data/version.txt` reads "Vakantie Racer v1.00 / 30-03-2000". `raser.ini [PROGRAM] VERSION=1.00`, `NAME=Vakantie Racer`.
- CONFIRMED: CD layout: `autorun.exe` + `autorun.inf` (runs `setup.exe`, icon from `data\VRacer.exe`), `setup.exe` (installer bootstrapper), `service/Setup.exe`, `data/` (the game), `data/MenuData/` (the front end and its 285 files), `dxsetup/` (DirectX redistributable), `dxmedia/DXMEDIA.exe` (DirectX Media / DirectShow installer, 4.7 MB), `Helpdesk/` (driver folders for sound, video, input, DirectX, DAO), `LEESMIJ.HLP`/`Leesmij.cnt` (Dutch readme help), `VRACER.HLP`/`VRacer.cnt` (game help), `readme.txt` (no last-minute notes).

## Executables (session 1)

| file | size | PE timestamp | compiler | role |
|---|---|---|---|---|
| `data/VRacer.exe` | 36,864 | 0x38D5F1CE (2000-03-20) | MSVC, linker 6.0 | shell (see below) |
| `data/spel.dat` | 1,126,400 | 0x38E4C10F (2000-03-31) | MSVC, linker 6.0 | **game engine** (renamed PE exe) |
| `data/MenuData/Menu.exe` | 6,444,544 | 0x2A425E19 (Borland's fixed stamp) | **Delphi** (linker 2.25) | **menu front end** |
| `autorun.exe` | 77,824 | 0x2A425E19 | Delphi | CD autorun |
| `setup.exe` | 2,140,603 | 0x353F53CA (1998-04-23) | MSVC, linker 5.10 | installer bootstrapper |

MD5: VRacer.exe `4286a97d18e00f1a4f14bdbc459b1342`, spel.dat `85823cd52c982c66bf992a3bf60c46a0`, Menu.exe `51b6519500c405d487ee6123430cd683`.
Source: `tools/research/peinfo.py`.

- CONFIRMED: `spel.dat` imports DDRAW (DirectDrawCreate, DirectDrawEnumerateA, DirectDrawCreateClipper), DINPUT (DirectInputCreateA), DSOUND (DirectSoundCreate, DirectSoundEnumerateA), WINMM (mixer*, timeGetTime), ADVAPI32 (GetUserNameA), GDI32 (text only). No CreateProcess, no D3D DLL import, no winsock/dplay.
- CONFIRMED: `spel.dat` embeds `IID_IDirect3D2` (file offset 0xE1558), `IID_IDirectDraw2` (0xE1578), `IID_IDirect3DHALDevice` (0xE1548), `IID_IDirect3DRGBDevice` (0xE1538), `IID_IDirect3DTexture2` (0xE1518) and `IID_IDirectInputDevice2A` (0xE15B8). No `IID_IDirect3D3/7` or `IID_IDirectDraw4/7`. File offset = RVA for `.rdata` (raw and virtual addresses coincide), so these are VA 0x4E1518..0x4E15B8.
- LIKELY (from the GUIDs, not yet traced to a QueryInterface call): rendering is Direct3D 2 immediate mode, the same API level as A2 Racer II.
- CONFIRMED: `Menu.exe` is a Delphi program: CODE/DATA/BSS/.tls sections, `TForm`, `TfrmNoCd`, `Portions Copyright (c) 1983,99 Borland`, `Software\Borland\Delphi\RTL`. Its `.rsrc` is 0x584E00 bytes (5.5 MB) of the 6.4 MB file. It imports DDraw (DirectDrawCreate, DirectDrawEnumerateA), DSound (DirectSoundCreate), winmm (sndPlaySoundA, mciSendCommandA) and comctl32. **This differs from A2 Racer II, whose menu.dat was MSVC C++ on Davilex's winlib.**
- CONFIRMED: `VRacer.exe` imports CreateProcessA, WaitForSingleObject, GetExitCodeProcess and GetPrivateProfileIntA. Strings: `spel.dat`, `menu.exe`, `Menu.ini`, `%s (%d) No value specified for menu exit!`, source path `C:\work\M25\Motor\main.cpp`, and the bare string `MOTOR`, which was A2 Racer II's shell window class (LIKELY the same use here; not traced).

## Engine lineage (session 1)

- CONFIRMED: spel.dat embeds 156 source paths (`data/spel_src.txt`). The game is `D:\Work\RED\Game\prog\` (87 files) on `D:\Work\RED\Engine\prog\` (11 files), Davilex's libraries `C:\libraries\dx3d\` (3D) and `C:\libraries\dxdraw\` (2D, files, sound, ini), `D:\Work\InputLib\prog\` (C++ DirectInput classes) and `C:\work\sound_lib\` (CSndEngine).
- CONFIRMED: 82 source module names are shared with A2 Racer II's spel.dat (gm_main, gm_body, ai_main, ai_fsm, ai_path, ai_wmap, ai_cops, plr_car, car_whl, rd_chunk, rd_rail, rd_drmap, gfx_sky, gfx_radr, gfx_skid, pth_heli, tr_finis, ...). 64 are new and 18 are gone.
  - New: the HUD system (`Hud_*.cpp`), overlays (`Overlay.cpp`, `Ovl_Dashboard/Portraits/Requestors/Statistics/WaitScreen`), particles (`Par_Birds/CarParts/Dirtpieces/Leafs/Mail/Paper/Trash/spark`), animation (`anm_*`, `Animsys.cpp`), car parts and trailers (`Car_Parts`, `car_trailer`, `car_phys`, `car_data`, `car_snd`, `car_twk`), new AI (`ai_new`, `ai_nwtrf`, `ai_radio`, `ai_racer`, `ai_carc`, `ai_cfun`), events (`ev_flits` = speed camera, `ev_tank` = fuel), `script.cpp` (Davi-Script), `console.cpp`/`RaceConsole.cpp`, `cdrom.cpp`, `tob_main.cpp`, `cm_main.cpp`, the InputLib and CSndEngine.
  - Gone: `di_*.cpp` (replaced by InputLib), `txt_*.cpp`, `drworder.cpp`, `gfx_3dft/bkg/lght.cpp`, `ev_start/stcam.cpp`, `obj_dmg.cpp`, `tr_vbord.cpp`, `ai_lane.cpp`.
- CONFIRMED: build dates in strings: `Sep  1 1999` (CSndEngine), `Feb 21 2000`, `Mar 15 2000`, and `Davi-Script parser beta version, build 0.5 Feb  8 2000 11:40:49`.

## Davi-Script (session 1)

- CONFIRMED: spel.dat contains a script runtime, "Davi-Script" (`script.cpp`), loading a compiled object file `bonus.dso` (`data/Bonus.dso`, 8,091 bytes). Error strings: "runtimelib version (%d) differs from objectfile version(%d)", "linkage OK", "%d link errors", "GetEvHndl: unknown class", and event hooks `FireInitEvent`, `FirePickupEvent`, `FireFadeoutEvent`, `FireTurnoffEvent`.
- CONFIRMED: `Bonus.dso` names the classes and members it binds: `D3DVECTOR` (x, y, z), `D3DCOLOR`, `CPlayer` (damage, turbo, money), `CBonus` (active, respawntime, fadeouttime) and functions `ChangeFOV`, `MakeInvulnerable`, `FreezeRacers`, `FastForward`. It drives the race pickups.

## Data files (session 1)

- CONFIRMED: Six stages, `etappe0`..`etappe5`, each with `.rmp`, `.pmp`, `.cmp`, `.dmp`, `.omp`, `.pth`, `.ini` (object list) and `.ibi`. A2 Racer II had seven (`etappe0`..`6`) with the same extensions except `.ini`/`.ibi`.
- CONFIRMED: every `etappeN.ibi` is byte-identical to `etappeN.ini` except `etappe4`, which has an `.ini` (49,614 B) but no `.ibi`. `etappeN.ini` is a text object table (`[objects] count=172`; each line: mesh path, texture path, name, type, anim id, sound, order, lighting, -1).
- CONFIRMED: `ETAPPE4.HBP`, `Etappe5.hbp` and `etappe5.pth` are each 8 bytes: `ff ff ff ff 00 00 00 00`.
- CONFIRMED: `rcs.ind` has A2 Racer II's named index format (u16 count, then 24-byte entries: char name[20], u32 offset): 54,098 = 2 + 2,254 × 24. Offsets increase monotonically into `rcs.IMG` (108,721,603 B). Contents: 1,371 `.d3d`, 531 `.wav`, 173 `.pcx`, 143 `.tga`, 31 `.fnt`, one `.3ds`, one `.xxx`, a SourceSafe `vssver.scc` and a `_backup_.pcx` at offset 0.
- CONFIRMED: `Rc.ind` has A2 Racer II's binary index format (u16 count, u32 offsets): 746 = 2 + 186 × 4, into `Rc.img` (1,259,939 B).
- CONFIRMED: `rcs.CHK` (18,038 B) is new: u16 2, u16 0x08CE (= 2,254, the rcs.ind count), u16 0, then 2,254 × 8 bytes.
- CONFIRMED: the track files are not A2 Racer II's layouts byte-for-byte: `.rmp` and `.pth` now begin with `ff ff ff ff`, and the header fields after it differ (see `docs/reference/file-formats.md`).
- CONFIRMED: three player-car sets `cars0.dat`..`cars2.dat` (2,480 B each; A2's single `CARS.DAT` was 1,480 B) and three physics files `Phys0.dat`..`Phys2.dat` (4,800 B each). `Car_cfg.ini` has `[league0]`..`[league2]`, `opponent.ini` has skill levels 0..2 per racer: the three files are LIKELY one per league.
- CONFIRMED: the intro is `data/intro1.mpg` (51 MB, MPEG-1 system stream), named by `MenuData/menu.ini [GENERAL] INTROAVI=DATA\INTRO1.MPG`. The menu's character videos (`hippie.avi`, `oudjes.avi`, `Sjaak.avi`, `Sjonnie.avi`, `smaksie.avi`) are 320×240, 15 fps Cinepak AVI. No Smacker files remain, although `raser.ini [MOVIES]` still talks about "smacker movies".
- CONFIRMED: `data/game.ini` keeps A2's handoff keys (`[ETAPPE] etappe`, `[PLAYER] finished`, `car`, `copland`, `damage`, `money`, `tracktime`, `position`, `MOTOR`, `BANDEN`, `ABS`) and adds `[ETAPPE] british`, `[LEAGUE] league`, `[PLAYER] radarbonus`, `checkpoint_money`, `checkpoint_value`, `checkpoint_speed`, `lapcount`, plus `[CAMS]` and `[Portraits]` sections.
- CONFIRMED: the menu's art is plain Windows `.bmp` in `MenuData/` (screens 1,440,054 B = 800×600×24-bit + header), and its sounds are loose `.wav`.
- CONFIRMED: the characters, from MenuData file names and `menu.ini [HIGHSCORES]`: Hippie (HIP), Johnny (JOH), Oudjes (OUD), Sjaak (SJA), Smaksie (SMA); high-score names Smaksie, Sjaak, Sjonnie, Ab en Kees, Peder, Pierre. The in-game currency is "Sunnies" (menu string 5).

## VRacer.exe is the shell, and the menu answers through Menu.ini (session 2)

Disassembly of `data/VRacer.exe` (`tools/research/adis.py`); strings resolved at the addresses given.

- CONFIRMED: WinMain registers window class `MOTOR` (0x407034) and creates an invisible window (CreateWindowExA at 0x401334, title = the empty buffer 0x407f40). The loop at 0x40136d pumps messages with PeekMessageA and, when idle, runs the cycle below.
- CONFIRMED: the cycle (0x4013ab..0x401422):
  1. `menu.exe <arg>` is run and waited for. `arg` starts as `/FirstTime` (0x4071c4, copied at 0x40135f).
  2. If the returned value is **40** (`cmp eax, 0x28` at 0x4013bd): `spel.dat ""` is run and waited for, `arg` becomes `/Default` (0x4071a0), and the loop runs the menu again.
  3. Any other value: PostMessageA(hwnd, WM_CLOSE) and the shell quits.
- CONFIRMED: the "returned value" is **not the process exit code**. The run helper 0x401130 calls the CRT `_spawnv(_P_WAIT, prog, {prog, arg})` (0x405151; CreateProcessA + WaitForSingleObject + GetExitCodeProcess inside it at 0x405576..0x4055c8), then always returns 0x4010c0, which reads `GetPrivateProfileIntA("General", "ExitCode", 0, <cwd>\Menu.ini)` (0x401000, path built at 0x401020 from `_getdcwd` + `\` + `Menu.ini`). A value of 0 shows "%s (%d) No value specified for menu exit!" (0x4014e0, source line 0x67 = 103). If the spawn fails, the CRT errno picks one of five messages (0x40116b) first.
- CONFIRMED: `Menu.ini` is read from the shell's **current directory**, and `menu.exe` and `spel.dat` are run by bare name. On the CD they sit in different directories (`data\MenuData\Menu.exe`, `data\spel.dat`), so the installed layout must differ from the CD's (open question 27).
- CONFIRMED (strings, Menu.exe): the Delphi class `TMenuIni` has `DoLoadFromFile` (reads `GENERAL` CURRENTPLAYER, PREVSTATE, `FORMAT` TIME, INTROAVI, `LAYOUT` TITLEFONTSIZE, `/FIRSTTIME`, `BITMAPS` COUNT, HIGHSCORES) and `DoSaveToFile` (writes `GENERAL` CURRENTPLAYER, PREVSTATE, **EXITCODE**, HIGHSCORES). So the menu writes `EXITCODE=40` to start a race, and the shipped `EXITCODE=255` quits (exact write site not yet located).

## Menu.exe source units (session 2)

- CONFIRMED: Menu.exe embeds its Delphi unit paths: `D:\aVak\source\` (BaseData, CoolBug, DataGameCharacter, DataPlayer, DataSettings, DataStatic, DirectSound, DisplayModeUtils, FormDifficulty, FormGarage, FormMainScreen, FormOptions, FormPlayer, FormWheelOfFortune, MenuData), `D:\aVak\components\RacerAnimatedImage.pas` and `d:\entertainmentlib\` (DaviGraphicDefinition, DaviGraphicHint, DaviGraphicSlider, DaviLinkedDIB, DaviWave). Method names in strings: `WriteGeneralStuffToIni` (game.ini ETAPPE, NRLAPS, OPTIONS, LEAGUE), `ReadInstalledResolution`, `LoadFromIniFile`, `GetCharacterByGameIndex`, `LoadFromStream`/`SaveToStream`.
- CONFIRMED: Menu.exe writes raser.ini itself and logs each write: `RASER.INI : [directx] index=`, `[directx] guid=` ("not writing guid!"), `[program] resolution=`, `[program] focus=`, `[gfx options] gamma=`, `[gfx options] alpha_blending=`, `[options] waitvbl=`, `[options] filter=2` / `filter=0`. These strings are in Menu.exe, not spel.dat.
- CONFIRMED: Menu.exe writes game.ini `PLAYER` CAR, DAMAGE, MOTOR, BANDEN, ABS, VERSNELLINGSBAK, TURBO_AMOUNT and `SOUND` MUSICVOLUME, SFXVOLUME, POLICEVOLUME (strings next to each other, in the order of a writer).

## static.ini: characters, stages, tune-ups, the prize wheel (session 2)

`data/MenuData/static.ini` (read by `DataStatic.pas`, "problem reading static.ini") is the menu's design table.

- CONFIRMED: `[GENERAL] TRACKCOUNT=6`, and `[TRACK0..5]` name the six stages, with type, laps and the qualifying place per difficulty (`QUALIFYPOSITION`, three values, LIKELY zero-based):

| INDEXINGAME | NAME | TYPE | NRLAPS | QUALIFYPOSITION |
|---|---|---|---|---|
| 0 | Maastricht - Parijs | Snelweg | 1 | 4,2,1 |
| 1 | Parijs | Stad | 2 | 3,2,1 |
| 2 | Parijs - Lyon | Snelweg | 1 | 3,2,1 |
| 3 | Lyon - Marseille | Platteland | 3 | 2,1,0 |
| 4 | Marseille | Stad | 3 | 1,0,0 |
| 5 | Cote d'Azur | Kust | 3 | 0,0,0 |

  Each also has BITMAP, STORY, WINTEXT/QUALIFYTEXT/LOSETEXT and wave names. `LENGTH=<To be done>` in all six. The goal is "Camping Walhalla" (TRACK5 WINTEXT).
- CONFIRMED: `[char0..4]` are the five player characters: Sjonnie en Anita (bitmap johnny), Gebroeders Mook (oudjes), Peder (hippie), Sjaak (sjaak), Smaksie (smaksie), each with `indexingame` 0..4, ratings `accell`/`speed`/`handling`/`brakes`, a video, story and win texts.
- CONFIRMED: `[TUNEUPS]` specs "name, price, dspeed, dacc, dbrakes, dhandl": two tiers each of Motor (45 / 90), Banden (35 / 75), ABS Remmen (30 / 45) and Versnellingsbak (45 / 80), shop texts in mock French.
- CONFIRMED: `[wofprizes]` is the Grote Prijzenwiel (wheel of fortune, `FormWheelOfFortune.pas`), spun after a stage win: 10 prizes of Sunnies (0, 25, 100, 150) or a tune-up (`istuneup=1`, value = tune-up kind).
- CONFIRMED: `[DEFAULTSETTINGS]` gives the menu's defaults, including the key codes LEFT=37, RIGHT=39, UP=38, DOWN=40, EXTRA1=17 (Ctrl), EXTRA2=18 (Alt), EXTRA3=32 (Space), RESOLUTION=3, DIFFICULTY=1. Also `[GARAGE]` (RepairCost, TurboOilCost, CriticalDamage, LowPoints=30) and `[WAVS]`.

## The original runs under Wine (session 2)

Details and recipe: `docs/reference/runtime-wine.md`; launcher `tools/research/play-original.sh`.

- CONFIRMED: spel.dat keeps A2's developer bypass: `getenv("NOCD")` in `find_program_cdrom` (0x49abd0, `Filepath.cpp`) sets the CD drive letter without probing; the resolver 0x49acc0 opens files from the current directory first. A second, size-based check (0x434480) only runs if game.ini has a `[CDCHECK]` section, which no shipped file has, and only logs its result.
- CONFIRMED: Menu.exe has its own CD check (popup "CD niet gevonden", `TfrmNoCd`); a Wine drive of type `cdrom` holding the extracted disc satisfies it, no volume label needed.
- CONFIRMED: the full cycle shell → menu → race runs: starting a Quick Race makes the menu write `menu.ini [GENERAL] EXITCODE=40`, `PREVSTATE=1`, `CURRENTPLAYER=0`, and game.ini `[LEAGUE] league` = the chosen difficulty (Normaal → 1), `[PLAYER] car` = the character's `indexingame`, `finished=0`, `damage=0`, `money=0`, `position=4`, `[OPTIONS] Nrlaps` = the stage's NRLAPS. The menu rewrites game.ini and raser.ini whole.
- CONFIRMED: `QUALIFYPOSITION` values are zero-based places indexed by difficulty (Normaal on Maastricht - Parijs shows "3e plaats" for `4,2,1`); `menu.ini [HIGHSCORES]` values are milliseconds shown as `%d:%.2d:%.2d` minutes:seconds:hundredths (181286 → 3:01:28).
- CONFIRMED (strace): spel.dat opens `CARSn.DAT`, `PHYSn.DAT` and `Ln_anim.ini` with n = game.ini `[LEAGUE] league` (league 0 → cars0/Phys0/L0, league 2 → cars2/Phys2/L2). So the "league" is the difficulty level chosen in the menu.
- CONFIRMED (strace, stages 0 and 4): spel.dat never opens `etappeN.ibi`, `*.hbp`, `garage.ini` or `ing_menu.ini`. It does open `etappeN.pth`, `eNN_anim.ini`, `opponent.ini`, `traffic.ini`, `cops.ini`, `intel.ini`, `overlay.ini`, `language.ini`, `sound.ini`, `car_snd.ini`, `Car_cfg.ini`, `anmtypes.ini`, `gen_anim.ini`, `Bonus.dso`.
- CONFIRMED: spel.dat keeps a registry of config files by description (object 0x54b8d0, register 0x435240, look up 0x435530): `RASER.INI` "System Settings", `GAME.INI` "Game Settings", `CAR_CFG.INI` "Car Configurations", `INTEL.INI` "AI Settings", `COPS.INI` "AI Cop Settings", `TRAFFIC.INI` "AI Traffic Settings", `OPPONENT.INI` "AI Racer Settings". It can dump the registry to `CfgFiles.INI` (0x4355a0).
- CONFIRMED (runtime): Sjonnie en Anita's car (char0, car=0) tows a caravan.

## What spel.dat reads from and writes back to game.ini (session 3)

All INI access goes through `C:\libraries\dxdraw\Inifile.cpp`: select 0x492d50 (`<cwd>\<name>` into 0x5902e0), write_string 0x492e20, write_int 0x492e60, read_int 0x492ec0 (default 0), read_string 0x492f00, all on top of the Win32 profile API. Every call site with its section and key: `data/spel_ini_access.txt` (229 sites).

- CONFIRMED: at start-up 0x435a20 writes `[PLAYER] finished=0` (0x435a4d), so a race that crashes or is quit counts as not finished.
- CONFIRMED: after the race 0x4375f0 runs write_player_info 0x4377a0, write_racers 0x437600 and write_best_times 0x4374b0:
  - always: `[PLAYER] finished` (global 0x54d030), `lap_%d_time` for each completed lap (array 0x54d348), `lapcount` (laps completed, 0x54cbea), and the checkpoint money is computed (`[0x54e3f0] / [0x4feee4]`, divisor default 50) into 0x54d008;
  - only if finished: `[PLAYER] money` (0x54d000), `turbo_amount`, `radarbonus` (0x54d004), `checkpoint_money` (0x54d008), `damage` (0x54cff8), `tracktime` (0x54d038), `position` (0x54d03c), `DAMAGE_MESH` (eight ints, 0x54d074..) and `DAMAGE_VALUE` (eight floats, 0x54d054..); `[RACERS]` per racer `%d` (three ints), `DAM%d` (eight ints), `VAL%d` (eight floats); `[BEST TIMES]` `LAP_RECORD_E%d_L%d`, `RACE_RECORD_E%d_L%d`, `TIME_CHECK_COUNT_E%d_L%d` (clamped to 0..9) and `TIME_CHECK_E%d_C%d_L%d` (E = stage, L = league, C = checkpoint).
- CONFIRMED (runtime, Escape → "WILT U ECHT STOPPEN? (J/N)" → J): the only game.ini change was `lapcount` 1 → 0; money=42 and damage=23 stayed. The not-finished branch behaves as read.
- CONFIRMED: the player's car damage persists between races as eight regions (`DAMAGE_MESH` / `DAMAGE_VALUE`); the start-up trace prints them ("Buffer read: -1,-1,-1,-1,-1,0,-1,-1", "Region n: value").
- CONFIRMED: the player-stats setters clamp through 0x43c070(ptr, min, max): money 0..999,999 (set 0x43c2e0, add 0x43c300, subtract 0x43c330), checkpoint money 0..999,999, and a 0..100 value at 0x54d010 (set 0x43c380, add 0x43c3a0, subtract 0x43c3d0, reset to 100 at 0x43c360).
- CONFIRMED: game.ini switches spel.dat reads that the menu never writes (from the key list): `[Options] Police`, `traffic`, `BonusCountDown`, `Invulnerable`, `opponents`; `[OPTIONS] demo`, `dif_mod`, `stuur_model`, `ai_model`, `traffic_ai_model`, `collisionoff`, `texturecopy`, `DRAWWP`, `FOG`, `BENZINEPRIJS`, `STARTCHUNK`; `[GFX OPTIONS] clouds`, `finish_flag`, `skidmarks`, `fade_skmarks`, `particles`, `part_rain`, `disable_overlay`, `overlay_detail`, `object_lights`, `radar`; `[PLAYER] injectie` (a fifth upgrade the menu does not sell).
- CONFIRMED (runtime): DirectInput only sees a key held for a few frames; `xdotool key` is too short, `keydown`/`sleep 0.3`/`keyup` works.

## spel.dat's link map (session 3)

- CONFIRMED: `tools/research/annotate.py` finds 5,378 functions; 613 reference a source path, which places 148 source-file ranges (`data/spel_source_files.txt`). The order is game modules (in alphabetical runs), sound_lib, engine, dx3d, dxdraw, the Davi-Script runtime, InputLib, then the MSVC C++ library and CRT. Table in `docs/reference/spel-architecture.md` "Link map".
- CONFIRMED: the Davi-Script runtime is a separate library linked at 0x49c710–0x4b0a40 (479 functions, no source paths); `script.cpp` (0x45b6e0..) only loads `bonus.dso` and fires `CBonus` events: `OnInit`, `OnPickup_%s`, `OnFadeout_%s`, `OnTurnoff_%s`, `OnFramecall_` (0x45bc70–0x45c3d0).

## Track files decoded (session 3)

- CONFIRMED: `.pmp`, `.cmp`, `.dmp` and `.omp` keep A2 Racer II's layouts exactly; all six stages parse byte-exactly (`tools/research/trackparse.py`), and the `.pmp` rail and waypoint indices partition `.cmp` and `.dmp` on every stage.
- CONFIRMED: `.rmp` changed in two ways: a leading `0xffffffff` before A2's two header dwords, and a 120-byte plane whose four vertices each carry a `0x00RRGGBB` colour after x, y, z, u, v. With that, all six parse byte-exactly and agree with `.pmp`'s chunk counts (510, 595, 699, 392, 327, 609). Tables in `docs/reference/file-formats.md` "Track layouts".
- CONFIRMED: the `.pmp` chunk trigger values are 0, 9, 13, 14, 15 and 44. (Corrected session 4: an earlier version said the numbering changed. It did not; see "Chunk triggers keep A2's numbering".)

## .d3d models: a v2 with vertex colours (session 3)

- CONFIRMED: `.d3d` has two versions. v2 starts with `0xffffffff` and stores 49-byte vertices (A2's D3DVERTEX floats plus RGBA floats plus a pad byte); v1 is A2's format. The loader branches at 0x48bbbc (Mesh.cpp). All 1,369 non-empty models parse (1,296 v2, 73 v1).
- CONFIRMED: 72 of the 73 v1 models, all 31 `.fnt` fonts and 64 other entries (167 in all) are byte-identical to A2 Racer II's `RCS.IMG`.

## carsN.dat and PhysN.dat decoded (session 4)

- CONFIRMED: `init_player_car` (0x43a430, `plr_car.cpp`) reads `CARS%d.DAT` as `fread(0x516e28, 124, 20)` and `PHYS%d.DAT` as `fread(0x5177e0, 240, 20)`, with the league in the name. Both files are exactly that size, and the developer tweak menus (`car_twk.cpp`) write them back with the same calls (0x422b00, 0x421f70).
- CONFIRMED: carsN.dat is A2's 31-float block A (per-gear acceleration and speed ceilings, shift points, brake, friction, steer speed) with 20 records and no block B. Only the upgraded gear sets (fields 6..11, 18..23) are filled, in records 0–4 and 6.
- CONFIRMED: PhysN.dat is a physical model new to this game: weight, weight split, wheel radius, CG distances, air surface, steer angle, brake force, engine parameters A/B/C, maximum RPM, three gear sets, and Magic Formula II tyre parameters front and rear, with motor, gearbox and tyre values in three upgrade tiers. Field map in `docs/reference/file-formats.md` "Car and physics data".
- STRONGLY SUPPORTED (static call graph): under `game.ini stuur_model=0` (the shipped value) the player car runs on PhysN.dat: the only test of the flag (0x43adbd) leads to 0x417b50, whose callee 0x419360 is the root of every PhysN.dat reader. carsN.dat is read by AI code (`ai_carc`, `ai_cops`, `ai_racer` callers).

## Chunk triggers keep A2's numbering (session 4)

- CONFIRMED: `init_all_triggers` (0x4411f0) registers a 58-entry handler table at 0x4feab0; the dispatcher 0x477260 calls the handler for both slots of the chunk an object enters (going backwards, the one it leaves; corrected session 7, see "The race loop"). Values 1, 4–9 and 13–17 have handlers matching A2's (speed camera, limits 50/70/100/120, zero-chunk marker, start line, finish, finish-valid, fog), and 45 is the checkpoint. 2 refers to `REPAIR` (A2: service station).
- CONFIRMED: A2's 18 sign handlers (22–39) are gone, and 48–57 are new: each passes its value to the cop radio (`ai_radio` 0x410d80).
- CONFIRMED: the tracks use only the race markers 9, 13, 14, 15. Circuits have 9 at chunk 0 and 13 + 14 on one chunk; the two point-to-point stages have 14 far down the road. Table in `docs/reference/file-formats.md` "Chunk triggers".
- STRONGLY SUPPORTED: the one 44 (etappe0, past the finish) is inert: null in the table, above the lane/speed switch's range, and compared nowhere else.
- CONFIRMED: the runtime chunk record is 2,436 bytes (609 dwords), against A2's 388.

## Davi-Script and the pickups decoded (session 4)

- CONFIRMED: the `.dso` format: header (version 11, compile time), three symbol lists (classes, globals, global functions), tagged symbols with typed paths, and an 8-opcode stack bytecode. The grammar is from the runtime's loader (0x4a4300) and instruction factory (0x4adf90); `tools/research/dso.py` consumes Bonus.dso byte-exactly. Format in `docs/reference/file-formats.md` "Script: Bonus.dso".
- CONFIRMED: Bonus.dso was compiled 2000-03-17 11:01:11 UTC (header time_t), the same day as the file's date on the disc.
- CONFIRMED: there are ten pickups, each an `.omp` object of type 25 whose animation name `pw_<x>_ANIM` selects its `On<Event>_pw_<x>_ANIM` handlers. Their effects: repair 10/30, turbo 10/50, sunnies (money) 1/5/10, fast forward, freeze racers 6 s, invulnerability 20 s. Each effect matches its on-screen text in language.ini (e.g. damage -= 30 with "+30% REPARATIE"). 679 are placed across the six stages.

## A finished race, and when the clock starts (session 4)

- CONFIRMED (runtime): with `startchunk` near the finish and the finish-valid check patched out in a copy, a race finished under Wine and wrote the finished branch of game.ini: `finished=1`, `lapcount=1`, `position=4`, `checkpoint_money=1000`, `[RACERS]` rows, and the stage's `[BEST TIMES]`. Recipe and diff in `docs/reference/runtime-wine.md` section F.
- CONFIRMED (static): only the player fires chunk triggers through the handler table (the dispatcher 0x477260 has one caller, 0x43abec in the player update). So the finish counts only if the player has crossed trigger 15.
- STRONGLY SUPPORTED (static + runtime): the race clock starts when the player crosses the start line (trigger 13's one-shot handler resets the gm_clock timers). Started past the line, the clock stays at 0 for the whole run.

## The installed layout (session 4)

From the install script inside the CD's Wise installer (`setup.exe`, raw-deflate stream 3, extracted with `tools/research/wiseinflate.py`; read as strings, not as parsed Wise records, hence STRONGLY SUPPORTED rather than CONFIRMED):

- `MAINDIR` = `%PROGRAM_FILES%\Davilex\%SHORTNAME%` (SHORTNAME "Vakantie Racer"), and `TOURDIR` = `%MAINDIR%`. VRacer.exe goes to MAINDIR; every other installed file, from `data\` and from `data\MenuData\` alike, goes to TOURDIR. So the install is **one flat directory**, the layout `.work/play` reproduces.
- The shortcuts (Start menu group, desktop) target `%MAINDIR%\VRacer.exe` with `%MAINDIR%` as working directory. The script also registers `App Paths\VRacer.exe`.
- `rcs.img` and `intro1.mpg` are copied only under a `COMPONENTS` condition (LIKELY the full-install option); without them the game reads them from the CD, which the CD drive fallback in spel.dat's path resolver allows.
- The video choice writes `raser.ini [PROGRAM] RESOLUTION` = 0, 1 or 3.
- CONFIRMED (comparing file lists): every file under the disc's `data\` is installed except `etappe0..3,5.ibi`, `etappe4/5.hbp`, `ing_menu.ini` and `rcs.chk`. These are the files strace showed spel.dat never opens (rcs.chk aside).

## Menu.exe forms and handlers (session 4)

- CONFIRMED: Menu.exe's 30 Delphi forms decode byte-exactly to text (`tools/research/dfm.py`, output in `.work/menu_forms/`), and all 191 event bindings resolve to code addresses through the class VMTs (`handlers.tsv`). Details in `docs/reference/menu.md` "Forms and handlers".

## Vertex colours: planes BGR, meshes RGBA, all pre-lit (session 5)

- CONFIRMED (static): the `.rmp` plane-vertex reader `0x481070` (Rd_chunk.cpp) fills a Direct3D `D3DLVERTEX` (x, y, z, reserved, colour +0x10, specular +0x14, tu, tv). Only when the file's first dword, read into `0x565b60` by `0x47bc1b`, is `0xffffffff` does it read the colour, then swap it at `0x4810ef`: file bytes b0 b1 b2 become `b0<<16 | b1<<8 | b2`. D3D colours are `0x00RRGGBB`, so **the file stores `0x00BBGGRR`**, and alpha becomes 0. Without the marker (A2's format) the colour stays 0xffffff, as `0x481050` initialises it. Specular is 0.
- CONFIRMED (static): Mesh.cpp's `.d3d` reader `0x48bac0` builds a `D3DLVERTEX` from a v2 vertex at `0x48be37`: colour = `ftol(f[3]*255)<<24 | ftol(f[0]*255)<<16 | ftol(f[1]*255)<<8 | ftol(f[2]*255)` (255.0 at `0x4e0790`, `_ftol` `0x4c790c` truncates). So the four floats after tu, tv are R, G, B, A. v1 vertices get 0xffffff (`0x48bcbd`).
- CONFIRMED (static): the mesh type that selects that path is 2 (pre-lit) at both mesh-creation calls into `0x489150` (`0x4809ac` in obj_mstx.cpp, `0x48516d`). Type 1, a `D3DVERTEX` with normals for Direct3D lighting, exists in the loader (`0x48bd0a`) but nothing in spel.dat asks for it. Every model is drawn at its baked colour, with no scene lighting.
- LIKELY: the colours modulate the texture (Direct3D's default texture blend). The render-state calls were not traced. A port that multiplies matches the start view of a Wine capture.

## The player's driving model decoded (session 5)

CONFIRMED (static, Ghidra plus disassembly) and CONFIRMED (runtime): the port, replaying the same inputs, follows the running original's speed, RPM, yaw rate and lateral velocity frame by frame (physics.md "Runtime check"). Full derivation in `docs/reference/physics.md`.

- `stuur_model = 0` drives the player through `0x417b50` → `0x419360`. It's a two-axle ("bicycle") model on one rigid body. The car-frame velocities, yaw rate, force and torque accumulators live in the engine's object record (0xe4 bytes, array `[0x563d80]`).
- The PhysN.dat engine fields form a quadratic torque curve, `(A·rpm + B)·rpm + C` (`0x418d50`). The drive force is torque × gear ratio × throttle × 0.0307. The upgraded ABS (game.ini `[PLAYER] ABS`, `0x54d0ac`) scales the brake ×1.2 / ×1.5, and the turbo (`0x54cfbc`) forces full throttle plus 4000 N.
- The "Magic Formula" tyre fields are used as `cos δ · (A·α + B·sin(C·α)) · load · 0.25` per axle above 10 m/s (`0x418ac0`). Below 10 m/s a separate model acts directly on yaw rate and lateral velocity (`0x418800`).
- Gears are picked from a shift table in the exe (`0x4f37b4`: 8.7 4.9 3.7 2.5 2.0 1.6), not from PhysN's ratios. Reverse is the brake pushing a stopped car, capped at -15 m/s.
- The body's mass is `Car_cfg.ini [leagueN]`'s Mass column (`0x419900` → `0x473370`), not PhysN's "Car weight" field 0. The yaw inertia is m/12 · (w² + l²) from the car mesh's bounding box ×0.1.
- The player integrates in 8 Euler substeps per frame (`0x475540`), heading 4096 units per turn (the exe's file says 1024; start-up code sets 4096, read at runtime). The keyboard throttle and brake ramp at 300/s and 320/s, and steering at a speed-dependent rate (1.1 → 0.5 per second between 5 and 75 m/s).

## Collision and ground following decoded (session 6)

CONFIRMED (static) and CONFIRMED (runtime) for a rail impact and the road
height on etappe0; full derivation in `docs/reference/physics.md`
"Collision" and "Ground and suspension".

- Contact is 2D. Each substep sweeps the car's box against boxes near it
  (`0x47d4a0`): the `.cmp` rails of the chunks within 1, as boxes 1 m deep on
  each rail's left, and the other cars. It uses a Liang-Barsky clip of each
  corner's path and returns the free fraction of the step. Turning is
  blocked when the turned box would overlap.
- On contact the player first moves along its velocity with the normal part
  set to +10 m/s (`0x475c80`). Then it gets an impulse with restitution 0.05
  (`0x47af10`), which also kicks the yaw rate (clamped) and sets a v_y that
  never moves the car. The port's impulses match the original's within 1–2%
  (v_y 6.345 / 6.296, 4.618 / 4.681, 2.781 / 2.757).
- The player's height and tilt come from a four-wheel spring model in the
  object callback `0x41ba00` (stiffness 40, damping 2, travel ±2.5 units,
  load transfer from the force accumulators). The car's matrix rows are
  built from the four wheel heights. Ghidra had not defined this function.
- Each wheel takes the first triangle under it whose normal has y above 0.4,
  from the land list, then road, then extra, in the chunk and then its ±1, ±2
  neighbours (`0x47a3c0`, `0x479cb0`, `0x479f10`). The port's car height
  matches the original's within 0.03 units along the first stretch.
- The "wheels on ground" count starts at 4 (`0x41bbe8`), so the forces'
  "> 1" gate never closes for the player. On the road it reads 8.

## The race loop decoded (session 7)

CONFIRMED (static), and CONFIRMED (runtime) where marked; derivation in
`docs/reference/race.md`, captures in `data/captures/race/`.

- The clocks are gm_clock timers on GetTickCount (18 records of 20 bytes at
  `0x54b768`): 0 the lap (capped at raser.ini `[MAPS]` arg 10 seconds), 3 the
  race, 11 a countdown of `checkpoint_value × checkpoint_speed` ms (50 s).
  The start line (13) resets all three once. CONFIRMED (runtime): one tick
  for all three on entering chunk 10 of etappe0.
- The game state `[0x54cb92]`: 1 start (intro camera, start lights), 0 race,
  3 finished, 6 game over, 4 exit; each non-race state runs an "action"
  (`0x429c80`) with init/update/end callbacks. The car is held until state 0
  and has no control outside it.
- The start lights are the type-13 object on the start-line chunk with
  anmtypes.ini type0 (`c_go1_anim`, 32 frames, 2750 ms); the race starts when
  its animation reaches the last frame (`0x43f1c0`, `0x451060`). CONFIRMED
  (runtime): the original steps the counter and frame exactly as read.
- The player starts on chunk (STARTCHUNK, or the chunk before the first 13)
  minus the grid position, which is the number of opponents (intel.ini
  `NrOpponents`, 4) or 0 with opponents off, on a `.dmp` waypoint of lane
  `position & 1`. **game.ini's `position` is never read.** CONFIRMED
  (runtime): chunk 5 with position 4 on etappe0, chunk 9 with position 0.
- The dispatcher `0x477260` fires one chunk: the higher-numbered of the
  previous and current chunk (chunk 0 across the wrap). So backing out of
  the finish chunk fires its 14 as an illegal finish. CONFIRMED (runtime).
- A lap is counted on 14 entered forwards while finish-valid (15) is set,
  which stays set; the race ends when the laps reach Nrlaps (1 on a
  highway). "LAATSTE RONDE" (45) shows only after a lap that set no record.
  CONFIRMED (runtime, etappe1 with the finish moved): lap 1 on the first
  forward entry, lap 2 and the finish on the next.
- `checkpoint_money` = what is left of the 50 s countdown at the finish ÷ 50:
  (50 000 − race ms) ÷ 50. CONFIRMED (runtime): 971 for a 1413 ms race, 602
  for 19863 ms. This explains session 4's 1000 (the countdown never started).
- The countdown never ends a race: its time-up check `0x438df0` has no
  caller (STRONGLY SUPPORTED). No shipped track has a checkpoint (45), and the
  checkpoint HUD is unreachable.
- Trigger 9 sets a flag nothing reads (STRONGLY SUPPORTED: inert).
- The finish screen accepts a key after 1.5 s and the game-over screen after
  1 s; both end in state 4, after which game.ini is written. The quit
  question (J/Y) and the pause stop timers 0, 3 and 11.


## AI racers (session 8)

Details in docs/reference/ai.md.

- There is one AI model. `ai_model` is read into [0x54cc26] (0x435ea1), and
  nothing reads it. STRONGLY SUPPORTED.
- Racers drive a kinematic carsN.dat model, not the player's PhysN.dat
  model (0x401c50, 0x418150, 0x417e70). Top speed is carsN field 23.
  STRONGLY SUPPORTED.
- Personalities come from opponent.ini parameter words:
  - NOVICE / NORMAL / SKILLED set the skill: 15 / 17 / 19.
  - IRRITATING / AGGRESSIVE / PUSHING pick the state-machine behaviours
    20–23.
  - TARGETPOS lists ten wanted places by tenth of the race.
  - Every shipped entry is IRRITATING. CONFIRMED (data and 0x40fcc0).
- A racer chooses its path from five lane candidates: same lane, lane ±1,
  and the slowest car ahead (0x40e990). This is not A2's DFS ScanPath.
  STRONGLY SUPPORTED.
- Race positions compare progress counters. A racer's counter starts at its
  chunk lead on the player (0x408083) and the player's at 0. Each counter
  moves by the chunk distance on every chunk change. STRONGLY SUPPORTED.
- Racer clocks are timers 8, 9, 10, 12, 13 and 14, started at the start
  line. At the player's finish, unfinished racers get an extrapolated time.
  All are re-ranked by time around the player's place and written to
  `[RACERS]` as `i=car,place,ms`. STRONGLY SUPPORTED. This agrees with the
  Wine run's `n=n,0,0`.
- CONFIRMED (runtime, `tools/research/probe-ai.py`): the racers' kinematic car
  matches the original:
  - the same speeds to 0.01 from the start lights until two cars touch;
  - one racer followed for 40 s with the original player replayed into the
    port.
  The IRRITATING state rules match too, including their frame-by-frame
  flip at 0 and 6–7 chunks ahead. Racers push and jam each other in the
  original (car-to-car contact, not ported). ai.md "Runtime check".
- CONFIRMED (code and runtime): game.ini `VISIBLECHUNKS` (30, minimum 10)
  sets the window of chunks, player ± 2·N, in which objects are stepped.
  Below 10 fps it is lowered by 1 per frame to 25 (or 15). Racers bypass the
  window through object +0x64 = 1.
- STRONGLY SUPPORTED (disassembly; one runtime hit on the same frame): car
  against car `0x47a6c0` is a two-body impulse worked in world space, with
  the mean restitution. It has no test that the bodies approach, and its yaw
  kick is not quartered. Racers get no bounce re-sweep. Racers 0 and 2 tow
  their trailers as separate bodies (object +0x40). physics.md "Car against
  car".

## Road traffic (session 10)

Details in docs/reference/traffic.md.

- There is one traffic model. `traffic_ai_model` is read into [0x54cc2a]
  and nothing reads it. `[Options] traffic` ([0x54cc4e], default 0 through
  0x492ec0) switches traffic on. STRONGLY SUPPORTED.
- traffic.ini `[Traffic Track n]`: COUNT, MAX_TRAFFIC_LEFT/RIGHT and
  entries `[keywords,…,] name, count` (0x40b320). RANDOM picks by
  percentage; without it the n-th car takes the first entry whose running
  count sum passes n (0x40b600). PERCENT_BASED is never read. The shipped
  file uses no keywords. CONFIRMED (code and data).
- Every shipped traffic car wants 17.5 m/s (MaxSpeed80 × 0.25). The stages
  carry no speed triggers (4/5/6/8), so the default trigger 8 applies.
  STRONGLY SUPPORTED.
- Cars are made behind the start (STARTCHUNK − 3k − VISIBLECHUNKS − 5) and
  are not stepped. The recycling 0x412d50 moves cars outside the player's
  chunk ± (VISIBLECHUNKS − 1) to the window's other edge (11 in 100 per
  frame). It places a car only on a free, unblocked waypoint. STRONGLY
  SUPPORTED.
- A car drives a depth-2 search over its waypoint links (0x40ba60). The
  search marks the wrong tried flag, and a backtrack keeps the failed
  child's waypoint. It steers at the second waypoint (0x40c230) and
  matches the slowest car on the path ahead (0x40bf40). STRONGLY SUPPORTED.
- The horn (`CarHorn`, game.ini EXTRA3) makes a car ahead give way:
  to the right-hand lane (state 7, link +0x18), else the left (state 8,
  +0x1c), 0x40d430. It needs the player on one of the 5 waypoints behind
  it (10 for GRANNY, 3 for BLIND, keywords no shipped traffic.ini uses).
  The car stays in 7/8 after the horn stops, until a hit or the
  recycling. CONFIRMED at runtime (data/captures/traffic/e0_horn.txt); link
  +0x18 (lane +1) is the car's right in 7592 of 7593 `.dmp` links of
  etappe0–5.
- The waypoint blocked bit is type & 4. Whole sides are blocked in
  etappe0 (side 0, chunks 1–50), etappe1 and etappe2 (traffic.md "Blocked
  lanes"). CONFIRMED (code and data).
- `.dmp` f1 is never 10, so the red-light stop (state 1) never fires in
  the shipped stages. Trigger 44 (etappe0 chunk 498) sends traffic into
  state 2 ("Ontrack" +0x5c = 0). STRONGLY SUPPORTED.
- Only etappe1 has a type-10 path 0, so its road traffic is freed once it
  is more than VISIBLECHUNKS − 1 chunks from the player (0x40d4c0). The
  freed objects keep their waypoints and block the recycling, so the
  traffic dies out. CONFIRMED at runtime (`data/captures/traffic/e1_idle.txt`).
- CONFIRMED at runtime (`tools/research/probe-traffic.py`, traffic.md "Runtime
  check"):
  - the spawn chunks and waypoints, and the 17.5 m/s cruise;
  - a side-0 car on etappe0 stops dead on chunk 52, where its side is
    blocked ahead;
  - a car past trigger 44 coasts at constant speed into the end of
    etappe0's highway;
  - the light stays red on etappe0;
  - `[Traffic Track n]` is numbered by the etappe.
- The collision callback (object +0x70) fires only on a new touch:
  0x475540 calls it when +0x60 was 0 and clears +0x60 after a substep
  without a hit (0x4758a6, 0x475929). CONFIRMED (code; the runtime state-3
  timers agree).

## The police (session 11)

docs/reference/cops.md; data/captures/cops.

- The cops are the type-9 `.omp` objects (`police01_ANIM`, 3–13 a stage)
  and two spare roadblock cops. A cop without a chase tests the chunk 2
  behind its own: a racer at or above its trigger speed limit, or the
  player above MaxSpeed60/80/120/NoMaxSpeed for speed trigger 4/5/6/8
  (0x40abe0). CONFIRMED at runtime (cops chased racers, and the player
  with the opponents off).
- A chase is a record 6–29 in state 24 running a `cops.ini` tactic: a
  list of steps (BESIDE, SIGN, INTO, MEGAPHONE, HANDBRAKE, FRONT,
  ROAD_BLOCK, PUSHING, STATUS) each held for its value in seconds of being
  engaged (0x4052d0). CONFIRMED (code).
- The pick of a cop type's own tactic indexes pair t of tactic *type*
  instead of tactic t (0x403950). CONFIRMED at runtime: a COP0 cop ran
  tactic 0 from its 4th pair.
- The catch: the target below √50 m/s within √25000 units (24 → 5,
  0x4055c0). The player's catch is game state 8 for 4 s of wall time;
  the third one ends the race with GEARRESTEERD (0x4287b0). CONFIRMED at
  runtime for the catch and the 4 s; the third arrest from code.
- The give-up distance (50 chunks) and the stop speed are constants in
  the tests, matching intel.ini's GiveUpDist and StopSpeed without
  reading them. STRONGLY SUPPORTED (no read found in the tests).
- The city-stage chance of a chase start divides by the target's +0x68
  (its time since its last chase; [0x54d050] for the player): go ahead
  when 5000·dt ≥ (rand() % ftol(t))·200. CONFIRMED (code, 0x40636b).
- The handler pass 0x474d50 runs an object's handler only when +0x58 ≠ 0
  and it is within ± 2·VISIBLECHUNKS of the player, or +0x64 ≠ 0; parked
  cops have +0x64 = 1. CONFIRMED (code).
- A roadblock takes the first free record from 0 (0x406210), so with
  fewer than six racers it lands in a racer slot: the racers' rules have
  nothing from state 26 (no arrest by a roadblock) and 0x4066b0 refuses to
  free it, so there is one roadblock a race. STRONGLY SUPPORTED (static;
  not seen at runtime).
- Ported (cops.c). Scripted runs reproduce the chase of the
  player, the catch and game state 8, the stand and drive-off, the cops
  taking racers, and a roadblock. One difference: the chasing cop on
  etappe0 pushes the parked cop ahead of it along, where the original gets
  free after about 27 s (cops.md "The port").

## A car that gets stuck

- CONFIRMED (matched): `CollideWithObject` (0x47a6c0) turns the speed between two objects around without looking whether they are already moving apart. `CollideWithRail` (0x47af10) does look. And a step in which a corner starts and ends inside the other box is not made at all (`ClipLine`, 0x47dfb0). So when two boxes overlap by more than one step, a car that backs away is thrown back in every step.
- CONFIRMED (runtime, the original under Wine): on stage 1 the player's car was put with its front in a bend sign (object 990) by writing its place to memory, and then the brake was held for 6.4 seconds. 0.02, 0.3 and 1.5 units deep it did not move at all. 0.0005 deep it got free, and so did a car that stood 3 units from the sign.
- CONFIRMED (the port): it also happens by itself. A test driver got stuck on that sign 0.0005 deep, with 40 ms for each picture, and did not get free any more. Not seen: the original getting stuck by itself.
- The port keeps this. In a test, the same look as for rails freed the car.

## Compilers and the start of the matching decompilation (session 12)

- CONFIRMED: `spel.dat` and `VRacer.exe` were built with Visual C++ 6.0 SP3, `Menu.exe` with the first release of Delphi 5 and Borland's debug units. Evidence and options: [COMPILER.md](../COMPILER.md).
- CONFIRMED: `VRacer.exe` has six functions of its own (0x401000–0x4014df), all matched. `ReadMenuExitCode` (0x4010c0) calls `sprintf` without its first argument, and 856 bytes at 0x407ab8 are never used.
- CONFIRMED: `Menu.exe` has 129 units with exact borders, from the table that its entry point (0x493168) passes on. `DIB` and `DXClass` are DelphiX's.
- CONFIRMED (matched): `CoolBug` is the menu's debug log. `TDebug` writes the time, an indent per call level and the text to the file in `DebugFileName`, and switches itself off when that fails.
- CONFIRMED (matched): `IniStuff` reads the INI files and logs every section or key that is missing. A missing file or section raises an exception.
- CONFIRMED (matched): `DIBUtils` replaces `(IMAGEBASE)` in the names of pictures by the environment variable `IMAGEBASE`.
- CONFIRMED (matched): a `[TUNEUPS]` line in `STATIC.INI` is name, price, and the change in speed, acceleration, brakes and handling. The menu reads all six values.
- CONFIRMED (matched): a saved character result is the next undriven track, the points, one byte, the damage, the turbo and four bytes for the tune-ups, in that order (0x46cb90). MainForm (0x48e669) adds `RR_WINALL` by that one byte of all five characters, so it LIKELY says that the player won with the character.
- CONFIRMED (matched): a `SaveGame<n>.rcr` is a header (name in 33 bytes, file number, current character), the settings with the controls, the choices for a quick race, the results of the five characters and the track to drive (0x46a608).
- CONFIRMED (matched): before a race the menu writes the controls, the player and the track to `GAME.INI`, and the resolution, the volumes and the DirectX driver to `RASER.INI` (0x46b1c4). For a quick race it can write `CAR=5`, a car that no character has; which car that is, is open.
- CONFIRMED (matched): the menu's volume runs from 0 to 100; the game gets 100 - 10^(2 * (100 - volume) / 100), between 1 and 100 (0x46a1f0).
- CONFIRMED (matched): `MENU.INI` keeps the high scores, the last player, and an exit code: 40 when a quick race or a normal race was chosen, 255 otherwise (0x46ea68). LIKELY `VRacer.exe` starts the game on 40.
- CONFIRMED: Davilex compiled `DisplayModeUtils` without the optimizer and with range, overflow and assertion checks.
- CONFIRMED (0x494fbc): the display settings screen uses a table of ten modes, six of them with a size: 640x480, 800x600, 320x200, 1024x768, 1280x1024 and 1600x1200, all with 16 bits per pixel. The other four are zero.
- CONFIRMED (matched, 0x468340 and 0x468590): the overlay of the head-up display is drawn through an IDirect3DDevice2. The calls use its slots for GetRenderState (0x58), SetRenderState (0x5c) and SetTransform (0x68). This settles the Direct3D 2 question above for the overlay.
- CONFIRMED (string at 0x4f6050): the game includes the 3D library's header `..\..\Libs\Win3DLib\Include\d3dev.inl`, from `D:\Work\RED\Game\prog\`, so it was built against a copy of the library in `D:\Work\Libs\Win3DLib`. The inline functions in it check every call and print the file, the line and a message such as `*FOG* error setting transform state`.
- STRONGLY SUPPORTED (matched, 0x468590): the device (0x58b1d4), the projection matrix (0x58b114), the view matrix (0x58b154), the last z-buffer state (0x58b214) and the last filtering state (0x58b22c) are members of one object, `D3dDevice` at 0x58af78 (`src/spel/engine/d3dev.h`). With separate variables the compiler reads the device before it copies a matrix; with one object it reads it after, as the game does (scratch test with VC6 SP3).
- CONFIRMED (matched): the overlay draws with the projection that `CHudManager::Init` (0x466530) makes (near 0.99, far 10000, field of view pi/2), and puts the game's matrices back afterwards. It turns on linear texture filtering when its flag is set, and alpha blending (source alpha, inverse source alpha) when two other flags are set.
