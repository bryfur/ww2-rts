"""Civilians: people of villages and towns, at work and on the roads. Loaded by dress.py.

They wear everyday clothes of the late 1930s, not folk costume, which was kept for feasts (a paper on Polish peasant dress in RCIN says so). What people took on the roads of
September 1939: they fled on foot or by any means, cars, bicycles, carts, and most took only what they could carry (US Holocaust Memorial Museum, "Polish refugees leave Warsaw").
The people of the towns of Poland are ONE group here. A good third of many towns were Jews; many dressed as everybody else did, some men wore a long dark coat, cap and beard, and the
best known photographs show mostly these (Facing History, on Vishniac's pictures). So a few coats of that cut are among the variants, and nothing marks anybody. Tones and cut are
judged by eye from general knowledge: a guess, like everything not named above.

SIZE: how large the game draws a model; children are built with larger heads and drawn small."""
import math
import numpy as np
from kit import V, unit, smooth, ring, loft, path, tube, box, ribbon, srgb, TAU
from paint import C, SKIRT_Z
from skel import *
import body as b
import gear as g
from body import X, Y, Z, surf, torso_w, hang, torso_ring, around

tone = lambda h: srgb(h) / 0.80
ON = (HEAD, HEAD, 1)
WOMAN = np.array([(0.735, 1.05, 1.08, 1.02), (0.90, 1.03, 1.10, 1.04), (1.045, 0.86, 0.90, 0.88), (1.18, 0.98, 0.90, 0.90), (1.28, 1.17, 0.90, 0.92), (1.36, 1.02, 0.90, 0.92), (1.45, 0.92, 0.92, 0.90), (1.50, 0.88, 0.88, 0.88)])
OLD = np.array([(0.735, 1.02, 0.98, 1.0), (1.05, 1.18, 0.95, 1.02), (1.25, 1.0, 1.08, 0.97), (1.40, 0.92, 1.14, 0.95), (1.50, 1.0, 1.05, 1.0)])
STOUT = np.array([(0.735, 1.08, 1.04, 1.05), (1.05, 1.42, 1.06, 1.16), (1.25, 1.14, 1.04, 1.06), (1.50, 1.0, 1.0, 1.0)])
SIZE = {}


# ---- What only civilians wear ----
def flat_cap(m, q, tint):
    """The cap of workmen and farmers, east and west."""
    g.dome(m, q, tint, [(1.695, 0.102, 0.108, 0.083), (1.728, 0.110, 0.114, 0.094), (1.768, 0.126, 0.118, 0.112), (1.786, 0.096, 0.090, 0.086)], 1.795)
    g.peak(m, q, tint * 0.92, 1.702, 0.045, 0.014, kind='cloth')


def brimmed(m, q, tint, chart='cloth', kind='cloth', wide=0.055, band=None):
    """A felt hat, or a straw hat with a wider brim."""
    def rim(a):
        return (0.106 + wide, 0.084 + wide, 1.700 - 0.010 * abs(math.cos(a)) + 0.012 * abs(math.sin(a)))
    def step(a):
        return (0.106, 0.084, 1.706)
    g.shell(m, q, tint, 1.815, rim, step, 0.42, chart=chart, kind=kind, inside=False)
    if band is not None and q == 0:
        m.kind = 'cloth'
        loft(m, [ring(V(0.012, 0, z), X, Y, 0.110, 0.088, 12) for z in (1.706, 1.728)], C['cloth'], band, ON)


