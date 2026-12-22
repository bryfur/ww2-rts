# Dwellings and farm buildings from one line each. `dwelling(l, page, **what it is)`:
#   size=(length along the street, depth, height of the wall)  pitch=degrees  ends=(left, right) as in house.Roof  over=(eaves, gables)
#   wall=(material, tint, how far it may be recoloured)  gable=(material, tint)  roof=(material, tint)  plinth=(material, height)
#   front, back, left, right: openings from left to right as seen from outside, one letter each, evenly set: a row 'w d w', several storeys '/' from the
#     ground up; letters are keys of OPEN; '.' leaves a place blank; a digit after a letter makes it that much wider a place
#   storey=height of a storey  sill=height of the lowest sill  chimneys=[(x, y as a share of the depth, height over the ridge)]  extras: see EXTRA
from house import *

OPEN = {   # cell, width, height, sill (None: on the floor), furthest level
 'w': ('window6', .95, 1.15, 1, 2), 'b': ('window6b', .95, 1.15, 1, 2), 'g': ('window6g', .95, 1.15, 1, 2), 's': ('window6', .95, 1.15, 1, 2), 'v': ('window4', .65, .75, 1, 1), 'i': ('stable', .8, .45, 1, 1), 'o': ('hatch', .5, .5, 1, 1),
 'W': ('sash', 1.0, 1.6, 1, 2), 'T': ('tall', 1.05, 1.75, 1, 2), 'B': ('tallb', 1.0, 1.7, 1, 2), 'S': ('tall', 1.05, 1.7, 1, 2),
 'd': ('door', 1.0, 1.95, 0, 2), 'D': ('doorp', 1.05, 2.2, 0, 2), 'G': ('doorg', 1.05, 2.2, 0, 2), 'h': ('halfdoor', 1.2, 1.95, 0, 2), 'H': ('gate', 3.2, 2.75, 0, 2), 'K': ('gated', 3.2, 2.75, 0, 2), 'P': ('shop', 2.3, 2.3, 0, 2), 'A': ('gated', 2.8, 2.9, 0, 2)}
SHUTTERS = {'s': ('shutter', .46), 'S': ('shutterw', .50)}

def openings(h, side, text, storey, sill, swap={}):
    if h.l == 2 and side == 'b' and text.count('/') > 1 and h.L < 40: return           # the yard side of a tall house is seldom seen from afar
    for i, row in enumerate(text.split('/')):
        q = []
        for c in row.replace(' ', ''):
            if c.isdigit(): q[-1][1] = int(c)
            else: q.append([c, 1])
        total = sum(k for _, k in q); at = 0; span = h.span(side) * .96
        for c, k in q:
            u = -span / 2 + span * (at + k / 2) / total; at += k
            if c == '.': continue
            cell, w, t, kind, far = OPEN[c]; cell = swap.get(cell, cell); z = i * storey + (sill if kind else .10)
            if c == 'i' or c == 'o': z = i * storey + max(sill, 1.35)
            if i and not kind: z = i * storey + .15
            if side in 'fb': t = min(t, h.plate - .12 - z)              # nothing through the eaves
            h.cell(side, u, z, w, t, cell, far)
            if c in SHUTTERS: n, sw = SHUTTERS[c]; h.shutters(side, u, z, w, t, n, sw)

