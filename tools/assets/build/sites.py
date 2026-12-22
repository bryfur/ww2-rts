# What is being built: stages of bunkers, barracks and hangars, and the things of a building site; the works of Czechoslovakia. x along the front, the enemy or the street towards -y.
# X_Pit_n, X_Steel_n, X_Concrete_n (in its shuttering), then X_n itself, and X_Camo_n: the same place and footprint. X_Site_1, _2: walls between scaffolds, then the roof timbers.
# Sources
#  de.wikipedia Westwall: programme of the engineers from 1936 with walls of 30 cm and more, Limes programme of 1938: Regelbau 10 alone 3,471 times, walls and roof 1.5 m; poured in one go, up to 36 hours;
#    teeth in four rows (1938) or five (1939). de.wikipedia Regelbau: classes A 3.5 m to D 0.3 m.
#  cs.wikipedia Lehke opevneni vz. 37: nearly 10,000 built in two years, type A (85 %) with two loopholes to the flanks behind "ears", front and roof 80 or 120 cm, stones and earth heaped on the enemy's side, grille and
#    crooked entrance behind, one or two periscopes. en.wikipedia Czechoslovak border fortifications: 264 heavy blockhouses and 10,014 light ones finished by September 1938, thickest wall in front under boulders.
#  Guessed: all outer sizes (light work 8.6 x 4.8 m, heavy one 21 x 12 m), and everything on the building sites.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from field import *
EARTH2, SHUT, BAR, RAW = ('dirt', (.92, .82, .66)), ('boards', (1.25, 1.12, .85)), (.13, .065, .04), ('plaster', (.60, .60, .57))
def ring(m, l, L, D, h, w, seed, gap=True):                             # the earth thrown up round a pit; open behind (+y) for the barrows
    r = random.Random(seed); a, b = L / 2, D / 2; S = [((-a - w, -b - w), (a + w, -b - w), 0), ((a + w, -b - w), (a + w, b), 1), ((-a - w, b), (-a - w, -b - w), 1)]
    for (x0, y0), (x1, y1), _ in S:
        q = math.hypot(x1 - x0, y1 - y0); ux, uy = (x1 - x0) / q, (y1 - y0) / q; n = max(1, round(q / (1.8, 3, 7, 30)[l])); f = lambda t, d, z: (x0 + ux * t - uy * d, y0 + uy * t + ux * d, z); H = [h * r.uniform(.75, 1.15) if 0 < i < n else h * .7 for i in range(n + 1)]
        for i in range(n):
            t0, t1 = q * i / n, q * (i + 1) / n; P = [(-w * .6, -.1), (w * .35, 1), (w * .95, .02)]
            for (d0, z0), (d1, z1) in zip(P, P[1:]): g = lambda t, d, z, k: f(t, d, z if z != 1 else H[k]); m.poly([g(t0, d0, z0, i), g(t1, d0, z0, i + 1), g(t1, d1, z1, i + 1), g(t0, d1, z1, i)], EARTH2[0], dim(EARTH2[1], r.uniform(.85, 1.1)), plain=l > 2)
def cone(m, l, x, y, R, h, mat, tint, seed=1, z0=-.1):
    r = random.Random(seed); n = (11, 8, 6, 4)[l]; P = [(x + R * r.uniform(.88, 1.1) * math.cos(6.283 * i / n), y + R * r.uniform(.88, 1.1) * math.sin(6.283 * i / n), z0) for i in range(n)]; Q = [((p[0] - x) * .5 + x, (p[1] - y) * .5 + y, z0 + (h - z0) * r.uniform(.62, .74)) for p in P]
    for i in range(n): j = (i + 1) % n; m.poly([P[i], P[j], Q[j]], mat, tint); m.poly([P[i], Q[j], Q[i]], mat, tint); m.poly([Q[i], Q[j], (x, y, h)], mat, tint)
