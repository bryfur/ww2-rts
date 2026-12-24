"""The body and its clothes, as far as all armies share them: head, hands, jackets, coats, trousers, boots.

q is the level: 0 within 150 m, 1 to 500 m, 2 to 2 km, 3 beyond. Each level is built from the same measures with fewer points, so that the
outline stays. Measures of the body: a man of 1.75 m; the girth of clothes is judged by eye from photographs (a guess)."""
import math
import numpy as np
from kit import V, unit, smooth, ring, loft, path, tube, box, ribbon, across, TAU
from paint import C, HEAD_Z, UPPER_Z, SKIRT_Z
from skel import *

X, Y, Z = V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)

# height: front, back, half the width of a belted jacket
TORSO = np.array([
    (0.735, 0.150, 0.162, 0.212), (0.80, 0.148, 0.160, 0.207), (0.90, 0.142, 0.155, 0.200), (0.99, 0.128, 0.134, 0.178), (1.045, 0.118, 0.117, 0.160),
    (1.10, 0.128, 0.123, 0.170), (1.18, 0.137, 0.131, 0.181), (1.28, 0.142, 0.139, 0.188), (1.35, 0.136, 0.139, 0.188), (1.40, 0.122, 0.131, 0.184),
    (1.435, 0.103, 0.118, 0.168), (1.460, 0.085, 0.102, 0.136), (1.480, 0.072, 0.086, 0.098), (1.497, 0.062, 0.073, 0.068)])
POWER = 2.35


SHAPE = None                                    # another trunk than the usual one: (height, factor of front, back and width); a woman's, a stooped man's


def girth(z, grow=0.0):
    f = (1, 1, 1) if SHAPE is None else [np.interp(z, SHAPE[:, 0], SHAPE[:, k]) for k in (1, 2, 3)]
    return [np.interp(z, TORSO[:, 0], TORSO[:, k]) * f[k - 1] + grow for k in (1, 2, 3)]


WORN = None                                     # what the men of near.py wear: how far from the upright through the hips it stands at an angle and a height


def torso_ring(z, phis, grow=0.0, table=None, tilt=0.0):
    if WORN is not None and table is None:
        phis = np.asarray(phis, float)
        r = WORN(phis, z) + grow
        return np.stack([np.cos(phis) * r, np.sin(phis) * r, np.full(len(phis), float(z)) + tilt * np.cos(phis) * r], 1)
    f, b, w = girth(z, grow) if table is None else table
    r = ring(V(0, 0, z), X, Y, f, w, back=b, power=POWER, phis=phis)
    r[:, 2] += tilt * r[:, 0]
    return r


def surf(angle, z, off=0.0):
    """The place on the jacket that far round (degrees, 0 in front, left positive) and up, and the way it faces."""
    a = math.radians(angle)
    if WORN is not None:
        q = [V(math.cos(k), math.sin(k), 0) * WORN(np.array([k]), h)[0] + V(0, 0, h) for k, h in ((a, z), (a - 0.12, z), (a + 0.12, z), (a, z - 0.02), (a, z + 0.02))]
        n = unit(np.cross(q[2] - q[1], q[4] - q[3]))
        return q[0] + n * (off + THICK), n
    f, b, w = girth(z)
    p = ring(V(0, 0, z), X, Y, f, w, back=b, power=POWER, phis=[a - 0.01, a, a + 0.01])
    n = unit(np.cross(p[2] - p[0], Z))
    return p[1] + n * (off + THICK), n


def torso_w(p):
    x, y, z = p
    s = 0 if y >= 0 else 1
    if z >= 1.30:
        k = float(smooth(0.09, 0.17, abs(y)) * smooth(1.33, 1.42, z)) * 0.7
        return (CHEST, CLAV + ARM[s], 1 - k)
    if z >= 1.10:
        return (CHEST, SPINE, float(smooth(1.10, 1.30, z)))
    if z >= 0.97:
        return (SPINE, HIPS, float(smooth(0.97, 1.10, z)))
    k = float(smooth(0.96, 0.72, z)) * 0.85 * float(np.clip((abs(y) - 0.012) / 0.07, 0, 1))
    return (HIPS, THIGH + LEG[s], 1 - k)


def around(n):
    return math.pi + np.arange(n) * TAU / n