def dwelling(l, page=0, size=(11.5, 7, 2.7), pitch=45, ends=('gable', 'gable'), over=(.5, .4), wall=('plaster', 1.0, 1.0), gable=None, roof=('thatch', 1.0), plinth=('fieldstone', .28), front='', back='', left='', right='', storey=2.9, sill=.9, chimneys=((0, 0, .9),),
             extra=(), seed=1, thick=None, swap={}, flue=('brick', .95), upper=None, frontpitch=None, joists=None, sag=.07, mansard=None):
    m = Mesh(page); r = random.Random(seed); L, D, H = size; soft = roof[0] == 'thatch'; T = thick or (.28 if soft else .07)
    R = Roof(L, D, H, pitch, ends, over[0], over[1], T, front=frontpitch, mansard=mansard); h = House(m, l, L, D, H, *wall)
    h.roofing = roof if not soft else ('shingle', .95) if page == 0 else ('plain', .9)
    if upper and l < 3:                                                 # another material from this height up: brick below, timber frame above ...
        z, *u = upper; h.plate = z; h.walls(); k = House(m, l, L, D, H, *u); k.walls(roof=R, gable=gable and gable[0], gtint=gable and gable[1], z0=z); h.plate = H
        if l == 0: m.box(-L / 2 - .05, -D / 2 - .05, z - .10, L / 2 + .05, D / 2 + .05, z + .08, 'boards', .55)
    else: h.walls(roof=R, gable=gable and gable[0], gtint=gable and gable[1])
    if plinth: h.plinth(plinth[1], mat=plinth[0])
    for side, text in (('f', front), ('b', back), ('l', left), ('r', right)):
        if text: openings(h, side, text, storey, sill, swap)
    if soft: R.soft(m, roof[1], l, r, sag, riders='riders' not in extra)
    else: R.crisp(m, roof[0], roof[1], l, .5 if roof[0] != 'felt' else 0)
    if joists: h.joists(R, 1.15, joists)
    for x, y, z in chimneys: chimney(m, l, x, y * D, R.under(x, y * D) - .3, R.ridge + z, .55, .55, *flue)
    for e in extra:
        if e in EXTRA: EXTRA[e](h, R, l, r)
        elif isinstance(e, tuple): EXTRA[e[0]](h, R, l, r, *e[1:])
    m.shadow(rays=36 if l < 2 else 18); return m

# ---- things that hang on a house
def door_at(h, share): return h.L * share
def corners(h, R, l, r): h.corners(h=min(h.plate, R.under(h.L / 2, -h.D / 2 - .22) - .02))     # they end under the eaves
def step_(h, R, l, r, share=0.0, side=-1):
    if l == 0: x = h.L * share; m = h.m; m.box(x - .8, min(side * h.D / 2, side * (h.D / 2 + .75)), -.4, x + .8, max(side * h.D / 2, side * (h.D / 2 + .75)), .12, 'fieldstone', 1.0)
def finials(h, R, l, r, tall=.75):                                      # carved boards on the points of the gables, and barge boards
    if l: return
    ends = R.ridgeline()
    for sg in (-1, 1):
        whole = R.ends[sg > 0] == 'gable'; x = (ends[sg > 0]) + .04 * sg; z = R.ridge + R.thick; h.m.box(x - .03, R.yr - .10, z - .9, x + .03, R.yr + .10, z + tall, 'boards', 1.15, grain=True); h.m.box(x - .035, R.yr - .20, z + tall * .35, x + .035, R.yr + .20, z + tall * .62, 'boards', 1.15)
        for e, y in ((-1, R.y0), (1, R.y1)) if whole else (): h.m.beam((x, y, R.under(0, y) + R.thick * .4), (x, R.yr, z - R.thick * .4), .05, .24, 'boards', 1.1, up=(1, 0, 0))
def ladder(h, R, l, r, x=0.0):                                          # lies on the straw up to the chimney, against fire
    if l: return
    y0, y1 = R.y0 - .2, R.yr - .25; f = lambda y: R.under(x, y) + R.thick + .16
    for s in (-.2, .2): h.m.beam((x + s, y0, f(y0)), (x + s, y1, f(y1)), .06, .05, 'boards', 1.05, ends=False)
    n = round((y1 - y0) / .28)
    for i in range(1, n): y = y0 + (y1 - y0) * i / n; h.m.beam((x - .2, y, f(y) + .03), (x + .2, y, f(y) + .03), .04, .04, 'boards', 1.05, ends=False)
