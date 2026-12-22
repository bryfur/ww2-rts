# Parts of harbours and shipyards, joined along the water's edge by the map (data/map/harbours.tsv). Origin in the middle on the paving (z = 0), x along the edge, the water towards -y; walls go 12 m down.
# What floats (FloatingDock, CraneFloat, Buoy) and what stands in a river (LandingStage) has z = 0 at the water. NAME_1 stands, NAME_Ruin_1 is blown up or burnt, NAME_Fallen_1 is a crane lying down.
# Sources
#  GrainSilo: zabytek.pl, grain elevator in Gdynia (1935-37): 66 x 21 m, tower of eleven storeys 41 m high in the middle, wings of nine, clinker at the foot under the roof of the ramps, the rest concrete slabs,
#    east wing with 7 rows of 8 windows, the silo wing with five pilasters and small strip windows, tower glazed over its full height, top storeys set back.
#  Lighthouse_1: Neufahrwasser (Danzig, 1893): octagonal brick tower, slightly tapering, 27.3 m (pomorskie.travel, zabytek.pl).
#  Quay cranes: electric ones of 2.5 to 3 t with 10 m reach about 1900 (EconBiz, harbour of Hamburg); of the 1930s larger, half portals along the sheds (Kranfuehrer 13, Hafenmuseum Hamburg).
#  Gdynia in 1939: 11 km of quays, 273,000 m2 of sheds.
#  Guessed: all other sizes and all details, after what photographs of the time commonly show.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from works import *
from sacred import around
CRANE, IRON, PAVE, CON = (.105, .118, .105), (.06, .058, .055), ('fieldstone', .80), ('plaster', (.62, .61, .58)); DOWN, HOLE, BURNT, GG, GREEN = 12.0, (.016, .020, .022), (.035, .028, .024), ('gable', 'gable'), (.62, .74, .62)
def fine(l, m, near, far): m.shadow(rays=near if l < 2 else far, dirt=0); return m
def tilted(m, o, at, turn=0.0, tilt=0.0):                                # puts a mesh lying over by `tilt` about its x axis, then turned
    c, s = math.cos(tilt), math.sin(tilt); q = Mesh(o.page); f = lambda p: (p[0], p[1] * c - p[2] * s, p[1] * s + p[2] * c); q.tri = [tuple((f(p), f(n), uv, col) for p, n, uv, col in t) for t in o.tri]; m.put(q, turn, at)
def bollard(m, l, x, y, z=0.0):
    if l == 0: m.pole((x, y, z), (x, y, z + .42), .17, .15, 7, 'flat', IRON); m.pole((x, y, z + .42), (x, y, z + .56), .26, .24, 7, 'flat', IRON)
    elif l == 1: m.box(x - .18, y - .18, z, x + .18, y + .18, z + .55, 'flat', IRON)
def track(m, l, x0, x1, y, gauge=1.435):
    if l < 2: [m.box(x0, y + s * gauge / 2 - .05, 0, x1, y + s * gauge / 2 + .05, .06, 'flat', (.12, .10, .085), sides='fb') for s in (-1, 1)]
def quay(l, what='stone', ruin=False):                                  # 24 x 10
    m = Mesh(1); m.coarse = l > 1; L, D = 12.0, 5.0; r = random.Random(5); mat, t = ('ashlar', .82) if what == 'stone' else CON
    if ruin:                                                            # the edge has slid into the water in the middle
        n = (12, 8, 4, 2)[l]; E = [-D + max(0, 6.5 * math.exp(-((-L + 2 * L * i / n) / 5) ** 2) * r.uniform(.7, 1.15) - .5) for i in range(n + 1)]; E[0] = E[-1] = -D
        for i in range(n):
            x0, x1 = -L + 2 * L * i / n, -L + 2 * L * (i + 1) / n; m.poly([(x0, E[i], 0), (x1, E[i + 1], 0), (x1, D, 0), (x0, D, 0)], *PAVE, plain=l > 2); m.poly([(x0, E[i] - (E[i] + D) * .5, -DOWN), (x1, E[i + 1] - (E[i + 1] + D) * .5, -DOWN), (x1, E[i + 1], 0), (x0, E[i], 0)], 'dirt', .7, plain=l > 2)
        if l < 3: s = Mesh(1); rubble(s, l, 5.5, 2.6, 1.9, 8, mat, .8, 40); m.put(s, 0, (0, -3.6, -2.6))
        track(m, l, -L, -6.5, -3.2); track(m, l, 6.5, L, -3.2); return fine(l, m, 16, 8)
    m.poly([(-L, -D, -DOWN), (L, -D, -DOWN), (L, -D, -.4), (-L, -D, -.4)] if l < 3 else [(-L, -D, -DOWN), (L, -D, -DOWN), (L, -D, 0), (-L, -D, 0)], mat, t, 0, plain=l > 2)
    if l < 3: m.box(-L, -D - .12, -.45, L, -D + .75, .06, 'ashlar', 1.05, sides='fb', bottom=l == 0)          # coping
    e = -D + (.75 if l < 3 else 0); m.poly([(-L, e, 0), (L, e, 0), (L, D, 0), (-L, D, 0)], *PAVE, plain=l > 2)
    if l < 2:
        for x in (-8, 0, 8): bollard(m, l, x, -D + .38)
        for x in (-10, -5, 5, 10): m.box(x - .16, -D - .34, -5.5, x + .16, -D - .1, -.3, 'boards', .5, top='boards', grain=True, sides='flr')         # fenders
        [m.box(-L, y - .05, 0, L, y + .05, .05, 'flat', (.12, .10, .085), sides='fb') for y in (-3.6, 2.4)]; track(m, l, -L, L, -1.9); track(m, l, -L, L, .9)
    if l == 0: [m.box(2.2 + s * .22, -D - .2, -5.0, 2.26 + s * .22, -D - .14, 0, 'flat', IRON, top=False) for s in (-1, 1)]; [m.box(1.98, -D - .2, z, 2.48, -D - .15, z + .04, 'flat', IRON) for z in np.arange(-4.8, -.2, .4)]
    return fine(l, m, 20, 8)
def quayend(l):                                                         # 10 x 10, water in front (-y) and at the right (+x)
    m = Mesh(1); m.coarse = l > 1; m.box(-5, -5, -DOWN, 5, 5, 0, 'ashlar', .82, top='fieldstone', sides='fr', plain=l > 2)
    if l < 3: m.box(-5, -5.12, -.45, 5.12, -4.25, .06, 'ashlar', 1.05); m.box(4.25, -4.25, -.45, 5.12, 5, .06, 'ashlar', 1.05, sides='lrb')
    bollard(m, l, 4.0, -4.0); bollard(m, l, 4.68, 2); return fine(l, m, 16, 8)
