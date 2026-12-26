# The AI racers (session 8)

Static reading of spel.dat (Ghidra 12.1.4 headless plus `tools/research/adis.py`),
kept outside this repository. Everything is CONFIRMED (static) unless marked
otherwise. Addresses are spel.dat virtual addresses.

A2 Racer II's "new AI model" (its docs/research/discoveries.md, "The new AI model,
traced") has the same skeleton: a record table, a table-driven state machine
and HandleAIObject. The details below were each read in this game's binary;
where they differ from A2 that is said.

## Only one model

- `game.ini [OPTIONS] ai_model` is read at 0x435ea1 into [0x54cc26], and
  nothing else references that address. A2 gated its old racer and cop
  code on it; this game has no second model to gate.

## Configuration

### intel.ini (0x435c90, 0x435ec0)

| key | global | stored as |
|---|---|---|
| [General] NrOpponents | [0x5166c8] racer count | int; > 6 asserts (0x435cd7) |
| StopSpeed | [0x515860] | float |
| ChaseTimeEasy / Hard | [0x515864] / [0x515868] | float |
| GiveUpDist | [0x51586c] | int |
| CopsPerPlayerEasy / Hard, CopsPerRacer | [0x515870] / [0x515874] / [0x515878] | int |
| [VIOLATIONS] MaxSpeed60/80/120, NoMaxSpeed | [0x51587c..0x515888] | × 0.25 |
| CatchUpCloseEasy / Normal | [0x51588c] / [0x515890] | × 0.25 |
| CatchUpFarEasy / Normal | [0x515894] / [0x515898] | × 0.25 |
| CatchUpCloseChunkEasy / Normal | [0x51589c] / [0x5158a0] | float |
| CatchUpFarChunk | [0x5158a4] | float |
| CatchUpSpeed | [0x5158a8] | × 0.25 |
| SlowDownFactor | [0x5158ac] | × 0.25 |
| SpeedUpFactor | [0x5158b0] | × 0.25 |

STRONGLY SUPPORTED: the pairing of keys to globals is read from the order of
the reads and stores, which the compiler interleaved (int results parked on
the stack, `fild`/`fmul`/`fstp` later). A memory read in the running game
would confirm it.

