"""Small beasts of a farm: a dog on the horse's skeleton, geese and hens on one of their own. Shapes and sizes from general knowledge: a yard dog of 0.55 m, a goose standing 0.75 m high, a hen 0.42 m."""
import math
import numpy as np
from kit import Mesh, V, unit, smooth, ring, loft, path, tube, srgb, TAU
from paint import C
from skel import rot
import horse as h
from horse import X, Y, Z, BARREL, CHEST, NECK, CREST, HEAD, TAIL, TIP, FRONT, HIND, FORE_J, HIND_J, body_w, leg_w
from moves import Move, S, K

SIZE = {'Dog': 0.37, 'Goose': 1.0, 'Hen': 0.62}


# ---- The dog ----
DOG_BODY = [(-0.86, 1.32, 1.06, 0.080), (-0.76, 1.47, 0.88, 0.200), (-0.45, 1.53, 0.83, 0.235), (-0.10, 1.53, 0.76, 0.255), (0.25, 1.56, 0.68, 0.275), (0.52, 1.58, 0.70, 0.260), (0.70, 1.48, 0.80, 0.200), (0.80, 1.30, 0.95, 0.100)]
D_NECK = [(V(0.36, 0, 1.56), V(0.80, 0, 1.05), 0.225), (V(0.66, 0, 1.86), V(1.00, 0, 1.44), 0.195), (V(0.92, 0, 2.09), V(1.16, 0, 1.70), 0.175)]


def dog(q, coat, under, ears='up'):
    m = Mesh()
    m.kind = 'horse'
    ch = lambda n: C[n] if q <= 1 else C['plain']
    n = (10, 7, 5, 3)[q]
    rows = [DOG_BODY[k] for k in {0: range(8), 1: (0, 2, 4, 6, 7), 2: (1, 4, 6), 3: (1, 6)}[q]]
    loft(m, [ring(V(x, 0, (a + b) / 2), Z, Y, (a - b) / 2, w, n, start=math.pi) for x, a, b, w in rows], ch('coat'), coat, body_w, (q < 3, q < 3), crease=70)
    pick = {0: (0, 1, 2), 1: (0, 2), 2: (0, 2), 3: (0, 2)}[q]
    ws = [(CHEST, NECK, 0.65), (NECK, CREST, 0.5), (CREST, HEAD, 0.15)]
    loft(m, [ring((D_NECK[k][0] + D_NECK[k][1]) / 2, unit(D_NECK[k][0] - D_NECK[k][1]), Y, np.linalg.norm(D_NECK[k][0] - D_NECK[k][1]) / 2, D_NECK[k][2], n, start=math.pi) for k in pick], ch('coat'), coat, [ws[k] for k in pick], (False, True))
    at, d, up = V(1.06, 0, 1.96), unit(V(0.92, 0, -0.40)), unit(V(0.40, 0, 0.92))
    head = [(-0.10, 0.12, 0.13, 0.0), (0.04, 0.185, 0.185, 0.0), (0.20, 0.155, 0.150, -0.015), (0.27, 0.105, 0.098, -0.045), (0.46, 0.080, 0.074, -0.060), (0.52, 0.042, 0.048, -0.050)]
    head = [head[k] for k in {0: range(6), 1: (0, 1, 3, 5), 2: (1, 4), 3: (1, 5)}[q]]
    if q == 3:
        head = head[:0]
    head and loft(m, [ring(at + d * x + up * o, up, Y, a, b, n, start=math.pi) for x, a, b, o in head], ch('horsehead'), coat, (HEAD, HEAD, 1), (True, True), vs=[(x + 0.1) / 0.65 for x, *_ in head])
    if q <= 1:
        for s in (1, -1):
            e = at + up * 0.10 + V(0, s * 0.085, 0)
            tip = e + (V(0.0, s * 0.03, 0.17) if ears == 'up' else V(0.05, s * 0.085, -0.10))
            path(m, [e - V(0, 0, 0.02), (e + tip) / 2 + V(0, s * 0.015, 0.01), tip], [(0.055, 0.020), (0.045, 0.014), (0.008, 0.004)], 4 if q == 0 else 3, C['cloth'], coat * 0.75, (HEAD, HEAD, 1), up=X)
    if q <= 2:                                  # the tail, carried in a bow
        pts = [V(-0.80, 0, 1.40), V(-0.98, 0, 1.46), V(-1.13, 0, 1.62), V(-1.12, 0, 1.83)]
        path(m, pts if q == 0 else pts[::3], [0.060, 0.085, 0.085, 0.020] if q == 0 else [0.06, 0.03], (6, 4, 3)[q], C['mane'] if q <= 1 else C['plain'], coat * 0.9, ([(BARREL, TAIL, 0.3), (TAIL, TAIL, 1), (TAIL, TIP, 0.5), (TIP, TIP, 1)] if q == 0 else [(BARREL, TAIL, 0.3), (TIP, TIP, 1)]), (False, True))
    n = (6, 4, 3, 3)[q]
    for front, rows, y0 in ((True, h.LEG_F, 0.155), (False, h.LEG_H, 0.155)):
        for s in (0, 1):
            g = 1 - 2 * s
            use = [rows[k] for k in ({0: (0, 1, 3, 5, 7, 9, 11), 1: (1, 4, 8, 11), 2: (1, 11), 3: (1, 11)} if front else {0: (0, 1, 3, 5, 7, 9, 12), 1: (1, 5, 9, 12), 2: (1, 5, 12), 3: (1, 12)})[q]]
            rg = [ring(V(x, g * y0, z), X, Y * g, a * (0.86 if z > 0.6 else 1.45), b * (1.15 if z > 0.6 else 1.55), n, start=math.pi) for z, x, a, b in use]
            loft(m, rg[::-1], ch('coat'), coat, [leg_w(z, front, s) for z, *_ in use][::-1], (q < 3, False))
    for k in range(len(m.p)):                   # paler or darker below
        z = m.p[k][:, 2:3]
        w = smooth(0.92, 0.76, z) if len(m.p[k]) > 6 else z * 0
        m.tint[k] = np.array(m.tint[k]) * (1 - w) + under * w
    return m


