"""Helmets, caps and what hangs on belts and backs. Things to hang are built at the origin: x out of the body, y along the belt to the left, z up."""
import math
import numpy as np
from kit import Mesh, V, unit, smooth, ring, loft, path, tube, box, ribbon, srgb, TAU
from paint import C
from skel import *
from body import X, Y, Z, surf, torso_w, hang, torso_ring, around

ON = (HEAD, HEAD, 1)
B = (HIPS, HIPS, 1)


def shell(m, q, tint, top, rim, step=None, crown=0.62, n=None, inside=True, centre=0.012, chart='helmet', kind='helmet', brow=0.0):
    """A helmet: `rim` and `step` give for the angle from the front (radius ahead or behind, half width, height) as functions; the dome goes from the step to the top."""
    m.kind = kind
    n = n or (14 if q == 0 else 8 if q == 1 else 5 if q == 2 else 4)
    ph = np.arange(n) * TAU / n + (0 if q != 3 else math.pi / 4)
    def curve(f, grow=0.0, lift=0.0):
        return np.array([V(centre, 0, 0) + V(f(a)[0] * math.cos(a), f(a)[1] * math.sin(a), f(a)[2] + lift) + grow * V(math.cos(a), math.sin(a), 0) for a in ph])
    r = curve(rim)
    s = curve(step) if step else r
    rings, vs = [], []
    if inside and q == 0:
        d = curve(rim, -0.018, 0.022)
        rings.append(d), vs.append(0.02)
    rings.append(r), vs.append(0.12)
    if step and q <= 1:
        rings.append(s), vs.append(0.34)
    base = s if step and q <= 1 else r
    levels = {0: (0.36, 0.68, 0.90), 1: (0.45, 0.84), 2: (0.62,), 3: ()}[q]
    tip = V(centre - 0.004, 0, top)
    for t in levels:
        k = math.cos(math.asin(t)) ** crown
        c = V(centre - 0.004 * t, 0, 0)
        rg = c + (base - V(centre, 0, 0)) * V(k, k, 0)
        rg[:, 2] = base[:, 2] + (top - base[:, 2]) * t
        rings.append(rg), vs.append(0.34 + 0.62 * t)
    if len(rings) == 1:                         # from afar a cone, a little higher so that it looks as big as the dome
        rings, tip = [(rings[0] - V(centre, 0, 0)) * V(0.92, 0.92, 1) + V(centre, 0, 0.0)], tip + V(0, 0, 0.012)
    ch = C[chart] if q <= 1 else C['plain']
    loft(m, rings, ch, tint if q <= 1 else tint * 0.85, ON, (False, True), vs=vs, crease=48, close=False, tips=(None, tip))
    p, f = np.concatenate(m.p), m.f[-1]         # not a closed thing: make sure that the dome faces up
    if np.cross(p[f[-1, 1]] - p[f[-1, 0]], p[f[-1, 2]] - p[f[-1, 0]])[2] < 0:
        m.f[-1] = f[:, ::-1]


def bump(a, middle, wide):
    d = math.remainder(a - middle, TAU)
    return math.exp(-(d / wide) ** 2)


def stahlhelm(m, q, tint):
    """M35: 285 by 235 by 155 mm (Deutsches Historisches Museum and Berlin museum-digital: 280-320 long, 225-240 wide, 150-155 high)."""
    def rim(a):
        f = max(0.0, math.cos(a))
        side = abs(math.sin(a))
        return (0.146 if math.cos(a) > 0 else 0.144, 0.1175, 1.652 + 0.050 * f ** 1.6 - 0.004 * side + 0.004 * max(0.0, -math.cos(a)))
    def step(a):
        f = max(0.0, math.cos(a))
        return (0.120 if math.cos(a) > 0 else 0.124, 0.101, 1.700 + 0.018 * f ** 1.6)
    shell(m, q, tint, 1.808, rim, step, 0.70)


HELMETS = {'stahlhelm': stahlhelm}


# ---- On the belt ----
def three_pouches(q, leather):
    m = Mesh()
    m.kind = 'leather'
    if q == 0:
        for k in (-1, 0, 1):
            box(m, V(0.0, k * 0.054 - 0.025, -0.052), V(0.036, k * 0.054 + 0.025, 0.036), C['pouch'], leather, B, taper=(0.88, 1), skip='b')
    else:
        box(m, V(0.0, -0.08, -0.052), V(0.036, 0.08, 0.036), C['pouch'], leather, B, skip='bd')
    return m


def bread_bag(q, tint):
    m = Mesh()
    m.kind = 'gear'
    if q == 0:
        pts = [(0.0, 0.10, 0.0), (0.050, 0.118, -0.10), (0.050, 0.112, -0.215), (0.012, 0.09, -0.245)]
        r = [ring(V(x / 2, 0, z), X, Y, x / 2 + 0.004, w, 6, power=3.5, start=math.pi) for x, w, z in pts]
        loft(m, r[::-1], C['bag'], tint, B, (True, True), vs=[0, 0.15, 0.6, 1])
    else:
        box(m, V(0, -0.11, -0.24), V(0.05, 0.11, 0), C['bag'], tint, B, skip='b')
    return m


