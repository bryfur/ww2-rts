# Houses of plaster for any city: Moscow, Rome, Vienna and the others are lists of numbers in files of their own (homes_<city>.py), the painting and the building are here. See homes.py for the kinds and their footprints.
# family(...) gives page, models and colours of one city. Its walls are a pale plaster that every front tints; windows sit in a frame of the trim's colour, with shutters, hoods or balconies as the city has them.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from homes import *
import homes, stone
from stone import Page, Cell, flatcell, courses, ones
BASE = (.80, .785, .75)
def putz(h, w):
    c = lerp(tuple(v * .93 for v in BASE), tuple(min(1, v * 1.05) for v in BASE), noise(h, w, 801, 70, (.5, 1), 1.3)); old = step(.67, .87, noise(h, w, 803, 44, (.6, 1), 1.3)); c = lerp(c, c * np.array((.86, .83, .80)), old); off = step(.86, .90, noise(h, w, 805, 40, (1, 1), 1.2)); c = lerp(c, stone.shade(stone.full(h, w, (.56, .45, .38)), .85 + .3 * noise(h, w, 806, 6)), off * .5)
    return stone.relief(-.01 * off, c, stone.PPM, True, 801, .9), ones(h, w, .94), ones(h, w)
def putzr(h, w): return courses(h, w, 811, .45, 1.1, .03, .03, (tuple(v * .90 for v in BASE), BASE), 1.0)
def ashlar(h, w): return courses(h, w, 851, .34, .62, .012, .014, ((.70, .645, .53), (.82, .77, .66)), 1.0)
def mudbrick(h, w): return courses(h, w, 861, .085, .24, .010, .006, ((.62, .52, .37), (.76, .66, .49)), 1.0)
def lime_(h, w): c = lerp((.84, .83, .79), (.93, .92, .89), noise(h, w, 871, 60, (.6, 1), 1.3)); s_ = step(.62, .86, noise(h, w, 873, 30, (.25, 1), 1.3)); return stone.shade(lerp(c, (.70, .66, .58), s_ * .6), 1.0), ones(h, w, .95), ones(h, w)
WALLS = {'plaster': (putz, putzr), 'ashlar': (ashlar, ashlar), 'brick': (mudbrick, mudbrick), 'lime': (lime_, lime_)}
def sheet(h, w):                                                        # iron in standing seams, painted again and again
    y, x = stone.grid(h, w); b = w / 72; g = np.minimum(x / b % 1, 1 - x / b % 1) * b; c = lerp((.52, .52, .51), (.68, .68, .67), np.clip(.5 + (noise(h, w, 821, 26, (1, .4)) - .5) * 1.3, 0, 1)); rust = step(.66, .86, noise(h, w, 823, 30, (.4, 1), 1.3)); c = lerp(c, (.52, .42, .35), rust * .42); return stone.shade(c, 1 - .38 * np.exp(-((g - 1) / 1.1) ** 2)), ones(h, w, .72), ones(h, w)
def tile(col, dark):                                                    # hollow or flat tiles in their rows, lighter and darker, with moss
    def f(h, w):
        c, r, o = stone.tiles(h, w); k = c.mean(); q = c.mean(2, keepdims=True) / k; b = lerp(np.array(col) * .84, np.array(col) * 1.14, noise(h, w, 831, 9, (1, 1), 1.2)); return np.clip(lerp(b * q ** 1.2, np.array(dark) * q, step(.55, .85, noise(h, w, 833, 50, (.6, 1), 1.2)) * .7), 0, 1), r, o
    return f
