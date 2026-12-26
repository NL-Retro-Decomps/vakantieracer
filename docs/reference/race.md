# The race loop (session 7)

How spel.dat runs a race around the player: the start lights, the start
line, laps, the finish, the end-of-race screens and the game.ini
write-back. Static reading of spel.dat (Ghidra output kept in
not published, disassembly with `tools/research/adis.py`), checked
against the running game with `tools/research/probe-race.py` (captures in
`data/captures/race/`). Everything below is CONFIRMED (static) unless marked
otherwise. The port's version is the earlier port's `race.c`.

## gm_clock: 18 timers (0x434be0..)

`gm_clock.cpp` keeps 18 timers (index asserted 0..17 at `0x434be0`) as
20-byte records at `0x54b768`:

| offset | field |
|---|---|
| +0x00 | limit |
| +0x04 | start tick, -1 until the first reset |
| +0x08 | countdown flag |
| +0x0c | in use |
| +0x10 | paused-at tick, 0 when running |

The ticks are `GetTickCount` (import `0x4e0184`), wall-clock milliseconds,
not the game's clamped frame time.

| function | does |
|---|---|
| `0x434f60(i, limit, countdown)` | create: start = -1, not paused |
| `0x434c10(i)` | reset: start = now, unpause |
| `0x434c80(i)` | pause, if not paused |
| `0x434cf0(i)` | resume: start += now − paused-at (unless start is -1) |
| `0x434dc0(i)` | read: elapsed = now − start − (paused ? now − paused-at : 0), 0 while start is -1; returns min(elapsed, limit), or for a countdown max(limit − elapsed, 0) |
| `0x434ff0(i)` | expired: elapsed ≥ limit (false while start is -1) |
| `0x434ec0(i, limit)` | new limit; a running timer also restarts (start = now) |

The race uses three of them:

| timer | created | limit | used for |
|---|---|---|---|
| 0 | `0x438554` | raser.ini `[MAPS]` arg 10 × 1000 (the "Timer (should be kept 10000!)" column, record +0x8b) | the lap |
| 3 | `0x43c629` | 0x0fffffff | the race (`tracktime`) |
| 11 | `0x4385d3`, countdown | `checkpoint_value × checkpoint_speed` ms (game.ini `[PLAYER]`; 1000 × 50 = 50 s shipped; speed 50 if ≤ 0, limit 5000 if ≤ 0) | the checkpoint bonus |

Timers 8, 9, 10, 12, 13, 14 (created at `0x41d542..`, reset by `0x41d5a0`
when opponents are on) belong to the opponents and are not followed here.

## Game states and actions

`0x439280(state)` sets the game state `[0x54cb92]` and starts an "action"
through `0x429c80(index, init, update, end)` (ev_main.cpp, 13 slots). Each
frame `0x429dc0` calls every active action's update, and its end callback
once the update returns non-zero.

| state | set by | action |
|---|---|---|
| 1 start | `0x439440` (race start-up) | 2 (`0x429ee0`): an intro camera path if `0x429f20` finds one, otherwise straight to action 1 |
| 0 race | action 1's end `0x429e90` | — (message 47 COP MODE if `[PLAYER] copland`) |
| 3 finished | trigger 14, `0x440657` | 4: `0x428920` / `0x428a30` / `0x428af0` |
| 6 game over | `0x438e80` (damage > 98, mode 0), `0x4287d4` (cops, mode 2), `0x438df0` (time up, mode 1: never called) | 12: `0x429800` / `0x429930` / `0x429a30` |
| 4 exit | the end of action 4 or 12, or the quit question | — |
| 8 | `0x4057b6` (ai_cops.cpp) | 11 |

Action 1, START_ENGINES (`0x429e30` / `0x429e60`): the init sets the
start-light wait `[0x4fe388]` to 1 (unless it is -1) and plays
`START_ENGINES`; the update returns 1 once the wait is 0 or -1; the end
sets state 0.

Until state 0 the player's car is held: in its update callback `0x43aaa0`,
while `[0x54d034]` is 0 (cleared at start-up, set by state 0) the rpm, skid
and the body's v_lat, v_y, v_fwd and yaw rate are zeroed and no forces run.
In every state other than 0 the forces (`0x419360`) set no-control and zero
the throttle and brake, so after the finish the car brakes itself.

The finish action: the init points a camera at the player, plays
`FINISH_JUICHEN` and sets camera mode 5. The update waits 1500 ms from its
first call (GetTickCount), then shows the results (`0x42cae0(1)`, overlay
5) and returns 1 when Escape, Return or Space is pressed (then waits for its
release). The end sets `radarbonus` = the speed cameras knocked down
`[0x54d338]` clamped to 0..30 (`0x43c260`), `finished` = 1, and state 4.

The game-over action is the same shape with a 1000 ms wait and an orbiting
camera; its overlay follows the mode (`[0x4f68d8]`: 0 TOTAL LOSS, 2
GEARRESTEERD).