def turned_back(m, q, coat, chart, zs, ring_at, z0):
    """The skirts of a greatcoat with their front corners buttoned back to the hips, as the French marched: open in front in a wedge, the lining showing."""
    gap = lambda z: 2 + 58 * float(smooth(0.96, zs[0], z))
    n = 7 if q == 0 else 4
    for s in (1, -1):
        P, U = [], []
        for z in zs:
            a = np.linspace(gap(z), 180, n)
            P += list(ring_at(z, np.radians(a * s)))
            U += list(C[chart].at(0.5 + s * a / 360, np.full(n, (z - z0) / (SKIRT_Z[1] - z0))))
        F = [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(len(zs) - 1) for j in range(n - 1)]
        p, t = np.array(P), F[n // 2]
        if np.cross(p[t[1]] - p[t[0]], p[t[2]] - p[t[0]]) @ (p[t[0]] * V(1, 1, 0)) < 0:
            F = [f[::-1] for f in F]
        m.add(P, U, F, coat, torso_w, 60, close=False)
        one = lambda z, a, off: ring_at(z, np.radians([a * s]))[0] * V(1 + off, 1 + off, 1)
        flap = [one(0.90, gap(0.90), 0.03), one(zs[0], gap(zs[0]), 0.03), one(0.70, 112, 0.05)]
        f = [(0, 1, 2)] if np.cross(flap[1] - flap[0], flap[2] - flap[0]) @ (flap[0] * V(1, 1, 0)) > 0 else [(2, 1, 0)]
        m.add(flap, C['cloth'].at([0, 1, 0.5], [0, 0, 1]), f, coat * 1.06, torso_w, 60, close=False)


def jacket(m, q, coat, upper, skirt, hem=0.735, z0=None, flare=0.0, thick=0.0, turned=False):
    """A belted jacket: upper part and skirt. skirt None: it ends at the waist. z0: the lower edge of the skirt's chart; flare: how much wider the hem is."""
    m.kind = 'cloth'
    z0 = SKIRT_Z[0] if z0 is None else z0
    top = [1.02, 1.05, 1.12, 1.23, 1.34, 1.405, 1.445, 1.472, 1.497] if q == 0 else [1.03, 1.14, 1.30, 1.42, 1.495]
    if hem < 0.6:
        low = [hem, (hem + 0.80) / 2, 0.80, 0.92, 1.04] if q == 0 else [hem, 0.80, 1.04]
    else:
        low = [hem, hem + 0.075, 0.92, 1.04] if q == 0 else [hem, 0.88, 1.04]
    def rg(z, ph, grow=0.0):
        r = torso_ring(max(z, 0.735), ph, grow + thick + (flare * float(smooth(1.0, hem, z)) if hem < 0.99 else 0.0))
        r[:, 2] = z
        return r
    if q <= 1:
        ph = around(14 if q == 0 else 8)
        loft(m, [rg(z, ph) for z in top], C[upper], coat, torso_w, vs=[(z - UPPER_Z[0]) / (UPPER_Z[1] - UPPER_Z[0]) for z in top])
        if skirt is None:
            return
        if turned:
            return turned_back(m, q, coat, skirt, low, rg, z0)
        r = [rg(z, ph) for z in low]
        if q == 0:                              # the hem is not a circle: folds
            k = np.sin(np.arange(len(ph)) * 2.6 + 0.7) * np.abs(np.sin(np.arange(len(ph)) * 1.1))
            for i, amp in ((0, 0.056), (1, 0.040), (2, 0.016)):
                r[i][:, :2] *= (1 + amp * k)[:, None]
        loft(m, r, C[skirt], coat, torso_w, vs=[(z - z0) / (SKIRT_Z[1] - z0) for z in low])
    else:
        ph = around(6 if q == 2 else 4)
        hem = (1.0 if q == 2 else 0.80) if skirt is None else hem
        zs = [hem] + ([1.04] if hem < 0.95 else []) + [1.40] if q == 2 else [hem + 0.03, 1.42]
        r = [rg(z, ph, 0.020 if q == 2 else 0.026) for z in zs]
        if q == 3:
            r[-1][:, 1] *= 1.35
        loft(m, r, C['plain'], coat * 0.92, torso_w, (False, True), tips=(None, V(0, 0, 1.47 if q == 2 else 1.60)))


def pelvis(m, q, cloth, full=False):
    """The seat of the trousers, seen when he sits or kneels; full: under a jacket that ends at the waist."""
    m.kind = 'cloth'
    if full and q < 3:
        rows = [(0.78, 0.03, 0.03, 0.05), (0.83, 0.088, 0.118, 0.150), (0.92, 0.112, 0.143, 0.180), (1.03, 0.120, 0.124, 0.170)] if q <= 1 else [(0.82, 0.12, 0.13, 0.17), (1.04, 0.13, 0.13, 0.17)]
        n = (10, 7, 5, 4)[q]
        r = [ring(V(0, 0, z), X, Y, f, w, back=b, phis=around(n)) for z, f, b, w in (rows if q != 1 else rows[1:])]
        return loft(m, r, C['cloth'] if q <= 1 else C['plain'], cloth * (1 if q <= 1 else 0.88), (HIPS, HIPS, 1), (q == 0, q == 3))
    if q > 1:
        return
    ph = around(8 if q == 0 else 6)
    r = [ring(V(-0.008, 0, 0.855), X, Y, 0.105, 0.145, back=0.115, phis=ph), ring(V(0, 0, 0.95), X, Y, 0.120, 0.170, back=0.135, phis=ph), ring(V(0, 0, 1.03), X, Y, 0.105, 0.140, back=0.105, phis=ph)]
    r = r if q == 0 else r[:2]
    loft(m, r, C['cloth'], cloth, (HIPS, HIPS, 1), (True, False))


def collar(m, q, tint, chart='collar', high=0.052, wide=1.0):
    if q > 1:
        return
    m.kind = 'cloth'
    ph = around(12 if q == 0 else 8)
    lo, hi = 1.474, 1.474 + high
    a = [ring(V(-0.004, 0, lo), X, Y, 0.082 * wide, 0.090 * wide, back=0.090, phis=ph), ring(V(-0.004, 0, hi), X, Y, 0.066 * wide, 0.069 * wide, back=0.073, phis=ph), ring(V(-0.004, 0, hi - 0.012), X, Y, 0.054, 0.056, back=0.060, phis=ph)]
    for r, k in zip(a, (0.10, 0.16, 0.16)):     # lower in front
        r[:, 2] -= k * (r[:, 0] + 0.02)
    a = a if q == 0 else a[:2]
    loft(m, a, C[chart], tint, (CHEST, HEAD, 0.85), vs=[0, 0.9, 1][:len(a)])


def shoulder_straps(m, q, tint, chart='straps'):
    if q > 0:
        return
    m.kind = 'cloth'
    for s in (1, -1):
        pts = [V(-0.006, s * 0.086, 1.490), V(-0.010, s * 0.130, 1.471), V(-0.012, s * 0.168, 1.4585), V(-0.012, s * 0.200, 1.4445)]
        pts = [p + V(0, 0, max(0.0, THICK)) for p in pts]
        ribbon(m, pts, [V(0, s * 0.45, 1), V(0, s * 0.4, 1), V(0, s * 0.35, 1), V(0, s * 0.5, 1)], 0.044, C[chart], tint, (CLAV + ARM[s < 0], CHEST, 0.7), 0.005, sides=False)


SLEEVE = np.array([(-0.062, 0.018, 0.016), (-0.050, 0.034, 0.030), (-0.026, 0.055, 0.047), (0.012, 0.070, 0.060), (0.07, 0.072, 0.062), (0.14, 0.068, 0.060), (0.215, 0.061, 0.055), (0.262, 0.060, 0.053),
                   (0.290, 0.060, 0.053), (0.320, 0.057, 0.051), (0.40, 0.053, 0.048), (0.485, 0.047, 0.043), (0.528, 0.045, 0.041), (0.522, 0.032, 0.030)])


def arm_w(t, s):
    u, f = UPPER + ARM[s], FORE + ARM[s]
    if t < 0:
        return (u, CLAV + ARM[s], 0.75)
    return (u, f, float(1 - smooth(UPPER_L - 0.055, UPPER_L + 0.055, t)))


def sleeves(m, q, coat, chart='sleeve', grow=1.0, end=None):
    m.kind = 'cloth'
    for s in (0, 1):
        mir, sign = V(1, 1 - 2 * s, 1), 1 - 2 * s
        d, o = ARM_DIR * mir, SHOULDER * mir
        out = np.cross(d, X) * sign             # away from the body
        def rg(t, n, turn=0.0):
            a, b = (np.interp(t, SLEEVE[:-1, 0], SLEEVE[:-1, k]) * grow for k in (1, 2))
            return ring(o + d * t, -X, out * sign, a, b, n, start=turn)
        if q <= 1:
            ts = np.array([-0.055, -0.026, 0.015, 0.09, 0.20, 0.262, 0.318, 0.42, 0.528, 0.522]) if q == 0 else [-0.045, 0.015, 0.23, 0.31, 0.525]
            n = 8 if q == 0 else 5
            rings = [rg(t, n) for t in ts]
            if q == 0:
                a = SLEEVE[-1]
                rings[-1] = ring(o + d * a[0], -X, out * sign, a[1] * grow, a[2] * grow, n)
                k = np.random.default_rng(5 + s)
                for i in range(4, len(rings) - 3):              # wrinkles in the outline
                    c = rings[i].mean(0)
                    rings[i] = c + (rings[i] - c) * (1 + 0.045 * (-1) ** i + k.uniform(-0.04, 0.04, (n, 1)))
            loft(m, rings[::-1], C[chart], coat, [arm_w(t, s) for t in ts][::-1], (False, True), vs=[1 - (t + 0.062) / 0.60 for t in ts][::-1])
        elif q == 2:
            ts = [-0.03, 0.29, 0.52]
            loft(m, [o + d * t + (rg(t, 3, 0.5) - o - d * t) * 1.2 for t in ts], C['plain'], coat * 0.92, [arm_w(t, s) for t in (0, 0.29, 0.52)])
        else:
            loft(m, [rg(0.0, 3, 0.5) * 1.15 - (o) * 0.15], C['plain'], coat * 0.92, lambda p: (UPPER + ARM[s], UPPER + ARM[s], 1) if p[2] > 1.2 else (HAND + ARM[s], HAND + ARM[s], 1), (False, True), tips=(None, WRIST * mir + d * 0.10))


def hands(m, q, tint, kind='skin'):
    """Half closed, so that they serve for everything a man holds."""
    m.kind = kind
    if q == 3:
        return
    for s in (0, 1):
        mir = V(1, 1 - 2 * s, 1)
        d, th, o, h = ARM_DIR * mir, X, WRIST * mir, HAND + ARM[s]
        pm = np.cross(d, th) * (1 - 2 * s)
        at = lambda a, b, c: o + d * a + th * b + pm * c
        w = (h, h, 1)
        if q == 2:
            m.add([o + th * 0.036, o - th * 0.036, o - pm * 0.03, o + d * 0.12 + pm * 0.02], C['plain'].at([0.5] * 4, [0.5] * 4), [(0, 1, 3), (1, 2, 3), (2, 0, 3)], tint * 0.9, w)
            continue
        line = [(-0.045, 0, 0, 0.026, 0.021), (0.035, 0.002, 0, 0.036, 0.016), (0.080, 0, 0.0, 0.041, 0.014), (0.110, -0.002, 0.016, 0.038, 0.011), (0.088, -0.005, 0.054, 0.029, 0.009)]
        if q == 1:
            line = [line[k] for k in (0, 2, 4)]
        else:
            line.pop(1)
        pts = [at(a, b, c) for a, b, c, _, _ in line]
        rings = []
        for i, c in enumerate(pts):
            t = unit(pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)])
            rings.append(ring(c, unit(np.cross(th, t)) * (1 - 2 * s) * -1, th, line[i][4], line[i][3], 6 if q == 0 else 4))
        fi = FINGERS + s
        ws = [(FORE + ARM[s], h, 0.5), (h, fi, 0.7)] + [(fi, fi, 1)] * (len(pts) - 2)
        loft(m, rings[::-1], C['hand'], tint, ws[::-1], (True, False), vs=np.linspace(0, 1, len(rings)))
        if q == 0:
            path(m, [at(0.022, 0.024, 0.004), at(0.055, 0.047, 0.016), at(0.088, 0.036, 0.034)], [0.014, 0.012, 0.008], 4, C['hand'].part(0.3, 0.7, 0.65, 0.95), tint, w)


