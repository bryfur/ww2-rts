"""Anti-aircraft guns of 1939. In position they stand on jacks or feet and their road wheels wait behind them; on the road (stow) the trailer comes under the mount.
  2 cm Flak 30: barrel 1.30 m (65 calibres), 450 kg, -12 to +90, 1.81 wide, 1.60 high (wikipedia, 2 cm Flak 30; the model is 1.41 high to the top of its sight); whole gun 2.30 (remembered).   3.7 cm Flak 36: barrel 2.11 m (57 calibres), 1550 kg, -8 to +85 (wikipedia).
  8.8 cm Flak 18: 4.938 m (56 calibres), 5.79 long, 2.30 wide, 2.10 high, -3 to +85 (wikipedia, 8.8 cm Flak 18/36/37/41, whose table is of the Flak 36).
  40 mm Bofors wz. 36, L/60: barrel 2.25 m, -5 to +90 (wikipedia, Bofors 40 mm L/60); 6.25 long and 1.91 wide on the road, 1981 kg (remembered).
  75 mm wz. 36/37 (Starachowice): 50 calibres, 3600 to 3700 kg, -5 to +85 (Polish wikipedia).   76 mm M1931 (3-K): 4.1 m (55 calibres), 3650 kg, -3 to +82 (wikipedia).
Seen on Commons: Flak 38 in Vienna, Gatow, Fermont (the 30 has the same mount), Flak 18 at Montecarmelo, La Coruna and with the Finns. the Bofors at Malta and with the British army. Heights of trunnions, trailers and platforms are guesses."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from wagons import stuffs
import mats, check


def arch(a0, a1, r, n, c=(0, 0)): return [(c[0] + r * cos(radians(a0 + (a1 - a0) * k / n)), c[1] + r * sin(radians(a0 + (a1 - a0) * k / n))) for k in range(n + 1)]


def mudguard(p, x, y0, y1, z, r, a0=15, a1=165, n=5, t=.012, mat='paint'):
    a = arch(a0, a1, r, n, (x, z))
    v = [(q[0], y, q[1]) for q in a for y in (min(y0, y1), max(y0, y1))]
    p.sheet(v, [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(n)][::1], t, mat)


def trailer(g, home, under, R, TR, w, draw, wheel, hitch=None, name='trail_trailer'):
    """The road wheels: a part that stands at `home` = (x, y, heading) in position and goes to `under` = (x, y, z) for the road. Drawn about (0, 0, 0) under its axle."""
    x, y, a = home
    o = V((x, y, R))
    road, fired = Matrix.Identity(3), Matrix.Rotation(radians(a), 3, 'Z')
    st = stow(fired, road); st[:3] = [under[0] - x, under[1] - y, under[2]]
    t = g.part(name, o, 'hull', stow=st)
    T = Matrix.Translation((x, y, 0)) @ fired.to_4x4()
    with t.at(T): draw(t)
    n = 1 + sum(p.name.startswith('wheel_l') for p in g.parts)
    first = None
    for s, side in ((1, 'l'), (-1, 'r')):
        c = T @ V((0, s * TR, R))
        if first is None: first = g.part(f'wheel_{side}{n}', c, name, turn=0); wheel(first); first_turn = a
        else: g.copy(first, f'wheel_{side}{n}', c, 180)
    if hitch: g.place('hitch', T @ V(hitch), T.to_3x3() @ V((-1, 0, 0)), name)
    return t


def ring_sight(p, x, y, z, r=.10): p.ring((x, y, z), (1, 0, 0), r, .006, 'steel', 12, 3); p.ring((x, y, z), (1, 0, 0), r * .45, .005, 'steel', 8, 3); p.beam((x, y, z - r), (x, y, z - r - .20), .012, .012, 'steel')
def foot(p, x, y, z, r=.13, h=.10): p.tube((x, y, .02), (x, y, z), .035, 'steel', n=7); p.lathe([(0, r), (.02, r), (.05, r * .45)], 10, 'paint2', at(x, y, 0, ry=-90)); p.handwheel((x, y, z + .06), (0, 0, 1), .07, 'steel', 2, 8, handle=False, rod=.010)


def small_mount(g, part, t, Z):
    """What turns on the 2 cm gun's ring: walls, seat, shield, gun."""
    # side walls like two big half wheels, in which the cradle turns
    for s in (-1, 1):
        t.prism([(-.44, .42), (.40, .42), (.42, .66), (.33, .92), (.20, .98), (.08, .86), (-.08, .86), (-.20, .98), (-.36, .90), (-.46, .66)], s * .20, s * .225, 'paint')
        t.ring((0, s * .215, Z), (0, 1, 0), .36, .035, 'paint', 16, wide=.04)
        t.box(-.18, .18, s * .222, s * .228, .52, .74, 'bore')
    t.box(-.46, .42, -.22, .22, .40, .45, 'paint2')
    t.box(-.95, -.40, -.16, .22, .40, .43, 'paint2'); seat(t, (-.72, .05, .62), .17, 'leather', (-.45, .05, .44)); t.beam((-.90, .05, .66), (-1.0, .05, .98), .22, .03, 'leather')
    t.handwheel((-.38, .23, .95), (-1, .15, 0), .11, 'steel', 3, 10); t.handwheel((-.40, .36, .72), (0, 1, 0), .11, 'steel', 3, 10); t.box(-.46, -.30, .23, .34, .66, .92, 'paint2', .015)
    t.beam((-.50, -.22, .46), (-.35, -.24, .44), .16, .03, 'steel')                                              # pedals
    # shield, in three bent plates each side
    for s in (-1, 1):
        t.sheet([(.62, s * .13, .60), (.44, s * .58, .60), (.18, s * .86, .62), (.50, s * .13, 1.30), (.34, s * .56, 1.36), (.10, s * .82, 1.22), (.56, s * .13, .95), (.40, s * .58, 1.0), (.14, s * .86, .95)],
                [q if s > 0 else q[::-1] for q in [(0, 1, 7, 6), (6, 7, 4, 3), (1, 2, 8, 7), (7, 8, 5, 4)]], .006, 'paint')
        t.beam((.44, s * .40, .74), (.30, s * .22, .60), .03, .03, 'steel')
    e = part('gun', (0, 0, Z), 'turret', arc=[-12, 90])
    e.box(-.62, .52, -.085, .085, Z - .09, Z + .075, 'paint', .02); e.box(-.50, .30, -.15, .15, Z - .13, Z - .08, 'paint', .01)
    e.lathe([(.52, .06), (.70, .055), (.72, .042), (.80, .042)], 10, 'steel', at(0, 0, Z)); e.box(-.72, -.60, -.055, .055, Z - .05, Z + .05, 'steel', .01)
    e.prism([(-.12, Z + .02), (.10, Z + .02), (.12, Z + .10), (-.10, Z + .12)], .085, .36, 'steel'); e.box(-.20, .12, .36, .40, Z - .02, Z + .12, 'paint2')      # magazine, out to the left
    e.beam((-.18, -.10, Z + .05), (-.30, -.10, Z + .34), .03, .03, 'steel'); e.box(-.40, -.22, -.17, -.03, Z + .30, Z + .40, 'steel', .01); ring_sight(e, .10, -.10, Z + .34, .08)
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.12)
    pr, mu, bore = [(.30, .036), (.95, .033), (1.0, .024), (1.52, .019), (1.53, .030), (1.62, .036), (1.68, .038)], 1.68, .012
    b.lathe(pr + [(mu, bore), (mu - .08, bore)], 10, 'steel', at(0, 0, Z), caps=(1, 0))
    return b, mu, Z


