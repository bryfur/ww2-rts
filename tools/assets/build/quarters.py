# Barracks, hangars and tents of Great Britain, France, the Soviet Union, Italy and Spain (names and sizes from ww2-trees/MODELS5.md: company's house 74 x 19 m at most, staff and cookhouse 54 x 16, hangars about 44 x 34, doors towards -y).
# Sources: photographs on Wikimedia Commons, looked at for shape and colour only, nothing taken from them.
#  Italy: Ceva, Caserma Galliano (three storeys, ochre plaster, corners, string courses and window heads of red brick, stone foot, low hipped roof); Novara, Caserma Perrone (cream, round tiles).
#  Spain: Seville, barracks of the 14th artillery regiment (ochre brick, higher pavilions with flat tops in the middle and at both ends, lower links); La Coruna (red plaster, stone round the windows).
#  Britain: Connaught Barracks, Dover (parallel long houses under gabled slate roofs with many chimneys); Fulwood Barracks, Preston (stone, two storeys). The iron veranda along the front is ground's and general knowledge, none of these pictures shows it.
#  HangarBritish_1: Bramham Moor aerodrome (1917: low bowed roof on lattice trusses, raking struts along the sides, a band of windows under the eaves, tarred doors over the whole gable) and Hooton Park (brick piers, two spans side by side); span of the real
#    ones about 24 m, length 52 m (170 ft: Historic England on Duxford). HangarBritish_2: Type C of 1934, 300 x 152 ft and 35 ft high (Wikipedia), Leeming: offices of concrete along the side, steel doors, door rails on gantries; ours is cut to 44 x 34 m.
#  HangarFrench_1: a hangar of the RAF in France, 1939-40 (photograph C1534: steel lattice, columns that branch, glazed bands). HangarSpanish_1: the old hangars of Barajas (two flat arches side by side, a band of windows over the doors).
#  Guessed: HangarItalian_1 (ochre walls, low gable, after a hangar at Desenzano of unknown date), HangarSoviet_1 (timber arches down to the ground), Barracks_Soviet, all cookhouses, all tents but the round British one, all heights.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sacred import *
from garrison import *
RED = ('brick', .94)
def veranda(m, l, L, D, st, floors, deep=2.6, col=(.10, .14, .11)):        # cast iron before every storey, a lean-to roof over the highest
    if l == 3: return
    y0, y1 = -D / 2, -D / 2 - deep; n = round(L / (3.2 if l == 0 else 6.4 if l == 1 else 24)); X = np.linspace(-L / 2 + .3, L / 2 - .3, n + 1); top = st * floors - .5
    for x in X: m.beam((x, y1 + .12, -.4), (x, y1 + .12, top), .12, .12, 'flat', col, ends=False)
    for i in range(1, floors):
        z = st * i - .1; m.box(-L / 2, y1, z - .16, L / 2, y0, z, 'boards', .62, bottom=True)
        if l < 2: m.beam((-L / 2, y1 + .12, z + 1.0), (L / 2, y1 + .12, z + 1.0), .06, .06, 'flat', col, ends=False); [m.beam((x, y1 + .12, z), (x, y1 + .12, z + 1.0), .03, .03, 'flat', col, ends=False) for x in (np.arange(-L / 2 + .4, L / 2, .8) if l == 0 else ())]
    m.poly([(-L / 2 - .3, y1 - .3, top), (L / 2 + .3, y1 - .3, top), (L / 2 + .3, y0, top + .9), (-L / 2 - .3, y0, top + .9)], 'slate', .92, 0, (1, 0, 0)); m.poly([(L / 2 + .3, y1 - .3, top - .06), (-L / 2 - .3, y1 - .3, top - .06), (-L / 2 - .3, y0, top + .84), (L / 2 + .3, y0, top + .84)], 'boards', .5, 0, (1, 0, 0))