Pause (P, `0x54cbca` = 1) and the quit question (Escape, = 2) run in
`0x438fa0`, which pauses timers 0, 3 and 11 and resumes them afterwards. The
question (`0x438f10`) quits on J or Y (state 4, not finished) and carries
on on Escape or N.

`handle_game` (`0x4390a0`) runs, per frame: the timer update, the objects
(`0x474d50`, including the start lights), the cameras, the keys, the
render, the object step (`0x475540`, whose player update `0x43aaa0` calls
the trigger dispatcher), the actions (`0x429dc0`), the damage check
(`0x438e80`) and the 2D display.

## The start lights

Every stage places one object of type 13 ("start animation" in the
`etappeN.ini` type list) with animation `c_go1_ANIM` on its start-line
chunk (etappe0 has a second on chunk 470, etappe2 two on chunk 37). Its
creation (`0x43fc30`, "init_ot_start_anim") sets `[0x4fe388]` from -1 (its
`.data` value) to 0. Its animation is anmtypes.ini `[type0]`, 32 frames of
2750 ms in all.

While the wait is 1, the object's callback `0x43f1c0` steps the animation
(`0x451060`) once per frame, and clears the wait when it reports the last
frame:

```
if counter < duration(frame):  counter += ftol(dt * 1000)   (dt: 0x4777f0, ≤ 0.1)
else:                          frame += 1 (wrapping), counter = 0
done = frame >= frame_count - 1
```

So each animation frame lasts until its counter reaches its duration, plus
one call to step on, and the last frame's own duration is never waited
for. CONFIRMED (runtime, `data/captures/race/e0_lights.txt`): the counter and
frame index follow this call by call (frame 5, 500 ms: 0, 70, 145, … 536,
then frame 6), with the first frames at the 0.1 s clamp.

## Where the player starts

- The start chunk: game.ini `[OPTIONS] STARTCHUNK` (`0x436c90`), or when it
  is 0 the chunk before the first chunk with a 13 in either slot
  (`0x438bc4` → `0x4414a0`), minus the grid position (`0x439fa0`), wrapped
  into the stage (`0x4773a0`).
- The grid position `[0x54d03c]` is the number of opponents, intel.ini
  `[General] NrOpponents` (`0x435ccf`, at most 6; 4 shipped), or 0 when
  game.ini `[Options] Opponents` is 0 (`0x437114`). **game.ini's
  `[PLAYER] position` is never read** (it appears only in the write-back),
  so the player always starts last.
- The spot: `.dmp` waypoint (`0x476d40` → `0x476db0`) of lane
  `position & 1` in one of the chunk's two waypoint lists, the second (chunk
  record +0x154, count +0xe8) unless exactly one of game.ini `[ETAPPE]
  british` (`0x54cc42`) and `DIRECTION` (`0x54cbda`) is set, then the first
  (+0x124, +0xe4). A lane past the list's end gives waypoint 0. That these
  are `.pmp`'s first and second waypoint lists is LIKELY (the file order).
- CONFIRMED (runtime): etappe0 with the shipped settings starts on chunk 5
  (13 on chunk 10, so 9 − 4) with position 4; with opponents off on chunk 9
  with position 0.

## Trigger dispatch (0x477260)

The player update calls the dispatcher with the player object; it is the
only caller, so only the player fires chunk triggers. From the object's
current chunk (+0x30) and previous chunk (+0x34), it fires both trigger
slots of **one** chunk, the higher-numbered of the two: the chunk entered
when going forwards, the chunk left when going backwards. Across the wrap
(between the last chunk and 0, either way) it is chunk 0. Nothing fires
when the chunk is unchanged, and chunks skipped within one frame are not
visited.

(The comma expressions in the second test, `cur < prev`, assign the chunk to
fire before the wrap test. Ghidra's output keeps them; an earlier reading
in file-formats.md had it walking every chunk crossed, which is wrong.)

CONFIRMED (runtime, `data/captures/race/e1_laps.txt`): reversing out of chunk 12
(holding a moved 14) cleared finish-valid as an illegal finish, and
reversing out of chunk 11 (holding 15) set it again.

## The handlers

| value | handler | does |
|---|---|---|
| 9 | `0x4417e0` | sets `[0x54d048]` for the player. Nothing reads it (written only here and at `0x43a421`): inert in this game (STRONGLY SUPPORTED) |
| 13 | `0x441470` | once (`[0x4feed4]`, 1 in `.data`): resets timers 0 and 11, timer 3 (`0x43c640`), the opponents' timers (`0x41d5a0`) |
| 15 | `0x4406c0` | finish-valid `[0x54e2e4]` = 1 |
| 14 | `0x4405f0` | see below |
| 45 | `0x4416d0` | the checkpoint; no shipped track has one |

Trigger 14, only in states 0, 7 or 8 and only when finish-valid is set:

