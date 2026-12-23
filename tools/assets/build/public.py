# Windmills and watermill, school, inn, manor, town hall, fire station; railway station, signal box, water tower, goods shed.
# Sources: post mill ("kozlak") as the Leczyca farm museum has one (Zeszyty Wiejskie); its shape - a boarded box about 6 x 6 m and 10 m high turning on a trestle, sails of 16 to 18 m - and that of
#   the tower mill (brick, tarred cap) are general knowledge. Polish manor: one tall ground floor, broken roof (dach lamany polski), portico of four columns. Schools of the 1930s, stations of the
#   Warsaw-Vienna and the Prussian railways: general knowledge. Guessed: all measures but the mills'.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sacred import *

def sails(m, l, at, r, turn=.5, w=1.9):
    """Four sails in a plane facing -y, standing still."""
    x, y, z = at; n = (9, 4, 0, 0)[l]
    for i in range(4):
        a = turn + i * math.pi / 2; c, s = math.cos(a), math.sin(a); P = lambda u, v, d=0.0: (x + u * c - v * s, y - d, z + u * s + v * c)
        if l < 3: m.beam(P(-.2, 0), P(r, 0), .22, .22, 'boards', .8, up=(0, 1, 0), ends=False)
        q = [P(r * .16, -.15), P(r, -.15), P(r, w), P(r * .16, w)]
        if l < 2:                                                       # lattice, half of it under boards
            for j in range(n + 1): u = r * (.16 + .84 * j / n); m.beam(P(u, -.2), P(u, w), .07, .07, 'boards', .95, up=(0, 1, 0), ends=False)
            m.beam(P(r * .16, w), P(r, w), .08, .08, 'boards', .95, up=(0, 1, 0), ends=False)
            if l == 0: m.beam(P(r * .16, w / 2), P(r, w / 2), .06, .06, 'boards', .95, up=(0, 1, 0), ends=False)
            q = [P(r * .5, .1, .03), P(r, .1, .03), P(r, w * .95, .03), P(r * .5, w * .95, .03)]
        m.poly(q, 'boards', 1.1, 0, (c, 0, s), plain=l > 2); m.poly([(a_, b_ + .02, c_) for a_, b_, c_ in q][::-1], 'boards', .85, 0, (c, 0, s), plain=l > 2)
def postmill(l, v=0):
    m = Mesh(0); w, d = 5.6, 6.0; z = 2.4; wall = ('boards', .88) if v == 0 else ('shingle', .85)
    if l < 3:
        for a in range(4): c, s = math.cos(a * math.pi / 2 + .785), math.sin(a * math.pi / 2 + .785); m.beam((c * 3.4, s * 3.4, .1), (c * .35, s * .35, z + .9), .34, .34, 'boards', .7, ends=False); m.box(c * 3.4 - .5, s * 3.4 - .5, -.8, c * 3.4 + .5, s * 3.4 + .5, .3, 'fieldstone')
        m.box(-.35, -.35, -.3, .35, .35, z + .4, 'boards', .65, top=False, grain=True)
    H = House(m, l, w, d, z + 6.4, *wall, 0, base=z); H.walls(z0=z) if l else [m.box(-w / 2, -d / 2, z, w / 2, d / 2, z + 6.4, *wall, top=False)]; m.poly([(-w / 2, d / 2, z), (w / 2, d / 2, z), (w / 2, -d / 2, z), (-w / 2, -d / 2, z)], 'boards', .4)
    s = Mesh(0); R = Roof(d, w, z + 6.4, 47, ('gable', 'gable'), .25, .2, .07); q = House(s, max(l, 1), d, w, z + 6.4, *wall, 0, base=z + 6.3); q.walls('lr', roof=R); R.crisp(s, 'shingle', .9, l); m.put(s, math.pi / 2)
    H.cell('b', 0, z + .1, .95, 1.8, 'door', 1); H.cell('b', 0, z + 3.6, .6, .6, 'hatch', 1); [H.cell(k, 0, z + 3.4, .5, .5, 'hatch', 1) for k in 'lr']
    if l < 2: m.beam((0, d / 2 + .1, z + .4), (0, d / 2 + 6.2, .7), .22, .22, 'boards', .8); [m.beam((sx * .5, d / 2 + .1, z + .1), (sx * .5, d / 2 + 2.6, .05), .10, .16, 'boards', .9) for sx in (-1, 1)]
    if l == 0: [m.box(-.5, d / 2 + .3 + i * .42, z - i * .42 - .05, .5, d / 2 + .6 + i * .42, z - i * .42, 'boards', 1.0) for i in range(6)]
    sails(m, l, (0, -d / 2 - .55, z + 5.6), 8.6)
    if l < 3: m.beam((0, -d / 2 - .8, z + 5.6), (0, 0, z + 5.6), .3, .3, 'boards', .7)
    m.shadow(rays=24); return m