def bars(m, l, x0, y0, x1, y1, z0, z1):                                   # reinforcement: a cage of rods
    w = (.05, .07, .12, .2)[l]; s = (.7, 1.2, 2.4, 9)[l]; nx, ny, nz = max(1, round((x1 - x0) / s)), max(1, round((y1 - y0) / s)), max(1, round((z1 - z0) / s))
    for i in range(nx + 1): x = x0 + (x1 - x0) * i / nx; [m.beam((x, y, z0), (x, y, z1 + .35), w, w, 'flat', BAR, ends=False) for y in (y0, y1)]; m.beam((x, y0, z1), (x, y1, z1), w, w, 'flat', BAR, ends=False)
    for i in range(1, ny): y = y0 + (y1 - y0) * i / ny; [m.beam((x, y, z0), (x, y, z1 + .35), w, w, 'flat', BAR, ends=False) for x in (x0, x1)]; m.beam((x0, y, z1), (x1, y, z1), w, w, 'flat', BAR, ends=False)
    for i in range(1, nz + 1): z = z0 + (z1 - z0) * i / nz; [m.beam(a, b, w, w, 'flat', BAR, ends=False) for a, b in (((x0, y0, z), (x1, y0, z)), ((x1, y0, z), (x1, y1, z)), ((x1, y1, z), (x0, y1, z)), ((x0, y1, z), (x0, y0, z)))]
def shutter(m, l, x0, y0, x1, y1, z1):                                    # boards round the wet concrete, with uprights and struts
    m.box(x0, y0, -1, x1, y1, z1, *SHUT, top=False, plain=l > 2); m.poly([(x0, y0, z1 - .12), (x1, y0, z1 - .12), (x1, y1, z1 - .12), (x0, y1, z1 - .12)], *RAW, plain=l > 2)
    if l > 1: return
    for k in 'fbrl':
        al, o = SIDES[k]; S = (x1 - x0) if k in 'fb' else (y1 - y0); c = ((x0 + x1) / 2 + o[0] * (x1 - x0) / 2, (y0 + y1) / 2 + o[1] * (y1 - y0) / 2); n = max(2, round(S / (1.3, 2.4)[l]))
        for i in range(n + 1):
            u = -S / 2 + S * i / n; p = lambda d, z: (c[0] + al[0] * u + o[0] * d, c[1] + al[1] * u + o[1] * d, z); m.beam(p(.07, -.1), p(.07, z1 + .25), .10, .12, 'boards', .95, ends=False)
            if 0 < i < n: m.beam(p(1.5, .0), p(.12, z1 * .75), .10, .10, 'boards', .9, ends=False)
        if l == 0: [m.beam(tuple(v - w * S / 2 for v, w in zip((c[0] + o[0] * .16, c[1] + o[1] * .16, z), (al[0], al[1], 0))), tuple(v + w * S / 2 for v, w in zip((c[0] + o[0] * .16, c[1] + o[1] * .16, z), (al[0], al[1], 0))), .08, .14, 'boards', 1.0, ends=False) for z in (.6, z1 - .5)]
def stage(what, L, D, H, y=0.0, seed=1):
    def f(l):
        m = Mesh(1); m.coarse = l > 1; a, b = L / 2, D / 2; ring(m, l, L + 1.5, D + 1.5, 1.5, 2.4, seed); m.poly([(-a - 1.2, -b - 1.2 + y, .05), (a + 1.2, -b - 1.2 + y, .05), (a + 1.2, b + 1.2 + y, .05), (-a - 1.2, b + 1.2 + y, .05)], 'dirt', (.50, .44, .36), plain=l > 2)
        if what != 'Pit': m.box(-a, -b + y, -.2, a, b + y, .22, *RAW, plain=l > 2)
        if what == 'Steel': bars(m, l, -a + .15, -b + .15 + y, a - .15, b - .15 + y, .2, H); bars(m, l, -a + 1.5, -b + 1.5 + y, a - 1.5, b - 1.5 + y, .2, H - .3) if l < 2 and D > 6 else None
        if what == 'Concrete':
            shutter(m, l, -a, -b + y, a, b + y, H + .1)
            if l < 3: x = a - 1.2; q = [(x - .8, b + y + 6.5, .05), (x + .8, b + y + 6.5, .05), (x + .8, b + y, H + .2), (x - .8, b + y, H + .2)]; m.poly(q, *SHUT); m.poly([add(p, (0, 0, -.1)) for p in q][::-1], 'boards', .5); m.beam((x, b + y + 3.2, -.1), (x, b + y + 3.2, H * .5), .12, 1.4, 'boards', .8, ends=False)     # the barrow run
        if what == 'Pit' and l < 3: r = random.Random(seed); [m.box(-1.6, -.13, .05 + .06 * i, 1.6, .13, .11 + .06 * i, *SHUT, turn=r.uniform(-.1, .1), at=(a - 2.2, b - 1.4 + y, 0)) for i in range(4)]; [m.beam((x, b - .4 + y, .06), (x + .4, b + 2.8 + y, .5), .5, .05, *SHUT) for x in (-1.2, .2)]
        m.shadow(rays=14 if l < 2 else 6); return m
    return f
