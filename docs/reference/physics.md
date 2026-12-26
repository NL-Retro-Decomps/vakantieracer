# Player-car physics (session 5)

The shipped steering model, `Game.ini [OPTIONS] stuur_model = 0` (`0x54cc06`,
tested at `0x43adbd`), is a new model driven by `PhysN.dat` (field map in
file-formats.md "PhysN.dat"). It is **not** A2 Racer II's CARS.DAT model.
Static reading of spel.dat, with the Ghidra output kept in
Ghidra output that is not published. Everything below is
CONFIRMED (static) unless marked otherwise, and the model as a whole was
checked against the running game (see "Runtime check").

## Call chain, per frame

```
0x43aaa0  player update
  0x4566c0  keyboard input  (0x456b60: the analog path)
  0x417b50  (car, steer [0x54ce18], throttle [0x54ce1c], brake (float)[0x54cfc8])
            turbo [0x54cfbc] forces throttle to 100
    0x419360  physics: forces and torque into the body's accumulators
0x475540  object step, all objects: integrate, collide, then clear the accumulators
```

`dt` is `0x4777f0(0x565a88)`: the frame time, clamped to at most 0.1 s, and
0.1 when it reads 0.

## The body

The car is an engine object, a record of 0xe4 bytes in `[0x563d80]` (index
`[0x54cff0]` for the player). Velocities are in the car's own frame, in m/s.

| offset | meaning |
|---|---|
| +0x20 | index of its 3D object in `[0x58abf0]` (records of 0xa9 bytes; +0x10 a 4x4 matrix, +0x50 position, +0x78 heading) |
| +0xa4 | 1 / mass |
| +0xa8 | 1 / yaw inertia |
| +0xb0, +0xb4, +0xb8 | velocity: lateral, vertical, forward |
| +0xc0 | yaw rate, rad/s |
| +0xc8, +0xcc, +0xd0 | force accumulator (lateral, vertical, forward), N |
| +0xd4 | yaw-torque accumulator |

`0x474cf0(body, fx, fy, fz, px, -, pz)` adds a force applied at (px, pz) in
the car's frame: `F += f; torque += fz*px - fx*pz`.

## Integration (0x4749e0), Euler

```
d      = rotate_by_heading(v_lat, v_fwd) * 10 * dt     // world units are 10 per metre
pos.xz += round(d * 10000) / 10000
dh     = 4096 * dt * yaw_rate / 2pi                     // heading: 4096 units per turn
heading += dh
(v_lat, v_fwd) = rotate(-dh) (v_lat, v_fwd)             // keep velocity in the car frame
v      += F * (1/m) * dt
yaw_rate += torque * (1/I) * dt
```

The sine tables have 4096 entries at run time: the file holds 1024 / 1023 at
`0x508db0..0x508db8`, but the table builder `0x485c90` stores the size there at
start-up, and memory reads 4096, 4096.0, 4095 (CONFIRMED, runtime). A heading
read from memory wrapped at 4096.

`0x475540` runs the **player** (`[0x565a38]`, set from `0x54cff0` by
`init_player_car` via `0x476b00`) in **8 substeps of dt/8**. Objects with flag 4
use RK4 (`0x4762b0`) in 2 substeps, and all others use 1 Euler step. The
forces stay constant through the substeps and are cleared at the end of the
frame. Before stepping, `v_lat` and `v_fwd` are rounded to 1e-4. With
collision on (`[0x565a30]`), each substep is swept against the nearby
collision boxes first; see "Collision" below.

## Forces (0x419360)

```
skid_flag [0x54cfcc] = (throttle > 0 && v_fwd < 0) || (brake > 0 && v_fwd > 0)   (0x4192d0)
if state [0x54cb92] == 8: v_lat, v_fwd, yaw_rate -= dt * 10 * value   (0x417aa0) and stop
if state != 0: no_control [0x54cfb8] = 1, throttle = brake = 0
if wheels on the ground > 1 (0x41c960):
    s2 = v_fwd^2 + v_lat^2
    if s2 >= 100:  tyre model (0x418cb0)
    else:
        if s2 < 5: steer *= s2 * 0.2
        low-speed model (0x418800)
    longitudinal (0x419010)
    gearbox (0x419190)
    v_fwd = max(v_fwd, -15)
    skid [0x516e14] = min(10, (int)|v_lat * 0.5|), or 10 when no_control and |v_fwd| > 1
odometer [0x518ab0] += v_fwd
```

