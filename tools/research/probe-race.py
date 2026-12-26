"""Run spel.dat under Wine as this script's child, hold keys, and sample the
race state from /proc/<pid>/mem (docs/reference/race.md).

    probe-race.py <out.txt> <plan>
    plan: comma-separated "keys:seconds", keys joined by '+', e.g.
          ":12,Up:20" (nothing for 12 s, then Up for 20 s; xdotool key names)

Same set-up as probe-physics.py: spel.dat runs from .work/game on the
640x480 Xvfb :97.  One row per 50 ms sample, written only when a field other
than the clocks changes, plus one per second.  Columns:

  t        wall seconds since the first sample
  frames   0x563dd0, the object-step frame counter
  simt     0x563dd4, the engine clock (sum of the clamped dt)
  state    [0x54cb92]
  lights   [0x4fe388] (-1 no start light, 1 counting, 0 done)
  drive    [0x54d034] (0 while the car is held)
  chunk    player object +0x30 / +0x34 (current / previous)
  armed    [0x4feed4] start line not yet crossed
  valid    [0x54e2e4] finish valid
  laps     [0x54cbea] / [0x54cbee]
  t0 t3 t11  gm_clock start fields (0x54b76c + 20*i), -1 until reset
  pos      [0x54d03c]
  fin      [0x54d030]
  msg      [0x4f8538]
  lf lc    the first start-light animation's frame and ms counter (anim list
           0x563538: count +0x408, entry i at +0x10*i: +0xc counter, +0x14
           frame; 0x4511c0, 0x451060)
  dt       the game's frame time, 0x565a88 + 0xc
"""
import os, struct, subprocess, sys, time
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
W = ROOT + '/.work'
env = dict(os.environ, WINEPREFIX=W + '/wp', WINEDEBUG='-all', DISPLAY=':97', NOCD='D')
out, plan = sys.argv[1], sys.argv[2]
proc = subprocess.Popen(['wine', './spel.dat'], cwd=W + '/game', env=env,
                        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def find_pid():
    for p in os.listdir('/proc'):
        if not p.isdigit():
            continue
        try:
            cl = open(f'/proc/{p}/cmdline', 'rb').read()
        except OSError:
            continue
        if b'spel.dat' in cl and int(p) != os.getpid():
            try:
                open(f'/proc/{p}/mem', 'rb').close()
                return int(p)
            except OSError:
                pass
    return None


def rd(f, va, fmt):
    f.seek(va)
    return struct.unpack('<' + fmt, f.read(struct.calcsize(fmt)))


def xdo(*a):
    subprocess.run(['xdotool'] + list(a), env=env)


pid = None
for _ in range(60):          # wait for the process, then for the race to load
    time.sleep(0.5)
    pid = find_pid()
    if pid:
        break
print('pid', pid, file=sys.stderr)
f = open(f'/proc/{pid}/mem', 'rb')
# sample from the start; the window gets a click for focus at 20 s, as in
# probe-physics.py (the plan's clock starts after it)
log = open(out, 'w')
log.write('t frames simt state lights drive chunk prev armed valid laps nrlaps '
          't0 t3 t11 now pos fin msg lf lc dt\n')
t0 = time.time()
last, last_t = None, -1.0


def sample():
    global last, last_t
    try:
        pl, = rd(f, 0x54cff0, 'i'); arr, = rd(f, 0x563d80, 'I')
        b = arr + pl * 0xe4
        cur, prev = rd(f, b + 0x30, 'ii')
        fr, simt = rd(f, 0x563dd0, 'ff')
        state, = rd(f, 0x54cb92, 'i'); lights, = rd(f, 0x4fe388, 'i')
        drive, = rd(f, 0x54d034, 'i'); armed, = rd(f, 0x4feed4, 'i')
        valid, = rd(f, 0x54e2e4, 'i'); laps, nrl = rd(f, 0x54cbea, 'ii')
        ts = [rd(f, 0x54b76c + 20 * i, 'i')[0] for i in (0, 3, 11)]
        pos, = rd(f, 0x54d03c, 'i'); fin, = rd(f, 0x54d030, 'i'); msg, = rd(f, 0x4f8538, 'i')
        lc, lf = rd(f, 0x563538 + 0xc, 'ii')[0], rd(f, 0x563538 + 0x14, 'i')[0]
        dt, = rd(f, 0x565a88 + 0xc, 'f')
    except OSError:
        return False
    now = time.time() - t0
    key = (state, lights, drive, cur, armed, valid, laps, tuple(ts), pos, fin, msg, lf, lc)
    if key != last or now - last_t >= 1.0:
        tick = int(time.monotonic() * 1000) & 0xffffffff
        log.write(f'{now:.3f} {fr:.0f} {simt:.3f} {state} {lights} {drive} {cur} {prev} {armed} '
                  f'{valid} {laps} {nrl} {ts[0]} {ts[1]} {ts[2]} {tick} {pos} {fin} {msg} '
                  f'{lf} {lc} {dt:.4f}\n')
        log.flush()
        last, last_t = key, now
    return True


start = time.time()
clicked = False
while time.time() - start < 20:
    sample()
    time.sleep(0.01)
xdo('mousemove', '320', '240', 'click', '1')
held = []
for step in plan.split(','):
    keys, secs = step.split(':')
    keys = keys.split('+') if keys else []
    for k in held:
        if k not in keys:
            xdo('keyup', k)
    for k in keys:
        if k not in held:
            xdo('keydown', k)
    held = keys
    end = time.time() + float(secs)
    while time.time() < end:
        if not sample():
            break
        time.sleep(0.05)
for k in held:
    xdo('keyup', k)
subprocess.run(['import', '-display', ':97', '-window', 'root', out + '.png'], env=env)
proc.kill()
subprocess.run(['wineserver', '-k'], env=env)