def camo(l):                                                            # Bunker_German_1 dressed as a barn: boards, a roof of laths and tiles, painted windows
    m = Mesh(1); m.coarse = l > 1; L, D, H = 12.6, 10.4, 3.5; h = House(m, l, L, D, H, 'boards', .82, 0); R = Roof(L, D, H, 38, ('gable', 'gable'), .5, .4, .10); h.walls(roof=R); R.crisp(m, 'plain', .84, l); [h.cell('f', u, 1.0, 1.2, 1.1, 'window6', 2, .02) for u in (2.2, 4.6)]; h.cell('f', -1.6, .75, 3.0, 1.0, 'dark', 2, .02); h.cell('b', -3, .1, 1.0, 2.0, 'dark', 2); [h.cell(k, 0, 1.0, 1.2, 1.1, 'window6', 1, .02) for k in 'lr']
    bank(m, l, -6.3, -3.4, -7.4, -D / 2, 1.0, 4); bank(m, l, 1.2, 6.3, -7.4, -D / 2, 1.0, 5); m.shadow(rays=20 if l < 2 else 8); return m
ROCK = ('rubble', (.86, .84, .78))
def boulders(m, l, x0, x1, y0, y1, h, seed):                             # stones heaped before the front wall, earth and turf over them
    bank(m, l, x0, x1, y0, y1, h, seed, TURF)
    if l < 3: r = random.Random(seed); [m.box(-s, -s * .8, -.4, s, s * .8, z, *ROCK, turn=r.uniform(0, 3), at=(x, y, 0)) for x, y, s, z in ((r.uniform(x0, x1), y0 + (y1 - y0) * t, r.uniform(.25, .5), h * t * .95 + .25) for t in (r.uniform(.05, .8) for _ in range((22, 10, 5)[l])))]
def czech1(l):                                                          # light work model 37 type A: fires to both flanks
    m = Mesh(1); m.coarse = l > 1; g = ('plaster', (.36, .39, .30)); slab(m, l, -3.1, -2.4, 3.1, 2.4, -1.5, 2.15, .3, g)
    for s in (-1, 1): x = sorted((s * 3.1, s * 4.3)); slab(m, l, x[0], -2.4, x[1], -1.3, -1.5, 2.0, .25, g); slit(m, l, (s * 3.1, .35, 1.15), (0, s, 0), 1.3, .5, 3)
    if l < 3: m.cell((-1.9, 2.44, .0), (-1, 0, 0), (0, 0, 1), .8, 1.7, 'dark'); m.box(-1.5, 2.4, -1, -1.1, 3.4, 1.9, *g); m.pole((.9, -.2, 2.1), (.9, -.2, 2.55), .09, .09, 6 if l < 2 else 4, 'flat', (.05, .06, .05)); slit(m, l, (.4, 2.4, 1.35), (-1, 0, 0), .5, .3, 1)
    boulders(m, l, -4.6, 4.6, -5.6, -2.4, 1.9, 21); m.shadow(rays=20 if l < 2 else 8); return m
