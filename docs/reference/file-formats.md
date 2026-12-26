# File formats (initial findings, session 1)

All game data lives in `data/`, the menu's in `data/MenuData/`. A2 Racer II's
`docs/reference/file-formats.md` documents the ancestor formats in full;
this file records what has been checked against Vakantie Racer's files.

## Archives: IND + IMG pairs

### Named IND → resource IMG (CONFIRMED, same as A2)

```c
u16 count;
struct { char name[20]; u32 offset; } entries[count];   // 24 bytes each
```

- `rcs.ind`: 54,098 = 2 + 2,254 × 24. Offsets strictly increasing; the last
  (`vssver.scc`, 108,720,707) is inside `rcs.IMG` (108,721,603 B). Entry size is
  implicit (next offset − this offset).
- Entry 0 is `_backup_.pcx` at offset 0; then `e00_pal.pcx`, `e00_w_hi.pcx`, ...
- By extension: 1,371 `.d3d`, 531 `.wav`, 173 `.pcx`, 143 `.tga`, 31 `.fnt`,
  2 without extension, 1 `.3ds`, 1 `.xxx`, 1 `.scc`.
- Unverified: whether the name field again holds leftover bytes after the NUL
  (it did in A2).

### Binary IND → sprite IMG (CONFIRMED, same as A2)

- `Rc.ind` 746 = 2 + 186 × 4: u16 count, then u32 offsets into `Rc.img`
  (1,259,939 B). First offsets: 2, 15010, 30393, 48276, 63409. A2's `RC.IND`
  had 453 entries; the first offset was 2 there too.
- Sprite entry headers not yet checked against A2's layout.

### rcs.CHK (new)

18,038 B = 6 + 2,254 × 8. Header: u16 2, u16 2254, u16 0. The 8-byte records
are not decoded; the first ones read `9dfb8004 85bf0100`, `ca2c8204 85bf0100`,
... The second dword repeats (0x0001BF85) across the first records.

## .d3d — 3D models (session 3, CONFIRMED)

Two versions, told apart by the first dword. The loader in dx3d `Mesh.cpp`
tests it at **0x48bbbc**: `-1` → the 49-byte vertex read at 0x48bd67 (12
dwords kept), otherwise A2's 33-byte read at 0x48bbe8 (8 dwords kept); a value
it does not expect is reported at Mesh.cpp line 834 (0x342).

```c
// v1, A2 Racer II's format (A2 file-formats.md)
u32 nv, nt;
struct { float x, y, z, nx, ny, nz, u, v; u8 pad; }          vtx[nv];  // 33 B
struct { u16 a, b, c; u8 pad[3]; }                           tri[nt];  //  9 B
// v2, new
u32 marker = 0xffffffff; u32 nv, nt;
struct { float x, y, z, nx, ny, nz, u, v, r, g, b, a; u8 pad; } vtx[nv];  // 49 B
struct { u16 a, b, c; u8 pad[3]; }                              tri[nt];  //  9 B
```

- `tools/research/rcs.py d3d`: all 1,369 non-empty `.d3d` entries parse byte-exactly
  with no index out of range: 1,296 v2 and 73 v1; 65,874 vertices and 64,033
  triangles. `e00_arc.d3d` and `e02_arc.d3d` are zero-length entries.
- The colour floats are multiples of 1/255; (1, 1, 1, 1) is the most common,
  then tints such as (254, 255, 213, 255)/255. LIKELY baked vertex lighting.
- 72 of the 73 v1 models are byte-identical to A2 Racer II's (helicopter,
  train, people `c_mens*`, the 3D letters `ltr_*`, …); the other is `sky.d3d`.

## Shared with A2 Racer II verbatim (session 3, CONFIRMED)

167 of rcs.IMG's 2,253 named entries are byte-identical to entries of A2's
`RCS.IMG`: 72 `.d3d`, 41 `.wav` (the `aan*`/`achter*` voice clips, `flits`,
`carmid`), **all 31 `.fnt` fonts**, 15 `.pcx` and 8 `.tga` (`c_people`,
`c_sfx`, `c_shadow`, radar). A2's decoders for these apply unchanged.

## Per-stage files: etappe0..5

