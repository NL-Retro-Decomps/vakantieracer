# Architecture map (preliminary, session 1)

Derived from imports, embedded source paths, INI files and data files.
Confidence levels per AGENTS.md; the flow arrows are hypotheses until the
shell is disassembled.

```
                     ┌─────────────────────────────────────┐
                     │  Shell: data/VRacer.exe             │
                     │  C:\work\M25\Motor\main.cpp         │
                     │  reads MenuData\Menu.ini            │
                     └──────────────┬──────────────────────┘
                                    │ CreateProcess + WaitForSingleObject
             ┌──────────────────────┴──────────────────────┐
             ▼                                             ▼
  ┌──────────────────────────┐                 ┌───────────────────────────┐
  │ MenuData/Menu.exe        │                 │ data/spel.dat (MSVC 6)    │
  │ Delphi 4/5 VCL app       │                 │ D:\Work\RED\Game\prog     │
  │ 800x600 BMP screens      │◄── game.ini ───►│ D:\Work\RED\Engine\prog   │
  │ AVI/MPEG via DirectShow? │  (etappe,league,│ gm_* loop, plr_*, Car_*,  │
  │ menu.ini, MenuCaps.ini,  │   car, money,   │ ai_*, pth_*, ev_*, gfx_*, │
  │ static.ini               │   damage,       │ Hud_*, Ovl_*, Par_*,      │
  │ DirectDraw, DirectSound  │   finished,     │ anm_*, script (Davi-Script│
  └──────────────────────────┘   times, ...)   │ → bonus.dso)              │
                                               └────────────┬──────────────┘
                                                            ▼
             ┌────────────────────────────────────────────────────────────┐
             │ C:\libraries\dx3d   Direct3D 2 wrapper (D3dev, Viewport,   │
             │                     Mesh, Material, Light, Animsys, Tga)   │
             │ C:\libraries\dxdraw DirectDraw 2D, Fileio (rcs.ind/IMG),   │
             │                     cdrom, Inifile, Pcx, Bmp, Sprite, Font │
             │ D:\Work\InputLib    DirectInput C++ classes                │
             │ C:\work\sound_lib   CSndEngine (DirectSound)               │
             └────────────────────────────────────────────────────────────┘
```

## Differences from A2 Racer II that shape the work

- The menu is a different program in a different language (Delphi, not
  MSVC/winlib). A2's `port/src/menu/` cannot be adapted line by line; the
  screens must be rebuilt from Menu.exe's forms and the MenuData bitmaps.
- Videos are MPEG-1 (intro) and Cinepak AVI (character clips), not Smacker.
  The port needs decoders for both (A2's port decoded Smacker).
- The HUD and overlays look data-driven (`overlay.ini`).
- Pickups run in a bytecode script (`Bonus.dso`); the port needs either a
  Davi-Script interpreter or a reimplementation of the one script.
- Three leagues, each with its own car set and physics file.
- The 3D engine, road chunks, rails, driver map, traffic, cops and the
  archive formats are LIKELY close to A2's, which is where A2's port code
  should carry over with the least change.

## Data flow

| data | read by | notes |
|---|---|---|
| `rcs.ind` + `rcs.IMG` | spel.dat (`dxdraw\Fileio.cpp`, LIKELY) | models, textures, sounds, fonts |
| `Rc.ind` + `Rc.img` | spel.dat | sprites (A2 format) |
| `etappeN.*` | spel.dat (`RED\Engine\Rd_*`, `obj_*`, `pth_*`) | per-stage track |
| `raser.ini` | spel.dat and Menu.exe | engine settings |
| `game.ini` | spel.dat and Menu.exe | handoff and options |
| `overlay.ini`, `Car_cfg.ini`, `opponent.ini`, `cops.ini`, `traffic.ini`, `sound.ini`, `car_snd.ini`, `*_anim.ini`, `anmtypes.ini`, `intel.ini`, `language.ini`, `garage.ini`, `ing_menu.ini` | spel.dat (LIKELY) | gameplay tables |
| `cars0..2.dat`, `Phys0..2.dat` | spel.dat (LIKELY) | per-league cars and physics |
| `Bonus.dso` | spel.dat (`script.cpp`) | pickup script |
| `MenuData/*` | Menu.exe | menu art, sound, video, `menu.ini` |
| `intro1.mpg` | Menu.exe (`menu.ini INTROAVI`) | intro video |