def czech2(l):                                                          # heavy infantry blockhouse: two floors, the lower one under ground, guns to both flanks, two cloches
    m = Mesh(1); m.coarse = l > 1; g = ('plaster', (.37, .40, .31)); slab(m, l, -9.0, -4.0, 9.0, 6.0, -1.5, 3.6, .45, g)
    for s in (-1, 1):
        x = sorted((s * 9.0, s * 10.6)); slab(m, l, x[0], -4.0, x[1], -1.9, -1.5, 3.5, .5, g); [slit(m, l, (s * 9.0, y, 1.5), (0, s, 0), 1.9, .8, 4) for y in (.4, 3.4)]
        if l < 3: a = sorted((s * 9.1, s * 11.4)); m.poly([(a[0], -1.6, .04), (a[1], -1.6, .04), (a[1], 5.0, .04), (a[0], 5.0, .04)], 'flat', (.03, .032, .028))                      # the diamond ditch under the embrasures
        cloche(m, l, s * 4.6, -.6, 3.55, 1.05, 1.25, (.10, .125, .085))
    if l < 3: m.cell((-3.6, 6.05, .0), (-1, 0, 0), (0, 0, 1), 1.4, 2.0, 'dark'); [slit(m, l, (x, 6.0, 1.5), (-1, 0, 0), .7, .35, 2) for x in (-2.4, 5.0)]; m.box(-3.4, 6.0, -1, -2.9, 7.6, 2.8, *g)
    boulders(m, l, -10.6, 10.6, -10.0, -4.0, 3.5, 22); m.shadow(rays=20 if l < 2 else 8); return m
# ---- the things of a building site
def scaffold(m, l, L, H, y0=0.0, out=-1.3, at=(0, 0), turn=0.0):          # along x, L long, H high: round poles, ledgers, boards on two or more heights
    q = Mesh(m.page); n = max(1, round(L / 2.5)); w = (.10, .11, .16, .22)[l]; c = ('boards', (1.15, 1.02, .78)); Z = [z for z in np.arange(2.0, H - .4, 2.0)]
    for i in range(0, n + 1, (1, 1, 2, max(1, n))[l]): x = -L / 2 + L * i / n; [q.beam((x, y, -.2), (x, y, H), w, w, *c, ends=False) for y in ((out, -.12) if l < 2 else (out,))]
    for z in Z:
        if l < 3: q.beam((-L / 2, out, z - .08), (L / 2, out, z - .08), w * .9, w * .9, *c, ends=False)
        q.box(-L / 2, min(out, -.1), z, L / 2, max(out, -.1), z + .06, *c, bottom=l < 2, plain=l > 2)
        if l < 2: q.beam((-L / 2, out, z + 1.0), (L / 2, out, z + 1.0), .06, .10, *c, ends=False)
    if l < 2: [q.beam((-L / 2 + L * i / n, out - .02, 0), (-L / 2 + L * min(n, i + 2) / n, out - .02, min(H, 4.0)), .07, .07, *c, ends=False) for i in range(0, n, 4)]
    m.put(q, turn, (at[0], at[1], 0))
def scaf(l): m = Mesh(1); scaffold(m, l, 10, 6.6); m.shadow(rays=10); return m
def mixer(l):                                                           # concrete mixer with its engine and hopper, 3.2 x 1.9
    m = Mesh(1); n = (12, 8, 6, 5)[l]; c = (.20, .19, .13); m.box(-1.5, -.6, .55, 1.4, .6, .75, 'flat', STEEL, bottom=True); m.pole((-.2, -.75, 1.7), (-.2, .15, 1.95), .85, .95, n, 'flat', c, both=True); m.pole((-.2, .15, 1.95), (-.2, .75, 2.12), .95, .45, n, 'flat', c, cap=False); m.pole((-.2, .74, 2.11), (-.2, .75, 2.12), .42, .42, n, 'flat', (.03, .03, .03))
    m.box(.75, -.5, .75, 1.4, .5, 1.55, 'flat', (.05, .10, .06)); [m.pole((x, s * .62, .4), (x, s * .78, .4), .4, .4, n, 'flat', (.10, .085, .07), both=True) for x in (-1.1, 1.0) for s in (-1, 1)] if l < 3 else None
    if l < 2: m.beam((1.2, 0, 1.5), (1.2, 0, 2.3), .07, .07, 'flat', STEEL); [m.beam((-1.4, s * .5, .7), (-.2, s * .3, 1.6), .08, .08, 'flat', STEEL, ends=False) for s in (-1, 1)]; q = [(-2.6, -.5, .1), (-2.6, .5, .1), (-1.3, .5, .9), (-1.3, -.5, .9)]; m.poly(q[::-1], 'flat', dim(c, .8)); m.poly([add(p, (0, 0, -.04)) for p in q], 'flat', dim(c, .5))
    m.shadow(rays=14 if l < 2 else 8); return m