| ext | etappe0 | etappe1 | etappe2 | etappe3 | etappe4 | etappe5 |
|---|---|---|---|---|---|---|
| .rmp | 1,969,572 | 1,541,092 | 2,565,516 | 1,178,444 | 704,604 | 1,588,596 |
| .pmp | 32,972 | 32,956 | 48,656 | 21,012 | 16,964 | 35,224 |
| .cmp | 40,636 | 33,076 | 65,596 | 23,476 | 16,852 | 35,932 |
| .dmp | 88,888 | 75,604 | 138,172 | 40,972 | 33,196 | 87,700 |
| .omp | 87,724 | 122,268 | 82,148 | 64,740 | 61,136 | 65,352 |
| .pth | 296 | 1,128 | 352 | 736 | 640 | 8 |
| .ini | 30,589 | 34,748 | 26,078 | 26,736 | 49,614 | 49,685 |
| .ibi | = .ini | = .ini | = .ini | = .ini | — | = .ini |
| .hbp | — | — | — | — | 8 | 8 |

First bytes of etappe1, against A2's etappe1:

| ext | Vakantie Racer | A2 Racer II |
|---|---|---|
| .rmp | `ffffffff 00003089 00000253 0000000c` floats… | `00004fe3 00000332 00000009` floats… |
| .pmp | `00000253` floats (-14796, 0, 7272) `9 0 2 0` | `00000332` floats `0x13 0x29 4 0` |
| .cmp | `00000562` floats… | `00000cf3` floats… |
| .dmp | `00000834 1 0` floats… | `000014e3 0 0` floats… |
| .omp | `00000704 0 0x19` floats… | `00000170 0x1d 0` floats… |
| .pth | `ffffffff 0x10 0xc8 0xdd 0xa 0 0 2` | `ffffffff 7 0xa5 0xc8 7 1 0x1b58 5` |

Session 3 decoded all of them; see "Track layouts (session 3)" below.

### Track layouts (session 3, CONFIRMED)

`tools/research/trackparse.py` parses all six stages **byte-exactly** with these
layouts, and A2's cross-checks hold on every stage: the `.pmp` rail indices
partition `.cmp` exactly, the `.pmp` waypoint indices partition `.dmp`
exactly, and `.rmp` and `.pmp` agree on the chunk count.

| file | layout | change from A2 |
|---|---|---|
| `.rmp` | `u32 0xffffffff; u32 plane_hint; u32 chunk_count;` then per chunk four lists (road, land, l2, l3), each `u32 n; plane[n]` | new leading `0xffffffff`; **plane is 120 bytes**: `{float x, y, z, u, v; u32 colour;} v[4]; u32 tri[2][3];` (A2: 20-byte vertices, 104-byte plane) |
| `.pmp` | `u32 chunk_count;` per chunk `float x, y, z; u32 trigger0, trigger1; u32 n; u32 rail[n]; u32 n; u32 wp_left[n]; u32 n; u32 wp_right[n];` | none |
| `.cmp` | `u32 n; {float x, y, z, dx, dy, dz;}[n]` (24 B) | none |
| `.dmp` | `u32 n; {u32 type, f1; float x, y, z; i32 link[4];}[n]` (36 B) | none |
| `.omp` | `u32 n; {i32 chunk, type; float x, y, z, rot_x, rot_y, rot_z; char anim[36];}[n]` (68 B) | none |

| stage | chunks | planes road/land/l2/l3 = total (hint) | rails | waypoints | objects |
|---|---|---|---|---|---|
| etappe0 | 510 | 3182/8648/1596/2919 = 16345 (14982) | 1693 | 2469 | 1290 |
| etappe1 | 595 | 6406/3226/1185/1946 = 12763 (12425) | 1378 | 2100 | 1796 |
| etappe2 | 699 | 6180/9176/1529/4401 = 21286 (19142) | 2733 | 3838 | 1208 |
| etappe3 | 392 | 1958/5882/1109/819 = 9768 (9381) | 978 | 1138 | 952 |
| etappe4 | 327 | 3143/1192/708/785 = 5828 (5749) | 702 | 922 | 899 |
| etappe5 | 609 | 4247/5077/1537/2296 = 13157 (12909) | 1497 | 2436 | 961 |

- Drawing each stage's road list from above
  (`data/captures/rmp_road_planes_topdown_s3.jpg`) gives clean routes that match
  `static.ini`: the one-lap highway stages 0 and 2 are point to point, and
  stages 1, 3, 4 and 5 (2–3 laps) are closed circuits. Stage 1 (Parijs) has a
  long straight ending in a large round junction (LIKELY the Champs-Élysées
  and the Arc de Triomphe), and stage 5 a winding mountain section.