def terrace(h, w): y, x = stone.grid(h, w); c = lerp((.52, .47, .41), (.64, .58, .50), noise(h, w, 841, 24, (.7, 1), 1.2)); g = np.minimum(np.abs((x / 12) % 1 - .5), np.abs((y / 12) % 1 - .5)); return stone.shade(c, 1 - .16 * (g > .46)), ones(h, w, .92), ones(h, w)
def window(kind, trim, shut=None, w=1.6, h=3.0, seed=1, frame=(.72, .70, .64), wide=False):
    """kind: plain, ledge, gable, arch, hood; shut: the colour of shutters folded back, or closed for kind 'shut'."""
    c = Cell(w, h, seed=seed, col=tuple(trim)); s = .54 if shut and kind != 'shut' else 0; up = {'plain': .20, 'shut': .20, 'ledge': .42, 'gable': .68, 'arch': .20, 'hood': .36}[kind]; a, b, t = s + (.12 if shut else .20), w - s - (.12 if shut else .20), h - up; pale = tuple(min(1, v * 1.05) for v in trim)
    m = c.round(w / 2, .16, (b - a) / 2, t - .16 - (b - a) / 2) if kind == 'arch' else c.box(a, .16, b, t); c.put(c.box(a - .1, .10, b + .1, t + .12), .05, pale)
    if kind != 'shut': c.glass(m, (b - a) / 2, (t - .16) * .70, a, .16, .07, frame, curtain=.6); c.put(c.box(a, .16 + (t - .16) * .70 - .04, b, .16 + (t - .16) * .70 + .04), -.12, frame)
    if shut:
        S = np.array(shut); lou = lambda q, d: c.put(q, d, S * 1.05) or None
        for x0, x1 in (((a, (a + b) / 2 - .01), ((a + b) / 2 + .01, b)) if kind == 'shut' else ((.02, s + .02), (w - s - .02, w - .02))):
            q = c.box(x0, .16, x1, t); c.put(q, .06 if kind != 'shut' else -.05, S); k = c.box(x0 + .06, .26, x1 - .06, t - .1) & (np.abs(c.Y - (.16 + (t - .16) * .45)) > .06); c.put(k & (c.Y / .075 % 1 < .5), .02 if kind != 'shut' else -.08, S * .55)
    c.put(c.box(0 if not shut else a - .1, .02, w if not shut else b + .1, .13), .14, pale)
    if kind in ('ledge', 'gable', 'hood'): c.put(c.box(max(0, a - .22), t + .18, min(w, b + .22), t + .30), .20, pale)
    if kind == 'gable': e = t + .30 + (h - t - .32) * (1 - np.abs(c.X - w / 2) * 2 / (b - a + .4)); c.put((c.Y > t + .30) & (c.Y < e), .08, pale); c.put((c.Y > e - .09) & (c.Y < e) & (c.Y > t + .30), .2, pale)
    if kind == 'hood': c.put(c.round(w / 2, t + .02, .13, .10), .15, pale)
    return c.done(1.1)
def shop(kind, seed, trim, w=3.6, h=3.6):
    c = Cell(w, h, 52, seed=seed, col=tuple(v * .92 for v in trim)); col = np.array([(.20, .17, .13), (.13, .21, .17), (.29, .15, .10), (.24, .22, .18)][kind]); pale = tuple(min(1, v * 1.05) for v in trim)
    if kind == 3:                                                       # a workshop behind folding doors
        c.put(c.round(w / 2, 0, 1.25, 1.75), -.25, col * 1.25, .8); [c.put(c.round(w / 2, 0, 1.25, 1.75) & (np.abs(c.X - x) < .03), -.32, col * .5) for x in (w / 2 - .62, w / 2, w / 2 + .62)]; c.put(c.round(w / 2, 0, 1.42, 1.78) & ~c.round(w / 2, 0, 1.25, 1.75), .06, pale); return c.done()
    c.put(c.box(.22, 0, w - .22, h - .30), -.05, col, .6); c.glass(c.box(.40, .55, 2.2, 2.55), .9, 2.1, .40, .55, .05, col * 1.5, -.1); q = c.box(.40, .55, 2.2, 1.3) & (c.r < .2); c.c = np.where(q[..., None], lerp((.26, .19, .12), (.60, .52, .38), noise(*c.z.shape, seed + 3, 9)), c.c); c.glass(c.box(2.38, .05, 3.2, 2.55), .8, 1.9, 2.38, .7, .08, col * 1.4, -.3)
    if kind == 2: g = c.box(.26, 2.3, w - .26, 3.05); c.put(g, .5, (.66, .60, .48)); c.put(g & (c.X / .32 % 1 < .5), .5, (.42, .24, .19))                                                                                      # an awning
    else: c.put(c.box(.22, 2.72, w - .22, 3.22), .10, [(.16, .15, .13), (.60, .57, .49)][kind]); X = (c.X - .5) / .2; L = np.random.default_rng(seed).random(24); i = np.clip(X.astype(int), 0, 23); c.put((c.Y > 2.84) & (c.Y < 3.10) & (X > 1) & (X < 12) & (X % 1 < .7) & (L[i] > .1) & ((X % 1 < .22) | (X % 1 > .48) & (L[(i + 5) % 24] > .3) | (np.abs(c.Y - 2.97 - .1 * np.sign(L[(i + 9) % 24] - .5)) < .035)), .13, (.66, .60, .42) if kind == 0 else (.17, .14, .12))
    return c.done(.9)
