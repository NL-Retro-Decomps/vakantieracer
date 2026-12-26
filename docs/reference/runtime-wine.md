# Running the game under Wine (runtime tracing)

Session 2 result: **the shell, the Delphi menu and spel.dat all run under
wine-9.0 with no real CD, render correctly and take keyboard input; spel.dat
writes its full debug trace.** A Quick Race was started from the menu and
driven. Launcher: `tools/research/play-original.sh`.

Confidence levels per AGENTS.md.

## A. The two CD checks

### spel.dat: `Filepath.cpp`, with A2's NOCD bypass

- CONFIRMED: `find_program_cdrom` at **0x49abd0** (`C:\libraries\dxdraw\Filepath.cpp`, called from init_fileio 0x4345e0 with `("\DATA", "rcs.img")`) builds `x:\DATA\rcs.img`, then calls `getenv("NOCD")` (0x49ac2a, string 0x50dbb4). If the variable exists, `NOCD[0]` becomes the CD drive letter (global **0x590908**) and the function returns with no probe. Otherwise it walks the drive list (0x49a220, drives of the CD-ROM type) and stats the probe file on each, failing with "program installation check failed".
- CONFIRMED: the path resolver at **0x49acc0** tries the bare file name in the current directory first and only then `<0x590908>:<subdir>\<name>` ("failed goto path=%s"). So with the game's `data/` as the working directory, NOCD set to anything, no CD and no install are needed — identical to A2.
- CONFIRMED: a second check at 0x434480 compares the size of `x:\<NAME>` with `SIZE`, both from a `[CDCHECK]` section of game.ini (keys read at 0x43466a..0x43468f), logging "[CD check succeeded/failed". No shipped ini has `[CDCHECK]`, so it logs "[Not checking cdrom]", and the result is only logged either way.
- CONFIRMED (runtime): `NOCD=C wine ./spel.dat` from a copy of `data/` runs to the race.

### Menu.exe: looks for the intro on a CD-ROM drive

