# Field works: bunkers of the Polish, German and French lines, wire, tank obstacles, road blocks, trench pieces. x runs along the front, the enemy is towards -y.
# Sources, general knowledge: Polish pillbox of 1939 (Wegierska Gorka, Mlawa: concrete 1.5 to 2 m thick, one storey, embrasures to the flanks, some with a steel cupola); German B-works and Regelbau of the
#   West Wall (roof slab with chamfered edge, stepped embrasure); Maginot casemate (rounded hood over embrasures in echelon, ditch before them, GFM cloche of 1.2 m on the roof, earth on roof and rear);
#   Hoeckerlinie: four or five rows of concrete teeth 0.8 to 1.5 m high; hedgehogs of three crossed rails about 1.4 m; double apron wire. Guessed: all exact measures.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from works import *
from yard import mound
CON, TURF = ('plaster', (.37, .37, .32)), ('dirt', (.62, .74, .38))
def slab(m, l, x0, y0, x1, y1, z0, z1, ch=.35, mat=CON):                # a block with chamfered upper edges
    if l > 1: return m.box(x0, y0, z0, x1, y1, z1, *mat, plain=l > 2)
    m.box(x0, y0, z0, x1, y1, z1 - ch, *mat, top=False); a = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]; b = [(x0 + ch, y0 + ch), (x1 - ch, y0 + ch), (x1 - ch, y1 - ch), (x0 + ch, y1 - ch)]
    for i in range(4): j = (i + 1) % 4; m.poly([(*a[i], z1 - ch), (*a[j], z1 - ch), (*b[j], z1), (*b[i], z1)], *mat)
    m.poly([(*p, z1) for p in b], mat[0], dim(mat[1], .9))
def slit(m, l, c, al, w=1.5, h=.55, steps=3):                           # an embrasure stepping back into the wall
    if l > 2: return
    o = cross(al, (0, 0, 1)); f = lambda u, z, d: add(add(add(c, al, u), (0, 0, 1), z), o, d); R = lambda a, b, d: [f(-a, -b, d), f(a, -b, d), f(a, b, d), f(-a, b, d)]
    if l < 2: [m.poly(R(w / 2 * (1 - .24 * i), h / 2 * (1 - .2 * i), .03 + .004 * i), CON[0], dim(CON[1], .62 - .16 * i)) for i in range(steps)]
    m.poly(R(w * .2, h * .22, .05), 'flat', .004)
def cloche(m, l, x, y, z, r=.75, h=1.0, col=(.14, .15, .13)):
    lathe(m, l, x, y, [(r * 1.05, z - .2), (r, z + h * .45), (r * .82, z + h * .75), (r * .45, z + h * .95), (0, z + h)], 16, 'flat', col)
    if l < 2: [m.box(x + r * math.cos(a) - .10, y + r * math.sin(a) - .10, z + h * .28, x + r * math.cos(a) + .10, y + r * math.sin(a) + .10, z + h * .42, 'flat', .006) for a in (-2.6, -1.57, -.5)]
def bank(m, l, x0, x1, y0, y1, h, seed=1, mat=TURF):                    # earth heaped against a wall that stands at y1, falling to y0
    n = max(1, round((x1 - x0) / (1.6, 3, 8, 30)[l])); r = random.Random(seed); X = [x0 + (x1 - x0) * i / n for i in range(n + 1)]; Z = [h * r.uniform(.9, 1.08) for _ in X]; Y = [y0 + (y1 - y0) * r.uniform(-.06, .10) for _ in X]; f = lambda q: q if y0 < y1 else q[::-1]
    for i in range(n): m.poly(f([(X[i], Y[i], -.1), (X[i + 1], Y[i + 1], -.1), (X[i + 1], y1, Z[i + 1]), (X[i], y1, Z[i])]), *mat)
    m.poly(f([(x0, y1, -.1), (x0, Y[0], -.1), (x0, y1, Z[0])]), *mat); m.poly(f([(x1, Y[-1], -.1), (x1, y1, -.1), (x1, y1, Z[-1])]), *mat)
