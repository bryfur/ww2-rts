# The great works of the Maginot line, block by block (names and sizes from ww2-trees/MODELS5.md; the map sets each block by itself). x runs along the front, the ENEMY IS TOWARDS +y, doors and loopholes look to the rear, -y. z = 0 is the ground.
# Sources: photographs on Wikimedia Commons, looked at for shape only, nothing taken from them:
#  entrances: Molvange, Hackenberg (painted in patches), Simserhof (EM), Schoenenbourg (Bundesarchiv 146-1980-001-35): a long concrete face, its upper edge rounded back, dark openings under a jutting lintel, rows of small hooks and brackets
#    above them, earth over the roof, a cupola on it; casemate: Simserhof block 5 (three embrasures set back in steps, a door and loopholes in the storey below, a rounded ear at the end, cupolas), Hatten (Casemate Esch: long and low, ends set back
#    behind projecting walls), Bining, La Ferte block 2; turrets: Rohrbach (flat steel dome in a wide steel collar), Velosnes, Hackenberg block 10; rails: Hatten and two of Bundesarchiv 101I-015-0888 (uneven, in rows, some leaning).
#  The dome of the 75 mm turret about 4 m across and 1 m up when it fires: MODELS5.md, not checked against a drawing. Guessed: all measures but those of MODELS5.md. The ditch before a face is only shown (a rim and dark ground): the land cannot be dug here.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sacred import *
from works import frame, STEEL, RUSTY
from broken import cut, jag
CON, WET = ('plaster', (.50, .50, .465)), ('plaster', (.385, .385, .35)); TURF = ('plaster', (.205, .315, .055)); BARE = ('dirt', (.92, .86, .70)); PLATE = (.13, .145, .125); DARK = (.018, .018, .017)
def earth(m, l, x0, x1, y0, y1, f, stuff=TURF, seed=1):
    """Turf over x0..x1, y0..y1 at the heights f(x, y)."""
    r = random.Random(seed); a, b = r.uniform(0, 6), r.uniform(0, 6); d = (2.0, 3.6, 8.0, 40)[l]; nx, ny = max(1, round((x1 - x0) / d)), max(1, round((y1 - y0) / d)); w = lambda x, y: (.16 * math.sin(x * .8 + a) * math.sin(y * .9 + b) if l < 2 else 0) - (.10, .10, .2, .35)[l]
    z = lambda x, y: max(-.12, f(x, y) + w(x, y) * min(1, max(0, f(x, y)))); no = lambda p: unit((z(p[0] - .5, p[1]) - z(p[0] + .5, p[1]), z(p[0], p[1] - .5) - z(p[0], p[1] + .5), 1.0))
    X, Y = [x0 + (x1 - x0) * i / nx for i in range(nx + 1)], [y0 + (y1 - y0) * j / ny for j in range(ny + 1)]
    for i in range(nx):
        for j in range(ny):
            q = [(X[i], Y[j]), (X[i + 1], Y[j]), (X[i + 1], Y[j + 1]), (X[i], Y[j + 1])]; P = [(x, y, z(x, y)) for x, y in q]
            if max(p[2] for p in P) > -.05: [m.poly(t, *stuff, 0, (1, 0, 0), smooth=no, plain=l > 2) for t in (((P[0], P[1], P[2]), (P[0], P[2], P[3])) if P[0][2] + P[2][2] >= P[1][2] + P[3][2] else ((P[1], P[2], P[3]), (P[1], P[3], P[0])))]
