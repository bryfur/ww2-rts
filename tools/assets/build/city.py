# The inside of cities: closed blocks. Everything is 15.8 m along the street and has blind walls at both ends, so that it can stand shoulder to shoulder; the street is towards -y, the origin is the middle of the ground it takes.
#   Lot 15.8 x 40: front house, a wing along one side, a house across the yard. Lotshort 15.8 x 26: without that. Corner 15.8 x 15.8: street fronts towards -y and -x, the corner between them cut off. Villa 14 x 12.
# Sources (see also towns.py)
#  Warsaw: P. Kilanowski, Ochrona Zabytkow 1/2015: plots 22 to 29 m wide inside a block, 29 to 36 m at corners, wings round one or more yards; three floors above the ground floor until 1905, five and more from then to 1914,
#    eight at most. Photographs from the air of 1929 to 1939 in general: roofs of sheet and tarred felt, slopes falling to the yards, rows of chimneys along the fire walls, wells of yards 8 to 15 m across.
#  Berlin: building order of 1887 and 1897: 22 m to the eaves, five storeys, yards at least 60 m2, wings and houses across the yard; Danzig: narrow gabled houses of brick and plaster, stoops; Paris: 17.5 to 20 m, mansards of zinc and slate.
# Guessed: all measures not named here; our plots are narrower than the real ones, because the map sets houses out in steps of 16 m.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from folk import *
import kit
OCHRE, ROSE, CREAM, GREY, GREEN, STONE, SAND, DUN, SMOKE = (1.02, .90, .68), (.98, .84, .74), (1.03, .99, .88), (.82, .81, .78), (.86, .92, .80), (.95, .92, .85), (.96, .87, .70), (.80, .72, .60), (.70, .68, .65)
W, D = 15.8, 12.8                                                       # of a front house
CO = 'cornice'; SH, FE, PN, SL, PL = 'sheet', 'felt', 'pan', 'slate', 'plain'
class Bare:                                                             # no baked shadow while the parts are made: it is worked out once for the whole
    def __enter__(s): s.old = kit.Mesh.shadow; kit.Mesh.shadow = lambda m, *a, **k: m
    def __exit__(s, *a): kit.Mesh.shadow = s.old
def pl(c): return ('brick', c if isinstance(c, float) else .95, 0) if c == 'brick' or isinstance(c, float) else ('plaster', c, 1)
def rows(first, other, n): return '/'.join([first] + [other] * (n - 1))
def house(l, n=5, st=3.4, wall=CREAM, roof=(SH, .88), pitch=17, first='P D P P', other='T T T T T T', back='w w w w w', deep=D, bal=(), bands=(), fire=.35, flues=(-6.9, -2.4, 2.2, 6.9), blind=False, mans=None, over=.35, seed=1, frontpitch=None, extra=(), rest='w w d w w', sill=.95):
    """One body across the plot: a front house, or the one behind the yard."""
    H = st * n + .7; q = dict(page=1, size=(W, deep, H), pitch=pitch, over=(over, 0), wall=pl(wall), roof=roof, plinth=('ashlar', .35), front=rows(first, other, n), back='' if blind else rows(rest, back, n), storey=st, sill=sill, seed=seed, mansard=mans, frontpitch=frontpitch,
        chimneys=tuple((x, .12 if i % 2 else -.10, .8) for i, x in enumerate(flues)), extra=((CO, tuple(bands)), *(('balcony', *b) for b in bal), *((('firewall', fire),) if fire else ()), *extra))
    return dwelling(l, **q)
def wing(l, length, wide, n, st, wall, roof=(FE, .95), seed=1):         # its roof falls to the yard, its back is the fire wall of the plot
    H = st * n + .3; m = dwelling(l, page=1, size=(length, wide, H), pitch=74, frontpitch=13, over=(.2, 0), wall=pl(wall), roof=roof, plinth=('ashlar', .3), front=rows('w d w w', 'w w w w', n) if length > 9 else rows('w d', 'w w', n), storey=st, sill=.95, seed=seed, chimneys=((length * .22, .42, .7),), extra=())
    return m