def flak30(name='Flak20', k=1., gun=None):
    """k: the 3.7 cm Flak 36 has the same kind of frame and trailer, a size larger; gun: makes what stands on it."""
    g = Model(name, mats.coats(mats.GREY, mats.BROWN, size=1.2, seed=6), crew=5)
    Z, K = .98, Matrix.Diagonal((k, k, k, 1))
    def part(n, o=(0, 0, 0), up=None, **q): p = g.part(n, V(o) * k, up, **q); p.frame = K.copy(); return p
    h = part('hull', stow=[0, 0, .16 * k, 0, 0, 0])
    # a triangular frame of bent tubes round a ring, three feet that level it
    o = [(1.02 * cos(radians(q)), 1.02 * sin(radians(q))) for q in (180, 60, -60)]
    for i in range(3):
        a, b = V((*o[i], .22)), V((*o[(i + 1) % 3], .22)); m = (a + b) / 2 * 1.35; m.z = .22
        h.sweep([a, a.lerp(m, .55), m, b.lerp(m, .55), b], .055, 'paint', 7); foot(h, a.x * 1.04, a.y * 1.04, .28)
        h.box(-.11, .11, -.08, .08, .14, .30, 'paint', .02, at(a.x, a.y, 0, rz=180 - 120 * i))
    h.lathe([(0, .46), (.10, .46), (.12, .42), (.18, .40)], 18, 'paint2', at(0, 0, .22, ry=-90))
    for i in range(3): h.beam(V((*o[i], .24)) * .95, V((*o[i], .26)) * .40, .09, .07, 'paint')
    t = part('turret', (0, 0, .40), 'hull')
    if gun: b, mu = gun(g, part, t); Z = 1.02
    if not gun: b, mu, Z = small_mount(g, part, t, Z)
    Z *= k
    g.place('muzzle', (mu, 0, Z), parent='barrel')
    R, TR = .40 + (k - 1) * .2, .80 * (1 + (k - 1) * .4)
    def draw(p):
        p.tube((0, -.72, R), (0, .72, R), .04, 'steel', n=7)
        for s in (-1, 1):
            mudguard(p, 0, s * (TR - .10), s * (TR + .12), R, R + .07, 10, 170)
            p.sweep([(.62, s * .52, .46), (.10, s * .62, .46), (-.60, s * .55, .46), (-1.25, s * .16, .50), (-1.75, s * .04, .54)], .036, 'paint', 6)
            p.beam((0, s * .60, R), (.05, s * .62, .46), .05, .08, 'paint')
        p.tube((.62, -.52, .46), (.62, .52, .46), .03, 'paint', n=6); p.box(-1.85, -1.70, -.06, .06, .49, .59, 'paint', .012); p.ring((-1.92, 0, .54), (0, 0, 1), .05, .018, 'steel', 10, 4)
        p.beam((-1.45, 0, .50), (-1.50, 0, .02), .03, .03, 'steel')
    trailer(g, (-3.4 * k, 1.6 * k, 18), (0, 0, 0), R, TR, .16, draw, lambda w: tyre_wheel(w, R, .17, rim=.62, holes=0, bolts=5, cap=.05), (-1.92, 0, .54))
    ammo(h, [(x * k, y * k, a) for x, y, a in ((-1.25, -.95, 20), (-1.55, -.60, 35), (-1.1, 1.15, -25))])
    if gun: crew(g, (-.52, .56, 0, .98, 'seat'), (-.95, .16, -20, .555), (-.62, -.52, 0, .92, 'seat'), (-1.7, .9), (-2.3, -.3, 0), clips=('', 'LoadHigh'))
    else: crew(g, (-.72 * k, .05 * k, 0, .62 * k, 'seat'), *[(q[0] * k, q[1] * k, *q[2:]) for q in ((-.25, .85), (-1.85, -1.15), (-1.7, 1.35), (-2.1, .1, 0))], clips=('', 'Load' if k < 1.1 else 'LoadHigh'))
    return g.build('big')