def towermill(l, v=0):
    m = Mesh(1 if v < 2 else 0); wall = [('brick', .95), ('plaster', (1.05, 1.04, 1.0)), ('shingle', .85)][v]; h = [11.5, 10.5, 10.0][v]; n = 12 if v < 2 else 8; m.coarse = l > 1; lathe(m, l, 0, 0, [(3.9, -1.5), (3.8, 0), (2.7, h)], n, wall[0], wall[1], 1.0, math.pi / n, v < 2)
    lathe(m, l, 0, 0, [(3.0, h - .1), (2.95, h + .7), (2.1, h + 2.1), (.9, h + 2.9), (0, h + 3.1)], n, 'boards' if v == 2 else 'sheet', .75, 0, math.pi / n)
    if l < 2:
        for a in range(4):
            for z in (1.4, 4.8, 8.0): r = 3.86 - 1.1 * z / h; c, s = math.cos(a * 1.5708 + .3), math.sin(a * 1.5708 + .3); m.cell((c * r + s * .4, s * r - c * .4, z), (-s, c, 0), (0, 0, 1), .8, 1.0, 'window4')
        m.cell((-.6, -3.86, .1), (1, 0, 0), (0, .09, 1), 1.2, 2.1, 'gate'); [m.beam((sx * 1.0, 2.4, h + 1.2), (sx * .3, 6.5, .5), .14, .16, 'boards', .8) for sx in (-1, 1)]
    sails(m, l, (0, -3.35, h + .7), 9.2, w=2.0)
    if l < 3: m.beam((0, -3.6, h + .7), (0, 0, h + .7), .35, .35, 'boards', .7)
    m.shadow(rays=24); return m
def watermill(l):
    m = Mesh(0); H = House(m, l, 13.0, 9.0, 6.2, 'fieldstone', .95, 0); H.plate = 2.8; H.walls(); H = House(m, l, 13.0, 9.0, 6.2, 'boards', .9, 0); R = Roof(13.0, 9.0, 6.2, 44, (('half', .5, 56),) * 2, .4, .35, .08); H.walls(roof=R, z0=2.8); R.crisp(m, 'shingle', .9, l)
    openings(H, 'f', 'w w D w/v v v v', 3.0, 1.0); openings(H, 'l', 'w w/v v', 3.0, 1.0); openings(H, 'b', 'v . v/v v v', 3.0, 1.0); x = 13.0 / 2 + 1.0                                     # the wheel on the right side
    if l < 3:
        n = (18, 12, 8)[l]; r = 2.5; A = [(x, r * math.cos(6.283 * i / n), 1.3 + r * math.sin(6.283 * i / n)) for i in range(n)]
        for i in range(n):
            a, b = A[i], A[(i + 1) % n]
            for dx in (-.6, .6): m.beam((a[0] + dx, a[1], a[2]), (b[0] + dx, b[1], b[2]), .10, .30, 'boards', .55, ends=False, up=(1, 0, 0))
            if l < 2: m.beam((x - .6, a[1], a[2]), (x + .6, a[1], a[2]), .05, .45, 'boards', .6, up=(0, a[1], a[2] - 1.3), ends=False)
        if l == 0: [m.beam((x + dx, 0, 1.3), (x + dx, A[i][1], A[i][2]), .12, .12, 'boards', .6, ends=False) for i in range(0, n, 3) for dx in (-.6, .6)]
        m.pole((6.4, 0, 1.3), (x + .9, 0, 1.3), .22, .22, 6, 'boards', .6)
    if l < 2: m.box(x - .7, -4.5, 3.9, x + .7, 2.5, 4.0, 'boards', .7, bottom=True); [m.box(x + s * .7 - .05, -4.5, 3.9, x + s * .7 + .05, 2.5, 4.4, 'boards', .75) for s in (-1, 1)]; [m.box(x + s * .6 - .1, y - .1, -1, x + s * .6 + .1, y + .1, 3.9, 'boards', .7, top=False, grain=True) for s in (-1, 1) for y in (-4.2, -2.8)]
    m.shadow(rays=24); return m
