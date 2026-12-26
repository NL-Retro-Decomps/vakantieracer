# spel.dat — module map (initial, session 1)

From the 156 source paths in `data/spel_src.txt`. Function addresses come
later, from the assert strings (`__FILE__`/`__LINE__` pairs) that carry these
paths. Module roles are read from file names and, where marked, from A2 Racer
II's spel.dat, which shares 82 of the module names. A role taken from A2 alone
is LIKELY, not confirmed.

## Trees

| tree | files | content |
|---|---|---|
| `D:\Work\RED\Game\prog\` | 87 | the game |
| `D:\Work\RED\Engine\prog\` | 11 | road, rails, driver map, objects, camera, bounding boxes |
| `C:\libraries\dx3d\` | 16 | Direct3D wrapper: D3dev, Viewport, Mesh, Material, Light, Object3d, Animsys, Tga, Txformat, Math3d |
| `C:\libraries\dxdraw\` | 20 | DirectDraw 2D, files (Fileio, Filepath, cdrom), INI, palette, PCX, BMP, sprites, fonts, forms, sound, mixer, mouse |
| `D:\Work\InputLib\prog\` | 8 | C++ input: CInputManager, CBindedAction, CInputCommand, keyboard / mouse / joystick / DirectInput devices |
| `C:\work\sound_lib\` | 5 | CSndEngine (`csndeng`, `csndsrc`, `csslist`, `cstlist`, `misc`), version string from Sep 1999 |

"RED" is LIKELY the engine's internal name (A2's sources lived under `C:\work\A2racII\`).

## Game modules (`RED\Game\prog`)

| group | modules | in A2? |
|---|---|---|
| main loop | Main, Gm_main, gm_init, Gm_ini, gm_body, gm_clock | yes |
| player | plr_main, plr_car, input | plr_* yes |
| cars | Car_main, car_whl, car_phys, car_data, car_snd, car_twk, Car_Parts, car_trailer, Car_cops | Car_main, car_whl, Car_cops |
| AI | ai_main, ai_fsm, ai_path, ai_wmap, ai_cops, ai_racer, ai_new, ai_nwtrf, ai_radio, ai_carc, ai_cfun | main, fsm, path, wmap, cops, racer, cfun |
| paths | pth_main, pth_heli, pth_cop, pth_trfc | main, heli |
| events | ev_main, ev_cops, ev_flits, ev_g_ovr, ev_tank | main, cops, g_ovr |
| triggers | Tr_finis, tr_tchk | yes |
| graphics | gfx_main, gfx_asci, Gfx_dasb, gfx_flag, gfx_pbar, gfx_radr, gfx_shdw, gfx_skid, gfx_sky, gfx_sprk, gfx_wolk | all but Gfx_dasb |
| HUD | Hud_Manager, Hud_Composite, Hud_Element, Hud_Font, Hud_FixedString, Hud_String, Hud_PropString, Hud_IniFiller, Hud_Utils | no |
| overlays | Overlay, Ovl_Dashboard, Ovl_Portraits, Ovl_Requestors, Ovl_Statistics, Ovl_WaitScreen | no |
| particles | Par_Main, Par_Birds, Par_CarParts, Par_Dirtpieces, Par_Leafs, Par_Mail, Par_Paper, par_spark, Par_Trash | no |
| animation | anm_main, anm_type, anm_check, Menuanim | Menuanim |
| scripting | script (Davi-Script) | no |
| other | snd_main, prt_main, lan_main, tob_main, cm_main, console, RaceConsole | snd, prt, lan |

LIKELY: `Overlay.cpp` and the `Hud_*` classes (`Hud_IniFiller`) read
`overlay.ini` (sections COMPOSITES, ELEMENTS, STRINGS, FONTS, PLAYER_0..5,
OVL_* icons), so the HUD layout is data. Not yet traced.

## Engine modules (`RED\Engine\prog`)

Bbox, cam_main, Ifc_main, obj_main, obj_mstx, obj_phys, Rd_chunk, rd_drmap,
Rd_main, rd_rail, tmg_main. All but Ifc_main and obj_mstx exist in A2.

## Link map (session 3)

From `tools/research/annotate.py` (5,378 functions; 613 reference a source path):
`data/spel_source_files.txt` gives the address range of every source file
that logs its path, `data/spel_dat_funcs.tsv` every function with its
strings and name candidates. CONFIRMED for the ranges listed in the srcmap
(each function in a range references that file's path); the block edges
below are where the attributed ranges change.

| VA range | block | notes |
|---|---|---|
| 0x401000–0x433d30 | Game: ai_*, Car_*, car_*, cm_main, ev_*, gfx_* | alphabetical (ai_carc 0x4018c0 … gfx_wolk 0x432e20) |
| 0x433d30–0x441970 | Game: gm_*, plr_*, snd_main, tob_main, Tr_finis, tr_tchk | gm_body 0x433d30, Gm_ini 0x435c90 (all game.ini reads), plr_main 0x43c1c0 (player stats) |
| 0x441970–0x44f7e0 | Game: Main, Menuanim, lan_main, Par_*, prt_main, pth_* | a second alphabetical run |
| 0x44f7e0–0x45be60 | Game: anm_*, input, console, RaceConsole, script | input.CPP is 0x4513a0–0x456170 |
| 0x45be60–0x470940 | Game: Davi-Script bonus events, Hud_*, Overlay, Ovl_* | CBonus event dispatch 0x45bc70–0x45c3d0 |
| 0x470940–0x472c30 | sound_lib: csndsrc, csslist, cstlist, csndeng, misc | |
| 0x472c30–0x481700 | Engine: obj_main, Ifc_main, tmg_main, rd_drmap, Rd_chunk, obj_phys, Rd_main, Bbox, cam_main, obj_mstx, rd_rail | not alphabetical |
| 0x481a00–0x4914a0 | dx3d: Object3d, Animsys, Math3d, D3dutils, text, Mesh, D3dev, Material, Tga, D3dlib, Viewport, Str, Txformat, D3devdsc, D3dinfo, Light | |
| 0x4916b0–0x49c710 | dxdraw: Initlib, surface, Inifile, Fileio, Font, Pal, Rcpcx, Sound, Pformat, Clipblit, ascii, Sprite, Hwinfo, Filepath, Msg, Mixer, Bmp, Mouse, cdrom, Forms | |
| 0x49c710–0x4b0a40 | **Davi-Script runtime library** (no source paths; C++ with STL) | 479 functions: object-file loader and linker ("Link: Item not found", "Construct RT Unit", "%d link errors"), interpreter ("Execute skipped: function %s not defined"), class/function/procedure tables, version check |
| 0x4b0a40–0x4b9020 | InputLib: CInputManager, CKeyboardDevice, CInputCommand, CBindedAction, CMouseDevice, CJoystickDevice, CInputDevice, CDirectInputDevice | |
| 0x4b9020–0x4df832 | MSVC C++ standard library (iostreams, locale) and CRT | 1,073 functions |

Name candidates come from the engine's own debug strings ("Entry
load_player_info", "skelet2d_init_2d_lib()", "(load_palette_info) …"); only
54 functions have one, so most naming is still to do by hand.
