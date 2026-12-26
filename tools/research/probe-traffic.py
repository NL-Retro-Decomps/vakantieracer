"""Run spel.dat under Wine as this script's child and sample the road
traffic from /proc/<pid>/mem (docs/reference/traffic.md).

    probe-traffic.py <out.txt> <plan>

The plan is probe-race.py's ("keys:seconds,..."); the clock starts after
the focus click at 20 s.  A step `follow:seconds` drives reactively: it
holds H (the shipped [INPUT] EXTRA3=72, the horn) and steers at the
nearest stepped traffic car ahead going the same way (within 400 world units, bearing under
60 degrees), with Up while that car is more than 150 units off.  Headings
are 4096 a turn, the car facing (-sin h, cos h) and its right (cos h,
sin h).  Same set-up: spel.dat runs from .work/game on the
640x480 Xvfb :97.  A sample is written when the engine clock moves: one
`P` row, then one `T` row per traffic record whose object is not -1.

  P t simt state pc pv px pz light live pw
      wall seconds, the engine clock 0x563dd4, the game state [0x54cb92],
      the player's chunk, v_fwd and position, the light [0x4feaac], the
      count of live records, the player's waypoint (object +0x38)
  T t simt k obj st prev flags path side tmr want steer
      record 0x5158c0 + 0x34 k: +0x00 object, +0x04 state, +0x08, +0x10,
      +0x18, +0x1c, +0x20, +0x24, +0x28
    ch wp oside step ontrack vf vl yaw x z h
      object +0x30, +0x38, +0x4c, +0x58, +0x5c, +0xb8, +0xb0, +0xc0, and
      the 3D object's +0x50, +0x58, +0x78
    back
      how many steps back along the waypoints' +0x20 links ([0x565aa0],
      0x50 a waypoint) from the car's waypoint the player's is, 0..9;
      -1 when not within 10 (0x4144d0 walks 5, 10 or 3)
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
log.write('P t simt state pc pv px pz light live pw\n'
          'T t simt k obj st prev flags path side tmr want steer '
          'ch wp oside step ontrack vf vl yaw x z h back\n')
t0 = time.time()
last = None
seen = None   # (px, pz, ph, [(x, z, step) of the live cars])
errs = 0
reopened = False


def sample():
    global last, f, errs, reopened, seen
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
        state, = rd(f, 0x54cb92, 'i'); light, = rd(f, 0x4feaac, 'i')
        pl, = rd(f, 0x54cff0, 'i'); pc, = rd(f, arr + pl * 0xe4 + 0x30, 'i')
        pv, = rd(f, arr + pl * 0xe4 + 0xb8, 'f'); po, = rd(f, arr + pl * 0xe4 + 0x20, 'i')
        px, = rd(f, objs + po * 0xa9 + 0x50, 'f'); pz, = rd(f, objs + po * 0xa9 + 0x58, 'f')
        pw, = rd(f, arr + pl * 0xe4 + 0x38, 'i'); wps, = rd(f, 0x565aa0, 'I')
        ph, = rd(f, objs + po * 0xa9 + 0x78, 'f')
        cars = []
        now = time.time() - t0
        rows = []
        for k in range(50):
            r = 0x5158c0 + 0x34 * k
            ob, st, prev, _seen, fl, _pt, path, side, tmr, want, steer = rd(f, r, 'iiiiIiiifff')
            if ob < 0 or ob > 4096:
                continue
            b = arr + ob * 0xe4
            ch, = rd(f, b + 0x30, 'i'); wp, = rd(f, b + 0x38, 'i'); os_, = rd(f, b + 0x4c, 'i')
            step, ont = rd(f, b + 0x58, 'ii')
            vl, = rd(f, b + 0xb0, 'f'); vf, = rd(f, b + 0xb8, 'f'); yaw, = rd(f, b + 0xc0, 'f')
            oi, = rd(f, b + 0x20, 'i'); o = objs + oi * 0xa9
            x, = rd(f, o + 0x50, 'f'); z, = rd(f, o + 0x58, 'f'); h, = rd(f, o + 0x78, 'f')
            cars.append((x, z, step, h))
            back, w = -1, wp
            for n in range(10):
                if w < 0 or w > 100000:
                    break
                if w == pw:
                    back = n
                    break
                w, = rd(f, wps + w * 0x50 + 0x20, 'i')
            rows.append(f'T {now:.3f} {simt:.3f} {k} {ob} {st} {prev} {fl} {path} {side} '
                        f'{tmr:.3f} {want:.3f} {steer:.1f} {ch} {wp} {os_} {step} {ont} '
                        f'{vf:.3f} {vl:.3f} {yaw:.4f} {x:.1f} {z:.1f} {h:.1f} {back}\n')
        seen = (px, pz, ph, cars)
        log.write(f'P {now:.3f} {simt:.3f} {state} {pc} {pv:.3f} {px:.1f} {pz:.1f} '
                  f'{light} {len(rows)} {pw}\n')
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


def follow_keys():
    import math
    keys = ['h']
    if not seen:
        return keys
    px, pz, ph, cars = seen
    a = ph * 2 * math.pi / 4096
    fx, fz, rx, rz = -math.sin(a), math.cos(a), math.cos(a), math.sin(a)
    best = None
    for x, z, step, h in cars:
        dx, dz = x - px, z - pz
        ahead, right = dx * fx + dz * fz, dx * rx + dz * rz
        d = math.hypot(dx, dz)
        same = abs((h - ph + 2048) % 4096 - 2048) < 1024
        if step != 1 or not same or d > 400 or ahead <= 0 or abs(right) > ahead * 1.7:
            continue
        if best is None or d < best[0]:
            best = (d, ahead, right)
    if best:
        d, ahead, right = best
        if right > 0.1 * ahead + 5:
            keys.append('Right')
        elif right < -0.1 * ahead - 5:
            keys.append('Left')
        if d > 150:
            keys.append('Up')
    return keys


for step in plan.split(','):
    keys, secs = step.split(':')
    end = time.time() + float(secs)
    if keys == 'follow':
        while time.time() < end:
            sample()
            press(follow_keys())
            time.sleep(0.05)
        continue
    press(keys.split('+') if keys else [])
    while time.time() < end:
        sample()
        time.sleep(0.05)
for k in held:
    xdo('keyup', k)
subprocess.run(['import', '-display', ':97', '-window', 'root', out + '.png'], env=env)
proc.kill()
subprocess.run(['wineserver', '-k'], env=env)
