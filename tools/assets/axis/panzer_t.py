"""The Czech tanks in German service: Panzer 35(t) (Skoda LT vz. 35) and Panzer 38(t) Ausf. A (CKD LT vz. 38); Poland, September 1939. All plates riveted."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
import crosses
from parts import *
up = (1, 0, 0)


def riveted(p, a, b, c, every=.09, inset=.028, r=.011, rows=(), d=None):
    """Rivets round the edge of the plate through a (lower left), b (lower right), c (upper left) and d (upper right; without it a parallelogram);
    rows: further ones up the plate, as shares of its width."""
    if p.v.level: return
    a, b, c = Vector(a), Vector(b), Vector(c); d = Vector(d) if d is not None else b + c - a; F = plate(a, b, c, (0, 0)); back = F.inverted()
    q = [(back @ x).to_2d() for x in (a, b, d, c)]; mid = sum(q, Vector((0, 0))) / 4
    def to(u, v): return (q[0] * (1 - u) + q[1] * u) * (1 - v) + (q[3] * (1 - u) + q[2] * u) * v
    w0, w1, h = (q[1] - q[0]).length, (q[2] - q[3]).length, max(.05, ((q[3] + q[2]) / 2 - (q[0] + q[1]) / 2).length); iu, iv = inset / max(w0, w1), inset / h
    pts = []
    for v_, w in ((iv, w0), (1 - iv, w1)): n = max(2, int(w / every)); pts += [to(iu + (1 - 2 * iu) * i / (n - 1), v_) for i in range(n)]
    m = max(2, int(h / every)) - 2
    for u in (iu, 1 - iu, *rows): pts += [to(u, iv + (1 - 2 * iv) * (i + 1) / (m + 1)) for i in range(m)]
    with p.at(F): p.bolts([(x.x, x.y, 0) for x in pts], r=r)


# ---- 35(t): 4.90 by 2.06 to 2.10 by 2.37 m; tracks 320 mm; eight small double wheels a side in two trucks, a tension wheel, sprocket at the back; 3.7 cm KwK 34(t) L/40, two MG 37(t)
# (Wikipedia, Panzer 35(t)). Places measured on a side view (tank-afv.com) scaled to 4.90 m; widths of the upper hull guessed from photographs.
def t35(v):
    L = v.level; h = v.part('hull'); Y = .89
    road = [-1.59, -1.186, -.745, -.32, .17, .627, 1.12, 1.495]
    running_gear(v, Y, (road, .205, lambda a, at: road_wheel(v, a, at, .165, .22, gap=.09, rubber=.20, dish=.015, hub=.34, sides=10, holes=0, bolts=6, hub_out=.01)),
        (-2.10, .52, .270, lambda a, at: sprocket(v, a, at, .30, .24, 19, windows=8, hub=.36, sides=14, face=.02, tooth=.03)),
        (2.12, .79, .245, lambda a, at: disc_idler(v, a, at, .245, .20, windows=0, sides=13, dish=.02, hub=.42)),
        ([(-1.50, .73), (-.70, .77), (.37, .85), (1.26, .89)], .105, lambda a, at: roller(v, a, at, .105, .18, 8)), (.32, .097, .04))
    F0, F1 = 1.09, .93; fz = lambda x: F0 + (F1 - F0) * (2.2 - x) / 4.4
    tub = [(-2.10, .62), (-1.85, .35), (1.70, .35), (2.06, .60), (2.12, .92), (1.62, 1.09), (1.62, 1.14), (-2.10, .98)]
    h.prism(tub if L < 2 else [tub[i] for i in (0, 1, 2, 4, 5, 7)], -.70, .70, 'y', lod=3)
    # Upper hull: driver's plate, flat roof, engine deck that slopes at the back
    up0 = [(1.62, 1.05), (1.47, 1.47), (-1.42, 1.47), (-1.66, 1.33), (-2.22, .96), (-2.22, .90)]
    h.prism(up0 if L < 2 else [up0[i] for i in (0, 1, 2, 4, 5)], -.80, .80, 'y', lod=3)
    f = [(2.44, .84), (2.37, 1.02), (2.12, 1.105), (1.6, fz(1.6) + .025), (-1.9, fz(-1.9)), (-2.30, .88), (-2.45, .78)]
    if L >= 1: f = [f[i] for i in (0, 2, 4, 6)]
    for s in h.mirror():
        if L == 0: h.prism(f + [(x, z - .014) for x, z in reversed(f)], .70, 1.05)
        else: [h.poly([(b[0], .70, b[1]), (a[0], .70, a[1]), (a[0], 1.05, a[1]), (b[0], 1.05, b[1])], lod=3) for a, b in zip(f, f[1:])]
        if L == 0:
            for c in (-.95, .87):                                # the two trucks with their springs
                h.box(c - .62, c + .62, .93, .97, .30, .40, 'paint', 0); h.convex([(c + a, y, z) for y in (.72, .94) for a, z in ((-.16, .42), (.16, .42), (.10, .70), (-.10, .70))], lod=0); h.box(c - .42, c + .42, .80, .90, .40, .46, 'steel', 0, 'z-', top=(c - .10, c + .10, .80, .90))
            h.lathe([(-.09, .15), (.09, .15), (.10, 0)], 10, (1.90, Y, .39), 'y', ['rubber', 'paint'], 0); h.box(1.62, 1.92, .74, .82, .40, .70, 'paint', 0)
    if L < 2:
        riveted(h, (1.62, -.80, 1.08), (1.62, .80, 1.08), (1.47, -.80, 1.47)); riveted(h, (2.12, -.70, .92), (2.12, .70, .92), (1.62, -.70, 1.09)); riveted(h, (2.06, -.70, .62), (2.06, .70, .62), (2.12, -.70, .92))
        for s in h.mirror(): riveted(h, (1.60, .80, 1.10), (-1.42, .80, .97), (1.60, .80, 1.44), rows=(.25, .5, .75))
        with on(h, (1.62, -.80, 1.08), (1.62, .80, 1.08), (1.47, -.80, 1.47), (.5, .5)):
            with h.at(T(-.38, .02, 0)): h.slab(.36, .20, .02, .02, lod=0); visor(h, .22, .08, .035)                   # the driver sits on the right
            with h.at(T(.36, .0, 0)): h.lathe([(0, .13), (.04, .125), (.09, .09), (.10, 0)], v.seg(12), lod=0); h.tube([(0, 0, .08), (0, 0, .42)], .022, 6, 'steel', 0)
        with on(h, (2.12, -.70, .92), (2.12, .70, .92), (1.62, -.70, 1.09), (.5, .5)): hatch(h, .56, .34, .014, .03, 'up'); h.row((-.3, -.2), (.3, -.2), 6)
        for s in h.mirror():
            with h.at(frame((2.13, .46, .80), (1, 0, 0))): tow_shackle(h)
            with h.at(frame((-.95, .802, 1.25), (0, 1, 0))): h.cross(.24, of=1940)
            with h.at(frame((.95, .802, 1.28), (0, 1, 0))): slit(h, .12)
        with h.at(frame((1.12, -.42, 1.47), (0, 0, 1), up)): hatch(h, .46, .40, .016, .02, 'right')
        with h.at(frame((-1.02, 0, 1.47), (0, 0, 1), up)):
            for x in (-.40, .40):
                with h.at(T(x, 0, 0)): hatch(h, .66, .62, .014, .02, 'right' if x > 0 else 'left')
            h.row((-.76, .37), (.76, .37), 16)
        with on(h, (-2.22, .80, .96), (-2.22, -.80, .96), (-1.66, .80, 1.33), (.5, .5)): louvres(h, 1.10, .40, 7, t=.025); h.row((-.75, .30), (.75, .30), 15); h.row((-.75, -.30), (.75, -.30), 15)
        muffler(h, (-2.30, -.50, .84), (-2.30, .50, .84), .085, 2, lod=1, n=8)
        headlamp(h, (2.10, .30, 1.10), .085, stalk=.06); headlamp(h, (2.10, -.30, 1.10), .085, stalk=.06)
        for s, y in ((1, .93), (-1, -.93)):
            with h.at(frame((.35, y, fz(.35)), (0, 0, 1), (0, s, 0)), R('Z', 0), R('Y', 2 * s)): shovel(h) if s > 0 else bar(h, 1.2); clamps(h, (-.3, .3))
        with h.at(frame((-1.15, .92, fz(-1.15)), (0, 0, 1), (0, 1, 0))): chest(h, .56, .20, .15)
        with h.at(frame((-1.15, -.92, fz(-1.15)), (0, 0, 1), (0, -1, 0))): jack(h)
        with h.at(frame((1.35, -.92, fz(1.35)), (0, 0, 1), (0, -1, 0))): chest(h, .40, .20, .13, 'wood')
        antenna(v, 'antenna', (1.52, .72, 1.40), 1.7)
    # Places for the game's numbers (digits.py): height in cm, style 1 = the small black plate of 1939. That every tank had it on both sides and behind is an assumption
    for a, s in (('a', 1), ('b', -1)): v.place(f'number_{a}_14_1', (-.20, s * .802, 1.32), (0, s, 0))
    if L < 2:
        with h.at(frame((-2.222, .44, .82), (-1, 0, 0))): h.cross(.20, of=1940)
    v.place('number_c_14_1', (-2.23, .52, .925), (-1, 0, .1))
    v.place('exhaust', (-2.38, -.4, .84), (-1, 0, 0)); v.place('smoke', (-1.7, 0, 1.3), (0, 0, 1)); v.place('hitch', (-2.25, 0, .6), (-1, 0, 0)); v.place('seat_driver', (1.12, -.42, 1.47))
    t_turret(v, .10, 1.485, [(.80, .52), (.55, .66), (-.25, .68), (-.79, .50)], [(.70, .50), (.50, .60), (-.25, .62), (-.70, .46)], .54, (.12, .22), .355, .24, .235, 1.18, 'skoda')


# ---- 38(t) Ausf. A: 4.61 by 2.14 by 2.25 m, four wheels of 775 mm, two rollers, tracks 293 mm; 3.7 cm KwK 38(t) L/47.8, two MG 37(t) (Wikipedia, Panzer 38(t); wheels and tracks from memory).
# Places measured on a side view (tank-afv.com) scaled to 4.61 m.
def t38(v):
    # B to D (1940) differ from the A in small things only; E (1941): a straight front plate and 25 mm more there
    L = v.level; h = v.part('hull'); Y = .90
    road = [-1.346, -.445, .455, 1.327]
    running_gear(v, Y, (road, .4275, lambda a, at: road_wheel(v, a, at, .3875, .12, rubber=.13, dish=.03, hub=.16, sides=18, holes=0, bolts=14, hub_out=-.012)),
        (1.96, .72, .285, lambda a, at: sprocket(v, a, at, .315, .22, 19, windows=8, hub=.42, sides=14, face=.02, tooth=.03)),
        (-1.91, .53, .260, lambda a, at: disc_idler(v, a, at, .26, .18, windows=9, sides=14, dish=.02, hub=.34, win_r=.15, win_at=.70)),
        ([(.05, .855), (.95, .885)], .11, lambda a, at: roller(v, a, at, .11, .14, 8)), (.293, .104, .04))
    fz = lambda x: 1.09 - (1.6 - x) * .037
    tub = [(-2.02, .60), (-1.75, .42), (1.55, .42), (1.98, .62), (2.06, .90), (1.40, 1.10), (1.40, 1.14), (-2.02, .98)]
    h.prism(tub if L < 2 else [tub[i] for i in (0, 1, 2, 4, 5, 7)], -.72, .72, 'y', lod=3)
    # Upper hull: the driver's plate stands forward on the right half, the rest a little back; engine deck with sloping sides
    h.box(-.60, 1.22, -.86, .86, 1.0, 1.44, 'paint', 3, 'z-', top=(-.60, 1.14, -.84, .84)); h.box(1.10, 1.46, -.74, .10 if v.mark != 'E' else .80, 1.06, 1.42, 'paint', 2, 'z- x-', top=(1.10, 1.38, -.72, .08 if v.mark != 'E' else .78))              # one flat plate from the E on
    h.convex([(-.59, s * .84, 1.0) for s in (1, -1)] + [(-.59, s * .66, 1.43) for s in (1, -1)] + [(-1.72, s * .62, 1.39) for s in (1, -1)] + [(-2.02, s * .66, 1.14) for s in (1, -1)] + [(-2.04, s * .80, .98) for s in (1, -1)], lod=3, skip=lambda q, c: q.z < -.9)
    f = [(2.30, .82), (2.20, 1.0), (1.95, 1.09), (1.5, fz(1.5)), (-1.9, fz(-1.9)), (-2.31, .90)]
    if L >= 1: f = [f[i] for i in (0, 2, 4, 5)]
    for s in h.mirror():
        if L == 0: h.prism(f + [(x, z - .014) for x, z in reversed(f)], .72, 1.065)
        else: [h.poly([(b[0], .72, b[1]), (a[0], .72, a[1]), (a[0], 1.065, a[1]), (b[0], 1.065, b[1])], lod=3) for a, b in zip(f, f[1:])]
        if L == 0:
            for c in (.89, -.895): h.box(c - .34, c + .34, .74, .82, .62, .70, 'steel', 0, 'z-', top=(c - .12, c + .12, .74, .82)); h.box(c - .07, c + .07, .72, .84, .42, .66, 'paint', 0)
    if L < 2:
        riveted(h, (1.46, -.74, 1.08), (1.46, .10, 1.08), (1.38, -.72, 1.42)); riveted(h, (2.06, -.72, .90), (2.06, .72, .90), (1.40, -.72, 1.10)); riveted(h, (1.98, -.72, .64), (1.98, .72, .64), (2.06, -.72, .90))
        for s in h.mirror(): riveted(h, (1.22, .86, 1.10), (-.60, .86, 1.03), (1.14, .84, 1.44), rows=(.33, .66))
        with on(h, (1.46, -.74, 1.08), (1.46, .10, 1.08), (1.38, -.72, 1.42), (.5, .5)): h.slab(.40, .19, .02, .02, lod=0); visor(h, .26, .08, .035)
        with on(h, *(((1.22, .10, 1.08), (1.22, .86, 1.08), (1.14, .10, 1.44)) if v.mark != 'E' else ((1.46, .06, 1.08), (1.46, .80, 1.08), (1.38, .06, 1.42))), (.5, .5)): h.lathe([(0, .12), (.04, .115), (.09, .08), (.10, 0)], v.seg(12), lod=0); h.tube([(0, 0, .08), (0, 0, .40)], .022, 6, 'steel', 0)
        with on(h, (2.06, -.72, .90), (2.06, .72, .90), (1.40, -.72, 1.10), (.5, .5)): hatch(h, .52, .40, .014, .03, 'up')
        for s in h.mirror():
            with h.at(frame((2.07, .46, .78), (1, 0, 0))): tow_shackle(h)
            with h.at(frame((.30, .862, 1.25), (0, 1, .02))): h.cross(.24, of=1940)
            with h.at(frame((.92, .862, 1.27), (0, 1, .02))): slit(h, .12)
        with h.at(frame((.92, -.38, 1.44), (0, 0, 1), up)): hatch(h, .44, .38, .016, .02, 'right')
        with on(h, (-1.72, .62, 1.39), (-1.72, -.62, 1.39), (-.59, .66, 1.43), (.5, .5)):
            with h.at(T(0, .10, 0)): hatch(h, .98, .62, .014, .03, 'left'); h.line([(0, -.30), (0, .30)], z=.016, closed=False)
            with h.at(T(0, -.40, 0)): louvres(h, .96, .20, 4, t=.025)
            h.row((-.60, .52), (.60, .52), 13)
        with on(h, (-2.02, .66, 1.14), (-2.02, -.66, 1.14), (-1.72, .62, 1.39), (.5, .5)): louvres(h, .90, .24, 5, t=.02)
        muffler(h, (-2.14, -.48, 1.08), (-2.14, .48, 1.08), .085, 2, lod=1, n=8); h.tube([(-2.14, -.30, 1.14), (-2.18, -.30, 1.28)], .028, 5, 'rust', 0)
        headlamp(h, (1.85, .52, 1.20), .085, stalk=.05); headlamp(h, (1.85, -.52, 1.20), .085, stalk=.05)
        for s, y in ((1, .95), (-1, -.95)):
            with h.at(frame((.30, y, fz(.30)), (0, 0, 1), (0, s, 0)), R('Y', 2 * s)): shovel(h) if s > 0 else bar(h, 1.2); clamps(h, (-.3, .3))
        with h.at(frame((-1.15, .94, fz(-1.15)), (0, 0, 1), (0, 1, 0))): chest(h, .56, .20, .16)
        with h.at(frame((-1.15, -.94, fz(-1.15)), (0, 0, 1), (0, -1, 0))): jack(h)
        antenna(v, 'antenna', (1.05, .72, 1.44), 1.7)
    # Places for the game's numbers (digits.py): height in cm, style 1 = the small black plate of 1939. That every tank had it on both sides and behind is an assumption
    for a, s in (('a', 1), ('b', -1)): v.place(f'number_{a}_14_1', (-.25, s * .862, 1.27), (0, s, .02))
    if L < 2:
        with h.at(frame((-2.022, .44, .82), (-1, 0, 0))): h.cross(.20, of=1940)
    v.place('number_c_14_1', (-2.03, 0, .80), (-1, 0, 0))
    v.place('exhaust', (-2.2, -.3, 1.3), (-1, 0, .4)); v.place('smoke', (-1.3, 0, 1.45), (0, 0, 1)); v.place('hitch', (-2.1, 0, .6), (-1, 0, 0)); v.place('seat_driver', (.92, -.38, 1.44))
    t_turret(v, .02, 1.455, [(.86, .46), (.60, .62), (-.30, .66), (-.87, .46)], [(.78, .44), (.55, .56), (-.30, .60), (-.76, .42)], .53, (.16, .20), .34, .22, .245, 1.32, 'ckd')


def t_turret(v, TX, Z, base, roof, H, cup, cr, ch, gz_, reach, make_):
    """The riveted turret of both: flat front with gun and, to its right, a machine gun in a ball; a cupola at the left; a bustle for ammunition."""
    t = v.part('turret', (TX, 0, Z), 'hull'); L = v.level
    b, r = (base, roof) if L < 2 else ([base[0], base[2], base[3]], [roof[0], roof[2], roof[3]]) if L == 2 else ([base[0], base[3]], [roof[0], roof[3]])
    if L == 3: b, r = [(x, y * 1.12) for x, y in b], [(x, y * 1.12) for x, y in r]
    front = H - .10
    t.convex([(TX + x, s * y, Z) for x, y in b for s in (1, -1)] + [(TX + x, s * y, Z + (front if i == 0 else H)) for i, (x, y) in enumerate(r) for s in (1, -1)], lod=3, skip=lambda n, c: n.z < -.9)
    if L == 0: t.lathe([(-.02, .62), (.02, .62)], 18, (TX - .05, 0, Z), mat='dark')
    cx, cy = cup
    if L < 2: t.lathe([(-.05, cr), (ch * .62, cr), (ch * .66, cr * 1.05), (ch * .80, cr * 1.0), (ch, cr * .72), (ch, 0)] if make_ == 'skoda' else [(-.05, cr), (ch * .8, cr), (ch, cr * .88), (ch, 0)], v.seg(14), (TX + cx, cy, Z + H), lod=1)
    else: t.lathe([(0, cr), (ch, cr * .85), (ch, 0)], v.seg(12), (TX + cx, cy, Z + H), lod=3)
    gx, gz = TX + base[0][0] - .03, Z + gz_; g = v.part('gun', (gx, .06, gz), 'turret'); bb = v.part('barrel', (gx + .1, .06, gz), 'gun', recoil=.25)
    if L < 2:
        g.lathe([(0, .165), (.05, .16), (.11, .11), (.14, .08), (.14, 0)], v.seg(10), (gx, .06, gz), 'x', lod=1)
        with t.at(T(gx, -.28, gz + .04)): t.lathe([(0, .108), (.04, .104), (.09, .07), (.11, 0)], v.seg(10), axis='x', lod=0); g.tube([(gx + .08, -.28, gz + .04), (gx + .44, -.28, gz + .04)], .022, 6, 'steel', 1)
    if make_ == 'skoda':
        prof = [(.10, .055), (.95, .040), (.96, .055), (1.10, .058), (1.18, .050), (1.18, 0)]
        if L == 0: g.tube([(gx + .10, .06, gz + .115), (gx + .74, .06, gz + .115), (gx + .84, .06, gz + .115)], .058, 7, 'steel', 0)
    else: prof = [(.10, .060), (.30, .055), (.32, .042), (1.32, .032), (1.32, 0)]
    bb.lathe(prof if L == 0 else [(0, .06), (reach, .038), (reach, 0)], v.seg(8), (gx, .06, gz), 'x', 'steel', 3)
    v.place('muzzle', (gx + reach + .02, .06, gz), (1, 0, 0), 'barrel'); v.place('muzzle_mg', (gx + .46, -.28, gz + .04), (1, 0, 0), 'gun'); v.place('hatch_commander', (TX + cx, cy, Z + H + ch), (1, 0, 0), 'turret')
    if L > 1: return
    for s in t.mirror():
        for i in range(3):
            A, B, C = (TX + base[i][0], base[i][1], Z), (TX + base[i + 1][0], base[i + 1][1], Z), (TX + roof[i][0], roof[i][1], Z + (front if i == 0 else H)); riveted(t, A, B, C, .085, .025, .010, d=(TX + roof[i + 1][0], roof[i + 1][1], Z + H))
            if i == 1:
                with on(t, A, B, C, (.5, .5)): t.cross(.32)
                with on(t, A, B, C, (.12, .62)): slit(t, .10)
            if i == 2:
                with on(t, A, B, C, (.45, .6)): slit(t, .10)
    riveted(t, (TX + base[0][0], -base[0][1], Z), (TX + base[0][0], base[0][1], Z), (TX + roof[0][0], -roof[0][1], Z + front), .085, .025, .010, d=(TX + roof[0][0], roof[0][1], Z + front))
    riveted(t, (TX + base[3][0], base[3][1], Z), (TX + base[3][0], -base[3][1], Z), (TX + roof[3][0], roof[3][1], Z + H), .085, .025, .010, d=(TX + roof[3][0], -roof[3][1], Z + H))
    with on(t, (TX + base[3][0], base[3][1], Z), (TX + base[3][0], -base[3][1], Z), (TX + roof[3][0], roof[3][1], Z + H), (.5, .5)): t.cross(.32)
    with on(t, (TX + base[0][0], -base[0][1], Z), (TX + base[0][0], base[0][1], Z), (TX + roof[0][0], -roof[0][1], Z + front), (.86, .66)): t.cross(.22)
    with t.at(T(TX + cx, cy, Z + H)):
        for a in (0, 90, 180, 270):
            with t.at(R('Z', a), frame((cr * 1.01, 0, ch * .36), (1, 0, 0))): t.box(-.09, .09, -.035, .035, -.01, .025, 'paint', 0, 'z-'); t.box(-.07, .07, -.010, .010, .025, .027, 'gap', -1, 'z-')
        t.lathe([(0, .04), (.09, .038), (.09, .05), (.14, .05), (.14, 0)], 7, (cr * .84, cr * .2, ch * .62), mat='steel', lod=0)
    lid(t, [(TX + cx + math.cos(2 * math.pi * i / 10) * cr * .70, cy + math.sin(2 * math.pi * i / 10) * cr * .70) for i in range(10)], Z + H + ch, 'back')
    with t.at(frame((TX + .35, -.28, Z + H - .02), (.12, 0, 1), up)): t.lathe([(0, .05), (.10, .045), (.10, 0)], 8, mat='steel', lod=0)
    with t.at(frame((TX - .45, -.22, Z + H), (0, 0, 1), up)): t.row((-.12, 0), (.12, 0), 4); t.rect(.34, .30)


KINDS = {'Pz38B': (lambda v: t38(v.of('B')), 'german1939', (3, 6, 2)), 'Pz38E': (lambda v: t38(v.of('E')), 'german1940', (8, 1, 5)), 'Pz35': (t35, 'german1939', (3.9, 1.6, .5)), 'Pz38': (t38, 'german1939', (7.2, 5.9, .4))}
