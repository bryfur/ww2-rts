"""Crossing gear of the engineers: rubber boats, the assault boat with its motor, the towing boat, pontoons, ferries, bridges of boats, the box-girder bridge, trestles, a pile driver, the footbridge; and the Polish kin.
Sizes: TM-E 30-451, Handbook on German Military Forces, chapter VIII (lonesentry.com): small rubber boat 3.00 by 1.15 m, medium (the German 'large') 5.49 by 1.85; assault boat 6.02 by 1.57 by .64 deep, its motor
4.10 long; motor boat 7.0 by 2.0 by 1.2; half pontoon B 7.61 by 1.75, bay 6.32, roadway 2.59 wide; box girders K three abreast, spans of 9.6, 14.4 and 19.2 m. Shapes after photographs known from memory.
Boats: origin amidships at the waterline, bow towards x. Bridges: x along the bridge. Pontoon_1 and PontoonRamp_1 fit src/map/parts.cpp (5 m of bridge, deck .75 over the water; the ramp falls towards -x from there)."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import colours
from kit import *
from parts import *
up = (1, 0, 0)


def boat(p, st, mat='paint', inner='paint', wall=.03, floor=.06, lod=3, boards='plank', dry=.04):
    """An open hull. st = [(x, half width of the bottom, its z, half width of the rim, its z)] from the stern forward; the inside is lined and has a floor `floor` over the bottom, but never under
    the waterline: the game's water would stand in the boat."""
    v = []; f = []; m = []; n = len(st)
    for x, wb, zb, wt, zt in st:
        zf = min(zt - .02, max(zb + floor, dry)); t = (zf - zb) / max(.01, zt - zb); wi = max(.02, wb + (wt - wb) * t - wall); ww = max(.015, wt - wall)
        v += [(x, -wt, zt), (x, -wb, zb), (x, wb, zb), (x, wt, zt), (x, ww, zt), (x, wi, zf), (x, -wi, zf), (x, -ww, zt)]
    k = 8; paints = [mat, mat, mat, mat, inner, boards, inner, mat]
    for a in range(n - 1):
        for i in range(k): j = (i + 1) % k; f.append((a * k + i, a * k + j, (a + 1) * k + j, (a + 1) * k + i)); m.append(paints[i])
    e = k * (n - 1); f += [(3, 2, 1, 0), (e, e + 1, e + 2, e + 3)]; m += [mat, mat]
    for q, d in ((0, wall), (e, -wall)):                          # the ends, lined
        c = len(v); v += [(v[q + i][0] + d, v[q + i][1], v[q + i][2]) for i in (4, 5, 6, 7)] + [v[q], v[q + 3]]
        face, rim = (c, c + 1, c + 2, c + 3), (c + 4, c + 5, c, c + 3); f += [face, rim[::-1]] if d > 0 else [face[::-1], rim]; m += [inner, mat]
    p.add(v, f, m, lod=lod)


def rubber(p, l, w, r, z, n=8, lod=3, mat='gum'):
    """The sausage of a rubber boat and its floor. l, w over all; the ends are rounded and lift a little."""
    L = p.v.level; a, b = l / 2 - r, w / 2 - r; k = (5, 3, 2, 1)[L]; q = []
    for cx, a0 in ((a - b, -90), (-a + b, 90)):
        for i in range(k * 2 + 1): t = math.radians(a0 + 180 * i / (k * 2)); q.append((cx + math.cos(t) * b, math.sin(t) * b))
    pts = [(x, y, z + max(0, abs(x) - l * .30) ** 2 * .22) for x, y in q]
    p.tube(pts, r, (n, 6, 4, 3)[L], mat, lod, closed=True)
    p.add([(x, y, max(.045, zz - r * .55)) for x, y, zz in pts] + [(x, y, max(.045, zz - r * .55) - .02) for x, y, zz in pts], [tuple(range(len(pts))), tuple(range(2 * len(pts) - 1, len(pts) - 1, -1))], ['gum2', mat], lod=lod)
    return pts


