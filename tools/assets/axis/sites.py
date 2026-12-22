"""Building sites, 1936 to 1939 (motorways, western line, barracks, works): shovel excavator, tower crane, derrick, steam roller, concrete mixer, field railway with tip wagons.
Sizes free, from memory of machines of that time: shovel with 1 cubic metre, 3.0 m wide; tower crane 21 m under the jib of 20 m; steam roller 5.6 by 2.1 by 3.0 m, 12 t; field railway of 600 mm gauge, tip wagon .75 cubic metres. No maker's names.
Excavator and crane: `turret` turns, `gun` is the boom."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import colours
from kit import *
from parts import *
from cars import steering
from carts import *
up = (1, 0, 0)


def lattice(h, a, b, wa, wb, bays, r=.035, mat='paint', lod=3, far=.7):
    """Four corner tubes from a to b with crossing stays; square, of width wa at a and wb at b. Far off a plain slim box."""
    L = h.v.level; a, b = Vector(a), Vector(b); t = (b - a).normalized(); u = (Vector((0, 1, 0)) - t * t.y).normalized(); w = t.cross(u)
    def ring(q): c = a.lerp(b, q); k = (wa + (wb - wa) * q) / 2; return [c + u * (sy * k) + w * (sz * k) for sy, sz in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    if L >= 2: h.loft([[c + (p - c) * far for p in ring(q)] for q, c in ((0, a), (1, b))], mat, lod); return
    n = 4 if L == 0 else 3; A, B = ring(0), ring(1); [h.tube([p, q], r, n, mat, 1, caps=False) for p, q in zip(A, B)]; bays = bays if L == 0 else max(2, bays // 2)
    for i in range(bays):
        P, Q = ring(i / bays), ring((i + 1) / bays)
        for k in range(4):
            j = (k + 1) % 4; p, q = (P[k], Q[j]) if (i + k) % 2 else (P[j], Q[k]); h.tube([p, q], r * .55, 3, mat, 1, caps=False)
            if L == 0: h.tube([Q[k], Q[j]], r * .55, 3, mat, 0, caps=False)


def crawler(v, x, y, l, r, w):
    """A plain creeping track: a flat loop, its shoes baked on."""
    h = v.part('hull'); n = (6, 4, 3, 2)[v.level]; q = [(x + s * ((l / 2 - r) + math.cos(math.radians(-90 + 180 * i / n)) * r), r + s * math.sin(math.radians(-90 + 180 * i / n)) * r) for s in (1, -1) for i in range(n + 1)]
    h.prism(q, y - w / 2, y + w / 2, 'y', 'track', 3)
    if v.level: return
    for s in (1, -1):
        with h.at(frame((x, y + s * w / 2, r), (0, s, 0))): h.prism([(px - x, (pz - r) * .74) for px, pz in q], 0, .03, 'z', 'paint', 0, 'lo'); [h.lathe([(.03, r * .48), (.07, r * .44), (.07, 0)], 10, (dx, 0, 0), mat='steel', lod=0) for dx in (-(l / 2 - r), l / 2 - r)]
    for i in range(int((l - 2 * r) / .24)): xx = x - (l / 2 - r) + .12 + i * .24; h.box(xx - .02, xx + .02, y - w / 2, y + w / 2, 2 * r, 2 * r + .02, 'gap', -1)


def excavator(v, steam=False):
    h = v.part('hull'); L = v.level; n4 = 4 if L == 0 else 3; [crawler(v, 0, s * 1.15, 3.7, .42, .62) for s in (1, -1)]; h.box(-1.2, 1.2, -.95, .95, .45, 1.0, 'paint', 2); h.lathe([(1.0, .85), (1.18, .85)], v.seg(14), mat='steel', lod=1)
    t = v.part('turret', (0, 0, 1.18), 'hull'); t.box(-2.9, 1.35, -1.40, 1.40, 1.18, 1.36, 'paint', 3)
    t.prism([(-2.9, 1.36), (.95, 1.36), (.95, 3.35), (-2.9, 3.20)], -1.36, 1.36, 'y', 'paint', 3); t.convex([(x, s * 1.48, z) for s in (1, -1) for x, z in ((-3.0, 3.20), (1.10, 3.36))] + [(x, s * .9, z) for s in (1, -1) for x, z in ((-3.0, 3.34), (1.10, 3.50))], 'roof', 2); t.box(-3.35, -2.9, -1.25, 1.25, 1.20, 1.95, 'steel', 1)
    for s in (1, -1): t.tube([(-1.2, s * .5, 3.3), (.25, s * .22, 5.0)], .05, n4, 'paint', 2); t.tube([(.9, s * .4, 1.4), (.25, s * .22, 5.0)], .05, n4, 'paint', 1)
    px, py, pz, pr = (-2.0, .5, 4.6, .17) if steam else (-2.0, .7, 4.1, .06); t.tube([(px, py, 3.2), (px, py, pz)], pr, v.seg(9), 'rust', 2)
    fx, fz = 1.25, 1.55; g = v.part('gun', (fx, 0, fz), 'turret', arc=[-15, 20]); tip = (5.6, 5.9)
    for s in (1, -1): g.prism([(fx, fz - .12), (tip[0], tip[1] - .13), (tip[0] + .1, tip[1] + .10), (3.3, 4.02), (fx - .05, fz + .22)], *sorted((s * .16, s * .34)), 'y', 'paint', 3 if s > 0 else 2)
    g.lathe([(-.40, 0), (-.40, .34), (.40, .34), (.40, 0)], v.seg(12), (tip[0], 0, tip[1]), 'y', 'steel', 1); [g.tube([(tip[0], s * .2, tip[1] + .3), (.25, s * .22, 5.0)], .016, 3, 'rope', 1) for s in (1, -1)]
    # the arm through the boom, with its toothed bucket
    bx, bz = 6.0, 1.50; g.tube([(2.35, 0, 4.0), (5.75, 0, 1.55)], .12, 4 if L < 2 else 3, 'wood', 3)
    g.prism([(bx - .45, bz + .45), (bx - .55, bz - .60), (bx + .55, bz - .66), (bx + .62, bz + .50), (bx + .50, bz + .50), (bx + .45, bz - .55), (bx - .45, bz - .50), (bx - .36, bz + .45)] if L < 2 else [(bx - .45, bz + .45), (bx - .55, bz - .60), (bx + .55, bz - .66), (bx + .62, bz + .50)], -.55, .55, 'y', 'steel', 3)
    if L < 2: [g.box(bx - .5, bx + .55, *sorted((s * .55, s * .50)), bz - .62, bz + .46, 'steel', 1) for s in (1, -1)]
    if L == 0: [g.prism([(bx + .50, bz + .48), (bx + .62, bz + .48), (bx + .66, bz + .72)], y - .05, y + .05, 'y', 'steel', 0) for y in (-.45, -.15, .15, .45)]; [g.tube([(tip[0] + .05, s * .15, tip[1] - .3), (bx, s * .3, bz + .5)], .016, 3, 'rope', 0) for s in (1, -1)]
    v.place('seat_driver', (.55, .8, 2.1), (1, 0, 0), 'turret'); v.place('exhaust', (px, py, pz), (0, 0, 1), 'turret')
    if L: return
    for s in t.mirror():
        with t.at(frame((-.9, 1.361, 2.35), (0, 1, 0))):
            t.poly([(-1.75, -.05, .004), (-1.0, -.05, .004), (-1.0, .65, .004), (-1.75, .65, .004)], 'glass', -1); t.rect(.75, .70, -1.375, .30, w=.03, z=.006, mat='paint'); [t.line([(-.8 + i * .52, -.98), (-.8 + i * .52, .80)], .010, closed=False) for i in range(6)]
            t.rect(.9, 1.5, .55, -.15, w=.016); t.row((-1.8, -.95), (1.9, -.95), 24, r=.012)
    with t.at(frame((.951, -.65, 2.65), (1, 0, 0))): t.poly([(-.55, -.40, .004), (.55, -.40, .004), (.55, .40, .004), (-.55, .40, .004)], 'glass', -1); t.rect(1.1, .8, w=.03, z=.006, mat='paint'); t.box(-.015, .015, -.4, .4, .004, .015, 'paint', -1, 'z-')


def crane(v):
    """A tower crane on rails: the tower stands on a portal weighted with stone; the top with jib and counter-jib turns."""
    v.props['thin'] = 1; h = v.part('hull'); L = v.level; H = 21.0
    for s in (1, -1): h.box(-2.4, 2.4, s * 1.9 - .14, s * 1.9 + .14, .35, .75, 'paint', 3); h.box(s * 1.9 - .14, s * 1.9 + .14, -1.9, 1.9, .55, .85, 'paint', 2); [h.lathe([(-.07, 0), (-.07, .28), (.07, .28), (.07, 0)], v.seg(12), (x, s * 1.9, .28), 'y', 'steel', 1) for x in (-2.0, 2.0)]
    for sx in (1, -1): [h.tube([(sx * 1.8, sy * 1.8, .8), (sx * .8, sy * .8, 3.6)], .10, 4 if L == 0 else 3, 'paint', 2) for sy in (1, -1)]
    h.box(-1.35, 1.35, -1.35, 1.35, .85, 1.75, 'cement', 3); lattice(h, (0, 0, 1.7), (0, 0, H), 1.6, 1.5, 13, .06)
    t = v.part('turret', (0, 0, H), 'hull'); t.lathe([(H, 1.05), (H + .25, 1.05), (H + .25, 0)], v.seg(12), mat='steel', lod=1); lattice(t, (0, 0, H + .2), (0, 0, H + 5.0), 1.3, .3, 4, .05)
    lattice(t, (.6, 0, H + 1.4), (20.0, 0, H + 1.4), 1.0, .5, 16, .04); lattice(t, (-.6, 0, H + 1.4), (-7.0, 0, H + 1.4), 1.0, .8, 5, .04); t.box(-7.6, -5.6, -.7, .7, H - .1, H + 1.4, 'cement', 3)
    for a in ((12.0, 0, H + 1.8), (19.0, 0, H + 1.7), (-6.6, 0, H + 1.9)): t.tube([(0, 0, H + 5.0), a], .03, 3, 'rope', 2, caps=False)
    t.box(.5, 2.0, .7, 2.0, H - .6, H + 1.3, 'second', 2); t.box(9.6, 10.4, -.35, .35, H + .7, H + .95, 'steel', 1); t.tube([(10, 0, H + .8), (10, 0, 9.0)], .025, 3, 'rope', 2, caps=False); t.lathe([(8.1, 0), (8.2, .18), (8.9, .18), (9.0, 0)], v.seg(6), (10, 0, 0), mat='warn', lod=1); t.box(9.1, 10.9, -.6, .6, 7.3, 7.7, 'plank', 1)
    if L == 0:
        [t.tube([(10, 0, 8.1), (10 + sx * .8, sy * .5, 7.7)], .015, 3, 'rope', 0) for sx in (1, -1) for sy in (1, -1)]
        with t.at(frame((2.0, 1.35, H + .5), (1, 0, 0))): t.poly([(-.5, -.3, .004), (.5, -.3, .004), (.5, .5, .004), (-.5, .5, .004)], 'glass', -1)
        with t.at(frame((1.25, 2.0, H + .5), (0, 1, 0))): t.poly([(-.55, -.3, .004), (.55, -.3, .004), (.55, .5, .004), (-.55, .5, .004)], 'glass', -1)
        for i in range(48): h.tube([(-.55, -.2, 1.9 + i * .39), (-.55, .2, 1.9 + i * .39)], .012, 3, 'steel', 0)
        for y in (-.2, .2): h.tube([(-.55, y, 1.75), (-.55, y, 20.8)], .018, 3, 'steel', 0)


def derrick(v):
    """A light mast crane of wood, held by ropes: for walls and girders."""
    v.props['thin'] = 1; h = v.part('hull'); L = v.level; n = (7, 5, 4, 3)[L]; h.box(-1.2, 1.2, -.12, .12, 0, .22, 'wood', 2); h.box(-.12, .12, -1.2, 1.2, 0, .22, 'wood', 2); h.tube([(0, 0, .2), (0, 0, 9.0)], .14, n, 'log', 3, r2=.10)
    for a in range(0, 360, 90): c, s = math.cos(math.radians(a + 45)), math.sin(math.radians(a + 45)); h.tube([(q * c, q * s, 8.9 * (1 - q / 6.5)) for q in (0, 5.9, 6.2, 6.5)], .014, 3, 'rope', 2, caps=False)          # short pieces near the ground: the game's shadow takes the box of every low triangle
    t = v.part('turret', (0, 0, .5), 'hull'); t.tube([(.15, 0, .6), (4.6, 0, 7.2)], .10, n, 'log', 3, r2=.075); t.tube([(.0, 0, 8.8), (4.6, 0, 7.2)], .014, 3, 'rope', 1, caps=False); t.tube([(4.6, 0, 7.1), (4.6, 0, 2.2)], .014, 3, 'rope', 2, caps=False); t.box(3.4, 5.8, -.10, .10, 1.9, 2.15, 'bridge', 1); t.tube([(3.7, 0, 2.15), (4.6, 0, 3.0), (5.5, 0, 2.15)], .012, 3, 'rope', 1)
    h.lathe([(-.30, 0), (-.30, .16), (.30, .16), (.30, 0)], v.seg(9), (-.75, 0, .72), 'y', 'rope', 1); [h.box(-.95, -.55, *sorted((s * .34, s * .40)), .2, 1.0, 'steel', 1) for s in (1, -1)]; v.place('crew_1', (-1.2, .6, 0), (1, -.4, 0)); v.place('crew_2', (-1.2, -.6, 0), (1, .4, 0))


def steam_roller(v):
    """The steam roller: a wide front roll in a fork, two great wheels behind, boiler, tall funnel with a brass rim, a roof over the driver."""
    h = v.part('hull'); L = v.level; fx, fr, rx, rr = 1.95, .58, -1.05, .86; n = v.seg(24) if L < 3 else 6; n4 = 4 if L == 0 else 3
    p = v.part('wheel_l1', (fx, 0, fr), radius=fr); p.lathe([(-.62, 0), (-.62, fr), (-.02, fr), (-.02, fr - .03), (.02, fr - .03), (.02, fr), (.62, fr), (.62, 0)] if L == 0 else [(-.62, 0), (-.62, fr), (.62, fr), (.62, 0)], n, (fx, 0, fr), 'y', 'steel', 3)
    p = v.part('wheel_l2', (rx, .84, rr), radius=rr)
    with p.at(T(rx, .84, rr)):
        if L >= 2: p.lathe([(-.23, 0), (-.23, rr), (.23, rr), (.23, 0)], n, axis='y', mat='steel', lod=3)
        else:
            p.lathe([(-.23, rr - .05), (-.23, rr), (.23, rr), (.23, rr - .05), (-.23, rr - .05)], n, axis='y', mat='steel', lod=1, smooth=False); p.lathe([(-.25, 0), (-.25, .16), (.28, .13), (.28, 0)], v.seg(10), axis='y', mat='steel', lod=1)
            for a in range(10): c, s, y = math.cos(a * .628), math.sin(a * .628), .1 * (-1) ** a; p.tube([(c * .1, y, s * .1), (c * (rr - .04), y, s * (rr - .04))], .035, n4, 'maroon', 1, caps=False)
    v.copy('wheel_r2', 'wheel_l2', (rx, -.84, rr), True)
    for s in (1, -1): h.box(fx - .14, fx + .14, *sorted((s * .66, s * .74)), fr - .1, 1.32, 'paint', 2)
    h.box(fx - .30, fx + .22, -.74, .74, 1.28, 1.42, 'paint', 2); h.lathe([(-.55, 0), (-.55, .43), (1.55, .43), (1.60, .47), (2.15, .47), (2.18, 0)], v.seg(16), (0, 0, 1.55), 'x', 'paint', 3); h.box(-1.05, -.15, -.52, .52, .80, 2.0, 'paint', 3)
    h.tube([(1.88, 0, 1.95), (1.88, 0, 3.0)], .13, v.seg(12) if L < 3 else 3, 'dark', 3); h.lathe([(3.0, .13), (3.10, .19), (3.16, .19), (3.16, 0)], v.seg(12), (1.88, 0, 0), mat='brass', lod=1)
    h.box(.15, 1.05, -.24, .24, 1.96, 2.24, 'paint', 2); h.lathe([(-.05, 0), (-.05, .42), (.05, .42), (.05, 0)] if L else [(-.05, .34), (-.05, .42), (.05, .42), (.05, .34), (-.05, .34)], v.seg(18), (-.05, .60, 2.12), 'y', 'maroon', 1)
    if L == 0:
        [h.tube([(-.05, .60, 2.12), (-.05 + math.cos(a * 1.0472) * .36, .60, 2.12 + math.sin(a * 1.0472) * .36)], .02, 4, 'maroon', 0) for a in range(6)]; h.tube([(-.05, -.3, 2.12), (-.05, .66, 2.12)], .035, 6, 'steel', 0); h.tube([(1.0, .1, 2.1), (1.45, .1, 2.10), (1.45, .1, 1.95)], .04, 6, 'steel', 0)
        [h.lathe([(x, .43), (x, .438), (x + .05, .438), (x + .05, .43)], 16, (0, 0, 1.55), 'x', 'brass', 0) for x in (.1, 1.0)]
    h.box(-2.25, -1.02, -.58, .58, .75, .85, 'paint', 2); [h.box(-2.25, -1.05, *sorted((s * .55, s * .60)), .85, 1.35, 'paint', 2) for s in (1, -1)]; h.box(-2.28, -2.22, -.60, .60, .75, 1.45, 'paint', 2)
    if L < 2: h.convex([(-2.2, s * .5, 1.15) for s in (1, -1)] + [(-1.75, s * .5, 1.12) for s in (1, -1)] + [(-2.0, 0, 1.38)], 'coal', 1); steering(h, (-1.0, .30, 1.75), .24, 80)
    for x in (-2.15, .95): [h.tube([(x, s * .78, 1.38 if x < 0 else 1.6), (x, s * .78, 2.88)], .025, n4, 'steel', 2) for s in (1, -1)]
    for s in (1, -1): h.box(.93, .97, *sorted((s * .40, s * .80)), 1.58, 1.64, 'steel', 1); h.box(-2.17, -2.13, *sorted((s * .55, s * .80)), 1.33, 1.39, 'steel', 1)
    h.convex([(x, s * .98, 2.86) for x in (-2.45, 1.2) for s in (1, -1)] + [(x, s * .5, 2.97) for x in (-2.45, 1.2) for s in (1, -1)], 'roof', 3)
    v.place('seat_driver', (-1.65, .2, 1.3)); v.place('exhaust', (1.88, 0, 3.2), (0, 0, 1)); v.place('hitch', (-2.3, 0, .8), (-1, 0, 0))


def mixer(v):
    """A concrete mixer on iron wheels: a tilting drum in a frame, a small motor in a box, a loading hopper."""
    h = v.part('hull'); L = v.level
    for n, x in ((1, .95), (2, -.95)): wood_wheel(v, f'wheel_l{n}', (x, .72, .32), .32, .10, 8, 'steel'); v.copy(f'wheel_r{n}', f'wheel_l{n}', (x, -.72, .32), True); h.tube([(x, -.7, .32), (x, .7, .32)], .035, 4, 'steel', 1, caps=False)
    for s in (1, -1): h.box(-1.2, 1.2, s * .50 - .04, s * .50 + .04, .45, .57, 'paint', 2); h.box(.05, .17, s * .66 - .04, s * .66 + .04, .45, 1.55, 'paint', 1); h.box(.05, .17, *sorted((s * .46, s * .70)), .45, .55, 'paint', 1); h.tube([(-.5, s * .5, .57), (.1, s * .66, 1.45)], .03, 3, 'paint', 1)
    with h.at(T(.11, 0, 1.50), R('Y', 32)): h.lathe([(-.55, 0), (-.55, .34), (-.10, .60), (.12, .60), (.62, .30), (.62, .27), (.1, .52), (-.4, .3), (-.4, 0)] if L == 0 else [(-.55, 0), (-.55, .34), (-.1, .60), (.12, .60), (.62, .30), (.5, 0)], v.seg(16), mat=['paint'] * 5 + ['cement'] * 3 if L == 0 else ['paint'] * 4 + ['cement'], lod=3); h.lathe([(-.03, .60), (-.03, .65), (.05, .65), (.05, .60)], v.seg(18), mat='steel', lod=0)
    h.box(-1.15, -.45, -.36, .36, .57, 1.10, 'paint', 3); h.box(1.1, 1.75, -.45, .45, .25, .30, 'steel', 1); [h.box(1.1, 1.75, *sorted((s * .45, s * .42)), .30, .62, 'steel', 1) for s in (1, -1)]; h.box(1.72, 1.75, -.42, .42, .30, .50, 'steel', 1)
    if L == 0:
        for s in h.mirror():
            with h.at(frame((-.8, .36, .85), (0, 1, 0))): louvres(h, .4, .24, 5, t=.012)
        h.tube([(-.9, .1, 1.1), (-.9, .1, 1.45)], .025, 5, 'rust', 0); h.lathe([(-.02, 0), (-.02, .30), (.02, .30), (.02, 0)], 14, (.11, -.76, 1.5), 'y', 'steel', 0)
    v.place('crew_1', (1.9, .9, 0), (-1, -.6, 0)); v.place('crew_2', (-.4, -1.1, 0), (.3, 1, 0))


def rail(v):
    """Five metres of the field railway, on steel sleepers; the top of the rail lies .11 over the ground."""
    v.props['thin'] = 1; h = v.part('hull'); [h.box(-2.5, 2.5, s * .30 - .02, s * .30 + .02, .03, .11, 'steel', 3 if v.level < 3 or s > 0 else 2) for s in (1, -1)]; [h.box(-2.15 + i * .72 - .07, -2.15 + i * .72 + .07, -.5, .5, .0, .04, 'steel', 1, 'z-') for i in range(7)]
def small_wheels(v, xs, r, gauge=.60):
    for i, x in enumerate(xs):
        for s, n in ((1, 'l'), (-1, 'r')):
            if i or s < 0: v.copy(f'wheel_{n}{i + 1}', 'wheel_l1', (x, s * gauge / 2, r), s < 0)
            else: p = v.part('wheel_l1', (x, gauge / 2, r), radius=r); p.lathe([(-.05, 0), (-.05, r + .025), (-.02, r + .025), (-.02, r), (.04, r), (.04, 0)] if v.level == 0 else [(-.04, 0), (-.04, r), (.04, r), (.04, 0)], v.seg(12), (x, gauge / 2, r), 'y', 'steel', 3)
def tipper(v, load='sand'):
    """The tip wagon of the field railway: a steel trough that swings over its frame. z = 0 is the top of the rail."""
    h = v.part('hull'); L = v.level; small_wheels(v, (.38, -.38), .16); h.box(-.85, .85, -.24, .24, .20, .32, 'dark', 2); [h.box(*sorted((s * .85, s * 1.0)), -.09, .09, .20, .32, 'steel', 1) for s in (1, -1)]
    for s in (1, -1): h.prism([(-.32, .32), (.32, .32), (.10, .72), (-.10, .72)], *sorted((s * .74, s * .78)), 'x', 'steel', 1)
    q = [(-.62, 1.18), (-.50, .72), (-.22, .46), (.22, .46), (.50, .72), (.62, 1.18)]; q = q if L < 2 else [q[0], q[2], q[3], q[5]]; h.prism(q, -.72, .72, 'x', 'paint', 3)
    if load: h.convex([(x, y, 1.17) for x in (-.69, .69) for y in (-.57, .57)] + [(-.3, .05, 1.36), (.35, -.08, 1.33)], load, 2, skip=lambda q, c: q.z < -.9)
    if L == 0: [h.tube([(x, -.62, 1.18), (x, .62, 1.18)], .02, 4, 'paint', 0) for x in (-.72, .72)]; [h.tube([(-.72, s * .62, 1.18), (.72, s * .62, 1.18)], .02, 4, 'paint', 0) for s in (1, -1)]
    v.place('hitch', (-1.0, 0, .26), (-1, 0, 0)); v.place('tow', (1.0, 0, .26), (1, 0, 0))
def feldbahn(v):
    """A small motor locomotive of the field railway, 3.0 by 1.2 m, open under a roof. z = 0 is the top of the rail."""
    h = v.part('hull'); L = v.level; small_wheels(v, (.55, -.55), .23); h.box(-1.35, 1.35, -.50, .50, .22, .62, 'paint', 3); h.box(-.15, 1.25, -.42, .42, .62, 1.28, 'paint', 3, top=(-.12, 1.22, -.36, .36)); [h.box(*sorted((s * 1.35, s * 1.50)), -.12, .12, .24, .40, 'steel', 1) for s in (1, -1)]
    for x in (-1.25, -.20): [h.tube([(x, s * .46, .62), (x, s * .46, 1.95)], .022, 4 if L == 0 else 3, 'paint', 2) for s in (1, -1)]
    h.box(-1.42, -.02, -.60, .60, 1.95, 2.0, 'roof', 3); h.box(-1.15, -.75, -.30, .30, .62, .92, 'boards', 1); h.tube([(.9, .15, 1.25), (.9, .15, 1.75)], .04, v.seg(6), 'rust', 1)
    if L == 0:
        with h.at(frame((1.235, 0, .95), (1, 0, .045))): [h.box(-.28, .28, -.24 + i * .06, -.215 + i * .06, 0, .012, 'gap', -1, 'z-') for i in range(8)]
        headlamp(h, (1.28, 0, 1.38), .08, stalk=.05); h.tube([(-.35, -.2, .62), (-.32, -.2, 1.2)], .014, 4, 'steel', 0)
        for s in h.mirror():
            with h.at(frame((.55, .39, .95), (0, 1, .09))): louvres(h, .70, .34, 6, t=.012)
    v.place('seat_driver', (-.95, 0, .92)); v.place('hitch', (-1.5, 0, .30), (-1, 0, 0)); v.place('exhaust', (.9, .15, 1.8), (0, 0, 1))
def heap(v, mat):
    """Sand, gravel or broken stone in a heap."""
    v.props['thin'] = 1; h = v.part('hull'); L = v.level; n = (13, 9, 6, 5)[L]; rnd = lambda i, j: 1 + .10 * math.sin(2 * math.pi * i / n * 3 + j * .7) + .06 * math.cos(2 * math.pi * i / n * 2 + j * 1.3)
    h.loft([[(math.cos(2 * math.pi * i / n) * r * rnd(i, j), math.sin(2 * math.pi * i / n) * r * .8 * rnd(i, j), z) for i in range(n)] for j, (r, z) in enumerate(((2.3, -.05), (1.75, .42), (1.05, .92), (.35, 1.28)) if L < 2 else ((2.2, -.05), (.7, 1.15)))], mat, 3, 'hi', L < 2)


KINDS = {'Excavator': (excavator, 'machine', (1, 1, 1), 'big'), 'ExcavatorSteam': (lambda v: excavator(v, True), 'site_red', (1, 2, 1), 'big'), 'TowerCrane': (crane, 'site_yellow', (1, 3, 1), 'landmark'), 'Derrick': (derrick, 'machine', (1, 4, 1), 'big'), 'SteamRoller': (steam_roller, 'bottle', (1, 5, 1)),
    'ConcreteMixer': (mixer, 'site_red', (1, 6, 1)), 'TipWagon': (tipper, 'iron', (1, 7, 1), 'big'), 'TipWagon.1': (lambda v: tipper(v, 'cement'), 'site_red', (1, 8, 1), 'big'), 'FieldLoco': (feldbahn, 'machine', (1, 9, 1), 'big'), 'FieldRail': (rail, 'iron', (2, 0, 1), 'small'),
    'SandHeap': (lambda v: heap(v, 'sand'), 'iron', (2, 1, 1), 'small'), 'GravelHeap': (lambda v: heap(v, 'cement'), 'iron', (2, 2, 1), 'small')}