- if the previous chunk is not below the current one: log "car is trying
  to finish illegal" and clear finish-valid;
- otherwise complete a lap (`0x440500`), and once the laps reach Nrlaps:
  log "car is finished", take the race time (`0x4405d0`: `tracktime` =
  timer 3, timer 3 paused, the race record kept as a minimum), state 3,
  `[0x54e3f0]` = what is left of timer 11, the player object's +0x50 = 1,
  `finished` = 1, and the position capped at the number of opponents.

Finish-valid stays set after a lap. On the circuits 13 and 14 share a
chunk with 15 on the next, so the first crossing (from the grid) scores
nothing and every later forward crossing is a lap.

Nrlaps (`0x4364d0`): game.ini `[OPTIONS] NRLAPS` (asserted 1..999), forced
to 1 on a highway stage (raser.ini `[MAPS]` arg 0 = 0, record +0x00 at
`0x54b914`).

A lap (`0x440500`):

```
t = timer 0; last lap [0x54cbe6] = t; lap_times[laps] = t if laps < 999   (0x54d348)
laps += 1, clamped to 0..Nrlaps                                           ([0x54cbea])
if t < lap record [0x54cbde]:
    lap record = t; the lap's time checks are copied to the saved set (0x54e314 → 0x54e33c)
else if laps == Nrlaps − 1:
    message 45 (LAATSTE RONDE)
saved time-check count [0x4feee0] = this lap's count; count = 0; reset timer 0
```

So the "last lap" message appears only after a lap that set no record
(CONFIRMED (runtime): none after a record first lap of two).

The checkpoint (45), gated by game.ini `[Options] BonusCountDown`: once per
chunk ±1 (`0x441680`, list at 0x54e364), then on a highway timer 11 gets
what is left plus `checkpoint_value × checkpoint_speed` (`0x441650`, "EXTRA
TIJD"), and on a city stage the lap time is recorded as a time check, with
its difference from the record lap's (`0x4415d0`). Both show message 44.

The time-up game over (`0x438df0`, timer 11 expired on a highway, mode 1
"TIJD IS OM") has no caller, and its address appears nowhere in the file:
the countdown never ends a race (STRONGLY SUPPORTED). The checkpoint HUD
(`0x42c0e0`) draws only when `[0x54cc16]` > 2, which the key that cycles it
(`0x439660`) never reaches.

## checkpoint_money

At the finish `[0x54e3f0]` is what is left of timer 11, which started with
the other clocks at the start line. write_player_info computes
`checkpoint_money` = that ÷ `checkpoint_speed`, clamped to 0..999,999
(`0x43c290`). So it is (50 000 − race ms) ÷ 50 on the shipped settings: a
bonus for finishing within 50 s, which no full stage allows. This explains
session 4's unexplained `checkpoint_money=1000` (runtime-wine.md F): that
run started past the start line, timer 11 never started, and the full
50 000 ms remained.

## Start-up reads (game.ini, raser.ini, intel.ini)

- `[PLAYER] finished` = 0 written at once (`0x435a20`).
- load_player_info (`0x437050`): `money`, `turbo_amount`, `CAR`, `copland`,
  `DAMAGE`, `DAMAGE_MESH`, `DAMAGE_VALUE`; the position as above.
- The records (`0x436550`): `LAP_RECORD_E<e>_L<l>` and
  `RACE_RECORD_E<e>_L<l>`, 0 or missing → 0x0fffffff;
  `TIME_CHECK_COUNT_E<e>_L<l>` (asserted 0..9) and that many
  `TIME_CHECK_E<e>_C<c>_L<l>` into the saved set. The count itself is not
  kept: `[0x4feee0]` stays -1 until a lap.

## The write-back (0x4375f0)

As listed in discoveries "What spel.dat reads from and writes back to
game.ini". In addition: `TIME_CHECK_COUNT` is written as `[0x4feee0]`
clamped (−1 or above 9 → 0), so a finished race always writes it.

CONFIRMED (runtime, `data/captures/race/e0_finish12_noopp.txt`, etappe0 with the
finish moved to chunk 12 and opponents off): the start line at tick
8374160, the finish 1413 ms later. game.ini afterwards: `finished=1`,
`lapcount=1`, `lap_1_time=1413`, `tracktime=1413`,
`checkpoint_money=971` (= (50 000 − 1413) ÷ 50), `LAP_RECORD_E0_L0` and
`RACE_RECORD_E0_L0` 133600 → 1413. On etappe1 (two laps of 1462 and 18401
ms) `tracktime=19863`, `checkpoint_money=602`, `lapcount=2`, and
`TIME_CHECK_COUNT_E1_L0=0` added.

## Not yet traced

- The intro camera path (`0x429f20`, `0x44c0d0`) before the start lights.
- What the player object's +0x50, set at the finish, switches.
- The results screen's contents and the prize money (the menu's side).
- The opponents' ranking (`0x40a650`), which moves the position during the
  race, and write_racers' values.
