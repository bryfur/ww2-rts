"""Guns behind plates on the hull of the Panzer I Ausf. B: Panzerjaeger I with the Czech 4.7 cm gun (Sd.Kfz. 101 ohne Turm, France 1940): 4.42 by 2.06 by 2.14 m;
and the 15 cm heavy infantry gun 33 with its wheels and trail (1940): 4.67 by 2.06 by 2.80 m (Wikipedia, Panzerjaeger I; 15 cm sIG 33 (Sf)). Places of plates and guns: measured on side views (tank-afv.com) scaled to the hull's length;
the insides are after photographs and partly free."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from parts import *
from panzer1 import build, B, ROOF, FENDER
up = (1, 0, 0)


def wall(p, lo, hi, t, lod=3, mat='paint'):
    """Upright plates of thickness t along the points lo (feet) and hi (rims), from the left rear round the front to the right rear; open behind and on top."""
    c = sum((Vector(q) for q in lo), Vector()) / len(lo); n = len(lo)
    def inner(q): q = Vector(q); d = Vector((c.x - q.x, -q.y, 0)); return q + d.normalized() * t if d.length > t else q
    v = [Vector(q) for q in lo] + [Vector(q) for q in hi] + [inner(q) for q in lo] + [inner(q) for q in hi]; f = []
    for i in range(n - 1): f += [(i, n + i, n + i + 1, i + 1), (2 * n + i, 2 * n + i + 1, 3 * n + i + 1, 3 * n + i), (n + i, 3 * n + i, 3 * n + i + 1, n + i + 1)]
    f += [(0, 2 * n, 3 * n, n), (n - 1, 2 * n - 1, 4 * n - 1, 3 * n - 1)]
    p.add(v, f, mat, lod=lod)


def both(pts): return [(x, y, z) for x, y, z in reversed(pts)] + [(x, -y, z) for x, y, z in pts if y]


def hunter(v):
    h = v.part('hull'); L = v.level; z0, z1 = ROOF - .06, 2.12
    lo = [(.75, .40, z0), (.12, .80, z0), (-.245, .84, z0)]; hi = [(.62, .38, z1), (.06, .74, z1), (-.245, .78, z1)]
    if L == 3: lo, hi = [lo[0], lo[2]], [hi[0], hi[2]]
    wall(h, both(lo), both(hi), .022)
    # The gun: cradle, barrel with its brake, the recoil cylinder over it, a small shield that turns with it
    gx, gz = .30, 1.68; t = v.part('turret', (gx, 0, ROOF), 'hull', arc=[-17.5, 17.5]); g = v.part('gun', (gx, 0, gz), 'turret', arc=[-8, 12]); b = v.part('barrel', (.9, 0, gz), 'gun', recoil=.35)
    t.lathe([(0, .20), (.05, .20), (.10, .12), (.20, .10), (.20, 0)], v.seg(10), (gx, 0, ROOF), lod=1)
    if L < 2:
        t.box(.70, .725, -.36, .36, 1.44, 1.98, lod=1, top=(.62, .645, -.34, .34))
        g.box(-.10, .84, -.07, .07, gz - .13, gz - .05, lod=1); g.box(-.42, -.02, -.085, .085, gz - .09, gz + .09, 'steel', 1)
    g.tube([(.10, 0, gz + .125), (1.05, 0, gz + .125)], .045, 7 if L == 0 else 4, 'paint', 2)
    b.lathe([(-.35, .062), (.55, .058), (.57, .046), (1.44, .036), (1.45, .058), (1.50, .058), (1.51, .040), (1.53, .040), (1.54, .058), (1.60, .056), (1.60, .024), (1.56, 0)] if L == 0 else [(-.30, .062), (.55, .056), (1.60, .042), (1.60, 0)], v.seg(9), (.40, 0, gz), 'x', 'steel', 3)
    v.place('muzzle', (2.02, 0, gz), (1, 0, 0), 'barrel'); v.place('seat_1', (-.10, .42, 1.45)); v.place('seat_2', (-.42, -.40, 1.45)); v.place('hatch_commander', (-.15, .40, 1.45))
    if L > 1: return
    for s in h.mirror():
        with on(h, lo[1], lo[2], hi[1], (.5, .52)): h.cross(.24); h.row((-.12, -.30), (.12, -.30), 4, r=.009)
        with on(h, lo[0], lo[1], hi[0], (.5, .5)): h.row((-.32, -.30), (.32, -.30), 7, r=.009); h.row((-.32, .30), (.32, .30), 7, r=.009); visor(h, .20, .09, .03) if s > 0 else None
        h.box(-.62, -.30, .44, .74, ROOF, ROOF + .24, 'paint', 1, 'z-'); [h.box(-.62 + .10 * i, -.612 + .10 * i, .44, .74, ROOF + .24, ROOF + .246, 'gap', -1) for i in range(1, 4)]
        h.poly([(-.42, -.36, ROOF + .003), (-.42, .40, ROOF + .003), (.40, .36, ROOF + .003), (.40, -.36, ROOF + .003)][::-1], 'dark', 0) if s > 0 else None
    g.tube([(-.05, .09, gz), (-.05, .20, gz)], .02, 5, 'steel', 0); g.lathe([(0, .10), (.015, .10), (.015, .08), (.0, .08)], 10, (-.05, .20, gz), 'y', 'steel', 0); g.box(.05, .20, .09, .15, gz + .06, gz + .22, 'steel', 0)
    with h.at(frame((.10, .93, FENDER), (0, 0, 1), (0, 1, 0))): chest(h, .50, .16, .18)


def howitzer(v):
    h = v.part('hull'); L = v.level; W = .96; t = .02; z0, zm, z1 = 1.02, 1.62, 2.79; xr, xf, xt = -.555, 1.50, .86
    sidep = [(xr, z0), (xf, z0), (xf, zm), (xt, z1), (xr, z1)]
    for s in h.mirror(): h.prism(sidep, W - t, W, 'y', lod=3)
    # Front: a low upright plate, then a sloping one with a slot for the barrel; the gun's own shield behind the slot
    h.box(xf - t, xf, -W + t, W - t, z0, zm, lod=3, skip='y- y+'); at = lambda z: xf + (xt - xf) * (z - zm) / (z1 - zm); sl, zs = .27, 2.52
    for a, b, c, d in ((sl, W - t, zm, z1), (-W + t, -sl, zm, z1), (-sl, sl, zs, z1)):
        q = [(at(c), a, c), (at(c), b, c), (at(d), b, d), (at(d), a, d)]; h.poly(q, lod=2 if L < 3 else 9); h.poly([(x - .025, y, z) for x, y, z in reversed(q)], lod=2 if L < 3 else 9)
    if L == 3: q = [(xf, -W, zm), (xf, W, zm), (xt, W, z1), (xt, -W, z1)]; h.poly(q, lod=3); h.poly([(x - .025, y, z) for x, y, z in reversed(q)], lod=3)
    h.box(-.70, xf - t, -W + t, W - t, 1.0, 1.06, 'boards', 1, 'z-') if L < 2 else h.box(-.6, xf - t, -W, W, 1.0, 1.06, 'dark', 3, 'z-')
    # 15 cm sIG 33: wheels, box trail, shield, cradle under the short barrel
    gz, gx = 2.10, .52; m = v.part('turret', (gx, 0, 1.6), 'hull', arc=[-5, 5]); g = v.part('gun', (gx, 0, gz - .05), 'turret', arc=[-4, 60]); b = v.part('barrel', (gx, 0, gz), 'gun', recoil=.45)
    if L < 3: b.lathe([(-.30, .125), (.0, .13), (.02, .118), (.86, .112), (.88, .125), (1.72, .100), (1.78, .108), (1.81, .108), (1.81, .076), (1.70, .070), (1.70, 0)] if L == 0 else [(-.30, .13), (.9, .115), (1.81, .10), (1.81, 0)], v.seg(12), (gx, 0, gz), 'x', ['steel'] * 8 + ['gap'] * 2 if L == 0 else 'steel', 3)
    else: b.lathe([(.5, .12), (1.81, .105), (1.81, 0)], 4, (gx, 0, gz), 'x', 'steel', 3)
    v.place('muzzle', (2.36, 0, gz), (1, 0, 0), 'barrel'); v.place('seat_1', (-.25, .55, 1.06)); v.place('seat_2', (-.35, -.55, 1.06)); v.place('seat_3', (.35, -.62, 1.06)); v.place('hatch_commander', (-.3, .5, 1.06))
    if L > 2: return
    g.prism([(-.35, gz - .16), (1.52, gz - .16), (1.56, gz - .20), (1.40, gz - .31), (-.20, gz - .33)] if L == 0 else [(-.35, gz - .15), (1.52, gz - .15), (1.40, gz - .31), (-.20, gz - .33)], -.105, .105, 'y', lod=2); g.box(-.40, -.02, -.15, .15, gz - .15, gz + .15, 'steel', 1)
    if L > 1: return
    m.box(gx - .16, gx + .20, -.42, .42, 1.50, 1.60, lod=1); [m.prism([(gx - .20, 1.58), (gx + .22, 1.58), (gx + .10, gz - .02), (gx - .10, gz - .02)], s * .20 - .02, s * .20 + .02, 'y', lod=1) for s in (1, -1)]
    for s in (1, -1):                                            # wheels: pressed discs with a rubber rim
        h.lathe([(-.06, .50), (-.055, .54), (.055, .54), (.06, .50), (.02, .46), (.0, .18), (.07, .14), (.07, 0)] if L == 0 else [(-.06, .53), (.06, .53), (.03, 0)], v.seg(16), (gx, s * .66, 1.60), 'y' if s > 0 else '-y', ['rubber'] * 3 + ['paint'] * 4 if L == 0 else ['rubber', 'paint'], 1)
        h.lathe([(0, .52), (.001, 0)], v.seg(16), (gx, s * .60, 1.60), '-y' if s > 0 else 'y', 'dark', 1)
        if L == 0:
            for i in range(8):
                with h.at(frame((gx, s * .672, 1.60), (0, s, 0)), R('Z', i * 45)): h.box(-.025, .025, .15, .47, -.01, .025, 'paint', 0, 'z-')
        h.prism([(.42, 1.40), (.42, 1.60), (-.80, 1.40), (-.92, 1.24), (-.92, 1.14), (-.60, 1.14)], s * .30 - .035, s * .30 + .035, 'y', lod=1)
    h.box(-.92, -.80, -.33, .33, 1.16, 1.36, lod=1); [m.poly([(1.02, a, 1.62), (1.02, c, 1.62), (.88, c, 2.60), (.88, a, 2.60)], 'paint', 1) for a, c in ((.13, .62), (-.62, -.13))]
    m.poly([(.88, -.62, 2.60), (.88, .62, 2.60), (.885, .62, 2.36), (.885, -.62, 2.36)][::-1], 'paint', 1)
    for s in h.mirror():
        with h.at(frame((.30, W, 1.95), (0, 1, 0))):
            h.cross(.36); h.row((-.95, -.88), (.95, -.88), 14, r=.010); h.line([(.52, -.88), (.52, .80)], .010, closed=False)
        with h.at(frame((-.52, W, 1.95), (0, 1, 0))): h.row((0, -.80), (0, .80), 9, r=.010)
        with h.at(frame((1.20, W, 1.45), (0, 1, 0))): visor(h, .22, .11, .03) if s > 0 else None
        h.box(-.50, -.10, W - .36, W - .05, 1.06, 1.34, 'boards', 1, 'z-')
    with h.at(frame((xf, .52, 1.36), (1, 0, 0))): visor(h, .32, .13, .04)
    with h.at(frame((xf, 0, 1.32), (1, 0, 0))): h.row((-.90, -.24), (.90, -.24), 15, r=.010); h.row((-.90, .24), (.90, .24), 15, r=.010); h.cross(.22)
    with h.at(frame((.10, W - .02, 2.795), (0, 0, 1), (0, 1, 0))): h.box(-.60, .70, -.02, .02, 0, .012, 'steel', -1)


KINDS = {'PzJager1': (lambda v: build(v.of('B'), B, top=hunter), 'german1940', (2, 2, 9)), 'SIG33': (lambda v: build(v.of('B'), B, top=howitzer, room=False), 'german1940', (4, 4, 9))}
