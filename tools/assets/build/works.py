# Parts of works, mines and airfields, set together by src/map/parts.cpp (names and nominal sizes from its table; origin in the middle on the ground; doors towards -y). NAME_1 stands and works,
# NAME_Ruin_1 is burnt out or collapsed. The map stretches them, usually by 0.7 to 1.4.
# Sources: general knowledge of Upper Silesian and Ruhr works of the 1930s: blast furnaces with three Cowper stoves and an inclined hoist, steel strut-frame winding towers with two wheels, saw-tooth halls,
#   Bolt type and steel hangars of 44 x 34 m. Sizes are those of the table. Guessed: all details.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *
from sacred import lathe
STEEL, RUSTY, DARKBRICK = (.085, .082, .076), (.15, .085, .055), ('brick', .72)
def frame(m, l, P, w, col=STEEL): [m.beam(a, b, w, w, 'flat', col, ends=False) for a, b in P]
def shell(m, l, L, D, H, mat, tint, seed, cx=0.0, cy=0.0, thick=.45, low=.35):
    """What a fire leaves of four walls: their tops broken, rubble inside."""
    r = random.Random(seed); n = max(2, round(max(L, D) / (3.2, 3.2, 6, 20)[l])); tops = {}
    for k in 'fbrl':
        al, o = SIDES[k]; S = (L if k in 'fb' else D); h = (D if k in 'fb' else L) / 2; N = max(3, round(S / 3.2)); V = [H * r.uniform(low, 1.0) for _ in range(N + 1)]; V[0] = V[-1] = H * .92; Z = [float(np.interp(i / n, [j / N for j in range(N + 1)], V)) for i in range(n + 1)]; tops[k] = lambda u, Z=Z, S=S: float(np.interp(u, [-S / 2 + S * i / n for i in range(n + 1)], Z))
        for i in range(n):
            u0, u1 = -S / 2 + S * i / n, -S / 2 + S * (i + 1) / n; q = lambda u, z, d: (cx + al[0] * u + o[0] * (h - d), cy + al[1] * u + o[1] * (h - d), z)
            m.poly([q(u0, -1.5, 0), q(u1, -1.5, 0), q(u1, Z[i + 1], 0), q(u0, Z[i], 0)], mat, tint, 0, plain=l > 2); m.poly([q(u1, -1.5, thick), q(u0, -1.5, thick), q(u0, Z[i], thick), q(u1, Z[i + 1], thick)], mat, dim(tint, .55), 0, plain=l > 2)
            if l < 2: m.poly([q(u0, Z[i], 0), q(u1, Z[i + 1], 0), q(u1, Z[i + 1], thick), q(u0, Z[i], thick)], mat, dim(tint, 1.1), 0, n=(0, 0, 1))
    if l < 3: s = Mesh(m.page); rubble(s, l, L * .42, D * .40, min(2.2, H * .4), seed + 1, mat, .75, 40); m.put(s, 0, (cx, cy, 0))
    P = [(-L / 2, -D / 2), (0, -D / 2), (L / 2, -D / 2), (L / 2, 0), (L / 2, D / 2), (0, D / 2), (-L / 2, D / 2), (-L / 2, 0)]; g = dim(linear(tex.mean(mat, m.page)), .42 if isinstance(tint, float) else .30)
    for a, b in zip(P, P[1:] + P[:1]): m.poly([(cx + a[0], cy + a[1], .12), (cx + b[0], cy + b[1], .12), (cx, cy, min(1.3, H * .22))], 'flat', g)       # the floor lies under broken plaster, brick and ash
    return tops                                                         # how high each wall still is, by the place along it
