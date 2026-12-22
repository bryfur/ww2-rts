"""Horses: a riding horse with saddle and bridle, a draught horse in harness; their skeleton and movements.

A riding horse of 1.55 m at the withers and a heavy draught horse of 1.60 m, much broader: usual sizes of the breeds (from memory, not from a source).
Proportions after the common rule that the body is about as long as the withers are high and the girth about half as deep. The origin is on the
ground under the middle of the back; the traces of the harness end at x = -1.15, y = +-0.33, z = 0.88."""
import math
import numpy as np
from kit import Mesh, V, unit, smooth, ring, loft, path, tube, box, ribbon, srgb, TAU
from paint import C
from skel import rot, frame, limb
from moves import Move, S, K

X, Y, Z = V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)
BONES = ['barrel', 'chest', 'neck', 'crest', 'head', 'tail', 'tail_tip',
         'shoulder.L', 'forearm.L', 'cannon.L', 'hoof.L', 'shoulder.R', 'forearm.R', 'cannon.R', 'hoof.R',
         'thigh.L', 'gaskin.L', 'hock.L', 'foot.L', 'thigh.R', 'gaskin.R', 'hock.R', 'foot.R']
PARENT = [-1, 0, 1, 2, 3, 0, 5, 1, 7, 8, 9, 1, 11, 12, 13, 0, 15, 16, 17, 0, 19, 20, 21]
BARREL, CHEST, NECK, CREST, HEAD, TAIL, TIP, FRONT, HIND = 0, 1, 2, 3, 4, 5, 6, 7, 15
# joints of the left legs: shoulder, elbow, knee, fetlock; hip, stifle, hock, fetlock
FORE_J = [V(0.56, 0.155, 1.13), V(0.40, 0.165, 0.89), V(0.435, 0.155, 0.475), V(0.42, 0.155, 0.165)]
HIND_J = [V(-0.52, 0.150, 1.16), V(-0.36, 0.180, 0.86), V(-0.66, 0.155, 0.555), V(-0.615, 0.155, 0.165)]
HOOF = V(0.055, 0, -0.165)                      # from the fetlock to the middle of the hoof's sole
JOINT = np.zeros((23, 3))
JOINT[:7] = [V(-0.20, 0, 1.25), V(0.25, 0, 1.22), V(0.58, 0, 1.28), V(0.845, 0, 1.605), V(1.125, 0, 1.95), V(-0.80, 0, 1.42), V(-0.88, 0, 1.10)]
for k in range(4):
    JOINT[FRONT + k], JOINT[FRONT + 4 + k] = FORE_J[k], FORE_J[k] * V(1, -1, 1)
    JOINT[HIND + k], JOINT[HIND + 4 + k] = HIND_J[k], HIND_J[k] * V(1, -1, 1)
TAILS = {i: V(0.12, 0, 0) for i in range(23)}


# ---- Shape ----
BODY = np.array([                               # x, top, bottom, half the width, of the riding horse
    (-0.835, 1.33, 1.13, 0.055), (-0.795, 1.425, 1.00, 0.150), (-0.68, 1.505, 0.915, 0.232), (-0.50, 1.535, 0.875, 0.258), (-0.28, 1.500, 0.860, 0.258), (0.00, 1.470, 0.825, 0.268), (0.24, 1.490, 0.808, 0.255),
    (0.42, 1.545, 0.825, 0.218), (0.58, 1.500, 0.880, 0.205), (0.70, 1.400, 0.965, 0.165), (0.765, 1.290, 1.070, 0.080)])
# The neck between its crest and its throat: (crest), (throat), half the width
NECK_L = [(V(0.34, 0, 1.500), V(0.77, 0, 1.170), 0.150), (V(0.54, 0, 1.660), V(0.865, 0, 1.360), 0.108), (V(0.725, 0, 1.810), V(0.935, 0, 1.535), 0.084), (V(0.885, 0, 1.925), V(1.000, 0, 1.690), 0.072), (V(1.005, 0, 1.985), V(1.075, 0, 1.800), 0.066)]
LONGER = V(0.055, 0, 0.050)                     # how far the poll was moved out, so that a riding horse's neck is long enough
NECK_L = [(a + LONGER * k, b + LONGER * k, w) for (a, b, w), k in zip(NECK_L, (0, 0.22, 0.48, 0.75, 1.0))]
HEAD_R = [(-0.045, 0.070, 0.060, 0.02), (0.04, 0.112, 0.082, 0.0), (0.15, 0.122, 0.090, -0.012), (0.28, 0.094, 0.072, 0.004), (0.42, 0.066, 0.052, 0.012), (0.52, 0.058, 0.054, 0.008), (0.575, 0.040, 0.042, 0.004)]
HEAD_AT, HEAD_DIR = V(1.085, 0, 1.900) + LONGER, unit(V(0.60, 0, -0.80))
LEG_F = [(1.10, 0.52, 0.100, 0.050), (0.98, 0.435, 0.105, 0.068), (0.86, 0.405, 0.082, 0.060), (0.72, 0.415, 0.060, 0.049), (0.565, 0.430, 0.044, 0.039), (0.475, 0.437, 0.050, 0.043), (0.41, 0.430, 0.036, 0.032), (0.28, 0.425, 0.030, 0.026), (0.165, 0.420, 0.040, 0.034), (0.10, 0.450, 0.034, 0.031), (0.068, 0.462, 0.045, 0.042), (0.0, 0.478, 0.062, 0.056)]
LEG_H = [(1.30, -0.58, 0.170, 0.060), (1.14, -0.545, 0.205, 0.098), (0.98, -0.475, 0.170, 0.096), (0.86, -0.460, 0.125, 0.075), (0.73, -0.545, 0.080, 0.056), (0.625, -0.625, 0.054, 0.041), (0.555, -0.655, 0.054, 0.042), (0.46, -0.640, 0.040, 0.034), (0.30, -0.625, 0.032, 0.028), (0.165, -0.615, 0.041, 0.035), (0.10, -0.585, 0.035, 0.032), (0.068, -0.573, 0.045, 0.042), (0.0, -0.557, 0.062, 0.056)]


