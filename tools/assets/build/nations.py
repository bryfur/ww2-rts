# Public buildings and barracks of France, Great Britain, the Soviet Union, Italy and Spain: church, station, town hall, school, inn, manor; until 22 December 2026 Polish, Prussian or German ones stood there, and no church at all in Britain and the south.
# Names carry the stem of data/map/regions.tsv: French, British, Russian, Italian, Spanish. X_Ruin_n: what a fire or shells leave.
# Sources
#  Spain: two village churches of Galicia measure 14.25 x 6.95 and 18.65 x 6.45 m inside the nave (D. Villaverde Solar, La tradicion en el discurso arquitectonico de los templos del ambito rural gallego); a bell gable over the west wall
#    (espadana) is common from Castile to La Rioja (Inventario artistico de Logrono). Barracks_British: some twenty "Sandhurst blocks" were built from 1938 to 1941, U-shaped wings round a dining hall under one roof
#    (Historic England on Bourlon Barracks, Catterick, as quoted by a search engine). Stations in series, larger or smaller by the class of the place (Revue d'histoire des chemins de fer, 404).
#  All else is general knowledge, and all other measures are guessed. No flags, emblems, portraits or slogans of any party or state are on these houses.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sacred import *
from garrison import *
from public import manor, clock
from broken import Shape, Blind, ruined, cut, jag, mats, trim
RUB, ASH, BRK = ('rubble', 1.02), ('ashlar', 1.0), ('brick', .98)
WHT, CRM, OCR, SIE, YLW, GRN = [('plaster', c) for c in ((1.07, 1.06, 1.02), (1.03, .98, .86), (1.06, .84, .52), (1.02, .72, .50), (1.08, .90, .50), (.82, .92, .74))]
SLT, PLN, PNT, GSH, RSH = ('slate', .97), ('plain', .92), ('pan', 1.0), ('sheet', (.55, .78, .60)), ('sheet', (.86, .56, .48))
def plus(m, f, l, page=1, rays=14, at=(0, 0, 0), turn=0.0):               # a part with a shadow of its own, joined to m
    q = Mesh(page); q.coarse = l > 1; f(q); m.put(q.shadow(rays=rays if l < 2 else 6), turn, at); return m
# ---- churches
def west(L, chancel, apse_, tw=0.0): total = tw + L + chancel[0] + (chancel[1] / 2 if apse_ else 0); return -total / 2 + tw          # where the nave begins, as in church()
def bellgable(q, l, x, wide, z0, wall, tint, n=2, thick=.9):              # espadana: a flat wall over the west gable with open arches and bells in them, and a smaller one above
    k = dict(plain=l > 2); X0, X1 = x - .15, x + thick; w = wide; z = z0
    q.box(X0, -w / 2, z - 3.2, X1, w / 2, z, wall, tint, 1, top='ashlar', **k)
    for i, cnt in enumerate((n, 1)):
        hi = 2.7 if i == 0 else 1.9; p = w / cnt * .30 if i == 0 else w * .32
        if l == 3: q.box(X0, -w / 2, z, X1, w / 2, z + hi, wall, tint, 1, **k)
        else:
            for j in range(cnt + 1): y = -w / 2 + w * j / cnt; a, b = max(-w / 2, y - p / 2 - (p / 2 if j == cnt else 0)), min(w / 2, y + p / 2 + (p / 2 if j == 0 else 0)); q.box(X0, a, z, X1, b, z + hi * .78, wall, tint, 1, top=False)
            q.box(X0, -w / 2, z + hi * .78, X1, w / 2, z + hi, wall, tint, 1, bottom=True); q.box(X0 - .15, -w / 2 - .15, z + hi, X1 + .15, w / 2 + .15, z + hi + .2, 'ashlar', 1.0, bottom=True)
            if l < 2: [q.pole((x + .37, -w / 2 + w * (j + .5) / cnt, z + hi * .72), (x + .37, -w / 2 + w * (j + .5) / cnt, z + hi * .28), .14, .36, 8, 'flat', (.09, .075, .04)) for j in range(cnt)]
        z += hi + .2; w *= .52
    for s, f in ((-1, 1), (1, -1)): t = [(X0 if s < 0 else X1, -w * .95, z), (X0 if s < 0 else X1, w * .95, z), (X0 if s < 0 else X1, 0, z + .9)]; q.poly(t[::-1] if s < 0 else t, wall, tint, 1, **k)
    for a, b in (((-w * .95, z), (0, z + .9)), ((0, z + .9), (w * .95, z))): q.poly([(X0, *a), (X1, *a), (X1, *b), (X0, *b)], 'ashlar', 1.0, **k)
    top_cross(q, l, x + .4, 0, z + .9, 1.1)
def front(q, l, x, W, z, rise, wall, tint, door=(1.7, 3.2), rose=True, orders=4):    # an Italian or Spanish front: a wall before the nave, a low gable on it, pilasters, a round window
    k = dict(plain=l > 2); a, b = x - .5, x + .1; q.box(a, -W / 2, -1.2, b, W / 2, z, wall, tint, 1, top=False, **k)
    P = [(-W / 2, z), (W / 2, z), (0, z + rise)]; q.poly([(a, *p) for p in P][::-1], wall, tint, 1, **k); q.poly([(b, *p) for p in P], wall, tint, 1, **k)
    for (y0, z0), (y1, z1) in ((P[0], P[2]), (P[2], P[1])): q.poly([(a - .25, y0, z0 + .12), (b + .1, y0, z0 + .12), (b + .1, y1, z1 + .12), (a - .25, y1, z1 + .12)], 'pan', 1.0, .5, **k)
    if l > 1: return
    q.box(a - .2, -W / 2 - .15, z - .35, a, W / 2 + .15, z, 'ashlar', 1.05, bottom=True); [q.box(a - .15, y - .35, 0, a, y + .35, z - .35, 'ashlar', 1.04, top=False) for y in np.linspace(-W / 2 + .4, W / 2 - .4, orders)]
    c = lambda y, z0, w, h, n: q.cell((a - .05, y + w / 2, z0), (0, -1, 0), (0, 0, 1), w, h, n); c(0, .1, *door, 'gated'); q.box(a - .3, -door[0] / 2 - .4, door[1] + .15, a, door[0] / 2 + .4, door[1] + .45, 'ashlar', 1.08, bottom=True)
    if rose: q.poly([(a - .06, .95 * math.cos(t), z * .72 + .95 * math.sin(t)) for t in np.linspace(0, -6.2832, 15)[:-1]], 'flat', (.03, .035, .045)); q.poly([(a - .03, 1.2 * math.cos(t), z * .72 + 1.2 * math.sin(t)) for t in np.linspace(0, -6.2832, 15)[:-1]], 'ashlar', 1.05)
    top_cross(q, l, a + .2, 0, z + rise, 1.2)