def paddle(p): p.tube([(-.75, 0, .02), (.30, 0, .02)], .016, 4, 'wood', 0); p.box(.30, .75, -.075, .075, .010, .030, 'wood', 0)
def seats(v, at, z, face=(1, 0, 0)):
    for i, (x, y) in enumerate(at): v.place('seat_driver' if i == len(at) - 1 else f'seat_{i + 1}', (x, y, z), face)


def small(v):
    h = v.part('hull'); pts = rubber(h, 3.0, 1.15, .165, .10); seats(v, [(.75, 0), (-.05, .1), (-.95, 0)], .22)
    if v.level < 2:
        for x in (-.55, .45): h.tube([(x, -.34, .16), (x, .34, .16)], .085, v.seg(7), 'gum2', 1)
    if v.level: return
    h.tube([(x * 1.03, y * 1.09, z + .10) for x, y, z in pts], .010, 3, 'rope', 0, closed=True)
    for s in (1, -1):
        with h.at(T(-.1, s * .33, .05), R('Z', 4 * s)): paddle(h)
    h.lathe([(0, .03), (.03, .03), (.03, 0)], 6, (1.0, 0, .30), mat='brass')


def large(v):
    h = v.part('hull'); pts = rubber(h, 5.49, 1.85, .235, .12, 9)
    if v.level < 2:
        for x in (-1.35, 0, 1.35): h.tube([(x, -.56, .18), (x, .56, .18)], .10, v.seg(7), 'gum2', 1)
    seats(v, [(1.5, .62), (1.5, -.62), (.45, .66), (.45, -.66), (-.6, .66), (-.6, -.66), (-1.6, .62), (-1.6, -.62), (-2.35, 0)], .36)
    if v.level: return
    h.tube([(x * 1.02, y * 1.08, z + .13) for x, y, z in pts], .012, 3, 'rope', 0, closed=True)
    for x, y, a in ((.9, .30, 3), (-.7, .32, -4), (.4, -.30, 2), (-1.0, -.33, -3)):
        with h.at(T(x, y, .07), R('Z', a)): paddle(h)
    for x in (-1.9, 1.9): [h.lathe([(0, .035), (.03, .03), (.03, 0)], 6, (x, s * .55, .36), mat='brass') for s in (1, -1)]
    for q in (-.3, .3): h.box(-1.9, 1.9, q - .10, q + .10, .045, .068, 'plank', 0)                      # boards to stand on


