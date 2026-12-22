"""Things ships have: the hull from its lines, decks, blocks of superstructure, turrets, guns, funnels, masts, boats, cranes, searchlights.
Metres; x forward, y to port, z up; the origin amidships on the waterline. Parts that move: turret_n (own arcs), gun_n, barrel_n; everything else is the part `hull`.
Levels as in ../allies/kit.py: core(3) and core(2) for main shapes, core(1) the usual, fine() for what is gone beyond the first level, last() for the plates of the furthest level."""
import os, sys, math; H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [p for p in (H, os.path.join(H, '..', 'allies')) if p not in sys.path]
from kit import *
import kit, sheet

FAR = {1: {'hull': 2300}, 2: {'hull': 560}, 3: {'hull': 150}}


def at(curve, x):
    """a value between the points of a curve [(x, value), ...], x falling or rising"""
    c = sorted(curve)
    if x <= c[0][0]: return c[0][1]
    for (a, p), (b, q) in zip(c, c[1:]):
        if x <= b: return p + (q - p) * (x - a) / (b - a)
    return c[-1][1]


class Hull:
    """deck: half breadth at the deck edge by x; water: the same at the waterline; sheer: height of the deck; draught; stem and stern: how the ends run: [(z, x), ...] from the keel up"""
    def __init__(s, deck, water, sheer, draught, stem, stern, n=26, bilge=.93):
        s.deck, s.water, s.sheer, s.draught, s.stem, s.stern, s.bilge = deck, water, sheer, draught, stem, stern, bilge
        s.x0, s.x1 = min(x for x, _ in deck), max(x for x, _ in deck); s.n = n

    def y(s, x, z):
        """half breadth at a height"""
        top, w, d = at(s.sheer, x), at(s.water, x), at(s.deck, x)
        if z >= 0: return w + (d - w) * min(1, z / top) ** 1.4
        t = -z / s.draught; full = w / max(w for _, w in s.water)                                   # the fuller the station, the squarer its bilge
        return w * max(0.0, 1 - t ** (1.4 + 7 * full * s.bilge)) ** (.9 - .45 * full)

    def end(s, x, z, k):
        """stations are bent to follow stem and stern: x at the height z of the station k (0 stern .. 1 bow)"""
        a, b = at(s.stern, z), at(s.stem, z); return a + (b - a) * k

    def make(s, m, ks=None, side='hull', boot=(-.6, .5), decks='deck', tier=1.0, skip_deck=()):
        ks = ks or [0, .012, .035, .07, .12, .18, .25, .33, .42, .5, .58, .67, .75, .82, .88, .93, .965, .988, 1.0]
        zs = lambda x: [-s.draught, -s.draught * .97, -s.draught * .80, -s.draught * .45, boot[0], boot[1], at(s.sheer, x) * .5, at(s.sheer, x)]
        mat = ['bottom', 'bottom', 'bottom', 'bottom', 'black', side, side]; R = []
        for k in ks:
            xm = s.x0 + (s.x1 - s.x0) * k; r = []
            for i, z in enumerate(zs(xm)): r.append((s.end(xm, z, k), 0.0 if i == 0 or (k in (0, 1) and z < boot[1]) else s.y(xm, z), z))
            R.append(r)
        for sd in (1, -1):
            for a, b in zip(R, R[1:]):
                for i, q in enumerate(mat):
                    with m.of(q), m.core(2):
                        p = [(a[i][0], sd * a[i][1], a[i][2]), (b[i][0], sd * b[i][1], b[i][2]), (b[i + 1][0], sd * b[i + 1][1], b[i + 1][2]), (a[i + 1][0], sd * a[i + 1][1], a[i + 1][2])]
                        ids = m.add(p); m.face(ids[::-1] if sd > 0 else ids, True)
        with m.core(2):
            for a, b in zip(R, R[1:]):
                xm = (a[-1][0] + b[-1][0]) / 2; q = decks if isinstance(decks, str) else next(d for lo, d in decks if xm >= lo)
                with m.of(q): m.quad((a[-1][0], -a[-1][1], a[-1][2]), (b[-1][0], -b[-1][1], b[-1][2]), (b[-1][0], b[-1][1], b[-1][2]), (a[-1][0], a[-1][1], a[-1][2]))
        s.R = R
        with m.of(side), m.core(1):                                      # flat stern, if it has one
            for e, f in ((R[0], False), (R[-1], True)):
                pts = [(p[0], p[1], p[2]) for p in e if p[1] > .05]
                if len(pts) > 1: m.poly((pts + [(x, -y, z) for x, y, z in pts[::-1]])[::-1], flip=f)
        return s

    def distant(s, m, boxes, masts=(), more=(), side='hull', deck='deck', upper='paint', far=(), ks2=(0, .035, .12, .25, .42, .58, .75, .88, .965, 1.0), ks3=(0, .11, .32, .70, .90, 1.0)):
        """levels 2 and 3, made by hand so that masts, funnels and turrets stay in the outline. boxes: (x0, x1, half width, z0, z1[, half width at the top[, material]]) for both;
        far: boxes for level 3 alone; masts: (x, z0, z1, thickness) for both; more(m): what else level 2 has"""
        for level, ks in ((2, ks2), (3, ks3)):
            P = []
            for k in ks:
                x = s.x0 + (s.x1 - s.x0) * k; z = at(s.sheer, x); P.append((s.end(x, -.5, k), at(s.water, x) if 0 < k < 1 else 0.0, s.end(x, z, k), at(s.deck, x), z))
            with m.last(level):
                for a, b in zip(P, P[1:]):
                    with m.of(side):
                        m.quad((b[0], b[1], -.5), (a[0], a[1], -.5), (a[2], a[3], a[4]), (b[2], b[3], b[4])); m.quad((a[0], -a[1], -.5), (b[0], -b[1], -.5), (b[2], -b[3], b[4]), (a[2], -a[3], a[4]))
                    with m.of(deck if isinstance(deck, str) else deck(a[0])): m.quad((a[2], -a[3], a[4]), (b[2], -b[3], b[4]), (b[2], b[3], b[4]), (a[2], a[3], a[4]))
                with m.of(upper):
                    for x0, x1, w, z0, z1, *t in list(boxes) + (list(far) if level == 3 else []):
                        u = t[0] if t else w; y = t[2] if len(t) > 2 else 0.0
                        with m.of(t[1] if len(t) > 1 else None): m.hexa([(x0, y - w, z0), (x1, y - w, z0), (x1, y + w, z0), (x0, y + w, z0)], [(x0, y - u, z1), (x1, y - u, z1), (x1, y + u, z1), (x0, y + u, z1)], False)
                    for x, z0, z1, r in masts:                           # crossed plates, seen from everywhere
                        for d in ((r, 0), (0, r)): p = [(x - d[0], -d[1], z0), (x + d[0], d[1], z0), (x + d[0] * .4, d[1] * .4, z1), (x - d[0] * .4, -d[1] * .4, z1)]; o = V((d[1], -d[0], 0)).normalized() * .05; m.poly([V(e) + o for e in p]); m.poly([V(e) - o for e in p[::-1]])
                    if level == 2 and more: more(m)

    def keel(s, m, screws, rudder, r=1.9):
        """bilge keels, shafts, screws (x, y, z) and the rudder (x0, x1, z0, z1)"""
        with m.of('bottom'): m.box(rudder[0], rudder[1], -.18, .18, rudder[2], rudder[3])
        for x, y, z in screws:
            with m.of('brass'):
                for i in range(3):
                    a = TAU * i / 3 + .3; c, d = math.cos(a), math.sin(a); p = [(x, y, z), (x + .15, y + c * r * .5 - d * r * .3, z + d * r * .5 + c * r * .3), (x, y + c * r, z + d * r), (x - .15, y + c * r * .5 + d * r * .3, z + d * r * .5 - c * r * .3)]
                    m.poly(p); m.poly(p[::-1])
            with m.of('bottom'): m.tube([(x - .3, y, z), (x + 11, y * .86, z + .5)], .28, 5)


