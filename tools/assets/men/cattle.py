"""Cows of the villages. They stand on the horse's skeleton, drawn smaller (SIZE), with movements of their own: a cow carries its head level with the back.

Red cattle in the south and east of Poland, black and white in the north and west and in Germany's lowlands: general knowledge, not looked up. A cow of 1.30 m at the withers."""
import math
import numpy as np
from kit import Mesh, V, unit, smooth, ring, loft, path, tube, srgb
from paint import C
from skel import rot
import horse as h
from horse import X, Y, Z, BARREL, CHEST, NECK, CREST, HEAD, TAIL, TIP, FRONT, HIND, FORE_J, HIND_J, body_w, leg_w
from moves import S, K

SIZE = {'Cow': 0.87, 'Calf': 0.52}
# x, top, bottom, half the width: a straight back, high hips, a deep belly, thin loins
BODY = np.array([(-0.86, 1.43, 1.16, 0.060), (-0.82, 1.500, 1.02, 0.150), (-0.66, 1.525, 0.90, 0.235), (-0.50, 1.535, 0.83, 0.262), (-0.24, 1.495, 0.735, 0.290), (0.04, 1.490, 0.700, 0.305), (0.28, 1.500, 0.720, 0.270),
                 (0.46, 1.525, 0.745, 0.215), (0.60, 1.480, 0.780, 0.185), (0.71, 1.400, 0.830, 0.140), (0.78, 1.290, 0.960, 0.070)])
NECK_L = [(V(0.36, 0, 1.485), V(0.78, 0, 0.900), 0.150), (V(0.60, 0, 1.640), V(0.885, 0, 1.200), 0.105), (V(0.80, 0, 1.800), V(0.975, 0, 1.480), 0.088), (V(1.02, 0, 1.985), V(1.125, 0, 1.745), 0.090)]
HEAD_AT, HEAD_DIR = V(1.095, 0, 1.950), unit(V(0.60, 0, -0.80))
HEAD_R = [(-0.075, 0.050, 0.075, 0.03), (0.00, 0.100, 0.108, 0.01), (0.10, 0.118, 0.110, -0.010), (0.22, 0.100, 0.088, 0.0), (0.34, 0.078, 0.074, 0.006), (0.44, 0.074, 0.084, 0.004), (0.49, 0.050, 0.070, 0.002)]
LEG_F = [(z, x, a * (1.12 if z > 0.5 else 1.06), b * 1.12) for z, x, a, b in h.LEG_F]
LEG_H = [(z, x, a * (0.94 if z > 0.8 else 1.08), b * 1.10) for z, x, a, b in h.LEG_H]


def blot(p, seed):
    """Where a pied cow is white: above 0."""
    r = np.random.default_rng(seed)
    f, a = r.uniform(2.2, 4.2, (5, 3)), r.uniform(0, 6.28, 5)
    return sum(np.sin(p @ f[i] + a[i]) for i in range(5)) / 5 + 0.32 * smooth(0.95, 0.72, p[:, 2])


