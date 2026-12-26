# Traffic (session 10)

Static reading of spel.dat (Ghidra 12.1.4 headless plus `tools/research/adis.py`),
kept outside this repository. CONFIRMED (static) unless marked otherwise.
Addresses are spel.dat virtual addresses.

Sources: `ai_nwtrf.cpp` (0x40b320–0x40dba0), `pth_trfc.cpp`
(0x44e550–0x44ee80), and helpers with no source path at 0x412d50–0x4134a0
and 0x416460–0x4167e0.

A2 Racer II's traffic (its port's `traffic.c`) is a different program. Its
spawn table survives here: the 12 `{vehicle, behaviour}` pairs at 0x4f3690
equal A2's at 0x484a48 ({9,2}, {9,3}, {10,2}, …). This game draws only the
behaviour column, and nothing in the new traffic code reads the behaviour
afterwards (below). The rest was read in this binary.

## One model

- `game.ini [OPTIONS] traffic_ai_model` ("Old (A2 Racer II)=0, New
  (M25)=1") is stored at [0x54cc2a] (0x436223), and nothing reads that
  address. As with `ai_model` (ai.md), there is only one model.
- `game.ini [Options] traffic` → [0x54cc4e] (0x435aae). 0 skips the whole
  set-up ("Traffic is disabled, not initialised", 0x4166d0).

## traffic.ini (0x40b320)

The config registry (0x435240) registers `TRAFFIC.INI` as "AI Traffic
Settings". Section `[Traffic Track <n>]` (format at 0x4f20f4), keys:

| key | global | note |
|---|---|---|
| `RANDOM` | [0x5166c4] | int; **not in the shipped file**, which has `PERCENT_BASED=0` instead (never read) |
| `COUNT` | [0x5166c0] | entries |
| `MAX_TRAFFIC_RIGHT` | [0x4f36f0] | int; odd asserts (0x416749) |
| `MAX_TRAFFIC_LEFT` | [0x4f36f4] | int; odd asserts (0x416731) |
| `<i>` | 0x5162e8 + 0x25·i | `[keyword,…,] name, count` |

An entry (0x25 bytes): +0x00 flags, +0x04 name (31 chars and a NUL), +0x24
count (a byte). Flags start at 1, and each keyword before the name adds its
bit (0x40b1f0):

| keyword | bit | effect |
|---|---|---|
| TOO_SLOW | 0x04 | speed − 5 / − 10 / − 15 (60 / 80 / 120 limit) |
| TOO_FAST | 0x08 | speed + 5 / + 10 / + 15 |
| SPEED_FREAK | 0x10 | speed + 35 on a 120 limit, + 20 otherwise |
| GRANNY | 0x20 | sees the player 10 waypoints back; path search level 3 |
| SLOPPY | 0x40 | path search level 1 |
| BLIND | 0x80 | sees the player 3 waypoints back; level 0 |
| LEFT | 0x100 | (not read by the traffic code) |
| RIGHT | 0x200 | (not read by the traffic code) |
| DRUNK | 0x400 | (not read by the traffic code) |
| RED_LIGHT | 0x800 | does not stop at a red waypoint |
| VLUCHTSTROOK | 0x1000 | passed to 0x414400 as a fifth argument, which ignores it |

The `<n>` the section is formatted with is the etappe (CONFIRMED at
runtime: etappe1 makes 12 cars, `[Traffic Track 1]`). Every shipped entry is `name,count`, so
flags are 1 for every car. The counts sum to MAX_TRAFFIC_LEFT + RIGHT on
every track (8, 12, 10, 4, 8, 12), which the pick below needs.

The car rows are Car_cfg.ini `[traffic]` (`VEHICLE01..08`, masses 307 to
1500), found through the RefName map 0x516e00.

`init_game` (0x438820) sets [0x4f36f0] / [0x4f36f4] to 10 / 14, or 5 / 7
when [0x54cbc6] is clear. That runs before `init_game_cars` reads
traffic.ini, which overwrites both, so the values are dead (STRONGLY
SUPPORTED: call order in 0x438820).

### The type pick (0x40b600)

- RANDOM = 0 (the shipped case): the n-th car made (counter [0x5166cc])
  gets the first entry whose running count sum exceeds n. Past the sum it
  asserts "Total traffic types do not sum total of cars".
- RANDOM ≠ 0: rand() % 100 against running sums of the counts as
  percentages.

## Spawn (0x4166d0, from init_game_cars 0x4198c0)

- Lanes 0 and 1 get MAX_TRAFFIC_LEFT / 2 cars each, lanes 2 and 3
  MAX_TRAFFIC_RIGHT / 2. Until all are made, rand() & 3 picks a lane, and a
  lane with cars left makes one (0x416460) with k = the lane's remaining
  count.
- 0x416460(lane, k):
  - side = lane ≥ 2; along = DIRECTION ≠ 0 for side 0, DIRECTION == 0
    for side 1 ([0x54cbda]): whether it faces along the chunks;
  - behaviour = second column of 0x4f3690[rand() % 12] (2 or 3);
  - chunk = wrap(STARTCHUNK − 3k − VISIBLECHUNKS − 5) (0x4773a0;
    [0x54cb9e], which init_game fills from the start-line chunk when the
    key is 0; [0x54cba2]);
  - type = 0x40b600(), the Car_cfg row named by the entry;
  - the car: 0x419900(name, chunk, lane 0, side, along, handler
    0x4134a0, collision 0x43b980, kind 2), the shared car maker. Kind 2
    gives the ground handler 0x41c9b0 (the trailers' four box corners), not
    the car suspension 0x41ba00;
  - 0x407d00(obj, behaviour, waypoint 0 of the side's list (or waypoint 0
    when the list has fewer than 2), 0): an AI_States record (0x5157c8,
    0x6c bytes). The traffic code does not read it (LIKELY: no reference
    to 0x5157c8 in 0x40b320–0x40dba0);
  - 0x40b810(obj, type, state 0, side, path 0): the traffic record;
  - obj +0x58 = 0 (not stepped, no handler), flags +0x18 |= 3.
- So lanes 0 and 1 (and 2 and 3) put their k-th cars on the same chunk and
  waypoint. They sit outside the player's window, inert, until recycled.

## The traffic record (0x5158c0, 50 × 0x34)

| off | meaning | set by |
|---|---|---|
| +0x00 | object, −1 free | 0x40b810 / 0x40b920 |
| +0x04 | state | |
| +0x08 | state before a hit (state 3) | 0x40d4c0 |
| +0x0c | chunk last seen | 0x40d4c0 |
| +0x10 | flags (the entry's) | 0x40b810 |
| +0x14 | path point index | |
| +0x18 | path | 0x40b810 arg 5 |
| +0x1c | side (0x40b810 arg 4; −1 for path cars) | |
| +0x20 | timer (s) | |
| +0x24 | wanted speed | 0x40b6f0 |
| +0x28 | steer, −100..100 | 0x40c110 |

0x40b810 also sets obj +0x5c = 1, finds the speed trigger behind the car
(0x409780: the first of 4/5/6/8 in the chunks walked against the car's
direction, default 8), puts the speed into +0x24 **and into v_fwd**, and
looks up the `TOETER` sample once.

### Speeds (0x40b6f0)

From intel.ini `[VIOLATIONS]` × 0.25 (ai.md): 60 → 12.5, 80 → 17.5,
120 → 25 m/s.

In m/s. The first matching flag wins, in the order TOO_SLOW, TOO_FAST,
SPEED_FREAK:

| trigger | base | TOO_SLOW | TOO_FAST | SPEED_FREAK |
|---|---|---|---|---|
| 4 (60) | 12.5 | 7.5 (60 − 5) | 17.5 (60 + 5) | 25 (120) |
| 5 (80) | 17.5 | 7.5 (80 − 10) | 27.5 (80 + 10) | 45 (120 + 20) |
| 6 (120) | 25 | 10 (120 − 15) | 40 (120 + 15) | 60 (120 + 35) |
| 8, other | 17.5 | 7.5 (60 − 5) | 17.5 (80) | 45 (120 + 20) |

On a 80 limit SPEED_FREAK falls through to the shared tail (120 + 20).

The stages carry no speed triggers: the `.pmp` trigger values are 0, 9,
13, 14, 15 and 44 only (discoveries). So every shipped traffic car wants
**17.5 m/s (63 km/h)** and never changes it on a chunk.

## A frame

`0x4390a0` (handle_game):

1. `0x474d50` runs the object handlers (in object order: traffic is made
   before the racers). Traffic's is 0x4134a0: body wobble (visual), then
   0x40dbd0, then the sound source 0x43cbd0.
2. `0x412d50` (`ai_check_cars_outside`): the recycling, below.
3. `0x475540` steps the objects. Traffic has flags 3 like the racers: one
   Euler step, swept, then the ground 0x41c9b0.

0x40dbd0, for an object with a traffic record:

```
v_lat -= dt * v_lat * 20
act(state)        0x40db10
decide(state)     0x40da50
flag 0x2000: 0x40abe0 (cops; no keyword sets it)
0x423e10          wheels (visual)
```

| state | act (0x40db10) | decide (0x40da50) |
|---|---|---|
| 0 drive | 0x40c800: timer += dt, drive 0x40c720, horn | 0x40d4c0 |
| 1 red light | 0x40cab0: v_fwd, ω −= 3·dt·(v, ω) | 0x40d710: light not red → 0 |
| 2 trigger 44 | 0x40cb30: obj +0x5c = 0, +0x58 = 1 | none |
| 3 hit | 0x40cb70: drive, timer −= dt, ω −= 3·dt·ω, +0x5c = 0 | 0x40d730 |
| 4 path (type 9) | 0x40cc10 | 0x40d7b0: at the end, remove |
| 5 path (type 10) | 0x40cda0 | 0x40d8a0: at the end, join |
| 6 branch (type 12) | 0x40cf60 | none |
| 7 / 8 make way | 0x40ca80: drive, timer −= dt | 0x40d9b0 |
| 9 / 10 | 0x40ca70: drive | 0x40d9f0 |

States 9 and 10 come only from 0x40d430 with a second argument 0, and both
callers pass 1. LIKELY unreachable.

### Decide in state 0 (0x40d4c0)

1. If the stage has paths and the car's path (record +0x18, 0 for road
   traffic) has type 10, and the car is more than VISIBLECHUNKS − 1 chunks
   from the player (0x404280): obj +0x58 = 0, free the record. Taken
   literally, road traffic is dropped when path 0 is a type-10 path.
2. obj +0x60 = 1 (contact): +0x08 = state, state 3, timer 1.0, obj +0x5c = 0.
3. On a new chunk (obj +0x30 ≠ +0x0c): +0x0c = chunk; a type-11/12 branch
   may take the car (0x40d220, returns); the chunk's two trigger slots: 4,
   5, 6, 8 set the speed (0x40b6f0); 44 → state 2.
4. On a waypoint with +4 == 10, a red light and no RED_LIGHT flag → state 1.
   The `.dmp` f1 field fills +4 (loader 0x477a50) and is 0 or 255 in every
   stage, so this never happens with the shipped data (STRONGLY SUPPORTED).
5. The horn: 0x4144d0(obj, n) with n = 10 (GRANNY), 3 (BLIND) or 5: the
   player is on one of the n waypoints behind (walking +0x20) **and the
   `CarHorn` input action is above 0** (0x414b50). Then state =
   0x40d430(obj, 1): 7 if the move to the right-hand lane (link dir 0,
   +0x18, lane +1; level 1) leads to a waypoint whose waypoint behind is
   empty (0x4143b0, 2), else 8 for the left-hand lane (dir 2, +0x1c),
   else 0. That dir 0 is the car's right is CONFIRMED: in the `.dmp` data
   of etappe0–5, 7592 of 7593 L2 links lie to the right of the L0 one in
   the direction of travel, on both sides, and at runtime state 7 moved a
   car right, state 8 left (Runtime check). 0x40d430 returns 9 / 10 with
   a second argument 0 (`neg; sbb; and 0xfe; add 9`).

States 7 and 8 have no timer of their own (0x40ca80 counts +0x20 down
but nothing reads it there). Decide 7/8 (0x40d9b0) calls 0x40d430 again
only while 0x4144d0(obj, 5) holds, so a car flips 7 ↔ 8 or goes back to 0
only while the horn sounds with the player behind. Otherwise it stays in
7 or 8, and its path search keeps the order 0, 1, 2 or 2, 1, 0, until a
hit (state 3 and back to +0x08, which only rule 2 sets) or the recycling
(0x412e60, state 0).

### The traffic light (0x43ff90, 0x43fed0, 0x440000)

A global state [0x4feaac] on timer 1: 0 red (5000 ms) → 3 green (5000 ms)
→ 2 amber (500 ms) → 0. The light objects' handler 0x43fed0 sets their
frame (red 2, amber 1, green 0) and advances the cycle when the timer has
run out, so the cycle moves only while a light object is handled. Racer
trigger 10 (0x409300) stops an AI on red too.

### Hits (0x43b980)

The collision callback of traffic and racer cars (object +0x70): each of
the two objects in the collision ([0x565b38], [0x565b3c]) that has a
traffic record gets state 3, timer 2.0 and obj +0x5c = 0, also against a
rail. Decide 3 (0x40d730): when the timer is below 0, flags & 3 == 2 →
state 4, == 3 → state 5, else back to +0x08; obj +0x5c = 1. Flags & 3 is 1
for every keyword combination, so a hit car goes back to its old state.

## Driving (0x40c720)

```
if 0x40ba60 finds two waypoints w1, w2:   0x40c230(rec, w1, w2)
else: v_fwd -= dt*v_fwd*4; v_lat -= dt*v_lat*4; ω -= dt*ω*5
```

### The path search (0x40ba60)

A depth-2 search from the car's waypoint (obj +0x38) over the link
directions of 0x414400: 0 = +0x18, 1 = +0x14 (straight), 2 = +0x1c.

- The order (0x40b9d0): state 8 or 10: 2, 1, 0; state 7 or 9: 0, 1, 2;
  else 1, 0, 2.
- The level L: 3 GRANNY, 1 SLOPPY, 0 BLIND, else 2.
- 0x414400(obj, wp, dir, L): the link, if it exists and passes:
  - straight (dir 1): 0x414220: the waypoint is not blocked (type bit 4)
    and no stepped car (+0x58 == 1) on it is in front (bearing 0x201..0xbff)
    and slower, unless that car is waiting at a red light (state 1);
  - sideways: 0x4143b0: not blocked, and the waypoint behind it (+0x20)
    carries no stepped car (0x414360). The loop runs L times but reads
    the same `+0x20` of the target each time; it never walks further
    back, so L only matters as 0 (no check) or not.
- Each level keeps 3 tried flags and a waypoint (7-byte frames). The
  assembly (0x40bb43..0x40bb6b) checks the second option's flag but sets
  the first's, so the middle option is never marked tried. On a backtrack
  the search continues from the failed child's waypoint, not the parent's
  (0x40bbdb..0x40bc05). The port keeps both.
- Success at depth 2: w1 = the depth-1 waypoint, w2 = the last.

### Steering (0x40c230, 0x40c110, 0x40c180)

With P the car's position, h its heading and b(Q) = 0x40bc40 (the racers'
0x417d70 bearing as a float, −2048..2048, the heading first wrapped to
[0, 4096)):