The × 0.25 turns the km/h-like ini numbers into m/s-like ones (50 → 12.5;
A2's limits were the same numbers).

### opponent.ini (0x40fe90)

For each racer i < NrOpponents, section `Racer <i> Level <league>`
(league = game.ini [LEAGUE] league, [0x54cc46]), key `<etappe>` ([0x54cb8a]),
read as a comma list:

- each field that is not `TARGETPOS` is a parameter (0x40fcc0), ORed into
  record +0x6c and, for the three skills, added to record +0xb4:

  | word | +0x6c bit | +0xb4 |
  |---|---|---|
  | NOVICE | 0x01 | += 15 |
  | NORMAL | 0x02 | += 17 |
  | SKILLED | 0x04 | += 19 |
  | IRRITATING | 0x08 | |
  | AGGRESSIVE | 0x10 | |
  | PUSHING | 0x20 | |

  Anything else asserts ("Unknown racer parameter").
- `TARGETPOS` is followed by ten numbers stored **minus one** at record
  +0x18..+0x3c (0x40fe50): the wanted race position, 0-based, for each tenth
  of the race; ini 0 (stored -1) is "no target".
- Every shipped entry is `IRRITATING,<skill>,TARGETPOS,...`, so only the
  IRRITATING behaviour (state 20 below) is reachable with the shipped data.
- `[Level <league>] DISTANCE<i><i+1>` for i < NrOpponents goes to
  [0x516728 + 4i]; a missing key asserts. With six opponents `DISTANCE56`
  would be needed, and the file has none (LIKELY nobody shipped 6).

Racers 4 and 5 have no `[Racer 4 ...]` sections; with NrOpponents above 4
their parameter list is empty (skill +0xb4 stays 0, which divides by zero in
the corner speed below). The shipped NrOpponents is 4.

## The record table

30 records of 0xbc bytes at 0x5141c0: 0–5 racers, 6–29 cops (the loop
bounds 0x514628 and 0x5157c8). Initialised by 0x40af90 (from 0x4198db).

| off | meaning | evidence |
|---|---|---|
| +0x00 | engine object index, -1 free | 0x40a450 |
| +0x04 | state | 0x40a496 |
| +0x14 | TARGETPOS mode: 0, 1 boosted (behind its target), 2 ahead | 0x410740 |
| +0x18..+0x3c | TARGETPOS, ten 0-based positions or -1 | 0x40fe50 |
| +0x40 | target object (the player for racers) | 0x402c00, 0x4103c0 |
| +0x44 | laps counted | 0x40a0e0 |
| +0x50 | lane preference for the path choice (0, 1, 2) | 0x40e830, 0x414a20 |
| +0x58 | timer, states 22/23 | 0x4105f0 |
| +0x5c | state timer (s): -10 at init (0x406000), -3/-5 on some exits | 0x402a30 |
| +0x60 | slow-time (s), state 10 | 0x4102d0 |
| +0x64 | brake-hold timer (s) | 0x401c50 |
| +0x68 | timer, 1.0 at init, + dt every frame for racers | 0x406000, 0x4060a0 |
| +0x6c | parameter bits (above) | 0x40fcc0 |
| +0x74 / +0x78 | current / previous chunk | 0x40df70 |
| +0x7c | 14 / 15: last lap trigger seen | 0x40a0e0 |
| +0x80 | speed limit from triggers 4/5/6/8 (cops) | 0x40a0e0 |
| +0x84 | carsN.dat record (car type) | 0x417e70 |
| +0x88 | steer, -100..100 | 0x401ad0 |
| +0x8c | throttle, 0..100 | 0x401910 |
| +0x90 | brake, 0..100 | 0x401910 |
| +0x94 | engine off | 0x40f280 |
| +0x98 | gear 0..5 | 0x417e70 |
| +0xb0 | throttle rate (per s) | 0x401910 |
| +0xb4 | skill (15/17/19), divides the corner term | 0x401200 |

A second table, 6 entries of 0x58 bytes at 0x4f3e18, holds per racer:
+0x00 race position (0-based, counting the player), +0x04 engine object,
+0x08 finished. The progress counter of an engine object is
`[0x5157c8] + 0x60 + 0x6c·obj[+0x24]` (racers, from 0x40df70) and
[0x54d04c] for the player.

## The state machine (ai_fsm.cpp)

- Each frame a racer's object handler 0x40f9e0 runs 0x4060a0 (transitions),
  HandleAIObject 0x40a450 (the state), then the vehicle and TARGETPOS
  (0x410740). Cops are driven from 0x403370.
- 0x4060a0 walks a 25-entry `{from, to, value, fn}` table (racers 0x514030,
  filled by 0x406190 from 0x40add0; cops 0x513e98, 0x4061d0 from 0x40aea0):
  the first entry with `from == state` and `fn(rec) == value` sets
  `state = to`. Racer records first add dt to +0x68.
- Racer rules (0x40add0):

  | from → to | fn | fires when |
  |---|---|---|
  | 0 → 10 | 0x402a30 == 1 | +0x5c > 2 s: the state timer has run (stuck in one chunk, see 0x40df70) |
  | 10 → 0 | 0x402bb0 == 1 | +0x60 > 2.5 s; sets throttle 100, brake 0, +0x5c = -5 |
  | 0 → 20 | 0x402c00 == 1 | IRRITATING: within -1..7 chunks of the player (0x404280) and placed better than the player; target = player |
  | 0 → 21 | 0x402c00 == 2 | AGGRESSIVE: same chunk as the player, bearing to the player < 0x52c or > 0xad4 |
  | 0 → 22 / 23 | 0x402c00 == 3 / 4 | PUSHING: same chunk, the player faster than 35, bearing 0x200..0x600 / 0xa00..0xe00 |
  | 20..23 → 0 | 0x402e40 == 1 | IRRITATING: 1..5 chunks ahead and still placed better; AGGRESSIVE: a waypoint 6/7 link away has ... (0x414940); PUSHING: the target faster than 30, within 1 chunk, still beside |
  | 7 → 0 | 0x402450 == 1 | held after a cop's catch: +0x58 counts to 4 s, then the siren is turned off and the racer drives (cops.md) |

  Entries 11..24 of the racer table are never filled. They are bss zeros,
  `from = 0` with a null `fn`; LIKELY never reached because state 0 is the
  only one with `from = 0`, and... **open**: a state-0 racer for which no
  rule fires would call address 0. To be checked (the table may be
  initialised elsewhere).

### HandleAIObject 0x40a450 (racers)

Runs only when [0x54cbb2] and [0x54cb8e] are set. Then:

| state | handler | behaviour |
|---|---|---|
| 0, 1 | 0x410250 | **drive**: lane preference +0x50 = 0, choose a path (0x40e990), drive to it (0x401c10), vehicle (0x401c50) |
| 7 | 0x410930 | held: velocities and controls zeroed |
| 9 | 0x40f280 | finished: engine off, steer eased toward +100·…, coast |
| 10 | 0x4102d0 | **unstick**: brake += 100·dt (to 100) and +0x60 += dt while slower than 2; once +0x5c ≥ 2 again: throttle 0, steer 50 − rand()%100, +0x60 = 0, +0x5c = −3 |
| 20, 21 | 0x4103c0, 0x410450 | drive with the lane preference toward the player's lane (0x414a20: 1 if the player's lane index is higher, 2 if lower, 0 same) |
| 22, 23 | 0x4105f0 | drive to a point offset sideways toward the player (0x4104e0), timer +0x58 |