def hallbay(l, ruin=False):                                             # one bay, 11 x 40 x 10: glass to the north, slope to the south; end walls of its own
    m = Mesh(1); m.coarse = l > 1; a, b, h, t = 5.5, 20.0, 6.8, 10.0
    if ruin: shell(m, l, 11, 40, h, 'brick', .72, 5); (frame(m, l, [((-a + 1, y, h - .4 - abs(y) * .1), (a - 1, y + 3, 1.4 + (i % 3))) for i, y in enumerate(range(-16, 18, 6))], .22, RUSTY) if l < 2 else None); m.shadow(rays=16); return m
    for k, y in (('f', -b), ('b', b)):
        q = [(-a, y, -1.5), (a, y, -1.5), (a, y, h), (-a, y, t), (-a, y, h)] if k == 'f' else [(a, y, -1.5), (-a, y, -1.5), (-a, y, t), (a, y, h)]; q = [q[0], q[1], q[2], q[3]] if k == 'f' else q; m.poly(q, 'brick', .92, 0, plain=l > 2)
    for x, s in ((-a, -1), (a, 1)): q = [(x, b, -1.5), (x, -b, -1.5), (x, -b, h), (x, b, h)]; m.poly(q if s < 0 else q[::-1], 'brick', .9, 0, plain=l > 2)
    m.poly([(-a, -b, t), (a, -b, h), (a, b, h), (-a, b, t)], 'felt', 1.05, .5, (0, 1, 0), plain=l > 2)
    n = (13, 13, 5, 1)[l]
    if l < 3: [m.cell((-a - .02, b - 40 * i / n, h + .3), (0, -1, 0), (0, 0, 1), 40 / n - .25, t - h - .5, 'shop', 1.4) for i in range(n)]
    m.poly([(-a, b, h), (-a, -b, h), (-a, -b, t), (-a, b, t)], 'flat', (.10, .11, .11))
    w = House(m, l, 11, 40, h, 'brick', .92, 0); w.cell('f', 1.6, .1, 4.0, 4.4, 'gate', 2); [w.cell(k, -3.2, z, 1.9, 2.6, 'shop', 2) for k in 'fb' for z in (1.2,)]; w.cell('b', 1.6, 1.2, 1.9, 2.6, 'shop', 2); buttress(w, 1, .55, .22, .98, mat='brick', tint=.8) if l < 2 else None
    m.shadow(rays=24 if l < 2 else 10); return m
from sacred import buttress
def stack(l, ruin=False):                                               # 4.8 x 4.8 x 50
    m = Mesh(1); m.coarse = l > 1; n = (14, 10, 8, 6)[l]
    if ruin: m.pole((0, 0, -1), (0, 0, 15.5), 2.2, 1.9, n, 'brick', .7); s = Mesh(1); rubble(s, l, 5.5, 5.5, 2.4, 9, 'brick', .75, 40); m.put(s); m.shadow(rays=12); return m
    m.box(-2.4, -2.4, -1.5, 2.4, 2.4, 3.4, 'brick', .85, top='ashlar', plain=l > 2)
    Z = [0, 12, 25, 38, 49] if l < 2 else [0, 49]; R = lambda z: 2.1 - .95 * z / 49
    for a, b in zip(Z, Z[1:]): m.pole((0, 0, a), (0, 0, b), R(a), R(b), n, 'brick', .92 - .35 * max(0, a - 20) / 49, cap=False, plain=l > 2)
    m.pole((0, 0, 48), (0, 0, 50), 1.32, 1.42, n, 'brick', .5, cap=False, plain=l > 2); m.poly([(1.3 * math.cos(6.283 * k / n), 1.3 * math.sin(6.283 * k / n), 49.6) for k in range(n)], 'flat', .008)
    if l < 2: [m.pole((0, 0, z), (0, 0, z + .18), R(z) + .06, R(z) + .06, n, 'flat', STEEL, cap=False) for z in range(8, 48, 8)]
    if l == 0: [m.box(R(z) + .1, -.22, z, R(z) + .14, .22, z + .05, 'flat', STEEL) for z in range(4, 48, 1)]
    m.shadow(rays=16 if l < 2 else 8); return m