```
a1 = b(w1), a2 = b(w2), both taken from the car's waypoint's position
d  = clamp(a1 - a2, -200, 200)
W  = w2's position
if |d| > 1:
    s = (W - P) * d / 500, turned a quarter (sine table index 0x400:
        x' = sin·s.x − cos·s.z, z' = cos·s.x + sin·s.z)
    no shift when side 0, a2 > 0 and british, or side 1, a2 < 0 and
    not british ([0x54cc42])
    W += s
steer = clamp(b(W) / 8, -100, 100)            (±800 → ±100)
ω    -= dt*ω*4;  ω += dt*steer*v_fwd*0.01;  v_lat -= dt*v_lat*8
```

The `W` passed second to 0x40c110 is the only one it reads. The side-1
call also passes w1, which 0x40c110 ignores.

### Speed (0x40bf40)

```
want = 1000;  if |a2| > 50: want = max(30 - |a2|*0.05, 10)
want = min(want, +0x24)
want = min(want, slowest stepped car on w1 not beside (0x414140, 500 none))
if state != 3:
    want = min(want, speed - 3 of the slowest car on the car's own
               waypoint at bearing -512..512 (0x40be30, 100 none))
    v < want:            v += 4*dt
    want < v < want + 4: v -= dt*v
    v ≥ want + 4:        v -= 2*dt*v
else:  v -= dt*v;  v_lat -= dt*v_lat
```

