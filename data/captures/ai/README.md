# AI racer captures (session 8)

Made with `tools/research/probe-ai.py` on `.work/game` (etappe0,
league 0, player car 5, four opponents, Nrlaps 2 in game.ini but a highway
stage, so 1 lap). Software rendering under Xvfb, about 5 fps (dt 0.1).

| File | Plan | What it shows |
|---|---|---|
| `e0_idle.txt` | `:60` | the player stays on the grid; racers 0 and 1 jam against each other at z ≈ 1681 |
| `e0_drive.txt` | `:4,Up:40` | the player drives off; the racers' speeds against the port; racer 1 pushes racer 0 |
| `e0_drive2.txt` | `:4,Up:70` | adds the player's speed and position (`pv px pz`); used as `VR_REPLAY` for `vr_dump race` |

Each `.png` is the screen at the end of the run.

To replay `e0_drive2.txt` in the port, take racer 0's rows from the race
start (the first state 0 after state 1), and write `t chunk pv px pz`.
Then run `VR_FRAME_MS=100 VR_LOG_AI=1 VR_REPLAY=<file> vr_dump race <data> 0 2000`.