def timber(l, W=8.0, both=False, ruin=False):                            # wharf of timber or jetty, 24 long, on piles
    m = Mesh(0); m.coarse = l > 1; L, h = 12.0, W / 2; r = random.Random(7 + both); Y = [-h + .4, 0, h - .4] if l < 2 else [-h + .4, h - .4]
    for x in np.linspace(-11, 11, (8, 6, 4, 2)[l]):
        gone = ruin and abs(x) < 7
        for y in Y: m.pole((x + (r.uniform(-.5, .5) if gone else 0), y, -DOWN), (x, y, -.35 if not gone else -r.uniform(1.6, 4.0)), .2, .19, (7, 5, 4, 3)[l], 'boards', .48, cap=gone)
        if l < 2 and not gone: m.beam((x, -h, -.42), (x, h, -.42), .28, .3, 'boards', .55); m.beam((x, -h + .4, -3.6), (x, h - .4, -.7), .12, .2, 'boards', .5, ends=False, up=(1, 0, 0))
    for a, b in (((-L, L),) if not ruin else ((-L, -6.6), (7.2, L))): m.box(a, -h, -.26, b, h, 0, 'boards', .82, bottom=l < 2, plain=l > 2)
    if ruin and l < 3:
        for i in range((14, 8, 4)[l]): x, y, a, q, z = r.uniform(-7, 7), r.uniform(-h, h), r.uniform(0, 3), r.uniform(1.5, 3), r.uniform(-.4, .8) - 2.4; m.beam((x - q * math.cos(a), y - q * math.sin(a), z), (x + q * math.cos(a), y + q * math.sin(a), z + r.uniform(-.4, .9)), .3, .08, 'boards', .5, ends=False)
    if l < 2 and not ruin: S = (-1, 1) if both else (-1,); [bollard(m, l, x, s * (h - .3)) for x in (-9, 0, 9) for s in S]; [m.box(-L, s * h - .1, 0, L, s * h + .1, .2, 'boards', .7, sides='fb') for s in S]
    return fine(l, m, 16, 8)
def mole(l, ruin=False):                                                # 24 x 12, parapet towards the sea (+y)
    m = Mesh(1); m.coarse = l > 1; L = 12.0; P = [(-6, 0), (3.2, 0), (3.2, 2.0), (4.7, 2.0), (6.6, -3.0), (8.0, -DOWN)] if not ruin else [(-6, 0), (-1, -.4), (2.4, -1.8), (6.2, -4.0), (8.0, -DOWN)]
    m.poly([(-L, -6.6, -DOWN), (L, -6.6, -DOWN), (L, -6, 0), (-L, -6, 0)], 'ashlar', .84, plain=l > 2)
    for (y0, z0), (y1, z1) in zip(P, P[1:]): m.poly([(-L, y0, z0), (L, y0, z0), (L, y1, z1), (-L, y1, z1)], *(PAVE if z0 == z1 == 0 else ('ashlar', .92)), plain=l > 2)
    if l < 3 and not ruin: bollard(m, l, -7, -5.5); bollard(m, l, 7, -5.5)
    if l < 3: s = Mesh(1); rubble(s, l, 12, 1.6, 2.0, 12, 'ashlar', .72, 46); m.put(s, 0, (0, 8.0, -3.4))
    if ruin and l < 3: s = Mesh(1); rubble(s, l, 8, 3, 1.6, 13, 'ashlar', .85, 40); m.put(s, 0, (0, 2, -1.2))
    return fine(l, m, 16, 8)
def molehead(l):
    m = Mesh(1); m.coarse = l > 1; n = (16, 12, 8, 6)[l]; m.pole((0, 0, -DOWN), (0, 0, 0), 9.2, 8.0, n, 'ashlar', .86, cap=False, plain=l > 2); m.poly([(8 * math.cos(6.283 * i / n), 8 * math.sin(6.283 * i / n), 0) for i in range(n)], *PAVE, plain=l > 2)
    if l < 3:
        k = n // 2; A = [math.pi * (-.1 + 1.2 * i / k) for i in range(k + 1)]; q = lambda *c: m.poly([(r * math.cos(a), r * math.sin(a), z) for a, r, z in c], 'ashlar', 1.0)
        for a, b in zip(A, A[1:]): q((a, 7.9, 0), (b, 7.9, 0), (b, 7.9, 1.7), (a, 7.9, 1.7)); q((b, 7.0, 0), (a, 7.0, 0), (a, 7.0, 1.7), (b, 7.0, 1.7)); q((a, 7.0, 1.7), (a, 7.9, 1.7), (b, 7.9, 1.7), (b, 7.0, 1.7))
        s = Mesh(1); rubble(s, l, 11, 11, 1.2, 14, 'ashlar', .7, 50); m.put(s, 0, (0, 0, -3.6))
    for a in (-2.6, -1.57, -.5): bollard(m, l, 7.0 * math.cos(a), 7.0 * math.sin(a))
    return fine(l, m, 16, 8)
def breakwater(l):                                                      # loose stone, 24 x 18, its crown 2 m up
    m = Mesh(1); m.coarse = l > 1; r = random.Random(17); nx = (10, 7, 4, 2)[l]; Y = [-9, -5.5, -1.6, 1.6, 5.5, 9] if l < 3 else [-9, 0, 9]; Z = lambda y: 2.0 - 1.15 * max(0, abs(y) - 1.6)
    G = [[(-12 + 24 * i / nx, y + (r.uniform(-.7, .7) if 0 < j < len(Y) - 1 and l < 3 else 0), Z(y) + (r.uniform(-.45, .45) if l < 3 else 0)) for j, y in enumerate(Y)] for i in range(nx + 1)]; G[-1] = [(12, p[1], p[2]) for p in G[0]]
    for i in range(nx):
        for j in range(len(Y) - 1): q = [G[i][j], G[i + 1][j], G[i + 1][j + 1], G[i][j + 1]]; t = .78 * r.uniform(.85, 1.15); m.poly(q[:3], 'rubble', t, plain=l > 2); m.poly([q[0], q[2], q[3]], 'rubble', t, plain=l > 2)
    if l < 3: rubble(m, l, 11, 5, 2.6, 18, 'ashlar', .75, 90)
    return fine(l, m, 16, 8)
