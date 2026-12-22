"""How the crossing gear goes by road: trailers for a half pontoon with its roadway, for trestles and planks, for three assault boats; the horse-drawn pontoon wagon of the divisions on foot; and the Polish one.
A half pontoon to a vehicle, 'whole pontoons were carried on wagons, horse-drawn or motorised', three assault boats to a trailer (lonesentry.com; axishistory.com). Shapes and sizes of the trailers are free, after photographs from memory."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import colours, boats
from kit import *
from parts import *
from cars import *
from lorries import wheels
from carts import *


def under(h, x0, x1, xs, r, z, y=.72):
    """The frame of a trailer over its axles at xs, and the drawbar in front."""
    for s in (1, -1): h.box(x0, x1, s * .45 - .04, s * .45 + .04, z - .16, z, 'paint', 3)
    for x in (x0 + .05, *xs, x1 - .05): h.box(x - .05, x + .05, -.95, .95, z - .12, z, 'paint', 2)
    for x in xs: h.box(x - .05, x + .05, -y, y, r - .05, r + .05, 'dark', 1); [h.box(x - .42, x + .42, s * .50 - .03, s * .50 + .03, r + .06, r + .13, 'dark', 0) for s in (1, -1)]
def bar_(v, h, x, l, z, half=.45):
    for s in (1, -1): h.tube([(x, s * half, z), (x + l, 0, z - .02)], .045, v.seg(5), 'paint', 3)
    h.tube([(x + l - .1, 0, z - .02), (x + l + .14, 0, z - .02)], .05, v.seg(6), 'steel', 1); v.place('hitch', (x + l + .14, 0, z - .02), (1, 0, 0))
def tail(h, x, z):
    with h.at(frame((x, .62, z), (-1, 0, 0))): number_plate(h, .34, .15); h.box(.25, .33, -.035, .035, 0, .04, 'red', -1)


def planks(h, x0, x1, y0, y1, z, layers=3, mat='plank', lod=3):
    """A stack of planks lying lengthways, bound twice."""
    n = max(1, int((y1 - y0) / .27)); w = (y1 - y0) / n; t = .07
    if h.v.level: h.box(x0, x1, y0, y1, z, z + layers * t, mat, lod); return
    for k in range(layers): [h.box(x0 + .03 * math.sin(i * 5 + k * 3), x1 + .03 * math.sin(i * 7 + k), y0 + i * w + .008, y0 + (i + 1) * w - .008, z + k * t, z + k * t + t - .008, mat, 0, 'z-') for i in range(n)]
    for x in (x0 + (x1 - x0) * .2, x0 + (x1 - x0) * .8): h.box(x - .02, x + .02, y0 - .01, y1 + .01, z, z + layers * t + .01, 'steel', 0, 'z-')


def pontoon_trailer(v):
    h = v.part('hull'); L = v.level; r = .43; z = .92; X = (-1.75, 1.75)
    wheels(v, [(X[0], .78, 0), (X[1], .78, 0)], r, .18, holes=6, rim=.62); under(h, -3.4, 3.2, X, r, z); bar_(v, h, 3.1, 1.75, .74)
    planks(h, -3.0, 3.0, -.95, -.68, z, 5); planks(h, -3.0, 3.0, .68, .95, z, 5)
    with h.at(T(-.1, 0, z + .82)): boats.pontoon(h)
    for x in (-2.6, 0, 2.2): h.box(x - .05, x + .05, -.62, .62, z, z + .44, 'wood', 1)
    if L == 0:
        for x in (-2.0, 1.2): h.tube([(x, -.97, z + .1), (x, -.92, z + 1.36), (x, .92, z + 1.36), (x, .97, z + .1)], .014, 4, 'rope', 0)
        for s in (1, -1): h.box(1.4, 2.1, *sorted((s * .92, s * 1.0)), .60, .86, 'paint', 0)
    tail(h, -3.45, .84)
def trestle_trailer(v):
    h = v.part('hull'); L = v.level; r = .43; z = .92; X = (-1.75, 1.75)
    wheels(v, [(X[0], .78, 0), (X[1], .78, 0)], r, .18, holes=6, rim=.62); under(h, -3.3, 3.2, X, r, z); bar_(v, h, 3.1, 1.75, .74); planks(h, -3.0, 3.0, -.96, .96, z + .02, 7)
    for i in range(4 if L < 2 else 0): h.box(-2.9, 2.8, -.72 + i * .45, -.62 + i * .45, z + .52, z + .70, 'bridge', 1)                # steel bearers on top
    if L > 1: h.box(-2.9, 2.8, -.72, .73, z + .52, z + .70, 'bridge', 3)
    for s in (1, -1): h.lathe([(0, .26), (.05, .26), (.05, 0)], v.seg(4), (-2.2, s * .5, z + .72), 'z', 'steel', 1); [h.box(x - .03, x + .03, *sorted((s * .96, s * 1.02)), z - .05, z + .80, 'paint', 0) for x in (-2.8, 0, 2.7)]
    if L == 0: h.tube([(-1.0, -.97, z), (-1.0, -.8, z + .74), (-1.0, .8, z + .74), (-1.0, .97, z)], .014, 4, 'rope', 0); h.tube([(1.0, -.97, z), (1.0, -.8, z + .74), (1.0, .8, z + .74), (1.0, .97, z)], .014, 4, 'rope', 0)
    tail(h, -3.35, .84)
def boat_trailer(v):
    h = v.part('hull'); L = v.level; r = .40; z = .78; wheels(v, [(-.35, .80, 0)], r, .17, holes=6, rim=.62); under(h, -2.6, 2.4, (-.35,), r, z); bar_(v, h, 2.3, 1.6, .66)
    st = boats.STORM if L == 0 else [boats.STORM[i] for i in (0, 2, 3, 5)]
    if L == 3: h.box(-3.3, 1.8, -.72, .72, z, z + .50, 'paint', 3)
    for i in range(3) if L < 3 else (2,):
        with h.at(T(-.35, 0, z + .16 + i * .235)): boats.boat(h, st, 'paint', 'ply')                                                # one in the other
    for x in (-2.2, 1.6): h.box(x - .05, x + .05, -.80, .80, z, z + .06, 'wood', 1); h.tube([(x, -.84, z + .1), (x, -.80, z + 1.04), (x, .80, z + 1.04), (x, .84, z + .1)], .014, 4, 'rope', 0)
    for s in h.mirror(): mudguard(h, [(-.35 + math.cos(math.radians(a)) * .52, r + math.sin(math.radians(a)) * .52) for a in (10, 50, 90, 130, 170)], .70, .93, .05)
    h.tube([(2.2, 0, z), (2.2, 0, .06)], .03, 5, 'steel', 1); tail(h, -2.65, .74)


def pontoon_wagon(v, polish=False):
    """The same load on wooden wheels behind six horses (the game has two pairs of places)."""
    h = v.part('hull'); L = v.level; xf, xr, rf, rr, z = 1.9, -1.9, .48, .56, .92; mat = 'paint'
    for n, x, r in ((1, xf, rf), (2, xr, rr)): wood_wheel(v, f'wheel_l{n}', (x, .76, r), r, .08, mat=mat); v.copy(f'wheel_r{n}', f'wheel_l{n}', (x, -.76, r), True); carriage(h, x, r, .70, z, mat) if L < 2 else None
    for s in (1, -1): h.box(-3.0, 2.9, s * .38 - .05, s * .38 + .05, z, z + .14, mat, 2)
    if L == 3: h.box(-3.0, 2.9, -.9, .9, z, z + .42, 'plank', 3)
    else: planks(h, -2.8, 2.7, -.90, -.62, z + .14, 4, lod=2); planks(h, -2.8, 2.7, .62, .90, z + .14, 4, lod=2)
    with h.at(T(0, 0, z + (.66 if not polish else .60))): (boats.polish_boat if polish else boats.pontoon)(h)
    team(v, h, xf + .1, rf + .08, 4.9, wood=mat, pairs=2)
    h.box(2.75, 3.25, -.55, .55, z + .28, z + .34, 'plank', 2); h.box(2.75, 2.80, -.55, .55, z + .34, z + .70, 'plank', 1); v.place('seat_driver', (3.0, .25, z + .34)); v.place('seat_1', (3.0, -.25, z + .34))
    for x in (-2.0, 1.4): h.tube([(x, -.92, z + .1), (x, -.9, z + 1.22), (x, .9, z + 1.22), (x, .92, z + .1)], .014, 4, 'rope', 0)


KINDS = {'TrailerPontoon': (pontoon_trailer, 'german1939', (3, 3, 3)), 'TrailerTrestle': (trestle_trailer, 'german1939', (3, 4, 3)), 'TrailerBoats': (boat_trailer, 'german1939', (3, 5, 3)),
    'WagonPontoon': (pontoon_wagon, 'german1939', (3, 6, 3)), 'WagonPontoonPolish': (lambda v: pontoon_wagon(v, True), 'polish_green', (3, 7, 3))}
