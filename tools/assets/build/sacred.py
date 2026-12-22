# Churches (Catholic, Protestant, Orthodox, Uniate), synagogues, a mosque of the Polish Tatars.
# The nave runs along x with the tower at the west end (-x), the chancel at +x; the map turns it. Sizes: Church fits 38 x 17 m, EastChurch 27 x 14 m.
# Sources
#  Synagogues: en.wikipedia Wooden synagogues in the Polish-Lithuanian Commonwealth: Wolpa: walls of the main hall 7.2 m high, vault to 14 m in three tiers; corner pavilions; roofs of one to three
#    tiers; walls of narrow planks. Masonry ones: a tall square hall with large round-headed windows, lower rooms for women and the vestibule round it, hipped or broken roof (M. and K. Piechotka,
#    Bramy nieba, known here only second hand).
#  Churches of Great Poland: regionwielkopolska.pl and zabytek.pl (one nave, log, some boarded, shingled; Slupia pod Bralinem: roofs over nave, chancel and transept, tower with octagonal tent roof).
#  Brick Gothic revival about 1900 in the Congress Kingdom (J. P. Dziekonski and others), five-domed churches of the Russian state style, three-part timber churches of the Carpathians: general knowledge.
# Guessed: all other measures.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from folk import *

def around(cx, cy, r, n, turn=0.0): return [(cx + r * math.cos(6.283185 * k / n + turn), cy + r * math.sin(6.283185 * k / n + turn)) for k in range(n)]
def lathe(m, l, cx, cy, prof, n, mat, tint=1.0, a=0.0, turn=0.0, smooth_=True):
    """A turned body: prof = [(radius, height)] from below up."""
    n = n if n <= 4 else max(6, round(n * (1, .75, .5, .5)[l]) // 2 * 2); prof = prof if l < 2 else [prof[0], max(prof, key=lambda p: p[0]), prof[-1]] if len(prof) > 3 else prof
    clean = [prof[0]] + [q for p, q in zip(prof, prof[1:]) if q != p]
    for i, ((r0, z0), (r1, z1)) in enumerate(zip(clean, clean[1:])):
        A, B = around(cx, cy, r0, n, turn), around(cx, cy, r1, n, turn); dz = z1 - z0; sl = (r0 - r1) / (math.hypot(r0 - r1, dz) or 1); cz = dz / (math.hypot(r0 - r1, dz) or 1)
        sm = (lambda p, sl=sl, cz=cz: unit(((p[0] - cx) * cz, (p[1] - cy) * cz, sl * max(.02, math.hypot(p[0] - cx, p[1] - cy))))) if smooth_ else None
        for k in range(n):
            j = (k + 1) % n; q = [(*A[k], z0), (*A[j], z0), (*B[j], z1), (*B[k], z1)]
            if r0 < 1e-3: q = [q[0], q[2], q[3]]
            elif r1 < 1e-3: q = q[:3]
            m.poly(q, mat, tint, a, unit((A[j][0] - A[k][0], A[j][1] - A[k][1], 0)) if r0 > 1e-3 else unit((B[j][0] - B[k][0], B[j][1] - B[k][1], 0)), (*A[k], z0), smooth=sm, plain=l > 2)
def spire(m, l, cx, cy, half, z0, z1, mat, tint=1.0, n=8, flare=.0, turn=None):
    """A helm over a square tower: four or eight sides, its foot swept out by `flare` metres."""
    sq = [(cx - half, cy - half), (cx + half, cy - half), (cx + half, cy + half), (cx - half, cy + half)]; e = .30; k = dict(plain=l > 2)
    if n == 4 or l > 1:
        b = [(cx + (x - cx) * (1 + e / half), cy + (y - cy) * (1 + e / half)) for x, y in sq]
        if flare and l < 2:
            zf = z0 + (z1 - z0) * .16; c = [(cx + (x - cx) * .62, cy + (y - cy) * .62) for x, y in sq]
            for i in range(4): j = (i + 1) % 4; m.poly([(*b[i], z0), (*b[j], z0), (*c[j], zf), (*c[i], zf)], mat, tint, .5, None, None, **k); m.poly([(*c[i], zf), (*c[j], zf), (cx, cy, z1)], mat, tint, .5, None, None, **k)
        else:
            for i in range(4): m.poly([(*b[i], z0), (*b[(i + 1) % 4], z0), (cx, cy, z1)], mat, tint, .5, None, None, **k)
    else:                                                               # eight sides over a square: broaches in the corners
        R = (half + e) / math.cos(math.pi / 8); O = around(cx, cy, R, 8, math.pi / 8); zb = z0 + (z1 - z0) * .10
        for i in range(8): m.poly([(*O[i], z0), (*O[(i + 1) % 8], z0), (cx, cy, z1)], mat, tint, .5, None, None)
        for i, (x, y) in enumerate(sq): q = (cx + (x - cx) * (1 + e / half), cy + (y - cy) * (1 + e / half)); a, b = O[(2 * i + 4) % 8], O[(2 * i + 5) % 8]; t = tuple((p + o) / 2 * .97 + c * .03 for p, o, c in zip(a, b, (cx, cy))); m.poly([(*a, z0), (*q, z0), (*t, z0 + (z1 - z0) * .13)], mat, tint, .5); m.poly([(*q, z0), (*b, z0), (*t, z0 + (z1 - z0) * .13)], mat, tint, .5)
def top_cross(m, l, x, y, z, high=1.6, east=False):
    if l > 1: return
    col = (.30, .24, .10) if east else (.05, .05, .05); t = .05; m.box(x - t, y - t, z - .3, x + t, y + t, z + high, 'flat', col, top=False); m.box(x - t, y - high * .28, z + high * .62, x + t, y + high * .28, z + high * .62 + .10, 'flat', col)
    if east and l == 0: m.box(x - t, y - high * .16, z + high * .80, x + t, y + high * .16, z + high * .80 + .08, 'flat', col); m.box(x - t, y - high * .18, z + high * .30, x + t, y + high * .18, z + high * .30 + .08, 'flat', col)
ONION = [(.80, 0), (1.06, .32), (1.16, .66), (1.05, 1.05), (.74, 1.44), (.38, 1.78), (.14, 2.10), (.05, 2.45), (0, 2.60)]
HELM = [(1.05, 0), (.92, .35), (.98, .75), (.90, 1.1), (.55, 1.45), (.40, 1.62), (.40, 2.1), (.52, 2.2), (.42, 2.5), (.16, 2.9), (0, 3.4)]          # baroque: a bell, a lantern, a little onion
def drum_dome(m, l, x, y, r, z0, high, wall, tint, roof, rtint, prof=ONION, n=12, win=True, east=True, cross_=1.6):
    """A drum with a dome on it."""
    if l == 3 and r < 1.3: return m.pole((x, y, z0), (x, y, z0 + high + 2.4 * r), r, 0, 4, roof, rtint, .5, plain=True)
    lathe(m, l, x, y, [(r, z0), (r, z0 + high)], n, wall, tint, 1.0, math.pi / n, l > 5); q = [(p * r, z0 + high + h * r) for p, h in prof]; lathe(m, l, x, y, q, n, roof, rtint, .5)
    if win and l < 2:
        for a in range(4): c, s = math.cos(a * math.pi / 2), math.sin(a * math.pi / 2); w = min(.8, r * .55); t = high * .62; m.cell((x + c * (r + .02) + s * w / 2, y + s * (r + .02) - c * w / 2, z0 + high * .2), (-s, c, 0), (0, 0, 1), w, t, 'arch' if m.page else 'window4')
    top_cross(m, l, x, y, q[-1][1], cross_, east)
def apse(m, l, x, y, r, z, roof, wall, tint, rtint, rise, n=5, win=None):
    """The rounded or five-sided east end at x, looking to +x."""
    P = [(x + r * math.cos(a), y + r * math.sin(a)) for a in np.linspace(-math.pi / 2, math.pi / 2, n + 1)]; e = 1 + .35 / r; k = dict(plain=l > 2)
    for a, b in zip(P, P[1:]):
        m.poly([(*a, -1.5), (*b, -1.5), (*b, z), (*a, z)], wall, tint, 1.0, None, (0, 0, 0), **k); A, B = [(x + (p[0] - x) * e, y + (p[1] - y) * e) for p in (a, b)]; m.poly([(*A, z - .15), (*B, z - .15), (x, y, z + rise)], roof, rtint, .5, **k)
        if win and l < 2: d = unit((b[0] - a[0], b[1] - a[1], 0)); w = min(1.0, math.dist(a, b) * .45); c = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2); o = (d[1] * .05, -d[0] * .05); m.cell((c[0] - d[0] * w / 2 + o[0], c[1] - d[1] * w / 2 + o[1], z * .28), d, (0, 0, 1), w, z * .5, win)
