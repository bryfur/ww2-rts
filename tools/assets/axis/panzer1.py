"""Panzerkampfwagen I Ausf. A and Ausf. B (Sd.Kfz. 101), as in Poland, September 1939."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
import crosses
from parts import *

# Ausf. A: 4.02 by 2.06 by 1.72 m, clearance 0.295 m, four road wheels of 530 mm, the idler on the ground, three rollers, tracks 280 mm, pitch 91 mm;
# Ausf. B: 4.42 by 2.06 by 1.72 m, five road wheels, idler off the ground, four rollers. Two MG 13. (Ausf. A: Wikipedia, Panzer I; Ausf. B's length: Wikipedia, Sd.Kfz. 265, 4.445 m; clearance, wheels, tracks from memory.)
# Places of wheels and plates: measured on a side drawing of the Ausf. A scaled to 4.02 m (Wikimedia Commons) and photographs of the tank in Munster; the Ausf. B's by comparison with the A: +-3 cm.
A = dict(road=[-.794, -.211, .429, .986], idler=(-1.47, .345, .295), drive=(1.558, .553), tops=[(-.54, .734), (.10, .734), (.73, .734)], nose=0, tail=-1.80, deck=(1.255, 1.20), flap=-2.01)
B = dict(road=[-1.02, -.46, .10, .66, 1.20], idler=(-1.74, .47, .245), drive=(1.76, .553), tops=[(-1.10, .734), (-.36, .734), (.28, .734), (.92, .734)], nose=.20, tail=-2.06, deck=(1.37, 1.30), flap=-2.21)
Y, FENDER, ROOF = .835, .985, 1.415


def build(v, k, command=False, top=None, room=True):
    """top: what stands on the hull in place of the turret; room=False: without the fighting room's plates."""
    top = top or (command_room if command else turret)
    L = v.level; h = v.part('hull'); b = k is B; n = k['nose']
    running_gear(v, Y, (k['road'], .265 + .045, lambda a, at: road_wheel(v, a, at, .265, .115, rubber=.17, dish=.028, hub=.22, sides=12, holes=5, hole_at=.58, hole_r=.20, wedge=.42, bolts=5, hub_out=.0)),
        (*k['drive'], .285, lambda a, at: sprocket(v, a, at, .315, .20, 20, windows=0, hub=.45, sides=14, face=.02, tooth=.032)),
        (*k['idler'], lambda a, at: road_wheel(v, a, at, k['idler'][2], .115, rubber=.13, dish=.028, hub=.22, sides=12, holes=5, hole_at=.58, hole_r=.20, wedge=.42, bolts=5)),
        (k['tops'], .095, lambda a, at: roller(v, a, at, .095, .10, 8)), (.28, .091, .042))
    # The tub, with a rounded nose; the engine's box behind the fighting room
    z0, z1 = k['deck']
    side = [(k['tail'], .50), (k['tail'] + .25, .30), (1.12 + n, .30), (1.60 + n, .44), (1.83 + n, .66), (1.80 + n, .80), (1.55 + n, .93), (.50, 1.16), (-.80, 1.10), (k['tail'], 1.10)]
    if L == 3: side = [(k['tail'], .45), (1.3 + n, .32), (1.83 + n, .70), (.50, 1.16), (k['tail'], 1.10)]
    h.prism(side, -.62, .62, 'y', lod=3)
    wide = .74 if b else .70
    h.convex([(-.72, s * wide, z0) for s in (1, -1)] + [(-.72, s * wide, .97) for s in (1, -1)] + [(k['tail'] + .02, s * (wide - .02), z1) for s in (1, -1)] + [(k['tail'] - .04, s * (wide - .02), .97) for s in (1, -1)], lod=3, skip=lambda q, c: q.z < -.9)
    # The fighting room: eight sides, all leaning in
    lo = [(.56, .42), (.20, .88), (-.50, .88), (-.93, .44)]; hi = [(.43, .38), (.12, .75), (-.42, .75), (-.77, .40)]
    if room: h.convex([(x, s * y, FENDER) for x, y in lo for s in (1, -1)] + [(x, s * y, ROOF) for x, y in hi for s in (1, -1)], lod=3, skip=lambda q, c: q.z < -.9)
    # Fenders, curling down in front
    f = 1.545 + n
    way_ = [(k['flap'], .70), (k['tail'] + .02, .96), (k['tail'] + .12, FENDER), (f + .12, FENDER), (f + .33, .93), (f + .43, .80), (f + .46, .61)]
    if L == 1: way_ = [way_[i] for i in (0, 2, 3, 5, 6)]
    if L >= 2: way_ = [way_[i] for i in (0, 2, 3, 6)]
    if L == 3: way_ = [(k['flap'], .85), (f + .2, FENDER), (f + .46, .7)]
    for s in h.mirror():
        if L == 0: h.prism(way_ + [(x - (.012 if x > f + .2 else 0), z - .014) for x, z in reversed(way_)], .62, 1.03)
        else: [h.poly([(a[0], .62, a[1]), (q[0], .62, q[1]), (q[0], 1.03, q[1]), (a[0], 1.03, a[1])], lod=3) for a, q in zip(way_, way_[1:])]
        if L == 0:
            h.poly([(x, .975 + .055, z) for x, z in way_[3:]] + [(f + .30, 1.03, .70), (f + .12, 1.03, .93)], lod=0)
            for x in (f + .10, -.95, .0, .9): h.box(x - .01, x + .01, .64, 1.02, FENDER, FENDER + .012, lod=-1)
    if L > 1: return top(v)
    # Springs and the beam that joins the hindmost wheels
    for s in h.mirror():
        a, c = k['road'][-2] - .05, (k['idler'][0] - .10 if not b else k['road'][0] + .02)
        h.box(c, a, .905, .955, .325, .425, lod=1)
        if L == 0:
            for x in (a - .08, c + .30): h.box(x - .07, x + .07, .90, .985, .31, .45, lod=0, skip='y-')
            h.tube([(k['road'][-1] + .14, .70, .50), (k['road'][-1] + .20, .72, .72)], .05, 7, 'steel', 0)
            h.lathe([(0, .22), (.06, .20), (.06, 0)], v.seg(10), (k['drive'][0], .62, k['drive'][1]), 'y', lod=0)
            for x, z in k['tops']: h.tube([(x, .62, z), (x, .80, z)], .028, 4, 'paint', 0, caps=False)
            for i in range(3): x = k['road'][0] + .25 + i * .42; h.box(x - .16, x + .16, .80, .88, .44, .50, 'steel', 0, 'z-', top=(x - .05, x + .05, .80, .88))
    up = (1, 0, 0)
    # Front plate: the driver's flap on the left, the cross beside it
    if room:
        with h.at(plate((.56, -.42, FENDER), (.56, .42, FENDER), (.43, -.38, ROOF), (.5, .62))):
            with h.at(T(.18, .0, 0)): visor(h, .30, .13, .035)
            with h.at(T(-.17, .01, 0)): h.cross(.26) if not command else None
            h.row((-.36, .13), (.36, .13), 9, r=.008)
        for s in h.mirror():
            for a, c, d in (((.56, .42), (.20, .88), (.43, .38)), ((-.50, .88), (-.93, .44), (-.42, .75))):
                with h.at(plate((*a, FENDER), (*c, FENDER), (*d, ROOF), (.55, .56))): visor(h, .22, .13, .03)
            if s > 0:                                                # the driver's door
                with h.at(plate((.20, .88, FENDER), (-.50, .88, FENDER), (.12, .75, ROOF), (.50, .60))): hatch(h, .50, .28, .012, .03, 'down', handle=False)
            with h.at(plate((.20, .88, FENDER), (-.50, .88, FENDER), (.12, .75, ROOF), (.50, .60))):
                with h.at(T(0, 0, .012)): h.cross(.25, of=1940)
                h.row((-.31, -.20), (.31, -.20), 9, r=.008); h.row((-.31, .16), (.31, .16), 7, r=.007)
        # Roof before and beside the turret: joints; the doors above the driver (left)
        with h.at(frame((-.17, 0, ROOF), (0, 0, 1), up)): h.line([(-.16, .30), (-.72, .28), (-.72, -.22), (-.30, -.24)], .008, closed=False); h.row((-.70, .2), (-.70, -.2), 5, r=.007)
    # Nose: door to the brakes, cover of the gears, tow hooks, horn, lamps
    d = normal(((1.55 + n, 0, .93), (.50, 0, 1.16)))
    with h.at(frame((1.08 + n * .5, 0, 1.033 - n * .01), d, (-1, 0, .22))):
        with h.at(T(.18, -.20, 0)): hatch(h, .46, .42, .012, .05, 'up')
        h.line([(-.60, .05), (.60, .05)], .007, closed=False); h.row((-.56, -.42), (.56, -.42), 13, r=.008)
    for s in h.mirror():
        with h.at(frame((1.80 + n, .40, .73), (1, 0, .05))): tow_shackle(h) if L == 0 else None
    for s in (1, -1): headlamp(h, (1.42 + n, s * .52, 1.16), .075, stalk=.06, lod=1)
    h.lathe([(0, .02), (.10, .025), (.16, .055), (.16, 0)], 8, (1.45 + n, -.05, 1.02), 'x', 'steel', 0)
    # Engine deck
    s0 = (z1 - z0) / (k['tail'] + .74)
    with h.at(frame(((k['tail'] - .72) / 2, 0, (z0 + z1) / 2), (s0, 0, 1) if s0 < 0 else (-abs(s0), 0, 1), up)):
        l = -.72 - k['tail']
        if not b:                                                # one big lid, a raised air outlet at the back
            hatch(h, 1.0, l * .55, .012, .04, 'left'); h.row((-.62, l * .42), (.62, l * .42), 10, r=.008)
            with h.at(T(0, -l * .30, 0)): h.convex([(sx * .40, sy, z) for sx in (1, -1) for sy, z in ((.17, 0), (-.20, 0), (.15, .03), (-.20, .09))], lod=1, skip=lambda q, c: q.z < -.9); h.box(-.36, .36, -.204, -.198, .02, .07, 'gap', -1)
        else:
            for x in (-.36, .36):
                with h.at(T(x, .16, 0)): hatch(h, .62, l * .52, .012, .04, 'right' if x > 0 else 'left')
            with h.at(T(-.30, -l * .33, 0)): louvres(h, .56, .24, 4, t=.025)
            with h.at(T(.34, -l * .33, 0)): hatch(h, .44, .26, .012, .03, 'up')
            with h.at(T(.60, l * .42, 0)): h.lathe([(0, .05), (.025, .045), (.025, 0)], 8, lod=-1)
    m = 1.09
    if not b:                                                    # a silencer on each fender under a pierced cover
        for s in h.mirror():
            x0, x1 = k['tail'] + .05, k['tail'] + .63
            h.tube([(x0 + .02, .90, m), (x1, .90, m)], .072, v.seg(7), 'rust', 1)
            h.prism([(1.02, m - .02), (1.02, m + .04), (.96, m + .10), (.84, m + .10), (.80, m + .02)], x0 + .03, x1 - .02, 'x', lod=1) if L == 0 else None
            for i in range(7):
                with h.at(frame((x0 + .09 + i * .075, .99, m + .072), (0, 1, 1))): h.box(-.012, .012, -.03, .03, .0, .004, 'gap', -1)
                with h.at(frame((x0 + .09 + i * .075, .90, m + .101), (0, 0, 1), (0, 1, 0))): h.box(-.012, .012, -.045, .045, 0, .004, 'gap', -1)
            h.tube([(x1, .90, m), (x1 + .10, .86, m), (x1 + .16, .74, m - .06)], .032, 5, 'rust', 0); h.tube([(x0 + .02, .92, m + .02), (x0 - .15, .92, m + .04)], .028, 5, 'rust', 0)
        v.place('exhaust', (k['tail'] - .12, .92, m + .04), (-1, 0, .2))
    else:                                                        # one silencer across the stern
        muffler(h, (k['tail'] - .12, -.42, .96), (k['tail'] - .12, .42, .96), .085, 2, lod=1, n=8); h.tube([(k['tail'] - .12, .42, .97), (k['tail'] - .12, .56, .97), (k['tail'] - .02, .62, .98)], .03, 5, 'rust', 0)
        with h.at(frame((-1.10, .93, FENDER), (0, 0, 1), (0, 1, 0))): chest(h, .34, .20, .16)
        with h.at(frame((-1.62, .93, FENDER), (0, 0, 1), (0, 1, 0))): extinguisher(h)
        v.place('exhaust', (k['tail'] - .2, 0, .95), (-1, 0, .2))
    with h.at(frame((k['tail'] - .015, .36, (z1 + .97) / 2), (-1, 0, .0))): h.cross(.19, of=1940)
    # Fenders: shovel and axe on the left, jack, bar and cable on the right, the aerial in its trough
    with h.at(frame((.98 + n, .93, FENDER), (0, 0, 1), (0, 1, 0))): shovel(h); clamps(h, (-.3, .1))
    with h.at(frame((.75, -.98, FENDER), (0, 0, 1), (0, -1, 0))): bar(h, 1.1); clamps(h, (-.4, .4), .03)
    with h.at(frame((1.25 + n, -.90, FENDER), (0, 0, 1), (0, -1, 0))): jack(h)
    cable(h, [(.95, -.66, 1.07), (.55, -.95, 1.02), (-.6, -.97, 1.02), (-1.0, -.90, 1.02)], .010)
    antenna(v, 'antenna', (.62, -.80, 1.02), 1.9)
    # Places for the game's numbers (digits.py): height in cm, style 1 = the small black plate of 1939. That every tank had it on both sides and behind is an assumption
    y = .702 if not b else .742; x = -.97 if not b else -.92
    for a, s in (('a', 1), ('b', -1)): v.place(f'number_{a}_12_1', (x, s * y, 1.13 if not b else 1.27), (0, s, 0))
    v.place('number_c_14_1', (k['tail'] - .005, -.30, (z1 + .97) / 2), (-1, 0, .05))
    v.place('smoke', (-1.3, 0, z0), (0, 0, 1)); v.place('hitch', (k['tail'] - .05, 0, .6), (-1, 0, 0)); v.place('seat_driver', (.05, .42, ROOF), (1, 0, 0))
    top(v)


