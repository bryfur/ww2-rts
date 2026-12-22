# What stands in a farmyard and by the road: wells, fences, stacks, sheds, crosses.
# Sources: Poskladane z okruchow, Zeszyty Wiejskie (Leczyca farm): well casing of planks between posts, water drawn with a sweep; picket fence to the road,
#   pole fence elsewhere; cellar with walls of clay under a rafter roof; cow house, stable and sty under one hipped roof, 'brog' for hay; pillar shrine and box shrine.
# Sizes are ours, from what a man needs: well casing 1.1 m square and 0.85 m high, sweep post 4.2 m, beam 7 m, fences 1.1 to 1.3 m, a hay stack of one cart load 3.4 m across.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from house import *

def well_sweep(l):                                                      # studnia z zurawiem
    m = Mesh(0); w = .55
    for k, (x0, y0, x1, y1) in enumerate(((-w, -w, w, -w + .08), (-w, w - .08, w, w), (-w, -w, -w + .08, w), (w - .08, -w, w, w))): m.box(x0, y0, -.4, x1, y1, .85, 'boards', .95) if l < 2 else None
    if l >= 2: m.box(-w, -w, -.2, w, w, .85, 'boards', .9, top='boards', plain=l > 2)
    if l < 2: m.poly([(-w, -w, .55), (w, -w, .55), (w, w, .55), (-w, w, .55)], 'flat', (.012, .014, .016))
    if l == 0:
        for x in (-w, w):
            for y in (-w, w): m.box(x - .07, y - .07, -.4, x + .07, y + .07, .95, 'boards', .7, grain=True)
        m.pole((.75, -.45, 0), (.75, -.45, .28), .13, .17, 7, 'boards', .9, cap=False); m.poly([(.75 + .15 * math.cos(a), -.45 + .15 * math.sin(a), .22) for a in np.linspace(0, 6.283, 7)[:-1]], 'flat', (.05, .06, .07))
    n = 6 if l == 0 else 3; px = -2.9; m.coarse = l > 1
    m.pole((px, 0, -.8), (px, 0, 4.2), .13, .09, n, 'boards', .8, cap=False)
    a, b = (px - 2.6, .05, 2.75), (px + 3.0, .05, 5.65); m.pole(a, b, .11, .05, n, 'boards', .85, cap=False)
    if l < 3: m.box(px - 2.9, -.22, 2.35, px - 2.3, .32, 2.8, 'ends', .8)                                                      # its counterweight, a stump
    if l < 2: m.pole(b, (.05, .0, .9), .025, .025, 3, 'boards', .7, cap=False)
    m.shadow(rays=24, dirt=.15); return m
def well_roof(l):                                                       # a casing of round logs with a windlass under a little roof
    m = Mesh(0); w = .62; m.box(-w, -w, -.4, w, w, .85, 'logs', .95, top=False if l < 2 else 'boards', plain=l > 2)
    if l < 2: m.poly([(-w, -w, .6), (w, -w, .6), (w, w, .6), (-w, w, .6)], 'flat', (.012, .014, .016))
    if l < 3:
        for x in (-w - .06, w + .06): m.box(x - .06, -.06, -.3, x + .06, .06, 2.15, 'boards', .75, top=False, grain=True)
        if l < 2: m.pole((-w, 0, 1.25), (w, 0, 1.25), .11, .11, 6, 'boards', .85, cap=False)
    R = Roof(1.5, 1.2, 1.95, 42, over=.25, overg=.22, thick=.05); R.crisp(m, 'shingle', .95, l); m.shadow(rays=24); return m