def standing(t):
    p = h.standing(t, 0.0, 26 * S(t))
    p.neck = [V(10 * S(t), 26 + 2 * S(3 * t), 0), V(8 * S(t), 6, 0), V(10 * S(t), -24, 4 * S(2 * t))]
    p.tail = [V(18 * S(8 * t), 0, 0), V(22 * S(8 * t - 0.1), 0, 0)]
    return p


def lying(t):
    p = standing(t)
    p.back = V(-0.20, 0, 0.56 + 0.012 * S(5 * t))
    p.hoof = [V(0.80, 0.17, 0.05), V(0.80, -0.17, 0.05), V(-0.10, 0.34, 0.03), V(-0.14, -0.30, 0.03)]
    p.pitch, p.swing = [-70, -70, -72, -72], [6, 6, 16, 16]
    p.tail = [V(10, -60, 0), V(20, -20, 0)]
    return p


def trot():
    a = h.gait(2.2, 0.42, 0.44, 0.16, (0.0, 0.5, 0.5, 0.0), lambda t: -0.022 * K(2 * (t - 0.19)), sway=0.008, sink=0.04)
    for i, p in enumerate(a):
        p.neck = [V(0, 38, 0), V(0, 4, 0), V(0, -34, 0)]
        p.tail = [V(12 * S(i / 12), 0, 0), V(12 * S(i / 12 - 0.1), 0, 0)]
    return a