(`0x419360` also has an `s2 < 20` branch inside `s2 >= 100`, which can never
run.)

PhysN field names below are file-formats.md's. `r` = car record, `t` = tyre
tier `[0x54d0a4]`, `e` = motor tier `[0x54d0a0]`, `g` = gearbox tier
`[0x54d0b0]`, `m` = mass = 1 / body+0xa4.

### Tyre model, above 10 m/s (0x418cb0)

Slip angles (0x418980), with `δ = steer * maxSteer * 0.01`, and 0 when
`v_fwd` is 0:

```
α_front = δ - atan((v_lat - cgFront * yaw_rate) / v_fwd)
α_rear  =   - atan((v_lat + cgRear  * yaw_rate) / v_fwd)
both negated when v_fwd < 0
```

Lateral force per axle (0x418ac0), front with fields 48/51/54 + t and rear
with 39/42/45 + t:

```
load = m * share * 9.8       share = field 1 (front) or 2 (rear); rear * 0.6 when no_control   (0x418a50)
F    = cos(δ) * (A*α + B*sin(C*α)) * load * 0.25
```

So the menu's "Magic Formula" labels name a linear term plus one sine (A
"steepness", B "fall off", C "fall off moment"). This is not Pacejka's full
formula. `cos(δ)` multiplies the rear axle too. The front force is applied at
(0, +cgFront) and the rear at (0, -cgRear) (`0x418bd0`).

### Low-speed model, below 10 m/s (0x418800)

```
yaw_rate -= dt * yaw_rate * 3
yaw_rate -= dt * steer * 0.05 * sign(v_fwd)     (sign: + for v_fwd >= 0)
v_lat    -= dt * v_lat * 4
```

This acts directly on the velocities, with no forces.

### Longitudinal (0x419010 with 0x418d90 and 0x418e80)

```
rpm_saved = (int)rpm;  if v_fwd < 0: rpm = 4000
torque(rpm) = (A_e * rpm + B_e) * rpm + C_e                    fields 9/12/15 + e   (0x418d50)
drive  = torque * gear_ratio[18 + 6*g + gear] * throttle * 0.0307
brake  = brake * field8 * 0.01 * (1.2 if abs==1, 1.5 if abs==2)   abs = [0x54d0ac], game.ini [PLAYER] ABS
extra  = (4000 if turbo) + [0x518aa8] when [0x518aa5] is set (0x419560: 0..50000, a script hook via 0x43d610)
Fz     = drive + extra - brake                                     (brake also pushes a car at rest backwards: reverse)

μ = field 57 + t,  v = v_fwd
roll   = v > 1e-5:  -(μ*m*9.8) - v²*μ*2.8;  v < -1e-5: +(m*9.8 + v²*2.8)*μ;  else 0
air    = v² * field6 * -0.456
slopeZ = matrix[+0x34] * m * -9.8          (the forward axis's y: uphill pulls back; skipped when no_control)
slopeX = v > 5 ? matrix[+0x14] * m * -1.96 : 0   (also skipped when no_control)
Fz    += roll + air + slopeZ
no_control: v_fwd >= 10: Fz -= 30000;  <= -10: += 30000;  else Fz -= v_fwd * 1000
rpm = rpm_saved
apply (slopeX, 0, Fz) at (0, +cgFront)
```

### Gearbox and rpm (0x419190)

```
n = 5 + (gearbox tier != 0)
if v_fwd < 0: rpm = 800, gear = 0; return
w = v_fwd * 3600 / 60 / (2 * pi * wheelRadius) * 3.07
for gear = 0..n-1: rpm = shift[gear] * w * 0.666; if rpm <= maxRpm(field 36 + e): stop
if none fits: gear = 4 + (tier != 0), rpm = w * shift[n] * 0.666   (the table's entry n, past the last gear)
rpm = max(rpm, 800)
```

