# Great churches from numbers: a nave with aisles, arms, a round or square east end, flying buttresses, towers with their tops. The west front looks to -y, the choir lies at +y. Used by the tables of cities.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arch import *
def spirelet(m, x, y, z0, z1, r, tint=.75, n=8, mat='lead'): turned(m, x, y, [(r, z0), (r, z0 + (z1 - z0) * .22), (r * 1.15, z0 + (z1 - z0) * .23), (.05, z1)], n, mat, tint, smooth=False)
def flyer(m, x0, y, z0, x1, z1, w=.9, tint=1.0):                         # a flying buttress from the pier at x0 to the wall at x1
    if m.l > 1: return
    d = 2.0; a, b = (x0, z0), (x1, z1)
    for s in (-1, 1): q = [(x0, y + s * w / 2, z0 - d), (x1, y + s * w / 2, z1 - d * .7), (x1, y + s * w / 2, z1), (x0, y + s * w / 2, z0)]; m.poly(q if (x1 > x0) == (s < 0) else q[::-1], 'smooth', dim_(tint, .92))
    q = [(x0, y - w / 2, z0), (x1, y - w / 2, z1), (x1, y + w / 2, z1), (x0, y + w / 2, z0)]; m.poly(q if x1 > x0 else q[::-1], 'smooth', tint)
def spire(m, x, y, h, z0, z1, mat='slate', tint=1.0, n=4, over=.3):
    q = rect(x - h - over, y - h - over, x + h + over, y + h + over) if n == 4 else ring(x, y, (h + over) / math.cos(math.pi / n), n, math.pi / n); [m.poly([(*q[i], z0), (*q[(i + 1) % n], z0), (x, y, z1)], mat, tint) for i in range(n)]
def crockets(m, x, y, h, z0, z1, n=8, tint=1.0):                         # an openwork spire of stone
    k = 5 if m.l == 0 else 3; q = lambda t: ring(x, y, h * (1 - t) / math.cos(math.pi / n) + .05, n, math.pi / n)
    if m.l > 1: return [m.poly([(*q(0)[i], z0), (*q(0)[(i + 1) % n], z0), (x, y, z1)], 'smooth', dim_(tint, .75)) for i in range(n)]
    for j in range(k):
        a, b = j / k, (j + 1) / k
        for i in range(n): A, B, C, D = (*q(a)[i], z0 + (z1 - z0) * a), (*q(a)[(i + 1) % n], z0 + (z1 - z0) * a), (*q(b)[(i + 1) % n], z0 + (z1 - z0) * b), (*q(b)[i], z0 + (z1 - z0) * b); m.poly([A, B, C, D], 'smooth', dim_(tint, .82)); m.l or m.beam(A, D, .5, .5, 'smooth', tint, ends=False)
def tower(m, x, y, w, stages, tint=1.0, mat='lime', win=None, butt=1.2, parapet='baluster', top=None, pinn=8.0, skip=()):
    """A square tower of side 2w: stages = [(top, cell, how many, width, height, z) ...]; corner buttresses that end in pinnacles; top: ('spire', material, z) | ('open', z) | ('eight', z of its top, material, z) | None."""
    z = -3.0; Q = rect(x - w, y - w, x + w, y + w); zt = stages[-1][0]; walls(m, Q, z, zt, mat, tint); lid(m, Q, zt, 'lead', .85)
    for t, c, n, cw, ch, cz in stages:
        cornice(m, Q, t - .9, 1.0, .5, tint=tint, top='smooth') if m.l < 2 else None
        for i, (a, b) in edges_(Q):
            if i in skip: continue
            openings(m, a, b, cz, c, n, cw, ch, margin=w * .22, tint=tint) if c else None; dark(m, a, b, cz + ch * .1, cz + ch * .85, .6 * min(1, cw * n / (2 * w)), margin=w * .25) if c else None
    if m.l < 3 and butt: [m.box(x + ex * w - butt, y + ey * w - butt, -3, x + ex * w + butt, y + ey * w + butt, zt - 1, 'smooth', tint, top=False) for ex in (-1, 1) for ey in (-1, 1)]; pinn and [pinnacle(m, x + ex * w, y + ey * w, zt - 1, zt + pinn, butt * 1.7, .7, tint) for ex in (-1, 1) for ey in (-1, 1)]
    if parapet and m.l < 2: walls_band(m, outset(Q, .3), zt, 1.6, parapet, tint)
    if top:
        k, *a = top
        if k == 'spire': spire(m, x, y, w * .86, zt, a[1], a[0], a[2] if len(a) > 2 else 1.0, 8)
        if k == 'open': crockets(m, x, y, w * .86, zt, a[0], 8, tint)
        if k == 'eight': r = w * .84 / math.cos(math.pi / 8); P = ring(x, y, r, 8, math.pi / 8); walls(m, P, zt, a[0], mat, tint); [openings(m, p, q, zt + 1.5, 'lancet1', 1, w * .42, (a[0] - zt) * .8, tint=tint) for i, (p, q) in edges_(P)]; a[1] == 'open' and crockets(m, x, y, w * .84, a[0], a[2], 8, tint) or a[1] != 'open' and spire(m, x, y, w * .86, a[0], a[2], a[1], 1.0, 8)
