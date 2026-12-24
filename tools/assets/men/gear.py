"""Helmets, caps and what hangs on belts and backs. Things to hang are built at the origin: x out of the body, y along the belt to the left, z up."""
import math
import numpy as np
from kit import Mesh, V, unit, smooth, ring, loft, path, tube, box, ribbon, srgb, TAU
from paint import C
from skel import *
import body as body_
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
        rings, tip = [(rings[0] - V(centre, 0, 0)) * V(1.0, 1.0, 1) + V(centre, 0, 0.0)], tip + V(0, 0, 0.012)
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
        over = [(V(0.083, s * 0.090, 1.452), V(0.7, s * 0.2, 0.7)), (V(0.03, s * 0.098, 1.484), V(0.2, 0, 1)), (V(-0.03, s * 0.094, 1.4865), V(-0.1, 0, 1)), (V(-0.090, s * 0.076, 1.462), V(-0.6, 0, 0.8))]
        back = [surf(s * a, z, 0.006) for a, z in ((158, 1.40), (166, 1.33), (175, 1.26))]
        pts = pts + [(p + unit(n) * body_.THICK, n) for p, n in over] + back
        ribbon(m, [p for p, _ in pts], [n for _, n in pts], wide, C['strap'], leather, (0, 0, 1), 0.004, sides=False)
        k = len(pts) * 2                        # each point moves with the cloth under it
        for i in range(k):
            w = torso_w(m.p[-1][i] * V(1, 1, 1))
            m.b0[-k + i], m.b1[-k + i], m.w[-k + i] = w
    pts = [surf(180, z, 0.006) for z in (1.27, 1.18, 1.07)]
    ribbon(m, [p for p, _ in pts], [n for _, n in pts], wide, C['strap'], leather, (0, 0, 1), 0.004, sides=False)
    for i in range(6):
        m.b0[-6 + i], m.b1[-6 + i], m.w[-6 + i] = torso_w(m.p[-1][i])


# ---- Other helmets ----  sizes after photographs with a head of known size (guesses within a centimetre), shapes from the usual descriptions
def comb(m, q, tint, x0, x1, z0, zt, high, wide=0.010):
    """The crest along the top of a helmet: from x0 behind to x1 in front."""
    if q > 1:
        return
    n = 6 if q == 0 else 3
    pts = []
    for i in range(n + 1):
        k = i / n
        pts.append(V(x0 + (x1 - x0) * k, 0, z0 + (zt - z0) * math.sin(math.pi * (0.10 + 0.80 * k)) ** 0.75 + high * 0.35))
    m.kind = 'helmet'
    path(m, pts, [(wide * 0.7, high * 0.45)] + [(wide, high)] * (n - 1) + [(wide * 0.7, high * 0.45)], 4, C['helmet'].part(0, 1, 0.4, 0.9), tint * 0.95, ON)


def wz31(m, q, tint):
    """Polish wz. 31: a deep smooth bowl with a slight peak and a slight skirt (Wikipedia); rough khaki paint. No measures found: the size is a guess."""
    def rim(a):
        f, b = max(0.0, math.cos(a)), max(0.0, -math.cos(a))
        return (0.142 if f else 0.146, 0.1165, 1.658 + 0.040 * f ** 1.3 - 0.006 * b)
    def step(a):
        return (0.128 if math.cos(a) > 0 else 0.131, 0.1065, rim(a)[2] + 0.030)
    shell(m, q, tint, 1.812, rim, step, 0.60, chart='rough')


def adrian(m, q, tint, plate=None):
    """Adrian: a bowl, a separate brim that slopes before and behind, and a crest. A seller gives one of 1926 as 32 by 23.5 by 16.5 cm (Proantic); this one is 31.8 by 23.8."""
    def rim(a):
        f, b = max(0.0, math.cos(a)), max(0.0, -math.cos(a))
        return (0.160 if f else 0.158, 0.119, 1.682 - 0.006 * f - 0.016 * b)
    def step(a):
        return (0.117 if math.cos(a) > 0 else 0.123, 0.099, 1.700)
    shell(m, q, tint, 1.806, rim, step, 0.66)
    comb(m, q, tint, -0.105, 0.085, 1.715, 1.803, 0.020)
    if plate is not None and q == 0:            # the badge in front, without its drawing
        m.kind = 'helmet'
        box(m, V(-0.004, -0.017, -0.019), V(0.003, 0.017, 0.019), C['plain'], plate, ON, r=rot(pitch=-22), t=V(0.1225, 0, 1.732), taper=(1, 0.7), skip='bd')


def ssh36(m, q, tint):
    """SSh-36: flares over the ears, a broad front rim and a small comb on top (shape: Plastic Soldier Review). 270 by 255 by 145 mm: the only figure found, from a seller
    of models who measured museum photographs, so weak."""
    def rim(a):
        c, s = math.cos(a), abs(math.sin(a))
        return (0.139 if c > 0 else 0.133, 0.1285, 1.704 - 0.042 * s ** 1.5 - 0.036 * max(0.0, -c) ** 1.3)
    def step(a):
        return (0.116 if math.cos(a) > 0 else 0.121, 0.100, 1.714)
    shell(m, q, tint, 1.808, rim, step, 0.70)
    comb(m, q, tint, -0.055, 0.050, 1.770, 1.806, 0.013)


def mk1(m, q, tint):
    """British Mk I / II: a shallow bowl with a wide flat brim, about 305 by 292 mm."""
    def rim(a):
        return (0.152, 0.146, 1.716 - 0.012 * abs(math.sin(a)) - 0.004 * max(0, -math.cos(a)))
    def step(a):
        return (0.108, 0.101, 1.736)
    shell(m, q, tint, 1.812, rim, step, 0.62)


def m27(m, q, tint):
    """The Dutch-made helmet of the Romanians: a high bowl whose rim flares out all round, deepest over the nape (from memory)."""
    def rim(a):
        f, b = max(0.0, math.cos(a)), max(0.0, -math.cos(a))
        return (0.150 if f else 0.156, 0.126, 1.660 + 0.040 * f ** 1.4 - 0.014 * b)
    def step(a):
        return (0.122 if math.cos(a) > 0 else 0.126, 0.101, 1.706)
    shell(m, q, tint, 1.816, rim, step, 0.62)


def m33(m, q, tint):
    """The Italian helmet of 1933: smooth and round, a small peak, a little flare behind (from memory)."""
    def rim(a):
        f, b = max(0.0, math.cos(a)), max(0.0, -math.cos(a))
        return (0.137 if f else 0.137, 0.1085, 1.678 + 0.020 * f ** 1.5 - 0.010 * b)
    def step(a):
        return (0.121 if math.cos(a) > 0 else 0.126, 0.101, 1.708)
    shell(m, q, tint, 1.816, rim, step, 0.56)


def vz32(m, q, tint):
    """The Czechoslovak helmet of 1932 the Slovaks kept: smooth as half an egg shell, almost without a rim (shape: Wikipedia, collectors; size a guess). Later in the war it
    had a blue band along the rim; whether already in September 1939 is not known to us, so it is left off."""
    def rim(a):
        f, b = max(0.0, math.cos(a)), max(0.0, -math.cos(a))
        return (0.136 if f else 0.140, 0.112, 1.664 + 0.032 * f ** 1.3 - 0.006 * b)
    def step(a):
        return (0.131 if math.cos(a) > 0 else 0.135, 0.108, rim(a)[2] + 0.034)
    shell(m, q, tint, 1.816, rim, step, 0.58)


def m18(m, q, tint):
    """The German helmets of 1916 and 1918 and the Austrian one like them, worn on into the thirties: deeper over neck and ears than that of 1935, a longer rim, the two lugs at the temples."""
    def rim(a):
        f = max(0.0, math.cos(a))
        side = abs(math.sin(a))
        return (0.160 if math.cos(a) > 0 else 0.155, 0.1240, 1.634 + 0.066 * f ** 1.5 - 0.004 * side + 0.004 * max(0.0, -math.cos(a)))
    def step(a):
        f = max(0.0, math.cos(a))
        return (0.122 if math.cos(a) > 0 else 0.127, 0.103, 1.698 + 0.020 * f ** 1.5)
    shell(m, q, tint, 1.812, rim, step, 0.74)
    if q == 0:
        m.kind = 'helmet'
        for s in (1, -1):
            tube(m, V(0.030, s * 0.100, 1.752), V(0.034, s * 0.122, 1.752), 0.010, 0.009, 6, C['helmet'].part(0, 1, 0.3, 1), tint * 0.9, ON)


def m26(m, q, tint):
    """The Spanish helmet of 1921 and 1926: a round bowl with a rim flaring out lightly all round (shape from Wikipedia, M1926 helmet; size a guess)."""
    def rim(a):
        f, b = max(0.0, math.cos(a)), max(0.0, -math.cos(a))
        return (0.152 if f else 0.152, 0.126, 1.660 + 0.030 * f ** 1.4 - 0.004 * b)
    def step(a):
        return (0.124 if math.cos(a) > 0 else 0.128, 0.104, 1.700 + 0.012 * max(0.0, math.cos(a)))
    shell(m, q, tint, 1.810, rim, step, 0.66)


def chin_strap(m, q, tint):
    """From the rim down the cheeks and under the chin."""
    if q > 0:
        return
    m.kind = 'leather'
    pts = [V(0.018, 0.092, 1.690), V(0.030, 0.0855, 1.630), V(0.050, 0.066, 1.572), V(0.072, 0.034, 1.538), V(0.078, 0.0, 1.530)]
    pts += [p * V(1, -1, 1) for p in pts[-2::-1]]
    nrm = [V(0.1, 1, 0), V(0.2, 1, -0.1), V(0.4, 0.8, -0.5), V(0.4, 0.4, -0.8), V(0.5, 0, -0.85)]
    nrm += [n * V(1, -1, 1) for n in nrm[-2::-1]]
    ribbon(m, pts, nrm, 0.015, C['strap'], tint, ON, 0.002, sides=False)


HELMETS = ('m33_plume', 'm33_feather', 'stahlhelm', 'wz31', 'adrian', 'ssh36', 'mk1', 'm27', 'm33', 'vz32', 'm18', 'm26')


# ---- Caps of services ----
def stiff_cap(m, q, tint, visor, band=None):
    """The Austrian cap: a stiff drum with a small peak, its flaps buttoned in front."""
    dome(m, q, tint, [(1.690, 0.104, 0.109, 0.084), (1.745, 0.105, 0.110, 0.085), (1.792, 0.100, 0.104, 0.081), (1.800, 0.092, 0.096, 0.074)], 1.802)
    if q == 0:
        dome(m, q, tint * 0.94, [(1.690, 0.108, 0.113, 0.088), (1.748, 0.109, 0.106, 0.089), (1.750, 0.102, 0.104, 0.082)], 1.747)
    if band is not None and q <= 1:
        dome(m, q, band, [(1.692, 0.107, 0.112, 0.087), (1.722, 0.108, 0.113, 0.088)], 1.721)
    peak(m, q, visor, 1.698, 0.042)