`shift[]` is a table in the exe at `0x4f37b4`: 8.7, 4.9, 3.7, 2.5, 2.0, 1.6.
It is not PhysN's gear ratios, which only scale the drive force. The gear
picks the PhysN ratio `[0x517828 + (gear + 6*(g + 10*r))*4]`.

## Inputs (0x4566c0, keyboard)

- Actions `CarLeft`, `CarRight`, `CarForward`, `CarBackward` through the
  engine's input layer.
- Steering: each side's action is given an attack rate `dt*k` and a release
  rate `dt*1.1`, where `k` = 1.1 below 5 m/s, falling linearly to 0.5 at
  75 m/s and over (`0x4e0800..0x4e080c`, slope computed at `0x451340`). Then
  `steer = (right*200 - left*200) * 0.5`, so -100..100. That the input layer
  ramps each axis linearly at those rates is LIKELY; `0x4b4c70` was not read.
- Throttle (0x456400): held = `min(100, (int)(throttle + dt*300))`; released = 0.
- Brake (0x456440): held = `min(100, (int)(brake + dt*320))`, and it sets the
  brake-light flag `[0x54cfcc]`; released = 0.

## Runtime check (session 5)

`tools/research/probe-physics.py` runs spel.dat under Wine and reads the player's state
each frame from `/proc/<pid>/mem`. Under Xvfb the game draws about 5.5 frames a
second, so every frame's dt is clamped to 0.1 s; the port replayed the same
inputs at dt = 0.1 (`VR_DT=0.1 VR_TIERS=1,1,1,1 vr_dump drive …`). Logs are in
`data/captures/physics/`. The car was car 5 with all four tiers at 1, as in the
shipped game.ini.

- Body, read from memory: 1/m = 0.001 (Car_cfg.ini's 1000, CONFIRMED) and
  I = 2062, matching m/12·(w²+l²) for the Ferrari mesh's box (the port gets
  2066).
- Inputs: the throttle starts at 20 (`0x43a417`) and goes 50, 80, 100 at
  +30 a frame. Steering moves 10.1 a frame at 16 m/s, where the formula gives
  10.06. Keys held during the start countdown are ignored by the throttle
  (it stays at 20) but not by steering.
- Full throttle (`full_throttle.txt`): the RPM, which the game computes once
  a frame from the speed, climbs by 181, 194, 234, 272, 314, 356, 402, 448,
  490, 525, 549, 558 per frame in first gear. The port gives 174, 204, 240,
  278, 322, 366, 413, 456, 495, 526, 543, 544, and both change to second on
  the same frame (5376 → 3335 against 5495 → 3392). Second-gear steps agree
  within 3%.
- Full throttle and right lock (`throttle_right_lock.txt`): in the
  low-speed model the yaw rate settles at -1.65 rad/s (the formula's limit
  is -1.667); above 10 m/s the tyre model takes it from -1.62 to -2.57 over
  14 frames, against -1.59 to -2.56 in the port, with the same rise and fall
  of the lateral velocity. Speed after 3.8 s of driving: 17.83 m/s against
  17.79.

So the model in this file is **CONFIRMED (runtime)** for driving on the
first stretch of etappe 0, for the longitudinal part, the low-speed model
and the tyre model. The two runs that hit other cars or a rail stopped
matching at the impact, as expected: contact is not in the port.

## Collision (session 6)

Static reading (Ghidra output, not published),
CONFIRMED unless marked otherwise, and checked against a rail impact in the
running game (see "Runtime check: contact and ground").

### Boxes

All contact is 2D, in x and z. Every candidate is a box record of 19 floats
(`0x565b90`, at most 200, "Max nb of bboxs reached"): four corners in the
box's own frame, the position, a height, the body index (-1 for a rail), the
heading rounded to an int, and an is-a-body flag.

- A body (`0x47d260`, `0x47cf30`): the corners are the mesh table's
  (`0x58af28`, 0xbc per mesh) box points at +0x10, +0x1c, +0x4c, +0x40.
  The port uses the body mesh's x and z extent, in the order (lo x, lo z),
  (hi x, lo z), (hi x, hi z), (lo x, hi z). That this is the same order is
  LIKELY.