def face(m, l, x0, x1, y, H, holes=(), r=1.1, roof=2.6, stuff=CON, visor=.45, z0=-3.0):
    """A concrete front looking to -y, its upper edge rounded back to the roof, `roof` metres of it bare. holes: (x0, x1, z0, z1, depth, what is at its back)."""
    k = dict(plain=l > 2); n = (5, 3, 1, 1)[l]; r = r if l < 3 else .3; wall = lambda a, b, c, d: m.poly([(a, y, c), (b, y, c), (b, y, d), (a, y, d)], *stuff, 0, (1, 0, 0), (x0, y, 0), **k) if b - a > .01 and d - c > .01 else None
    x = x0; top = H - r
    for a, b, c, d, deep, back in sorted(holes) if l < 3 else ():
        wall(x, a, z0, top); wall(a, b, z0, c); wall(a, b, d, top); x = b; q = y + deep
        m.poly([(a, y, c), (a, q, c), (a, q, d), (a, y, d)][::-1], *WET, **k); m.poly([(b, y, c), (b, q, c), (b, q, d), (b, y, d)], *WET, **k); m.poly([(a, y, d), (b, y, d), (b, q, d), (a, q, d)][::-1], WET[0], dim(WET[1], .6), **k); m.poly([(a, y, c + .01), (b, y, c + .01), (b, q, c + .01), (a, q, c + .01)], *WET, **k)
        if back in ('dark', 'gun'): m.poly([(a, q, c), (b, q, c), (b, q, d), (a, q, d)], 'flat', DARK)
        else: m.poly([(a, q, c), (b, q, c), (b, q, d), (a, q, d)], *WET, **k); w = min(b - a - .4, 3.2 if back == 'gate' else 1.3); h = min(d - c, 3.4 if back == 'gate' else 2.1); u = (a + b) / 2 if back == 'gate' else a + .5 + w / 2; m.poly([(u - w / 2, q - .05, c), (u + w / 2, q - .05, c), (u + w / 2, q - .05, c + h), (u - w / 2, q - .05, c + h)], 'flat', PLATE); [m.box(u + s, q - .12, c + .1, u + s + .07, q - .05, c + h - .1, 'flat', dim(PLATE, .6)) for s in np.arange(-w / 2 + .2, w / 2, .45)] if l == 0 else None
        if back == 'gun' and l < 2: u = (a + b) / 2; m.box(u - .9, q - .35, c + .25, u + .9, q, d - .25, 'flat', PLATE); m.pole((u, q - .3, (c + d) / 2), (u, q - 1.7, (c + d) / 2), .13, .10, 8, 'flat', dim(PLATE, .7)); m.poly([(u + .10 * math.cos(t), q - 1.71, (c + d) / 2 + .10 * math.sin(t)) for t in np.linspace(0, 6.2832, 9)[:-1]], 'flat', DARK)
        if visor and l < 2: m.box(a - .25, y - visor, d, b + .25, y + .1, d + .55, *stuff, bottom=True)
    wall(x, x1, z0, top); A = [(y + r - r * math.cos(1.5708 * i / n), top + r * math.sin(1.5708 * i / n)) for i in range(n + 1)]; sm = lambda p: unit((0, -(y + r - p[1]) if p[1] < y + r else 0, max(.02, p[2] - top)))
    for (a, za), (b, zb) in zip(A, A[1:]): m.poly([(x0, a, za), (x1, a, za), (x1, b, zb), (x0, b, zb)], *stuff, 0, (1, 0, 0), smooth=sm, **k)
    m.poly([(x0, y + r, H), (x1, y + r, H), (x1, y + roof, H), (x0, y + roof, H)], *WET, 0, (1, 0, 0), **k)
    for s, xe in ((-1, x0), (1, x1)): q = [(xe, y, z0)] + [(xe, a, z) for a, z in A] + [(xe, y + roof, H), (xe, y + roof, z0)]; m.poly(q if s < 0 else q[::-1], *stuff, 0, (0, 1, 0), (0, 0, 0), n=(s, 0, 0), **k)
def ear(m, l, x, y0, y1, H, thick=1.6):                                   # the wall at the end of a casemate that hides the embrasures from the enemy: rounded in front and above
    k = dict(plain=l > 2); n = (4, 3, 1, 1)[l]; r = 1.3; A = [(y0 + r - r * math.sin(1.5708 * i / n), H - r + r * math.cos(1.5708 * i / n)) for i in range(n + 1)]; P = [(y1, H)] + A + [(y0, -3), (y1, -3)]
    for s in (-1, 1): q = [(x + s * thick / 2, a, z) for a, z in P]; m.poly(q if s > 0 else q[::-1], *CON, 0, (0, 1, 0), (0, 0, 0), n=(s, 0, 0), **k)
    for (a, za), (b, zb) in zip(P[:-1], P[1:]): m.poly([(x - thick / 2, a, za), (x - thick / 2, b, zb), (x + thick / 2, b, zb), (x + thick / 2, a, za)], *CON, 0, (1, 0, 0), **k)
