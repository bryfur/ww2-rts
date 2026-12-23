"""Mules, on the horse's skeleton and with its movements (HorseWalk, HorseStand, HorseGraze ...). Loaded by horse.py.

A pack mule stood 14 3/4 to 15 1/2 hands high, 1.50 to 1.57 m, and weighed 450 to 540 kg (US Army FM 25-7, 1944, found by search); mules of French breeds carried mountain guns with 150 to 180 kg in all, the pack
saddle alone 20 to 35 kg (bulgarianartillery.it). SIZE: drawn at 0.96 of the riding horse of 1.55 m. Long ears, a clipped mane, a thin tail with a tuft, pale muzzle and belly: general knowledge. The Italian army's own
pack saddle was not found described: a pad, two wooden arches and boards, straps before and behind, from memory of such saddles; loads after what mountain troops had to carry.

Mule      led in a halter, bare.
MulePack  .0 and .4 chests of ammunition, .1 sacks and a tent, .2 the barrel of a mountain gun, .3 its wheels, .5 the empty saddle, .6 hay and blankets
Led by a man in the movement LeadHorse, who walks at its left: 1.00 m ahead of its middle and 0.40 m to the left."""
import math
import numpy as np
from kit import Mesh, V, unit, smooth, ring, loft, path, tube, box, ribbon, srgb, TAU
from paint import C
import horse as h
from horse import BARREL, HEAD, HEAD_AT, HEAD_DIR, X, Y, Z, over, band, blanket, bridle, coat

SIZE = {'Mule': 0.96, 'MulePack': 0.96}
ON = (BARREL, BARREL, 1)
COATS = {'brown': (srgb('#4a3a2d'), srgb('#2a231e'), srgb('#211b17')), 'dark': (srgb('#3a302a'), srgb('#241e1a'), srgb('#1d1816')), 'black': (srgb('#2f2a27'), srgb('#25201d'), srgb('#1b1817')),
         'bay': (srgb('#5a4433'), srgb('#2c241e'), srgb('#231c18')), 'gray': (srgb('#6d6a64'), srgb('#47433f'), srgb('#3b3835')), 'dun': (srgb('#6d5a43'), srgb('#3a3028'), srgb('#2f2721'))}
PALE = srgb('#8f806b') / 0.8
LEATHER, WOOD, ROPE, OLIVE, SACK, STEEL = srgb('#5a4131') / 0.72, srgb('#5b4732') / 0.8, srgb('#8d7f62') / 0.8, srgb('#62654f') / 0.8, srgb('#8b8066') / 0.8, srgb('#565b52') / 0.8


def body(q, colour):
    m = Mesh()
    coat(m, q, *[c / 0.8 for c in COATS[colour]], heavy=-0.12, mule=True)
    if q <= 1:                                  # pale about the muzzle and under the belly
        for k in range(len(m.p)):
            p = m.p[k]
            along = (p - HEAD_AT) @ HEAD_DIR
            w = smooth(0.40, 0.50, along) * (p[:, 0] > 1.2) * 0.75 + smooth(0.95, 0.86, p[:, 2]) * (np.abs(p[:, 1]) < 0.20) * (np.abs(p[:, 0]) < 0.36) * (p[:, 2] > 0.80) * 0.5
            m.tint[k] = np.array(m.tint[k]) * (1 - w[:, None]) + PALE * w[:, None]
    bridle(m, q, LEATHER, reins=False)
    if q == 0:                                  # the rope he is led by hangs from the chin to the left
        a = HEAD_AT + HEAD_DIR * 0.44 + V(-0.06, 0.0, -0.05)
        path(m, [a, a + V(-0.02, 0.07, -0.13), a + V(-0.06, 0.12, -0.25)], [0.008, 0.008, 0.007], 3, C['canvas'], ROPE, (HEAD, HEAD, 1))
    return m