def sailor_cap(m, q, tint, band, ribbons=True):
    """A flat round cap without a peak; two ribbons hang behind."""
    dome(m, q, tint, [(1.700, 0.102, 0.108, 0.082), (1.734, 0.103, 0.109, 0.083), (1.762, 0.142, 0.140, 0.130), (1.778, 0.126, 0.124, 0.114)], 1.784)
    if q <= 1:
        dome(m, q, band, [(1.698, 0.104, 0.110, 0.084), (1.734, 0.105, 0.111, 0.085)], 1.733)
    if q == 0 and ribbons:
        m.kind = 'cloth'
        for s in (1, -1):
            path(m, [V(-0.104, s * 0.012, 1.705), V(-0.122, s * 0.022, 1.62), V(-0.130, s * 0.030, 1.53)], [(0.011, 0.002)] * 3, 4, C['cloth'], band, ON)


def pompom_cap(m, q, tint, band, red):
    """The French sailor's."""
    sailor_cap(m, q, tint, band, False)
    if q <= 1:
        dome(m, q, red, [(1.780, 0.022, 0.022, 0.022), (1.792, 0.024, 0.024, 0.024)], 1.804)


def tassel_cap(m, q, tint, red):
    """The Spanish side cap, its point standing up before and behind, piped, with a tassel in front."""
    dome(m, q, tint, [(1.690, 0.103, 0.108, 0.083), (1.735, 0.108, 0.112, 0.080), (1.785, 0.118, 0.116, 0.036), (1.812, 0.104, 0.098, 0.008)], 1.812)
    if q == 0:
        dome(m, q, tint * 0.93, [(1.692, 0.108, 0.113, 0.088), (1.742, 0.114, 0.116, 0.084), (1.744, 0.104, 0.106, 0.078)], 1.742)
        m.kind = 'cloth'
        path(m, [V(0.108, 0, 1.812), V(0.134, 0.004, 1.790), V(0.137, 0.004, 1.748)], [0.004, 0.007, 0.010], 4, C['cloth'], red, ON)