def nest(h, R, l, r, x=3.0):                                            # storks
    if l < 3: h.m.pole((x, R.yr, R.ridge + R.thick - .1), (x, R.yr, R.ridge + R.thick + .55), .30, .62, (9, 6, 4)[l], 'thatch', (.62, .55, .48))
def porch(h, R, l, r, share=0.0, wide=2.6, deep=1.7, mat=None, side=-1, open_=True, tint=1.0):
    """A little roof of its own over the door, on two posts or closed in."""
    m = h.m; x = h.L * share; y = side * (h.D / 2 + deep); z = min(h.plate, 2.35); mat, tint = (mat, tint) if mat else h.roofing; t = .62 * wide / 2 + .15; yh = side * h.D / 2
    if l == 3: return
    if open_:
        for sx in (-1, 1): m.box(x + sx * (wide / 2 - .15) - .08, min(y, y - side * .16), -.3, x + sx * (wide / 2 - .15) + .08, max(y, y - side * .16), z, 'boards', .9, top=False, grain=True) if l < 2 else None
        if l == 0: m.box(x - wide / 2, min(y, yh), -.4, x + wide / 2, max(y, yh), .14, 'fieldstone', 1.0)
    else:
        m.box(x - wide / 2, min(y, yh), -.5, x + wide / 2, max(y, yh), z, h.wall if h.wall != 'timbered' else 'plaster', h.tint, h.a, top=False, sides='flr' if side < 0 else 'blr')
        if l < 2: m.cell((x - .5, y + side * .04, .1), (1, 0, 0) if side < 0 else (-1, 0, 0), (0, 0, 1), 1.0, 2.0, 'doorp') if side < 0 else None
    A, B = x - wide / 2 - .2, x + wide / 2 + .2; ye = y + side * .25; yi = side * (h.D / 2 - .9); g = lambda e: [(A, e, z - .1), (B, e, z - .1), (x, e, z + t)]
    for a, b, s in ((A, x, 1), (x, B, -1)):
        za, zb = (z - .1, z + t) if s > 0 else (z + t, z - .1); q = [(a, ye, za), (b, ye, zb), (b, yi, zb), (a, yi, za)]; q = q if side < 0 else q[::-1]; m.poly(q, mat, tint, .5, (0, 1, 0)); m.poly([(p[0], p[1], p[2] - .07) for p in q][::-1], 'boards', .5) if l < 2 else None
    f = [(x - wide / 2, y, z - .02), (x + wide / 2, y, z - .02), (x, y, z + t - .12)]; m.poly(f if side < 0 else f[::-1], 'boards', .95)
def dormer(h, R, l, r, x=0.0, wide=1.5, high=1.25, mat=None, side=-1, face=None, cell='window4', out=1.1, tint=1.0):
    """A window standing in the roof, gabled."""
    if l == 3 or l == 2 and h.plate > 8: return
    m = h.m; mat, tint = (mat, tint) if mat else h.roofing; y = side * (h.D / 2 - out); z0 = R.under(x, y) + R.thick - .05; z1 = z0 + high; t = wide * .42; yb = lambda z: next(q for q in np.linspace(y, R.yr, 60) if R.under(x, q) + R.thick >= z - .02 or abs(q - R.yr) < .02)
    a, b = x - wide / 2, x + wide / 2; F = lambda p: p if side < 0 else p[::-1]; yb1, yb2 = yb(z1), yb(z1 + t); face = face or h.wall
    m.poly(F([(a, y, z0 - .3), (b, y, z0 - .3), (b, y, z1), (x, y, z1 + t), (a, y, z1)]), face, h.tint, h.a)
    m.poly(F([(b, y, z0 - .3), (b, yb1, z1), (b, y, z1)]), face, h.tint, h.a); m.poly(F([(a, y, z1), (a, yb1, z1), (a, y, z0 - .3)]), face, h.tint, h.a)
    e = side * .18; q = .14; m.poly(F([(a - q, y + e, z1 - .1), (x, y + e, z1 + t + .05), (x, yb2, z1 + t + .05), (a - q, yb1, z1 - .1)]), mat, tint, .5, (0, 1, 0)); m.poly(F([(x, y + e, z1 + t + .05), (b + q, y + e, z1 - .1), (b + q, yb1, z1 - .1), (x, yb2, z1 + t + .05)]), mat, tint, .5, (0, 1, 0))
    if l < 2: w, ht = min(.9, wide - .4), min(1.0, high - .15); m.cell((x - side * -w / 2 if side > 0 else x - w / 2, y + side * .03, z0 + .1), (1, 0, 0) if side < 0 else (-1, 0, 0), (0, 0, 1), w, ht, cell)