# z, front, back, half width of the head about x = 0.012; the front line is the profile of the face
HEAD_R = np.array([(1.552, 0.058, 0.064, 0.050), (1.564, 0.078, 0.074, 0.053), (1.585, 0.080, 0.084, 0.059), (1.602, 0.086, 0.088, 0.063), (1.618, 0.088, 0.091, 0.068), (1.640, 0.088, 0.094, 0.071),
                   (1.668, 0.083, 0.097, 0.0735), (1.690, 0.092, 0.099, 0.076), (1.720, 0.090, 0.099, 0.077), (1.750, 0.072, 0.085, 0.066), (1.768, 0.044, 0.056, 0.042), (1.776, 0.012, 0.015, 0.012)])
NOSE = {1.602: 0.004, 1.618: 0.019, 1.640: 0.014, 1.668: 0.006}


# What sets one man's face off from another's: width of jaw, length of nose, depth of chin
FACES = [(1.0, 1.0, 0.0), (1.07, 0.80, -0.003), (0.93, 1.25, 0.004), (1.03, 1.10, 0.002)]
FACE = FACES[0]
FACE_CHART = 'head'                             # or 'head_soft'


def head(m, q, skin, covered=1.0, hair=None):
    """covered: above this height nothing is built, since a helmet hides it."""
    m.kind = 'skin'
    if q >= 2:
        n = 4
        if q == 2:
            loft(m, [ring(V(0.0, 0, 1.46), -X, Y, 0.055, 0.055, n), ring(V(0.015, 0, 1.68), -X, Y, 0.085, 0.072, n)], C['plain'], skin * 0.75, (HEAD, HEAD, 1))
        return
    if q == 0:
        off = np.array([0, 0.95, 1.60, 2.15, 2.60, 2.93])
        ph = np.concatenate([math.pi + off, [math.pi * 2], math.pi * 3 - off[:0:-1]])
        rows = HEAD_R[[0, 1, 3, 4, 5, 6, 7, 9, 10]]
    else:
        ph = around(6)
        rows = HEAD_R[[1, 4, 7, 9, 11]]
    rings, zs, ws = [], [], []
    for z, x, r in ((1.455, -0.004, 0.054), (1.520, 0.000, 0.053)):
        rings.append(ring(V(x, 0, z), X, Y, r, r, phis=ph))
        zs.append(z), ws.append((HEAD, CHEST, 0.1 if z < 1.5 else 0.6))
    front = np.cos(ph)
    jaw, nose, chin = FACE
    for z, f, b, w in rows:
        k = 1 + (jaw - 1) * float(smooth(1.66, 1.58, z))
        r = ring(V(0.012, 0, z), X, Y, f + chin * float(smooth(1.60, 1.575, z)), w * k, back=b, power=2.15, phis=ph)
        if q == 0:
            r[6, 0] += NOSE.get(z, 0) * nose
            for k in (5, 7):
                r[k, 0] += NOSE.get(z, 0) * 0.15 - (0.006 if z == 1.668 else 0)
        r[:, 2] += 0.010 * (front < -0.3) * (z < 1.6) - 0.012 * np.clip(front, 0, 1) * (z == 1.552)
        rings.append(r), zs.append(z), ws.append((HEAD, HEAD, 1))
    keep = [i for i, z in enumerate(zs) if z <= covered or i < 4]
    us = np.append((ph - math.pi) / TAU, 1)
    loft(m, [rings[i] for i in keep], C[FACE_CHART], skin, [ws[i] for i in keep], (False, len(keep) == len(zs)), us=us, vs=[(zs[i] - HEAD_Z[0]) / (HEAD_Z[1] - HEAD_Z[0]) for i in keep], crease=70)
    if q == 0:
        for s in (1, -1):                       # ears
            c = V(0.010, s * 0.0745, 1.655)
            e1, e2 = unit(V(-0.25, 0, 1)), unit(V(-1, s * 0.45, -0.25))
            r = [ring(c, e1, e2, 0.030, 0.017, 6), ring(c + V(-0.003, s * 0.014, 0), e1, e2, 0.029, 0.016, 6)]
            loft(m, r, C['head'].part(0.745, 0.755, 0.60, 0.68), skin * 0.9, (HEAD, HEAD, 1), (False, True))


