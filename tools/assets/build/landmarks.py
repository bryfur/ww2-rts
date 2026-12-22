# Single buildings a player looks for, placed by data/map/landmarks.tsv. x along the main front, the front towards -y, foundations down to -3 m.
# Sources
#  Prudential, Warsaw: S. Bryla, Der Bauingenieur 1934 and Le Genie Civil 9 June 1934: front 33 m on the square, 55 m deep; tower 22 x 16.5 m to 55 m, then 15.5 x 11.5 m to 66.5 m; side wings of six
#    storeys, 5.8 m wide in front; cross wings 12 m wide and 15 m high in the middle, 8 m wide at the back. Aerial mast of 27 m since 1936 (en.wikipedia).
#  Westerplatte, new barracks: S. Kowalski, W. Samol, Przeglad Historyczno-Wojskowy 2024/2, with measured drawings: cross wing 10.8 x 26 m, long wing 30.5 x 11 m, ground floor at 1.3 m, roof at 8.3 m, battlements
#    to 10.1 m, the last 8 m of the long wing and the south end of the cross wing one storey lower (5.9 m).
#  Danzig, Polish post office: photographs of 1939 in the booklet of the IPN (Obroncy Poczty Polskiej): former garrison hospital, dark brick, three rows of round-headed windows and a low attic row, pediment over the
#    middle, hipped roof, railings on brick piers. Guessed: 62 x 15 m, 15.5 m to the eaves.
#  Modlin: municipal register of monuments, Nowy Dwor (cards VII and VIII): plan 1:7500, my tracing of the barracks ring makes 2,180 m (texts say 2,250), some 20 to 25 m deep, two and three storeys, White, Red
#    and Tartar towers, gates. Granary: Jan Jakub Gay 1844, four rows of windows (kajaki-wisla.pl). Guessed: heights, size of the granary (150 x 30 m).
#  Jasna Gora: pl.wikipedia: fortress 130 x 104 m with four corner bastions, basilica in the middle, chapel to the north of it, convent to the west and south; tower 106 m. Guessed: everything else.
#  Royal Castle, Warsaw: en.wikipedia: front 90 m with a tower at each end, Sigismund's Tower 60 m in the middle, five wings round a five-sided court. Guessed: the other wings, 14 m to the eaves.
#  Wawel: general knowledge (four wings round the arcaded court, three towers of the cathedral, golden dome of the Sigismund chapel). Guessed: measures.
#  Poniatowski bridge: pl.wikipedia: 506 m, spans of 32, 55, 68, 80, 68, 58, 58, 38 m, steel arches under the deck, 21.4 m wide, stone piers, turrets. Kierbedz bridge: 474 m, six spans, 17.5 m wide, lattice box
#    with the road inside; the two middle spans since 1916 taller, with curved upper chords.
#  Synagogues: Warsaw, Tlomackie: pl.wikipedia: 64 m long, hall 29 x 33 m, square vestibule 17.5 m, portico of four columns, dome with a crown. Czestochowa, new: portico of four columns with a pediment, low square
#    tower with a dome, limestone. Lodz, great: three-aisled with transept and apse, Romanesque; dome from memory. Wolpa: 24.5 x 20.0 m, three-tiered roof, two-storey corner pavilions at the west, boarded level.
#    Zabludow: 18 m high, larch, corner pavilions. Guessed: heights and what is not named.
#  Wielun, St Michael's: Gothic parish church of the 14th century, destroyed from 1 September 1939 on. Guessed: all measures.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from works import *
from sacred import *
from parts import deck, IRON
from public import clock

def grid(h, side, cols, rows, z0, dz, w, t, cell='tall', far=2, inset=1.0, tint=1.0, skip=()):
    """Many windows cheaply: no frames; from level 2 on each column is one dark strip."""
    if h.l > far: return
    S = h.span(side) - 2 * inset; al = SIDES[side][0]
    for i in range(cols):
        if i in skip: continue
        u = -S / 2 + S * (i + .5) / cols
        if h.l == 2 and rows > 2: a, b = h.at(side, u - w / 2, z0, .08), h.at(side, u + w / 2, z0, .08); T = z0 + dz * (rows - 1) + t; h.m.poly([a, b, (*b[:2], T), (*a[:2], T)], 'flat', (.16, .15, .135)); continue
        for j in range(rows): h.m.cell(h.at(side, u - w / 2, z0 + dz * j, .05), al, (0, 0, 1), w, t, cell, tint)