def gateway(trim, w=3.0, h=4.0): c = Cell(w, h, 52, seed=66, col=tuple(trim)); q = c.round(w / 2, 0, w / 2 - .4, h - w / 2 - .05); c.put(c.round(w / 2, 0, w / 2 - .18, h - w / 2 + .1), .08, tuple(min(1, v * 1.05) for v in trim)); c.put(q, -.4, (.23, .17, .12), .7); [c.put(c.box(x, y0, x + .75, y1), -.36, (.27, .20, .145)) for x in (.62, 1.63) for y0, y1 in ((.25, 1.1), (1.3, 2.4))]; c.put(q & (np.abs(c.X - w / 2) < .04), -.33); return c.done()
def loft(col, w=1.7, h=2.1): c = Cell(w, h, seed=71, col=col); c.glass(c.box(.3, .3, w - .3, h - .45), (w - .6) / 2, h - .8, .3, .3, .07, (.70, .68, .62)); c.put(c.box(0, h - .30, w, h - .1), .25, tuple(v * .8 for v in col)); return c.done()
def mirador(w=2.3, h=3.0, trim=(.75, .73, .68)): c = Cell(w, h, 52, seed=73, col=trim); c.put(c.box(0, 0, w, .75), .3, tuple(v * .92 for v in trim)); [c.put(c.box(.12 + k * (w - .16) / 3, .12, (k + 1) * (w - .16) / 3, .63), .24, trim) for k in range(3)]; c.glass(c.box(.06, .82, w - .06, h - .25), (w - .12) / 4, .95, .06, .82, .06, trim, .2, curtain=.7); c.put(c.box(0, h - .2, w, h), .4, trim); return c.done()
def lattice(w=2.4, h=2.7, wood=(.42, .28, .17), bulge=True):               # mashrabiya: a bay of turned wood that lets air through and no look
    c = Cell(w, h, 60, seed=81, col=wood); W_ = np.array(wood); g = lambda x0, y0, x1, y1, p: (c.box(x0, y0, x1, y1), (np.abs((c.X - x0) / p % 1 - .5) < .24) & (np.abs((c.Y - y0) / p % 1 - .5) < .24)); n = 3 if w > 1.8 else 2; p = (w - .2) / n
    for i in range(n):
        x0, x1 = .1 + p * i + .05, .1 + p * (i + 1) - .05
        for y0, y1, q in ((.62, h * .60, .085), (h * .62, h - .28, .17)): b, hole = g(x0, y0, x1, y1, q); c.put(b, -.03, W_ * .92); c.put(b & hole, -.12, W_ * .22)
        c.put(c.box(x0, .12, x1, .52), .05, W_ * 1.12)
    c.put(c.box(0, h - .2, w, h), .16, W_ * 1.2); c.put(c.box(0, .54, w, .62), .10, W_ * 1.15); c.put(c.box(0, 0, w, .1), .12, W_ * 1.1); return c.done(1.0)
def horseshoe(trim, w=2.6, h=3.6, door=(.20, .30, .26)):                   # a studded door under an arch
    c = Cell(w, h, 52, seed=83, col=tuple(trim)); q = c.round(w / 2, 0, .85, 1.75); c.put(c.round(w / 2, 0, 1.12, 1.8), .07, tuple(min(1, v * 1.05) for v in trim)); c.put(q, -.3, door, .8); c.put(q & (np.abs(c.X - w / 2) < .03), -.36); c.put(q & (np.hypot((c.X / .28) % 1 - .5, (c.Y / .28) % 1 - .5) < .16), -.24, tuple(v * 1.6 for v in door)); return c.done()