def nape(m, q, tint, rows, chart, kind, gap, inside=False):
    """What covers sides and back of the head, open in front. rows: height, back, half width, and the angle at which each begins."""
    m.kind = kind
    n = 9 if q == 0 else 5
    P, U = [], []
    for i, (z, bk, w, a) in enumerate(rows):
        P += list(ring(V(0.010, 0, z), X, Y, gap, w, back=bk, phis=np.radians(np.linspace(a, 360 - a, n))))
        U += list(C[chart].at(np.linspace(0, 1, n), np.full(n, i / (len(rows) - 1))))
    F = [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(len(rows) - 1) for j in range(n - 1)]
    p, t = np.array(P), F[n // 2]
    if np.cross(p[t[1]] - p[t[0]], p[t[2]] - p[t[0]])[0] > 0:
        F = [f[::-1] for f in F]
    m.add(P, U, F, tint, ON, 60, close=False)
    if inside:
        m.add([p + V(0.004, 0, 0) + (V(0.010, 0, p[2]) - p) * 0.05 for p in P], U, [f[::-1] for f in F], tint * 0.8, ON, 60, close=False)


def flying_helmet(m, q, tint, glass=srgb('#5d6468') / 0.8):
    """A close leather helmet with goggles pushed up."""
    if q >= 2:
        return dome(m, q, tint, [(1.62, 0.090, 0.112, 0.092)], 1.795, kind='leather')
    nape(m, q, tint, ((1.555, 0.092, 0.076, 74), (1.640, 0.108, 0.092, 66), (1.702, 0.111, 0.091, 40)), 'leather', 'leather', 0.102)
    dome(m, q, tint, [(1.700, 0.106, 0.112, 0.091), (1.745, 0.095, 0.105, 0.082), (1.780, 0.054, 0.066, 0.050)], 1.792, chart='leather', kind='leather')
    if q == 0:
        for s in (1, -1):
            tube(m, V(0.098, s * 0.034, 1.728), V(0.122, s * 0.036, 1.734), 0.027, 0.024, 7, C['plain'], glass, ON)


def fire_helmet(m, q, tint, ridge):
    """A fireman's helmet with a ridge and a longer rim over the neck."""
    def rim(a):
        f, b = max(0.0, math.cos(a)), max(0.0, -math.cos(a))
        return (0.146 if f else 0.140, 0.112, 1.690 + 0.010 * f - 0.040 * b)
    def step(a):
        return (0.116 if math.cos(a) > 0 else 0.122, 0.098, 1.716)
    shell(m, q, tint, 1.818, rim, step, 0.60)
    if q <= 1:
        comb(m, q, ridge, -0.105, 0.105, 1.735, 1.812, 0.024)


def coif(m, q, tint):
    """A nurse's white kerchief: over the hair, falling behind to the shoulders."""
    dome(m, q, tint, [(1.690, 0.099, 0.110, 0.086), (1.745, 0.095, 0.107, 0.083), (1.782, 0.054, 0.068, 0.050)], 1.794)
    if q <= 1:
        nape(m, q, tint, ((1.46, 0.135, 0.120, 86), (1.56, 0.118, 0.094, 86), (1.640, 0.112, 0.090, 84), (1.705, 0.112, 0.088, 80)), 'cloth', 'cloth', 0.09, True)


def upward(m):
    """What was added last is open below: make sure that its top faces up."""
    p, f = np.concatenate(m.p), m.f[-1]
    if np.cross(p[f[-1, 1]] - p[f[-1, 0]], p[f[-1, 2]] - p[f[-1, 0]])[2] < 0:
        m.f[-1] = f[:, ::-1]


def dome(m, q, tint, rows, tip, chart='cloth', kind='cloth', centre=0.008):
    """A cap: rings of (height, front, back, half width)."""
    m.kind = kind
    n = (12, 7, 5, 4)[q]
    if q >= 2:
        rows, tint = [rows[0], rows[-1]] if q == 2 else [rows[0]], tint * 0.88
    r = [ring(V(centre, 0, z), X, Y, f, w, n, back=b, start=math.pi) for z, f, b, w in rows]
    loft(m, r, C[chart] if q <= 1 else C['plain'], tint, ON, (False, True), tips=(None, V(centre, 0, tip)), crease=50, close=False)
    upward(m)


def peak(m, q, tint, z=1.700, out=0.055, drop=0.022, kind='leather'):
    """The visor of a cap."""
    if q > 1:
        return
    m.kind = kind
    k = 6 if q == 0 else 3
    P, U, F = [], [], []
    for i in range(k + 1):
        a = -1.15 + 2.3 * i / k
        e = V(0.008 + 0.100 * math.cos(a), 0.0878 * math.sin(a), z)
        o = e + V(out * math.cos(a) ** 0.6, 0.10 * out * math.sin(a), -drop * math.cos(a) ** 0.6)
        P += [e, o, e - V(0, 0, 0.004), o - V(0, 0, 0.004)]
        U += list(C['leather'].at([i / k] * 4, [0, 1, 0, 1]))
    for i in range(k):
        a = 4 * i
        F += [(a, a + 1, a + 5, a + 4), (a + 2, a + 6, a + 7, a + 3), (a + 1, a + 3, a + 7, a + 5)]
    p = np.array(P)
    if np.cross(p[1] - p[0], p[5] - p[0])[2] < 0:
        F = [f[::-1] for f in F]
    m.add(P, U, F, tint, ON, 35, close=False)


def side_cap(m, q, tint):
    """A folded field cap: German M34/38, Soviet pilotka."""
    dome(m, q, tint, [(1.690, 0.103, 0.108, 0.083), (1.730, 0.106, 0.110, 0.082), (1.776, 0.108, 0.108, 0.045), (1.806, 0.085, 0.080, 0.010)], 1.810)
    if q == 0:                                  # the turned-up flap
        dome(m, q, tint * 0.93, [(1.692, 0.108, 0.113, 0.088), (1.738, 0.112, 0.112, 0.087), (1.740, 0.104, 0.106, 0.080)], 1.738)


def peaked_cap(m, q, tint, band, visor):
    """An officer's cap."""
    dome(m, q, tint, [(1.695, 0.102, 0.108, 0.082), (1.735, 0.103, 0.108, 0.083), (1.772, 0.140, 0.128, 0.124), (1.788, 0.120, 0.105, 0.100)], 1.796)
    if q <= 1:
        dome(m, q, band, [(1.693, 0.104, 0.110, 0.084), (1.737, 0.105, 0.110, 0.085)], 1.736)
        peak(m, q, visor, 1.702)


def rogatywka(m, q, tint, visor=None):
    """The Polish four-cornered cap, field pattern wz. 37: soft, the corners fore, aft and to the sides."""
    m.kind = 'cloth'
    n = 8 if q <= 1 else 4
    a = np.arange(n) * TAU / n
    k = np.where(np.arange(n) % 2 == 0, 1.0, 0.72) if n == 8 else np.ones(4)
    band = lambda z, g=0.0: np.array([V(0.008 + (0.103 + g) * math.cos(t), (0.083 + g) * math.sin(t), z) for t in a])
    top = np.array([V(0.008 + 0.140 * math.cos(t) * r, 0.132 * math.sin(t) * r, 1.786 + 0.010 * (r == 1.0)) for t, r in zip(a, k)])
    loft(m, [band(1.692), band(1.735, 0.002), top] if q <= 1 else [band(1.70), top] if q == 2 else [top - V(0, 0, 0.06)], C['cloth'] if q <= 1 else C['plain'], tint * (1 if q <= 1 else 0.88), ON, (False, True), tips=(None, V(0.008, 0, 1.786)), crease=30, close=False)
    upward(m)
    peak(m, q, tint * 0.9 if visor is None else visor, 1.700, 0.050, kind='cloth' if visor is None else 'leather')


def budenovka(m, q, tint):
    """The pointed cloth helmet of the Red Army, by 1939 a winter cap."""
    dome(m, q, tint, [(1.660, 0.110, 0.118, 0.092), (1.720, 0.108, 0.114, 0.090), (1.780, 0.080, 0.085, 0.066), (1.830, 0.030, 0.032, 0.026)], 1.885)
    peak(m, q, tint * 0.95, 1.705, 0.050, kind='cloth')


def beret(m, q, tint, stiff=True):
    """The German tank crew's padded beret of 1934 to 1940 (stiff), or a soft one, pulled down to the right."""
    if stiff:
        return dome(m, q, tint, [(1.695, 0.102, 0.107, 0.082), (1.715, 0.106, 0.110, 0.086), (1.760, 0.132, 0.146, 0.128), (1.792, 0.096, 0.113, 0.098)], 1.816)
    m.kind = 'cloth'
    n = (12, 7, 5, 4)[q]
    rows = [(1.689, 0.096, 0.102, 0.078, 0.0, 0.0), (1.716, 0.104, 0.110, 0.085, 0.0, 0.0), (1.752, 0.124, 0.128, 0.112, -0.016, 0.24), (1.776, 0.110, 0.116, 0.100, -0.012, 0.22)]       # height, front, back, half width, how far to the right, how much lower there
    rows = rows if q <= 1 else [rows[0], rows[3]] if q == 2 else rows[2:3]
    r = []
    for z, f, bk, w, y, k in rows:
        o = ring(V(0.008, y, z), X, Y, f, w, n, back=bk, start=math.pi)
        o[:, 2] += k * (o[:, 1] - y)
        r.append(o)
    loft(m, r, C['cloth'] if q <= 1 else C['plain'], tint if q <= 1 else tint * 0.88, ON, (False, True), tips=(None, V(0.008, -0.004, 1.794)), crease=60, close=False)
    upward(m)


def ushanka(m, q, tint, fur):
    dome(m, q, tint, [(1.700, 0.112, 0.118, 0.092), (1.760, 0.110, 0.115, 0.092), (1.795, 0.080, 0.085, 0.066)], 1.806)
    if q <= 1:
        dome(m, q, fur, [(1.690, 0.122, 0.126, 0.101), (1.748, 0.124, 0.127, 0.103), (1.750, 0.110, 0.114, 0.090)], 1.745)


# hat -> (function, height above which the head need not be built)
def goggles(m, q, glass=srgb('#5d6468') / 0.8, x=0.104, z=1.735):
    """Pushed up on the helmet."""
    if q == 0:
        m.kind = 'leather'
        for s in (1, -1):
            tube(m, V(x, s * 0.034, z), V(x + 0.022, s * 0.036, z + 0.005), 0.027, 0.024, 7, C['plain'], glass, ON)


def padded_ring(m, q, tint, z, out, r, a0=0.0, a1=360.0, f=0.112, bk=0.118, w=0.093, kind='leather'):
    """A roll of leather round the head, or a part of it."""
    m.kind = kind
    whole = a1 - a0 >= 360
    n = (12 if q == 0 else 7) if whole else (7 if q == 0 else 4)
    a = np.radians(np.linspace(a0, a1, n, endpoint=not whole))
    pts = [V(0.008 + (f if math.cos(k) > 0 else bk) * math.cos(k) + out * math.cos(k), (w + out) * math.sin(k), z) for k in a]
    rows, k = [], 5 if q == 0 else 3
    for c, t in zip(pts, a):
        o = V(math.cos(t), math.sin(t), 0)
        rows.append(ring(c, o, Z, r, r * 1.15, k, start=0.3))
    loft(m, rows + rows[:1] if whole else rows, C[kind], tint, ON, (not whole, not whole), crease=70)


def tank_helmet(m, q, tint, seams=0):
    """The crash helmet of the Italian crews, 1935: a high dome of black leather over felt, a padded roll round it, a skirt of leather over the neck (collectors' descriptions; the
    Australian War Memorial's C1278319). seams: the Soviet one instead, with so many padded ridges from front to back (shape from memory)."""
    if q >= 2:
        return dome(m, q, tint, [(1.63, 0.110, 0.125, 0.105)], 1.815, kind='leather')
    nape(m, q, tint, ((1.545, 0.100, 0.082, 98), (1.640, 0.112, 0.094, 84), (1.702, 0.116, 0.096, 60)), 'leather', 'leather', 0.102)
    dome(m, q, tint, [(1.695, 0.111, 0.117, 0.094), (1.750, 0.109, 0.115, 0.093), (1.794, 0.084, 0.092, 0.072)], 1.826 if not seams else 1.814, chart='leather', kind='leather')
    if not seams:
        padded_ring(m, q, tint * 1.25, 1.733, 0.003, 0.013)
        return
    m.kind = 'leather'
    for i in range(seams):
        y = (i / (seams - 1) - 0.5) * 0.122
        k = math.sqrt(max(0.0, 1 - (y / 0.105) ** 2))
        pts = [V(0.008 + 0.122 * k * math.cos(t), y, 1.695 + 0.118 * k * math.sin(t)) for t in np.radians(np.linspace(8, 146, 6 if q == 0 else 4))]
        path(m, pts, [0.012] * len(pts), 4 if q == 0 else 3, C['leather'], tint * 1.10, ON)
    padded_ring(m, q, tint * 1.10, 1.712, 0.004, 0.012, -70, 70)


def f35(m, q, tint, pad):
    """The French helmet of 1935 for motor troops and tanks: no comb and no brim before, a pad of leather over the brow, a short rim behind (shape: Plastic Soldier Review 2958)."""
    def rim(a):
        b = max(0.0, -math.cos(a))
        return (0.122 if math.cos(a) > 0 else 0.128 + 0.022 * b ** 2, 0.101 + 0.003 * b, 1.690 - 0.012 * abs(math.sin(a)) - 0.022 * b)
    def step(a):
        return (0.118 if math.cos(a) > 0 else 0.123, 0.099, 1.708)
    shell(m, q, tint, 1.806, rim, step, 0.66)
    if q <= 1:
        padded_ring(m, q, pad, 1.712, 0.004, 0.016, -66, 66)


def feather(m, q, tint, at, to, wide=0.012):
    """One long feather, seen from both sides."""
    if q > 1:
        return
    m.kind = 'cloth'
    a, b = np.asarray(at, float), np.asarray(to, float)
    mid = (a + b) / 2 + V(0.012, 0, 0.012)
    s = unit(np.cross(b - a, V(0, 1, 0))) * wide
    P = [a, mid + s, mid - s, b]
    m.add(P, C['cloth'].at(np.array([0.5, 0.7, 0.3, 0.5]), np.array([0, 0.5, 0.5, 1.0])), [(0, 1, 3), (0, 3, 2), (0, 3, 1), (0, 2, 3)], tint, ON, 60, close=False)


def alpine_hat(m, q, tint, tuft):
    """The hat of the Alpini: gray-green felt, its brim turned up behind and flattened down before; a black feather at the left, set in a small tuft of wool (Wikipedia, "Cappello alpino")."""
    n = (12, 7, 5, 4)[q]
    m.kind = 'cloth'
    a = around(n)
    def rim(o, z):
        c = np.cos(a)
        r = ring(V(0.008, 0, 0), X, Y, 0.106 + o, 0.085 + o * 0.85, back=0.110 + o * 0.75, phis=a)
        r[:, 2] = z - o * 0.55 * np.clip(c, 0, 1) + o * 1.15 * np.clip(-c, 0, 1) ** 1.5
        return r
    crown = [ring(V(0.006, 0, z), X, Y, f, w, back=bk, phis=a) for z, f, bk, w in ((1.722, 0.104, 0.108, 0.084), (1.778, 0.094, 0.096, 0.076), (1.816, 0.066, 0.066, 0.052))]
    crown = crown if q == 0 else crown[::2]
    rows = [rim(0.050, 1.706), rim(0.0, 1.708)] + crown if q <= 1 else [rim(0.045, 1.70), crown[-1]] if q == 2 else [rim(0.035, 1.70)]
    loft(m, rows, C['cloth'] if q <= 1 else C['plain'], tint if q <= 1 else tint * 0.88, ON, (False, True), tips=(None, V(0.004, 0, 1.812)), crease=55, close=False)
    upward(m)
    if q == 0:                                  # the brim from below, and the band
        dome(m, q, tint * 0.72, [(1.708, 0.108, 0.112, 0.087), (1.728, 0.107, 0.111, 0.086)], 1.728)
    if q == 0:
        box(m, V(-0.010, -0.007, -0.016), V(0.010, 0.007, 0.016), C['cloth'], tuft, ON, t=V(0.020, 0.092, 1.735))
    feather(m, q, srgb('#26262a') / 0.8, V(0.016, 0.097, 1.735), V(-0.105, 0.122, 1.930), 0.012)


def plume(m, q, at=V(-0.008, -0.090, 1.755)):
    """The black cock feathers of the Bersaglieri, hanging from the right side of whatever they wear."""
    dark = srgb('#1f2326') / 0.8
    m.kind = 'cloth'
    if q in (1, 2):
        return box(m, V(-0.060, -0.026, -0.135), V(0.035, 0.014, 0.022), C['hair'] if q == 1 else C['plain'], dark, ON, t=at, taper=(0.7, 0.8), skip='dlb' if q == 1 else 'dlbr')
    if q > 2:
        return
    r = np.random.default_rng(5)
    n = 11
    for i in range(n):
        k = i / (n - 1)
        out, back, low = 0.010 + 0.030 * r.uniform(), 0.055 - 0.150 * k, -0.125 - 0.055 * r.uniform()
        p0, p1, p2 = at + V(0.010 - 0.025 * k, 0, 0.012), at + V(back * 0.6, -out, 0.018 - 0.01 * k), at + V(back, -0.010 - out * 0.8, low)
        w = V(0.024, 0, 0.004)
        P = [p0, p1 + w, p1 - w, p2 + w * 0.8, p2 - w * 0.8, p2 + V(-0.01, 0, -0.022)]
        F = [(0, 1, 2), (1, 3, 4, 2), (3, 5, 4)]
        u, c = C['hair'].at(np.array([0.5, 0.7, 0.3, 0.7, 0.3, 0.5]), np.array([1, 0.7, 0.7, 0.2, 0.2, 0])), dark * (0.9 + 0.35 * r.uniform())
        m.add(P, u, F, c, ON, 60, close=False), m.add([k + V(0, 0.003, 0) for k in P], u, [f[::-1] for f in F], c, ON, 60, close=False)      # two sheets back to back


def m33_plume(m, q, tint):
    m33(m, q, tint)
    plume(m, q)


def m33_feather(m, q, tint):
    """The Alpini wore the feather at the left of the helmet too."""
    m33(m, q, tint)
    feather(m, q, srgb('#26262a') / 0.8, V(0.010, 0.106, 1.735), V(-0.115, 0.128, 1.925), 0.012)


def wide_hat(m, q, tint):
    """The round hat of the Bersaglieri with its broad brim, worn to the right, and its plume."""
    dome(m, q, tint, [(1.700, 0.104, 0.109, 0.085), (1.752, 0.100, 0.104, 0.082), (1.786, 0.080, 0.082, 0.066)], 1.796, chart='leather', kind='leather')
    if q <= 2:
        n = (12, 8, 5)[q]
        a = around(n)
        r = [ring(V(0.008, 0, 0), X, Y, 0.104 + o, 0.085 + o, back=0.109 + o, phis=a) for o in (0.055, 0.0)]
        for k, o in zip(r, (0.055, 0.0)):
            k[:, 2] = 1.708 + 0.10 * k[:, 1] * (o > 0)
        m.kind = 'leather'
        loft(m, r, C['leather'], tint, ON, crease=50, close=False)
        upward(m)
        if q == 0:
            loft(m, [r[1], r[0]], C['leather'], tint * 0.7, ON, crease=50, close=False)
    plume(m, q, V(0.0, -0.106, 1.735))


def fez(m, q, tint, tassel, high=0.105, soft=False):
    """Fez, tarbush, chechia: a cap of felt without a brim; the tassel falls behind."""
    t = 1.700 + high
    dome(m, q, tint, [(1.690, 0.096, 0.102, 0.078), (t - 0.010, 0.086, 0.090, 0.072), (t, 0.076, 0.080, 0.063)] if not soft else [(1.690, 0.096, 0.102, 0.078), (t - 0.030, 0.098, 0.104, 0.080), (t, 0.066, 0.080, 0.056)], t + 0.002)
    if q <= 1 and tassel is not None:
        m.kind = 'cloth'
        path(m, [V(0.0, 0, t + 0.004), V(-0.070, 0.010, t + 0.004), V(-0.104, 0.012, t - 0.035), V(-0.112, 0.012, t - 0.095)], [0.004, 0.005, 0.008, 0.012], 4 if q == 0 else 3, C['hair'], tassel, ON)


def turban(m, q, tint, cap=None):
    """Cloth wound round the head, over a cap whose top looks out."""
    if q >= 2:
        return dome(m, q, tint, [(1.690, 0.122, 0.128, 0.108)], 1.800)
    if cap is not None:
        fez(m, q, cap, None, 0.110)
    else:
        dome(m, q, tint * 0.92, [(1.745, 0.104, 0.110, 0.088), (1.785, 0.070, 0.074, 0.060)], 1.800)
    for z, o, r, lean in (((1.712, 0.003, 0.018, 0.05), (1.738, 0.007, 0.020, -0.12), (1.764, -0.002, 0.018, 0.10)) if cap is None else ((1.714, 0.004, 0.021, 0.08), (1.746, 0.004, 0.020, -0.10))) if q == 0 else ((1.728, 0.004, 0.030, 0.0),):
        since = len(m.p)
        padded_ring(m, q, tint, z, o, r, f=0.100, bk=0.106, w=0.083, kind='cloth')
        for k in range(since, len(m.p)):        # each turn lies a little aslant
            m.p[k] = m.p[k] + np.outer(m.p[k][:, 1] * lean, Z)


def tricorne(m, q, tint):
    """The Civil Guard's hat of patent leather: a low round crown, the brim folded up straight behind (shape from memory)."""
    dome(m, q, tint, [(1.698, 0.103, 0.108, 0.084), (1.755, 0.099, 0.104, 0.081), (1.780, 0.076, 0.080, 0.062)], 1.786, chart='leather', kind='leather')
    if q <= 1:
        m.kind = 'leather'
        n = (9, 6)[q]
        a = np.radians(np.linspace(100, 260, n))
        lo = ring(V(0.004, 0, 1.700), X, Y, 0.1, 0.092, back=0.115, phis=a)
        hi = ring(V(0.004, 0, 1.0), X, Y, 0.1, 0.128, back=0.124, phis=a)
        hi[:, 2] = 1.775 + 0.030 * np.clip(-np.cos(a), 0, 1) - 0.020 * np.abs(np.sin(a))
        P = np.concatenate([lo, hi])
        F = [(j, j + 1, n + j + 1, n + j) for j in range(n - 1)]
        u = C['leather'].at(np.tile(np.linspace(0, 1, n), 2), np.repeat((0.0, 1.0), n))
        m.add(P, u, F, tint, ON, 60, close=False), m.add(P + V(0.003, 0, 0), u, [f[::-1] for f in F], tint, ON, 60, close=False)
        if q == 0:                              # the narrow brim before
            peak(m, q, tint, 1.702, 0.030, 0.006)


def hood(m, q, tint):
    """The hood of a cloak, lying on the back."""
    if q > 1:
        return
    m.kind = 'cloth'
    a = around(8 if q == 0 else 5)
    rows = [V(-0.112 + x, 0, z) + np.stack([d * np.cos(a), w * np.sin(a), 0.25 * d * np.cos(a)], 1) for x, z, d, w in ((0.030, 1.492, 0.046, 0.088), (0.0, 1.440, 0.052, 0.100), (-0.012, 1.370, 0.040, 0.070), (-0.006, 1.310, 0.012, 0.020))]
    loft(m, rows, C['cloth'], tint, (CHEST, CHEST, 1), (True, True), crease=70)


def wide_beret(m, q, tint):
    """The very large beret of the French mountain troops, falling to the left."""
    m.kind = 'cloth'
    n = (12, 8, 5, 4)[q]
    rows = [(1.689, 0.096, 0.102, 0.078, 0.0, 0.0), (1.718, 0.104, 0.110, 0.085, 0.0, 0.0), (1.752, 0.150, 0.150, 0.142, 0.030, -0.30), (1.772, 0.140, 0.140, 0.130, 0.028, -0.30)]
    rows = rows if q <= 1 else [rows[0], rows[3]] if q == 2 else rows[2:3]
    r = []
    for z, f, bk, w, y, k in rows:
        o = ring(V(0.004, y, z), X, Y, f, w, n, back=bk, start=math.pi)
        o[:, 2] += k * (o[:, 1] - y)
        r.append(o)
    loft(m, r, C['cloth'] if q <= 1 else C['plain'], tint if q <= 1 else tint * 0.88, ON, (False, True), tips=(None, V(0.004, 0.020, 1.786)), crease=60, close=False)
    upward(m)


HATS = dict(wide_beret=(wide_beret, 1.74), alpine_hat=(alpine_hat, 1.74), m33_plume=(m33_plume, 1.70), m33_feather=(m33_feather, 1.70), wide_hat=(wide_hat, 1.74), fez=(fez, 1.74), turban=(turban, 1.74), tricorne=(tricorne, 1.74), tank_helmet=(tank_helmet, 1.70), f35=(f35, 1.70), stahlhelm=(stahlhelm, 1.70), wz31=(wz31, 1.70), adrian=(adrian, 1.71), ssh36=(ssh36, 1.72), mk1=(mk1, 1.74), m27=(m27, 1.70), vz32=(vz32, 1.70), m33=(m33, 1.70), side_cap=(side_cap, 1.74), peaked_cap=(peaked_cap, 1.74), rogatywka=(rogatywka, 1.74),
            budenovka=(budenovka, 1.70), beret=(beret, 1.74), ushanka=(ushanka, 1.74), m18=(m18, 1.70), m26=(m26, 1.70), stiff_cap=(stiff_cap, 1.74), sailor_cap=(sailor_cap, 1.74),
            pompom_cap=(pompom_cap, 1.74), tassel_cap=(tassel_cap, 1.74), flying_helmet=(flying_helmet, 1.73), fire_helmet=(fire_helmet, 1.71), coif=(coif, 1.74))


# ---- More things to hang ----
def pouch(q, tint, wide=0.10, high=0.11, deep=0.045, taper=(0.85, 1)):
    m = Mesh()
    m.kind = 'leather'
    box(m, V(0, -wide / 2, -high * 0.6), V(deep, wide / 2, high * 0.4), C['pouch'], tint, B, taper=taper, skip='b' if q == 0 else 'bd')
    return m


def two_pouches(q, tint):
    """Two pouches side by side, as Soviet riflemen wore them."""
    if q > 0:
        return pouch(q, tint, 0.110, 0.085, 0.040)
    m = Mesh()
    for s in (-1, 1):
        m.join(pouch(q, tint, 0.052, 0.085, 0.040), t=(0, s * 0.028, 0))
    return m


def side_bag(q, tint, wide=0.27, high=0.25, deep=0.075):
    """A canvas bag, as for the gas mask, hanging low on the hip."""
    m = Mesh()
    m.kind = 'gear'
    if q == 0:
        rows = [(-high, 0.46, 0.8), (-high * 0.55, 0.50, 1.0), (-0.03, 0.50, 0.9), (0.0, 0.42, 0.45)]
        loft(m, [ring(V(deep * k / 2, 0, z), X, Y, deep * k / 2 + 0.003, wide * w, 6, power=4, start=math.pi) for z, w, k in rows], C['bag'], tint, B, (True, True), vs=[0, 0.4, 0.9, 1])
    else:
        box(m, V(0, -wide / 2, -high), V(deep, wide / 2, 0), C['bag'], tint, B, skip='b')
    return m


def back_pack(q, tint, wide=0.30, high=0.33, deep=0.12, leather=None, blanket=None, hide=None):
    """A pack on the back; `blanket`: a roll laid round its top and sides; `hide`: a flap of calf skin."""
    m = Mesh()
    m.kind = 'gear'
    if q >= 2:
        box(m, V(0, -wide / 2 - 0.03, -high * 0.95), V(deep * 0.9, wide / 2 + 0.03, 0.04), C['plain'], (tint if blanket is None else blanket) * 0.85, B, skip='bd')
        return m
    box(m, V(0, -wide / 2, -high), V(deep, wide / 2, 0), C['canvas'], tint, B, taper=(0.92, 0.98), skip='bf')
    face, t = (C['canvas'], tint) if hide is None else (C['hide'], hide)
    e = deep * 0.96
    p = np.array([V(deep, -wide / 2, -high), V(deep, wide / 2, -high), V(e, wide * 0.49, 0), V(e, -wide * 0.49, 0)])
    m.add(p, face.at([0, 1, 1, 0], [0, 0, 1, 1]), [(0, 1, 2, 3) if np.cross(p[1] - p[0], p[2] - p[0])[0] > 0 else (3, 2, 1, 0)], t, B, 40, close=False)
    if leather is not None and q == 0:
        m.kind = 'leather'
        for y in (-0.3, 0.3):
            ribbon(m, [V(deep + 0.002, y * wide, -high * 0.9), V(deep + 0.002, y * wide, -high * 0.2), V(deep * 0.6, y * wide, 0.006)], [X, X, Z], 0.018, C['strap'], leather, B, 0.003, sides=False)
    if blanket is not None:                     # the horseshoe
        m.kind = 'gear'
        r, x = 0.046, deep * 0.5
        out = wide / 2 + r * 0.8
        pts = [V(x, -out, -high * 0.85), V(x, -out, -0.03), V(x, -wide * 0.36, r * 0.9), V(x, wide * 0.36, r * 0.9), V(x, out, -0.03), V(x, out, -high * 0.85)]
        pts = pts if q == 0 else [pts[0], pts[2], pts[3], pts[5]]
        path(m, pts, [r] * len(pts), 6 if q == 0 else 3, C['canvas'], blanket, B, up=X)
    return m


def duffel(q, tint):
    """The Soviet soldier's sack: soft, tied at its neck with its own strap, no frame."""
    m = Mesh()
    m.kind = 'gear'
    if q >= 2:
        box(m, V(0, -0.15, -0.34), V(0.12, 0.15, 0.02), C['plain'], tint * 0.85, B, skip='bd')
        return m
    n = 8 if q == 0 else 5
    rows = [(-0.37, 0.055, 0.10), (-0.31, 0.095, 0.165), (-0.16, 0.092, 0.160), (-0.04, 0.060, 0.090), (0.005, 0.024, 0.030), (0.045, 0.040, 0.050)]
    rows = rows if q == 0 else rows[1::2]
    loft(m, [ring(V(0.075, 0, z), X, Y, a, c, n) for z, a, c in rows], C['canvas'], tint, B, (True, True))
    return m


def reel(q, tint):
    """A drum of field cable on a frame on the back."""
    m = Mesh()
    m.kind = 'steel'
    if q >= 2:
        box(m, V(0.02, -0.15, -0.36), V(0.20, 0.15, -0.02), C['plain'], tint * 0.8, B, skip='bd')
        return m
    n = 10 if q == 0 else 6
    c = V(0.16, 0, -0.18)
    for y in (-0.13, 0.13):
        loft(m, [ring(c + V(0, y + d, 0), X, Z, 0.155, 0.155, n) for d in (-0.006, 0.006)], C['steel'], srgb('#4d5148') / 0.7, B, (True, True), crease=30)
    m.kind = 'gear'
    loft(m, [ring(c + V(0, y, 0), X, Z, 0.115, 0.115, n) for y in (-0.12, 0.12)], C['canvas'], srgb('#3a3833') / 0.8, B)
    if q == 0:
        m.kind = 'steel'
        for y in (-0.15, 0.15):
            path(m, [V(0.0, y, 0.02), V(0.05, y, -0.18), c + V(0, y, 0), V(0.05, y, -0.36)], [0.008] * 4, 3, C['steel'], srgb('#4d5148') / 0.7, B)
    return m


def set_box(q, tint):
    """A pack wireless set: a tall box on the back."""
    m = Mesh()
    m.kind = 'steel'
    box(m, V(0.01, -0.18, -0.38), V(0.20, 0.18, 0.06), C['canvas'] if q <= 1 else C['plain'], tint, B, skip='b')
    if q == 0:
        box(m, V(0.200, -0.15, -0.16), V(0.207, 0.15, 0.03), C['tin'].part(0, 1, 0, 0.4), tint * 0.75, B, skip='b')
        tube(m, V(0.05, 0.15, 0.06), V(0.05, 0.15, 0.95), 0.006, 0.003, 3, C['steel'], srgb('#3a3b38'), B)
    return m


def head_bandage(m, q, tint):
    """White linen round the forehead and the crown."""
    dome(m, q, tint, [(1.676, 0.103, 0.108, 0.083), (1.722, 0.103, 0.109, 0.083), (1.757, 0.080, 0.090, 0.068)], 1.782)
    m.kind = 'leather'


def headset(m, q, tint, black=srgb('#26241f')):
    """A side cap with the telephonist's or wireless man's earphones over it."""
    side_cap(m, q, tint)
    if q > 1:
        return
    m.kind = 'leather'
    path(m, [V(0.0, s * y, z) for s, y, z in ((1, 0.095, 1.64), (1, 0.092, 1.73), (1, 0.050, 1.795), (-1, 0.050, 1.795), (-1, 0.092, 1.73), (-1, 0.095, 1.64))], [(0.008, 0.003)] * 6, 4 if q == 0 else 3, C['leather'], black, ON, up=X)
    for s in (1, -1):
        tube(m, V(0.004, s * 0.076, 1.632), V(0.004, s * 0.106, 1.632), 0.034, 0.030, 7 if q == 0 else 4, C['leather'], black, ON)


def lace(m, q, tint):
    """The arm in a sling: a triangle of linen from the neck; the movement `WalkSling` carries the left forearm in it."""
    if q > 1:
        return
    m.kind = 'cloth'
    rows = [(1.445, -24, 36, 0.014), (1.36, -20, 44, 0.030), (1.27, -14, 52, 0.070), (1.17, -8, 62, 0.115), (1.09, 2, 60, 0.105)]
    rows, n = (rows, 5) if q == 0 else (rows[::2], 3)
    P = [surf_(a, z, off) for z, a0, a1, off in rows for a in np.linspace(a0, a1, n)]
    U = [u for i in range(len(rows)) for u in C['cloth'].at(np.linspace(0, 1, n), np.full(n, 1 - i / (len(rows) - 1)))]
    f = [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(len(rows) - 1) for j in range(n - 1)]
    p = np.array(P)
    if np.cross(p[f[0][1]] - p[f[0][0]], p[f[0][2]] - p[f[0][0]])[0] < 0:
        f = [k[::-1] for k in f]
    w = lambda p: torso_w(p) if p[2] > 1.4 else (CHEST, CHEST, 1)
    m.add(P, U, f, tint, w, 60, close=False), m.add([p - V(0.004, 0, 0) for p in P], U, [k[::-1] for k in f], tint * 0.8, w, 60, close=False)


def surf_(angle, z, off):
    return surf(angle, z, off)[0]


def by_cloth(m, since):
    """Everything added since then moves with the jacket under it."""
    p = np.concatenate(m.p)
    for i in range(since, len(m.b0)):
        m.b0[i], m.b1[i], m.w[i] = torso_w(V(p[i][0], p[i][1], max(p[i][2], 0.98)))


def coat_roll(m, q, tint, side=1):
    """The skatka: a greatcoat rolled into a ring, from one shoulder (1: the left) to the other hip."""
    m.kind = 'gear'
    pts = []
    for k in {0: range(10), 1: (0, 1, 3, 5, 7, 9), 2: (0, 4, 7), 3: ()}[q]:
        a = TAU * k / 10
        up, x = math.cos(a), math.sin(a)        # a slanting ring round the trunk
        z = 1.245 + 0.275 * up
        f, b, w = (float(np.interp(z, [0.95, 1.10, 1.30, 1.42, 1.52], v)) for v in ([0.150, 0.155, 0.175, 0.140, 0.02], [0.150, 0.150, 0.170, 0.145, 0.02], [0.195, 0.195, 0.150, 0.130, 0.118]))
        pts.append(V((f if x > 0 else -b) * abs(x) ** 0.6 * 1.15, side * w * (1 if up >= 0 else -1) * abs(up) ** 0.6, z))
    if q == 3:
        return
    pts.append(pts[0])
    since = len(m.b0)
    path(m, pts, [0.050] * len(pts), (7, 5, 3)[q], C['canvas'] if q <= 1 else C['plain'], tint * (1 if q <= 1 else 0.88), B, (False, False), up=V(0.01, side * -0.75, 0.66))
    by_cloth(m, since)


def cross_strap(m, q, tint, side=1, wide=0.030):
    """A strap over one shoulder (1: the left) to the other hip: for bags and bandoliers."""
    if q > 0:
        return
    m.kind = 'leather'
    line = [surf(-side * a, z, 0.013) for a, z in ((62, 1.02), (38, 1.13), (22, 1.20), (5, 1.27), (-12, 1.34), (-28, 1.40))] + [(V(0.012, side * 0.092, 1.487 + body_.THICK), V(0, 0.1 * side, 1))] + [surf(side * a, z, 0.013) for a, z in ((155, 1.40), (172, 1.32), (188, 1.24), (212, 1.14), (235, 1.05))]
    since = len(m.b0)
    ribbon(m, [p for p, _ in line], [n for _, n in line], wide, C['strap'], tint, B, 0.004, sides=False)
    by_cloth(m, since)


def sabre(q, leather):
    """The sabre wz. 34 in its scabbard, 1.05 m."""
    m = Mesh()
    m.kind = 'leather'
    pts = [V(0.02, 0, 0.05), V(0.03, 0.02, -0.30), V(0.02, 0.10, -0.62), V(-0.01, 0.22, -0.86)]
    path(m, pts if q == 0 else pts[::3], [(0.010, 0.020)] * (4 if q == 0 else 2), 4, C['leather'], leather, B)
    if q == 0:
        m.kind = 'steel'
        path(m, [V(0.02, 0, 0.05), V(0.02, -0.02, 0.17)], [0.014, 0.012], 5, C['steel'], srgb('#8a7a55'), B)
    return m


def holster(q, tint, long=0.20):
    m = Mesh()
    m.kind = 'leather'
    box(m, V(0, -0.055, -long), V(0.040, 0.055, 0.03), C['pouch'], tint, B, taper=(1, 1.15), skip='b' if q == 0 else 'bd')
    return m


def neck_strap(m, q, tint):
    """From the pouches up round the neck, as the Italians carried them."""
    if q > 0:
        return
    m.kind = 'leather'
    half = [surf(24, z, 0.012) for z in (1.06, 1.16, 1.28, 1.38)] + [(V(0.035, 0.088, 1.478 + body_.THICK), V(0.4, 0.3, 1)), (V(-0.045, 0.082, 1.496 + body_.THICK), V(-0.2, 0.3, 1)), (V(-0.090, 0.0, 1.482 + body_.THICK), V(-0.7, 0, 1))]
    line = half + [(p * V(1, -1, 1), n * V(1, -1, 1)) for p, n in half[-2::-1]]
    since = len(m.b0)
    ribbon(m, [p for p, _ in line], [n for _, n in line], 0.020, C['strap'], tint, B, 0.004, sides=False)
    by_cloth(m, since)


def lying_collar(m, q, tint):
    """The collar of a tunic worn open: from behind the neck down to the lapels."""
    if q > 1:
        return
    m.kind = 'cloth'
    n = 11 if q == 0 else 7
    a = np.radians(np.linspace(38, 322, n))
    t = body_.THICK
    rows = [ring(V(-0.006, 0, 1.512), X, Y, 0.078, 0.078, back=0.082, phis=a), ring(V(-0.006, 0, 1.508), X, Y, 0.090, 0.092, back=0.096, phis=a), ring(V(-0.006, 0, 1.487 + t), X, Y, 0.112 + t, 0.116, back=0.116 + t, phis=a)]
    for r, k in zip(rows, (0.16, 0.18, 0.24)):  # lower in front
        r[:, 2] -= k * np.clip(r[:, 0] + 0.02, 0, 1)
    P = np.concatenate(rows)
    F = [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(2) for j in range(n - 1)]
    f = F[(n - 1) + n // 2]
    if np.cross(P[f[1]] - P[f[0]], P[f[2]] - P[f[0]])[2] < 0:
        F = [k[::-1] for k in F]
    m.add(P, C['cloth'].at(np.tile(np.linspace(0, 1, n), 3), np.repeat((0, 0.4, 1.0), n)), F, tint, (CHEST, HEAD, 0.9), 60, close=False)


def bandolier_pouches(m, q, tint):
    """The mounted men's bandolier: pouches on a broad strap across the breast."""
    cross_strap(m, q, tint, 1, 0.045)
    if q <= 1:
        for a, z in ((-30, 1.16), (-4, 1.29)):
            body_.hang(m, pouch(q, tint, 0.090, 0.080, 0.032), a, z, 0.012, 28)


def stripes(m, q, tint, flare=0.0, grow=1.0, wide=0.030):
    """Broad stripes down the outer seams of an officer's breeches."""
    if q > 1:
        return
    m.kind = 'cloth'
    zs = (0.93, 0.83, 0.75, 0.66, 0.565, 0.505, 0.45) if q == 0 else (0.90, 0.56, 0.44)
    for s in (0, 1):
        g_, P, w = 1 - 2 * s, [], []
        for z in zs:
            out = flare * math.exp(-((z - 0.76) / 0.13) ** 2)
            o = V(-0.004, HIP[1] * g_ + g_ * out * 0.8, z)
            rx, ry = (np.interp(-z, -body_.LEGS[:, 0], body_.LEGS[:, k]) * grow + out * (0.5 if k == 1 else 1) for k in (1, 2))
            for a in (-1, 1):
                t = a * wide / rx
                P.append(o + V(math.sin(t) * rx, g_ * (math.cos(t) * ry + 0.011), 0)), w.append(body_.leg_w(z, s))
        F = [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(len(zs) - 1)]
        if np.cross(P[1] - P[0], P[3] - P[0])[1] * g_ < 0:
            F = [f[::-1] for f in F]
        m.add(P, C['cloth'].at(np.tile((0.4, 0.6), len(zs)), np.repeat(np.linspace(1, 0, len(zs)), 2)), F, tint, w, 60, close=False)


def armband(m, q, tint, side=0):
    """A band round the upper arm."""
    if q > 1:
        return
    from body import SLEEVE
    m.kind = 'cloth'
    mir, sign = V(1, 1 - 2 * side, 1), 1 - 2 * side
    d, o = ARM_DIR * mir, SHOULDER * mir
    out, r = np.cross(d, X) * sign, []
    for t in (0.10, 0.20):
        a, b = (np.interp(t, SLEEVE[:-1, 0], SLEEVE[:-1, k]) + 0.005 for k in (1, 2))
        r.append(ring(o + d * t, -X, out * sign, a, b, 8 if q == 0 else 5))
    loft(m, r, C['cloth'], tint, (UPPER + ARM[side], UPPER + ARM[side], 1))


# ---- Things in the hands ----  on the bone `prop` (or `weapon`), drawn by the game as a second figure in the same pose
def held(q, bone):
    m = Mesh()
    return m, (bone, bone, 1)


def tip_only(m, w, tint, a, b, r=0.02):
    """From afar one triangle."""
    m.kind = 'gear'
    d = Z if abs((b - a)[2]) < 0.5 * np.linalg.norm(b - a) else Y
    m.add([a + d * r, a - d * r, b], C['plain'].at([0.5] * 3, [0.5] * 3), [(0, 1, 2)], tint, w, close=False)
    return m


def prop_spade(q):
    """A long shovel of the pioneers: 1.05 m; the right hand at the origin, the blade along x."""
    m, w = held(q, PROP)
    if q >= 2:
        return tip_only(m, w, srgb('#7d6a4c'), V(-0.12, 0, 0), V(0.95, 0, 0), 0.03)
    m.kind = 'wood'
    tube(m, V(-0.14, 0, 0), V(0.68, 0, 0), 0.017, 0.017, 6 if q == 0 else 3, C['wood'], srgb('#8a6a45') / 0.75, w)
    m.kind = 'steel'
    path(m, [V(0.60, 0, 0), V(0.72, 0, 0.004), V(0.84, 0, 0.016), V(0.94, 0, 0.004)] if q == 0 else [V(0.66, 0, 0), V(0.92, 0, 0.008)], [(0.022, 0.020), (0.095, 0.010), (0.100, 0.007), (0.030, 0.004)] if q == 0 else [(0.095, 0.010), (0.06, 0.006)], 6 if q == 0 else 4, C['steel'], srgb('#6a6760'), w)
    return m


def prop_shell(q):
    """A shell of 105 mm, 45 cm long, its middle at the origin."""
    m, w = held(q, PROP)
    if q >= 2:
        return tip_only(m, w, srgb('#5f6350'), V(-0.2, 0, 0), V(0.25, 0, 0), 0.05)
    n = 10 if q == 0 else 5
    m.kind = 'helmet'
    rows = [(-0.21, 0.046), (-0.17, 0.0525), (0.05, 0.0525), (0.16, 0.038), (0.235, 0.014)] if q == 0 else [(-0.21, 0.050), (0.05, 0.0525), (0.235, 0.014)]
    loft(m, [ring(V(x, 0, 0), Z, Y, r, r, n) for x, r in rows], C['steel'], srgb('#666b56') / 0.72, w, (True, True))
    return m


def prop_tin(q):
    """A mess tin with a spoon standing in it, its middle at the origin."""
    m, w = held(q, PROP)
    if q >= 2:
        return tip_only(m, w, srgb('#5d6250'), V(0, -0.07, 0), V(0, 0.07, 0.02), 0.05)
    m.kind = 'helmet'
    n = 8 if q == 0 else 5
    loft(m, [ring(V(0, 0, z), X, Y, a, b, n, power=2.6) for z, a, b in ((-0.055, 0.040, 0.072), (0.055, 0.044, 0.078), (0.052, 0.038, 0.071), (0.020, 0.036, 0.068))], C['steel'], srgb('#5d6250') / 0.72, w, (True, True), crease=40, close=False)
    return m


def prop_bottle(q):
    """A canteen, its mouth along z from the origin."""
    m, w = held(q, PROP)
    if q >= 2:
        return tip_only(m, w, srgb('#5b4634'), V(0, 0, -0.12), V(0, 0, 0.06), 0.04)
    m.join(canteen(q, srgb('#5b4634') / 0.8), t=(-0.036, 0, 0.06), weight=w)
    return m


def prop_grenade(q):
    """The stick grenade 24: 365 mm; the hand near the end of the stick, the head along x."""
    m, w = held(q, PROP)
    if q >= 2:
        return tip_only(m, w, srgb('#6d6a52'), V(-0.05, 0, 0), V(0.27, 0, 0), 0.03)
    m.kind = 'wood'
    tube(m, V(-0.075, 0, 0), V(0.215, 0, 0), 0.0155, 0.0135, 6 if q == 0 else 3, C['wood'], srgb('#94724a') / 0.75, w)
    m.kind = 'helmet'
    tube(m, V(0.205, 0, 0), V(0.290, 0, 0), 0.035, 0.035, 8 if q == 0 else 4, C['steel'], srgb('#5d6250') / 0.72, w, crease=40)
    return m


def prop_glasses(q):
    """Field glasses 6 x 30, looking along x."""
    m, w = held(q, PROP)
    if q >= 2:
        return tip_only(m, w, srgb('#22211f'), V(0, 0.06, 0), V(0, -0.06, 0), 0.03)
    m.kind = 'leather'
    for s in (1, -1):
        tube(m, V(-0.055, s * 0.032, 0), V(0.055, s * 0.042, 0), 0.017, 0.026, 6 if q == 0 else 4, C['leather'], srgb('#242220') / 0.72, w)
    if q == 0:
        box(m, V(-0.01, -0.035, -0.008), V(0.03, 0.035, 0.008), C['leather'], srgb('#242220') / 0.72, w)
    return m


def prop_rope(q):
    """A drag rope from the shoulder back to the gun, 2.4 m along x."""
    m, w = held(q, PROP)
    if q >= 2:
        return tip_only(m, w, srgb('#8a7a55'), V(0, 0, 0), V(2.4, 0, -0.02), 0.012)
    m.kind = 'gear'
    path(m, [V(0, -0.05, 0.01), V(0.8, -0.06, -0.03), V(1.6, -0.06, -0.03), V(2.4, -0.05, 0.0)] if q == 0 else [V(0, -0.05, 0), V(2.4, -0.05, 0)], [0.012] * (4 if q == 0 else 2), 4 if q == 0 else 3, C['canvas'], srgb('#8a7a55') / 0.8, w)
    return m


def prop_tube(q):
    """The barrel of an 81 mm mortar on the shoulder: 1.14 m along x, on the bone `weapon`."""
    m, w = held(q, WEAPON)
    if q >= 2:
        return tip_only(m, w, srgb('#55584c'), V(-0.6, 0, 0), V(0.54, 0, 0), 0.05)
    m.kind = 'helmet'
    n = 8 if q == 0 else 4
    loft(m, [ring(V(x, 0, 0), Z, Y, r, r, n) for x, r in ((-0.62, 0.030), (-0.57, 0.047), (0.52, 0.045), (0.50, 0.040))], C['steel'], srgb('#585c4e') / 0.72, w, (True, True), crease=35)
    return m


def prop_stretcher(q):
    """A stretcher 2.2 m long, its middle at the origin."""
    m, w = held(q, PROP)
    if q >= 2:
        box(m, V(-0.95, -0.27, -0.01), V(0.95, 0.27, 0.01), C['plain'], srgb('#8b8060') * 0.8, w, skip='fblrd')
        return m
    m.kind = 'wood'
    for s in (1, -1):
        tube(m, V(-1.18, s * 0.28, 0.0), V(1.18, s * 0.28, 0.0), 0.018, 0.018, 5 if q == 0 else 3, C['wood'], srgb('#8a6a45') / 0.75, w)
    m.kind = 'gear'
    ys = (-0.27, -0.10, 0.10, 0.27) if q == 0 else (-0.27, 0.27)
    P = [V(x, y, 0.012 - (0.05 if abs(y) < 0.2 else 0)) for y in ys for x in (-0.92, 0.92)]
    F = [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(len(ys) - 1)]
    uv = C['canvas'].at([p[0] / 1.84 + 0.5 for p in P], [p[1] / 0.54 + 0.5 for p in P])
    m.add(P, uv, F, srgb('#8b8060') / 0.8, w, 60, close=False)
    m.add([p - V(0, 0, 0.004) for p in P], uv, [f[::-1] for f in F], srgb('#8b8060') / 0.9, w, 60, close=False)
    return m


PROPS = dict(Prop_Spade=prop_spade, Prop_Shell=prop_shell, Prop_Tin=prop_tin, Prop_Bottle=prop_bottle, Prop_Grenade=prop_grenade, Prop_Glasses=prop_glasses, Prop_Rope=prop_rope, Prop_Tube=prop_tube, Prop_Stretcher=prop_stretcher)


# ---- What civilians carry ----  on the bone `prop`, one or two on a hand; in the measure of a grown man, drawn at the size of the one who holds it
def prop_stick(q):
    m, w = held(q, PROP)
    if q >= 2:
        return tip_only(m, w, srgb('#6a5036'), V(0, 0, 0), V(0.85, 0, 0), 0.015)
    m.kind = 'wood'
    path(m, [V(-0.02, -0.05, 0.02), V(-0.045, 0, 0.0), V(0.03, 0, 0), V(0.86, 0, 0)] if q == 0 else [V(-0.04, 0, 0), V(0.86, 0, 0)], [0.013] * (4 if q == 0 else 2), 5 if q == 0 else 3, C['wood'], srgb('#6a5036') / 0.75, w)
    return m


def shaft(m, w, q, a, b, r=0.016):
    m.kind = 'wood'
    tube(m, V(a, 0, 0), V(b, 0, 0), r, r, 6 if q == 0 else 3, C['wood'], srgb('#8a6a45') / 0.75, w)


def prop_hoe(q):
    m, w = held(q, PROP)
    if q >= 2:
        return tip_only(m, w, srgb('#7d6a4c'), V(-0.2, 0, 0), V(1.05, 0, 0), 0.03)
    shaft(m, w, q, -0.25, 1.08)
    m.kind = 'steel'
    box(m, V(1.05, -0.08, -0.17), V(1.075, 0.08, 0.02), C['steel'], srgb('#5d5a54'), w)
    return m


def prop_scythe(q):
    """The snath runs down along x to the ground, 1.05 m ahead; the blade lies to the left."""
    m, w = held(q, PROP)
    if q >= 2:
        return tip_only(m, w, srgb('#7d6a4c'), V(-0.3, 0, 0), V(1.05, 0, 0), 0.03)
    shaft(m, w, q, -0.42, 1.10)
    m.kind = 'steel'
    pts = [V(1.08, 0, 0), V(1.12, 0.25, 0.02), V(1.10, 0.50, 0.05), V(1.02, 0.72, 0.09)]
    path(m, pts if q == 0 else pts[::3], [(0.004, 0.034), (0.004, 0.032), (0.003, 0.024), (0.002, 0.006)] if q == 0 else [(0.005, 0.034), (0.003, 0.01)], 4, C['steel'], srgb('#77746c'), w, up=X)
    return m


def prop_broom(q):
    m, w = held(q, PROP)
    if q >= 2:
        return tip_only(m, w, srgb('#7d6a4c'), V(-0.1, 0, 0), V(1.3, 0, 0), 0.04)
    shaft(m, w, q, -0.18, 1.02, 0.014)
    m.kind = 'gear'
    path(m, [V(0.95, 0, 0), V(1.08, 0, 0), V(1.33, 0, 0)], [0.022, 0.045, (0.12, 0.05)], 6 if q == 0 else 4, C['hair'], srgb('#8a6f48') / 0.72, w)
    return m


def prop_basket(q):
    m, w = held(q, PROP)
    if q >= 2:
        return tip_only(m, w, srgb('#8a7048'), V(0, -0.15, 0), V(0, 0.15, 0), 0.08)
    m.kind = 'gear'
    n = 9 if q == 0 else 5
    loft(m, [ring(V(0.05, 0, z), X, Y, a, c, n) for z, a, c in ((-0.13, 0.10, 0.14), (0.02, 0.14, 0.19), (0.015, 0.12, 0.17), (-0.05, 0.11, 0.155))], C['straw'], srgb('#8f744a') / 0.78, w, (True, True), crease=40, close=False)
    return m


def prop_bundle(q):
    """Bedding in a sheet, tied in a knot, on the back; and a cardboard case in the left hand."""
    m, w = held(q, PROP)
    if q >= 2:
        box(m, V(-0.16, -0.20, -0.20), V(0.12, 0.20, 0.20), C['plain'], srgb('#a39a84') * 0.85, w, skip='df')
        return m
    m.kind = 'gear'
    n = 9 if q == 0 else 5
    rows = [(-0.25, 0.09, 0.10), (-0.17, 0.17, 0.21), (0.0, 0.19, 0.25), (0.14, 0.14, 0.19), (0.24, 0.05, 0.06)]
    rows = rows if q == 0 else rows[1:4]
    loft(m, [ring(V(-0.05, 0.01 * math.sin(9 * z), z), X, Y, a, c, n) for z, a, c in rows], C['long_skirt'], srgb('#a9a08a') / 0.8, w, (True, True))
    if q == 0:
        path(m, [V(-0.03, 0, 0.22), V(0.10, -0.03, 0.27), V(0.26, -0.05, 0.22)], [0.030, 0.022, 0.018], 5, C['cloth'], srgb('#a9a08a') / 0.85, w)
    return case(m, q)


def case(m, q, tint='#6b4d34'):
    """A case in the left hand."""
    w = (HAND, HAND, 1)
    m.kind = 'leather'
    d, o = ARM_DIR, WRIST
    r = np.stack([X, unit(np.cross(-d, X)), -d], 1)
    c = o + d * (GRIP + 0.20)
    box(m, V(-0.24, -0.075, -0.16), V(0.24, 0.075, 0.16), C['leather'], srgb(tint) / 0.72, w, r=r, t=c)
    if q == 0:
        path(m, [c + r @ V(-0.06, 0, 0.155), c + r @ V(-0.045, 0, 0.20), c + r @ V(0.045, 0, 0.20), c + r @ V(0.06, 0, 0.155)], [0.008] * 4, 4, C['leather'], srgb('#3a2c20'), w)
    return m


def prop_child(q):
    """A small child of a year or two, wrapped, sitting on an arm or lying in a lap."""
    m, w = held(q, PROP)
    m.kind = 'cloth'
    n = (9, 6, 4, 3)[q]
    rows = [(-0.20, 0.07, 0.08), (-0.10, 0.105, 0.11), (0.05, 0.10, 0.105), (0.15, 0.07, 0.085), (0.19, 0.045, 0.045)]
    rows = rows if q == 0 else rows[1::2] if q < 3 else rows[1:2]
    loft(m, [ring(V(0, 0, z), X, Y, a, c, n) for z, a, c in rows], C['cloth'] if q <= 1 else C['plain'], srgb('#8f8a80') / 0.8, w, (True, True))
    if q <= 1:
        m.kind = 'skin'
        loft(m, [ring(V(0.01, 0, z), X, Y, a, a * 0.92, 8 if q == 0 else 5) for z, a in ((0.18, 0.045), (0.23, 0.078), (0.30, 0.088), (0.355, 0.055))], C['plain'], srgb('#cfa088') / 0.85, w, (False, True))
        m.kind = 'cloth'
        loft(m, [ring(V(-0.008, 0, z), X, Y, a, a * 0.95, 8 if q == 0 else 5) for z, a in ((0.285, 0.097), (0.345, 0.075))], C['cloth'], srgb('#a8a294') / 0.8, w, (False, True), tips=(None, V(-0.01, 0, 0.385)), close=False)
        upward(m)
    return m


def cart_wheel(m, q, x, y, r, w, tint):
    n = 14 if q == 0 else 7
    m.kind = 'wood'
    loft(m, [ring(V(x, y + d, r), X, Z, a, a, n) for d, a in ((-0.018, r), (0.018, r), (0.018, r * 0.86), (-0.018, r * 0.86), (-0.018, r))], C['wood'], tint, w, close=False, crease=40)
    if q == 0:
        for k in range(4):
            a = math.pi * k / 4
            tube(m, V(x - r * 0.88 * math.cos(a), y, r - r * 0.88 * math.sin(a)), V(x + r * 0.88 * math.cos(a), y, r + r * 0.88 * math.sin(a)), 0.012, 0.012, 3, C['wood'], tint, w, (False, False))


def prop_handcart(q):
    """A handcart with a family's belongings: its bar at the origin at 0.80 to 0.98 m, the wheels 0.95 m beyond."""
    m, w = held(q, PROP)
    wood, load = srgb('#7a6248') / 0.75, [srgb(c) / 0.8 for c in ('#a39a84', '#7f5f4c', '#5f6870')]
    if q >= 2:
        box(m, V(0.35, -0.38, 0.55), V(1.65, 0.38, 1.12), C['plain'], srgb('#87795f') * 0.85, w, skip='db')
        return m
    m.kind = 'wood'
    box(m, V(0.38, -0.40, 0.56), V(1.62, 0.40, 0.62), C['wood'], wood, w)
    for s in (1, -1):
        box(m, V(0.38, s * 0.40 - 0.015, 0.62), V(1.62, s * 0.40 + 0.015, 0.82), C['wood'], wood, w)
        tube(m, V(0.45, s * 0.28, 0.60), V(-0.02, s * 0.28, 0.93), 0.020, 0.018, 4 if q == 0 else 3, C['wood'], wood, w)
        cart_wheel(m, q, 1.0, s * 0.47, 0.40, w, wood * 0.8)
    tube(m, V(0.0, -0.30, 0.93), V(0.0, 0.30, 0.93), 0.016, 0.016, 5 if q == 0 else 3, C['wood'], wood, w)
    m.kind = 'gear'
    for c, a, t in ((V(0.72, 0.05, 0.86), V(0.28, 0.33, 0.24), load[0]), (V(1.25, -0.08, 0.84), V(0.30, 0.28, 0.20), load[2])):
        n = 8 if q == 0 else 5
        loft(m, [ring(c + V(0, 0, a[2] * z), X, Y, a[0] * k, a[1] * k, n) for z, k in ((-1, 0.8), (-0.3, 1.0), (0.4, 0.86), (0.9, 0.35))], C['long_skirt'], t, w, (True, True))
    m.kind = 'leather'
    box(m, V(1.00, 0.06, 0.90), V(1.50, 0.38, 1.06), C['leather'], load[1], w)
    return m


def prop_pram(q):
    """A pram of the thirties, its bar at the origin at 0.98 m."""
    m, w = held(q, PROP)
    dark = srgb('#3a3c42') / 0.75
    if q >= 2:
        box(m, V(0.20, -0.22, 0.45), V(1.0, 0.22, 0.95), C['plain'], srgb('#3a3c42'), w, skip='db')
        return m
    m.kind = 'leather'
    n = 9 if q == 0 else 5
    loft(m, [ring(V(0.60, 0, z), X, Y, a, c, n, power=2.6) for z, a, c in ((0.44, 0.28, 0.14), (0.54, 0.40, 0.21), (0.74, 0.44, 0.23), (0.73, 0.40, 0.20), (0.62, 0.36, 0.18))], C['leather'], dark, w, (True, True), crease=45, close=False)
    a = np.radians(np.linspace(0, 100, 5 if q == 0 else 3))
    P = [V(0.80 + 0.30 * math.cos(t) * k, 0.235 * s, 0.74 + 0.30 * math.sin(t) * k) for t in a for s, k in ((1, 1), (-1, 1))]
    F = [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(len(a) - 1)]
    uv = C['leather'].at([0.5 + p[1] for p in P], [p[2] - 0.7 for p in P])
    m.add(P, uv, F, dark, w, 60, close=False), m.add(P, uv, [f[::-1] for f in F], dark * 0.7, w, 60, close=False)
    m.kind = 'steel'
    for s in (1, -1):
        tube(m, V(0.22, s * 0.18, 0.70), V(-0.01, s * 0.18, 0.98), 0.009, 0.009, 4 if q == 0 else 3, C['steel'], srgb('#85857f'), w)
        for x in (0.36, 0.86):
            cart_wheel(m, q, x, s * 0.24, 0.17, w, srgb('#4a4a48') / 0.75)
    tube(m, V(-0.01, -0.20, 0.98), V(-0.01, 0.20, 0.98), 0.012, 0.012, 5 if q == 0 else 3, C['steel'], srgb('#5a4a38'), w)
    return m


def prop_tripod(q):
    """The folded mount of a heavy machine gun, its head at the origin, its legs back along -x and forward."""
    m, w = held(q, PROP)
    m.kind, iron = 'steel', srgb('#5a5d55')
    if q >= 2:
        box(m, V(-0.35, -0.12, -0.06), V(0.45, 0.12, 0.10), C['plain'], iron, w, skip='d')
        return m
    n = 5 if q == 0 else 3
    for s in (1, -1):
        tube(m, V(0, s * 0.05, 0.04), V(-0.50, s * 0.16, -0.04), 0.018, 0.015, n, C['steel'], iron, w)
        tube(m, V(-0.34, s * 0.12, -0.02), V(0.30, s * 0.09, 0.06), 0.014, 0.014, n, C['steel'], iron, w)
    tube(m, V(0, 0, 0.04), V(0.52, 0, -0.04), 0.020, 0.016, n, C['steel'], iron, w)
    box(m, V(-0.10, -0.07, 0.02), V(0.14, 0.07, 0.11), C['steel'], iron * 1.1, w)
    return m


def prop_gun(q):
    """The barrel and body of a heavy machine gun, off its mount."""
    m, w = held(q, PROP)
    m.kind, iron = 'steel', srgb('#3c3f3e')
    if q >= 2:
        box(m, V(-0.42, -0.05, -0.06), V(0.70, 0.05, 0.06), C['plain'], iron, w, skip='d')
        return m
    n = 7 if q == 0 else 4
    box(m, V(-0.42, -0.045, -0.085), V(0.12, 0.045, 0.065), C['steel'], iron, w)
    tube(m, V(0.12, 0, 0), V(0.70, 0, 0), 0.040, 0.038, n, C['steel'], iron * 1.1, w)
    tube(m, V(0.70, 0, 0), V(0.78, 0, 0), 0.018, 0.022, n, C['steel'], iron, w)
    return m


def prop_map(q):
    """A folded sheet of a map, 0.46 by 0.34 m, held or lying: x to its upper edge."""
    m, w = held(q, PROP)
    m.kind = 'cloth'
    n = 3 if q == 0 else 1
    ys = np.linspace(-0.23, 0.23, n + 1)
    P = [V(x, y, 0.012 * (i % 2)) for i, y in enumerate(ys) for x in (-0.17, 0.17)]
    F = [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(n)]
    p = np.array(P)
    if np.cross(p[1] - p[0], p[3] - p[0])[2] < 0:
        F = [f[::-1] for f in F]
    uv = C['cloth'].at([0.5 + p_[1] * 2 for p_ in P], [0.5 + p_[0] * 2 for p_ in P]) if q <= 1 else C['plain'].at([0.5] * len(P), [0.5] * len(P))
    m.add(P, uv, F, srgb('#c9c2a4') / 0.85, w, 60, close=False), m.add([p_ - V(0, 0, 0.002) for p_ in P], uv, [f[::-1] for f in F], srgb('#a59f88') / 0.85, w, 60, close=False)
    return m


def prop_phone(q):
    """The handset of a field telephone, along x."""
    m, w = held(q, PROP)
    m.kind, black = 'leather', srgb('#262420') / 0.8
    if q >= 2:
        return tip_only(m, w, black, V(-0.10, 0, 0), V(0.10, 0, 0))
    path(m, [V(-0.095, 0, 0.0), V(-0.05, 0, 0.018), V(0.05, 0, 0.018), V(0.095, 0, 0.0)], [(0.012, 0.010)] * 4, 5 if q == 0 else 3, C['leather'], black, w)
    for x in (-0.095, 0.095):
        tube(m, V(x, 0, 0.008), V(x, 0, -0.030), 0.024, 0.029, 7 if q == 0 else 4, C['leather'], black, w)
    return m


def prop_mine(q):
    """An anti-tank mine: a flat drum 0.32 m across, as the German one of 1935."""
    m, w = held(q, PROP)
    m.kind = 'helmet'
    n = (12, 7, 5, 4)[q]
    loft(m, [ring(V(0, 0, z), X, Y, r, r, n) for z, r in ((-0.045, 0.150), (-0.035, 0.160), (0.020, 0.160), (0.045, 0.105))], C['helmet'] if q <= 1 else C['plain'], srgb('#565b4c') / 0.8, w, (True, True), crease=35)
    return m


def prop_paddle(q):
    """A paddle, held 0.55 m from its upper end; the blade towards -z."""
    m, w = held(q, PROP)
    wood = srgb('#8c6b45') / 0.75
    if q >= 2:
        return tip_only(m, w, wood, V(0, 0, 0.55), V(0, 0, -0.95), 0.05)
    m.kind = 'wood'
    tube(m, V(0, 0, -0.60), V(0, 0, 0.55), 0.016, 0.016, 6 if q == 0 else 3, C['wood'], wood, w)
    loft(m, [ring(V(0, 0, z), X, Y, 0.011, b, 6 if q == 0 else 4) for z, b in ((-0.55, 0.020), (-0.66, 0.075), (-0.90, 0.085), (-0.97, 0.05))], C['wood'], wood, w, (True, True))
    return m


def prop_cutter(q):
    """Wire cutters with long handles, the jaws ahead along x."""
    m, w = held(q, PROP)
    m.kind, iron = 'steel', srgb('#4a4c4a')
    if q >= 2:
        return tip_only(m, w, iron, V(-0.30, 0, 0), V(0.18, 0, 0))
    for s in (1, -1):
        path(m, [V(-0.32, s * 0.11, 0), V(0.02, s * 0.018, 0), V(0.14, s * -0.004 + s * 0.012, 0)], [0.012, 0.012, 0.016], 4 if q == 0 else 3, C['steel'], iron, w)
    return m


def prop_beam(q):
    """A beam or road plank of 4.0 m for two men, its middle at the origin."""
    m, w = held(q, PROP)
    m.kind = 'wood'
    box(m, V(-2.0, -0.10, -0.05), V(2.0, 0.10, 0.05), C['wood'] if q <= 1 else C['plain'], srgb('#9a7c55') / 0.75, w)
    return m


def prop_hammer(q):
    """A sledge hammer: the head at the upper end of a shaft of 0.85 m, the origin 0.55 m below it."""
    m, w = held(q, PROP)
    if q >= 2:
        return tip_only(m, w, srgb('#5a4a38'), V(0, 0, -0.30), V(0, 0, 0.55), 0.05)
    m.kind = 'wood'
    tube(m, V(0, 0, -0.30), V(0, 0, 0.56), 0.017, 0.017, 6 if q == 0 else 3, C['wood'], srgb('#8a6a45') / 0.75, w)
    m.kind = 'steel'
    box(m, V(-0.09, -0.032, 0.50), V(0.09, 0.032, 0.565), C['steel'], srgb('#4a4c4a'), w)
    return m


def prop_plough(q):
    """A light plough of iron and wood for one or two horses: its handles over the origin at 0.93 m, share and mouldboard 0.75 m ahead in the ground, the hook at 1.9 m."""
    m, w = held(q, PROP)
    wood, iron = srgb('#7a6248') / 0.75, srgb('#5a5650') / 0.8
    if q >= 2:
        m.kind = 'wood'
        tube(m, V(-0.05, 0, 0.93), V(0.75, 0, 0.10), 0.05, 0.03, 3, C['plain'], wood, w), tube(m, V(0.55, 0, 0.40), V(1.90, 0, 0.42), 0.035, 0.03, 3, C['plain'], iron, w)
        return m
    n = 5 if q == 0 else 3
    m.kind = 'wood'
    for s in (1, -1):
        path(m, [V(-0.06, s * 0.25, 0.95), V(0.10, s * 0.235, 0.88), V(0.62, s * 0.06, 0.28)], [0.020, 0.021, 0.024], n, C['wood'], wood, w)
    tube(m, V(0.20, -0.21, 0.76), V(0.20, 0.21, 0.76), 0.014, 0.014, n, C['wood'], wood, w)
    m.kind = 'steel'
    path(m, [V(0.55, 0, 0.30), V(0.90, 0, 0.47), V(1.40, 0, 0.45), V(1.90, 0, 0.42)], [(0.022, 0.034)] * 4, 4, C['steel'], iron, w)
    P = [V(0.98, 0.02, -0.08), V(0.62, -0.02, -0.06), V(0.42, -0.24, 0.05), V(0.36, -0.30, 0.26), V(0.62, -0.05, 0.24), V(0.92, 0.02, 0.10)]
    f = [(0, 1, 4, 5), (1, 2, 3, 4)]
    m.add(P, C['steel'].at([0, 0.4, 1, 1, 0.4, 0], [0, 0, 0, 1, 1, 1]), f, iron * 1.2, w, 60, close=False), m.add(P, C['steel'].at([0, 0.4, 1, 1, 0.4, 0], [0, 0, 0, 1, 1, 1]), [k[::-1] for k in f], iron, w, 60, close=False)
    cart_wheel(m, q, 1.45, 0.10, 0.20, w, iron)
    return m


def prop_flail(q):
    """A flail: a staff of 1.5 m along z, held 0.35 m from its end; at its head the swipple hangs on a thong, lying ahead."""
    m, w = held(q, PROP)
    wood = srgb('#8a6a45') / 0.75
    if q >= 2:
        return tip_only(m, w, wood, V(0, 0, -0.35), V(0, 0, 1.15))
    m.kind = 'wood'
    n = 5 if q == 0 else 3
    tube(m, V(0, 0, -0.35), V(0, 0, 1.15), 0.016, 0.015, n, C['wood'], wood, w)
    tube(m, V(0.02, 0, 1.20), V(0.12, 0, 1.78), 0.022, 0.026, n, C['wood'], wood * 0.9, w)
    return m


def prop_rake(q):
    """A wooden hay rake: its head of 0.7 m at the origin, the teeth down, the handle along z."""
    m, w = held(q, PROP)
    wood = srgb('#96764e') / 0.75
    if q >= 2:
        return tip_only(m, w, wood, V(0, 0, 0), V(0, 0, 1.9))
    m.kind = 'wood'
    n = 5 if q == 0 else 3
    tube(m, V(0, 0, 0), V(0, 0, 1.95), 0.015, 0.014, n, C['wood'], wood, w), tube(m, V(0, -0.35, 0), V(0, 0.35, 0), 0.018, 0.018, n, C['wood'], wood, w)
    if q == 0:
        for y in np.linspace(-0.32, 0.32, 9):
            tube(m, V(0, y, 0), V(-0.075, y, -0.015), 0.007, 0.004, 3, C['wood'], wood, w)
    return m


def prop_fork(q):
    """A potato fork: four tines at the origin pointing to -z, the handle along z to 1.1 m."""
    m, w = held(q, PROP)
    wood = srgb('#8a6a45') / 0.75
    if q >= 2:
        return tip_only(m, w, wood, V(0, 0, -0.2), V(0, 0, 1.1))
    m.kind = 'wood'
    n = 5 if q == 0 else 3
    tube(m, V(0, 0, 0.10), V(0, 0, 1.08), 0.016, 0.017, n, C['wood'], wood, w), tube(m, V(0, -0.055, 1.08), V(0, 0.055, 1.08), 0.015, 0.015, n, C['wood'], wood, w)
    m.kind, iron = 'steel', srgb('#55534e') / 0.8
    for y in (-0.09, -0.03, 0.03, 0.09) if q == 0 else (-0.07, 0.07):
        path(m, [V(0, y * 0.3, 0.12), V(0.01, y, 0.06), V(0.03, y, -0.22)], [0.008, 0.008, 0.004], 3, C['steel'], iron, w)
    return m


def prop_sheaf(q):
    """A sheaf of corn 1.1 m long along x, its ears ahead."""
    m, w = held(q, PROP)
    m.kind = 'cloth'
    n = 8 if q == 0 else 5 if q == 1 else 3
    rows = [(-0.50, 0.17), (-0.20, 0.115), (0.0, 0.095), (0.28, 0.14), (0.55, 0.19)]
    rows = rows if q == 0 else rows[::2]
    loft(m, [ring(V(x, 0, 0), Y, Z, r, r, n) for x, r in rows], C['straw'] if q <= 1 else C['plain'], srgb('#b49a5f') / 0.8, w, (True, True))
    return m


PROPS.update(Prop_Plough=prop_plough, Prop_Flail=prop_flail, Prop_Rake=prop_rake, Prop_Fork=prop_fork, Prop_Sheaf=prop_sheaf, Prop_Map=prop_map, Prop_Phone=prop_phone, Prop_Mine=prop_mine, Prop_Paddle=prop_paddle, Prop_Cutter=prop_cutter, Prop_Beam=prop_beam, Prop_Hammer=prop_hammer, Prop_Tripod=prop_tripod, Prop_Gun=prop_gun, Prop_Stick=prop_stick, Prop_Hoe=prop_hoe, Prop_Scythe=prop_scythe, Prop_Broom=prop_broom, Prop_Basket=prop_basket, Prop_Bundle=prop_bundle, Prop_Child=prop_child, Prop_Handcart=prop_handcart, Prop_Pram=prop_pram)
HATS.update(head_bandage=(head_bandage, 9.0), headset=(headset, 1.74))