def command_room(v):
    """The small command tank (Sd.Kfz. 265): a fixed box in place of the turret, a low cupola on it, one machine gun in a ball. Height 1.99 m from memory (Wikipedia gives 1.72, the tank's)."""
    h = v.part('hull'); L = v.level; zt = 1.74
    lo = [(.44, .40), (.12, .76), (-.42, .76), (-.80, .62)]; hi = [(.30, .38), (.06, .66), (-.42, .66), (-.72, .54)]
    if L == 3: lo, hi = [lo[0], lo[1], lo[3]], [hi[0], hi[1], hi[3]]
    h.convex([(x, s * y, ROOF - .02) for x, y in lo for s in (1, -1)] + [(x, s * y, zt) for x, y in hi for s in (1, -1)], lod=3, skip=lambda q, c: q.z < -.9)
    h.lathe([(0, .26), (.13, .25), (.21, .21), (.21, 0)] if L < 2 else [(0, .26), (.21, .22), (.21, 0)], v.seg(12), (-.30, -.24, zt), lod=3)
    g = v.part('gun', (.38, -.12, 1.58), 'hull'); g.lathe([(-.06, .10), (.03, .09), (.06, .05), (.06, 0)], v.seg(9), (.38, -.12, 1.58), 'x', lod=1); g.tube([(.42, -.12, 1.58), (.80, -.12, 1.58)], .018, 5 if L == 0 else 3, 'steel', 2)
    v.place('muzzle', (.95, -.12, 1.58), (1, 0, 0), 'gun'); v.place('hatch_commander', (-.30, -.24, zt + .21), (1, 0, 0))
    if L > 1: return
    with h.at(plate((.44, -.40, ROOF), (.44, .40, ROOF), (.30, -.38, zt), (.72, .5))): visor(h, .24, .11, .03)
    for s in h.mirror():
        with h.at(plate((.44, .40, ROOF), (.12, .76, ROOF), (.30, .38, zt), (.5, .5))): visor(h, .20, .10, .03)
        with h.at(plate((.12, .76, ROOF), (-.42, .76, ROOF), (.06, .66, zt), (.5, .5))): h.slab(.34, .22, .012, .02, lod=0); slit(h, .12); h.rect(.36, .24); h.cross(.28, z=.016, of=1939)
    with h.at(plate((-.80, .62, ROOF), (-.80, -.62, ROOF), (-.72, .54, zt), (.5, .5))): h.cross(.28, of=1939)
    with h.at(plate((.44, -.40, ROOF), (.44, .40, ROOF), (.30, -.38, zt), (.24, .5))): h.cross(.26, of=1939)
    with h.at(T(-.30, -.24, zt)):
        for a in range(0, 360, 60):
            with h.at(R('Z', a), frame((.255, 0, .06), (1, 0, 0))): h.box(-.05, .05, -.012, .012, 0, .012, 'gap', -1, 'z-')
    half_lids(h, -.30, -.24, .20, zt + .21)
    with h.at(frame((-.10, .28, zt), (0, 0, 1), (1, 0, 0))): hatch(h, .40, .44, .014, .03, 'left')