### The horn sound (0x40c800, 0x414560, 0x414660)

While driving, the car swaps its sound for `TOETER` when the player is on
one of its next three straight waypoints facing the other way (heading
difference 0x701..0x8ff), or on its own waypoint and not beside or behind
(bearing 0x400..0xc00 excluded). Sound only.

## Recycling (0x412d50, 0x412e60, 0x4132c0)

Each frame, for each object in the object list 0x518ae0 (12-byte entries
{active, object, kind}) other than the player and of a kind other than 3
or 4:

- The window is the player's chunk ± (VISIBLECHUNKS − 1) (0x47cb70, which
  also handles the wrap).
- A car behind the window moves to its far end, one ahead of it to its
  near end. Then 0x412e60(obj, chunk):
  - rand() % 100 > 10 → nothing this frame (11 in 100);
  - only traffic cars without flag 0x4000 that have an AI_States record;
  - a random lane of the car's side list (lists of fewer than 2 → no move);
  - along: side 0: (DIRECTION == 0) == british; side 1: (DIRECTION ==
    0) != british ([0x54cc42]);
  - a blocked waypoint (bit 4), or a car near (0x4132c0), sets obj +0x58 = 0
    and returns. 0x4132c0 looks at the chunks −3..+3: within ±1 any car on
    the car's side, at ±2 and ±3 any car that is not a racer or cop (the
    player and traffic);
  - else: placed on the waypoint (0x476d40), heading 0x476ec0 (the chunk's
    direction, below), chunk, waypoint, the
    AI_States waypoints, obj +0x58 = 1, state 0, timer 0. **The speed and
    the velocity are kept.**
