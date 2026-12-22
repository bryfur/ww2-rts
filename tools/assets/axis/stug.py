"""Sturmgeschuetz III Ausf. A to E (Sd.Kfz. 142), 1940 to 1941, on the running gear of the Panzer III: 5.40 by 2.95 by 1.98 m (height and width from memory; length and every place measured on a four-view of the
Ausf. C, tank-afv.com). 7.5 cm StuK 37 L/24 in the front plate, to the right of the middle."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
import crosses
from parts import *
from panzer3 import E_ as K
up = (1, 0, 0); F = 1.225; HW = .92


def build(v, pods='both'):
    L = v.level; h = v.part('hull'); Y = K['half'] - .20
    running_gear(v, Y, (K['road'], K['z'], lambda a, at: road_wheel(v, a, at, K['r'], .24, gap=.08, rubber=.18, dish=.022, hub=.28, sides=12, holes=8, hole_at=.58, hole_r=.085)),
        (*K['drive'], lambda a, at: sprocket(v, a, at, .375, .28, 21, windows=6, hub=.30, sides=14, face=.02, tooth=.035)), (*K['idler'], lambda a, at: spoked_idler(v, a, at, K['idler'][2], .24, 8, 14, .024)),
        (K['tops'], K['top_r'], lambda a, at: roller(v, a, at, K['top_r'], .20, 9)), (.38, .120, .045))
    tub = [(-2.20, .385), (1.80, .385), (2.42, .68), (2.52, 1.00), (2.36, 1.13), (1.60, 1.30), (1.60, F + .02), (-1.66, 1.46), (-2.36, 1.16), (-2.44, .80)]
    if L >= 2: tub = [tub[i] for i in (0, 1, 3, 5, 7, 8)]
    h.prism(tub, -.90, .90, 'y', lod=3)
    # The low fighting room: a 50 mm plate in front, a roof that climbs from it, falls away to both sides and to the back
    room = [(1.60, 1.24, HW), (1.565, 1.58, HW - .02), (.86, 1.80, HW - .02), (.14, 1.80, HW - .02), (-.72, 1.66, HW - .02), (-.62, 1.30, HW)]
    h.convex([(x, s * w, z) for x, z, w in room for s in (1, -1)] + [(.86, s * .42, 1.875) for s in (1, -1)] + [(.14, s * .42, 1.895) for s in (1, -1)] + [(-.72, s * .42, 1.77) for s in (1, -1)], lod=3, skip=lambda q, c: q.z < -.9)
    a, b = K['flap']; way_ = [(a, F - .22), (K['tail'] - .02, F), (2.24, F), (2.50, F - .03), (b, F - .20)]
    if L >= 1: way_ = [way_[i] for i in (0, 1, 2, 4)]
    for s in h.mirror():
        # armoured boxes over the fenders, for the wireless and to turn shot from the sides
        if s > 0 or pods == 'both': h.convex([(.90, .90, 1.26), (.76, .90, 1.80), (.74, 1.18, 1.26), (-.66, .90, 1.26), (-.62, .90, 1.70), (-.60, 1.18, 1.26), (.62, .98, 1.74), (-.58, .98, 1.64)], lod=2, skip=lambda q, c: q.z < -.9 or q.y < -.9)
        if L == 0: h.prism(way_ + [(x, z - .016) for x, z in reversed(way_)], .90, K['half'])
        else: [h.poly([(p[0], .90, p[1]), (q[0], .90, q[1]), (q[0], K['half'], q[1]), (p[0], K['half'], p[1])], lod=3) for p, q in zip(way_, way_[1:])]
        for x in (-2.4, -1.6, -.5, .7, 1.5, 2.2): h.box(x - .012, x + .012, .93, K['half'] - .005, F, F + .018, lod=-1)
        if L < 2: h.lathe([(0, .29), (.08, .26), (.08, 0)], v.seg(12), (K['drive'][0], .90, K['drive'][1]), 'y', lod=0)
        if L == 0:
            for x in K['road']: h.convex([(x + q, y, z) for y in (.92, 1.02) for q, z in ((-.05, .36), (.05, .30), (.30, .52), (.24, .62))], lod=0)
            for x in (1.62, -1.17): h.tube([(x, .96, .55), (x, .96, 1.0)], .05, 6, 'paint', 0)
    # The gun: a rounded shield in the plate, a thick sleeve, a short barrel; it swings 12 degrees either way
    gy, gz = -.12, 1.53; t = v.part('turret', (1.20, gy, 1.5), 'hull', arc=[-12, 12]); g = v.part('gun', (1.20, gy, gz), 'turret', arc=[-10, 20]); b = v.part('barrel', (1.7, gy, gz), 'gun', recoil=.35)
    if L < 2: t.box(1.50, 1.62, gy - .30, gy + .30, 1.34, 1.72, lod=1, skip='x-', top=(1.48, 1.56, gy - .28, gy + .28)); g.lathe([(0, .17), (.10, .165), (.16, .14), (.18, .115), (.18, 0)], v.seg(12), (1.56, gy, gz), 'x', lod=1)
    b.lathe([(0, .125), (.33, .115), (.335, .078), (.46, .072), (.47, .060), (.55, .058), (.55, .038), (.50, .036), (.50, 0)] if L == 0 else [(0, .12), (.33, .11), (.55, .06), (.55, 0)], v.seg(10), (1.62, gy, gz), 'x', 'steel', 3)
    v.place('muzzle', (2.19, gy, gz), (1, 0, 0), 'barrel'); v.place('smoke', (-1.7, 0, 1.5), (0, 0, 1)); v.place('exhaust', (-2.62, .3, .95), (-1, 0, .2)); v.place('hitch', (-2.5, 0, .62), (-1, 0, 0)); v.place('seat_driver', (1.2, .58, 1.7)); v.place('hatch_commander', (.32, .60, 1.86))
    for a, s in (('a', 1), ('b', -1)): v.place(f'number_{a}_18_0', (.05, s * 1.10, 1.45), (0, s, .5))
    if L > 1: return
    # Driver's flap on the left, sight opening over the gun, bolts; doors in the glacis
    with on(h, (1.60, -HW, 1.24), (1.60, HW, 1.24), (1.565, -HW + .02, 1.58), (.5, .5)):
        with h.at(T(.58, -.03, 0)): h.box(-.24, .24, .03, .075, 0, .055, lod=0, skip='z-'); h.box(-.24, .24, -.075, -.03, 0, .055, lod=0, skip='z-'); h.box(-.21, .21, -.03, .03, 0, .010, 'gap', -1); ring(h, 2, .06, .012, 'gap', z=.01)
        h.row((-.86, .14), (.86, .14), 18, r=.010); h.row((-.86, -.14), (.86, -.14), 18, r=.010)
    with on(h, (2.36, -.90, 1.13), (2.36, .90, 1.13), (1.60, -.90, 1.30), (.5, .5)):
        for x in (-.56, .56):
            with h.at(T(x, 0, 0)): hatch(h, .50, .52, .014, .05, 'up'); h.line([(-.25, 0), (.25, 0)], z=.016, closed=False)
        h.row((-.85, .33), (.85, .33), 17, r=.009)
    with on(h, (2.42, -.9, .68), (2.42, .9, .68), (2.52, -.9, 1.0), (.5, .6)):
        for x in (-.62, .62):
            with h.at(T(x, 0, 0)): tow_shackle(h)
        h.row((-.86, -.16), (.86, -.16), 17, r=.010)
    for s in (1, -1): headlamp(h, (2.44, s * .72, 1.16), .085, stalk=.03, cover=True)
    # Roof: joints, the flaps of the crew behind, the opening for the gunner's sight on the left
    with on(h, (.14, .42, 1.895), (.14, -.42, 1.895), (.86, .42, 1.875), (.5, .5)): h.rect(.80, .70); h.row((-.38, .30), (.38, .30), 7, r=.009); h.row((-.38, -.30), (.38, -.30), 7, r=.009)
    with on(h, (-.72, .42, 1.77), (-.72, -.42, 1.77), (.14, .42, 1.895), (.5, .5)): h.rect(.80, .84); h.line([(-.40, 0), (.40, 0)], closed=False)
    for s in h.mirror():
        with on(h, (-.72, .90, 1.66), (-.72, .42, 1.77), (.14, .90, 1.80), (.5, .48)): h.slab(.42, .72, .014, .02, lod=0); h.rect(.43, .73); [h.box(-.14 + .28 * i - .04, -.14 + .28 * i + .04, .34, .40, 0, .03, 'paint', 0, 'z-') for i in range(2)]
    with h.at(frame((.62, .50, 1.862), (.0, .16, 1), up)): h.box(-.10, .10, -.12, .12, 0, .02, 'dark', -1)
    h.tube([(.56, .52, 1.84), (.56, .52, 2.04)], .035, 7, 'steel', 0); h.box(.52, .62, .48, .56, 2.02, 2.10, 'steel', 0)
    lid(h, [(.14, .44), (.14, .80), (.50, .80), (.50, .44)], 1.862, 'left', t=.014)
    # Engine deck
    with on(h, (-1.66, .90, 1.46), (-1.66, -.90, 1.46), (-.66, .90, 1.40), (.5, .5)):
        for x in (-.44, .44):
            with h.at(T(x, 0, 0)): hatch(h, .72, .74, .016, .10, 'right' if x > 0 else 'left'); h.line([(0, -.36), (0, .36)], z=.018, closed=False)
    with on(h, (-2.36, .90, 1.16), (-2.36, -.90, 1.16), (-1.66, .90, 1.46), (.5, .5)):
        for x in (-.44, .44):
            with h.at(T(x, .08, 0)): hatch(h, .56, .36, .014, .05, 'up'); h.convex([(sx * .20, sy * .09, .012) for sx in (1, -1) for sy in (1, -1)] + [(sx * .15, sy * .05, .07) for sx in (1, -1) for sy in (1, -1)], lod=0, skip=lambda q, c: q.z < -.9)
        h.row((-.86, -.32), (.86, -.32), 16, r=.009)
    for s in h.mirror():
        with h.at(frame((-1.15, .99, F + .10), (0, .5, 1), (1, 0, 0))): h.box(-.08, .08, -.48, .48, -.02, .0, 'dark', 0); [h.box(-.08, .08, -.47 + .094 * i - .006, -.47 + .094 * i + .006, 0, .006, 'steel', -1) for i in range(11)]
        with h.at(frame((-.15, 1.10, 1.45), (0, 1, .5))): h.cross(.26, z=.012)
    muffler(h, (-2.56, -.50, .92), (-2.56, .50, .92), .11, 3, lod=1, n=9)
    with h.at(frame((-2.445, .62, .95), (-1, 0, 0))): h.cross(.20)
    for x in (-.55, .55):
        with h.at(frame((-2.445, x, .62), (-1, 0, 0))): tow_shackle(h)
    y1 = (1.20 + K['half']) / 2
    with h.at(frame((1.3, 1.18, F), (0, 0, 1), (0, 1, 0))): chest(h, .50, .30, .16)
    with h.at(frame((-1.95, 1.18, F), (0, 0, 1), (0, 1, 0))): h.lathe([(0, .26), (.05, .27), (.10, .26), (.10, 0)], v.seg(12), mat=['rubber'] * 2 + ['paint'], lod=0)
    with h.at(frame((.2, y1, F), (0, 0, 1), (0, 1, 0))): shovel(h); clamps(h, (-.3, .1))
    with h.at(frame((1.35, -1.18, F), (0, 0, 1), (0, -1, 0))): jack(h)
    with h.at(frame((-.1, -y1, F), (0, 0, 1), (0, -1, 0))): bar(h, 1.4); clamps(h, (-.4, .4), .03)
    with h.at(frame((-1.95, -1.18, F), (0, 0, 1), (0, -1, 0))): chest(h, .46, .30, .20)
    cable(h, [(-1.7, -.80, 1.49), (-1.0, -.84, 1.46), (-.75, -.80, 1.44)], .013); antenna(v, 'antenna', (-.56, 1.02, 1.66), 1.7)


KINDS = {'StuG3': (lambda v: build(v.of('A')), 'german1939', (3, 9, 1)), 'StuG3.1': (lambda v: loaded(v), 'german1940', (6, 2, 7))}
def loaded(v): build(v.of('A')); stowage(v.part('hull'), T(-1.18, 0, 1.445) @ R('Y', 3), 1.5, .85, 4)