After the state: chunk tracking 0x40df70 when the object exists, then the
trigger checks 0x40a2f0 (racers) or 0x40a390 (cops).

### Chunk tracking and progress (0x40df70)

When the object's chunk (obj +0x30) differs from +0x74: +0x78 = old,
+0x74 = new, the state timer +0x5c is reset to 0 if it was ≥ 0, and for
racers the progress counter moves by the chunk distance (0x4773c0), up
when 0x408e30 says the move was forward. The 0 → 10 rule therefore fires
after 2 s in one chunk.

### Triggers and laps (0x40a2f0 → 0x40a0e0)

The two trigger slots of the racer's chunk and its waypoint's `.dmp` f1:

- 4, 5, 6, 8: +0x80 = MaxSpeed60, 80, 120, NoMaxSpeed. Case 5 and 6 fall
  through (no `break` in the original), so 5 and 6 also end with
  NoMaxSpeed. Only cops read +0x80.
- 14 on a highway stage (raser.ini [MAPS] arg 0 == 0): finished
  (0x4f3e18 entry +0x08 = 1, 0x41d5e0, state 9).
- 14 on a circuit: counts a lap only if +0x7c was 15 and the chunk moved
  forward past +0x78; at Nrlaps ([0x54cbee]) laps it finishes. Bits 0x80
  and 0x100 of +0x6c (no parameter word sets them) add 3 to the skill after
  the first lap / before the last.
- 15: +0x7c = 15.

### Ranking (0x40a650, every player frame from 0x43abf1)

Only while [0x54cc52] is set; otherwise the player position is 0.

- Player position [0x54d03c] (unless finished [0x54d030]): the number of
  racers whose progress is greater than the player's [0x54d04c]; on a tie,
  0x409f80 decides whether that racer is ahead.
- Each racer not yet finished: the number of other racers ahead of it, plus
  one if that count is at or past the player's position.
- On a change of the player's position a radio/announcer event 7 (lost a
  place) or 8 (gained one) is raised through 0x412230 for the racer now
  just ahead / behind.
- 0x5168ac logs the position per tenth of the race (written, LIKELY never
  read).

### TARGETPOS (0x410740, every racer frame)

`tenth = ftol(progress · 10 / (chunks · Nrlaps))` (0x410785..), the wanted
position `t = +0x18[tenth]`, the current one `p`:

- t ≥ 0 and t < p (behind its target): if not already boosted, mode 1 and
  carsN field 23 (gear-6 top speed) of the racer += SpeedUpFactor.
- t > p (ahead of it): mode 2 (no speed change here; the catch-up below
  reads it).
- t == p while boosted: keep the boost while the racer behind it (position
  p+1) is within 5 chunks, else remove it.
- t == -1 while boosted: remove it.

### Speed and steering (0x401910, 0x401ad0)

Wanted speed, the minimum of:

- corner speed **70 − b / skill** (0x401200), b = |bearing to the waypoint
  six links ahead| (0x40e9c0), clamped to 500 (of 4096 per turn);
- the catch-up cap 0x401230 (below);
- the chosen path's value (0x5166f9 entry, the slowest car on it) once the
  state timer is ≥ 0;
- in states 22/23 the target's speed.