h.add('DogStand', [standing(i / 24) for i in range(24)], 6.0)
h.add('DogLie', [lying(i / 24) for i in range(24)], 6.0)
h.add('DogTrot', trot(), 0.62, 2.2)
BROWN, GREY, BLACK, TAN, PALE = srgb('#5c4632') / 0.8, srgb('#57534c') / 0.8, srgb('#2b2724') / 0.8, srgb('#86694a') / 0.8, srgb('#a89d8a') / 0.8
h.LOOKS['Dog'] = [lambda q: dog(q, BROWN, TAN), lambda q: dog(q, BLACK, TAN, 'down'), lambda q: dog(q, GREY, PALE), lambda q: dog(q, TAN, PALE, 'down')]


# ---- Geese and hens ----
BONES = ['body', 'neck', 'head', 'leg.L', 'foot.L', 'leg.R', 'foot.R', 'wing.L', 'wing.R', 'tail']
PARENT = [-1, 0, 1, 0, 3, 0, 5, 0, 0, 0]
BODY, B_NECK, B_HEAD, LEG, WING, B_TAIL = 0, 1, 2, 3, 7, 9
JOINT = np.array([V(0, 0, 0.36), V(0.19, 0, 0.41), V(0.26, 0, 0.70), V(0.01, 0.075, 0.26), V(0.01, 0.075, 0.045), V(0.01, -0.075, 0.26), V(0.01, -0.075, 0.045), V(0.13, 0.11, 0.43), V(0.13, -0.11, 0.43), V(-0.24, 0, 0.40)])
TAILS = {i: V(0.05, 0, 0) for i in range(len(BONES))}
LONG = JOINT[LEG][2] - JOINT[LEG + 1][2]