def buttress(h, n, w=.75, out=.9, top=.8, mat=None, tint=.95, sides='fb', skip=()):
    if h.l > 1: return
    for k in sides:
        al, o = SIDES[k]; H = h.plate * top
        for i in range(n + 1):
            if i in skip: continue
            u = -h.span(k) / 2 + w / 2 + (h.span(k) - w) * i / n; a, b = u - w / 2, u + w / 2; q = lambda u, z, d: h.at(k, u, z, d); M = mat or h.wall
            h.m.poly([q(a, -1.2, out), q(b, -1.2, out), q(b, H - out, out), q(a, H - out, out)], M, tint); h.m.poly([q(b, -1.2, out), q(b, -1.2, 0), q(b, H, 0), q(b, H - out, out)], M, tint); h.m.poly([q(a, -1.2, 0), q(a, -1.2, out), q(a, H - out, out), q(a, H, 0)], M, tint)
            h.m.poly([q(a, H - out, out), q(b, H - out, out), q(b, H, 0), q(a, H, 0)], 'ashlar' if h.m.page else 'shingle', .9)
def row_(h, side, n, name, w, t, z, far=2, inset=1.2):
    for i in range(n): h.cell(side, -h.span(side) / 2 + inset + (h.span(side) - 2 * inset) * (i + .5) / n, z, w, t, name, far, .04)