At or below it: brake += 200·dt (to 100), throttle 0. Below: throttle +=
(+0xb0)·dt (to 100), brake 0.

Steering toward the path's waypoint: bearing a (0x417d70, ±2048 per half
turn); steer = 100 when a > 200, -100 when a < -200, else 0.5·a.

### Catch-up 0x401230

With league 0 (Makkelijk) or 1 (Normaal); league 2 skips the first two:

- Far: the player faster than CatchUpSpeed and more than CatchUpFarChunk
  chunks behind the racer (0x404280): max(10, v_player − CatchUpFar<league>).
- Close: the same, more than CatchUpCloseChunk<league> chunks: max(10,
  v_player − CatchUpClose<league>).
- Then, for any league: in TARGETPOS mode 2: carsN field 23 − SlowDownFactor.
- Not boosted and placed better than the player: if the racer one place
  behind is moving at ≥ 20 but more than DISTANCE[its position] chunks back,
  that racer's speed − 5 (the leader waits).
- Otherwise no cap.

### Path choice (0x40e990 = 0x40e220, 0x40e3a0, 0x40e830)

- Start at the waypoint nearest the car on its side (0x477ca0 with obj
  +0x4c), passed through 0x40e170 (which only acts on `.dmp` f1 == 2; f1
  is 0 or 255 in the data).