WORN = (1.75, 1.74, 1.68)                                                # boards and poles gone silver grey
def fence(l, kind):
    """5 m along x, posts at -2.5, 0 and (belonging to the next piece) 2.5."""
    m = Mesh(0); r = random.Random(3); h = {'wattle': 1.15, 'picket': 1.15, 'board': 1.45, 'rail': 1.1}[kind]
    for x in ((-2.5, 0) if l < 2 else ()): m.box(x - .06, -.06, -.6, x + .06, .06, h + .12, 'boards', dim(WORN, .95), grain=True) if l == 0 else m.box(x - .06, -.06, -.3, x + .06, .06, h + .1, 'boards', dim(WORN, .95), top=False)
    if kind == 'rail':
        for z in (.45, .95): m.pole((-2.5, -.08, z + r.uniform(-.04, .04)), (2.5, -.08, z + r.uniform(-.04, .04)), .055, .045, 5 if l == 0 else 3, 'boards', WORN, cap=False)
        m.shadow(.40, rays=12); return m
    mat = 'wattle' if kind == 'wattle' else 'boards'; t = {'wattle': (1.25, 1.22, 1.15), 'picket': dim(WORN, 1.1), 'board': WORN}[kind]
    if kind == 'picket' and l == 0:
        for z in (.35, .9): m.box(-2.5, .0, z - .04, 2.5, .05, z + .04, 'boards', dim(WORN, .9))
        for i in range(38): x = -2.46 + i * .131; k = r.uniform(-.03, .03); q = h + r.uniform(-.05, .04); f = [(x - .04, -.03, .05), (x + .04, -.03, .05), (x + .04 + k, -.03, q - .06), (x + k, -.03, q), (x - .04 + k, -.03, q - .06)]; m.poly(f, 'boards', dim(t, r.uniform(.85, 1.1)), shift=i * .77); m.poly([(a, .0, c) for a, _, c in f][::-1], 'boards', dim(WORN, .85), shift=i * .77)
    else:
        n = 6 if l == 0 else 1; X = [-2.5 + 5 * i / n for i in range(n + 1)]; Z = [h + (r.uniform(-.06, .06) if 0 < i < n else 0) for i in range(n + 1)]; B = [.05 * math.sin(i * 1.9) if kind == 'wattle' else 0 for i in range(n + 1)]
        for i in range(n):
            f = [(X[i], B[i] - .03, 0), (X[i + 1], B[i + 1] - .03, 0), (X[i + 1], B[i + 1] - .03, Z[i + 1]), (X[i], B[i] - .03, Z[i])]; k = .6 if kind == 'picket' else 1; m.poly(f, mat, dim(t, k), n=(0, -1, 0), plain=l > 2); m.poly([(a, b + .06, c) for a, b, c in f][::-1], mat, dim(t, .9 * k), n=(0, 1, 0), plain=l > 2)
            if l == 0: m.poly([(X[i], B[i] - .03, Z[i]), (X[i + 1], B[i + 1] - .03, Z[i + 1]), (X[i + 1], B[i + 1] + .03, Z[i + 1]), (X[i], B[i] + .03, Z[i])], mat, dim(t, 1.05), n=(0, 0, 1))
    m.shadow(.40, rays=12); return m