def flak36():
    """3.7 cm Flak 36. A wide round floor for four men, two leaning cheeks with the gun high between them, springs in front that carry the long barrel, the layer's seat on the left with the sight before his eyes,
    a tray for clips of six on the left of the breech. After the one on a tractor (Imperial War Museum), a Flak 18 in Moscow for the gun itself; the floor and seats are guessed. No shield, as mostly in 1939."""
    def mount(g, part, t):
        K = t.frame.copy(); t.frame = Matrix.Identity(4); Z = 1.02 * 1.26; F = .52                         # in true size, not the small gun's enlarged
        t.lathe([(0, .98), (.035, .98)], 20, 'paint2', at(0, 0, F, ry=-90)); t.lathe([(-.10, .42), (0, .40)], 16, 'paint', at(0, 0, F, ry=-90)); t.box(-1.30, -.70, -.42, .42, F, F + .035, 'paint2')
        for s in (-1, 1):
            t.prism([(-.62, F), (.42, F), (.30, F + .22), (.02, Z + .05), (-.03, Z + .12), (-.14, Z + .12), (-.20, Z + .03), (-.56, F + .24)], s * .20, s * .235, 'paint'); t.tube((-.08, s * .18, Z), (-.08, s * .30, Z), .065, 'steel', n=10)
            t.prism([(-.36, F + .20), (.14, F + .20), (-.04, Z - .20), (-.16, Z - .20)], s * .236, s * .240, 'bore')
            t.turned((.50, s * .13, F + .10), (.26, s * .13, Z - .16), [(0, .05), (.06, .075), (.88, .075), (.94, .05), (1, .04)], 'paint', 9)                                             # balancing springs
            t.rivets([(-.50 + .20 * q, s * .235, F + .06) for q in range(5)], (0, s, 0), .014, 'paint')
        seat(t, (-.52, .56, F + .46), .17, 'leather', (-.40, .24, F + .16)); t.beam((-.70, .56, F + .50), (-.80, .56, F + .84), .24, .03, 'leather'); t.box(-.12, .20, .42, .72, F + .10, F + .125, 'steel')
        t.box(-.22, .02, .26, .44, F + .42, F + .72, 'paint2', .02); t.handwheel((-.16, .56, F + .80), (.2, 1, 0), .13, 'steel', 3, 12); t.handwheel((-.14, .73, F + .78), (-1, .1, 0), .12, 'steel', 3, 12); t.tube((-.14, .73, F + .78), (-.06, .40, F + .60), .016, 'steel', n=5)
        seat(t, (-.62, -.52, F + .40), .15, 'leather', (-.45, -.22, F + .12))
        for s in (-1, 1): t.sweep([(-1.28, s * .40, F + .03), (-1.28, s * .40, F + .72), (-1.28, 0, F + .74)], .018, 'steel', 5)
        e = g.part('gun', (-.08, 0, Z), 'turret', arc=[-8, 85])
        e.box(-1.02, .62, -.10, .10, Z - .12, Z + .07, 'paint', .025); e.box(-.98, -.30, -.085, .085, Z + .07, Z + .13, 'paint2', .015); e.box(-.70, .70, -.135, .135, Z - .17, Z - .11, 'paint', .012); e.lathe([(.60, .075), (.98, .070), (1.0, .055)], 10, 'steel', at(0, 0, Z))
        e.box(-.62, -.22, .10, .46, Z + .03, Z + .055, 'paint2', .005); e.box(-.62, -.22, .44, .46, Z + .03, Z + .12, 'paint2')                                                          # the tray and a clip on it
        for q in range(6): e.lathe([(0, .026), (.24, .025), (.25, .019), (.36, .004)], 6, 'brass', at(-.60, .145 + .052 * q, Z + .085))
        e.beam((-.10, .12, Z + .06), (-.16, .42, Z + .30), .03, .03, 'steel'); e.box(-.30, -.02, .36, .48, Z + .26, Z + .38, 'steel', .012); e.tube((-.30, .42, Z + .33), (-.38, .42, Z + .33), .03, 'steel', n=7); e.beam((-.75, -.10, Z), (-.80, -.24, Z + .10), .03, .035, 'steel')
        b = g.part('barrel', (0, 0, Z), 'gun', recoil=.20); mu = 2.75
        b.lathe([(.62, .052), (1.02, .050), (1.06, .043), (2.42, .030), (2.43, .044), (2.52, .050), (2.72, .054), (2.75, .050), (2.75, .0185), (2.65, .0185)], 12, 'paint2', at(0, 0, Z), caps=(1, 0))
        t.frame = K
        return b, mu
    return flak30('Flak37', 1.26, mount)


def lying(h):
    """What lies about the gun in position; on the road it is packed away, that is, under the ground."""
    g = h.model
    return next((p for p in g.parts if p.name == 'trail_ammo'), None) or g.part('trail_ammo', (0, 0, 0), 'hull', stow=[0, 0, -4, 0, 0, 0])


def ammo(h, spots, mat='paint2', size=(.40, .26, .30)):
    h = lying(h)
    for x, y, a in spots:
        M = at(x, y, 0, rz=a); l, w, t = size
        h.box(-l / 2, l / 2, -w / 2, w / 2, 0, t, mat, .01, M); h.box(-l / 2 - .006, l / 2 + .006, -w / 2 - .006, w / 2 + .006, t - .05, t + .005, mat, 0, M); h.sweep([M @ V(q) for q in ((-.08, 0, t), (-.08, 0, t + .05), (.08, 0, t + .05), (.08, 0, t))], .008, 'steel', 4)


def shells(h, x, y, n, r, l, a=0, brass=.6):
    """Rounds laid side by side, noses away from the case."""
    M, h = at(x, y, 0, rz=a), lying(h)
    for i in range(n):
        N = M @ at(0, i * r * 2.15, r)
        h.lathe([(0, r), (l * brass, r * .97), (l * brass + .01, r * .8)], 8, 'brass', N, caps=(1, 0)); h.lathe([(l * brass, r * .8), (l * .82, r * .78), (l, 0)], 8, 'paint2', N, caps=(0, 0))