def manor(l, v=0):                                                      # dwor: tall ground floor, broken roof, portico of four columns
    page = [0, 1][v]; m = Mesh(page); L, D, H = [(24.0, 12.0, 4.3), (26.0, 13.0, 8.4)][v]; a = ('plaster', (1.05, 1.03, .97)); h = House(m, l, L, D, H, *a, 1.0); rf = [('shingle', .95), ('sheet', (.62, .84, .70))][v]
    if v == 0: R = Roof(L, D, H, 52, (('hip', 52), ('hip', 52)), .7, .7, .10, mansard=(2.4, 34)); t, T = math.tan(math.radians(34)), math.tan(math.radians(52)); xb = L / 2 - 2.4 / T; R.planes += [('l', t, 0.0, H + 2.4 + t * xb), ('r', -t, 0.0, H + 2.4 + t * xb)]
    else: R = Roof(L, D, H, 38, (('hip', 38), ('hip', 38)), .5, .5, .10)
    h.walls(); R.crisp(m, *rf, l); openings(h, 'f', 'W W W . D . W W W/W W W . W . W W W' if v else 's s s . D . s s s', 4.1, .9); openings(h, 'b', 'W W W d W W W/W W W W W W W' if v else 'w w w d w w w', 4.1, 1.0)
    for s in 'lr': openings(h, s, 'W W W/W W W' if v else 'w w w', 4.1, 1.0)
    w, d = 7.0, 3.0; z = H; y = -D / 2 - d; h.plinth(.6); stone = 'ashlar' if page else 'fieldstone'
    if l < 3:
        for x in (-3.0, -1.05, 1.05, 3.0): m.pole((x, y + .35, .3), (x, y + .35, z - .1), .36, .30, (12, 8, 5)[l], 'plaster', 1.08, 1.0, cap=False)
        m.box(-w / 2, y - .1, -.5, w / 2, -D / 2, .35, stone, 1.0); m.box(-w / 2, y, z - .1, w / 2, -D / 2, z + .5, 'plaster', 1.05, 1.0, bottom=True)
        if l < 2: [m.box(-w / 2 + .6, y - .1 - .35 * (i + 1), -.5, w / 2 - .6, y - .1 - .35 * i, .35 - .12 * (i + 1), stone) for i in range(3)]
    s = Mesh(page); Q = Roof(d + 5, w, 0, 26, ('gable', 'gable'), .35, .3, .10); q = House(s, max(1, l), d + 5, w, 0, *a, 1.0); q.base = 0; q.walls('l', roof=Q); Q.crisp(s, *rf, l); m.put(s, math.pi / 2, (0, -D / 2 - d + (d + 5) / 2, z + .5))
    for x in (-L * .22, L * .22): chimney(m, l, x, .12 * D, R.under(x, .12 * D) - .3, R.ridge + .9, .9, .7, 'plaster', 1.0)
    m.shadow(rays=30 if l < 2 else 16); return m