STORM = [(-3.0, .56, -.12, .72, .40), (-1.0, .60, -.14, .785, .40), (1.0, .56, -.13, .775, .42), (2.1, .38, -.04, .62, .47), (2.75, .18, .14, .36, .52), (3.02, .06, .34, .17, .54)]
def storm(v, motor=True):
    """Assault boat 39: plywood on ribs, driven by a motor with a long shaft that also steers; the helmsman stands."""
    h = v.part('hull'); L = v.level; boat(h, [STORM[i] for i in ((0, 1, 2, 3, 4, 5), (0, 1, 2, 3, 5), (0, 2, 3, 5), (0, 2, 5))[L]], 'paint', 'ply')
    for i, (x, y) in enumerate([(1.75, 0), (1.05, .40), (1.05, -.40), (.30, .42), (.30, -.42), (-.45, .42), (-.45, -.42)]): v.place(f'seat_{i + 1}', (x, y, .22), (1, 0, 0))
    v.place('hatch_commander', (-2.35, 0, .55), (1, 0, 0))
    if L < 2:
        for x, w in ((1.05, .68), (.30, .68), (-.45, .68), (-1.9, .66)): h.box(x - .10, x + .10, -w, w, .17, .20, 'ply', 1)
    if L == 0:
        for s in h.mirror():
            h.tube([(-2.9, .74, .40), (-1.0, .80, .40), (1.0, .79, .42), (2.1, .635, .47), (2.98, .18, .54)], .022, 4, 'wood', 0); h.box(-1.6, -1.2, .77, .81, .32, .35, 'steel', 0); h.box(.4, .8, .77, .81, .33, .36, 'steel', 0)
            for x in (-2.5, -1.75, -1.0, -.25, .5, 1.25): h.tube([(x, .55, -.07), (x, .735, .38)], .016, 3, 'wood', 0)
        h.tube([(2.9, 0, .52), (3.12, 0, .50)], .02, 5, 'steel', 0)
    if not motor: return
    t = v.part('turret', (-2.98, 0, .50), 'hull', arc=[-35, 35]); s = v.part('screw', (-5.55, 0, -.42), 'turret')
    t.box(-3.05, -2.42, -.20, .20, .52, .80, 'steel', 2, top=(-3.00, -2.48, -.15, .15)); t.tube([(-2.95, 0, .60), (-5.50, 0, -.40)], .045, v.seg(6), 'steel', 3)
    if L < 2: t.box(-3.06, -2.94, -.10, .10, .28, .60, 'steel', 1); [t.tube([(-2.50, q * .18, .72), (-1.95, q * .24, .95)], .016, 5 if L == 0 else 3, 'steel', 1) for q in (1, -1)]; t.tube([(-2.65, 0, .80), (-2.65, 0, .93)], .10, v.seg(7), 'paint', 1)
    if L == 0:
        for q in (1, -1): t.lathe([(0, .09), (.14, .09), (.16, .05), (.16, 0)], 8, (-2.75, q * .19, .66), 'y' if q > 0 else '-y', 'steel', 0)
        t.box(-5.5, -5.2, -.008, .008, -.52, -.28, 'steel', 0); t.tube([(-2.9, .13, .60), (-3.4, .16, .44)], .025, 5, 'rust', 0)
    for a in range(3) if L < 3 else ():
        with s.at(T(-5.55, 0, -.42), R('X', a * 120)): s.add([(.02, -.035, .02), (-.02, .035, .02), (-.03, .06, .13), (.03, -.06, .13)] * 2, [(0, 1, 2, 3), (7, 6, 5, 4)], 'steel', lod=2)
    s.lathe([(-.05, 0), (-.04, .03), (.05, .03), (.05, 0)], v.seg(6), (-5.55, 0, -.42), 'x', 'steel', 1)
    v.place('exhaust', (-3.4, .16, .44), (-1, .3, 0)); v.place('wake', (-5.4, 0, 0), (-1, 0, 0))


TOWER = [(-3.45, .72, -.45, .92, .62), (-1.5, .80, -.52, 1.0, .60), (.8, .76, -.52, 1.0, .64), (2.2, .48, -.36, .80, .74), (3.1, .18, -.05, .45, .84), (3.5, .05, .30, .20, .88)]
def towboat(v):
    """The engineers' motor boat, 80 horse-power, riveted steel: it pushes ferries and swings bridge parts into the line."""
    from halftracks import windscreen
    from cars import steering
    h = v.part('hull'); L = v.level; boat(h, [TOWER[i] for i in ((0, 1, 2, 3, 4, 5), (0, 1, 2, 3, 5), (0, 2, 3, 5), (0, 2, 5))[L]], floor=.30)
    h.convex([(x, s * w, z) for s in (1, -1) for x, w, z in ((1.2, .92, .64), (3.35, .24, .85))] + [(x, 0, z) for x, z in ((1.2, .82), (3.4, .92))], lod=2)
    h.box(-.9, .75, -.42, .42, .0, .86, 'paint', 2, 'z-', top=(-.86, .70, -.34, .34)); windscreen(h, 1.18, .76, .78, .42, -.10)
    if L < 2: h.box(-1.9, -1.5, -.82, .82, .10, .28, 'plank', 1); h.box(-3.35, -2.8, -.80, .80, .10, .30, 'plank', 1); [h.tube([(-3.35, q * .62, .30), (-3.35, q * .62, .86)], .06, v.seg(7), 'steel', 1) for q in (1, -1)]
    if L == 0:
        steering(h, (1.0, .40, .95), .19, 60)
        for s in h.mirror(): h.tube([(-3.4, .94, .58), (-1.5, 1.02, .56), (.8, 1.02, .60), (2.2, .82, .70), (3.1, .47, .80)], .035, 5, 'rope', 0); [h.lathe([(-.05, .12), (0, .15), (.05, .12)], 8, (-2.8 + i * .9, 1.03, .30), 'x', 'rope', 0) for i in range(4)]
        with h.at(frame((-.05, 0, .86), (0, 0, 1), up)): h.rect(.64, 1.4); h.line([(0, -.7), (0, .7)], closed=False); h.box(-.05, .05, .1, .13, 0, .03, 'steel', 0)
        h.tube([(-.6, -.42, .6), (-.8, -.7, .66), (-1.0, -.98, .64)], .045, 6, 'rust', 0); h.tube([(-3.1, 0, .30), (-3.3, 0, .95)], .02, 5, 'white', 0); h.tube([(2.9, 0, .86), (2.9, 0, 1.05)], .035, 6, 'steel', 0)
    v.place('seat_driver', (.95, .40, .30)); v.place('seat_1', (-1.7, .4, .28)); v.place('seat_2', (-1.7, -.4, .28)); v.place('exhaust', (-1.0, -1.0, .64), (0, -1, 0)); v.place('wake', (-3.5, 0, 0), (-1, 0, 0)); v.place('hitch', (-3.45, 0, .7), (-1, 0, 0))