def canteen(q, felt, cup=srgb('#23221f')):
    m = Mesh()
    m.kind = 'gear'
    n = 7 if q == 0 else 4
    pts = [(-0.17, 0.026, 0.050), (-0.140, 0.036, 0.068), (-0.06, 0.036, 0.066), (-0.025, 0.020, 0.030)]
    pts = pts if q == 0 else pts[::3]
    loft(m, [ring(V(0.036, 0, z), X, Y, a, b, n) for z, a, b in pts], C['cloth'], felt, B, (True, True))
    m.kind = 'leather'
    if q == 0:
        loft(m, [ring(V(0.036, 0, z), X, Y, a, b, 7) for z, a, b in ((-0.050, 0.034, 0.055), (0.012, 0.030, 0.048))], C['steel'], cup, B, (False, True))
        ribbon(m, [V(0.074, 0, 0.0), V(0.078, 0, -0.07), V(0.070, 0, -0.16)], [X, X, X], 0.016, C['strap'], srgb('#2a211a'), B, 0.003, sides=False)
    return m


def gas_tin(q, tint):
    """Tragbüchse 38: a fluted tin 275 mm long, 122 mm across (measures after collectors' descriptions: a guess within a centimetre). Along y."""
    m = Mesh()
    m.kind = 'helmet'
    n = 10 if q == 0 else 5
    rows = [(-0.1375, 0.060), (0.076, 0.060), (0.077, 0.065), (0.1375, 0.063)] if q == 0 else [(-0.1375, 0.062), (0.1375, 0.064)]
    loft(m, [ring(V(0, y, 0), X, Z, r, r, n) for y, r in rows], C['tin'], tint, B, (True, True), vs=[(y + 0.1375) / 0.275 for y, _ in rows], crease=40)
    return m


def spade(q, leather, wood):
    """The short spade in its case, with the bayonet strapped to it: 45 cm hanging down the left hip."""
    m = Mesh()
    m.kind = 'leather'
    box(m, V(0.0, -0.075, -0.20), V(0.022, 0.075, 0.0), C['pouch'], leather, B, skip='b')
    if q == 0:
        m.kind = 'wood'
        tube(m, V(0.018, 0.0, -0.20), V(0.018, 0.0, -0.47), 0.015, 0.018, 4, C['wood'], wood, B)
        m.kind = 'steel'
        path(m, [V(0.034, -0.03, 0.03), V(0.032, -0.028, -0.30)], [(0.014, 0.010), (0.010, 0.007)], 4, C['steel'], srgb('#2c2d2e'), B)
        m.kind = 'wood'
        path(m, [V(0.036, -0.03, 0.125), V(0.036, -0.03, 0.035)], [(0.014, 0.010), (0.012, 0.009)], 4, C['wood'], srgb('#4b3324'), B)
    return m


def mess_tin(q, tint):
    m = Mesh()
    m.kind = 'helmet'
    n = 8 if q == 0 else 4
    rows = [(-0.085, 0.037, 0.070), (0.015, 0.040, 0.074), (0.016, 0.044, 0.079), (0.068, 0.041, 0.074)] if q == 0 else [(-0.085, 0.040, 0.074), (0.068, 0.042, 0.076)]
    loft(m, [ring(V(0.038, 0, z), X, Y, a, b, n, power=2.6) for z, a, b in rows], C['helmet'].part(0, 1, 0.3, 1), tint, B, (True, True), crease=40)
    return m


def roll(q, length, r, tint, straps=None, chart='canvas'):
    """A rolled coat or shelter cloth, along y."""
    m = Mesh()
    m.kind = 'gear'
    n = 8 if q == 0 else 4
    ys = [-1, -0.95, 0.95, 1] if q == 0 else [-1, 1]
    loft(m, [ring(V(r * 0.95, y * length / 2, -0.012 * y * y), X, Z, r * (0.72 if abs(y) == 1 and q == 0 else 1), r * (0.72 if abs(y) == 1 and q == 0 else 1), n) for y in ys], C[chart], tint, B, (q < 2, q < 2))
    if straps is not None and q == 0:
        m.kind = 'leather'
        for y in (-0.55, 0.55):
            loft(m, [ring(V(r * 0.95, y * length / 2 + d, -0.012 * y * y), X, Z, r * 1.08, r * 1.08, 5) for d in (-0.009, 0.009)], C['strap'].part(0, 1, 0, 0.1), straps, B, (False, False), close=True)
    return m


def y_straps(m, q, leather, wide=0.026):
    """Belt suspenders: from the pouches over the shoulders to a ring between the shoulder blades and down to the belt."""
    if q > 0:
        return
    m.kind = 'leather'
    for s in (1, -1):
        line = [(28, 1.075), (30, 1.18), (31, 1.28), (30, 1.37), (31, 1.425)]
        pts = [surf(s * a, z, 0.006) for a, z in line]
        over = [(V(0.03, s * 0.098, 1.480), V(0.2, 0, 1)), (V(-0.03, s * 0.094, 1.4865), V(-0.1, 0, 1)), (V(-0.090, s * 0.076, 1.462), V(-0.6, 0, 0.8))]
        back = [surf(s * a, z, 0.006) for a, z in ((158, 1.40), (166, 1.33), (175, 1.26))]
        pts = pts + over + back
        ribbon(m, [p for p, _ in pts], [n for _, n in pts], wide, C['strap'], leather, (0, 0, 1), 0.004, sides=False)
        k = len(pts) * 2                        # each point moves with the cloth under it
        for i in range(k):
            w = torso_w(m.p[-1][i] * V(1, 1, 1))
            m.b0[-k + i], m.b1[-k + i], m.w[-k + i] = w
    pts = [surf(180, z, 0.006) for z in (1.27, 1.18, 1.07)]
    ribbon(m, [p for p, _ in pts], [n for _, n in pts], wide, C['strap'], leather, (0, 0, 1), 0.004, sides=False)
    for i in range(6):
        m.b0[-6 + i], m.b1[-6 + i], m.w[-6 + i] = torso_w(m.p[-1][i])
