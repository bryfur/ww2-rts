# Parts of bridges, set together by src/map/parts.cpp (names, nominal sizes and origins from its table): x along the bridge, z = 0 the top of the deck, the origin in the middle of a span.
# States: SpanX_1 whole, SpanX_Holed_1 with a hole one lane wide, SpanX_Fallen_1 down in the river (z = 0 its bed), PierX_Ruin_1 a stump (z = 0 its top).
# The map stretches parts by 0.7 to 1.4, so nothing here depends on being square. Sources: general knowledge of bridge building; sizes are those of the table. Guessed: all details.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from folk import *
IRON, RAIL = (.075, .085, .080), (.10, .075, .06)

def deck(m, l, L, W, kind, rail=False, hole=False, tint=1.0):
    """The road or the track on a span, with what men hold on to. kind: stone, timber, iron, concrete."""
    a, b = L / 2, W / 2; top = {'stone': 'fieldstone', 'timber': 'boards', 'iron': 'dirt', 'concrete': 'dirt'}[kind] if not rail else 'boards'; tt = {'stone': .8, 'timber': .95, 'iron': .8, 'concrete': .8}[kind] * tint if not rail else .55; bays = [(-a, a, -b, b)] if not hole else [(-a, -L * .1, -b, b), (L * .1, a, -b, b), (-L * .1, L * .1, b * .30, b)]
    side = {'stone': 'ashlar', 'timber': 'boards', 'iron': 'flat', 'concrete': 'plaster'}[kind]; st = {'stone': .95, 'timber': .8, 'iron': IRON, 'concrete': (.72, .71, .67)}[kind]; T = {'stone': .7, 'timber': .35, 'iron': .30, 'concrete': .5}[kind]
    for x0, x1, y0, y1 in bays:
        m.poly([(x0, y0, .02), (x1, y0, .02), (x1, y1, .02), (x0, y1, .02)], top, tt, 0, (0, 1, 0) if kind == 'timber' or rail else (1, 0, 0), plain=l > 2); m.box(x0, y0, -T, x1, y1, 0, side, st, top=False, bottom=True, **({} if l < 3 or side == 'flat' else dict(plain=True)))
    if hole and l < 2: [m.beam((-L * .1 + i * L * .05, b * .3 - .05, -.1), (-L * .1 + i * L * .05 + .1, b * .3 - .9 - .3 * (i % 2), -.5 - .2 * i), .06, .06, 'flat', RAIL, ends=False) for i in range(5)]
    if rail and l < 3:
        for y in (-.72, .72): [m.box(x0, y - .05, .02, x1, y + .05, .18, 'flat', RAIL) for x0, x1, y0, y1 in bays if y0 < y < y1]
    if l > 2: return
    for s in (-1, 1):
        y = s * (b - .18); X = [(-a, a)] if not hole or s > 0 else [(-a, -L * .1), (L * .1, a)]
        for x0, x1 in X:
            if kind in ('stone', 'concrete') and not rail: m.box(x0, y - .18, 0, x1, y + .18, .95, side, st, top=side)
            elif l < 2:
                n = max(1, round((x1 - x0) / (2.4 if kind == 'timber' else 2.0))); q = ('boards', .85) if kind == 'timber' else ('flat', IRON); w = .13 if kind == 'timber' else .06
                [m.box(x0 + (x1 - x0) * i / n - w / 2, y - w / 2, 0, x0 + (x1 - x0) * i / n + w / 2, y + w / 2, 1.0, *q, top=False) for i in range(n + 1)] if l == 0 else None; [m.beam((x0, y, z), (x1, y, z), w, w, *q, ends=False) for z in ((.5, 1.0) if l == 0 else (1.0,))]
