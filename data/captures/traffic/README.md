# Traffic captures (session 10)

Made with `tools/research/probe-traffic.py` on `.work/game`
(league 0, player car 5, four opponents), with software rendering under
Xvfb at about 5 fps (dt 0.1). VISIBLECHUNKS falls from 30 to 25 in the
first seconds (0x439050, ai.md), so the window is the player's chunk ± 24.

| File | Set-up | Plan | What it shows |
|---|---|---|---|
| `e0_idle.txt` | etappe0 | `:90` | the spawn (the port's chunks and waypoints); side 0 is never placed (far edge in the blocked 1–50); state 2 at chunk 498, coasting into a pile-up at 506–507; the light stays 0 |
| `e0_drive.txt` | etappe0 | `:4,Up:70,:60` | the player stuck on the bend at chunk 19; not used |
| `e0_start70.txt` | etappe0, `startchunk=70` | `:120` | a side-0 car drives down from chunk 94 and stops dead at chunk 52 |
| `e0_horn.txt` | etappe0, `startchunk=70` | `:5,follow:60,:25` | the horn: cars 5, 3, 7 give way (states 7/8) with the player 3–4 waypoints behind; 7 moves right, 8 left; 3 and 7 stay in 7/8 after the horn stops. Extra columns: `pw` (P), `back` (T) |
| `e1_idle.txt` | etappe1 | `:120` | 12 cars (`[Traffic Track 1]`); four are freed by the type-10 path-0 rule as VISIBLECHUNKS shrinks; the freed cars keep their waypoints, so no more are placed |

`game.ini` was edited in `.work/game` for a run and restored afterwards.
Each `.png` is the screen at the end of the run.
