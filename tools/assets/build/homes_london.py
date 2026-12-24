# London's houses: terraces of stock brick gone dark with soot, three houses to a front of 15.8 m, sash windows that grow smaller towards the parapet, slates behind it, a forest of chimney pots on the walls between
# the houses; stucco in the west, red brick of the nineties, Portland stone in the City; small gardens and mews behind.
# Sources: Building Act of 1774 (rates of houses, windows set back) and the general look of Georgian and Victorian terraces as the English Wikipedia (Terraced houses in the United Kingdom, Georgian architecture) tells it.
# Guessed: all measures.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from homes import *
import stone
from stone import Page, Cell, flatcell, courses
H = 15.2
STOCK, STOCKP, REDB, WHITE = (.40, .355, .285), (.51, .455, .365), (.45, .265, .215), (.74, .725, .675)
def tone(f, k): return lambda *a: (lambda q: (np.clip(q[0] * np.array(k), 0, 1), q[1], q[2]))(f(*a))
def stock(h, w): return courses(h, w, 501, .075, .23, .010, .006, ((.335, .295, .235), (.485, .43, .335)))
def redbrick(h, w): return courses(h, w, 511, .075, .23, .010, .006, ((.35, .20, .165), (.475, .29, .235)))
def stucco(h, w): c, r, o = stone.smooth(h, w); return np.clip(c * np.array((1.02, 1.04, 1.10)), 0, 1), r, o
def panes_(c, on, x0, y0, x1, y1, nx, ny, white=(.72, .71, .67)): c.glass(on, (x1 - x0) / nx, (y1 - y0) / ny, x0, y0, .04, white, curtain=.5); c.put(on & (np.abs(c.Y - (y0 + y1) / 2) < .035), -.16, white); return c
def esash(w, h, wall, head=None, nx=3, ny=4, seed=1, sill=(.60, .585, .54), arch=False):    # a sliding window set back in the brick, under a flat arch of rubbed bricks, on a sill of stone
    c = Cell(w, h, seed=seed, col=wall); a, b, t = .13, w - .13, h - .30; head = head or tuple(v * 1.12 for v in wall); on = c.box(a, .14, b, t) if not arch else c.round(w / 2, .14, w / 2 - .13, t - w / 2 + .28); c.put(c.box(.02, t, w - .02, h - .02), .012, head); X = (c.X - w / 2) / (1 + .25 * (c.Y - t)); c.put(c.box(.02, t, w - .02, h - .02) & (np.abs((X / .075) % 1 - .5) > .42), 0); panes_(c, on, a, .14, b, t, nx, ny); c.put(c.box(.03, .02, w - .03, .14), .10, sill); return c.done()
def edoor(col, seed):                                                    # the door with its fanlight between two pilasters of stucco
    c = Cell(1.9, 3.3, seed=seed, col=WHITE); c.put(c.box(.08, 0, .40, 2.95), .10); c.put(c.box(1.5, 0, 1.82, 2.95), .10); c.put(c.box(0, 2.95, 1.9, 3.12), .22); on = c.round(.95, 0, .48, 2.42); c.put(on, -.25, col, .5); f = on & (c.Y > 2.30); c.glass(f, .32, 1, .47, 2.3, .03); c.put(on & (np.abs(c.Y - 2.26) < .06), -.15, WHITE)
    for x0 in (.56, 1.0):
        for y0, y1 in ((.25, .95), (1.12, 2.08)): c.put(c.box(x0, y0, x0 + .34, y1), -.22); c.put(c.box(x0 + .05, y0 + .05, x0 + .29, y1 - .05), -.27, np.array(col) * .8)
    c.put(np.hypot(c.X - .95, c.Y - 1.05) < .05, -.12, (.5, .42, .2)); return c.done(.6)