def roofscape(seed, wall, eastern, cover=(1, 1, 1), w=15.8, d=13.0):                     # a flat roof from above, for eyes too far for the things on it: the parapet with its shade, patches, the stair's head, and what a house keeps up there
    c = Cell(w, d, 20, tuple(np.clip(np.array((.60, .545, .47)) * np.array(cover) ** (1 / 2.2), 0, .92)), seed=seed); r = np.random.default_rng(seed); W_ = np.array(wall); n = noise(*c.z.shape, seed + 5, 18, (.6, 1), 1.2); c.c = c.c * (.86 + .28 * n)[..., None]
    for _ in range(5): x, y, a, b = r.uniform(0, w - 3), r.uniform(0, d - 3), r.uniform(1.2, 4.5), r.uniform(1, 3.5); q = c.box(x, y, x + a, y + b); c.c = np.where(q[..., None], c.c * r.uniform(.84, 1.16), c.c)
    e = np.minimum(np.minimum(c.X, w - c.X), np.minimum(c.Y, d - c.Y)); c.c = c.c * (1 - .42 * np.exp(-np.maximum(e - .3, 0) / .55))[..., None]
    thing = lambda x, y, a, b, h, col: (c.put(c.box(x, y - h * .55, x + a, y), None, np.array(col) * .55), c.put(c.box(x, y, x + a, y + b), None, col))      # its front in shade under it, its top
    thing(5, d / 2, 4, 4, 1.5, W_ * 1.02); c.put(c.box(6.4, d / 2 - .8, 7.3, d / 2), None, (.16, .12, .09))
    for _ in range(4 if eastern else 2):
        x, y = r.uniform(.8, w - 2.4), r.uniform(.8, d - 2.2)
        if 3.4 < x < 9.4 and d / 2 - 2.4 < y < d / 2 + 4.4: continue
        thing(x, y, r.uniform(.6, 1.6), r.uniform(.5, 1.3), r.uniform(.4, .9), [(.50, .38, .24), (.66, .58, .40), (.44, .42, .40), (.56, .34, .24), (.70, .67, .60)][int(r.integers(5))])
    y = r.uniform(1.2, d / 2 - 2.0); x0 = r.uniform(9.6, 11); c.put((np.abs(c.Y - y) < .06) & (c.X > x0) & (c.X < x0 + 4.4), None, (.3, .27, .22))
    for k in range(5): c.put(c.box(x0 + .1 + k * .88, y - .55, x0 + .75 + k * .88, y), None, [(.86, .85, .82), (.80, .80, .80), (.42, .50, .62), (.84, .80, .70), (.62, .30, .24)][(k + seed) % 5])
    if eastern: x, y = r.uniform(1, 3), r.uniform(d / 2, d - 3); c.put(c.box(x, y, x + 1.9, y + 1.2), None, (.55, .22, .17)); c.put(c.box(x + .2, y + .2, x + 1.7, y + 1.0), None, (.30, .22, .28))                       # a carpet in the sun
    c.put(e < .28, None, np.clip(W_ * 1.10, 0, 1)); return c.done(.4)