HALF = [(-3.80, .78, -.38, .875, .52), (1.6, .78, -.38, .875, .52), (2.75, .68, -.16, .82, .58), (3.40, .52, .18, .68, .68), (3.81, .36, .52, .50, .78)]
def pontoon(h, fine=True):
    """One half pontoon of the B gear along x, its flat end at the back."""
    L = h.v.level; boat(h, [HALF[i] for i in ((0, 1, 2, 3, 4), (0, 1, 2, 4), (0, 1, 4), (0, 1, 4))[L]], wall=.025, floor=.05, boards='paint')
    if L: return
    for x in (-2.2, .2): [h.box(x - .025, x + .025, s * .83 - .025, s * .83 + .025, -.30, .50, 'paint', 0) for s in (1, -1)]
    for s in h.mirror():
        h.box(-3.80, 1.6, .865, .905, .46, .52, 'steel', 0)
        if fine: [h.tube([(x - .12, .86, .30), (x - .12, .94, .36), (x + .12, .94, .36), (x + .12, .86, .30)], .012, 4, 'steel', 0) for x in (-2.8, -.4, 1.4)]
        with h.at(frame((-1.2, .828, .07), (0, 1, -.106))): h.row((-2.5, -.36), (2.6, -.36), 26, r=.010); h.row((-2.5, .30), (2.6, .30), 26, r=.010)
    with h.at(frame((-3.802, 0, .1), (-1, 0, 0))): h.row((-.72, .30), (.72, .30), 9, r=.012); [h.box(s * .62 - .05, s * .62 + .05, -.3, -.1, 0, .05, 'steel', 0, 'z-') for s in (1, -1)]


def half_pontoon(v):
    h = v.part('hull'); pontoon(h)
    if v.level < 2: h.box(-1.8, -1.55, -.84, .84, .34, .38, 'plank', 1); h.box(.9, 1.15, -.84, .84, .34, .38, 'plank', 1)
    if v.level == 0: [h.tube([(-2.6, s * .7, .56), (1.9, s * .62, .58)], .022, 5, 'wood', 0) for s in (1, -1)]
    for i, (x, y) in enumerate(((1.0, .5), (1.0, -.5), (-1.65, .5), (-1.65, -.5))): v.place(f'seat_{i + 1}', (x, y, .40), (-1, 0, 0))
    v.place('hatch_commander', (-3.0, 0, .3))