def bricks(l):
    m = Mesh(1); m.coarse = l > 1; r = random.Random(2)
    for i in range(3): z = 1.25 if i < 2 else .7; m.box(-1.0, -.5, 0, 1.0, .5, z, 'brick', r.uniform(.95, 1.1), turn=r.uniform(-.06, .06), at=(-2.2 + 2.2 * i, 0, 0), plain=l > 2)
    if l < 2: [m.box(-.13, -.06, 0, .13, .06, .07, 'brick', r.uniform(.8, 1.1), turn=r.uniform(0, 3), at=(r.uniform(-3, 3), r.uniform(.6, 1.3) * r.choice((-1, 1)), 0)) for _ in range((14, 5)[l])]
    m.shadow(rays=12); return m
def timber_(l):                                                         # squared timber and boards in stacks, 6 x 3.4
    m = Mesh(1); m.coarse = l > 1; r = random.Random(3)
    for y, w, h in ((-1.0, 1.1, 1.0), (.7, 1.4, .7)):
        if l < 2: k = round(h / .16); [m.beam((-3 + r.uniform(-.2, .2), y + r.uniform(-.04, .04), .16 + .16 * i), (3 + r.uniform(-.2, .2), y, .16 + .16 * i), w, .12, 'boards', dim((1.25, 1.12, .85), r.uniform(.8, 1.12))) for i in range(k)]; [m.box(x - .06, y - w / 2, 0, x + .06, y + w / 2, .1, 'boards', .7) for x in (-2, 2)]
        else: m.box(-3, y - w / 2, 0, 3, y + w / 2, h, *SHUT, plain=l > 2)
    m.shadow(rays=12); return m
def rods(l):                                                            # reinforcement in bundles, and bent hoops
    m = Mesh(1); r = random.Random(5); n = (22, 11, 5, 2)[l]; w = (.05, .08, .2, .5)[l]
    for i in range(n): y, z = r.gauss(0, .35), .08 + abs(r.gauss(0, .14)); m.beam((-3.5 + r.uniform(-.3, .3), y, z), (3.5 + r.uniform(-.3, .3), y + r.uniform(-.1, .1), z), w, w, 'flat', dim(BAR, r.uniform(.8, 1.3)), ends=False)
    if l < 3: [m.box(x - .08, -.9, 0, x + .08, .9, .07, 'boards', .8) for x in (-2.4, 0, 2.4)]
    m.shadow(rays=8); return m
def cement(l):                                                          # sacks under a tarpaulin on boards
    m = Mesh(1); m.coarse = l > 1; m.box(-1.8, -1.1, 0, 1.8, 1.1, .14, 'boards', .8); r = random.Random(6); c = ('plaster', (.60, .57, .50))
    for k in range(4 if l < 3 else 1): z0, z1 = (.14 + .26 * k, .14 + .26 * (k + 1)) if l < 3 else (.14, 1.2); m.box(-1.7, -1.0, z0, .7 - .25 * k, 1.0, z1 - .02, *c, plain=l > 2)
    t = ('felt', (1.15, 1.25, .85)); m.poly([(-.5, -1.12, 1.25), (1.9, -1.12, .4), (1.9, 1.12, .4), (-.5, 1.12, 1.25)], *t); m.poly([(-.5, -1.12, .5), (1.9, -1.12, .16), (1.9, -1.12, .4), (-.5, -1.12, 1.25)], *t); m.poly([(1.9, 1.12, .16), (-.5, 1.12, .5), (-.5, 1.12, 1.25), (1.9, 1.12, .4)], *t); m.poly([(1.9, -1.12, .16), (1.9, 1.12, .16), (1.9, 1.12, .4), (1.9, -1.12, .4)], *t)
    m.shadow(rays=12); return m