def paving(m, l, x0, y0, x1, y1, seed=1):
    if l > 2: return
    m.poly([(x0, y0, .05), (x1, y0, .05), (x1, y1, .05), (x0, y1, .05)], 'rubble', (.60, .575, .54) if seed % 2 else (.72, .68, .62))
    if l: return
    r = random.Random(seed); X, Y = lambda: r.uniform(x0 + 1.2, x1 - 1.2), lambda: r.uniform(y0 + 1.2, y1 - 1.2)
    x, y = X(), Y(); m.box(x - 1.1, y - .7, 0, x + 1.1, y + .7, 1.3, 'boards', .5)                       # the ash bin
    x, y = X(), Y(); [m.beam((x + s * 1.3, y, 0), (x + s * 1.3, y, 2.0), .09, .09, 'boards', .6) for s in (-1, 1)]; m.beam((x - 1.4, y, 1.95), (x + 1.4, y, 1.95), .07, .07, 'boards', .6)       # for beating carpets
    if seed % 3 == 0: x, y = X(), Y(); m.box(x - 1.6, y - 1.0, 0, x + 1.6, y + 1.0, 2.3, 'boards', .75, top='felt')
def far(m, body, wall, roof):                                           # the farthest level of one body: walls, two slopes
    x0, y0, x1, y1, H, R, yr = body; w, c, a = pl(wall); k = dict(plain=True)
    for q in ([(x0, y0, -1), (x1, y0, -1), (x1, y0, H), (x0, y0, H)], [(x1, y1, -1), (x0, y1, -1), (x0, y1, H), (x1, y1, H)]): m.poly(q, w, dim(c, .84), a, **k)
    for q in ([(x1, y0, -1), (x1, y1, -1), (x1, y1, H), (x1, yr, R), (x1, y0, H)], [(x0, y1, -1), (x0, y0, -1), (x0, y0, H), (x0, yr, R), (x0, y1, H)]): m.poly(q, w, dim(c, .80), a, **k)
    m.poly([(x0, y0, H), (x1, y0, H), (x1, yr, R), (x0, yr, R)], *roof, .5, **k); m.poly([(x1, y1, H), (x0, y1, H), (x0, yr, R), (x1, yr, R)], *roof, .5, **k)
def lot(total=40.0, front={}, side=1, wings=(4, 3.2, 5.6), rear=None, yard=OCHRE, wroof=(FE, .95), seed=1, both=False):
    """front: of house(); side: 1 the wing stands towards +x; wings: storeys, their height, width; rear: of house(), None: there is none; both: a wing on either side."""
    fd = front.get('deep', D); rd = (rear or {}).get('deep', 9.6) if rear else 0; y0 = -total / 2 + fd; y1 = total / 2 - rd; n, st, wide = wings
    def f(l):
        m = Mesh(1); m.coarse = l > 1
        with Bare():
            if l == 3:
                for q, a, b, back in ((front, -total / 2, y0, 0), *(((rear, y1, total / 2, 1),) if rear else ())):
                    H = q.get('st', 3.4) * q.get('n', 5) + .7; R = H + (q['mans'][0] + 1.0 if q.get('mans') else (b - a) / 2 * math.tan(math.radians(q.get('pitch', 17)))) ; far(m, (-W / 2, a, W / 2, b, H, R, (a + b) / 2), q.get('wall', CREAM), q.get('roof', (SH, .88)))
            else:
                m.put(house(l, **front), 0, (0, -total / 2 + fd / 2, 0))
                if rear: m.put(house(l, **{**dict(deep=9.6, blind=True, first='w w d w w', other='w w w w w', flues=(-6.9, 6.9), fire=.3, over=.25), **rear, **(dict(other='w w' if both else 'w w w') if l == 2 else {})}), 0, (0, y1 + rd / 2, 0))
            for s in ((side, -side) if both else (side,)):
                L = y1 - y0
                if l == 3:
                    H = st * n + .3; a, b = sorted((s * W / 2, s * (W / 2 - wide))); w, c, t = pl(yard); inner = s * (W / 2 - wide); q = [(inner, y1 if s > 0 else y0, -1), (inner, y0 if s > 0 else y1, -1), (inner, y0 if s > 0 else y1, H), (inner, y1 if s > 0 else y0, H)]
                    m.poly(q, w, dim(c, .7), t, plain=True); o = s * W / 2; q = [(o, y0, -1), (o, y1, -1), (o, y1, H + 1.2), (o, y0, H + 1.2)]; m.poly(q if s > 0 else q[::-1], 'brick', .8, 0, plain=True); q = [(inner, y0, H), (o, y0, H + 1.2), (o, y1, H + 1.2), (inner, y1, H)]; m.poly(q if s > 0 else q[::-1], *wroof, 0, plain=True)
                    if not rear: q = [(b, y1, -1), (a, y1, -1), (a, y1, H + .6), (b, y1, H + .6)]; m.poly(q, 'brick', .8, 0, plain=True)
                else: m.put(wing(l, L, wide, n, st, yard, wroof, seed + s), -s * math.pi / 2, (s * (W / 2 - wide / 2), (y0 + y1) / 2, 0))
        if l < 3:                                                       # the walls towards the neighbours are bare brick
            for a, b, q in ((-total / 2, y0, front), *(((y1, total / 2, rear),) if rear else ())):
                H = q.get('st', 3.4) * q.get('n', 5) + .6
                for s in (-1, 1): x = s * (W / 2 + .02); v = [(x, a, -1), (x, b, -1), (x, b, H), (x, a, H)]; m.poly(v if s > 0 else v[::-1], 'brick', (.80, .76, .72), 0)
            for s in ((side, -side) if both else (side,)): x = s * (W / 2 + .02); v = [(x, y0, -1), (x, y1, -1), (x, y1, st * n + .9), (x, y0, st * n + .9)]; m.poly(v if s > 0 else v[::-1], 'brick', (.74, .69, .64), 0)
        paving(m, l, -W / 2 + .1, y0 - .2, W / 2 - .1, y1 + (.2 if rear else 0), seed)
        if l < 3 and not rear: m.box(-W / 2, y1 - .3, -1, W / 2, y1, 2.4, 'brick', .8)
        m.shadow(rays=(26, 16, 10, 8)[l], reach=7.0, strength=.60); return m
    f.bodies = [(-W / 2, W / 2, -total / 2, y0, front.get('st', 3.4) * front.get('n', 5) + .7, front.get('n', 5))] + ([(-W / 2, W / 2, y1, total / 2, rear.get('st', 3.4) * rear.get('n', 5) + .7, rear.get('n', 5))] if rear else []) + [(*sorted((s * W / 2, s * (W / 2 - wide))), y0, y1, st * n + .3, n) for s in ((side, -side) if both else (side,))]
    return f