def cupola(m, l, x, y, z, r=.92, h=1.05, slits=3, turn=.4):                # a steel observation cupola in its ring of concrete
    n = (14, 9, 6, 4)[l]; lathe(m, l, x, y, [(r + .75, z - 1.2), (r + .7, z - .2), (r + .6, z + .16), (r - .1, z + .2)], n, *WET) if l < 3 else None
    lathe(m, l, x, y, [(r, z - .1), (r, z + h * .62), (r * .82, z + h * .88), (r * .45, z + h), (0, z + h * 1.03)], n, 'flat', PLATE)
    if l < 2:
        for i in range(slits): a = turn + 6.2832 * i / max(3, slits); c, s = math.cos(a), math.sin(a); o = (x + c * (r + .02), y + s * (r + .02)); m.poly([(o[0] + s * .22, o[1] - c * .22, z + h * .36), (o[0] - s * .22, o[1] + c * .22, z + h * .36), (o[0] - s * .22, o[1] + c * .22, z + h * .54), (o[0] + s * .22, o[1] - c * .22, z + h * .54)], 'flat', DARK)
def turret(m, l, x, y, z, r, up, guns, bore):                             # a disappearing turret: a flat dome in a wide steel collar; up: how far it stands out to fire
    n = (24, 14, 8, 6)[l]; sm = l < 3
    lathe(m, l, x, y, [(r + 1.5, z - .3), (r + 1.35, z + .12), (r + .55, z + .34), (r + .08, z + .36)], n, 'flat', dim(PLATE, .82)); b = z + .30
    if up: lathe(m, l, x, y, [(r - .02, b), (r - .02, b + up)], n, 'flat', dim(PLATE, .92))
    t = b + up; lathe(m, l, x, y, [(r - .02, t), (r + .06, t + .04), (r * .97, t + .16), (r * .72, t + .36), (r * .38, t + .48), (0, t + .52)], n, 'flat', PLATE)
    if l < 2: [m.box(x + r * .84 * math.cos(a) - .05, y + r * .84 * math.sin(a) - .05, t + .22, x + r * .84 * math.cos(a) + .05, y + r * .84 * math.sin(a) + .05, t + .31, 'flat', dim(PLATE, 1.4)) for a in np.arange(0, 6.2, .52 if l == 0 else 1.05)]
    if up and l < 3:
        for g in guns: h = b + up * .52; q = y + math.sqrt(max(0, r * r - g * g)); m.box(x + g - .32, q - .12, h - .26, x + g + .32, q + .03, h + .26, 'flat', DARK); m.pole((x + g, q - .3, h), (x + g, q + bore * 9, h), bore, bore * .85, 8 if l == 0 else 5, 'flat', dim(PLATE, .7)); m.poly([(x + g + bore * .6 * math.cos(-a), q + bore * 9 + .01, h + bore * .6 * math.sin(-a)) for a in np.linspace(0, 6.2832, 8)[:-1]][::-1], 'flat', DARK) if l == 0 else None