- The per-chunk maxima (road 16, land 24, l2 12, l3 12) are exactly A2's
  `rd_chunk.cpp` limits. `plane_hint` is below the true total on every stage,
  a stale authoring figure as in A2.
- The vertex `colour` is `0x00RRGGBB` (e.g. `0x00c67b71`); LIKELY baked
  vertex lighting or tint, not yet checked in the loader. `u`, `v` are
  multiples of 1/255 (0.4824 = 123/255).
- `etappe1.omp` holds two records past its declared 1,796 (the last repeats
  record 1795); the declared count is what the game uses (LIKELY; A2 had the
  opposite, a count one too high).
- `.pmp` trigger values: only 0, 9, 13, 14, 15 and 44 occur. The numbering is
  A2's (see "Chunk triggers" below); what changed is that the tracks use only
  the race markers. A2's speed (4/5/6/8), lane (18–21, 40–43) and sign (22–39)
  triggers do not appear.

### Chunk triggers (session 4)

Each chunk has two trigger slots, `trigger0` and `trigger1` from `.pmp`, held
at +0xEC and +0xF0 of the runtime chunk record (base pointer `[0x565ae8]`).
The record stride is 609 dwords = 2,436 B (`eax*19*32 + eax`, e.g. 0x4406f3);
A2's was 388 B.

- CONFIRMED: `init_all_triggers` (0x4411f0) registers a 58-entry table at
  0x4feab0 through the setter 0x476c80 (into 0x564d78, 256 slots). The
  dispatcher 0x477260 takes an object index and, when the object's chunk
  changed, calls the handler for both slots of one chunk, skipping null
  entries: the higher-numbered of the previous and current chunk (the one
  entered going forwards, the one left going backwards; chunk 0 across the
  wrap). (Corrected session 7: this said it walks every chunk crossed. See
  race.md "Trigger dispatch"; CONFIRMED at runtime.)

  | value | handler | what it does (from its code) | A2's table |
  |---|---|---|---|
  | 1 | 0x441250 | speed camera: compares a speed with the limit in 0x4feaa8, refers to the string `FLITS` | speed camera |
  | 2 | 0x441540 | refers to `REPAIR`; acts only when the object's type field is 2 | service station |
  | 3 | 0x441240 | `ret` | shared with 48 |
  | 4, 5, 6, 8 | 0x4412b0.. | set the limit 0x4feaa8 to 50, 70, 100, 120 | same |
  | 7 | 0x4412f0 | sets 0x519cdc or calls 0x429c80 | sets a flag |
  | 9 | 0x4417e0 | sets 0x54d048 = 1 when the object is `[0x54cff0]` | ZERO_CHUNK_MARKER |
  | 13 | 0x441470 | one-shot: while 0x4feed4 is set, calls 0x434c10(0), 0x434c10(11), 0x43c640, 0x41d5a0, then clears it | start line |
  | 14 | 0x4405f0 | logs "car is finished" / "car is trying to finish illegal" | FINISH_POSITION |
  | 15 | 0x4406c0 | sets 0x54e2e4 = 1 | FINISH_VALID |
  | 16 | 0x440790 | for object `[0x54cff0]`: sets fog values (0x54e2f0.., 0xff, 3.5, 2000) | (unnamed) |
  | 17 | 0x4407e0 | sets the fog render state | (unnamed) |
  | 45 | 0x4416d0 | checkpoint path (tests 0x54cc56) | checkpoint |
  | 48–57 | 0x441320.. | `ai_radio` 0x410d80(this=0x516ae0, value): sets the cop-radio location | 48 = 3 only |
  | all others, incl. 22–39 and 44 | null | nothing | 22–39 are A2's sign handlers |

- CONFIRMED: the lane/speed lookup 0x409780 ("Checking trigger %d.") keeps A2's
  switch: values 4..43 through the case table 0x409aec, with 4/5/6/8 speed,
  18–21 lane, 40–43 the second lane path; anything above 43 is ignored.