def church(l, page=1, wall=('brick', 1.0), roof=('plain', .92), nave=(18, 9.5, 8.5), pitch=52, aisles=None, transept=None, chancel=(7, 7, 7.5), apse_=True, tower=None, twin=None, win=('pointed', 1.2, 4.2), buttresses=0, turret=None, gable=None, porch_=False, plinth=('fieldstone', .5), steps=0, belltower=None, wide=.0):
    """nave, chancel: (length, width, height of the wall). tower: dict(w, h, top, ...). twin: the same for two at the west corners."""
    m = Mesh(page); wm, wt = wall; rm, rt = roof; L, W, H = nave; tw = (tower or {}).get('w', 0); total = tw + L + (chancel[0] if chancel else 0) + (chancel[1] / 2 if chancel and apse_ else 0); x0 = -total / 2 + tw; cx = x0 + L / 2
    A = aisles; hw = A[1] + .0 if A else H
    N = House(m, l, L, W, H, wm, wt, 1.0, cx, 0); R = Roof(L, W, H, pitch, ('gable', 'gable'), .35, .15, .10, cx, 0); N.walls(roof=R, gable=gable and gable[0], gtint=gable and gable[1]); R.crisp(m, rm, rt, l)
    if A:                                                               # lower aisles leaning against the nave
        d, z = A; t = 26; body = House(m, l, L - .3, W + 2 * d, z, wm, wt, 1.0, cx, 0); body.walls(); zi = z + math.tan(math.radians(t)) * d
        for sg in (-1, 1):
            y1, y0 = sg * (W / 2 + d + .3), sg * W / 2; q = [(cx - L / 2, y1, z - .1), (cx + L / 2, y1, z - .1), (cx + L / 2, y0, zi), (cx - L / 2, y0, zi)]; m.poly(q if sg < 0 else q[::-1], rm, rt, .5, (1, 0, 0), plain=l > 2)
            for e in (-1, 1): x = cx + e * (L / 2 - .15); q = [(x, y1 - sg * .3, z), (x, y0, z), (x, y0, zi)]; m.poly(q if (e > 0) != (sg < 0) else q[::-1], wm, wt, 1.0, (0, 1, 0), (0, 0, 0), n=(e, 0, 0), plain=l > 2) if l < 3 else None
        k = max(3, round(L / 3.6)); [row_(body, s, k, win[0], win[1] * .85, min(win[2] * .7, z * .6), z * .22) for s in 'fb']; [row_(N, s, k, win[0], win[1] * .7, min(1.6, H - zi - .7), zi + .35, 1) for s in 'fb'] if H - zi > 1.6 else None
        if buttresses: buttress(body, k, .7, .8, .85)
    else:
        k = max(2, round(L / 4.4)); [row_(N, s, k, win[0], win[1], win[2], H * .24) for s in 'fb']
        if buttresses: buttress(N, k)
    if plinth and l < 2: N.plinth(plinth[1], mat=plinth[0]) if not A else None
    if transept:
        a, b, z = transept; tx = x0 + L - a / 2 - .4; T = House(m, l, a, b, z, wm, wt, 1.0, tx, 0); s = Mesh(page); q = House(s, l, b, a, z, wm, wt); Q = Roof(b, a, z, pitch, ('gable', 'gable'), .3, .15, .10); q.walls('lr', roof=Q, gable=gable and gable[0], gtint=gable and gable[1]); Q.crisp(s, rm, rt, l); T.walls('rl'); [q.cell(c, 0, z * .25, win[1] * 1.3, win[2] * 1.1, win[0], 2, .04) for c in 'lr']; m.put(s, math.pi / 2, (tx, 0, 0))
    xe = x0 + L
    if chancel:
        a, b, z = chancel; C = House(m, l, a, b, z, wm, wt, 1.0, xe + a / 2, 0); Q = Roof(a, b, z, pitch, ('gable', 'gable'), .3, .05, .10, xe + a / 2, 0); C.walls('fbr' if not apse_ else 'fb', roof=Q); Q.crisp(m, rm, rt, l); [row_(C, s, max(1, round(a / 4)), win[0], win[1] * .9, win[2] * .85, z * .26) for s in 'fb']
        if buttresses: buttress(C, max(1, round(a / 4)))
        if apse_: apse(m, l, xe + a, 0, b / 2, z, rm, wm, wt, rt, math.tan(math.radians(pitch)) * b / 2 * .92, 5, win[0])
        if l < 2: v = House(m, l, a * .8, 3.6, 3.2, wm, wt, 1.0, xe + a * .45, -b / 2 - 1.7); V = Roof(a * .8, 3.6, 3.2, 38, ('gable', 'gable'), .25, .2, .08, xe + a * .45, -b / 2 - 1.7); v.walls(roof=V); V.crisp(m, rm, rt, l); v.cell('f', 0, .1, 1.0, 2.0, 'doorp', 1)      # sacristy
    def steeple(d, x, y):
        w, h, top = d['w'], d['h'], d['top']; tm, tt = d.get('wall', wall); S = House(m, l, w, w, h, tm, tt, 1.0, x, y); S.walls()
        if l < 2:
            for z in d.get('bands', (h * .36, h * .68)): m.box(x - w / 2 - .12, y - w / 2 - .12, z, x + w / 2 + .12, y + w / 2 + .12, z + .3, d.get('band', 'ashlar' if page else 'boards'), .95, bottom=l == 0)
            m.box(x - w / 2 - .2, y - w / 2 - .2, h - .35, x + w / 2 + .2, y + w / 2 + .2, h, d.get('band', 'ashlar' if page else 'boards'), .95, bottom=True)
        louvre = d.get('louvre', 'arch' if page else 'hatch')
        for s in 'fblr':
            if d.get('pair', w > 5): [S.cell(s, u, h * .74, w * .17, h * .17, louvre, 2, .04, .75) for u in (-w * .2, w * .2)]
            else: S.cell(s, 0, h * .74, w * .3, h * .16, louvre, 2, .04, .75)
        for s in 'fb': S.cell(s, 0, h * .42, w * .16, h * .13, win[0] if page else 'window4', 1, .04)
        if d.get('door', True): S.cell('l', 0, .1, 1.8 if page else 1.6, 3.4 if page else 2.6, 'gated' if page else 'doorp', 2, .05); S.cell('l', 0, h * .40, w * .3, w * .3 if win[0] != 'pointed' else h * .16, win[0] if page else 'window4', 2, .05)
        if buttresses and l < 2: buttress(S, 1, .9, .8, .5, sides='fbl')
        kind, high, *o = top; mat, ti = d.get('roof', roof)
        if kind == 'spire': spire(m, l, x, y, w / 2, h, h + high, mat, ti, o[0] if o else 8, .3); top_cross(m, l, x, y, h + high)
        elif kind == 'helm': lathe(m, l, x, y, [(p * w * .56, h + q * high / 3.4) for p, q in HELM], 8 if l == 0 else 8, mat, ti, .5, math.pi / 8, False); top_cross(m, l, x, y, h + high)
        elif kind == 'onion': lathe(m, l, x, y, [(p * w * .48, h + q * high / 2.6) for p, q in ONION], 12, mat, ti, .5); top_cross(m, l, x, y, h + high)
        elif kind == 'saddle': s = Mesh(page); Q = Roof(w, w, 0, math.degrees(math.atan(high / (w / 2))), ('gable', 'gable'), .25, .1, .1); q = House(s, l, w, w, 0, tm, tt); q.base = 0; q.l = max(l, 1); q.walls('lr', roof=Q); Q.crisp(s, mat, ti, l); m.put(s, math.pi / 2 if o and o[0] else 0, (x, y, h)); top_cross(m, l, x, y, h + high, 1.1)
        if d.get('pinnacles') and l < 2:
            for a in (-1, 1):
                for b in (-1, 1): px, py = x + a * (w / 2 - .2), y + b * (w / 2 - .2); m.box(px - .35, py - .35, h - .2, px + .35, py + .35, h + 1.3, tm, tt, top=False); spire(m, max(l, 1), px, py, .35, h + 1.3, h + 3.6, mat, ti, 4)
    if tower: steeple(tower, x0 - tw / 2, 0)
    if twin: [steeple({**twin, 'door': False}, x0 + twin['w'] / 2 - .4, sg * (W / 2 + (A[0] if A else 0) - twin['w'] / 2 + .5)) for sg in (-1, 1)]; N.cell('l', 0, .1, 1.9, 3.4, 'gated', 2, .05); N.cell('l', 0, H * .62, 2.0, 2.2, 'arch', 2, .05)
    if not tower and not twin: N.cell('l', 0, .1, 1.6, 2.6, 'doorp', 2, .05); N.cell('l', 0, H * .8, 1.0, 1.3, 'window4', 2, .05)
    if turret and l < 3: tx = xe - 1.2; z = R.ridge; lathe(m, l, tx, 0, [(.55, z - .4), (.55, z + 1.3)], 8, 'sheet' if page else 'boards', .9, 0, 0, False); (spire(m, max(l, 1), tx, 0, .6, z + 1.3, z + turret, rm if page == 0 else 'sheet', .9, 4) if turret > 3 else lathe(m, l, tx, 0, [(p * .75, z + 1.3 + q * .75) for p, q in ONION], 8, 'sheet' if page else 'shingle', .9)); top_cross(m, l, tx, 0, z + max(turret, 3.0), 1.0)
    if porch_ and l < 3: x = x0 + 4; s = House(m, l, 3.4, 2.6, 2.7, wm, wt, 1.0, x, -W / 2 - (A[0] if A else 0) - 1.2); s.walls('flr'); z = 2.7; g = Mesh(page); Q = Roof(2.6, 3.4, 2.7, 45, ('gable', 'gable'), .25, .2, .08); q = House(g, l, 2.6, 3.4, 2.7, wm, wt); q.walls('l', roof=Q, z0=2.68); Q.crisp(g, rm, rt, l); m.put(g, math.pi / 2, (x, -W / 2 - (A[0] if A else 0) - 1.2, 0)); s.cell('f', 0, .1, 1.4, 2.3, 'doorp', 1)
    if steps and l < 3: h = House(m, l, L, W, H, wm, wt, 1.0, cx, 0); g = Mesh(page); q = House(g, l, L, W, H, wm, wt); q.m = g; Q = Roof(L, W, H, pitch, ('gable', 'gable'), .3, .0, .10); firewall(q, Q, l, None, .5, wm, wt, 'r' if tower else 'lr', steps); m.put(g, 0, (cx, 0, 0))
    m.shadow(rays=30 if l < 2 else 16); return m