def span(l, kind, L, W, H, rail=False, state=''):
    stone, timber, truss, girder, conc = (kind == k for k in ('stone', 'timber', 'truss', 'girder', 'concrete')); m = Mesh(0 if timber else 1); m.coarse = l > 1; a, b = L / 2, W / 2; hole = state == 'Holed'; mk = 'stone' if stone or kind == 'slab' else 'timber' if timber else 'concrete' if conc else 'iron'
    if state == 'Fallen': return fallen(l, kind, L, W, H, rail)
    deck(m, l, L, W, mk, rail, hole)
    if stone:                                                           # spandrels and vault
        n = (12, 8, 5, 3)[l]; rise = H - .7 - .25; P = [(-a + .5 + (L - 1.0) * i / n, -H + rise * math.sin(math.acos(max(-1, min(1, 2 * i / n - 1))))) for i in range(n + 1)]
        for (x0, z0), (x1, z1) in zip(P, P[1:]):
            for s in (-1, 1): q = [(x0, s * b, z0), (x1, s * b, z1), (x1, s * b, -.7), (x0, s * b, -.7)]; m.poly(q if s < 0 else q[::-1], 'ashlar', .95, 0, None, (0, 0, 0), plain=l > 2)
            m.poly([(x0, b, z0), (x1, b, z1), (x1, -b, z1), (x0, -b, z0)], 'ashlar', .7, 0, (0, 1, 0), plain=l > 2)
            if l == 0: [m.poly([(p[0], s * (b + .06), p[1]) for p in (((x0, z0), (x1, z1), (x1 * 1.05, z1 + .42), (x0 * 1.05, z0 + .42))[::1 if s < 0 else -1])], 'ashlar', 1.1) for s in (-1, 1)]
        for s in (-1, 1): m.box(min(s * a, s * (a - .5)), -b, -H, max(s * a, s * (a - .5)), b, -.7, 'ashlar', .95, top=False)
    elif timber: [m.beam((-a, y, -.55), (a, y, -.55), .26, .36, 'boards', .75) for y in ((-b * .75, 0, b * .75) if l < 2 else (-b * .75, b * .75))]
    elif girder:
        for y in (-b + .35, b - .35): m.box(-a, y - .20, -H, a, y + .20, -.3, 'flat', IRON, top=False, bottom=True)
        if l == 0: [m.box(-a + L * i / 10 - .05, y - .24, -H, -a + L * i / 10 + .05, y + .24, -.3, 'flat', tuple(c * 1.25 for c in IRON), top=False) for i in range(11) for y in (-b + .35, b - .35)]
        if l < 2: [m.beam((-a + L * (i + .5) / 6, -b + .35, -H * .7), (-a + L * (i + .5) / 6, b - .35, -H * .7), .15, .3, 'flat', IRON, ends=False) for i in range(6)]
    elif conc: [m.box(-a, y - .35, -H, a, y + .35, -.5, 'plaster', (.68, .67, .63), top=False, bottom=True) for y in (-b * .6, b * .6)]
    elif truss:                                                         # curved upper chords, posts and falling diagonals
        n = 10; X = [-a + L * i / n for i in range(n + 1)]; top = lambda i: H * (.62 + .38 * math.sin(math.pi * i / n)); c = tuple(x * 1.1 for x in IRON); g = lambda p, q, w: m.beam(p, q, w, w, 'flat', c, ends=False)
        for y in (-b, b):
            m.beam((-a, y, -.35), (a, y, -.35), .45, .7, 'flat', IRON)
            if l > 2: g((X[1], y, top(1)), (X[n - 1], y, top(n - 1)), .5); g((-a, y, 0), (X[1], y, top(1)), .5); g((a, y, 0), (X[n - 1], y, top(n - 1)), .5); continue
            g((-a, y, 0), (X[1], y, top(1)), .42); g((a, y, 0), (X[n - 1], y, top(n - 1)), .42)
            for i in range(1, n): g((X[i], y, 0), (X[i], y, top(i)), .26); g((X[i], y, top(i)), (X[i + 1], y, top(i + 1)), .42) if i < n - 1 else None; (g((X[i], y, top(i)), (X[i + 1], y, 0), .2) if i < n / 2 else g((X[i], y, 0), (X[i + 1], y, top(i + 1)), .2)) if i < n - 1 else None
        if l < 3:
            for i in range(1, n): g((X[i], -b, top(i)), (X[i], b, top(i)), .28); (g((X[i], -b, top(i)), (X[i + 1], b, top(i + 1)), .14), g((X[i], b, top(i)), (X[i + 1], -b, top(i + 1)), .14)) if l < 2 and i < n - 1 else None
    m.shadow(rays=24 if l < 2 else 10, ground=False); return m
