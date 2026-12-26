# Race captures (session 7)

Samples of spel.dat's race globals under Wine, taken with
`tools/research/probe-race.py` (columns are listed in its docstring). The game ran
from `.work/game`; edits to that copy are noted per file and were undone
afterwards.

| file | set-up | shows |
|---|---|---|
| `e0_start.txt`, `.png` | etappe0, shipped game.ini (4 opponents); nothing for 30 s, then Up | grid chunk 5 (= 9 − 4), position 4; entering chunk 10 clears the start-line flag and resets timers 0, 3 and 11 to one tick; entering 11 sets finish-valid |
| `e0_lights.txt`, `.png` | etappe0, 10 ms samples from process start | the start-light animation stepping frame by frame (frame index, ms counter, dt) |
| `e0_blocked.txt`, `e0_blocked.png` | etappe0, trigger 14 moved from chunk 470 to 12 in `etappe0.pmp`, 4 opponents | the run that did not finish: the opponents' cars ahead blocked the player (screenshot) |
| `e0_finish12_noopp.txt` | as above with game.ini `[Options] Opponents=0` | grid chunk 9, position 0; finish on entering chunk 12, state 3, state 4 after Return; game.ini diff in docs/reference/race.md |
| `e1_laps.txt`, `.png` | etappe1 (city, Nrlaps 2), trigger 14 moved from chunk 10 to 12, opponents off; Up, Down (reverse), Up | lap 1 on the first entry into 12; reversing out of 12 fires its 14 as an illegal finish (valid 1 → 0), out of 11 its 15 (valid → 1); lap 2 and the finish on the next forward entry |