def block(m, half, z0, z1, lean=0.0, mat='paint', roof='deck', core=2, bottom=False, shut=False):
    """a deck house: half its plan from bow to stern (port side), upright or leaning in"""
    lo = [(x, y, z0) for x, y in half] + [(x, -y, z0) for x, y in half[::-1] if y > 1e-6]; c = sum(p[0] for p in lo) / len(lo)
    hi = [(c + (x - c) * (1 - lean / max(1, abs(x - c))) if abs(x - c) > 1e-6 else x, y * (1 - lean / max(1.0, abs(y))) if y else 0.0, z1) for x, y, _ in lo]
    with m.core(core):
        a, b = m.add(lo), m.add(hi); n = len(lo)
        with m.of(mat):
            for i in range(n): j = (i + 1) % n; m.face([a[i], a[j], b[j], b[i]])
        with m.of(roof): m.face(m.add(hi))
        if bottom:
            with m.of(mat): m.face(m.add(lo)[::-1])


def rect(x0, x1, w, cut=0.0): return [(x1, w - cut), (x1 - cut, w), (x0 + cut, w), (x0, w - cut)] if cut else [(x1, w), (x0, w)]


def oval(x0, x1, w, n=8): c, a = (x0 + x1) / 2, (x1 - x0) / 2; return [(c + a * math.cos(math.pi * i / n), w * math.sin(math.pi * i / n)) for i in range(n + 1)]