def deck(h, x0, x1, hw=1.62, zt=.75, lod=3, beams=6, edge=1.36, mat='plank', iron='bridge', ropes=False):
    """A roadway of planks laid across steel bearers, held down by a beam on each side."""
    L = h.v.level; t = .07
    if L == 0:
        n = int(round((x1 - x0) / .25)); w = (x1 - x0) / n
        for i in range(n): x = x0 + w * i; d = .035 * math.sin(i * 7.1); h.box(x + .008, x + w - .008, -hw + d, hw + d, zt - t, zt, mat, 0, 'z-')
        h.poly([(x0, -hw + .1, zt - t), (x1, -hw + .1, zt - t), (x1, hw - .1, zt - t), (x0, hw - .1, zt - t)], 'dark', 0)
        h.poly([(x0, hw - .1, zt - t - .004), (x1, hw - .1, zt - t - .004), (x1, -hw + .1, zt - t - .004), (x0, -hw + .1, zt - t - .004)], mat, 0)        # and from below
    h.box(x0, x1, -hw, hw, zt - t, zt, mat, lod, '' if L else 'z+ x- x+ y- y+')
    if L < 3:
        for i in range(beams): y = -edge + 2 * edge * i / (beams - 1); h.box(x0, x1, y - .045, y + .045, zt - t - .16, zt - t, iron, 1 if 0 < i < beams - 1 else 2, 'z+')
        for s in (1, -1): h.box(x0, x1, s * edge - .06, s * edge + .06, zt, zt + .12, mat, 2, 'z-')
    if L == 0:
        for s in (1, -1): [h.box(x - .02, x + .02, s * edge - .075, s * edge + .075, zt + .02, zt + .135, 'steel', 0, 'z-') for x in [x0 + .55 + i * 1.05 for i in range(int((x1 - x0) / 1.05))]]
    if ropes and L < 2:
        for s in (1, -1):
            P = [x0 + .4, (x0 + x1) / 2, x1 - .4]; [h.tube([(x, s * (hw - .04), zt - .1), (x, s * (hw + .02), zt + .95)], .022, 4 if L == 0 else 3, 'wood', 1) for x in P]
            h.tube([(x, s * (hw + .02), z) for x, z in ((x0, zt + .86), (P[0], zt + .92), ((P[0] + P[1]) / 2, zt + .80), (P[1], zt + .92), ((P[1] + P[2]) / 2, zt + .80), (P[2], zt + .92), (x1, zt + .86))], .010, 3, 'rope', 0, caps=False)


def across(h, dx, f=pontoon, **k):
    """A boat lying across the bridge at dx, bow towards +y, upstream."""
    with h.at(T(dx, 0, 0), R('Z', 90)): f(h, **k)


def bay(v, l=5.0):
    """Bridge on boats, B gear: one half pontoon with its length of roadway."""
    h = v.part('hull'); across(h, 0); deck(h, -l / 2, l / 2, ropes=True)
    if v.level < 2: [h.box(x - .07, x + .07, -1.6, 1.6, .47, .53, 'bridge', 1) for x in (-.72, .72)]
    if v.level == 0: h.tube([(0, 3.7, .60), (0, 5.4, .22), (0, 6.6, -.05)], .014, 3, 'rope', 0, caps=False)


def trestle(h, x, z, foot=-1.6, half=1.75, lod=2, mat='bridge'):
    """Two legs on broad shoes and a beam between that can be set at any height."""
    L = h.v.level; h.box(x - .12, x + .12, -half - .1, half + .1, z - .26, z, mat, lod); y = half - .05
    for s in (1, -1):
        h.box(x - .07, x + .07, s * y - .06, s * y + .06, foot, z + .1, mat, lod); h.box(x - .26, x + .26, s * y - .26, s * y + .26, foot - .06, foot, 'steel', 1)
        if L == 0: h.box(x - .15, x + .15, s * y - .10, s * y + .10, z - .34, z - .22, 'steel', 0); [h.box(x - .075, x + .075, s * y - .02, s * y + .02, foot + .3 + i * .22, foot + .34 + i * .22, 'gap', -1) for i in range(int((z - foot - .5) / .22))]


def ramp(v):
    """From the bank to the first boat: 8 m of roadway on a trestle; x = 0 is the boats' end, z = 0 the height of their roadway."""
    h = v.part('hull'); deck(h, -5.0, 0, zt=0); trestle(h, -4.95, -.23, -1.75)
    with h.at(T(-5.0, 0, 0), R('Y', -4.2)): deck(h, -3.0, 0, zt=0)
    if v.level < 2: h.box(-8.10, -7.90, -1.8, 1.8, -.30, -.02 + .20, 'log', 1)