def tinroof(m, l, R, z0, z1):                                           # sheet iron in narrow gores, a standing seam between every two
    n = (24, 18, 12, 6)[l]; g = random.Random(4); A = [6.2832 * (k + .5) / n for k in range(n + 1)]; p = lambda a, q, up=0: (q * R * math.cos(a), q * R * math.sin(a), z0 + (z1 - z0) * (1 - q) + up)
    for k in range(n):
        a, b = A[k], A[k + 1]; c = g.uniform(.86, 1.10); t = (.60 * c, .62 * c, .60 * c) if g.random() > .2 else (.66 * c, .52 * c, .42 * c); T = [p(a, 1), p(b, 1), p(0, 0)]; m.poly(T, 'flat' if l < 3 else 'sheet', tuple(v * .27 for v in t) if l < 3 else t, .5, plain=l > 2)
        if l == 0: s = (-math.sin(a) * .035, math.cos(a) * .035, 0); q = [add(p(a, 1.0), s, -1), add(p(a, 1.0), s), add(p(a, .06), s, .5), add(p(a, .06), s, -.5)]; m.poly([add(v, (0, 0, .07)) for v in q], 'flat', (.10, .10, .095)); m.poly([q[0], q[1], add(q[1], (0, 0, .07)), add(q[0], (0, 0, .07))], 'flat', (.09, .09, .085)); m.poly([q[1], q[2], add(q[2], (0, 0, .07)), add(q[1], (0, 0, .07))], 'flat', (.065, .065, .06)); m.poly([q[3], q[0], add(q[0], (0, 0, .07)), add(q[3], (0, 0, .07))], 'flat', (.12, .12, .115))
    if l < 2: [m.poly([p(A[k], 1), p(A[k], 1, -.16), p(A[k + 1], 1, -.16), p(A[k + 1], 1)][::-1], 'flat', (.10, .10, .095)) or m.poly([p(A[k + 1], 1, -.1), p(A[k], 1, -.1), p(A[k], .72, -.75), p(A[k + 1], .72, -.75)], 'boards', .5) for k in range(n)]
def watertower(l, v=0):                                                 # railway: a brick shaft and a wider tank house
    m = Mesh(1); m.coarse = l > 1; n = 8 if v else 12; h, r = [(11.0, 3.2), (13.0, 3.4)][v]; lathe(m, l, 0, 0, [(r + .15, -1.5), (r + .1, .6), (r, h)], n, 'brick', .98, 0, math.pi / n, v == 0)
    lathe(m, l, 0, 0, [(r, h), (r + 1.0, h + 1.1)], n, 'brick', .85, 0, math.pi / n, False); n = n if v else 24; lathe(m, l, 0, 0, [(r + 1.0, h + 1.1), (r + 1.0, h + 5.4)], n, ['boards', 'brick'][v], [.85, 1.0][v], 0, math.pi / n, v == 0); lathe(m, l, 0, 0, [(r + 1.4, h + 5.3), (0, h + 7.6)], n, 'slate', .95, .5, math.pi / n, False) if v else tinroof(m, l, r + 1.4, h + 5.3, h + 7.6)
    if l < 2:
        lathe(m, l, 0, 0, [(.5, h + 7.2), (.5, h + 8.2), (0, h + 8.8)], 8, 'sheet', .8)
        for a in range(4):
            c, s = math.cos(a * 1.5708), math.sin(a * 1.5708); [m.cell((c * (r + .1) + s * .45, s * (r + .1) - c * .45, z), (-s, c, 0), (0, 0, 1), .9, 1.8, 'arch') for z in (3.0, 7.0)]; m.cell((c * (r + 1.03) + s * .45, s * (r + 1.03) - c * .45, h + 2.6), (-s, c, 0), (0, 0, 1), .9, 1.1, 'window6')
        m.cell((-.5, -r - .14, .1), (1, 0, 0), (0, 0, 1), 1.0, 2.2, 'doorp')
    m.shadow(rays=24); return m
