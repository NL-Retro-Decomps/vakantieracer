# Hypotheses

Unproven but plausible claims, with the evidence that suggests them. Confidence levels per AGENTS.md.

## Launch flow

- **SETTLED (session 2, CONFIRMED):** VRacer.exe is the shell and the menu answers through `Menu.ini [General] ExitCode` (40 = race), not its exit code. See discoveries "VRacer.exe is the shell".
- **SETTLED (session 7, CONFIRMED):** spel.dat's half of the exchange: what it reads at start-up and writes back, checked on two finished races (race.md). game.ini's `[PLAYER] position` is written but never read by spel.dat; the start position is the opponent count.
- LIKELY: menu and game exchange career state through `data/game.ini`, as in A2. Its sections (`[ETAPPE]`, `[LEAGUE]`, `[PLAYER]`, `[RACERS]`, `[BEST TIMES]`) match that role; Menu.exe has both `game.ini` and `raser.ini` strings.

## Rendering

- LIKELY: Direct3D 2 immediate mode through Davilex's `dx3d` library (the successor of A2's `dplib`/`win3ddp`). Evidence: `IID_IDirect3D2`, `IID_IDirectDraw2`, `IID_IDirect3DTexture2`, HAL/RGB device IIDs; `C:\libraries\dx3d\D3dev.cpp`, `Viewport.cpp`, `Material.cpp`, `Light.cpp`. Not yet traced to the QueryInterface call.
- LIKELY: `Menu.exe` draws with DirectDraw (it imports DirectDrawCreate) and plays its AVI and MPEG videos through DirectShow (ActiveMovie), hence the `dxmedia` installer on the CD. Its imports show only `mciSendCommandA` for media; DirectShow is COM (`CoInitialize` is imported) and would not show as a DLL import.

- **SETTLED (session 5, CONFIRMED):** the `.rmp` vertex colour is `0x00BBGGRR`. See discoveries "Vertex colours". Still open: why the original's road looks less saturated than the port's plain multiply.
- LIKELY (session 5): `.omp` `rot_y` is degrees about the vertical axis, as in A2. Rotating by it puts every house front and wall on stage 0 along the road in the port viewer; nothing was read from the binary.

## Track data

- LIKELY: the `.rmp/.pmp/.cmp/.dmp/.omp/.pth` formats are revisions of A2 Racer II's, read by the same `Rd_chunk.cpp`/`rd_rail.cpp`/`rd_drmap.cpp`/`obj_main.CPP`/`pth_main.cpp` modules. The leading `ff ff ff ff` in `.rmp` and `.pth` may be a version marker (A2's `.pth` starts with it too).
- SPECULATIVE: `.hbp` (8 bytes, `ff ff ff ff 00 00 00 00` in both shipped files) is an empty list of the same shape as an empty `.pth`; `etappe5.pth` is byte-identical.
- **SETTLED (session 2):** spel.dat never opens `etappeN.ibi` (strace).
- SPECULATIVE: `rcs.CHK` holds an 8-byte check record per `rcs.ind` entry (size, checksum or timestamp). It is LIKELY unused at run time: none of spel.dat, Menu.exe or VRacer.exe has a `.chk` string, the strace runs never opened it, and the installer does not copy it (session 4). It may be a build or mastering leftover.

## Physics

- LIKELY: the player's wheel sub-objects are 0 front -x, 1 front +x, 2 rear -x, 3 rear +x. `0x41ba00` builds the forward axis from (P1 - P3) + (P0 - P2) and the right axis from (P3 - P2) + (P1 - P0), which fixes front/rear and the side up to the sign of Car_cfg's x. The port's matching heights and pitch samples agree.
- LIKELY: the mesh table's box points +0x10, +0x1c, +0x4c, +0x40 are (lo x, lo z), (hi x, lo z), (hi x, hi z), (lo x, hi z). The rail-impact check would likely have failed with any other order.

## Gameplay

- **SETTLED (session 2):** the three leagues are the menu's three difficulty levels; `cars/Phys/L_anim` files follow `[LEAGUE] league`. See discoveries "The original runs under Wine".
- **SETTLED (session 4, CONFIRMED):** pickups are scripted in Bonus.dso. See discoveries "Davi-Script and the pickups decoded".
- **SETTLED for the police (session 11, CONFIRMED):** the police keeps A2's skeleton (type-9 cops, a chase from the cop's chunk, game state 8, three arrests) and adds cops.ini tactics and roadblocks; see docs/reference/cops.md. Still LIKELY: speed cameras (`ev_flits.cpp`) and fuel (`ev_tank.cpp`) carry over from A2.
- SPECULATIVE: `car_trailer.cpp` and `Car_Parts.cpp` mean cars can tow trailers (caravans, given the holiday theme) and shed parts in crashes (`Par_CarParts.cpp`).

## Race loop

- LIKELY (session 7): the player's start spot uses the `.pmp`'s second waypoint list (race.md "Where the player starts"; open question 37).
- STRONGLY SUPPORTED (session 7): the highway countdown (timer 11) never ends a race and the checkpoint system (trigger 45, its HUD) is unused in the shipped game: `0x438df0` has no caller, no track has a 45, and the HUD's mode never reaches 3. Its only effect is `checkpoint_money`.