def mound(m, l, prof, n, mat, tint, seed=1, rough=.05, stretch=1.0):
    """A turned heap; with fewer sides it still covers the same ground: prof = [(radius, height) ...] from the ground up."""
    m.coarse = l > 1; r = random.Random(seed); n0 = n; n = max(5, round(n * (1, .7, .5, .4)[l])); fat = math.sqrt(n0 * math.sin(6.2832 / n0) / (n * math.sin(6.2832 / n))); prof = prof if l < 2 else [prof[0], prof[1], prof[-3], prof[-1]] if l == 2 and len(prof) > 4 else [prof[0], prof[len(prof) // 2], prof[-1]]
    ring = [[(q * fat * (1 + rough * r.uniform(-1, 1)) * math.cos(6.283 * k / n) * stretch, q * fat * (1 + rough * r.uniform(-1, 1)) * math.sin(6.283 * k / n), z + rough * r.uniform(-.5, .5) * (z > .1)) for k in range(n)] for q, z in prof]
    for a, b, (q0, z0), (q1, z1) in zip(ring, ring[1:], prof, prof[1:]):
        for k in range(n):
            j = (k + 1) % n; s = lambda p: unit((p[0] / stretch / max(.1, math.hypot(p[0], p[1])), p[1] / max(.1, math.hypot(p[0], p[1])), max(.05, (q0 - q1) / max(.1, z1 - z0))))
            for t in ((a[k], a[j], b[j]), (a[k], b[j], b[k])):
                if len({tuple(round(c, 3) for c in p) for p in t}) == 3: m.poly(list(t), mat, tint, .3, unit((-math.sin(6.283 * (k + .5) / n), math.cos(6.283 * (k + .5) / n), 0)), (0, 0, 0), shift=k, n=normal(t), smooth=s, plain=l > 2)
def haystack(l, v=0):                                                   # hay round a pole, or a long rick of straw
    m = Mesh(0)
    if v == 0: mound(m, l, [(1.45, -.2), (1.70, .5), (1.62, 1.4), (1.20, 2.4), (.55, 3.2), (.02, 3.55)], 12, 'thatch', (1.0, .98, .72), 3, .05)
    elif v == 1: mound(m, l, [(1.15, -.2), (1.25, .4), (1.05, 1.2), (.6, 1.9), (.02, 2.3)], 10, 'thatch', (1.05, 1.0, .75), 5, .07)
    else:
        L, D = 9.0, 4.2
        r = random.Random(8); X = max(3 - (l == 3), round(9 / (1, 2.2, 4.5, 9)[l])); prof = [(2.0, -.3), (2.2, 1.2), (2.25, 2.3), (1.5, 3.5), (.7, 4.2), (0, 4.45)]; prof = prof if l < 2 else [prof[0], prof[2], prof[-1]]
        def at(i, s, k): x = -4.5 + 9.0 * i / X; y, z = prof[k]; e = 1 - .18 * (abs(x) / 4.5) ** 6; j = random.Random(i * 31 + k * 7 + (s > 0)); return (x * (1 - .05 * z / 4.4) + j.uniform(-.08, .08), s * y * e * (1 + j.uniform(-.04, .04)), z * e + j.uniform(-.05, .05) * (k > 0))
        for s in (-1, 1):
            for i in range(X):
                for k in range(len(prof) - 1): f = [at(i, s, k), at(i + 1, s, k), at(i + 1, s, k + 1), at(i, s, k + 1)]; f = f if s < 0 else f[::-1]; [m.poly([f[0], *t], 'thatch', (1.12, 1.06, .80), .3, (1, 0, 0), plain=l > 2) for t in ((f[1], f[2]), (f[2], f[3])) if len({tuple(round(c, 3) for c in p) for p in (f[0], *t)}) == 3]
        for e, i in ((-1, 0), (1, X)):
            P = [at(i, -1, k) for k in range(len(prof))] + [at(i, 1, k) for k in range(len(prof) - 2, -1, -1)]; P = P if e < 0 else P[::-1]; m.poly(P, 'thatch', (1.05, 1.0, .76), .3, (0, e, 0), plain=l > 2)
    if l == 0 and v < 2: m.pole((0, 0, 2), (0, 0, (4.1, 2.8)[v]), .05, .04, 4, 'boards', .8)
    m.shadow(rays=24, dirt=0); return m
def brog(l):                                                            # hay under a roof that slides on four poles
    m = Mesh(0); w = 2.1; m.box(-w + .15, -w + .15, -.2, w - .15, w - .15, 2.7, 'thatch', (1.05, 1.02, .76), .3, plain=l > 2)
    if l < 3:
        for x in (-w, w):
            for y in (-w, w): m.pole((x, y, -.8), (x, y, 5.4), .10, .07, 5 if l == 0 else 3, 'boards', .8, cap=False)
    R = Roof(4.4, 4.4, 3.5, 40, (('hip', 40), ('hip', 40)), .35, .35, .22); R.soft(m, .95, l, random.Random(9), .04, riders=False); m.shadow(rays=24, dirt=.1); return m
def woodpile(l, v=0):
    m = Mesh(0); L, D, H = ((3.4, .9, 1.3), (2.2, 1.0, 1.0))[v]
    if v == 1 and l > 1: m.pole((0, 0, -.1), (0, 0, 2.9), 1.2, .12, (0, 0, 6, 4)[l], 'boards', .8, cap=False, plain=l > 2)
    elif v == 0:
        m.box(-L / 2, -D / 2, -.1, L / 2, D / 2, H, 'ends', 1.0, sides='fb', top='boards', plain=l > 2); m.box(-L / 2, -D / 2, -.1, L / 2, D / 2, H, 'boards', .8, sides='lr', top=False, plain=l > 2)
        if l < 3: m.poly([(-L / 2 - .1, -D / 2 - .15, H + .02), (L / 2 + .1, -D / 2 - .15, H + .02), (L / 2 + .1, D / 2 + .1, H + .28), (-L / 2 - .1, D / 2 + .1, H + .28)], 'boards', .75, 0, (1, 0, 0))
        if l == 0: [m.box(x - .05, -D / 2 - .1, -.2, x + .05, -D / 2, H, 'boards', .7, grain=True) for x in (-L / 2 + .05, L / 2 - .05)]
    else:                                                               # a stack of poles leaning together
        r = random.Random(12)
        for i in range((14, 7)[l]): a = 6.283 * i / (14, 7)[l]; m.pole((1.15 * math.cos(a), 1.15 * math.sin(a), -.1), (r.uniform(-.12, .12), r.uniform(-.12, .12), r.uniform(2.6, 3.4)), .07, .035, 4 if l == 0 else 3, 'boards', r.uniform(.75, 1.05), cap=False)
    m.shadow(rays=16, dirt=.1); return m
def dung(l):                                                            # straw and dung, forked up square and steaming
    m = Mesh(0); mound(m, l, [(2.05, -.15), (1.95, .30), (1.55, .85), (.8, 1.1), (.02, 1.15)], 14, 'thatch', (.36, .29, .22), 21, .16, 1.35)
    if l == 0: r = random.Random(5); [mound(m, 1, [(.55, .2), (.35, 1.0 + .3 * i), (.02, 1.15 + .3 * i)], 7, 'thatch', (.62, .54, .38), 30 + i, .10) for i in range(1)]
    m.shadow(rays=16, dirt=0); return m
def cellar(l):                                                          # a root cellar under turf, its front of logs
    m = Mesh(0); mound(m, l, [(2.5, -.3), (2.35, .4), (1.7, 1.25), (.7, 1.75), (.02, 1.85)], 12, 'dirt', (.62, .74, .38), 23, .05, 1.0); m.box(-1.05, -2.65, -.3, 1.05, -1.6, 1.75, 'logs', .95, top='boards', plain=l > 2)
    if l < 2: m.cell((-.45, -2.70, .02), (1, 0, 0), (0, 0, 1), .9, 1.45, 'door')
    m.shadow(rays=24); return m
def cross(l, v=0):                                                      # wooden cross by the road, or a limed pillar with a niche
    m = Mesh(0); k = l > 2
    if v == 0:
        m.box(-.10, -.10, -.9, .10, .10, 5.0, 'boards', .72, top=False if l else 'boards', grain=l < 3, plain=k); m.box(-.95, -.08, 3.75, .95, .08, 3.93, 'boards', .72, plain=k)
        if l < 2: m.poly([(-.98, -.02, 3.98), (0, -.02, 5.12), (0, -.13, 5.12), (-.98, -.13, 3.98)][::-1], 'sheet' if m.page else 'felt', .9); m.poly([(.98, -.13, 3.98), (0, -.13, 5.12), (0, -.02, 5.12), (.98, -.02, 3.98)][::-1], 'sheet' if m.page else 'felt', .9); m.box(-.14, -.16, 2.9, .14, -.10, 3.7, 'plaster', (.75, .62, .5))
        if l == 0: [fence_bit(m, a) for a in range(4)]
    else:
        m.box(-.55, -.55, -.5, .55, .55, .5, 'plaster', .95, plain=k); m.box(-.40, -.40, .5, .40, .40, 2.7, 'plaster', 1.0, 1.0, plain=k); m.cell((-.25, -.42, 1.65), (1, 0, 0), (0, 0, 1), .5, .75, 'dark', 3.0) if l < 2 else None; Roof(.8, .8, 2.7, 45, (('hip', 45), ('hip', 45)), .14, .14, .06).crisp(m, 'shingle', 1.0, l)
        if l < 2: m.box(-.02, -.02, 3.2, .02, .02, 3.75, 'flat', .05); m.box(-.14, -.02, 3.5, .14, .02, 3.54, 'flat', .05)
    m.shadow(rays=24); return m
def fence_bit(m, a):
    b = Mesh(0)
    for i in range(7): x = -.9 + .3 * i; b.box(x - .03, -1.02, -.1, x + .03, -.98, .85, 'boards', 1.15, top=False)
    b.box(-.95, -.98, .55, .95, -.95, .62, 'boards', 1.0); m.put(b, a * math.pi / 2)
def yard(l, v=0):
    """What lies about a farm, as one piece of some 7 x 6 m: to be put between house and barn."""
    m = Mesh(0); r = random.Random(40 + v)
    if v == 0:
        m.put(dung(l), .2, (1.2, .8, 0), .9); m.put(woodpile(l, 1), 0, (-2.4, 1.4, 0), .9) if l < 3 else None
        if l < 2: m.box(-1.6, -2.4, -.1, .2, -1.8, .45, 'boards', .9, top=False); m.poly([(-1.55, -2.35, .36), (.15, -2.35, .36), (.15, -1.85, .36), (-1.55, -1.85, .36)], 'flat', (.05, .06, .07))                             # trough
        if l == 0: ladder(m, (-3.2, -.6, 0)); m.box(1.7, -2.4, 0, 2.5, -1.6, .5, 'boards', .95); m.poly([(1.6, -2.5, .5), (2.1, -2.5, .85), (2.1, -1.5, .85), (1.6, -1.5, .5)], 'boards', .8, 0, (0, 1, 0)); m.poly([(2.1, -2.5, .85), (2.6, -2.5, .5), (2.6, -1.5, .5), (2.1, -1.5, .85)], 'boards', .9, 0, (0, 1, 0))      # kennel
    else:
        m.put(woodpile(l, 0), 1.57, (2.4, .3, 0)) if l < 3 else None; m.put(haystack(l, 1), 0, (-1.6, .9, 0), .85)
        if l < 2:
            for i, (x, y) in enumerate(((-.2, -1.9), (.35, -2.2), (-.9, -2.3))): m.pole((x, y, -.05), (x, y, (.75, .55, .8)[i]), .24, .29, 7 if l == 0 else 5, 'boards', .9)                                                  # barrels
            m.box(1.0, -2.6, .02, 3.2, -1.7, .18, 'boards', .85)
    m.poly([(2.9 * math.cos(a) * 1.25, 2.6 * math.sin(a), .012) for a in np.linspace(0, 6.283, (12, 9, 7, 6)[l])[:-1]], 'dirt', .9, plain=l > 2)
    m.shadow(rays=16, dirt=.1); return m
def ladder(m, at):
    for x in (-.22, .22): m.beam((at[0] + x, at[1], 0), (at[0] + x, at[1] + 1.0, 3.6), .06, .05, 'boards', .95, ends=False)
    for i in range(9): z = .35 + i * .37; m.beam((at[0] - .22, at[1] + z / 3.6, z), (at[0] + .22, at[1] + z / 3.6, z), .035, .035, 'boards', .9, ends=False)

def stable(l, v=0):
    """Cow house with stable and sty. v 0: clay walls, hipped straw roof. 1: boards on posts, half-hipped. 2: logs, straw, small."""
    m = Mesh(0); r = random.Random(300 + v); L, D, plate = [(12.0, 5.6, 2.6), (10.4, 5.4, 2.7), (8.4, 4.8, 2.5)][v]
    R = Roof(L, D, plate, [46, 46, 48][v], [(('hip', 54),) * 2, (('half', .5, 60),) * 2, (('hip', 56), ('half', .5, 60))][v], .5, .4, .28); h = House(m, l, L, D, plate, ['plaster', 'boards', 'logs'][v], [(.93, .86, .74), .92, .92][v], [1.0, 0, 0][v]); h.walls(roof=R, gable='boards', gtint=.9); h.plinth(.25)
    U = [((-3.6, 'halfdoor'), (.6, 'halfdoor'), (4.4, 'door')), ((-2.8, 'halfdoor'), (2.6, 'door')), ((-1.6, 'halfdoor'), (2.6, 'door'))][v]
    for u, n in U: h.cell('f', u, .05, 1.25 if n == 'halfdoor' else .95, 1.9, n, 2)
    for u in ([-1.6, 2.6], [-.6, .7], [.6])[v]: h.cell('f', u, 1.35, .75, .42, 'stable', 1)
    for u in ([-3, 0, 3], [-2, 2], [0])[v]: h.cell('b', u, 1.35, .75, .42, 'stable', 1)
    if v == 2: h.corners()
    if l == 0: h.joists(R, 1.4, .36)
    if l < 3: m.poly([(-L / 2, -D / 2 - 1.6, .012), (L / 2 - .5, -D / 2 - 1.9, .012), (L / 2, -D / 2, .05), (-L / 2, -D / 2, .05)], 'dirt', .8)
    R.soft(m, [.86, .92, .84][v], l, r); m.shadow(rays=36 if l < 2 else 20); return m
def shed(l, v=0):
    m = Mesh(0); L, D = [(5.2, 3.8), (3.4, 2.8)][v]; plate = [2.3, 2.0][v]
    if v == 0: R = Roof(L, D, plate, 44, ('gable', ('half', .5, 58)), .4, .35, .24)
    else: R = Roof(L, D, plate - .1, 14, ('gable', 'gable'), .25, .2, .06, front=14)
    h = House(m, l, L, D, plate, 'boards', [.95, .85][v], 0); h.walls(roof=R, gable='boards'); h.cell('f', [-.8, .5][v], .05, [1.2, .9][v], [1.9, 1.75][v], ['halfdoor', 'door'][v], 2)
    if v == 0: R.soft(m, .9, l, random.Random(31), .04)
    else: R.crisp(m, 'felt', 1.0, l, 0)
    m.shadow(rays=30 if l < 2 else 16); return m
MODELS = [('Stable_Polish_1', stable, 0), ('Stable_Polish_2', stable, 1), ('Stable_Polish_3', stable, 2), ('Shed_Polish_1', shed, 0), ('Shed_Polish_2', shed, 1), ('Well_sweep_1', well_sweep, None), ('Well_roof_1', well_roof, None),
          ('Fence_wattle_1', fence, 'wattle'), ('Fence_picket_1', fence, 'picket'), ('Fence_board_1', fence, 'board'), ('Fence_rail_1', fence, 'rail'), ('Haystack_1', haystack, 0), ('Haystack_2', haystack, 1), ('Rick_1', haystack, 2), ('Hayroof_1', brog, None),
          ('Woodpile_1', woodpile, 0), ('Woodpile_2', woodpile, 1), ('Dungheap_1', dung, None), ('Cellar_1', cellar, None), ('Cross_1', cross, 0), ('Shrine_1', cross, 1), ('Yard_1', yard, 0), ('Yard_2', yard, 1)]
def build(only=None): return {n: model(n, [f(l) if v is None else f(l, v) for l in range(4)], thin=int(n.split('_')[0] in ('Fence', 'Cross', 'Well', 'Woodpile', 'Yard')), kind='house' if n.split('_')[0] in ('Stable', 'Shed', 'Rick', 'Hayroof', 'Cellar', 'Yard') else 'small') for n, f, v in MODELS if not only or n in only}
if __name__ == '__main__': start(); export('yard', build().values(), 'small')