- A rail (`0x47d0d0`): corners (-10, -1), (0, -1), (0, len+1), (-10, len+1),
  placed at the `.cmp` rail's start. The rail reader `0x481460` stores
  `len = sqrt(dx² + dz²)` and the heading `(atan2(dz, dx) - π/2) · 4096 / 2π`.
  So each rail is a box 1 m deep on the left of its direction. Rails come in
  pairs running both ways, which makes a wall 2 m thick (etappe0 rails 17/22
  and 25/29).
- Candidates (`0x47d390`): the rails listed by the `.pmp` for the chunks
  within 1 of the body's chunk (skipped when body+0x5c is set), and every
  other body within 10 chunks. Excluded are the body's two links (+0x40,
  +0x44) and bodies with flag 8.

### The sweep (0x47d4a0), once per substep

```
if v_lat == v_fwd == yaw_rate == 0: free = 0, turn blocked; return
free = 1
for each candidate K:
    my corners moving by rotate(h_me - h_K)(v_lat, v_fwd)·dt·10, in K's frame, into K
    K's corners moving by -(v_lat, v_fwd)·dt·10, in my frame, into me
    each test (0x47d990): corners turned into the other box's frame
        (0x47dd90, 0x47de30); each corner's segment is Liang-Barsky
        clipped (0x47dfb0, 0x47df10) against x in [c0.x, c1.x],
        z in [c0.z, c2.z]; the smallest entry fraction wins
    a fraction below free: free = it (not for a flag-4 body against a
        rail), and the contact is recorded (0x47b230)
turn check: the box moved by free·step and turned by ceil/floor(ω·4096·dt/2π)
    (away from zero: 0x4c981d ceil, control word 0x1b3f; 0x4c974e floor,
    0x173f); if one of its corners is strictly inside a candidate, or the
    reverse (0x47db80), the turn is blocked
```

The clip returns 1 (no hit) when the segment starts outside and misses, or
starts inside and leaves. It returns 0 when the segment starts and ends
strictly inside; the edge is then the nearest one. Edges are numbered
0 = lo z, 1 = hi x, 2 = hi z, 3 = lo x.

The contact (`0x565b30..`): the corner that entered, in its own box's
frame, and a normal. The normal is the outward normal (dz, -dx) of the edge
it crossed (`0x47e440`), turned into the body's frame. When a rail corner
entered the car, it is the car's own edge normal negated. In that case the
recorded point is the rail's corner in the rail's frame, and the impulse
uses it as a lever arm on the car anyway. The port keeps that.

### Bounce and integration

For the player and flag-4 bodies, when the sweep found a contact and
`free != 0` (`0x475c80`):

```
vn = v · n
if vn <= 0:
    v' = v + (10 - vn)·n          (flag 0x10: only v_fwd changes)
    free' = sweep with v'         (the contact record is saved and restored)
    the step moves by free'·v' instead of free·v; a blocked turn sticks
```

`0x4749e0` then moves by that displacement, turns unless the turn is
blocked, and rotates the velocity by the would-be turn in either case. Then
`0x47b1e0` applies the impulse (`0x47af10` against a rail, `0x47a6c0` car
against car):

```
r  = contact point · 0.1                       (metres)
vp = (v_lat - ω·r_z, v_fwd + ω·r_x)
vn = vp · n;  if vn > 0: nothing
j  = -(1 + e)·vn / (1/m)                       e = body+0xac
v += (1/m)·j·n
ω += 0.25 · clamp(±6, (1/I)·j·(r_x·n_z - r_z·n_x)·0.34)
v_y = (1/m)·j·1.5                              (set, not added; never moves the car)
+0xbc += (1/m)·n_z·j·16;  +0xc4 -= (1/m)·n_x·j·16   (not traced further)
```

The restitution e is 0.05 for the player (`0x419a77`). Other callers of
`0x473370` pass 0.3 (`0x414f81`) and 0.2 (`0x420709`).

### Car against car (session 8)

