"""Small arms, true in size. The origin is the middle of the fist that holds the grip or the wrist of the stock; the muzzle points along x.

GUNS: name -> function(m, q). HOLD: name -> grips of the right and the left hand as (middle of the fist, thumb, palm).
MEASURE: overall and barrel length in metres, with the source."""
import math
import numpy as np
from kit import V, unit, ring, loft, path, tube, box, ribbon, srgb, TAU
from paint import C
from skel import WEAPON, STRAP, STRAP_AT, BILEG

W = (WEAPON, WEAPON, 1)
X, Y, Z = V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)
WOOD, WOOD_DARK, BLUED, PARK, LEATHER, BAKELITE = srgb('#6c4d37'), srgb('#523a2a'), srgb('#5c5f63'), srgb('#6a6c68'), srgb('#5b4030'), srgb('#4a3226')
GUNS, HOLD, MEASURE = {}, {}, {}
NEAR = False                                    # rounder, for the finest level of the men of near.py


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
    n = 9 if NEAR and q == 0 and n == 6 else n
    r = [ring(V(x, 0, (a + b) / 2), Z, Y, (a - b) / 2, w, n, power=power, start=math.pi / n) for x, a, b, w in rows]
    loft(m, r, C[chart], tint, W, caps, crease=60)


def pipe(m, a, b, ra, rb, n, tint=BLUED, chart='steel', kind='steel', caps=(False, True)):
    m.kind = kind
    tube(m, a, b, ra, rb, 8 if NEAR and n == 5 else n, C[chart], tint, W, caps)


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
    """The strap: fastened at the first and the last point; what lies between hangs on three bones, so that it can run over the man's shoulder."""
    m.kind = 'leather'
    ends = [V(*pts[0]), V(*pts[-1])]
    line = [ends[0], *STRAP_AT, ends[1]]
    for face, off in ((side, 0.003), (-side, 0.0)):
        n = len(m.b0)
        ribbon(m, line, [V(0, face, -0.15 * face)] * 5, wide, C['strap'], tint, W, off, sides=False)
        for i in range(2, 8):
            m.b0[n + i] = m.b1[n + i] = STRAP + (i // 2 - 1)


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


@gun('Kb29', 1.100, 0.600, 'wz. 29: overall 1100 mm, barrel 600 mm, straight bolt handle for the infantry (Wikipedia, Karabinek wz. 1929)')
def _(m, q):
    bolt_rifle(m, q, -0.315, 0.785, 0.675, wood=srgb('#634836'), bolt=(0.045, 'out'))


@gun('Kbk29', 1.100, 0.600, 'the same with the handle turned down, for the cavalry (Wikipedia)')
def _(m, q):
    bolt_rifle(m, q, -0.315, 0.785, 0.675, wood=srgb('#634836'))


@gun('Mosin', 1.232, 0.730, 'rifle 1891/30: overall 1232 mm, barrel 730 mm (Wikipedia, Mosin-Nagant)')
def _(m, q):
    bolt_rifle(m, q, -0.320, 0.912, 0.800, wood=srgb('#84532f'), handguard=(0.25, 0.70), bolt=(0.03, 'out'), magazine=(0.050, 0.130, -0.078), bands=(0.44, 0.66), nose=0.012, barrel_r=(0.013, 0.008))


@gun('MosinCarbine', 1.013, 0.514, 'carbine 1938: overall 1013 mm, barrel 514 mm (Wikipedia); for the second line, not for cavalry')
def _(m, q):
    bolt_rifle(m, q, -0.320, 0.693, 0.600, wood=srgb('#84532f'), handguard=(0.25, 0.52), bolt=(0.03, 'out'), magazine=(0.050, 0.130, -0.078), bands=(0.36, 0.52), nose=0.012)


@gun('LeeEnfield', 1.130, 0.640, 'No. 1 Mk III*: overall 1130 mm, barrel 640 mm (usual tables)')
def _(m, q):
    bolt_rifle(m, q, -0.330, 0.800, 0.775, wood=srgb('#754c2e'), handguard=(0.22, 0.70), bolt=(0.0, 'down'), magazine=(0.050, 0.140, -0.095), bands=(0.45, 0.74), hood=False, nose=0.004)


@gun('Mousqueton', 0.945, 0.450, 'mousqueton 1892, Berthier: overall 945 mm, barrel 450 mm (usual tables, from memory)')
def _(m, q):
    bolt_rifle(m, q, -0.330, 0.615, 0.560, wood=srgb('#6f4a2e'), handguard=(0.24, 0.50), bolt=(0.0, 'down'), magazine=(0.055, 0.130, -0.075), bands=(0.40, 0.55), hood=False)


@gun('Mas36', 1.020, 0.575, 'MAS-36: overall 1020 mm, barrel 575 mm (usual tables)')
def _(m, q):
    bolt_rifle(m, q, -0.330, 0.690, 0.560, wood=srgb('#6c4a30'), handguard=(0.28, 0.50), bolt=(0.0, 'down'), bands=(0.40, 0.54), steel=PARK, receiver=0.24)


@gun('Svt38', 1.226, 0.625, 'SVT-38: overall 1226 mm, barrel 625 mm (usual tables)')
def _(m, q):
    bolt_rifle(m, q, -0.330, 0.896, 0.640, wood=srgb('#7b4d2d'), handguard=(0.27, 0.60), bolt=(0.09, 'out'), magazine=(0.075, 0.140, -0.120), bands=(0.45, 0.60), nose=0.006, receiver=0.24)


@gun('Wz35', 1.760, 1.200, 'karabin przeciwpancerny wz. 35: overall 1760 mm, barrel 1200 mm (Wikipedia)')
def _(m, q):
    bolt_rifle(m, q, -0.330, 1.430, 0.450, wood=srgb('#634836'), handguard=(0.27, 0.30), bolt=(0.045, 'down'), magazine=(0.070, 0.150, -0.070), bands=(0.36,), hood=False, barrel_r=(0.017, 0.011), nose=0.004, straps=None)
    if q <= 1:
        pipe(m, V(1.36, 0, 0.040), V(1.43, 0, 0.040), 0.017, 0.017, 6 if q == 0 else 3, caps=(True, True))
    bipod(m, q, 0.30, 0.12)


# ---- Machine guns ----
PISTOL = (V(0, 0, -0.012), unit(V(0.28, 0, 0.96)), unit(V(0, 1, 0.1)))        # the right hand on a pistol grip


def bipod(m, q, length=0.30, spread=0.15, tint=BLUED, dx=0.0):
    """Two legs, each on its own bone, so that they can lie together under the barrel; built standing, straight down from the pivot."""
    if q > 0:
        return
    m.kind = 'steel'
    for s in (1, -1):
        leg = (BILEG + (s < 0), BILEG + (s < 0), 1)
        foot = V(dx + 0.02, s * spread, -length)
        tube(m, V(dx, s * 0.012, 0.0), foot, 0.009, 0.008, 4 if q == 0 else 3, C['steel'], tint, leg, (False, False))
        if q == 0:
            box(m, foot + V(-0.018, -0.018, -0.004), foot + V(0.022, 0.018, 0.004), C['steel'], tint, leg, skip='d')


def pistol_grip(m, q, z, tint, chart='wood', kind='wood', long=0.10):
    if q > 0:
        return
    m.kind = kind
    loft(m, [ring(V(0.28 * d, 0, z + d), X, Y, 0.021, w, 6 if q == 0 else 4, power=2.6) for d, w in ((0.0, 0.016), (-long, 0.0135))], C[chart], tint, W, (False, True))


def body(m, q, rows, tint, chart='steel', kind='steel'):
    """Butts and receivers: all rows near, the first and the last farther off."""
    slab(m, q, rows if q == 0 else [rows[0], rows[-1]], tint, chart, kind, 6 if q == 0 else 4)


@gun('MG34', 1.219, 0.627, 'overall 1219 mm, barrel 627 mm (Wikipedia, MG 34)', right=PISTOL)
def _(m, q):
    b = 0.075                                   # the bore above the grip
    if q == 3:
        return far(m, q, -0.36, 0.859, PARK * 0.9)
    if q == 2:
        m.kind = 'steel'
        return path(m, [V(-0.36, 0, 0.03), V(-0.08, 0, b - 0.01), V(0.85, 0, b)], [(0.028, 0.055), (0.030, 0.045), (0.024, 0.024)], 3, C['plain'], BLUED * 0.75, W, (True, False), up=Z)
    n = 7 if q == 0 else 4
    body(m, q, [(-0.360, b + 0.012, b - 0.110, 0.024), (-0.330, b + 0.010, b - 0.112, 0.022), (-0.170, b + 0.014, b - 0.050, 0.020), (-0.110, b + 0.018, b - 0.034, 0.022)], BAKELITE * 0.8, 'leather', 'leather')
    body(m, q, [(-0.115, b + 0.022, b - 0.040, 0.024), (0.215, b + 0.022, b - 0.040, 0.025)], BLUED)
    pipe(m, V(0.21, 0, b), V(0.735, 0, b), 0.0245, 0.0245, n)
    pipe(m, V(0.735, 0, b), V(0.859, 0, b), 0.017, 0.021, n - 2 if q == 0 else 3)
    pistol_grip(m, q, b - 0.040, BAKELITE * 0.8, 'leather', 'leather', 0.105)
    if q == 0:
        guard(m, q, 0.012, 0.085, b - 0.040, b - 0.082)
        for x in (0.30, 0.42, 0.54, 0.66):      # the holes of the jacket, as dark rings
            pipe(m, V(x, 0, b), V(x + 0.045, 0, b), 0.0252, 0.0252, 7, BLUED * 0.30, caps=(False, False))
        block(m, V(0.70, -0.004, b + 0.02), V(0.715, 0.004, b + 0.060), skip='d'), block(m, V(0.23, -0.006, b + 0.02), V(0.27, 0.006, b + 0.050), skip='d')
    if q == 0:
        sling(m, [(-0.26, 0.022, 0.030), (0.66, 0.026, 0.050)])
    m.kind = 'helmet'                           # the drum of 50 rounds on the left
    tube(m, V(0.10, 0.028, b - 0.035), V(0.10, 0.125, b - 0.045), 0.072, 0.066, 9 if q == 0 else 4, C['helmet'], srgb('#4c5346'), W)
    bipod(m, q, 0.315, 0.12)


@gun('Wz28', 1.110, 0.611, 'rkm wz. 28: overall 1110 mm, barrel 611 mm (Wikipedia, Browning wz. 1928)', right=PISTOL)
def _(m, q):
    b, wood = 0.070, srgb('#6d4a30')
    if q >= 2:
        return far(m, q, -0.355, 0.755, wood)
    body(m, q, [(-0.355, b - 0.030, b - 0.165, 0.021), (-0.330, b - 0.026, b - 0.170, 0.023), (-0.180, b - 0.006, b - 0.095, 0.022), (-0.075, b + 0.006, b - 0.062, 0.022)], wood, 'wood', 'wood')
    body(m, q, [(-0.080, b + 0.020, b - 0.060, 0.021), (0.215, b + 0.022, b - 0.058, 0.022)], BLUED)
    body(m, q, [(0.215, b + 0.010, b - 0.055, 0.024), (0.430, b + 0.006, b - 0.045, 0.021)], wood, 'wood', 'wood')
    pipe(m, V(0.21, 0, b), V(0.755, 0, b), 0.013, 0.0095, 6 if q == 0 else 3)
    pistol_grip(m, q, b - 0.055, wood)
    block(m, V(0.085, -0.013, b - 0.175), V(0.150, 0.013, b - 0.055), skip='u')
    if q == 0:
        pipe(m, V(0.42, 0, b - 0.028), V(0.600, 0, b - 0.028), 0.010, 0.010, 5)
        guard(m, q, 0.012, 0.075, b - 0.058, b - 0.098)
        block(m, V(0.715, -0.004, b + 0.008), V(0.730, 0.004, b + 0.030), skip='d')
        sling(m, [(-0.24, 0.024, -0.03), (0.0, 0.032, -0.03), (0.30, 0.026, 0.02)])
    bipod(m, q, 0.31, 0.12)


@gun('DP', 1.270, 0.604, 'DP-27: overall 1270 mm, barrel 604 mm (imfdb); the pan about 290 mm across (a guess)', right=(V(-0.02, 0, 0), unit(V(0.5, 0, 0.87)), unit(V(0, 1, 0.15))))
def _(m, q):
    b, wood = 0.050, srgb('#7b4d2d')
    if q >= 2:
        far(m, q, -0.38, 0.89, wood)
        if q == 2:
            m.kind = 'steel'
            loft(m, [ring(V(0.12, 0, b + 0.035), X, Y, 0.145, 0.145, 5)], C['plain'], BLUED * 0.8, W, (False, True), tips=(None, V(0.12, 0, b + 0.07)))
        return
    body(m, q, [(-0.380, b - 0.040, b - 0.175, 0.021), (-0.350, b - 0.036, b - 0.180, 0.023), (-0.190, b - 0.028, b - 0.125, 0.022), (-0.080, b - 0.018, b - 0.070, 0.021), (0.0, b - 0.012, b - 0.052, 0.020)], wood, 'wood', 'wood')
    body(m, q, [(-0.015, b + 0.022, b - 0.048, 0.024), (0.270, b + 0.022, b - 0.040, 0.026)], BLUED)
    pipe(m, V(0.265, 0, b), V(0.660, 0, b), 0.024, 0.021, 7 if q == 0 else 4)
    pipe(m, V(0.66, 0, b), V(0.80, 0, b), 0.0105, 0.0105, 5 if q == 0 else 3)
    pipe(m, V(0.80, 0, b), V(0.890, 0, b), 0.012, 0.022, 6 if q == 0 else 3)
    o = V(0.125, 0, b + 0.026)
    loft(m, [ring(o + Z * h, X, Y, r, r, 12 if q == 0 else 7) for h, r in (((0.0, 0.135), (0.018, 0.145), (0.034, 0.118)) if q == 0 else ((0.0, 0.140), (0.032, 0.125)))], C['steel'], BLUED, W, (q == 0, True), crease=30)
    if q == 0:
        guard(m, q, 0.010, 0.080, b - 0.048, b - 0.085)
        block(m, V(0.765, -0.004, b + 0.008), V(0.780, 0.004, b + 0.040), skip='d')
        sling(m, [(-0.27, 0.024, -0.06), (0.0, 0.030, -0.02), (0.30, 0.030, 0.03)], srgb('#6d6a4c'))
    bipod(m, q, 0.32, 0.12)


@gun('Lewis', 1.283, 0.666, 'Lewis Mk I: overall 1283 mm, barrel 666 mm (usual tables, from memory); jacket about 75 mm thick and pan about 215 mm across are guesses', right=(V(-0.02, 0, 0), unit(V(0.5, 0, 0.87)), unit(V(0, 1, 0.15))))
def _(m, q):
    b, wood = 0.050, srgb('#754c2e')
    if q >= 2:
        return far(m, q, -0.370, 0.913, wood)
    body(m, q, [(-0.370, b - 0.030, b - 0.165, 0.021), (-0.340, b - 0.026, b - 0.168, 0.023), (-0.180, b - 0.018, b - 0.100, 0.021), (-0.070, b - 0.010, b - 0.062, 0.020), (-0.010, b - 0.008, b - 0.052, 0.020)], wood, 'wood', 'wood')
    body(m, q, [(-0.020, b + 0.022, b - 0.046, 0.022), (0.270, b + 0.022, b - 0.040, 0.024)], BLUED)
    pipe(m, V(0.265, 0, b - 0.008), V(0.790, 0, b - 0.008), 0.0375, 0.0375, 10 if q == 0 else 5)            # the thick jacket that drew air along the barrel, narrower at its mouth
    pipe(m, V(0.790, 0, b - 0.008), V(0.913, 0, b - 0.008), 0.030, 0.030, 8 if q == 0 else 4)
    o = V(0.150, 0, b + 0.026)
    loft(m, [ring(o + Z * h, X, Y, r, r, 12 if q == 0 else 7) for h, r in (((0.0, 0.106), (0.036, 0.107), (0.044, 0.085)) if q == 0 else ((0.0, 0.107), (0.042, 0.100)))], C['steel'], BLUED, W, (q == 0, True), crease=30)
    if q == 0:
        guard(m, q, 0.010, 0.080, b - 0.046, b - 0.083)
        sling(m, [(-0.27, 0.024, -0.05), (0.0, 0.030, -0.02), (0.36, 0.036, 0.02)], srgb('#8a8760'))
    bipod(m, q, 0.32, 0.13)


def top_fed(m, q, butt, muzzle, wood, barrel):
    """FM 24/29 and Bren: a magazine that stands on top."""
    b = 0.070
    if q >= 2:
        return far(m, q, butt, muzzle, wood)
    body(m, q, [(butt, b - 0.020, b - 0.140, 0.022), (butt + 0.03, b - 0.012, b - 0.145, 0.023), (butt + 0.17, b - 0.004, b - 0.075, 0.021), (-0.050, b + 0.006, b - 0.050, 0.021)], wood, 'wood', 'wood')
    body(m, q, [(-0.055, b + 0.020, b - 0.050, 0.021), (0.260, b + 0.020, b - 0.040, 0.023)], BLUED)
    pipe(m, V(0.255, 0, b), V(muzzle, 0, b), *barrel, 6 if q == 0 else 3)
    pistol_grip(m, q, b - 0.048, wood)
    m.kind = 'steel'
    path(m, [V(0.120, 0, b + 0.015), V(0.128, 0, b + 0.090), V(0.150, 0, b + 0.175)], [(0.012, 0.030)] * 3, 4, C['steel'], BLUED, W, (False, True), up=X, start=math.pi / 4)
    if q == 0:
        pipe(m, V(0.25, 0, b - 0.030), V(0.55, 0, b - 0.030), 0.011, 0.011, 5)
        guard(m, q, 0.012, 0.075, b - 0.050, b - 0.090)
        sling(m, [(butt + 0.12, 0.024, -0.02), (0.0, 0.030, -0.03), (0.34, 0.026, 0.02)])
    bipod(m, q, 0.31, 0.12)


@gun('Fm2429', 1.082, 0.500, 'FM 24/29: overall 1080 mm, barrel 500 mm (length from the usual tables, barrel from Wikipedia)', right=PISTOL)
def _(m, q):
    top_fed(m, q, -0.345, 0.737, srgb('#6c4a30'), (0.013, 0.010))


@gun('Bren', 1.156, 0.635, 'Bren Mk I: overall 1156 mm, barrel 635 mm (usual tables)', right=PISTOL)
def _(m, q):
    top_fed(m, q, -0.345, 0.811, srgb('#754c2e'), (0.014, 0.012))


@gun('MP38', 0.833, 0.251, 'MP 38: 833 mm with the stock out, barrel 251 mm (usual tables)', right=PISTOL, left=(V(0.225, 0, -0.075), unit(V(0.1, 0, 1)), V(0, -1, 0)))
def _(m, q):
    b = 0.055
    if q >= 2:
        m.kind = 'steel'
        return tube(m, V(-0.30, 0, b - 0.02), V(0.50, 0, b), 0.026, 0.018, 3, C['plain'], BLUED * 0.7, W, (False, False))
    pipe(m, V(-0.055, 0, b), V(0.250, 0, b), 0.0185, 0.0185, 7 if q == 0 else 4, caps=(True, True))
    pipe(m, V(0.25, 0, b), V(0.50, 0, b), 0.011, 0.009, 5 if q == 0 else 3)
    body(m, q, [(-0.05, b - 0.012, b - 0.040, 0.018), (0.20, b - 0.012, b - 0.036, 0.018)], BAKELITE * 0.8, 'leather', 'leather')
    pistol_grip(m, q, b - 0.036, BAKELITE * 0.8, 'leather', 'leather', 0.095)
    block(m, V(0.205, -0.011, b - 0.245), V(0.245, 0.011, b - 0.015), skip='u')
    if q == 0:                                  # the folding stock
        m.kind = 'steel'
        for s in (1, -1):
            tube(m, V(-0.03, s * 0.022, b - 0.022), V(-0.325, s * 0.018, b - 0.052), 0.006, 0.006, 3, C['steel'], BLUED, W, (False, False))
        path(m, [V(-0.325, 0, b + 0.005), V(-0.330, 0, b - 0.11)], [(0.022, 0.006)] * 2, 4, C['steel'], BLUED, W)
        guard(m, q, 0.012, 0.07, b - 0.036, b - 0.075)


# ---- Of the smaller armies and Italy ----  measures from memory of the usual tables, not checked against a source yet
@gun('Vz24', 1.100, 0.590, 'vz. 24: overall 1100 mm, barrel 590 mm (from memory)')
def _(m, q):
    bolt_rifle(m, q, -0.315, 0.785, 0.690, wood=srgb('#70492d'), bolt=(0.045, 'out'))


@gun('Mannlicher35', 1.110, 0.600, '35.M: overall 1110 mm, barrel 600 mm (from memory)')
def _(m, q):
    bolt_rifle(m, q, -0.325, 0.785, 0.720, wood=srgb('#6f4b31'), bolt=(0.02, 'out'), magazine=(0.055, 0.125, -0.070), bands=(0.44, 0.68))


@gun('Carcano91', 1.289, 0.780, 'Carcano M1891: overall 1289 mm, barrel 780 mm (Wikipedia, Carcano)')
def _(m, q):
    bolt_rifle(m, q, -0.325, 0.964, 0.830, wood=srgb('#76502f'), handguard=(0.27, 0.52), bolt=(0.02, 'out'), magazine=(0.050, 0.130, -0.085), bands=(0.48, 0.78), hood=False)


@gun('Zb30', 1.180, 0.672, 'ZB vz. 30: overall 1180 mm, barrel 672 mm (from memory)', right=PISTOL)
def _(m, q):
    top_fed(m, q, -0.345, 0.835, srgb('#70492d'), (0.015, 0.012))


def side_fed(m, q, butt, muzzle, wood, side, jacket):
    """A light machine gun with its magazine at the side (1: left)."""
    b = 0.070
    if q >= 2:
        return far(m, q, butt, muzzle, wood)
    body(m, q, [(butt, b - 0.010, b - 0.130, 0.022), (butt + 0.17, b - 0.002, b - 0.070, 0.021), (-0.060, b + 0.008, b - 0.045, 0.021)], wood, 'wood', 'wood')
    body(m, q, [(-0.065, b + 0.022, b - 0.045, 0.022), (0.270, b + 0.022, b - 0.040, 0.024)], BLUED)
    pipe(m, V(0.265, 0, b), V(jacket, 0, b), 0.023, 0.022, 6 if q == 0 else 4)
    pipe(m, V(jacket, 0, b), V(muzzle, 0, b), 0.013, 0.012, 5 if q == 0 else 3)
    pistol_grip(m, q, b - 0.045, wood)
    lo, hi = sorted((side * 0.020, side * 0.170))
    block(m, V(0.12, lo, b - 0.012), V(0.19, hi, b + 0.014))
    if q == 0:
        guard(m, q, 0.012, 0.075, b - 0.045, b - 0.085)
    bipod(m, q, 0.31, 0.12)


@gun('Solothurn31', 1.165, 0.600, '31.M: overall 1165 mm, barrel 600 mm (from memory)', right=PISTOL)
def _(m, q):
    side_fed(m, q, -0.345, 0.820, srgb('#6f4b31'), 1, 0.700)


@gun('Breda30', 1.230, 0.520, 'Breda 30: overall 1230 mm, magazine on the right (Wikipedia, Breda 30); barrel 520 mm from memory', right=PISTOL)
def _(m, q):
    side_fed(m, q, -0.360, 0.870, srgb('#76502f'), -1, 0.560)


# ---- French rifles of the war's first year ----  far more common than the MAS-36, of which some 250,000 were there for the campaign of 1940 (Wikipedia, MAS-36)
@gun('Lebel86', 1.300, 0.800, 'Lebel 1886/93: overall 1300 mm, barrel 800 mm; still with troops at the front in 1939 (Wikipedia, Lebel)')
def _(m, q):
    bolt_rifle(m, q, -0.335, 0.965, 0.780, wood=srgb('#6c4a30'), handguard=(0.40, 0.405), bolt=(0.0, 'out'), bands=(0.46, 0.76), hood=False, nose=0.002, receiver=0.24)


@gun('Berthier07', 1.306, 0.803, 'Berthier 1907/15: 1306 and 803 mm are the figures Wikipedia gives for the rifle in general')
def _(m, q):
    bolt_rifle(m, q, -0.335, 0.971, 0.800, wood=srgb('#7a5233'), handguard=(0.27, 0.62), bolt=(0.0, 'out'), magazine=(0.055, 0.125, -0.050), bands=(0.46, 0.78), hood=False)


@gun('PzB38', 1.620, 1.085, 'Panzerbuechse 38: overall about 1620 mm, barrel 1085 mm (from memory); the 39 was made from March 1940 on (Wikipedia), but the shape here is nearer to it', right=PISTOL)
def _(m, q):
    b = 0.070
    if q >= 2:
        return far(m, q, -0.36, 1.26, srgb('#5d4030'))
    body(m, q, [(-0.360, b + 0.005, b - 0.110, 0.024), (-0.330, b + 0.004, b - 0.112, 0.022), (-0.290, b - 0.010, b - 0.040, 0.012), (-0.090, b - 0.008, b - 0.036, 0.012)], BLUED)
    body(m, q, [(-0.100, b + 0.024, b - 0.045, 0.021), (0.230, b + 0.024, b - 0.045, 0.023)], BLUED)
    body(m, q, [(0.175, b + 0.006, b - 0.050, 0.026), (0.430, b + 0.004, b - 0.040, 0.022)], srgb('#6f4a30'), 'wood', 'wood')
    pipe(m, V(0.225, 0, b), V(1.20, 0, b), 0.0165, 0.0115, 6 if q == 0 else 3)
    pipe(m, V(1.18, 0, b), V(1.26, 0, b), 0.019, 0.019, 6 if q == 0 else 3, caps=(True, True))
    pistol_grip(m, q, b - 0.045, BAKELITE * 0.8, 'leather', 'leather')
    if q == 0:
        guard(m, q, 0.012, 0.075, b - 0.045, b - 0.085)
        block(m, V(1.12, -0.004, b + 0.010), V(1.135, 0.004, b + 0.040), skip='d')
    bipod(m, q, 0.31, 0.12)


@gun('Boys', 1.575, 0.914, 'Boys Mk I: overall 5 ft 2 in = 1575 mm, barrel 36 in = 914 mm, 16 kg (Wikipedia); shapes after "Boys anti-tank rifle side", "front", "muzzle" and "SA-kuva 113135" on Commons', right=PISTOL)
def _(m, q):
    b, olive = 0.062, srgb('#4c4d3a')
    if q >= 2:
        return far(m, q, -0.350, 1.225, srgb('#55513c'))
    body(m, q, [(-0.350, b + 0.030, b - 0.085, 0.026), (-0.315, b + 0.030, b - 0.085, 0.026), (-0.300, b + 0.012, b - 0.040, 0.016), (-0.120, b + 0.012, b - 0.036, 0.016)], srgb('#4a3526'), 'leather', 'leather')      # padded butt
    body(m, q, [(-0.130, b + 0.021, b - 0.040, 0.020), (0.235, b + 0.021, b - 0.040, 0.021)], BLUED)
    body(m, q, [(-0.040, b - 0.030, b - 0.055, 0.024), (0.370, b - 0.024, b - 0.048, 0.022)], olive)                                       # the cradle in which the gun slides back
    pipe(m, V(0.230, 0, b), V(0.300, 0, b), 0.0200, 0.0165, 7 if q == 0 else 4)
    pipe(m, V(0.300, 0, b), V(1.150, 0, b), 0.0150, 0.0110, 6 if q == 0 else 3)
    pipe(m, V(1.145, 0, b), V(1.196, 0, b), 0.0150, 0.0260, 8 if q == 0 else 4)
    pipe(m, V(1.194, 0, b), V(1.225, 0, b), 0.0330, 0.0330, 8 if q == 0 else 4, caps=(True, True))                                          # the round muzzle brake of the Mk I
    block(m, V(0.045, -0.015, b + 0.018), V(0.180, 0.015, b + 0.125))                                                                       # five rounds, from above
    pistol_grip(m, q, b - 0.045, BAKELITE * 0.8, 'leather', 'leather')
    if q == 0:
        m.kind = 'leather'
        loft(m, [ring(V(-0.315 - 0.45 * d, 0, b - 0.060 + d), X, Y, 0.018, w, 6, power=2.6) for d, w in ((0.0, 0.012), (-0.095, 0.014))], C['leather'], BAKELITE * 0.8, W, (False, True))      # second grip, for the left hand
        guard(m, q, 0.012, 0.075, b - 0.045, b - 0.085)
        block(m, V(-0.075, -0.052, b + 0.002), V(-0.062, -0.018, b + 0.014)); block(m, V(-0.080, -0.064, b - 0.012), V(-0.057, -0.048, b + 0.008))                                            # bolt handle
        block(m, V(-0.055, 0.018, b + 0.010), V(-0.035, 0.034, b + 0.075)); block(m, V(1.060, 0.004, b + 0.008), V(1.075, 0.022, b + 0.060))                                                  # sights stand to the left of the magazine
    bipod(m, q, 0.28, 0.035)                                                                                                               # in truth one leg with a cross-piece for a foot


def pistol(m, q, long, slide, tint=BLUED, grip=BAKELITE, drum=False):
    """long: from the back of the frame to the muzzle; slide: how high the upper part is."""
    b = 0.050
    if q >= 2:
        m.kind = 'steel'
        return tube(m, V(-0.03, 0, b - 0.02), V(long - 0.03, 0, b), 0.016, 0.012, 3, C['plain'], tint * 0.7, W, (False, False))
    slab(m, q, [(-0.035, b + slide / 2, b - slide / 2, 0.012), (long * 0.55, b + slide / 2, b - slide / 2, 0.012)], tint, 'steel', 'steel', 6 if q == 0 else 4)
    pipe(m, V(long * 0.5, 0, b), V(long - 0.035, 0, b), 0.0085, 0.0075, 5 if q == 0 else 3)
    m.kind = 'leather'
    loft(m, [ring(V(x, 0, z), X, Y, 0.022, 0.014, 6 if q == 0 else 4, power=2.6) for x, z in ((0.0, b - slide / 2), (-0.022, b - 0.105))], C['leather'], grip, W, (False, True))
    if drum and q == 0:
        tube(m, V(0.02, 0, b - 0.004), V(0.062, 0, b - 0.004), 0.020, 0.020, 7, C['steel'], tint, W)


@gun('P08', 0.217, 0.100, 'Pistole 08: overall 217 mm, barrel 100 mm (from memory)', right=PISTOL)
def _(m, q):
    pistol(m, q, 0.217, 0.026)


@gun('Vis35', 0.205, 0.115, 'Vis wz. 35: overall 205 mm, barrel 115 mm (from memory)', right=PISTOL)
def _(m, q):
    pistol(m, q, 0.205, 0.032)


@gun('Beretta34', 0.152, 0.094, 'Beretta M1934: overall 152 mm, barrel 94 mm (usual tables, from memory)', right=PISTOL)
def _(m, q):
    pistol(m, q, 0.152, 0.030)


@gun('Nagant95', 0.235, 0.114, 'revolver 1895: overall 235 mm, barrel 114 mm (from memory)', right=PISTOL)
def _(m, q):
    pistol(m, q, 0.235, 0.020, grip=WOOD, drum=True)


# ---- For the years before the war ----
@gun('Mannlicher95', 1.272, 0.765, 'Mannlicher M1895, long rifle: overall 1272 mm, barrel 765 mm (usual tables, from memory)')
def _(m, q):
    bolt_rifle(m, q, -0.335, 0.937, 0.800, wood=srgb('#74502f'), handguard=(0.24, 0.62), bolt=(0.0, 'out'), magazine=(0.050, 0.125, -0.085), bands=(0.46, 0.76), hood=False)


@gun('Mauser93', 1.235, 0.738, 'Spanish Mauser of 1893: overall 1235 mm, barrel 738 mm (usual tables, from memory)')
def _(m, q):
    bolt_rifle(m, q, -0.330, 0.905, 0.790, wood=srgb('#75502f'), handguard=(0.27, 0.52), bolt=(0.045, 'out'), bands=(0.46, 0.76), hood=False)


@gun('Zb26', 1.161, 0.672, 'ZB vz. 26: overall 1161 mm, barrel 672 mm (usual tables, from memory)', right=PISTOL)
def _(m, q):
    top_fed(m, q, -0.335, 0.826, srgb('#70492d'), (0.015, 0.012))
