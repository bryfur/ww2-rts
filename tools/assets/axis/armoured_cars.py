"""German armoured cars of 1939: Sd.Kfz. 222 and 221 (light), Sd.Kfz. 231 with six wheels, Sd.Kfz. 231 with eight."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from parts import *
from cars import *
from lorries import wheels
up = (1, 0, 0)


def guard(p, path, y0, y1, lod=2, keep=None, t=.016):
    """An angular mudguard of flat plates with a turned-down rim, on the side in force."""
    pts = path if p.v.level < 2 or keep is None else [path[i] for i in keep]; n = len(pts)
    for a, b in zip(pts, pts[1:]): p.add([(a[0], y0, a[1]), (a[0], y1, a[1]), (b[0], y1, b[1]), (b[0], y0, b[1])], [(0, 1, 2, 3) if a[0] > b[0] else (3, 2, 1, 0)], lod=lod)
    if p.v.level == 0:
        p.add([(x, y1, z) for x, z in pts] + [(x, y1, z - .07) for x, z in pts], [(i, i + n, i + n + 1, i + 1) for i in range(n - 1)], lod=0)
        for a, b in zip(pts, pts[1:]): p.add([(a[0], y0, a[1] - t), (a[0], y1 - .004, a[1] - t), (b[0], y1 - .004, b[1] - t), (b[0], y0, b[1] - t)], [(3, 2, 1, 0) if a[0] > b[0] else (0, 1, 2, 3)], 'dark', 0)
        for x, z in pts[1:-1]: p.box(x - .01, x + .01, y0, y1 + .004, z - .004, z + .008, lod=-1)


# Sd.Kfz. 222: 4.80 by 1.95 by 2.00 m, Sd.Kfz. 221: 4.80 (4.56) by 1.95 by 1.70 m, wheelbase 2.80 m, tyres 210-18 (0.88 m)  (Wikipedia, Leichter Panzerspaehwagen: 4.80 by 1.95 by 1.70 for the family; the 222's height, wheelbase and tyres from memory).
# Outline of the plates: measured on a side view (tank-afv.com) scaled to 4.80 m; widths of roof and belly: guessed from photographs.
def light(v, kind):
    h = v.part('hull'); L = v.level; ax = [(1.66, .80, 0), (-1.16, .80, 0)]
    wheels(v, ax, .44, .22, holes=0, rim=.56, hub=.30, dish=.03)
    ST = [(-2.39, [(.28, .90), (.36, .84), (.30, .55)]), (-2.11, [(.36, 1.27), (.56, .92), (.36, .42)]), (-1.27, [(.50, 1.62), (.79, 1.24), (.42, .36)]), (-.80, [(.60, 1.62), (.86, 1.375), (.42, .36)]),
          (.43, [(.60, 1.62), (.86, 1.375), (.42, .36)]), (1.17, [(.50, 1.62), (.70, 1.16), (.42, .36)]), (1.29, [(.49, 1.40), (.67, 1.12), (.42, .36)]), (2.16, [(.36, 1.10), (.44, .80), (.36, .42)]), (2.38, [(.30, .66), (.34, .56), (.30, .48)])]
    if L >= 2: ST = [ST[i] for i in ((0, 1, 2, 4, 5, 6, 7, 8) if L == 2 else (0, 2, 4, 6, 8))]
    faceted(h, ST)
    for s in h.mirror():
        guard(h, [(2.06, .88), (1.98, 1.00), (1.32, 1.03), (1.14, .57)], .52, .975, keep=(1, 2, 3)); guard(h, [(-.50, .55), (-.86, 1.0), (-1.49, 1.0), (-1.78, .55)][::-1], .52, .975)
    if L < 2:
        chassis(h, -1.6, 1.9, .46, .30, .12)
        for x, y, _ in ax: h.tube([(x, -y, .44), (x, y, .44)], .045, 5, 'dark', 0, caps=False)
        for s in h.mirror():
            # below the kink the plates fall in: door in the middle, boxes beside it
            with on(h, (.43, .42, .36), (-.80, .42, .36), (.43, .86, 1.375), (.33, .56)): hatch(h, .56, .74, .014, .02, 'left')
            with on(h, (.43, .42, .36), (-.80, .42, .36), (.43, .86, 1.375), (.78, .56)): h.slab(.40, .52, .13, 0, lod=1); h.line([(-.20, .10), (.20, .10)], .008, closed=False, z=.133)
            with on(h, (1.17, .42, .36), (.43, .42, .36), (1.17, .70, 1.16), (.60, .40)): h.slab(.34, .36, .12, 0, lod=1); h.line([(-.17, .08), (.17, .08)], .008, closed=False, z=.123); h.box(-.02, .02, .02, .12, .12, .14, 'steel', -1)
            with on(h, (1.17, .70, 1.16), (.43, .86, 1.375), (1.17, .50, 1.62), (.42, .56)): visor(h, .25, .15, .03)                          # driver's side flap
            with on(h, (-1.27, .79, 1.24), (-2.11, .56, .92), (-1.27, .50, 1.62), (.48, .5)): hatch(h, .56, .22, .012, .02, 'up', handle=False)
            with on(h, (.43, .86, 1.375), (-.80, .86, 1.375), (.43, .60, 1.62), (.62, .52)): h.cross(.25, z=.012)
            with on(h, (1.0, .72, 1.20), (.1, .86, 1.375), (1.0, .60, 1.50), (.5, .10)): shovel(h)
            for a, b in (((1.29, .67, 1.12), (2.16, .44, .80)),): h.tube([Vector(a) * .98, Vector(b) * .98], .008, 3, 'steel', -1)
        for s in (1, -1): headlamp(h, (2.18, s * .74, 1.10), .095, stalk=.10, lod=1); h.tube([(1.98, s * .93, .98), (1.98, s * .93, 1.38)], .008, 3, 'white', 0)
        # Front: driver's plate with two flaps, the bonnet's lid, tow hooks
        with on(h, (1.29, -.49, 1.40), (1.29, .49, 1.40), (1.17, -.50, 1.62), (.5, .48)):
            for x in (.22, -.22):
                with h.at(T(x, 0, 0)): visor(h, .26, .12, .03)
        with on(h, (2.16, -.36, 1.10), (2.16, .36, 1.10), (1.29, -.49, 1.40), (.5, .5)): h.line([(0, -.40), (0, .40)], closed=False); h.row((-.34, -.36), (-.42, .38), 8, r=.008); h.row((.34, -.36), (.42, .38), 8, r=.008); h.cross(.24)
        with on(h, (2.38, -.30, .66), (2.38, .30, .66), (2.16, -.36, 1.10), (.5, .5)): louvres(h, .44, .28, 5, t=.02)
        for s in (1, -1): h.tube([(2.32, s * .26, .54), (2.42, s * .26, .52), (2.42, s * .26, .60)], .018, 4, 'steel', 0)
        # Roof and the slope over the engine at the back
        with h.at(frame((-1.04, 0, 1.622), (0, 0, 1), up)): h.line([(-.5, .30), (.5, .30)], closed=False); h.row((-.48, -.18), (.48, -.18), 8, r=.008)
        with on(h, (-2.11, .36, 1.27), (-2.11, -.36, 1.27), (-1.27, .50, 1.62), (.5, .5)): louvres(h, .52, .60, 7, t=.022); h.rect(.74, .80)
        with on(h, (-2.39, .28, .90), (-2.39, -.28, .90), (-2.11, .36, 1.27), (.5, .5)): louvres(h, .36, .22, 4, t=.02)
        with h.at(frame((-2.36, .19, .70), (-1, 0, 0))): number_plate(h, .22, .13)
        for s in (1, -1): muffler(h, (-1.60, s * .78, .82), (-2.12, s * .66, .80), .055, 1, lod=0, n=7); h.tube([(-2.12, s * .66, .80), (-2.22, s * .60, .90), (-2.24, s * .56, 1.10)], .026, 5, 'rust', 0)
        with h.at(T(-1.18, .82, 1.0)): jerrycan(h)
        with h.at(T(-1.18, -.82, 1.0)): chest(h, .5, .2, .16)
        v.place('exhaust', (-2.26, .56, 1.12), (-1, 0, .6)); v.place('smoke', (-1.7, 0, 1.45), (0, 0, 1)); v.place('hitch', (-2.4, 0, .55), (-1, 0, 0)); v.place('seat_driver', (.75, 0, 1.62)); antenna(v, 'antenna', (-.95, -.62, 1.55), 1.8)
    # The turret: open, ten sides (seven on the 221)
    big = kind == '222'; TX = -.10; Z = 1.625; hh = .34 if big else .16; r0, r1 = (.80, .55) if big else (.66, .50); n = 10 if big else 8
    if L >= 2: n = 6
    t = v.part('turret', (TX, 0, Z), 'hull'); t.lathe([(0, r0), (hh, r1)], n, (TX, 0, Z), smooth=False, lod=3, turn=.5)
    ring_ = [(TX + math.cos(2 * math.pi * (i + .5) / n) * r1, math.sin(2 * math.pi * (i + .5) / n) * r1) for i in range(n)]
    with t.at(frame((0, 0, Z + hh + .001), (0, 0, 1), (0, 1, 0))):
        pts = [(x, y) for x, y in ring_]
        if big:
            if L: net(t, pts)
            else:                                                # two leaves of wire mesh that fall open to the sides
                for i, s in enumerate((1, -1)):
                    half = sorted([q for q in pts if q[1] * s > -.001] + [(TX + r1 * .985, 0), (TX - r1 * .985, 0)], key=lambda q: math.atan2(q[1] - s * .1, q[0] - TX)); zz = Z + hh + .012
                    d = v.part(f'hatch_{i + 1}', (TX, s * r1 * .95, zz), 'turret', stow=[0.0, 0.0, 0.0, -105.0 * s, 0.0, 0.0])
                    with d.at(T(0, 0, zz)): net(d, half); d.poly([(x, y, -.004) for x, y in half[::-1]], 'dark', 0)
                t.poly([(x, y, -.004) for x, y in pts], 'dark', 0)
        else: t.poly([(x, y, 0) for x, y in pts], 'dark', 3)
    if L < 2:
        for s in t.mirror():
            a = 2 * math.pi * 1.5 / 10
            with t.at(T(TX, 0, 0), R('Z', 72 if big else 90), frame(((r0 + r1) / 2 * math.cos(math.pi / n), 0, Z + hh * .55), (hh, 0, r0 - r1))): visor(t, .20, .10 if big else .07, .025)
        with t.at(T(TX, 0, 0), R('Z', 180), frame(((r0 + r1) / 2 * math.cos(math.pi / n), 0, Z + hh * .5), (hh, 0, r0 - r1))): t.cross(.18) if big else None
    g = v.part('gun', (TX + .30, 0, Z + hh * .75), 'turret'); gz = Z + hh * .75
    if big:
        g.tube([(TX + .35, -.10, gz), (TX + .70, -.10, gz)], .045, v.seg(7), 'steel', 2, r2=.035); b = v.part('barrel', (TX + .6, -.10, gz), 'gun', recoil=.12)
        b.lathe([(0, .030), (.80, .022), (.81, .032), (.92, .034), (.92, 0)] if L == 0 else [(0, .032), (.92, .028)], v.seg(6), (TX + .70, -.10, gz), 'x', 'steel', 3); g.tube([(TX + .4, .12, gz), (TX + .98, .12, gz)], .020, 5 if L == 0 else 3, 'steel', 1)
        v.place('muzzle', (TX + 1.63, -.10, gz), (1, 0, 0), 'barrel'); v.place('muzzle_mg', (TX + 1.0, .12, gz), (1, 0, 0), 'gun')
    else:
        gz += .10; g.tube([(TX + .10, 0, gz), (TX + .75, 0, gz)], .022, 5 if L == 0 else 3, 'steel', 3); g.tube([(TX + .75, 0, gz), (TX + .95, 0, gz)], .012, 4, 'steel', 0); g.box(TX - .15, TX + .12, -.04, .04, gz - .06, gz + .04, 'steel', 1)
        v.place('muzzle', (TX + .97, 0, gz), (1, 0, 0), 'gun')
    v.place('hatch_commander', (TX - .15, 0, Z + hh), (1, 0, 0), 'turret')


# Sd.Kfz. 231 (6-Rad): 5.57 by 1.82 (2.10 with the mudguards) by 2.25 m, clearance 0.24 m; 2 cm KwK 30 and MG 13. All from a four-view with these figures (tank-afv.com).
def six(v):
    h = v.part('hull'); L = v.level; ax = [(1.864, .80, 0), (-.639, .80, .22), (-1.583, .80, .22)]
    wheels(v, ax, .41, .17, holes=6, rim=.62)
    ST = [(-2.78, [(.44, .92), (.47, .85), (.42, .80)]), (-2.46, [(.52, 1.50), (.73, 1.24), (.42, .50)]), (-2.02, [(.60, 1.565), (.80, 1.30), (.42, .40)]), (-1.93, [(.61, 1.71), (.81, 1.32), (.42, .40)]), (-.715, [(.76, 1.71), (.90, 1.507), (.42, .40)]),
          (.45, [(.59, 1.71), (.79, 1.30), (.42, .44)]), (.54, [(.58, 1.565), (.78, 1.29), (.42, .44)]), (2.0, [(.40, 1.37), (.56, 1.04), (.40, .52)]), (2.58, [(.36, 1.285), (.44, .98), (.38, .60)]), (2.78, [(.36, .82), (.38, .79), (.36, .66)])]
    if L >= 2: ST = [ST[i] for i in ((0, 1, 3, 4, 5, 6, 8, 9) if L == 2 else (0, 1, 4, 6, 8, 9))]
    faceted(h, ST)
    for s in h.mirror():
        if L == 3: h.poly([(1.3, .50, 1.0), (2.3, .50, 1.0), (2.3, 1.04, 1.0), (1.3, 1.04, 1.0)], lod=3); h.poly([(-2.2, .50, 1.1), (0, .50, 1.1), (0, 1.04, 1.1), (-2.2, 1.04, 1.1)], lod=3)
        guard(h, [(2.36, .86), (2.24, 1.02), (1.74, 1.0), (1.20, .55)], .50, 1.045, keep=(1, 2, 3)); guard(h, [(.10, .44), (-.42, 1.12), (-1.90, 1.12), (-2.28, .60)][::-1], .50, 1.045)
    if L < 2:
        chassis(h, -2.3, 2.3, .52, .34, .14)
        for x, y, _ in ax: h.tube([(x, -y, .41), (x, y, .41)], .05, 5, 'dark', 0, caps=False)
        for s in h.mirror():
            with on(h, (.54, .42, .44), (-.715, .42, .40), (.54, .78, 1.29), (.0, .55)): hatch(h, .72, .52, .014, .02, 'left')
            with on(h, (.54, .78, 1.29), (-.715, .90, 1.507), (.54, .58, 1.565), (.82, .45)): h.slab(.52, .16, .014, .02, lod=0); h.rect(.53, .17)
            with on(h, (.45, .79, 1.30), (-.715, .90, 1.507), (.45, .59, 1.71), (.16, .60)): visor(h, .26, .13, .03)
            with on(h, (-.715, .90, 1.507), (-1.93, .81, 1.32), (-.715, .76, 1.71), (.86, .62)): visor(h, .26, .12, .03)
            with on(h, (-.715, .90, 1.507), (-1.93, .81, 1.32), (-.715, .76, 1.71), (.30, .42)): h.cross(.18, z=.02)
            with on(h, (2.0, .56, 1.04), (.54, .78, 1.29), (2.0, .40, 1.37), (.36, .55)): hatch(h, .70, .20, .012, .02, 'up', handle=False)
            h.box(.92, 1.30, .60, .88, .80, 1.12, lod=0, skip='y-'); h.box(.915, 1.305, .60, .885, 1.0, 1.01, 'gap', -1)
        for s in (1, -1): headlamp(h, (2.36, s * .60, 1.17), .10, stalk=.05, lod=1); h.tube([(2.2, s * 1.0, 1.0), (2.2, s * 1.0, 1.42)], .008, 3, 'white', 0)
        with on(h, (2.78, -.36, .82), (2.78, .36, .82), (2.58, -.36, 1.285), (.5, .5)): louvres(h, .62, .40, 8, t=.02)
        with on(h, (2.58, -.36, 1.285), (2.58, .36, 1.285), (.54, -.58, 1.565), (.5, .5)): h.line([(0, -1.0), (0, 1.0)], closed=False); h.line([(-.46, -.25), (.46, -.25)], closed=False); h.row((-.36, -.96), (-.55, .96), 14, r=.008); h.row((.36, -.96), (.55, .96), 14, r=.008); h.cross(.26)
        with on(h, (.54, -.58, 1.565), (.54, .58, 1.565), (.45, -.59, 1.71), (.5, .5)):
            with h.at(T(.36, 0, 0)): visor(h, .34, .09, .025)
        for x, y in ((.28, .38), (-1.68, 0)): h.lathe([(0, .185), (.05, .17), (.09, .10), (.10, 0)] if L == 0 else [(0, .18), (.09, 0)], v.seg(12), (x, y, 1.71), lod=1); h.lathe([(0, .20), (.012, .20)], 20, (x, y, 1.71), mat='gap', lod=-1)
        with on(h, (-2.78, .44, .92), (-2.78, -.44, .92), (-2.46, .52, 1.50), (.5, .5)): hatch(h, .60, .50, .014, .02, 'left'); h.line([(0, -.25), (0, .25)], z=.016, closed=False)
        with on(h, (-2.46, .52, 1.50), (-2.46, -.52, 1.50), (-2.02, .60, 1.565), (.5, .5)): h.row((-.45, .1), (.45, .1), 8, r=.008)
        for s in (1, -1): muffler(h, (-.1, s * .98, .62), (-.95, s * .98, .62), .06, 2, lod=0, n=6)
        with h.at(frame((-2.80, .30, .70), (-1, 0, 0))): number_plate(h, .24, .14)
        with h.at(T(-1.15, .82, 1.13)): chest(h, .5, .24, .15)
        v.place('exhaust', (-1.0, .98, .6), (-1, .3, 0)); v.place('smoke', (1.5, 0, 1.45), (0, 0, 1)); v.place('hitch', (-2.8, 0, .6), (-1, 0, 0)); v.place('seat_driver', (.28, .38, 1.71)); antenna(v, 'antenna', (-1.75, -.62, 1.62), 1.9)
    heavy_turret(v, -.62, 1.715, [(.66, .60, .30, .56), (.05, .74, .54, .45), (-.45, .66, .54, .41), (-.80, .40, .54, .36)], .185)


def heavy_turret(v, TX, Z, plan, gz_):
    """The two-man turret of the heavy cars. plan: (x, half width at the foot, height, half width of the roof), front to back."""
    t = v.part('turret', (TX, 0, Z), 'hull'); L = v.level; q = plan if L < 3 else [plan[0], plan[-2]]
    roofx = {plan[0][0]: plan[0][0], plan[1][0]: plan[1][0] + .02, plan[2][0]: plan[2][0], plan[3][0]: plan[3][0] + .34}
    t.convex([(TX + x, s * y, Z) for x, y, _, _ in q for s in (1, -1)] + [(TX + roofx[x], s * r, Z + z) for x, _, z, r in q for s in (1, -1)], lod=3, skip=lambda n, c: n.z < -.9)
    g = v.part('gun', (TX + plan[0][0], 0, Z + gz_), 'turret'); x, gz = TX + plan[0][0], Z + gz_; b = v.part('barrel', (x + .1, -.09, gz), 'gun', recoil=.12)
    if L < 2:
        g.box(x - .02, x + .05, -.42, .34, Z + .05, Z + .28, lod=1, skip='x-'); g.tube([(x + .04, -.09, gz), (x + .32, -.09, gz)], .046, v.seg(7), 'steel', 1, r2=.036); g.tube([(x + .04, -.30, gz), (x + .42, -.30, gz)], .020, 5 if L == 0 else 3, 'steel', 1); g.tube([(x + .42, -.30, gz), (x + .52, -.30, gz)], .012, 4, 'steel', 0)
    b.lathe([(.25, .028), (.86, .022), (.87, .032), (.98, .034), (.98, 0)] if L == 0 else [(.05, .034), (.98, .028)], v.seg(6), (x, -.09, gz), 'x', 'steel', 3)
    v.place('muzzle', (x + 1.0, -.09, gz), (1, 0, 0), 'barrel'); v.place('muzzle_mg', (x + .54, -.30, gz), (1, 0, 0), 'gun'); v.place('hatch_commander', (TX - .21, 0, Z + plan[1][2] + .01), (1, 0, 0), 'turret')
    if L > 1: return
    (a, ya, za, ra), (c, yc, zc, rc), (d, yd, zd, rd), (e, ye, ze, re) = plan
    for s in t.mirror():
        with on(t, (TX + c, yc, Z), (TX + d, yd, Z), (TX + c, rc, Z + zc), (.45, .55)): t.lathe([(0, .11), (.02, .105), (.02, 0)], v.seg(10), lod=0); visor(t, .14, .07, .035)
        with on(t, (TX + a, ya, Z), (TX + c, yc, Z), (TX + a, ra, Z + za), (.62, .6)): t.lathe([(0, .035), (.02, .03), (.02, 0)], 8, lod=-1)
    with on(t, (TX + e, ye, Z), (TX + e, -ye, Z), (TX + e + .34, re, Z + ze), (.5, .5)): hatch(t, .58, .40, .016, .04, 'left', handle=False); t.line([(0, -.2), (0, .2)], z=.018, closed=False); [(t.box(k * .15 - .06, k * .15 + .06, -.02, .02, .016, .03, lod=-1)) for k in (1, -1)]
    with t.at(frame((TX - .21, 0, Z + zc), (0, 0, 1), up)): t.rect(.70, .54)
    for s, hg in ((1, 'front'), (-1, 'back')): box_lid(t, TX - .21 + s * .128, 0, .66, .25, Z + zc, hg)
    with t.at(plate((TX + a, -ra, Z + za), (TX + a, ra, Z + za), (TX + c, -rc, Z + zc), (.5, .5))): t.row((-.48, -.22), (.48, -.22), 9, r=.008)


# Sd.Kfz. 231 (8-Rad): 5.85 by 2.20 by 2.35 m (Wikipedia: 5.9 by 2.2; height without the frame aerial and the wheels, 0.86 m, from memory). Outline measured on a side view scaled to 5.85 m; widths guessed.
def eight(v):
    h = v.part('hull'); L = v.level; ax = [(2.06, .87, 0), (.713, .87, 0), (-.684, .87, 0), (-2.04, .87, 0)]
    wheels(v, ax, .43, .22, holes=6, rim=.60)
    ST = [(-2.88, [(.50, 1.0), (.54, .96), (.48, .90)]), (-2.60, [(.58, 1.38), (.72, 1.12), (.46, .44)]), (-.82, [(.66, 1.70), (.90, 1.26), (.46, .38)]), (-.56, [(.67, 1.87), (.92, 1.28), (.46, .38)]), (.10, [(.70, 1.88), (.94, 1.30), (.46, .38)]),
          (1.72, [(.58, 1.87), (.86, 1.24), (.46, .38)]), (1.84, [(.56, 1.69), (.84, 1.23), (.46, .38)]), (2.57, [(.48, 1.42), (.68, 1.10), (.44, .46)]), (2.88, [(.44, 1.02), (.50, .98), (.42, .80)])]
    if L >= 2: ST = [ST[i] for i in ((0, 1, 3, 4, 5, 6, 7, 8) if L == 2 else (0, 1, 3, 5, 7, 8))]
    faceted(h, ST)
    for s in h.mirror():
        for a, b in (((2.58, .66), (.27, .84)), ((-.30, .84), (-2.52, .66))): guard(h, [(a[0], a[1]), (a[0] - .16, 1.13), (b[0] + .16, 1.13), (b[0], b[1])], .60, 1.10)
    if L < 2:
        chassis(h, -2.4, 2.4, .50, .36, .14)
        for x, y, _ in ax: h.tube([(x, -y, .43), (x, y, .43)], .05, 5, 'dark', 0, caps=False)
        for s in h.mirror():
            with on(h, (1.72, .46, .38), (.10, .46, .38), (1.72, .86, 1.24), (.98, .62)): hatch(h, .50, .52, .014, .03, 'left')
            with on(h, (1.72, .86, 1.24), (.10, .94, 1.30), (1.72, .58, 1.87), (.12, .72)): visor(h, .28, .13, .03)
            with on(h, (-.10, .94, 1.30), (-.82, .90, 1.26), (-.10, .70, 1.88), (.72, .70)): visor(h, .26, .12, .03)
            with on(h, (1.72, .86, 1.24), (.10, .94, 1.30), (1.72, .58, 1.87), (.80, .5)): h.cross(.30, z=.02)
            with on(h, (-.82, .90, 1.26), (-2.60, .72, 1.12), (-.82, .66, 1.70), (.60, .5)): hatch(h, .60, .20, .012, .02, 'up', handle=False)
            for x in (1.40, -1.45): h.box(x - .30, x + .30, .82, 1.06, 1.13, 1.26, lod=0, skip='z-')
        for s in (1, -1): headlamp(h, (2.76, s * .60, 1.14), .095, stalk=.05, lod=1); h.tube([(2.5, s * 1.05, 1.1), (2.5, s * 1.05, 1.6)], .008, 3, 'white', 0); h.tube([(-2.4, s * 1.05, 1.1), (-2.4, s * 1.05, 1.6)], .008, 3, 'white', 0)
        with on(h, (1.84, -.56, 1.69), (1.84, .56, 1.69), (1.72, -.58, 1.87), (.5, .5)):
            for x in (.25, -.25):
                with h.at(T(x, 0, 0)): visor(h, .30, .10, .03)
        with on(h, (2.57, -.48, 1.42), (2.57, .48, 1.42), (1.84, -.56, 1.69), (.5, .5)): hatch(h, .60, .44, .014, .04, 'up'); h.row((-.46, -.32), (.46, -.32), 9, r=.008)
        with on(h, (2.88, -.44, 1.02), (2.88, .44, 1.02), (2.57, -.48, 1.42), (.5, .5)): h.cross(.24)
        with on(h, (-2.60, .58, 1.38), (-2.60, -.58, 1.38), (-.82, .66, 1.70), (.5, .5)):
            for y in (.42, -.46):
                with h.at(T(0, y, 0)): louvres(h, .84, .44, 5, t=.025)
            with h.at(T(0, 0, 0)): h.rect(1.04, .24); h.row((-.5, -.8), (.5, -.8), 9, r=.008)
        for x, y in ((1.42, .30), (-.40, -.30)):
            with h.at(frame((x, y, 1.875), (0, 0, 1), up)): hatch(h, .42, .36, .016, .03, 'left' if y > 0 else 'right')
        with h.at(frame((-2.89, .30, .86), (-1, 0, 0))): number_plate(h, .24, .14)
        for s in (1, -1): muffler(h, (-2.30, s * 1.0, 1.20), (-2.72, s * .92, 1.0), .07, 1, lod=1, n=7)
        v.place('exhaust', (-2.8, .92, .98), (-1, 0, .3)); v.place('smoke', (-1.8, 0, 1.55), (0, 0, 1)); v.place('hitch', (-2.9, 0, .7), (-1, 0, 0)); v.place('seat_driver', (1.42, .30, 1.87)); antenna(v, 'antenna', (-.5, -.86, 1.5), 1.9)
    heavy_turret(v, .72, 1.885, [(.72, .56, .27, .50), (.05, .72, .48, .46), (-.42, .66, .48, .42), (-.76, .40, .48, .36)], .165)


KINDS = {'Car222': (lambda v: light(v, '222'), 'german1939', (2.0, 7.1, .5)), 'Car222.1': (lambda v: light(v, '221'), 'german1939', (6.0, 2.2, .1)), 'Car231': (six, 'german1939', (4.4, 9.1, .8)), 'Car231.1': (eight, 'german1939', (8.0, 3.7, .2))}
