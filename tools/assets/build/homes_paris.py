# Paris's houses: closed streets of six storeys in grey limestone, mansards of zinc and slate with a row of windows and chimneys along the fire walls.
# Sources: building rules of 1859 and 1884 as the French Wikipedia (Immeuble haussmannien) gives them: 17.55 m to the cornice in streets of 10 m, 20 m in those over 20 m wide, the roof within 45 degrees or a quarter circle;
# long balconies on the second and the fifth floor, ground floor with shops and an entresol; photographs from the air of the twenties and thirties in general. Guessed: every measure not named here.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from homes import *
import stone
from stone import Page, sash, dormer, oeil, shopfront, coach, flatcell
H = 18.6
def haussmann(w, n, tint, seed, base=4.1, entresol=True, long_=(1, 4), noble='ledge', third='sash', piers=False, gate=None):
    """Ground floor and entresol, then four storeys; long_: the storeys with a balcony along the whole front."""
    f = Front(w, H, 'lime', tint, 6.4 if entresol else base); r = np.random.default_rng(seed); g = n // 2 if gate is None else gate; p = (w - .5) / n; shops = ['shop1', 'shop4', 'shop2', 'shop3']; k = int(r.integers(4))
    for i in range(n): u = -w / 2 + .25 + p * (i + .5); f.put('coach', u, 0, min(2.7, p * .92), 4.0) if i == g else f.put(shops[(k + i) % 4], u, 0, p * .98, 3.9)
    Z = [6.75, 10.1, 13.15, 15.95] if entresol else [4.7, 8.6, 12.0, 15.2]
    if entresol: f.row(4.45, 'small', n, 1.15, 1.45)
    for i, z in enumerate(Z):
        c, h = ((noble, 2.95), (third, 2.55), (third, 2.35), ('sash3', 2.05))[i] if entresol else ((noble, 3.3), (noble, 3.0), (third, 2.6), ('sash3', 2.3))[i]; f.row(z, c, n, 1.42, h)
        if i in long_: f.balcony(z - .08)
        else: [f.balconies.append((-w / 2 + .25 + p * (j + .5) - .72, -w / 2 + .25 + p * (j + .5) + .72, z + .02, .10)) for j in range(n)]
    f.band('smooth', 4.15, .28, .16); f.band('smooth', Z[0] - .5, .3, .2)
    if entresol: f.band('smooth', Z[2] - .55, .22, .12)
    if piers: [f.pier(u, Z[0], H - .8, .7, .14) for u in (-w / 2 + .5, w / 2 - .5)]
    return f
def plastered(w, n, tint, seed):                                        # older than Haussmann: smooth plaster, shutters, no balconies, courses only
    f = Front(w, H, 'smooth', tint, 3.9, 'smooth', .22); r = np.random.default_rng(seed); p = (w - .5) / n; f.put('coach', -w / 2 + .25 + p * .5, 0, 2.3, 3.6)
    for i in range(1, n): f.put(['shop4', 'shop1', 'shop3'][(seed + i) % 3], -w / 2 + .25 + p * (i + .5), 0, p * .98, 3.7)
    for j, z in enumerate((4.6, 7.6, 10.5, 13.3, 15.95)): [f.put('sash2' if r.random() < .28 else 'wide', -w / 2 + .25 + p * (i + .5), z, 1.95, (2.35, 2.35, 2.2, 2.1, 1.85)[j]) for i in range(n)]
    f.band('smooth', 3.95, .25, .12); f.band('smooth', 9.95, .16, .08); f.top = (.7, .5); return f