LEGS = np.array([(0.935, 0.095, 0.088), (0.86, 0.093, 0.087), (0.78, 0.088, 0.083), (0.68, 0.081, 0.077), (0.59, 0.073, 0.070), (0.54, 0.070, 0.067), (0.505, 0.070, 0.066), (0.47, 0.067, 0.064), (0.445, 0.075, 0.072), (0.410, 0.079, 0.076), (0.388, 0.066, 0.063)])
LONG = np.array([*LEGS[:7], (0.44, 0.072, 0.068), (0.30, 0.069, 0.064), (0.17, 0.066, 0.061), (0.105, 0.070, 0.064), (0.085, 0.060, 0.055)])       # trousers that hang over the boot
THICK = 0.0                                     # how far the coat of the man being dressed stands off the usual jacket


def leg_w(z, s):
    return (THIGH + LEG[s], SHIN + LEG[s], float(smooth(KNEE[2] - 0.055, KNEE[2] + 0.055, z)))


def trousers(m, q, cloth, low=0.388, grow=1.0, chart='trouser', shins=None, flare=0.0):
    """flare: how far the thighs of breeches stand out. low below 0.3: long trousers instead of those stuck into boots or puttees."""
    table = LONG if low < 0.3 else LEGS
    m.kind = 'cloth'
    for s in (0, 1):
        o = V(-0.004, HIP[1] * (1 - 2 * s), 0)
        out = lambda z: flare * math.exp(-((z - 0.76) / 0.13) ** 2)
        rg = lambda z, n, turn=0.0: V(0, (1 - 2 * s) * out(z) * 0.8, 0) + ring(o + V(-0.006 * float(smooth(0.5, 0.2, z)), 0, z), -X, Y, *(np.interp(-z, -table[:, 0], table[:, k]) * grow + out(z) * (0.5 if k == 1 else 1) for k in (1, 2)), n, start=turn)
        if q <= 1:
            zs = ([0.935, 0.75, 0.565, 0.505, 0.44, 0.17, 0.105, 0.085] if q == 0 else [0.90, 0.56, 0.44, 0.09]) if low < 0.3 else [0.935, 0.75, 0.565, 0.505, 0.45, 0.410, 0.388] if q == 0 else [0.90, 0.56, 0.43, 0.388]
            r = [rg(z, 8 if q == 0 else 5) for z in zs]
            if q == 0:
                k = np.random.default_rng(15 + s)
                for i in range(2, len(r) - 1):
                    c = r[i].mean(0)
                    r[i] = c + (r[i] - c) * (1 + k.uniform(-0.035, 0.035, (8, 1)))
            loft(m, r[::-1], C[chart], cloth, [leg_w(z, s) for z in zs][::-1], (False, False), vs=[(z - low) / (0.945 - low) for z in zs][::-1])
        elif q == 2:
            zs = [0.90, 0.505, 0.36]
            loft(m, [rg(z, 3, math.pi) for z in zs[:2]], C['plain'], cloth * 0.88, [leg_w(z, s) for z in zs[:2]])
            loft(m, [rg(0.505, 3, math.pi), ring(o + V(-0.01, 0, 0.09), -X, Y, 0.062, 0.056, 3, start=math.pi)], C['plain'], (cloth if shins is None else shins) * 0.8, [leg_w(0.505, s), (SHIN + LEG[s], SHIN + LEG[s], 1)])
        else:
            loft(m, [rg(0.90, 3, math.pi), ring(o + V(0.045, 0, 0.02), -X, Y, 0.13, 0.062, 3, start=math.pi)], C['plain'], (cloth * 0.5 + (cloth if shins is None else shins) * 0.4), [(THIGH + LEG[s], THIGH + LEG[s], 1), (SHIN + LEG[s], SHIN + LEG[s], 1)])