def furnace(l, ruin=False):                                             # 38 x 24 x 36
    m = Mesh(1); m.coarse = l > 1; n = (14, 10, 7, 5)[l]; col = RUSTY if not ruin else (.10, .065, .05); k = dict(cap=False)
    m.box(-9, -8, -1.5, 5, 8, 6.5, 'brick', .75 if not ruin else .5, top='dirt')                                          # casting house
    fx = -2; prof = [(3.2, 6.5), (3.6, 13), (2.5, 22), (2.2, 27)]
    for (a, z0), (b, z1) in zip(prof, prof[1:]): m.pole((fx, 0, z0), (fx, 0, z1), a, b, n, 'flat', col, **k)
    if not ruin: m.pole((fx, 0, 27), (fx, 0, 30.5), 2.8, 1.0, n, 'flat', dim(col, .8)); m.beam((fx, 0, 29.8), (fx + 3, 0, 33.5), 1.2, 1.2, 'flat', dim(col, .9)); m.beam((fx + 3, 0, 33.5), (9.5, 0, 8), 1.3, 1.3, 'flat', dim(col, .9))
    for i, x in enumerate((9, 13.6, 18.2) if l < 3 else (13.6,)):       # stoves with domed heads
        r, h = (2.1, 27) if l < 3 else (4.5, 27)
        if ruin and i == 1: m.pole((x, 0, -1), (x, 0, 11), r, r, n, 'flat', col); continue
        m.pole((x, 2, -1), (x, 2, h), r, r, n, 'flat', (.12, .10, .09) if not ruin else col, **k); m.pole((x, 2, h), (x, 2, h + 1.6), r, r * .72, n, 'flat', (.13, .11, .10), **k); m.pole((x, 2, h + 1.6), (x, 2, h + 2.3), r * .72, .1, n, 'flat', (.14, .12, .11))
        if l < 2: m.pole((x, 0, 4), (x, 2, 4), .6, .6, 6, 'flat', col)
    if l < 3:
        m.pole((8, 2, 4.5), (20, 2, 4.5), .55, .55, 6 if l < 2 else 4, 'flat', dim(col, .8))
        if not ruin:                                                    # the hoist and the platforms
            for y in (-1.0, 1.0): m.beam((-19, y, .3), (fx - .5, y, 32), .35, .5, 'flat', STEEL, ends=False)
            if l < 2: [m.beam((-19 + 16.5 * t, -1, .3 + 31.7 * t), (-19 + 16.5 * t, 1, .3 + 31.7 * t), .16, .16, 'flat', STEEL, ends=False) for t in np.linspace(0, 1, 16)]
            [m.box(fx - 4.5, -4.5, z, fx + 4.5, 4.5, z + .2, 'flat', STEEL, bottom=True) for z in (12.5, 21.5, 27)]; frame(m, l, [((fx + sx * 4.2, sy * 4.2, 6.5), (fx + sx * 4.2, sy * 4.2, 33)) for sx in (-1, 1) for sy in (-1, 1)], .4)
            if l < 2: frame(m, l, [((fx - 4.2, sy * 4.2, z), (fx + 4.2, sy * 4.2, z2)) for sy in (-1, 1) for z, z2 in ((6.5, 12.5), (21.5, 12.5), (21.5, 27), (33, 27), (33, 33))] + [((fx + sx * 4.2, -4.2, 33), (fx + sx * 4.2, 4.2, 33)) for sx in (-1, 1)], .22)
        else: s = Mesh(1); rubble(s, l, 10, 8, 3, 11, 'brick', .6, 40); m.put(s, 0, (-2, 0, 0)); frame(m, l, [((-15, -6, .5), (-3, 2, 9)), ((-12, 5, .3), (1, -3, 12)), ((3, -9, .3), (6, 1, 8))], .4, RUSTY)
        w = House(m, l, 14, 16, 6.5, 'brick', .75, 0, -2, 0); [w.cell('f', u, .1, 3.6, 4.4, 'gated', 2) for u in (-4, 4)]
    m.shadow(rays=16 if l < 2 else 8); return m