def bird(q, body, wings, bill, legs, neck=1.0, comb=None):
    """neck: 1 a goose, less for a hen, whose head sits lower; the bones stay."""
    m = Mesh()
    m.kind = 'horse'
    ch = lambda n: C[n] if q <= 1 else C['plain']
    n = (9, 6, 4, 3)[q]
    B = (BODY, BODY, 1)
    rows = [(-0.32, 0.425, 0.022, 0.040), (-0.22, 0.375, 0.090, 0.095), (-0.08, 0.315, 0.155, 0.140), (0.08, 0.31, 0.165, 0.142), (0.18, 0.355, 0.130, 0.110), (0.245, 0.410, 0.058, 0.060)]
    rows = [rows[k] for k in {0: range(6), 1: (0, 2, 4, 5), 2: (0, 2, 5), 3: (0, 5)}[q]]
    if q == 3:
        loft(m, [ring(V(0, 0, 0.36), X, Y, 0.24, 0.12, 4)], C['plain'], body, B, (True, True), tips=(V(0, 0, 0.24), V(0, 0, 0.50)))
        tube(m, V(0.18, 0, 0.42), V(0.27, 0, 0.42 + 0.34 * neck), 0.03, 0.03, 3, C['plain'], body, (B_NECK, B_NECK, 1))
        return m
    loft(m, [ring(V(x, 0, z), Z, Y, a, b, n, start=math.pi) for x, z, a, b in rows], ch('coat'), body, [(BODY, B_TAIL, float(smooth(-0.32, -0.18, r[0]))) for r in rows], (True, True))
    top = 0.41 + 0.32 * neck
    pts = [V(0.17, 0, 0.42), V(0.235, 0, 0.41 + 0.16 * neck), V(0.245, 0, top - 0.02), V(0.275, 0, top + 0.012)]
    rr = [0.062, 0.030 if neck == 1 else 0.045, 0.026 if neck == 1 else 0.034, 0.034]
    ww = [(BODY, B_NECK, 0.5), (B_NECK, B_NECK, 1), (B_NECK, B_HEAD, 0.4), (B_HEAD, B_HEAD, 1)]
    pick = range(4) if q == 0 else (0, 1, 3)
    path(m, [pts[k] for k in pick], [rr[k] for k in pick], (7, 5, 3)[q], ch('coat'), body, [ww[k] for k in pick], (False, True))
    H = (B_HEAD, B_HEAD, 1)
    m.kind = 'leather'
    path(m, [V(0.285, 0, top + 0.012), V(0.325, 0, top + 0.002), V(0.365 if neck == 1 else 0.335, 0, top - 0.010)], [(0.020, 0.017), (0.015, 0.014), (0.006, 0.010)], 4 if q == 0 else 3, C['plain'], bill, H)
    if comb is not None and q <= 1:
        path(m, [V(0.245, 0, top + 0.035), V(0.270, 0, top + 0.060), V(0.300, 0, top + 0.040)], [(0.005, 0.012), (0.006, 0.020), (0.004, 0.008)], 4 if q == 0 else 3, C['plain'], comb, H)
    m.kind = 'horse'
    for s in (0, 1):
        g = 1 - 2 * s
        if q <= 1:                              # the folded wing
            loft(m, [ring(V(x, g * y, z), Z, Y, a, 0.020, 6 if q == 0 else 4) for x, y, z, a in ((0.14, 0.112, 0.405, 0.055), (0.0, 0.130, 0.395, 0.085), (-0.16, 0.100, 0.415, 0.060), (-0.28, 0.045, 0.440, 0.018))], C['mane'], wings, (WING + s, BODY, 0.85), (True, True))
        lg, ft = LEG + 2 * s, LEG + 1 + 2 * s
        m.kind = 'leather'
        tube(m, V(0.01, g * 0.075, 0.27), V(0.01, g * 0.075, 0.03), 0.016, 0.010, 4 if q == 0 else 3, C['plain'], legs, (lg, lg, 1))
        if q <= 1:
            P = [V(-0.02, g * 0.075, 0.012), V(0.085, g * 0.115, 0.006), V(0.095, g * 0.075, 0.006), V(0.085, g * 0.035, 0.006), V(0.02, g * 0.075, 0.030)]
            f = [(0, 4, 1), (1, 4, 2), (2, 4, 3), (3, 4, 0)]
            if np.cross(P[4] - P[0], P[1] - P[0])[2] < 0:
                f = [k[::-1] for k in f]
            m.add(P, C['plain'].at([0.5] * 5, [0.5] * 5), f, legs, (ft, ft, 1), 30, close=False)
        m.kind = 'horse'
    return m


class Bird:
    def __init__(self):
        self.up, self.turn = 0.0, np.eye(3)
        self.neck, self.head, self.tail = V(0, 0, 0), V(0, 0, 0), V(0, 0, 0)
        self.leg, self.lift, self.wing = [0.0, 0.0], [0.0, 0.0], [0.0, 0.0]     # degrees forward; metres; degrees out


def solve(p):
    r, at = np.zeros((10, 3, 3)), np.zeros((10, 3))
    r[:] = np.eye(3)
    child = lambda b, of: at[of] + r[of] @ (JOINT[b] - JOINT[of])
    r[BODY], at[BODY] = p.turn, JOINT[BODY] + V(0, 0, p.up)
    for b, of, q in ((B_NECK, BODY, p.neck), (B_HEAD, B_NECK, p.head), (B_TAIL, BODY, p.tail)):
        at[b], r[b] = child(b, of), r[of] @ rot(*q)
    for s in (0, 1):
        a, f = LEG + 2 * s, LEG + 1 + 2 * s
        at[a], r[a] = JOINT[a] + V(0, 0, p.up + p.lift[s]), rot(0, -p.leg[s])     # the legs stay upright while the body waddles
        at[f], r[f] = child(f, a), rot(0, 40 * min(1.0, p.lift[s] / 0.04))
        at[WING + s], r[WING + s] = child(WING + s, BODY), r[BODY] @ rot(roll=(1 - 2 * s) * p.wing[s])
    return r, at


FLOCK = {}