def fallen(l, kind, L, W, H, rail):
    """Broken in the middle: both halves have slid off their piers and lie in the river, one end under water."""
    out = Mesh(0 if kind == 'timber' else 1); out.coarse = l > 1
    for s in (-1, 1):
        half = span(3 if l == 2 and kind == 'truss' else l, kind if kind != 'stone' else 'slab', L * .52, W, H, rail); t = {'truss': .16, 'stone': .30}.get(kind, .24) * s; c, q = math.cos(t), math.sin(t); r = .06 * s
        for tr in half.tri: out.tri.append(tuple(((s * L * .24 + p[0] * c + p[2] * q, p[1] + p[0] * r, max(.15, L * .055) + p[2] * c - p[0] * q * -1 * -1), unit((n[0] * c + n[2] * q, n[1], n[2] * c - n[0] * q)), uv, col) for p, n, uv, col in tr))
    if kind == 'stone' and l < 3: rubble(out, l, L * .42, W * .55, 1.3, 7)
    return out
def rubble(m, l, a, b, h, seed=1, mat='ashlar', tint=.85, n=None):
    """Broken masonry: blocks lying about, more in the middle."""
    r = random.Random(seed)
    for i in range((n or 34) // (1, 2, 4, 9)[l]):
        x, y = r.gauss(0, .42) * a, r.gauss(0, .42) * b; k = max(.1, 1 - (x / a) ** 2 - (y / b) ** 2); s = r.uniform(.25, .75) * (1 + .5 * (l > 1)); m.box(-s, -s * .7, -.5, s, s * .7, h * k * r.uniform(.4, 1.0), mat, tint * r.uniform(.8, 1.1), turn=r.random() * 3.14, at=(x, y, 0))
def pier(l, kind, ruin=False):
    timber = kind == 'timber'; m = Mesh(0 if timber else 1); m.coarse = l > 1; x, y, h = (.3, 5, 4) if timber else (1.8, 7.6, 6); h = 3 if ruin else h
    if timber:
        for u in ((-.8, -.27, .27, .8) if l < 2 else (-.8, .8)): m.pole((0, u * y / 2 * 1.18, -h), (0, u * y / 2, -.02 if not ruin else -.6 * abs(math.sin(u * 9))), .16, .15, 6 if l == 0 else 4, 'boards', .7)
        if not ruin: m.beam((0, -y / 2, -.18), (0, y / 2, -.18), .32, .32, 'boards', .8); (m.beam((.18, -y * .45, -h * .75), (.18, y * .42, -.5), .10, .20, 'boards', .75, up=(1, 0, 0)), m.beam((-.18, y * .45, -h * .75), (-.18, -y * .42, -.5), .10, .20, 'boards', .75, up=(1, 0, 0))) if l < 3 else None
    else:
        t, b = x / 2, y / 2 - .8; m.box(-t, -b, -h, t, b, 0, 'ashlar', .92, top='ashlar'); z = -h * .42 if not ruin else -.4
        for s in (-1, 1) if l < 3 else ():                              # cutwaters up and down the stream
            P = [(-t, s * b), (0, s * (b + .8 + .75)), (t, s * b)]
            for p, q in zip(P, P[1:]): f = [(*p, -h), (*q, -h), (*q, z), (*p, z)]; m.poly(f if s < 0 else f[::-1], 'ashlar', .9)
            f = [(-t, s * b, z), (0, s * (b + 1.55), z), (t, s * b, z)]; m.poly([f[0], f[1], (0, s * b, z + .9)] if s < 0 else [f[1], f[0], (0, s * b, z + .9)], 'ashlar', 1.05); m.poly([f[1], f[2], (0, s * b, z + .9)] if s < 0 else [f[2], f[1], (0, s * b, z + .9)], 'ashlar', 1.05)
        if l < 2 and not ruin: m.box(-t - .15, -b - .4, -.45, t + .15, b + .4, 0, 'ashlar', 1.05, bottom=True)
        if ruin and l < 3: rubble(m, l, t * 1.2, b, .8, 3, n=14)
    m.shadow(rays=20 if l < 2 else 10, ground=False); return m
def abutment(l, kind):
    timber = kind == 'timber'; m = Mesh(0 if timber else 1); m.coarse = l > 1; y, h = (5.6, 4) if timber else (6.6, 6); mat = ('boards', .75) if timber else ('ashlar', .92); m.box(-2.5, -y / 2, -h, 0, y / 2, -.03, *mat, top='boards' if timber else 'dirt')
    for s in (-1, 1) if l < 3 else ():                                  # wing walls falling back into the bank
        f = [(-2.5, s * y / 2, -h), (-6.5, s * (y / 2 + 2.2), -h), (-6.5, s * (y / 2 + 2.2), -h * .75), (-2.5, s * y / 2, -.03)]; m.poly(f if s > 0 else f[::-1], *mat); m.poly((f if s < 0 else f[::-1]), *mat)
    m.shadow(rays=16, ground=False); return m
def charge(l):
    m = Mesh(0); m.box(-.5, -.35, -.65, .5, .35, 0, 'boards', 1.05, bottom=True)
    if l < 2: [m.box(x - .04, -.37, -.67, x + .04, .37, .02, 'flat', (.08, .08, .07)) for x in (-.3, .3)]
    return m
def pontoon(l):                                                         # a flat boat across the stream with its bay of deck; z = 0 the water
    m = Mesh(0); m.coarse = l > 1; c = (.13, .15, .11); a, b, z = .85, 3.8, .55; e = 1.0
    for s in (-1, 1): f = [(s * a, -b + e, -.5), (s * a, b - e, -.5), (s * a, b, z), (s * a, -b, z)]; m.poly(f if s > 0 else f[::-1], 'flat', c); g = [(-a, s * (b - e), -.5), (a, s * (b - e), -.5), (a, s * b, z), (-a, s * b, z)]; m.poly(g if s < 0 else g[::-1], 'flat', c)
    m.poly([(-a, -b, z - .06), (a, -b, z - .06), (a, b, z - .06), (-a, b, z - .06)], 'flat', tuple(x * .5 for x in c))
    if l < 3: [m.box(-2.5, y - .09, z, 2.5, y + .09, z + .22, 'boards', .75, bottom=True) for y in ((-1.5, -.5, .5, 1.5) if l < 2 else (-1.4, 1.4))]
    m.box(-2.5, -1.8, z + .22, 2.5, 1.8, z + .28, 'boards', 1.05, bottom=l < 2, plain=l > 2)
    if l < 2: [m.box(-2.5, y - .08, z + .28, 2.5, y + .08, z + .44, 'boards', .85) for y in (-1.65, 1.65)]
    m.shadow(rays=16, ground=False); return m
def ramp(l):
    m = Mesh(0); f = [(-8, -1.8, .12), (0, -1.8, .08), (0, 1.8, .08), (-8, 1.8, .12)]; m.poly(f, 'boards', 1.0, 0, (0, 1, 0), plain=l > 2)
    if l < 3: [m.box(-8, y - .08, -.2, 0, y + .08, .22, 'boards', .8) for y in (-1.7, 1.7)]
    return m
S = [('SpanSlab', 'slab', 5, 6, 1, False), ('SpanStone', 'stone', 13, 6, 4, False), ('SpanTimber', 'timber', 6, 5, 1, False), ('SpanGirder', 'girder', 20, 6, 1.8, False), ('SpanTruss', 'truss', 62, 7, 9, False), ('SpanConcrete', 'concrete', 18, 8, 1.9, False), ('RailSpanStone', 'stone', 13, 5, 4, True), ('RailSpanGirder', 'girder', 20, 5, 1.8, True), ('RailSpanTruss', 'truss', 62, 6, 9, True)]
MODELS = {f'{n}_{st}1': (lambda l, k=(kind, L, W, H, r), st=st: span(l, *k, st[:-1])) for n, kind, L, W, H, r in S for st in ('', 'Holed_', 'Fallen_')}
# Pontoon_1 and PontoonRamp_1 are made by tools/assets/axis/boats.py.
MODELS |= {'PierStone_1': lambda l: pier(l, 'stone'), 'PierStone_Ruin_1': lambda l: pier(l, 'stone', True), 'PierTimber_1': lambda l: pier(l, 'timber'), 'PierTimber_Ruin_1': lambda l: pier(l, 'timber', True), 'AbutmentStone_1': lambda l: abutment(l, 'stone'), 'AbutmentTimber_1': lambda l: abutment(l, 'timber'), 'Charge_1': charge}
def build(only=None): return {n: model(n, [f(l) for l in range(4)], thin=1, kind='big') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('parts', build().values(), 'big')
