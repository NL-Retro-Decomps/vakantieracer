"""Run spel.dat under Wine as this script's child and sample the police
from /proc/<pid>/mem (docs/reference/cops.md).

    probe-cops.py <out.txt> <plan>

probe-traffic.py's set-up and plan (without `follow`).  One `P` row per
engine frame, then one `R` row per cop record (0x5141c0 + 0xbc k, k 6..29)
whose object is not -1.

  P t simt state pc pv px pz caught d014 sirens nrec
      wall s, engine clock, game state [0x54cb92], the player's chunk,
      v_fwd and position, g_times_caught [0x519cf4], [0x54d014], the
      siren count [0x516df4], the records shown
  R t simt k obj st step code val stime target t5c t58 steer thr brake
    ch vf x z h
      record +0x00, +0x04, +0x08, the step's {code, value}, +0x0c, +0x40,
      +0x5c, +0x58, +0x88/+0x8c/+0x90, and the object's chunk, v_fwd and
      3D position and heading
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
for _ in range(60):
    time.sleep(0.5)
    pid = find_pid()
    if pid:
        break
print('pid', pid, file=sys.stderr)
f = open(f'/proc/{pid}/mem', 'rb', buffering=0)
log = open(out, 'w')
log.write('P t simt state pc pv px pz caught d014 sirens nrec\n'
          'R t simt k obj st step code val stime target t5c t58 steer thr brake ch vf x z h\n')
t0 = time.time()
last = None
errs = 0
reopened = False


def sample():
    global last, f, errs, reopened
    try:
        if not reopened and time.time() - t0 > 5:
            f.close()   # opened early, the file can show the launcher's memory
            f = open(f'/proc/{pid}/mem', 'rb', buffering=0)
            reopened = True
        arr, = rd(f, 0x563d80, 'I'); objs, = rd(f, 0x58abf0, 'I')
        if not arr or not objs:
            return
        simt, = rd(f, 0x563dd4, 'f')
        if simt == last:
            return
        last = simt
        state, = rd(f, 0x54cb92, 'i'); caught, = rd(f, 0x519cf4, 'i')
        pl, = rd(f, 0x54cff0, 'i'); pc, = rd(f, arr + pl * 0xe4 + 0x30, 'i')
        pv, = rd(f, arr + pl * 0xe4 + 0xb8, 'f'); po, = rd(f, arr + pl * 0xe4 + 0x20, 'i')
        px, = rd(f, objs + po * 0xa9 + 0x50, 'f'); pz, = rd(f, objs + po * 0xa9 + 0x58, 'f')
        g14, = rd(f, 0x54d014, 'i'); sir, = rd(f, 0x516df4, 'i')
        now = time.time() - t0
        rows = []
        for k in range(6, 30):
            r = 0x5141c0 + 0xbc * k
            ob, st, step, stime, tac = rd(f, r, 'iiifI')
            if ob < 0 or ob > 4096:
                continue
            tgt, = rd(f, r + 0x40, 'i'); t5c, = rd(f, r + 0x5c, 'f'); t58, = rd(f, r + 0x58, 'f')
            code = val = -9
            if tac:
                code, val = rd(f, tac + 8 * step, 'ii')
            st_, th, br = rd(f, r + 0x88, 'fff')
            b = arr + ob * 0xe4
            ch, = rd(f, b + 0x30, 'i'); vf, = rd(f, b + 0xb8, 'f')
            oi, = rd(f, b + 0x20, 'i'); o = objs + oi * 0xa9
            x, = rd(f, o + 0x50, 'f'); z, = rd(f, o + 0x58, 'f'); h, = rd(f, o + 0x78, 'f')
            rows.append(f'R {now:.3f} {simt:.3f} {k} {ob} {st} {step} {code} {val} {stime:.2f} '
                        f'{tgt} {t5c:.2f} {t58:.2f} {st_:.0f} {th:.0f} {br:.0f} {ch} {vf:.2f} '
                        f'{x:.0f} {z:.0f} {h:.0f}\n')
        log.write(f'P {now:.3f} {simt:.3f} {state} {pc} {pv:.2f} {px:.0f} {pz:.0f} {caught} '
                  f'{g14} {sir} {len(rows)}\n')
        log.writelines(rows)
        log.flush()
    except (OSError, ValueError, struct.error) as e:
        errs += 1
        if errs < 5:
            print('read failed:', e, file=sys.stderr)


start = time.time()
while time.time() - start < 20:
    sample()
    time.sleep(0.05)
xdo('mousemove', '320', '240', 'click', '1')
held = []


def press(keys):
    global held
    for k in held:
        if k not in keys:
            xdo('keyup', k)
    for k in keys:
        if k not in held:
            xdo('keydown', k)
    held = keys


for step in plan.split(','):
    keys, secs = step.split(':')
    end = time.time() + float(secs)
    press(keys.split('+') if keys else [])
    while time.time() < end:
        sample()
        time.sleep(0.05)
for k in held:
    xdo('keyup', k)
subprocess.run(['import', '-display', ':97', '-window', 'root', out + '.png'], env=env)
proc.kill()
subprocess.run(['wineserver', '-k'], env=env)