TX, TY = -.13, -.17
def turret(v):
    t = v.part('turret', (TX, TY, ROOF + .01), 'hull'); L = v.level; z = lambda a: ROOF + .01 + a
    base = [(.40, .44), (.10, .58), (-.26, .585), (-.52, .40), (-.63, 0)]; roof = [(.27, .35, .29), (.06, .43, .335), (-.22, .43, .335), (-.40, .28, .335), (-.47, 0, .335)]
    if L >= 2: base, roof = [(.40, .44), (.0, .59), (-.55, .36)], [(.27, .35, .29), (0, .43, .335), (-.43, .26, .335)]
    if L == 3: base, roof = [(.40, .46), (-.52, .46)], [(.25, .36, .30), (-.40, .34, .335)]
    t.convex([(TX + x, TY + s * y, z(0)) for x, y in base for s in (1, -1)] + [(TX + x, TY + s * y, z(q)) for x, y, q in roof for s in (1, -1)], lod=3, skip=lambda n, c: n.z < -.9)
    if L == 0: t.lathe([(-.02, .54), (.02, .54)], 18, (TX - .10, TY, z(-.005)), mat='dark')
    g = v.part('gun', (TX + .37, TY, z(.145)), 'turret'); gx, gz = TX + .37, z(.145)
    g.lathe([(-.40, 0), (-.40, .115), (.40, .115), (.40, 0)], v.seg(10), (gx + .03, TY, gz), 'y', lod=2)
    for s in (1, -1):
        g.tube([(gx + .1, TY + s * .15, gz), (gx + .36, TY + s * .15, gz)], .022, 6 if L == 0 else 3, 'steel', 1, caps=L == 0); g.tube([(gx + .36, TY + s * .15, gz), (gx + .47, TY + s * .15, gz)], .014, 4, 'steel', 0)
        for i in range(5): g.lathe([(0, .0225), (.008, .0225)], 8, (gx + .17 + i * .035, TY + s * .15, gz), 'x', 'gap', -1)
    v.place('muzzle', (gx + .48, TY + .15, gz), (1, 0, 0), 'gun'); v.place('muzzle_mg', (gx + .48, TY - .15, gz), (1, 0, 0), 'gun')
    if L == 3: g.tube([(gx, TY, gz), (gx + .45, TY, gz)], .05, 3, 'steel', 3, caps=False)
    if L > 1: return
    with t.at(frame((gx + .03, TY, gz), (1, 0, 0))):
        for x in (-.27, 0, .27):
            with t.at(T(x, .05, .10)): slit(t, .09)
    # Slits and flaps in the sides, the lid over the man's head, two small sights
    for s in (1, -1):
        with t.at(T(0, TY, 0), Matrix.Diagonal((1, s, 1, 1))):
            with t.at(plate((TX + .10, .58, z(0)), (TX - .26, .585, z(0)), (TX + .06, .43, z(.335)), (.45, .52))): t.slab(.26, .17, .012, .02, lod=0); t.rect(.275, .185); t.cross(.32, z=.016, of=1939)
            with t.at(plate((TX - .26, .585, z(0)), (TX - .52, .40, z(0)), (TX - .22, .43, z(.335)), (.5, .55))): visor(t, .17, .10, .025)
            with t.at(plate((TX + .40, .44, z(0)), (TX + .10, .58, z(0)), (TX + .27, .35, z(.29)), (.55, .55))): t.lathe([(0, .035), (.03, .03), (.035, 0)], 8, lod=-1)
    with t.at(plate((TX - .52, TY + .40, z(0)), (TX - .63, TY, z(0)), (TX - .40, TY + .28, z(.335)), (.5, .5))): t.cross(.28, of=1939)
    with t.at(frame((TX - .10, TY + .06, z(.336)), (0, 0, 1), (1, 0, 0))):
        a = [(math.cos(math.radians(q)) * .31, math.sin(math.radians(q)) * .31) for q in range(-200, 21, 20)]
        t.line(a, .010)
    lid(t, [(TX - .10 + y, TY + .06 - x) for x, y in a], z(.336), 'front')
    for y in (-.10, .08): t.lathe([(-.04, .028), (.035, .026), (.035, 0)], 6, (TX + .22, TY + y, z(.31)), 'z', 'steel', 0)
    v.place('hatch_commander', (TX - .20, TY + .05, z(.34)), (1, 0, 0), 'turret')


def normal(line):
    a, b = Vector(line[0]), Vector(line[1]); d = b - a; return (d.z, 0, -d.x) if d.x < 0 else (-d.z, 0, d.x)


def loaded(v, extra):
    build(v, B); stowage(v.part('hull'), T(-1.40, 0, 1.345) @ R('Y', -3), 1.2, 1.0, extra)


KINDS = {'Pz1': (lambda v: build(v, A), 'german1939', (5.2, 1.1, 0)), 'Pz1.1': (lambda v: build(v, B), 'german1939', (9.4, 2.2, .3)), 'Pz1.2': (lambda v: loaded(v, 4), 'german1939', (2.9, 7.7, .8)), 'PzCommand': (lambda v: build(v, B, True), 'german1939', (6.7, 3.4, .5))}