def corner(n=5, st=3.4, wall=CREAM, roof=(SH, .88), other='T', cut=3.4, rise=3.0, tower=None, first='P', seed=1, bands=(), mans=0):
    """A house at a crossing: two fronts and the cut corner between them, a ridge that turns with them. tower: (height, width) of a turret over the corner, or 'dome'."""
    h = W / 2; H = st * n + .7; e = .35; w, c, a = pl(wall)
    def f(l):
        m = Mesh(1); m.coarse = l > 1; k = dict(plain=l > 2); r = random.Random(seed)
        P = [(h, h), (-h, h), (-h, -h + cut), (-h + cut, -h), (h, -h)]     # right back, left back, then round the corner
        for i in range(5):
            p, q = P[i], P[(i + 1) % 5]; blind = i in (0, 4); m.poly([(*p, -1.5), (*q, -1.5), (*q, H), (*p, H)], 'brick' if blind else w, .82 if blind else c, 0 if blind else a, **k)
            if blind: continue
            d = math.dist(p, q); al = (( q[0] - p[0]) / d, (q[1] - p[1]) / d, 0); out = (al[1], -al[0]); nx = 1 if i == 2 else 4
            if l < 2:                                                   # string courses and the cornice
                for z, o_, t in (*((b, .10, .18) for b in bands), (H - .35, .30, .35)): A, B = [(v[0] + out[0] * o_, v[1] + out[1] * o_) for v in (p, q)]; m.poly([(*A, z), (*B, z), (*B, z + t), (*A, z + t)], 'plaster', 1.05, a); m.poly([(*A, z + t), (*B, z + t), (*q, z + t), (*p, z + t)], 'plaster', .9, a); m.poly([(*p, z), (*q, z), (*B, z), (*A, z)], 'plaster', .7, a)
            if l == 3: continue
            for s in range(n):
                for j in range(nx):
                    u = d * (j + .5) / nx; cell, cw, ch, z = ('shop', 2.4, 2.4, .15) if s == 0 and (nx > 1 or first == 'P') else ('tall', 1.05, 1.8, s * st + .95)
                    if s == 0 and i == 2: cell, cw, ch = 'doorg', 1.5, 2.6
                    o = (p[0] + al[0] * (u - cw / 2) + out[0] * .05, p[1] + al[1] * (u - cw / 2) + out[1] * .05, z); m.cell(o, al, (0, 0, 1), cw, ch, cell)
                    if l == 0: F = lambda x, z, o_: (p[0] + al[0] * x + out[0] * o_, p[1] + al[1] * x + out[1] * o_, z); m.poly([F(u - cw / 2 - .12, z + ch, .16), F(u + cw / 2 + .12, z + ch, .16), F(u + cw / 2 + .12, z + ch + .16, .16), F(u - cw / 2 - .12, z + ch + .16, .16)], 'plaster', 1.05, a)
                if l < 2 and s in (1, 2) and i == 2: x, y = (p[0] + q[0]) / 2 + out[0] * .6, (p[1] + q[1]) / 2 + out[1] * .6; m.box(-1.3, -.55, s * st + .1, 1.3, .55, s * st + .25, 'plaster', .9, turn=math.atan2(al[1], al[0]), at=(x, y, 0), bottom=True); m.box(-1.3, -.55, s * st + .25, 1.3, -.50, s * st + 1.2, 'flat', .08, turn=math.atan2(al[1], al[0]), at=(x, y, 0))
        z = H; C = (0, 0, H + rise + mans); E = e if l < 3 else 0; X, Y = (h, 0, C[2]), (0, h, C[2]); A, B, C1, D1 = (-h - E, h, z), (-h - E, -h + cut - E * .4, z), (-h + cut - E * .4, -h - E, z), (h, -h - E, z)
        if mans:                                                        # a steep foot of the roof, then a flat top
            g = lambda v, t=.17: (v[0] if v[0] == h else v[0] * (1 - t), v[1] if v[1] == h else v[1] * (1 - t), z + mans)
            for a_, b_ in ((A, B), (B, C1), (C1, D1)): m.poly([a_, b_, g(b_), g(a_)], *roof, .5, **k)
            A, B, C1, D1 = g(A), g(B), g(C1), g(D1)
        for q in ([C1, D1, X, C], [B, C1, C], [A, B, C, Y], [C, X, (h, h, z)], [C, (h, h, z), Y]): m.poly(q, *roof, .5, **k)
        m.poly([(h, -h, H), (h, h, H), X] + ([(h, D1[1], D1[2])] if mans else []), 'brick', .82, **k); m.poly([(h, h, H), (-h, h, H)] + ([(A[0], h, A[2])] if mans else []) + [Y], 'brick', .82, **k)
        if l < 2:
            for t in (-5.5, -1.5, 3.0): m.box(h - .6, t, H, h - .05, t + 1.2, C[2] * .6 + H * .4 + .7 + (1 - abs(t) / 7.9) * rise * .4, 'brick', .9, top='felt'); m.box(t, h - .6, H, t + 1.2, h - .05, C[2] * .6 + H * .4 + .7 + (1 - abs(t) / 7.9) * rise * .4, 'brick', .9, top='felt')
        if tower and l < 3:
            x = -h + cut * .5 + 1.0; n_ = (12, 8, 6)[l]; th, tw = (tower[0], tower[1]) if isinstance(tower, tuple) else (3.0, 2.3); m.pole((x, x, H - .3), (x, x, H + th), tw, tw, n_, 'plaster', c, a, cap=False)
            Q = [(tw * 1.12, H + th), (tw * 1.02, H + th + tw * .75), (tw * .62, H + th + tw * 1.35), (.16, H + th + tw * 1.75), (.05, H + th + tw * 2.9)] if tower == 'dome' else [(tw * 1.15, H + th), (.05, H + th + tw * 2.4)]
            for (r0, z0), (r1, z1) in zip(Q, Q[1:]): m.pole((x, x, z0), (x, x, z1), r0, r1, n_, SH if roof[0] == FE else roof[0], (.62, .78, .70) if roof[0] == SH else roof[1], cap=False)
        elif tower: x = -h + cut * .5 + 1.0; m.pole((x, x, H), (x, x, H + 7), 2.2, .3, 4, *roof, plain=True)
        m.shadow(rays=(26, 16, 10, 8)[l], reach=5.0); return m
    f.bodies = [(-h, h, -h, h, H, n)]; return f