def saddle(m, q):
    """Pad, two arches of wood joined by boards, girth, breast strap and breeching."""
    m.kind = 'gear'
    blanket(m, q, srgb('#77715c') / 0.8, -0.46, 0.20, 66, 0.030, steps=8 if q == 0 else 4 if q == 1 else 2, chart='canvas')
    if q >= 2:
        return
    m.kind = 'wood'
    for s in (1, -1):
        for a in ((22, 50) if q == 0 else (36,)):       # boards along the back
            p0, n = over(-0.42, s * a, 0.055)
            p1, _ = over(0.14, s * a, 0.055)
            path(m, [p0, p1], [(0.045, 0.012)] * 2, 4, C['wood'], WOOD, ON, up=n)
        if q == 0:
            for x in (-0.34, 0.06):
                p0, _ = over(x, s * 58, 0.075)
                tube(m, p0, V(x, -s * 0.035, 1.645), 0.016, 0.014, 4, C['wood'], WOOD, ON)
    if q == 0:
        m.kind = 'leather'
        for x in (-0.30, 0.04):
            band(m, x, LEATHER, 0.050, steps=12, off=0.036)
        for a, x in ((np.linspace(-80, 80, 7), 1), (np.linspace(100, 260, 7), -1)):        # before the breast and behind the thighs
            pts = [V((0.44 if x > 0 else -0.50) + 0.36 * math.cos(math.radians(k)), 0.27 * math.sin(math.radians(k)), 1.14 if x > 0 else 1.10) for k in a]
            ribbon(m, pts, [V(math.cos(math.radians(k)), math.sin(math.radians(k)), 0) for k in a], 0.045, C['strap'], LEATHER, h.body_w, 0.004, sides=False)
        for s in (1, -1):
            ribbon(m, [V(0.42, s * 0.268, 1.14), over(0.12, s * 66, 0.035)[0]], [V(0, s, 0)] * 2, 0.030, C['strap'], LEATHER, h.body_w, 0.004, sides=False)
            ribbon(m, [V(-0.52, s * 0.268, 1.10), over(-0.42, s * 62, 0.035)[0]], [V(0, s, 0)] * 2, 0.030, C['strap'], LEATHER, h.body_w, 0.004, sides=False)


def lash(m, q, x, wide, side, narrow, top, low=1.04):
    """A rope over the load: up its side to `side`, over to the top, which is `narrow` wide, and down again."""
    if q == 0:
        half = [V(x, wide * 0.96, low), V(x, wide, (low + side) / 2), V(x, wide, side), V(x, narrow, top)]
        m.kind = 'gear'
        path(m, [p * V(1, -1, 1) for p in half] + half[::-1], [0.009] * 8, 3, C['canvas'], ROPE, ON, (False, False))


def chests(m, q):
    m.kind = 'wood' if q <= 1 else 'cloth'
    for s in (1, -1):
        for k in ((0, 1) if q == 0 else (0,)):
            x0, x1 = ((-0.42, -0.15), (-0.13, 0.14))[k] if q == 0 else (-0.42, 0.14)
            box(m, V(x0, -0.095, -0.20), V(x1, 0.095, 0.20), C['wood'] if q <= 1 else C['plain'], OLIVE * (1 - 0.06 * k), ON, t=V(0, s * 0.415, 1.30), skip='' if q == 0 else 'd')
    if q <= 1:
        m.kind = 'gear'
        path(m, [V(-0.40, 0, 1.620), V(0.12, 0, 1.620)], [(0.150, 0.075)] * 2, 6 if q == 0 else 4, C['canvas'], SACK, ON, up=Z)
    lash(m, q, -0.28, 0.516, 1.508, 0.150, 1.700, 1.09), lash(m, q, 0.0, 0.516, 1.508, 0.150, 1.700, 1.09)


def sacks(m, q):
    m.kind = 'gear' if q <= 1 else 'cloth'
    n = (8, 5, 4, 3)[q]
    for s in (1, -1):
        rows = [ring(V(-0.14, s * 0.395, z), X, Y, 0.30 * k, 0.130 * k, n, power=2.6) for z, k in (((1.02, 0.7), (1.12, 1.0), (1.36, 0.95), (1.50, 0.55)) if q == 0 else ((1.04, 0.95), (1.48, 0.75)))]
        loft(m, rows, C['canvas'] if q <= 1 else C['plain'], SACK * (1.0 if s > 0 else 0.88), ON, (True, True), crease=70)
    if q <= 2:
        path(m, [V(-0.52, 0, 1.655), V(0.24, 0, 1.655)], [0.115] * 2, (8, 5, 3)[q], C['canvas'] if q <= 1 else C['plain'], OLIVE, ON)
    lash(m, q, -0.26, 0.522, 1.400, 0.050, 1.776), lash(m, q, -0.02, 0.522, 1.400, 0.050, 1.776)