- CONFIRMED: two finders scan the chunk list for a value in either slot:
  0x4414a0 for 13, which calls 0x4773a0 with the chunk before it (A2's
  start-position rule), and 0x4406d0 for 14 ("(trigger_find_start_position)
  unable to find finish trigger in map").
- CONFIRMED (data): placements fit the stage types.

  | stage | laps | 9 | 13 | 14 | 15 | 44 |
  |---|---|---|---|---|---|---|
  | 0 Maastricht–Parijs | 1 | — | 10 | 470 | 11 | 498 |
  | 1 Parijs | 2 | 0 | 10 | 10 (slot 1) | 11 | — |
  | 2 Parijs–Lyon | 1 | — | 37 | 604 | 44 | — |
  | 3 Lyon–Marseille | 3 | 0 | 40 | 40 (slot 1) | 43 | — |
  | 4 Marseille | 3 | 0 | 11 | 11 (slot 1) | 12 | — |
  | 5 Cote d'Azur | 3 | 0 | 545 | 545 (slot 1) | 546 | — |

  The circuits have 9 at chunk 0 and 13 and 14 on one chunk; the two
  point-to-point stages have 14 far down the road.
- STRONGLY SUPPORTED: the single 44 (etappe0 chunk 498, past the finish) does
  nothing: its table entry is null and the lane/speed switch stops at 43. No
  other reader of the slots compares against 44 (searched every function that
  reads +0xEC/+0xF0 with the chunk base 0x565ae8).

### etappeN.ini — object table (text)

```
[objects] ;meshfilename,pcxfilename,name,type,id,sound,objectlist-order,lighting on/off
count=172
0=img\objects\etappes\etappe0\meshes\0_gren1b.d3d, img\objects\etappes\etappe0\textures\e00_gre2.tga, gren1b, 16, 0_gren1b_ANIM, 0, 29, 1, -1
```

Paths are the authoring tree (`img\objects\...`); the archive holds bare names
(`0_gren1b.d3d`). Nine fields; the comment names eight.

### .hbp

Both files: `ff ff ff ff 00 00 00 00`, identical to `etappe5.pth`.

## Car and physics data (session 4)

Both tables are read whole by `init_player_car` (0x43a430, `plr_car.cpp`),
with the league from game.ini `[LEAGUE] league` in the file name, and written
back whole by the developer tweak menus in `car_twk.cpp`. Field names below
come from the tweak menus: each name is tied to a field by the address its
editor reads or writes (CONFIRMED for the tie; the names are the developers'
labels, not verified behaviour).

### carsN.dat: 20 records of 31 floats (CONFIRMED)

- `fread(0x516e28, 124, 20)` at 0x43a4b1; saved by 0x422b00 with the same
  `fwrite`. 2,480 B = 20 × 124. A2's `CARS.DAT` (read by its own
  `init_player_car`) is 10 records of the same 31-float block A followed by
  10 × 24-byte block B (suspension pairs); here there are 20 records and no
  block B.
- Racer tweak menu (0x422140–0x422a00, "Racer Tweak Menu"):

  | field | menu label | A2 meaning (LIKELY here) | car 0, league 0 |
  |---|---|---|---|
  | 0..5 | — | stock per-gear acceleration | 0 |
  | 6..11 | Acceleration gear 1..6 | upgraded per-gear acceleration | 0.02 0.03 0.03 0.04 0.05 0.07 |
  | 12..17 | — | stock per-gear speed ceiling | 0 |
  | 18..23 | Max speed gear 1..6 | upgraded per-gear ceiling, m/s | 1.97 … 24.64 |
  | 24 | Gear up moment | upshift point | 0.8 |
  | 25 | Gear down moment | downshift point | 0.2 |
  | 26 | — | unused in A2 | 0 |
  | 27 | Brake power | braking force (negative) | -0.5 |
  | 28 | Friction | engine deceleration | 0 |
  | 29 | — | roll rate | 0 |
  | 30 | Steer speed | steering speed | 5 |

- The menu also has "Increase/Decrease speed 5%" (scales 18..23, 0x4229a0/0x4229d0).
- Populated records: 0–4 and 6; 5 and 7–19 are zero. Only the sets the menu
  edits (6..11, 18..23) are filled.
- Readers outside the menu: AI code (call graph from `ai_carc`, `ai_cops`,
  `ai_racer`, 0x401xxx–0x410xxx) into 0x417e70 and 0x418150, and functions at
  0x416f00–0x418350 with no direct caller (reached through pointers). STRONGLY
  SUPPORTED: carsN.dat is the AI racers' table.

