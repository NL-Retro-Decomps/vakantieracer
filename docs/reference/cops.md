# The police (session 11)

Static reading of spel.dat (Ghidra 12.1.4 headless, `tools/research/fdis.py`), kept
outside this repository. Code facts are CONFIRMED (static) unless marked
otherwise; what a state *does in play* is marked where it is an inference.
Addresses are spel.dat virtual addresses. Sources: ai_cops.cpp
(0x4034a0–0x405850), Car_cops.cpp (0x414cd0–0x414ff0), ev_cops.cpp
(0x428420–0x4288a0), ai_radio.cpp (0x410da0–0x411190), and the shared
record code (ai.md).

A2 Racer II's police (its discoveries "The new AI model, traced", port
`cops.c`) shares the skeleton: type-9 `.omp` cops, a chase started from the
cop's chunk, records in the racer table, a catch that is game state 8. What
is new here: **tactics** from `cops.ini`, roadblocks, and different limits.
Nothing below is taken from A2 without a check in this binary.

## Where the cops come from

- **Parked cops**: `.omp` objects of type 9. The object creator's switch
  (0x43f5af: `dec eax; cmp eax, 0x18; jmp [eax*4 + 0x43f904]`) sends
  type 9 to 0x414e60. Every stage has them, all `police01_ANIM`: etappe0
  5, etappe1 13, etappe2 10, etappe3 6, etappe4 4, etappe5 3. That the
  switch value is the `.omp` type is STRONGLY SUPPORTED (A2's switch, the
  name, the counts); not traced from the loader.
- 0x414e60 makes the object a cop: prev chunk = chunk, side +0x4c = 1 when
  `[ETAPPE] direction` [0x54cbda] and `british` [0x54cc42] agree as
  (0, ≠1) or (≠0, 1), else 0; waypoint +0x38 = 0x477ca0 on that side;
  handler +0x68 = **0x403370**; the body from Car_cfg row [0x513d38]
  (mass +0x40, restitution 0.3, 0x473370); +0x64 = 1; sound
  `POLITIE_SIRENE`. The handler pass 0x474d50 calls an object's handler
  only when +0x58 ≠ 0 and its chunk is within the player's ± 2·VISIBLECHUNKS,
  or +0x64 ≠ 0 (0x474db3–0x474e57, CONFIRMED). The parked cops' chase test
  runs at runtime, so their +0x58 is 1 (STRONGLY SUPPORTED: nothing in
  0x414e60 or the chase start sets it), and with +0x64 they run on any
  chunk.
- **Two spare cops** for roadblocks (0x403a30, from 0x4041ed): objects
  [0x513e7c] and [0x513e80], with the mesh of Car_cfg row [0x513d48]
  (the second name, COP1) and the constants mass 1300, restitution 0.2,
  extents 4.0 and 1.0 (0x473370 takes a tenth of them as metres, so a very
  small moment of inertia); +0x58 = 0 (not stepped), ground handler
  0x41c9b0. Car_cfg COP1's own mass (1700) is not used. They are hidden
  until a roadblock places them.
- **Cop types** (0x403710): the Car_cfg `[TRAFFIC]` rows whose name is
  one of `cops.ini [Cop Names]` (COP0, COP1). Up to 3; each slot
  [0x513d00 + 4k] holds that row's mesh. 0x403910(obj) is the cop type of
  an object (its mesh, 0x474520, against the slots), or −1. In the
  shipped Car_cfg: COP0 = row 0 (MPOLIZEI), COP1 = row 9 (COUNTRY_COP).
- **Traffic as cops**: a traffic car with record flag 0x2000 runs the
  chase test from its frame (0x40dc71). No `traffic.ini` keyword sets
  0x2000 and no traffic section names COP0 / COP1, so with the shipped
  data no traffic car is a cop (STRONGLY SUPPORTED: data and the keyword
  table, traffic.md).

