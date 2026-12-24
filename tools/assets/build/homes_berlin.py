# Berlin's tenements: five storeys of stucco gone grey, shops and a gateway below, loggias and bays, a strip of tiled roof to the street and tarred felt that falls to the yards; behind each front yard after yard,
# with wings and a house across as high as the one on the street.
# Sources: building orders of 1853, 1887 and 1897 as the German Wikipedia (Mietskaserne, Berliner Dach) gives them: 22 m to the eaves in wide streets, five storeys, yards at least 60 m2; the "Berlin roof": steep to the
# street, nearly flat behind. Guessed: all measures not named here; the eaves of all stand at 19.2 m.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from homes import *
import stone
from stone import Page, Cell, flatcell, courses, ones, lerp as mix_
H = 19.2
PUTZ, PUTZP, FRAME = (.545, .515, .45), (.635, .60, .53), (.66, .645, .58)
def tone(f, k): return lambda *a: (lambda q: (np.clip(q[0] * np.array(k), 0, 1), q[1], q[2]))(f(*a))
def putz(h, w): c = lerp(PUTZ, PUTZP, noise(h, w, 601, 70, (.5, 1), 1.4)); off = step(.80, .86, noise(h, w, 603, 50, (1, 1), 1.2)); c = lerp(c, stone.shade(stone.full(h, w, (.45, .36, .29)), .85 + .3 * noise(h, w, 604, 6)), off * .45); return stone.relief(-.01 * off, c, stone.PPM, True, 601, 1.1), ones(h, w, .94), ones(h, w)
def putzr(h, w): return courses(h, w, 611, .45, 30.0, .05, .05, (PUTZ, PUTZP), 1.1)
def felt(h, w):
    y, x = stone.grid(h, w); b = w / 51; g = np.minimum(x / b % 1, 1 - x / b % 1) * b; c = lerp((.20, .198, .195), (.33, .325, .31), np.clip(.5 + (noise(h, w, 621, 30) - .5) * 1.1, 0, 1)); return stone.shade(c, 1 - .35 * np.exp(-((g - 1) / 1.2) ** 2)), ones(h, w, .93), ones(h, w)
def beaver(h, w): c, r, o = stone.tiles(h, w); return np.clip(lerp(c * np.array((.80, .78, .78)), c * .55, step(.5, .8, noise(h, w, 631, 60, (.5, 1), 1.2)) * .6), 0, 1), r, o
def clinker(h, w): return courses(h, w, 641, .077, .25, .010, .006, ((.31, .19, .16), (.44, .275, .22)))
def bwin(w, h, head='ledge', seed=1, wall=PUTZ):                          # the Berlin window: two wings below a light, in a moulded frame of stucco, something over it
    c = Cell(w, h, seed=seed, col=wall); up = {'plain': .16, 'ledge': .40, 'gable': .66, 'arch': .16}[head]; a, b, t = .20, w - .20, h - up; pale = tuple(v * 1.06 for v in wall); c.put(c.box(.03, .10, w - .03, t + .14), .06, pale); c.glass(c.box(a, .16, b, t), (b - a) / 2, (t - .16) * .70, a, .16, .07, FRAME, curtain=.7); c.put(c.box(a, .16 + (t - .16) * .70 - .04, b, .16 + (t - .16) * .70 + .05), -.14, FRAME); c.put(c.box(0, .02, w, .13), .15, pale)
    if head in ('ledge', 'gable'): c.put(c.box(0, t + .20, w, t + .32), .20, pale); [c.put(c.box(x, t - .10, x + .12, t + .20), .14, pale) for x in (.03, w - .15)]
    if head == 'gable': e = t + .32 + (h - t - .34) * (1 - np.abs(c.X - w / 2) * 2 / w); c.put((c.Y > t + .32) & (c.Y < e), .08, pale); c.put((c.Y > e - .09) & (c.Y < e) & (c.Y > t + .32), .2, pale)
    if head == 'plain': c.put(c.box(w / 2 - .1, t - .02, w / 2 + .1, h), .12, pale)
    return c.done(1.1)