def bunker(l, v):
    m = Mesh(1); m.coarse = l > 1
    if v == 'pl1':                                                      # heavy machine gun, fire to both flanks, cupola
        slab(m, l, -5.4, -3.6, 5.4, 4.0, -1.5, 3.0); slab(m, l, -2.6, -5.0, 2.6, -3.6, -1.5, 2.6); [slit(m, l, (s * 5.4, -1.4, 1.3), (0, s, 0)) for s in (-1, 1)]; slit(m, l, (0, -5.0, 1.3), (1, 0, 0)); cloche(m, l, 1.4, .4, 2.95, .95, .95); bank(m, l, -5.4, -2.6, -6.2, -3.6, 1.9, 1); bank(m, l, 2.6, 5.4, -6.2, -3.6, 1.9, 2)
        if l < 2: m.cell((-1.8, 4.03, .0), (-1, 0, 0), (0, 0, 1), .9, 1.8, 'dark')
    elif v == 'pl2': slab(m, l, -3.2, -2.6, 3.2, 2.6, -1.5, 2.1, .25); slit(m, l, (0, -2.6, 1.05), (1, 0, 0), 1.8, .5); m.box(-3.6, -2.8, 2.1, 3.6, 3.0, 2.5, *TURF, bottom=l < 2); bank(m, l, -5.2, -1.4, -4.6, -2.6, 1.4, 3); bank(m, l, 1.4, 5.2, -4.6, -2.6, 1.4, 4)                                    # light, turf on the roof
    elif v == 'de1':                                                    # West Wall: thick slab, embrasure behind wing walls
        slab(m, l, -5.6, -4.2, 5.6, 4.4, -1.5, 2.6, .45); slab(m, l, -4.4, -3.0, 4.4, 3.2, 2.6, 3.0, .2); slit(m, l, (-1.6, -4.2, 1.25), (1, 0, 0), 2.6, .7, 4); bank(m, l, 1.8, 5.6, -7.0, -4.2, 2.1, 5); cloche(m, l, 3.2, .8, 2.9, .85, .8); slit(m, l, (-3.0, 4.4, 1.1), (-1, 0, 0), .8, .4, 2)
        if l < 3: [m.box(x, -6.0, -1.5, x + .8, -4.2, 2.3, *CON) for x in (-4.0, 1.0)]
    elif v == 'de2': slab(m, l, -4.2, -3.4, 4.2, 3.4, -1.5, 2.4, .3); m.box(-1.8, -3.55, .3, 1.8, -3.38, 2.0, 'flat', (.13, .14, .12)); slit(m, l, (0, -3.56, 1.2), (1, 0, 0), .7, .35, 1); bank(m, l, -4.2, -2.0, -6, -3.4, 1.9, 6); bank(m, l, 2.0, 4.2, -6, -3.4, 1.9, 7)              # small work behind a steel plate
    elif v == 'fr1':                                                    # Maginot casemate, 23 x 14 m: embrasures in echelon under a rounded hood, cloches, earth behind
        slab(m, l, -13, -3.0, 5, 8.0, -1.5, 5.2, .4); n = (9, 6, 3, 1)[l]
        for i, x in enumerate((-11.0, -6.0, -1.0)): m.box(x - 2.0, -3.6 - i * .7, -1.5, x + 2.6, -3.0, 4.2, *CON); slit(m, l, (x + .2, -3.6 - i * .7, 2.0), (1, 0, 0), 2.2, .9, 4)
        P = [(-3.0 - 2.6 * math.sin(1.5708 * i / n), 5.2 - 1.0 * (1 - math.cos(1.5708 * i / n))) for i in range(n + 1)]
        for (y0, z0), (y1, z1) in zip(P, P[1:]): m.poly([(-13, y1, z1), (5, y1, z1), (5, y0, z0), (-13, y0, z0)], *CON)
        m.poly([(-13, -3.0, 4.2), (5, -3.0, 4.2), (5, -5.6, 4.2), (-13, -5.6, 4.2)], CON[0], dim(CON[1], .4)); slab(m, l, 5, -5.5, 9.5, 8.0, -1.5, 5.6, 1.2)                                        # the great ear that covers them
        cloche(m, l, -8, 2.5, 5.1, .85, 1.15); cloche(m, l, 1.5, 3.5, 5.1, 1.0, 1.2); bank(m, l, -13, 9.5, 15.5, 8.0, 5.0, 8)
        if l < 3: m.poly([(-13.2, -8.4, .03), (5.2, -8.4, .03), (5.2, -5.8, .03), (-13.2, -5.8, .03)], 'flat', (.05, .05, .04))                                                                  # the ditch
    else: slab(m, l, -2.2, -2.2, 2.2, 2.2, -1, .5, .2); cloche(m, l, 0, 0, .45, 1.15, 1.35)
    m.shadow(rays=24 if l < 2 else 10); return m
