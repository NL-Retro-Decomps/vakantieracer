"""Run spel.dat under Wine as this script's child and sample the AI racers
from /proc/<pid>/mem (docs/reference/ai.md "Runtime check").

    probe-ai.py <out.txt> <plan>

The plan is probe-race.py's ("keys:seconds,..."); the clock starts after
the focus click at 20 s.  Same set-up: spel.dat runs from .work/game on the
640x480 Xvfb :97.  One row per racer per 50 ms sample:

  t simt state  wall seconds, the engine clock 0x563dd4, the game state
  pc pprog ppos the player's chunk, progress [0x54d04c], place [0x54d03c]
  pv px pz      the player's object +0xb8 and 3D object +0x50 / +0x58
  i st          racer index, record state +0x04
  ch prog pos fin   object chunk +0x30, progress ([0x5157c8] + 0x60 +
                0x6c * obj[+0x24]), place and finished (0x4f3e18 + 0x58*i)
  vf vl yaw     object +0xb8, +0xb0, +0xc0
  x z h         3D object +0x50, +0x58, +0x78
  thr brk str gear  record +0x8c, +0x90, +0x88, +0x98
  tmr           record +0x5c
  tstart        the racer's gm_clock start (timers 8 9 10 12 13 14)
  dt            0x565a88 + 0xc

The racers' trailers go to <out.txt>.tr, one row per towing racer per
sample (car_trailer.cpp, physics.md "Trailers"):

  t simt i tr   racer index, trailer object (the car's +0x40)
  flags         trailer object +0x18 (8: ghost)
  att timer     hitch record (0x519a50 + 0x31 k) +0x28, +0x29
  alpha         object +0x48 >> 24
  vf vl vy yaw  object +0xb8, +0xb0, +0xb4, +0xc0
  x y z h       3D object +0x50, +0x54, +0x58, +0x78
  cx cz ch cvf  the car's 3D +0x50, +0x58, +0x78 and +0xb8
"""
import os, struct, subprocess, sys, time
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
W = ROOT + '/.work'
env = dict(os.environ, WINEPREFIX=W + '/wp', WINEDEBUG='-all', DISPLAY=':97', NOCD='D')
out, plan = sys.argv[1], sys.argv[2]
proc = subprocess.Popen(['wine', './spel.dat'], cwd=W + '/game', env=env,
                        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
TIMERS = (8, 9, 10, 12, 13, 14)


def find_pid():
    for p in os.listdir('/proc'):
        if not p.isdigit():
            continue
        try:
            cl = open(f'/proc/{p}/cmdline', 'rb').read()
        except OSError:
            continue
        if cl.startswith(b'./spel.dat'):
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
for _ in range(60):   # the wine launcher becomes ./spel.dat after a moment
    time.sleep(0.5)
    pid = find_pid()
    if pid:
        break
print('pid', pid, file=sys.stderr)
f = open(f'/proc/{pid}/mem', 'rb', buffering=0)
log = open(out, 'w')
tlog = open(out + '.tr', 'w')
tlog.write('t simt i tr flags att timer alpha vf vl vy yaw x y z h cx cz ch cvf\n')
log.write('t simt state pc pprog ppos pv px pz i st ch prog pos fin vf vl yaw x z h thr brk str gear '
          'tmr tstart dt\n')
t0 = time.time()
nrop = None
errs = 0


def sample():
    global nrop, f
    try:
        if nrop is None:
            # opened too early, the file can still show the launcher's memory
            f.close()
            f = open(f'/proc/{pid}/mem', 'rb', buffering=0)
            n, = rd(f, 0x5166c8, 'i')
            if 0 < n <= 6:
                nrop = n
        arr, = rd(f, 0x563d80, 'I'); objs, = rd(f, 0x58abf0, 'I')
        if not arr or not nrop:
            return True
        prg, = rd(f, 0x5157c8, 'I')
        simt, = rd(f, 0x563dd4, 'f'); state, = rd(f, 0x54cb92, 'i')
        pl, = rd(f, 0x54cff0, 'i'); pc, = rd(f, arr + pl * 0xe4 + 0x30, 'i')
        pv, = rd(f, arr + pl * 0xe4 + 0xb8, 'f'); po, = rd(f, arr + pl * 0xe4 + 0x20, 'i')
        px, = rd(f, objs + po * 0xa9 + 0x50, 'f'); pz, = rd(f, objs + po * 0xa9 + 0x58, 'f')
        pprog, = rd(f, 0x54d04c, 'i'); ppos, = rd(f, 0x54d03c, 'i')
        dt, = rd(f, 0x565a88 + 0xc, 'f')
        now = time.time() - t0
        for i in range(nrop):
            rec = 0x5141c0 + 0xbc * i
            ob, st = rd(f, rec, 'ii')
            thr, brk = rd(f, rec + 0x8c, 'ff'); stv, = rd(f, rec + 0x88, 'f')
            gear, = rd(f, rec + 0x98, 'i'); tmr, = rd(f, rec + 0x5c, 'f')
            b = arr + ob * 0xe4
            ch, = rd(f, b + 0x30, 'i'); vl, = rd(f, b + 0xb0, 'f')
            vf, = rd(f, b + 0xb8, 'f'); yaw, = rd(f, b + 0xc0, 'f')
            oi, = rd(f, b + 0x20, 'i'); o = objs + oi * 0xa9
            x, = rd(f, o + 0x50, 'f'); z, = rd(f, o + 0x58, 'f'); h, = rd(f, o + 0x78, 'f')
            pi_, = rd(f, b + 0x24, 'i')
            prog, = rd(f, prg + 0x60 + 0x6c * pi_, 'i') if prg else (0,)
            pos, = rd(f, 0x4f3e18 + 0x58 * i, 'i'); fin, = rd(f, 0x4f3e18 + 0x58 * i + 8, 'i')
            ts, = rd(f, 0x54b76c + 20 * TIMERS[i], 'i')
            tr, = rd(f, b + 0x40, 'i')
            if 0 <= tr < 4096:
                tb = arr + tr * 0xe4
                fl, = rd(f, tb + 0x18, 'I'); col, = rd(f, tb + 0x48, 'I')
                tvl, tvy, tvf = rd(f, tb + 0xb0, 'fff'); tyaw, = rd(f, tb + 0xc0, 'f')
                toi, = rd(f, tb + 0x20, 'i'); to = objs + toi * 0xa9
                tx, ty, tz = rd(f, to + 0x50, 'fff'); th, = rd(f, to + 0x78, 'f')
                att, tmr2 = 0, 0.0
                for k in range(10):
                    r0, = rd(f, 0x519a50 + 0x31 * k, 'i')
                    if r0 == tr:
                        att, = rd(f, 0x519a50 + 0x31 * k + 0x28, 'B')
                        tmr2, = rd(f, 0x519a50 + 0x31 * k + 0x29, 'f')
                        break
                tlog.write(f'{now:.3f} {simt:.3f} {i} {tr} {fl} {att} {tmr2:.3f} {col >> 24} '
                           f'{tvf:.4f} {tvl:.4f} {tvy:.4f} {tyaw:.4f} {tx:.2f} {ty:.2f} {tz:.2f} '
                           f'{th:.2f} {x:.2f} {z:.2f} {h:.2f} {vf:.4f}\n')
            log.write(f'{now:.3f} {simt:.3f} {state} {pc} {pprog} {ppos} {pv:.3f} {px:.1f} {pz:.1f} {i} {st} {ch} {prog} '
                      f'{pos} {fin} {vf:.4f} {vl:.4f} {yaw:.4f} {x:.2f} {z:.2f} {h:.2f} '
                      f'{thr:.1f} {brk:.1f} {stv:.1f} {gear} {tmr:.3f} {ts} {dt:.4f}\n')
        log.flush()
        tlog.flush()
    except (OSError, ValueError, struct.error) as e:
        global errs
        errs += 1
        if errs < 5:
            print('read failed:', e, file=sys.stderr)
        return True
    return True


start = time.time()
while time.time() - start < 20:
    sample()
    time.sleep(0.05)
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