def lattice(m, l, a, b, wa, wb, col=CRANE, n=8, w=.16, up=(0, 0, 1)):     # a jib or mast: four corners that run together, with laths
    d = unit(sub(b, a)); s = unit(cross(d, up)); u = cross(s, d); C = lambda t, i, j: add(add(add(a, sub(b, a), t), s, i * (wa + (wb - wa) * t) / 2), u, j * (wa + (wb - wa) * t) / 2)
    if l > 1: return m.beam(a, b, (wa + wb) / 2 * .75, (wa + wb) / 2 * .75, 'flat', dim(col, .9), ends=False, up=up)
    [m.beam(C(0, i, j), C(1, i, j), w, w, 'flat', col, ends=False) for i in (-1, 1) for j in (-1, 1)]; k = n if l == 0 else max(2, n // 2)
    for q in range(k):
        t0, t1 = q / k, (q + 1) / k; f = 1 if q % 2 else -1
        for i in (-1, 1): m.beam(C(t0, i, -f), C(t1, i, f), w * .6, w * .6, 'flat', dim(col, .9), ends=False)
        for j in (-1, 1) if l == 0 else (1,): m.beam(C(t0, -f, j), C(t1, f, j), w * .6, w * .6, 'flat', dim(col, .9), ends=False)
def cranetop(m, l, z, reach=17.0, rise=19.0, turn=0.0, col=CRANE):        # the part that turns: house, jib, ballast; points to -y before `turn`
    q = Mesh(1); q.pole((0, 0, z), (0, 0, z + .5), 1.5, 1.5, (12, 8, 6, 4)[l], 'flat', IRON); w = House(q, l, 3.2, 5.6, z + 3.6, 'sheet', GREEN, 0, 0, .8, z + .5); w.walls(); q.poly([(-1.7, -2.1, z + 3.6), (1.7, -2.1, z + 3.6), (1.7, 3.7, z + 3.9), (-1.7, 3.7, z + 3.9)], 'felt', .9)
    w.cell('f', 0, z + 1.6, 2.4, 1.5, 'shop', 2); [w.cell(k, 0, z + 1.9, 1.5, 1.2, 'shop', 1) for k in 'lr']; q.box(-1.3, 3.6, z + .7, 1.3, 4.9, z + 2.6, 'flat', dim(col, .7))
    tip = (0, -2.0 - reach, z + 2.0 + rise); lattice(q, l, (0, -2.0, z + 1.4), tip, 1.7, .5, col, 9); top = (0, .6, z + 7.6)
    if l < 3: [q.beam((sx * 1.1, y, z + 3.6), top, .18, .18, 'flat', col, ends=False) for sx in (-1, 1) for y in (-1.4, 3.0)]; q.beam(top, (0, -2 - reach * .62, z + 2 + rise * .66), .12, .12, 'flat', col, ends=False)
    if l < 2: q.beam(tip, (0, tip[1], z * .35), .05, .05, 'flat', (.03, .03, .03), ends=False); q.box(-.18, tip[1] - .18, z * .35 - .6, .18, tip[1] + .18, z * .35, 'flat', IRON); q.beam(top, tip, .05, .05, 'flat', (.03, .03, .03), ends=False)
    m.put(q, turn)
def portal(m, l, x, y0, y1, z, col=CRANE, w=.55):
    c = (y0 + y1) / 2; Y = lambda y: c + (y - c) * .72; u = x * .62
    for sx in (-1, 1):
        for y in (y0, y1):
            m.beam((sx * x, y, .7), (sx * u, Y(y), z), w, w, 'flat', col, ends=False)
            if l < 2: m.box(sx * x - 1.0, y - .28, .05, sx * x + 1.0, y + .28, .8, 'flat', dim(col, .8))
        m.beam((sx * u, Y(y0), z), (sx * u, Y(y1), z), w, w * 1.3, 'flat', col)
    for y in (y0, y1): m.beam((-u, Y(y), z), (u, Y(y), z), w, w * 1.3, 'flat', col); m.beam((-x, y, 1.1), (x, y, 1.1), .3, .3, 'flat', col, ends=False) if l < 2 else None
def cranequay(l, state=''):                                             # portal on the rails of Quay (y = -3.6 and 2.4), house and jib turn above it
    m = Mesh(1); m.coarse = l > 1
    if state == 'Fallen': q = Mesh(1); portal(q, l, 4.2, -3.0, 3.0, 7.4, RUSTY); cranetop(q, l, 7.8, 17, 9, 1.45, RUSTY); tilted(m, q, (0, 1.0, 2.9), .15, math.radians(-84)); return fine(l, m, 10, 6)
    if state == 'Ruin': portal(m, l, 4.2, -3.6, 2.4, 7.4, RUSTY); m.box(-1.7, -2.8, 7.8, 1.6, 2.6, 9.4, 'flat', BURNT); lattice(m, l, (0, -2, 8.6), (3, -13, -2.4), 1.7, .5, RUSTY, 7); return fine(l, m, 10, 6)
    portal(m, l, 4.2, -3.6, 2.4, 7.4); q = Mesh(1); cranetop(q, l, 7.8, turn=.18); m.put(q, 0, (0, -.6, 0)); return fine(l, m, 12, 6)
def cranecoal(l, ruin=False):                                           # loading bridge over the heaps: 70 m from the quay's edge to the land, an arm over the ship
    m = Mesh(1); m.coarse = l > 1; z, col = 17.0, CRANE if not ruin else RUSTY; y0, y1, end, low = -3.6, 50.0, 62.0, 0 if not ruin else -14.5
    for sx in (-1, 1): m.beam((sx * 6, y0, .3), (sx * 3, y0 + 1, z), .8, .8, 'flat', col, ends=False); m.beam((sx * 6, y1, .3), (sx * 3, y1, z), .8, .8, 'flat', col, ends=False) if not ruin else None
    if l < 3: [m.beam((-6, y, 1), (6, y, 1), .5, .5, 'flat', col, ends=False) for y in ((y0, y1) if not ruin else (y0,))]
    for sx in (-1, 1):
        a, b = (sx * 3, -24.0, z), (sx * 3, end, z + low)
        if l == 3: m.beam(add(a, (0, 0, 2)), add(b, (0, 0, 2)), .8, 4.0, 'flat', dim(col, .75), ends=False); continue
        m.beam(a, b, .45, .6, 'flat', col); m.beam(add(a, (0, 12, 4.2)), add(b, (0, -8, 4.2)), .4, .45, 'flat', col); k = (18, 9, 4)[l]; p = lambda t, up: add(add(a, sub(b, a), t), (0, 0, up * 4.2 * min(1, t * 6, (1 - t) * 7)))
        for i in range(k): m.beam(p(i / k, i % 2), p((i + 1) / k, 1 - i % 2), .22, .22, 'flat', dim(col, .9), ends=False)
    if l < 2: k = 20 // (l + 1); [m.beam((-3, -24 + 86 * i / k, z + low * i / k), (3, -24 + 86 * i / k, z + low * i / k), .22, .22, 'flat', col, ends=False) for i in range(k + 1)]
    if not ruin:
        m.box(-2.4, 6, z - 3.4, 2.4, 12, z - .3, 'sheet', GREEN, bottom=True)
        if l < 2: m.box(-1.0, 8, z - 9.5, 1.0, 10, z - 7.6, 'flat', IRON, bottom=True); [m.beam((s, 9, z - 7.6), (s, 9, z - 3.4), .06, .06, 'flat', IRON, ends=False) for s in (-.6, .6)]
    return fine(l, m, 10, 5)
def cranehammer(l, state=''):                                           # hammerhead of the shipyards: tower 40 m, arm 48 + 24 m, 54 m to its top
    m = Mesh(1); m.coarse = l > 1; col = CRANE if not state else RUSTY; q = Mesh(1); h = 40.0 if state != 'Ruin' else 26.0; w = lambda z: 7.0 - 2.6 * z / 40
    K = lambda i, z: ((-1, 1, 1, -1)[i % 4] * w(z), (-1, -1, 1, 1)[i % 4] * w(z), z); [q.beam(K(i, 0), K(i, h), .9, .9, 'flat', col, ends=False) for i in range(4)]; Z = np.linspace(0, h, (6, 4, 3, 1)[l])
    if l < 3:
        for z0, z1 in zip(Z, Z[1:]):
            for i in range(4): q.beam(K(i, z0), K(i + 1, z1), .4, .4, 'flat', dim(col, .9), ends=False); q.beam(K(i, z1), K(i + 1, z1), .45, .45, 'flat', col, ends=False); q.beam(K(i + 1, z0), K(i, z1), .4, .4, 'flat', dim(col, .9), ends=False) if l < 2 else None
    if state != 'Ruin':
        q.pole((0, 0, h), (0, 0, h + 2.4), 5.0, 4.6, (14, 10, 6, 4)[l], 'flat', dim(col, .8)); q.box(-4, 2, h + 2.4, 4, 12, h + 9, 'sheet', GREEN, bottom=True); q.box(-3.6, 17, h + 1.0, 3.6, 24, h + 5.0, 'flat', dim(col, .7), bottom=True)
        for sx in (-1, 1):
            a, b, t = (sx * 3, 24, h + 4), (sx * 3, -48, h + 4), (sx * 3, 0, h + 14); q.beam(a, b, .8, 1.0, 'flat', col); q.beam(a, t, .6, .6, 'flat', col, ends=False); q.beam(t, (sx * 3, -46, h + 5.5), .6, .6, 'flat', col, ends=False)
            if l < 2: k = (10, 5)[l]; U = lambda i: (sx * 3, -46 * i / k, h + 14 - 8.5 * i / k); D = lambda i: (sx * 3, -46 * i / k, h + 4); [q.beam(D(i), U(i + .5), .3, .3, 'flat', dim(col, .9), ends=False) for i in range(k)]; [q.beam(U(i + .5), D(i + 1), .3, .3, 'flat', dim(col, .9), ends=False) for i in range(k)]
        if l < 2: q.box(-3, -32, h + 4.4, 3, -28, h + 6.4, 'flat', dim(col, .7), bottom=True); [q.beam((s, -30, h + 4), (s, -30, 16), .10, .10, 'flat', IRON, ends=False) for s in (-1, 1)]; q.box(-1.3, -30.7, 14, 1.3, -29.3, 16, 'flat', IRON, bottom=True)
    if state == 'Fallen': p = Mesh(1); p.put(q, 1.5708); tilted(m, p, (0, 0, 6.6), .4, math.radians(-86))
    else: m.put(q)
    if state == 'Ruin' and l < 3: r = random.Random(4); [m.beam((r.uniform(-12, 12), r.uniform(-12, 12), .4), (r.uniform(-9, 9), r.uniform(-9, 9), r.uniform(2, 9)), .6, .6, 'flat', RUSTY, ends=False) for _ in range((14, 8, 4)[l])]
    return fine(l, m, 10, 5)
def hull(m, l, L, W, z0, z1, mat='flat', tint=(.075, .072, .07), top='boards', ttint=.7):    # a lighter or pontoon with blunt ends
    a, b = L / 2, W / 2; P = [(-a, -b * .8), (-a + 1.5, -b), (a - 1.5, -b), (a, -b * .8), (a, b * .8), (a - 1.5, b), (-a + 1.5, b), (-a, b * .8)]
    for p, q in zip(P, P[1:] + P[:1]): m.poly([(*p, z0), (*q, z0), (*q, z1), (*p, z1)], mat, tint, 0)
    m.poly([(*p, z1) for p in P], top, ttint, 0, (0, 1, 0), plain=l > 2)
def afloat(l, m, near, far): m.shadow(rays=near if l < 2 else far, ground=False, dirt=0); return m
def cranefloat(l, ruin=False):
    m = Mesh(1); m.coarse = l > 1; col = CRANE if not ruin else RUSTY
    if ruin: q = Mesh(1); hull(q, l, 30, 18, -2.5, 1.6); lattice(q, l, (-4, 0, 2), (-22, 0, 12), 5, 1.5, col, 7, .4); tilted(m, q, (0, 0, -2.2), 0, .32); return afloat(l, m, 10, 6)
    hull(m, l, 30, 18, -2.5, 1.6); m.box(4, -4.5, 1.6, 12, 4.5, 6.0, 'sheet', GREEN, top='felt'); m.pole((9, 0, 6), (9, 0, 13), .8, .7, 8 if l < 2 else 4, 'flat', (.10, .08, .07))
    for s in (-1, 1): lattice(m, l, (-8, s * 5.5, 1.6), (-24, s * 1.0, 37), 1.5, .7, col, 10, .22); m.beam((-24, s * 1.0, 37), (7, s * 4, 6), .4, .4, 'flat', col, ends=False)
    if l < 2: m.beam((-24, 0, 37), (-24, 0, 9), .12, .12, 'flat', IRON, ends=False); m.box(-24.7, -.8, 7, -23.3, .8, 9, 'flat', IRON, bottom=True); [bollard(m, l, x, s * 8.2, 1.6) for x in (-10, 10) for s in (-1, 1)]
    return afloat(l, m, 12, 6)
def shed(l, ruin=False):                                                # 60 x 26, platforms on both sides, doors all along
    m = Mesh(1); m.coarse = l > 1; L, D, H = 60, 22, 6.6
    if ruin: shell(m, l, L, D, H, 'brick', .66, 31); r = random.Random(6); [m.beam((r.uniform(-28, 28), -10, r.uniform(1, 5)), (r.uniform(-28, 28), r.uniform(-2, 10), .4), .3, .35, 'flat', BURNT, ends=False) for _ in range((16, 9, 4, 0)[l])]; return fine(l, m, 14, 6)
    R = Roof(L, D, H, 13, GG, 2.0, .3, .12); h = House(m, l, L, D, H, 'brick', .92, 0); h.walls(roof=R); R.crisp(m, 'felt', 1.0, l, 0)
    if l < 3:
        for s in (-1, 1): y = sorted((s * D / 2, s * (D / 2 + 2))); m.box(-L / 2, y[0], -1.0, L / 2, y[1], 1.05, *CON)
        n = (10, 10, 5)[l]; [h.cell(k, -L / 2 + L * (i + .5) / n, 1.1, 3.4, 3.2, 'gated', 2) for k in 'fb' for i in range(n)]; [h.cell(k, u, 4.6, 1.9, 1.1, 'shop', 1) for k in 'fb' for u in np.arange(-24, 25, 12)]; [h.cell(k, u, 1.2, 3.4, 3.4, 'gated', 1) for k in 'lr' for u in (-5, 5)]
        if l < 2: z = R.under(0, -2.6) + .1; m.box(-26, -2.6, z, 26, 2.6, z + 2.2, 'boards', .6, top='felt'); [m.cell((x, -2.66, z + .4), (1, 0, 0), (0, 0, 1), 4.6, 1.4, 'shop') for x in np.arange(-25.4, 21, 5.2)]
    return fine(l, m, 18, 8)
def warehouse(l, ruin=False):                                           # brick, six floors, hoist bays under dormers, water or street in front
    m = Mesh(1); m.coarse = l > 1; L, D, H, st, cu = 28, 22, 21.5, 3.4, ('sheet', (.55, .78, .68))
    if ruin: shell(m, l, L, D, H, 'brick', .6, 33, thick=.7); return fine(l, m, 14, 6)
    R = Roof(L, D, H, 40, GG, .3, .2, .1); h = House(m, l, L, D, H, 'brick', .84, 0); h.walls(roof=R); R.crisp(m, *cu, l, 0)
    for i in range(6) if l < 3 else ():
        U = (-11, -7.6, -3.4, 0, 3.4, 7.6, 11) if l < 2 else (-10, -3.4, 3.4, 10); [h.cell(k, u, 1.0 + st * i, 1.3, 1.9, 'dark', 2) for k in 'fb' for u in U if k == 'b' or abs(u) != 7.6]
        [h.cell('f', u, .5 + st * i, 1.7, 2.5, 'gated', 2) for u in (-7.6, 7.6)]; [h.cell(k, u, 1.0 + st * i, 1.3, 1.9, 'dark', 1) for k in 'lr' for u in (-7, -2.4, 2.4, 7)]
    if l < 2: [m.box(-14.15, -11.15, z, 14.15, 11.15, z + .35, 'brick', .95, top=False) for z in (st - .3, st * 5 - .3)]
    for u in (-7.6, 7.6) if l < 3 else ():                              # hoists
        m.box(u - 1.7, -11.5, 18.5, u + 1.7, -6, 25.5, 'brick', .9, top=False); m.poly([(u - 1.9, -11.8, 25.4), (u, -11.8, 27.2), (u, -5, 27.2), (u - 1.9, -5, 25.4)], *cu); m.poly([(u, -11.8, 27.2), (u + 1.9, -11.8, 25.4), (u + 1.9, -5, 25.4), (u, -5, 27.2)], *cu)
        m.poly([(u - 1.7, -11.5, 25.5), (u + 1.7, -11.5, 25.5), (u, -11.5, 27.0)], 'brick', .9); m.cell((u - .9, -11.56, 21.6), (1, 0, 0), (0, 0, 1), 1.8, 2.6, 'gated')
        if l < 2: m.beam((u, -9, 26.0), (u, -13.4, 26.0), .3, .3, 'flat', IRON)
    return fine(l, m, 18, 8)
def silo(l, ruin=False):                                                # Gdynia: 66 x 21, tower 41 m
    m = Mesh(1); m.coarse = l > 1; H, T, c, pl = 30.0, 41.0, ('plaster', (.86, .83, .76)), l > 2
    if ruin: shell(m, 2 if l == 1 else l, 66, 21, H, 'plaster', (.6, .57, .52), 35, thick=.8, low=.55); return fine(l, m, 12, 6)
    m.box(-33, -10.5, -1.5, 33, 10.5, 4.6, 'brick', (.72, .60, .60), plain=pl); m.box(-34, -13.2, 4.6, 34, 13.2, 5.0, *CON, bottom=l < 2); h = H - 3.2
    for x0, x1 in ((-33, -6), (6, 33)): m.box(x0, -10.5, 5.0, x1, 10.5, h, *c, top='felt', plain=pl); m.box(x0 + 2.2 * (x0 < 0), -8.3, h, x1 - 2.2 * (x0 > 0), 8.3, H + .4, *c, top='felt', plain=pl)
    m.box(-6, -11.3, 5.0, 6, 11.3, T, *c, top='felt', plain=pl)
    if l < 3:
        m.box(-4.5, -7, T, 4.5, 7, T + 2.6, *c, top='felt')
        for s, k in ((-1, (1, 0, 0)), (1, (-1, 0, 0))):
            G, S = ('f', 'flr') if s < 0 else ('b', 'blr'); W_ = lambda x, z, w, h, n: m.cell((x - w / 2 * k[0], s * 10.56, z), k, (0, 0, 1), w, h, n); dark = lambda x0, x1, y, z0, z1, q: m.box(x0, s * y - .02, z0, x1, s * y + .02, z1, 'flat', q, sides=G, top=False)
            if l < 2: [W_(8.6 + 3.2 * i, 6.2 + 2.95 * j, 1.5, 1.6, 'shop') for i in range(8) for j in range(7)]; [dark(x - 1.6, x + 1.6, 10.56, z, z + .45, (.05, .055, .06)) for x in (-29, -23, -17, -11) for z in np.arange(8, 26, 3.2)]; [W_(-28 + 8 * i, 1.0, 3.0, 3.2, 'gated') for i in range(8)]
            else: [dark(7, 32, 10.56, 6.6 + 5.9 * j, 8.6 + 5.9 * j, (.06, .065, .07)) for j in range(3)]
            for x in np.linspace(-32, -8, 5 if l < 2 else 3): y = sorted((s * 10.5, s * 11.0)); m.box(x - .5, y[0], 5, x + .5, y[1], h, *c, sides=S)
            [dark(-2.6, 2.6, 11.36, 6 + 3.4 * j, 8.6 + 3.4 * j, (.10, .115, .125)) for j in range(10)]
    return fine(l, m, 18, 8)
def floatingdock(l, ruin=False):                                        # 150 x 34, two walls 12 m high on a pontoon that is up
    q = Mesh(1); q.coarse = l > 1; L, b, c, z = 75, 17, (.105, .085, .075), 1.2; q.box(-L, -b, -4, L, b, z, 'flat', c)
    for s in (-1, 1):
        y0, y1 = sorted((s * 12.5, s * 17)); q.box(-L + 6, y0, z, L - 6, y1, z + 11.5, 'flat', c, top='boards')
        if l < 2: n = 26 // (l + 1); [q.beam((-L + 7 + (2 * L - 14) * i / n, y, z + 11.5), (-L + 7 + (2 * L - 14) * i / n, y, z + 12.6), .08, .08, 'flat', IRON, ends=False) for i in range(n + 1) for y in (y0 + .1, y1 - .1)]; [q.beam((-L + 7, y, z + 12.6), (L - 7, y, z + 12.6), .08, .08, 'flat', IRON, ends=False) for y in (y0 + .1, y1 - .1)]; [q.box(x - 1.5, (y0 + y1) / 2 - 1.3, z + 11.5, x + 1.5, (y0 + y1) / 2 + 1.3, z + 14, 'sheet', GREEN) for x in (-40, 30)]
        if l < 3: p = Mesh(1); lattice(p, l, (0, 0, 0), (10, -4 * s, 13), 1.4, .5, CRANE, 7); p.box(-1.4, -1.2, 0, 1.4, 1.2, 2.6, 'sheet', GREEN); q.put(p, 0, (5 * s, s * 14.7, z + 11.5))
    if l < 2: [q.box(x - .5, -2, z, x + .5, 2, z + 1.4, 'boards', .5) for x in range(-66, 67, 6 * (l + 1))]                          # keel blocks
    m = Mesh(1); tilted(m, q, (0, 0, -7.0 if ruin else 0), 0, .12 if ruin else 0); return afloat(l, m, 12, 6)
def slip(l):                                                            # building slip, 150 x 26, falls from 6 m into the water at x = -75
    m = Mesh(1); m.coarse = l > 1; L, b = 75, 13; Z = lambda x: 6.0 * (x + 62) / 137; X = [-75, -62, 0, 75]
    for x0, x1 in zip(X, X[1:]):
        m.poly([(x0, -b, Z(x0)), (x1, -b, Z(x1)), (x1, b, Z(x1)), (x0, b, Z(x0))], CON[0], dim(CON[1], .85), plain=l > 2)
        for s in (-1, 1): p = [(x0, s * b, -9), (x1, s * b, -9 if x1 < 0 else -1.5), (x1, s * b, Z(x1)), (x0, s * b, Z(x0))]; m.poly(p if s < 0 else p[::-1], *CON, plain=l > 2)
    m.poly([(75, -b, -1.5), (75, b, -1.5), (75, b, 6), (75, -b, 6)], *CON, plain=l > 2); [m.beam((-74, s, Z(-74) + .5), (74, s, Z(74) + .5), 1.2, 1.0, 'boards', .55) for s in (-3, 3)] if l < 3 else None
    n = (11, 8, 5, 3)[l]; X = [-48 + 120 * i / (n - 1) for i in range(n)]                                                         # the gantry over it: lattice masts and girders
    for s in (-1, 1): [lattice(m, l, (x, s * 14.5, -1), (x, s * 14.5, 30), 1.6, 1.0, CRANE, 6, .2, (0, 1, 0)) for x in X]; m.beam((-50, s * 14.5, 30), (74, s * 14.5, 30), .8, 2.0, 'flat', CRANE)
    if l < 3: [m.beam((x, -14.5, 30.5), (x, 14.5, 30.5), .5, 1.2, 'flat', CRANE, ends=False) for x in X]
    if l < 2: r = random.Random(2); [m.box(-1.2, -.8, 0, 1.2, .8, r.uniform(.4, 1.1), 'boards', r.uniform(.5, .9), turn=r.uniform(0, 3), at=(x, r.choice((-1, 1)) * r.uniform(7, 11), Z(x) - .2)) for x in np.linspace(-20, 70, 16)]
    return fine(l, m, 12, 5)
def basin(m, l, L, W, deep, steps, wet=None):                            # a hole with stepped walls, coping round it; `wet`: water this far below the rim. Returns half the width of its floor, and its height
    a, b = L / 2, W / 2; S = [(b, 0.0)]; k = steps if l < 2 else 1; w = 1.3 * steps
    for i in range(k): y, z = S[-1]; S += [(y, z - deep / max(k, 1)), (y - w / max(k, 1), z - deep / max(k, 1))] if w else [(y, z - deep)]
    if wet is not None: S = [(b, 0.0), (b, -wet)]
    for s in (-1, 1):
        for (y0, z0), (y1, z1) in zip(S, S[1:]): q = [(-a, s * y0, z0), (a, s * y0, z0), (a, s * y1, z1), (-a, s * y1, z1)]; m.poly(q if s > 0 else q[::-1], 'ashlar', .8 if y0 == y1 else .95, plain=l > 2)
        y = sorted((s * b, s * (b + 2.5))); m.poly([(-a, y[0], .04), (a, y[0], .04), (a, y[1], .04), (-a, y[1], .04)], 'ashlar', 1.0, plain=l > 2)
    e, z = S[-1]; m.poly([(-a, -e, z), (a, -e, z), (a, e, z), (-a, e, z)], *(('ashlar', .7) if wet is None else ('flat', HOLE)), plain=l > 2); return e, z
def drydock(l):                                                         # 180 x 34 with its coping, closed by a caisson at x = -90; the ground under it is cut away 10 m deep
    m = Mesh(1); m.coarse = l > 1; e, z = basin(m, l, 176, 29, 10, 4); m.poly([(88, 14.5, z), (88, -14.5, z), (88, -14.5, 0), (88, 14.5, 0)], 'ashlar', .8, plain=l > 2); m.poly([(88, -17, .04), (90, -17, .04), (90, 17, .04), (88, 17, .04)], 'ashlar', 1.0, plain=l > 2)
    m.box(-90, -14.5, -10.5, -86.5, 14.5, .5, 'flat', (.11, .085, .07), top='boards')
    if l < 2: [m.box(x - .6, -1.6, z, x + .6, 1.6, z + 1.5, 'boards', .5) for x in range(-78, 82, 5 * (l + 1))]; [bollard(m, l, x, s * 16) for x in range(-80, 81, 20) for s in (-1, 1)]
    m.shadow(rays=16 if l < 2 else 6, reach=9, ground=False, dirt=0); return m
def lock(l):                                                            # 110 x 24 over all, chamber 85 x 12, two pairs of gates, full
    m = Mesh(1); m.coarse = l > 1; basin(m, l, 110, 12, 8, 0, 1.6)
    for s in (-1, 1): y = sorted((s * 8.5, s * 12)); m.poly([(-55, y[0], .04), (55, y[0], .04), (55, y[1], .04), (-55, y[1], .04)], 'ashlar', .9, plain=l > 2)
    if l < 3:
        for x in (-44, 44):
            for s in (-1, 1): m.beam((x, s * 6, -.55), (x - 2.6, s * .08, -.55), .55, 2.6, 'boards', .45); m.beam((x + 1.2, s * 10.5, .95), (x - 2.0, s * 1.2, .95), .3, .35, 'boards', .6) if l < 2 else None
        h = House(m, l, 6, 5, 3.4, 'brick', .95, 0, 34, 9.6); R = Roof(6, 5, 3.4, 40, GG, .3, .2, .1, 34, 9.6); h.walls(roof=R); R.crisp(m, 'plain', .95, l); h.cell('f', -1, .1, 1, 2, 'doorp', 1); h.cell('f', 1.2, 1, 1, 1.2, 'window6', 1); h.cell('l', 0, 1, 1, 1.2, 'window6', 1); [bollard(m, l, x, s * 7) for x in (-30, -10, 10, 24) for s in (-1, 1)]
    m.shadow(rays=16 if l < 2 else 6, ground=False, dirt=0); return m
def landing(l):                                                         # river pontoon 30 x 8 with a waiting room; the gangway goes 14 m to the bank (+y), 3 m up
    m = Mesh(0); m.coarse = l > 1; hull(m, l, 30, 8, -1.2, .8, 'boards', .5, 'boards', .85); h = House(m, l, 9, 3.6, 3.6, 'boards', (1.0, 1.02, .95), 0, -6, 1.6, .8); R = Roof(9, 3.6, 3.6, 24, GG, .5, .4, .06, -6, 1.6); h.walls(roof=R); R.crisp(m, 'felt', .95, l, 0)
    [h.cell('f', u, 1.7, .95, 1.15, 'window6', 2) for u in (-3, 1.2, 3.2)]; h.cell('f', -1, .85, 1.0, 1.95, 'door', 2)
    q = [(8, 3.6, .84), (10.4, 3.6, .84), (10.4, 18, 3.4), (8, 18, 3.4)]; dn = [add(p, (0, 0, -.35)) for p in q]; m.poly(q, 'boards', .9); m.poly(dn[::-1], 'boards', .5); [m.poly([dn[i], dn[j], q[j], q[i]], 'boards', .6) for i, j in ((3, 0), (1, 2))]
    if l < 2:
        for x in (8, 10.4): m.beam((x, 3.6, 1.8), (x, 18, 4.4), .07, .07, 'boards', .7, ends=False); [m.beam((x, 3.6 + 14.4 * t, .8 + 2.6 * t), (x, 3.6 + 14.4 * t, 1.8 + 2.6 * t), .07, .07, 'boards', .7, ends=False) for t in (0, .25, .5, .75, 1)]
        [m.pole((x, -4.5, -6), (x, -4.5, 3.4), .2, .18, 6, 'boards', .5) for x in (-13, 13)]; [bollard(m, l, x, -3.5, .8) for x in (-9, 9)]
    return afloat(l, m, 16, 8)
def ferryramp(l):                                                       # 14 x 8, from the bank (x = +7) down into the river at x = -7
    m = Mesh(1); m.coarse = l > 1; m.poly([(-7, -4, -1.6), (7, -4, .1), (7, 4, .1), (-7, 4, -1.6)], *PAVE, plain=l > 2)
    for s in (-1, 1): q = [(-7, s * 4, -4), (7, s * 4, -2), (7, s * 4, .1), (-7, s * 4, -1.6)]; m.poly(q if s < 0 else q[::-1], 'ashlar', .85, plain=l > 2); m.pole((6, s * 4.6, -1), (6, s * 4.6, 1.1), .16, .15, 6 if l < 2 else 4, 'flat', IRON) if l < 3 else None
    return fine(l, m, 12, 8)
def buoy(l, v=0):
    m = Mesh(1); n = (10, 8, 6, 4)[l]; c = ((.33, .035, .025), (.022, .022, .024))[v]; m.pole((0, 0, -.8), (0, 0, .7), 1.2, 1.2, n, 'flat', c); m.pole((0, 0, .7), (0, 0, 2.8), .8, .12, n, 'flat', c)
    if l < 2: m.pole((0, 0, 2.8), (0, 0, 3.4), .25, .25, 6, 'flat', c)
    return afloat(l, m, 8, 6)
def molelight(l, v=0):                                                   # iron, on the head of a mole: red, or green
    m = Mesh(1); n = (10, 8, 6, 4)[l]; c = ((.30, .035, .025), (.03, .14, .06))[v]; m.pole((0, 0, -.5), (0, 0, .8), 1.5, 1.5, n, 'ashlar', .9); m.pole((0, 0, .8), (0, 0, 6.6), .85, .62, n, 'flat', c, cap=False); m.pole((0, 0, 6.6), (0, 0, 6.8), 1.3, 1.3, n, 'flat', dim(c, .8), both=True)
    m.pole((0, 0, 6.8), (0, 0, 8.1), .58, .58, n, 'flat', (.12, .14, .14), cap=False); m.pole((0, 0, 8.1), (0, 0, 8.9), .8, .05, n, 'flat', dim(c, .8), both=l < 2)
    if l == 0: P = [(1.25 * math.cos(.785 * i), 1.25 * math.sin(.785 * i)) for i in range(8)]; [m.beam((*p, 7.7), (*q, 7.7), .05, .05, 'flat', IRON, ends=False) for p, q in zip(P, P[1:] + P[:1])]; [m.beam((*p, 6.8), (*p, 7.7), .05, .05, 'flat', IRON, ends=False) for p in P]
    return fine(l, m, 14, 6)
def lighthouse(l, v=0, ruin=False):
    m = Mesh(1); m.coarse = l > 1; top = ((21.0, 11.0), (34.0, 13.0))[v][ruin]
    if ruin:
        w, k = ((2.75, 8), (2.6, 16))[v]; mat = ('brick', 'plaster')[v]; lathe(m, l, 0, 0, [(3.9, -1), (3.7, 3.2), (w + .5, top)], k, mat, .7, 0, math.pi / 8, v > 0); m.poly([(*p[:2], top - .1) for p in around(0, 0, w + .5, 8, math.pi / 8)], 'flat', BURNT); s = Mesh(1); rubble(s, l, 8, 8, 3.0, 4, mat, .75, 44); m.put(s); return fine(l, m, 12, 8)
    if v == 0:                                                          # Neufahrwasser
        t, n = math.pi / 8, 8; cu = ('sheet', (.55, .78, .68)); m.box(-4.4, -4.4, -1, 4.4, 4.4, 3.2, 'brick', .88, top='felt'); lathe(m, l, 0, 0, [(3.7, 3.2), (3.5, 4.2), (2.75, 21)], n, 'brick', .95, 0, t, False)
        lathe(m, l, 0, 0, [(2.75, 21), (3.5, 21.9), (3.5, 22.2)], n, 'ashlar', 1.0, 0, t, False); m.poly([(*p[:2], 22.2) for p in around(0, 0, 3.5, n, t)], 'sheet', .8); lathe(m, l, 0, 0, [(1.7, 22.2), (1.7, 24.4)], n, 'flat', (.11, .13, .135), 0, t, False); lathe(m, l, 0, 0, [(2.05, 24.4), (1.5, 25.5), (.35, 26.2), (.0, 26.5)], n, *cu, 0, t, False)
        if l < 2: m.beam((0, 0, 26.3), (0, 0, 30.5), .12, .12, 'flat', IRON, ends=False); w = lambda z: (3.5 - .0446 * (z - 4.2)) * math.cos(t) + .1; [m.cell((-.45 * s, -s * w(z), z), (s, 0, 0), (0, s * .041, 1), .9, 1.5, 'tall') for s, z in ((1, 6), (1, 11), (1, 16), (-1, 8), (-1, 13))]; m.cell((-.6, -4.46, .1), (1, 0, 0), (0, 0, 1), 1.2, 2.3, 'doorp')
    else:                                                               # a round one on a cape
        n = 16; lathe(m, l, 0, 0, [(4.2, -1), (4.2, 2.0), (3.9, 2.2), (2.6, top)], n, 'plaster', (.96, .95, .92)); lathe(m, l, 0, 0, [(2.6, 34), (3.4, 34.8), (3.4, 35.1)], n, 'flat', (.05, .05, .052)); m.poly([(*p[:2], 35.1) for p in around(0, 0, 3.4, 8)], 'flat', (.05, .05, .052)); lathe(m, l, 0, 0, [(1.7, 35.1), (1.7, 38.0)], n, 'flat', (.12, .145, .15)); lathe(m, l, 0, 0, [(2.1, 38), (1.2, 39.4), (.0, 40.2)], n, 'flat', (.26, .035, .025))
        if l < 2: [m.cell((-.4, -4.06 + .041 * z, z), (1, 0, 0), (0, .041, 1), .8, 1.3, 'window4') for z in (8, 16, 24)]; m.cell((-.6, -4.24, .1), (1, 0, 0), (0, 0, 1), 1.2, 2.3, 'doorg')
    return fine(l, m, 16, 8)
F = lambda f, *a, **k: lambda l: f(l, *a, **k)
MODELS = {
 'Quay_1': quay, 'Quay_2': F(quay, 'concrete'), 'Quay_Ruin_1': F(quay, ruin=True), 'QuayEnd_1': quayend, 'QuayTimber_1': timber, 'QuayTimber_Ruin_1': F(timber, ruin=True), 'Jetty_1': F(timber, both=True), 'Jetty_Ruin_1': F(timber, both=True, ruin=True),
 'Mole_1': mole, 'Mole_Ruin_1': F(mole, True), 'MoleHead_1': molehead, 'Breakwater_1': breakwater, 'CraneQuay_1': cranequay, 'CraneQuay_Ruin_1': F(cranequay, 'Ruin'), 'CraneQuay_Fallen_1': F(cranequay, 'Fallen'),
 'CraneCoal_1': cranecoal, 'CraneCoal_Ruin_1': F(cranecoal, True), 'CraneHammer_1': cranehammer, 'CraneHammer_Ruin_1': F(cranehammer, 'Ruin'), 'CraneHammer_Fallen_1': F(cranehammer, 'Fallen'), 'CraneFloat_1': cranefloat, 'CraneFloat_Ruin_1': F(cranefloat, True),
 'HarbourShed_1': shed, 'HarbourShed_Ruin_1': F(shed, True), 'Warehouse_1': warehouse, 'Warehouse_Ruin_1': F(warehouse, True), 'GrainSilo_1': silo, 'GrainSilo_Ruin_1': F(silo, True), 'FloatingDock_1': floatingdock, 'FloatingDock_Ruin_1': F(floatingdock, True),
 'Slip_1': slip, 'DryDock_1': drydock, 'Lock_1': lock, 'LandingStage_1': landing, 'FerryRamp_1': ferryramp, 'Buoy_1': buoy, 'Buoy_2': F(buoy, 1), 'MoleLight_1': molelight, 'MoleLight_2': F(molelight, 1),
 'Lighthouse_1': lighthouse, 'Lighthouse_Ruin_1': F(lighthouse, 0, True), 'Lighthouse_2': F(lighthouse, 1), 'Lighthouse_Ruin_2': F(lighthouse, 1, True)}
THIN = ('Crane', 'Slip', 'Jetty', 'QuayTimber', 'Buoy', 'LandingStage', 'Floating')
LIFT = ('Quay', 'Jetty', 'Mole_', 'MoleHead')                             # a hand above the ground the map brings up to them, or the two would flicker
def lifted(m, z=.06): m.tri = [tuple(((p[0], p[1], p[2] + z), n, uv, c) for p, n, uv, c in t) for t in m.tri]; return m
def build(only=None): return {n: model(n, [lifted(f(l)) if n.startswith(LIFT) else f(l) for l in range(4)], thin=int(n.startswith(THIN)), kind='big', shown=14 if n.startswith(('DryDock', 'Lock', 'Breakwater', 'Mole_Ruin')) else 2.4 if n.startswith(LIFT) else 0) for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('harbour', build().values(), 'big')