## cops.ini (0x403d40, 0x403ef0, 0x403f80)

- `[Cop Names]` Count (at most 19) names → [0x513d3c + 16k]; fewer than 2
  asserts (0x403a30, 0x414e60).
- `[Cop Tactics]` Count tactics; tactic i is a list of `STEP,value`
  pairs, parsed by 0x4034a0 into {code, value as int} at 0x512a40 +
  0xa0·i (at most 20 pairs):

  | step | code | handler |
  |---|---|---|
  | BESIDE | 0 | 0x404760 |
  | SIGN | 1 | 0x4048a0 |
  | INTO | 2 | 0x404980 |
  | MEGAPHONE | 3 | 0x4048e0 |
  | HANDBRAKE | 4 | 0x405030 |
  | FRONT | 5 | 0x4046a0 |
  | ROAD_BLOCK | 6 | 0x404fc0 |
  | PUSHING | 7 | 0x405170 |
  | STATUS | 8 | 0x404940 |

  Anything else prints "Unrecognized state" and gives −1. The end of a
  list is code −1: a constructor (0x4032a0, 0x403360) fills all 600
  pairs (30 tactics × 20) with {−1, 0}.
- `[Track <etappe> Tactics]`: `Default` → [0x513d0c..], count [0x513e94];
  `Cop<k>` → tactic lists per cop type at 0x5129c8 + 40k, counts
  [0x513e84 + 4k].
- The pick (0x403950): with a cop type that has tactics, 75 in 100
  (`rand() % 100 < 75`) its own list, else (or with no own list) one of
  the Default ones, each by `rand() %` count.
- **The own-list pick indexes wrongly.** It returns `0x512a40 + (t +
  20·type)·8`, which is pair t of tactic *type*, not the start of tactic
  t (the Default branch, `+ t·0xa0`, is right). So a COP0 cop with
  `Cop0=2,3,4` runs tactic 0 from its pair 2, 3 or 4 to its end.
  CONFIRMED at runtime: a cop ran MEGAPHONE 2, BESIDE 1 (tactic 0 from
  pair 3), two others BESIDE 1 first (pair 2 or 4); no cops.ini tactic
  starts that way (data/captures/cops/e0_racers.txt).

## The record

Cops use records 6–29 of the racer table 0x5141c0 (ai.md). The fields a
cop uses besides the racer ones:

| off | meaning |
|---|---|
| +0x08 | the tactic step index |
| +0x0c | time spent in the step (s), counted only while the step is engaged |
| +0x10 | the tactic (a pointer to its pairs) |
| +0x40 | the target object |
| +0x4c | the `.pth` path (state 19) |
| +0x50 | the lane preference passed to the path choice |
| +0x58 | timer: state 6, PUSHING |
| +0x5c | the state timer (as for racers), −3 at the start |
| +0x70 | the `.pth` point index (state 19) |
| +0x84 | carsN.dat record: the cop type + 6 |
| +0x88, +0x8c, +0x90 | steer, throttle, brake (as for racers) |
| +0x94 | the "handbrake" flag (HANDBRAKE, state 18) |
| +0xb4 | skill: 19.0 (0x41980000) |

0x406720(obj) is an object's record (−1 none), 0x403320(obj) the first
cop chasing obj, 0x4066b0 frees a cop record (and its siren slot).

## A cop's frame (0x403370)