def winding(l, ruin=False):                                             # 32 x 12 x 32: strut frame, two wheels, shaft house
    m = Mesh(1); m.coarse = l > 1; z = 28.0; x0 = -9.0; G = STEEL if not ruin else RUSTY; H = House(m, l, 12, 11, 8.0, 'brick', .88 if not ruin else .6, 0, x0, 0); R = Roof(12, 11, 8.0, 18, ('gable', 'gable'), .3, .3, .1, x0, 0)
    if ruin: shell(m, l, 12, 11, 8.0, 'brick', .65, 21, x0)
    else: H.walls(roof=R); R.crisp(m, 'felt', .95, l, 0); row_ = [(H.cell(k, u, 3.4, 1.6, 2.6, 'shop', 2)) for k in 'fb' for u in (-3.5, 0, 3.5)]; H.cell('f', 0, .1, 2.6, 2.9, 'gated', 1)
    t = 1.8; T = [(x0 + sx * t, sy * t) for sx in (-1, 1) for sy in (-1, 1)]; top = z if not ruin else 15.0; w = .42 if l < 2 else .7
    frame(m, l, [((*p, 0 if ruin else 7.5), (*p, top)) for p in T], w, G); frame(m, l, [((14.5, sy * 4.5, 0), (x0 + 1.5, sy * 1.8, z)) for sy in (-1, 1)] if not ruin else [((14.5, 4.5, 0), (4, 3, 9)), ((15, -4, .3), (-2, -6, .8))], w * 1.2, G)
    if l < 2:
        L = np.arange(8, top - 1, 3.4); frame(m, l, [((*T[i], a), (*T[j], b)) for a in L for i, j, b in ((0, 1, a + 3.4), (2, 3, a + 3.4), (0, 2, a + 3.4), (1, 3, a + 3.4), (0, 1, a), (2, 3, a), (0, 2, a), (1, 3, a))], .16, G)
        if not ruin: frame(m, l, [((14.5 - 22 * f, -4.5 + 2.7 * f, 28 * f), (14.5 - 22 * f, 4.5 - 2.7 * f, 28 * f)) for f in (.2, .4, .6, .8)] + [((14.5 - 22 * f, -4.5 + 2.7 * f, 28 * f), (14.5 - 22 * (f + .2), 4.5 - 2.7 * (f + .2), 28 * (f + .2))) for f in (0, .2, .4, .6)], .2, G)
    if not ruin:
        m.box(x0 - 3, -3, z, x0 + 3.6, 3, z + .25, 'flat', G, bottom=True)
        for y in (-1.1, 1.1):                                           # the wheels, 5 m across
            n = (20, 12, 7, 0)[l]; C = (x0 + .8, y, z + 2.2); P = [(C[0] + 2.5 * math.cos(6.283 * i / max(1, n)), y, C[2] + 2.5 * math.sin(6.283 * i / max(1, n))) for i in range(n)]
            [m.beam(P[i], P[(i + 1) % n], .28, .22, 'flat', G, ends=False, up=(0, 1, 0)) for i in range(n)]; [m.beam(C, P[i], .08, .08, 'flat', G, ends=False, up=(0, 1, 0)) for i in range(0, n, 2)] if l < 2 else None; m.beam((C[0] + 1.6, y, z + 4.1), (22 - 4, y, 9.0), .06, .06, 'flat', (.05, .05, .05), ends=False) if l < 2 else None
        frame(m, l, [((x0 - 2.4, sy * 2.6, z), (x0 - 2.4, sy * 2.6, z + 4.6)) for sy in (-1, 1)] + [((x0 + 3.2, sy * 2.6, z), (x0 + 3.2, sy * 2.6, z + 4.6)) for sy in (-1, 1)], .2, G) if l < 2 else None
        m.box(x0 - 3, -3.2, z + 4.6, x0 + 3.8, 3.2, z + 4.9, 'sheet', .7, bottom=l < 2) if l < 3 else None
    m.shadow(rays=16 if l < 2 else 8); return m