def ferry(v):
    """Two half pontoons side by side under a roadway of 8 m, a flap at each end: for a lorry or a light tank; pushed by the motor boat or worked along a rope. Vehicles drive on along x."""
    h = v.part('hull'); L = v.level; [across(h, x) for x in (-1.9, 1.9)]; deck(h, -4.0, 4.0, ropes=True)
    for e, s in (('1', 1), ('2', -1)):                             # flaps, down on the bank when stowed
        f = v.part(f'hatch_{e}', (s * 4.0, 0, .70), 'hull', stow=[0, 0, 0, 0, s * 52, 0])
        with f.at(T(s * 4.0, 0, .70), R('Y', -s * 40)): f.box(*sorted((0, s * 1.9)), -1.3, 1.3, -.03, .04, 'plank', 3); [f.box(*sorted((.0, s * 1.9)), y - .04, y + .04, -.12, -.03, 'bridge', 1) for y in (-1.1, 0, 1.1)]
    v.place('load', (0, 0, .76)); v.place('hitch', (-4.0, 0, .5), (-1, 0, 0)); v.place('tow', (0, -3.9, .3), (0, -1, 0))
    for i, (x, y) in enumerate(((3.2, 1.55), (3.2, -1.55), (-3.2, 1.55), (-3.2, -1.55))): v.place(f'crew_{i + 1}', (x, y, .76), (1, 0, 0))


def raft(v):
    """The rubber ferry: planks over two large rubber boats, for an anti-tank gun, horses or a car."""
    h = v.part('hull')
    def one(h):
        rubber(h, 5.49, 1.85, .235, .12, 7); [h.tube([(x, -.56, .18), (x, .56, .18)], .10, v.seg(6), 'gum2', 1) for x in (-1.35, 0, 1.35)]
    for x in (-1.35, 1.35): across(h, x, f=one)
    deck(h, -2.6, 2.6, 1.35, .60, beams=4, edge=1.15, iron='wood'); v.place('load', (0, 0, .61)); v.place('hitch', (-2.6, 0, .4), (-1, 0, 0))
    for i, (x, y) in enumerate(((1.35, 2.2), (-1.35, 2.2), (1.35, -2.2), (-1.35, -2.2))): v.place(f'seat_{i + 1}', (x, y, .36), (1, 0, 0))


def girder(h, x0, x1, y, zt, high=.62, w=.46, taper=1.4, lod=3):
    """A box girder with slanting ends and round holes in its sides."""
    pts = [(x0, zt), (x1, zt), (x1, zt - .20), (x1 - taper, zt - high), (x0 + taper, zt - high), (x0, zt - .20)]; h.prism(pts, y - w / 2, y + w / 2, 'y', 'bridge', lod)
    if h.v.level: return
    l = x1 - x0; n = int((l - 2 * taper) / .8)
    for s in (1, -1):
        for i in range(n):
            with h.at(frame((x0 + taper + (i + .5) * (l - 2 * taper) / n, y + s * w / 2, zt - high / 2), (0, s, 0))): h.poly([(math.cos(q * .5236) * .17, math.sin(q * .5236) * .17, .003) for q in range(12)], 'gap', -1)
        for i in (1, 2, 3):
            with h.at(frame((x0 + l * i / 4, y + s * w / 2, zt - high / 2), (0, s, 0))): h.box(-.07, .07, -high / 2, high / 2, 0, .02, 'bridge', 0, 'z-')


def bridge_k(v):
    """Box girders K, three abreast, 14.4 m over a gap, with planks for the road: z = 0 is the roadway, as for the map's other spans. It lies on the banks or on trestles."""
    h = v.part('hull'); L = v.level; [girder(h, -7.2, 7.2, y, -.10) for y in (-1.25, 0, 1.25)]
    if L == 0: n = 48; w = 14.4 / n; [h.box(-7.2 + w * i + .008, -7.2 + w * (i + 1) - .008, -1.80, 1.80, -.10, 0, 'plank', 0) for i in range(n)]
    else: h.box(-7.2, 7.2, -1.80, 1.80, -.10, 0, 'plank', 3)
    [h.box(-7.2, 7.2, s * 1.62 - .07, s * 1.62 + .07, 0, .16, 'bridge', 2, 'z-') for s in (1, -1)]; [h.box(x - .05, x + .05, -1.4, 1.4, -.62, -.52, 'bridge', 0) for x in (-4.8, 0, 4.8)]