def bshop(kind, seed, w=3.6, h=3.6):
    c = Cell(w, h, 52, seed=seed, col=PUTZ); col = np.array([(.16, .15, .14), (.12, .20, .16), (.27, .12, .09), (.20, .17, .12)][kind]); c.put(c.box(.14, 0, w - .14, h - .12), -.05, col, .6); c.put(c.box(.14, 2.76, w - .14, h - .22), .10, [(.62, .60, .53), (.14, .23, .18), (.58, .50, .34), (.14, .13, .12)][kind]); d = 1.32; c.glass(c.box(.34, .55, 2.2, 2.62), .93, 2.2, .34, .55, .05, col * 1.5, -.1); q = c.box(.34, .55, 2.2, 1.45) & (c.r < .2); g = noise(*c.z.shape, seed + 3, 9); c.c = np.where(q[..., None], lerp((.26, .19, .12), (.60, .52, .38), g), c.c); c.glass(c.box(2.38, .05, 3.28, 2.62), .9, 1.9, 2.38, .7, .08, col * 1.4, -.3); c.put(c.box(2.4, .05, 3.26, .66), -.26, col * 1.1)
    X = (c.X - .3) / .215; L = np.random.default_rng(seed).random(24); i = np.clip(X.astype(int), 0, 23); on = (c.Y > 2.90) & (c.Y < 3.20) & (X > 1) & (X < 13) & (X % 1 < .72) & (L[i] > .10) & ((np.abs(X % 1 - .14) < .13) | (np.abs(X % 1 - .58) < .13) & (L[(i + 5) % 24] > .3) | (np.abs(c.Y - 3.05 - .11 * np.sign(L[(i + 9) % 24] - .5)) < .04)); c.put(on, .13, (.10, .09, .08) if kind in (0, 2) else (.72, .68, .56)); return c.done(.9)
def gateway(w=3.0, h=4.0):
    c = Cell(w, h, 52, seed=66, col=PUTZ); q = c.round(w / 2, 0, w / 2 - .3, h - w / 2 - .1 + .15); c.put(c.round(w / 2, 0, w / 2 - .12, h - w / 2 + .05), .08); c.put(q, -.4, (.215, .155, .11), .7); [c.put(c.box(x, y0, x + .85, y1), -.36, (.25, .18, .125)) for x in (.52, 1.62) for y0, y1 in ((.25, 1.1), (1.3, 2.5))]; c.put(q & (np.abs(c.X - w / 2) < .04), -.33); return c.done()
def loggia(w=2.6, h=2.9):                                                # a balcony drawn into the wall, behind a parapet of stucco and iron
    c = Cell(w, h, 56, seed=67, col=PUTZ); c.put(c.box(.12, .1, w - .12, h - .16), -.9, tuple(v * .55 for v in PUTZ)); c.glass(c.box(.5, .1, 1.35, 2.3), .42, 1.5, .5, .1, .07, FRAME, -.95); c.glass(c.box(1.55, .9, 2.2, 2.3), .33, 1.0, 1.55, .9, .07, FRAME, -.95); r = c.box(0, 0, w, 1.02); c.put(r, .10, PUTZP); c.put(c.box(.25, .2, w - .25, .85), .04, PUTZ); c.put(c.box(0, .98, w, 1.08), .20, PUTZP); g = (c.Y > 1.06) & (c.Y < 1.06 + .22 * noise(*c.z.shape, 5, 9)) & (c.X > .1) & (c.X < w - .1); c.put(g, .15, lerp((.16, .23, .10), (.45, .20, .15), noise(*c.z.shape, 6, 5))); return c.done()
def stucco_(w, n, tint, seed, heads=('gable', 'ledge', 'ledge', 'plain'), logg=None, gate=None, base=True):
    f = Front(w, H, 'putz', tint, 4.0 if base else 3.9, 'putzr' if base else 'putz', .22); r = np.random.default_rng(seed); p = (w - .5) / n; g = n // 2 if gate is None else gate
    for i in range(n): f.put('gateway', -w / 2 + .25 + p * (i + .5), 0, min(2.8, p * .95), 3.9) if i == g else f.put(f'bshop{(seed + i) % 4 + 1}', -w / 2 + .25 + p * (i + .5), 0, p * .98, 3.75)
    for z, k, h in zip((4.75, 8.35, 11.95, 15.55), heads, (3.05, 2.8, 2.7, 2.4)):
        for i in range(n):
            u = -w / 2 + .25 + p * (i + .5)
            if logg and i in logg and z < 15: f.put('loggia', u, z - .35, min(2.7, p), 2.95)
            else: f.put('b' + k, u, z, 1.5, h)
    f.band('putz', 4.05, .32, .16); f.band('putz', 8.0, .20, .09); f.band('putz', 15.1, .24, .12); f.top = (1.0, .8); return f