def moat(m, l, x0, x1, y0, y1, bridge=None):                              # the ditch before a face, as well as it can be shown on ground that cannot be dug: a rim, dark ground, a small bridge
    if l == 3: return
    m.poly([(x0, y0, .16), (x1, y0, .16), (x1, y1, .16), (x0, y1, .16)], 'flat', (.045, .043, .036)); m.box(x0 - .3, y0 - .35, -1, x1 + .3, y0, .34, *CON); [m.box(min(x, x + s * .35), y0, -1, max(x, x + s * .35), y1, .34, *CON) for x, s in ((x0, -1), (x1, 1))]
    if bridge is not None and l < 2: m.box(bridge - .8, y0 - .8, .30, bridge + .8, y1 + .6, .42, 'boards', .8); [m.beam((bridge + s * .8, a, 1.25), (bridge + s * .8, b, 1.25), .05, .05, 'flat', STEEL, ends=False) for s in (-1, 1) for a, b in ((y0 - .8, y1),)]; [m.beam((bridge + s * .8, q, .4), (bridge + s * .8, q, 1.25), .05, .05, 'flat', STEEL, ends=False) for s in (-1, 1) for q in np.linspace(y0 - .7, y1, 4)]
def dress(m, *a, **k): m.late = getattr(m, 'late', []) + [(a, k)]            # after the shadows: the patches lie over one another
def done(m, l): m.shadow(rays=20 if l < 2 else 8); [paint_(m, *a, **k) for a, k in getattr(m, 'late', [])]; return m
def paint_(m, l, x0, x1, y, z0, z1, seed, hooks=True):                     # patches of paint, stains, the hooks for nets
    if l > 1: return
    r = random.Random(seed)
    for q in range((7, 5)[l]):
        cx, cz, w, h = r.uniform(x0 + 1.4, x1 - 1.4), r.uniform(z0 + .5, z1 - .5), r.uniform(.6, 1.5), r.uniform(.35, .9); P = [(min(x1 - .1, max(x0 + .1, cx + w * r.uniform(.7, 1.15) * math.cos(a))), y - .012 - .004 * q, min(z1, max(z0, cz + h * r.uniform(.7, 1.15) * math.sin(a)))) for a in np.arange(0, 6.2, .8)]; m.poly(P, *(('plaster', (.22, .25, .135)) if r.random() < .6 else ('plaster', (.27, .205, .13))))
    if hooks and l == 0: [m.beam((x, y, z1 - .25), (x, y - .30, z1 - .05), .05, .05, 'flat', STEEL, ends=False) for x in np.arange(x0 + .8, x1 - .5, 1.5)]
# ---- the blocks
def gunturret(up):
    def f(l):
        m = Mesh(1); m.coarse = l > 1; m.box(-6.2, -6.0, -3, 6.2, 5.8, .5, *CON, top=False, plain=l > 2); m.poly([(-6.2, -6.0, .5), (6.2, -6.0, .5), (6.2, 5.8, .5), (-6.2, 5.8, .5)], *WET, plain=l > 2); t = lambda x, y: .55 - .32 * max(0, max(abs(x) - 6.2, abs(y) - 5.9))
        for a, b, c, d in ((-8, 8, 5.8, 8), (-8, 8, -8, -6.0), (-8, -6.2, -6.0, 5.8), (6.2, 8, -6.0, 5.8)): earth(m, l, a, b, c, d, t, seed=3)
        turret(m, l, .8, .6, .5, 2.0, up, (-.42, .42), .075); cupola(m, l, -4.3, -2.6, .5); m.box(3.6, -5.0, .5, 4.6, -4.0, 1.0, *CON, plain=l > 2) if l < 3 else None; return done(m, l)
    return f
def mgturret(l):
    m = Mesh(1); m.coarse = l > 1; m.box(-4.4, -4.2, -3, 4.4, 4.2, .5, *CON, top=False, plain=l > 2); m.poly([(-4.4, -4.2, .5), (4.4, -4.2, .5), (4.4, 4.2, .5), (-4.4, 4.2, .5)], *WET, plain=l > 2); t = lambda x, y: .55 - .34 * max(0, max(abs(x) - 4.4, abs(y) - 4.2))
    for a, b, c, d in ((-6, 6, 4.2, 6), (-6, 6, -6, -4.2), (-6, -4.4, -4.2, 4.2), (4.4, 6, -4.2, 4.2)): earth(m, l, a, b, c, d, t, seed=3)
    turret(m, l, .6, .6, .5, 1.0, .5, (-.14, .14), .03); cupola(m, l, -2.9, -1.8, .5, .85); return done(m, l)