def cross_gable(h, R, l, r, x=0.0, wide=3.6, high=2.4, side=-1, gable=None, cell='window6', mat=None, tint=1.0):
    """The front wall carried up into a gable of its own (Zwerchhaus, facjatka)."""
    m = h.m; out = .02; z = h.plate; t = math.tan(math.radians(44)) * wide / 2; y = side * (h.D / 2 + out); a, b = x - wide / 2, x + wide / 2; z1 = z + high; F = lambda p: p if side < 0 else p[::-1]; mat, tint = (mat, tint) if mat else h.roofing
    ys = [q for q in np.linspace(side * h.D / 2, R.yr, 80)]; at = lambda v: next((q for q in ys if R.under(x, q) + R.thick >= v - .01), R.yr); y1, y2 = at(z1), at(min(z1 + t, R.ridge + R.thick - .02)); zr = min(z1 + t, R.ridge + R.thick + .02) ; g = gable or h.wall
    m.poly(F([(a, y, z - .6), (b, y, z - .6), (b, y, z1), (x, y, zr), (a, y, z1)]), g, h.tint if not gable else .95, h.a, None, (0, 0, 0), plain=l > 2)
    if l < 3: m.poly(F([(b, y, z), (b, y1, z1), (b, y, z1)]), g, h.tint, h.a); m.poly(F([(a, y, z1), (a, y1, z1), (a, y, z)]), g, h.tint, h.a)
    e = side * .3; q = .28; k = (zr - z1) / (wide / 2) * q
    m.poly(F([(a - q, y + e, z1 - k), (x, y + e, zr + .06), (x, y2, zr + .06), (a - q, y1, z1 - k)]), mat, tint, .5, (0, 1, 0), plain=l > 2); m.poly(F([(x, y + e, zr + .06), (b + q, y + e, z1 - k), (b + q, y1, z1 - k), (x, y2, zr + .06)]), mat, tint, .5, (0, 1, 0), plain=l > 2)
    if l < 3 and cell: w, ht = (.95, 1.15) if cell == 'window6' else (1.0, 1.6); m.cell((x + side * w / 2, y + side * .04, z + max(.15, (high - ht) / 2)), (-side, 0, 0), (0, 0, 1), w, ht, cell)
def posts(h, R, l, r, step=2.4, tint=.7, w=.24, mat='boards', sides='fb'):   # posts or brick piers in the walls
    if l > 1: return
    for k in sides:
        n = max(2, round(h.span(k) / step)); al, o = SIDES[k]
        for i in range(n + 1):
            u = -h.span(k) / 2 + w / 2 + (h.span(k) - w) * i / n
            if l == 1 and mat == 'boards': continue
            p = h.at(k, u, 0); x0, x1 = sorted((p[0] - al[0] * w / 2 - o[0] * .02, p[0] + al[0] * w / 2 + o[0] * .09)); y0, y1 = sorted((p[1] - al[1] * w / 2 - o[1] * .02, p[1] + al[1] * w / 2 + o[1] * .09)); h.m.box(x0, y0, -.4, x1, y1, h.plate, mat, tint, top=False, grain=mat == 'boards', sides={'f': 'frl', 'b': 'brl', 'l': 'lfb', 'r': 'rfb'}[k])