def block(L, D, H, st, n, floors, wall, roof, pitch, seed, cell='T', ends=HIP(24), pav=(), up=0.0, out=1.2, trim=None, corner=None, ver=0, vents=0, doors=None, chim=None):
    """A barracks house: pav = pavilions (x, width) that stand out `out` and rise `up` over the eaves with a flat top; trim: the stuff of the string courses; corner: of the corners; ver: veranda before it; vents: louvres on the ridge."""
    ex = [('bands', tuple(st * i - .15 for i in range(1, floors)), *trim, .28)] if trim and floors > 1 else []; ex += [('cornice', (), *trim, .22, .4, 'fblr')] if trim else []; ex += [('quoins', *corner)] if corner else []
    q = house_(L, D, H, st, n, floors, c=cell, pitch=pitch, ends=ends, wall=wall, roof=roof, dormers=0, extra=tuple(ex), **({'doors': doors} if doors else {}))
    def f(l, ruin=False):
        m = q(l, ruin)
        if ruin: return m
        for x, w in pav:
            h = House(m, l, w, 0, H, *wall, x, -D / 2 - out); z = H + up; y1 = -D / 2 + (1.0 if up < 1 else D * .75); m.box(x - w / 2, -D / 2 - out, -1.5, x + w / 2, y1, z, *wall, sides='flr' if up < 1 else 'flrb', top='felt', plain=l > 2)
            if up > 1 and l < 3:                                        # the parapet round the flat top, its cornice
                for a, b, c, d in ((x - w / 2 - .15, -D / 2 - out - .15, x + w / 2 + .15, -D / 2 - out + .25), (x - w / 2 - .15, y1 - .25, x + w / 2 + .15, y1 + .15), (x - w / 2 - .15, -D / 2 - out, x - w / 2 + .25, y1), (x + w / 2 - .25, -D / 2 - out, x + w / 2 + .15, y1)): m.box(a, b, z - .1, c, d, z + .75, wall[0], dim(wall[1], .94) if not isinstance(wall[1], (int, float)) else wall[1] * .94, bottom=True)
            if corner and l < 2: [m.box(min(e, e - s * .55), -D / 2 - out - .05, 0, max(e, e - s * .55), -D / 2 - out + .3, z - .1, *corner, top=False) for s in (-1, 1) for e in (x + s * (w / 2 + .04),)]
            if l < 3: [h.cell('f', u, .1 if i == 0 and u == 0 else 1.0 + st * i, 1.2 if i or u else 1.9, 1.75 if i or u else 2.7, ('arch' if i == floors - 1 else 'tall') if i or u else 'gated', 2) for i in range(floors) for u in ((-w * .3, 0, w * .3) if l < 2 or i == 0 else (0,))]
        if ver: veranda(m, l, L, D, st, floors)
        if vents and l < 3: R = H + D / 2 * math.tan(math.radians(pitch)); [m.box(x - 1.4, -.7, R - .5, x + 1.4, .7, R + .9, 'boards', .7, top='slate') for x in np.linspace(-L * .3, L * .3, vents)]
        if chim and l < 3: x, y, z = chim; m.box(x - .9, y - .9, -1, x + .9, y + .9, 4, *RED); m.pole((x, y, 4), (x, y, z), .7, .5, (10, 7, 5)[l], 'brick', .9)
        return m
    return f