def villa(l, wall=CREAM, n=2, roof=(PN, .95), pitch=40, flat=False, seed=1):
    if flat:                                                            # Saska Kepa, the thirties: white cubes with bands of windows and a terrace on the roof
        m = Mesh(1); m.coarse = l > 1; k = dict(plain=l > 2); w = ('plaster', wall, .4); H = 3.1 * n + .5
        m.box(-6.2, -4.6, -1, 3.2, 4.8, H, *w, top='felt', **k); m.box(3.2, -2.4, -1, 6.2, 4.8, H - 3.1, *w, top='felt', **k)
        if l < 2: m.box(-6.2, -4.6, H, 3.2, -4.4, H + .5, *w); m.box(-6.2, 4.6, H, 3.2, 4.8, H + .5, *w); m.box(-6.2, -4.6, H, -6.0, 4.8, H + .5, *w); m.box(3.0, -4.6, H, 3.2, 4.8, H + .5, *w); m.box(-4.9, -5.8, 3.1, -1.2, -4.6, 3.3, *w, bottom=True); m.box(-4.9, -5.8, 3.3, -1.2, -5.74, 4.2, 'flat', .5); m.box(-1.0, .5, H, 2.2, 3.8, H + 2.3, *w, top='felt')
        if l < 3:
            for s in range(n):
                for x in (-5.6, -4.3, -3.0, -1.7, 1.2): m.cell((x, -4.65, s * 3.1 + .9), (1, 0, 0), (0, 0, 1), 1.25, 1.5, 'tall' if x != 1.2 or s else 'doorg')
                if l < 2: [m.cell((3.25, y, s * 3.1 + .9 + (3.1 if s == 0 and n > 2 else 0)), (0, 1, 0), (0, 0, 1), 1.1, 1.4, 'window6') for y in (-1.6, 1.4) if s or n > 2]; [m.cell((x, 4.85, s * 3.1 + .9), (-1, 0, 0), (0, 0, 1), 1.0, 1.4, 'window6') for x in (-4.0, -1.0, 2.0)]; [m.cell((-6.25, y, s * 3.1 + .9), (0, -1, 0), (0, 0, 1), 1.0, 1.4, 'window6') for y in (3.4, .4)]
        m.shadow(rays=24 if l < 2 else 10); return m
    return dwelling(l, page=1, size=(12.4, 9.6, 3.2 * n), pitch=pitch, ends=(('hip', pitch + 6), ('hip', pitch + 6)), over=(.6, .6), wall=('plaster', wall, 1), roof=roof, plinth=('rubble', .6), front=rows('W D W W', 'W W W W', n), back=rows('w w d w', 'w w w w', n), left=rows('w w', 'w w', n), right=rows('w w', 'w w', n), storey=3.1, sill=.95, chimneys=((-2, .05, .9), (3, .05, .9)), extra=(('porch', -.12, 3.0, 1.8), ('cross', .22, 4.0, 1.9), ('dormer', -3.0, 1.5, 1.2)), seed=seed)
