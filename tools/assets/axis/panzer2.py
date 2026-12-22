"""Panzerkampfwagen II Ausf. C (Sd.Kfz. 121; Ausf. A, B and C look alike from outside), as in Poland, September 1939: rounded nose, flat hatch instead of the later cupola."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
import crosses
from parts import *

# 4.81 by 2.22 by 1.99 m, clearance 0.345 m, five road wheels of 550 mm on leaf springs, four rollers of 220 mm, tracks 300 mm wide, pitch 91 to 98 mm, 2 cm KwK 30 and MG 34
# (length, width, height: Wikipedia, Panzer II; the rest from memory). Places: measured on a side drawing scaled to 4.81 m (Wikimedia Commons) and on photographs of the tank in Bovington.
ROAD = [-1.306, -.68, -.065, .56, 1.194]; Y = .92; FENDER, ROOF = 1.13, 1.435; W = 1.11
up = (1, 0, 0)


def build(v):
    L = v.level; h = v.part('hull')
    running_gear(v, Y, (ROAD, .275 + .045, lambda a, at: road_wheel(v, a, at, .275, .115, rubber=.20, dish=.016, hub=.15, sides=14, bolts=8, hub_out=-.006)),
        (1.884, .677, .375, lambda a, at: sprocket(v, a, at, .405, .22, 26, windows=0, hub=.52, sides=16, face=-.012, tooth=.034)),
        (-1.98, .60, .320, lambda a, at: spoked_idler(v, a, at, .320, .17, 12, 16, .016)),
        ([(-1.15, .888), (-.448, .897), (.254, .915), (1.10, .93)], .11, lambda a, at: roller(v, a, at, .11, .13, 8)), (.30, .097, .042))
    tub = [(-2.20, .72), (-1.95, .35), (1.55, .35), (2.00, .50), (2.22, .72), (2.24, .90), (2.05, 1.08), (1.30, 1.20), (1.30, 1.12), (-2.20, 1.12)]
    if L >= 2: tub = [tub[i] for i in (0, 1, 2, 4, 5, 7, 9)]
    if L == 3: tub = [(-2.2, .5), (1.8, .4), (2.24, .8), (1.30, 1.20), (-2.2, 1.12)]
    h.prism(tub, -.74, .74, 'y', lod=3)
    # The fighting room: narrow in front with cut corners, wide in the middle; then the engine's part, falling to the stern
    lo = [(1.36, .56), (.92, .86), (-.60, .86), (-.92, .74)]; hi = [(1.28, .54), (.88, .82), (-.60, .82), (-.88, .72)]
    if L >= 2: lo, hi = [lo[0], lo[1], (-.9, .84)], [hi[0], hi[1], (-.9, .82)]
    h.convex([(x, s * y, FENDER - .03) for x, y in lo for s in (1, -1)] + [(x, s * y, ROOF) for x, y in hi for s in (1, -1)], lod=3, skip=lambda q, c: q.z < -.9)
    h.convex([(x, s * y, z) for s in (1, -1) for x, y, z in ((-.80, .76, ROOF - .005), (-.80, .78, 1.08), (-2.14, .74, 1.265), (-2.20, .74, 1.08))], lod=3, skip=lambda q, c: q.z < -.9)
    # Fenders
    way_ = [(-2.405, 1.0), (-2.05, 1.085), (-1.5, FENDER), (1.72, FENDER), (2.02, 1.075), (2.26, .985), (2.405, .87)]
    if L == 1: way_ = [way_[i] for i in (0, 2, 3, 4, 6)]
    if L >= 2: way_ = [way_[i] for i in (0, 2, 3, 6)]
    for s in h.mirror():
        if L == 0: h.prism(way_ + [(x, z - .014) for x, z in reversed(way_)], .74, W)
        else: [h.poly([(a[0], .74, a[1]), (q[0], .74, q[1]), (q[0], W, q[1]), (a[0], W, a[1])], lod=3) for a, q in zip(way_, way_[1:])]
        for x in (-1.5, -.5, .4, 1.1, 1.72): h.box(x - .012, x + .012, .76, W - .005, FENDER, FENDER + .014, lod=-1)
        h.poly([(1.72, W, FENDER - .10), (2.02, W, 1.0), (2.405, W, .85), (2.405, W, .87), (2.26, W, .985), (2.02, W, 1.075), (1.72, W, FENDER)], lod=0)
    if L > 1: return turret(v)
    for s in h.mirror():
        if L == 0:
            for x in ROAD:                                       # quarter springs and the arm of each wheel
                h.convex([(x + a, y, z) for y in (.76, .86) for a, z in ((-.03, .36), (.05, .36), (.24, .64), (.30, .72), (.12, .58))], lod=0); h.box(x + .10, x + .56, .77, .84, .66, .71, 'steel', 0, 'z- y-', top=(x + .10, x + .20, .77, .84))
            h.lathe([(0, .26), (.06, .24), (.06, 0)], v.seg(10), (1.884, .74, .677), 'y', lod=0)
        else: h.box(-1.3, 1.6, .76, .84, .55, .70, 'paint', 1, 'y- z-')
    # Front: a plate across with the driver's flap on the left and a dummy on the right, flaps in the cut corners
    with h.at(plate((1.36, -.56, FENDER - .03), (1.36, .56, FENDER - .03), (1.28, -.54, ROOF), (.5, .62))):
        with h.at(T(.22, 0, 0)): visor(h, .34, .13, .045)
        with h.at(T(-.38, 0, 0)): visor(h, .22, .12, .035)
        h.row((-.52, .10), (.52, .10), 13, r=.009); h.row((-.52, -.12), (.52, -.12), 13, r=.009)
    for s in h.mirror():
        with h.at(plate((1.36, .56, FENDER), (.92, .86, FENDER), (1.28, .54, ROOF), (.52, .52))): visor(h, .26, .14, .04)
        with h.at(plate((.92, .86, FENDER), (-.60, .86, FENDER), (.88, .82, ROOF), (.5, .5))):
            h.row((-.72, .11), (.72, .11), 16, r=.008)
    # Nose: round, with two doors, the cover of the gears, tow hooks, lamps
    with h.at(plate((2.05, -.50, 1.08), (2.05, .50, 1.08), (1.30, -.50, 1.20), (.5, .5))):
        for x in (-.42, .42):
            with h.at(T(x, .0, 0)): hatch(h, .36, .46, .012, .05, 'up')
        h.rect(.38, .60); h.row((-.17, .27), (.17, .27), 5, r=.008); h.row((-.17, -.27), (.17, -.27), 5, r=.008)
    for s in h.mirror():
        with h.at(frame((2.235, .46, .80), (1, 0, .05))): tow_shackle(h) if L == 0 else None
    with h.at(frame((2.15, 0, .99), (1, 0, .8))): h.row((-.68, 0), (.68, 0), 16, r=.010); h.box(-.70, .70, -.035, .035, 0, .006, 'paint', -1, 'z-')
    for s in (1, -1): headlamp(h, (1.86, s * .90, 1.32), .078, stalk=.13, lod=1)
    # The driver's doors in the roof slope and deck joints
    with h.at(frame((0, 0, ROOF), (0, 0, 1), up)): h.line([(-.80, -.86), (.80, -.86)], closed=False); h.line([(-.56, .92), (.56, .92)], closed=False); h.row((-.76, -.80), (-.76, .80), 14, r=.008); h.row((.76, -.80), (.76, .80), 14, r=.008)
    for s in (1, -1):
        for x in (-.72, .94):
            with h.at(frame((x, s * .60, ROOF), (0, 0, 1), up)): h.lathe([(0, .02), (.04, .018), (.04, .03), (.055, .03), (.055, 0)], 6, lod=-1)
    # Engine deck, sloping: a wide grille at the back on the right, doors over the engine
    with h.at(plate((-2.14, .76, 1.265), (-2.14, -.76, 1.265), (-.80, .76, ROOF - .005), (.5, .5))):
        with h.at(T(.36, .22, 0)): hatch(h, .62, .72, .014, .03, 'right')
        with h.at(T(-.36, .30, 0)): hatch(h, .60, .56, .014, .03, 'left')
        with h.at(T(.22, -.44, 0)): louvres(h, .84, .34, 5, t=.03)
        with h.at(T(-.52, -.30, 0)): hatch(h, .34, .40, .012, .02, 'left')
        with h.at(T(-.62, .56, 0)): h.lathe([(0, .055), (.025, .05), (.03, 0)], v.seg(8), lod=0)
        h.row((-.72, -.62), (.72, -.62), 16, r=.008)
    with h.at(frame((-2.185, 0, 1.17), (-1, 0, .3))): h.row((-.68, .06), (.68, .06), 15, r=.008)
    with h.at(plate((-.80, .78, 1.08), (-2.20, .74, 1.08), (-.80, .76, ROOF), (.42, .42))): h.cross(.24, of=1940)
    with h.at(frame((-2.202, .40, .95), (-1, 0, 0))): h.cross(.22, of=1940)
    with h.at(frame((-2.175, -.30, 1.0), (-1, 0, .1))): h.box(-.24, .24, -.06, .05, 0, .09, 'paint', 0, 'z-'); [h.lathe([(0, .032), (.01, .032), (.01, 0)], 8, (-.18 + .09 * i, 0, .09), lod=-1) for i in range(5)]
    muffler(h, (-2.32, -.80, 1.10), (-1.62, -.80, 1.20), .080, 2, lod=1, n=8); h.tube([(-2.32, -.80, 1.10), (-2.38, -.80, 1.14)], .03, 5, 'rust', 0)
    # On the fenders: a large box on the right, tools, jack; aerial trough, extinguisher and shovel on the left
    with h.at(frame((.02, -.985, FENDER), (0, 0, 1), (0, -1, 0))):
        chest(h, 1.18, .235, .27); h.line([(0, -.11), (0, .11)], .006, closed=False) if L == 0 else None
        for x in (-.4, 0, .4): h.box(x - .02, x + .02, -.13, -.05, .27, .28, lod=-1)
    with h.at(frame((.02, -.985 - .1195, 1.27), (0, -1, 0))): h.cross(.23, of=1940)
    with h.at(frame((1.15, -1.0, FENDER), (0, 0, 1), (0, -1, 0))): jack(h)
    with h.at(frame((-1.15, -1.02, FENDER), (0, 0, 1), (0, -1, 0))): bar(h, 1.0); clamps(h, (-.3, .3), .03)
    with h.at(frame((1.52, .86, FENDER), (0, 0, 1), (0, 1, 0))): extinguisher(h)
    with h.at(frame((-1.06, .99, FENDER), (0, 0, 1), (0, 1, 0))): chest(h, .36, .19, .15)
    with h.at(frame((-.1, 1.02, FENDER), (0, 0, 1), (0, 1, 0))): shovel(h); clamps(h, (-.3, .1))
    with h.at(frame((1.0, 1.02, FENDER), (0, 0, 1), (0, 1, 0))): axe(h); clamps(h, (-.2, .2))
    with h.at(frame((.32, .905, 1.33), (0, .5, 1), (0, 1, 0))): h.box(-1.0, 1.0, -.03, .03, 0, .05, 'wood', 0, 'z-')          # the trough into which the aerial folds
    antenna(v, 'antenna', (-.66, .90, 1.36), 1.9)
    # Places for the game's numbers (digits.py): height in cm, style 1 = the small black plate of 1939. That every tank had it on both sides and behind is an assumption
    for a, s in (('a', 1), ('b', -1)): v.place(f'number_{a}_12_1', (-.98, s * .772, 1.345), (0, s, .15))
    v.place('number_c_14_1', (-2.203, .12, .98), (-1, 0, 0))
    v.place('exhaust', (-2.40, -.80, 1.14), (-1, 0, .3)); v.place('smoke', (-1.4, 0, 1.36), (0, 0, 1)); v.place('hitch', (-2.24, 0, .75), (-1, 0, 0)); v.place('seat_driver', (.95, .25, ROOF), (1, 0, 0))
    turret(v)


TX, TY = .10, .10
def turret(v):
    t = v.part('turret', (TX, TY, ROOF + .01), 'hull'); L = v.level; z = lambda a: ROOF + a
    chin = [(.88, .47, .12)]; base = [(.50, .60, 0), (-.05, .70, 0), (-.44, .52, 0), (-.585, .30, 0)]; brow = [(.76, .44, .41)]; roof = [(.42, .50, .475), (-.10, .54, .485), (-.33, .40, .485), (-.44, .23, .485)]
    if L >= 2: base, roof = [(.50, .60, 0), (-.05, .70, 0), (-.55, .38, 0)], [(.42, .50, .475), (-.10, .54, .485), (-.41, .30, .485)]
    if L == 3: chin, base, roof, brow = [], [(.80, .52, .05), (-.5, .58, 0)], [(-.36, .42, .485)], [(.70, .45, .43)]
    t.convex([(TX + x, TY + s * y, z(q)) for x, y, q in chin + base + brow + roof for s in (1, -1)], lod=3, skip=lambda n, c: n.z < -.95)
    if L == 0: t.lathe([(-.02, .60), (.025, .60)], 18, (TX - .0, TY, z(0)), mat='dark')
    # The shield: a curved plate as wide as the front, gun to the right, machine gun and sight to the left
    gx, gz = TX + .84, z(.265); g = v.part('gun', (gx - .08, TY, gz), 'turret')
    arc = [(gx + math.cos(math.radians(a)) * .125 - .03, gz + math.sin(math.radians(a)) * .165) for a in ((-80, -45, 0, 45, 80) if L == 0 else (-75, 0, 75))]
    g.prism([(gx - .10, gz - .16)] + arc + [(gx - .10, gz + .16)], TY - .45, TY + .45, 'y', lod=2, skip=str(len(arc) + 1))
    b = v.part('barrel', (gx, TY - .12, gz), 'gun', recoil=.12); bx = gx + .05
    if L < 2: b.lathe([(0, .042), (.10, .040), (.12, .027), (.86, .020), (.87, .029), (.97, .031), (.97, 0)] if L == 0 else [(0, .036), (.97, .026), (.97, 0)], v.seg(7), (bx, TY - .12, gz), 'x', 'steel', 1)
    else: b.tube([(gx, TY - .12, gz), (bx + .97, TY - .12, gz)], .032, 3, 'steel', 3, caps=False)
    g.tube([(bx, TY + .13, gz), (bx + .30, TY + .13, gz)], .022, 5 if L == 0 else 3, 'steel', 1, caps=L == 0); g.tube([(bx + .30, TY + .13, gz), (bx + .38, TY + .13, gz)], .013, 4, 'steel', 0)
    v.place('muzzle', (bx + .98, TY - .12, gz), (1, 0, 0), 'barrel'); v.place('muzzle_mg', (bx + .39, TY + .13, gz), (1, 0, 0), 'gun')
    if L > 1: return
    with g.at(frame((gx + .096, TY, gz), (1, 0, 0))):
        with g.at(T(.30, .02, 0)): g.lathe([(0, .035), (.02, .03), (.02, 0)], 8, lod=-1)
        for x in (-.40, .40): g.row((x, -.11), (x, .11), 3, r=.009)
        g.cross(.28, of=1939)                                    # between gun and machine gun
    for s in (1, -1):
        with t.at(T(0, TY, 0), Matrix.Diagonal((1, s, 1, 1))):
            with t.at(plate((TX + .50, .60, z(0)), (TX - .05, .70, z(0)), (TX + .42, .50, z(.475)), (.35, .60))): t.slab(.26, .17, .012, .025, lod=0); t.rect(.275, .185)
            with t.at(plate((TX + .50, .60, z(0)), (TX - .05, .70, z(0)), (TX + .42, .50, z(.475)), (.60, .52))): t.cross(.34, z=.016, of=1939)
            with t.at(plate((TX - .05, .70, z(0)), (TX - .44, .52, z(0)), (TX - .10, .54, z(.485)), (.52, .56))): t.slab(.28, .18, .012, .03, lod=0); visor(t, .20, .08, .035); t.row((-.06, .12), (.06, .12), 2, r=.01)
    with t.at(plate((TX - .585, TY + .30, z(0)), (TX - .585, TY - .30, z(0)), (TX - .44, TY + .23, z(.485)), (.5, .55))): t.slab(.26, .17, .012, .03, lod=0); visor(t, .18, .08, .03)
    with t.at(plate((TX - .585, TY + .30, z(0)), (TX - .585, TY - .30, z(0)), (TX - .44, TY + .23, z(.485)), (.26, .64))): t.cross(.28, z=.016, of=1939)
    # The lid: two flaps in a flat ring, and the periscope before it
    with t.at(frame((TX - .08, TY, z(.485)), (0, 0, 1), up)):
        t.slab(.72, .60, .010, .16, lod=1, n=4)
    for s in (1, -1): lid(t, [(TX - .08 + s * q, TY + y) for q, y in ((.004, -.30), (.15, -.30), (.25, -.17), (.25, .17), (.15, .30), (.004, .30))], z(.495), 'front' if s > 0 else 'back')
    for x, y in ((.46, .22), (.46, -.22)):
        with t.at(frame((TX + x, TY + y, z(.468)), (.2, 0, 1), up)): t.box(-.05, .05, -.05, .05, 0, .055, 'paint', 0, 'z-', top=(-.04, .04, -.045, .02))
    for x, y in ((.60, .42), (-.30, .42)):
        for s in (1, -1): t.lathe([(0, .018), (.05, .016), (.05, .028), (.062, .028), (.062, 0)], 6, (TX + x, TY + s * y, z(.44)), lod=-1)
    v.place('number_d_16_0', (TX - .565, TY, z(.075)), (-1, 0, .30), 'turret')
    v.place('hatch_commander', (TX - .08, TY, z(.50)), (1, 0, 0), 'turret')


def loaded(v, extra):
    build(v); h = v.part('hull'); m = plate((-2.14, .76, 1.265), (-2.14, -.76, 1.265), (-.80, .76, ROOF - .005), (.5, .5)) @ R('Z', 90)
    stowage(h, m, 1.3, 1.1, extra)


KINDS = {'Pz2': (build, 'german1939', (1.4, 6.1, .2)), 'Pz2.1': (lambda v: loaded(v, 3), 'german1939', (6.3, 9.7, .5)), 'Pz2.2': (lambda v: loaded(v, 7), 'german1939', (11.8, 3.2, .9))}