def bulwark(m, half, z, h, mat='paint', t=.12, core=1):
    """a low wall round a platform, seen from both sides"""
    p = [(x, y) for x, y in half] + [(x, -y) for x, y in half[::-1] if y > 1e-6]; n = len(p); c = sum(x for x, _ in p) / n
    q = [(x - math.copysign(min(t, abs(x - c)), x - c), y - math.copysign(min(t, abs(y)), y)) for x, y in p]
    with m.of(mat), m.core(core):
        for i in range(n):
            (x0, y0), (x1, y1), (u0, v0), (u1, v1) = p[i], p[(i + 1) % n], q[i], q[(i + 1) % n]
            m.quad((x0, y0, z), (x1, y1, z), (x1, y1, z + h), (x0, y0, z + h)); m.quad((u1, v1, z), (u0, v0, z), (u0, v0, z + h), (u1, v1, z + h)); m.quad((x0, y0, z + h), (x1, y1, z + h), (u1, v1, z + h), (u0, v0, z + h))


def deckhouse(m, half, z0, z1, wall=1.1, **k):
    """a platform with its floor hanging out over what is below, and a wall round it"""
    block(m, half, z0, z0 + .25, bottom=True, **k); bulwark(m, half, z0 + .25, wall)


def funnel(m, x, z0, z1, a, b, casing=None, cap='black', n=14, rake=0.0):
    """an oval funnel, a along and b across; casing: (height, how much wider) of the lower mantle"""
    e = lambda z, k=1.0, d=0.0: [(x - rake * (z - z0) + (a * k + d) * math.cos(TAU * i / n), (b * k + d) * math.sin(TAU * i / n), z) for i in range(n)]
    with m.core(2):
        if casing: m.loft([e(z0, 1, casing[1]), e(casing[0], 1, casing[1]), e(casing[0] + .3, 1, .02)], (False, False)); z0_ = casing[0] + .2
        else: z0_ = z0
        m.loft([e(z0_), e(z1 - 1.0)], (False, False))
        with m.of(cap): m.loft([e(z1 - 1.0, 1, .06), e(z1, 1, .06)], (False, False))
    with m.of(cap): m.loft([e(z1, 1, .06), e(z1, 1, -.18), e(z1 - .5, 1, -.18)], (False, False), False)
    with m.of('dark'), m.core(2): m.poly([(p, q, z1 - .5) for p, q, _ in e(z1, 1, -.18)])
    for k in range(1, 4):
        z = z0_ + (z1 - 1.2 - z0_) * k / 4
        with m.fine(): m.loft([e(z, 1, .05), e(z + .16, 1, .05)], (False, False))


def pipe(m, p, r=.12, n=5, mat='paint'):
    with m.of(mat): m.tube(p, r, n)


def mast(m, x, z0, z1, r0, r1, y=0.0, n=8, mat='paint', rake=0.0, core=2):
    with m.of(mat), m.core(core): m.tube([(x, y, z0), (x - rake * (z1 - z0), y, z1)], [r0, r1], n)