BOOT = np.array([(0.402, 0.056, 0.054), (0.405, 0.064, 0.061), (0.34, 0.066, 0.061), (0.25, 0.060, 0.055), (0.165, 0.050, 0.045), (0.115, 0.050, 0.042), (0.07, 0.048, 0.036)])


def legs_bare(m, q, tint, grow=0.66):
    """Stockinged or bare legs under a skirt, down to the shoe."""
    trousers(m, q, tint, low=0.10, grow=grow, chart='sleeve')


def boots(m, q, leather, shaft=0.405, chart='boot', shin=None, shin_kind='leather'):
    """shaft: how high it goes. Ankle boots go under puttees or leggings: give shin, their tint."""
    for s in (0, 1):
        o = V(-0.010, ANKLE[1] * (1 - 2 * s), 0)
        sh, fo = SHIN + LEG[s], FOOT + LEG[s]
        if q <= 1:
            m.kind = 'leather' if shin is None else shin_kind
            rows = [r for r in BOOT[[1, 3, 4, 6]] if r[0] <= shaft + 0.001] if q == 0 else [BOOT[1] if shaft > 0.4 else (shaft, *(np.interp(shaft, BOOT[::-1, 0], BOOT[::-1, k]) for k in (1, 2))), (0.09, 0.052, 0.042)]
            r = [ring(o + V(-0.004 if z < 0.2 else 0, 0, z), -X, Y, a, b, 8 if q == 0 else 5) for z, a, b in rows]
            loft(m, r[::-1], C[chart], leather if shin is None else shin, [(sh, fo, float(smooth(0.07, 0.17, z))) for z, _, _ in rows][::-1], vs=[z / 0.42 for z, _, _ in rows][::-1])
        m.kind = 'leather'
        # along the foot: top, half the width, how far the sole is off the ground: a heel, a hollow, the ball, a toe that rises a little
        foot = [(-0.072, 0.085, 0.029, 0.0), (-0.040, 0.135, 0.037, 0.0), (0.012, 0.137, 0.037, 0.014), (0.062, 0.112, 0.041, 0.010), (0.120, 0.080, 0.049, 0.0), (0.172, 0.066, 0.043, 0.004), (0.198, 0.044, 0.022, 0.012)]
        if q == 1:
            foot = [foot[k] for k in (0, 2, 4, 6)]
        elif q == 2:
            foot = [(-0.070, 0.12, 0.036, 0), (0.192, 0.058, 0.042, 0)]
        elif q == 3:
            continue
        n = 8 if q == 0 else 5 if q == 1 else 3
        r = []
        for x, h, w, lift in foot:
            t = h - lift
            k = ring(V(x, o[1], lift + t * 0.40), Z, Y, t * 0.60, w, n, back=t * 0.40, power=2.8, start=math.pi if n > 3 else 0)
            k[:, 1] += (1 - 2 * s) * 0.010 * float(smooth(0.05, 0.2, x))        # the toes point out a little
            r.append(k)
        tw = [(fo, TOES + s, float(1 - smooth(BALL - 0.012, BALL + 0.022, x - ANKLE[0]))) for x, *_ in foot] if q < 2 else (fo, fo, 1)
        loft(m, r, C['foot'] if q < 2 else C['plain'], leather * (1 if q < 2 else 0.8), tw, (q < 2, q < 2), vs=[(x + 0.075) / 0.276 for x, *_ in foot])