def plain(w, n, tint, seed):                                              # a poor street: no ornament left, half the ground floor dwellings
    f = Front(w, H, 'putz', tint, 0, 'putz', .22); p = (w - .5) / n; [f.put('gateway' if i == 1 else 'bshop' + str((seed + i) % 4 + 1) if (i + seed) % 2 else 'bplain', -w / 2 + .25 + p * (i + .5), 0 if i == 1 or (i + seed) % 2 else 1.0, min(2.7, p * .95) if i == 1 else p * .98 if (i + seed) % 2 else 1.4, 3.7 if i == 1 or (i + seed) % 2 else 2.2) for i in range(n)]; [f.row(z, 'bplain', n, 1.4, 2.35) for z in (4.7, 8.2, 11.7, 15.2)]; f.band('putz', 3.95, .2, .08); f.top = (.7, .5); return f
def new_(w, n, tint, seed, strip='putz'):                                 # of the twenties: long bands of windows, no roof to be seen from below
    f = Front(w, H, strip, tint, 0, strip, .14); p = (w - .5) / n; [f.put('gateway' if i == 0 else f'bshop{i % 4 + 1}', -w / 2 + .25 + p * (i + .5), 0, p * .96, 3.4) for i in range(n)]
    for z in (4.2, 7.2, 10.2, 13.2, 16.2): f.row(z, 'wide', n, p * .72, 1.75); f.band('putz', z - .22, .12, .06); f.band('putz', z + 1.85, .10, .05)
    f.top = (.5, .35); return f
FRONTS = {'front1': stucco_(W, 5, (1, .98, .94), 1, logg=(0, 4)), 'front2': stucco_(W, 5, (.80, .78, .75), 2, ('ledge', 'gable', 'ledge', 'plain'), gate=0), 'front3': stucco_(W, 4, (.94, .88, .76), 3, ('ledge', 'ledge', 'plain', 'plain'), logg=(1,), gate=3), 'front4': plain(W, 5, (.72, .70, .67), 4), 'front5': plain(W, 5, (.88, .85, .80), 5), 'front6': new_(W, 4, (1.08, 1.06, 1.0), 6), 'front7': stucco_(W, 5, (.86, .87, .80), 7, ('gable', 'ledge', 'plain', 'plain'), logg=(0,), gate=2), 'front8': new_(W, 4, (.95, .95, .95), 8, 'clinker')}
CUTW = 3.6 * 2 ** .5
CORNERS = {'long1': stucco_(W - 3.6, 4, (.95, .92, .86), 11, gate=3), 'cut1': stucco_(CUTW, 1, (.95, .92, .86), 12, logg=(0,), gate=9), 'long2': stucco_(W - 3.6, 4, (.78, .76, .73), 13, ('ledge', 'ledge', 'plain', 'plain'), gate=3), 'cut2': stucco_(CUTW, 1, (.78, .76, .73), 14, ('ledge', 'ledge', 'plain', 'plain'), gate=9)}
LAZY = lambda: PAGE
def lid_():
    f = Front(W, 4.6, 'beaver', (1, 1, 1), 0, dye=0); f.top = (.01, .01); f.row(.7, 'dormerb', 3, 1.6, 2.2); return f.picture(LAZY, 14)
