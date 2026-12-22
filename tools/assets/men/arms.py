"""Small arms, true in size. The origin is the middle of the fist that holds the grip or the wrist of the stock; the muzzle points along x.

GUNS: name -> function(m, q). HOLD: name -> grips of the right and the left hand as (middle of the fist, thumb, palm).
MEASURE: overall and barrel length in metres, with the source."""
import math
import numpy as np
from kit import V, unit, ring, loft, path, tube, box, ribbon, srgb, TAU
from paint import C
from skel import WEAPON

W = (WEAPON, WEAPON, 1)
X, Y, Z = V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)
WOOD, WOOD_DARK, BLUED, PARK, LEATHER, BAKELITE = srgb('#7a5233'), srgb('#5d3d27'), srgb('#5c5f63'), srgb('#6a6c68'), srgb('#5b4030'), srgb('#4a3226')
GUNS, HOLD, MEASURE = {}, {}, {}


def gun(name, length, barrel, source, right=None, left=None):
    MEASURE[name] = (length, barrel, source)
    HOLD[name] = (right or (V(0, 0, 0), unit(V(0.45, 0, 0.9)), unit(V(0, 1, 0.15))), left or (V(0.36, 0, 0.004), V(1, 0, 0), V(0, 0.12, 1)))

    def keep(f):
        GUNS[name] = f
        return f
    return keep


def slab(m, q, rows, tint, chart='wood', kind='wood', n=6, power=2.6, caps=(True, True)):
    """A stock: rows of (x, top, bottom, half width)."""
    m.kind = kind
    r = [ring(V(x, 0, (a + b) / 2), Z, Y, (a - b) / 2, w, n, power=power, start=math.pi / n) for x, a, b, w in rows]
    loft(m, r, C[chart], tint, W, caps, crease=60)


def pipe(m, a, b, ra, rb, n, tint=BLUED, chart='steel', kind='steel', caps=(False, True)):
    m.kind = kind
    tube(m, a, b, ra, rb, n, C[chart], tint, W, caps)


def block(m, lo, hi, tint=BLUED, chart='steel', kind='steel', **more):
    m.kind = kind
    box(m, lo, hi, C[chart], tint, W, **more)


def far(m, q, butt, muzzle, wood, deep=0.05, top=0.05, steel=BLUED):
    """A rifle from afar: stock and barrel."""
    m.kind = 'wood'
    if q == 3:
        return tube(m, V(butt, 0, -0.02), V(muzzle, 0, 0.035), 0.040, 0.014, 3, C['plain'], wood * 0.6 + steel * 0.15, W, (False, False))
    if q == 2:
        loft(m, [ring(V(butt, 0, -0.05), Z, Y, 0.055, 0.022, 3), ring(V(0.10, 0, 0.008), Z, Y, 0.034, 0.026, 3), ring(V(muzzle - 0.12, 0, 0.028), Z, Y, 0.020, 0.018, 3)], C['plain'], wood * 0.75, W)
        m.kind = 'steel'
        tube(m, V(muzzle - 0.12, 0, 0.034), V(muzzle, 0, 0.040), 0.013, 0.012, 3, C['plain'], steel * 0.8, W, (False, False))


def sling(m, pts, tint=LEATHER, wide=0.022, side=1):
    m.kind = 'leather'
    pts = [V(*p) for p in pts]
    ribbon(m, pts, [V(0, side, -0.15)] * len(pts), wide, C['strap'], tint, W, 0.003, sides=False)
    ribbon(m, pts, [V(0, -side, 0.15)] * len(pts), wide, C['strap'], tint, W, 0.0, sides=False)


def guard(m, q, x0, x1, z, low, tint=BLUED):
    if q == 0:
        m.kind = 'steel'
        path(m, [V(x0, 0, z), V(x0 + 0.012, 0, low), V(x1 - 0.015, 0, low), V(x1, 0, z)], [(0.007, 0.003)] * 4, 4, C['steel'], tint, W, start=math.pi / 4)