def eshop(kind, seed, w=5.0, h=3.5):                                     # a shop over a whole small front: fascia, stall riser, door at one side
    c = Cell(w, h, 52, seed=seed, col=WHITE); col = np.array([(.20, .10, .08), (.10, .17, .13), (.13, .12, .11), (.12, .15, .24)][kind]); c.put(c.box(.12, 0, w - .12, h - .1), -.04, col, .6); c.put(c.box(.12, 2.72, w - .12, h - .16), .10, col * 1.1); c.put(c.box(.06, h - .16, w - .06, h - .04), .24, col * 1.3); dx = 3.55 if kind % 2 else .45
    s0, s1 = (.45, 3.3) if kind % 2 else (1.7, w - .45); c.glass(c.box(s0, .62, s1, 2.6), (s1 - s0) / 3, 1.5, s0, .62, .05, col * 1.4, -.10); q = c.box(s0, .62, s1, 1.5) & (c.r < .2); g = noise(*c.z.shape, seed + 3, 9); c.c = np.where(q[..., None], lerp((.28, .20, .12), (.66, .56, .40), g), c.c); c.glass(c.box(dx, .05, dx + 1.0, 2.6), 1.0, 1.9, dx, .7, .08, col * 1.3, -.35); c.put(c.box(dx + .02, .05, dx + .98, .66), -.3, col)
    X = (c.X - .7) / .27; L = np.random.default_rng(seed).random(24); i = np.clip(X.astype(int), 0, 23); on = (c.Y > 2.86) & (c.Y < 3.16) & (X > 1) & (X < 13) & (X % 1 < .7) & (L[i] > .12) & ((np.abs(X % 1 - .13) < .12) | (np.abs(X % 1 - .57) < .12) & (L[(i + 5) % 24] > .35) | (np.abs(c.Y - 3.01 - .11 * np.sign(L[(i + 9) % 24] - .5)) < .035)); c.put(on, .14, (.68, .60, .38))
    if kind in (0, 3): e = (c.Y > 2.05) & (c.Y < 2.74); c.put(e, .32 - .3 * (c.Y - 2.05) / .7); s_ = (np.floor(c.X / .34) % 2)[..., None]; c.c = np.where(e[..., None], np.array((.60, .57, .50)) * s_ + (np.array((.42, .16, .13)) if kind == 0 else np.array((.24, .31, .25))) * (1 - s_), c.c)
    return c.done(.8)
def pub(w=4.0, h=3.9):
    c = Cell(w, h, 52, seed=77, col=(.30, .12, .09)); c.put(c.box(.1, 3.0, w - .1, 3.62), .12, (.12, .16, .12)); c.put(c.box(0, 3.62, w, 3.8), .28, (.40, .30, .16)); [c.put(c.box(x, 0, x + .28, 3.0), .14, (.36, .16, .11)) for x in (.08, w / 2 - .14, w - .36)]
    for x0 in (.5, w / 2 + .28): c.glass(c.box(x0, 1.1, x0 + 1.2, 2.85), .4, .58, x0, 1.1, .04, (.45, .34, .2), -.1); c.c = np.where((c.box(x0, 1.1, x0 + 1.2, 2.2) & (c.r < .2))[..., None], lerp((.42, .38, .27), (.62, .57, .42), noise(*c.z.shape, 5, 12)), c.c); c.put(c.box(x0, .15, x0 + 1.2, .98), -.02, (.22, .09, .07))
    return c.done(.7)
def terrace(wall, strip, tint, seed, ground='door', cells=('t1', 't2', 't3', 't4'), shops=0, balcony=True, porch=False):
    """Three houses of two windows each."""
    f = Front(W, H, strip, tint, 3.55 if ground != 'plain' else 0, 'stucco', .20); q = W / 3; r = np.random.default_rng(seed); Z, HH = (4.1, 7.75, 10.75, 13.0), (2.95, 2.45, 1.95, 1.5)
    for j in range(3):
        c = -W / 2 + q * (j + .5); side_ = -1 if (j + seed) % 2 else 1
        if j in range(shops) if shops else 0: f.put(f'eshop{(seed + j) % 4 + 1}', c, 0, 5.1, 3.5)
        else: f.put('edoor' + str((seed + j) % 3 + 1), c + side_ * 1.32, .05); f.put('g1', c - side_ * 1.05, .75, 1.35, 2.35)
        for z, k, h in zip(Z[:4 if H > 14.6 else 3], cells, HH): [f.put(k, c + e * 1.28, z, 1.35 if k != 't4' else 1.2, h) for e in (-1, 1)]
        if balcony and not (shops and j < shops): f.balcony(4.02, c - 2.3, c + 2.3, .55)
    f.band('stucco', 3.5, .22, .10); f.band('stucco', H - .30, .30, .14); f.top = (.01, .01); return f
