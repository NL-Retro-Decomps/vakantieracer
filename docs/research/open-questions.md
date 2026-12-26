# Open questions

## Launch / process flow

1. **RESOLVED (session 2).** VRacer.exe runs `menu.exe /FirstTime`, then reads `Menu.ini [General] ExitCode` from its current directory (the process exit code is ignored). 40 runs `spel.dat` and then `menu.exe /Default`; anything else quits. See discoveries "VRacer.exe is the shell".
2. **RESOLVED (session 7).** The menu's writes were observed (discoveries "The original runs under Wine"); spel.dat's write-back is read from code, its not-finished branch checked at runtime (session 3), and two finished races (a highway and a two-lap circuit, finish moved in a copy) wrote what the code reads (discoveries "The race loop decoded", race.md "The write-back"). Open: `[RACERS]` with opponents, which needs a finish against them.
3. Is `PREVSTATE` / `CURRENTPLAYER` in `menu.ini [GENERAL]` the menu's own resume state?

## Runtime (Wine)

27. **RESOLVED (session 4):** the installer flattens `data\` and `data\MenuData\` into one directory, and the shortcut starts VRacer.exe there. See discoveries "The installed layout". `rcs.chk` is named in none of the three executables (no `.chk` string in spel.dat, Menu.exe or VRacer.exe).

4. **RESOLVED (session 2).** All three run under wine-9.0: spel.dat with `NOCD` (A2's bypass, at 0x49abd0), Menu.exe with a Wine `cdrom` drive holding the disc. See runtime-wine.md. (Original text:) Do VRacer.exe, Menu.exe and spel.dat run under Wine? A2's game ran without a CD through a `NOCD` environment variable; this game has `cdrom.cpp` ("[Checking cdrom]") and a "pop_nocd" popup in the menu. What does the CD check test, and can it be satisfied or skipped without patching?
5. **RESOLVED (session 2): yes**, with every archive read logged as in A2. (Original:) Does `raser.ini [HELPDESK] DEBUGON=1` still write `debug.txt` with per-file reads, as in A2? That trace settled most of A2's archive questions.
6. Does Menu.exe need DirectShow (dxmedia) under Wine for `intro1.mpg` and the character AVIs, and does Wine's quartz play MPEG-1 system streams?

## Rendering

7. Where does spel.dat query `IID_IDirect3D2` (VA 0x4E1558 is the GUID), and is the device and draw path the same as A2's (DrawIndexedPrimitive with D3DTLVERTEX, app-side transform)?
8. What do the `raser.ini [gfx options] alpha_blending` and `gamma` and `[options] filter` keys change in the renderer?

## File formats

9. **RESOLVED (session 3).** Both: v1 is A2's format (73 models, 72 copied from A2), v2 adds RGBA vertex colours behind a `0xffffffff` marker (1,296 models). See file-formats.md ".d3d". Session 5: CONFIRMED R,G,B,A into a pre-lit D3DLVERTEX; every mesh is pre-lit (discoveries "Vertex colours").
10. **RESOLVED (session 3).** `.rmp` = `0xffffffff`, a stale plane count, the chunk count (= `.pmp`'s), then A2's four plane lists with 120-byte planes (a colour per vertex). See file-formats.md "Track layouts".
11. **MOSTLY RESOLVED (session 3).** `.pmp`, `.cmp`, `.dmp`, `.omp` are A2's layouts unchanged (byte-exact on all stages). Open: `.pth`, and what the `.rmp` vertex colour does (session 5: CONFIRMED BGR into the D3DLVERTEX colour; discoveries "Vertex colours").
12. What is `.hbp`? Only etappe4 and 5 have one, and both are empty-looking 8-byte files.
13. **RESOLVED (session 2): not read** (strace, stages 0 and 4); `.hbp` is not read either. Why the files exist is unknown. (Original:) Is `etappeN.ibi` read at all, and why does etappe4 lack one?
14. `rcs.CHK`: what are the 8 bytes per entry?
15. **RESOLVED (session 4):** carsN.dat is A2's 31-float block A, 20 records, no block B; PhysN.dat is a new 60-float physical model with three upgrade tiers, not A2's 0x484B18 table. See discoveries "carsN.dat and PhysN.dat decoded". Session 5: the stuur_model=0 path is decoded (docs/reference/physics.md; A/B/C are a quadratic torque curve). Session 5 (runtime): the port follows the original frame by frame (physics.md "Runtime check"). Open: the stuur_model=1 path. Session 6: ground following and rail contact are decoded and checked at runtime (physics.md "Collision", "Ground and suspension"). The tiers come from game.ini `[PLAYER] motor`, `banden`, `versnellingsbak` (0x4367c0, session 4).
16. **PARTLY RESOLVED (session 3).** All 31 `.fnt` are byte-identical to A2's, so A2's decoder applies. Open: which ones the new HUD uses.
17. **RESOLVED (session 4):** the `.dso` format and bytecode are decoded (`tools/research/dso.py`), and Bonus.dso is the only script spel.dat loads (the only `.dso` on the disc). Open: how the runtime binds the native methods and members (`ChangeFOV`, `CPlayer.damage`, ...) to engine code in `script.cpp`, and what JP/RET's three byte fields mean (no branch occurs in Bonus.dso).
18. Menu.exe's 5.5 MB of resources: Delphi forms (DFM) only, or also images and sounds? Do the forms give the screen layouts directly?

## Gameplay

19. **RESOLVED (session 2).** `MenuData/static.ini [TRACK0..5]`: Maastricht - Parijs, Parijs, Parijs - Lyon, Lyon - Marseille, Marseille, Cote d'Azur. raser.ini's "TRACK n" names are unused placeholders (LIKELY; not checked in code). See discoveries "static.ini".
20. **RESOLVED (session 4):** see discoveries "Davi-Script and the pickups decoded". Open: what FastForward's `force` 4000 does, whether respawn -1 means never, and how damage/turbo/money are clamped.
21. **PARTLY RESOLVED (session 2):** the league is the menu's difficulty (Makkelijk/Normaal/Moeilijk → 0/1/2) and selects cars/Phys/L_anim files. Open: how opponent.ini's levels and the career interact. (Original:) How do leagues, the three car sets and the AI skill levels combine in a career?
22. Trailers and car parts: what do `car_trailer.cpp` and `Car_Parts.cpp` do in play?
23. `game.ini [ETAPPE] british=0`: does a stage drive on the left (a British holiday stage), and what does the flag switch (traffic side, mirrored rails, the AI lanes)?
24. The particle effects (birds, leaves, mail, paper, trash, dirt): are they tied to objects, triggers or collisions?

30. **RESOLVED (session 4):** the trigger numbering is A2's; the tracks use only the race markers 9/13/14/15, and 44 is inert. See discoveries "Chunk triggers keep A2's numbering". Open: what trigger 2 (`REPAIR`) and 48–57 (cop radio) do in play, since no shipped track uses them; and what fills the other 2,048 bytes of the 2,436-byte chunk record.

31. **PARTLY RESOLVED (session 8):** car against car (`0x47a6c0`) is decoded and ported (physics.md "Car against car"). A racer-on-racer hit lands on the same frame as in the original. Open: its split, which a trailer probably changes (42), and the player hits in `data/captures/collision/straight.txt`, whose other car was not logged.
32. What reads body+0xbc and +0xc4, which the contact impulses push by 16·j/m along the normal? And what is the chunk-wide fallback plane (chunk record +0x3c..+0x44, +0xdc) the ground lookup uses when no triangle is found?
33. Why do the port's rail impacts land one frame before the original's in `left_wall.txt`? Candidates: the replay starts from a mid-frame sample, or a difference in the rounded heading of the boxes.

## Tooling

28. **RESOLVED (sessions 4, 7):** see runtime-wine.md section F. `checkpoint_money` is what is left of the 50 s countdown at the finish ÷ 50; that run never started the countdown, so 50 000 ÷ 50 = 1000 (race.md "checkpoint_money", CONFIRMED at runtime with 971 and 602). `position` is zero-based, STRONGLY SUPPORTED: the start position is the opponent count (the last of opponents + 1 cars, `0x437114`), and the finish caps it at that count; with opponents off the lone player writes 0.
29. **RESOLVED (session 4):** the clock starts when the player crosses the start line (trigger 13); see runtime-wine.md section F.

25. **PARTLY RESOLVED (session 3).** `tools/research/annotate.py` maps functions to source files and address ranges (spel-architecture.md "Link map"). Open: naming beyond the 54 functions with name strings, and a call graph.
26. **PARTLY RESOLVED (session 4):** forms extracted and handlers mapped to addresses (`tools/research/dfm.py`, `.work/menu_forms/`). Open: decompiling the handlers (no IDR-style tool yet), where captions come from. spel.dat's side is settled: `[PLAYER] motor/banden/versnellingsbak` set the PhysN.dat tiers (0x4367c0).

## Race loop (session 7)

34. What does the intro camera path before the start lights (`0x429f20`, `0x44c0d0`) follow, and where is it stored? The port starts the lights at once.
35. What does the player object's +0x50, set to 1 at the finish (`0x440684`) and restored after a respawn (`0x42a4c0`), switch?
36. **PARTLY RESOLVED (session 8):** ranking 0x40a650 and the [RACERS] write are ported (ai.md "Results"). The Wine run's `n=n,0,0` rows agree with them. Open: a runtime finish with started clocks, to compare the racers' times and places with the port's.
37. Is the second `.pmp` waypoint list what the runtime chunk record holds at +0x154 (the player's start lane, race.md "Where the player starts")? LIKELY from the file order; a runtime read of the record would settle it.


## AI racers (session 8)

38. What reads the racer record's trigger speed limit +0x80 (set by triggers 4/5/6/8)? The racers' speed 0x401910 does not.
39. What does the AGGRESSIVE keep-rule 0x414940 test? It looks at the waypoints 6/7 links away.
40. **RESOLVED (session 10):** engine object +0x58 is the "step this object" flag of 0x475540 (and 0x474d50), and it is 1 on racers at runtime. It is 0 for traffic cars that are made but not yet placed, and for those the recycling could not place (0x412e60). 0x414140 skips them.
41. Do 0x4060a0's null entries 11–24 of the racer table ever matter? A state-0 racer with no rule firing stays in state 0.
42. **MOSTLY RESOLVED (session 9):** the trailers are decoded and ported (physics.md "Trailers", trailer.c). The hitch is a spring-damper on the trailer only; the towing car feels it only when reversing past a quarter turn and, for the player, as a drag. Checked at runtime for an attached trailer at low speed (`e0_trail.txt`). Open: detaching, ghosting and the player's drag at runtime; the reversing drag's angle source.
43. **PARTLY RESOLVED (session 10):** a state-2 car coasts at constant speed at runtime, as the port does (traffic.md "Runtime check"). Open: what reads engine object +0x5c ("Ontrack", debug print 0x409cfb).
44. **MOSTLY RESOLVED (session 10):** at runtime a side-0 car on etappe0 stops on chunk 52, and etappe1's traffic is freed and dies out; the horn makes a car give way right, then left (data/captures/traffic). Open: whether a freed car's object is drawn and collides.
45. **RESOLVED (session 10):** `[Traffic Track <n>]` is numbered by the etappe (etappe1 makes the 12 cars of section 1).
46. **PARTLY RESOLVED (session 11):** the city-stage divisor is the target's +0x68 (cops.md "Starting a chase"). The police (cops.md "Open"): the `.pth` cops (state 19); whether intel.ini StopSpeed, GiveUpDist and ChaseTimeEasy/Hard are read anywhere (the tests use constants); at runtime: the third arrest's game over, a roadblock in a racer slot (no arrest, one a race), the give-up.
47. Why does the original's chasing cop on etappe0 get past the parked cop on chunk 321 after about 27 s, while the port's pushes it along (cops.md "The port")? Candidates: the response between two box-ground bodies, or a parked cop's object flags (+0x18 before a chase is not read).