def church(l, L, k, w, ha, hc, hr, arms=None, y0=None, front=12.0, east='round', bays=8, roof=('lead', .8), tint=1.0, fly=True, tribune=None, win=('lancet', 'lancet'), mat='lime', gable=True, rose=0.0, doors=((0, 7, 9),), m=None, wide=None, arm_rose=True, pinn=6.0):
    """L long; the nave 2k wide with walls hc high and its ridge at hr; aisles out to w, ha high; arms: (y, half width, how far out, height); front: where the towers' block ends; tribune: (half width, height)."""
    m = m or Stone(l); f = -L / 2 if y0 is None else y0; e = f + L; ye = e - (w if east == 'round' else 0); n = (10, 8, 6, 4)[l]; b = f + front; T = tint
    ap = lambda r, z: [(r * math.sin(a), ye + r * math.cos(a)) for a in [math.pi / 2 - math.pi * i / n for i in range(1, n)]] if east == 'round' else []
    plan = lambda r: [(-r, b), (r, b), (r, ye)] + ap(r, 0) + [(-r, ye)]; tiers = [(w, ha)] + ([tribune] if tribune else []) + [(k, hc)]; z = -3.0; P = [plan(r) for r, _ in tiers]
    for i, (r, h) in enumerate(tiers):
        walls(m, P[i], z, h, mat, T); z = h
        if i < len(tiers) - 1:
            up = (tiers[i + 1][1] - h) * .28 if not tribune else 2.4
            for j in range(1, len(P[i])): q = (j + 1) % len(P[i]); m.poly([(*P[i][j], h), (*P[i][q], h), (*P[i + 1][q], h + up), (*P[i + 1][j], h + up)], *roof)
        elif m.l < 2: course(m, P[i], h - .8, .8, .6, T, skip=(0,))
    A = outset(P[-1], .5); q = [(*p, hc) for p in A]; ry = ye if east == 'round' else e; R = [(0, b - .2, hr), (0, ry, hr)]; m.poly([q[1], q[2], R[1], R[0]], *roof); m.poly([q[-1], q[0], R[0], R[1]], *roof); [m.poly([q[i], q[i + 1], R[1]], *(roof if east == 'round' else (mat, T))) for i in range(2, len(q) - 1)]
    m.poly([(-k - .5, b, hc), (k + .5, b, hc), (0, b, hr)], mat, dim_(T, .95)); (ay, aw, ax, ah) = arms or (0, 0, 0, 0); B = [b + (ye - b) * i / bays for i in range(bays + 1)]
    if l < 2:
        W = min(4.6, (ye - b) / bays * .62)
        for y0_, y1_ in zip(B, B[1:]):
            y = (y0_ + y1_) / 2
            if arms and abs(y - ay) < aw + .5: continue
            for s in (-1, 1): (m.cell((s * (w + .1), y - s * W / 2, ha * .16), (0, s, 0), (0, 0, 1), W, ha * .72, win[0], T), win[1] and m.cell((s * (k + .1), y - s * W / 2, ha + (hc - ha) * .24 if not tribune else tribune[1] + (hc - tribune[1]) * .18), (0, s, 0), (0, 0, 1), W, (hc - (tribune or (0, ha))[1]) * .68, win[1], T), tribune and m.cell((s * (tribune[0] + .1), y - s * W * .35, ha + 2.6), (0, s, 0), (0, 0, 1), W * .7, (tribune[1] - ha) * .62, win[0], T))
        for y in B:
            if arms and abs(y - ay) < aw + .3: continue
            for s in (-1, 1): m.box(s * (w + .5) - 1.0, y - .55, -3, s * (w + .5) + 1.0, y + .55, ha + (2.5 if fly else -1.0), 'smooth', dim_(T, .97), top='smooth'); fly and (pinnacle(m, s * (w + .4), y, ha + 2.5, ha + 2.5 + pinn, 1.4, .6, T), flyer(m, s * (w - .4), y, ha + 3.6, s * k, hc * .92, tint=T))
        if east == 'round':
            for i in range(n):
                a = math.pi / 2 - math.pi * (i + .5) / n; d, g = (math.cos(a), -math.sin(a)), (math.sin(a), math.cos(a))
                for r, cw, ch, cz, c in ((w, min(4.0, w * 2.0 / n), ha * .70, ha * .18, win[0]), (k, min(2.4, k * 2.1 / n), (hc - ha) * .62, ha + (hc - ha) * .28, 'lancet1')): r = r * math.cos(math.pi / n / 2) + .15; m.cell((g[0] * r + d[0] * cw / 2, ye + g[1] * r + d[1] * cw / 2, cz), (-d[0], -d[1], 0), (0, 0, 1), cw, ch, c, T)
                if fly and i: a = math.pi / 2 - math.pi * i / n; g = (math.sin(a), math.cos(a)); p, r_ = (g[0] * (w + .4), ye + g[1] * (w + .4)), (g[0] * k, ye + g[1] * k); pinnacle(m, *p, -3, ha + 2.5 + pinn, 1.5, .3, T); d = (-g[1] * .45, g[0] * .45); m.poly([(p[0] + d[0], p[1] + d[1], ha + 3.6), (r_[0] + d[0], r_[1] + d[1], hc * .92), (r_[0] - d[0], r_[1] - d[1], hc * .92), (p[0] - d[0], p[1] - d[1], ha + 3.6)], 'smooth', T, n=(0, 0, 1)); m.poly([(p[0], p[1], ha + 1.6), (r_[0], r_[1], hc * .85), (r_[0], r_[1], hc * .92), (p[0], p[1], ha + 3.6)], 'smooth', dim_(T, .9))
        elif win[1]: m.cell((k * .7, e + .1, ha * .5), (-1, 0, 0), (0, 0, 1), k * 1.4, hc * .8 - ha * .4, 'lancet', T)
    elif l == 2: [dark(m, *q_, z0, z1, .45) for r, z0, z1 in ((w, ha * .2, ha * .85), (k, ha + (hc - ha) * .3, hc * .93)) for q_ in (((r, b), (r, ye)), ((-r, ye), (-r, b)))]
    if arms:
        for s in (-1, 1):
            X = s * ax; Q = rect(min(0, X), ay - aw, max(0, X), ay + aw); walls(m, Q, -3, ah, mat, T, skip=(3,) if s > 0 else (1,)); g = [(X, ay - aw, ah), (X, ay + aw, ah), (X, ay, hr)]; m.poly(g if s > 0 else g[::-1], mat, T)
            for t in (-1, 1): q = [(0, ay + t * (aw + .4), ah), (X, ay + t * (aw + .4), ah), (X, ay, hr + .1), (0, ay, hr + .1)]; m.poly(q if t * s < 0 else q[::-1], *roof)
            if l < 2:
                r = min(aw * 1.5, ah * .36); d = (0, s, 0); arm_rose and m.cell((X + s * .12, ay - s * r / 2, ah * .52), d, (0, 0, 1), r, r, 'rose', T) or not arm_rose and m.cell((X + s * .12, ay - s * aw * .6, ah * .35), d, (0, 0, 1), aw * 1.2, ah * .58, 'lancet', T); m.cell((X + s * .16, ay - s * aw * .45, 0), d, (0, 0, 1), aw * .9, min(ah * .36, aw * 1.15), 'portal', T); [pinnacle(m, X, ay + t * (aw - .3), -3, hr * .96, 2.0, .2, T) for t in (-1, 1)]
    if l < 2:
        for x, dw, dh in doors: m.cell((x - dw / 2, f - .15, 0), (1, 0, 0), (0, 0, 1), dw, dh, 'portal', T)
        if rose: m.cell((-rose / 2, f - .12, hc * .52), (1, 0, 0), (0, 0, 1), rose, rose, 'rose', T)
    elif l == 2: [m.poly([(x - dw * .3, f - .06, 0), (x + dw * .3, f - .06, 0), (x + dw * .3, f - .06, dh * .6), (x, f - .06, dh * .8), (x - dw * .3, f - .06, dh * .6)], 'flat', .08) for x, dw, dh in doors]
    return m