OC, FR, GREY, WHI = [('plaster', c, 1) for c in ((1.08, .84, .46), (1.0, .66, .52), (.90, .90, .86), (1.06, 1.05, 1.0))]; YB = ('ashlar', (1.0, .78, .50), 0); BR = ('brick', 1.0); STONE = ('ashlar', 1.02); PNT, SLT = ('pan', 1.0), ('slate', .97); RB = ('brick', .94, 0); GAB = ('gable', 'gable')
HOUSES5 = {
 'Barracks_British': [block(72, 13, 7.6, 3.7, 23, 2, RB, SLT, 36, 91, 'W', GAB, trim=('ashlar', .95), ver=1, doors=(3, 8, 14, 19)), block(50, 12.6, 8.0, 3.8, 15, 2, RB, SLT, 36, 92, 'W', GAB, pav=((0, 9),), trim=STONE, corner=STONE), block(48, 13.4, 5.4, 5.4, 13, 1, RB, SLT, 38, 93, 'T', GAB, trim=('ashlar', .95), vents=3, chim=(20.5, 9.0, 14))],
 'Barracks_Italian': [block(72, 15, 11.6, 3.8, 21, 3, OC, PNT, 20, 94, 'T', HIP(22), pav=((0, 10),), out=.8, trim=BR, corner=BR), block(48, 14, 7.8, 3.8, 14, 2, FR, PNT, 20, 95, 'S', HIP(22), pav=((0, 9),), out=.8, trim=STONE, corner=STONE), block(48, 14, 5.2, 5.2, 13, 1, OC, PNT, 20, 96, 'T', HIP(22), trim=BR, corner=BR, chim=(20, 8.6, 13))],
 'Barracks_Spanish': [block(72, 14, 8.2, 4.0, 21, 2, YB, PNT, 22, 97, 'T', HIP(24), pav=((-31.4, 10), (0, 14), (31.4, 10)), up=3.4, trim=('brick', (1.3, 1.1, .8)), corner=('brick', (1.25, 1.02, .74))), block(48, 13.5, 8.2, 4.0, 13, 2, YB, PNT, 22, 98, 'T', HIP(24), pav=((0, 12),), up=3.2, trim=('brick', (1.3, 1.1, .8))), block(48, 14, 5.2, 5.2, 13, 1, WHI, PNT, 22, 99, 'T', HIP(24), trim=BR, corner=BR, chim=(20, 8.6, 13))],
 'Barracks_Soviet': [block(72, 15, 11.4, 3.7, 23, 3, GREY, ('sheet', (.62, .66, .66)), 24, 101, 'T', HIP(26), pav=((-24, 8), (24, 8)), out=.6, trim=('plaster', 1.06)), block(50, 14, 7.8, 3.8, 15, 2, WHI, ('sheet', (.62, .66, .66)), 24, 102, 'T', HIP(26), pav=((0, 12),), up=.8, trim=('plaster', (1.0, .98, .92))), block(48, 14, 5.4, 5.4, 13, 1, GREY, ('sheet', (.80, .56, .48)), 24, 103, 'T', HIP(26), trim=('plaster', 1.06), chim=(20, 8.6, 14))]}