def east(l, page=1, wall=('plaster', (1.04, 1.03, 1.0)), roof=('sheet', (.55, .80, .62)), size=11.0, h=8.5, five=True, belfry=True, big=2.6, chancel_=True):
    """An Orthodox parish church of the Russian state style: a cube with one or five domes, a refectory and a belfry over the door, all in one line."""
    m = Mesh(page); wm, wt = wall; rm, rt = roof; S = size; cx = 3.2; N = House(m, l, S, S, h, wm, wt, 1.0, cx, 0); R = Roof(S, S, h, 24, (('hip', 24), ('hip', 24)), .35, .35, .08, cx, 0); N.walls(); R.crisp(m, rm, rt, l); [row_(N, s, 3, 'arch' if page else 'window6', 1.1, 3.0 if page else 1.3, h * .28) for s in 'fb']
    if l < 2: m.box(cx - S / 2 - .15, -S / 2 - .15, h - .5, cx + S / 2 + .15, S / 2 + .15, h - .1, 'plaster' if page else wm, 1.08 if page else wt); [m.box(cx + sx * S / 2 - .3, sy * S / 2 - .3, 0, cx + sx * S / 2 + .3, sy * S / 2 + .3, h, wm, 1.08 if page else wt, top=False) for sx in (-1, 1) for sy in (-1, 1)]
    drum_dome(m, l, cx, 0, big, R.ridge - 1.2, 3.6, wm, wt, rm, rt)
    if five: [drum_dome(m, l, cx + sx * S * .30, sy * S * .30, big * .42, h + .3, 2.2, wm, wt, rm, rt, n=8, win=False, cross_=1.0) for sx in (-1, 1) for sy in (-1, 1)] if l < 3 else None
    if chancel_: apse(m, l, cx + S / 2, 0, S * .30, h * .62, rm, wm, wt, rt, 1.8, 5, 'arch' if page else 'window6')
    if belfry:
        a = 5.4; Q = House(m, l, a, S * .62, h * .62, wm, wt, 1.0, cx - S / 2 - a / 2, 0); V = Roof(a, S * .62, h * .62, 30, ('gable', 'gable'), .3, 0, .08, cx - S / 2 - a / 2, 0); Q.walls('fb'); V.crisp(m, rm, rt, l); row_(Q, 'f', 2, 'arch' if page else 'window6', 1.0, 2.2 if page else 1.2, h * .2); row_(Q, 'b', 2, 'arch' if page else 'window6', 1.0, 2.2 if page else 1.2, h * .2)
        w = 4.4; tx = cx - S / 2 - a - w / 2 + .3; B = House(m, l, w, w, h * 1.55, wm, wt, 1.0, tx, 0); B.walls(); [B.cell(s, 0, h * 1.12, w * .42, h * .30, 'arch' if page else 'hatch', 2, .04, .7) for s in 'fblr']; B.cell('l', 0, .1, 1.7, 2.8, 'gated' if page else 'doorp', 2)
        if l < 2: m.box(tx - w / 2 - .15, -w / 2 - .15, h * 1.0, tx + w / 2 + .15, w / 2 + .15, h * 1.0 + .3, 'plaster' if page else wm, 1.06 if page else wt, bottom=True)
        z = h * 1.55; spire(m, max(l, 1), tx, 0, w / 2, z, z + 3.4, rm, rt, 4, .3) if l < 3 else None; drum_dome(m, l, tx, 0, .95, z + 1.9, 1.5, wm, wt, rm, rt, n=8, win=False, cross_=1.2)
    m.shadow(rays=30 if l < 2 else 16); return m