# ---- Things on the belt and back ----
def belt(m, q, leather, z=1.045, high=0.046, buckle='#8e8f88'):
    if q > 1:
        return
    m.kind = 'leather'
    ph = around(14 if q == 0 else 8)
    t = THICK
    r = [torso_ring(z - high / 2, ph, 0.009 + t), torso_ring(z + high / 2, ph, 0.009 + t), torso_ring(z + high / 2, ph, 0.002 + t)]
    r = r if q == 0 else r[:2]
    loft(m, r, C['strap'].part(0, 1, 0, 0.3), leather, torso_w, crease=30)
    if q == 0 and buckle:
        from kit import srgb
        m.kind = 'steel'
        p, n = surf(0, z, 0.009)
        box(m, V(0, -0.028, -0.024), V(0.006, 0.028, 0.024), C['steel'], srgb(buckle), torso_w(p), t=p, skip='bd')


def hang(m, piece, angle, z, off=0.0, lean=0.0, weight=None):
    """Fastens a thing made at the origin (x out of the body, z up) to the jacket."""
    p, n = surf(angle, z, off)
    turn = rot(math.degrees(math.atan2(n[1], n[0]))) @ rot(roll=lean)
    m.join(piece, turn, p, weight or torso_w(V(p[0], p[1], max(p[2], 0.98))))