def wire(l):                                                            # 5 m of double apron fence
    m = Mesh(0); c = (.09, .07, .06); w = (.018, .03, .05, .07)[l]
    for x in ((-2.5, 0) if l < 2 else (-2.5,)): m.pole((x, 0, -.5), (x, 0, 1.3), .05, .04, 4 if l == 0 else 3, 'boards', .7, cap=False)
    if l == 0: [m.pole((x, s * 1.4, -.3), (x, s * 1.4, .3), .035, .03, 3, 'boards', .7, cap=False) for s in (-1, 1) for x in (-2.5, 0)]
    S = [(0, .35), (0, .75), (0, 1.2), (-1.4, .12), (-.93, .5), (-.45, .85), (1.4, .12), (.93, .5), (.45, .85)] if l < 2 else [(0, .4), (0, 1.1), (-1.0, .4), (1.0, .4)] if l == 2 else [(0, .9), (-.8, .4)]; n = (4, 2, 1, 1)[l]
    for y, z in S: [m.beam((-2.5 + 5 * i / n, y, z + (.05 if i % 2 else -.03)), (-2.5 + 5 * (i + 1) / n, y, z + (-.03 if i % 2 else .05)), w, w, 'flat', c, ends=False) for i in range(n)]
    return m
def hedgehog(l):
    m = Mesh(0); q, z, c = .82, .72, (.11, .075, .055)
    for d in ((1, .2, 1), (-1, .5, 1), (.1, -1, 1)):
        u = unit(d); a, b = (-u[0] * q, -u[1] * q, z - u[2] * q), (u[0] * q, u[1] * q, z + u[2] * q); m.beam(a, b, .16, .16 if l else .05, 'flat', c, ends=l < 3)
        if l == 0: m.beam(a, b, .05, .17, 'flat', c)
    return m