def tserkva(l, v=0):
    """Timber churches of the east. 0: three parts in a row, each with its own tiers and dome (Boyko). 1: Ukrainian, limed, one dome and hipped roofs. 2: Lemko, boarded, a tower and three onions falling in height."""
    m = Mesh(0); wm, wt = [('logs', .95), ('boards', (1.15, 1.08, .95)), ('shingle', .95)][v]; rm, rt = 'shingle', [.92, (.72, .88, .78), .85][v]
    parts = [((-6.4, 5.2, 3), (0, 7.2, 5), (6.0, 5.0, 2)), ((-5.8, 5.2, 1), (0, 7.4, 2), (5.8, 5.2, 1)), ((-6.6, 4.6, 1), (0, 7.4, 2), (6.2, 5.2, 1))][v]
    for i, (x, w, tiers) in enumerate(parts):
        h = [2.9, 3.6, 2.9][i] * (1.15 if v else 1); H = House(m, l, w, w, h, wm, wt, 0, x, 0); H.walls(); z = h; r = w / 2
        if v == 0 and l < 3:                                            # an apron roof on brackets right round, below the tiers
            e = 1.5; q = around(x, 0, (r + e) * 1.414, 4, -3 * math.pi / 4); p = around(x, 0, r * 1.414, 4, -3 * math.pi / 4)
            for k in range(4): j = (k + 1) % 4; m.poly([(*q[k], h - .9), (*q[j], h - .9), (*p[j], h + .2), (*p[k], h + .2)], rm, rt, .5); m.poly([(*q[j], h - .98), (*q[k], h - .98), (*p[k], h + .1), (*p[j], h + .1)], 'boards', .5) if l < 2 else None
        if v == 2 and i == 0:                                           # the belfry, leaning in as it rises
            lathe(m, l, x, 0, [(w * .70, h), (w * .60, 9.2)], 4, 'boards', .85, 0, math.pi / 4, False); spire(m, max(l, 2), x, 0, w * .43, 9.15, 10.4, rm, rt, 4); drum_dome(m, l, x, 0, 1.2, 9.6, .5, 'boards', .9, rm, rt, n=8, win=False); continue
        t = tiers if l < 2 else 1; R = r
        for k in range(tiers):                                          # tiers: a sloping roof, then a low wall of logs, narrower
            r2 = r * (.76 if tiers > 2 else .58); dz = (r - r2) * 1.15; a, b = around(x, 0, (r + .35) * 1.414, 4, math.pi / 4), around(x, 0, r2 * 1.414, 4, math.pi / 4)
            for q in range(4): j = (q + 1) % 4; m.poly([(*a[q], z - .1), (*a[j], z - .1), (*b[j], z + dz), (*b[q], z + dz)], rm, rt, .5, plain=l > 2)
            z += dz; g = .75 if k < tiers - 1 else .55; lathe(m, l, x, 0, [(r2 * 1.414, z), (r2 * 1.414, z + g)], 4, wm if v == 0 else 'boards', wt if v == 0 else .9, 0, math.pi / 4, False) if l < 3 else None; z += g; r = r2
        if v == 0: spire(m, max(l, 1), x, 0, r, z, z + r * 1.5, rm, rt, 4); drum_dome(m, l, x, 0, .38, z + r * 1.2, .5, 'boards', .9, rm, rt, n=6, win=False, cross_=1.1)
        else: lathe(m, l, x, 0, [(r * 1.30, z), (r * .9, z + r * .9), (r * .35, z + r * 1.5)], 8, rm, rt, .5, math.pi / 8); drum_dome(m, l, x, 0, (.8 if i == 1 else .55), z + r * 1.3, .8, 'boards', .9, rm, rt, n=8, win=False, cross_=1.3)
        if i == 1: [H.cell(s, u, 1.2, .9, 1.1, 'window6', 2) for s in 'fb' for u in (-1.7, 1.7)]
        elif i == 2: H.cell('f', 0, 1.2, .8, 1.0, 'window4', 2); H.cell('b', 0, 1.2, .8, 1.0, 'window4', 2)
        else: H.cell('l', 0, .1, 1.2, 2.1, 'doorp', 2)
        if v == 0: H.corners()
        H.plinth(.35)
    m.shadow(rays=30 if l < 2 else 16); return m