def range_(m, P, H, pitch=5.0, storeys=((1.5, 'lancet', 2.6, 6.0), (9.5, 'lancet', 2.8, 7.0)), roof=('slate', 1.0), rise=8.0, tint=1.0, mat='lime', skip=(), pinn=5.0, parapet='tracery', back=None, turrets=None):
    """A wing in the later gothic manner: tall windows between buttresses that end in pinnacles, an open parapet, a steep roof."""
    walls(m, P, -3, H, mat, tint, skip=skip); (x0, y0), (x1, y1) = P[0], P[2]
    for i, (p, q) in edges_(P):
        if i in skip: continue
        L = math.dist(p, q); n = max(1, round(L / pitch)); al, o, _ = side(p, q)
        for z, c, w, h in storeys: openings(m, p, q, z, c, n, w, h, tint=tint); dark(m, p, q, z + .4, z + h * .85, .8 * w / pitch)
        if m.l < 2:
            for j in range(n + 1): u = L * j / n; x, y = p[0] + al[0] * u + o[0] * .3, p[1] + al[1] * u + o[1] * .3; k = 'f' if m.l else 'frl' if i in (0, 2) else 'fbr'; m.box(-.55, -.45, -3, .55, .3, H, 'smooth', tint, top=False, sides='f' if m.l else 'frl', turn=math.atan2(al[1], al[0]), at=(x, y, 0)); pinn and pinnacle(m, x, y, H, H + pinn, 1.0, .7, tint)
            parapet and m.band((*outset(P, .25)[i], H), (*outset(P, .25)[(i + 1) % len(P)], H), 1.5, parapet, tint)
    course(m, P, H - .7, .6, .4, tint, skip=skip); [course(m, P, z - .9, .35, .2, tint, skip=skip) for z, *_ in storeys[1:]]
    if roof: hip(m, x0, y0, x1, y1, H, rise, *roof, over=-.6)