def block(m, l, x0, y0, x1, y1, z, wall, a=1.0, z0=-3.0, top='felt'):
    """A plain block; returns it as a House for windows."""
    h = House(m, l, x1 - x0, y1 - y0, z, wall[0], wall[1], a, (x0 + x1) / 2, (y0 + y1) / 2, base=z0); h.walls(z0=z0 if z0 > -2 else None)
    if top: m.poly([(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], top, 1.0, .5 if top != 'felt' else 0, (1, 0, 0), plain=l > 2)
    return h
def wing(m, l, p, q, D, H, wall, roof, pitch=42, ends=('gable', 'gable'), rows=2, z0=1.4, dz=4.2, axis=3.6, cell='tall', w=1.15, t=2.0, sides='fb', over=.4, a=1.0, trim='plaster', add=None):
    """A long building from p to q (its middle line); the front is on the right hand of the way."""
    L = math.dist(p, q); s = Mesh(m.page); h = House(s, l, L, D, H, wall[0], wall[1], a, base=-3.0); R = Roof(L, D, H, pitch, ends, over, .1, .10); h.walls(roof=R); R.crisp(s, *roof, l); n = max(1, round(L / axis))
    for k in sides: grid(h, k, n if k in 'fb' else max(1, round(D / axis)), rows, z0, dz, w, t, cell)
    if trim: cornice(h, R, l, None, (), trim, 1.06, .15, .35)
    if add: add(s, h, R)
    m.put(s, math.atan2(q[1] - p[1], q[0] - p[0]), ((p[0] + q[0]) / 2, (p[1] + q[1]) / 2, 0)); return R
def tower_(m, l, x, y, stages, wall, a=1.0, trim=('ashlar', 1.05), win='arch'):
    """Square stages set back one above the other: [(side, top) ...]."""
    z = -3.0
    for i, (w, t) in enumerate(stages):
        h = House(m, l, w, w, t, wall[0], wall[1], a, x, y, base=z); h.walls(z0=z if i else None); h.l = l
        if l == 2: m.poly([(x - w / 2, y - w / 2, t), (x + w / 2, y - w / 2, t), (x + w / 2, y + w / 2, t), (x - w / 2, y + w / 2, t)], trim[0], .9)
        if l < 2: m.box(x - w / 2 - .25, y - w / 2 - .25, t - .5, x + w / 2 + .25, y + w / 2 + .25, t, *trim, bottom=True)
        lo = max(z, 0); [h.cell(s, 0, lo + (t - lo) * .42, w * .20, min(4.2, (t - lo) * .36), win, 2, .05) for s in 'fblr']; z = t
    return z
def finish_(m, l): m.shadow(rays=24 if l < 2 else 10, reach=5.0); return m

def prudential(l):
    m = Mesh(1); m.coarse = l > 1; S, T = ('ashlar', (1.02, .98, .90)), ('ashlar', (1.05, 1.02, .95)); H6 = 22.5
    for x0, x1 in ((-16.8, -11.0), (11.0, 16.8)): h = block(m, l, x0, -27.5, x1, 27.5, H6, S); grid(h, 'f', 2, 6, 1.6, 3.6, 1.5, 1.9, 'window6'); grid(h, 'l' if x0 < 0 else 'r', 15, 6, 1.6, 3.6, 1.5, 1.9, 'window6'); grid(h, 'b', 2, 6, 1.6, 3.6, 1.5, 1.9, 'window6'); grid(h, 'r' if x0 < 0 else 'l', 11, 4, 8.8, 3.6, 1.5, 1.9, 'window6', 1)
    c = block(m, l, -11, 4.0, 11, 16.0, 15.0, S); h = block(m, l, -11, 19.5, 11, 27.5, H6, S); grid(h, 'b', 7, 6, 1.6, 3.6, 1.5, 1.9, 'window6'); m.poly([(-11, -11, 5.0), (11, -11, 5.0), (11, 4, 5.0), (-11, 4, 5.0)], 'flat', (.12, .15, .15))      # the glazed hall behind the tower
    t = block(m, l, -11, -27.5, 11, -11, 55.0, T)
    for s, n in (('f', 7), ('b', 7), ('l', 4), ('r', 4)): grid(t, s, n, 14, 6.0, 3.45, 1.35, 2.0, 'window6', inset=1.2)
    if l < 2:                                                           # flat piers between the windows give the tower its lines
        for s, n in (('f', 7), ('b', 7), ('l', 4), ('r', 4)):
            Q = t.span(s) - 2.4; al, o = SIDES[s]
            for i in range(n + 1): u = -Q / 2 + Q * i / n; a, b = t.at(s, u - .38, 0, 0), t.at(s, u + .38, 0, .32); m.box(min(a[0], b[0]), min(a[1], b[1]), 5.0 if s == 'f' else (H6 if s in 'lr' else 15), max(a[0], b[0]), max(a[1], b[1]), 55.4, *T)
        [t.cell('f', u, .1, 3.4, 4.4, 'shop', 1) for u in (-7.4, -2.5, 2.5, 7.4)]
    u = block(m, l, -7.75, -25.0, 7.75, -13.5, 66.5, T, z0=54.9)
    for s, n in (('f', 5), ('b', 5), ('l', 3), ('r', 3)): grid(u, s, n, 3, 56.3, 3.4, 1.3, 1.9, 'window6', inset=1.0)
    if l < 3: m.pole((0, -19.2, 66.4), (0, -19.2, 93.5), .45, .10, 6 if l < 2 else 4, 'flat', (.25, .10, .08), cap=False)
    if l < 2: [m.beam((sx * 6, -19.2 + sy * 4.5, 66.5), (0, -19.2, 82), .05, .05, 'flat', .05, ends=False) for sx in (-1, 1) for sy in (-1, 1)]
    return finish_(m, l)

def westerplatte(l):
    """Cross wing at the left (x -20.5 to -9.7), long wing to the right; the entrance in the corner between them, in front."""
    m = Mesh(1); m.coarse = l > 1; W = ('plaster', (1.02, .99, .90)); z = 8.3
    a = block(m, l, -20.5, -7.0, -9.7, 9.5, z, W); b = block(m, l, -9.7, -5.5, 13.0, 5.5, z, W); c = block(m, l, 13.0, -5.5, 21.0, 5.5, 5.9, W); d = block(m, l, -20.5, -16.5, -9.7, -7.0, 5.9, W); T = lambda h, s, n, r=2: (grid(h, s, n, r, 2.1, 3.6, 1.5, 1.45, 'window6'), grid(h, s, n, 1, .25, 1, 1.5, .75, 'stable', 1))
    T(a, 'l', 4), T(a, 'b', 3), T(a, 'r', 1), T(b, 'f', 6), T(b, 'b', 6), T(c, 'f', 2, 1), T(c, 'b', 2, 1), T(c, 'r', 2, 1), T(d, 'l', 2, 1), T(d, 'r', 2, 1), T(d, 'f', 2, 1)
    P = [(-20.5, -7.0), (-9.7, -7.0), (-9.7, -5.5), (13.0, -5.5), (13.0, 5.5), (-9.7, 5.5), (-9.7, 9.5), (-20.5, 9.5)]                                                 # battlements in the Polish Renaissance manner
    for (x0, y0), (x1, y1) in zip(P, P[1:] + P[:1]):
        L = math.hypot(x1 - x0, y1 - y0); d_ = ((x1 - x0) / L, (y1 - y0) / L); n = (-d_[1], d_[0]); q = lambda u, v, zz: (x0 + d_[0] * u + n[0] * v, y0 + d_[1] * u + n[1] * v, zz)
        k = max(1, round(L / 2.7)); S = [(L * i / k, 1.75) for i in range(k + 1)]; top = [w for i in range(k) for w in ((L * i / k, z + 1.8), (L * (i + .22) / k, z + 1.15), (L * (i + .5) / k, z + 1.42), (L * (i + .78) / k, z + 1.15))] + [(L, z + 1.8)]
        if l > 0: top = [(0, z + 1.45), (L, z + 1.45)]
        for (u0, t0), (u1, t1) in zip(top, top[1:]):
            m.poly([q(u0, 0, z), q(u1, 0, z), q(u1, 0, t1), q(u0, 0, t0)], *W, 1.0) if l < 3 else None; m.poly([q(u1, .3, z), q(u0, .3, z), q(u0, .3, t0), q(u1, .3, t1)], W[0], dim(W[1], .9), 1.0) if l < 3 else None
            if l < 2: m.poly([q(u0, 0, t0), q(u1, 0, t1), q(u1, .3, t1), q(u0, .3, t0)], *W, 1.0, n=(0, 0, 1))
    if l < 2:
        for h in (c, d): x0, x1, y0, y1 = h.cx - h.L / 2, h.cx + h.L / 2, h.cy - h.D / 2, h.cy + h.D / 2; [m.box(*e, W[0], W[1], 1.0) for e in ((x0, y0, 5.9, x1, y0 + .25, 6.7), (x0, y1 - .25, 5.9, x1, y1, 6.7), (x0 if h is d else x1 - .25, y0, 5.9, x0 + .25 if h is d else x1, y1, 6.7))]
        b.cell('f', -9.6, 1.35, 1.9, 2.5, 'doorp', 1); [m.box(-9.7, -5.5 - .4 * (i + 1), -.5, -5.6, -5.5 - .4 * i, 1.25 - .3 * i, 'ashlar', 1.0) for i in range(4)]; m.box(-19.0, 1.0, z, -17.4, 2.6, z + 1.2, *W, top='felt'); [m.box(x - .28, -5.72, 0, x + .28, -5.5, z, 'ashlar', 1.05, top=False) for x in (-1.6, 6.2, 12.8)]
        m.pole((-8.9, -7.4, 0), (-8.9, -7.4, 12.5), .06, .04, 5, 'flat', (.6, .6, .58)); m.poly([(-8.9, -7.4, 11.4), (-7.3, -7.6, 11.4), (-7.3, -7.6, 12.4), (-8.9, -7.4, 12.4)], 'flat', (.75, .74, .72)); m.poly([(-8.9, -7.4, 11.4), (-7.3, -7.6, 11.4), (-7.3, -7.6, 11.9), (-8.9, -7.4, 11.9)], 'flat', (.55, .03, .05), n=(-.12, -1, 0)) if l == 0 else None
    return finish_(m, l)
def guardhouse(l):                                                      # one of the four guardhouses: ground floor quarters over a concrete firing cellar
    m = Mesh(1); h = House(m, l, 8.4, 6.6, 4.0, 'plaster', (1.0, .96, .86), 1.0, base=-3.0); R = Roof(8.4, 6.6, 4.0, 40, (('hip', 40),) * 2, .55, .55, .08); h.walls(); R.crisp(m, 'pan', .92, l); m.box(-4.35, -3.45, -3, 4.35, 3.45, 1.3, 'plaster', (.55, .54, .50), plain=l > 2)
    grid(h, 'f', 3, 1, 2.0, 1, 1.1, 1.3, 'window6', skip=(1,)); grid(h, 'b', 3, 1, 2.0, 1, 1.1, 1.3, 'window6'); [grid(h, s, 2, 1, 2.0, 1, 1.1, 1.3, 'window6') for s in 'lr']; h.cell('f', 0, 1.35, 1.0, 2.0, 'doorp', 2); [m.poly([(x - .4, y0, .55), (x + .4, y0, .55), (x + .4, y0, .8), (x - .4, y0, .8)][::sg], 'flat', .005) for x in (-2.8, 2.8) for y0, sg in ((-3.47, 1), (3.47, -1))] if l < 2 else None
    chimney(m, l, 1.0, 0, 6.0, 7.8); m.box(-.9, -4.6, -.5, .9, -3.45, 1.3, 'ashlar', .9) if l < 2 else None; return finish_(m, l)

def postoffice(l):
    m = Mesh(1); W = ('brick', (.56, .52, .50)); L, D, H = 62.0, 15.0, 15.5; h = House(m, l, L, D, H, *W, 0, base=-3.0); R = Roof(L, D, H, 31, (('hip', 31),) * 2, .6, .6, .10); h.walls(); R.crisp(m, 'pan', (.62, .66, .68), l)
    for s, n in (('f', 17), ('b', 17), ('l', 4), ('r', 4)):
        sk = (7, 8, 9) if s == 'f' else (); [grid(h, s, n, 1, z, 1, 1.25, 2.5, 'arch', 2, 1.6, skip=sk) for z in (1.6, 5.6, 9.5)]; grid(h, s, n, 1, 13.3, 1, 1.0, 1.1, 'window6', 2, 1.6, skip=sk)
    if l < 3:                                                           # the middle bay stands forward under a pediment
        m.box(-5.6, -D / 2 - .7, -3, 5.6, -D / 2, H, *W, top=False); [m.cell((u - .75, -D / 2 - .75, z), (1, 0, 0), (0, 0, 1), 1.5, 2.9, 'arch') for u in (-3.2, 0, 3.2) for z in (5.4, 9.4)]; m.cell((-1.1, -D / 2 - .75, .1), (1, 0, 0), (0, 0, 1), 2.2, 3.4, 'gated'); m.poly([(-6.2, -D / 2 - .72, H - .1), (6.2, -D / 2 - .72, H - .1), (0, -D / 2 - .72, H + 3.2)], *W)
        for a, b, s in ((-6.6, 0, 1), (0, 6.6, -1)): za, zb = (H - .15, H + 3.45) if s > 0 else (H + 3.45, H - .15); m.poly([(a, -D / 2 - 1.1, za), (b, -D / 2 - 1.1, zb), (b, -D / 2 + 5.5, zb), (a, -D / 2 + 5.5, za)], 'pan', .72, .5, (0, 1, 0))
    cornice(h, R, l, None, (4.8, 8.8, 12.7), 'brick', .55, .12, .3, 'fblr'); [chimney(m, l, x, y, R.under(x, y) - .4, R.ridge + 1.6, 1.0, .8, 'brick', .75) for x, y in ((-24, 1.5), (-13, -1.5), (-6, 1.5), (7, 1.5), (15, -1.5), (25, 1.5))]
    if l < 2:
        for i in range(17): x = -34 + 4.25 * i; m.box(x - .42, -D / 2 - 8.4, -.5, x + .42, -D / 2 - 7.6, 2.4, *W, top='ashlar'); m.box(x + .42, -D / 2 - 8.05, .5, x + 3.83, -D / 2 - 7.95, 1.9, 'flat', (.03, .03, .03), top=False) if i < 16 and l == 1 else None
        if l == 0: [m.box(-34 + 4.25 * i + .5 + .24 * k, -D / 2 - 8.02, .1, -34 + 4.25 * i + .53 + .24 * k, -D / 2 - 7.98, 2.0, 'flat', (.03, .03, .03), top=False) for i in range(16) for k in range(14)]
    return finish_(m, l)

def modlin(l, v=0):
    """0: 50 m of the barracks ring, two storeys on the court (-y), outer wall with loopholes; 1: a piece with three storeys; 2: a gate; 3: the Tartar tower; 4: the granary on the point."""
    m = Mesh(1); m.coarse = l > 1; W = ('plaster', (1.0, .95, .82)); L = 50.2
    if v in (0, 1, 2):
        H = [9.6, 13.6, 9.6][v]; h = House(m, l, L, 20.0, H, *W, 1.0, base=-3.0); R = Roof(L, 20.0, H, 14, ('gable', 'gable'), .3, 0, .10); h.walls(roof=R); R.crisp(m, 'sheet', (.80, .72, .68), l); n = 2 + (v == 1); sk = (6, 7) if v == 2 else ()
        for i in range(n): grid(h, 'f', 14, 1, 1.4 + 4.2 * i, 1, 1.5, 2.3, 'arch', 2, .6, skip=sk if i == 0 else ()); grid(h, 'b', 14, 1, 2.2 + 4.2 * i, 1, .9, 1.3, 'window4', 2, .6, skip=sk if i == 0 else ())
        cornice(h, R, l, None, [4.9 + 4.2 * i for i in range(n - 1)], 'plaster', 1.05, .14, .35)
        if v == 2: [m.box(-5.2, y0, -3, 5.2, y1, H + 1.6, 'plaster', 1.06, 1.0, top='ashlar') for y0, y1 in ((-10.7, -10.0), (10.0, 10.7))] if l < 3 else None; [m.cell((s * u + s * -1.6, s * -10.75, 0), (s, 0, 0), (0, 0, 1), 3.2, 4.8, 'dark') for s in (1, -1) for u in (-2.4, 2.4)] if l < 3 else None
        if l < 2: [chimney(m, l, x, 2.0, H, H + 4.2, 1.2, .7) for x in (-18, -6, 6, 18)]
    elif v == 3:
        a = block(m, l, -9, -9, 9, 9, 15.0, W); [grid(a, s, 4, 3, 1.4, 4.3, 1.4, 2.3, 'arch') for s in 'fblr']; b = block(m, l, -6, -6, 6, 6, 27.0, ('brick', (.95, .9, .85)), 0, z0=14.9); [grid(b, s, 3, 2, 17, 4.6, 1.4, 2.6, 'arch') for s in 'fblr']; R = Roof(12, 12, 27, 18, (('hip', 18),) * 2, .4, .4, .1); R.crisp(m, 'sheet', .8, l)
        if l < 2: [m.box(-9 + 1.8 * i, s * 9 - .3, 15, -9 + 1.8 * i + 1.0, s * 9 + .3, 16.3, *W) for i in range(10) for s in (-.97, .97)]; [m.box(s * 9 - .3, -9 + 1.8 * i, 15, s * 9 + .3, -9 + 1.8 * i + 1.0, 16.3, *W) for i in range(10) for s in (-.97, .97)]
    else:
        L, D, H = 150.0, 30.0, 19.0; h = House(m, l, L, D, H, 'plaster', (1.02, .97, .86), 1.0, base=-3.0); R = Roof(L, D, H, 24, (('hip', 24),) * 2, .5, .5, .1); h.walls(); R.crisp(m, 'sheet', .82, l)
        for s, n in (('f', 25), ('b', 25), ('l', 5), ('r', 5)): [grid(h, s, n, 1, z, 1, 2.2, 3.0, 'arch', 2, 1.5) for z in (1.4, 5.8, 10.2)]; grid(h, s, n, 1, 14.6, 1, 2.2, 1.6, 'shop', 2, 1.5)
        for x in (-62, 0, 62): p = House(m, l, 22, D + 4, H + 1.5, 'plaster', (1.04, 1.0, .9), 1.0, x, 0, base=-3.0); Q = Roof(22, D + 4, H + 1.5, 24, ('gable', 'gable'), .3, .3, .1, x, 0); p.walls('fb'); p.walls('lr', z0=H - .5); Q.crisp(m, 'sheet', .82, l); [grid(p, s, 4, 3, 1.6, 5.2, 2.4, 3.8, 'arch', 2, 1.5) for s in 'fb']
        cornice(h, R, l, None, (5.0,), 'ashlar', 1.0, .2, .5)
    return finish_(m, l)

def jasnagora(l):
    """The front (-y) is the south, where the gates are; the fortress 130 x 104 m."""
    m = Mesh(1); m.coarse = l > 1; a, b, z = 65.0, 52.0, 7.0; e = 15.0; WALL, P_ = ('brick', (.92, .86, .80)), ('plaster', (1.05, 1.0, .86))
    P = []                                                              # walls with a pointed bastion at each corner
    for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
        q = [(sx * (a - 16), sy * b), (sx * (a - 10), sy * (b + e * .75)), (sx * (a + e), sy * (b + e)), (sx * (a + e * .75), sy * (b - 10)), (sx * a, sy * (b - 16))]; P += q[::-1] if sx * sy > 0 else q
    c = [(x * .80, y * .76) for x, y in P]
    for i in range(len(P)):
        j = (i + 1) % len(P); A, B, C, D = P[i], P[j], c[j], c[i]; m.poly([(*(A[0] * 1.02, A[1] * 1.02), -3), (*(B[0] * 1.02, B[1] * 1.02), -3), (*B, z), (*A, z)], *WALL, plain=l > 2); m.poly([(*A, z - 1.2), (*B, z - 1.2), (*C, z - 1.2), (*D, z - 1.2)], 'dirt', (.66, .78, .42), plain=l > 2); m.poly([(*C, z - 1.2), (*D, z - 1.2), (*D, 0), (*C, 0)][::-1], *WALL, plain=l > 2)
        if l < 2: t = lambda p: (p[0] * .985, p[1] * .985); m.poly([(*A, z), (*B, z), (*t(B), z), (*t(A), z)], 'ashlar', 1.0); m.poly([(*t(B), z - 1.2), (*t(A), z - 1.2), (*t(A), z), (*t(B), z)], *WALL)
    rf, W = ('pan', .86), P_
    N = House(m, l, 46, 11.0, 23.0, *W, 1.0, -4, 6, base=-1.5); R = Roof(46, 11.0, 23.0, 52, ('gable', ('hip', 60)), .4, .3, .1, -4, 6); N.walls(roof=R); R.crisp(m, 'sheet', (.55, .82, .66), l)                               # the basilica, choir to the east
    A = House(m, l, 34, 21.0, 13.0, *W, 1.0, -9, 6, base=-1.5); A.walls(); [m.poly(q if s < 0 else q[::-1], 'sheet', (.55, .82, .66), .5, (1, 0, 0), plain=l > 2) for s in (-1, 1) for q in ([(-26, 6 + s * 10.9, 12.8), (8, 6 + s * 10.9, 12.8), (8, 6 + s * 5.5, 17.0), (-26, 6 + s * 5.5, 17.0)],)]; grid(A, 'f', 7, 1, 3.5, 1, 1.8, 5.5, 'arch'); grid(N, 'f', 9, 1, 17.8, 1, 1.5, 3.4, 'arch'); grid(N, 'b', 9, 1, 17.8, 1, 1.5, 3.4, 'arch')
    drum_dome(m, l, 2.0, 6 - 13.5, 3.4, 10.0, 3.0, *W, 'sheet', (.55, .82, .66), n=8, east=False) if l < 3 else None; block(m, l, -2.2, -11.5, 6.2, -4.5, 10.0, W)                                                                # domed vestibule to the south
    R2 = wing(m, l, (-6, 25), (28, 25), 15.0, 14.0, W, rf, 45, rows=2, z0=3, dz=5.5, cell='arch', w=1.5, t=3.4)                                                                                                                  # chapel of the picture, north of the church
    for p, q, d, h, n in (((-50, -34), (-50, 36), 12, 14, 3), ((-50, 34), (-14, 34), 12, 14, 3), ((-44, -30), (-8, -30), 12, 14, 3), ((-22, -28), (-22, -6), 11, 14, 3), ((18, -30), (48, -30), 12, 12, 2), ((48, -30), (48, 20), 11, 11, 2)): wing(m, l, p, q, d, h, W, rf, 44, (('hip', 44),) * 2, n, 1.4, 4.2)
    y = 6; x = -33.0; t = tower_(m, l, x, y, [(13.0, 36.0), (11.0, 52.0), (9.2, 66.0)], ('plaster', (1.03, 1.0, .92)))                                                                                                                # the tower, at the west end
    if l < 2: k = House(m, l, 9.2, 9.2, 66, *W, 1.0, x, y); [clock(m, k, s, 63.2) for s in 'fblr']; [lathe(m, l, x + sx * 5.6, y + sy * 5.6, [(.7, 52.0), (.8, 54.0), (.3, 56.0), (0, 57.5)], 6, 'ashlar', 1.0) for sx in (-1, 1) for sy in (-1, 1)]
    lathe(m, l, x, y, [(4.0, 66.0), (4.0, 74.0)], 8, 'plaster', 1.03, 1.0, math.pi / 8, False); lathe(m, l, x, y, [(4.9, 74.0), (4.7, 76.5), (3.0, 79.5), (2.1, 81.0), (2.1, 85.5), (2.9, 86.0), (2.4, 88.0), (1.1, 90.5), (.55, 95.0), (.12, 104.0)], 8, 'sheet', (.50, .80, .64), .5, math.pi / 8, False); top_cross(m, l, x, y, 104.0, 2.2)
    if l < 3: gx = 8.0; g = block(m, l, gx - 7, -b - 5, gx + 7, -b + 5, 9.0, ('ashlar', 1.0)); [g.cell(s, 0, .1, 4.2, 5.6, 'dark', 2) for s in 'fb']; g = block(m, l, gx - 5, -b - 34, gx + 5, -b - 29, 9.0, ('ashlar', 1.02)); [g.cell(s, 0, .1, 4.2, 5.8, 'dark', 2) for s in 'fb']; m.poly([(gx - 5.6, -b - 34.4, 9.0), (gx + 5.6, -b - 34.4, 9.0), (gx, -b - 34.4, 12.2)], 'ashlar', 1.0)      # gates, the Lubomirski gate outermost
    return finish_(m, l)

def royalcastle(l):
    """The front (-y) looks west on the Castle Square; behind it four more wings round a five-sided court, the last to the Vistula."""
    m = Mesh(1); W, rf = ('plaster', (1.02, .86, .74)), ('pan', .88); K = [(-45, 6), (45, 6), (50, 70), (6, 100), (-45, 78)]
    for i, (p, q) in enumerate(zip(K, K[1:] + K[:1])): wing(m, l, p, q, 12.0 if i else 13.0, 14.5, W, rf, 46, (('hip', 60),) * 2, 3, 1.6, 4.4, 4.4, 'tall', 1.25, [2.2, 2.2, 2.2, 2.2, 2.2][i])
    for x in (-45, 45): t = tower_(m, l, x, 6, [(8.6, 19.5)], W); lathe(m, l, x, 6, [(p * 4.7, t + q * 3.0) for p, q in HELM], 8, 'sheet', (.55, .82, .66), .5, math.pi / 8, False)
    t = tower_(m, l, 0, 3.0, [(9.4, 28.0), (8.2, 40.0)], W)                                                                                                                                                                         # Sigismund's Tower, 60 m
    if l < 2: k = House(m, l, 8.2, 8.2, 40, *W, 1.0, 0, 3.0); [clock(m, k, s, 37.0) for s in 'fblr']; [m.box(sx * 4.3 - .4, 3.0 + sy * 4.3 - .4, 28.0, sx * 4.3 + .4, 3.0 + sy * 4.3 + .4, 30.5, 'ashlar', 1.05) for sx in (-1, 1) for sy in (-1, 1)]
    lathe(m, l, 0, 3.0, [(4.6, 40.0), (4.0, 42.0), (4.2, 44.0), (3.0, 46.5), (1.9, 47.5), (1.9, 51.0), (2.5, 51.4), (1.8, 53.5), (.5, 56.0), (.1, 60.0)], 8, 'sheet', (.55, .82, .66), .5, math.pi / 8, False)
    if l < 3: h = block(m, l, -4, -1.2, 4, .4, 8.0, ('ashlar', 1.0)); h.cell('f', 0, .1, 3.4, 5.2, 'dark', 2)
    if l < 2:                                                           # three dormered gables of the river front
        for u in (.2, .5, .8): x = 50 + (6 - 50) * u; y = 70 + 30 * u; s = Mesh(1); q = House(s, l, 13.0, 2.0, 17.5, *W, 1.0, base=0); q.walls(); grid(q, 'b', 3, 3, 1.6, 4.4, 1.5, 2.6, 'arch'); s.poly([(6.9, 1.02, 17.4), (-6.9, 1.02, 17.4), (0, 1.02, 20.6)], *W, 1.0); m.put(s, math.atan2(30, -44) + math.pi, (x + 3.4, y + 5.0, 0))
    return finish_(m, l)

def wawelcastle(l):                                                     # front -y is the south; court of 38 x 36 m with arcades
    m = Mesh(1); W, rf = ('plaster', (1.0, .97, .88)), ('pan', .84); a, b = 34.0, 32.0
    for p, q in (((-a, -b), (a, -b)), ((a, -b), (a + 3, b)), ((a + 3, b), (-a, b)), ((-a, b), (-a, -b))): wing(m, l, p, q, 14.0, 20.0, W, rf, 50, (('hip', 62),) * 2, 3, 2.0, 6.0, 5.0, 'tall', 1.5, 2.8)
    if l < 2:                                                           # arcades: two rows of arches and a tall row of slender columns
        for (x0, y0, x1, y1) in ((-a + 7, b - 7.2, a - 7, b - 7.2), (-a + 7.2, -b + 7, -a + 7.2, b - 7), (a - 5.7, b - 7, a - 7.0, -b + 7)):
            n = 9; [m.pole((x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, 0), (x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, 18.8), .35, .25, 6 if l == 0 else 4, 'ashlar', 1.05, cap=False) for i in range(n + 1)]
            for z in (5.6, 11.0): m.beam((x0, y0, z), (x1, y1, z), .7, .8, 'ashlar', 1.0)
    for x, y, w, h, top in ((-a + 1, b + 3, 11, 30, 'helm'), (a + 4, b + 2, 12, 31, 'helm'), (a + 8, -4, 9, 25, 'hip'), (a + 9, 14, 10, 27, 'hip')):
        t = tower_(m, l, x, y, [(w, h)], ('brick' if top == 'hip' else 'plaster', (.95, .9, .85) if top == 'hip' else (1.0, .97, .88)))
        if top == 'helm': lathe(m, l, x, y, [(p * w * .54, h + q * 4.4) for p, q in HELM], 8, 'sheet', (.50, .78, .64), .5, math.pi / 8, False)
        else: spire(m, l, x, y, w / 2, h, h + 7.5, 'pan', .84, 4)
    return finish_(m, l)
def wawelcathedral(l):                                                  # choir to +x (east); front towards -y is the south side with the golden chapel
    m = church(l, wall=('ashlar', (1.05, 1.0, .92)), roof=('sheet', (.55, .80, .66)), nave=(34, 9.6, 19.0), pitch=54, aisles=(6.0, 9.5), chancel=(18, 10.0, 18.0), apse_=False, win=('pointed', 1.5, 6.0), buttresses=1, turret=5.5); W = ('brick', (.98, .92, .86))
    t = tower_(m, l, -10, 17, [(9.0, 34.0), (8.4, 45.0)], W, 0); lathe(m, l, -10, 17, [(p * 4.9, t + q * 6.6) for p, q in HELM], 8, 'sheet', (.22, .23, .24), .5, math.pi / 8, False)                                                    # Clock Tower
    t = tower_(m, l, 6, 18, [(12.0, 28.0), (11.0, 38.0)], W, 0); spire(m, l, 6, 18, 5.5, t, t + 13, 'sheet', (.55, .80, .66), 8)                                                                                                        # Sigismund's bell tower
    t = tower_(m, l, -14, -15, [(8.6, 25.0)], W, 0); lathe(m, l, -14, -15, [(p * 4.9, t + q * 3.6) for p, q in HELM], 8, 'sheet', (.55, .80, .66), .5, math.pi / 8, False)                                                                # tower of the silver bells
    for x, gold in ((-3, 1), (-11.5, 0)):
        q = block(m, l, x - 4, -20.5, x + 4, -12, 12.5, ('ashlar', 1.05)); col = (1.3, 1.02, .30) if gold else (.55, .80, .66); lathe(m, l, x, -16.2, [(3.4, 12.5), (3.4, 15.5)], 12, 'ashlar', 1.05); lathe(m, l, x, -16.2, [(3.6, 15.5), (3.4, 17.3), (2.4, 19.2), (.9, 20.2), (.9, 21.8), (0, 22.8)], 12, 'sheet' if not gold else 'flat', col if not gold else (.62, .42, .08), .5)
    return m

def portico(m, l, y, w, h, z0=1.6, deep=4.0, n=4, wall=('ashlar', 1.05), roof=('sheet', .9)):
    """Columns with a pediment in front of a wall at y (looking to -y)."""
    if l < 3: [m.pole((-w / 2 + .8 + (w - 1.6) * i / (n - 1), y - deep + .8, z0), (-w / 2 + .8 + (w - 1.6) * i / (n - 1), y - deep + .8, h), .62, .52, (12, 8, 5)[l], *wall, cap=False) for i in range(n)]
    m.box(-w / 2, y - deep, -3, w / 2, y, z0, 'ashlar', .95, plain=l > 2); m.box(-w / 2, y - deep, h, w / 2, y, h + 1.5, *wall, bottom=True, plain=l > 2); t = w * .15
    m.poly([(-w / 2 - .2, y - deep, h + 1.5), (w / 2 + .2, y - deep, h + 1.5), (0, y - deep, h + 1.5 + t)], *wall, plain=l > 2)
    for a, b, za, zb in ((-w / 2 - .4, 0, h + 1.45, h + 1.6 + t), (0, w / 2 + .4, h + 1.6 + t, h + 1.45)): m.poly([(a, y - deep - .3, za), (b, y - deep - .3, zb), (b, y + 3, zb), (a, y + 3, za)], *roof, .5, (0, 1, 0), plain=l > 2)
    if l < 2: [m.box(-w / 2 + .3 * i, y - deep - .4 * (4 - i), -.5, w / 2 - .3 * i, y - deep - .4 * (3 - i), .4 * i + .4, 'ashlar', 1.0) for i in range(4)]
def great_synagogue(l, v=0):
    """0: Warsaw, Tlomackie (1878). 1: Czestochowa, New Synagogue. 2: Lodz, Spacerowa. The entrance towards -y."""
    m = Mesh(1); m.coarse = l > 1; Z = ('sheet', (.55, .80, .66))
    if v == 0:
        W = ('ashlar', (1.05, 1.0, .90)); A = House(m, l, 29.0, 38.0, 17.0, *W, 0, 0, 13, base=-3.0); s = Mesh(1); R = Roof(38.0, 29.0, 17.0, 26, (('hip', 26),) * 2, .5, .5, .1); A.walls(); R.crisp(s, *Z, l); m.put(s, math.pi / 2, (0, 13, 0)); [grid(A, k, 7, 1, 7.4, 1, 1.9, 6.4, 'arch') for k in 'lr']; [grid(A, k, 7, 1, 2.2, 1, 1.5, 2.6, 'arch') for k in 'lr']
        V = block(m, l, -8.75, -23.5, 8.75, -6.0, 20.0, W, 0); [grid(V, k, 3, 1, 8.0, 1, 1.8, 5.0, 'arch') for k in 'lrf']; portico(m, l, -23.5, 16.0, 11.5, 1.8, 5.0); lathe(m, l, 0, -14.8, [(7.6, 20.0), (7.6, 24.5)], 16, 'ashlar', 1.05); [m.cell((7.65 * math.cos(a) + math.sin(a) * .7, -14.8 + 7.65 * math.sin(a) - math.cos(a) * .7, 20.8), (-math.sin(a), math.cos(a), 0), (0, 0, 1), 1.4, 3.0, 'arch') for a in np.arange(0, 6.2, .785)] if l < 2 else None
        lathe(m, l, 0, -14.8, [(8.2, 24.5), (7.9, 27.5), (6.2, 30.6), (3.4, 32.6), (2.2, 33.0), (2.4, 35.0), (1.0, 36.6), (0, 37.4)], 16, *Z, .5)
        for sx in (-1, 1): q = block(m, l, sx * 11.6 - 3.0, -9.5, sx * 11.6 + 3.0, -6.0, 13.0, W, 0)
        e = Mesh(1); apse(e, l, 0, 0, 7.0, 13.0, Z[0], W[0], W[1], Z[1], 4.0, 6, 'arch'); m.put(e, math.pi / 2, (0, 32, 0))
    elif v == 1:
        W = ('ashlar', (1.10, 1.07, 1.0)); A = House(m, l, 20.0, 30.0, 12.0, *W, 0, 0, 7, base=-3.0); s = Mesh(1); R = Roof(30.0, 20.0, 12.0, 24, ('gable', 'gable'), .4, .3, .1); A.walls('lr'); q = House(s, l, 30.0, 20.0, 12.0, *W, 0, base=-3.0); q.walls('lr', roof=R); R.crisp(s, *Z, l); m.put(s, math.pi / 2, (0, 7, 0)); [grid(A, k, 6, 1, 4.2, 1, 1.7, 5.2, 'arch') for k in 'lr']
        portico(m, l, -8.0, 14.0, 9.0, 1.4, 4.2); t = tower_(m, l, 0, -2.5, [(9.0, 20.5)], W, 0); lathe(m, l, 0, -2.5, [(4.3, t), (4.5, t + 1.6), (3.9, t + 3.8), (2.2, t + 5.4), (.5, t + 6.2), (.1, t + 8.0)], 12, *Z, .5)
    else:
        W = ('brick', (1.05, .98, .88)); s = church(l, wall=W, roof=('slate', .95), nave=(26, 11.0, 17.0), pitch=40, aisles=(6.0, 9.5), transept=(12.0, 28.0, 16.0), chancel=(4, 11.0, 15.0), win=('arch', 1.6, 5.0), buttresses=1); m = Mesh(1); m.put(s, math.pi / 2); y = 9.0
        lathe(m, l, 0, y, [(7.0, 20.0), (7.0, 27.0)], 8, *W, 0, math.pi / 8, False); lathe(m, l, 0, y, [(7.6, 27.0), (7.4, 30.5), (5.6, 34.5), (2.8, 37.0), (1.6, 37.6), (1.6, 40.0), (0, 42.5)], 16, *Z, .5)
        for sx in (-1, 1): t = tower_(m, l, sx * 9.6, -17.0, [(6.0, 20.0), (5.2, 25.0)], W, 0); lathe(m, l, sx * 9.6, -17.0, [(3.0, t), (3.1, t + 1.6), (2.2, t + 3.6), (0, t + 5.0)], 8, *Z, .5, math.pi / 8)
        return m
    return finish_(m, l)
def timber_synagogue(l, v=0):
    """0: Wolpa, 24.5 x 20 m; 1: Zabludow, about 21 x 18 m, 18 m high. West end with the pavilions at -x."""
    m = Mesh(0); m.coarse = l > 1; B = ('logs', (1.18, 1.05, .84)); a, b, h = [(17.4, 13.6, 7.2), (14.4, 11.4, 6.8)][v]; x = [3.9, 2.8][v]; H = House(m, l, a, b, h, *B, 0, x, 0); H.walls(); z = h; ra, rb = a / 2, b / 2
    for k, (qa, qb, up, p) in enumerate([((5.6, 4.6, 1.1, .85), (3.2, 2.4, 1.0, 1.0), (0, 0, 0, 1.05)), ((4.6, 3.4, 1.2, 1.55), (0, 0, 0, 1.75))][v]):
        e = (.9, .45, .4)[k]; dz = (rb - qb) * p * 1.15; A = [(x - ra - e, -rb - e), (x + ra + e, -rb - e), (x + ra + e, rb + e), (x - ra - e, rb + e)]; C = [(x - qa, -qb), (x + qa, -qb), (x + qa, qb), (x - qa, qb)]; g = .8 if k == 2 or qb == 0 else 0
        if qb == 0: C = [(x - (ra - rb) * .6 - .01, 0), (x + (ra - rb) * .6 + .01, 0), (x + (ra - rb) * .6 + .01, 0), (x - (ra - rb) * .6 - .01, 0)]
        for i in range(4):
            j = (i + 1) % 4; f = [(*A[i], z - .3), (*A[j], z - .3), (*C[j], z + dz), (*C[i], z + dz)]; f = f if len({tuple(round(c, 2) for c in p_) for p_ in f}) == 4 else [q for n_, q in enumerate(f) if n_ != 3]; m.poly(f, 'shingle', .92, .5, plain=l > 2)
            if l < 2: m.poly([(*A[j], z - .34), (*A[i], z - .34), (x + (A[i][0] - x) * .9, A[i][1] * .9, z - .1), (x + (A[j][0] - x) * .9, A[j][1] * .9, z - .1)], 'boards', .5)
        z += dz
        if qb: m.box(x - qa, -qb, z - .1, x + qa, qb, z + up, *B, top=False, plain=l > 2); z += up; ra, rb = qa, qb
    for sy in (-1, 1):                                                  # women's rooms along the sides
        w = [3.2, 3.0][v]; q = House(m, l, a - 1.0, w, 3.2, *B, 0, x + .5, sy * (b / 2 + w / 2)); q.walls('flr' if sy < 0 else 'blr'); f = [(x - a / 2 + .7, sy * (b / 2 + w + .4), 3.05), (x + a / 2 + .3, sy * (b / 2 + w + .4), 3.05), (x + a / 2 + .3, sy * b / 2, 5.0), (x - a / 2 + .7, sy * b / 2, 5.0)]; m.poly(f if sy < 0 else f[::-1], 'shingle', .9, .5, (1, 0, 0), plain=l > 2); row_(q, 'f' if sy < 0 else 'b', 6, 'window4', .7, .8, 1.4)
        P = 5.4; px, py = x - a / 2 - 2.4, sy * (b / 2 + w - P / 2 + .2); c = House(m, l, P, P, 6.4, *B, 0, px, py); c.walls(); Q = Roof(P, P, 6.4, 58, (('hip', 58), ('hip', 58)), .5, .5, .08, px, py); Q.crisp(m, 'shingle', .92, l); [c.cell(s, 0, z_, .9, 1.1, 'window6', 2) for s in ('fl' if sy < 0 else 'bl') for z_ in (1.2, 4.1)]
    q = House(m, l, 4.6, b - 3.0, 4.4, *B, 0, x - a / 2 - 2.3, 0); q.walls('lfb'); m.poly([(x - a / 2 - 5.0, (b - 3) / 2, 4.25), (x - a / 2 - 5.0, -(b - 3) / 2, 4.25), (x - a / 2, -(b - 3) / 2, 6.6), (x - a / 2, (b - 3) / 2, 6.6)], 'shingle', .9, .5, (0, 1, 0), plain=l > 2); q.cell('l', 0, .1, 1.6, 2.3, 'doorp', 2)
    for s in 'fbr': row_(H, s, 4 if s != 'r' else 3, 'window6', 1.0, 1.6, h - 2.0 if s != 'r' else 3.4)
    H.plinth(.5); m.shadow(rays=24 if l < 2 else 10); return m

def poniatowski(l, state=''):                                           # one span, nominally 60 x 21.4 m: steel arches under the deck, rise 7 m
    m = Mesh(1); m.coarse = l > 1; L, W, rise = 60.0, 21.4, 7.5
    if state == 'Fallen':
        for s in (-1, 1): m2 = poniatowski(max(l, 1)); c, q = math.cos(.20 * s), math.sin(.20 * s); [m.tri.append(tuple(((s * 14.5 + p[0] * .5 * c + p[2] * q, p[1] + s * p[0] * .02, 3.2 + p[2] * c - p[0] * .5 * q * 1), unit((n[0] * c + n[2] * q, n[1], n[2] * c - n[0] * q)), uv, col) for p, n, uv, col in t)) for t in m2.tri]
        return m
    deck(m, l, L, W, 'iron', False, state == 'Holed'); n = (14, 9, 6, 3)[l]; X = [-L / 2 + L * i / n for i in range(n + 1)]; z = lambda x: -1.1 - rise * (2 * x / L) ** 2
    for y in ((-9.6, -5.8, -1.9, 1.9, 5.8, 9.6) if l < 2 else (-9.8, 9.8)):
        for a, b in zip(X, X[1:]): m.beam((a, y, z(a)), (b, y, z(b)), .55, 1.0 if l < 3 else 1.6, 'flat', IRON, ends=False)
        if l < 2: [m.beam((x, y, z(x)), (x, y, -.3), .28, .28, 'flat', IRON, ends=False) for x in X[1:-1]]
    if l < 2 and state == '': [m.pole((x, s * 10.2, 0), (x, s * 10.2, 6.5), .09, .06, 5, 'flat', IRON) for x in (-15, 15) for s in (-1, 1)]; [m.box(-30, -4.1 + y - .04, .02, 30, -4.1 + y + .04, .06, 'flat', (.12, .11, .10)) for y in (0, 1.5, 6.6, 8.1)]                                   # lamps and tram lines
    m.shadow(rays=12, ground=False); return m
def kierbedz(l, state='', mid=False):                                   # one span, 79 x 17.5 m: a lattice box, trams and carts inside, footways outside
    m = Mesh(1); m.coarse = l > 1; L, W, H = 79.0, 17.5, 9.0 if not mid else 12.5; c = tuple(x * 1.1 for x in IRON); b = 5.4
    if state == 'Fallen':
        for s in (-1, 1): m2 = kierbedz(3 if l > 1 else 1, '', mid); C, q = math.cos(.16 * s), math.sin(.16 * s); [m.tri.append(tuple(((s * 19 + p[0] * .5 * C + p[2] * q, p[1] + s * p[0] * .02, 4.0 + p[2] * C - p[0] * .5 * q), unit((n[0] * C + n[2] * q, n[1], n[2] * C - n[0] * q)), uv, col) for p, n, uv, col in t)) for t in m2.tri]
        return m
    deck(m, l, L, W, 'iron', False, state == 'Holed'); top = (lambda x: H) if not mid else (lambda x: 6.4 + (H - 6.4) * (1 - (2 * x / L) ** 2)); g = lambda p, q, w: m.beam(p, q, w, w, 'flat', c, ends=False); n = (16, 10, 6, 3)[l]; X = [-L / 2 + L * i / n for i in range(n + 1)]
    for y in (-b, b):
        m.beam((-L / 2, y, -.3), (L / 2, y, -.3), .5, .9, 'flat', IRON); [g((p, y, top(p)), (q, y, top(q)), .5) for p, q in zip(X, X[1:])]; [g((x, y, 0), (x, y, top(x)), .30 if l < 2 else .4) for x in X]
        if l < 2 or mid and l < 3: [(g((p, y, 0), (q, y, top(q)), .16), g((p, y, top(p)), (q, y, 0), .16)) for p, q in zip(X, X[1:])]
        if l < 2 and not mid: [(g((p, y, H / 2), ((p + q) / 2, y, H), .12), g((p, y, H / 2), ((p + q) / 2, y, 0), .12), g((q, y, H / 2), ((p + q) / 2, y, H), .12), g((q, y, H / 2), ((p + q) / 2, y, 0), .12)) for p, q in zip(X, X[1:])]                                        # the close lattice of 1864
    if l < 3: [g((x, -b, top(x)), (x, b, top(x)), .28) for x in X]
    if l < 2: [(g((p, -b, top(p)), (q, b, top(q)), .12), g((p, b, top(p)), (q, -b, top(q)), .12)) for p, q in zip(X, X[1:])]; [m.box(-L / 2, y - .04, .02, L / 2, y + .04, .06, 'flat', (.12, .11, .10)) for y in (-3.2, -1.7, 1.7, 3.2)]
    m.shadow(rays=12, ground=False); return m
def bigpier(l, which, ruin=False):                                      # z = 0 its top; granite with cutwaters; the Poniatowski's are wider
    m = Mesh(1); m.coarse = l > 1; x, y, h = (2.6, 24.0, 11.0) if which == 'P' else (2.4, 19.0, 9.0); h = 3.5 if ruin else h; n = (8, 5, 3, 2)[l]; P = [(x * math.sin(a), y / 2 - x + x * math.cos(a)) for a in np.linspace(-math.pi / 2, math.pi / 2, n + 1)]; Q = P + [(-p[0], -p[1]) for p in P]; k = 1.12
    for a, b in zip(Q, Q[1:] + Q[:1]): m.poly([(b[0] * k, b[1] * 1.03, -h), (a[0] * k, a[1] * 1.03, -h), (*a, 0), (*b, 0)], 'ashlar', .95, plain=l > 2)
    m.poly([(*p, 0) for p in Q][::-1], 'ashlar', 1.0, plain=l > 2)
    if ruin and l < 3: rubble(m, l, 2.6, y * .4, 1.2, 5, n=20)
    m.shadow(rays=12, ground=False); return m
def turret(l):                                                          # one of the pair at the head of the Poniatowski bridge, with its stair pavilion
    m = Mesh(1); W = ('ashlar', (1.02, .98, .90)); t = tower_(m, l, 0, 0, [(7.0, 14.0)], W, 0); R = Roof(7.0, 7.0, 14.0, 50, (('hip', 50),) * 2, .7, .7, .12); R.crisp(m, 'plain', .85, l); a = block(m, l, -9.5, -3.0, -3.5, 3.0, 6.0, W, 0); Q = Roof(6.0, 6.0, 6.0, 38, (('hip', 38),) * 2, .4, .4, .1, -6.5, 0); Q.crisp(m, 'plain', .85, l); [grid(a, s, 2, 1, 1.6, 1, 1.4, 3.0, 'arch') for s in 'fb']; return finish_(m, l)
def wielun(l): return church(l, wall=('brick', (.95, .9, .85)), roof=('plain', .86), nave=(20, 16.0, 11.0), pitch=46, chancel=(9, 9.0, 10.0), tower=dict(w=8.0, h=27, top=('helm', 13.0), roof=('sheet', (.55, .80, .66)), door=True), win=('pointed', 1.4, 6.2), buttresses=1, porch_=True)

MODELS = {'Landmark_Prudential_1': prudential, 'Landmark_WesterplatteBarracks_1': westerplatte, 'Landmark_WesterplatteGuardhouse_1': guardhouse, 'Landmark_DanzigPost_1': postoffice, 'Landmark_JasnaGora_1': jasnagora, 'Landmark_RoyalCastle_1': royalcastle,
 'Landmark_WawelCastle_1': wawelcastle, 'Landmark_WawelCathedral_1': wawelcathedral, 'Landmark_ModlinBarracks_1': lambda l: modlin(l, 0), 'Landmark_ModlinBarracks_2': lambda l: modlin(l, 1), 'Landmark_ModlinGate_1': lambda l: modlin(l, 2), 'Landmark_ModlinTower_1': lambda l: modlin(l, 3),
 'Landmark_ModlinGranary_1': lambda l: modlin(l, 4), 'Landmark_SynagogueWarsaw_1': lambda l: great_synagogue(l, 0), 'Landmark_SynagogueCzestochowa_1': lambda l: great_synagogue(l, 1), 'Landmark_SynagogueLodz_1': lambda l: great_synagogue(l, 2), 'Landmark_SynagogueWolpa_1': lambda l: timber_synagogue(l, 0),
 'Landmark_SynagogueZabludow_1': lambda l: timber_synagogue(l, 1), 'Landmark_WielunChurch_1': wielun, 'Landmark_PoniatowskiTurret_1': turret}
MODELS |= {f'SpanPoniatowski_{s}1': (lambda l, s=s: poniatowski(l, s[:-1])) for s in ('', 'Holed_', 'Fallen_')} | {f'SpanKierbedz_{s}1': (lambda l, s=s: kierbedz(l, s[:-1])) for s in ('', 'Holed_', 'Fallen_')} | {f'SpanKierbedzMid_{s}1': (lambda l, s=s: kierbedz(l, s[:-1], True)) for s in ('', 'Holed_', 'Fallen_')}
MODELS |= {f'Pier{n}_{s}1': (lambda l, w=w, s=s: bigpier(l, w, bool(s))) for n, w in (('Poniatowski', 'P'), ('Kierbedz', 'K')) for s in ('', 'Ruin_')}
def build(only=None): return {n: model(n, [f(l) for l in range(4)], thin=int(n[:4] in ('Span', 'Pier')), kind='landmark') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('landmarks', build().values(), 'landmark')