def synagogue(l, v=0):
    """0: masonry of the 17th or 18th century, high hall, broken roof, low annexes. 1: timber (after Wolpa): three tiers of roof, pavilions at the corners. 2: brick, round-arched, about 1880. 3: a plain prayer house of a small town."""
    if v == 1:
        m = Mesh(0); a, h = 14.2, 7.2; H = House(m, l, a, a, h, 'boards', (1.0, .92, .80), 0); H.walls(); r, z = a / 2, h
        for k, (r2, up) in enumerate(((4.6, 1.1), (2.6, 1.0), (0, 0))):
            p, dz = 1.0 if k else .85, 0; dz = (r - r2) * p; A, B = around(0, 0, (r + (.8, .45, .4)[k]) * 1.414, 4, math.pi / 4), around(0, 0, max(r2, .001) * 1.414, 4, math.pi / 4)
            if l > 2 and k == 0: B, dz, r2 = around(0, 0, .001, 4, math.pi / 4), 9.4, 0
            for q in range(4): j = (q + 1) % 4; f = [(*A[q], z - .25), (*A[j], z - .25), (*B[j], z + dz), (*B[q], z + dz)]; m.poly(f if r2 else f[:3], 'shingle', .92, .5, plain=l > 2)
            z += dz
            if r2: lathe(m, l, 0, 0, [(r2 * 1.414, z), (r2 * 1.414, z + up)], 4, 'boards', .9, 0, math.pi / 4, False); z += up; r = r2
            elif l > 2: break
        for sy in (-1, 1):                                              # women's rooms along both sides, vestibule at the west
            q = House(m, l, a - 3, 3.0, 3.0, 'boards', .95, 0, 0, sy * (a / 2 + 1.5)); q.walls('flr' if sy < 0 else 'blr'); e = [(-(a - 3) / 2 - .3, sy * (a / 2 + 3.4), 2.85), ((a - 3) / 2 + .3, sy * (a / 2 + 3.4), 2.85), ((a - 3) / 2 + .3, sy * a / 2, 4.6), (-(a - 3) / 2 - .3, sy * a / 2, 4.6)]; m.poly(e if sy < 0 else e[::-1], 'shingle', .9, .5, (1, 0, 0), plain=l > 2); row_(q, 'f' if sy < 0 else 'b', 5, 'window4', .7, .8, 1.3)
            if l < 3: c = House(m, l, 4.0, 4.0, 5.6, 'boards', (1.05, .95, .82), 0, -a / 2 - .6, sy * (a / 2 - .6)); c.walls(); Q = Roof(4.0, 4.0, 5.6, 45, (('hip', 45), ('hip', 45)), .45, .45, .08, -a / 2 - .6, sy * (a / 2 - .6), mansard=(.9, 58)); Q.crisp(m, 'shingle', .92, l); [c.cell(s, 0, 3.4, .9, 1.1, 'window6', 2) for s in ('fl' if sy < 0 else 'bl')]
        q = House(m, l, 3.6, a - 6, 3.4, 'boards', .95, 0, -a / 2 - 1.8, 0); q.walls('flb'); m.poly([(-a / 2 - 3.9, a / 2 - 2.8, 3.2), (-a / 2 - 3.9, -a / 2 + 2.8, 3.2), (-a / 2, -a / 2 + 2.8, 5.0), (-a / 2, a / 2 - 2.8, 5.0)], 'shingle', .9, .5, (0, 1, 0), plain=l > 2); q.cell('l', 0, .1, 1.5, 2.2, 'doorp', 2)
        for s in 'fbr': row_(H, s, 4 if s != 'r' else 2, 'window6', 1.0, 1.7, 5.0 if s != 'r' else 3.4)
        H.plinth(.4); m.shadow(rays=30 if l < 2 else 16); return m
    m = Mesh(1); a, b, h = [(16.0, 14.6, 9.4), None, (20.0, 12.6, 9.0), (15.6, 10.4, 6.6)][v]; wm, wt = [('plaster', (1.0, .95, .84)), None, ('brick', 1.0), ('plaster', (1.02, .97, .86))][v]; x = [2.0, 0, 0, 0][v]
    H = House(m, l, a, b, h, wm, wt, 1.0 if wm == 'plaster' else 0, x, 0)
    if v == 0: R = Roof(a, b, h, 58, (('hip', 58), ('hip', 58)), .45, .45, .10, x, 0, mansard=(3.2, 34)); H.walls(); mat = ('plain', .90)
    elif v == 2: R = Roof(a, b, h, 34, ('gable', 'gable'), .3, .1, .10, x, 0); H.walls(roof=R); mat = ('sheet', .9)
    else: R = Roof(a, b, h, 36, (('hip', 36), ('hip', 36)), .4, .4, .10, x, 0); H.walls(); mat = ('pan', .9)
    if v == 0:                                                          # a mansard hipped on all four sides needs its flat part hipped too
        t = math.tan(math.radians(34)); T = math.tan(math.radians(58)); xb = a / 2 - 3.2 / T; R.planes += [('l', t, 0.0, h + 3.2 - t * (x - xb)), ('r', -t, 0.0, h + 3.2 + t * (x + xb))]
    R.crisp(m, *mat, l); n = [4, 0, 5, 3][v]; w, t = [(1.35, 4.4), 0, (1.2, 4.2), (1.1, 2.9)][v]; z = [3.6, 0, 3.4, 2.8][v]
    for s in 'fb': row_(H, s, n, 'arch', w, t, z)
    row_(H, 'r', 2, 'arch', w, t, z)
    if l < 2: m.box(x - a / 2 - .15, -b / 2 - .15, h - .45, x + a / 2 + .15, b / 2 + .15, h - .05, 'plaster', 1.08, 1.0, bottom=True)
    if v == 0:
        buttress(H, 4, .9, .9, .72, tint=1.02)
        for sy in (-1, 1): q = House(m, l, a - 2, 3.4, 3.4, wm, wt, 1.0, x, sy * (b / 2 + 1.7)); q.walls('flr' if sy < 0 else 'blr'); e = [(x - a / 2 + .8, sy * (b / 2 + 3.7), 3.25), (x + a / 2 - .8, sy * (b / 2 + 3.7), 3.25), (x + a / 2 - .8, sy * b / 2, 4.9), (x - a / 2 + .8, sy * b / 2, 4.9)]; m.poly(e if sy < 0 else e[::-1], 'plain', .88, .5, (1, 0, 0), plain=l > 2); row_(q, 'f' if sy < 0 else 'b', 4, 'window6', .9, 1.1, 1.2)
        q = House(m, l, 5.0, b, 5.6, wm, wt, 1.0, x - a / 2 - 2.5, 0); q.walls('flb'); m.poly([(x - a / 2 - 5.3, b / 2 + .3, 5.45), (x - a / 2 - 5.3, -b / 2 - .3, 5.45), (x - a / 2, -b / 2 - .3, 8.3), (x - a / 2, b / 2 + .3, 8.3)], 'plain', .9, .5, (0, 1, 0), plain=l > 2)
        for sy in (-1, 1): m.poly([(x - a / 2 - 5.0, sy * b / 2, 5.6), (x - a / 2, sy * b / 2, 5.6), (x - a / 2, sy * b / 2, 8.2)][::(1 if sy < 0 else -1)], wm, wt, 1.0, plain=l > 2)
        q.cell('l', 0, .1, 1.6, 2.6, 'doorp', 2); row_(q, 'f', 1, 'window6', .95, 1.2, 1.4); [q.cell('l', u, 3.4, .95, 1.2, 'window6', 2) for u in (-4, 0, 4)]
    elif v == 2:                                                        # the west front: three doors, a great round window, pilasters and stepped gable
        H.cell('l', 0, .1, 1.8, 3.2, 'gated', 2); [H.cell('l', u, .1, 1.3, 2.6, 'doorp', 2) for u in (-3.6, 3.6)]; H.cell('l', 0, 5.0, 2.6, 2.8, 'arch', 2); [H.cell('l', u, 4.6, 1.1, 2.8, 'arch', 2) for u in (-3.9, 3.9)]; buttress(H, 5, .7, .35, .93, tint=.92); firewall(House(m, l, a, b, h, wm, wt), R, l, None, .7, 'brick', .95, 'l')
        if l < 2: [m.box(x - a / 2 - .35, y - .35, 0, x - a / 2, y + .35, h + 1.6, 'brick', .9, top='ashlar') for y in (-b / 2 + .35, -2.2, 2.2, b / 2 - .35)]
    else: H.cell('l', 0, .1, 1.5, 2.5, 'doorp', 2); [H.cell('l', u, 3.7, .95, 1.4, 'window6', 2) for u in (-3, 0, 3)]; row_(H, 'f', 5, 'window6', .85, 1.0, .9, 1); row_(H, 'b', 5, 'window6', .85, 1.0, .9, 1)
    H.plinth(.5); m.shadow(rays=30 if l < 2 else 16); return m