def sand(l, v=0): m = Mesh(1); m.coarse = l > 1; cone(m, l, 0, 0, 3.0, 1.7, *((('dirt', (1.28, 1.12, .78)), ('rubble', (.78, .78, .76)), EARTH2)[v]), 7 + v); m.shadow(rays=10); return m
def railbit(l):                                                         # field railway, 600 mm, 10 m on steel sleepers
    m = Mesh(1)
    for s in (-1, 1): m.box(-5, s * .3 - .03, .05, 5, s * .3 + .03, .13, 'flat', (.13, .10, .08), sides='fb' if l < 3 else '')
    if l < 3: n = (14, 7, 3)[l]; [m.box(x - .07, -.5, 0, x + .07, .5, .06, 'flat', (.10, .075, .06)) for x in (-5 + 10 * (i + .5) / n for i in range(n))]
    return m
def tipper(l, full=False):                                              # tipping wagon, 1 cubic metre: a V-shaped trough on a frame, 2.1 x 1.3 x 1.4
    m = Mesh(1); c = (.12, .10, .085); n = (10, 7, 5, 4)[l]; m.box(-1.0, -.3, .42, 1.0, .3, .54, 'flat', STEEL, bottom=l < 2)
    A, B = [(-.75, -.22, .66), (.75, -.22, .66), (.75, .22, .66), (-.75, .22, .66)], [(-.85, -.68, 1.4), (.85, -.68, 1.4), (.85, .68, 1.4), (-.85, .68, 1.4)]
    for i in range(4): j = (i + 1) % 4; m.poly([A[i], A[j], B[j], B[i]], 'flat', c); m.poly([B[i], B[j], tuple(v * .94 if k < 2 else v - .3 for k, v in enumerate(B[j])), tuple(v * .94 if k < 2 else v - .3 for k, v in enumerate(B[i]))], 'flat', dim(c, .5))
    m.poly([tuple(v * .94 if k < 2 else 1.1 for k, v in enumerate(p)) for p in B], *(('dirt', (.92, .82, .66)) if full else ('flat', dim(c, .35)))); m.poly(A[::-1], 'flat', c)
    if full: cone(m, l, 0, 0, .74, 1.62, *EARTH2, 3, 1.02)
    if l < 3: [m.pole((x, s * .26, .2 + .13), (x, s * .34, .2 + .13), .2, .2, n, 'flat', (.09, .075, .065), both=True) for x in (-.45, .45) for s in (-1, 1)]; [m.beam((x, 0, .5), (x, 0, .9), .12, .5, 'flat', STEEL, ends=False) for x in (-.88, .88)]
    m.shadow(rays=10, ground=False); return m
def loco(l):                                                            # small motor locomotive of the field railways, 2.9 x 1.2 x 2.1
    m = Mesh(1); c = (.055, .10, .062); n = (10, 7, 5, 4)[l]; m.box(-1.4, -.5, .25, 1.4, .5, .62, 'flat', STEEL, bottom=l < 2); m.box(-1.2, -.42, .62, .35, .42, 1.35, 'flat', c); m.box(.4, -.55, .62, 1.3, .55, 1.2, 'flat', c); m.box(.3, -.62, 2.0, 1.4, .62, 2.08, 'flat', dim(c, .8), bottom=True)
    if l < 3: [m.beam((x, s * .5, 1.2), (x, s * .5, 2.0), .05, .05, 'flat', c, ends=False) for x in (.45, 1.25) for s in (-1, 1)]; m.pole((-.7, 0, 1.35), (-.7, 0, 1.9), .07, .07, n, 'flat', (.03, .03, .03)); [m.pole((x, s * .28, .25), (x, s * .38, .25), .25, .25, n, 'flat', (.09, .075, .065), both=True) for x in (-.6, .6) for s in (-1, 1)]
    if l < 2: m.box(-1.23, -.3, .75, -1.2, .3, 1.25, 'flat', (.03, .03, .03), sides='l', top=False)
    m.shadow(rays=12, ground=False); return m