### PhysN.dat: 20 records of 60 floats (CONFIRMED)

- `fread(0x5177e0, 240, 20)` at 0x43a56e; saved by 0x421f70. 4,800 B = 20 × 240.
- Three upgrade tiers, chosen in the "Tweak settings menu" (0x421ad0): motor
  `[0x54d0a0]`, gearbox `[0x54d0b0]`, tyres `[0x54d0a4]`, each cycling 0..2.
  In a race they are set from game.ini `[PLAYER] motor`, `versnellingsbak` and
  `banden` (0x4367c0, session 4). Record = car `[0x54cff4]`.

  | field | menu label (0x420fa0–0x4219b0) | car 0, league 0 |
  |---|---|---|
  | 0 | Car weight | 800 |
  | 1 / 2 | Weight share front / rear | 0.5 / 0.5 |
  | 3 | Wheel radius | 0.27 |
  | 4 / 5 | Distance CG→front / rear wheels | 1.25 / 1.25 |
  | 6 | Surface exposed to air friction | 1.8 |
  | 7 | Maximum steering angle | 0.3 |
  | 8 | Maximum brake force | 10000 |
  | 9 + motor | Engine parameter A: max power | -2.2e-05 ×3 |
  | 12 + motor | Engine parameter B: peak position | 0.17 0.175 0.18 |
  | 15 + motor | Engine parameter C: default force | 0 ×3 |
  | 18 + 6·gearbox + g | Gear g+1 ratio (default / upgraded gearbox) | 8.1 2.5 2.4 2.5 2.9 3.6 / 8.2 … / 8.3 … |
  | 36 + motor | Maximum RPM | 5800 ×3 |
  | 39 / 42 / 45 + tyres | Rear tyre Magic Formula II A (steepness) / B (fall off) / C (fall off moment) | 40 50 70 / 4 / 8 |
  | 48 / 51 / 54 + tyres | Front tyre Magic Formula II A / B / C | 20 30 50 / 8 / 4 |
  | 57 + tyres | Friction factor of tyres (both tyre menus edit this one field) | 0.035 0.035 0.045 |

- Front versus rear: the edit loop that redraws "Front tire menu" (0x4217b0)
  writes fields 48–56; the one that redraws "Rear tire menu" (0x421820) writes
  39–47.
- Populated records: 0–7; 8–19 are zero. Records 6 and 7 are identical, with
  flat tiers and a different gear set (6.8 5.7 4.3 3.6 3.1 2.2), brake force
  20000 and steer angle 0.5.
- The menu lists "Suspension characteristics", but no field is tied to it.
- This is not A2's hard-coded 0x484B18 vehicle table (different fields).
- STRONGLY SUPPORTED: it drives the player car under the default steering
  model. `game.ini [OPTIONS] stuur_model` ("New (A2 Racer II)=0") is stored at
  0x54cc06 and tested once, at 0x43adbd in 0x43aaa0 (`plr_car.cpp`). When it
  is 0, 0x417b50 runs; that function calls 0x419360, the root of every
  PhysN.dat reader (0x418980–0x41923d), and also handles the PHYS save key
  (0x421f70). Not yet seen at runtime.

## Script: Bonus.dso (session 4, CONFIRMED)

A Davi-Script compiled unit. `tools/research/dso.py` reads all 8,091 bytes with no
remainder and disassembles it. The grammar comes from spel.dat's runtime:
loader 0x4a4300, list reader 0x4a5030, symbol reader 0x4a17c0, instruction
factory 0x4adf90; the runtime also carries its own debug printer (opcode and
operator names at 0x50eb3c–0x50ec4c).

```c
u32 version;          // 11; the loader rejects others (cmp 0xb at 0x4a4379)
u32 compile_time;     // time_t: 0x38D21077 = 2000-03-17 11:01:11 UTC
list classes, globals, global_funcs;   // each: u32 count; symbol[count]

symbol: u8 tag; u16 len; char name[len]; type; body by tag
type:   u8 base;     // 0 double, 1 int, 2 string, 3 object, 4 void
        path;        // object types: the class
path:   u8 n;        // 0xff = none
        { u8 tag; u16 index; } [n]   // innermost scope first
value:  u8 base; then f64 / i32 / (u16 len, chars) / i32 / nothing
```