def yard(m, x, z, w, r=.10, mat='paint'):
    with m.of(mat): m.tube([(x, -w / 2, z), (x, w / 2, z)], r, 4)


def stay(m, a, b, r=.03):
    with m.of('black'), m.fine(): m.tube([a, b], r, 3, False)


def light(m, x, y, z, r=.55, rz=0.0):
    """a searchlight on its foot"""
    with m.at((x, y, z), rz=rz):
        m.cyl(r * .35, 0, r * .8, 6)
        with m.at((0, 0, r * 1.7)):
            with m.of('steel'): m.lathe([(0, -r * .8), (r * .8, -r * .6), (r, r * .1), (r, r * .8)], 9, 'x', caps=False)
            with m.of('glass'): m.lathe([(r * .98, r * .74), (0, r * .74)], 9, 'x', caps=False)


def boat(m, x, y, z, l=8.0, w=2.2, h=1.1, cover='canvas', hull='white', yaw=0.0, chocks=True):
    """a ship's boat under its cover"""
    with m.at((x, y, z), rz=yaw):
        n = [(-.5, .55), (-.34, .90), (0, 1.0), (.28, .86), (.44, .42), (.5, .04)]; R = lambda k, zz, s=1.0: [(l * p * s, w / 2 * q * k, zz) for p, q in n] + [(l * p * s, -w / 2 * q * k, zz) for p, q in n[::-1]]
        with m.of(hull), m.core(1): m.loft([R(.30, 0, .90)[::-1], R(.92, h * .55)[::-1], R(1.0, h)[::-1]], (True, False))
        with m.of(cover), m.core(1):
            a, b = m.add(R(1.0, h)[::-1]), m.add(R(.25, h * 1.30, .96)[::-1]); k = len(a)
            for i in range(k): j = (i + 1) % k; m.face([a[i], a[j], b[j], b[i]], True)
            m.face(b)
        if chocks:
            with m.of('paint'):
                for q in (-.25, .25): m.box(l * q - .1, l * q + .1, -w * .4, w * .4, -.35, .12, False)


def davits(m, x, y, z, l, h=3.0, out=1.6):
    for q in (-.32, .32):
        with m.of('paint'): m.tube([(x + l * q, y, z), (x + l * q, y + math.copysign(.2, y), z + h * .75), (x + l * q, y + math.copysign(out * .6, y), z + h), (x + l * q, y + math.copysign(out, y), z + h * .95)], .10, 4)


def crane(m, x, y, z, h, reach, yaw):
    with m.at((x, y, z), rz=yaw):
        m.cyl(.45, 0, h * .55, 8)
        for a, b in (((0, 0, h * .30), (reach, 0, h)), ((0, 0, h * .55), (reach * .5, 0, h * .72))): m.tube([a, b], .16, 4)
        with m.of('black'), m.fine(): m.tube([(reach, 0, h), (reach, 0, h * .45)], .04, 3)


def bollards(m, places, z):
    for x, y in places:
        for d in (-.35, .35):
            with m.at((x + d, y, z(x) if callable(z) else z)), m.of('black'), m.fine(): m.cyl(.16, 0, .5, 6)


def anchor(m, x, y, z, s=1.0, side=1):
    with m.at((x, y, z)), m.of('black'), m.fine():
        m.box(-.18 * s, .18 * s, -.12 if side > 0 else -.25, .25 if side > 0 else .12, -1.2 * s, .8 * s); m.box(-.9 * s, .9 * s, -.12 if side > 0 else -.25, .25 if side > 0 else .12, -1.3 * s, -.9 * s)


def winches(m, places, z):
    for x, y in places:
        with m.at((x, y, z)):
            with m.of('steel'), m.fine(): m.cyl(.55, 0, .7, 9); m.cyl(.75, .7, .95, 9)