def gun_casemate(l):
    m = Mesh(1); m.coarse = l > 1; H = 7.0; W = 5.6; x0 = -12.6; step = 1.7; ys = [-6.6 + step * i for i in range(3)]
    for i, y in enumerate(ys):                                          # three rooms for guns, each a step farther back; below them loopholes, a door in the last
        a = x0 + W * i; face(m, l, a, a + W, y, H, [(a + 1.0, a + 4.6, 3.3, 5.1, 1.6, 'gun')], roof=2.0 + step * (2 - i) + 1.2, visor=.7)
        if l < 2: m.box(a + 1.2, y - .06, 1.1, a + 1.9, y + .02, 1.5, 'flat', DARK)
        dress(m, l, a, a + W, y, .4, 3.1, 40 + i)
    e = x0 + 3 * W; face(m, l, e, e + 5.2, ys[2] + 1.0, H, [(e + 1.4, e + 3.4, .1, 2.5, 1.3, 'door')], roof=4.1); ear(m, l, x0 - .8, -8.6, 2.6, H + .3); yr = -.4
    h = lambda x, y: min(H - .05, (15.2 - x) * 1.5 if x > 0 else 99, (x + 15.2) * 3.2 if x < x0 else 99, (9.2 - y) * .92, (y + 8.6) * 1.15 if x > e + 5 else 99)
    earth(m, l, x0 - 1.6, e + 5.2, yr, 9, h, seed=5); earth(m, l, e + 5.2, 15, yr, 9, h, seed=5); earth(m, l, e + 5.2, 15, -8.6, yr, h, seed=5); m.poly([(x0, -.45, H - .02), (e, -.45, H - .02), (e, .3, H - .02), (x0, .3, H - .02)], *WET, plain=l > 2) if l < 3 else None
    a, b = e + 5.2, -2.0; T = [(-8.6, .15), (b, min(H, (b + 8.6) * 1.15) + .15)]; q = [(a - .55, -8.6, -1), (a - .55, -8.6, T[0][1]), (a - .55, b, T[1][1]), (a - .55, b, -1)]; m.poly(q, *WET, 0, (0, 1, 0), (0, 0, 0), n=(-1, 0, 0), plain=l > 2)       # the wall that holds the earth beside the door
    m.poly([(a - .55, -8.6, T[0][1]), (a + .1, -8.6, T[0][1]), (a + .1, b, T[1][1]), (a - .55, b, T[1][1])], *CON, plain=l > 2)
    moat(m, l, x0, e - .4, -8.9, -6.7) if l < 3 else None; cupola(m, l, -7.5, 1.6, H - .1); cupola(m, l, 6.4, 1.2, H - .2, slits=4); return done(m, l)
def casemate(l):
    m = Mesh(1); m.coarse = l > 1; H = 4.8
    face(m, l, -5.0, 5.0, -5.2, H, [(1.6, 3.4, .1, 2.3, 1.1, 'door')], roof=6.0); [m.box(x - .35, -5.26, 1.3, x + .35, -5.18, 1.7, 'flat', DARK) for x in (-3.2, -.6, 4.2)] if l < 2 else None; dress(m, l, -5, 5, -5.2, 1.9, 3.7, 50)
    for s in (-1, 1):
        a, b = (-10.6, -5.0) if s < 0 else (5.0, 10.6); u = (a + b) / 2; face(m, l, a, b, -2.6, H, [(u - 2.0, u - .2, 1.7, 2.8, 1.2, 'gun'), (u + .3, u + 1.9, 1.7, 2.8, 1.2, 'dark')], roof=3.4, visor=.8); ear(m, l, s * 11.3, -5.4, 2.8, H + .1, 1.4)
    h = lambda x, y: min(H - .05, (6.9 - y) * .86, (12.6 - abs(x)) * 3.4); earth(m, l, -12, 12, .7, 7, h, seed=7); moat(m, l, -4.9, 4.9, -7.0, -5.3, 2.5); cupola(m, l, -3.4, -.6, H - .1); cupola(m, l, 5.6, .6, H - .1, .8, slits=4); return done(m, l)