| tag | symbol | body after the type |
|---|---|---|
| 0x32 | class member | — |
| 0x33 | constant | value |
| 0x34 | parameter | — |
| 0x35 | variable (global or local) | — |
| 0x37 | script function | u32 n, params; u32 n, locals; u16 n, instructions |
| 0x38 | native method | u32 n, params |
| 0x39 | script method | as 0x37 |
| 0x3a | native function | u32 n, params |
| 0x3b | class | u32 n, members; u32 n, methods |

0x36 is accepted by the symbol reader but does not occur. A path names a
symbol by its place, e.g. `34 0000 / 39 0001 / 3b 0003` = parameter 0 of
method 1 of class 3; a one-element path at top level is a global.

Instructions (a stack machine; each starts with its opcode byte):

| op | name | operands |
|---|---|---|
| 0 | JP / RET | u8, u8, u8, i32 target (every one in Bonus.dso is `0 0 4 -2`, the return) |
| 1 | CALL | path |
| 2 | PUSHCONST | value |
| 3 | POP | u8 |
| 4 | PUSHVAR | path |
| 5 | ASSIGN | u8 mode, value (void: take it from the stack), path; applies to the object on the stack |
| 6 | BINOP | u8 operator, u8 type |
| 7 | UNOP | u8 operator, u8 type |

Operators (printer switch 0x4afdba): 1 `+`, 2 `*`, 3 `-`, 4 `/`, 5 `>=`,
6 `<=`, 7 `>`, 8 `<`, 9 `==`, 10 `<>`, 11 OR, 12 AND, 15 MOD, 16 DIV,
17 `^`. ASSIGN's mode uses the same codes: 1 is `+=`, 3 is `-=`, and 14
(unnamed in the printer) is a plain store (LIKELY, from how the values pair
with the on-screen texts below).

### What Bonus.dso contains

- Classes: `D3DVECTOR` (x, y, z; method `Set`), `D3DCOLOR` (r, g, b, a),
  `CPlayer` (damage, turbo, money; native methods `ChangeFOV(fov, sec)`,
  `MakeInvulnerable(sec)`, `FreezeRacers(sec)`, `FastForward(sec, force)`),
  `CBonus` (active, respawntime, fadeouttime, effectduration, shademode,
  color, scale, angle, anglespeed; 51 methods).
- Globals: `g_Player` (CPlayer), `SHADEMODE_NONE/LIGHT/STANDARD` = 0/1/2.
- Native functions: `GetPlayer`, `GetSin(frequenty, amplitude)`,
  `PlaySample(name)`, `PrintText(index)`, `PerSecToPerFrame(persec)`.
  Script functions: `DoDefault_OnFadeout(bonus)`, `@init` (empty).
- CBonus methods: `setcolor` plus five handlers per pickup,
  `OnInit_/OnPickup_/OnFadeout_/OnTurnoff_/OnFramecall_<anim>`, for ten
  animations `pw_<x>_ANIM`.

| pickup | etappe ini name | respawn s | effect s | OnPickup | sample | text (language.ini, Dutch) |
|---|---|---|---|---|---|---|
| reps | Bonus-Repair-Normal | 15 | 4 | damage -= 10 | PW_REPS | 62 "+10% REPARATIE" |
| repb | Bonus-Repair-Super | 15 | 4 | damage -= 30 | PW_REPB | 63 "+30% REPARATIE" |
| turbs | Bonus-Turbo-Normal | 15 | 4 | turbo += 10 | PW_TURBS | 64 "+10% TURBO" |
| turbb | Bonus-Turbo-Super | 15 | 4 | turbo += 50 | PW_TURBB | 65 "+50% TURBO" |
| fastf | Bonus-FF | 5 | 4 | ChangeFOV(0.6, 1); FastForward(4, 4000) | PW_FAST | 57 "FAST FORWARD" |
| stop | Bonus-Stop | 15 | 6 | FreezeRacers(6) | PW_FREEZ | 56 "FREEZE" |
| godm | Bonus-God | 5 | 20 | MakeInvulnerable(20) | PW_INV | 58 "20 SEC ONKWETSBAAR" |
| 1pts | Bonus-1Sunny | -1 | 4 | money += 1 | PW_1PT | 59 "+1 SUNNY" |
| 5pts | Bunus-5Sunny | -1 | 4 | money += 5 | PW_5PTS | 60 "+5 SUNNIES" |
| 10pts | Bunus-10Sunny | -1 | 4 | money += 10 | PW_10PTS | 61 "+10 SUNNIES!" |