def signalbox(l):
    m = Mesh(1); H = House(m, l, 7.2, 3.8, 3.4, 'brick', .98, 0); H.walls(); m.box(-3.9, -2.2, 3.4, 3.9, 2.2, 3.65, 'boards', .7, bottom=True); K = House(m, l, 7.2, 3.8, 6.3, 'boards', .95, 0); R = Roof(7.2, 3.8, 6.3, 28, (('hip', 28), ('hip', 28)), .7, .7, .08); K.walls(z0=3.6); R.crisp(m, 'slate', .95, l)
    [K.cell('f', u, 4.45, 1.05, 1.35, 'window6', 2) for u in (-2.9, -1.75, -.6, .6, 1.75, 2.9)]; [K.cell(s, u, 4.45, 1.05, 1.35, 'window6', 2) for s in 'lr' for u in (-1.1, .1)]; H.cell('f', -1.8, .9, .95, 1.15, 'window6', 1); H.cell('f', 1.8, .9, .95, 1.15, 'window6', 1); H.cell('b', 1.0, .1, 1.0, 2.0, 'doorp', 1); chimney(m, l, 2.6, .9, 6.6, 8.6, .5, .5)
    if l == 1: m.poly([(3.65, 1.0, 3.5), (6.95, 1.0, .2), (6.95, 1.9, .2), (3.65, 1.9, 3.5)], 'boards', .8); m.poly([(3.65, 1.0, 0), (6.95, 1.0, 0), (6.95, 1.0, .2), (3.65, 1.0, 3.5)], 'boards', .7); m.poly([(6.95, 1.9, 0), (3.65, 1.9, 0), (3.65, 1.9, 3.5), (6.95, 1.9, .2)], 'boards', .7)
    if l == 0: [m.box(3.65 + i * .3, 1.0, 0, 3.95 + i * .3, 1.9, 3.5 - i * .3, 'boards', .8) for i in range(11)]
    m.shadow(rays=24); return m
def station(l, v=0):
    """0: country station of the Congress Kingdom, plaster, two storeys and low wings; 1: Prussian, red brick; 2: small halt of timber. The platform is on the far side (+y)."""
    if v == 2: return dwelling(l, 0, (14.0, 7.2, 3.7), 34, ('gable', 'gable'), (1.1, .5), ('boards', (1.2, 1.05, .8), 1), ('boards', (1.2, 1.05, .8)), ('shingle', .95), ('fieldstone', .5), 'w D w D w', 'w d w w', 'w w', 'w w', 3.4, 1.0, ((-2, .03, .9),), (('gallery', 2.2, 1),), 501)
    m = Mesh(1); W = [('plaster', (1.03, .96, .80), 1.0), ('brick', 1.0, 0)][v]; rf = [('sheet', .88), ('slate', .95)][v]
    A = House(m, l, 13.0, 10.0, 8.4, *W); R = Roof(13.0, 10.0, 8.4, 36, ('gable', 'gable'), .6, .5, .10); A.walls(roof=R); R.crisp(m, *rf, l); openings(A, 'f', 'T D D D T/T T T T', 4.2, 1.0); openings(A, 'b', 'T D D T/T T T T', 4.2, 1.0); [openings(A, s, 'T T/T T', 4.2, 1.0) for s in 'lr']
    for sx in (-1, 1): B = House(m, l, 9.0, 8.4, 4.4, *W, sx * 11.0, 0); Q = Roof(9.0, 8.4, 4.4, 30, ('gable', 'gable'), .5, .4, .10, sx * 11.0, 0); B.walls('fbl' if sx < 0 else 'fbr', roof=Q); Q.crisp(m, *rf, l); openings(B, 'f', 'T T T', 4.2, 1.0); openings(B, 'b', 'T D T', 4.2, 1.0); openings(B, 'l' if sx < 0 else 'r', 'T T', 4.2, 1.0)
    cornice(A, R, l, None, (4.0,), 'plaster' if v == 0 else 'brick', 1.06 if v == 0 else .86); [chimney(m, l, x, .8, R.under(0, .8) - .3, R.ridge + 1.0, .7, .55) for x in (-4, 4)]; z, y0 = 4.0, 5.0
    m.poly([(16.0, y0 + 4.6, z - .2), (-16.0, y0 + 4.6, z - .2), (-16.0, y0 - .8, z + .5), (16.0, y0 - .8, z + .5)], 'sheet', .8, 0, (1, 0, 0), plain=l > 2)                                   # canopy over the platform side
    if l < 2: m.poly([(-16.0, y0 + 4.6, z - .3), (16.0, y0 + 4.6, z - .3), (16.0, y0 - .8, z + .4), (-16.0, y0 - .8, z + .4)], 'boards', .6, 0, (1, 0, 0)); [m.pole((x, y0 + 4.2, -.2), (x, y0 + 4.2, z - .25), .11, .09, 6 if l == 0 else 4, 'flat', (.10, .14, .11), cap=False) for x in np.linspace(-15, 15, 7)]
    A.plinth(.6); m.shadow(rays=30 if l < 2 else 16); return m