def cupola_alone(l):
    m = Mesh(1); m.coarse = l > 1; lathe(m, l, 0, 0, [(2.0, -1), (1.9, .30), (1.2, .42)], (14, 9, 6, 4)[l], *CON); m.poly([(*p, .42) for p in around(0, 0, 1.2, (14, 9, 6, 4)[l])], *WET, plain=l > 2); cupola(m, l, 0, 0, .35, slits=4); return done(m, l)
def slope_front(m, l, W, H, y, x0, x1, back, seed):                      # splayed walls beside a face that stands in a cut of the slope, and the slope behind
    k = dict(plain=l > 2); f = lambda x, q: min(H - .05 + max(0, q - y - 3) * .05, (x - x0) * H / max(.1, (-W - x0)) if x < -W else 99, (x1 - x) * H / max(.1, x1 - W) if x > W else 99, (back - q) * 1.0, H - 1.05 + (q - y) * 1.1)
    earth(m, l, -W, W, y + 2.9, back, f, seed=seed); [earth(m, l, a, b, c, d, f, seed=seed) for a, b in ((x0, -W), (W, x1)) for c, d in ((y, y + 2.9), (y + 2.9, back))]
    for q in ([(x0, y, -1), (-W, y, -1), (-W, y, H - 1.0), (x0, y, .1)], [(W, y, -1), (x1, y, -1), (x1, y, .1), (W, y, H - 1.0)]): m.poly(q, *WET, 0, (1, 0, 0), (0, y, 0), **k); m.poly([(a, b + .5, c) for a, b, c in q][::-1], *WET, 0, **k)
    for a, b in (((x0, .1), (-W, H - 1.0)), ((W, H - 1.0), (x1, .1))): m.poly([(a[0], y - .04, a[1] + .12), (b[0], y - .04, b[1] + .12), (b[0], y + .55, b[1] + .12), (a[0], y + .55, a[1] + .12)], *CON, **k)
def men(l):
    m = Mesh(1); m.coarse = l > 1; H = 5.4; y = -2.0; face(m, l, -5.2, 5.2, y, H, [(-1.9, 2.1, .1, 3.1, 2.6, 'door')], roof=3.0, visor=.6); slope_front(m, l, 5.2, H, y, -9, 9, 7, 11); [(m.box(x - .55, y - .12, 1.1, x + .55, y + .02, 1.9, *CON), m.box(x - .3, y - .14, 1.3, x + .3, y - .1, 1.65, 'flat', DARK)) for x in (-3.6, 3.7)] if l < 2 else None
    if l == 0: [m.beam((x, y + 1.0, .1), (x, y + 1.0, 3.1), .05, .05, 'flat', STEEL, ends=False) for x in np.arange(-1.8, 2.1, .28)]; [m.beam((-1.9, y + 1.0, z), (2.1, y + 1.0, z), .06, .06, 'flat', STEEL, ends=False) for z in (1.0, 2.2)]        # the grille
    dress(m, l, -5.2, 5.2, y, 3.8, 4.4, 60); moat(m, l, -5.0, 5.0, -4.4, -2.1, .1); m.poly([(-1.4, -7, .04), (1.6, -7, .04), (1.2, -4.8, .04), (-1.0, -4.8, .04)], *BARE, plain=l > 2) if l < 3 else None; cupola(m, l, -2.6, 2.2, H - .1); return done(m, l)
def track(m, l, y0, y1, x=0.0):                                         # 60 cm field railway along y
    if l == 3: return
    [m.box(x + s * .30 - .025, y0, .14, x + s * .30 + .025, y1, .24, 'flat', (.10, .085, .075), plain=l > 1) for s in (-1, 1)]; [m.box(x - .55, y - .09, -.1, x + .55, y + .09, .15, 'flat', (.085, .075, .06)) for y in np.arange(y0 + .3, y1, .7 if l == 0 else 1.6)] if l < 2 else None