- 0x476ec0(obj, chunk, along): heading = (atan2(dz, dx) − π/2) · 4096 /
  2π from the chunk record's direction (+0x48, +0x50), + 2048 when `along`
  is 0. With DIRECTION and british 0, side 1 (the racers' side) faces along
  the chunks and side 0 against them.

At the start every car sits STARTCHUNK − 3k − VISIBLECHUNKS − 5 chunks
along, behind the window, so the first frames move them one by one to the
window's far end, each needing ±3 chunks clear there.

## `.pth` traffic (pth_trfc.cpp)

The path type table is at 0x501238, five functions per type: {init (+0),
start (+4), update (+8), end (+0xc), free (+0x10)}. A2's table (0x4966f0)
had three. 0x44d970 starts a path when the player's chunk changes to its
first chunk on the right lap (A2's rule; the run counters reset on a new
lap). In the shipped stages:

| type | count | handlers |
|---|---|---|
| 0 | 1 | update 0x44d6e0 |
| 3 | 1 | 0x44de10.. |
| 6 | 7 | pth_trfc: init 0x44e550, start 0x44e750, update 0x44e820, end 0x44e7d0, free 0x44e730 |
| 9 | 3 | init 0x44ec30, start 0x44eea0 |
| 10 | 22 | init 0x44ec30, start 0x44efb0 |
| 12 | 7 | none |

- **6**: a car that moves along the path's spline (0x44d1c0, Hermite)
  without physics, its matrix set from the spline's direction. When it
  loops it takes a new random traffic.ini vehicle. Not a traffic record.
- **9 and 10**: init makes a car from a random traffic.ini entry (rand() %
  COUNT), mass 1300, restitution 0.2, extents 4.0 / 1.0, kind 3, obj +0x58
  = 0. Start puts it on the path's point 0 (ground 0x41c9b0, obj +0x58 = 1)
  and makes the record: type 9 with (type 2, state 4, side −1), type 10
  with (type 3, state 5, side −1, obj side −1).
- **12**: when a car in state 0 enters a type-12 path's first chunk on the
  side the path starts on (0x40d070: its point 0 nearer a side-1 waypoint),
  it takes the path (state 6, point 0, path busy). Type 11 is the same with
  a 50% draw and a busy check; no stage has one.

The path states:

- 4 (0x40cc10): at point 0 the car waits for the light to turn red and 2 s
  on timer 1 (literally: `[0x4feaac] == 0` and 0x434dc0(1) > 2000). Then it
  follows the points (0x40c560: next point within 20 units; ω −= 4·dt·ω,
  ω += 0.02·dt·b(point)), accelerating at 5 m/s² to 12.5 (MaxSpeed60).
  When the path is the stage's path 0 it also turns towards point 1 every
  frame. Decide: at the last point, freed.
- 5 (0x40cda0): at point 0, point 1 and a heading snap towards it; then as
  4; past the last point it brakes (4·dt). Decide (0x40d8a0): at the end,
  ω = 0, and when its waypoint and the next two back carry at most one car,
  it joins: state 0, v_fwd = 10, side = whether the waypoint is on the
  chunk's second list (0x40d820).
- 6 (0x40cf60): as 4 without the wait, at least 5 m/s; at the end it stops,
  obj +0x58 = 0, path free.

## Blocked lanes in the data

The blocked bit is `test byte [wp + 0], 4` on the waypoint record
(0x414239, 0x4143c2), the `.dmp` type as loaded. Types in the stages are
0, 1, 2, 4, 5, 6 and the same with 0x80. Whole sides of some stages are
blocked (every waypoint of the chunk's list):

| stage | side 0 | side 1 |
|---|---|---|
| etappe0 (510 chunks) | 1–50, 460–466 | none |
| etappe1 (595) | none | 134–164, 176–221, 502–582 |
| etappe2 (699) | 55–81, 535–536 | 0–81 |
| etappe3, 4, 5 | none | none |

A car driving into such a stretch finds no path, decays to a stop at its
edge (0x40c720's else branch) and stays there until it leaves the window.
The search needs two waypoints ahead, so on etappe0 a side-0 car stops
once its own waypoint is on chunk 52. CONFIRMED at runtime
(`data/captures/traffic/e0_start70.txt`): from chunk 94 at 16–17.8 m/s to a
stop on chunk 52, waypoint 314, with v falling by (1 − 4·0.1)³ = 0.216 per
three frames. The recycling never places a car on a blocked waypoint, so
etappe2's traffic stays unplaced while the window's far edge is in 0–81.
At the etappe0 start, too, side 0 is never placed (its far edge is in
1–50); seen at runtime (`e0_idle.txt`).

## The port (traffic.c)

The cars are objects `VR_AI_TRAFFIC + i` of ai.c's world, so they share
the waypoint lists with the racers and the player. The hit callback
0x43b980 is the body's sticky `hit` flag, set by the car-car and rail
responses and read at the next handler pass. The box ground 0x41c9b0 is
shared with the trailers (drive.c `vr_box_ground`). Cars that are not
stepped are left out of the collision sweep.

Scripted runs (`vrview … --race --hold-throttle`, `VR_AUTOPILOT=1`,
`VR_LOG_AI=1`, 3000 frames) on etappe0–5: the cars cruise at 17.5 m/s and
follow the lanes, side 1 along the chunks and side 0 against them. They
queue behind a stopped car (0x414140, 0x40be30) and spin out in state 3
after a hit. On etappe0 they enter state 2 at the trigger-44 chunk 498.
The racers are unchanged: `vr_dump race` on etappe0, 1 and 4 gives the
same output as before.

Object +0x5c is "Ontrack" (the debug print at 0x409cfb, format
"Ontrack = %d." at 0x4f1e70). Traffic sets it 1 when made and when
leaving state 3, and 0 in states 2 and 3. Its reader is not found.

## Runtime check (Wine, session 10)

`tools/research/probe-traffic.py` samples the records and their objects
(data/captures/traffic/README.md). CONFIRMED:

- The spawn: 8 cars on etappe0, side 0 on chunk 481 waypoint 2301, side 1
  on 475 / 478 / 481 (waypoints 2266, 2284, 2302), two per chunk, want
  17.5, v_fwd 17.5, obj +0x58 = 0, Ontrack 1. These are the port's chunks
  and waypoints. The order of lanes differs (rand()'s state).
- A car placed by the recycling on chunk 34 faces 3298 (−798.2 stored);
  the port's 0x476ec0 stand-in gives 3296 there.
- Speed: v rises by 4·dt and drops by dt·v once past 17.5, a saw-tooth of
  15.8–17.9 at dt 0.1.
- State 2 (trigger 44, etappe0 chunk 498): v_fwd and the yaw rate are kept
  (15.84, 0.0074 for 7 s) and the car coasts straight on, stepped, with
  Ontrack 0. etappe0 is a highway that ends at chunk 509: the cars coast
  into the end and pile up on chunks 506–507. A hit there brings back
  +0x08 (state 0), not state 2. The port does the same.
- Resting against something, a car cycles state 3 (timer 1.0, rule 2) →
  0 for one frame → 3. The callback's state 3 with timer 2.0 comes only on
  a new touch: 0x475540 calls +0x70 only when obj +0x60 was 0 (0x4758a6,
  0x4758ff for the other body), and clears +0x60 after a substep without a
  hit (0x475929). The port first set `hit` on every contact, which held
  cars in state 3; it now keeps +0x60 as `touch`.
- The light [0x4feaac] stays 0 (red) for 90 s on etappe0. The port no
  longer advances it (no light objects are ported).
- etappe1 reads `[Traffic Track 1]`: 12 cars = MAX_TRAFFIC_LEFT 4 + RIGHT
  8. So the section number is the etappe.
- Rule 1 of 0x40d4c0 (path 0 of type 10, etappe1): four cars placed at
  the far edge (chunks 29–33, player on 4) were freed within 6 s, each when
  its distance passed VISIBLECHUNKS − 1 as that fell to 25. The record goes
  (+0x00 = −1); the object stays on its waypoint, so the free test at the
  far edge fails from then on and the other 7 cars are never placed. The
  port keeps the freed objects registered too.

### The horn (data/captures/traffic/e0_horn.txt)

etappe0 from chunk 70, `probe-traffic.py` with a `follow` step (H held,
the player steered at the nearest traffic car ahead going its way).
CONFIRMED:

- The give-way fires. Each time a car in state 0 had the player 0–4
  waypoints back along +0x20 with H held, it went to 7 or 8 on the next
  frame (cars 5, 3 and 7, flags 1, so n = 5). No frame had the player 5–9
  back in state 0, so the limit of 5 is not tested.
- State 8 moved cars 5 (waypoint 411), 3 (387) and 7 (453) to the
  left-hand lane; state 7 moved car 3 to the right-hand lane. At 411 the
  right-hand lane (419) is blocked (type 134 has bit 4), so 8 was the
  only way. Speed is unchanged in 7/8 (mean v_fwd 16.4–16.8 against 16.8
  in state 0).
- With the player behind, car 3 flipped 8 → 7 → 8 → 7 as the lanes it
  could reach changed.
- After the follow step ended, cars 3 and 7 stayed in 7 and 8 for the
  last 14 s of the run with nobody behind. Car 5 went back to 0 only when
  the recycling moved it to the window's far edge (chunk 98 → 49, player
  on 73).

The port's give-way (traffic.c `make_way`, `horn_behind`) follows the
same code; it has not been run against this capture.

## Open

- What reads object +0x5c (Ontrack). A state-2 car coasts at runtime, so
  it does not stop the step.
- Whether a freed car's object is drawn and still collides (it stays on
  its waypoint).
- The horn's limit of 5 waypoints at runtime. The 10 (GRANNY) and 3
  (BLIND) cannot occur with the shipped data: no traffic.ini section uses
  either keyword.