def round_turret(M, n, x, z, r, h, plan, guns, arc, up=(-6, 30), roof=None, bearing=0.0, y=0.0, sight=True, recoil=.9, gun_z=None, face=None):
    """an armoured turret on its barbette. plan: half its outline about the middle of the ring, front to rear; guns: (y of each, length from the trunnion, calibre, trunnion x)
    bearing: where it points at rest, 180 for the after ones"""
    s = '' if n == 1 else f'_{n}'; T = f'turret{s}'; turn = math.radians(bearing); t = M.part(T, (x, y, z), 'hull', arc=list(arc), turn=turn); gz = z + (gun_z or h * .52)
    ys, L, cal, tx = guns
    with t.at((x, y, z), rz=bearing):
        with t.core(1): t.lathe([(r, -.4), (r, .05)], 18, caps=False)
        lo = [(p, q, 0.0) for p, q in plan]; hi = [(p * .95 if p > 0 else p * .97, q * .95, h) for p, q in plan]; full = lambda k: k + [(p, -q, v) for p, q, v in k[::-1] if q > 1e-6]
        with t.core(2):
            a, b = t.add(full(lo)), t.add(full(hi)); k = len(a)
            for i in range(k): j = (i + 1) % k; t.face([a[i], a[j], b[j], b[i]], len(plan) > 6)
            with t.of(roof or 'paint'): t.face(t.add([(p * .93, q * .93, v + .12) for p, q, v in full(hi)]))
            c = t.add([(p * .93, q * .93, v + .12) for p, q, v in full(hi)])
            for i in range(k): j = (i + 1) % k; t.face([b[i], b[j], c[j], c[i]])
        if sight:
            for q in (r * .45, -r * .45):
                with t.at((-r * .1, q, h + .1)): t.box(-.35, .35, -.25, .25, 0, .45, False, .06)
        with t.at((-r * .55, 0, h + .1)): t.lathe([(.5, 0), (.45, .35), (0, .4)], 8)
    c, d = math.cos(turn), math.sin(turn); o = (x + tx * c, y + tx * d, gz); G = M.part(f'gun{s}', o, T, arc=list(up), turn=turn); B = M.part(f'barrel{s}', o, f'gun{s}', recoil=recoil, turn=turn)
    with G.at(o, rz=bearing):
        for q in ys:
            with G.at((0, q, 0)): G.lathe([(cal * 2.6, 0), (cal * 2.4, L * .10), (cal * 1.75, L * .11)], 9, 'x', caps=False)
    with B.at(o, rz=bearing):
        for q in ys:
            with B.at((0, q, 0)):
                with B.core(2): B.lathe([(cal * 1.55, L * .05), (cal * 1.45, L * .35), (cal * 1.05, L * .60), (cal * .80, L * .97), (cal * .92, L)], 8, 'x', caps=False)
                with B.of('dark'): B.lathe([(cal * .92, L), (cal * .5, L), (0, L - .05)], 8, 'x', caps=False)
    for i, q in enumerate(ys): M.place(f'muzzle{s}' if i == 0 else f'muzzle{s}_{chr(97 + i)}', (o[0] + L * c - q * d, o[1] + L * d + q * c, gz), f'barrel{s}', turn)
    return t


def flak(M, n, x, y, z, bearing=0.0, cal=.105, L=5.0, shield=True, twin=False, arc=(-150, 150), r=1.2, up=(-8, 80)):
    """an open gun mount: pedestal, shield, barrel; it turns and lifts"""
    s = '' if n == 1 else f'_{n}'; T = f'turret{s}'; turn = math.radians(bearing); t = M.part(T, (x, y, z), 'hull', arc=list(arc), turn=turn); c, d = math.cos(turn), math.sin(turn); hz = z + max(1.0, L * .33)
    with t.at((x, y, z), rz=bearing):
        with t.core(1): t.lathe([(r, 0), (r, .12), (r * .45, .25), (r * .32, hz - z)], 9, caps=False)
        t.box(-r * .5, r * .3, -r * .35, r * .35, hz - z - .25, hz - z + .25)
        if shield:
            with t.core(2):
                w = r * 1.0; p = [(r * .75, -w * .55), (r * .75, w * .55), (r * .15, w), (-r * .5, w)]
                for a, b in (((r * .75, -w * .6), (r * .75, w * .6)), ((r * .75, w * .6), (-r * .35, w)), ((-r * .35, -w), (r * .75, -w * .6))):
                    q = [(a[0], a[1], hz - z - .7), (b[0], b[1], hz - z - .7), (b[0] - .15, b[1] * .95, hz - z + 1.0), (a[0] - .15, a[1] * .95, hz - z + 1.0)]; t.poly(q); t.poly([(e - .05, f * .98, g) for e, f, g in q[::-1]])
    o = (x, y, hz); G = M.part(f'gun{s}', o, T, arc=list(up), turn=turn)
    with G.at(o, rz=bearing):
        for q in ((-.35, .35) if twin else (0,)):
            with G.at((0, q, 0)), G.core(1): G.lathe([(cal * 1.6, -L * .12), (cal * 1.5, L * .3), (cal * .95, L * .45), (cal * .75, L)], 7, 'x', caps=False)
    M.place(f'muzzle{s}', (x + L * c, y + L * d, hz), f'gun{s}', turn); return t