The candidates (`0x47d390`) are:
- the rails of chunks −1..+1, unless object +0x5c is set;
- every other object within 9 chunks (`0x4773c0 < 10`), unless it is the
  object's own +0x40 / +0x44 link (a racer's trailer) or has flag 8
  (`0x47cf30` makes its box).

The sweep treats the other body as standing still. When both boxes are
bodies, `0x47b230` records type 1:
- 0x565b38 = the body whose corner entered, 0x565b3c = the body whose edge
  was crossed;
- the point is the corner in its owner's frame;
- the normal is the edge's outward normal turned into the corner owner's
  frame (as for a car corner into a rail).

`0x47b1e0` sends type 1 to `0x47a6c0`, with A = corner owner, B = edge
owner, and each heading = 3D object +0x78 truncated (`__ftol`):

```
n, rA, vA = A's normal, point·0.1, velocity, turned to the world by hA
vB        = B's velocity turned by hB
rB        = rA + (posA - posB)·0.1                (3D object positions)
vpA = vA + ωA × rA,  vpB = vB + ωB × rB           (ω × r = (-ω r_z, ω r_x))
j   = -((vpA - vpB)·n)·(1 + (eA + eB)·0.5) / (1/mA + 1/mB)   (if the sum is 0: undivided)
vA += turn(-hA, (1/mA)·j·n);  vB -= turn(-hB, (1/mB)·j·n)
ωA += clamp(±6, (1/IA)·j·(rA × n)·0.34);  ωB -= clamp(±6, (1/IB)·j·(rB × n)·0.34)
vA_y = vB_y = (1/mB)·j·1.5                        (both use B's inverse mass)
+0xbc / +0xc4 of both += 16·j/m along the normal  (not ported)
```

There is no test that the bodies approach: the only branches are the mass
sum and the clamps (STRONGLY SUPPORTED, disassembly 0x47a6c0..0x47acc0). The
yaw kick is not quartered, unlike the rail's. Racers have no bounce re-sweep
(`0x475c80` is run only for the player and flag-4 bodies, 0x475540), so a
racer pressed into another moves by the free fraction, 0, while the impulse
keeps acting. This is consistent with the jammed pair in
`data/captures/ai/e0_idle.txt` (LIKELY).

Runtime (ai.md "Runtime check"): racers' 1/m is 1/800 (Car_cfg.ini), their
1/I matches the port's box formula (2161.1 against 2161.6 for racer 0), and
e = 0.05. With the original player replayed (`vr_dump race`, VR_REPLAY),
racer 3's hit on racer 0 at 10.3 → 10.5 s lands on the same frame in the
port. The split differs: original +3.2 / −1.7, port +4.4 / −3.5. It is
not the Caravan: in `e0_drive2.txt` racer 3 runs alongside racer 0's body
(Δx ≈ 23 units, Δz < 10), well clear of the Caravan, and the port's racers
come out the same with and without trailers (session 9, "Trailers").
Without car
contact the port's racers 0 and 3 are at 15.0 and 21.2 at 12 s; with it,
19.4 and 18.9; the original has 20.1 and 18.4.

### Trailers (session 9)

`car_trailer.cpp`. Racer cars 0, 2 and 4 (`0x41d010`) tow a "Caravan", a
"Vouwwagen" and a "Jetski" (strings at `0x4fd6dc..`), and so does the
player's car when it is one of those (`0x43a227`). `0x4204b0` makes the
trailer:
- It looks up the Car_cfg row whose RefName is the name (map `0x516e00`),
  e.g. `10=CARAVAN,TRAILER01,TEST,hoog4,300,22,5000`.
- It creates a separate object (`0x473120`) at the car's 3D pose, with:
  - flags 0x1f (4: RK4; 8: ghost);
  - the car's chunk and +0x64 = 1;
  - +0x68 = `0x420c20` → `0x41ef00`, +0x6c = `0x41c9b0`,
    +0x74 = `0x420a30`.
- `0x473370` gets mass 300 and restitution 0.2 (`0x420709`). The box
  extents come from `0x4196d0` / `0x419710` (metres) times 10, truncated,
  so **1/I uses world units, not metres**: 100× a car's inertia for the
  same size. (With metres the hitch is unstable at any frame rate; with
  units the port matches the original, below.)