F_ = dict
def set_(stem, walls, roof, n, st, pitch=17, mans=None, yard=None, wroof=(FE, .95), other='T T T T T T', backs='brick', cornermans=0, rise=3.0, over=.35, villa_=(PL, .92)):
    """The same plots in another country's dress: three deep ones, two short ones, two corners, two villas."""
    a, b, c = walls; yard = yard or a; H = st * n; o2 = ' '.join(other.split()[:-1]); M = {}
    f = lambda w, k, first, o, sd, **q: F_(n=k, st=st, wall=w, first=first, other=o, roof=roof, pitch=pitch, mans=mans, over=over, bands=(st - .05,), seed=sd, **q)
    M[f'Lot_{stem}_1'] = lot(40, f(a, n, 'P D P P', other, 21, bal=((0, st + .2),)), 1, (n - 1, st - .2, 5.4), F_(n=n - 1, st=st - .1, wall=backs, roof=wroof), yard, wroof, seed=21)
    M[f'Lot_{stem}_2'] = lot(40, f(b, n, 'P A P P', o2, 22, bal=((-.2, st + .2), (.2, 2 * st + .2))), -1, (n, st - .3, 5.6), F_(n=n, st=st - .2, wall=yard, roof=wroof), backs, wroof, seed=23)
    M[f'Lot_{stem}_3'] = lot(40, f(c, n - 1, 'P P D P', other, 23), 1, (n - 1, st - .2, 4.8), F_(n=n - 1, st=st - .1, wall=backs, roof=wroof, other='w w w'), yard, wroof, seed=25, both=True)
    M[f'Lotshort_{stem}_1'] = lot(26, f(b, n - 1, 'P D P P', o2, 24, bal=((0, st + .2),)), 1, (n - 1, st - .3, 5.4), None, yard, wroof, seed=27)
    M[f'Lotshort_{stem}_2'] = lot(26, f(c, n, 'w A P P', other, 25), -1, (n - 2, st - .2, 5.2), None, backs, wroof, seed=29)
    M[f'Corner_{stem}_1'] = corner(n, st, a, roof, tower='dome' if stem in ('German', 'French', 'Prussian') else (2.6, 2.0), bands=(st - .05,), rise=rise, mans=cornermans, seed=31); M[f'Corner_{stem}_2'] = corner(n - (n > 4), st, b, roof, bands=(st - .05,), rise=rise, mans=cornermans, seed=32)
    M[f'Villa_{stem}_1'] = lambda l: villa(l, a if a != 'brick' else CREAM, 2, villa_, 46, seed=33); M[f'Villa_{stem}_2'] = lambda l: villa(l, c if c != 'brick' else STONE, 2, villa_, 40, seed=34)
    return M