def derrick(l):                                                         # mast crane with a hand winch, for a bunker's armour plates: mast 9 m, jib 7 m
    m = Mesh(1); c = ('boards', (1.0, .9, .7)); n = (7, 5, 4, 3)[l]; m.pole((0, 0, -.3), (0, 0, 9), .16, .12, n, *c); m.pole((0, 0, 1.0), (5.6, 0, 6.2), .13, .10, n, *c); m.beam((0, 0, 8.9), (5.6, 0, 6.2), .04, .04, 'flat', (.04, .04, .04), ends=False)
    for a in (2.2, 3.6, 5.1): m.beam((0, 0, 8.9), (7 * math.cos(a), 7 * math.sin(a), 0), .04 if l < 2 else .08, .04 if l < 2 else .08, 'flat', (.04, .04, .04), ends=False)
    if l < 2: m.beam((5.6, 0, 6.2), (5.6, 0, 2.2), .04, .04, 'flat', (.04, .04, .04), ends=False); m.box(5.4, -.12, 1.9, 5.8, .12, 2.2, 'flat', STEEL, bottom=True); m.box(-.7, -.4, 0, -.25, .4, .9, 'flat', STEEL)
    m.shadow(rays=8); return m
def sitehut(l): return dwelling(l, 0, (4.2, 2.6, 2.3), 14, ('gable', 'gable'), (.25, .2), ('boards', (1.1, .98, .74), 0), None, ('felt', 1.0), None, 'w d', '', 'w', '', 2.3, .95, (), (), 71)
def barsite(l, v):                                                      # a company's house of barracks, 58 x 14: walls up to the first floor; then all walls and the timbers of its roof
    m = Mesh(1); m.coarse = l > 1; L, D = 58, 14; H = 4.6 if v == 1 else 10.4; r = random.Random(v); h = House(m, l, L, D, H, 'brick', 1.02, 0); h.walls()
    [h.cell(k, -L * .48 + L * .96 * (i + .5) / 20, 1.0 + 3.3 * j, .95, 1.15 if (j + 1) * 3.3 < H else min(1.15, H - 1.2 - 3.3 * j), 'dark', 2 if j == 0 else 1, .03) for k in 'fb' for i in range(20) for j in range(3) if H - 1.2 - 3.3 * j > .5]
    if v == 1: m.poly([(-L / 2 + .4, -D / 2 + .4, 3.3), (L / 2 - .4, -D / 2 + .4, 3.3), (L / 2 - .4, D / 2 - .4, 3.3), (-L / 2 + .4, D / 2 - .4, 3.3)], *SHUT, plain=l > 2); tops = [(-L / 2, -D / 2, L / 2, -D / 2 + .4), (-L / 2, D / 2 - .4, L / 2, D / 2), (-L / 2, -D / 2, -L / 2 + .4, D / 2), (L / 2 - .4, -D / 2, L / 2, D / 2)]; [m.box(a, b, 3.3, c, d, H, 'brick', .9, sides='fbrl' if l < 3 else '') for a, b, c, d in tops]; [m.box(x - .2, -D / 2, 3.3, x + .2, D / 2, H - r.uniform(0, 1), 'brick', .95) for x in np.linspace(-20, 20, 5)] if l < 3 else None
    else:
        z, t = H, math.tan(math.radians(46)); c = ('boards', (1.3, 1.12, .82)); m.poly([(-L / 2, -D / 2, z), (L / 2, -D / 2, z), (L / 2, D / 2, z), (-L / 2, D / 2, z)], *SHUT, plain=l > 2); n = (44, 22, 8, 6)[l]; w = (.14, .18, .3, .5)[l]; k = lambda x: min(D / 2, (L / 2 - abs(x)) * 1.22)
        for i in range(n + 1): x = -L / 2 + L * i / n; q = k(x); [m.beam((x, s * (D / 2 + .3), z - .2), (x, s * (D / 2 - q), z + q * t), w * .7, w, *c, ends=False) for s in (-1, 1)] if q > .6 else None
        m.beam((-L / 2 + 5.7, 0, z + D / 2 * t), (L / 2 - 5.7, 0, z + D / 2 * t), .18, .2, *c); [m.beam((-L / 2 + 3, s * 3.6, z + 3.4 * t), (L / 2 - 3, s * 3.6, z + 3.4 * t), .16, .18, *c) for s in (-1, 1)] if l < 3 else None; [m.box(x - .3, -.3, z, x + .3, .3, z + D / 2 * t + .8, 'brick', 1.0, top='felt') for x in (-18, 0, 18)] if l < 3 else None
    if l < 3: scaffold(m, l, L + 2, H + 1.4, at=(0, -D / 2)); scaffold(m, l, L + 2, H + 1.4, at=(0, D / 2), turn=math.pi); [scaffold(m, l, D, H + 1.4, at=(s * L / 2, 0), turn=s * math.pi / 2) for s in (-1, 1)]
    m.shadow(rays=10 if l < 2 else 5); return m