def gallery(h, R, l, r, deep=1.0, side=-1):                             # posts under the wide eaves in front, with a rail
    if l > 1: return
    deep = min(deep, abs(R.y0) - h.D / 2 - .10); y = side * (h.D / 2 + deep); n = max(3, round(h.L / 2.6)); z = R.under(0, y) if abs(y) < abs(R.y0) else R.under(0, R.y0)
    for i in range(n + 1): x = -h.L / 2 + .1 + (h.L - .2) * i / n; h.m.box(x - .08, y - .08, -.4, x + .08, y + .08, z, 'boards', .9, top=False, grain=True)
    if l == 0: h.m.box(-h.L / 2, y - .04, .8, h.L / 2, y + .04, .9, 'boards', .9); h.m.box(-h.L / 2, min(y, side * h.D / 2), -.4, h.L / 2, max(y, side * h.D / 2), .16, 'boards', .85)
def band(h, R, l, r, z=.55, mat='flat', col=(.30, .13, .08)):            # the foot of a limed wall painted with red or black clay
    if l < 3: h.m.box(-h.L / 2 - .02, -h.D / 2 - .02, -.5, h.L / 2 + .02, h.D / 2 + .02, z, mat, col, top=False)
def bench(h, R, l, r, share=-.25):
    if l: return
    x, y = h.L * share, -h.D / 2; h.m.box(x - .9, y - .46, .40, x + .9, y - .14, .45, 'boards', 1.05, bottom=True)
    for d in (-.75, .75): h.m.box(x + d - .05, y - .42, -.2, x + d + .05, y - .18, .40, 'boards', .8, top=False, grain=True)
def cornice(h, R, l, r, zs=(), mat='plaster', tint=1.08, out=.12, high=.18, sides='fb'):
    """String courses round the house at these heights, and the big one under the eaves."""
    if l > 1: return
    for z in (*zs, h.plate - high): h.m.box(-h.L / 2 - out * ('l' in sides), -h.D / 2 - out, z, h.L / 2 + out * ('r' in sides), h.D / 2 + out, z + high, mat, tint, h.a, bottom=l == 0, sides=sides)
def balcony(h, R, l, r, share=0.0, z=3.4, wide=2.4):
    if l > 1: return
    x = h.L * share; y = -h.D / 2; h.m.box(x - wide / 2, y - 1.0, z, x + wide / 2, y, z + .14, 'plaster', .9, bottom=True); q = dict(top=False)
    for a, b in (((x - wide / 2, y - 1.0), (x + wide / 2, y - .95)), ((x - wide / 2, y - 1.0), (x - wide / 2 + .05, y)), ((x + wide / 2 - .05, y - 1.0), (x + wide / 2, y))):
        if l == 0: h.m.box(a[0], a[1], z + 1.0, b[0], b[1], z + 1.06, 'flat', .03); n = round(max(abs(b[0] - a[0]), abs(b[1] - a[1])) / .30); [h.m.box(a[0] + (b[0] - a[0]) * i / n - .012, a[1] + (b[1] - a[1]) * i / n - .012, z + .14, a[0] + (b[0] - a[0]) * i / n + .012, a[1] + (b[1] - a[1]) * i / n + .012, z + 1.0, 'flat', .03, **q) for i in range(n + 1)]
        else: h.m.box(a[0], a[1], z + .14, b[0], b[1], z + 1.05, 'flat', .10, **q)
def shopsign(h, R, l, r, share=0.0, wide=4.0, z=2.75, col=(.10, .07, .05)):
    if l < 2: h.m.box(h.L * share - wide / 2, -h.D / 2 - .10, z, h.L * share + wide / 2, -h.D / 2, z + .5, 'flat', col)