def cross(g, zc, half, side, w, d, jack, fold=82, y0=.50, narrow=.7):
    """A cross-shaped platform: fixed girder fore and aft, arms at the sides that fold up for the road."""
    h = g.part('hull')
    for q in (-1, 1): h.beam((q * .30, 0, zc), (q * half, 0, zc - .03), w, d, 'paint', w * narrow, d * .72, ch=.015)
    h.box(-.62, .62, -y0, y0, zc - d * .55, zc + d * .55, 'paint', .03)
    for q in (-1, 1): foot(h, q * (half - .06), 0, zc + .10, jack)
    for s, n in ((1, 'l'), (-1, 'r')):
        a = g.part('arm_' + n, (0, s * y0, zc), 'hull', stow=[0, 0, 0, s * fold, 0, 0])
        a.beam((0, s * (y0 - .02), zc), (0, s * side, zc - .03), w * .95, d, 'paint', w * narrow, d * .72, ch=.015)
        a.tube((-.20, s * y0, zc), (.20, s * y0, zc), d * .30, 'steel', n=7); foot(a, 0, s * (side - .06), zc + .10, jack)
        a.rivets([(q * w * .30, s * (y0 + .25 + k * (side - y0 - .5) / 3), zc + d * .5 - .02 * k) for k in range(4) for q in (-1, 1)], (0, 0, 1), .015, 'paint')
    return h


def bogie(g, home, under, R, TR, tow=0, twin=False, hitch=None, name='trail_a', width=.18, mat='paint'):
    def draw(p):
        p.tube((0, -TR + .05, R), (0, TR - .05, R), .055, 'steel', n=8); p.box(-.16, .16, -.34, .34, R - .06, R + .16, mat, .03)
        for s in (-1, 1):
            mudguard(p, 0, s * (TR - .13), s * (TR + .15), R, R + .09, 20, 160, 4)
            p.beam((-.45, s * .40, R + .10), (.45, s * .40, R + .10), .07, .08, mat); p.beam((.0, s * .40, R + .10), (0, s * (TR - .14), R + .10), .05, .05, mat)
            if tow: p.beam((-.40, s * .38, R + .06), (-tow + .1, s * .04, R + .02), .06, .07, mat)
        if tow: p.box(-tow, -tow + .16, -.07, .07, R - .04, R + .07, mat, .012); p.ring((-tow - .06, 0, R + .01), (0, 0, 1), .055, .02, 'steel', 10, 4)
        p.lathe([(-.34, .06), (.34, .06)], 8, 'steel', at(.0, 0, R + .24, rz=90))
    return trailer(g, home, under, R, TR, width, draw, lambda w: tyre_wheel(w, R, width, rim=.60, holes=6, cap=.06), hitch, name)