# ---- hangars
TAR = (.075, .070, .062)
def doors(m, l, x0, x1, y, z, n, mat, tint, glass=False):                 # leaves that slide in two planes
    n = n if l < 2 else max(2, n // 2) if l == 2 else 1; w = (x1 - x0) / n
    for i in range(n):
        o = y - (.30 if i % 2 else 0); m.poly([(x0 + w * i, o, -.2), (x0 + w * (i + 1), o, -.2), (x0 + w * (i + 1), o, z), (x0 + w * i, o, z)], mat, tint if i % 2 else tuple(c * .93 for c in tint), 0, plain=l > 2 or (l == 2 and mat != 'flat'))
        if l < 2: [m.beam((x0 + w * i + .06, o - .06, 0), (x0 + w * i + .06, o - .06, z), .10, .08, 'flat', tuple(c * .4 for c in tint), ends=False)]; m.beam((x0 + w * i, o - .06, z * .5), (x0 + w * (i + 1), o - .06, z * .5), .08, .08, 'flat', tuple(c * .4 for c in tint), ends=False)
        if glass and l < 3: m.cell((x0 + w * i + w * .12, o - .04, z * .62), (1, 0, 0), (0, 0, 1), w * .76, z * .22, 'shop')
def bows(m, l, spans, D, H, rise, roof, gable, side, tar):                # roofs in flat arches over spans [(x0, x1)], the arch across the front
    n = (12, 8, 4, 2)[l]
    for x0, x1 in spans:
        A = [(x0 + (x1 - x0) * i / n, H + rise * (1 - (2 * i / n - 1) ** 2)) for i in range(n + 1)]
        for (a, za), (b, zb) in zip(A, A[1:]): m.poly([(a, -D / 2 - .4, za), (b, -D / 2 - .4, zb), (b, D / 2 + .4, zb), (a, D / 2 + .4, za)], *roof, .5, (0, 1, 0), plain=l > 2)
        for y, s in ((-D / 2, -1), (D / 2, 1)):
            q = [(a, y, z) for a, z in A]; q = q if s > 0 else q[::-1]; m.poly(q, *gable, 0, plain=l > 2)
            if l < 2: [m.beam((a, y + s * .45, za - .12), (b, y + s * .45, zb - .12), .10, .30, 'flat', tar, ends=False) for (a, za), (b, zb) in zip(A, A[1:])]
def wreck(l, L, D, H, mat, tint, seed, steel=True):
    m = Mesh(1); m.coarse = l > 1; shell(m, l, L, D, H, mat, tint, seed, low=.2); r = random.Random(seed)
    if l < 2: frame(m, l, [((x, -D / 2 + 1, H * r.uniform(.8, 1)), (x + r.uniform(-3, 3), r.uniform(-4, 4), r.uniform(.6, 3))) for x in np.arange(-L / 2 + 2, L / 2, 5)] + [((x, D / 2 - 1, H * r.uniform(.8, 1)), (x + r.uniform(-3, 3), r.uniform(0, 5), r.uniform(.6, 3))) for x in np.arange(-L / 2 + 2, L / 2, 5)], .28, RUSTY if steel else (.03, .026, .022))
    return m.shadow(rays=12 if l < 2 else 6)
def hangar_gb1(l, ruin=False):
    L, D, H = 44.0, 34.0, 6.2
    if ruin: return wreck(l, L, D, H, 'brick', .6, 111, False)
    m = Mesh(1); m.coarse = l > 1; bows(m, l, ((-22, 0), (0, 22)), D, H, 3.4, ('felt', (1.0, 1.02, .92)), ('flat', TAR), None, TAR); h = House(m, l, L, D, H, 'plaster', (.80, .76, .62), 1.0); h.walls('blr'); n = 11
    if l < 3:
        [h.cell(s, -D / 2 + D * (i + .5) / n, 3.9, 2.5, 1.5, 'shop', 2) for s in 'lr' for i in range(n)]
        for s in (-1, 1):                                               # raking struts against the thrust of the roof
            for i in range(n + 1 if l < 2 else 4): y = -D / 2 + .3 + (D - .6) * i / (n if l < 2 else 3); m.beam((s * (L / 2 + 2.3), y, -.2), (s * (L / 2 + .1), y, H - .4), .24, .30, 'flat', TAR, ends=False); m.beam((s * (L / 2 + .12), y, 0), (s * (L / 2 + .12), y, H), .2, .2, 'flat', TAR, ends=False) if l < 2 else None
    for x0, x1 in ((-21.6, -.4), (.4, 21.6)): doors(m, l, x0, x1, -D / 2 - .1, H - .3, 6, 'flat', (.105, .098, .080))
    if l < 3: [m.box(x - .4, -D / 2 - .5, -1, x + .4, -D / 2 + .5, H + .2, 'brick', .9) for x in (-22, 0, 22)]
    return m.shadow(rays=14 if l < 2 else 6)
def hangar_gb2(l, ruin=False):                                          # Type C: ridges across, hipped ends, offices of concrete along both sides
    L, D, H = 38.0, 34.0, 10.6
    if ruin: return wreck(l, 44, D, 8.5, 'brick', .7, 112)
    m = Mesh(1); m.coarse = l > 1; h = House(m, l, L, D, H, 'brick', .92, 0); h.walls('blr'); k = 4; w = D / k
    for i in range(k):                                                  # four ridges along x, the valleys between
        y = -D / 2 + w * (i + .5); a, b, z = y - w / 2, y + w / 2, H + 2.5; e = 2.4
        for q in ([(-L / 2, a, H), (L / 2, a, H), (L / 2 - e, y, z), (-L / 2 + e, y, z)], [(L / 2, b, H), (-L / 2, b, H), (-L / 2 + e, y, z), (L / 2 - e, y, z)], [(L / 2, a, H), (L / 2, b, H), (L / 2 - e, y, z)], [(-L / 2, b, H), (-L / 2, a, H), (-L / 2 + e, y, z)]): m.poly(q, 'felt', (.92, .98, .90), .5, plain=l > 2)
    m.box(-L / 2 - .3, -D / 2 - .7, H - .2, L / 2 + .3, -D / 2 + .3, H + 1.0, 'plaster', (.66, .66, .58), bottom=True, plain=l > 2); doors(m, l, -L / 2 + .3, L / 2 - .3, -D / 2 - .1, H - .3, 8, 'sheet', (.46, .50, .38), True)
    for s in (-1, 1):
        cx = s * (L / 2 + 1.5); B = House(m, l, 3.0, D - 2, 6.4, 'plaster', (.72, .72, .66), 1.0, cx, 0); B.walls('fb' + ('r' if s > 0 else 'l')); m.poly([(cx - 1.5, -D / 2 + 1, 6.4), (cx + 1.5, -D / 2 + 1, 6.4), (cx + 1.5, D / 2 - 1, 6.4), (cx - 1.5, D / 2 - 1, 6.4)], 'felt', .9, plain=l > 2)
        if l < 3: [B.cell('r' if s > 0 else 'l', u, z, 1.7, 1.3, 'window6', 2) for u in np.linspace(-14, 14, 8) for z in (1.0, 4.0)]; [h.cell('r' if s > 0 else 'l', u, 7.4, 3.0, 2.2, 'shop', 2) for u in np.linspace(-13.5, 13.5, 7)]
        if l < 2: [m.beam((s * (L / 2 + u), -D / 2 - .4, 0), (s * (L / 2 + u), -D / 2 - .4, H), .22, .22, 'flat', STEEL, ends=False) for u in (3.6, 5.4)]; m.beam((s * L / 2, -D / 2 - .4, H - .1), (s * (L / 2 + 5.5), -D / 2 - .4, H - .1), .4, .4, 'flat', STEEL)     # gantry the doors run out on
    return m.shadow(rays=14 if l < 2 else 6)
def gabled(L, D, H, pitch, wall, roof, door, dt, zdoor, seed, bands=True, brace=0, glass=True, ridge='x', attic=None):    # a steel hall, its low gable over the doors
    def f(l, ruin=False):
        if ruin: return wreck(l, L, D, H, wall[0], .6, seed)
        m = Mesh(1); m.coarse = l > 1; t = math.tan(math.radians(pitch)); z = H + t * L / 2; h = House(m, l, L, D, H, *wall); h.walls('blr'); e = .5
        for s in (-1, 1): q = [(s * (L / 2 + e), -D / 2 - e, H - e * t), (0, -D / 2 - e, z), (0, D / 2 + e, z), (s * (L / 2 + e), D / 2 + e, H - e * t)]; m.poly(q if s < 0 else q[::-1], *roof, .5, (0, 1, 0), plain=l > 2)
        for y, s in ((-D / 2, -1), (D / 2, 1)): q = [(-L / 2, y, H), (L / 2, y, H), (0, y, z)]; m.poly(q if s < 0 else q[::-1], *(attic or wall), plain=l > 2)
        m.box(-L / 2, -D / 2 - .5, zdoor, L / 2, -D / 2 + .1, H, *(attic or wall)[:2], bottom=True, plain=l > 2); doors(m, l, -L / 2 + 1.2, L / 2 - 1.2, -D / 2 - .1, zdoor, 8, door, dt, glass)
        if l < 3:
            [m.box(s * L / 2 - .7, -D / 2 - .6, -1, s * L / 2 + .7, -D / 2 + 1, H + .3, *wall[:2]) for s in (-1, 1)]
            if bands: [h.cell(k, u, H * .60, 3.4, 1.9, 'shop', 2) for k in 'lr' for u in np.linspace(-D * .41, D * .41, 8)]; [h.cell('b', u, H * .60, 3.4, 1.9, 'shop', 2) for u in np.linspace(-L * .42, L * .42, 10)]
            if l < 2: m.box(-1.6, -D / 2 + 1, z - .3, 1.6, D / 2 - 1, z + .9, 'flat', (.05, .06, .065), top='felt')            # a lantern of glass along the ridge
        if brace and l < 2: [m.beam((s * (L / 2 + .15), y, -.3), (s * (L / 2 + .15), y, H), .22, .3, 'flat', STEEL, ends=False) for s in (-1, 1) for y in np.linspace(-D / 2 + .3, D / 2 - .3, 9)]
        return m.shadow(rays=14 if l < 2 else 6)
    return f
def hangar_es(l, ruin=False):                                           # two flat arches side by side, windows in a band over the doors
    L, D, H = 44.0, 32.0, 7.4
    if ruin: return wreck(l, L, D, H, 'plaster', .7, 115)
    m = Mesh(1); m.coarse = l > 1; bows(m, l, ((-22, 0), (0, 22)), D, H, 2.6, ('sheet', (.88, .92, .90)), ('plaster', (1.0, .96, .84)), None, (.35, .34, .30)); h = House(m, l, L, D, H, 'plaster', (1.0, .96, .84), 1.0); h.walls('blr'); m.box(-L / 2, -D / 2 - .5, 5.2, L / 2, -D / 2 + .1, H, 'plaster', (1.0, .96, .84), bottom=True, plain=l > 2)
    if l < 3: [m.cell((x - 1.5, -D / 2 - .55, 5.6), (1, 0, 0), (0, 0, 1), 3.0, 1.4, 'shop') for x in np.linspace(-20, 20, 12)]; [h.cell(k, u, 4.2, 3.0, 1.8, 'shop', 2) for k in 'lr' for u in np.linspace(-13, 13, 7)]; [m.box(x - .6, -D / 2 - .8, -1, x + .6, -D / 2 + .8, H + .4, 'brick', (1.2, 1.05, .8)) for x in (-22, 0, 22)]
    for x0, x1 in ((-21.4, -.6), (.6, 21.4)): doors(m, l, x0, x1, -D / 2 - .1, 5.2, 6, 'sheet', (.56, .60, .56))
    return m.shadow(rays=14 if l < 2 else 6)
def hangar_su(l, ruin=False):                                           # one arch of timber from the ground up, boarded, under felt
    L, D, R = 40.0, 34.0, 11.0; n = (16, 10, 6, 4)[l]
    if ruin: return wreck(l, L, D, 4.5, 'brick', .45, 114, False)
    m = Mesh(1); m.coarse = l > 1; A = [(-L / 2 * math.cos(math.pi * i / n), R * math.sin(math.pi * i / n) ** .85) for i in range(n + 1)]
    for (a, za), (b, zb) in zip(A, A[1:]): d = unit((-(zb - za), 0, b - a)); m.poly([(a, -D / 2 - .4, za - .1), (b, -D / 2 - .4, zb - .1), (b, D / 2 + .4, zb - .1), (a, D / 2 + .4, za - .1)], 'felt', (.98, 1.0, .88), .5, (0, 1, 0), plain=l > 2)
    for y, s in ((-D / 2, -1), (D / 2, 1)): q = [(a, y, z) for a, z in A]; m.poly(q if s > 0 else q[::-1], 'boards', (.86, .84, .72), 0, (1, 0, 0), plain=l > 2)
    doors(m, l, -13.5, 13.5, -D / 2 - .2, 6.4, 6, 'boards', (.74, .78, .60), True)
    if l < 3: [m.cell((x - 1.3, s * (D / 2 + .05), 7.0), (-s, 0, 0), (0, 0, 1), 2.6, 1.6, 'shop') for s in (-1, 1) for x0 in (-6, 0, 6) for x in (x0 + s * 2.6,)]; [m.box(s * 13.9 - .4, -D / 2 - .7, -.5, s * 13.9 + .4, -D / 2, 6.8, 'boards', .7) for s in (-1, 1)]; m.box(-14.3, -D / 2 - .7, 6.4, 14.3, -D / 2, 6.9, 'boards', .7, bottom=True)
    if l < 2: [m.beam((a, y, za), (b, y, zb), .25, .2, 'boards', .5, ends=False) for y in (-D / 2 - .5, D / 2 + .5) for (a, za), (b, zb) in zip(A, A[1:])]
    return m.shadow(rays=14 if l < 2 else 6)
HANGARS = {'HangarBritish': [hangar_gb1, hangar_gb2], 'HangarSpanish': [hangar_es], 'HangarSoviet': [hangar_su],
 'HangarFrench': [gabled(44, 34, 8.6, 13, ('plaster', (.98, .96, .88), 1.0), ('sheet', (.70, .74, .72)), 'sheet', (.62, .70, .74), 6.8, 113, brace=1)],
 'HangarItalian': [gabled(44, 34, 8.0, 12, ('plaster', (1.06, .84, .50), 1.0), ('felt', (.96, .98, .92)), 'sheet', (.52, .58, .48), 6.4, 116, attic=('plaster', (1.05, .98, .84), 1.0))]}
# ---- tents: canvas on page 0
def canvas(r, c, k=.09): return dim(c, r.uniform(1 - k, 1 + k))
def round_tent(R, H, wall, c, door=(.10, .09, .07), n0=16, flap=True):    # one pole in the middle, ropes all round
    def f(l):
        m = Mesh(0); n = (n0, 10, 7, 5)[l]; fit = (1, .97, .93, .88)[l]; r = random.Random(int(R * 100)); P = lambda k, q, z: (q * fit * math.cos(6.2832 * (k + .5) / n - 1.5708), q * fit * math.sin(6.2832 * (k + .5) / n - 1.5708), z); sag = .90
        for k in range(n):
            t = canvas(r, c); a, b = (R, wall), (R * .45, wall + (H - wall) * .55 * sag); m.poly([P(k, R * .99, -.05), P(k + 1, R * .99, -.05), P(k + 1, R, wall), P(k, R, wall)], 'flat', dim(t, .86), 0, plain=l > 1)
            if l < 2: m.poly([P(k, *a), P(k + 1, *a), P(k + 1, *b), P(k, *b)], 'flat', t, 0, plain=l > 1); m.poly([P(k, *b), P(k + 1, *b), (0, 0, H)], 'flat', dim(t, 1.04), 0, plain=l > 1)
            else: m.poly([P(k, *a), P(k + 1, *a), (0, 0, H)], 'flat', t, 0, plain=True)
        if l < 2:
            y = -R * math.cos(math.pi / n) - .02; q = [(-.42, y, 0), (.42, y, 0), (.10, y * .62 - .03, wall + (H - wall) * .36), (-.10, y * .62 - .03, wall + (H - wall) * .36)]; m.poly([(-.42, y, 0), (.42, y, 0), (.40, y, wall), (-.40, y, wall)], 'flat', door); m.poly([(-.40, y, wall), (.40, y, wall), q[2], q[3]], 'flat', door)
            m.pole((0, 0, H - .1), (0, 0, H + .14), .05, .04, 5, 'boards', .8)
        if l == 0:
            for k in range(n): a, b = P(k, R * 1.0, wall), P(k, R * 1.32, .02); m.beam(a, b, .02, .02, 'flat', (.42, .38, .28), ends=False); m.beam((b[0], b[1], -.1), (b[0] * 1.02, b[1] * 1.02, .18), .04, .04, 'boards', .8, ends=False)
        return m.shadow(rays=12, reach=1.5, dirt=.25)
    return f
def ridge_tent(L, W, H, wall, c, hip=False):                              # two slopes, ends hanging down; hip: a square one, its top pointed
    def f(l):
        m = Mesh(0); r = random.Random(int(L * 77)); fit = (1, .98, .95, .92)[l]; a, b = L / 2 * fit, W / 2 * fit; t = .12 if hip else 1.0; k = dict(plain=l > 1); C = canvas(r, c); D = (.09, .08, .065); e = a * t
        for s in (-1, 1):
            q = [(-a, s * b, wall), (a, s * b, wall), (e, 0, H), (-e, 0, H)]; m.poly(q if s < 0 else q[::-1], 'flat', dim(C, 1.05 if s < 0 else .97), **k)
            if wall: q = [(-a, s * b, -.05), (a, s * b, -.05), (a, s * b, wall), (-a, s * b, wall)]; m.poly(q if s < 0 else q[::-1], 'flat', dim(C, .86), **k)
            q = [(s * a, -b, wall), (s * a, b, wall), (s * e, 0, H)]; m.poly(q if s > 0 else q[::-1], 'flat', dim(C, .92), **k)
            if wall: q = [(s * a, -b, -.05), (s * a, b, -.05), (s * a, b, wall), (s * a, -b, wall)]; m.poly(q if s > 0 else q[::-1], 'flat', dim(C, .82), **k)
        if l < 2: x = -a - .02; zt = max(wall, H * (.62 if not hip else 0) + wall * hip); m.poly([(x, .32, 0), (x, -.32, 0), (x, -.10 if not hip else -.32, zt), (x, .10 if not hip else .32, zt)], 'flat', D)
        if l == 0:
            for s in (-1, 1):
                for x in np.linspace(-a, a, 3 if L < 3 else 4): m.beam((x, s * b, max(wall, .05)), (x, s * (b + .7), .02), .02, .02, 'flat', (.42, .38, .28), ends=False)
                m.beam((s * e, 0, H), (s * (a + 1.0), 0, .02), .02, .02, 'flat', (.42, .38, .28), ends=False)
        return m.shadow(rays=12, reach=1.5, dirt=.25)
    return f
TENTS = {'TentBritish': round_tent(2.0, 3.0, .35, (.56, .53, .43)), 'TentFrench': round_tent(2.9, 3.3, .55, (.46, .42, .31), n0=16), 'TentItalian': ridge_tent(3.6, 2.2, 1.45, 0.0, (.20, .215, .15)), 'TentSoviet': ridge_tent(4.0, 4.0, 2.7, .8, (.40, .385, .28), True), 'TentSpanish': round_tent(2.6, 3.2, .25, (.58, .54, .43), n0=14)}
COOK = lambda wall, roof, pitch, seed, trim, ends=HIP(26), corner=None: block(48, 14, 5.3, 5.3, 13, 1, wall, roof, pitch, seed, 'T', ends, trim=trim, corner=corner, chim=(20, 8.6, 14))
THIRD = {'Barracks_Prussian': COOK(RB, ('felt', .95), 20, 104, BR, GAB), 'Barracks_Polish': COOK(('plaster', SAND, 1), ('pan', .95), 30, 105, ('plaster', 1.06)), 'Barracks_Russian': COOK(('brick', .92, 0), ('sheet', (.72, .84, .76)), 24, 106, ('plaster', 1.0)), 'Barracks_Czech': COOK(('plaster', (1.0, .93, .78), 1), ('plain', .95), 32, 107, ('plaster', 1.06))}       # cookhouses for those of barracks.py and garrison.py
ALL = {**HOUSES5, **HANGARS}
MODELS = {f'{k}_{i + 1}': f for k, v in ALL.items() for i, f in enumerate(v)} | {f'{k}_Ruin_{i + 1}': (lambda l, f=f: f(l, True)) for k, v in ALL.items() for i, f in enumerate(v)} | {f'{k}_3': f for k, f in THIRD.items()} | {f'{k}_Ruin_3': (lambda l, f=f: f(l, True)) for k, f in THIRD.items()} | TENTS
def build(only=None): return {n: model(n, [f(l) for l in range(4)], thin=int(n in TENTS), kind='small' if n in TENTS else 'big') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('quarters', build().values(), 'big')