def leanto(h, R, l, r, wide=5.0, deep=2.2, share=0.0, side=1, mat='boards', roof=None, tint=.95):    # a shed against the back wall
    m = h.m; x = h.L * share; y0 = side * h.D / 2; y1 = side * (h.D / 2 + deep); z0, z1 = h.plate - .15, h.plate - .15 - deep * .38; F = lambda p: p if side > 0 else p[::-1]; a, b = x - wide / 2, x + wide / 2; k = dict(plain=l > 2)
    m.poly(F([(b, y1, -1), (a, y1, -1), (a, y1, z1), (b, y1, z1)]), mat, tint, 0, **k); m.poly(F([(b, y0, -1), (b, y1, -1), (b, y1, z1), (b, y0, z0)]), mat, tint, 0, **k); m.poly(F([(a, y1, -1), (a, y0, -1), (a, y0, z0), (a, y1, z1)]), mat, tint, 0, **k)
    e = side * .3; m.poly(F([(b + .2, y1 + e, z1 - .03), (a - .2, y1 + e, z1 - .03), (a - .2, y0, z0 + .08), (b + .2, y0, z0 + .08)]), roof or 'felt', 1.0, .5, (1, 0, 0), **k)
def skirt(h, R, l, r, sides='lr', out=.55, up=.85):                      # a strip of roof round the foot of the gable (Upper Silesia: Fusswalm)
    if l > 2: return
    mat, tint = h.roofing; t = (R.ridge - R.plate) / (h.D / 2); yb, yt = h.D / 2 + R.over * .8, h.D / 2 - up / t + .05
    for s in sides:
        g = -1 if s == 'l' else 1; x = g * h.L / 2; X, z0, z1 = x + g * out, h.plate - .30, h.plate + up
        n = [(X, -yb, z0), (X, yb, z0), (x, yt, z1), (x, -yt, z1)]; n = n if g > 0 else n[::-1]
        h.m.poly(n, mat, tint, .5, (0, 1, 0))
        if l < 2: h.m.poly([(a, b, c - .07) for a, b, c in n][::-1], 'boards', .5, 0, (0, 1, 0))
def firewall(h, R, l, r, up=.45, mat='brick', tint=.9, sides='lr', steps=0, thick=.32):
    """The end walls carried up over the roof, against fire; steps: a stepped gable."""
    if l > 1: return
    m = h.m; y0, y1 = h.cy - h.D / 2, h.cy + h.D / 2; e = R.thick
    for k in sides:
        sg = -1 if k == 'l' else 1; xo = sg * (h.L / 2 + .03); xi = sg * (h.L / 2 - thick)
        if steps:
            n = steps if l == 0 else min(steps, 4); P = [(y0, h.plate - .3)]
            for i in range(n): y = y0 + (h.cy - y0) * i / n; z = R.under(0, y0 + (h.cy - y0) * (i + 1) / n) + e + .25; P += [(y, z), (y0 + (h.cy - y0) * (i + 1) / n - (.35 if i == n - 1 else 0), z)]
            P = P + [(2 * h.cy - y, z) for y, z in reversed(P)]
        else:
            Y = sorted({y0, y1, R.yr} | {y for _, f in R.faces() for _, y, _ in f if y0 < y < y1}); P = [(y0, h.plate - .4)] + [(y, R.under(0, y) + e + up) for y in Y] + [(y1, h.plate - .4)]
        O, I = [(xo, y, z) for y, z in P], [(xi, y, z) for y, z in P]
        def flat(q, n):                                                 # each strip of the wall between two heights, so that steps stay whole
            for a, b in zip(q, q[1:]):
                if abs(a[1] - b[1]) > 1e-3: f = [(a[0], a[1], h.plate - .4), (b[0], b[1], h.plate - .4), b, a]; m.poly(f if n[0] < 0 and a[1] > b[1] or n[0] > 0 and a[1] < b[1] else f[::-1], mat, tint, 0, (0, n[0], 0), (0, 0, 0), n=n)
        flat(O, (sg, 0, 0)); flat(I, (-sg, 0, 0))
        for a, b, c, d in zip(O, O[1:], I[1:], I):
            f = [a, b, c, d]; n = normal(f); up_ = n[2] > .01 or (abs(n[2]) <= .01 and (n[1] < 0) == ((a[1] + b[1]) / 2 < h.cy)); m.poly(f if up_ else f[::-1], mat, dim(tint, 1.1), 0)