def heavy(name, coat, Z, muzzle, length, prof, bore, half=2.85, side=2.55, base=.52, shieldy=False, homes=((-6.2, 2.1, 8), (-6.0, -2.0, -12)), TX=-.20, scale=1., tow=1.6, cylinders='88'):
    g = Model(name, coat, crew=7)
    zc = .30
    h = cross(g, zc, half, side, .34 * scale, .25, .20)
    h.props['stow'] = [0, 0, .34, 0, 0, 0]
    h.lathe([(0, base * 1.35), (.05, base * 1.35), (.07, base), (.55 * Z / 1.6, base * .66), (.58 * Z / 1.6, base * .78), (.64 * Z / 1.6, base * .78)], 16, 'paint', at(0, 0, zc + .11, ry=-90))
    zt = zc + .11 + .64 * Z / 1.6
    with h.levels(3): h.box(-base * .8, base * .8, -base * .8, base * .8, zc + .1, zt + .1, 'paint', top=(.12, .12, .12, .12))
    for k in range(10): h.lathe([(0, .025), (.03, .02)], 5, 'steel', at(base * 1.18 * cos(k * tau / 10), base * 1.18 * sin(k * tau / 10), zc + .155, ry=-90), caps=(0, 1))
    t = g.part('turret', (0, 0, zt), 'hull')
    t.box(-.55, .45, -.34, .34, zt, zt + .09, 'paint', .02)
    for s in (-1, 1):
        t.prism([(-.60, zt + .08), (.40, zt + .08), (.34, zt + .22), (TX + .18, Z + .02), (TX + .08, Z + .14), (TX - .10, Z + .14), (TX - .20, Z + .04), (-.66, zt + .30)], s * .26, s * .31, 'paint')
        t.tube((TX, s * .24, Z), (TX, s * .36, Z), .085, 'steel', n=10)
    # laying gear and seats, both on the right as on the German gun; the fuze setter on the left
    t.box(-.40, .10, -.62, -.34, zt + .10, zt + .55, 'paint2', .025); t.handwheel((-.34, -.70, zt + .53), (0, -1, 0), .17, 'steel'); t.handwheel((.16, -.70, zt + .50), (0, -1, 0), .17, 'steel')
    for x in (-.62, .42): seat(t, (x, -.80, zt - .05), .16, 'leather', (x * .6, -.36, zt + .03))
    t.box(-.55, .55, -1.10, -.62, zt - .52, zt - .495, 'paint2'); t.box(-.62, -.28, .34, .60, zt + .10, zt + .50, 'paint2', .03)
    for q in (-.08, .08): t.lathe([(0, .05), (.14, .045)], 7, 'steel', at(-.45 + q, .47, zt + .50, ry=-90))
    t.lathe([(0, .11), (.05, .11)], 12, 'steel', at(-.15, -.62, zt + .44, rz=-90)); t.lathe([(0, .11), (.05, .11)], 12, 'steel', at(-.15, .60, zt + .30, rz=90))
    if cylinders == '88':                                       # two balancing springs under the barrel, pointing forward
        for s in (-1, 1): t.turned((.05, s * .13, Z - .46), (1.40, s * .13, Z - .34), [(0, .07), (.04, .095), (.94, .095), (.97, .06), (1, .05)], 'paint', 10)
    else:
        for s in (-1, 1): t.turned((.38, s * .22, zt + .12), (.05, s * .22, Z + .12), [(0, .05), (.05, .08), (.9, .08), (1, .05)], 'paint', 8)
    if shieldy:
        for s in (-1, 1): t.sheet([(.56, s * .20, zt), (.42, s * .90, zt), (.30, s * .95, Z + .10), (.36, s * .55, Z + .50), (.44, s * .20, Z + .50)], [(0, 1, 2, 3, 4) if s > 0 else (4, 3, 2, 1, 0)], .010, 'paint')
    e = g.part('gun', (TX, 0, Z), 'turret', arc=[-3, 85])
    k = muzzle - length
    e.box(k + .05, 1.05 * scale, -.15, .15, Z - .27, Z - .12, 'paint', .025); e.lathe([(k + .30, .075), (1.10 * scale, .075), (1.16 * scale, .055)], 9, 'paint', at(0, 0, Z - .20))
    e.lathe([(-.95, .07), (-.92, .095), (.80 * scale, .095), (.84 * scale, .075), (.95 * scale, .06)], 10, 'paint', at(0, 0, Z + .24)); e.box(-.80, -.50, -.12, .12, Z + .08, Z + .22, 'paint', .02); e.box(.35, .50, -.13, .13, Z + .08, Z + .22, 'paint', .02)
    e.box(k + .10, k + .70, .17, .30, Z - .10, Z - .06, 'paint2'); e.lathe([(0, .09), (.55, .09)], 8, 'paint2', at(k + .12, .27, Z + .06))          # loading tray and rammer
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.80, stow=[-.45, 0, 0, 0, 0, 0])
    barrel(b, 0, Z, prof, 'paint', bore, 16)
    b.box(k, k + .42, -.16, .16, Z - .17, Z + .17, 'paint', .035); b.box(k + .07, k + .30, -.20, .165, Z - .09, Z + .09, 'steel', .01); b.lathe([(-.004, bore * 1.5), (0, bore * 1.25)], 10, 'bore', at(k, 0, Z, rz=180))
    g.place('muzzle', (muzzle, 0, Z), parent='barrel')
    R = .46
    bogie(g, homes[0], (-half + .15, 0, 0), R, .92, tow, hitch=(-tow - .06, 0, R + .01), name='trail_a')
    bogie(g, homes[1], (half - .15, 0, 0), R, .92, name='trail_b')
    ammo(h, ((-2.6, 1.5, 15), (-2.9, 1.0, 5), (-3.2, -1.6, -20)), 'wood', (.98, .34, .24)); shells(h, -2.45, -1.25, 4, bore * 1.15, bore * 21, 200)
    crew(g, (-.34, -1.08, 90, zt - .495), (.16, -1.08, 90, zt - .495), (k - .30, .52), (k - .75, -.45), (-2.2, .9), (-2.6, -.6), (-3.2, 2.6, 0))
    return g


def flak18():
    return heavy('Flak88', mats.coats(mats.GREY, mats.BROWN, size=2.4, seed=7), 1.62, 3.55, 4.938, [(-1.10, .125), (-1.05, .145), (.95, .140), (1.0, .120), (2.20, .092), (2.24, .080), (3.44, .068), (3.46, .078), (3.55, .072)], .044).build('big')
def pl75(name='Flak75', rgb=(mats.POLISH_SAND, [(mats.POLISH, .40, 1.9), (mats.POLISH_BROWN, .30, 1.9)])):
    return heavy(name, stuffs(*rgb), 1.42, 2.65, 3.75, [(-.85, .105), (-.82, .120), (.70, .116), (.75, .098), (2.52, .058), (2.54, .068), (2.63, .068), (2.65, .060)], .0375, 2.55, 2.30, .46, scale=.9, cylinders='up', tow=1.5).build('big')
def k3():
    return heavy('Flak76', stuffs(mats.SOVIET, grease=(-.80, 1.95, .75)), 1.48, 3.05, 4.19, [(-.90, .110), (-.86, .126), (.80, .120), (.85, .100), (2.90, .058), (2.92, .070), (3.03, .070), (3.05, .062)], .038, 2.65, 2.40, .48, scale=.95, cylinders='up', tow=1.5).build('big')