def mosque(l):                                                          # of the Tatars of Podlasie (Kruszyniany): boards, two square towers with little helms
    m = Mesh(0); T = ('boards', (.72, 1.0, .78)); H = House(m, l, 13.0, 10.0, 4.6, *T, 0, .8, 0); R = Roof(13.0, 10.0, 4.6, 45, (('half', .45, 56),) * 2, .45, .35, .08, .8, 0); H.walls(roof=R); R.crisp(m, 'shingle', .9, l)
    for sy in (-1, 1): q = House(m, l, 2.7, 2.7, 9.4, *T, 0, -6.2, sy * 3.2); q.walls(); spire(m, l, -6.2, sy * 3.2, 1.35, 9.4, 11.2, 'shingle', .9, 4); lathe(m, l, -6.2, sy * 3.2, [(p * .75, 10.8 + z * .8) for p, z in ONION], 8, 'shingle', .85, .5); q.cell('l', 0, 6.6, .8, 1.2, 'window4', 2); q.cell('f' if sy < 0 else 'b', 0, 6.6, .8, 1.2, 'window4', 2)
    lathe(m, l, 1.0, 0, [(.7, R.ridge - .3), (.7, R.ridge + 1.0)], 8, *T, 0, 0, False); lathe(m, l, 1.0, 0, [(p * .85, R.ridge + 1.0 + z * .85) for p, z in ONION], 8, 'shingle', .85, .5)
    for s in 'fb': row_(H, s, 5, 'window6', .95, 1.3, 1.6)
    H.cell('l', 0, .1, 1.3, 2.1, 'doorp', 2); H.plinth(.5); m.shadow(rays=30 if l < 2 else 16); return m