def modern(w, n, tint, seed):                                           # of the thirties: pale stone, bands of wide windows, bays that stand forward
    f = Front(w, H, 'smooth', tint, 3.6, 'smooth', .14); p = (w - .5) / n; f.row(0, ['shop3', 'shop1'], n, p * .98, 3.4, skip=(n // 2,)); f.put('coach', 0 if n % 2 else p / 2, 0, 2.2, 3.4)
    for z in (4.2, 7.1, 10.0, 12.9, 15.75): f.row(z, 'metal', n, p * .66, 1.95); f.band('smooth', z - .55, .16, .08)
    f.top = (.6, .45); return f
def shuttered(w=2.0, h=2.4, seed=9):                                    # a window with its louvred shutters laid back on the wall
    c = stone.Cell(w, h, seed=seed, col=(.70, .675, .60)); a, b = w / 2 - .52, w / 2 + .52; c.glass(c.box(a, .08, b, h - .08), .52, (h - .16) / 4, a, .08, .055)
    for x0, x1 in ((.02, a - .03), (b + .03, w - .02)): q = c.box(x0, .05, x1, h - .05); c.put(q, .05 + .03 * ((c.Y / .075) % 1), lerp((.50, .515, .49), (.60, .60, .56), noise(*c.z.shape, seed + 5, 30)), .7)
    c.put(c.box(a - .05, 0, b + .05, .08), .14); return c.done()
def metal(w=2.0, h=2.0, seed=15): c = stone.Cell(w, h, seed=seed, col=stone.PALE); c.glass(c.box(.04, .04, w - .04, h - .04), (w - .08) / 4, (h - .08) / 2, .04, .04, .05, (.27, .29, .28), curtain=.5); return c.done()
FRONTS = {'front1': haussmann(W, 5, (.98, .97, .95), 1, noble='gable', piers=True), 'front2': haussmann(W, 5, (.86, .84, .80), 2, long_=(0, 3), third='sash3', gate=0), 'front3': haussmann(W, 4, (.93, .91, .88), 3, entresol=False, long_=(0, 3), noble='bow', gate=3), 'front4': haussmann(W, 5, (.74, .72, .69), 4, long_=(0, 1, 3), noble='ledge', gate=2),
          'front5': plastered(W, 5, (.97, .95, .90), 1), 'front6': plastered(W, 4, (.82, .79, .73), 2), 'front7': modern(W, 4, (1.0, .98, .94), 1)}
CUTW = 3.6 * 2 ** .5
CORNERS = {'long1': haussmann(W - 3.6, 4, (.96, .95, .92), 11, long_=(0, 3), noble='gable', gate=3), 'cut1': haussmann(CUTW, 1, (.96, .95, .92), 12, long_=(0, 3), noble='gable', gate=0), 'long2': haussmann(W - 3.6, 4, (.80, .78, .74), 13, long_=(0, 3), gate=3), 'cut2': haussmann(CUTW, 1, (.80, .78, .74), 14, long_=(0, 1, 2, 3), gate=0)}
NEAR = [q for q in stone.CELLS if q[0] in ('sash', 'sash2', 'sash3', 'ledge', 'gable', 'bow', 'small', 'coach', 'shop1', 'shop2', 'shop3', 'shop4', 'dormer', 'dormer2', 'oeil', 'white', 'dark')]
LAZY = lambda: PAGE
CELLS = NEAR + fires((.52, .50, .455), (.47, .43, .37), (.16, .25, .36)) + [('wide', 2.0, 2.4, shuttered), ('metal', 2.0, 2.0, metal), ('yard', 7.9, 13.0, lambda: yard_picture(7.9, 13.0, 3.1, 24)), ('yard2', 15.8, H, lambda: yard_picture(15.8, H, 3.1, 14, 5, (.66, .63, .57)))]
CELLS += [(n, f.w, f.h, lambda f=f: f.picture(LAZY)) for n, f in (FRONTS | CORNERS).items()] + [('lid1', 15.8, 5.0, lambda: lid_(1)), ('lid2', 15.8, 5.0, lambda: lid_(2))]
def lid_(v):                                                            # the steep part of a mansard from afar, with its row of windows
    f = Front(W, 5.0, 'zinc' if v == 1 else 'slate', (1, 1, 1), 0, dye=0); f.top = (.01, .01); f.row(.35, 'dormer' if v == 1 else 'dormer2', 5, 1.5, 2.3); f.band('zinc', 4.6, .3, .1); return f.picture(LAZY, 14)
PAGE = Page('paris', [q for q in stone.STRIPS if q[0] in ('lime', 'rust', 'smooth', 'slate', 'zinc', 'setts', 'brick', 'cornice', 'railing', 'panes')], CELLS, {**{k: v for k, v in stone.SIZES.items()}, **FIRE, 'yard': 24, 'yard2': 14, 'lid1': 14, 'lid2': 14, **{n: 16 for n in FRONTS | CORNERS}})
def roof(m, x0, y0, x1, y1, z, name, plan=None, top=None):
    """Fire walls stand a little above it; in front a steep slope with dormers, on top flat zinc, behind steep again."""
    slate = name in ('front2', 'front4', 'cut2'); mat, win, far = ('slate', 'dormer2', 'lid2') if slate else ('zinc', 'dormer', 'lid1'); z += .15 if m.l < 2 else 0; up, back = 3.7, 1.5
    if plan is None:
        ya, yb, yr = y0 + back, y1 - back * .7, (y0 + y1) / 2
        if m.l > 1: s = unit((0, back, up)); m.cell((x0, y0, z), (1, 0, 0), s, x1 - x0, math.hypot(up, back), far)
        else:
            m.poly([(x0, y0, z), (x1, y0, z), (x1, ya, z + up), (x0, ya, z + up)], mat, 1.0); n = 4 if name in ('front3', 'front6', 'front7') else 5; w = (x1 - x0 - .5) / n
            for i in range(n):
                c = x0 + .25 + w * (i + .5); m.cell((c - .75, y0 + .22, z + .15), (1, 0, 0), (0, 0, 1), 1.5, 2.3, win)
                if m.l == 0: [m.poly([(c + s * .66, y0 + .26, z + .3), (c + s * .66, y0 + back * .66, z + 1.9), (c + s * .66, y0 + .26, z + 1.95)][::s], 'zinc', .75) for s in (-1, 1)]; m.poly([(c - .72, y0 + .2, z + 1.95), (c + .72, y0 + .2, z + 1.95), (c + .72, y0 + back * .8, z + 2.05), (c - .72, y0 + back * .8, z + 2.05)], 'zinc', 1.0)
        m.poly([(x1, y1, z), (x0, y1, z), (x0, yb, z + up), (x1, yb, z + up)], mat, .9); m.poly([(x0, ya, z + up), (x1, ya, z + up), (x1, yr, z + up + 1.1), (x0, yr, z + up + 1.1)], 'zinc', .95, .1); m.poly([(x1, yb, z + up), (x0, yb, z + up), (x0, yr, z + up + 1.1), (x1, yr, z + up + 1.1)], 'zinc', .9, .1)
        for s, x in ((1, x1), (-1, x0)):                               # the fire walls: grey plaster, thick, higher than the roof, with the chimneys on them
            Q = [(x, y0 + .1, -1), (x, y1 - .1, -1), (x, y1 - .1, z + .3), (x, yb, z + up + .5), (x, yr, z + up + 1.6), (x, ya, z + up + .5), (x, y0 + .1, z + .3)]; m.poly(Q if s > 0 else Q[::-1], ad(name, s), 1.0)
            if m.l == 0: I = [(q[0] - s * .35, q[1], q[2]) for q in Q[2:]]; [m.poly([a, b, d, c] if s < 0 else [b, a, c, d], 'smooth', .75) for a, b, c, d in zip(Q[2:], Q[3:], I, I[1:])]; m.poly(I[::-1] if s > 0 else I, *PARTY)
            stacks(m, x - s * .3, yr, z + up + 1.4, 2, 2.8, 1.2)
        if m.l < 2: m.box(x0 + 5.2, yr - 1.2, z + up, x0 + 6.8, yr + .6, z + up + 1.6, 'panes', .9)
        elif m.l == 2: [m.box(x - .3, yr - 4, z + up, x + .3, yr + 4, z + up + 2.3, *PARTY) for x in (x0 + .4, x1 - .4)]
        return
    A = outset(plan, -.05); B = outset(plan, 0); h = W / 2; inner = [(-h + back, h), (-h + back, -h + 3.6 + back * .4), (-h + 3.6 + back * .4, -h + back), (h, -h + back), (h, h)]
    for i in range(3): m.poly([(*plan[i], z), (*plan[i + 1], z), (*inner[i + 1], z + up), (*inner[i], z + up)], mat, 1.0) if m.l < 2 else m.cell((*plan[i], z), (*side(plan[i], plan[i + 1])[0], 0), unit((0, 0, 1)) if 0 else unit((*[-back * c for c in side(plan[i], plan[i + 1])[1]], up)), math.dist(plan[i], plan[i + 1]), math.hypot(up, back), far)
    c = (1.2, 1.2, z + up + 1.3); I = [(*p, z + up) for p in inner]; [m.poly(q, 'zinc', .92, .1) for q in ([I[0], I[1], c], [I[1], I[2], c], [I[2], I[3], c], [I[3], I[4], c], [I[4], I[0], c])]
    m.poly([(h, -h + .1, -1), (h, h, -1), (h, h, z + up + .5), (h, -h + back, z + up + .5), (h, -h + .1, z + .3)], *PARTY); m.poly([(h, h, -1), (-h + .1, h, -1), (-h + .1, h, z + .3), (-h + back, h, z + up + .5), (h, h, z + up + .5)], *PARTY); stacks(m, h - .3, -1, z + up + .8, 2, 2.6, 1.4)
    if m.l < 2:
        for p, q in ((plan[0], plan[1]), (plan[2], plan[3])):
            al, o, L = side(p, q)
            for i in range(4): u = L * (i + .5) / 4 - .75; m.cell((p[0] + al[0] * u - o[0] * .22, p[1] + al[1] * u - o[1] * .22, z + .15), (*al, 0), (0, 0, 1), 1.5, 2.3, win)
    x = -h + 1.8 + 1.3; r = 2.35
    if top == 'dome': turned(m, x, x, [(r, z - .2), (r, z + 1.9), (r * 1.12, z + 2.1), (r * 1.02, z + 3.6), (r * .72, z + 5.2), (r * .34, z + 6.3), (.35, z + 6.6), (.30, z + 7.6), (.04, z + 9.0)], 12, 'slate' if slate else 'zinc', .95); m.l < 2 and m.cell((x - 1.05, x - 1.75, z + .1), unit((1, -1, 0)), (0, 0, 1), 1.5, 2.2, 'oeil')
CITY = City(PAGE, FRONTS, CORNERS, roof, H, 12.4)
MODELS = {f'Tenement_Paris_{i + 1}': CITY.tenement(n) for i, n in enumerate(FRONTS)}
MODELS |= {'Lot_Paris_1': CITY.lot('front1', 40, 1, seed=1), 'Lot_Paris_2': CITY.lot('front2', 40, -1, seed=2), 'Lot_Paris_3': CITY.lot('front3', 40, 1, both=True, wide=4.6, seed=3), 'Lot_Paris_4': CITY.lot('front4', 40, 1, seed=4), 'Lot_Paris_5': CITY.lot('front5', 40, -1, seed=5), 'Lot_Paris_6': CITY.lot('front6', 40, 1, both=True, wide=4.6, seed=6), 'Lot_Paris_7': CITY.lot('front7', 40, 1, seed=7)}
MODELS |= {'Lotshort_Paris_1': CITY.lot('front1', 26, -1, False, seed=1), 'Lotshort_Paris_2': CITY.lot('front4', 26, 1, False, seed=2), 'Lotshort_Paris_3': CITY.lot('front5', 26, 1, False, both=True, wide=4.6, seed=3), 'Lotshort_Paris_4': CITY.lot('front2', 26, -1, False, seed=4), 'Corner_Paris_1': CITY.corner('long1', 'long1', 'cut1'), 'Corner_Paris_2': CITY.corner('long2', 'long2', 'cut2', top=None)}
PAGE_NAME = 'paris'
def build(only=None): return {n: model_(n, f, 'big', 'paris') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__':
    if 'colours' in sys.argv: colours(PAGE, (('zinc', (.93,) * 3), ('slate', (1, 1, 1))), FRONTS | CORNERS, CITY); sys.exit()
    if 'page' in sys.argv: PAGE.make(); sys.exit()
    start(); export('homes_paris', build().values(), 'big', 'paris')