def bofors40(name='Flak40', rgb=(mats.POLISH_SAND, [(mats.POLISH, .40, 1.6), (mats.POLISH_BROWN, .30, 1.6)])):
    """The 40 mm Bofors: it fires off its four-wheeled carriage, on jacks, with two arms let down at the sides."""
    g = Model(name, stuffs(*rgb), crew=7)
    zc, Z, R = .52, 1.28, .40
    h = g.part('hull')
    for q in (-1, 1):
        h.beam((q * .30, 0, zc), (q * 1.65, 0, zc), .26, .20, 'paint', .18, .15, ch=.015); foot(h, q * 1.32, 0, zc + .12, .15)
        h.tube((q * 1.62, -.72, R), (q * 1.62, .72, R), .04, 'steel', n=7); h.box(q * 1.62 - .10, q * 1.62 + .10, -.30, .30, R - .05, R + .16, 'paint', .02)
    h.lathe([(0, .52), (.06, .52), (.08, .44), (.22, .44)], 18, 'paint', at(0, 0, zc + .06, ry=-90))
    for s, n in ((1, 'l'), (-1, 'r')):
        a = g.part('arm_' + n, (0, s * .36, zc), 'hull', stow=[0, 0, 0, 0, 0, s * 80])
        a.beam((0, s * .30, zc), (0, s * 1.45, zc - .06), .16, .15, 'paint', .11, .10, ch=.012); foot(a, 0, s * 1.40, zc + .10, .15)
    h.beam((-1.72, 0, R + .06), (-2.95, 0, R + .10), .10, .10, 'paint', .07, .07); h.ring((-3.02, 0, R + .10), (0, 0, 1), .055, .02, 'steel', 10, 4)
    for s in (-1, 1): h.beam((-1.70, s * .30, R + .06), (-2.35, 0, R + .08), .05, .05, 'paint')
    t = g.part('turret', (0, 0, zc + .28), 'hull')
    t.lathe([(0, .72), (.03, .72)], 18, 'paint2', at(0, 0, zc + .28, ry=-90)); t.box(-1.25, -.40, -.62, .62, zc + .28, zc + .305, 'paint2')
    for s in (-1, 1):
        t.prism([(-.42, zc + .30), (.42, zc + .30), (.30, Z - .06), (.10, Z + .08), (-.10, Z + .08), (-.36, Z - .10)], s * .20, s * .24, 'paint'); t.tube((0, s * .18, Z), (0, s * .28, Z), .07, 'steel', n=10)
        seat(t, (-.42, s * .62, zc + .62), .16, 'leather', (-.20, s * .30, zc + .34)); t.handwheel((-.06, s * .60, zc + .92), (.8, 0, .6), .15, 'steel'); t.tube((-.06, s * .60, zc + .92), (.0, s * .24, zc + .56), .022, 'steel', n=6)
        t.box(-.10, .30, s * .46, s * .72, zc + .30, zc + .33, 'steel')                                           # foot rests
        t.beam((-1.22, s * .60, zc + .30), (-1.22, s * .60, zc + 1.05), .025, .025, 'steel')
    t.beam((-1.22, -.60, zc + 1.05), (-1.22, .60, zc + 1.05), .025, .025, 'steel')
    t.turned((.20, -.12, zc + .42), (.62, -.12, Z - .10), [(0, .05), (1, .05)], 'paint', 7); t.turned((.20, .12, zc + .42), (.62, .12, Z - .10), [(0, .05), (1, .05)], 'paint', 7)
    with t.levels(3): t.box(-1.24, -1.20, -.62, .62, zc + .98, zc + 1.06, 'steel'); t.prism([(-.42, zc + .30), (.42, zc + .30), (.12, Z + .08), (-.12, Z + .08)], -.24, .24, 'paint')
    e = g.part('gun', (0, 0, Z), 'turret', arc=[-5, 90])
    e.box(-.88, .40, -.12, .12, Z - .14, Z + .12, 'paint', .025); e.box(-.78, -.30, -.17, .13, Z - .10, Z + .05, 'paint', .02); e.lathe([(.40, .09), (.85, .085), (.88, .06)], 10, 'paint', at(0, 0, Z - .02))
    e.prism([(-.55, Z + .10), (-.22, Z + .10), (-.20, Z + .40), (-.26, Z + .46), (-.50, Z + .46), (-.56, Z + .40)], -.075, .075, 'steel')              # the loader into which clips are dropped
    for q in range(4): e.lathe([(0, .024), (.18, .023)], 6, 'brass', at(-.52, 0, Z + .47 + .0 * q + .0, rz=0) @ Matrix.Translation((0, (q - 1.5) * .036, .02)))
    for s in (-1, 1): e.beam((.12, s * .16, Z + .02), (.16, s * .42, Z + .26), .025, .025, 'steel'); ring_sight(e, .30, s * .42, Z + .40, .11); e.beam((-.20, s * .42, Z + .30), (.34, s * .42, Z + .28), .02, .02, 'steel')
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.20)
    barrel(b, 0, Z, [(.30, .055), (.95, .052), (.97, .072), (1.30, .072), (1.32, .046), (2.34, .032), (2.36, .034), (2.62, .066), (2.64, .062)], 'paint2', .030, 12)
    g.place('muzzle', (2.64, 0, Z), parent='barrel'); g.place('hitch', (-3.02, 0, R + .10), (-1, 0, 0), 'hull')
    for n, x in ((1, 1.62), (2, -1.62)):
        w = g.part(f'wheel_l{n}', (x, .80, R), 'hull'); tyre_wheel(w, R, .19, rim=.60, holes=6, cap=.05, four=True); g.copy(w, f'wheel_r{n}', (x, -.80, R), 180)
    ammo(h, ((-2.0, 1.45, 10), (-2.3, 1.1, 25), (-2.2, -1.4, -15)), 'paint2', (.48, .30, .34))
    crew(g, (-.42, .62, 0, zc + .62, 'seat'), (-.42, -.62, 0, zc + .62, 'seat'), (-.86, .40, -40, zc + .305), (-2.45, 1.75), (-2.4, -.95), (-3.3, .9), (-2.0, 2.9, 0), clips=('', '', 'Load'))
    return g.build('big')