def family(city, H, walls_, trim=(.80, .78, .73), storeys=4, ground=4.1, shut=None, heads=('gable', 'ledge', 'hood', 'plain'), styles=None, roof=('gable', 2.8, 'sheet'), cover=(1, 1, 1), balcony='some', yard=13.0, dye=.18, corner_top='dome', fire=((.60, .57, .51), (.44, .33, .27)), ad_=(.40, .15, .10), base=True, eaves=.5, chimneys=True, plainparty=False, mir=False, turret_mat=None, dorm=True, wall='plaster', wood=(.42, .28, .17), domes=0, door=None, eastern=False, corners=('noble', 'long')):
    """walls_: tints of the eight fronts; wall: plaster, ashlar, brick or lime; wood: the colour of lattice bays (style bays); domes: low domes on flat roofs; door: a horseshoe door in that colour instead of the gateway; eastern: no cornice, party walls as plain as the front, workshops instead of shop windows; corners: the style of the two corner houses. roof: (kind, rise, strip) with kind gable (its ridge along the street), hip, flat (a terrace behind a parapet) or steep (tiles, with windows in it). balcony: none, some, many."""
    me = sys.modules[__name__]; step_ = (H - 1.3 - ground) / storeys; Z = [ground + .55 + step_ * i for i in range(storeys)]; kind, rise, strip = roof; HT = min(3.1, step_ - .35); st = styles or ('noble', 'noble', 'plain', 'long', 'plain', 'new', 'noble', 'new')
    def front(w, n, tint, seed, style='noble', gate=None):
        f = Front(w, H, 'putz', tint, ground - .1 if base and style in ('noble', 'long') else 0, 'putzr' if base and style in ('noble', 'long') else 'putz', dye); r = np.random.default_rng(seed); p = (w - .5) / n; g = n // 2 if gate is None else gate; u = lambda i: -w / 2 + .25 + p * (i + .5)
        for i in range(n):
            if i == g: f.put('gateway', u(i), 0, min(2.7, p * .92), min(3.9, ground - .2))
            elif style == 'plain' and (i + seed) % 3 == 0: f.put('wplain', u(i), 1.2, 1.4, 2.2)
            elif style == 'blind' or style == 'bays' and (i + seed) % 2: f.put('wsmall', u(i), 1.9, .95, 1.35) if (i + seed) % 4 == 1 else None
            else: f.put('shop4' if eastern and (seed + i) % 5 else f'shop{(seed + i) % 4 + 1}', u(i), 0, p * .97, min(3.6, ground - .3))
        for j, z in enumerate(Z):
            if style == 'bays':                                          # one great bay or two, small windows beside them, high up
                on = {(seed + j // 2 * 2) % n, (seed + 2) % n} if n > 3 else {seed % n}
                for i in range(n):
                    if i in on: f.bay('lattice', u(i), z - .2, min(2.6, p * .96), min(step_ - .1, 2.9), .75, tuple(v ** 2.2 for v in wood))
                    elif r.random() < .8: f.put('wsmall', u(i), z + .8, .95, 1.35)
                continue
            if style == 'blind':                                         # walls that keep to themselves
                [f.put('wsmall', u(i) + r.uniform(-.3, .3), z + r.uniform(.5, 1.1), .95, 1.35) for i in range(n) if r.random() < .55]; continue
            if style == 'new': f.row(z, 'wide', n, p * .74, min(1.8, HT)); f.band('putz', z - .18, .12, .06); continue
            for i in range(n):
                k = 'wplain' if style == 'plain' else 'w' + heads[min(j, len(heads) - 1)]
                if shut and r.random() < .24: k = 'wshut'
                if mir and style in ('noble', 'long') and i in (0, n - 1) and j < storeys - 1: f.put('mirador', u(i), z - .3, min(2.2, p * .98), min(step_ - .02, 3.3)); continue
                f.put(k, u(i), z, (1.25 if k == 'wshut' else 2.0 if shut else 1.55) * min(1, p / 2.3), HT * (.82 if j == storeys - 1 and storeys > 3 else 1))
            if balcony != 'none' and style == 'long' and j in (0, storeys - 1): f.balcony(z - .05)
            elif (balcony == 'many' and style != 'plain') or (balcony == 'some' and style == 'noble' and j == 0): [f.balconies.append((u(i) - .85, u(i) + .85, z - .03, .55)) for i in range(n) if balcony == 'many' or i in (0, n - 1) or i == g]
            j and style != 'plain' and f.band('putz', z - .45, .18, .08)
        f.band('putz', ground - .12, .28, .14); f.top = None if eastern else (1.0, .75) if style in ('noble', 'long') else (.6, .5); return f
    N = (5, 5, 4, 5, 6, 4, 6, 4); G = (None, 0, 3, None, 1, 0, None, 3); F = {f'front{i + 1}': front(W, N[i], walls_[i], i + 1, st[i], G[i]) for i in range(8)}; cw = 3.6 * 2 ** .5
    C = {'long1': front(W - 3.6, 4, walls_[0], 11, corners[0], 3), 'cut1': front(cw, 1, walls_[0], 12, corners[0], 9), 'long2': front(W - 3.6, 4, walls_[3], 13, corners[1], 3), 'cut2': front(cw, 1, walls_[3], 14, corners[0], 9)}
    paint = cover if roof[0] == 'flat' else (1, 1, 1); cover = (1, 1, 1) if roof[0] == 'flat' else cover           # a flat roof's colour is in the picture: vertices cannot make anything lighter
    P_ = []; lazy = lambda: P_[0]; pic = lambda f: (lambda: f.picture(lazy)); wall_mean = tuple(BASE[i] * np.mean([t[i] for t in walls_]) ** (1 / 2.2) * .9 for i in range(3))
    cells = fires(*fire, ad_, storey=step_) + [('w' + k, 1.3 if k == 'shut' else 2.1 if shut else 1.6, 3.0, lambda k=k, i=i: window(k, trim, shut, 1.3 if k == 'shut' else 2.1 if shut else 1.6, seed=21 + i)) for i, k in enumerate(dict.fromkeys(('plain',) + tuple(heads) + (('shut',) if shut else ())))] + [(f'shop{i + 1}', 3.6, 3.6, lambda i=i: shop(i, 41 + i, trim)) for i in range(4)] + [('gateway', 2.6 if door else 3.0, 3.6 if door else 4.0, lambda: horseshoe(trim, door=door) if door else gateway(trim)), ('wsmall', 1.0, 1.4, lambda: window('arch', trim, None, 1.0, 1.4, seed=35)), ('lattice', 2.4, 2.7, lambda: lattice(wood=wood)), ('loft', 1.7, 2.1, lambda: loft(tuple(v * .8 for v in trim))), ('wide', 2.4, 1.8, lambda: window('plain', trim, None, 2.4, 1.8, seed=33))] + ([('mirador', 2.3, 3.0, mirador)] if mir else []) + ([(f'roof{q}', 15.8, 13.0, lambda q=q: roofscape(90 + q, wall_mean, eastern, paint)) for q in range(3)] if roof[0] == 'flat' else []) + [('white', 1.0, 1.0, flatcell((1, 1, 1))), ('dark', .5, .5, flatcell((.05, .05, .05))), ('yard', 7.9, yard, lambda: yard_picture(7.9, yard, step_, 20, 3, wall_mean)), ('yard2', W, H, lambda: yard_picture(W, H, step_, 15, 5, wall_mean))] + [(n, f.w, f.h, pic(f)) for n, f in (F | C).items()]
    ST = {q[0]: q for q in stone.STRIPS}; own = {'sheet': ('sheet', 1.2, 48, sheet), 'hollow': ('hollow', 1.28, 52, tile((.60, .40, .28), (.34, .27, .21))), 'beaver': ('beaver', 1.28, 52, tile((.43, .275, .215), (.23, .19, .17))), 'slates': ('slates', *ST['slate'][1:]), 'terrace': ('terrace', 1.2, 48, lambda h, w: (lambda q: (np.clip(q[0] * np.array(paint) ** (1 / 2.2), 0, .95), q[1], q[2]))(terrace(h, w)))}
    strips = [('putz', 1.8, 72, WALLS[wall][0]), ('putzr', 1.8, 72, WALLS[wall][1]), own[strip]] + [own['terrace' if strip == 'hollow' else 'sheet']] * (strip not in ('sheet', 'terrace')) + [ST['zinc'], ST['smooth'], ST['setts'], ST['railing'], ST['brick'], ('cornice', *ST['cornice'][1:3], lambda h, w, f=ST['cornice'][3]: (lambda q: (np.clip(q[0] * np.array(trim) / np.array((.76, .73, .66)), 0, 1), q[1], q[2]))(f(h, w)))]
    page = Page(city.lower(), strips, cells, {**FIRE, **({f'roof{q}': 20 for q in range(3)} if roof[0] == 'flat' else {}), 'yard': 20, 'yard2': 15, 'gateway': 52, **({'mirador': 44} if mir else {}), **{f'shop{i}': 52 for i in range(1, 5)}, **{n: 16 for n in F | C}}); P_.append(page); BL = ('putz', tuple(float(np.mean([t[i] for t in walls_])) * .9 for i in range(3))) if eastern or plainparty else ('fire1', 1.0)
    def top(m, x0, y0, x1, y1, z, name, plan=None, top=None):
        l = m.l; i = int(name[-1]) if name.startswith('front') else 0; k = kind if not (kind in ('gable', 'steep') and name in ('front6', 'front8') and st[i - 1] == 'new' and kind == 'gable' and strip == 'sheet') else 'gable'; cv = tuple(c * (1, .86, 1.10, .94, .80, 1.05, .9, 1.0)[i % 8] * (.9 if kind == 'flat' else 1) for c in cover); r = rise * (1 if i % 3 else .85)
        chim = lambda pts, h: chimneys and ([m.box(x - .3, y - .7, z, x + .3, y + .7, h, 'brick', (.75, .72, .70)) for x, y in pts] if l < 2 else None)
        if plan is None:
            ym = (y0 + y1) / 2; e = eaves if l < 2 else 0
            if k == 'flat':
                p = .9; m.cell((x0, y0, z), (1, 0, 0), (0, 1, 0), x1 - x0, y1 - y0, f'roof{(i * 5 + i // 3) % 3}', cv, .1)
                if l < 2: [m.box(*b, z + p, 'putz', walls_[i - 1] if i else .9) for b in ((x0, y0, z, x1, y0 + .25), (x0, y1 - .25, z, x1, y1))]; m.box(x0 + 5, ym, z, x0 + 9, ym + 4, z + 2.5, 'putz', walls_[i - 1] if i else .85, top=strip); [turned(m, x0 + 2.6 + 5.2 * q, y0 + 3.4, bowl(1.9, z, 1.15, 3, .1), 10 if l == 0 else 6, 'putz', dim_(walls_[i - 1] if i else (1, 1, 1), 1.05)) for q in range(domes) if (q + i) % 3]
                Q = [(y0 + .1, -1), (y1 - .1, -1), (y1 - .1, z + p), (y0 + .1, z + p)]; chim([(x1 - .35, ym - 2), (x1 - .35, ym + 3)], z + 2.0)
            else:
                if k == 'steep': ym = y0 + (y1 - y0) * .5
                m.poly([(x0, y0 - e, z - e * .3), (x1, y0 - e, z - e * .3), (x1, ym, z + r), (x0, ym, z + r)], strip, cv, .1); m.poly([(x1, y1 + e * .5, z - .1), (x0, y1 + e * .5, z - .1), (x0, ym, z + r), (x1, ym, z + r)], strip, dim_(cv, .94), .1); Q = [(y0 + .1, -1), (y1 - .1, -1), (y1 - .1, z), (ym, z + r + .28), (y0 + .1, z + .1)]; chim([(x0 + .35, ym + 1.6), (x1 - .35, ym - 1.4), (x0 + 6, ym + .8)], z + r + 1.1)
                if (k == 'steep' or dorm and i % 2) and l < 2:
                    for c in ((-5.2, 0, 5.2) if k == 'steep' else (-3.6, 3.6)): y = y0 + (ym - y0) * .22; zz = z + r * .22; h = min(1.9, r * .5); m.cell((c - .75, y, zz), (1, 0, 0), (0, 0, 1), 1.5, h, 'loft'); d = h / r * (ym - y0); m.poly([(c - .85, y - .1, zz + h), (c + .85, y - .1, zz + h), (c + .85, y + d + .1, zz + h + .05), (c - .85, y + d + .1, zz + h + .05)], strip, dim_(cv, .95)); l == 0 and [m.poly([(c + s * .75, y, zz), (c + s * .75, y + d, zz + h), (c + s * .75, y, zz + h)][::s], 'putz', .6) for s in (-1, 1)]
            [m.poly([(x, *q) for q in Q][::s], *(BL if eastern or plainparty else (ad(name, s), 1.0)), shift=i * 6.7 + s * 2.9 if eastern or plainparty else 0.0) for s, x in ((1, x1), (-1, x0))]; return
        h = W / 2; e = eaves if l < 2 else 0; R = outset(plan, e) if e else plan; ins = 5.6; inner = [(-h + ins, h), (-h + ins, -h + 3.6 + ins * .4), (-h + 3.6 + ins * .4, -h + ins), (h, -h + ins), (h, h)]
        if k == 'flat': lid(m, plan, z, strip, cv); l < 2 and [walls(m, [plan[a], plan[a + 1]], z, z + .9, 'putz', walls_[0] if name == 'cut1' else walls_[3], closed=False) for a in range(3)]
        else: [m.poly([(*(plan[a] if a in (0,) and 0 else R[a]), z - e * .3), (*R[a + 1], z - e * .3), (*inner[a + 1], z + r), (*inner[a], z + r)], strip, cv, .1) for a in range(3)]; m.poly([(*p, z + r) for p in inner], 'terrace' if strip in ('hollow', 'terrace') else 'sheet', .9, .1, n=(0, 0, 1))
        zt = z + (.9 if k == 'flat' else r + .3); m.poly([(h, -h + .1, -1), (h, h, -1), (h, h, zt), (h, -h + (ins if k != 'flat' else .1), zt), (h, -h + .1, z + .2)], *BL); m.poly([(h, h, -1), (-h + .1, h, -1), (-h + .1, h, z + .2), (-h + (ins if k != 'flat' else .1), h, zt), (h, h, zt)], *BL); chim([(h - .35, 0), (0, h - .35)], z + (2 if k == 'flat' else r + 1.2))
        if top and corner_top: x = -h + 2.7; q = 2.4; M = turret_mat or ('zinc' if strip in ('hollow', 'terrace') else strip); turned(m, x, x, [(q, z - .2), (q, z + 2.6), (q * 1.14, z + 2.9)] + ([(q * 1.02, z + 4.0), (q * .8, z + 5.4), (q * .4, z + 6.4), (.3, z + 6.9), (.05, z + 9.0)] if corner_top == 'dome' else [(q * .5, z + 5.8), (.05, z + 9.5)]), 12, M, .85); l < 2 and [m.cell((x + math.cos(a) * q * 1.02 + math.sin(a) * .6, x + math.sin(a) * q * 1.02 - math.cos(a) * .6, z + .4), (-math.sin(a), math.cos(a), 0), (0, 0, 1), 1.2, 1.9, 'loft') for a in [math.pi * 1.25 + d for d in (-.8, 0, .8)]]
    y_strip = 'terrace' if kind == 'flat' else strip
    class This(City):
        def lot(s, *a, **k_):
            g = City.lot(s, *a, **k_)
            def f(l):
                old = homes.rooms; homes.rooms = lambda m, *a, **k: old(m, *a, **{'roof': y_strip, 'wall': ('putz', tuple(float(np.mean([t[i] for t in walls_])) * .85 for i in range(3))), **k})
                try: return g(l)
                finally: homes.rooms = old
            f.bodies = g.bodies; return f
    CT = This(page, F, C, top, H, yard, blind=BL); c_ = city
    M = {f'Tenement_{c_}_{i + 1}': CT.tenement(n) for i, n in enumerate(F)} | {f'Lot_{c_}_{i + 1}': CT.lot(n, 40, 1 if i % 2 else -1, both=i in (1, 4), wide=5.0, seed=i) for i, n in enumerate(F)} | {f'Lotshort_{c_}_{i + 1}': CT.lot(n, 26, 1 if i % 2 else -1, False, wide=5.0, seed=i) for i, n in enumerate(('front1', 'front3', 'front7', 'front5'))} | {f'Corner_{c_}_1': CT.corner('long1', 'long1', 'cut1'), f'Corner_{c_}_2': CT.corner('long2', 'long2', 'cut2', top=None)}
    return dict(PAGE=page, MODELS=M, CITY=CT, FRONTS=F | C, ROOF=((strip, cover),))
def run(k, city):
    def build(only=None): return {n: model_(n, f, 'big', city) for n, f in k['MODELS'].items() if not only or n in only}
    if 'colours' in sys.argv: return colours(k['PAGE'], k['ROOF'], k['FRONTS'], k['CITY'])
    if 'page' in sys.argv: return k['PAGE'].make()
    if 'both' in sys.argv: k['PAGE'].make()                              # page and houses in one run
    start(); export('homes_' + city, build().values(), 'big', city)