def add(name, f, seconds, metres=0.0, n=24):
    m = Move([f(i / n) for i in range(n)], seconds, metres)
    m.warn, m.solved = [], [solve(p) for p in m.poses]
    FLOCK.setdefault(name, []).append(m)


STEP = 0.115                                    # from the middle to the farthest reach of a foot


def pace(t):
    p = Bird()
    for s in (0, 1):
        u = (t + 0.5 * s) % 1
        x = STEP * (1 - 4 * u) if u < 0.5 else STEP * (-1 + 2 * (u - 0.5) / 0.5)
        p.leg[s] = math.degrees(math.asin(np.clip(x / LONG, -0.95, 0.95)))
        p.lift[s] = 0.045 * math.sin(math.pi * (u - 0.5) / 0.5) if u >= 0.5 else 0.0
    down = 0 if t % 1 < 0.5 else 1              # the foot that carries; the body rides over it
    p.up = -LONG * (1 - math.cos(math.radians(p.leg[down])))
    p.turn = rot(3 * S(t), 0, 5 * S(t))
    p.neck, p.head = V(-3 * S(t), 7 * S(2 * t + 0.2), -4 * S(t)), V(0, -7 * S(2 * t + 0.2), 0)
    p.tail = V(10 * S(2 * t), 0, 0)
    return p


def stand(t):
    p = Bird()
    p.neck, p.head = V(16 * S(t), 2 * S(2 * t), 0), V(30 * S(t + 0.08), 4 * S(3 * t), 0)
    p.tail = V(14 * S(9 * t) * float(smooth(0.6, 0.63, t) * smooth(0.75, 0.72, t)), 0, 0)
    return p


def peck(t):
    """At the grass or the grain: down, a few pulls, up to look about."""
    p = Bird()
    k = float(smooth(0.05, 0.16, t) * smooth(0.92, 0.80, t))
    j = 9 * S(7 * t) * k
    p.turn = rot(0, 16 * k)
    p.neck, p.head = V(8 * S(2 * t) * k + 18 * S(t) * (1 - k), 112 * k + j, 0), V(20 * S(t) * (1 - k), -34 * k + j, 0)
    return p


def flap(t):
    """Stretches up and beats its wings."""
    p = Bird()
    k = float(smooth(0.0, 0.12, t) * smooth(1.0, 0.86, t))
    p.turn = rot(0, -26 * k)
    p.neck, p.head = V(0, 14 * k, 0), V(0, 10 * k, 0)
    p.wing = [k * (62 + 44 * S(9 * t))] * 2
    return p


add('BirdWalk', pace, 0.80, 4 * STEP)
add('BirdStand', stand, 6.0)
add('BirdPeck', peck, 4.5)
add('BirdFlap', flap, 2.4)
ORANGE, YELLOW, RED = srgb('#b8763a') / 0.85, srgb('#b09a56') / 0.85, srgb('#9a3a30') / 0.85
WHITE, ASH, RUST, SOOT, SPECK = srgb('#c2beb2') / 0.8, srgb('#8d8a82') / 0.8, srgb('#7c5234') / 0.8, srgb('#34302c') / 0.8, srgb('#9b9080') / 0.8
BIRDS = {'Goose': [lambda q: bird(q, WHITE, WHITE * 0.95, ORANGE, ORANGE), lambda q: bird(q, WHITE * 0.96, ASH, ORANGE, ORANGE), lambda q: bird(q, ASH, ASH * 0.75, ORANGE, ORANGE)],
         'Hen': [lambda q: bird(q, RUST, RUST * 0.8, YELLOW, YELLOW, 0.42, RED), lambda q: bird(q, WHITE, SPECK, YELLOW, YELLOW, 0.42, RED), lambda q: bird(q, SOOT, SOOT * 0.9, YELLOW, YELLOW, 0.42, RED), lambda q: bird(q, SPECK, RUST, YELLOW, YELLOW, 0.42, RED)]}