def tube2(m, x, y, z, bearing, L, r, n=3):
    """a gun barrel or boom for level 2"""
    c, d = math.cos(math.radians(bearing)), math.sin(math.radians(bearing)); m.tube([(x, y, z), (x + L * c, y + L * d, z)], r, n, False)


def quota(M, big):
    """how many triangles each part may have on the far levels: turrets large (big) and small ones"""
    M.FAR = FAR; M.kind, M.ground = 'ship', False
    for n in M.parts:
        if n == 'hull': continue
        b = n.split('_')[1:] in big or (n.split('_') + ['1'])[1] in big; k = n.split('_')[0]
        for l, v in ({1: 90, 2: 26} if b else {1: 26, 2: 6}).items(): M.most[(n, l)] = {'turret': v, 'gun': v // 3 if b else v // 2, 'barrel': v // 2}.get(k, v)


def done(M, length, size=2048):
    """--look: pictures of the shape; else bake and export into out/assets/ships"""
    if getattr(M, 'ship', None) and '_' not in M.name:                      # her outline on the water from stem to stern, closer together at the ends: foam lies along it (shaders/navy_sea.frag)
        for i in range(12):
            u = .5 - .5 * math.cos(math.pi * i / 11); x = length * (.5 - u); w = 0.0
            try: w = abs(M.ship.width(x, 0.0) or 0)
            except (ValueError, IndexError, ZeroDivisionError): pass
            M.place(f'line_{i}', (x, w, 0))
    M.build(); print('TRIANGLES', M.name, M.triangles(), {k: m.triangles() for k, m in M.parts.items()})
    if '--look' in sys.argv: return look(M, length)
    sys.path.insert(0, os.path.join(H, '..'))
    from common import finish, parts
    if not bpy.context.scene.world: bpy.context.scene.world = bpy.data.worlds.new('world')
    kind = M.kind if M.kind in parts.LIMITS else 'big'
    M.root['kind'] = kind; finish([M.name], 'ships', kind=kind, size=min(size, 256 if '_' in M.name else 1024 if length > 60 else 512), far=256, ground=False)


def look(M, L, out='shots/assets'):
    """five views of the shape with its materials on a grey sea"""
    os.makedirs(out, exist_ok=True); sheet.stage(); s = bpy.context.scene; s.cycles.samples = 32
    g = bpy.data.objects['ground']; g.scale = (20, 20, 1); m = bpy.data.materials['ground'].node_tree.nodes['Principled BSDF']; m.inputs[0].default_value = (.045, .075, .085, 1); m.inputs['Roughness'].default_value = .35
    for k in (1, 2, 3):
        for o in M.levels[k].objects: o.hide_render = True
    f = []
    for n, t, d, w, o in (('a', (0, 0, 5), (1, .8, .55), L * 1.1, False), ('b', (0, 0, 5), (-1, -.8, .75), L * 1.1, False), ('side', (0, 0, L * .09), (0, 1, .0001), L * 1.06, True), ('top', (0, 0, 0), (0, .001, 1), L * 1.06, True)):
        p = os.path.abspath(f'{out}/{M.name}_{n}.png'); sheet.shoot(p, t, d, w, o, res=(1500, 700)); f.append(p)
    sheet.join(f, os.path.abspath(f'{out}/{M.name}.png'), 1)