def stores(l):
    m = Mesh(1); m.coarse = l > 1; H = 6.8; y = 3.0; face(m, l, -8.6, 8.6, y, H, [(-3.0, 2.6, .05, 4.4, 5.0, 'gate'), (4.4, 6.4, .1, 2.6, 2.2, 'door')], roof=3.2, visor=.7); slope_front(m, l, 8.6, H, y, -12, 12, 15, 15); dress(m, l, -8.6, 8.6, y, 4.9, 5.7, 70)
    if l < 2:
        (m.box(-5.9, y - .12, 1.2, -4.7, y + .02, 2.0, *CON), m.box(-5.6, y - .14, 1.45, -5.0, y - .1, 1.8, 'flat', DARK)); dress(m, l, -8.4, -3.2, y, .4, 4.4, 71, False); m.box(-3.4, y - 1.4, -.5, -3.1, y, 1.0, *CON); m.box(2.7, y - 1.4, -.5, 3.0, y, 1.0, *CON)
    if l == 0: [m.beam((x, y + 1.6, .05), (x, y + 1.6, 4.4), .06, .06, 'flat', STEEL, ends=False) for x in np.arange(-2.9, 2.6, .34)]; [m.beam((-3.0, y + 1.6, z), (2.6, y + 1.6, z), .08, .08, 'flat', STEEL, ends=False) for z in (1.4, 3.0)]
    if l < 3: m.poly([(-6.5, -15, .10), (6.5, -15, .10), (7.6, y, .10), (-7.6, y, .10)], *BARE)
    track(m, l, -15, y + 5, -.2); cupola(m, l, -4.5, 7.4, H - .1); m.pole((5.6, 6.5, H - .2), (5.6, 6.5, H + .9), .35, .35, 8, 'flat', PLATE) if l < 2 else None; return done(m, l)
def rails(l):                                                             # six rows, 24 m: old rails on end, no two alike
    m = Mesh(1); r = random.Random(21); w = (.13, .13, .16, .3)[l]; J = [(row, i) for row in range(6) for i in range(24)]; keep = J if l < 2 else J[::3] if l == 2 else J[::9]
    P = {j: (r.uniform(-.14, .14), r.uniform(-.18, .18), r.uniform(.7, 1.4), r.gauss(0, .05), r.gauss(0, .05), r.uniform(.8, 1.25)) for j in J}
    for row, i in keep:
        dx, dy, h, a, b, t = P[row, i]; x, y = -12 + .5 + i + (.5 if row % 2 else 0) * .9 + dx, -5 + 2.0 * row + dy; c = dim(RUSTY, t); top = (x + a * h, y + b * h, h)
        if l == 0: m.beam((x, y, -.3), top, .13, .025, 'flat', c, up=(0, 1, 0)); m.beam((x, y + .065, -.3), (top[0], top[1] + .065, h), .025, .12, 'flat', dim(c, .85), up=(0, 1, 0), ends=False); m.beam((x, y - .065, -.3), (top[0], top[1] - .065, h), .07, .035, 'flat', dim(c, 1.1), up=(0, 1, 0))
        elif l == 1: m.beam((x, y, -.2), top, w, w, 'flat', c, up=(0, 1, 0))
        else: [m.poly(q, 'flat', c) for q in ([(x - w / 2, y, -.1), (x + w / 2, y, -.1), (x + w / 2, y, h), (x - w / 2, y, h)], [(x, y + w / 2, -.1), (x, y - w / 2, -.1), (x, y - w / 2, h), (x, y + w / 2, h)])[:3 - (l == 3)]]
    return m