def pier_k(v):
    """Two trestles tied together, to carry the K bridge between its spans; z = 0 the top of the beam, .72 under the roadway."""
    h = v.part('hull'); L = v.level; [trestle(h, x, 0, -4.0, 1.9, 3) for x in (-.45, .45)]
    for s in (1, -1): [h.tube([(-.45, s * 1.85, a), (.45, s * 1.85, b)], .03, 4 if L == 0 else 3, 'bridge', 1) for a, b in ((-3.6, -.5), (-.5, -3.6))]


def footbridge(v):
    """The footbridge for the first men: planks end to end over small rubber boats; 3.6 m to a boat."""
    h = v.part('hull'); L = v.level
    def one(h): rubber(h, 3.0, 1.15, .165, .10, 6); [h.tube([(x, -.34, .16), (x, .34, .16)], .085, v.seg(6), 'gum2', 1) for x in (-.55, .45)]
    across(h, 0, f=one)
    if L < 3: [h.box(-1.8, 1.8, s * .15 - .13, s * .15 + .13, .30, .35, 'plank', 2) for s in (1, -1)]
    else: h.box(-1.8, 1.8, -.28, .28, .30, .35, 'plank', 3)
    [h.box(x - .05, x + .05, -.36, .36, .25, .30, 'wood', 1) for x in (-.4, .4, -1.7, 1.7)]; h.tube([(0, .9, .20), (0, .9, 1.1)], .02, 4, 'wood', 0); h.tube([(-1.8, .9, .92), (0, .9, 1.05), (1.8, .9, .92)], .010, 3, 'rope', 0, caps=False)


def piledriver(v):
    """A pile driver on two half pontoons: a wooden tower with guides, the hammer worked by a diesel in its cylinder, a hand winch behind; the pile stands in front (x)."""
    h = v.part('hull'); L = v.level; top = 7.6; fx = 2.65; n = 6 if L == 0 else 3
    for y in (-1.45, 1.45):
        with h.at(T(-.4, y, 0)): pontoon(h, False)
    h.box(-3.6, 2.4, -2.3, 2.3, .54, .64, 'plank', 3)
    for s in (1, -1): h.box(fx - .09, fx + .09, s * .32 - .08, s * .32 + .08, .5, top, 'wood', 3); h.tube([(-1.0, s * 1.5, .64), (fx - .1, s * .36, top - .6)], .085, n, 'wood', 2); h.box(-1.7, fx + .2, s * 1.5 - .1, s * 1.5 + .1, .64, .80, 'wood', 1); h.box(-1.55, -1.25, *sorted((s * .37, s * .43)), .64, 1.35, 'steel', 1)
    h.box(fx - .1, fx + .1, -1.7, 1.7, .64, .80, 'wood', 1); h.box(-1.2, -1.0, -1.7, 1.7, .64, .80, 'wood', 1); h.box(fx - .25, fx + .40, -.42, .42, top, top + .12, 'wood', 1); h.lathe([(-.35, 0), (-.35, .16), (.35, .16), (.35, 0)], v.seg(9), (-1.4, 0, 1.05), 'y', 'rope', 1)
    for i in range(1, 6): t = i / 6; x = -1.0 + (fx + .9) * t; y = 1.5 - 1.14 * t; z = .64 + (top - 1.24) * t; h.tube([(x, -y, z), (x, y, z)], .05, 5 if L == 0 else 3, 'wood', 1); h.tube([(x, 0, z), (fx, 0, z)], .035, 4, 'wood', 0)
    h.lathe([(4.2, .17), (4.55, .17), (4.60, .21), (5.2, .21), (5.25, .15), (5.75, .15), (5.80, 0)], v.seg(10), (fx + .32, 0, 0), 'z', 'steel', 3); h.box(fx + .02, fx + .2, -.2, .2, 4.3, 5.1, 'steel', 1)
    h.tube([(fx + .32, 0, -2.5), (fx + .32, 0, 4.2)], .15, 9 if L == 0 else 4, 'log', 3); h.tube([(fx + .32, 0, 5.8), (fx + .1, 0, top + .28), (-1.4, 0, 1.2)], .012, 3, 'rope', 0); h.lathe([(-.05, 0), (-.05, .15), (.05, .15), (.05, 0)], 10, (fx + .1, 0, top + .12), 'y', 'steel', 0)
    for i, (x, y) in enumerate(((-2.0, .5), (-2.0, -.5), (1.6, 1.0), (1.6, -1.0))): v.place(f'crew_{i + 1}', (x, y, .64), (1, 0, 0))