def scarf(m, q, tint, chart='cloth', under='brown'):
    """A kerchief over the hair, tied under the chin: it stands off the head, is drawn to the knot in folds, and its corner hangs down behind."""
    m.kind = 'cloth'
    if q >= 2:
        return g.dome(m, q, tint, [(1.62, 0.096, 0.122, 0.100)], 1.805)
    nt, nf = (15, 6) if q == 0 else (7, 4)
    P, U = [], []
    for i, a in enumerate(np.linspace(-168, 168, nt)):                       # round the opening for the face, from the chin over the brow to the chin; there from the front to the back of the head
        t, up = math.radians(a), math.cos(math.radians(a))
        edge = float(np.interp(abs(a), (0, 45, 90, 135, 168), (15, 27, 57, 57, 50)))
        for j in range(nf):
            k = j / (nf - 1)
            f = math.radians(edge + (180 - edge) * k ** 1.15)
            off = 1.04 if j == 0 else 1.0                                    # the seam at the edge stands off a little
            if q == 0 and 90 < abs(a) and 0 < j < nf - 1:                    # folds, from the knot up and back
                off += 0.035 * (1 if (i + j) % 2 else -1)
            c, d = math.cos(f), math.sin(f)
            down = 0.190 - 0.075 * float(smooth(0.35, 1.0, k))
            P.append(V(0.008 + (0.108 if c > 0 else 0.126) * c * off, (0.106 - 0.026 * float(smooth(0.45, 0.95, -up))) * d * math.sin(t) * off * (1 - 0.15 * float(smooth(95, 135, abs(a))) * (1 - k) ** 2), 1.690 + (0.116 if up > 0 else down) * d * up * off))
            U.append(C[chart].at(i / (nt - 1), k))
    F = [(i * nf + j, i * nf + j + 1, (i + 1) * nf + j + 1, (i + 1) * nf + j) for i in range(nt - 1) for j in range(nf - 1)]
    p, t = np.array(P), F[(nt // 2) * (nf - 1) + 1]
    if np.cross(p[t[1]] - p[t[0]], p[t[2]] - p[t[0]])[2] < 0:
        F = [f[::-1] for f in F]
    m.add(P, U, F, tint, ON, 60, close=False)
    n = 8 if q == 0 else 5                                                    # her hair at the brow, under it
    w = np.radians(np.linspace(-84, 84, n))
    P = np.concatenate([ring(V(0.008, 0, z), X, Y, f, r, phis=w) for z, f, r in ((1.691, 0.097, 0.086), (1.732 if q == 0 else 1.722, 0.076, 0.070))])
    F = [(j, j + 1, n + j + 1, n + j) for j in range(n - 1)]
    m.add(P, C['hair'].at(np.tile(np.linspace(0, 1, n), 2), np.repeat((0.0, 0.5), n)), F, HAIRS[under], ON, 60, close=False)
    n = 5 if q == 0 else 3                                                    # the corner behind, over the collar
    rows = ((1.690, 0.092, -0.121), (1.590, 0.094, -0.123), (1.485, 0.062, -0.136), (1.385, 0.006, -0.144)) if q == 0 else ((1.690, 0.092, -0.121), (1.560, 0.092, -0.126), (1.385, 0.008, -0.144))
    P, U = [], []
    for i, (z, w, x) in enumerate(rows):
        for j, y in enumerate(np.linspace(-1, 1, n)):
            P.append(V(x + (0.075, 0.075, 0.040, 0)[i] * y * y + (0.006 if j % 2 and 0 < i < len(rows) - 1 else 0), w * y, z))
            U.append(C[chart].at(0.5 + 0.35 * y * w / 0.1, 1 - 0.9 * i / (len(rows) - 1)))
    F = [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(len(rows) - 1) for j in range(n - 1)]
    p, t = np.array(P), F[0]
    if np.cross(p[t[1]] - p[t[0]], p[t[2]] - p[t[0]])[0] > 0:
        F = [f[::-1] for f in F]
    m.add(P, U, F, tint, (HEAD, CHEST, 0.6), 60, close=False)
    if q == 0:                                  # the knot and its two ends
        box(m, V(-0.012, -0.019, -0.018), V(0.014, 0.019, 0.016), C['cloth'], tint * 0.95, ON, t=V(0.088, 0, 1.532), taper=(0.7, 0.7))
        for s, z in ((1, 1.455), (-1, 1.470)):
            q0, q1 = V(0.094, 0.006 * s, 1.535), V(0.112, 0.034 * s, z)
            e = V(0.0, 0.020, 0.010 * s)
            f = [(0, 1, 2), (0, 2, 1)]
            m.add([q0, q1 + e, q1 - e], C[chart].at(np.array([0.4, 0.6, 0.5]), np.array([0.6, 0.0, 0.1])), f, tint * 0.97, (HEAD, CHEST, 0.6), 60, close=False)


def hair(m, q, tint, kind='bun'):
    """A woman's or a child's hair: drawn back into a knot, short, or in a plait."""
    m.kind = 'leather'
    g.dome(m, q, tint, [(1.690, 0.096, 0.106, 0.082), (1.740, 0.092, 0.106, 0.081), (1.782, 0.052, 0.066, 0.048)], 1.794, chart='hair', kind='leather')
    if q > 1:
        return
    n, low = (8 if q == 0 else 5), 1.60 if kind == 'bun' else 1.565
    P, U, F = [], [], []
    for i, (z, bk, w) in enumerate(((low, 0.088, 0.066), (1.650, 0.106, 0.084), (1.705, 0.108, 0.084))):
        P += list(ring(V(0.010, 0, z), X, Y, 0.09, w, back=bk, phis=np.radians(np.linspace(78, 282, n))))
        U += list(C['hair'].at(np.linspace(0, 1, n), np.full(n, i / 2)))
    F = [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(2) for j in range(n - 1)]
    p, t = np.array(P), F[n // 2]
    if np.cross(p[t[1]] - p[t[0]], p[t[2]] - p[t[0]])[0] > 0:
        F = [f[::-1] for f in F]
    m.add(P, U, F, tint, ON, 60, close=False)
    if kind == 'bun':
        path(m, [V(-0.092, 0, 1.655), V(-0.128, 0, 1.650), V(-0.150, 0, 1.646)], [0.030, 0.036, 0.014], 6 if q == 0 else 4, C['hair'], tint, ON)
    elif kind == 'plait':
        path(m, [V(-0.090, 0, 1.60), V(-0.118, 0, 1.52), V(-0.135, 0, 1.40), V(-0.140, 0, 1.30)], [0.022, 0.024, 0.019, 0.006], 5 if q == 0 else 3, C['hair'], tint, (HEAD, CHEST, 0.5))


def beard(m, q, tint, long=0.0):
    if q > 1:
        return
    m.kind = 'leather'
    n = 7 if q == 0 else 4
    P, U = [], []
    for i, (z, f, w) in enumerate(((1.528 - long, 0.066, 0.040), (1.565, 0.096, 0.064), (1.603, 0.100, 0.073))):
        P += list(ring(V(0.012, 0, z), X, Y, f, w, back=f, phis=np.radians(np.linspace(-86, 86, n))))
        U += list(C['hair'].at(np.linspace(0, 1, n), np.full(n, i / 2)))
    F = [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(2) for j in range(n - 1)]
    p, t = np.array(P), F[n // 2]
    if np.cross(p[t[1]] - p[t[0]], p[t[2]] - p[t[0]])[0] < 0:
        F = [f[::-1] for f in F]
    m.add(P, U, F, tint, ON, 60, close=False)


def skirt_w(p):
    """A long skirt hangs from the hips but lies on the thighs, and below the knee it goes with the shins: so that it folds when she bends, sits or kneels."""
    s = int(p[1] < 0)
    side = float(np.clip(abs(p[1]) / 0.06, 0.55, 1))
    if p[2] > 0.60:
        return (HIPS, THIGH + LEG[s], 1 - 0.95 * side * float(smooth(1.0, 0.72, p[2])))
    return (THIGH + LEG[s], SHIN + LEG[s], 1 - 0.75 * float(smooth(0.60, 0.40, p[2])))


def ahead(r, z):
    """Wider before the shins, which would else come through at every step."""
    r[:, 0] += 0.030 * float(smooth(0.80, 0.45, z)) * np.clip(r[:, 0] / 0.12, 0, 1)


def skirt(m, q, tint, hem=0.36, flare=0.055, chart='long_skirt'):
    """A long skirt from the waist to the calf; it goes along with both legs."""
    m.kind = 'cloth'
    if q >= 2:
        ph = around(6 if q == 2 else 4)
        zs = [hem, 1.05]
    else:
        ph = around(14 if q == 0 else 8)
        zs = [hem, 0.52, 0.70, 0.88, 1.0, 1.055] if q == 0 else [hem, 0.75, 1.05]
    rows = []
    for z in zs:
        r = torso_ring(max(z, 0.735), ph, 0.006 + flare * float(smooth(1.0, hem, z)))
        if q == 0 and z < 0.9:                  # deep folds
            k = 1 + 0.045 * float(smooth(0.9, hem, z)) * np.sin(np.arange(len(ph)) * 2.9)
            r[:, :2] *= k[:, None]
        ahead(r, z)
        r[:, 2] = z
        rows.append(r)
    loft(m, rows, C[chart] if q <= 1 else C['plain'], tint * (1 if q <= 1 else 0.9), lambda p: skirt_w(p) if p[2] < 1.0 else torso_w(p), vs=[(z - 0.34) / 0.715 for z in zs])


def apron(m, q, tint, low=0.50):
    """Laid over the skirt point for point, so that it folds with it: the same angles, heights and folds."""
    if q > 1:
        return
    m.kind = 'cloth'
    n, side = (14, 2) if q == 0 else (8, 1)
    ph, zs = around(n), (0.40, 0.52, 0.70, 0.88, 1.0, 1.055) if q == 0 else (0.42, 0.75, 1.05)
    mid = int(np.argmin(np.abs(np.angle(np.exp(1j * ph)))))
    pick, P, U = [(mid + k) % n for k in range(-side, side + 1)], [], []
    for z in zs:
        r = torso_ring(max(z, 0.735), ph, 0.019 + 0.058 * float(smooth(1.0, 0.36, z)))
        if q == 0 and z < 0.9:
            r[:, :2] *= (1 + 0.045 * float(smooth(0.9, 0.36, z)) * np.sin(np.arange(n) * 2.9))[:, None]
        ahead(r, z)
        r[:, 2] = z
        P += [r[k] for k in pick]
        U += list(C['canvas'].at(np.linspace(0, 1, len(pick)), np.full(len(pick), (z - 0.40) / 0.66)))
    k = len(pick)
    F = [(i * k + j, i * k + j + 1, (i + 1) * k + j + 1, (i + 1) * k + j) for i in range(len(zs) - 1) for j in range(k - 1)]
    p, t = np.array(P), F[k // 2]
    if np.cross(p[t[1]] - p[t[0]], p[t[2]] - p[t[0]])[0] < 0:
        F = [f[::-1] for f in F]
    m.add(P, U, F, tint, lambda p: skirt_w(p) if p[2] < 1.0 else torso_w(p), 60, close=False)


def shawl(m, q, tint):
    """A wool shawl round the shoulders."""
    if q > 2:
        return
    m.kind = 'cloth'
    ph = around((12, 7, 5)[q])
    r = [torso_ring(1.20, ph, 0.030), torso_ring(1.33, ph, 0.040), torso_ring(1.43, ph, 0.034), torso_ring(1.495, ph, 0.014)]
    r[0][:, 2] -= 0.05 * np.abs(np.cos(ph))     # longer before and behind
    for k in (1, 2):
        r[k][:, 1] *= 1.16
    if q:
        r = r[::3]
    loft(m, r, C['cloth'] if q <= 1 else C['plain'], tint, lambda p: (CHEST, CLAV + ARM[int(p[1] < 0)], 0.75))


# ---- People ----
SKINS = [tone('#c79a7c'), tone('#b98a69'), tone('#d0a88c'), tone('#c08f70')]
HAIRS = dict(dark=tone('#33261c'), brown=tone('#5a412c'), fair=tone('#a08355'), grey=tone('#8d8880'), white=tone('#b9b5ac'))


def person(q, d):
    """d: a table: shape, skin, face, head (function of mesh and level), top (chart, skirt chart or None, tint, cut), legs or skirt, shoes, more things."""
    from kit import Mesh
    from dress import settle
    m = Mesh()
    b.SHAPE, b.THICK, b.FACE = d.get('shape'), d.get('thick', 0.0), b.FACES[d.get('face', 0)]
    s = SKINS[d.get('skin', 0)]
    big = d.get('head_size', 1.0)
    b.FACE_CHART = 'head_soft' if 'skirt' in d or big > 1 else 'head'
    start = 0
    b.head(m, q, s, d.get('covered', 1.74))
    for f in d['head']:
        f(m, q)
    if big != 1.0:                              # a child's head
        m.p = [np.where((np.arange(len(p)) >= 0)[:, None], V(0, 0, 1.53) + (p - V(0, 0, 1.53)) * big, p) for p in m.p]
    b.hands(m, q, s)
    chart, low, tint, cut = d['top']
    b.jacket(m, q, tint, chart, low, **dict(cut, thick=b.THICK))
    b.sleeves(m, q, d.get('sleeves', tint), grow=d.get('arm', 1.0))
    if d.get('collar') is not None:
        b.collar(m, q, d['collar'], 'cloth', high=0.034)
    if 'skirt' in d:
        st, hem, chart = d['skirt']
        skirt(m, q, st, hem, d.get('flare', 0.055), chart)
        if q < 3:
            b.legs_bare(m, q, d['stockings'])
        b.pelvis(m, q, st)
        b.boots(m, q, d['shoes'], shaft=0.12)
    else:
        lt = d['legs']
        b.trousers(m, q, lt, low=0.388 if d.get('tall') else 0.10, shins=d['shoes'] if d.get('tall') else lt, grow=d.get('leg', 1.0))
        b.pelvis(m, q, lt, full=low is None)
        b.boots(m, q, d['shoes'], shaft=0.405 if d.get('tall') else 0.17)
    for f in d.get('more', ()):
        f(m, q)
    b.SHAPE, b.THICK, b.FACE_CHART = None, 0.0, 'head'
    return settle(m)


has = lambda f, *a, **k: lambda m, q: f(m, q, *a, **k)
JACKET, COAT, KAPOTA = dict(hem=0.74), dict(hem=0.42, z0=0.34, flare=0.040), dict(hem=0.30, z0=0.34, flare=0.050)


def man(hat, coat, legs, shoes='#3a2f27', tall=False, shirt=None, **k):
    """shirt: he works in his shirt sleeves, with a waistcoat of the colour `coat` if there is one."""
    d = dict(head=[hat] if hat else [], covered=1.74 if hat else 9.0, legs=tone(legs), shoes=tone(shoes), tall=tall, collar=tone(shirt or coat))
    if shirt:
        d.update(top=('vest_upper' if coat else 'blouse_upper', None, tone(coat or shirt), {}), sleeves=tone(shirt))
    else:
        d.update(top=('suit_upper', 'suit_skirt', tone(coat), JACKET))
    d.update(k)
    return d


def long_coat(hat, coat, legs, cut=COAT, chart='coat_upper', **k):
    return dict(dict(head=[hat], legs=tone(legs), shoes=tone('#2c2622'), collar=tone(coat), top=(chart, 'coat_skirt', tone(coat), cut), thick=0.010, arm=1.08), **k)


def woman(cover, top, skirt_, apron_=None, hem=0.36, chart='blouse_upper', low='long_skirt', stockings='#8a6f5c', shoes='#3a2f27', **k):
    d = dict(shape=WOMAN, arm=0.86, head=[cover], top=(chart, None, tone(top), {}), collar=tone(top), skirt=(tone(skirt_), hem, low), stockings=tone(stockings), shoes=tone(shoes), covered=1.74)
    d['more'] = ([has(apron, tone(apron_))] if apron_ else []) + list(k.pop('more', ()))
    return dict(d, **k)


cap, felt, straw = (lambda h: has(flat_cap, tone(h))), (lambda h, band='#2a2522': has(brimmed, tone(h), band=tone(band))), (lambda h='#b79a5c': has(brimmed, tone(h), 'straw', 'cloth', 0.085, tone('#4a3b2c')))
kerchief, bun, plait, bob = (lambda h, *more: has(scarf, tone(h), *more)), (lambda c: has(hair, HAIRS[c], 'bun')), (lambda c: has(hair, HAIRS[c], 'plait')), (lambda c: has(hair, HAIRS[c], 'bob'))
whiskers = lambda c, long=0.0: has(beard, HAIRS[c], long)


def with_(d, *more, **k):
    return dict(d, more=list(d.get('more', ())) + list(more), **k)


# Colours by country: farms and work, towns. Women's aprons and kerchiefs carry what little colour there is.
PEOPLE = {
    'PolishFarmMan': [man(cap('#5b5344'), '#5a4f40', '#5d584b', tall=True, shirt='#bdb39a', face=0), man(cap('#4a463d'), None, '#6b6350', shirt='#c4baa1', tall=True, face=1, skin=1), man(straw(), None, '#756b55', shirt='#cbc1a8', face=2, skin=1),
                      man(cap('#554a3b'), '#5e5443', '#4e4a41', tall=True, face=3)],
    'PolishFarmWoman': [woman(kerchief('#75564c', 'kerchief'), '#b3a68c', '#5d4a44', '#a9a08a'), woman(kerchief('#b8ab8e'), '#6f7a70', '#4d4f58', '#8b8f8d', face=1, skin=1), woman(kerchief('#5f6872', 'kerchief'), '#a08e78', '#6b5442', '#b5ab95', face=2), woman(bun('fair'), '#a79a83', '#54594d', '#9b7f63', face=3)],
    'PolishTownMan': [man(felt('#54504a'), '#57544e', '#504d48', face=0), man(felt('#4c453c'), '#6a5f50', '#5b5347', face=1), long_coat(cap('#2f2c2a'), '#35322f', '#37342f', KAPOTA, 'capote_upper', face=2, more=[whiskers('dark')]), man(cap('#57534a'), '#4d5157', '#4a4a48', face=3, skin=2),
                      long_coat(felt('#33302d'), '#4a4742', '#45423d', face=1, skin=2), man(None, '#625a4d', '#57524a', face=2)],
    'PolishTownWoman': [woman(bun('brown'), '#8f8476', '#5a5348', chart='dress_upper', low='dress_skirt', hem=0.42, flare=0.040), woman(felt('#5b4a45', '#3a2f2c'), '#6d5c55', '#6d5c55', chart='suit_upper', hem=0.44, flare=0.035, face=1), woman(bob('dark'), '#6e747b', '#6e747b', chart='dress_upper', low='dress_skirt', hem=0.44, flare=0.040, face=2),
                        woman(kerchief('#6b655c'), '#5a5650', '#48453f', face=3), woman(bob('fair'), '#a0795f', '#6a5f52', hem=0.43, flare=0.038, skin=2)],
    'PolishOldMan': [man(cap('#46423a'), '#544c40', '#4f4a40', tall=True, shape=OLD, more=[whiskers('grey', 0.02)]), man(felt('#4a4640'), '#4c4842', '#46433d', shape=OLD, face=2), long_coat(cap('#2f2c2a'), '#3a3733', '#37342f', KAPOTA, 'capote_upper', shape=OLD, face=1, more=[whiskers('white', 0.035)])],
    'PolishOldWoman': [woman(kerchief('#4b4641', 'cloth', 'grey'), '#514b46', '#403c39', '#6f6a62', shape=OLD * V(1, 1.04, 1.04, 0.96), more=[has(shawl, tone('#6a5f55'))]), woman(kerchief('#6a6154', 'kerchief', 'grey'), '#5c564f', '#4a4541', shape=OLD * V(1, 1.04, 1.04, 0.96), face=1, more=[has(shawl, tone('#4f5359'))])],
    'PolishBoy': [man(cap('#5b5344'), '#5f5647', '#5a5346', leg=0.86, arm=0.88, head_size=1.20), man(None, None, '#6b6250', shirt='#b8ae96', leg=0.86, arm=0.88, head_size=1.22, face=1)],
    'PolishGirl': [woman(plait('fair'), '#a98f7c', '#a98f7c', chart='dress_upper', low='dress_skirt', hem=0.56, flare=0.045, head_size=1.20, stockings='#b08d74'), woman(plait('dark'), '#727a80', '#727a80', chart='dress_upper', low='dress_skirt', hem=0.56, flare=0.045, head_size=1.20, face=2, stockings='#6b5f55')],
    'GermanFarmMan': [man(cap('#4c4d48'), '#4d5148', '#5a5a52', tall=True, shirt='#c0b8a4'), man(felt('#4f5546', '#33372c'), '#5b5f50', '#56564e', tall=True, face=1), man(None, None, '#5d6368', shirt='#8d97a0', face=2, skin=1)],
    'GermanFarmWoman': [woman(kerchief('#c2b9a3'), '#6f7f8c', '#4e5a68', '#c0b7a2'), woman(bun('fair'), '#93806c', '#5c5348', '#848f94', face=1, chart='dress_upper'), woman(kerchief('#7d8a94', 'kerchief'), '#8a8375', '#54504a', '#a99f8b', face=3)],
    'GermanTownMan': [man(felt('#5a5650'), '#5d5a55', '#53514d'), man(cap('#4b4a47'), '#5c6166', '#4c4c4a', face=1), long_coat(felt('#4a4844'), '#6b6558', '#4b4945', face=3), man(None, '#6b6457', '#5b574e', face=2)],
    'GermanTownWoman': [woman(bob('fair'), '#6d757e', '#6d757e', chart='dress_upper', low='dress_skirt', hem=0.45, flare=0.038), woman(felt('#4c505a', '#2c2f36'), '#5b5f68', '#5b5f68', chart='suit_upper', hem=0.45, flare=0.034, face=1), woman(bun('brown'), '#a58f78', '#5f574c', hem=0.43, face=2)],
    'GermanBoy': [man(None, None, '#4a4640', shirt='#8d8775', leg=0.86, arm=0.88, head_size=1.20), man(cap('#53524c'), '#5f6058', '#54534b', leg=0.86, arm=0.88, head_size=1.20, face=1)],
    'GermanGirl': [woman(plait('fair'), '#8f7d86', '#8f7d86', chart='dress_upper', low='dress_skirt', hem=0.57, flare=0.045, head_size=1.20, stockings='#c4b9a6'), woman(plait('brown'), '#7f8f86', '#7f8f86', chart='dress_upper', low='dress_skirt', hem=0.57, flare=0.045, head_size=1.20, face=1, stockings='#c4b9a6')],
    'FrenchFarmMan': [man(has(g.beret, tone('#2f3136'), False), '#5e6166', '#5f625f', shirt='#8fa0ab', skin=1), man(cap('#5d584c'), '#4f6275', '#5b5d5a', face=1, skin=1), man(straw(), None, '#5a6470', shirt='#a9b3b5', face=2, skin=1)],
    'FrenchFarmWoman': [woman(bun('dark'), '#4c4a4c', '#3f3d3f', '#6f7f90'), woman(kerchief('#b7ab95'), '#77808a', '#50535a', '#8d95a0', face=1, skin=1)],
    'FrenchTownMan': [man(has(g.beret, tone('#26272b'), False), '#55585e', '#4d4e50'), man(felt('#5b564d'), '#686254', '#57534a', face=1), long_coat(felt('#47443f'), '#5a564d', '#48453f', face=2)],
    'FrenchTownWoman': [woman(bob('dark'), '#775852', '#775852', chart='dress_upper', low='dress_skirt', hem=0.46, flare=0.038), woman(felt('#6a5a4a', '#3a3029'), '#7d7466', '#7d7466', chart='suit_upper', hem=0.46, flare=0.034, face=1)],
    'EasternFarmMan': [man(cap('#4c463b'), None, '#5b5648', tall=True, shirt='#c8bea6', skin=1), man(straw('#a98f5c'), None, '#6d6552', shirt='#d0c7b0', face=1, skin=1), man(cap('#3f3b34'), '#57503f', '#4f4a3f', tall=True, face=2, more=[whiskers('brown')])],
    'EasternFarmWoman': [woman(kerchief('#c4b594'), '#cabfa6', '#5b3f3a', '#75503f', hem=0.34), woman(kerchief('#6b4a40', 'kerchief'), '#c2b79d', '#464a55', '#a99c80', hem=0.34, face=1, skin=1), woman(kerchief('#e0d6bd'), '#8f8a78', '#54483c', face=2)],
}
# In the cold: a coat over it, a shawl over the kerchief. Made from the summer people.
def wintry(d, colour):
    if 'skirt' in d:
        st, hem, chart = d['skirt']             # farm women: a thick jacket over the skirt; else a coat, whose skirt takes the place of the frock's
        short = d.get('jacket')
        return dict(d, more=[has(shawl, tone('#6a6058'))], thick=0.012, arm=0.98, collar=tone(colour), sleeves=tone(colour), top=('capote_upper', 'suit_skirt', tone(colour), dict(hem=0.80, flare=0.075)) if short else ('capote_upper', None, tone(colour), {}),
                    skirt=d['skirt'] if short else (tone(colour), min(hem, 0.44), 'coat_skirt'))
    return dict(d, top=('coat_upper', 'coat_skirt', tone(colour), COAT), thick=0.010, arm=1.08, collar=tone(colour), sleeves=tone(colour))


# Farm people keep to browns and greys, townspeople to dark cloth; a hat instead of straw, a cap for whoever went bareheaded, muffler and thick stockings for children.
WARM = dict(FarmMan=('#59503f', '#4c4a45'), FarmWoman=('#5d5244', '#4f4c4c'), TownMan=('#403f40', '#55504a', '#46484b'), TownWoman=('#504547', '#4b4c50', '#5a5143'), OldMan=('#46423c', '#3c3b3b'), OldWoman=('#423d3a', '#4c4741'), Boy=('#57503f', '#4b4d52'), Girl=('#64504c', '#52585e'))
SHADE = dict(German=0.98, French=1.0, Eastern=1.08, Polish=1.0)


def cold(d, who, colour, k):
    """One of the summer people in the cold."""
    d = wintry(dict(d, jacket=who == 'FarmWoman'), colour)
    head = list(d['head'])
    if 'skirt' in d:
        if who in ('TownWoman', 'Girl') and k % 2:       # a felt hat or a knitted cap instead of bare hair
            head = head + [has(g.beret, tone('#6a4a44' if who == 'Girl' else '#4a4446'), False)] if who == 'Girl' else head
        d = dict(d, stockings=tone('#4a423c'))
    elif not head or who == 'Boy':
        head = [has(g.beret, tone('#4a4e57'), False)] if who == 'Boy' and k % 2 else [cap('#45423c')]
    elif who == 'FarmMan' and k % 2:
        head = [has(g.ushanka, tone('#5a4f42'), tone('#6f6355'))] if k == 1 else head
    more = [has(shawl, tone(('#6d4b44', '#596066', '#6d6650')[k % 3]))] if who in ('Boy',) else []
    return with_(dict(d, head=head, covered=1.74), *more)


for land in ('Polish', 'German', 'French', 'Eastern'):
    for who, tones in WARM.items():
        if land + who in PEOPLE:
            some = PEOPLE[land + who][:3 if 'Town' in who else 2]
            PEOPLE[f'{land}{who}Winter'] = [cold(d, who, '#%02x%02x%02x' % tuple(min(255, int(int(tones[i % len(tones)][n:n + 2], 16) * SHADE[land])) for n in (1, 3, 5)), i) for i, d in enumerate(some)]
for name in PEOPLE:                             # size of the figure as the game draws it; the skeleton is that of a man of 1.75 m
    SIZE[name] = 0.98 if 'OldMan' in name else 0.90 if 'OldWoman' in name else 0.93 if 'Woman' in name else 0.72 if 'Boy' in name else 0.70 if 'Girl' in name else 1.0
def one(d):
    f = lambda q: person(q, d)
    f.who = d                                   # for wardrobe.py
    return f


LOOKS = {name: [one(d) for d in v] for name, v in PEOPLE.items()}