def dormerb(w=1.7, h=2.3): c = Cell(w, h, seed=71, col=(.40, .37, .33)); c.glass(c.box(.3, .3, w - .3, h - .5), (w - .6) / 2, h - .8, .3, .3, .07, FRAME); c.put(c.box(0, h - .32, w, h - .1), .25, (.30, .30, .30)); return c.done()
def wide(w=2.4, h=1.75): c = Cell(w, h, seed=72, col=PUTZP); c.glass(c.box(.05, .1, w - .05, h - .05), (w - .1) / 3, (h - .15) * .7, .05, .1, .06, (.60, .60, .56), curtain=.6); c.put(c.box(0, 0, w, .09), .1); return c.done()
def back_(w, h, ppm, seed): return lambda: yard_picture(w, h, 3.45, ppm, seed, (.50, .465, .40))
CELLS = fires((.44, .42, .37), (.36, .23, .19), (.45, .36, .14), storey=3.5) + [(f'b{k}', 1.6, 3.0, lambda k=k, i=i: bwin(1.6, 3.0, k, 21 + i)) for i, k in enumerate(('plain', 'ledge', 'gable'))] + [(f'bshop{i + 1}', 3.6, 3.6, lambda i=i: bshop(i, 41 + i)) for i in range(4)] + [('gateway', 3.0, 4.0, gateway), ('loggia', 2.6, 2.9, loggia), ('dormerb', 1.7, 2.3, dormerb), ('wide', 2.4, 1.75, wide), ('white', 1.0, 1.0, flatcell((1, 1, 1))), ('dark', .5, .5, flatcell((.05, .05, .05))), ('yard', 7.9, 17.6, back_(7.9, 17.6, 20, 3)), ('yard2', 15.8, H, back_(15.8, H, 15, 5)), ('lid1', 15.8, 4.6, lid_)] + [(n, f.w, f.h, lambda f=f: f.picture(LAZY)) for n, f in (FRONTS | CORNERS).items()]
ST = {q[0]: q for q in stone.STRIPS}
PAGE = Page('berlin', [('putz', 1.8, 72, putz), ('putzr', 1.8, 72, putzr), ('clinker', 1.2, 48, clinker), ('beaver', 1.28, 52, beaver), ('felt', 1.2, 48, felt), ST['zinc'], ST['smooth'], ST['setts'], ST['railing'], ST['panes'], ('cornice', *ST['cornice'][1:3], tone(ST['cornice'][3], (.85, .85, .85)))], CELLS, {**FIRE, 'yard': 20, 'yard2': 15, 'lid1': 14, 'gateway': 52, 'loggia': 56, **{f'bshop{i}': 52 for i in range(1, 5)}, **{n: 16 for n in FRONTS | CORNERS}})
WALL = ('fire1', 1.0)
def roof(m, x0, y0, x1, y1, z, name, plan=None, top=None):
    """To the street a slope of tiles, then felt that falls to the yard; brick stacks on the fire walls."""
    flat = name in ('front6', 'front8'); up, back = (3.3, 3.4); z += .2 if m.l < 2 else 0
    if plan is None:
        ya = y0 + back; Q = [(y0 + .1, -1), (y1 - .1, -1), (y1 - .1, z + .4), (ya, z + (up if not flat else .8) + .5), (y0 + .1, z + (.3 if not flat else .8))]
        if flat: m.poly([(x0, y0, z), (x1, y0, z), (x1, y0, z + .6), (x0, y0, z + .6)], 'putz', .9) if m.l < 2 else None; m.poly([(x0, y0 + .2, z + .4), (x1, y0 + .2, z + .4), (x1, y1, z), (x0, y1, z)], 'felt', 1.0, .1)
        else:
            if m.l > 1: s = unit((0, back, up)); m.cell((x0, y0, z), (1, 0, 0), s, x1 - x0, math.hypot(up, back), 'lid1')
            else:
                m.poly([(x0, y0, z), (x1, y0, z), (x1, ya, z + up), (x0, ya, z + up)], 'beaver', 1.0, .1)
                for c in (-5.2, 0, 5.2):
                    h = 1.9; yb = y0 + back * (.55 + h) / up; m.cell((c - .8, y0 + .6, z + .5), (1, 0, 0), (0, 0, 1), 1.6, 2.1, 'dormerb'); m.poly([(c - .85, y0 + .5, z + 2.55), (c + .85, y0 + .5, z + 2.55), (c + .85, y0 + back * .85, z + 2.85), (c - .85, y0 + back * .85, z + 2.85)], 'felt', 1.0)
                    if m.l == 0: [m.poly([(c + s * .78, y0 + .62, z + .6), (c + s * .78, y0 + back * .8, z + 2.6), (c + s * .78, y0 + .62, z + 2.55)][::s], 'putz', .6) for s in (-1, 1)]
            m.poly([(x0, ya, z + up), (x1, ya, z + up), (x1, y1, z + .1), (x0, y1, z + .1)], 'felt', 1.0, .1)
        for s, x in ((1, x1), (-1, x0)):
            P = [(x, *q) for q in Q]; m.poly(P if s > 0 else P[::-1], ad(name, s), 1.0)
            if m.l == 0: I = [(p[0] - s * .3, p[1], p[2]) for p in P[2:]]; m.poly(I[::-1] if s > 0 else I, *WALL); [m.poly([a, b, d, c] if s < 0 else [b, a, c, d], 'zinc', .7) for a, b, c, d in zip(P[2:], P[3:], I, I[1:])]
        if m.l < 2: [m.box(x - .3, y - .9, z + .5, x + .3, y + .9, z + h, 'clinker', .9) for x in (x0 + .35, x1 - .35, x0 + 5.6) for y, h in ((ya + 1.6, up + 1.4), (ya + 6.0, up + .6))]
        elif m.l == 2: [m.box(x - .3, ya + .6, z, x + .3, ya + 6.6, z + up + .8, 'clinker', .85) for x in (x0 + .35, x1 - .35)]
        return
    h = W / 2; inner = [(-h + back, h), (-h + back, -h + 3.6 + back * .4), (-h + 3.6 + back * .4, -h + back), (h, -h + back), (h, h)]; [m.poly([(*plan[i], z), (*plan[i + 1], z), (*inner[i + 1], z + up), (*inner[i], z + up)], 'beaver', 1.0, .1) for i in range(3)]; m.poly([(*p, z + up) for p in inner], 'felt', 1.0, .1, n=(0, 0, 1)); m.poly([(h, -h + .1, -1), (h, h, -1), (h, h, z + up + .4), (h, -h + back, z + up + .4), (h, -h + .1, z + .3)], *WALL); m.poly([(h, h, -1), (-h + .1, h, -1), (-h + .1, h, z + .3), (-h + back, h, z + up + .4), (h, h, z + up + .4)], *WALL); m.l < 2 and [m.box(x - .3, y - .9, z + up - .4, x + .3, y + .9, z + up + 1.6, 'clinker', .9) for x, y in ((h - .35, -1), (h - .35, 4), (1, h - .95))]
    x = -h + 2.7; r = 2.5
    if top: turned(m, x, x, [(r, z - .2), (r, z + 3.0), (r * 1.14, z + 3.3), (r * .95, z + 4.8), (r * .55, z + 6.2), (.6, z + 6.9), (.5, z + 8.0), (.04, z + 10.5)], 12, 'zinc', .85); m.l < 2 and [m.cell((x + math.cos(a) * r * 1.02 + math.sin(a) * .6, x + math.sin(a) * r * 1.02 - math.cos(a) * .6, z + .5), (-math.sin(a), math.cos(a), 0), (0, 0, 1), 1.2, 2.0, 'dormerb') for a in [math.pi * 1.25 + d for d in (-.8, 0, .8)]]