def cow(q, body, dark, white=None, seed=1, horns=True, udder=True):
    m = Mesh()
    m.kind = 'horse'
    ch = lambda n: C[n] if q <= 1 else C['plain']
    far = 0.92 if q > 1 else 1.0
    n = (14, 8, 6, 4)[q]
    if q == 0:                                  # finer, for the edges of the patches
        n, x = 16, BODY[:, 0]
        body_rows = np.stack([x] + [np.interp(x, BODY[:, 0], BODY[:, k]) for k in (1, 2, 3)], 1)
    rows = body_rows if q == 0 else BODY[{0: range(11), 1: [0, 1, 3, 5, 7, 9, 10], 2: [1, 3, 6, 9], 3: [1, 9]}[q]]
    loft(m, [ring(V(x, 0, (a + b) / 2), Z, Y, (a - b) / 2 * (1 if q < 3 else 0.92), w, n, power=2.5, start=math.pi if n != 4 else math.pi / 4) for x, a, b, w in rows], ch('coat'), body * far, body_w, (True, q < 3), crease=70)
    n = (10, 6, 4, 3)[q]
    ws = [(CHEST, NECK, 0.65), (NECK, CREST, 0.8), (NECK, CREST, 0.3), (CREST, HEAD, 0.12)]
    def neck(k, n):
        a, b, w = NECK_L[k]
        return ring((a + b) / 2, unit(a - b), Y, np.linalg.norm(a - b) / 2, w, n, power=2.0, start=math.pi)
    if q < 3:
        pick = {0: range(4), 1: [0, 1, 3], 2: [0, 3]}[q]
        loft(m, [neck(k, n) for k in pick], ch('coat').part(0, 1, 0.6, 1) if q <= 1 else ch('coat'), body * far, [ws[k] for k in pick], (False, True))
        hu = V(0.80, 0, 0.60)
        rr = [HEAD_R[k] for k in {0: range(7), 1: [0, 2, 4, 6], 2: [1, 5]}[q]]
        loft(m, [ring(HEAD_AT + HEAD_DIR * x + hu * off, hu, Y, a, b, n, power=2.5, start=math.pi) for x, a, b, off in rr], ch('horsehead'), body * far, (HEAD, HEAD, 1), (True, True), vs=[(x + 0.08) / 0.63 for x, *_ in rr])
        if q <= 1:
            for s in (1, -1):                   # ears to the side, horns forward and up
                e = HEAD_AT + V(-0.045, s * 0.085, 0.010)
                path(m, [e, e + V(-0.02, s * 0.085, 0.0), e + V(-0.03, s * 0.165, -0.025)], [(0.020, 0.012), (0.042, 0.012), (0.010, 0.005)], 4 if q == 0 else 3, C['cloth'], body * 0.85, (HEAD, HEAD, 1), up=X)
                if horns:
                    c = HEAD_AT + V(-0.060, s * 0.070, 0.055)
                    m.kind = 'leather'
                    path(m, [c, c + V(0.01, s * 0.085, 0.045), c + V(0.055, s * 0.120, 0.120), c + V(0.095, s * 0.095, 0.185)], [0.024, 0.021, 0.014, 0.004], 5 if q == 0 else 3, C['plain'], srgb('#a79a80') / 0.8, (HEAD, HEAD, 1))
                    m.kind = 'horse'
    else:
        loft(m, [neck(0, 4)], C['plain'], body * far, (CHEST, NECK, 0.7), (False, True), tips=(None, V(1.12, 0, 1.96)))
        m.b0[-1], m.b1[-1], m.w[-1] = HEAD, HEAD, 1
        loft(m, [ring(V(1.08, 0, 1.90), V(0.7, 0, 0.7), Y, 0.10, 0.09, 3)], C['plain'], body * far, (HEAD, HEAD, 1), (False, True), tips=(None, V(1.42, 0, 1.52)))
    pts = [V(-0.80, 0, 1.485), V(-0.875, 0, 1.40), V(-0.905, 0, 1.05), V(-0.895, 0, 0.74), V(-0.890, 0, 0.55)]
    tw = [(BARREL, TAIL, 0.3), (TAIL, TAIL, 1), (TAIL, TIP, 0.5), (TIP, TIP, 1), (TIP, TIP, 1)]
    pick = {0: range(5), 1: [0, 2, 3, 4], 2: [0, 3], 3: []}[q]
    if len(pick):
        rr = [0.028, 0.022, 0.014, 0.038, 0.012]
        path(m, [pts[k] for k in pick], [rr[k] for k in pick], (6, 4, 3)[q], C['mane'] if q <= 1 else C['plain'], dark * far, [tw[k] for k in pick], (False, True), up=X)
    if udder and q <= 1:
        loft(m, [ring(V(-0.40, 0, z), X, Y, a, b, 8 if q == 0 else 5) for z, a, b in ((0.86, 0.17, 0.13), (0.70, 0.15, 0.12), (0.625, 0.09, 0.08))], C['plain'], srgb('#b08f7e') / 0.85, (BARREL, BARREL, 1), (False, True))
        if q == 0:
            for x in (-0.46, -0.35):
                for s in (1, -1):
                    tube(m, V(x, s * 0.055, 0.66), V(x, s * 0.060, 0.575), 0.013, 0.010, 4, C['plain'], srgb('#a88474') / 0.85, (BARREL, BARREL, 1))
    n = (8, 5, 3, 3)[q]
    for front, rows, y0 in ((True, LEG_F, 0.155), (False, LEG_H, 0.155)):
        for s in (0, 1):
            g = 1 - 2 * s
            use = {0: rows, 1: [rows[k] for k in ((1, 2, 4, 6, 8, 11) if front else (1, 3, 5, 7, 9, 12))], 2: [rows[k] for k in ((1, 4, 11) if front else (1, 5, 12))], 3: [rows[1]]}[q]
            if q == 3:
                b = (FRONT if front else HIND) + 4 * s + 2
                loft(m, [ring(V(use[0][1] + (0.03 if front else -0.02), g * y0, 0.0), X, Y * g, 0.055, 0.05, 3, start=math.pi), ring(V(use[0][1], g * y0, use[0][0]), X, Y * g, use[0][2], use[0][3], 3, start=math.pi)], C['plain'], (body + dark) * 0.42, [(b, b, 1), leg_w(use[0][0], front, s)])
                continue
            y = [float(np.interp(z, [0.5, 0.95], [y0, y0 + (0.030 if front else 0.045)])) for z, *_ in use]
            rg = [ring(V(x, g * yy, z), X, Y * g, a, b, n, start=math.pi) for (z, x, a, b), yy in zip(use, y)]
            loft(m, rg[::-1], ch('leg'), body * far, [leg_w(z, front, s) for z, *_ in use][::-1], (False, False), vs=[z / 1.30 for z, *_ in use][::-1])
    if white is not None:
        patched(m, q, white, seed)
    return m