def quoins(h, R, l, r, mat='ashlar', tint=1.05, w=.45):                  # corners of dressed stone
    if l > 1: return
    for sx in (-1, 1):
        for sy in (-1, 1): x, y = sx * h.L / 2, sy * h.D / 2; h.m.box(min(x + .03 * sx, x - w * sx), min(y + .03 * sy, y - w * sy), 0, max(x + .03 * sx, x - w * sx), max(y + .03 * sy, y - w * sy), h.plate, mat, tint, top=False, sides=('l' if sx < 0 else 'r') + ('f' if sy < 0 else 'b'))
def bands(h, R, l, r, zs, mat='flat', col=(.55, .53, .48), high=.12, out=.04):
    if l < 2: [h.m.box(-h.L / 2 - out, -h.D / 2 - out, z, h.L / 2 + out, h.D / 2 + out, z + high, mat, col, top=False) for z in zs]
def rail(h, R, l, r, z=2.75, deep=.95, side=-1, share=0.0, wide=None):   # the wooden balcony of the south, along the whole front
    if l > 1: return
    W = wide or h.L; m = h.m; x0, x1 = h.L * share - W / 2, h.L * share + W / 2; y0 = side * h.D / 2; y1 = y0 + side * deep; m.box(x0, min(y0, y1), z - .12, x1, max(y0, y1), z, 'boards', .75, bottom=True); ya, yb = sorted((y1, y1 - side * .06)); m.box(x0, ya, z, x1, yb, z + .95, 'boards', 1.0)
def gablearcade(h, R, l, r, deep=.65, side='l'):                         # Giebellaube of Masuria: the boarded gable stands so far before the wall below it, on three posts
    m = h.m; s = -1 if side == 'l' else 1; x = s * (h.L / 2 + deep); y0, y1 = -h.D / 2, h.D / 2; z = h.plate - .02; F = lambda p: p if s < 0 else p[::-1]
    Y = [y1, R.yr, y0]; m.poly(F([(x, y1, z), (x, y0, z), (x, y0, R.under(0, y0) - .02), (x, R.yr, R.ridge - .02), (x, y1, R.under(0, y1) - .02)]), 'boards', .85, 0, (0, -1, 0) if s < 0 else (0, 1, 0), plain=l > 2)
    m.poly(F([(x, y0, z), (x, y1, z), (s * h.L / 2, y1, z), (s * h.L / 2, y0, z)]), 'boards', .5, plain=l > 2)
    if l > 2: return
    m.box(min(x, x - s * .2), y0 - .15, z - .24, max(x, x - s * .2), y1 + .15, z + .02, 'boards', .75, bottom=True)
    for y in (y0 + .2, 0, y1 - .2):
        m.box(min(x, x - s * .3), y - .17, -.4, max(x, x - s * .3), y + .17, z - .2, 'boards', .72, top=False, grain=True)
        if l == 0: [m.beam((x - s * .15, y, z - .75), (x - s * .15, y + d * .55, z - .22), .14, .14, 'boards', .7, ends=False) for d in (-1, 1) if y0 < y + d * .55 < y1]
EXTRA = dict(gablearcade=gablearcade, firewall=firewall, skirt=skirt, quoins=quoins, bands=bands, rail=rail, corners=corners, step=step_, finials=finials, ladder=ladder, nest=nest, porch=porch, dormer=dormer, cross=cross_gable, posts=posts, gallery=gallery, band=band, bench=bench, cornice=cornice, balcony=balcony, sign=shopsign, leanto=leanto)

def register(table):
    """table: name -> dict of dwelling(); returns build(only)."""
    def build(only=None): return {n: model(n, [dwelling(l, **k) for l in range(4)]) for n, k in table.items() if not only or n in only}
    return build
