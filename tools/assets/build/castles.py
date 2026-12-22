# Castles (ThingKind Castle, 38 x 32 m; the map makes them larger or smaller). Until 22 December 2026 the simple shape of the first days stood there. Many castles were ruins long before the war: those are models of their own (Castle_British_2,
# _German_2, _Spanish_2). Castle_X_Ruin_n is what shells and fire leave. Gate towards -y.
# Sources: general knowledge of the kinds: a square Norman keep in a walled yard; a French castle of four round towers under slate cones; a German Burg with its Bergfried, its great house and a gate; an Italian Rocca with swallow-tailed merlons; a
# Spanish castle of pale stone round a keep with little corner turrets; a Polish one of brick, three wings round a court. No single castle is meant. All measures are guessed.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sacred import *
from broken import cut, jag, Blind
K = lambda l: dict(plain=l > 2)
def dim_(t, k): return tuple(v * k for v in t) if isinstance(t, tuple) else t * k
def merlons(m, l, a, b, z, mat, tint, wide=1.0, high=1.1, thick=.55, swallow=False):     # along the top of a wall from a to b
    if l > 1: return
    L = math.dist(a, b); n = max(1, round(L / (wide * (2 if l == 0 else 4)))); d = ((b[0] - a[0]) / L, (b[1] - a[1]) / L); turn = math.atan2(d[1], d[0])
    for i in range(n):
        s = L * (i + .5) / n; w = L / n * .27; at = (a[0] + d[0] * s, a[1] + d[1] * s, z)
        if swallow and l == 0: [m.box(min(e * w, e * w * .25), -thick / 2, 0, max(e * w, e * w * .25), thick / 2, high * 1.25, mat, tint, turn=turn, at=at) for e in (-1, 1)]; m.box(-w * .3, -thick / 2, 0, w * .3, thick / 2, high * .7, mat, tint, turn=turn, at=at)
        else: m.box(-w, -thick / 2, 0, w, thick / 2, high, mat, tint, turn=turn, at=at)
def curtain(m, l, a, b, h, mat, tint, thick=1.5, gate=None, swallow=False, crown=True):   # a wall with a walk; gate: how wide, in its middle
    L = math.dist(a, b); d = ((b[0] - a[0]) / L, (b[1] - a[1]) / L); turn = math.atan2(d[1], d[0]); at = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, 0); q = dict(turn=turn, at=at, **K(l))
    if gate and l < 3: m.box(-L / 2, -thick / 2, -2, -gate / 2, thick / 2, h, mat, tint, **q); m.box(gate / 2, -thick / 2, -2, L / 2, thick / 2, h, mat, tint, **q); m.box(-gate / 2, -thick / 2, 3.6, gate / 2, thick / 2, h, mat, tint, bottom=True, **q); m.poly([(at[0] - d[0] * gate / 2, at[1] - d[1] * gate / 2, 0), (at[0] + d[0] * gate / 2, at[1] + d[1] * gate / 2, 0), (at[0] + d[0] * gate / 2, at[1] + d[1] * gate / 2, 3.7), (at[0] - d[0] * gate / 2, at[1] - d[1] * gate / 2, 3.7)], 'flat', (.05, .036, .022))
    else: m.box(-L / 2, -thick / 2, -2, L / 2, thick / 2, h, mat, tint, **q)
    if crown: o = (d[1] * (thick / 2 - .28), -d[0] * (thick / 2 - .28)); merlons(m, l, (a[0] + o[0], a[1] + o[1]), (b[0] + o[0], b[1] + o[1]), h, mat, tint, swallow=swallow)