- `0x422df0` sets up the trailer's wheels and lights; it applies no forces.

The hitch record `0x41ec80` (`0x519a50 + 0x31·k`) holds:

| offset | value |
|---|---|
| +0 / +4 | trailer and car objects (also car +0x40 = trailer, trailer +0x44 = car, trailer +0x40 = −1) |
| +8 / +0xc | damping 8000, spring 16000 |
| +0x10 | the car's hitch: mesh centre x, min y, min z − 0.1 |
| +0x1c | the trailer's hitch: mesh centre x, max y, max z + 0.1 |
| +0x28 | attached (byte) |
| +0x29 | detach timer |
| +0x2d | alpha (first vertex colour >> 24) |

The snap `0x41f720` puts the trailer on the car: the car's rotation,
position, velocity and yaw rate, then moved back by
L = |car hitch (x, z)| + |trailer hitch (x, z)| (disassembly `0x41f757..0x41f801`):
x += sin(h)·L, z −= cos(h)·L, with h = (int) heading.

The hitch force `0x41faf0` works in the world and returns the force in the
trailer's frame. Matrices are the 3D objects' rows (`0x486e10`: v·M;
`0x486e80`: transpose).

```
Δp = hitch_t·M_t + p_t − (hitch_c·M_c + p_c)                world units
v_point = (v_lat − ω·hz·0.1, v_y, v_fwd + ω·hx·0.1)·M       per body
Δv = v_point_t − v_point_c
F = −8000·Δv·M_tᵀ − 16000·Δp·M_tᵀ;  F_x within ±40000, F_z within ±80000
```

`0x41fa80` applies F to the trailer only, at its hitch (`0x474cf0`:
torque += −F_x·hz + hx·F_z, hitch in world units).

Per frame, `0x41ef00` (in `0x474d50`, before the step):
- It wraps the trailer's and the car's headings to [0, 4096).
- **Detached:** v_lat −= 2·dt·v_lat, v_fwd −= dt·v_fwd, ω −= 5·dt·ω. Up to
  2 s the timer runs; then it snaps back, sets flag 8 and zeroes the timer.
- **Attached:** d = the hitch points' x/z distance, a = trailer − car
  heading in ±2048.
  - d > 25 detaches it: flag 8, ω clamped to ±2, and the frame ends.
  - d > 15 sets flag 8.
  - |a| > 1024 turns it back: ω −= (a − 1024)·dt·k, or += |a + 1024|·dt·k,
    with k = 0.05, or 0.5 while the car reverses. Reversing, the car also
    gets (0, 0, −2000·v_fwd) at its hitch: the one force a racer feels.
  - The player's car only, while |trailer v_fwd| > 1, gets a drag at its
    hitch, m = trailer mass:
    - forward: (0.98·m·sin a′, 0, −1.96·m·cos a′), a′ = (int)(t − c);
    - reversing: (0.49·m·sin a, 0, −F_z of the hitch). The angle's source
      is LIKELY a.
  - `0x41fa10`: alpha > 127, flag 8 set and `0x47e540` clear → flag 8
    off.
- `0x41fa80` is skipped (flag 4); `0x422e20` turns the wheels;
  `0x420070` fades the alpha at 128/s:
  - solid and attached: up to 255;
  - attached ghost: towards 128;
  - detached: down to 0 after the first frame.

`0x47e540` (clear) runs on the candidates of `0x47d390`, rails included. It
tests:
- each box's corners in the other, edges included (`0x47e5d0`);
- the trailer's edges crossing the other box (`0x47e740` with `0x47dfb0`).

The step (`0x475540`): flag 4 gives 2 substeps of dt/2. Each substep:
- sweeps unless flag 8 is set, and bounces (`0x475c80`);
- integrates with `0x4762b0`;
- rebuilds the yaw matrix (`0x482bf0`) and responds (`0x47b1e0`).

