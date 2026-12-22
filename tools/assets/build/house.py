# Houses, barns and halls from a few numbers, at four levels of detail. The same numbers make all four, so the outline holds.
from kit import *
import random

def dim(t, k): return t * k if isinstance(t, (int, float)) else tuple(x * k for x in t)
SIDES = {'f': ((1, 0, 0), (0, -1, 0)), 'r': ((0, 1, 0), (1, 0, 0)), 'b': ((-1, 0, 0), (0, 1, 0)), 'l': ((0, -1, 0), (-1, 0, 0))}     # the way along each wall seen from outside, and outwards

# Straw and shingles by their years: fresh, some summers old, weathered, silver grey, mossy, nearly black. Which one a roof has follows from its measures, so that the houses of a village differ.
AGES = dict(thatch=((1.10, .97, .68), (.90, .81, .61), (.73, .70, .64), (.76, .79, .80), (.60, .67, .46), (.52, .52, .52)), shingle=((1.10, 1.0, .84), (1.02, .98, .92), (1.0, 1.03, 1.06), (.86, .88, .89), (.80, .87, .68), (.68, .68, .68)))
class Roof:
    """A roof over a rectangle: every slope is a plane, the roof is the lowest of them. `pitch` in degrees. ends: for each of left and right
    'gable', ('hip', degrees) or ('half', how far up the gable goes 0..1, degrees)."""
    def __init__(s, L, D, plate, pitch, ends=('gable', 'gable'), over=.5, overg=.4, thick=.12, cx=0.0, cy=0.0, front=None, mansard=None):
        s.L, s.D, s.plate, s.over, s.thick, s.cx, s.cy = L, D, plate, over, thick, cx, cy
        t = math.tan(math.radians(pitch)); tf = math.tan(math.radians(front)) if front else t
        yr = (t * D / 2 - tf * D / 2) / (tf + t); s.ridge = plate + tf * (yr + D / 2); s.yr = cy + yr           # an unequal front slope moves the ridge
        s.planes = [('f', 0.0, tf, plate + tf * (D / 2 - cy)), ('b', 0.0, -t, plate + t * (D / 2 + cy))]
        if mansard:                                                     # (how high the steep part goes, pitch of the flat part above it)
            hb, p2 = mansard; t2 = math.tan(math.radians(p2)); yb = D / 2 - hb / t; s.planes += [('f', 0.0, t2, plate + hb + t2 * (yb - cy)), ('b', 0.0, -t2, plate + hb + t2 * (yb + cy))]; s.ridge = plate + hb + t2 * yb
        s.x0, s.x1 = cx - L / 2 - overg, cx + L / 2 + overg; s.y0, s.y1 = cy - D / 2 - over, cy + D / 2 + over
        for side, e, m in (('l', ends[0], 1), ('r', ends[1], -1)):
            if e == 'gable': continue
            k = math.tan(math.radians(e[-1])); wall = cx - m * L / 2
            if e[0] == 'hip': z, x = plate, wall; edge = wall - m * over
            else: z, x = plate + e[1] * (s.ridge - plate), wall; edge = wall - m * overg
            if m > 0: s.x0 = edge
            else: s.x1 = edge
            s.planes.append((side, m * k, 0.0, z - m * k * x))
        s.ends = ends; s.age = int(round(L * 373 + D * 917 + plate * 531 + pitch * 7)) % 6
    def under(s, x, y): return min(a * x + b * y + c for _, a, b, c in s.planes)
    def faces(s):
        out = []
        for i, (k, a, b, c) in enumerate(s.planes):
            p = [(s.x0, s.y0), (s.x1, s.y0), (s.x1, s.y1), (s.x0, s.y1)]
            for j, (_, a2, b2, c2) in enumerate(s.planes):
                if i != j and p: p = clip(p, lambda q: (a2 - a) * q[0] + (b2 - b) * q[1] + (c2 - c), 0)
            if len(p) > 2: out.append((k, [(x, y, a * x + b * y + c) for x, y in p]))
        return out
    def rim(s, n=0):
        """Points round the edge, with every corner of it; n: at most this far apart."""
        P = [(s.x0, s.y0), (s.x1, s.y0), (s.x1, s.y1), (s.x0, s.y1)]; out = []
        for i in range(4):
            a, b = P[i], P[(i + 1) % 4]; T = {0.0}
            for _, f in s.faces():
                for x, y, _ in f:
                    t = ((x - a[0]) * (b[0] - a[0]) + (y - a[1]) * (b[1] - a[1])) / ((b[0] - a[0]) ** 2 + (b[1] - a[1]) ** 2)
                    if abs((a[0] + (b[0] - a[0]) * t) - x) + abs((a[1] + (b[1] - a[1]) * t) - y) < 1e-4 and 1e-4 < t < 1 - 1e-4: T.add(round(t, 5))
            if n: k = max(1, round(math.hypot(b[0] - a[0], b[1] - a[1]) / n)); T |= {round(j / k, 5) for j in range(k)}
            out += [(a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t) for t in sorted(T)]
        return out
    # ---- drawing
    def crisp(s, m, mat, tint=1.0, l=0, a=.5, edge='boards', etint=.8, soffit=True):
        """Tiles, slates, shingles, sheet: flat slopes with a thin edge."""
        m.coarse = l > 1; tint = dim(AGES[mat][s.age], tint) if mat == 'shingle' and isinstance(tint, float) else tint
        plain = l > 2; T = s.thick
        for k, f in s.faces():
            up = [(x, y, z + T) for x, y, z in f]; al = SIDES[k][0]
            m.poly(up, mat, tint, a, al, (up[0][0], up[0][1], min(p[2] for p in up)), plain=plain)
            if soffit and l < 2: m.poly([(x, y, z) for x, y, z in f][::-1], edge, .6, 0, al)
        R = s.rim()
        if l < 3:
            for i in range(len(R)):
                (x, y), (u, v) = R[i], R[(i + 1) % len(R)]; p, q = s.under(x, y), s.under(u, v); m.poly([(x, y, p), (u, v, q), (u, v, q + T), (x, y, p + T)], edge, etint, 0, unit((u - x, v - y, q - p)), (x, y, p))
        if l < 2: s.cap(m, mat, tint, l)
    def ridgeline(s):
        X = [p[0] for k, f in s.faces() if k in 'fb' for p in f if abs(p[2] - s.ridge) < 1e-3]
        return (min(X), max(X)) if X else (s.cx, s.cx)
    def cap(s, m, mat, tint, l):                                        # ridge tiles
        x0, x1 = s.ridgeline(); z = s.ridge + s.thick; w = .16
        if x1 - x0 < .5: return
        for y, sg in ((-w, 1), (w, -1)):
            p = [(x0, s.yr + y, z - .10), (x1, s.yr + y, z - .10), (x1, s.yr, z + .05), (x0, s.yr, z + .05)]; m.poly(p if sg > 0 else p[::-1], mat, .82 if isinstance(tint, float) else tint, .5)
    def soft(s, m, tint=1.0, l=0, rng=None, sag=.07, riders=True, mat='thatch'):
        """Straw or reed: thick, rounded at hips and ridge, a little uneven, its edge cut square."""
        rng = rng or random.Random(1); T = s.thick; tint = dim(AGES['thatch'][s.age], tint) if isinstance(tint, float) else tint
        if l >= 1:
            for k, f in s.faces():
                m.poly([(x, y, z + T) for x, y, z in f], mat, tint, .5, SIDES[k][0], (0, 0, s.plate - 1), plain=l > 2)
                if l == 1: m.poly([(x, y, z) for x, y, z in f][::-1], 'boards', .4, 0, SIDES[k][0])
            if l == 1:
                x0, x1 = s.ridgeline(); z = s.ridge + T
                if x1 - x0 > .6:
                    for sg in (-1, 1): e = s.under(s.cx, s.yr + sg * .45) + T + .05; q = [(x0, s.yr + sg * .45, e), (x1, s.yr + sg * .45, e), (x1, s.yr, z + .12), (x0, s.yr, z + .12)]; m.poly(q if sg < 0 else q[::-1], 'ridge', tint, .5, (1, 0, 0))
            if l < 3:
                R = s.rim()
                for i in range(len(R)): (x, y), (u, v) = R[i], R[(i + 1) % len(R)]; p, q = s.under(x, y), s.under(u, v); m.poly([(x, y, p), (u, v, q), (u, v, q + T), (x, y, p + T)], mat, .62, 0, unit((u - x, v - y, q - p)))
            return
        step = (.62, .60) if s.x1 - s.x0 < 15.5 else (.72, .70); nx = max(4, round((s.x1 - s.x0) / step[0])); ny = max(2, round((s.y1 - s.y0) / 2 / step[1]))
        ph = [rng.random() * 6.283 for _ in range(8)]
        def lump(x, y): return .035 * (math.sin(x * 1.3 + ph[0]) + math.sin(x * 2.9 + y * 1.1 + ph[1]) * .6 + math.sin(y * 2.3 - x * .7 + ph[2]) * .7)
        def top(x, y):                                                  # the lowest slope, with soft corners, sagging a little between the ends
            z = [a * x + b * y + c for _, a, b, c in s.planes]; k = .14 if l == 0 else .10; lo = min(z); r = lo - k * math.log(sum(math.exp(-(q - lo) / k) for q in z))
            u = (x - s.x0) / (s.x1 - s.x0); w = max(0, min(1, (r - s.plate) / (s.ridge - s.plate)))
            return max(r, s.plate - 9) + T + k * .45 * w - sag * math.sin(math.pi * u) * w * 1.4 + (lump(x, y) if l == 0 else 0)
        X = [s.x0 + (s.x1 - s.x0) * i / nx for i in range(nx + 1)]; Y = [s.y0 + (s.yr - s.y0) * j / ny for j in range(ny + 1)] + [s.y1 + (s.yr - s.y1) * j / ny for j in range(ny - 1, -1, -1)]
        jag = {}
        def pt(i, j):
            x, y = X[i], Y[j]; e = i in (0, nx) or j in (0, 2 * ny)
            if l == 0 and not e: x += .10 * math.sin(i * 7.1 + j * 3.3 + ph[3]); y += .06 * math.sin(i * 3.7 + j * 9.2 + ph[4]) if j != ny else 0
            return (x, y, top(x, y))
        def nm(p):
            d = .18; x, y = p[0], p[1]; return unit((-(top(x + d, y) - top(x - d, y)) / (2 * d), -(top(x, y + d) - top(x, y - d)) / (2 * d), 1.0))
        P = [[pt(i, j) for j in range(2 * ny + 1)] for i in range(nx + 1)]
        for i in range(nx):
            for j in range(2 * ny):
                q = [P[i][j], P[i + 1][j], P[i + 1][j + 1], P[i][j + 1]]; c = ((q[0][0] + q[2][0]) / 2, (q[0][1] + q[2][1]) / 2)
                k = min(s.planes, key=lambda w: w[1] * c[0] + w[2] * c[1] + w[3])[0]; al = SIDES[k][0]; n = nm((*c, 0)); al = unit(sub(al, tuple(x * dot(al, n) for x in n)))
                t = dim(tint, 1 + .07 * math.sin(i * 1.9 + j * 2.7 + ph[5]))
                for tri in ((q[0], q[1], q[2]), (q[0], q[2], q[3])) if (i + j) & 1 else ((q[0], q[1], q[3]), (q[1], q[2], q[3])):
                    m.poly(list(tri), mat, t, .5, al, (0, 0, s.plate - 1), n=n, smooth=nm)
        E = [P[i][0] for i in range(nx)] + [P[nx][j] for j in range(2 * ny)] + [P[i][2 * ny] for i in range(nx, 0, -1)] + [P[0][j] for j in range(2 * ny, 0, -1)]
        N = len(E); low = []
        for i, p in enumerate(E): dx, dy = p[0] - s.cx, p[1] - s.cy; low.append((p[0] - .10 * (1 if dx > 0 else -1) * (abs(p[0] - s.x0) < .01 or abs(p[0] - s.x1) < .01), p[1] - .10 * (1 if dy > 0 else -1) * (abs(p[1] - s.y0) < .01 or abs(p[1] - s.y1) < .01), p[2] - T * 1.05 - (rng.random() * .07 if l == 0 else 0)))
        for i in range(N): j = (i + 1) % N; m.poly([low[i], low[j], E[j], E[i]], mat, dim(tint, .70), .3, unit(sub(low[j], low[i])), low[i]) if l == 1 else [m.poly(t, mat, dim(tint, .70), .3, unit(sub(low[j], low[i])), low[i]) for t in ([low[i], low[j], E[j]], [low[i], E[j], E[i]])]
        for k, f in s.faces():                                          # the dark underside
            q = [(min(max(x, s.x0 + .12), s.x1 - .12), min(max(y, s.y0 + .12), s.y1 - .12)) for x, y, _ in f]; m.poly([(x, y, s.under(x, y) - .05) for x, y in q][::-1], 'boards', .4, 0, SIDES[k][0])
        x0, x1 = s.ridgeline()
        if x1 - x0 > .6:                                                # a last layer of straw bent over the ridge, held down by crossed sticks
            n = nx if l == 0 else 4; w = .42; hz = lambda x: top(x, s.yr) + .07; rows = [(x0 - .15 + (x1 - x0 + .3) * i / n) for i in range(n + 1)]
            for i in range(n):
                a, b = rows[i], rows[i + 1]
                for sg in (-1, 1):
                    f = lambda x: (x, s.yr + sg * (w + (.05 * math.sin(x * 9 + sg) if l == 0 else 0)), top(x, s.yr + sg * w) + .05)
                    q = [f(a), f(b), (b, s.yr, hz(b)), (a, s.yr, hz(a))]; m.poly((q if sg < 0 else q[::-1])[:3], 'ridge', tint, .5, (1, 0, 0)); q2 = q if sg < 0 else q[::-1]; m.poly([q2[0], q2[2], q2[3]], 'ridge', tint, .5, (1, 0, 0))
            if riders and l == 0:
                k = max(2, round((x1 - x0) / .95))
                for i in range(k):
                    x = x0 + (x1 - x0) * (i + .5) / k + rng.uniform(-.08, .08); z = hz(x)
                    for sg in (-1, 1): m.beam((x + .05 * sg, s.yr - sg * .16, z + .20), (x + .05 * sg, s.yr + sg * .62, z - .56 + .06), .055, .055, 'boards', .75, ends=False)