def wire(l):                                                              # two belts, each of three rows of pigtail stakes with strands between them
    m = Mesh(1); r = random.Random(22); c = (.075, .062, .05); w = (.016, .03, .05, .08)[l]
    for y0 in (-4.2, 4.2):
        R = [[(-12 + 3 * i + (1.5 if k == 1 else 0) + r.uniform(-.2, .2), y0 + (k - 1) * 1.7 + r.uniform(-.15, .15), r.uniform(.95, 1.15)) for i in range(9)] for k in range(3)]
        if l < 2: [m.beam((x, y, -.2), (x, y, h), .03 if l == 0 else .045, .03 if l == 0 else .045, 'flat', c, ends=False) for q in R for x, y, h in q[:8]]
        at = lambda p, f: (p[0], p[1], p[2] * f); s = [(a, b) for q in R for a, b in zip(q, q[1:])] + [(R[k][i], R[k + 1][i]) for k in range(2) for i in range(8)] + [(R[k + 1][i], R[k][i + 1]) for k in range(2) for i in range(8)]
        for n, (a, b) in enumerate(s):
            for f, g in ((.95, .95), (.55, .55), (.95, .12), (.12, .95)) if l == 0 else ((.95, .4), (.4, .95)) if l == 1 else ((.9, .3),) if n % (2 if l == 2 else 6) == 0 else (): m.pole(at(a, f), at(b, g), w * .6, w * .6, 3, 'flat', c, cap=False)
    return m
def blown(f, c, R, seed):
    """Hit by heavy shells and charges: a hole at c, soot about the embrasures, blocks before it."""
    def g(l):
        m = Mesh(1); m.coarse = l > 1; m.tri = list(f(l).tri); j = jag(seed); d = lambda p: max(R - math.dist(p, c) + (.45 * j(*p) if l < 2 else 0), R * .6 - math.dist(p, (c[0] + R * 1.3, c[1], c[2] - .6)) + (.4 * j(p[1], p[2], p[0]) if l < 2 else 0)); cut(m, d, (.9, 1.8, 4, 40)[l], 1.6, .25)
        m.poly([(c[0] - R * 1.4, c[1] + 1.4, .3), (c[0] + R * 2.0, c[1] + 1.4, .3), (c[0] + R * 2.0, c[1] + 1.4, c[2] + R), (c[0] - R * 1.4, c[1] + 1.4, c[2] + R)], 'flat', DARK) if l < 3 else None; s = Mesh(1); s.coarse = l > 1; r = random.Random(seed)
        for _ in range((26, 12, 4, 0)[l]): x, y, w = c[0] + r.uniform(-1.6, 2.2) * R, c[1] - abs(r.gauss(.4, 1.3)), r.uniform(.25, .95); s.box(-w, -w * .7, -w * .5, w, w * .7, w * r.uniform(.3, .7), CON[0], dim(CON[1], r.uniform(.6, 1.0)), turn=r.uniform(0, 3), at=(x, y, 0), plain=l > 2)
        if l < 2: [s.beam((c[0] + r.uniform(-1, 1) * R, c[1] + .2, c[2] + r.uniform(-.8, .8) * R), (c[0] + r.uniform(-1.2, 1.2) * R, c[1] - r.uniform(.3, 1.0), c[2] + r.uniform(-1, .6) * R), .03, .03, 'flat', RUSTY, ends=False) for _ in range(16)]
        m.put(s); return m
    return g
MODELS = {'MaginotTurretGun_1': gunturret(.75), 'MaginotTurretGun_2': gunturret(0), 'MaginotTurretMg_1': mgturret, 'MaginotCasemateGun_1': gun_casemate, 'MaginotCasemate_1': casemate, 'MaginotCupola_1': cupola_alone, 'MaginotEntranceMen_1': men, 'MaginotEntranceStores_1': stores, 'MaginotRails_1': rails, 'MaginotWire_1': wire,
 'MaginotCasemateGun_Ruin_1': blown(gun_casemate, (-3.6, -4.6, 4.4), 2.2, 31), 'MaginotCasemate_Ruin_1': blown(casemate, (7.6, -2.4, 3.0), 1.9, 32)}
THIN = ('MaginotRails_1', 'MaginotWire_1', 'MaginotCasemateGun_Ruin_1', 'MaginotCasemate_Ruin_1')
def build(only=None): return {n: model(n, [f(l) for l in range(4)], thin=int(n in THIN), kind='landmark' if n == 'MaginotWire_1' else 'big') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('maginot', build().values(), 'big')