`0x4762b0` (with `0x476120`) is not a true RK4:
- It moves first, by rot(h)(v)·10·frac·dt, with no 1e-4 rounding. When
  bouncing it moves by (v_lat, disp_fwd): it stores v_lat over disp[0]
  (`0x476381..0x476392`).
- It turns by round(dt·ω·4096/2π) unless blocked.
- Then 4 evaluations of `0x420a30`. Each puts the trial position, velocity
  and heading into the body, clears fx and fz (not fy or the torque) and
  calls `0x41fa80`. Each derivative starts from the same state, with only
  the force replaced. The torque is read once, after the first evaluation.
  - k = (F/m·h, v·h, τ/I·h, ω·h), with h/2 for k1 and k2 and h for k3
    and k4.
  - The trial position is turned by the trial's previous heading.
- The end: v is turned back by the heading step; v += (k1 + 2k2 + 2k3 +
  k4)/6 (`0x4e0600` = 1/6); ω likewise; the accumulators are cleared.

The ground `0x41c9b0` drops the box's four bottom corners (min y; front
pair at max z) onto the ground. A corner takes the ground when it is below
the corner + 25. Then:
- y = the corners' mean (`0x4e02a4` = 0.25);
- forward = norm((p1 − p3) + (p0 − p2)), right = norm((p3 − p2) +
  (p1 − p0)), up = norm(forward × right).

Runtime (`data/captures/ai/e0_trail.txt` and `.tr`, `vr_dump race` with
`VR_REPLAY`):
- The Caravan clears its ghost at once (flags 31 → 23).
- At rest it settles at heading 46.19 behind its car's 29.19. The port does
  the same, at (−46196.38, 1534.02) to the hundredth.
- v_y sits at −2·Δp_y, the damper's balance on the hitches' height
  difference: −39.8 in the original, −38.6 in vr_dump, which has no ground.
- Over the first 4 s of the race the trailer's v_fwd, v_lat, ω, position
  and integer heading agree to within the two logs' timing.
- Racer 0 then jams on racer 1 at z 1689 for the rest of the run; the port
  does not reproduce the jam (Q36).

The model is **STRONGLY SUPPORTED** for an attached trailer at low speed.
Detaching, ghosting and the player's drag are read from the code only.

## Ground and suspension (session 6)

After its substeps an object either takes its chunk's matrix (`0x477020`)
or runs its callback at body+0x6c. For the player that callback is
**`0x41ba00`**, set at `0x419b49`, a four-wheel suspension. (Ghidra had not
made a function there; `tools/ghidra/DecompAt.java` creates it and
decompiles it.) Per car slot (6 = the player):

```
dt_s = (dt_s·9 + dt)·0.1                       0x519880, a smoothed dt
wheels_on_ground = 4                           0x5197f0 + 4·slot; +1 per wheel touching
R = |lowest y of wheel 0's mesh|
for wheel i (sub-objects at body+0x78; 0,1 front, 2,3 rear; 1,3 on +x, LIKELY):
    p    = car + rotate(heading)(wheel offset); y_prev = 0x519894[slot][i]
    g0   = ground(p);  g1 = ground(p + rotate(heading)(v_lat, v_fwd)·dt_s·10)
    if g1 > y_prev + 25 (race state != 1): g0 = g1 = y_prev - R
    y    = y_prev + dt·vy_i;  vy_i -= 200·dt       (wheel +0x64; 20 m/s²)
    if y - s_i <= g1 + 0.5:                         touching (s_i at 0x519810)
        wheels_on_ground += 1
        vy_i = (g1 - g0)/dt; if > 0: vy_i = min(60, v_fwd·vy_i/65)
        sv_i += dt·(-2·sv_i - 40·s_i); s_i += dt·sv_i     (0x4f3d7c: 2, 40, 6 per wheel)
        s_i outside ±2.5: clamp, sv_i = -sv_i
        y = g1 + s_i
        then load transfer: a_l = F_lat·4/m·dt, a_f = F_fwd·4/m·dt (each ±15),
        s_i += (±a_f ± a_l)·dt: front +a_f, rear -a_f, +x wheels +a_l, -x wheels -a_l
    else:
        vy_i -= 200·dt again; sv_i += dt·(-2·sv_i - 40·s_i); s_i -= dt·sv_i
        s_i outside ±2.5: clamp, sv_i = 0
    wheel +0x54 = clamp(R - s_i, R ± 1.11)          the drawn wheel's height
car y = mean of the four wheel heights
fwd   = normalise((P1 - P3) + (P0 - P2));  right = normalise((P3 - P2) + (P1 - P0))
up    = normalise(fwd × right);  rows +0x30, +0x10, +0x20 of the object's matrix (not re-orthogonalised)
```