def patched(m, q, white, seed):
    """White patches with a clear edge: triangles are cut along it, and each piece is of one colour. Normals are smoothed by place, so the hide stays round."""
    a = m.arrays()
    big = np.concatenate([np.full(len(t), len(p) > 12 or q >= 2) for t, p in zip(m.f, m.p)])        # not horns, teats and ears
    v = blot(a['p'], seed)
    keep = ('p', 'uv', 'tint', 'b0', 'b1', 'w')
    out = {k: [] for k in keep}
    group, crease, kinds = [], [], []

    def put(corners, i, pale):
        for c in corners:
            for k in keep:
                out[k].append(white if k == 'tint' and pale else c[k])
        group.append(a['group'][i]), crease.append(a['crease'][i]), kinds.append(m.kinds[i] if len(m.kinds) == len(a['f']) else None)

    def between(x, y):                          # where the edge of a patch crosses this side; it moves with the nearer end
        (cx, vx), (cy, vy) = x, y
        t = vx / (vx - vy)
        near = cx if t < 0.5 else cy
        return {**{k: cx[k] * (1 - t) + cy[k] * t for k in ('p', 'uv', 'tint')}, **{k: near[k] for k in ('b0', 'b1', 'w')}}

    for i, t in enumerate(a['f']):
        c = [({k: a[k][n] for k in keep}, v[n]) for n in t]
        up = [x[1] > 0 for x in c]
        if not big[i] or len(set(up)) == 1 or q >= 2:
            put([x[0] for x in c], i, big[i] and sum(up) >= 2)
            continue
        lone = up.index(True) if sum(up) == 1 else up.index(False)
        x, y, z = c[lone], c[(lone + 1) % 3], c[(lone + 2) % 3]
        xy, xz = between(*((x, y) if t[lone] < t[(lone + 1) % 3] else (y, x))), between(*((x, z) if t[lone] < t[(lone + 2) % 3] else (z, x)))
        put([x[0], xy, xz], i, up[lone])
        put([xy, y[0], z[0]], i, not up[lone]), put([xy, z[0], xz], i, not up[lone])
    n = len(out['p'])
    m.p, m.uv, m.tint = [np.array(out['p'])], [np.array(out['uv'])], [np.array(out['tint'])]
    m.b0, m.b1, m.w = out['b0'], out['b1'], out['w']
    m.f, m.n, m.group, m.crease = [np.arange(n).reshape(-1, 3)], n, group, crease
    if kinds[0] is not None:
        m.kinds = kinds