def hotchkiss25():
    """25 mm Hotchkiss mle 1938: about 850 kg, barrel 1.50 m (60 calibres), curved magazine on top, -5 to +80 (remembered, not looked up; the mount is drawn from memory)."""
    g = Model('Flak25', stuffs(mats.FRENCH), crew=5)
    Z = 1.05
    h = g.part('hull', stow=[0, 0, .18, 0, 0, 0])
    for a in (180, 60, -60):
        d = V((cos(radians(a)), sin(radians(a)), 0)); h.beam(d * .15 + V((0, 0, .30)), d * 1.35 + V((0, 0, .20)), .16, .14, 'paint', .10, .10, ch=.012); foot(h, d.x * 1.30, d.y * 1.30, .28)
    h.lathe([(0, .42), (.06, .42), (.10, .30), (.26, .27)], 16, 'paint', at(0, 0, .22, ry=-90))
    t = g.part('turret', (0, 0, .48), 'hull')
    t.lathe([(0, .34), (.05, .34)], 14, 'paint2', at(0, 0, .48, ry=-90)); t.box(-1.05, -.25, -.16, .16, .50, .54, 'paint2')
    for s in (-1, 1): t.prism([(-.30, .52), (.28, .52), (.10, Z + .06), (-.12, Z + .06)], s * .13, s * .16, 'paint'); t.tube((0, s * .11, Z), (0, s * .19, Z), .05, 'steel', n=8)
    for y in (.38, -.38): seat(t, (-.62, y, .66), .15, 'leather', (-.40, y * .4, .54)); t.handwheel((-.25, y * 1.05, .97), (0, 1 if y > 0 else -1, 0), .13, 'steel', 3, 10); t.tube((-.20, y * .4, .88), (-.25, y * 1.05, .97), .018, 'steel', n=5); t.box(-.12, .20, y - .10, y + .10, .50, .53, 'steel')
    t.turned((.12, .0, .58), (.46, .0, Z - .10), [(0, .05), (1, .05)], 'paint', 7)
    e = g.part('gun', (0, 0, Z), 'turret', arc=[-5, 80])
    e.box(-.66, .34, -.07, .07, Z - .07, Z + .07, 'steel', .015); e.lathe([(.32, .055), (.62, .050), (.64, .036)], 10, 'steel', at(0, 0, Z)); e.lathe([(.36, .03), (.90, .03)], 7, 'steel', at(0, 0, Z - .085))
    e.sheet([(-.22 + .03 * k * k * .3, y, Z + .07 + .11 * k) for k in range(5) for y in (-.05, .05)] + [(-.02 + .03 * k * k * .3, y, Z + .07 + .11 * k) for k in range(5) for y in (-.05, .05)],
            [q for k in range(4) for q in ((2 * k, 2 * k + 2, 2 * k + 3, 2 * k + 1), (10 + 2 * k + 1, 10 + 2 * k + 3, 10 + 2 * k + 2, 10 + 2 * k), (2 * k + 1, 2 * k + 3, 12 + 2 * k + 1, 10 + 2 * k + 1), (10 + 2 * k, 12 + 2 * k, 2 * k + 2, 2 * k))], .004, 'steel')      # the curved magazine
    e.beam((-.05, -.10, Z + .05), (-.05, -.30, Z + .30), .025, .025, 'steel'); ring_sight(e, .10, -.30, Z + .42, .11); e.beam((-.30, -.30, Z + .28), (.14, -.30, Z + .28), .02, .02, 'steel')
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.12)
    b.lathe([(.34, .032), (1.55, .022), (1.56, .032), (1.62, .045), (1.80, .048), (1.80, .0125), (1.72, .0125)], 10, 'steel', at(0, 0, Z), caps=(1, 0)); g.place('muzzle', (1.80, 0, Z), parent='barrel')
    R, TR = .40, .74
    def draw(p):
        p.tube((0, -.66, R), (0, .66, R), .04, 'steel', n=7)
        for s in (-1, 1): p.beam((.35, s * .40, .44), (-1.50, s * .05, .48), .06, .07, 'paint'); p.beam((0, s * .42, R), (0, s * .42, .46), .06, .06, 'paint')
        p.tube((.35, -.42, .44), (.35, .42, .44), .03, 'paint', n=6); p.box(-1.62, -1.46, -.06, .06, .43, .53, 'paint', .012); p.ring((-1.69, 0, .48), (0, 0, 1), .05, .018, 'steel', 10, 4)
    trailer(g, (-3.3, -1.6, -20), (0, 0, 0), R, TR, .16, draw, lambda w: tyre_wheel(w, R, .16, rim=.62, holes=6, cap=.05), (-1.69, 0, .48))
    ammo(h, ((-1.5, -.9, 20), (-1.75, -.5, 35), (-1.2, 1.1, -25)))
    crew(g, (-.62, .38, 0, .66, 'seat'), (-.62, -.38, 0, .66, 'seat'), (.05, .80, -90), (-1.7, -.2), (-2.3, 1.2, 0), clips=('', '', 'LoadHigh'))
    return g.build('big')