def campanile(q, l, x, y, w, h, wall, tint, top='pyramid', roof=PNT):     # it stands beside the church, plain below, open above
    q.box(x - w / 2, y - w / 2, -1.5, x + w / 2, y + w / 2, h, wall, tint, 1, top=False, plain=l > 2)
    if l < 2:
        for z in np.linspace(h * .26, h * .98, 4): q.box(x - w / 2 - .15, y - w / 2 - .15, z, x + w / 2 + .15, y + w / 2 + .15, z + .28, 'ashlar', 1.02, bottom=True)
    if l < 3:
        for i in range(4):
            c, s = [(0, -1), (1, 0), (0, 1), (-1, 0)][i]; t = (-s, c, 0); o = (x + c * (w / 2 + .05), y + s * (w / 2 + .05))
            for u in (-w * .2, w * .2) if l < 2 else (0,): ww = w * .27 if l < 2 else w * .6; q.cell((o[0] + t[0] * (u - ww / 2), o[1] + t[1] * (u - ww / 2), h * .80), t, (0, 0, 1), ww, h * .13, 'dark' if l else 'arch')
            if l < 2: q.cell((o[0] - t[0] * .3, o[1] - t[1] * .3, h * .5), t, (0, 0, 1), .6, 1.5, 'dark')
    if top == 'pyramid': spire(q, l, x, y, w / 2, h, h + w * .55, *roof, 4)
    elif top == 'spire': lathe(q, l, x, y, [(w * .42, h), (w * .42, h + 1.6), (.0, h + 1.6 + w * 1.5)], 8, *roof, .5, math.pi / 8, False); q.poly([(x - w / 2, y - w / 2, h), (x + w / 2, y - w / 2, h), (x + w / 2, y + w / 2, h), (x - w / 2, y + w / 2, h)], 'plain', .9, plain=l > 2)
    else: lathe(q, l, x, y, [(p * w * .54, h + z * w * .42) for p, z in HELM], 8, 'sheet', (.55, .82, .66), .5, math.pi / 8, False)
def ch(extra=None, **q):
    page = q.get('page', 1)
    def f(l):
        m = church(l, **q)
        return plus(m, lambda e: extra(e, l), l, page) if extra else m
    return f
NAVE = dict(pitch=24, apse_=True, plinth=('ashlar', .5), buttresses=0)
def c_it1(q, l): x = west(20, (6, 8, 8.4), True); front(q, l, x, 10.8, 9.8, 2.6, *OCR); campanile(q, l, x + 5.5, 8.2, 4.4, 25, *('brick', .98))
def c_it2(q, l): x = west(18, (7, 8.4, 9.6), True); front(q, l, x, 11.6, 11.6, 2.2, *CRM, orders=6); drum_dome(q, l, x + 18 - 1.5, 0, 3.7, 10.0, 3.4, *CRM, 'sheet', (.58, .72, .64), [(1.05, 0), (1.0, .35), (.84, .72), (.55, 1.0), (.2, 1.15), (.18, 1.5), (0, 1.75)], 12, True, False); campanile(q, l, x + 16, -7.8, 4.0, 19, *CRM, 'helm')
def c_it3(q, l): x = west(16, (5, 6, 6.0), True); front(q, l, x, 8.8, 7.0, 2.0, *RUB, (1.5, 2.7), True, 2); campanile(q, l, x + 13, 6.4, 3.6, 17, *RUB)
def c_es1(q, l): x = west(18.6, (6, 7.0, 6.6), False); bellgable(q, l, x - .5, 5.4, 10.4, 'ashlar', (1.02, .96, .84))
def c_es3(q, l): x = west(17, (6, 7.6, 7.4), True); front(q, l, x, 9.4, 8.4, 2.2, *WHT, (1.7, 3.0), True, 2); campanile(q, l, x + 2.2, 7.0, 4.4, 18, *WHT, 'spire', ('pan', (.72, .92, 1.0)))
CH = {
 'Church_British_1': ch(wall=RUB, roof=('sheet', (.62, .64, .66)), nave=(16, 7.6, 7.2), pitch=22, aisles=(3.2, 4.2), chancel=(8, 6.2, 5.6), apse_=False, tower=dict(w=5.6, h=17, top=('battle', 4.5), bands=(6.0, 11.6)), win=('pointed', 1.3, 2.9), buttresses=1, porch_=True),
 'Church_British_2': ch(wall=ASH, roof=SLT, nave=(16, 7.8, 6.4), pitch=46, chancel=(8.5, 6.4, 5.6), apse_=False, tower=dict(w=5.4, h=14, top=('spire', 17), roof=('ashlar', .96), bands=(5.0, 9.6)), win=('pointed', 1.2, 3.2), buttresses=1, porch_=True),
 'Church_British_3': ch(wall=('fieldstone', 1.02), roof=PLN, nave=(14, 7.0, 4.8), pitch=50, chancel=(7, 5.6, 4.2), apse_=False, tower=dict(w=4.8, h=11.5, top=('battle', 3.5), bands=(7.4,)), win=('pointed', 1.0, 2.2), porch_=True),
 'Church_British_4': ch(lambda q, l: bellgable(q, l, west(17, (4, 6.0, 5.4), False), 1.7, 12.6, 'ashlar', .92, 1, .7), wall=('ashlar', .88), roof=SLT, nave=(17, 9.4, 6.8), pitch=46, chancel=(4, 6.0, 5.4), apse_=False, win=('pointed', 1.0, 3.6), porch_=True),              # a kirk of the north
 'Church_Italian_1': ch(c_it1, wall=OCR, roof=PNT, nave=(20, 10.0, 9.4), chancel=(6, 8, 8.4), win=('arch', 1.2, 2.4), **NAVE),
 'Church_Italian_2': ch(c_it2, wall=CRM, roof=PNT, nave=(18, 10.4, 10.6), chancel=(7, 8.4, 9.6), transept=(7.4, 14.8, 10.0), win=('arch', 1.2, 2.2), **NAVE),
 'Church_Italian_3': ch(c_it3, wall=RUB, roof=PNT, nave=(16, 8.0, 6.6), chancel=(5, 6, 6.0), win=('arch', .7, 1.7), **NAVE),
 'Church_Spanish_1': ch(c_es1, wall=RUB, roof=PNT, nave=(18.6, 8.2, 7.2), chancel=(6, 7.0, 6.6), win=('arch', .8, 1.7), porch_=True, **{**NAVE, 'apse_': False, 'pitch': 28}),
 'Church_Spanish_2': ch(wall=('ashlar', (1.05, .96, .80)), roof=PNT, nave=(17, 9.4, 9.6), chancel=(6.5, 8.4, 9.6), tower=dict(w=6.2, h=22, top=('spire', 3.4, 4), bands=(7.4, 14.6)), win=('arch', .9, 2.2), porch_=True, **{**NAVE, 'buttresses': 1}),
 'Church_Spanish_3': ch(c_es3, wall=WHT, roof=PNT, nave=(17, 8.6, 8.0), chancel=(6, 7.6, 7.4), win=('arch', .8, 1.6), **NAVE)}