def brickhouse(L, D, H, st, front, pitch=16, tint=.95, cat='brick'):
    def f(l, ruin=False):
        if ruin: m = Mesh(1); m.coarse = l > 1; shell(m, l, L, D, H, cat, tint * .72 if isinstance(tint, float) else tint, int(L * 7 + H)); m.shadow(rays=16); return m
        m = Mesh(1); h = House(m, l, L, D, H, cat, tint, 1.0 if cat == 'plaster' else 0); R = Roof(L, D, H, pitch, ('gable', 'gable'), .4, .3, .10); h.walls(roof=R); R.crisp(m, 'felt', 1.0, l, 0); openings(h, 'f', front, st, 1.1); openings(h, 'b', '/'.join(r.replace('A', 'T').replace('D', 'T').replace('d', 'T') for r in front.split('/')), st, 1.1); [openings(h, s, '/'.join(['T T'] * (front.count('/') + 1)), st, 1.1) for s in 'lr']; cornice(h, R, l, None, (), 'brick' if cat == 'brick' else 'plaster', .85 if cat == 'brick' else 1.05, .12, .3); m.shadow(rays=24 if l < 2 else 10); return m
    return f
def tank(r, h, c=(.30, .295, .27)):
    def f(l, ruin=False):
        m = Mesh(1); n = (24, 16, 9, 6)[l]
        if ruin:
            g = random.Random(int(r * 9)); Z = [h * g.uniform(.25, .8) for _ in range(n)]; P = [(r * math.cos(6.283 * k / n) * g.uniform(.95, 1.03), r * math.sin(6.283 * k / n) * g.uniform(.95, 1.03)) for k in range(n)]
            for k in range(n): j = (k + 1) % n; q = [(*P[k], -1), (*P[j], -1), (*P[j], Z[j]), (*P[k], Z[k])]; m.poly(q, 'flat', RUSTY); m.poly([(x * .96, y * .96, z) for x, y, z in q][::-1], 'flat', (.02, .018, .016)); m.poly([q[3], q[2], tuple(v * w for v, w in zip(q[2], (.96, .96, 1))), tuple(v * w for v, w in zip(q[3], (.96, .96, 1)))], 'flat', dim(RUSTY, 1.2))
            m.poly([(p[0] * .97, p[1] * .97, .4) for p in P], 'flat', (.015, .014, .013))
        else:
            n = (32, 20, 12, 8)[l]; g = random.Random(int(r * 9)); A = [6.2832 * k / n for k in range(n + 1)]; p = lambda a, z, o=0.0: ((r + o) * math.cos(a), (r + o) * math.sin(a), z); hs = h * .93; top = h * 1.0; out = lambda q: unit((q[0], q[1], 0)); courses = max(3, round(h / 1.6)) if l < 2 else 1
            for i in range(courses):                                    # plates in courses, each of its own shade, the joints staggered
                z0, z1 = hs * i / courses if i else -1, hs * (i + 1) / courses; w = 4 if l == 0 else 2; t = [g.uniform(.86, 1.12) for _ in range(n // w + 2)]
                for k in range(n):
                    q = ((k + (i % 2) * w // 2) % n) // w; m.poly([p(A[k], z0), p(A[k + 1], z0), p(A[k + 1], z1), p(A[k], z1)], 'flat', dim(c, t[q] if l < 2 else 1), smooth=out)
                    if l == 0 and (k + (i % 2) * w // 2) % w == 0: e = .05 / r; m.poly([p(A[k] - e, max(0, z0), .02), p(A[k] + e, max(0, z0), .02), p(A[k] + e, z1, .02), p(A[k] - e, z1, .02)], 'flat', dim(c, .62)); [m.poly([p(A[k] + s * e * 2.6 - e * .5, z, .03), p(A[k] + s * e * 2.6 + e * .5, z, .03), p(A[k] + s * e * 2.6 + e * .5, z + .06, .03), p(A[k] + s * e * 2.6 - e * .5, z + .06, .03)], 'flat', dim(c, 1.5)) for s in (-1, 1) for z in np.linspace(max(0, z0) + .2, z1 - .2, 5)] if r < 6 else None
                if l < 2 and i: [m.poly([p(A[k], z0 - .06, .03), p(A[k + 1], z0 - .06, .03), p(A[k + 1], z0 + .06, .03), p(A[k], z0 + .06, .03)], 'flat', dim(c, .68), smooth=out) for k in range(n)]
            for k in range(n): m.poly([p(A[k], hs), p(A[k + 1], hs), (0, 0, top)], 'flat', dim(c, .88 + .16 * ((k // 2) % 2 if l < 2 else .5)))
            if l < 2:
                for k in range(n): m.poly([p(A[k], hs - .10, .10), p(A[k + 1], hs - .10, .10), p(A[k + 1], hs + .04, .10), p(A[k], hs + .04, .10)], 'flat', dim(c, .75), smooth=out); m.poly([p(A[k], hs + .04, .10), p(A[k + 1], hs + .04, .10), p(A[k + 1], hs + .04), p(A[k], hs + .04)], 'flat', dim(c, 1.1))
                for _ in range((46, 14)[l]): a = g.uniform(0, 6.28); e = g.uniform(.05, .16) / r; b = hs - .10; q = b - h * g.uniform(.05, .30); k = g.uniform(.72, .95); m.poly([p(a - e * .45, q, .035), p(a + e * .45, q, .035), p(a + e, b, .035), p(a - e, b, .035)], 'flat', tuple(x * y * k for x, y in zip(c, (.95, .74, .58))))      # rust that ran down from the rim
                m.pole((0, 0, top - .12), (0, 0, top + .35), .35, .30, 8, 'flat', dim(c, .8)); m.pole((r * .55, 0, hs), (r * .55, 0, hs + .5), .28, .28, 8, 'flat', dim(c, .7))
            if l == 0:
                X = [6.2832 * k / 16 for k in range(17)]; [m.beam(p(a, hs, -.15), p(a, hs + 1.05, -.15), .05, .05, 'flat', STEEL, ends=False) for a in X[:-1]]; [m.beam(p(a, z, -.15), p(b, z, -.15), .045, .045, 'flat', STEEL, ends=False) for a, b in zip(X, X[1:]) for z in (hs + .55, hs + 1.05)]
                for s in (-.24, .24): m.beam((s, -r - .28, 0), (s, -r - .28, hs + 1.0), .06, .06, 'flat', STEEL, ends=False)
                [m.beam((-.24, -r - .28, z), (.24, -r - .28, z), .035, .035, 'flat', STEEL, ends=False) for z in np.arange(.35, hs + .3, .35 if h < 8 else .5)]; [m.beam((s, -r - .28, z), (s, -r + .05, z), .05, .05, 'flat', STEEL, ends=False) for s in (-.24, .24) for z in (h * .25, h * .6, h * .9)]
        m.shadow(rays=12); return m
    return f
def column(l, ruin=False):                                              # a still or washing tower: 4 x 4 x 24 with rungs and platforms
    m = Mesh(1); n = (14, 9, 6, 4)[l]; h = 24 if not ruin else 9; c = (.27, .265, .25) if not ruin else RUSTY; m.box(-1.8, -1.8, -1, 1.8, 1.8, 1.2, 'ashlar', .85); m.pole((0, 0, 1.2), (0, 0, h - 1), 1.35, 1.35, n, 'flat', c, cap=ruin)
    if not ruin: m.pole((0, 0, h - 1), (0, 0, h), 1.35, .3, n, 'flat', c)
    if l < 2: [m.pole((0, 0, z), (0, 0, z + .1), 2.0, 2.0, 8, 'flat', STEEL) for z in range(6, int(h) - 1, 5)]; m.pole((1.7, 0, 1.0), (1.7, 0, h - 1.5), .22, .22, 6, 'flat', dim(c, .8)); m.beam((-1.6, -.5, 1), (-1.6, -.5, h - 1), .06, .06, 'flat', STEEL, ends=False)
    m.shadow(rays=12); return m
def heap(l, v=0):                                                       # 60 x 60 x 17, coal or slag
    m = Mesh(1); m.coarse = l > 1; r = random.Random(3 + v); n = (20, 14, 9, 6)[l]; prof = [(30, -1.5), (27, 2), (17, 9.5), (8, 15), (3, 17), (0, 17.2)]; prof = prof if l < 2 else [prof[0], prof[2], prof[4], prof[5]] if l == 2 else [prof[0], prof[3]]
    ring = [[(q * (1 + .10 * r.uniform(-1, 1)) * math.cos(6.283 * k / n) * (1.0 if v == 0 else 1.05), q * (1 + .10 * r.uniform(-1, 1)) * math.sin(6.283 * k / n), z + r.uniform(-.4, .4) * (z > 0)) for k in range(n)] for q, z in prof]; c = [(.030, .029, .030), (.11, .085, .075)][v]
    for a, b in zip(ring, ring[1:]):
        for k in range(n): j = (k + 1) % n; [m.poly(t, 'flat', dim(c, r.uniform(.75, 1.3))) for t in ([a[k], a[j], b[j]], [a[k], b[j], b[k]]) if len({tuple(round(x, 2) for x in p) for p in t}) == 3]
    if l == 3: m.poly(ring[-1], 'flat', c)
    return m
def hangar(l, ruin=False):                                              # 44 x 34 x 10.6, doors the whole front
    m = Mesh(1); m.coarse = l > 1; L, D, H = 44.0, 34.0, 7.4
    if ruin: shell(m, l, L, D, H, 'sheet', (.45, .36, .32), 31, low=.15); (frame(m, l, [((x, -D / 2 + 1, H), (x + 2 * (-1) ** i, 2, 2.5 + i % 2)) for i, x in enumerate(range(-20, 21, 5))] + [((x, D / 2 - 1, H), (x - 1.5, 3, 1.5)) for x in range(-20, 21, 5)], .3, RUSTY) if l < 2 else None); m.shadow(rays=12); return m
    n = (10, 6, 4, 2)[l]; arc = [(-D / 2 + D * i / n, H + 3.2 * math.sin(math.pi * i / n) ** .9) for i in range(n + 1)]                                       # a flat vault over the whole depth
    for (y0, z0), (y1, z1) in zip(arc, arc[1:]): m.poly([(-L / 2 - .3, y0, z0), (L / 2 + .3, y0, z0), (L / 2 + .3, y1, z1), (-L / 2 - .3, y1, z1)], 'felt', (.95, 1.02, .85), .5, (1, 0, 0), plain=l > 2)
    for s in (-1, 1): q = [(s * L / 2, -D / 2, -1.5), (s * L / 2, D / 2, -1.5)] + [(s * L / 2, y, z) for y, z in arc[::-1]]; m.poly(q if s > 0 else q[::-1], 'plaster', (.62, .64, .52), 1.0, (0, s, 0), (0, 0, 0), plain=l > 2)
    h = House(m, l, L, D, H, 'plaster', (.62, .64, .52), 1.0); h.walls('b'); [h.cell(k, u, 4.2, 2.6, 2.0, 'shop', 2) for k in 'lr' for u in (-11, -5.5, 0, 5.5, 11)]; [h.cell('b', u, 4.2, 2.6, 2.0, 'shop', 2) for u in range(-18, 19, 6)]
    N = 10 if l < 3 else 1
    for i in range(N): x0, x1 = -L / 2 + L * i / N, -L / 2 + L * (i + 1) / N; y = -D / 2 - (.25 if i % 2 else 0); m.poly([(x0, y, -.2), (x1, y, -.2), (x1, y, H - .3), (x0, y, H - .3)], 'sheet', (.72, .76, .62), 0, plain=l > 2); m.cell((x0 + .5, y - .03, 4.4), (1, 0, 0), (0, 0, 1), L / N - 1, 1.7, 'shop') if l < 3 else None
    m.box(-L / 2 - .3, -D / 2 - .5, H - .3, L / 2 + .3, -D / 2, H + .5, 'plaster', (.60, .62, .50), bottom=True); m.shadow(rays=16 if l < 2 else 8); return m
def tower(l, ruin=False):                                               # airfield office with a glazed room and a mast, 14 x 12 x 19
    m = brickhouse(14, 9, 7.0, 3.4, 'T D T T/T T T T', 3, (.98, .96, .88), 'plaster')(l, ruin)
    if ruin: return m
    n = 8; lathe(m, l, 3.0, -2.0, [(3.0, 7.0), (3.0, 8.0)], n, 'plaster', (.98, .96, .88), 1.0, math.pi / 8, False); lathe(m, l, 3.0, -2.0, [(2.9, 8.0), (3.0, 10.2)], n, 'flat', (.05, .07, .075), 0, math.pi / 8, False); lathe(m, l, 3.0, -2.0, [(3.5, 10.2), (3.5, 10.45), (0, 10.6)], n, 'felt', 1.0, 0, math.pi / 8, False)
    if l < 2: [m.beam((3 + 2.98 * math.cos(a), -2 + 2.98 * math.sin(a), 8), (3 + 3.05 * math.cos(a), -2 + 3.05 * math.sin(a), 10.2), .12, .12, 'flat', (.5, .5, .46), ends=False) for a in np.arange(math.pi / 8, 6.4, math.pi / 4)]
    if l < 3: m.pole((-5, 2, 7), (-5, 2, 19), .12, .05, 5, 'flat', (.5, .48, .45))
    return m
def hut(l, ruin=False):                                                 # 17 x 7 x 5, boards under felt
    if ruin: m = Mesh(0); shell(m, l, 17, 7, 2.4, 'boards', .28, 41, thick=.15, low=.1); m.shadow(rays=12); return m
    return dwelling(l, 0, (17, 7, 2.9), 28, ('gable', 'gable'), (.35, .3), ('boards', (1.05, 1.05, .9), 0), None, ('felt', 1.0), None, 'w w w d w w w w', 'w w w w w d w w', 'd', 'w', 2.9, .95, ((-4, .02, .8), (4, .02, .8)), (), 507)
B = {'BlastFurnace': furnace, 'Stack': stack, 'HallBay': hallbay, 'Tank': tank(9, 10), 'Column': column, 'WindingTower': winding, 'EngineHouse': brickhouse(20, 13, 10.6, 9.0, 'T T A T T', 20), 'Office': brickhouse(16, 44, 14.6, 3.5, 'T T D T/T T T T/T T T T/T T T T', 14, .98), 'Hangar': hangar, 'ControlTower': tower, 'Hut': hut, 'FuelTank': tank(4, 5, (.16, .18, .13))}
MODELS = {f'{n}_1': (lambda l, f=f: f(l)) for n, f in B.items()} | {f'{n}_Ruin_1': (lambda l, f=f: f(l, True)) for n, f in B.items()} | {'Heap_1': lambda l: heap(l, 0), 'Heap_2': lambda l: heap(l, 1)}
def build(only=None): return {n: model(n, [f(l) for l in range(4)], thin=int(n in ('Stack_Ruin_1', 'BlastFurnace_Ruin_1', 'Tank_Ruin_1', 'FuelTank_Ruin_1')), kind='big') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('works', build().values(), 'big')
