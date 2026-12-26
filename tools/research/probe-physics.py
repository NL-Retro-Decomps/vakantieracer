"""Run spel.dat under Wine as this script's child, hold keys, and sample the
player's physics state from /proc/<pid>/mem (docs/reference/physics.md).

    probe-physics.py <out.txt> <plan>
    plan: comma-separated "keys:seconds", keys joined by '+', e.g.
          "Up:9" or "Up:6.5,Up+Right:3" (xdotool key names)

Wine runs spel.dat as an ordinary Linux process with the exe at its own
addresses, so the globals can be read directly.  With yama ptrace_scope = 1
only a descendant's memory is readable, hence the script starts Wine itself.
spel.dat runs from .work/game (tools/research/play-original.sh sets it up) on the
640x480 Xvfb :97.  One row per 50 ms sample; the `frames` column (0x563dd0,
counted by the object step 0x475540) tells frames apart, and `simt`
(0x563dd4) is the engine's clock, the sum of the clamped dt.
"""
import os, struct, subprocess, sys, time
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
W = ROOT + '/.work'
env = dict(os.environ, WINEPREFIX=W + '/wp', WINEDEBUG='-all', DISPLAY=':97', NOCD='D')
out = sys.argv[1]
plan = sys.argv[2]          # e.g. "Up:30" or "Up:12,Up+Right:6"
proc = subprocess.Popen(['wine', './spel.dat'], cwd=W + '/game', env=env,
                        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

def find_pid():
    # the spel.dat process: a descendant whose cmdline names spel.dat
    for p in os.listdir('/proc'):
        if not p.isdigit(): continue
        try:
            cl = open(f'/proc/{p}/cmdline','rb').read()
        except OSError: continue
        if b'spel.dat' in cl and int(p) != os.getpid():
            try:
                open(f'/proc/{p}/mem','rb').close()
                return int(p)
            except OSError: pass
    return None

def rd(f, va, fmt):
    f.seek(va); return struct.unpack('<' + fmt, f.read(struct.calcsize(fmt)))

def xdo(*a):
    subprocess.run(['xdotool'] + list(a), env=env)

time.sleep(22)
pid = find_pid()
print('pid', pid, file=sys.stderr)
f = open(f'/proc/{pid}/mem', 'rb')
xdo('mousemove', '320', '240', 'click', '1')
time.sleep(0.5)
log = open(out, 'w')
tab = rd(f, 0x508db0, 'ifI')
print('tables', tab, file=sys.stderr)
pl, = rd(f, 0x54cff0, 'i'); arr, = rd(f, 0x563d80, 'I'); b = arr + pl * 0xe4
im, ii = rd(f, b + 0xa4, 'ff')
print('player', pl, 'inv_mass', im, 'mass', 1/im if im else 0, 'inv_inertia', ii, 'I', 1/ii if ii else 0, file=sys.stderr)
print('car', rd(f, 0x54cff4, 'i'), 'tiers motor/tyres/turbo/abs/gearbox/inj', rd(f, 0x54d0a0, '6i'), file=sys.stderr)
log.write('t simt frames player vlat vfwd yaw rpm gear throttle steer brake dt x z heading '
          'y fwd_y right_y vy wheels s0 s1 s2 s3 contact\n')
t0 = time.time()
held = []
for step in plan.split(','):
    keys, secs = step.split(':')
    keys = keys.split('+') if keys else []
    for k in held:
        if k not in keys: xdo('keyup', k)
    for k in keys:
        if k not in held: xdo('keydown', k)
    held = keys
    end = time.time() + float(secs)
    while time.time() < end:
        pl, = rd(f, 0x54cff0, 'i'); arr, = rd(f, 0x563d80, 'I')
        b = arr + pl * 0xe4
        vlat, = rd(f, b + 0xb0, 'f'); vfwd, = rd(f, b + 0xb8, 'f'); yaw, = rd(f, b + 0xc0, 'f')
        oi, = rd(f, b + 0x20, 'i'); objs, = rd(f, 0x58abf0, 'I')
        o = objs + oi * 0xa9
        x, = rd(f, o + 0x50, 'f'); z, = rd(f, o + 0x58, 'f'); hd, = rd(f, o + 0x78, 'f')
        rpm, = rd(f, 0x5177d8, 'f'); gear, = rd(f, 0x518aac, 'i')
        thr, = rd(f, 0x54ce1c, 'f'); st, = rd(f, 0x54ce18, 'f'); br, = rd(f, 0x54cfc8, 'i')
        dt, = rd(f, 0x565a88 + 0xc, 'f')
        fr, simt = rd(f, 0x563dd0, 'ff')
        # 0x41ba00's results: height, matrix rows, wheels on ground (slot 6),
        # suspension compressions (0x519810 + 6*0x10), contact flag body+0x60
        y, = rd(f, o + 0x54, 'f'); fy, = rd(f, o + 0x34, 'f'); ry, = rd(f, o + 0x14, 'f')
        vy, = rd(f, b + 0xb4, 'f'); wh, = rd(f, 0x519808, 'i')
        sus = rd(f, 0x519870, '4f'); ct, = rd(f, b + 0x60, 'i')
        log.write(f'{time.time()-t0:.3f} {simt:.4f} {fr:.0f} {pl} {vlat:.4f} {vfwd:.4f} {yaw:.4f} {rpm:.0f} {gear} '
                  f'{thr:.0f} {st:.1f} {br} {dt:.4f} {x:.1f} {z:.1f} {hd:.1f} '
                  f'{y:.2f} {fy:.4f} {ry:.4f} {vy:.3f} {wh} {sus[0]:.3f} {sus[1]:.3f} {sus[2]:.3f} {sus[3]:.3f} {ct}\n')
        time.sleep(0.05)
for k in held: xdo('keyup', k)
subprocess.run(['import', '-display', ':97', '-window', 'root', out + '.png'], env=env)
proc.kill()
subprocess.run(['wineserver', '-k'], env=env)