def stonefront(seed, tint=(1, 1, 1), n=5):                                 # an office or a bank in Portland stone
    f = Front(W, H, 'port', tint, 4.0, 'portr', .10); p = (W - .5) / n; f.row(.5, 'archp', n, 1.9, 3.1, skip=(n // 2,)); f.put('coachp', 0, 0, 2.5, 3.7); [f.row(z, c, n, w, h) for z, c, w, h in ((4.9, 'gablep', 1.8, 3.1), (8.9, 'sashp', 1.45, 2.5), (12.1, 'sashp', 1.4, 1.9))]; [f.pier(-W / 2 + .25 + p * i, 4.4, 13.9, .55, .16) for i in range(n + 1)]; f.band('port', 4.05, .3, .18); f.top = (1.0, .75); return f
def mansions(seed, n=5):                                                 # red brick and bands of stone, bay windows, a gable in the roof
    f = Front(W, H, 'redbrick', (1, 1, 1), 3.6, 'stucco', .16); p = (W - .5) / n; [f.put(f'eshop{(seed + i) % 4 + 1}', -W / 2 + 2.75 + 5.15 * i, 0, 5.1, 3.5) for i in range(3)]; [f.row(z, 'r1', n, 1.5, 2.35) for z in (4.3, 7.3, 10.2)]; f.row(12.9, 'r2', n, 1.4, 1.6); [f.band('stucco', z, .16, .05) for z in (4.1, 6.9, 7.1 + 2.75, 12.6)]; f.top = (.5, .4); return f
def paired(w, base, cells, strip, tint, seed):                           # of a corner
    f = Front(w, H, strip, tint, 3.7, 'stucco', .20); n = max(1, round(w / 3.1)); f.row(0, 'pub', max(1, round(w / 4.1)), min(4.1, (w - .4) / max(1, round(w / 4.1))), 3.8); [f.row(z, c, n, 1.35, h) for z, c, h in zip((4.4, 7.9, 10.9, 13.0), cells, (2.8, 2.35, 1.9, 1.5))]; f.band('stucco', 3.85, .25, .2); f.band('stucco', H - .3, .3, .16); f.top = (.01, .01); return f
FRONTS = {'front1': terrace(STOCK, 'stock', (1, 1, 1), 1), 'front2': terrace(STOCK, 'stock', (.78, .77, .76), 2, shops=3, balcony=False), 'front3': terrace(WHITE, 'stucco', (.98, .96, .92), 3, cells=('w1', 'w2', 'w3', 'w4')), 'front4': stonefront(4), 'front5': mansions(5), 'front6': terrace(STOCK, 'stock', (.88, .86, .84), 6, shops=2, balcony=False), 'front7': terrace(REDB, 'redbrick', (.86, .84, .84), 7, cells=('r1', 'r1', 'r1', 'r2'), balcony=False)}
CUTW = 3.6 * 2 ** .5
CORNERS = {'long1': paired(W - 3.6, 0, ('t1', 't2', 't3', 't4'), 'stock', (.88, .87, .86), 1), 'cut1': paired(CUTW, 0, ('t1', 't2', 't3', 't4'), 'stock', (.88, .87, .86), 1), 'long2': stonefront(9, n=4), 'cut2': stonefront(9, n=1)}
CORNERS['long2'].w = W - 3.6; CORNERS['cut2'].w = CUTW
def refit(f, w, n):                                                      # the same front at another width
    g = stonefront(9, n=n); k = (w - .5) / (W - .5); g.w = w; g.items = [(c, u * k, z, (cw or 1.5) * min(1, max(k, .62)) if n > 1 else min(cw or 1.5, w * .55), h) for c, u, z, cw, h in g.items]; g.piers = [(u * k, *q) for u, *q in g.piers]; return g
CORNERS['long2'], CORNERS['cut2'] = refit(None, W - 3.6, 3), refit(None, CUTW, 1)
KP = (.90, .945, 1.04)
LAZY = lambda: PAGE
def back_(w, h, ppm, seed): return lambda: tone(lambda: yard_picture(w, h, 3.2, ppm, seed, (.42, .37, .30)), (1, 1, 1))()
CELLS = fires((.37, .33, .27), (.34, .29, .22), (.40, .13, .10)) + [('t1', 1.35, 2.95, lambda: esash(1.35, 2.95, STOCK, nx=3, ny=6, seed=21)), ('t2', 1.35, 2.45, lambda: esash(1.35, 2.45, STOCK, seed=22)), ('t3', 1.35, 1.95, lambda: esash(1.35, 1.95, STOCK, seed=23)), ('t4', 1.2, 1.5, lambda: esash(1.2, 1.5, STOCK, ny=2, seed=24)), ('w1', 1.35, 2.95, lambda: esash(1.35, 2.95, WHITE, ny=6, seed=25)), ('w2', 1.35, 2.45, lambda: esash(1.35, 2.45, WHITE, seed=26)),
         ('w3', 1.35, 1.95, lambda: esash(1.35, 1.95, WHITE, seed=27)), ('w4', 1.2, 1.5, lambda: esash(1.2, 1.5, WHITE, ny=2, seed=28)), ('r1', 1.5, 2.35, lambda: esash(1.5, 2.35, REDB, (.62, .59, .52), 2, 2, 29)), ('r2', 1.4, 1.6, lambda: esash(1.4, 1.6, REDB, (.62, .59, .52), 2, 2, 30)), ('g1', 1.35, 2.35, lambda: esash(1.35, 2.35, WHITE, seed=31, arch=True)), *((f'edoor{i + 1}', 1.9, 3.3, lambda i=i: edoor([(.05, .055, .06), (.10, .17, .12), (.28, .07, .06)][i], 32 + i)) for i in range(3)),
         *((f'eshop{i + 1}', 5.0, 3.5, lambda i=i: eshop(i, 41 + i)) for i in range(4)), ('pub', 4.0, 3.9, pub), ('gablep', 1.9, 3.3, tone(lambda: stone.sash(1.9, 3.3, 'gable', 0, 6, wide=.24), KP)), ('sashp', 1.5, 2.6, tone(lambda: stone.sash(1.5, 2.6, 'flat', 0, 3), KP)), ('archp', 2.2, 3.6, tone(lambda: stone.arched(2.2, 3.6, 11), KP)), ('coachp', 3.0, 4.4, tone(stone.coach, KP)), ('dormer', 1.6, 2.4, stone.dormer),
         ('white', 1.0, 1.0, flatcell((1, 1, 1))), ('dark', .5, .5, flatcell((.05, .05, .05))), ('yard', 7.9, 9.6, back_(7.9, 9.6, 24, 3)), ('yard2', 15.8, H, back_(15.8, H, 16, 5))] + [(n, f.w, f.h, lambda f=f: f.picture(LAZY)) for n, f in (FRONTS | CORNERS).items()]
ST = {q[0]: q for q in stone.STRIPS}; as_ = lambda new, old, k: (new, *ST[old][1:3], tone(ST[old][3], k))
PAGE = Page('london', [('stock', 1.2, 48, stock), ('redbrick', 1.2, 48, redbrick), ('stucco', 1.2, 48, stucco), as_('port', 'lime', KP), as_('portr', 'rust', KP), ST['slate'], ST['lead'], ST['zinc'], ST['smooth'], ST['setts'], ST['turf'], ST['railing'], as_('cornice', 'cornice', KP), as_('tiles', 'tiles', (.86, .84, .84))], CELLS, {**stone.SIZES, **FIRE, 'yard': 24, 'yard2': 16, 'eshop1': 52, 'eshop2': 52, 'eshop3': 52, 'eshop4': 52, 'pub': 52, 'coachp': 56, **{n: 16 for n in FRONTS | CORNERS}})
def roof(m, x0, y0, x1, y1, z, name, plan=None, top=None):
    """Behind the parapet low slates; on every wall between two houses a broad stack with its pots."""
    k = {'front3': 'stucco', 'front5': 'redbrick', 'front7': 'redbrick', 'front4': 'port', 'cut2': 'port'}.get(name, 'stock'); three = name not in ('front4', 'front5'); up = 2.5; T = (.8, .8, .8)
    if plan is None:
        ya, yb, yr, zl = y0 + .45, y1 - .2, (y0 + y1) / 2, z - .7
        if m.l < 2: m.poly([(x1, ya, zl), (x0, ya, zl), (x0, ya, z), (x1, ya, z)], k, T); m.poly([(x0, y0, z), (x1, y0, z), (x1, ya, z), (x0, ya, z)], 'stucco' if k != 'port' else 'port', .9)
        if m.l > 1: zl, ya = z, y0
        if name == 'front5': m.poly([(x0, ya, zl), (x1, ya, zl), (x1, ya + 1.5, z + 3.0), (x0, ya + 1.5, z + 3.0)], 'slate'); ya += 1.5; zl = z + 3.0; up = 3.9; m.l < 2 and [m.cell((x0 + 2.0 + 3.6 * i, y0 + .7, z - .1), (1, 0, 0), (0, 0, 1), 1.7, 2.7, 'dormer') for i in range(4)]
        m.poly([(x0, ya, zl), (x1, ya, zl), (x1, yr, z + up), (x0, yr, z + up)], 'slate', 1.0, .1); m.poly([(x1, yb, z - .1), (x0, yb, z - .1), (x0, yr, z + up), (x1, yr, z + up)], 'slate', .95, .1)
        for s, x in ((1, x1), (-1, x0)): Q = [(x, y0 + .05, -1), (x, y1 - .05, -1), (x, y1 - .05, z), (x, yr, z + up + .3), (x, y0 + .05, z)]; m.poly(Q if s > 0 else Q[::-1], ad(name, s), 1.0)
        X = [x0 + .3, x0 + W / 3, x1 - W / 3, x1 - .3] if three else [x0 + .3, x1 - .3]
        if m.l < 2: [stacks(m, x, yr, z + up - .4, 2, 3.0, 1.9, k if k != 'port' else 'stock', (.66, .64, .62), 7 if m.l == 0 else 0, .6) for x in X]
        elif m.l == 2: [m.box(x - .3, yr - 4, z + up - 1, x + .3, yr + 4, z + up + 1.6, 'stock', (.6, .6, .6)) for x in X]
        return
    h = W / 2; c = (h * .2, h * .2, z + up); P = [(*p, z - (.6 if m.l < 2 else 0)) for p in outset(plan, -.4 if m.l < 2 else 0)]
    if m.l < 2: [m.poly([(*plan[i], z), (*plan[(i + 1) % 5], z), (*outset(plan, -.4)[(i + 1) % 5], z), (*outset(plan, -.4)[i], z)], 'stucco' if k != 'port' else 'port', .9) for i in range(3)]
    [m.poly([P[i], P[(i + 1) % 5], c], 'slate', 1.0, .1) for i in range(5)]; stacks(m, h - .35, 0, z + up - .6, 2, 3.0, 2.4, 'stock', (.66, .64, .62), 7 if m.l == 0 else 0, .6)
PARTY_L = ('fire1', 1.0)
class London(City):
    def lot(s, name, total, sidewing=1, rear=True, both=False, wide=5.2, seed=1):
        """Behind each of the three houses a narrow wing, then a strip of garden between walls, and at the end of a deep plot the mews."""
        def f(l):
            m = s.mesh(l); y0 = -total / 2; s.head(m, name, y0); a = y0 + D; e = total / 2; b = e - (7.0 if rear else 0); q = W / 3; hw = 7.4
            for j in range(3):
                x0 = -W / 2 + q * j; x1 = x0 + q; sd = (j + seed) % 2; u0, u1 = (x0, x0 + 2.5) if sd else (x1 - 2.5, x1); L = min(6.0, b - a - 2)
                if l < 3: rooms(m, u0, u1, a, a + L, hw, s.page, ('0', 'w' if sd else 'x', 'x', 'x' if sd else 'w'), roof='slate', shed='l' if not sd else 'r', blind=s.blind)
                elif j == 1: m.box(-W / 2, a, 0, W / 2, a + 3.4, hw, 'stock', (.7, .7, .7), top='slate')
                if l < 2 and j: m.box(x0 - .12, a + L, -1, x0 + .12, b, 1.9, 'stock', (.8, .8, .8))
            if l < 3: m.poly([(-W / 2, a, .06), (W / 2, a, .06), (W / 2, b, .06), (-W / 2, b, .06)], 'turf', (.72, .74, .66)); [m.box(x - .12, a, -1, x + .12, b, 1.9, 'stock', (.8, .8, .8)) for x in (-W / 2 + .12, W / 2 - .12)] if l < 2 else None
            if rear: m.box(-W / 2, b, -1, W / 2, e, 5.8, 'stock', (.85, .84, .83), top=False); yr = (b + e) / 2; m.poly([(-W / 2, b, 5.8), (W / 2, b, 5.8), (W / 2, yr, 8.0), (-W / 2, yr, 8.0)], 'slate'); m.poly([(W / 2, e, 5.8), (-W / 2, e, 5.8), (-W / 2, yr, 8.0), (W / 2, yr, 8.0)], 'slate', .95); [m.poly(t, 'stock', .8) for t in ([(W / 2, b, 5.8), (W / 2, e, 5.8), (W / 2, yr, 8)], [(-W / 2, e, 5.8), (-W / 2, b, 5.8), (-W / 2, yr, 8)])]; l < 2 and [m.cell((c + 1.2, b - .04, 3.2), (-1, 0, 0), (0, 0, 1), 1.2, 1.5, 't4') for c in (-6, -3, 0, 3, 6)][:0]; l < 2 and [m.cell((-7.4 + 3.2 * j, b - .04, 3.4), (1, 0, 0), (0, 0, 1), 1.2, 1.5, 't4') for j in range(5)]
            elif l < 3: m.box(-W / 2, b - .25, -1, W / 2, b, 2.0, 'stock', (.8, .8, .8))
            return m.finish(8)
        f.bodies = [(-7.9, 7.9, -total / 2, -total / 2 + D, s.H, 5)] + ([(-7.9, 7.9, total / 2 - 7, total / 2, 6, 2)] if rear else []); return f
CITY = London(PAGE, FRONTS, CORNERS, roof, H, 9.6, blind=PARTY_L)
MODELS = {f'Tenement_London_{i + 1}': CITY.tenement(n) for i, n in enumerate(FRONTS)} | {f'Lot_London_{i + 1}': CITY.lot(n, 40, seed=i) for i, n in enumerate(FRONTS)} | {f'Lotshort_London_{i + 1}': CITY.lot(n, 26, rear=False, seed=i) for i, n in enumerate(('front1', 'front2', 'front3', 'front6', 'front7'))} | {'Corner_London_1': CITY.corner('long1', 'long1', 'cut1', top=None), 'Corner_London_2': CITY.corner('long2', 'long2', 'cut2', top=None)}
PAGE_NAME = 'london'
def build(only=None): return {n: model_(n, f, 'big', 'london') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__':
    if 'colours' in sys.argv: colours(PAGE, (('slate', (1, 1, 1)), ('lead', (1, 1, 1))), FRONTS | CORNERS, CITY); sys.exit()
    if 'page' in sys.argv: PAGE.make(); sys.exit()
    start(); export('homes_london', build().values(), 'big', 'london')