The handler sets object flags |= 2 and the ground handler 0x41c9b0
(traffic's box ground). Unless the FreezeRacers bonus [0x516adc] is on:

- no record: the chase test **0x40abe0**, then 0x417aa0 (v_lat, v_fwd and
  the yaw rate lose 10·dt of themselves: a parked cop stays put), then
  the wheels 0x424660;
- a record: the transitions 0x4060a0 over the cop table, HandleAIObject
  0x40a450 with the cop states, the wheels.

Under the bonus all three velocities lose 5·dt of themselves instead.

### The chase test (0x40abe0)

With c = the cop's chunk − 2 (wrapped), and only if the cop has no record:

1. a racer on chunk c with v_fwd ≥ its record +0x80 (the speed limit its
   triggers set): chase that racer;
2. else, the player on chunk c (`[0x54d014]`, the player's chunk: CONFIRMED at runtime): 0x409780 gives the speed
   trigger for the cop; above the limit for it, chase the player:

   | trigger | limit | intel.ini (× 0.25) |
   |---|---|---|
   | 4 | [0x51587c] | MaxSpeed60 = 50 → 12.5 |
   | 5 | [0x515880] | MaxSpeed80 = 70 → 17.5 |
   | 6 | [0x515884] | MaxSpeed120 = 100 → 25 |
   | 8 | [0x515888] | NoMaxSpeed = 50 → 12.5 |

   A2 had 4..7 with 8 illegal; here 7 is not a case. The ×0.25 is
   ai.md's reading of the loader.

### Starting a chase (0x4062a0)

Nothing happens when `[Options] Police` [0x54cc4a] is 0, or when the cop
is type 2 and the league [0x54cc46] is not 2. The limit of cops on one
target: CopsPerPlayerEasy / Hard (by [0x54cbc6]) for the player,
CopsPerRacer for a racer (all 1 in the shipped intel.ini). [0x54cbc6] is
game.ini `[OPTIONS] difficulty` (0 easy). On a city stage (stage record
+0x00 [0x54b914 + 0x8f·etappe] == 1, raser.ini `[MAPS]` arg 0) the start
goes ahead only if `5000·dt ≥ (rand() % ftol(t))·200`, where t is the
target's +0x68: a racer record's (`0x514228 + 0xbc·rec`) or [0x54d050]
for the player (0x40636b–0x4063a2, CONFIRMED). Both count up by dt each
frame (the racers in 0x4060a0, the player at 0x43ae8f) and are set to 1.0
at a chase start and when a chase ends (state 8). So the longer since the
target's last chase, the smaller the chance; t below 1 would divide by
zero (not seen: it starts at 1). The cops on the target are counted over
records 6–29, those in state 25 left out. Then in the first free record
from 6:

- state 24, target +0x40, +0xb4 = 19.0, tactic +0x10 = 0x403950, step 0,
  step time 0, +0x84 = type + 6, +0x5c = −3;
- object flags |= 3, side = the player's side, siren on (0x414db0),
  handler 0x403370, ground 0x41c9b0; a traffic car gets record flag
  0x4000;
- the target's +0x68 = 1.0 (a racer's record, or [0x54d050] for the
  player), and for the player radio event 1.

## The cop states (HandleAIObject 0x40a450, table 0x40aea0)

| state | handler | what it does |
|---|---|---|
| 24 tactic | 0x4052d0 | run the current step; when its time > its value, next step, time 0, +0x94 = 0 |
| 18 | 0x40f5a0 | +0x94 = 1, steer += 75·dt (to 100), throttle and brake 0, 0x418150 and the body moves 0x416d50 / 0x416b10 / 0x416a00; LIKELY a handbrake turn back to the target |
| 10 | 0x4102d0 | unstick (the racers') |
| 5 caught | 0x405780 | see "The catch" |
| 6 | 0x405850 | v_lat, v_fwd, yaw rate lose 5·dt of themselves (stand) |
| 25 drive off | 0x405430 | Ontrack 0; the racers' path choice and drive (0x40e990, 0x401c10); brake (200/s, to 100) above 16 m/s; +0x5c += dt |
| 8 | 0x405520 | free the record; the target's +0x68 = 1.0 |
| 15 gave up | 0x405410 | radio event 2; the vehicle 0x401c50 |
| 26 roadblock | 0x405680 | stand (5·dt); freed with object +0x58 = 0 and +0x68 = 0 once more than VISIBLECHUNKS behind the player |
| 19 `.pth` cop | 0x40f630 | follow a type-? path from 0x44c640 (`init_cop_path_type`); not read further |
| 9 | 0x40f280 | the racers' finished state; set by trigger 14/15 on a non-city stage (0x40a2b0) |

Transitions (0x4060a0 order; first match wins):

| from → to | test | fires when |
|---|---|---|
| 24 → 10 | 0x403120 | +0x5c > 2 and the target faster than 20 m/s (else +0x5c = 0) |
| 10 → 24 | 0x402bb0 | +0x60 > 2.5; throttle 100, brake 0, +0x5c = −5 |
| 24 → 18 | 0x403030 = 1 | cop chunk − target chunk > 3 and the step is not ROAD_BLOCK |
| 18 → 24 | 0x403030 = 0 | |
| 24 → 15 | 0x4030a0 | the step code is −1 (the tactic is over) |
| 25 → 8 | 0x4030d0 | more than 30 chunks from the player (0x4773c0) |
| 24 → 5 | 0x4055c0 | the target's v_fwd² + v_lat² < 50 and its distance² < 25000 (15.8 m) |
| 5 → 6 | 0x402ba0 | always (LIKELY: a stub returning 1) |
| 6 → 25 | 0x402450 | +0x58 reaches 4 s; siren off |
| 26 → 5 | 0x4055c0 | as 24 → 5 |
| 24 → 15 | 0x403180 | \|cop chunk − target chunk\| > 50 (a constant; intel.ini GiveUpDist = 50 is not read here) |
| 15 → 25 | 0x402ba0 | always |

So intel.ini StopSpeed (7) and GiveUpDist (50) match the constants 50 = 7²+1
and 50; whether they are read anywhere is open. ChaseTimeEasy / Hard are not
used by these tests.

## The tactic steps

Shared drivers (d = cop chunk − target chunk, 0x404280):

- 0x4042f0 **follow**: the path choice and drive to its waypoint (plus the
  0x4104e0 side offset when the step is PUSHING); if the target is slower
  than the cop: throttle 0, brake += 400·dt (to 100); vehicle; +0x5c += dt.
- 0x404440 **catch up**: as follow without the offset, +0x94 = 0; unless
  the step is ROAD_BLOCK or HANDBRAKE, brake when the cop is faster than
  the target + max(5 − 3d, 0).
- 0x4045b0 **hold back**: brake when faster than the target − 5.

| step | engaged when (the step time runs) | then | else |
|---|---|---|---|
| BESIDE | \|d\| < 1 and the target at bearing 0x301..0x4ff or 0xb01..0xcff | follow, lane preference toward the target swapped (1 ↔ 2) | lane 0; d > 0 hold back, else catch up |
| SIGN | always | follow, lane toward the target | |
| INTO | same chunk, bearing 0x201..0x5ff or 0xa01..0xdff | follow, lane toward the target | lane 0; target chunk ≤ cop chunk hold back, else catch up |
| MEGAPHONE | always | follow, lane 0; radio event 5 when the target is the player | |
| HANDBRAKE | d == 2 on the same waypoint lane (0x4140e0), or already started (+0x94) | +0x94 = 1, steer +0x88 = 100, 0x418150 | d < 2 and not started: catch up; d == 2 other lane: follow; else hold back |
| FRONT | d == 1 | follow, lane toward the target | d < 1 catch up, d > 1 hold back (lane toward the target) |
| ROAD_BLOCK | — | the player as target: a roadblock (0x404f20); next step, and state 25 when that is the end | |
| PUSHING | \|d\| < 2, bearing as BESIDE | follow with the side offset, lane swapped; +0x58 += dt | +0x58 = 0; d > 0 hold back, else catch up |
| STATUS | always | follow, lane 0 | |

The bearing is 0x401e20 (0 ahead, 4096 a turn). What "lane toward the
target swapped" does in play (stay beside rather than move in) is LIKELY.

### Records

- A chase takes the first free record from 6 (0x4062a0). A roadblock's
  0x406210 searches **from record 0**. With fewer than six racers the
  slots count..5 are free (the shipped NrOpponents is 4; `Opponents=0`
  frees all six), so the spares land in racer slots. STRONGLY SUPPORTED
  (static) for what follows:
  - 0x4060a0 then uses the racers' table, which has no rule from 26: the
    roadblock cop never goes 26 → 5 and cannot arrest;
  - once the player is VISIBLECHUNKS past it, 0x405680 calls 0x4066b0,
    which refuses records below 6 ("Illegal cop, this is a racer") and
    keeps the record; the object loses +0x58 and its handler;
  - so 0x404a90 (nothing while a spare has a record) places one roadblock
    a race.
- 0x4066b0 frees a record with 0x406000(rec, −1): state −1, target −1,
  +0x58 0, +0x5c −10, +0x44/+0x48/+0x54 0, +0x4c −1, lane 0, +0x74 −1,
  +0x14 0, +0x68 1.0, TARGETPOS −1. The car part (+0x84 on: car, inputs,
  gear, +0x94, skill) is kept.
- 0x40af90 leaves records 6–29 with obj −1, 0x401080's car part (+0xb0 =
  200, +0xb4 = 0, +0xb8 = 1.0, inputs 0) and +0x84 = 0 (bss). 0x406210
  sets neither +0x84 nor +0xb4, so a roadblock cop in a fresh record that
  later drives off (state 25) uses carsN.dat record 0 and skill 0, which
  makes 0x401200's corner speed 70 − b/0 (LIKELY: a braking cop).
- carsN.dat record 7 (COP1, type + 6) is all zeros in cars0.dat; only a
  chasing COP1 would use it, and the spares never chase.

### Roadblocks (0x404f20, 0x404a90)

From the player's chunk + 50 forward, the first chunk n where n − 1, n and
n + 1 have no car on any waypoint (0x414aa0) and the next chunk's side has
at least 2 lanes (chunk record +0xe4 / +0xe8 by `british`). The loop has
no bound. 0x404a90(n) does nothing while either spare cop has a record.
Otherwise, with L lanes:

- L < 3: one cop on lane 0 (L = 1) or lane rand() & 1 (L = 2);
- L ≥ 3: two cops, lanes 0 and 2;

each put on the lane's waypoint (0x476db0), stepped, flags |= 1, record
state 26 with the player as target (0x406210), and turned by the bearing
to the waypoint's straight (else back) link + 1024: across the road.
Radio event 4. Two slips: the one-cop branch does not set the ground
handler (the frame 0x403370 sets it anyway), and the turning loop tests
+0x58 of objects 0 and 1 instead of the spares' (its object offset starts
at 0 and steps 0xe4, while the spare ids come from [0x513e7c]).