class House:
    """Walls under a Roof, with openings. Everything takes the level of detail l: 0 near .. 3 far."""
    def __init__(s, m, l, L, D, plate, wall, tint=1.0, a=1.0, cx=0.0, cy=0.0, base=-1.5):
        m.coarse = l > 1; s.m, s.l, s.L, s.D, s.plate, s.wall, s.tint, s.a, s.cx, s.cy, s.base = m, l, L, D, plate, wall, tint, a, cx, cy, base
    def at(s, side, u, z, out=0.0):                                     # a point on a wall: u metres from its middle, seen from outside
        al, o = SIDES[side]; h = (s.D if side in 'fb' else s.L) / 2 + out; return (s.cx + al[0] * u + o[0] * h, s.cy + al[1] * u + o[1] * h, z)
    def span(s, side): return s.L if side in 'fb' else s.D
    def walls(s, sides='fbrl', roof=None, gable=None, gtint=None, z0=None):
        """The four walls up to the plate, and above it the gables of `roof` in material `gable`."""
        Z = [s.base if z0 is None else z0, s.plate]
        if s.l == 0 and s.plate - Z[0] > 1.3: Z = [Z[0], *(v for v in (.02, .5) if Z[0] < v - .3 or v == .5 and Z[0] < .1), s.plate - .55, s.plate]
        for k in sides:
            h = s.span(k) / 2
            U = [-h, -h + .8, h - .8, h] if s.l == 0 else [-h, h]       # corners are darker than the middle of a wall
            for i, j in ((i, j) for i in range(len(Z) - 1) for j in range(len(U) - 1)): m = [s.at(k, U[j], Z[i]), s.at(k, U[j + 1], Z[i]), s.at(k, U[j + 1], Z[i + 1]), s.at(k, U[j], Z[i + 1])]; s.m.poly(m, s.wall, s.tint, s.a, SIDES[k][0], (0, 0, 0), plain=s.l > 2)
            if roof and k in 'rl':
                x = s.at(k, 0, 0)[0]; Y = {s.cy - h, s.cy + h, roof.yr}
                P = [(k_, a * x + c, b) for k_, a, b, c in roof.planes]
                for i in range(len(P)):
                    for j in range(i):
                        if abs(P[i][2] - P[j][2]) > 1e-6: y = (P[j][1] - P[i][1]) / (P[i][2] - P[j][2]); Y |= {y} if abs(y - s.cy) < h and abs(P[i][1] + P[i][2] * y - roof.under(x, y)) < 1e-4 else set()
                Q = [(x, y, roof.under(x, y)) for y in sorted(Y)]; Q = Q if k == 'l' else Q[::-1]                  # from the right end seen from outside back to the left
                g = [q for q in Q if q[2] > s.plate + .02]
                if g:
                    q = [s.at(k, -h, s.plate), s.at(k, h, s.plate)] + g; mid = tuple(sum(p[i] for p in q) / len(q) for i in range(3))
                    for t in ([q] if s.l > 1 else [[mid, q[i], q[(i + 1) % len(q)]] for i in range(len(q))]): s.m.poly(t, gable or s.wall, gtint or s.tint, 0 if gable else s.a, SIDES[k][0], (0, 0, s.plate if gable else 0), n=SIDES[k][1], plain=s.l > 2)
    def plinth(s, h=.28, out=.06, mat='fieldstone', tint=.95):
        if s.l < 2: s.m.box(s.cx - s.L / 2 - out, s.cy - s.D / 2 - out, s.base, s.cx + s.L / 2 + out, s.cy + s.D / 2 + out, h, mat, tint)
    def cell(s, side, u, z, w, h, name, far=1, proud=.05, tint=1.0, flip=False):
        """A window or door, its middle at u and foot at z; drawn up to level `far`."""
        if s.l > far: return
        al = SIDES[side][0]; o = proud if s.l == 0 else .03 if s.l == 1 else .06
        s.m.cell(s.at(side, u - w / 2, z, o), al, (0, 0, 1), w, h, name, tint, flip=flip)
        if s.l == 0:                                                    # its frame stands out from the wall
            A, B, C, D_ = [(u - w / 2, z), (u + w / 2, z), (u + w / 2, z + h), (u - w / 2, z + h)]
            for p, q in ((B, A), (C, B), (D_, C), (A, D_)): s.m.poly([s.at(side, *p, 0), s.at(side, *q, 0), s.at(side, *q, o), s.at(side, *p, o)][::-1], 'boards', .8)
    def shutters(s, side, u, z, w, h, name='shutter', sw=.46, far=1):
        for d in (-1, 1): s.cell(side, u + d * (w / 2 + sw / 2 + .02), z, sw, h, name, far, .04)
    def corners(s, size=.17, out=.20, h=None, logs=True):
        """The ends of the logs where two walls cross."""
        if s.l: return
        h = h or s.plate
        for k in 'fbrl':
            for d in (-1, 1):
                H = s.span(k) / 2; u = d * H; a = s.at(k, u - size / 2 * d - size / 2, 0, out); b = s.at(k, u - size / 2 * d + size / 2, 0, out); a0, b0 = s.at(k, u - size / 2 * d - size / 2, 0), s.at(k, u - size / 2 * d + size / 2, 0)
                s.m.cell((a[0], a[1], .05), SIDES[k][0], (0, 0, 1), size, h - .05, 'logend')
                for p, q in ((b, b0), (a0, a)): s.m.poly([(*p[:2], .05), (*q[:2], .05), (*q[:2], h), (*p[:2], h)], s.wall, dim(s.tint, .9), s.a)
    def joists(s, roof, step=1.1, out=.45, size=.17, sides='fb'):
        if s.l: return
        for k in sides:
            n = max(2, round(s.span(k) / step)); e = s.at(k, 0, 0, out); z = roof.under(e[0], e[1]) - size - .02
            for i in range(n + 1):
                u = -s.span(k) / 2 + .12 + (s.span(k) - .24) * i / n; a, b = u - size / 2, u + size / 2; q = lambda u, z, o: s.at(k, u, z, o)
                s.m.poly([q(a, z, out), q(b, z, out), q(b, z + size, out), q(a, z + size, out)], 'boards', .9)
                s.m.poly([q(b, z, out), q(b, z, 0), q(b, z + size, 0), q(b, z + size, out)], 'boards', .8); s.m.poly([q(a, z, 0), q(a, z, out), q(a, z + size, out), q(a, z + size, 0)], 'boards', .8)
                s.m.poly([q(a, z, 0), q(b, z, 0), q(b, z, out), q(a, z, out)], 'boards', .7)
def chimney(m, l, x, y, z0, z1, w=.55, d=.55, mat='brick', tint=1.0, cap=True):
    if l > 2: return                                                    # less than a pixel wide by then
    m.box(x - w / 2, y - d / 2, z0, x + w / 2, y + d / 2, z1, mat, tint, top='felt')
    if cap and l == 0:
        e = .06; m.box(x - w / 2 - e, y - d / 2 - e, z1 - .22, x + w / 2 + e, y + d / 2 + e, z1 - .08, mat, tint, bottom=True)
        m.poly([(x - w / 4, y - d / 4, z1 + .01), (x + w / 4, y - d / 4, z1 + .01), (x + w / 4, y + d / 4, z1 + .01), (x - w / 4, y + d / 4, z1 + .01)], 'flat', .01)