def bolt_rifle(m, q, butt, muzzle, fore, wood=WOOD, steel=BLUED, handguard=(0.27, 0.52), bolt=(0.045, 'down'), magazine=None, bands=(0.42, 0.64), hood=True, bore=0.040, barrel_r=(0.013, 0.0085), nose=0.010, straps=LEATHER, receiver=0.20):
    if q >= 2:
        return far(m, q, butt, muzzle, wood, steel=steel)
    hg = lambda x: 0.054 if handguard[0] <= x <= handguard[1] else 0.036
    rows = [(butt, 0.000, -0.122, 0.0205), (butt + 0.16, 0.008, -0.075, 0.021), (-0.050, 0.013, -0.034, 0.0185), (0.0, 0.017, -0.021, 0.0175), (0.070, 0.033, -0.032, 0.0225),
            (0.235, 0.036, -0.024, 0.0225), (handguard[0], 0.054, -0.018, 0.022), (handguard[1], 0.052, -0.004, 0.019), (min(handguard[1] + 0.01, fore - 0.03), 0.040, -0.002, 0.018), (fore, 0.037, nose + 0.004, 0.014)]
    rows = sorted(rows)
    if q == 1:
        rows = [rows[k] for k in (0, 3, 5, 9)]
    slab(m, q, rows, wood, n=6 if q == 0 else 4)
    pipe(m, V(0.18 if q == 0 else fore - 0.02, 0, bore), V(muzzle, 0, bore), *barrel_r, 5 if q == 0 else 3, steel)
    if q == 1:
        tube(m, V(0.0, 0, bore), V(receiver, 0, bore), 0.017, 0.017, 4, C['steel'], steel, W, (True, False))
        if magazine:
            block(m, V(magazine[0], -0.012, magazine[2]), V(magazine[1], 0.012, 0), steel)
        return
    path(m, [V(-0.035, 0, bore - 0.002), V(0.02, 0, bore), V(receiver, 0, bore), V(receiver + 0.03, 0, bore)], [0.009, 0.0155, 0.018, 0.014], 6, C['steel'], steel, W)
    x, how = bolt
    if how == 'down':
        path(m, [V(x, -0.012, bore), V(x, -0.042, bore - 0.004), V(x - 0.004, -0.058, bore - 0.030)], [0.0055, 0.0055, 0.0050], 3, C['steel'], steel, W)
        tube(m, V(x - 0.004, -0.056, bore - 0.026), V(x - 0.005, -0.064, bore - 0.044), 0.0095, 0.0085, 4, C['steel'], steel, W)
    else:
        path(m, [V(x, -0.012, bore), V(x, -0.062, bore + 0.002)], [0.0055, 0.0050], 4, C['steel'], steel, W)
        tube(m, V(x, -0.058, bore + 0.002), V(x, -0.076, bore + 0.002), 0.0095, 0.0085, 4, C['steel'], steel, W)
    guard(m, q, 0.018, 0.085, -0.024, -0.050, steel)
    if magazine:
        block(m, V(magazine[0], -0.012, magazine[2]), V(magazine[1], 0.012, -0.01), steel, skip='u')
    a = float(np.interp(handguard[0], [0.2, 0.3], [0.2, 0.3]))
    block(m, V(a - 0.03, -0.009, 0.050), V(a + 0.035, 0.009, 0.064), steel, taper=(0.9, 0.8), skip='d')
    for b in bands:
        t, w, lo = (0.056, 0.021, -0.008) if b <= handguard[1] else (0.042, 0.0175, nose - 0.003)
        slab(m, q, [(b - 0.007, t, lo, w), (b + 0.007, t, lo, w)], steel, 'steel', 'steel', 5, caps=(False, False))
    block(m, V(muzzle - 0.022, -0.003, bore + 0.008), V(muzzle - 0.012, 0.003, bore + 0.020), steel, skip='d')
    if hood:
        tube(m, V(muzzle - 0.026, 0, bore + 0.017), V(muzzle - 0.006, 0, bore + 0.017), 0.0095, 0.0095, 5, C['steel'], steel, W, (False, False))
    if straps is not None:
        sling(m, [(butt + 0.10, 0.023, -0.045), (0.02, 0.026, -0.030), (0.20, 0.028, -0.034), (bands[0], 0.022, -0.012)], straps)


@gun('Kar98k', 1.110, 0.600, 'D 191/1; overall 1110 mm, barrel 600 mm')
def _(m, q):
    bolt_rifle(m, q, -0.315, 0.795, 0.690)