# ---- stations: a house of two storeys in the middle or at one end, low wings, a roof over the platform (+y)
def halt(l, wall, roof, mid, wings, pitch, text, back, side='T T/T T', wing='T T', wback='T D T', ends=('gable', 'gable'), st=4.0, low=4.2, stone='ashlar', canopy=None, col=(.10, .14, .11), at=0.0, extra=()):
    m = Mesh(1); m.coarse = l > 1; L, D, H = mid; A = House(m, l, L, D, H, *wall, 1.0, at, 0); R = Roof(L, D, H, pitch, ends, .5, .4, .10, at, 0); A.walls(roof=R if ends[0] == 'gable' else None); R.crisp(m, *roof, l); openings(A, 'f', text, st, 1.0); openings(A, 'b', back, st, 1.0); [openings(A, s, side, st, 1.0) for s in 'lr']
    e = [at - L / 2, at + L / 2]
    for sx, (w, d) in zip((-1, 1), wings):
        if not w: continue
        cx = e[(sx + 1) // 2] + sx * w / 2; e[(sx + 1) // 2] += sx * w; g = 'fbl' if sx < 0 else 'fbr'; B = House(m, l, w, d, low, *wall, 1.0, cx, 0); Q = Roof(w, d, low, min(pitch, 34), ('gable', 'gable'), .45, .35, .10, cx, 0); B.walls(g, roof=Q); Q.crisp(m, *roof, l); openings(B, 'f', wing, st, 1.0); openings(B, 'b', wback, st, 1.0); openings(B, g[2], 'T T', st, 1.0)
    if l < 2:
        for z in (st - .25, H - .3): m.box(at - L / 2 - .1, -D / 2 - .1, z, at + L / 2 + .1, D / 2 + .1, z + .22, stone, 1.05, bottom=l == 0)
        [m.box(min(x, x - s * .5), y0 - .05 if y0 < 0 else y0 - .45, 0, max(x, x - s * .5), y0 + .45 if y0 < 0 else y0 + .05, H - .3, stone, 1.05, top=False) for s in (-1, 1) for x in (at + s * (L / 2 + .04),) for y0 in (-D / 2, D / 2)]
        clock(m, A, 'b', H - 1.25) if 'clock' in extra else None
    [chimney(m, l, at + s * L * .3, .6, R.under(at + s * L * .3, .6) - .3, R.ridge + .9, .7, .55, *(('brick', .95))) for s in (-1, 1)]
    if canopy:
        a, b, deep, z = canopy; y0 = D / 2; m.poly([(b, y0 + deep, z - .1), (a, y0 + deep, z - .1), (a, y0, z + .45), (b, y0, z + .45)], 'sheet', .82, 0, (1, 0, 0), plain=l > 2)
        if l < 2: m.poly([(a, y0 + deep, z - .2), (b, y0 + deep, z - .2), (b, y0, z + .35), (a, y0, z + .35)], 'boards', .6, 0, (1, 0, 0)); [m.pole((x, y0 + deep - .4, -.2), (x, y0 + deep - .4, z - .15), .11, .09, 6 if l == 0 else 4, 'flat', col, cap=False) for x in np.linspace(a + .5, b - .5, max(3, round((b - a) / 5)))]; m.box(a, y0 + deep, z - .55, b, y0 + deep + .06, z - .02, 'plaster', .95 if 'valance' in extra else .5)
    A.plinth(.5); m.shadow(rays=24 if l < 2 else 10); return m
ST = {
 'Station_French_1': lambda l: halt(l, CRM, SLT, (10.0, 9.0, 8.6), ((8.0, 7.4), (8.0, 7.4)), 40, 'D D D/T T T', 'D D D/T T T', ends=HIP(50), st=4.2, canopy=(-11, 11, 3.4, 4.0), extra=('clock',)),
 'Station_French_2': lambda l: halt(l, RUB, PLN, (9.0, 8.0, 7.4), ((0, 0), (7.0, 6.6)), 42, 'T D T/w w w', 'T D D/w w w', st=3.7, low=3.8, at=-3.5),
 'Station_British_1': lambda l: halt(l, BRK, SLT, (9.0, 8.4, 6.8), ((0, 0), (15.0, 6.6)), 42, 'S D S/W . W', 'S D S/W . W', side='S S/W W', wing='S D S S D S', wback='S D S D S S', st=3.4, low=3.8, stone='ashlar', at=-7.5, canopy=(-6, 12, 3.8, 3.5), extra=('valance',), col=(.22, .06, .04)),
 'Station_British_2': lambda l: halt(l, RUB, SLT, (8.0, 7.4, 6.2), ((4.5, 5.6), (7.5, 5.6)), 46, 'S D/W W', 'D S/W W', side='S/W', wing='S S', wback='D S', st=3.2, low=3.4, at=-1.5),
 'Station_Russian_1': lambda l: halt(l, YLW, GSH, (12.0, 10.0, 7.0), ((9.0, 8.4), (9.0, 8.4)), 34, 'T D D T/. T T .', 'T D D T/. T T .', side='T T/. .', wing='T T T', ends=HIP(40), st=4.6, low=4.6, stone='plaster', canopy=(-7, 7, 3.6, 4.2), extra=('clock',)),
 'Station_Russian_2': lambda l: dwelling(l, 0, (17.0, 8.0, 4.0), 36, (('half', .5, 52),) * 2, (1.2, .8), ('paint', (.52, .60, .36), 1), ('paint', (.52, .60, .36)), ('shingle', .9), ('fieldstone', .6), 'w w D D w w', 'w D w w D w', 'w w', 'w w', 3.4, 1.1, ((-4, .03, .9), (4, .03, .9)), (('gallery', 1.0, 1), ('cross', 0, 4.4, 1.3)), 701),
 'Station_Italian_1': lambda l: halt(l, OCR, PNT, (15.0, 9.4, 8.2), ((6.0, 7.6), (6.0, 7.6)), 22, 'A D D D A/S S S S S', 'D D D D D/S S S S S', side='S S/S S', wing='S S', wback='D S', ends=HIP(24), st=4.2, canopy=(-12, 12, 4.0, 4.2), extra=('clock',), col=(.05, .06, .05)),
 'Station_Spanish_1': lambda l: halt(l, WHT, PNT, (11.0, 8.6, 7.8), ((7.5, 7.0), (7.5, 7.0)), 24, 'D D D/S S S', 'D D D/S S S', side='S S/S S', wing='S S', stone='brick', st=4.0, canopy=(-12, 12, 3.6, 3.9), extra=('clock',))}
# ---- town halls
def hall(l, wall, roof, size, pitch, ends, text, back, side, st, extra=(), cupola=None, tower=None, portico=None, stone='ashlar', step=0.0, gab=None):
    m = Mesh(1); m.coarse = l > 1; L, D, H = size; h = House(m, l, L, D, H, *wall, 1.0 if wall[0] == 'plaster' else 0); R = Roof(L, D, H, pitch, ends, .5, .3, .10); h.walls(roof=R if ends[0] == 'gable' else None); R.crisp(m, *roof, l); h.roofing = roof; r = random.Random(3)
    openings(h, 'f', text, st, 1.0); openings(h, 'b', back, st, 1.0); [openings(h, s, side, st, 1.0) for s in 'lr']; cornice(h, R, l, r, tuple(st * i - .2 for i in range(1, text.count('/') + 1)), stone, 1.05, .14, .24, 'fblr'); quoins(h, R, l, r, stone) if wall[0] != 'ashlar' else None
    if gab: cross_gable(h, R, l, r, 0, *gab, cell='arch'); clock(m, h, 'f', H + gab[1] * .55) if l < 2 else None
    for e in extra: EXTRA[e[0]](h, R, l, r, *e[1:])
    if portico:                                                         # columns before the middle, a low gable on them
        w, n, d = portico; y = -D / 2 - d; z = H - .2
        if l < 3: [lathe(m, l, x, y + .5, [(.46, -.6), (.42, .3), (.36, z - .9)], 8 if l else 12, 'plaster', 1.06) for x in np.linspace(-w / 2 + .5, w / 2 - .5, n)]
        m.box(-w / 2, y, z - .9, w / 2, -D / 2, z, 'plaster', 1.06, bottom=True, plain=l > 2); g = w * .2; m.poly([(-w / 2 - .2, y - .05, z), (w / 2 + .2, y - .05, z), (0, y - .05, z + g)], 'plaster', 1.02, plain=l > 2); yb = -D / 2 + (g / math.tan(math.radians(pitch)))
        for s in (-1, 1): q = [(s * (w / 2 + .4), y - .3, z), (0, y - .3, z + g + .1), (0, yb, z + g + .1), (s * (w / 2 + .4), -D / 2, z)]; m.poly(q if s < 0 else q[::-1], *roof, .5, plain=l > 2)
        if l < 2: [m.box(-w / 2 - .3 * i, y - .3 * i, -.5, w / 2 + .3 * i, -D / 2, .45 - .15 * i, 'ashlar', .95) for i in range(3)]
    if cupola:                                                          # a little open lantern on the ridge
        q, hi, mat = cupola; z = R.ridge - .3; m.box(-q, -q, z - .6, q, q, z + 1.1, 'paint' if m.page == 0 else 'plaster', 1.05, plain=l > 2)
        if l < 3: [m.box(sx * q * .75 - .1, sy * q * .75 - .1, z + 1.1, sx * q * .75 + .1, sy * q * .75 + .1, z + hi, 'plaster', 1.08, top=False) for sx in (-1, 1) for sy in (-1, 1)]; m.box(-q * .95, -q * .95, z + hi, q * .95, q * .95, z + hi + .2, 'plaster', 1.05, bottom=True); lathe(m, l, 0, 0, [(q * .95, z + hi + .2), (q * .8, z + hi + .8), (q * .4, z + hi + 1.3), (.08, z + hi + 1.6), (.03, z + hi + 2.8)], 8, *mat, .5, math.pi / 8)
    if tower:
        x, w, z, top, *plain_ = tower; y = -D / 2 + w / 2 - .3; t = House(m, l, w, w, z, *wall, 1.0 if wall[0] == 'plaster' else 0, x, y); t.walls()
        if l < 2: m.box(x - w / 2 - .2, y - w / 2 - .2, z - .4, x + w / 2 + .2, y + w / 2 + .2, z, 'ashlar', 1.05, bottom=True); [clock(m, t, s, z - 2.4) for s in 'fblr' if not plain_]
        [t.cell(s, 0, z - (3.2 if plain_ else 6.2), 1.2, 2.2, 'arch', 2) for s in 'fblr']
        if x == 0: t.cell('f', 0, .1, 1.7 if plain_ else 1.4, 3.0 if plain_ else 2.4, 'gated' if plain_ else 'doorp', 2); t.cell('f', 0, st + .15, 1.2, 2.3, 'tall', 2)
        if top == 'swallow':                                            # merlons, and a bell frame of iron above
            m.poly([(x - w / 2, y - w / 2, z + .02), (x + w / 2, y - w / 2, z + .02), (x + w / 2, y + w / 2, z + .02), (x - w / 2, y + w / 2, z + .02)], 'plain', .9, plain=l > 2)
            if l < 3:
                for i in range(4 if l < 2 else 2):
                    e = w / (4 if l < 2 else 2); u = -w / 2 + e * (i + .5)
                    for s in (-1, 1): m.box(x + u - e * .3, y + s * (w / 2 - .15) - .2, z, x + u + e * .3, y + s * (w / 2 - .15) + .2, z + 1.4, *wall); m.box(x + s * (w / 2 - .15) - .2, y + u - e * .3, z, x + s * (w / 2 - .15) + .2, y + u + e * .3, z + 1.4, *wall)
        else: spire(m, l, x, y, w / 2, z, z + top, *roof, 4)
    [chimney(m, l, cx, D * .15, R.under(cx, D * .15) - .3, R.ridge + .7, .7, .55) for cx in (-L * .3, L * .3)]; h.plinth(.6); m.shadow(rays=24 if l < 2 else 10); return m
TH = {
 'Townhall_French_1': lambda l: hall(l, CRM, SLT, (19.0, 11.0, 8.8), 44, HIP(54), 'T T D T T/T T T T T', 'T T d T T/T T T T T', 'T T/T T', 4.3, (('balcony', 0, 4.2, 3.4),), cupola=(.85, 3.0, SLT), gab=(3.8, 2.6)),
 'Townhall_British_1': lambda l: hall(l, BRK, SLT, (17.0, 11.0, 8.6), 34, HIP(38), 'A A A A A/W W W W W', 'W D W D W/W W W W W', 'W W W/W W W', 4.1, (), cupola=(1.1, 3.4, ('sheet', (.60, .74, .66))), gab=(5.2, 1.4)),
 'Townhall_Russian_1': lambda l: hall(l, YLW, GSH, (21.0, 12.0, 8.6), 26, HIP(30), 'T T T D T T T/T T T T T T T', 'T T T d T T T/T T T T T T T', 'T T T/T T T', 4.2, (), portico=(9.0, 4, 2.6), stone='plaster'),
 'Townhall_Italian_1': lambda l: hall(l, ('brick', (1.05, .92, .80)), PNT, (18.0, 12.0, 11.2), 20, HIP(22), 'A A A A/S S S S/w w w w', 'S D S S/S S S S/w w w w', 'S S S/S S S/w w w', 4.2, (('balcony', .1, 4.1, 3.0),), tower=(-6.8, 4.6, 23, 'swallow')),
 'Townhall_Spanish_1': lambda l: hall(l, WHT, PNT, (18.0, 11.0, 8.4), 22, HIP(24), 'A A A A A/S S S S S', 'S D S S S/S S S S S', 'S S/S S', 4.2, (('balcony', 0, 4.1, 11.0),), stone='brick', tower=(0, 3.4, 13.2, 1.6))}
def t(**k): return lambda l: dwelling(l, **{**dict(page=1, over=(.45, .35), plinth=('ashlar', .5)), **k})
def w1(c): return (c[0], c[1], 1 if c[0] == 'plaster' else 0)
def house_of(q, *more):                                                  # one with low wings of its own kind: (x, L, D, H, front, back)
    def f(l):
        m = dwelling(l, **{**dict(page=1, over=(.45, .35), plinth=('ashlar', .5)), **q})
        for x, L, D, H, a, b in more: plus(m, lambda e: e.put(dwelling(l, **{**dict(page=1, over=(.4, .3), plinth=('ashlar', .5)), **q, 'size': (L, D, H), 'front': a, 'back': b, 'left': 'T' if x < 0 else '', 'right': 'T' if x > 0 else '', 'extra': (), 'chimneys': ((0, .05, .8),), 'ends': ('gable', 'gable')})), l, 1, 10, (x, 0, 0))
        return m
    return f
SC = {
 'School_French_1': house_of(dict(size=(10.0, 9.0, 8.0), pitch=42, ends=HIP(50), wall=w1(CRM), roof=SLT, front='T D T/T T T', back='T d T/T T T', left='./T', right='./T', storey=3.9, chimneys=((-3, .05, .9), (3, .05, .9)), extra=(('cornice', (3.7,), 'ashlar', 1.05), ('quoins',)), seed=711), (-8.5, 7.0, 7.6, 4.0, 'T T', 'T d T'), (8.5, 7.0, 7.6, 4.0, 'T T', 'T d T')),         # with a wing for boys and one for girls
 'School_British_1': t(size=(20.0, 9.0, 4.6), pitch=48, wall=('brick', .95, 0), roof=SLT, front='S S . . D . . S S', back='S S S d S S S', left='S S', right='S S', storey=4.6, chimneys=((0, .05, 1.0), (8, .05, 1.0)), extra=(('cross', -5.2, 5.4, 1.6, -1, None, 'arch'), ('cross', 5.2, 5.4, 1.6, -1, None, 'arch'), ('cornice', (), 'ashlar', 1.0)), seed=712),
 'School_Russian_1': t(size=(22.0, 10.0, 7.8), pitch=28, ends=HIP(32), wall=('brick', (1.05, .96, .92), 0), roof=GSH, front='T T T D D T T T/T T T T T T T T', back='T T d T T d T T/T T T T T T T T', left='T T/T T', right='T T/T T', storey=3.8, chimneys=((-6, .05, 1), (6, .05, 1)), extra=(('cornice', (3.6,), 'plaster', 1.05), ('quoins', 'plaster', 1.05)), seed=713),
 'School_Russian_2': t(page=0, size=(19.0, 9.0, 3.9), pitch=34, ends=HIP(40), wall=('logs', .95, 0), roof=('shingle', .92), front='w w w w D w w w w', back='w w d w w w', left='w w w', right='w w w', storey=3.8, chimneys=((-5, .04, 1), (5, .04, 1)), extra=('corners', ('porch', 0, 3.0, 1.8)), seed=714, plinth=('fieldstone', .5), sill=1.05),
 'School_Italian_1': t(size=(21.0, 10.0, 8.2), pitch=20, ends=HIP(22), wall=w1(SIE), roof=PNT, front='S S S D S S S/S S S S S S S', back='S S d S S S/S S S S S S', left='S S/S S', right='S S/S S', storey=4.0, chimneys=((-6, .1, .7),), extra=(('cornice', (3.8,), 'ashlar', 1.04), ('quoins',)), seed=715),
 'School_Spanish_1': house_of(dict(size=(9.0, 9.0, 7.8), pitch=24, ends=HIP(26), wall=w1(WHT), roof=PNT, front='S D S/S S S', back='S d S/S S S', left='./S', right='./S', storey=3.8, chimneys=((2.5, .1, .7),), extra=(('cornice', (3.6,), 'brick', 1.0), ('quoins', 'brick', 1.0)), seed=716), (-8.0, 7.0, 7.4, 4.1, 'S S S', 'S d S'), (8.0, 7.0, 7.4, 4.1, 'S S S', 'S d S'))}
IN = {
 'Inn_French_1': t(size=(18.0, 8.6, 6.0), pitch=42, wall=w1(CRM), roof=PLN, front='S P D S K/S S S S S', back='w d w . K/w w w w', left='w/w', right='.', storey=3.0, sill=.9, chimneys=((-8.4, .02, .9), (2, .02, .9)), extra=(('sign', -.18, 5.0, 2.55, (.22, .05, .04)), ('quoins',)), seed=721),
 'Inn_British_1': t(size=(17.0, 8.4, 5.6), pitch=46, wall=w1(WHT), roof=SLT, front='W D W W D W/W . W W . W', back='w d w w/w w w w', left='w', right='w', storey=2.8, sill=.8, chimneys=((-8.0, .02, 1.1), (0, .02, 1.1), (8.0, .02, 1.1)), extra=(('band', .5, 'flat', (.02, .02, .02)), ('sign', 0, 4.0, 2.45, (.05, .10, .06))), seed=722),
 'Inn_British_2': t(size=(16.0, 7.6, 5.2), pitch=50, wall=('brick', .92, 0), upper=(2.8, 'timbered', (1.05, 1.03, .98), 0), roof=PLN, front='W W D W W/w w w w w', back='w d w w/w w w w', left='w/w', right='w/w', storey=2.75, sill=.8, chimneys=((-7.4, .02, 1.2), (3, .02, 1.2)), extra=(('dormer', -3.5, 1.4, 1.1), ('dormer', 3.5, 1.4, 1.1)), seed=723),
 'Inn_Russian_1': t(page=0, size=(17.0, 8.6, 3.5), pitch=40, over=(.8, .6), wall=('logs', .92, 0), gable=('boards', .9), roof=('shingle', .85), front='s s D D s s', back='w d w w', left='s s', right='h w', storey=3.4, chimneys=((-3, .03, 1), (4, .03, 1)), extra=('corners', ('porch', 0, 4.4, 2.0)), seed=724, plinth=('fieldstone', .3)),
 'Inn_Italian_1': t(size=(17.0, 9.0, 6.4), pitch=20, wall=w1(OCR), roof=PNT, front='A A S D S/S S S S S', back='S d S S/S S S S', left='S/S', right='S/S', storey=3.2, chimneys=((-4, .1, .7),), extra=(('porch', .28, 5.0, 2.6),), seed=725),
 'Inn_Spanish_1': t(size=(19.0, 9.0, 3.6), pitch=22, wall=w1(WHT), roof=PNT, front='s s K s s', back='v . K . v', left='v', right='v', storey=3.6, sill=1.1, chimneys=((-6, .1, 1.0),), extra=(('band', .7, 'flat', (.12, .16, .30)), ('leanto', 6.0, 2.6, .3, -1, 'boards', 'pan')), seed=726)}
def chateau(l):                                                          # a small one of the 19th century: broken slate roof, a round tower at two corners
    m = dwelling(l, page=1, size=(19.0, 10.0, 7.4), pitch=66, mansard=(2.8, 28), over=(.3, 0), wall=w1(CRM), roof=SLT, front='S S D S S/S S S S S', back='S S d S S/S S S S S', left='S S/S S', right='S S/S S', storey=3.7, chimneys=((-6, .1, 1.4), (6, .1, 1.4)), extra=(('cornice', (3.5,), 'ashlar', 1.05), ('quoins',), *(('dormer', x, 1.4, 1.7, None, -1, None, 'window6', .6) for x in (-6, -2, 2, 6))), seed=731, plinth=('ashlar', .7))
    def two(q):
        for s in (-1, 1):
            x, y = s * 9.6, -4.6; lathe(q, l, x, y, [(2.3, -1.2), (2.2, .6), (2.2, 9.2)], 12, *CRM, 1.0); lathe(q, l, x, y, [(2.6, 9.1), (1.3, 11.6), (0, 15.2)], 12, *SLT, .5)
            if l < 2: [q.cell((x - .45, y - 2.26, z), (1, 0, 0), (0, 0, 1), .9, 1.6, 'tall') for z in (1.4, 5.0)]
    return plus(m, two, l)
MA = {
 'Manor_French_1': chateau,
 'Manor_British_1': lambda l: hall(l, BRK, SLT, (24.0, 12.0, 9.6), 34, HIP(38), 'W W W D W W W/W W W W W W W/. . . . . . .', 'W W W d W W W/W W W W W W W', 'W W W/W W W', 4.3, (), portico=(6.4, 4, 2.4)),
 'Manor_British_2': t(size=(23.0, 9.6, 7.0), pitch=50, wall=('rubble', 1.03, 0), roof=PLN, front='S S . D . S S/W W . W . W W', back='W W d W W/W W W W W', left='W W/W W', right='W W/W W', storey=3.4, chimneys=((-10.6, .02, 1.6), (0, .1, 1.6), (10.6, .02, 1.6)), extra=(('cross', -8, 4.6, 2.2), ('cross', 0, 4.0, 1.8), ('cross', 8, 4.6, 2.2)), seed=732),
 'Manor_Russian_1': lambda l: hall(l, YLW, RSH, (23.0, 12.0, 6.8), 24, HIP(28), 'T T T D T T T/v v v . v v v', 'T T T d T T T/v v v v v v v', 'T T T/v v v', 4.4, (), portico=(8.6, 6, 2.8), stone='plaster'),
 'Manor_Italian_1': lambda l: hall(l, SIE, PNT, (21.0, 13.0, 9.4), 20, HIP(22), 'S S S A S S S/S S S S S S S/. . . . . . .', 'S S S D S S S/S S S S S S S', 'S S S/S S S', 4.4, (('balcony', 0, 4.3, 3.0),), tower=(0, 5.6, 14.6, 1.7, True)),
 'Manor_Spanish_1': t(size=(24.0, 11.0, 6.6), pitch=22, wall=w1(WHT), roof=PNT, front='S S S K S S S/v v v . v v v', back='v v K v v/v v v v v', left='S S/v v', right='S S/v v', storey=3.8, chimneys=((-7, .1, 1.0), (7, .1, 1.0)), extra=(('band', .7, 'flat', (.42, .24, .07)), ('cornice', (), 'brick', 1.0)), seed=733)}
YB, SB = ('brick', (1.04, .94, .82)), ('brick', (1.02, .90, .84))
BA = {
 'Barracks_British': [longhouse(70, 14, 10.0, 3.3, 23, 3, SB, ('plain', .92), 40, ((-29, 12), (0, 14), (29, 12)), 81, cell='W', ends=HIP(46)), longhouse(48, 13, 7.0, 3.3, 15, 2, SB, ('plain', .90), 40, ((0, 12),), 82, cell='W', ends=HIP(46))],
 'Barracks_Italian': [longhouse(72, 15, 11.4, 3.8, 21, 3, ('plaster', (1.06, .84, .52), 1), PNT, 20, ((-32, 8), (0, 11), (32, 8)), 83, cell='S', ends=HIP(22)), longhouse(46, 14, 7.8, 3.8, 13, 2, ('plaster', (1.02, .72, .50), 1), PNT, 20, ((0, 10),), 84, cell='S', ends=HIP(22))],
 'Barracks_Spanish': [longhouse(70, 15, 11.0, 3.6, 21, 3, ('brick', (1.06, .92, .78), 0), PNT, 22, ((-31, 8), (0, 10), (31, 8)), 85, ends=HIP(24)), longhouse(46, 14, 7.6, 3.7, 13, 2, ('plaster', (1.07, 1.04, .96), 1), PNT, 22, ((0, 10),), 86, ends=HIP(24))]}
def tw_(name):                                                            # where a church has its tower: x, y, width, height
    x = {'Church_British_1': west(16, (8, 6.2, 5.6), False, 5.6) - 2.8, 'Church_British_2': west(16, (8.5, 6.4, 5.6), False, 5.4) - 2.7, 'Church_British_3': west(14, (7, 5.6, 4.2), False, 4.8) - 2.4, 'Church_Spanish_2': west(17, (6.5, 8.4, 9.6), True, 6.2) - 3.1}
    return {'Church_British_1': (x.get(name), 0, 5.6, 17), 'Church_British_2': (x.get(name), 0, 5.4, 14), 'Church_British_3': (x.get(name), 0, 4.8, 11.5), 'Church_Spanish_2': (x.get(name), 0, 6.2, 22), 'Church_Italian_1': (west(20, (6, 8, 8.4), True) + 5.5, 8.2, 4.4, 25),
            'Church_Italian_2': (west(18, (7, 8.4, 9.6), True) + 16, -7.8, 4.0, 19), 'Church_Italian_3': (west(16, (5, 6, 6.0), True) + 13, 6.4, 3.6, 17), 'Church_Spanish_3': (west(17, (6, 7.6, 7.4), True) + 2.2, 7.0, 4.4, 18)}.get(name)
LIVING = CH | ST | TH | SC | IN | MA
def ground_of(m):
    """The floor inside the outer walls, in strips across the house: for every x the nearest wall before and behind the middle line."""
    W = [t for t in m.tri if all(abs(v[1][1]) > .9 for v in t) and min(v[0][2] for v in t) < .7 and max(v[0][2] for v in t) > 1.5]; X = sorted({round(v[0][0], 1) for t in W for v in t}); out = []
    for a, b in zip(X, X[1:]):
        if b - a < .3: continue
        x = (a + b) / 2; Y = [t[0][0][1] for t in W if min(v[0][0] for v in t) <= x <= max(v[0][0] for v in t)]; f, k = [y for y in Y if y < -1.4], [y for y in Y if y > 1.4]
        if f and k: q = (max(f) + .1, min(k) - .1); out.append((a, b, *q)) if not out or out[-1][1] != a or out[-1][2:] != q else out.__setitem__(-1, (out[-1][0], b, *q))
    return out
def fallen(f, name):
    """The same house after a fire: the walls stand with broken tops, without glass, floors or roof."""
    def g(l, memo={}):
        if name not in memo: memo[name] = Shape(f(0))
        s = memo[name]; m = Mesh(memo[name + 'p'] if name + 'p' in memo else f(3).page); m.coarse = l > 1; big = s.big
        with Blind(): tri = f(l).tri
        if name + 'g' not in memo: memo[name + 'g'] = ground_of(f(0))
        if name.startswith('Station'): tri = [t for t in tri if not (max(v[0][1] for v in t) > 4.95 and max(v[0][2] for v in t) > 2.4)]           # the roof over the platform has fallen and been cleared
        G = memo[name + 'g']; ends = (min(q[0] for q in G) - .4, max(q[1] for q in G) + .4) if G else (-99, 99)
        hangs = lambda t: min(v[0][2] for v in t) > 2 and (all(v[0][0] < ends[0] or v[0][0] > ends[1] for v in t) or any(q[0] - .5 <= sum(v[0][0] for v in t) / 3 <= q[1] + .5 and (max(v[0][1] for v in t) < q[2] - .32 or min(v[0][1] for v in t) > q[3] + .32) for q in G))      # eaves with nothing under them
        T = tw_(name); up = []
        if T:                                                           # the tower outlives the nave: two thirds of it, hollow
            x, y, w, h = T; mine = lambda t: abs(sum(v[0][0] for v in t) / 3 - x) < w / 2 + .45 and abs(sum(v[0][1] for v in t) / 3 - y) < w / 2 + .45; q = Mesh(m.page); q.tri = [t for t in tri if mine(t)]; tri = [t for t in tri if not mine(t) and not hangs(t)]; j = jag(sum(map(ord, name)))
            cut(q, lambda p: p[2] - h * (.62 + .10 * math.sin(p[0] * 1.3 + p[1] * 1.7) + .10 * j(p[0], p[1], 0) * (l < 3)), (1.0, 6.0, 7, 30)[l], 1.6, .4); up = [tuple((p, n, uv, (*(c * .72 for c in k[:3]), k[3])) for p, n, uv, k in t) for t in q.tri]
        else: tri = [t for t in tri if not hangs(t)]
        for _ in range(7):
            m.tri = list(tri); ruined(m, l, s, name, sum(map(ord, name))); m.tri = [t for t in m.tri if not all(abs(v[0][2] - .06) < 1e-6 for v in t)] + up
            for a, b, y0, y1 in memo[name + 'g'] if l < 3 else (): m.poly([(a, y0, .06), (b, y0, .06), (b, y1, .06), (a, y1, .06)], 'flat', (.05, .045, .042))
            if m.count() <= (4500, 1500, 300, 60)[l]: break
            s.big *= 1.4
        s.big = big; most = (4500, 1500, 300, 60)[l]
        if l == 3:                                                      # from very far four sooty walls about a dark floor
            w = mats(f(0), name)[0]; m.tri = list(up) if T else []; h = .5 if w == 'logs' else s.eave * .55; G = sorted(memo[name + 'g'], key=lambda q: q[0] - q[1])[:3] or [(-s.a, s.a, -s.b, s.b)]
            for a, b, y0, y1 in G: m.box(a, y0, -.4, b, y1, h, w, .5, top=False, plain=True); m.poly([(a, y0, .06), (b, y0, .06), (b, y1, .06), (a, y1, .06)], 'flat', (.05, .045, .042))
        return trim(m, most)
    return g
from public import MODELS as PUB
OLD = {n: (lambda l, f=f, v=v: f(l) if v is None else f(l, v)) for n, (f, v) in PUB.items() if n.split('_')[0] in ('Station', 'Townhall', 'School', 'Inn', 'Manor', 'Goodsshed', 'Firestation', 'Watermill')}
def ruin_name(n): q = n.rsplit('_', 1); return f'{q[0]}_Ruin_{q[1]}'
MODELS = LIVING | {f'{k}_{i + 1}': f for k, v in BA.items() for i, f in enumerate(v)}
RUINS = {ruin_name(n): fallen(f, n) for n, f in (OLD | LIVING).items()} | {f'{k}_Ruin_{i + 1}': (lambda l, f=f: f(l, True)) for k, v in BA.items() for i, f in enumerate(v)}
def build(only=None): return {n: model(n, [f(l) for l in range(4)], thin=int('_Ruin_' in n), kind='broken' if '_Ruin_' in n and not n.startswith('Barracks') else 'big') for n, f in (MODELS | RUINS).items() if not only or n in only}
if __name__ == '__main__': start(); export('nations', build().values(), 'big')