MODELS = {
 # Warsaw, Lodz, Krakow, Lublin: plaster in ochres and greys, roofs of sheet and felt
 'Lot_Polish_1': lot(40, F_(n=5, wall=CREAM, bal=((-.17, 3.6), (.17, 7.0), (-.17, 10.4)), bands=(3.4, 13.8), seed=1), 1, (4, 3.3, 5.4), F_(n=4, st=3.3, wall=OCHRE, roof=(FE, .95)), OCHRE, seed=1),
 'Lot_Polish_2': lot(40, F_(n=4, st=3.6, wall=GREY, first='P A P P', other='T T T T T', roof=(SH, .80), pitch=21, bal=((0, 3.8), (0, 7.4)), bands=(3.5,), seed=2), -1, (4, 3.2, 5.8), F_(n=4, st=3.2, wall='brick', roof=(FE, .9)), DUN, seed=2),
 'Lot_Polish_3': lot(40, F_(n=5, st=3.6, wall=SAND, first='P P D P', other='T T T T T', roof=(SH, .95), pitch=15, bal=((-.40, 3.6), (.40, 3.6)), bands=(3.6, 14.4), seed=3), 1, (4, 3.3, 4.8), F_(n=5, st=3.3, wall=SMOKE, other='w w w'), SMOKE, seed=3, both=True),
 'Lot_Polish_4': lot(40, F_(n=3, st=3.8, wall=(1.0, .95, .80), first='P A P P', other='T T T T T T', roof=(SH, .85), pitch=26, bands=(3.7,), seed=4), -1, (3, 3.3, 5.6), F_(n=3, st=3.2, wall=OCHRE, roof=(FE, 1.0)), CREAM, seed=5),
 'Lot_Polish_5': lot(40, F_(n=6, st=3.2, wall=(1.0, .99, .95), first='P P D P', other='w w w w w w', roof=(FE, .92), pitch=5, over=.12, fire=.6, bal=tuple((x, 3.3 + 3.2 * i) for i in (0, 2) for x in (-.42, .42)), seed=5), 1, (5, 3.1, 5.0), F_(n=5, st=3.1, wall=GREY, roof=(FE, .9), pitch=6), GREY, seed=6),
 'Lot_Polish_6': lot(40, F_(n=4, st=3.3, wall='brick', first='P D P w', other='w w w w w w', roof=(FE, 1.0), pitch=18, bands=(3.3,), seed=6), -1, (3, 3.2, 5.6), F_(n=4, st=3.2, wall='brick', roof=(FE, .85)), 'brick', seed=9),
 'Lotshort_Polish_1': lot(26, F_(n=4, st=3.5, wall=ROSE, first='P D P P', other='T T T T T', roof=(SH, .88), pitch=20, bal=((0, 3.7),), bands=(3.4,), seed=11), 1, (3, 3.3, 5.4), None, OCHRE, seed=11),
 'Lotshort_Polish_2': lot(26, F_(n=5, st=3.3, wall=STONE, first='P A P P', other='T T T T T T', roof=(SH, .78), pitch=17, bal=((-.17, 6.9), (.17, 6.9)), bands=(3.3, 13.4), seed=12), -1, (5, 3.2, 5.2), None, GREY, seed=12, both=True),
 'Lotshort_Polish_3': lot(26, F_(n=3, st=3.6, wall=OCHRE, first='P P D P', other='T T T T T', roof=(FE, .95), pitch=24, bands=(3.5,), seed=13), -1, (2, 3.2, 5.4), None, 'brick', seed=13),
 'Corner_Polish_1': corner(5, 3.4, CREAM, (SH, .88), tower='dome', bands=(3.4, 13.8), seed=1),
 'Corner_Polish_2': corner(4, 3.6, GREY, (SH, .80), bands=(3.5,), seed=2),
 'Corner_Polish_3': corner(6, 3.4, SAND, (SH, .95), tower=(2.6, 2.0), bands=(3.4, 17.0), seed=3),
 'Corner_Polish_4': corner(5, 3.2, (1.0, .99, .95), (FE, .92), cut=2.0, rise=.7, seed=4),
 'Villa_Polish_1': lambda l: villa(l, CREAM, 2, seed=1), 'Villa_Polish_2': lambda l: villa(l, (1.05, 1.04, 1.0), 2, flat=True), 'Villa_Polish_3': lambda l: villa(l, OCHRE, 2, (PL, .92), 48, seed=3),
}
BRK = .95
MODELS |= set_('Prussian', (STONE, OCHRE, BRK), (PN, .90), 4, 3.4, 40, yard=GREY)                                     # Danzig, Poznan, Koenigsberg, Stettin: tiles
MODELS |= set_('Silesian', (.98, SMOKE, .90), (FE, .95), 4, 3.2, 22, yard=.92, other='w w w w w w')                    # Kattowitz: brick and soot
MODELS |= set_('German', (CREAM, SAND, STONE), (PL, .88), 5, 3.6, 66, mans=(3.0, 14), yard=GREY, cornermans=3.0, rise=1.2)       # Berlin, Breslau, Leipzig, Vienna
MODELS |= set_('French', ((1.0, .96, .86), (.98, .94, .84), STONE), (SL, .98), 6, 3.0, 70, mans=(2.9, 12), yard=STONE, wroof=(SH, .95), other='S S S S S S', over=.25, cornermans=2.9, rise=1.0, villa_=(SL, 1.0))
MODELS |= set_('Dutch', (.92, .86, CREAM), (PN, .92), 4, 3.2, 38, yard=.90, other='W W W W W', wroof=(PN, .85))
MODELS |= set_('Nordic', (OCHRE, (1.0, .88, .62), ROSE), (SH, .80), 5, 3.2, 30, yard=OCHRE)
MODELS |= set_('British', (.86, .78, CREAM), (SL, .92), 4, 3.3, 34, yard=.80, other='W W W W W', wroof=(SL, .85), villa_=(SL, .95))       # London stock brick gone dark with soot
MODELS |= set_('Russian', ((1.0, .86, .58), (.98, .80, .70), (.84, .92, .82)), (SH, (.72, .84, .76)), 4, 3.7, 22, yard=(.96, .90, .78), wroof=(SH, (.88, .62, .55)))      # sheet painted green and red
MODELS |= set_('Mediterranean', ((1.0, .84, .58), (.98, .76, .62), (1.02, .98, .90)), (PN, 1.0), 5, 3.5, 17, yard=(.98, .88, .70), wroof=(PN, .95), other='S S S S S', villa_=(PN, 1.0))
# Old towns: a plot of 15.8 m holds two or three narrow houses, each with its own height, colour and roof. Old: Warsaw, Lublin, Lwow, Krakow; Hanse: Danzig, Thorn, Koenigsberg, Luebeck, with their gables to the street.
import west
P_ = lambda r, g, b: ('plaster', (r, g, b))
def old_(*u): return west.terrace(*u, D=11.6, total=15.8)
def e_(w, H, front, wall, roof=(PN, .92), pitch=38, **k): return west.s(w, H, front, wall=wall, roof=roof, pitch=pitch, st=3.0, **k)
def g_(w, H, front, wall, steps=0, roof=(PN, .95), pitch=58, **k): return west.g(w, H, front, wall=wall, roof=roof, pitch=pitch, st=3.1, steps=steps, **k)
o3, o4 = 'P D/T T/T T/w w', 'P D/T T/T T/T T/w w'; t3, t4 = 'D P/T T T/T T T/w w w', 'P D P/T T T/T T T/T T T/w w w'
MODELS |= {
 'Tenement_Old_1': old_(e_(5.0, 12.6, o3, P_(1.0, .80, .66)), e_(6.0, 15.4, t4, P_(1.02, .92, .66), pitch=30), e_(4.8, 12.2, o3, P_(.78, .86, .76))),
 'Tenement_Old_2': old_(e_(7.6, 15.6, t4, P_(.92, .88, .80), pitch=26), e_(8.2, 12.5, t3, P_(1.0, .74, .58), pitch=42)),
 'Tenement_Old_3': old_(g_(5.2, 12.2, o3, P_(1.02, .95, .78), pitch=50), e_(5.4, 12.8, o3, P_(.86, .70, .60)), e_(5.2, 15.2, o4, P_(.96, .90, .82), pitch=32)),
 'Tenement_Old_4': old_(e_(8.4, 12.4, t3, P_(.84, .86, .84), pitch=36), e_(7.4, 12.0, t3, P_(1.04, .84, .54), pitch=44)),
 'Tenement_Old_5': old_(e_(5.4, 9.6, 'D P/T T/w w', P_(1.0, .90, .74), pitch=46), e_(5.0, 12.4, o3, P_(.94, .66, .56)), g_(5.4, 9.8, 'P D/T T/w w', P_(.98, .96, .90), pitch=52)),
 'Tenement_Hanse_1': old_(g_(5.2, 12.4, 'P D/T T/T T/w w', ('brick', .95), 6), g_(5.4, 12.8, 'P D/T T/T T/w w', P_(1.02, .94, .78)), g_(5.2, 12.0, 'D P/T T/T T/w w', P_(.90, .74, .62), 5)),
 'Tenement_Hanse_2': old_(g_(7.8, 12.4, 'P D P/T T T/T T T/w w w', P_(1.0, .84, .60), 0, pitch=54), g_(8.0, 12.6, 'P D P/T T T/T T T/w w w', ('brick', .86), 7, pitch=54)),
 'Tenement_Hanse_3': old_(g_(5.4, 15.4, o4, P_(.88, .90, .86), 0), g_(5.0, 12.4, o3, ('brick', 1.0), 5), g_(5.4, 12.6, o3, P_(1.0, .92, .84))),
 'Tenement_Hanse_4': old_(g_(5.0, 9.4, 'D P/T T/w w', P_(1.02, .98, .88), 0), g_(5.6, 12.6, 'P D/T T/T T/w w', P_(.86, .62, .52), 6), g_(5.2, 9.6, 'P D/T T/w w', P_(.96, .86, .62), 0)),
}
def cornerold(w, H, front, side, wall, H2, front2, wall2, steps=0, pitch=50):
    """A corner of an old town: a deep house with its gable towards -y and its long side towards -x, a narrower one beside it."""
    q = dict(page=1, size=(W, w, H), pitch=pitch, over=(.12, .05), wall=(*wall, 0 if wall[0] == 'brick' else 1), roof=(PN, .95), left=front, right='w w' + '/w w' * front.count('/'), back=side, storey=3.05, sill=.9, plinth=('ashlar', .3), chimneys=((1.5, .1, .7), (-4.5, -.1, .7)), extra=((('firewall', .3, wall[0], wall[1], 'l', steps),) if steps else ()))
    def f(l):
        m = Mesh(1); m.coarse = l > 1
        with Bare(): m.put(dwelling(l, **q), math.pi / 2, (-W / 2 + w / 2, 0, 0)); a = west.s(W - w, H2, front2, wall=wall2, roof=(PN, .92), pitch=38, st=3.0); m.put(west.side(W - w, 11.6, H2, **a[3])(l)[0], 0, (w / 2, -W / 2 + 5.8, 0))
        m.shadow(rays=(22, 14, 8, 6)[l], reach=4.0); return m
    f.bodies = [(-W / 2, -W / 2 + w, -W / 2, W / 2, H, 4), (-W / 2 + w, W / 2, -W / 2, -W / 2 + 11.6, H2, 4)]; return f