def clock(m, t, s, z):
    al, o = SIDES[s]; c = t.at(s, 0, z, .06); m.poly([add(add(c, al, .85 * math.cos(a)), (0, 0, 1), .85 * math.sin(a)) for a in np.linspace(0, 6.2832, 13)[:-1]], 'flat', (.75, .73, .65), n=o)
    for a, r in ((1.2, .62), (2.6, .45)): e = add(add(c, al, r * math.cos(a)), (0, 0, 1), r * math.sin(a)); q = (-math.sin(a) * .05, math.cos(a) * .05); m.poly([add(add(add(p, o, .02), al, q[0] * k), (0, 0, 1), q[1] * k) for p, k in ((c, -1), (e, -1), (e, 1), (c, 1))], 'flat', .02, n=o)
def townhall(l, v=0):
    """0: Polish, classicist, plastered, with a clock tower; 1: German, stepped gables; 2: brick, about 1900."""
    m = Mesh(1); L, D, H = [(20.0, 12.0, 8.8), (17.0, 11.5, 8.6), (21.0, 12.5, 11.2)][v]; W = [('plaster', (1.04, .97, .82), 1.0), ('ashlar', 1.0, 0), ('brick', 1.0, 0)][v]; rf = [('sheet', (.62, .84, .70)), ('plain', .9), ('plain', .9)][v]; up = 1 if v < 2 else 2
    h = House(m, l, L, D, H, *W); R = Roof(L, D, H, [34, 54, 48][v], [(('hip', 34),) * 2, ('gable',) * 2, ('gable',) * 2][v], [.5, .4, .4][v], [.5, .05, .1][v], .10); h.walls(roof=R if v else None); R.crisp(m, *rf, l); st = [4.3, 4.2, 3.7][v]; r_ = '/' + ['T T T T T', 'T T T T', 'T T T T T T'][v]
    openings(h, 'f', ['T T D T T', 'P D T T', 'T T T A T T'][v] + r_ * up, st, 1.0); openings(h, 'b', ['T T d T T', 'w d T T', 'T T T d T T'][v] + r_ * up, st, 1.0); [openings(h, s, 'T T T' + '/T T T' * up, st, 1.0) for s in 'lr']
    cornice(h, R, l, None, (st - .2,), ['plaster', 'ashlar', 'ashlar'][v], 1.04, .15, .25, 'fblr'); firewall(h, R, l, None, .55, W[0], W[1], 'lr', [0, 6, 7][v]) if v else None
    w, z = [4.2, 4.6, 5.2][v], [17.0, 21.0, 26.0][v]; x = [0, -L / 2 + 3.4, L / 2 - 4.0][v]; y = [0, -D / 2 + 2.0, -D / 2 + 2.2][v]; t = House(m, l, w, w, z, *W, x, y); t.walls(z0=0 if v else H)
    if l < 2: m.box(x - w / 2 - .2, y - w / 2 - .2, z - .4, x + w / 2 + .2, y + w / 2 + .2, z, 'ashlar', 1.05, bottom=True); [clock(m, t, s, z - 2.6) for s in 'fblr']
    [t.cell(s, 0, z - 5.4, 1.1, 1.9, 'arch', 2) for s in 'fblr']
    if v == 0: lathe(m, l, x, y, [(p * w * .56, z + q * 1.9) for p, q in HELM], 8, 'sheet', (.55, .82, .66), .5, math.pi / 8, False)
    else: spire(m, l, x, y, w / 2, z, z + [0, 11, 12][v], 'slate', .95, 8)
    [chimney(m, l, cx, 1.2, R.under(cx, 1.2) - .3, R.ridge + .8, .7, .55) for cx in (-L * .28, L * .18)]; h.plinth(.6); m.shadow(rays=30 if l < 2 else 16); return m