- Links (0x4146e0): direction 0 = +0x18 (L2, lane +1, the car's right),
  1 = +0x14 (L0, straight), 2 = +0x1c (L1, lane −1, its left), 3 = +0x20
  (L3, back). Right and left: 7592 of 7593 L2 links in etappe0–5 lie to
  the right of L0 in the direction of travel, on both sides (traffic.md,
  the horn). The loader
  0x477a50 stores the `.dmp` links L0, L1, L2, L3 at +0x14, +0x1c, +0x18,
  +0x20, as in A2. In the data (etappe0, 1), on a chunk's right-hand list
  L0 is the same lane index in chunk+1, L1 / L2 index −1 / +1 in chunk+1,
  L3 the same index in chunk−1; the left-hand list mirrors the chunk step.
- Five candidates of 9 bytes at 0x5166f8 `{u8 valid; float value; i32 wp}`,
  the value being the slowest car on the path (0x414140: cars with obj
  +0x58 == 1 moving slower than the minimum so far and not beside, bearing
  outside 0x400..0xc00; FLT_MAX when clear):

  | entry | path | wp kept |
  |---|---|---|
  | 0 | dir 0, then 0 | second |
  | 1 | dir 0 then 1, or dir 1 then 0 | second |
  | 2 | dir 1, then 1 | second |
  | 3 | dir 2 then 1, or dir 1 then 2 | second |
  | 4 | dir 2, then 2 | second |

  0x40e220 first invalidates candidates with cars around: a car behind and
  slower (bearing outside 0x200..0xe00) kills entry 2; one at 0xa00..0xe80
  kills 0 and 1; one at 0x180..0x600 kills 3 and 4. Each value is then also
  lowered to 0x414990 (the slowest AI car on the end waypoint).
- 0x40e830: any value above the racer's own speed counts as clear (FLT_MAX,
  or FLT_MAX/2 when the waypoint's type has bit 4). Then, in the order for
  the lane preference +0x50:

  | +0x50 | order |
  |---|---|
  | 0 | 2, 1, 0, 3, 4 |
  | 1 | 1, 2, 0, 3, 4 |
  | 2 | 3, 2, 4, 0, 1 |

  the first clear and valid entry; else the valid one with the highest
  value above [0x4e03d0]; else entry 0 rebuilt by 0x40e6e0 (straight, or
  any existing link).

## The vehicle (0x401c50)

The racers do not run the player's PhysN.dat model. Each frame:

- If the brake-hold time +0x64 is above 0: v_lat −= v_lat·0.25·dt,
  v_fwd −= 2·v_fwd·dt, hold −= dt. Otherwise the steering 0x418150.
- 0x418150 (steering and yaw):
  - With the engine on: yaw damping (×10·dt) and lateral damping (×10 with
    the player's tyre upgrade `banden` [0x54d0a4], else ×5).
  - The turn from steer, v_fwd and carsN field 30.
  - With the engine off (finished, state 9): a slide on the heading at the
    moment it started.
  - The record index chooses the slide factors: 0.5 for racers, 1.25 and a
    ×3 decay for records 6.. (the cops).
- 0x417e70 (speed and gears, carsN.dat):
  - Rolling friction field 28 when the throttle is 0.
  - The gear is the first g in 0..4 with field[18+g]·field[24] > v_fwd, else 5.
  - Acceleration 0x4169a0 = (1 − v/field[18+g])·field[6+g].
  - The brake is the *player's* car's field 27 (negated).
  - `v = (brake_power·brake + acc·throttle)·dt + v0`.
  - Below 0.4 under braking it latches to 0 (+0xac).
  - Reverse capped at −13.333.
- The body's roll and pitch (0x416a00, 0x416b10) are visual.
- 0x416d50 (ground) is skipped for racers (0x40b040).
- Outside state 10, v_fwd < 0 is clamped to 0.

Top speed is field 23 (the gear-5 ceiling): 24.64 to 26.68 units/s for cars
0–4 in cars0.dat. In the port the racers settle there on straights, and
TARGETPOS adds SpeedUpFactor to it. carsN record 5 is all zeros.
STRONGLY SUPPORTED (decompiled; the port reproduces the ceiling).

The corner speed `70 − b/skill` with b ≤ 500 is at least 36.7, above every
racer's top speed. So in the shipped data only the catch-up cap and a slower
car on the path make a racer brake. STRONGLY SUPPORTED (arithmetic on the
decompiled code).

`want` starts at FLT_MAX (0x401918). The trigger speed limit +0x80 (triggers
4/5/6/8) is not read by 0x401910. **Open:** what reads +0x80.

## The grid and the cars (0x41cfc0, 0x41d010)

- Places: those the player does not hold, in order (0x41d330). The player
  holds place NrOpponents, so racer i gets place i.
- Each racer goes on chunk `start − place`, on the lane `place & 1` waypoint,
  as the player does (0x419900).
- Car: Car_cfg rows 0.. with the player's car skipped. Player car 5 gives
  racers cars 0–3.
- Trailers: car 0 tows a Caravan, car 2 a Vouwwagen, car 4 a Jetski (not
  ported).
- 0x41d010 registers each racer through 0x407d00. That routine also sets
  the object's progress counter (+0x60 of the [0x5157c8] entry) to
  `0x404280(object chunk, player chunk)` (0x408083): the signed chunk lead
  on the player. The player's own counter [0x54d04c] is set to 0 (0x43c0c0).
  So the race positions start as the grid order. STRONGLY SUPPORTED
  (disassembly). In the port, without it the player ranked first after one
  chunk.
- The racer clocks are timers 8, 9, 10, 12, 13 and 14 (0x41d530), limit
  0x0fffffff. The player's start line (trigger 13, 0x41d5a0) starts them.

## Results (0x41d3b0, 0x437600)

- 0x41d5e0 stops a racer's clock at its finish and stores the ms.
- When the player finishes, each racer still running gets
  `t += t / (chunks·laps − togo) · togo`, with togo = player progress − racer
  progress (integer arithmetic).
- All racers are then re-ranked by time: place = the number with a smaller
  time. Then +1 for those at or after the player's place.
- 0x437600 writes `[RACERS]` only if the player finished:
  - `i=car,place,ms`
  - `DAM<i>`: eight ints from entry +0x30
  - `VAL<i>`: eight floats `%f` from entry +0x10
- CONSISTENT with runtime-wine.md section F. In that run the clocks never
  started, and the rows became `n=n,0,0`. Equal zero times re-rank to place
  0, none is at or after the player's place 4, and 0·anything is 0.

## The port (ai.c)

`vr_ai_*` transliterates the above. vrview `--race` and `vr_dump race`
drive four racers.

Headless checks (`vr_dump race <dir> <etappe> <ms per chunk> save`, on a
copy of the data):

- etappe0 at 520 ms per chunk: all four racers finish (201.9 to 234.1 s),
  and the player finishes 5th. `[RACERS]` lists them by time: car 3 place 0,
  1 → 1, 2 → 2, 0 → 3.
- etappe0 at 400 ms per chunk: the player wins. The racers get estimated
  times and places 1–4.
- City stages (two laps): racers complete laps through 15 → 14 and finish
  in state 9.

In vrview the racers follow the road on the real ground and rails, and
finish at etappe0's trigger 14 (chunk ~470).

Not ported, besides the items in ai.h:

- The AGGRESSIVE keep-rule 0x414940 (the waypoints 6/7 links away). An
  AGGRESSIVE racer drops back to state 0 after one frame.
- The 0x6c-byte damage values (DAM/VAL are written as zeros).

## Runtime check (session 8)

`tools/research/probe-ai.py <out> <plan>` runs spel.dat under Wine like
probe-race.py and logs, every 50 ms, the player and each racer:
- the record state, chunk, progress, place and finished;
- v_fwd / v_lat / yaw, x / z / heading;
- throttle, brake, steer, gear, timer +0x5c, and its clock's start.

The memory file is opened unbuffered. With Python's default buffering, a
seek inside the current 8 KB buffer returned stale bytes, so most fields
read 0. Captures are in `data/captures/ai/` (README there). The setup is etappe0,
league 0, player car 5, four racers, at about 5 fps (dt 0.1).

- **The racer car model: CONFIRMED.** From the start lights, the port's
  speeds at dt 0.1 match the original's:
  - Racer 0 (`e0_drive.txt`), original against port: 0.81 / 0.81 at 0.6 s,
    1.57 / 1.57, 3.04 / 3.04, 3.92 / 3.92 at 3.6 s, with the same gears.
  - Racers 2 and 3 stay within 0.3 units/s for 20 s, with gear changes at
    the same times. Racer 2 tops out at 26.9 against the port's 26.95.
  - With the original player's chunks, speed and position replayed into
    `vr_dump race` (`VR_REPLAY`, `e0_drive2.txt`), racer 1 stays within
    0.5 units/s for 40 s. It is in the same chunk (72/72 at 36 s, 80/80 at
    40 s) and the same place.
- **Car against car (Q31): the original's racers touch.** (Ported
  afterwards; see physics.md "Car against car".)
  - In `e0_drive.txt` at 3.6–4.6 s, racer 1 (9.4) loses 0.5 while racer 0
    (3.9) gains 5 in one second, and they share chunk 9: a push from behind.
  - In `e0_idle.txt` racers 0 and 1 stopped side by side, 27 units apart
    (cars 20 wide), at z ≈ 1681. They stayed there for 25 s, their v_fwd
    climbing to the gear-5 ceiling while x / z stayed frozen. The swept
    contact (0x47d4a0 gives the fraction of the step before contact) left
    them stuck against each other.
  - The same idle set-up again (`dbg2`) did not jam: the racers drove away.
    So the jam depends on timing (LIKELY). This is the "AI cars block the
    player" of session 7.
- **Progress seed: CONFIRMED.** Racer 0's progress is 4 on chunk 9 with the
  player on chunk 5. At 45 s, player 68 = 73 − 5 and racer 3 62 = 67 − 5.
- **Racer objects** have +0x58 = 1 and +0x64 = 1, and flags +0x18 = 3.
  - The object step 0x475540 moves an object only if +0x58 ≠ 0, and if its
    chunk is in `player chunk ± 2·[0x54cba2]` (0x47cb70) or +0x64 ≠ 0.
  - So racers are stepped everywhere. [0x54cba2] is game.ini `[OPTIONS]
    VISIBLECHUNKS` (0x436ce0, at least 10; the shipped file has 30).
  - In state 0, while 1/dt < 10, 0x439050 lowers it by 1 per frame down to
    25, or 15 when [0x54cbc2] is clear. Read at runtime: 30 → 26 → 25.
  - CONFIRMED (runtime values; code read).
- **IRRITATING rules: CONFIRMED by their oscillation.** Over 70 s in
  `e0_drive2.txt`, with d = racer chunk − player chunk:
  - State 20 holds steadily for d = 1..5 while the racer is ahead in place.
  - At d = 0, 6 and 7 it flips between 0 and 20 (22 / 36, 67 / 79 and
    57 / 44 transitions). There the enter rule (d in −1..7) holds and the
    keep rule (chunk_dist 1..5) fails, so each frame undoes the last.
  - A racer behind the player in place is never in state 20.
  - The port reproduces the flipping.

## Not read yet

- Cops: see cops.md (states 5, 6, 8, 15, 18, 19, 24–26).
- 0x414940 and the reader of +0x80.
- The trailers (Q42): racers 0 and 2 tow separate bodies (Caravan,
  Vouwwagen). Car against car is ported (physics.md "Car against car").