MODELS |= {'Corner_Old_1': cornerold(8.0, 12.6, 'P D P/T T T/T T T/w w w', 'P T P T P/T T T T T/T T T T T/w w w w w', P_(1.0, .86, .62), 12.4, 'D P/T T/T T/w w', P_(.90, .74, .64)),
           'Corner_Old_2': cornerold(7.4, 9.6, 'P D/T T/w w', 'T T D T T/T T T T T/w w w w w', P_(.90, .92, .86), 12.6, 'P D P/T T T/T T T/w w w', P_(1.03, .93, .74)),
           'Corner_Hanse_1': cornerold(7.8, 12.4, 'P D P/T T T/T T T/w w w', 'T T D T T/T T T T T/T T T T T/w w w w w', ('brick', .95), 12.4, 'D P/T T/T T/w w', P_(1.02, .95, .80), 7, 54),
           'Corner_Hanse_2': cornerold(8.0, 9.6, 'P D P/T T T/w w w', 'P T D T P/T T T T T/w w w w w', P_(.98, .84, .66), 12.4, 'P D/T T/T T/w w', ('brick', .88), 6, 56)}
for _n, _h in (('Old_1', 13), ('Old_2', 14), ('Old_3', 13), ('Old_4', 12.4), ('Old_5', 11), ('Hanse_1', 12.4), ('Hanse_2', 12.5), ('Hanse_3', 13), ('Hanse_4', 11)): MODELS['Tenement_' + _n].bodies = [(-7.9, 7.9, -5.8, 5.8, _h, 4)]
def build(only=None): return {n: model(n, [f(l) for l in range(4)], thin=1, kind='house' if n.startswith('Villa') else 'big') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('city', build().values(), 'house')