def table(**k): return lambda l: dwelling(l, **k)
CR = (1.03, .99, .88)
def arcaded(l, _=None):
    """Arcaded house of a rich farmer in the delta of the Vistula: Zulawki, 18th century, changed in 1825 (zabytek.pl, National Heritage Institute): 19 x 11 m, arcade 7.5 x 5.8 m in the middle of the long front, of two storeys on six posts, its gable
    roof across the great one, plastered foot, wood above, gables with upright boards, pantiles. Guessed: heights, pitches, windows, the timber frame of the upper room."""
    m = Mesh(0); m.coarse = l > 1; r = random.Random(41); L, D, H, yb = 19.0, 11.0, 3.1, 2.4; k = dict(plain=l > 2); R = Roof(L, D, H, 46, over=.5, overg=.35, thick=.08, cy=yb); h = House(m, l, L, D, H, 'logs', 1.0, 0, cy=yb); h.walls(roof=R, gable='boards', gtint=.92); h.plinth(.45, mat='plaster', tint=(.95, .94, .9)); openings(h, 'f', 's s . . . . s s', 3, .95); openings(h, 'b', 'w w d w w w', 3, .95); openings(h, 'l', 's s s', 3, .95); openings(h, 'r', 's s s', 3, .95); R.crisp(m, 'pan', .96, l)
    w, d, y1 = 7.5, 5.8, yb - D / 2; y0 = y1 - d; z0, z1 = 2.75, 4.95; t = math.tan(math.radians(44)); zr = z1 + t * (w / 2); back = lambda z: yb - (R.ridge - z) / math.tan(math.radians(46)) + .25; n = 6 if l < 2 else 3
    for a in (((-w / 2, y0), (w / 2, y0)), ((w / 2, y0), (w / 2, y1)), ((-w / 2, y1), (-w / 2, y0))): q = [(x, y + (back(z) - y1) * (z == z1 and y == y1), z) for x, y, z in ((*a[0], z0), (*a[1], z0), (*a[1], z1), (*a[0], z1))]; m.poly(q, 'limed', (1.0, .98, .92), 0, **k)
    m.poly([(-w / 2, y0, z1), (w / 2, y0, z1), (0, y0, zr)], 'boards', .92, 0, **k); m.poly([(-w / 2, y1, z0), (w / 2, y1, z0), (w / 2, y0, z0), (-w / 2, y0, z0)], 'boards', .55, **k)
    e = .45
    for s in (-1, 1): q = [(s * (w / 2 + e), y0 - .35, z1 - e * t), (0, y0 - .35, zr), (0, back(zr), zr), (s * (w / 2 + e), back(z1 - e * t), z1 - e * t)]; m.poly([(x, y, z + .1) for x, y, z in (q if s < 0 else q[::-1])], 'pan', .94, .5, (0, 1, 0), **k)
    if l < 3:
        for i in range(6): x = -w / 2 + .15 + (w - .3) * i / 5; m.box(x - .15, y0, -.3, x + .15, y0 + .3, z0, 'boards', .72, top=False, grain=True) if l < 2 or i % 2 == 0 or i == 5 else None
        for x in np.linspace(-w / 2, w / 2, n + 1): m.box(x - .09, y0 - .03, z0, x + .09, y0, z1, 'boards', .55, top=False, grain=True)
        for z in (z0, (z0 + z1) / 2, z1 - .18): m.box(-w / 2, y0 - .03, z, w / 2, y0, z + .18, 'boards', .55)
        for x in (-2.6, 0, 2.6): m.cell((x - .45, y0 - .06, z0 + .75), (1, 0, 0), (0, 0, 1), .9, 1.05, 'window6')
        h.cell('f', 0, .1, 1.2, 2.2, 'doorp', 2); [h.cell('f', u, .95, .95, 1.15, 'window6', 2) for u in (-2.2, 2.2)]
        for x in (-4.4, 4.4): chimney(m, l, x, yb + .4, R.under(x, yb + .4) - .3, R.ridge + 1.0, .6, .6, 'brick', .95)
    m.shadow(rays=30 if l < 2 else 12); return m