def hangsite(l):                                                        # a hangar's steel frames, 44 x 34, half of them clad behind
    m = Mesh(1); L, D, H = 44, 34, 7.4; n = (9, 9, 5, 3)[l]; k = (10, 6, 4, 2)[l]; w = (.35, .4, .6, .9)[l]
    for i in range(n):
        x = -L / 2 + L * i / (n - 1); [m.beam((x, s * D / 2, -.3), (x, s * D / 2, H), w, w, 'flat', RED, ends=False) for s in (-1, 1)]; P = [(x, -D / 2 + D * j / k, H + 3.2 * math.sin(math.pi * j / k) ** .9) for j in range(k + 1)]; [m.beam(a, b, w * .8, w * 1.2, 'flat', RED, ends=False) for a, b in zip(P, P[1:])]
    if l < 3: [m.beam((-L / 2, y, z), (L / 2, y, z), .2, .25, 'flat', RED, ends=False) for y, z in ((-D / 2, H), (D / 2, H), (-D / 4, H + 2.5), (D / 4, H + 2.5), (0, H + 3.2))]
    m.box(-L / 2, D / 2 - .1, -.5, L / 2, D / 2 + .25, 4.0, 'brick', 1.0); m.poly([(-L / 2, -D / 2, .05), (L / 2, -D / 2, .05), (L / 2, D / 2, .05), (-L / 2, D / 2, .05)], *RAW, plain=l > 2); m.shadow(rays=8); return m
RED = (.20, .055, .035)                                                  # red lead
G = dict(German=(11.2, 8.6, 2.6, .1), Czech=(8.6, 4.8, 2.1, 0.0))
MODELS = {f'Bunker_{k}_{w}_1': stage(w, *q, seed=i) for i, (k, q) in enumerate(G.items()) for w in ('Pit', 'Steel', 'Concrete')} | {'Bunker_German_Camo_1': camo, 'Bunker_Czech_1': czech1, 'Bunker_Czech_2': czech2, 'Barracks_German_Site_1': lambda l: barsite(l, 1), 'Barracks_German_Site_2': lambda l: barsite(l, 2), 'Hangar_Site_1': hangsite,
 'Scaffold_1': scaf, 'Mixer_1': mixer, 'StackBricks_1': bricks, 'StackTimber_1': timber_, 'StackSteel_1': rods, 'StackCement_1': cement, 'HeapSand_1': sand, 'HeapGravel_1': lambda l: sand(l, 1), 'HeapEarth_1': lambda l: sand(l, 2), 'FieldRail_1': railbit, 'TipWagon_1': tipper, 'TipWagon_2': lambda l: tipper(l, True), 'FieldLoco_1': loco, 'Derrick_1': derrick, 'SiteHut_1': sitehut}
THIN = ('Bunker_German_Steel', 'Bunker_Czech_Steel', 'Barracks_German_Site', 'Hangar_Site', 'Scaffold', 'StackSteel', 'FieldRail', 'Derrick')
def build(only=None): return {n: model(n, [f(l) for l in range(4)], thin=int(n.startswith(THIN)), kind='big') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('sites', build().values(), 'big')