PL, SH = (1.03, 1.0, .92), ('shingle', .9)
T = {
 'Church_Polish_1': dict(nave=(17, 8.6, 10.5), pitch=54, aisles=(3.4, 5.6), transept=(6.4, 16.4, 9.6), chancel=(5.5, 7.4, 9.2), tower=dict(w=6.2, h=23, top=('spire', 17), pinnacles=True), roof=('sheet', .85), buttresses=1, turret=5.2, win=('pointed', 1.3, 4.6)),               # brick, about 1900
 'Church_Polish_2': dict(wall=('plaster', PL), roof=('plain', .9), nave=(19, 10.4, 9.0), pitch=46, chancel=(7, 7.6, 8.2), twin=dict(w=4.6, h=15.5, top=('helm', 7.5), roof=('sheet', (.55, .82, .66))), win=('arch', 1.3, 3.4), turret=2.9, porch_=True),                       # baroque
 'Church_Polish_3': dict(page=0, wall=('boards', (1.05, .98, .86)), roof=SH, nave=(14, 9.0, 5.8), pitch=52, chancel=(6, 6.4, 5.4), tower=dict(w=4.8, h=11.5, top=('helm', 5.0), roof=SH, louvre='hatch'), win=('window6', 1.0, 1.7), turret=2.9, porch_=True, gable=('boards', .95)),  # timber
 'Church_Polish_4': dict(wall=('plaster', (1.05, 1.03, .98)), roof=('pan', .92), nave=(16, 9.6, 7.8), pitch=46, chancel=(6.5, 7.2, 7.0), tower=dict(w=5.4, h=17, top=('spire', 6.5, 4), roof=('sheet', .85)), win=('arch', 1.2, 3.0), turret=2.9),                                       # plain, 19th century
 'Church_Log_1': dict(page=0, wall=('logs', .98), roof=SH, nave=(13, 8.6, 5.2), pitch=48, chancel=(5.4, 6.2, 4.8), tower=dict(w=4.4, h=10.0, top=('spire', 5.0, 4), roof=SH, wall=('boards', .9), louvre='hatch'), win=('window6', .95, 1.3), turret=2.9, gable=('boards', .9)),
 'Church_Log_2': dict(wall=('plaster', (1.05, 1.03, .97)), roof=('sheet', (.62, .86, .70)), nave=(20, 11.0, 9.6), pitch=36, chancel=(6.5, 8.0, 8.6), twin=dict(w=4.8, h=18.5, top=('helm', 8.0), roof=('sheet', (.55, .82, .66))), win=('arch', 1.3, 3.8), turret=2.9),                 # Vilnius baroque
 'Church_Prussian_1': dict(roof=('pan', .92), nave=(19, 10.2, 8.6), pitch=52, chancel=(6.5, 7.6, 7.6), apse_=False, tower=dict(w=7.0, h=19, top=('saddle', 6.0, 1)), buttresses=1, win=('pointed', 1.2, 4.6), steps=6, porch_=True),                                                    # brick, the Order's time
 'Church_Prussian_2': dict(wall=('rubble', .98), roof=('pan', .9), nave=(16, 9.6, 6.6), pitch=48, chancel=None, tower=dict(w=5.6, h=13.5, top=('spire', 9.0), wall=('boards', .82), roof=('slate', .92), louvre='hatch', band='boards'), win=('arch', 1.2, 2.8), porch_=True), # Lutheran, field stone
 'Church_Silesian_1': dict(nave=(18, 9.8, 10.2), pitch=54, transept=(6.2, 15.6, 9.6), chancel=(6, 7.8, 9.4), tower=dict(w=6.4, h=24, top=('spire', 16), pinnacles=True, roof=('slate', .95)), roof=('plain', .88), buttresses=1, win=('pointed', 1.3, 5.0), turret=5.0),
 'Church_Silesian_2': dict(page=0, wall=('logs', .85), roof=SH, nave=(13, 8.4, 5.0), pitch=54, chancel=(5.6, 6.2, 4.8), tower=dict(w=5.0, h=11.0, top=('helm', 4.6), roof=SH, wall=('boards', .8), louvre='hatch'), win=('window6', .9, 1.2), gable=('boards', .8), porch_=True),
 'Church_Carpathian_1': dict(page=0, wall=('shingle', .95), roof=('shingle', .82), nave=(12.5, 8.4, 5.0), pitch=58, chancel=(5.6, 6.0, 4.8), tower=dict(w=5.0, h=13.0, top=('spire', 8.5, 4), roof=('shingle', .82), wall=('boards', .85), louvre='hatch'), win=('window6', .9, 1.2), turret=2.9, gable=('boards', .85)),
 'Church_German_1': dict(wall=('rubble', 1.0), roof=('plain', .9), nave=(17, 9.4, 7.4), pitch=50, chancel=(6, 7.0, 6.8), tower=dict(w=5.8, h=16.5, top=('spire', 14), roof=('slate', .95)), win=('arch', 1.2, 3.2), porch_=True),
 'Church_German_2': dict(wall=('plaster', PL), roof=('plain', .92), nave=(18, 10.2, 8.4), pitch=46, chancel=(6.5, 7.8, 7.6), tower=dict(w=5.6, h=19, top=('onion', 7.5), roof=('sheet', (.55, .82, .66))), win=('arch', 1.3, 3.4)),                                                   # baroque, the south
 'Church_German_3': dict(nave=(18, 11.0, 9.0), pitch=50, chancel=(5, 7.4, 8.0), tower=dict(w=6.4, h=22, top=('spire', 18), roof=('slate', .92)), roof=('slate', .95), buttresses=1, win=('pointed', 1.3, 4.4), porch_=True),
 'Church_French_1': dict(wall=('ashlar', 1.0), roof=('slate', .98), nave=(17, 8.6, 9.0), pitch=46, aisles=(3.0, 5.0), transept=(5.6, 15.4, 8.4), chancel=(6, 7.2, 8.6), tower=dict(w=5.6, h=17, top=('spire', 11)), win=('pointed', 1.1, 3.4), buttresses=1),
 'Church_French_2': dict(wall=('rubble', 1.02), roof=('plain', .88), nave=(16, 8.8, 7.0), pitch=44, chancel=(6.5, 7.0, 6.6), tower=dict(w=5.4, h=14.5, top=('saddle', 4.2, 0)), win=('arch', 1.0, 2.6), porch_=True),                                                                   # saddleback tower
 'Church_French_3': dict(wall=('ashlar', 1.05), roof=('slate', 1.0), nave=(18, 9.4, 9.8), pitch=52, transept=(5.8, 15.8, 9.0), chancel=(6, 7.4, 9.0), tower=dict(w=6.0, h=21, top=('spire', 17), pinnacles=True), win=('pointed', 1.2, 4.8), buttresses=1),                          # rebuilt after 1918
 'Church_Norman_1': dict(wall=('rubble', 1.05), roof=('slate', .96), nave=(16, 8.4, 7.2), pitch=48, chancel=(7, 6.8, 6.8), apse_=False, tower=dict(w=5.2, h=15, top=('spire', 12)), win=('arch', .9, 2.6), buttresses=1, porch_=True),
}
def one(f, *a, **k): return [f(l, *a, **k) for l in range(4)]
def build(only=None):
    J = {n: (church, (), k) for n, k in T.items()}
    J |= {'EastChurch_Log_1': (east, (), {}), 'EastChurch_Log_2': (east, (), dict(wall=('brick', 1.02), roof=('sheet', (.62, .66, .72)), five=False, big=2.4)), 'EastChurch_Russian_1': (east, (), dict(wall=('plaster', (1.05, 1.05, 1.03)), roof=('sheet', (.50, .62, .85)), size=11.4, h=9.2)),
          'EastChurch_Russian_2': (east, (), dict(page=0, wall=('boards', (1.12, 1.05, .92)), roof=('shingle', (.70, .86, .76)), size=9.0, h=6.0, five=False, big=1.8)), 'EastChurch_Ukrainian_1': (tserkva, (1,), {}), 'EastChurch_Ukrainian_2': (east, (), dict(wall=('plaster', (1.0, .92, .72)), roof=('sheet', (.55, .82, .66)), big=2.3, five=False)),
          'EastChurch_Carpathian_1': (tserkva, (0,), {}), 'EastChurch_Carpathian_2': (tserkva, (2,), {}), 'Synagogue_Polish_1': (synagogue, (0,), {}), 'Synagogue_Log_1': (synagogue, (1,), {}), 'Synagogue_Polish_2': (synagogue, (2,), {}), 'Synagogue_Polish_3': (synagogue, (3,), {}), 'Mosque_Log_1': (mosque, (), {})}
    return {n: model(n, one(f, *a, **k), thin=int(n == 'EastChurch_Carpathian_1'), kind='big') for n, (f, a, k) in J.items() if not only or n in only}
if __name__ == '__main__': start(); export('sacred', build().values(), 'big')