def body_w(p):
    x, y, z = p
    if x < 0.05:
        return (BARREL, BARREL, 1)
    return (CHEST, BARREL, float(smooth(0.05, 0.35, x)))


def leg_w(z, front, s):
    b = (FRONT if front else HIND) + 4 * s
    j = [q[2] for q in (FORE_J if front else HIND_J)]
    root = CHEST if front else BARREL
    if z > j[1] + 0.06:
        return (b, root, float(smooth(j[0] + 0.16, j[0] - 0.10, z)) * 0.8 + 0.1)
    for k, r in ((1, 0.06), (2, 0.05), (3, 0.035)):
        if z > j[k] - r:
            return (b + k - 1, b + k, float(smooth(j[k] - r, j[k] + r, z)))
    return (b + 3, b + 3, 1)


def coat(m, q, body, points, mane, heavy=0.0, mule=False):
    """points: the legs below the knee; heavy: 0 a riding horse, 1 a draught horse. mule: long ears, a short standing mane, a thin tail with a tuft, narrower."""
    m.kind = 'horse'
    wide, deep = 1 + 0.20 * heavy, 1 + 0.10 * heavy
    ch = lambda n: C[n] if q <= 1 else C['plain']
    far = 0.92 if q > 1 else 1.0
    n = (14, 8, 6, 4)[q]
    rows = BODY[{0: range(11), 1: [0, 1, 3, 5, 7, 9, 10], 2: [1, 3, 6, 9], 3: [1, 9]}[q]]
    r = [ring(V(x, 0, (a + b) / 2 + (0.0 if q < 2 else 0)), Z, Y, (a - b) / 2 * (1 + (deep - 1) * 0.6) * (1 if q < 3 else 0.92), w * wide, n, power=2.25, start=math.pi if n != 4 else math.pi / 4) for x, a, b, w in rows]
    loft(m, r, ch('coat'), body * far, body_w, (True, q < 3), crease=70)
    # neck and head
    n = (10, 6, 4, 3)[q]
    def neck_ring(k, n):
        a, b, w = NECK_L[k]
        up, h = unit(a - b), np.linalg.norm(a - b) / 2 * (1 + 0.10 * heavy)
        return ring((a + b) / 2, up, Y, h, w * (1 + 0.28 * heavy), n, power=2.1, start=math.pi)
    pick = {0: range(5), 1: [0, 2, 4], 2: [0, 4], 3: [0]}[q]
    ws = [(CHEST, NECK, 0.65), (NECK, CREST, 0.8), (NECK, CREST, 0.35), (CREST, HEAD, 0.7), (CREST, HEAD, 0.4)]
    if q < 3:
        r = [neck_ring(k, n) for k in pick]
        loft(m, r, ch('coat').part(0, 1, 0.6, 1) if q <= 1 else ch('coat'), body * far, [ws[k] for k in pick], (False, True))
        hu = np.cross(HEAD_DIR, Y) * -1
        if hu[2] < 0:
            hu = -hu
        size = 0.92 + 0.08 * heavy
        rows = [tuple(v * size for v in HEAD_R[k]) for k in {0: range(7), 1: [0, 2, 4, 6], 2: [1, 5]}[q]]
        r = [ring(HEAD_AT + HEAD_DIR * x + hu * off, hu, Y, a * (1 + 0.08 * heavy), b * (1 + 0.12 * heavy), n, power=2.3, start=math.pi) for x, a, b, off in rows]
        loft(m, r, ch('horsehead'), body * far, (HEAD, HEAD, 1), (True, True), vs=[(x / size + 0.05) / 0.63 for x, *_ in rows])
        if q <= 1 or mule:
            high, out, thick = (0.255, 0.050, 0.036) if mule else (0.135, 0.022, 0.030)
            for s in (1, -1):
                e = HEAD_AT + V(-0.015, s * 0.048, 0.045)
                loft(m, [ring(e, V(0.8, s * 0.6, 0), V(-0.6 * s, 0.8, 0), thick, 0.018 if not mule else 0.022, 4 if q == 0 else 3)] + ([ring(e + V(-0.005, s * 0.022, 0.110), V(0.8, s * 0.6, 0), V(-0.6 * s, 0.8, 0), thick * 1.05, 0.020, 4)] if mule and q == 0 else []), ch('cloth'), body * 0.8, (HEAD, HEAD, 1), (False, True), tips=(None, e + V(0.02 if not mule else -0.010, s * out, high)), close=False)
                f = m.f[-1]
                p = np.concatenate(m.p)
                t = f[0]
                if np.cross(p[t[1]] - p[t[0]], p[t[2]] - p[t[0]]) @ (p[t].mean(0) - (e + V(0, 0, 0.04))) < 0:
                    m.f[-1] = f[:, ::-1]
    else:
        loft(m, [neck_ring(0, 4)], C['plain'], body * far, (CHEST, NECK, 0.7), (False, True), tips=(None, V(1.10, 0, 1.97)))
        m.b0[-1], m.b1[-1], m.w[-1] = HEAD, HEAD, 1
        loft(m, [ring(V(1.05, 0, 1.86), V(0.7, 0, 0.7), Y, 0.10, 0.08, 3)], C['plain'], body * far, (HEAD, HEAD, 1), (False, True), tips=(None, V(1.42, 0, 1.43)))
    # mane: a ridge falling to the right side, and a forelock
    if mule and q <= 1:                         # clipped short, it stands
        P, W = [], []
        for k in ((0, 1, 2, 3, 4) if q == 0 else (0, 2, 4)):
            c, h = NECK_L[k][0], 0.055 if 0 < k < 4 else 0.030
            P += [c + V(0.010, 0.017, -0.012), c + V(-h * 0.7, 0, h), c + V(0.010, -0.017, -0.012)]
            W += [ws[k]] * 3
        F = [(3 * i + j, 3 * i + j + 1, 3 * i + j + 4, 3 * i + j + 3) for i in range(len(P) // 3 - 1) for j in range(2)]
        p = np.array(P)
        if np.cross(p[F[0][1]] - p[F[0][0]], p[F[0][2]] - p[F[0][0]])[1] < 0:
            F = [f[::-1] for f in F]
        m.add(P, C['mane'].at(np.tile((0.0, 0.5, 1.0), len(P) // 3), np.repeat(np.linspace(0, 1, len(P) // 3), 3)), F, mane, W, 60, close=False)
    if q <= 1 and not mule:
        crest = [NECK_L[k][0] - V(0, 0, 0.012) for k in ((0, 1, 2, 3, 4) if q == 0 else (1, 4))]
        ww = [ws[k] for k in ((0, 1, 2, 3, 4) if q == 0 else (1, 4))]
        P, U, F, W = [], [], [], []
        for i, (c, w) in enumerate(zip(crest, ww)):
            k = i / (len(crest) - 1)
            h = 1 + 0.32 * heavy
            P += [c + Y * 0.018 - Z * 0.01, c + Z * 0.035, c - Y * 0.092 * h - Z * 0.02, c - Y * 0.125 * h - Z * (0.19 + 0.05 * heavy) + X * 0.02]
            U += list(C['mane'].at([0, 0.2, 0.5, 1], [k] * 4))
            W += [w] * 4
        for i in range(len(crest) - 1):
            for j in range(3):
                a = i * 4 + j
                F.append((a, a + 1, a + 5, a + 4))
        p = np.array(P)
        t = F[1]
        if np.cross(p[t[1]] - p[t[0]], p[t[2]] - p[t[0]])[2] < 0:
            F = [f[::-1] for f in F]
        m.add(P, U, F, mane, W, 60, close=False)
        if q == 0:
            path(m, [HEAD_AT + V(-0.03, 0, 0.075), HEAD_AT + V(0.075, 0, 0.045), HEAD_AT + V(0.165, -0.01, -0.115)], [(0.045, 0.02), (0.042, 0.018), (0.010, 0.006)], 4, C['mane'], mane, (HEAD, HEAD, 1))
    # tail
    pts = [V(-0.785, 0, 1.435), V(-0.865, 0, 1.38), V(-0.915, 0, 1.20), V(-0.905, 0, 0.90), V(-0.880, 0, 0.62)]
    rr = [(0.035, 0.035), (0.045, 0.045), (0.072, 0.058), (0.080, 0.055), (0.030, 0.022)]
    if mule:
        rr = [(0.026, 0.026), (0.022, 0.022), (0.026, 0.024), (0.050, 0.038), (0.018, 0.014)]
    tw = [(BARREL, TAIL, 0.3), (TAIL, TAIL, 1), (TAIL, TIP, 0.6), (TIP, TIP, 1), (TIP, TIP, 1)]
    pick = {0: range(5), 1: [0, 2, 3, 4], 2: [0, 3], 3: []}[q]
    if len(pick):
        path(m, [pts[k] for k in pick], [rr[k] for k in pick], (6, 4, 3)[q], C['mane'] if q <= 1 else C['plain'], mane * far, [tw[k] for k in pick], (False, True), up=X)
    # legs
    n = (8, 5, 3, 3)[q]
    for front, rows, y0 in ((True, LEG_F, 0.155), (False, LEG_H, 0.155)):
        for s in (0, 1):
            g = 1 - 2 * s
            thick = 1 + 0.30 * heavy
            use = {0: rows, 1: [rows[k] for k in ((1, 2, 4, 6, 8, 11) if front else (1, 3, 5, 7, 9, 12))], 2: [rows[k] for k in ((1, 4, 11) if front else (1, 5, 12))], 3: [rows[1]]}[q]
            j = FORE_J if front else HIND_J
            rg, wt, dark = [], [], []
            for z, x, a, b in use:
                y = float(np.interp(z, [0.5, 0.95], [y0, y0 + (0.030 if front else 0.045)])) * (1 + 0.12 * heavy)
                fur = 1 + 0.55 * heavy * float(smooth(0.05, 0.10, z) * smooth(0.30, 0.16, z))
                t = 1 + (thick - 1) * float(smooth(1.0, 0.80, z) * 0.6 + 0.4)
                rg.append(ring(V(x, g * y, z), X, Y * g, a * t * fur, b * t * fur, n, start=math.pi))
                wt.append(leg_w(z, front, s))
                dark.append(float(smooth(0.62, 0.42, z)))
            if q == 3:
                b = (FRONT if front else HIND) + 4 * s + 2
                low = ring(V(use[0][1] + (0.03 if front else -0.02), g * y0, 0.0), X, Y * g, 0.055, 0.05, 3, start=math.pi)
                loft(m, [low, rg[0]], C['plain'], (body + points) * 0.42, [(b, b, 1), wt[0]])
                continue
            at = len(m.p)
            loft(m, rg[::-1], ch('leg'), body * far, wt[::-1], (False, False), vs=[z / 1.30 for z, *_ in use][::-1])
            zz = m.p[at][:, 2]
            k = smooth(0.66, 0.42, zz)[:, None]
            m.tint[at] = body * far * (1 - k) + points * k


def hoofs_are_painted():
    """The hoof itself is dark in the picture (chart `leg`), below 0.068 m."""


# ---- Saddle, bridle, harness ----
def over(x, angle, off=0.0, heavy=0.0):
    """A place on the barrel: how far along, and round from the top, degrees to the left."""
    a = math.radians(angle)
    top, bot, w = (float(np.interp(x, BODY[:, 0], BODY[:, k])) for k in (1, 2, 3))
    c, h = (top + bot) / 2, (top - bot) / 2 * (1 + 0.06 * heavy)
    f = lambda t: V(x, *(ring(V(0, 0, 0), Z, Y, h, w * (1 + 0.20 * heavy), power=2.25, phis=[t])[0][1:]))
    p, t = f(a), f(a + 0.01) - f(a - 0.01)
    n = unit(np.cross(X, unit(t)))
    if n @ p < 0:
        n = -n
    return p + V(0, 0, c) + n * off, n


def blanket(m, q, tint, x0, x1, angle, off, heavy=0.0, chart='cloth', steps=6, drop=1.0):
    angles = np.linspace(-angle, angle, steps + 1)
    P, U, F = [], [], []
    for a in angles:
        for x in (x0, x1):
            p, _ = over(x, a, off, heavy)
            P.append(p), U.append(C[chart].at((x - x0) / (x1 - x0), (a + angle) / (2 * angle)))
    F = [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(steps)]
    p = np.array(P)
    k = F[steps // 2]
    if np.cross(p[k[1]] - p[k[0]], p[k[2]] - p[k[0]])[2] < 0:
        F = [f[::-1] for f in F]
    m.add(P, U, F, tint, body_w, 60, close=False)


def band(m, x, tint, wide, heavy=0.0, a0=-180, a1=180, steps=12, off=0.008, lean=0.0):
    """A strap round the barrel."""
    pts = [over(x + lean * abs(a) / 180, a, off, heavy) for a in np.linspace(a0, a1, steps + 1)]
    ribbon(m, [p for p, _ in pts], [n for _, n in pts], wide, C['strap'], tint, body_w, 0.003, sides=False)


def saddle(m, q, leather, wool, bags=True, roll_=None):
    """After the army saddle 25: blanket, seat, bags in front, a rolled coat behind."""
    m.kind = 'gear'
    blanket(m, q, wool, -0.40, 0.24, 62, 0.012, steps=8 if q == 0 else 4 if q < 3 else 2)
    if q >= 2:
        return
    m.kind = 'leather'
    # the seat: high in front and behind
    prof = [(-0.29, 1.555, 0.125), (-0.24, 1.605, 0.150), (-0.10, 1.553, 0.135), (0.04, 1.545, 0.110), (0.12, 1.600, 0.085), (0.15, 1.570, 0.060)] if q == 0 else [(-0.29, 1.58, 0.13), (-0.08, 1.545, 0.125), (0.14, 1.59, 0.07)]
    n = 8 if q == 0 else 5
    loft(m, [ring(V(x, 0, z - 0.045), Z, Y, 0.045, w, n, back=0.03, power=2.2, start=math.pi) for x, z, w in prof], C['leather'], leather, body_w, (True, True))
    for s in (1, -1):
        for k, (x0, x1, a0, a1, off) in enumerate([(-0.14, 0.17, 18, 78, 0.022)]):
            q4 = [over(x0, s * a0, off)[0], over(x1, s * a0, off)[0], over(x1 + 0.02, s * a1, off)[0], over(x0 + 0.04, s * a1, off)[0]]
            c = np.mean(q4, 0) + over(0, s * 50)[1] * 0.012
            P = q4 + [c]
            F = [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4)]
            pa = np.array(P)
            if np.cross(pa[1] - pa[0], pa[4] - pa[0]) @ over(0, s * 50)[1] < 0:
                F = [f[::-1] for f in F]
            m.add(P, C['leather'].at([0, 1, 1, 0, 0.5], [1, 1, 0, 0, 0.5]), F, leather * 0.95, body_w, 60, close=False)
        if bags:                                # the two bags before the saddle
            c, nrm = over(0.27, s * 52, 0.045)
            r = frame(nrm, Z)
            box(m, V(-0.045, -0.15, -0.10), V(0.055, 0.13, 0.10), C['pouch'], leather * 0.9, (CHEST, BARREL, 0.75), r=r, t=c, skip='b')
        if q == 0:                              # stirrups
            pts = [over(0.06, s * 55, 0.030)[0], V(0.09, s * 0.325, 1.10), V(0.115, s * 0.335, 0.95)]
            ribbon(m, pts, [V(0, s, 0.1)] * 3, 0.024, C['strap'], leather * 0.8, body_w, 0.004, sides=False)
            m.kind = 'steel'
            path(m, [V(0.115, s * 0.335, 0.95), V(0.10, s * 0.385, 0.90), V(0.10, s * 0.385, 0.825), V(0.13, s * 0.285, 0.825), V(0.13, s * 0.285, 0.90), V(0.115, s * 0.335, 0.95)], [0.007] * 6, 3, C['steel'], srgb('#6a6b6a'), (BARREL, BARREL, 1), (False, False))
            m.kind = 'leather'
    if q == 0:
        band(m, 0.17, leather * 0.8, 0.07, a0=70, a1=290, steps=8)
    if roll_ is not None:
        m.kind = 'gear'
        pts = [over(-0.37, a, 0.060)[0] for a in ((-58, -30, 0, 30, 58) if q == 0 else (-50, 0, 50))]
        path(m, pts, [0.045] + [0.062] * (len(pts) - 2) + [0.045], 7 if q == 0 else 4, C['canvas'], roll_, (BARREL, BARREL, 1), up=X)


def bridle(m, q, leather, reins=True, hands=V(0.34, 0, 1.845)):
    if q > 0:
        return
    m.kind = 'leather'
    hu = V(0.80, 0, 0.60)
    w = (HEAD, HEAD, 1)
    def loop(x, k=1.03):
        a, b, off = (0.94 * float(np.interp(x / 0.94, [r[0] for r in HEAD_R], [r[i] for r in HEAD_R])) for i in (1, 2, 3))
        c = HEAD_AT + HEAD_DIR * x + hu * off
        r = ring(c, hu, Y, a * k + 0.004, b * k + 0.004, 8, power=2.3)
        return np.vstack([r, r[:1]]), np.vstack([r - c, (r - c)[:1]])
    for x in (0.045, 0.36):
        p, nrm = loop(x)
        ribbon(m, p, nrm, 0.020, C['strap'], leather, w, 0.003, sides=False)
    for s in (1, -1):
        p = [HEAD_AT + V(0.02, s * 0.085, 0.02), HEAD_AT + HEAD_DIR * 0.20 + V(0, s * 0.094, 0), HEAD_AT + HEAD_DIR * 0.45 + V(-0.03, s * 0.060, -0.02)]
        ribbon(m, p, [V(0, s, 0)] * 3, 0.018, C['strap'], leather, w, 0.003, sides=False)
        if reins:
            a = p[-1]
            pts = [a, a * 0.62 + (hands + V(0, s * 0.03, 0)) * 0.38 + V(0, s * 0.055, -0.05), hands + V(0, s * 0.03, 0)]
            for up in (V(0, 0, 1), V(0, s, 0)):
                n0 = len(m.b0)
                ribbon(m, pts, [up] * 3, 0.016, C['strap'], leather * 0.8, w, 0.0, sides=False)
                for i in range(6):              # one end on the bit, the other where the hands are
                    b = [(HEAD, HEAD, 1), (NECK, CHEST, 0.6), (CHEST, BARREL, 0.6)][i // 2]
                    m.b0[n0 + i], m.b1[n0 + i], m.w[n0 + i] = b


def harness(m, q, leather, heavy=1.0, long=False):
    """Breast-collar harness with traces, a girth and a breeching strap, as armies used it for guns and wagons. The traces end at the hitch; long: of the pairs in front, they run on past the
    next horse, on its outer side, to its collar 2.7 m behind."""
    if q > 1:
        return
    m.kind = 'leather'
    st = 8 if q == 0 else 4
    # the broad band round the breast
    pts, nrm = [], []
    for a in np.linspace(-88, 88, st + 1):
        t = math.radians(a)
        p = V(0.42 + 0.375 * math.cos(t), 0.262 * (1 + 0.16 * heavy) * math.sin(t) / 1.0, 1.10 - 0.02 * math.cos(t))
        pts.append(p), nrm.append(V(math.cos(t), math.sin(t) * 1.2, 0))
    ribbon(m, pts, nrm, 0.095, C['strap'], leather, (CHEST, CHEST, 1), 0.012, sides=q == 0)
    for s in (1, -1):
        w = 0.30 * (1 + 0.14 * heavy)
        tr = [V(0.42, s * 0.262 * (1 + 0.16 * heavy), 1.10), V(-0.05, s * (w + 0.015), 1.04), V(-0.60, s * (w + 0.01), 0.96), V(-1.15, s * 0.33, 0.88)]
        if long:
            tr = tr[:3] + [V(-1.20, s * 0.375, 0.93), V(-2.28, s * 0.350, 1.09)]
        n0 = len(m.b0)
        for up in ((V(0, s, 0), V(0, 0, 1)) if q == 0 else (V(0, s, 0),)):
            ribbon(m, tr, [up] * len(tr), 0.040 if up[1] else 0.012, C['strap'], leather * 0.85, body_w, 0.006, sides=False)
        if q == 0:                              # the strap over the neck that carries the band
            ribbon(m, [V(0.50, s * 0.225, 1.12), V(0.50, s * 0.200, 1.35), V(0.47, s * 0.075, 1.555), V(0.47, 0, 1.575)], [V(0, s, 0), V(0, s, 0.2), V(0, s * 0.4, 1), V(0, 0, 1)], 0.032, C['strap'], leather, (CHEST, CHEST, 1), 0.004, sides=False)
    band(m, 0.16, leather, 0.055, heavy, steps=14 if q == 0 else 8)
    if q == 0:
        band(m, -0.55, leather, 0.035, heavy, -100, 100, steps=8)
        box(m, V(0.09, -0.07, 1.480), V(0.23, 0.07, 1.525), C['leather'], leather, (CHEST, BARREL, 0.5), taper=(0.8, 0.6), skip='d')


# ---- Colours ----  body, legs below the knee, mane and tail
COATS = {'bay': (srgb('#6a5039'), srgb('#2b231e'), srgb('#231c18')), 'brown': (srgb('#54402f'), srgb('#28211c'), srgb('#211b17')), 'dark': (srgb('#43352a'), srgb('#241e1a'), srgb('#1f1a17')), 'black': (srgb('#332c27'), srgb('#25201d'), srgb('#1e1a18')),
         'light bay': (srgb('#7a5b3e'), srgb('#2f2620'), srgb('#261e19')), 'chestnut': (srgb('#6f5138'), srgb('#54402f'), srgb('#5a432f')), 'dun': (srgb('#85704f'), srgb('#40342a'), srgb('#33291f')), 'grey': (srgb('#8d8980'), srgb('#5a5651'), srgb('#8b877e'))}
WOOL_F = srgb('#5f656b')
LEATHER, WOOL_G, WOOL_P, WOOL_S = srgb('#5d4331'), srgb('#6e6f69'), srgb('#7a7050'), srgb('#6b6a55')


def riding(q, colour='bay', wool=WOOL_G, roll_=srgb('#6d6f5a'), bags=True, tack=True, blade=False):
    m = Mesh()
    coat(m, q, *[c / 0.8 for c in COATS[colour]])
    if tack:
        saddle(m, q, LEATHER / 0.72, wool / 0.8, bags, roll_)
        bridle(m, q, LEATHER / 0.72)
        if blade and q <= 1:                    # a sabre on the left of the saddle
            from gear import sabre
            p, n = over(-0.10, 58, 0.055)
            m.join(sabre(q, LEATHER / 0.72), np.stack([V(0, 1, 0), V(-1, 0, 0), Z], 1), p + V(0, 0.01, -0.05), (BARREL, BARREL, 1))
    return m


def draught(q, colour='chestnut', tack=True, long=False, ridden=False):
    m = Mesh()
    coat(m, q, *[c / 0.8 for c in COATS[colour]], heavy=1.0)
    if tack:
        for k in range(len(m.p)):               # sweat darkens the coat under collar, girth and traces
            p = m.p[k]
            wet = np.exp(-((p[:, 0] - 0.16) / 0.10) ** 2) + np.exp(-((p[:, 2] - 1.03) / 0.10) ** 2) * (p[:, 0] > -0.7) * (p[:, 2] > 0.85) + smooth(0.45, 0.70, p[:, 0]) * (p[:, 2] < 1.35) * (p[:, 2] > 0.95)
            m.tint[k] = np.array(m.tint[k]) * (1 - 0.30 * np.clip(wet, 0, 1))[:, None]
        harness(m, q, srgb('#4c382b') / 0.72, long=long)
        if ridden:                              # the near horse of a pair carries the driver
            saddle(m, q, LEATHER / 0.72, WOOL_G / 0.8, False, None)
            bridle(m, q, srgb('#4c382b') / 0.72)
        else:
            bridle(m, q, srgb('#4c382b') / 0.72, hands=V(-0.55, 0, 1.62))
    return m


def look(f, *a, **k):
    return lambda q: f(q, *a, **k)


# Army horses were mostly bays, browns and blacks: of the coats a dozen riding horses have, one is grey.
ORDER = ('bay', 'brown', 'black', 'dark', 'light bay', 'chestnut', 'brown', 'bay', 'dark', 'grey')
HEAVY = ('brown', 'bay', 'black', 'chestnut', 'dark', 'light bay', 'bay', 'dun')
# Of a team: HorseLead for the pairs in front, HorseDraught at the pole; ...Near are the left horses, on which the drivers sit.
LOOKS = {'Horse': [look(riding, c) for c in ORDER], 'HorseDraught': [look(draught, c) for c in HEAVY], 'HorseDraughtNear': [look(draught, c, ridden=True) for c in HEAVY[:6]],
         'HorseLead': [look(draught, c, long=True) for c in HEAVY[1:7]], 'HorseLeadNear': [look(draught, c, long=True, ridden=True) for c in HEAVY[:6]], 'HorseBare': [look(riding, c, tack=False) for c in ORDER[:6]],
         'HorsePolish': [look(riding, c, WOOL_P, srgb('#6f6549'), blade=True) for c in ORDER], 'HorseSoviet': [look(riding, c, WOOL_S, srgb('#726a5c'), blade=True) for c in ORDER],
         'HorseFrench': [look(riding, c, WOOL_F, srgb('#6e6348'), blade=True) for c in ORDER]}      # French saddles were not found described: the same with a blanket of blue gray and the rolled coat, sabre at the saddle: a guess


# ---- Movements ----
class Pose:
    def __init__(self):
        self.back, self.backr = V(-0.20, 0, 1.25), np.eye(3)
        self.bend = V(0, 0, 0)                  # yaw, pitch, roll of the chest against the barrel
        self.neck = [V(0, 0, 0), V(0, 0, 0), V(0, 0, 0)]        # yaw, pitch (down), roll of neck, crest and head, each against the one before
        self.tail = [V(0, 0, 0), V(0, 0, 0)]
        self.hoof = [V(FORE_J[3][0] + HOOF[0], 0.155, 0), V(FORE_J[3][0] + HOOF[0], -0.155, 0), V(HIND_J[3][0] + HOOF[0], 0.155, 0), V(HIND_J[3][0] + HOOF[0], -0.155, 0)]     # left front, right front, left hind, right hind
        self.pitch = [0.0] * 4                  # of the hoof, toe down
        self.swing = [0.0] * 4                  # of shoulder or thigh, forward, degrees
        self.whole = None                       # turns the finished pose as a whole: (matrix, about, to); for a fall


def solve(p, warn=None):
    r, at = np.zeros((23, 3, 3)), np.zeros((23, 3))
    r[:] = np.eye(3)
    child = lambda b, of: at[of] + r[of] @ (JOINT[b] - JOINT[of])
    r[BARREL], at[BARREL] = p.backr, p.back
    at[CHEST], r[CHEST] = child(CHEST, BARREL), r[BARREL] @ rot(*p.bend)
    of = CHEST
    for b, q in zip((NECK, CREST, HEAD), p.neck):
        at[b], r[b] = child(b, of), r[of] @ rot(*q)
        of = b
    of = BARREL
    for b, q in zip((TAIL, TIP), p.tail):
        at[b], r[b] = child(b, of), r[of] @ rot(*q)
        of = b
    for i in range(4):
        front, s = i < 2, i % 2
        b, root = (FRONT if front else HIND) + 4 * s, CHEST if front else BARREL
        J = [q * V(1, 1 - 2 * s, 1) for q in (FORE_J if front else HIND_J)]
        r[b + 3] = rot(0, p.pitch[i])
        fet = p.hoof[i] - r[b + 3] @ HOOF
        at[b], r[b] = child(b, root), r[root] @ rot(0, -p.swing[i])
        at[b + 1] = child(b + 1, b)
        l1, l2 = np.linalg.norm(J[2] - J[1]), np.linalg.norm(J[3] - J[2])
        way = r[root] @ V(1 if front else -1, 0, 0.05)
        a, e, lack = limb(at[b + 1], fet, l1, l2, way)
        if lack > 0:                            # shoulder blade and hip give a little towards a hoof far away
            give = unit(fet - at[b + 1]) * min(lack + 0.004, 0.19 if front else 0.06)
            at[b], at[b + 1] = at[b] + give, at[b + 1] + give
            a, e, lack = limb(at[b + 1], fet, l1, l2, way)
        if warn is not None and lack > 0.015:
            warn.append(f'leg {i} short by {lack * 100:.1f} cm')
        pole = V(1 if front else -1, 0, 0)
        f = lambda d, k: frame(d, k)
        r[b + 1] = f(a - at[b + 1], r[root] @ pole) @ f(J[2] - J[1], pole).T
        r[b + 2] = f(e - a, r[root] @ pole) @ f(J[3] - J[2], pole).T
        at[b + 2], at[b + 3] = a, e
    if p.whole is not None:
        m, about, to = p.whole
        at = (at - about) @ m.T + to
        r = np.einsum('ij,bjk->bik', m, r)
    return r, at


MOVES = {}


def add(name, poses, seconds, metres=0.0, loop=True):
    m = Move(poses, seconds, metres, loop)
    m.warn = []
    m.solved = [solve(p, m.warn) for p in poses]
    MOVES.setdefault(name, []).append(m)


def leg(t, metres, duty, ahead, lift, front):
    """One hoof over a round that begins as it touches the ground: (x, z, pitch, swing) against its place at rest."""
    reach = 24 if front else 30
    if t < duty:
        x = ahead - metres * t
        k = max(0.0, (t / duty - 0.72) / 0.28)
        return x, 0.0, 34 * k * k, reach * x / 0.55
    w = (t - duty) / (1 - duty)
    x0, x1, v = ahead - metres * duty, ahead, -metres * (1 - duty)
    h = (2 * w**3 - 3 * w**2 + 1) * x0 + (w**3 - 2 * w**2 + w) * v * 0.6 + (3 * w**2 - 2 * w**3) * x1 + (w**3 - w**2) * v * 0.6
    z = lift * math.sin(math.pi * w ** 0.8) ** 1.3
    pitch = (34 + 60 * math.sin(math.pi * min(1, w * 1.3))) * (1 - float(smooth(0.35, 0.9, w))) - 8 * float(smooth(0.6, 0.95, w)) * (1 - float(smooth(0.95, 1, w)))
    return h, z, pitch, reach * h / 0.55 + 16 * math.sin(math.pi * w)


def gait(metres, duty, ahead, lift, beats, bob, n=24, neck=(0, 0, 0), nod=0.0, sway=0.0, rock=0.0, sink=0.0, hind=None):
    out = []
    for i in range(n):
        t = i / n
        p = Pose()
        for k in range(4):
            u = (t - beats[k]) % 1
            x, z, a, sw = leg(u, metres, duty, ahead if k < 2 or hind is None else hind, lift * (1 if k < 2 else 0.85), k < 2)
            p.hoof[k] = p.hoof[k] + V(x, 0, z)
            p.hoof[k][1] *= 0.86
            p.pitch[k], p.swing[k] = a, sw
        p.back = p.back + V(0, sway * S(t), bob(t) - sink)
        p.backr = rot(0, rock * S(t + 0.02), sway * 90 * S(t))
        p.bend = V(sway * 60 * S(t + 0.25), -rock * 0.4 * S(t + 0.02), 0)
        p.neck = [V(0, neck[0] + nod * S(2 * t if nod > 0 else t), 0), V(0, neck[1] + 0.5 * nod * S(2 * t + 0.1 if nod > 0 else t + 0.1), 0), V(0, neck[2] - 0.8 * nod * S(2 * t + 0.1 if nod > 0 else t + 0.1), 0)]
        p.tail = [V(3 * S(t), 0, 0), V(6 * S(t - 0.15), 0, 0)]
        out.append(p)
    return out


add('HorseWalk', gait(1.75, 0.62, 0.52, 0.10, (0.25, 0.75, 0.0, 0.5), lambda t: 0.010 * K(2 * t), neck=(8, 4, 2), nod=4.0, sway=0.022, sink=0.045), 1.15, 1.75)
add('HorseWalk', gait(1.75, 0.62, 0.52, 0.09, (0.25, 0.75, 0.0, 0.5), lambda t: 0.010 * K(2 * t), neck=(22, 10, -6), nod=5.0, sway=0.026, sink=0.045), 1.20, 1.75)
a = gait(1.60, 0.66, 0.46, 0.09, (0.25, 0.75, 0.0, 0.5), lambda t: 0.008 * K(2 * t), neck=(26, 6, 2), nod=6.0, sway=0.020, sink=0.065, hind=0.40)
for p in a:                                     # leans into the collar
    p.back = p.back + V(0.05, 0, 0)
add('HorsePull', a, 1.25, 1.60)
add('HorseTrot', gait(2.60, 0.38, 0.46, 0.20, (0.0, 0.5, 0.5, 0.0), lambda t: -0.030 * K(2 * (t - 0.19)), neck=(2, 6, 8), nod=1.5, sway=0.008, sink=0.030), 0.72, 2.60)
add('HorseGallop', gait(4.60, 0.215, 0.50, 0.30, (0.52, 0.40, 0.12, 0.0), lambda t: 0.055 * K(t - 0.88), neck=(26, -6, -8), nod=-7.0, rock=6.5, sink=0.035), 0.46, 4.60)


def standing(t, low=0.0, turn=0.0, rest=None, seed=0.0):
    p = Pose()
    b = 0.004 * S(3 * t)
    p.back = p.back + V(0, 0.012 * S(t), b)
    p.neck = [V(turn * 0.4, 10 + 34 * low + 2 * S(t), 0), V(turn * 0.4, 4 + 22 * low + 2 * S(t + 0.1), 0), V(turn * 0.3, 4 - 12 * low, 0)]
    flick = math.exp(-((t - 0.62) / 0.05) ** 2) - math.exp(-((t - 0.72) / 0.05) ** 2)
    p.tail = [V(16 * flick, 0, 0), V(26 * flick, 0, 0)]
    if rest is not None:                        # one hind foot tipped on its toe, the hip let down
        p.hoof[rest] = p.hoof[rest] + V(0.10, 0, 0.0)
        p.pitch[rest], p.swing[rest] = 38, 10
        p.hoof[rest][2] = 0.02
        p.backr = rot(0, 1.0, 2.5 * (1 if rest == 3 else -1))
        p.back[2] -= 0.012
    return p


N = 24
add('HorseStand', [standing(i / N, 0.10, 14 * S(i / N)) for i in range(N)], 8.0)
add('HorseStand', [standing(i / N, 0.75, 0, rest=2) for i in range(N)], 9.0)
add('HorseStand', [standing(i / N, 0.35, -34 * float(smooth(0.2, 0.35, i / N) * smooth(0.8, 0.65, i / N)), rest=3) for i in range(N)], 10.0)


def grazing(t):
    p = Pose()
    p.back = p.back + V(0.02, 0.01 * S(t), -0.035)
    p.backr = rot(0, 3)
    p.bend = V(0, 5, 0)
    x = 6 * S(t)
    p.neck = [V(x, 66 + 1.5 * S(5 * t), 0), V(x, 26, 0), V(x, -34 + 3 * S(5 * t), 0)]
    p.hoof[0], p.hoof[1] = p.hoof[0] + V(0.20, 0, 0), p.hoof[1] + V(-0.12, 0, 0)
    p.swing = [8, -5, 0, 0]
    p.tail = [V(8 * S(3 * t), 0, 0), V(14 * S(3 * t - 0.1), 0, 0)]
    return p


add('HorseGraze', [grazing(i / N) for i in range(N)], 7.0)


def shying(t):
    """Startled: throws the head up, sits back on its hocks with the forefeet lifted, comes down and stands tense."""
    p = standing(t, 0.05)
    a = float(smooth(0.02, 0.16, t) * smooth(0.52, 0.30, t))
    b = float(smooth(0.10, 0.24, t) * smooth(0.48, 0.34, t))        # the forefeet off the ground
    c = float(smooth(0.0, 0.10, t) * smooth(1.0, 0.75, t))
    p.back = p.back + V(-0.16 * a, 0.03 * a, -0.07 * a)
    p.backr = rot(6 * a, -13 * b, 0)
    p.bend = V(8 * a, -4 * b, 0)
    p.neck = [V(10 * c, 8 - 26 * c, 0), V(8 * c, 4 - 12 * c, 0), V(6 * c, 4 + 22 * c, 0)]
    for k in (0, 1):
        p.hoof[k] = p.hoof[k] + V(-0.10 * a + 0.05 * b, 0.05 * a, (0.26 - 0.08 * k) * b)
        p.pitch[k], p.swing[k] = (55 - 14 * k) * b, 20 * b
    p.tail = [V(12 * c, -14 * c, 0), V(18 * c, -10 * c, 0)]
    return p


add('HorseShy', [shying(i / (N - 1)) for i in range(N)], 1.9, loop=False)


def shaking(t):
    """Shakes head and neck, then blows out."""
    p = standing(t, 0.30)
    a = float(smooth(0.05, 0.18, t) * smooth(0.62, 0.48, t))
    w = S(7 * t) * a
    p.neck = [V(5 * w, 20 + 6 * a, 12 * w), V(6 * w, 10, 20 * w), V(-4 * w, 2 + 10 * float(smooth(0.60, 0.72, t) * smooth(0.95, 0.82, t)), 24 * w)]
    return p


add('HorseShake', [shaking(i / 31) for i in range(32)], 2.6, loop=False)


def pawing(t):
    """Scrapes the ground with the right forefoot, twice, impatient."""
    p = standing(t, 0.22)
    u = (2 * t) % 1
    k = float(smooth(0.0, 0.08, t) * smooth(1.0, 0.92, t))
    up = math.sin(math.pi * min(1.0, u / 0.45)) if u < 0.45 else 0.0
    x = 0.24 * float(smooth(0.0, 0.45, u)) if u < 0.45 else 0.24 - 0.40 * float(smooth(0.45, 0.80, u)) if u < 0.80 else -0.16 + 0.16 * float(smooth(0.80, 1.0, u))
    p.hoof[1] = p.hoof[1] + V(x * k, 0, (0.20 * up + (0.05 * math.sin(math.pi * (u - 0.80) / 0.20) if u > 0.80 else 0)) * k)
    p.pitch[1], p.swing[1] = (50 * up + (24 if 0.45 < u < 0.8 else 0)) * k, (20 * up + 24 * x) * k
    p.back = p.back + V(0, 0.022 * k, 0)
    p.neck[0] = p.neck[0] + V(0, 5 * S(2 * t), 0)
    return p


add('HorsePaw', [pawing(i / 32) for i in range(32)], 2.8)


def feeding(t):
    """Eats from a manger, a nosebag held up or hay on a wagon: the muzzle at about 0.95 m."""
    p = standing(t, 0.0)
    p.neck = [V(4 * S(t), 44 + 2 * S(6 * t), 0), V(3 * S(t), 16, 0), V(2 * S(t), -10 + 4 * S(6 * t), 0)]
    return p


add('HorseFeed', [feeding(i / N) for i in range(N)], 5.0)


def falling(t):
    """The forehand gives way, then it goes over on its side and lies still, the legs away from it, the neck stretched out."""
    p = Pose()
    a, b, c = float(smooth(0, 0.35, t)), float(smooth(0.25, 0.68, t)) ** 1.3, float(smooth(0.55, 0.85, t))
    p.back = p.back + V(0.10 * a, 0, -0.16 * a)
    p.backr = rot(0, 10 * a * (1 - b))
    p.bend = V(0, 10 * a * (1 - b), 0)
    p.neck = [V(0, 34 * a * (1 - 0.65 * c), 0), V(0, 14 * a * (1 - c), 0), V(0, 10 * a - 14 * c, 0)]
    for k, (x, z, sw) in enumerate([(0.16, 0.10, 14), (-0.26, 0.22, -6), (0.10, 0.06, 8), (-0.16, 0.12, -8)]):
        p.hoof[k] = p.hoof[k] + V(x * (a * 0.6 + 0.4 * c), 0, z * a)
        p.pitch[k], p.swing[k] = 40 * a, sw * a
    p.tail = [V(0, -10 * a, 0), V(0, -10 * a, 0)]
    g = 86 * b
    m = rot(0, 0, g)
    p.whole = (m, V(0, -0.20 * b, 0.0), V(0, -0.20 * b - 0.75 * b, 0.285 * b))
    return p


add('HorseFall', [falling(i / (N - 1)) for i in range(N)], 1.6, loop=False)


import cattle                                   # noqa: E402  cows, on the same skeleton
LOOKS.update(cattle.LOOKS)
import mule                                     # noqa: E402  mules, led and laden
LOOKS.update(mule.LOOKS)
import yard                                     # noqa: E402  a dog on the same skeleton; geese and hens on their own
SIZE = {**cattle.SIZE, **mule.SIZE, **yard.SIZE}