- Every OnInit sets fadeouttime = 3, shademode = 1 and
  `anglespeed.y = PerSecToPerFrame(600)` (a spin). Every OnFramecall sets
  scale.x/y/z = 1 + GetSin(0.5, 0.3) (a pulse). Every OnFadeout calls
  `DoDefault_OnFadeout`, which zeroes `color.r` and sets scale.x/y/z to 0.6 × scale.x.
  Only fastf has an OnTurnoff: `ChangeFOV(0.45, 0.5)`.
- Respawn -1 on the sunnies LIKELY means "never respawn"; not traced.
- The sample names are `sound.ini` entries 128–137 (`pw_*.wav`).

### Where the pickups are

Ordinary `.omp` static objects: every record whose animation name is
`pw_*_ANIM` has `.omp` type 25, and `etappeN.ini` lists the matching mesh
(`img\objects\etappes\general\meshes\pw_*.d3d`). 679 in all:

| stage | total | 1pts | 5pts | 10pts | reps | repb | turbs | turbb | fastf | stop | godm |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | 93 | 37 | 11 | 2 | 15 | 1 | 19 | 1 | 5 | 1 | 1 |
| 1 | 140 | 59 | 15 | 5 | 21 | 1 | 25 | 3 | 8 | 3 | — |
| 2 | 124 | 51 | 20 | 5 | 14 | 2 | 19 | 3 | 6 | 4 | — |
| 3 | 108 | 30 | 16 | 12 | 15 | 1 | 27 | 1 | 2 | 2 | 2 |
| 4 | 75 | 31 | 11 | 4 | 9 | 1 | 12 | 1 | 3 | 1 | 2 |
| 5 | 139 | 43 | 10 | 10 | 28 | 4 | 30 | 5 | 7 | 2 | — |

## INI files

Text, Windows private-profile format, Dutch comments. Sections of note:

- `raser.ini`: HELPDESK (`DEBUGON`, `TWEAK_MODE`), MOVIES, PROGRAM (`RESOLUTION`:
  0 = 320x200x8 … 9 = 1600x1200x16), MOUSE, IMG, PALET (per-stage palettes
  ETAPPE0..11), SOUND, MUSIC, MAPS (tracks 0..9, documented in the file: highway (0) or city (1),
  map file name, four textures, low/high-res sky, menu name, music index,
  timer "should be kept 10000", ambient light RGB; the shipped names are
  placeholders "TRACK 0".."TRACK 9"), progress, wait_lo, wait_hi, 3D Anims.
- `game.ini`: INPUT, OPTIONS, GFX OPTIONS, ETAPPE, LEAGUE, PLAYER, RACERS,
  BEST TIMES, CAMS, Portraits.
- `overlay.ini`: the HUD (composites, elements, strings, fonts, per-player
  entries, icons for Sunnies, repair, turbo, speed digits).
- `opponent.ini`: `[Racer r Level l]`, six lines (one per stage) of behaviour
  (`IRRITATING`), skill (`NOVICE`/`NORMAL`/`SKILLED`), `TARGETPOS` and nine
  numbers.
- `Car_cfg.ini`: wheel and light positions, connected objects (trailers or
  parts, LIKELY), car names, leagues 0..2, traffic.
- `traffic.ini`: `[Traffic Track 0..5]`.

## Menu data (MenuData/)

- `.bmp`: Windows bitmaps, full screens 800×600×24 (1,440,054 B), portraits,
  popups (`POP_*`), track thumbnails (`track0..5_0..3`, `Track0..5`), results
  (`RES_*`), quick race (`QR_*`), upgrade prices (`PRY_*`), options (`OPT_*`).
- `.avi`: 320×240, 15 fps, Cinepak.
- `.wav`: voice lines per character (`rac*`, `pigrac*`, `piinrac*`, `prf*`,
  `printr*`, `sja*`, `jac_hlp*`), menu music `menumsc.wav`.
- `menu.ini`, `MenuCaps.ini`, `static.ini`, `debug.ini`: text.

## Media

- `intro1.mpg`: MPEG-1 system stream, 51,097,788 B.