RED, BLACK, WHITE, DUN = srgb('#5c4030') / 0.8, srgb('#2c2826') / 0.8, srgb('#b5aea0') / 0.8, srgb('#7d684d') / 0.8
LOOKS = {'Cow': [lambda q: cow(q, RED, RED * 0.7), lambda q: cow(q, BLACK, BLACK, WHITE, 3), lambda q: cow(q, RED * 0.8, RED * 0.6), lambda q: cow(q, BLACK, BLACK, WHITE, 8, horns=False), lambda q: cow(q, DUN, RED * 0.6), lambda q: cow(q, RED, RED * 0.6, WHITE, 5)],
         'Calf': [lambda q: cow(q, RED, RED * 0.7, horns=False, udder=False), lambda q: cow(q, BLACK, BLACK, WHITE, 4, horns=False, udder=False)]}


# ---- Movements ----
def level(p, down=0.0, turn=0.0):
    """The head carried level with the back; down: 1 at the grass."""
    p.neck = [V(turn * 0.4, 40 + 26 * down, 0), V(turn * 0.4, 6 + 20 * down, 0), V(turn * 0.3, -14 - 20 * down, 0)]
    return p


def walk(down, seconds, metres):
    a = h.gait(metres, 0.68, 0.42, 0.075, (0.25, 0.75, 0.0, 0.5), lambda t: 0.006 * K(2 * t), sway=0.018, sink=0.04)
    for i, p in enumerate(a):
        t = i / len(a)
        level(p, down)
        p.neck[0] = p.neck[0] + V(2 * S(t), 2.5 * S(2 * t), 0)
        p.tail = [V(6 * S(t), 0, 0), V(12 * S(t - 0.15), 0, 0)]
    h.add('CowWalk', a, seconds, metres)


walk(0.0, 1.55, 1.40)
walk(0.35, 1.70, 1.35)
N = 24


def stand(t, down, turn=0.0, chew=1.0):
    p = level(h.standing(t, 0.0), down, turn)
    p.neck[2] = p.neck[2] + V(0, 1.6 * chew * S(9 * t), 2.0 * chew * S(9 * t + 0.25))     # chews the cud
    w = S(3 * t) ** 3
    p.tail = [V(22 * w, 0, 0), V(34 * S(3 * t - 0.12) ** 3, 0, 0)]
    return p


h.add('CowStand', [stand(i / N, 0.0) for i in range(N)], 9.0)
h.add('CowStand', [stand(i / N, 0.15, 40 * float(smooth(0.2, 0.35, i / N) * smooth(0.85, 0.7, i / N))) for i in range(N)], 10.0)


def graze(t):
    p = h.grazing(t)
    p.neck = [V(9 * S(t), 68, 0), V(5 * S(t), 24, 0), V(4 * S(t), -30 + 7 * S(8 * t), 6 * S(8 * t + 0.2))]
    return p


h.add('CowGraze', [graze(i / N) for i in range(N)], 8.0)


def lie(t):
    """Down on the belly, the forelegs folded under the breast, the hind legs to one side."""
    p = level(h.Pose(), 0.0, 10 * S(t))
    p.back = V(-0.20, 0, 0.60 + 0.004 * S(3 * t))
    p.backr = rot(0, -2, 7)
    p.hoof = [V(0.20, 0.16, 0.02), V(0.22, -0.16, 0.02), V(-0.06, 0.40, 0.03), V(-0.12, -0.10, 0.03)]
    p.pitch, p.swing = [96, 96, -72, -72], [6, 6, 16, 16]
    p.neck[2] = p.neck[2] + V(0, 1.6 * S(9 * t), 2.0 * S(9 * t + 0.25))
    p.tail = [V(30, 20, 0), V(20, 30, 0)]
    return p


h.add('CowLie', [lie(i / N) for i in range(N)], 9.0)
