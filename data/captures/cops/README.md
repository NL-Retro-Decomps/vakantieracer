# Police captures (session 11)

Made with `tools/research/probe-cops.py` on `.work/game` (league
0, player car 5) under Xvfb, etappe0 with game.ini `[OPTIONS]
startchunk=310` (grid on 306), restored afterwards. Columns in the probe's
docstring.

| File | Set-up | Plan | What it shows |
|---|---|---|---|
| `e0_racers.txt` | four opponents | `:3,Up:60,:40` | the three cops on chunks 320/321 chase racers (records 6–8); the tactic-pick bug (record 7: MEGAPHONE 2, BESIDE 1) |
| `e0_arrest.txt` | `Opponents=0` | `:3,Up:22,Down:8,:50` | the cop on 320 chases the player; 24 → 10, 24 → 18; the catch at chunk 351, game state 8 for 4 s, `g_times_caught` 1; the cop 6 → 25 |

Each `.png` is the screen at the end of the run.