def platform97():
    """75 mm wz. 97/25: the barrel, slipper and brake of the French field gun of 1897 on a turning platform. Poland had 76 of them in September 1939 (Polish Wikipedia); the State archive's
    captions call them half fixed, on a platform. No picture of the Polish pieces was to be had: drawn after fifteen photographs of the French platform of 1915, from which they descend, sizes read off the men in them.
    A frame of beams runs on a ring of rail over a shallow pit; the gun hangs high on a braced post in front, balanced by two round weights; behind stands a frame with the drum for the fuze ranges."""
    g = Model('Flak75Platform', stuffs(mats.POLISH), crew=7)
    h = g.part('hull'); D = .42                                 # height of the deck
    n = 20                                                      # the ring rail on its sleepers, and boards that hold the pit's edge
    h.ring((0, 0, .10), (0, 0, 1), 2.55, .05, 'steel', 28, 4)
    for k in range(n): a = tau * k / n; h.box(-.30, .30, -.09, .09, 0, .06, 'oldwood', M=at(2.55 * cos(a), 2.55 * sin(a), 0, rz=math.degrees(a)))
    h.lathe([(0, .55), (.06, .55), (.08, .30), (.26, .26)], 14, 'steel', at(0, 0, 0, ry=-90))
    t = g.part('turret', (0, 0, .26), 'hull')
    for s in (-1, 1):
        t.beam((-2.75, s * .42, D - .10), (2.30, s * .42, D - .10), .12, .16, 'paint'); t.beam((-2.60, s * .78, D - .04), (.70, s * .78, D - .04), .07, .07, 'paint')
        for x in (-2.45, 2.15): t.lathe([(-.04, .11), (.04, .11)], 10, 'steel', look((x, s * .56, .21), (x, s * 1.56, .21)))
        # the post: two uprights with braces before and behind
        t.beam((1.0, s * .40, D - .1), (.78, s * .27, 1.92), .10, .12, 'paint', .09, .10); t.beam((-1.35, s * .42, D), (.70, s * .29, 1.78), .08, .09, 'paint'); t.beam((2.15, s * .42, D), (.86, s * .29, 1.70), .07, .08, 'paint')
        t.beam((-.32, s * .37, 1.02), (1.0, s * .40, D), .05, .06, 'paint'); t.tube((.78, s * .20, 2.0), (.78, s * .36, 2.0), .07, 'steel', n=9); t.box(.70, .86, s * .22, s * .32, 1.86, 2.08, 'paint2', .01)
        seat(t, (-.02, s * .72, 1.16), .16, 'leather', (.22, s * .37, 1.05)); t.box(.18, .46, s * .56, s * .84, .82, .85, 'oldwood'); t.beam((.32, s * .40, .80), (.32, s * .82, .82), .05, .04, 'steel')
        t.handwheel((.34, s * .63, 1.49), (.9, 0, .4), .13, 'steel', 4, 12); t.tube((.34, s * .63, 1.49), (.62, s * .28, 1.60), .018, 'steel', n=5)
        # the frame behind
        t.beam((-2.60, s * .30, D), (-2.25, s * .16, 1.80), .07, .07, 'oldwood'); t.beam((-1.88, s * .30, D), (-2.25, s * .16, 1.80), .07, .07, 'oldwood'); t.beam((-2.44, s * .24, 1.02), (-2.06, s * .24, 1.02), .05, .05, 'oldwood')
    for x in (-2.75, -1.2, .2, 1.35, 2.30): t.beam((x, -.80 if x < 1 else -.45, D - .10), (x, .80 if x < 1 else .45, D - .10), .12, .10, 'paint')
    for k in range(9): t.box(-2.62 + .36 * k, -2.29 + .36 * k, -.82, .82, D - .02, D + .015, 'oldwoody')
    t.beam((.80, -.36, 1.30), (.80, .36, 1.30), .07, .08, 'paint'); t.lathe([(-.14, .27), (-.12, .29), (.12, .29), (.14, .27)], 14, 'steel', look((-2.25, 0, 1.82), (-2.25, 1, 1.82)))
    with t.levels(3):
        t.box(-2.75, 2.30, -.62, .62, D - .16, D + .02, 'paint'); t.beam((1.0, 0, D), (.78, 0, 1.95), .12, .62, 'paint', .10, .5); t.beam((-1.35, 0, D), (.70, 0, 1.78), .09, .66, 'paint'); t.beam((-2.24, 0, D), (-2.25, 0, 2.0), .40, .40, 'paint')
    with h.levels(3): h.box(-.12, .12, -2.62, 2.62, .02, .14, 'steel')
    Z = 2.0; e = g.part('gun', (.78, 0, Z - .06), 'turret', arc=[0, 70])
    e.prism([(-.13, Z - .06), (-.13, Z - .20), (-.07, Z - .29), (.07, Z - .29), (.13, Z - .20), (.13, Z - .06)], -.10, 1.75, 'paint', 'x'); e.box(-.10, 1.72, -.145, .145, Z - .085, Z - .06, 'steel')
    for s in (-1, 1):
        e.beam((.70, s * .17, Z - .12), (-.18, s * .46, Z - .16), .04, .05, 'steel'); e.lathe([(-.16, 0), (-.145, .07), (-.08, .14), (0, .16), (.08, .14), (.145, .07), (.16, 0)], 10, 'paint2', at(-.26, s * .48, Z - .17))      # weights
        ring_sight(e, .55, s * .55, Z + .06, .09)
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=1.10); q = .55
    barrel(b, 0, Z, [(x + q, r) for x, r in [(-.60, .12), (-.58, .135), (-.10, .135), (-.04, .118), (.62, .105), (.66, .090), (1.86, .066), (1.90, .078), (2.06, .078), (2.08, .070)]], 'paint', .0375, 14)
    b.lathe([(q - .62, .11), (q - .60, .13)], 12, 'steel', at(0, 0, Z)); b.beam((q - .63, 0, Z + .02), (q - .72, .10, Z + .10), .03, .035, 'steel'); b.box(q - .45, q + 1.0, -.10, .10, Z - .10, Z - .05, 'paint2')
    for s in (-1, 1): b.prism([(q + 1.84, Z - .02), (q + 2.02, Z - .02), (q + 2.03, Z - .13), (q + 1.85, Z - .13)], s * .035, s * .115, 'paint')
    g.place('muzzle', (q + 2.08, 0, Z), parent='barrel')
    for k in range(5): shell_up(t, -1.95 + .16 * k, .62 - .02 * (k % 2), D + .015)
    ammo(h, ((-3.0, 1.9, 35), (-3.4, 1.3, 20), (-2.9, -2.1, -35)), 'wood', (.80, .34, .26))
    crew(g, (-.02, .72, 0, 1.16, 'seat'), (-.02, -.72, 0, 1.16, 'seat'), (-.66, .30, -25, D + .015), (-1.55, -.45, 60, D + .015), (-2.0, 3.2, -60), (-3.4, -.6), (-3.2, 3.0, 0), clips=('', '', 'LoadUp'))
    return g.build('big')


def shell_up(p, x, y, z, r=.0375, l=.64):
    """A round standing on its base."""
    p.lathe([(0, r * 1.12), (.012, r * 1.12), (.35, r * 1.04), (.352, r)], 8, 'brass', at(x, y, z, ry=-90), caps=(1, 0)); p.lathe([(.352, r), (.46, r), (.56, r * .6), (l, r * .2)], 8, 'paint2', at(x, y, z, ry=-90), caps=(0, 1))


ALL = dict(platform97=platform97, hotchkiss25=hotchkiss25, flak30=flak30, flak36=flak36, flak18=flak18, pl75=pl75, k3=k3, bofors40=bofors40, bofors40uk=lambda: bofors40('Flak40British', (mats.BRITISH, None)))
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])