## The catch (0x405780) and the arrest sequence

- The target is the player: if the game state is 0, game state 8
  (0x439280) and radio event 3. A racer: its state 7 (held; ai.md's
  7 → 0 rule 0x402450 releases it after 4 s). Every cop chasing the same
  target goes to state 6.
- Game state 8 runs action 11 (ev_cops.cpp): init 0x428740 adds 1 to
  `g_times_caught` [0x519cf4], points the camera at the chasing cop
  (0x4284d0, 40 units back and 30 up) and plays a sample (0x428420: one
  of two for the first catch, one for the second, one of two for the
  third); on the third catch with `[0x4f65e0]` == 3 the player object
  +0x50 = 1. The update ends after 4000 ms; with `g_times_caught` > 2
  it sets the game-over mode 2 (GEARRESTEERD) and state 6 instead. The
  end restores the camera and sets state 0. So the third arrest ends the
  race (A2's three warnings, CONFIRMED here from code).
- In every game state but 0 the player's forces brake the car
  (race.md).

## The radio (0x412230, this = 0x516ae0)

A one-slot queue: an event is taken only when none is pending (+0x1dc).
1 chase (→ sequence 1), 2 gave up (8), 3 arrested (9), 4 roadblock (11),
5 megaphone (14); 6, 7, 8 name a racer (15, 17, 19; by its character);
9 the player's car (21). The chunk triggers 48–57 set the radio's place
name (0x410d80). Sound only.

## Siren slots (0x414db0, 0x414d50)

A count [0x516df4] of cops with the siren on, [0x516dec] = count ≠ 0;
0x414d50 keeps the cop in a 20-slot list [0x516d9c]. The cop triggers
(0x40a390) turn the siren off in game states 3 and 6.

## Runtime check (Wine, session 11)

`tools/research/probe-cops.py` (data/captures/cops/README.md), etappe0 from chunk 310
with full throttle past the cops on chunks 320–321. CONFIRMED:

- The parked cops chase. With the four racers on, the three cops on
  320/321 each took a racer (records 6–8, state 24) before the player
  came by, and none took the player: a cop with a record skips the chase
  test. `[0x54d014]` is the player's chunk.
- With game.ini `Opponents=0` the cop on 320 chased the player (record 6,
  target the player's object). It went 24 → 10 (unstick) once and 24 →
  18 while more than 3 chunks ahead. The siren count [0x516df4] was 1.
- The catch fired on the first frame with the player at 5.69 m/s (v² <
  50) and 153.5 units from the cop (d² = 23569 < 25000; the frame
  before, 25092). Game state 8 for 4.03 s of wall time (GetTickCount),
  `g_times_caught` 1, then state 0; the cop 5 → 6 at once, 6 → 25 after
  4 s of engine time, siren off.
- Not seen: the third arrest's game over, a roadblock, state 15 or 8.

## The port (cops.c)

Each cop object VR_AI_COP + j keeps its own record r[VR_AI_COP + j] in the
AI's table, so the record numbers of the original are not kept; the
racer-slot rule above is kept as a flag. The racers' driving code is
shared (ai_int.h). Not ported: state 19, the radio, the siren sound and
the arrest camera, traffic cops, FreezeRacers, the racer triggers of a
racer-slot cop. Parked cops register on their own side's waypoints
(SPECULATIVE: object +0x1c not read for them).

Scripted runs (vrview `--race --hold-throttle`, `VR_PLAN=up,down`,
`VR_LOG_AI=1`, a copy of the data with `startchunk` set):

- etappe0 from 310, `Opponents=0`: cop 914 takes the player (state 24),
  runs into the parked cop on 321 and pushes it at 0.7 m/s, with one
  24 → 10 that does not move it. The original's capture shows the same
  push (0.9–1.5 m/s) and unstick, but frees itself after about 27 s; the
  port's cop pushes the parked one along for the whole run. The
  difference is in the body contact (drive.c), not the cop rules (open).
- from 415: cop 1183 takes the player, catches it (game state 8 for 4 s,
  then 0), stands 4 s (6 → 25), drives off, and is freed 31 chunks from
  the player.
- from 310 with four opponents: the cops on 320/321 take racers (targets
  1, 0 and 3), as in `e0_racers.txt`; two start with MEGAPHONE from the
  own-list pick.
- a cops.ini whose tactic 1 is `ROAD_BLOCK,3,…`: both spares stand across
  chunk 472 (lanes 0 and 2) in racer slots.
- `vr_dump race` on etappe0, 1, 2, 3, 4, 5 prints the same as before.

## Open

- State 19 (`.pth` cops, 0x44c640, 0x40f630) and whether any stage's
  `.pth` has a cop path.
- Whether StopSpeed, GiveUpDist and ChaseTime are read anywhere.
- The game over on the third arrest, roadblocks (and the racer-slot rule)
  and the give-up at runtime.
- Why the original's chasing cop gets past the parked cop on 321 and the
  port's does not.