So the slope terms of `0x418e80` read the axes the suspension set last
frame. The "wheels on ground > 1" gate in `0x419360` is always open for the
player: the count starts at 4. Runtime, it reads 8 on the road, 6 or 7 over
bumps, and once 4.

The ground lookup (`0x47a3c0` with radius 2): search the chunk found from the
position (`0x47c810`, by the chunks' start lines), then chunk +1, -1, +2,
-2, wrapped (`0x4773a0`). In each chunk, `0x479cb0` takes the **first**
triangle under (x, z) from the land list, then the road list, then the extra
list ("Found road plane", "Found extra plane"). A triangle counts only when
its plane normal has y above 0.4 (`0x4e03ec`). The normal is
`(v1 - v0) × (v2 - v0)` normalised, computed at load by `0x478c00`. The point
test `0x479b90` is a winding count, so either orientation counts. The height
is the plane's: `y = (d - a·x - c·z)/b` (`0x479f10`). With no triangle, it uses
a plane of the chunk's (chunk +0x3c..+0x44, +0xdc), which the port does not
have. The port picks the nearest chunk by its centre instead of using
`0x47c810`.

`0x41c9b0` is the four-corner version for other bodies: the mesh's box
corners dropped onto the ground, no springs.

## Runtime check: contact and ground (session 6)

`tools/research/probe-physics.py` now also logs the car's y, matrix +0x34 and +0x14,
v_y, wheels on ground, the four compressions and body+0x60. The logs are
in `data/captures/collision/`. The port was started from the original's state:
`VR_START=x,z,heading[,v_lat,v_fwd,yaw]`, with `VR_DT=0.1` and `VR_LOG=1`
for vrview.

- Height (`straight.txt`): from the original's grid position the port's y
  matches the original's at the same z within 0.03 units over the first
  160 units of road (-98.07 / -98.09 at z 1089, -98.28 / -98.28, -98.65 /
  -98.62, -98.87 / -98.88, -98.63 / -98.62 at z 1239).
- Pitch: most samples of the original's matrix +0x34 read exactly 0. That
  is the yaw-only matrix `0x482bf0` rebuilds during the substeps. The
  non-zero samples (-0.015 to -0.023 on that stretch) match the port's
  -0.019 to -0.023.
- Suspension: the compressions run front +, rear − under throttle in both,
  equal per axle. They peak at 0.26 in the original and 0.20 in the port
  (different start conditions and frame times).
- Rail impact (`left_wall.txt`, rail 29 of etappe0 at z ≈ 1440, about
  21 m/s, a glancing hit with the front-left corner). The port was replayed
  from the original's frame-96 state. Its v_y after the three successive
  impacts is 6.345, 4.618, 2.781 against the original's 6.296, 4.681,
  2.757. Both turn the car from heading 180 to about 55 over 7 frames, with
  a yaw rate near -0.35 rad/s. Each of the port's impacts lands one frame
  earlier than the original's.
- Car against car: both straight runs hit an AI car (v_fwd 16.5 → -10.0,
  v_y 23.9). Not replayed in the port: the hit car's state was not logged.

So the rail contact and the ground following are **CONFIRMED (runtime)** in
these runs, apart from the one-frame offset.

## Not yet traced

- `0x418e80`'s lateral slope term, checked only through the matrix rows above.
- body+0xbc and +0xc4, which the impulses push (16·j/m along the normal):
  LIKELY pitch and roll rates for a crash wobble; no reader traced.
- `0x41c9b0`'s use for objects other than the trailers.
- The trailers' wheels and lights (`0x422df0`, `0x422e20`), visual only.
- The one-frame offset at impact.