def barrel(m, q):
    """The barrel of a mountain gun, lying along the back on the arches."""
    m.kind = 'steel' if q <= 1 else 'cloth'
    ch = C['steel'] if q <= 1 else C['plain']
    n = (10, 6, 4, 3)[q]
    path(m, [V(-0.52, 0, 1.705), V(-0.30, 0, 1.705), V(-0.28, 0, 1.705), V(0.42, 0, 1.705)] if q == 0 else [V(-0.52, 0, 1.635), V(0.42, 0, 1.635)], [0.092, 0.092, 0.066, 0.052] if q == 0 else [0.085, 0.055], n, ch, STEEL, ON)
    if q == 0:
        box(m, V(-0.62, -0.075, 1.630), V(-0.50, 0.075, 1.780), ch, STEEL * 0.9, ON)
    if q <= 1:
        m.kind = 'leather'
        for s in (1, -1):                       # tools and sights in cases at the sides
            box(m, V(-0.36, -0.060, -0.13), V(0.04, 0.060, 0.13), C['pouch'], LEATHER * 0.9, ON, t=V(0, s * 0.375, 1.27))
    lash(m, q, -0.30, 0.440, 1.400, 0.055, 1.785, 1.14), lash(m, q, 0.0, 0.440, 1.400, 0.045, 1.765, 1.14)


def wheels(m, q):
    """The two wheels of a mountain gun, one hung on either side."""
    r = 0.40
    for s in (1, -1):
        c = V(-0.14, s * 0.400, 1.34)
        m.kind = 'wood' if q <= 1 else 'cloth'
        if q >= 2:
            tube(m, c - Y * 0.03, c + Y * 0.03, r, r, 5 if q == 2 else 3, C['plain'], STEEL, ON)
            continue
        n = 14 if q == 0 else 8
        a = np.arange(n + 1) * TAU / n
        pts = [c + V(r * math.cos(k), 0, r * math.sin(k)) for k in a]
        k = 4 if q == 0 else 3
        loft(m, [ring(p, V(math.cos(t), 0, math.sin(t)), Y, 0.032, 0.026, k, start=math.pi / 4) for p, t in zip(pts, a)], C['wood'], STEEL, ON, crease=60)
        for i in range(8 if q == 0 else 3):
            t = i * TAU / (8 if q == 0 else 3)
            e = c + V(math.cos(t), 0, math.sin(t)) * (r - 0.02)
            tube(m, c, e, 0.020, 0.016, 3, C['wood'], STEEL * 0.95, ON, (False, False))
        tube(m, c - Y * 0.07, c + Y * 0.07, 0.055, 0.050, 6 if q == 0 else 4, C['wood'], STEEL * 0.9, ON)
    if q <= 1:
        m.kind = 'gear'
        path(m, [V(-0.42, 0, 1.600), V(0.14, 0, 1.600)], [(0.120, 0.055)] * 2, 6 if q == 0 else 4, C['canvas'], OLIVE, ON, up=Z)


def hay(m, q):
    m.kind = 'gear' if q <= 1 else 'cloth'
    n = (9, 6, 4, 3)[q]
    for s in (1, -1):
        rows = [ring(V(-0.14 + dx, s * 0.400, 1.28), Y, Z, 0.150 * k, 0.215 * k, n) for dx, k in (((-0.34, 0.75), (-0.26, 1.0), (0.26, 1.0), (0.34, 0.75)) if q == 0 else ((-0.32, 0.95), (0.32, 0.95)))]
        loft(m, rows, C['straw'] if q <= 1 else C['plain'], srgb('#82764f') / 0.8, ON, (True, True), crease=60)
    if q <= 1:
        path(m, [V(-0.44, 0, 1.608), V(0.16, 0, 1.608)], [(0.140, 0.060)] * 2, 6 if q == 0 else 4, C['cloth'], srgb('#5f655a') / 0.8, ON, up=Z)
    lash(m, q, -0.30, 0.552, 1.420, 0.140, 1.672, 1.12), lash(m, q, 0.02, 0.552, 1.420, 0.140, 1.672, 1.12)


def laden(q, colour, load=None):
    m = body(q, colour)
    if q == 3:                                  # from afar one block across the back
        wide, tint = {None: (0.30, OLIVE), chests: (0.50, OLIVE), sacks: (0.50, SACK), barrel: (0.34, STEEL), wheels: (0.42, STEEL), hay: (0.52, srgb('#82764f') / 0.8)}[load]
        m.kind = 'cloth'
        box(m, V(-0.46, -wide, 1.10 if load else 1.25), V(0.16, wide, 1.70 if load else 1.56), C['plain'], tint * 0.9, ON, taper=(1, 0.75), skip='dfb')
        return m
    saddle(m, q)
    if load:
        load(m, q)
    return m


LOOKS = {'Mule': [h.look(body, c) for c in ('brown', 'dark', 'bay', 'black', 'gray', 'brown')],
         'MulePack': [h.look(laden, c, l) for c, l in (('brown', chests), ('dark', sacks), ('bay', barrel), ('black', wheels), ('dark', chests), ('brown', None), ('dun', hay))]}