# Poland. The army's pontoon parks of 1939 are known to me only from photographs, from memory: wooden and steel boats with a flat floor, both ends cut slanting. Sizes are guesses: 6.6 by 1.7 m; bay 5 m.
POL = [(-3.3, .50, .30, .74, .60), (-2.5, .70, -.32, .84, .55), (2.5, .70, -.32, .84, .55), (3.3, .50, .30, .74, .60)]
def polish_boat(h):
    boat(h, POL, wall=.04)
    for x in (-1.8, -.9, 0, .9, 1.8): [h.box(x - .03, x + .03, s * .79 - .03, s * .79 + .03, -.25, .54, 'wood', 0, 'z- z+') for s in (1, -1)]
    for s in h.mirror(): h.box(-2.5, 2.5, .835, .875, .47, .55, 'wood', 0)
def polish_pontoon(v):
    h = v.part('hull'); polish_boat(h); [h.box(x - .14, x + .14, -.80, .80, .30, .34, 'plank', 1) for x in (-1.6, 0, 1.6)]; [h.tube([(-2.2, s * .6, .60), (2.4, s * .5, .60)], .022, 5, 'wood', 0) for s in (1, -1)]
    for i, (x, y) in enumerate(((1.6, .45), (1.6, -.45), (0, .45), (0, -.45), (-1.6, .45), (-1.6, -.45))): v.place(f'seat_{i + 1}', (x, y, .35), (1, 0, 0))
def polish_bay(v): h = v.part('hull'); across(h, 0, f=polish_boat); deck(h, -2.5, 2.5, ropes=True, iron='wood', beams=5)
def polish_ferry(v): h = v.part('hull'); [across(h, x, f=polish_boat) for x in (-1.7, 1.7)]; deck(h, -3.6, 3.6, ropes=True, iron='wood', beams=5); v.place('load', (0, 0, .76)); v.place('hitch', (-3.6, 0, .5), (-1, 0, 0))


B = 'big'
KINDS = {'BoatSmall': (small, 'german1940', (1, 1, 1), B), 'BoatLarge': (large, 'german1940', (1, 2, 1), B), 'AssaultBoat': (storm, 'german1940', (3, 1, 2), B), 'AssaultBoatBare': (lambda v: storm(v, False), 'german1940', (3, 1, 2), B), 'TowBoat': (towboat, 'german1940', (4, 1, 2), B),
    'PontoonHalf': (half_pontoon, 'german1940', (5, 1, 2), B), 'Pontoon_1': (bay, 'german1940', (6, 1, 2), B), 'PontoonRamp_1': (ramp, 'german1940', (7, 1, 2), B), 'BridgeB': (lambda v: bay(v, 6.32), 'german1940', (8, 1, 2), B), 'FerryB': (ferry, 'german1940', (9, 1, 2), B), 'RaftRubber': (raft, 'german1940', (9, 4, 2), B),
    'BridgeK': (bridge_k, 'german1940', (2, 4, 2), B), 'TrestleK': (pier_k, 'german1940', (2, 5, 2), B), 'Footbridge': (footbridge, 'german1940', (2, 6, 2), B), 'PileDriver': (piledriver, 'german1940', (2, 7, 2), B),
    'PontoonPolish': (polish_pontoon, 'polish_green', (1, 7, 2), B), 'BridgePolish': (polish_bay, 'polish_green', (3, 7, 2), B), 'FerryPolish': (polish_ferry, 'polish_green', (4, 7, 2), B)}