def teeth(l):                                                           # 6 m of dragon's teeth, five rows rising
    m = Mesh(1); m.coarse = l > 1; N = 4 if l < 3 else 2
    if l == 3:
        for i in range(5): h, y = .75 + .19 * i, -3.4 + 1.6 * i; [m.poly(q, *CON, plain=True) for q in ([(-3, y - .62, -.2), (3, y - .62, -.2), (3, y, h * .85), (-3, y, h * .85)], [(3, y + .62, -.2), (-3, y + .62, -.2), (-3, y, h * .85), (3, y, h * .85)], [(3, y - .62, -.2), (3, y + .62, -.2), (3, y, h * .85)], [(-3, y + .62, -.2), (-3, y - .62, -.2), (-3, y, h * .85)])]
        return m
    for i in range(5):
        for k in range(N):
            h = .75 + .19 * i; x = -3 + 6 / N * (k + .5 + .25 * (i % 2)); y = -3.4 + 1.6 * i; a, b = .62, .22; A, B = [[(x + sx * e, y + sy * e) for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for e in (a, b)]
            [m.poly([(*A[j], -.2), (*A[(j + 1) % 4], -.2), (*B[(j + 1) % 4], h), (*B[j], h)], *CON, plain=l > 2) for j in range(4)]
            if l < 3: m.poly([(*p, h) for p in B], *CON)
    m.shadow(rays=12); return m
def roadblock(l, v=0):                                                  # logs between posts; or a farm cart, beams and drums
    m = Mesh(0); S = (8, 6, 4, 4)[l]
    if v == 0:
        for x in ((-3, -1, 1, 3) if l < 2 else (-3, 3)): [m.pole((x, y, -.8), (x, y, 1.7), .16, .15, S, 'boards', .75) for y in (-.75, .75)]
        if l == 3: m.box(-3.5, -.4, 0, 3.5, .4, 1.6, 'logs', .9)
        else: [m.pole((-3.5, 0, .22 + .30 * i), (3.5, 0, .22 + .30 * i), .17, .15, S, 'logs', .9) for i in range(5)]
        if l < 3: [m.pole((-3.5, y, .2), (3.5, y, .2), .17, .16, S, 'logs', .85) for y in (-.36, .36)]
    else:
        r = random.Random(5); [m.pole((x, y, -.05), (x, y, .85), .28, .28, (9, 7, 5, 4)[l], 'flat', c) for x, y, c in ((-2.6, .2, (.10, .06, .045)), (-1.9, -.3, (.06, .07, .06)), (2.4, .1, (.09, .075, .06)))[:3 if l < 3 else 0]]
        m.box(-1.2, -.9, .75, 1.6, .5, .85, 'boards', .9, bottom=True); [m.beam((-1.2, y, 1.1), (1.6, y, 1.35), .05, .5, 'boards', .85) for y in (-.95, .5)]; [m.pole((x, y - .04, .55), (x, y + .04, .55), .55, .55, (12, 8, 5, 4)[l], 'boards', .7, both=True) for x in (-.8, 1.2) for y in (-1.1, .75)]; [m.beam((r.uniform(-3, 3), r.uniform(-1, 1), .1), (r.uniform(-3, 3), r.uniform(-1, 1), r.uniform(.8, 1.4)), .12, .12, 'boards', .8, ends=False) for _ in range((8, 5, 2, 0)[l])]
    m.shadow(rays=12); return m
def trench(l, v=0):
    """v 0: 5 m of trench along x, what shows above ground: parapet, parados, the dark cut with its revetment; 1: a dugout, logs under earth. The ground itself is not cut."""
    m = Mesh(0); m.coarse = l > 1; E = ('dirt', (.80, .72, .58)); n = (5, 3, 1, 1)[l]; r = random.Random(11 + v); X = [-2.5 + 5 * i / n for i in range(n + 1)]
    if v == 0:
        for s, hi, w in ((-1, .55, 1.7), (1, .40, 1.3)):
            Z = [hi * r.uniform(.8, 1.15) if 0 < i < n else hi for i in range(n + 1)]; y0, y1, y2 = s * .45, s * (.45 + w * .4), s * (.45 + w); f = (lambda q: q) if s < 0 else (lambda q: q[::-1])
            for x, z, o in ((X[0], Z[0], 0), (X[-1], Z[-1], 1)): q = [(x, y0, 0), (x, y0, .12), (x, y1, z), (x, y2, 0)]; m.poly(q if (s < 0) == bool(o) else q[::-1], *E)
            for i in range(n): a, b = X[i], X[i + 1]; m.poly(f([(a, y2, 0), (b, y2, 0), (b, y1, Z[i + 1]), (a, y1, Z[i])]), *E); m.poly(f([(a, y1, Z[i]), (b, y1, Z[i + 1]), (b, y0, .12), (a, y0, .12)]), *E)
        m.poly([(-2.5, -.45, .10), (2.5, -.45, .10), (2.5, .45, .10), (-2.5, .45, .10)], 'flat', (.018, .015, .012))
        if l < 2: [m.box(-2.5, y, .02, 2.5, y + .04, .16, 'boards', .7) for y in (-.45, .41)]; [m.beam((-2.4 + 1.6 * i, -.40, .14), (-2.4 + 1.6 * i, .40, .14), .10, .10, 'boards', .7, ends=False) for i in range(4)]
    else:
        mound(m, l, [(2.6, -.1), (2.4, .3), (1.6, .85), (.02, 1.05)], 11, 'dirt', E[1], 13, .07, 1.25); m.poly([(1.1, 2.72, .02), (-1.1, 2.72, .02), (-1.1, 2.72, .5), (1.1, 2.72, .5)], 'flat', .01)
        if l < 2: [m.pole((-1.5 + .42 * i, 1.6, .55), (-1.5 + .42 * i, 2.8, .55), .14, .14, 6 if l == 0 else 4, 'logs', .85) for i in range(8)]
    m.shadow(rays=12, dirt=0); return m
EARTH, WET, HOLE = ('dirt', (.80, .72, .58)), ('dirt', (.50, .43, .33)), (.018, .015, .012)
def rampart(m, l, path, h, crest=.45, out=.6, seed=1, fade=0, foot=.10, mat=EARTH, each=.7):
    """Thrown-up earth along `path` (points on its inner edge, the hole to the left of the way): up to `h` at `crest` from the edge, down to the ground `out` further on.
    fade: over how many metres it dies away at both ends (0: cut off square and closed, so that pieces meet)."""
    r = random.Random(seed); P = [path[0]]; each = each * (1, 1.8, 4, 9)[l]
    for a, b in zip(path, path[1:]): n = max(1, round(math.dist(a, b) / each)); P += [(a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n) for i in range(1, n + 1)]
    if l > 1 and len(path) > 5: P = path[::2 if l == 2 else 3] + ([path[-1]] if (len(path) - 1) % (2 if l == 2 else 3) else [])
    L = [0.0]
    for a, b in zip(P, P[1:]): L.append(L[-1] + math.dist(a, b))
    R = []
    for i, p in enumerate(P):
        a, b = P[max(0, i - 1)], P[min(len(P) - 1, i + 1)]; d = math.dist(a, b) or 1; o = ((b[1] - a[1]) / d, -(b[0] - a[0]) / d); e = min(1, min(L[i], L[-1] - L[i]) / fade) ** .7 if fade else 1; end = i in (0, len(P) - 1); j = 1 if end else r.uniform(.84, 1.16); q = 1 if end else r.uniform(.88, 1.14)
        R.append(((*p, foot), (p[0] + o[0] * crest * q, p[1] + o[1] * crest * q, max(foot * .5, h * e * j)), (p[0] + o[0] * (crest + out * (.35 + .65 * e)) * q, p[1] + o[1] * (crest + out * (.35 + .65 * e)) * q, 0.0)))
    for a, b in zip(R, R[1:]):
        for k in (0, 1): m.poly([a[k + 1], b[k + 1], b[k]], *mat) if a[k] != b[k] else None; m.poly([a[k + 1], b[k], a[k]], *mat)
    if not fade:
        for c, sg in ((R[0], 1), (R[-1], -1)): q = [(*c[0][:2], 0), c[2], c[1], c[0]]; m.poly(q if sg > 0 else q[::-1], *mat)
def arc(cx, cy, rx, ry, a0, a1, n): return [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / n)), cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]
def floor(m, P, z=.06, col=HOLE): c = (sum(p[0] for p in P) / len(P), sum(p[1] for p in P) / len(P)); [m.poly([(*a, z), (*b, z), (*c, z)], 'flat', col) for a, b in zip(P, P[1:] + P[:1])]
# What men dig for themselves. The ground is not cut: a dark floor lies just over it and hides whatever stands lower. DEPTH: how far below the ground a man (or a gun) has to be drawn.
DEPTH = {'Scrape_1': 0.0, 'Foxhole_1': 0.95, 'Foxhole_2': 0.95, 'Nest_1': 0.60, 'GunPit_1': 0.25, 'Trench_Half_1': 0.60, 'Trench_1': 1.10, 'Trench_CornerLeft_1': 1.10, 'Trench_CornerRight_1': 1.10, 'Trench_T_1': 1.10}
def dig(l, what):
    m = Mesh(0); m.coarse = l > 1; n = (10, 7, 6, 6)[l]
    if what == 'Scrape_1':                                              # one man lying, head to the enemy: 1.9 x 0.7 m
        floor(m, arc(0, .45, .36, 1.0, 0, 360, (9, 6, 4, 4)[l])[:-1], .025, linear((.33, .28, .22))); rampart(m, l, arc(0, -.25, .42, .42, -200, 20, 6), .25, .26, .38, 3, .5, .03, each=9)
    elif what in ('Foxhole_1', 'Foxhole_2'):                            # one or two men standing: 0.8 x 0.7 or 1.8 x 0.7 m
        w = .40 if what[-1] == '1' else .90; floor(m, [(-w, -.35), (w, -.35), (w, .38), (-w, .38)], .07); rampart(m, l, [(-w, .38), (-w, -.05), (-w * .7, -.36), (0, -.38), (w * .7, -.36), (w, -.05), (w, .38)], .32, .34, .50, 5, .55, .07, each=9)
        if l == 0: m.beam((-w, .40, .06), (w, .40, .06), .10, .06, *EARTH)
    elif what == 'Nest_1':                                              # a machine gun with its crew: 2.4 x 1.7 m, the gun on a bank of earth in front
        Q = [(-1.2, .85), (-1.25, -.4), (-.6, -.85), (.6, -.85), (1.25, -.4), (1.2, .85)]; floor(m, Q, .06); rampart(m, l, [(-1.2, .9), (-1.28, .2), (-1.2, -.45), (-.6, -.88), (0, -.92), (.6, -.88), (1.2, -.45), (1.28, .2), (1.2, .9)], .42, .45, .65, 7, .6, .06, each=9)
        if l < 2: m.box(-.45, -.84, .05, .45, -.40, .24, *EARTH); m.box(.75, .30, .05, 1.10, .62, .28, 'boards', 1.0)      # and its ammunition
    elif what == 'GunPit_1':                                            # a field gun: 6 m across outside, open to the rear by 2.4 m
        A = arc(0, 0, 2.15, 2.15, 146, 394, 12); floor(m, arc(0, 0, 2.2, 2.2, 0, 360, (14, 10, 7, 5)[l])[:-1], .05, linear((.27, .225, .175))); rampart(m, l, A, .62, .50, .55, 9, .8, .05, each=9)
        if l < 2:
            for x, y, a in ((-2.55, 1.1, .4), (2.6, .9, -.3)): m.box(-.45, -.25, 0, .45, .25, .38, 'boards', .95, turn=a, at=(x, y, 0))                                                                                        # boxes of shell
            m.poly([(-1.15, 1.85, .055), (-1.0, 1.85, .055), (-1.0, 3.4, .015), (-1.15, 3.4, .015)][::1], *WET); m.poly([(1.0, 1.85, .055), (1.15, 1.85, .055), (1.15, 3.4, .015), (1.0, 3.4, .015)], *WET)                      # ruts
    else:
        half = what == 'Trench_Half_1'; g, hf, hb = (.38, .38, .22) if half else (.45, .55, .40); of, ob = (.45, .30) if half else (1.02, .78); cf, cb = (.42, .30) if half else (.68, .52)
        if what == 'Trench_T_1':
            floor(m, [(-2.5, -g), (2.5, -g), (2.5, g), (g, g), (g, 2.9), (-g, 2.9), (-g, g), (-2.5, g)], .10); m.tri.clear(); [floor(m, q, .10) for q in ([(-2.5, -g), (2.5, -g), (2.5, g), (-2.5, g)], [(-g, g), (g, g), (g, 2.9), (-g, 2.9)])]
            rampart(m, l, [(-2.5, -g), (2.5, -g)], hf, cf, of, 21, 0, .12); rampart(m, l, [(g, 2.9), (g, g + .02), (2.5, g)][::-1], hb, cb, ob, 22, 0, .12); rampart(m, l, [(-2.5, g), (-g, g + .02), (-g, 2.9)][::-1], hb, cb, ob, 23, 0, .12)
        else:
            t = {'Trench_CornerLeft_1': 1, 'Trench_CornerRight_1': -1}.get(what, 0) * math.radians(45); c, s = math.cos(t), math.sin(t); E = (2.5 * c, 2.5 * s); k = math.tan(t / 2) * g; F = [(-2.5, -g), (k, -g), (E[0] + s * g, E[1] - c * g)]; K = [(-2.5, g), (-k, g), (E[0] - s * g, E[1] + c * g)]      # the bend is in the middle, the piece goes on 45 degrees to the left or right
            if not t: F, K = [F[0], (2.5, -g)], [K[0], (2.5, g)]
            for a, b, d, e in zip(F, F[1:], K[1:], K): floor(m, [a, b, d, e], .10)
            rampart(m, l, F, hf, cf, of, 31, 0, .12); rampart(m, l, K[::-1], hb, cb, ob, 32, 0, .12)
    m.shadow(rays=10, dirt=0, strength=.4); return m
MODELS = {n: (lambda l, n=n: dig(l, n)) for n in DEPTH if n != 'Trench_1'} | {f'Bunker_{n}': (lambda l, v=v: bunker(l, v)) for n, v in (('Polish_1', 'pl1'), ('Polish_2', 'pl2'), ('German_1', 'de1'), ('German_2', 'de2'), ('French_1', 'fr1'), ('French_2', 'cloche'))} | {'Wire_1': wire, 'Hedgehog_1': hedgehog, 'Teeth_1': teeth, 'Roadblock_1': lambda l: roadblock(l, 0), 'Roadblock_2': lambda l: roadblock(l, 1), 'Trench_1': lambda l: dig(l, 'Trench_1'), 'Dugout_1': lambda l: trench(l, 1)}
def build(only=None): return {n: model(n, [f(l) for l in range(4)], thin=int(n[:6] != 'Bunker' or n == 'Bunker_French_2'), depth=DEPTH.get(n, 0.0), kind='big') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('field', build().values(), 'big')