MODELS = {
 'Manor_Prussian_1': (arcaded, None), 'Manor_Prussian_2': (manor, 0), 'Manor_Prussian_3': (manor, 1),
 'Windmill_post_1': (postmill, 0), 'Windmill_post_2': (postmill, 1), 'Windmill_tower_1': (towermill, 0), 'Windmill_tower_2': (towermill, 1), 'Windmill_tower_3': (towermill, 2), 'Watermill_1': (watermill, None),
 'Manor_Polish_1': (manor, 0), 'Manor_Polish_2': (manor, 1), 'Watertower_1': (watertower, 0), 'Watertower_2': (watertower, 1), 'Signalbox_1': (signalbox, None), 'Station_Polish_1': (station, 0), 'Station_Prussian_1': (station, 1), 'Station_Log_1': (station, 2),
 'Townhall_Polish_1': (townhall, 0), 'Townhall_German_1': (townhall, 1), 'Townhall_Prussian_1': (townhall, 2),
 'School_Polish_1': (table(page=1, size=(19.0, 9.6, 7.6), pitch=36, ends=(('hip', 36),) * 2, over=(.6, .6), wall=('plaster', CR, 1), roof=('pan', .92), front='T T D T T T/T T T T T T', back='T d T T T/T T T T T', left='T T/T T', right='T T/T T', storey=3.8, chimneys=((-5, .04, 1), (5, .04, 1)), extra=(('cornice', (3.6,)),), seed=601, plinth=('fieldstone', .7)), None),
 'School_Log_1': (table(size=(17.0, 8.4, 3.7), pitch=40, ends=(('half', .55, 52),) * 2, over=(.6, .5), wall=('logs', (1.12, 1.02, .85), 0), gable=('boards', .95), roof=('shingle', .95), front='w w w D w w w w', back='w d w w w', left='w w', right='w w', chimneys=((-4, .03, 1), (4, .03, 1)), extra=('corners', ('porch', 0, 3.0, 1.8)), seed=602, plinth=('fieldstone', .5), sill=1.1), None),
 'School_Prussian_1': (table(page=1, size=(16.0, 9.6, 7.8), pitch=42, over=(.4, .3), wall=('brick', 1.0, 0), roof=('pan', .95), front='T T G T T/T T T T T', back='T d T T/T T T T', left='T T/T T', right='T T/T T', storey=3.8, chimneys=((-4, .04, 1), (4, .04, 1)), extra=(('cornice', (3.6,), 'brick', .86, .09, .2),), seed=603, plinth=('fieldstone', .7)), None),
 'Inn_Polish_1': (table(size=(19.0, 11.0, 3.6), pitch=46, ends=(('half', .5, 56),) * 2, over=(1.7, .5), wall=('limed', .98, 1), gable=('boards', .9), roof=('shingle', .88), front='s s D K s s', back='w d K w w', left='s s', right='h w', chimneys=((-4, .03, 1), (4, .03, 1)), extra=(('gallery', 1.6), 'corners'), seed=604, plinth=('fieldstone', .4)), None),
 'Firestation_1': (table(page=1, size=(12.0, 8.6, 4.6), pitch=34, over=(.4, .3), wall=('plaster', (1.0, .90, .76), 1), roof=('pan', .92), front='A A A', back='w w w', left='w', right='w', chimneys=(), seed=605), None),
 'Goodsshed_1': (table(page=1, size=(24.0, 10.0, 5.0), pitch=24, over=(1.6, .5), wall=('brick', .92, 0), roof=('felt', 1.0), front='A . A . A', back='A . A . A', left='o o', right='o o', chimneys=(), extra=(('cornice', (), 'brick', .85, .1, .25),), seed=606, plinth=('ashlar', 1.1)), None),
}
BIG = ('Station', 'Townhall', 'Manor', 'Inn', 'School', 'Goodsshed', 'Windmill', 'Watermill', 'Watertower', 'Signalbox')
def build(only=None): return {n: model(n, [f(l) if v is None else f(l, v) for l in range(4)], kind='big' if n.split('_')[0] in BIG else 'house') for n, (f, v) in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('public', build().values(), 'house')