def round_tower(m, l, x, y, r, h, mat, tint, top='battle', roof=('slate', .96), n=14, slits=True):
    if l == 3: m.pole((x, y, -2), (x, y, h), r * .98, r * .98, 4, mat, tint, plain=True); return top == 'battle' or m.pole((x, y, h), (x, y, h + r * 2.6), r, 0, 4, *roof, plain=True)
    lathe(m, l, x, y, [(r * 1.12, -2), (r, 2.0), (r, h)], n, mat, tint)
    if top == 'battle':
        N = {0: n, 1: max(6, round(n * .75) // 2 * 2)}.get(l, 6)
        lathe(m, l, x, y, [(r, h - .9), (r * 1.13, h - .3), (r * 1.13, h + .25)], n, mat, tint) if l < 2 else None; m.poly([(*p, h + .05) for p in around(x, y, r * .98, N)], mat, dim_(tint, .8), 0, (1, 0, 0), **K(l))
        if l < 2: [m.box(-r * .24, -.25, 0, r * .24, .25, 1.15, mat, tint, turn=6.2832 * (k + .5) / N + 1.5708, at=(x + r * 1.02 * math.cos(6.2832 * (k + .5) / N), y + r * 1.02 * math.sin(6.2832 * (k + .5) / N), h + .2)) for k in range(0, N, 1 if l == 0 else 3)]
    else: lathe(m, l, x, y, [(r * 1.18, h - .1), (r * .55, h + r * 1.35), (0, h + r * 2.7)], n, *roof, .5)
    if slits and l < 2: [m.cell((x + (r + .05) * math.cos(a) + .18 * math.sin(a), y + (r + .05) * math.sin(a) - .18 * math.cos(a), z), (-math.sin(a), math.cos(a), 0), (0, 0, 1), .36, 1.3, 'dark') for a in np.arange(.4, 6.3, 1.571) for z in (h * .35, h * .7)]
def square_tower(m, l, x, y, w, h, mat, tint, top='battle', roof=('plain', .92), swallow=False, turrets=0, wins=2, out=.0, cell='arch'):
    m.box(x - w / 2, y - w / 2, -2, x + w / 2, y + w / 2, h, mat, tint, top=mat, **K(l)); e = w / 2 + out
    if out and l < 3: m.box(x - e, y - e, h - .6, x + e, y + e, h + .1, mat, tint, bottom=True)
    if top == 'battle':
        P = [(x - e + .25, y - e + .25), (x + e - .25, y - e + .25), (x + e - .25, y + e - .25), (x - e + .25, y + e - .25)]; [merlons(m, l, P[i], P[(i + 1) % 4], h + .05, mat, tint, swallow=swallow, wide=.9) for i in range(4)]
        if turrets and l < 3: [round_tower(m, max(l, 1), sx * w / 2 + x, sy * w / 2 + y, turrets, h + 2.6, mat, tint, 'battle', n=8, slits=False) for sx in (-1, 1) for sy in (-1, 1)]
    elif top == 'spire': spire(m, l, x, y, w / 2, h, h + w * 1.15, *roof, 4)
    if l < 3:
        for i in range(wins):
            z = h * (i + 1) / (wins + 1.3)
            for c, s in ((0, -1), (1, 0), (0, 1), (-1, 0)): [m.cell((x + c * (w / 2 + .05) + s * u * w + s * .45, y + s * (w / 2 + .05) - c * u * w - c * .45, z), (-s, c, 0), (0, 0, 1), .9, 1.7, cell) for u in ((-.22, .22) if w > 8 and l < 2 else (0,))]
def wing(m, l, x, y, L, D, H, wall, roof, pitch, turn=0.0, front='', back='', st=3.8, ends=('gable', 'gable'), page=1, chim=1):      # a house inside the walls
    q = Mesh(page); q.coarse = l > 1; h = House(q, l, L, D, H, *wall, 0); R = Roof(L, D, H, pitch, ends, .35, .25, .1); h.walls(roof=R); R.crisp(q, *roof, l); [openings(h, s, t, st, 1.1) for s, t in (('f', front), ('b', back)) if t]
    [chimney(q, l, L * .25 * s, D * .1, R.under(L * .25 * s, D * .1) - .3, R.ridge + 1.2, .8, .6) for s in ((-1, 1) if chim > 1 else (1,) if chim else ())]; m.put(q, turn, (x, y, 0))
def court(m, l, w, d, c=('dirt', .95)): m.poly([(-w, -d, .06), (w, -d, .06), (w, d, .06), (-w, d, .06)], *c, **K(l)) if l < 3 else None
def rect(m, l, W, D, h, mat, tint, gate, swallow=False, thick=1.5): P = [(-W, -D), (W, -D), (W, D), (-W, D)]; [curtain(m, l, P[i], P[(i + 1) % 4], h, mat, tint, thick, gate if i == 0 else None, swallow) for i in range(4)]; return P
def leaf_(m, l, y): m.cell((-1.5, y, 0), (1, 0, 0), (0, 0, 1), 3.0, 3.7, 'gated') if l < 3 else None
def british(l):
    m = Mesh(1); m.coarse = l > 1; S = ('rubble', 1.0); P = rect(m, l, 17.5, 14.5, 7.0, *S, 3.2); court(m, l, 17, 14, ('dirt', (.72, .84, .45))); [round_tower(m, l, *p, 2.7, 9.0, *S) for p in P]; [round_tower(m, l, s * 3.4, -15.0, 2.0, 10.2, *S) for s in (-1, 1)]
    square_tower(m, l, 4.5, 4.0, 13.0, 18.5, 'ashlar', .94, wins=3); [square_tower(m, max(l, 1), 4.5 + a * 6.0, 4.0 + b * 6.0, 2.6, 21.0, 'ashlar', .96, wins=0) for a in (-1, 1) for b in (-1, 1)] if l < 3 else None
    wing(m, l, -10.5, 8.2, 12, 7, 5.0, S, ('slate', .96), 48, 0, 'T T D T', '', 5.0); return m.shadow(rays=24 if l < 2 else 8)
def french(l):
    m = Mesh(1); m.coarse = l > 1; S = ('ashlar', (1.0, .97, .90)); W, D = 15.5, 12.5; P = rect(m, l, W, D, 7.5, *S, 3.0); court(m, l, 15, 12); [round_tower(m, l, *p, 3.2, 12.5, *S, 'cone') for p in P]; square_tower(m, l, 0, -D, 6.4, 11.5, *S, 'spire', ('slate', .96), wins=1); leaf_(m, l, -D - 3.26)
    wing(m, l, 0, D - 4.0, 25, 8.5, 9.5, S, ('slate', .97), 56, 0, 'T T T D T T T/T T T T T T T', 'T . T . T . T/T T T T T T T', 4.4, chim=2); wing(m, l, W - 4.0, -1.5, 13, 7, 7.6, S, ('slate', .95), 54, -1.5708, 'T T D T/T T T T', '', 3.7); return m.shadow(rays=24 if l < 2 else 8)
def german(l):
    m = Mesh(1); m.coarse = l > 1; S = ('rubble', (1.05, 1.0, .92)); P = [(-16, -9), (-5, -14), (15, -12), (17, 6), (6, 14), (-14, 12)]; court(m, l, 13, 9)
    for i, p in enumerate(P): curtain(m, l, p, P[(i + 1) % 6], 6.5 + (i % 3) * .7, *S, 1.4, 3.0 if i == 1 else None, crown=i in (0, 1, 5))
    square_tower(m, l, -5.0, -1.0, 7.0, 25, 'ashlar', .92, 'spire', ('slate', .95), wins=3, cell='window6'); wing(m, l, 3, 8.6, 23, 9.5, 9.5, ('plaster', (1.0, .97, .88)), ('plain', .90), 56, -.12, 'w w w D w w w/w w w w w w w', 'w . w . w . w/w w w w w w w', 4.2, chim=2)
    wing(m, l, 12.0, -4.0, 12, 7, 6.8, ('timbered', 1.0), ('plain', .88), 54, -1.48, 'w w D w/w w w w', '', 3.2); [round_tower(m, l, *P[k], 2.6, 9.5, *S, 'cone', ('plain', .9)) for k in (0, 1, 3)]; return m.shadow(rays=24 if l < 2 else 8)
def italian(l):
    m = Mesh(1); m.coarse = l > 1; S = ('brick', (1.0, .92, .84)); W, D = 16.0, 13.0; P = rect(m, l, W, D, 10.0, *S, 3.2, True, 1.8); court(m, l, 15, 12); [square_tower(m, l, *p, 6.0, 14.0 + 7 * (i == 3), *S, swallow=True, out=.45, wins=1 + (i == 3)) for i, p in enumerate(P)]; square_tower(m, l, 0, -D, 6.6, 13.0, *S, swallow=True, out=.45, wins=1); leaf_(m, l, -D - 3.36)
    wing(m, l, 0, D - 5.0, 25, 8, 9.0, S, ('pan', 1.0), 22, 0, 'A A A A A/T T T T T', '', 4.4); return m.shadow(rays=24 if l < 2 else 8)
def spanish(l):
    m = Mesh(1); m.coarse = l > 1; S = ('ashlar', (1.0, .88, .68)); W, D = 16.0, 13.0; P = rect(m, l, W, D, 9.0, *S, 3.0); court(m, l, 15, 12, ('dirt', (1.0, .90, .72))); [round_tower(m, l, *p, 3.0, 11.0, *S) for p in P[:2] + P[3:]]; [round_tower(m, l, x, y, 2.0, 10.4, *S, n=10) for x, y in ((0, D), (-W, 0), (W, -2), (-4, -D), (4, -D))]
    square_tower(m, l, W - 5.0, D - 5.0, 11.0, 21.0, *S, turrets=1.35, wins=3); wing(m, l, -7.5, D - 4.6, 14, 7, 6.0, S, ('pan', 1.0), 22, 0, 'T D T T', '', 5.0); return m.shadow(rays=24 if l < 2 else 8)
def polish(l):
    m = Mesh(1); m.coarse = l > 1; S = ('brick', .97); W, D = 13.5, 11.0; court(m, l, 13, 11, ('fieldstone', .9)); R_ = ('plain', .92)
    wing(m, l, 0, D, 34, 8.5, 10.5, S, R_, 50, 0, 'w w w w D w w w w/w w w w w w w w w', 'T T T T T T T T T/T T T T T T T T T', 4.6, chim=2); wing(m, l, W + 1, -2.0, 20, 8, 9.0, S, R_, 50, -1.5708, 'w w D w w/w w w w w', 'T T T T T/T T T T T', 4.2); wing(m, l, -W - 1, -2.0, 20, 8, 9.0, S, R_, 50, 1.5708, 'w w D w w/w w w w w', 'T T T T T/T T T T T', 4.2)
    curtain(m, l, (-W + 2, -D - 1.0), (W - 2, -D - 1.0), 6.5, *S, 1.4, 3.2); square_tower(m, l, 0, -D - 1.0, 7.0, 15.0, *S, 'spire', ('plain', .9), wins=2, cell='tall'); leaf_(m, l, -D - 4.56); round_tower(m, l, W + 2.5, -D - 1, 3.4, 17.0, *S, 'cone', ('plain', .9)); return m.shadow(rays=24 if l < 2 else 8)
LIVING = {'Castle_British_1': british, 'Castle_French_1': french, 'Castle_German_1': german, 'Castle_Italian_1': italian, 'Castle_Spanish_1': spanish, 'Castle_Polish_1': polish}
KEEP = {british: (4.5, 4.0, 8.2, 21), french: (0, -12.5, 3.4, 11.5), german: (-5, -1, 3.7, 25), italian: (-16, 13, 3.6, 21), spanish: (11, 8, 7.2, 21), polish: (0, -12, 3.7, 15)}       # the strongest tower: x, y, half its width, height
def broken_(f, seed, old=False):
    """Walls with broken tops, no roofs. old: ruined for centuries: no soot, the great tower half standing."""
    def g(l):
        m = Mesh(1); m.coarse = l > 1; j = jag(seed)
        with Blind(): T = f(l).tri
        x, y, w, h = KEEP[f]; r = random.Random(seed); ph = [r.uniform(0, 6.28) for _ in range(3)]; H = lambda p: (h * .72 + 2.6 * math.sin(p[0] * .9 + ph[0]) + 2.2 * math.sin(p[1] * .8 + ph[1])) if abs(p[0] - x) < w and abs(p[1] - y) < w else 4.6 + 1.9 * math.sin(p[0] * .33 + ph[1]) + 1.7 * math.sin(p[1] * .41 + ph[2])
        T = [t for t in T if not (abs(unit(cross(sub(t[1][0], t[0][0]), sub(t[2][0], t[0][0])))[2]) > .3 and max(v[0][2] for v in t) > 1.2)]; k = 1.0
        for _ in range(8):                                              # coarser cuts until it is within its number of triangles
            m.tri = list(T); cut(m, lambda p: p[2] - max(.4, H(p) + (.8 * j(p[0], p[1], 0) if l < 2 else 0)), (1.6, 4.0, 9, 40)[l] * k, .01 if old else 1.8, 1.0 if old else .3)
            if m.count() <= (6000, 2600, 700, 180)[l]: break
            k *= 1.5
        return m
    return g
def ruin_name(n): q = n.rsplit('_', 1); return f'{q[0]}_Ruin_{q[1]}'
OLD = {'Castle_British_2': broken_(british, 5, True), 'Castle_German_2': broken_(german, 6, True), 'Castle_Spanish_2': broken_(spanish, 7, True)}
MODELS = LIVING | OLD | {ruin_name(n): broken_(f, 20 + i) for i, (n, f) in enumerate(LIVING.items())}
def build(only=None): return {n: model(n, [f(l) for l in range(4)], thin=int(n in OLD or '_Ruin_' in n), kind='big') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('castles', build().values(), 'big')