class Berlin(City):
    def lot(s, *a, **k): f = City.lot(s, *a, **k); return f
CITY = Berlin(PAGE, FRONTS, CORNERS, roof, H, 17.6, blind=WALL)
import homes; _rooms = homes.rooms
def rooms(m, *a, **k): k.setdefault('roof', 'felt'); k.setdefault('wall', ('putz', .85)); return _rooms(m, *a, **k)
homes.rooms = rooms
MODELS = {f'Tenement_Berlin_{i + 1}': CITY.tenement(n) for i, n in enumerate(FRONTS)} | {f'Lot_Berlin_{i + 1}': CITY.lot(n, 40, 1 if i % 2 else -1, both=i in (1, 3, 4), wide=4.7 if i in (1, 3, 4) else 5.4, seed=i) for i, n in enumerate(FRONTS)} | {f'Lotshort_Berlin_{i + 1}': CITY.lot(n, 26, 1 if i % 2 else -1, False, both=i == 1, wide=4.8, seed=i) for i, n in enumerate(('front1', 'front4', 'front7', 'front2'))} | {'Corner_Berlin_1': CITY.corner('long1', 'long1', 'cut1'), 'Corner_Berlin_2': CITY.corner('long2', 'long2', 'cut2', top=None)}
PAGE_NAME = 'berlin'
def build(only=None): return {n: model_(n, f, 'big', 'berlin') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__':
    if 'colours' in sys.argv: colours(PAGE, (('beaver', (1, 1, 1)), ('felt', (1, 1, 1))), FRONTS | CORNERS, CITY); sys.exit()
    if 'page' in sys.argv: PAGE.make(); sys.exit()
    start(); export('homes_berlin', build().values(), 'big', 'berlin')