- CONFIRMED (runtime): with no CD-ROM drive the menu shows the `TfrmNoCd` popup "CD niet gevonden — Leg de Vakantie Racer CD-rom in de CD-rom speler" with buttons Ja / Nee / Negeren. With Wine drive `D:` pointing at the extracted disc and typed `cdrom` (registry `HKLM\Software\Wine\Drives`, `d:`=`cdrom`), no popup appears. No volume label was set, so the label is not checked.
- LIKELY (string "search on cd: intro not found - " next to the menu's flow code): it searches CD-ROM drives for `menu.ini INTROAVI` (`DATA\INTRO1.MPG`). The Negeren (ignore) button was not tried.

## B. Recipe

```sh
7z x -o.work/cd VRACER.iso
tools/research/play-original.sh          # VRacer.exe → menu → race
tools/research/play-original.sh spel     # spel.dat alone (reads game.ini)
```

What the script sets up, and why:

- A 32-bit prefix `.work/wp`; `D:` → `.work/cd` as a CD-ROM drive.
- **A Wine virtual desktop of 800x600** (registry `HKCU\Software\Wine\Explorer`).
  The menu runs at 800x600 and spel.dat switches to 640x480 (`RESOLUTION=3`).
  Without a virtual desktop the X root must match each mode exactly (A2's
  trap); spel.dat alone runs fine on a `640x480x24` Xvfb.
  `wine explorer /desktop=…,800x600 VRacer.exe` did not start the program
  under wine-9.0; the registry setting does.
- **`.work/play`: data/ with MenuData/ copied into it.** The shell runs
  `menu.exe` and `spel.dat` by bare name and reads `Menu.ini` from its working
  directory, so all three must be in one directory. No file names collide.
  The installer does the same (see "The installed layout" in discoveries).
- `raser.ini DEBUGON=1` for `debug.txt`.

Input: `xdotool` keys and clicks on the Xvfb display reach both programs
(DirectInput in spel.dat). Screenshots: `import -display :95 -window root`.
Sound plays through PulseAudio (CSndEngine picks the secondary driver).

## C. What the runtime showed

- CONFIRMED: the menu flow Hoofdmenu → Quick Race → Moeilijkheid (Makkelijk /
  Normaal / Moeilijk, "affects the maximum speed of the cars") → Quick Race
  (character and stage) → Start info (key help) → race. The intro video did
  not play on `/FirstTime`; the menu opened on "Nieuwe speler".
- CONFIRMED: starting the race, the menu rewrote three INI files whole (blank
  lines and trailing whitespace dropped, so not via WritePrivateProfileString
  edits alone):
  - `menu.ini [GENERAL]`: `PREVSTATE=1`, **`EXITCODE=40`**, `CURRENTPLAYER=0`.
  - `game.ini`: `[LEAGUE] league=1` (Normaal), `[PLAYER] car=0` (the chosen
    character's `indexingame`), `finished=0`, `damage=0`, `money=0`,
    `position=4`, `[OPTIONS] Nrlaps=1` (the stage's NRLAPS), `[INPUT]
    EXTRA3=32` (was 72 in the shipped file).
  - `raser.ini`: SOUND volumes, MUSIC `LAST`, and a new `[directx] index=0`.
  The shell then started spel.dat (process seen), which showed the "Etappe 1"
  map loading screen and the race.
- CONFIRMED: Quick Race screen values match `static.ini` and `menu.ini`:
  char0's bars, "Kwalificatie: 3e plaats" on Normaal (QUALIFYPOSITION
  `4,2,1`, so the values are zero-based places indexed by difficulty), and
  "Record 3:01:28 Smaksie" = `[HIGHSCORES] 0=181286` ms printed with
  `%d:%.2d:%.2d` as minutes, seconds, hundredths.
- CONFIRMED: car 0 (Sjonnie en Anita) tows a caravan in the race.
- Observed twice: the race clock stayed at 0:00:0 for 50 s without input and
  started once the throttle was held. Settled in section F: it starts when the
  player crosses the start line (trigger 13).
- Files the menu creates in its directory: `font1.dat`/`font2.dat` (TrueType
  Impact and a second Monotype face, extracted from resources) with
  `font1.res`/`font2.res`, `SaveGame0.rcr` (238 B, the player), and
  `MenuTrace.log`.

## C2. Reading spel.dat's memory (session 5)

CONFIRMED: under Wine spel.dat is an ordinary Linux process with the exe
mapped at its own addresses (image base 0x400000), so its globals can be read
from `/proc/<pid>/mem`. This host has yama `ptrace_scope` = 1, so only a
descendant's memory is readable; `tools/research/probe-physics.py` therefore starts
`wine ./spel.dat` itself, finds the process whose cmdline names spel.dat,
drives keys with xdotool and samples every 50 ms. The software-rendered race
runs at about 5.5 fps on Xvfb, so the game's dt is clamped to 0.1 s every
frame. Results: docs/reference/physics.md "Runtime check".

## D. Which files spel.dat opens (strace)

`strace --seccomp-bpf -f -e trace=openat` on `wine ./spel.dat`, 60 s per run,
loose files in the game directory (counts are opens; INI files read through
the profile API are reopened per key):

| run | per-stage / per-league files opened |
|---|---|
| etappe=0, league=0 | etappe0.rmp .pmp .cmp .dmp .omp .pth .ini, e00_anim.ini, L0_anim.ini, cars0.dat, Phys0.dat |
| etappe=4, league=2 | etappe4.rmp .pmp .cmp .dmp .omp .pth .ini, e04_anim.ini, L2_anim.ini, cars2.dat, Phys2.dat |

Always: rcs.ind/IMG, Rc.ind/img, Bonus.dso, raser.ini, game.ini, Car_cfg.ini,
car_snd.ini, cops.ini, intel.ini, opponent.ini, traffic.ini, language.ini,
overlay.ini, sound.ini, anmtypes.ini, gen_anim.ini.

- CONFIRMED: **never opened**: `etappeN.ibi`, `ETAPPE4.HBP`/`Etappe5.hbp`,
  `garage.ini`, `ing_menu.ini`.
- CONFIRMED: `CARSn.DAT`, `PHYSn.DAT` and `Ln_anim.ini` take n from game.ini
  `[LEAGUE] league`.
- The 30-second strace runs missed cars/Phys/opponent/traffic/pth: they are
  loaded after the track, and strace slows Wine down. Use 60 s and
  `--seccomp-bpf`.

## F. A finished race (session 4)

Recipe for reaching the finish without driving a stage: in a copy of
`data/` (here `.work/game`), set game.ini `[OPTIONS] startchunk=467` (the
stage 0 finish trigger 14 is at chunk 470) and `Nrlaps=1`, and patch that
copy of spel.dat at file offset 0x4060e (the `je` at VA 0x44060e) to six
NOPs. The patch is needed because starting past chunk 11 skips trigger 15,
and the finish handler 0x4405f0 ignores a finish without it ("car is trying
to finish illegal"). Then hold Up (VK 38) for about 15 s, tapping Right off
the left wall. Restore the copy afterwards.

- CONFIRMED (runtime): the log shows "car is finished", `juich.wav` plays,
  and a checkered results screen lists the five racers with their times
  (`data/captures/finish_results_s4.jpg`). Return/Escape on that screen did not
  leave it within 12 s; the process was killed, and game.ini had already
  been written.
- CONFIRMED (runtime): the finished branch of the write-back. Against the
  file before the run: `finished` 0→1, `lapcount` 0→1, `position` 0→4,
  `tracktime` and `lap_1_time` → 0, `checkpoint_money` 0→1000; `[RACERS]`
  rows `n=n,<a>,<b>` → `n=n,0,0`; `LAP_RECORD_E0_L0` and
  `RACE_RECORD_E0_L0` 133600→0. `money` (42) was rewritten unchanged.
- The zero times follow from the clock never starting (the run began past
  the start line, see below), and the zero then beat the stored records, so
  a record is kept as a plain minimum with no check for 0 (LIKELY; the
  comparison was not read).
- `position=4` with the player last of five suggests a zero-based place, as
  QUALIFYPOSITION is (LIKELY; the order on the results screen was not
  matched to characters).
- `checkpoint_money=1000` with no checkpoint passed: explained in session 7.
  It is what is left of the 50 s checkpoint countdown (timer 11) ÷ 50, and
  the countdown only starts at the start line, which this run never crossed
  (race.md "checkpoint_money").

### When the race clock starts

- CONFIRMED (static): trigger 13's handler 0x441470 is one-shot (flag
  0x4feed4, initially 1 in `.data`, cleared after the first call) and resets
  gm_clock.cpp timers 0, 11 and 3 through 0x434c10, which stores the current
  time (import at 0x4e0184) in the timer table 0x54b76c.
- CONFIRMED (static): the trigger dispatcher 0x477260 has one caller, the
  player-car update at 0x43abec, which passes the player object; so only the
  player fires chunk triggers through the table.
- CONFIRMED (runtime): started past the start line, the clock stays at
  0:00:0 for the whole run while the car drives to the finish.
- So the clock starts when the player crosses the start line, which is one
  chunk ahead of the start position. That matches the earlier observation
  that it stayed at 0 until the throttle was held (STRONGLY SUPPORTED).

## E. Debug trace

`DEBUGON=1` writes `debug.txt` (8–11 MB per minute) with: system and drive
info, the full rcs.IMG directory (`Bestand / Grootte`), D3D device enumeration
(Wine offers RGB, HAL; the game creates the HAL device), texture formats,
blend caps, every archive read (`Fileio.cpp(342) : file open succeeded [name]
idx/2254 pos offset`), animation frames from the `*_anim.ini` files, CSndEngine
buffers, and per-frame AI and waypoint logging.

## G. The race loop (session 7)

`tools/research/probe-race.py <out> <plan>` starts spel.dat like probe-physics.py,
samples from process start (10 ms for the first 20 s, then 50 ms), clicks
the window at 20 s and then runs the key plan. It logs the game state, the
start-light wait and animation, the player's chunk, the start-line and
finish-valid flags, the laps, the timers' start ticks and the position.
Captures and their set-ups: `data/captures/race/README.md`; results in race.md.

- To reach a finish without driving a whole stage, a copy's `.pmp` had
  trigger 14 moved next to the start line (etappe0: from 470 to 12; etappe1:
  from chunk 10's slot 1 to chunk 12), and game.ini `[Options] Opponents=0`.
  With opponents on, the four AI cars ahead block the player in the first
  chunks (`data/captures/race/e0_blocked.png`). The edited files were restored
  from backups afterwards (`cmp` against the disc).
- The plan's key times are wall-clock; at about 13 fps (dt 0.07–0.08 s) the
  car takes about 6 s of Up to cover chunks 9 to 12.
- Don't run `pkill -f spel.dat` from a shell whose own command line contains
  "spel.dat": it kills that shell. `wineserver -k` with the prefix stops the
  game.


## H. The AI racers (session 8)

`tools/research/probe-ai.py <out> <plan>` (same plan syntax as probe-race.py) logs
the player and every racer each 50 ms; columns in its docstring, results in
ai.md "Runtime check".

- Open `/proc/<pid>/mem` with `buffering=0`. A buffered reader serves a seek
  inside its current buffer from stale bytes.
- Match the process on a cmdline that starts with `./spel.dat`. The `wine`
  launcher's cmdline also contains spel.dat, and its memory is readable.

## I. Road traffic (session 10)

`tools/research/probe-traffic.py <out> <plan>` logs the player and every live
traffic record with its object, one sample per engine frame; columns in
its docstring, results in traffic.md "Runtime check" and
data/captures/traffic/README.md.

- Start Xvfb `:97` (640x480x24) first; the probes do not start it.
- Holding Up from the grid on etappe0 ends against the bend at chunk 19.
  To put the player further on, set game.ini `[OPTIONS] startchunk=` in
  `.work/game` (restore it afterwards); the grid is that chunk minus 4.
- Another stage: `[ETAPPE] etappe=` in the same file.
- Traffic differs from run to run (rand()), so fixed key timings miss a
  given car. The plan step `follow:<s>` steers the player behind the
  nearest traffic car ahead with H held; the `.work/game` game.ini keeps
  the shipped `EXTRA3=72` (H), the menu would write 32 (Space).

## J. The police (session 11)

`tools/research/probe-cops.py <out> <plan>` logs the player (game state,
`g_times_caught`) and every cop record 6–29 with its tactic step; results
in cops.md "Runtime check" and data/captures/cops/README.md.

- etappe0 with `startchunk=310` puts the player 14 chunks before the
  cops on 320/321; full throttle passes them well above the limit.
- With opponents the cops take the racers first; set game.ini
  `[Options] Opponents=0` for a chase of the player. Restore game.ini.
- Kill the background Xvfb by its pid (`kill $(pgrep -f '^Xvfb :97')`);
  `pkill -f "Xvfb :97"` also matches the shell that runs it.
