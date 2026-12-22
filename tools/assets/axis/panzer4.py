"""Panzerkampfwagen IV (Sd.Kfz. 161): Ausf. C as in Poland, September 1939; Ausf. D of 1940 (stepped front plate, machine gun in a ball, shield outside the turret), E and F of 1941
(bin behind the turret; F: one flat front plate again, tracks 400 mm, two silencers). 5.92 by 2.84 by 2.68 m for D to F too (historyofwar.org)."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
import crosses
from parts import *

# length 5.92, width 2.83, height 2.68, clearance 0.40 m: the first three from historyofwar.org (Ausf. C), the clearance and the next line from memory.
# Eight double road wheels of 470 mm with tyres 75 mm wide, four return rollers of 250 mm, tracks Kgs 380/120 with 98 to 99 links, 7.5 cm KwK 37 L/24 (barrel 1.766 m), fire height 1.96 m.
# Places of the wheels, plan and side of hull and turret: measured from photographs and a published four-view of the Ausf. E, whose hull is the same but for the front plate.
WHEELS = [-1.63, -1.13, -.63, -.13, .37, .87, 1.37, 1.87]        # 0.5 m apart, measured
ROLLERS = [-1.39, -.40, .585, 1.51]
IDLER, SPROCKET = (-2.36, .70), (2.46, .74)
TRACK_Y, TRACK_W, PITCH, THICK = 1.22, .38, .120, .048
R_ROAD = .235; AXLE = R_ROAD + THICK
FENDER, ROOF = 1.235, 1.75


def gear_4(v, sides=12):
    running_gear(v, TRACK_Y,
        (WHEELS, AXLE, lambda n, at: road_wheel(v, n, at, R_ROAD, .245, gap=.085, rubber=.20, dish=.022, hub=.27, sides=sides, holes=8, hole_at=.56, hole_r=.085)),
        (*SPROCKET, .372, lambda n, at: sprocket(v, n, at, .405, .30, 20, windows=6, hub=.42, sides=12, face=.03)),
        (*IDLER, .33, lambda n, at: spoked_idler(v, n, at, .33, .24)),
        ([(x, .96) for x in ROLLERS], .125, lambda n, at: roller(v, n, at, .125, .20, 9)), (.40 if v.mark == 'F' else TRACK_W, PITCH, THICK))
    h = v.part('hull')
    for s in h.mirror():
        for i in range(4):                                       # leaf springs in their brackets, two wheels each
            c = (WHEELS[2 * i] + WHEELS[2 * i + 1]) / 2; h.box(c - .30, c + .30, .92, 1.08, .40, .52, 'paint', 0, 'y- z-', top=(c - .16, c + .16, .92, 1.08))
        h.lathe([(0, .30), (.10, .27), (.10, 0)], v.seg(12), (SPROCKET[0], .92, SPROCKET[1]), 'y', lod=0)
        for x in ROLLERS: h.tube([(x, .92, .96), (x, 1.12, .96)], .04, 5, 'paint', 0, caps=False)
        for x in (-1.9, -.88, .12, 1.12, 2.0): h.box(x - .05, x + .05, .925, 1.0, .70, .80, 'paint', -1)          # bump stops


def hull(v):
    h = v.part('hull'); L = v.level
    # The tub between the tracks
    side = [(-2.20, .40), (2.02, .40), (2.60, .66), (2.76, 1.15), (1.70, 1.42), (1.70, 1.50), (-2.30, 1.50), (-2.42, 1.20), (-2.42, .72)]
    if L < 3: h.prism(side, -.93, .93, 'y', lod=2, skip='4 5')
    # The box above it, as wide as the fenders nearly; its front corners cut; further back the sides fall in under a lip, for the air
    M = v.mark; step = M in ('D', 'E'); xr = 1.50 if step else 1.76           # D and E: the operator's half of the plate stands back
    front = [(xr, -.98 if step else -.96), *([(xr, -.16), (1.76, -.16)] if step else []), (1.76, .96), (.98, 1.20), (-.92, 1.20), (-.92, -1.20), (.98, -1.20)]
    if L < 3:
        h.prism(front, FENDER, ROOF, 'z', lod=2, skip=('lo 5' if step else 'lo 3') if L else 'lo')
        half = [(1.20, ROOF), (1.20, 1.67), (1.07, 1.60), (1.07, 1.43), (1.17, 1.36), (1.17, FENDER)] if L == 0 else [(1.20, ROOF), (1.20, 1.66), (1.08, 1.50), (1.17, FENDER)] if L == 1 else [(1.20, ROOF), (1.17, FENDER)]
        sec = half + [(-y, z) for y, z in reversed(half)]
        h.prism(sec, -2.30, -.92, 'x', lod=2, skip='hi')
    else:
        h.convex([(-2.3, s * 1.2, z) for s in (1, -1) for z in (1.2, ROOF)] + [(1.2, s * 1.2, ROOF) for s in (1, -1)] + [(1.76, s * .9, ROOF) for s in (1, -1)] + [(1.5, s * 1.2, 1.2) for s in (1, -1)] + [(1.78, s * .9, 1.36) for s in (1, -1)], lod=3, skip=lambda n, c: n.z < -.9)
        h.convex([(2.76, s * .93, 1.15) for s in (1, -1)] + [(2.6, s * .93, .6) for s in (1, -1)] + [(-2.45, s * .93, z) for s in (1, -1) for z in (.6, 1.25)] + [(1.7, s * .93, 1.4) for s in (1, -1)], lod=3, skip=lambda n, c: n.z < -.5 or abs(n.y) > .9)
        for s in h.mirror(): h.poly([(-2.8, .93, 1.2), (2.8, .93, 1.2), (2.8, 1.415, 1.2), (-2.8, 1.415, 1.2)], lod=3)
        return
    # Fenders with their flaps; the flap at the back hangs, the front one is a mudguard
    for s in h.mirror():
        way_ = [(-2.96, .98), (-2.42, FENDER), (2.42, FENDER), (2.78, 1.16), (2.96, 1.03)]
        if L: way_ = [way_[0], way_[1], way_[2], way_[4]]
        t = .016
        if L == 0: h.prism(way_ + [(x, z - t) for x, z in reversed(way_)], .93, 1.415)
        else: [h.poly([(a[0], .93, a[1]), (b[0], .93, b[1]), (b[0], 1.415, b[1]), (a[0], 1.415, a[1])], lod=2) for a, b in zip(way_, way_[1:])]
        if L == 0:
            for x in (-2.42, 2.42): h.box(x - .025, x + .025, .95, 1.41, FENDER, FENDER + .014, lod=-1)
            for x in (-1.2, .3, 1.5): h.box(x - .012, x + .012, 1.21, 1.41, FENDER, FENDER + .02, lod=-1)
            h.poly([(2.42, .925, 1.23), (2.78, .925, 1.155), (2.955, .925, 1.03), (2.70, .925, .98)], lod=0)
    if L > 1: return
    # Driver's plate: his flap on the left, the wireless operator's port and slit on the right, the cross between
    with h.at(frame((1.761, 0, 1.52), (1, 0, 0))):
        with h.at(T(.60, .02, 0)):                                # x is to the right as seen from in front, which is the tank's left
            h.box(-.27, .27, .045, .085, 0, .06, lod=0, skip='z-'); h.box(-.27, .27, -.085, -.045, 0, .06, lod=0, skip='z-'); h.box(-.24, .24, -.04, .04, 0, .012, 'gap', -1)
            for x in (-.25, .25): h.box(x - .025, x + .025, -.10, .10, 0, .05, lod=0, skip='z-')
        with h.at(T(.60, .155, 0)): ring(h, 2, .06, .012, 'gap')
        if M:
            with h.at(T(-.56, .0, xr - 1.76)): h.box(-.15, .15, -.13, .13, 0, .03, lod=0, skip='z-'); h.lathe([(.03, .115), (.07, .10), (.11, .055), (.11, 0)], v.seg(10), lod=0); h.tube([(0, 0, .08), (0, 0, .40)], .017, 5, 'steel', 0); h.row((-.13, .11), (.13, .11), 4); h.row((-.13, -.11), (.13, -.11), 4)
        else:
            with h.at(T(-.56, .02, 0)): visor(h, .26, .13, .04)
            with h.at(T(-.82, .0, 0)): h.lathe([(0, .055), (.03, .05), (.035, 0)], 10, lod=-1)
            with h.at(T(-.05, .0, 0)): h.cross(.34)
        h.row((-.90 if not step else -.12, -.21), (.90, -.21), 19); h.row((-.90 if not step else -.12, .21), (.90, .21), 19)
        if step: h.row((-.92, -.21, -.26), (-.24, -.21, -.26), 8); h.row((-.92, .21, -.26), (-.24, .21, -.26), 8)
    # Slanted corners: a vision port in each; sides: another for driver and operator, the cross
    for s in h.mirror():
        with h.at(plate((1.76 if s > 0 else xr, .96, FENDER), (.98, 1.20, FENDER), (1.76 if s > 0 else xr, .96, ROOF), (.50, .60))): visor(h, .24, .12, .04)
        with h.at(frame((-.10, 1.201, 1.50), (0, 1, 0))):
            h.cross(.36); h.line([(.82, -.25), (.82, .25)], .010, closed=False); h.row((-1.0, .22), (.80, .22), 22, r=.009)
        with h.at(frame((-1.58, 1.172, 1.52), (0, 1, 0))):
            for i in range(9): h.box(-.62 + i * .155 - .008, -.62 + i * .155 + .008, -.10, .10, -.10, -.02, 'paint', -1)
        with h.at(frame((-1.58, 1.071, 1.515), (0, 1, 0))): h.box(-.66, .66, -.075, .075, 0, .004, 'dark', -1)
    # Glacis: two doors to the brakes, and the plate over the gears
    n = normal(((2.76, 0, 1.15), (1.70, 0, 1.42)))
    with h.at(frame((2.23, 0, 1.285), n, (-1, 0, .25))):
        for s in (1, -1):
            with h.at(T(s * .66, .02, 0)): hatch(h, .40, .62, .014, .07, 'up')
        h.rect(.66, .86); h.row((-.30, .40), (.30, .40), 7); h.row((-.30, -.40), (.30, -.40), 7); h.row((-.30, -.3), (-.30, .3), 6); h.row((.30, -.3), (.30, .3), 6)
    # Nose: tow lugs, weld of the lower plate, row of bolts
    with h.at(frame((2.68, 0, .905), normal(((2.60, 0, .66), (2.76, 0, 1.15))), (0, 0, 1))):
        for x in (-.66, .66):
            with h.at(T(x, .10, 0)): tow_shackle(h)
        h.row((-.88, .235), (.88, .235), 18); h.row((-.88, -.235), (.88, -.235), 18)
    # Roof: the doors of driver and operator in front of the turret, each with a round port
    up = (1, 0, 0)
    for s in (1, -1):
        with h.at(frame((1.30 if s > 0 or not step else 1.18, s * .70, ROOF), (0, 0, 1), up)): hatch(h, .50, .44, .018, .04, 'left' if s > 0 else 'right', port=True)
    with h.at(frame((.0, 0, ROOF), (0, 0, 1), up)): h.line([(math.cos(a / 24 * 6.2832) * .99, math.sin(a / 24 * 6.2832) * .99 + .04) for a in range(24)], .012); h.line([(-1.2, -.92), (1.2, -.92)], .012, closed=False); h.row((-1.14, -.90), (-1.14, .92), 16, r=.009); h.row((1.14, -.90), (1.14, .92), 16, r=.009)
    # Engine deck: louvred doors on both sides, the long door over the engine, caps of radiator and tanks
    with h.at(frame((-1.60, 0, ROOF), (0, 0, 1), up)):
        for x in (-.68, .68):
            with h.at(T(x, .26, 0)): louvres(h, .50, .52, 5, t=.028)
            with h.at(T(x, -.34, 0)): hatch(h, .58, .46, .014, .02, 'right' if x > 0 else 'left')
        with h.at(T(0, .14, 0)): hatch(h, .60, .84, .014, .03, 'left')
        with h.at(T(0, -.49, 0)): h.rect(.60, .26); h.lathe([(0, .07), (.025, .065), (.03, 0)], v.seg(9), lod=0)
        with h.at(T(.36, .46, 0)): h.lathe([(0, .045), (.02, .04), (.02, 0)], 10, lod=-1)
        h.row((-1.15, -.66), (1.15, -.66), 20, r=.009)
    # Stern: silencer across, small silencer of the turret's motor, tow lugs, cross, starter cover, smoke candles
    muffler(h, (-2.60, -.72, 1.06), (-2.60, .62 if M != 'F' else .22, 1.06), .145, 4 if M != 'F' else 3, lod=1, n=10)
    muffler(h, (-2.56, .74 if M != 'F' else .40, 1.10), (-2.56, 1.02 if M != 'F' else .86, 1.10), .075 if M != 'F' else .11, 1, lod=0, n=7)
    h.tube([(-2.60, -.20, 1.19), (-2.62, -.20, 1.33), (-2.70, -.20, 1.38)], .035, 6, 'rust', 0)
    with h.at(frame((-2.302, 0, 1.55), (-1, 0, 0))):
        with h.at(T(.62, .02, 0)): h.cross(.30, of=1940)
        h.box(-.95, -.45, -.10, .05, 0, .10, 'paint', 0, 'z-'); [h.lathe([(0, .035), (.012, .035), (.012, 0)], 8, (-.88 + .09 * i, -.03, .10), lod=-1) for i in range(5)]
        h.row((-1.1, .16), (1.1, .16), 20, r=.009)
    with h.at(frame((-2.421, 0, .93), (-1, 0, 0))):
        for x in (-.62, .62):
            with h.at(T(x, -.12, 0)): tow_shackle(h)
        h.rect(.5, .3, 0, -.05)
    # Lamps and horn
    for s in (1, -1): headlamp(h, (2.52, s * 1.17, 1.345), .080, stalk=.02)
    h.lathe([(0, .02), (.06, .03), (.09, .055), (.09, 0)], 8, (1.80, .86, 1.44), 'x', 'steel', -1)
    # What lies on the fenders
    with h.at(frame((.10, 1.31, FENDER), (0, 0, 1), (0, 1, 0))):       # left: x forward -> frame x points to the rear or front; tools lie along
        with h.at(T(0, 0, 0)): shovel(h); clamps(h, (-.3, .1))
    with h.at(frame((1.25, 1.31, FENDER), (0, 0, 1), (0, 1, 0))): extinguisher(h)
    with h.at(frame((-1.75, 1.30, FENDER), (0, 0, 1), (0, 1, 0))): chest(h, .62, .20, .17)
    with h.at(frame((-1.02, 1.31, FENDER), (0, 0, 1), (0, 1, 0))): block(h, .30, .18, .12)
    with h.at(frame((1.55, -1.30, FENDER), (0, 0, 1), (0, -1, 0))): jack(h)
    with h.at(frame((.55, -1.33, FENDER), (0, 0, 1), (0, -1, 0))): axe(h); clamps(h, (-.2, .2))
    with h.at(frame((-.55, -1.27, FENDER), (0, 0, 1), (0, -1, 0))): bar(h, 1.7); clamps(h, (-.5, .5), .03)
    with h.at(frame((-.60, -1.36, FENDER), (0, 0, 1), (0, -1, 0))): bar(h, 1.2, .010)
    with h.at(frame((-1.85, -1.31, FENDER), (0, 0, 1), (0, -1, 0))): chest(h, .40, .19, .13, 'wood')
    cable(h, [(-1.55, -1.10, 1.768), (-2.12, -1.10, 1.768), (-2.24, -1.0, 1.768), (-2.27, -.6, 1.768), (-2.27, .6, 1.768), (-2.24, 1.0, 1.768), (-2.12, 1.10, 1.768), (-1.55, 1.10, 1.768)], .014)
    antenna(v, 'antenna', (.62, -1.27, 1.50))
    # Places for the game's numbers (digits.py): height in cm, style 1 = the small black plate of 1939. That every tank had it on both sides and behind is an assumption
    for a, s in (('a', 1), ('b', -1)): v.place(f'number_{a}_14_1', (.42, s * 1.202, 1.52), (0, s, 0))
    v.place('number_c_16_1', (-2.303, 0, 1.50), (-1, 0, 0))
    v.place('exhaust', (-2.76, -.20, 1.38), (-1, 0, .5)); v.place('smoke', (-1.6, 0, ROOF), (0, 0, 1)); v.place('hitch', (-2.52, 0, .8), (-1, 0, 0))
    v.place('seat_driver', (1.20, .55, ROOF), (1, 0, 0)); v.place('seat_radio', (1.20, -.55, ROOF), (1, 0, 0))


def normal(line):
    a, b = Vector(line[0]), Vector(line[1]); d = b - a; return (d.z, 0, -d.x) if d.z > 0 else (-d.z, 0, d.x)


def outward(a, b, c): a, b, c = Vector(a), Vector(b), Vector(c); return (b - a).cross(c - a).normalized()


TX, TZ = .04, ROOF + .012
def turret(v):
    t = v.part('turret', (TX, 0, TZ), 'hull'); L = v.level; z = lambda h: TZ + h
    ring_ = [(.42, .62), (-.03, .95), (-.60, .80), (-.93, .44), (-1.00, 0)]
    roof = [(.54, .56, .49), (-.03, .66, .55), (-.50, .60, .565), (-.80, .36, .575), (-.89, 0, .575)]
    pts = [(.80, .60, .23)] + [(x, y, 0) for x, y in ring_] + roof
    if L == 2: pts = [(.80, .60, .23), (.42, .62, 0), (-.03, .95, 0), (-.93, .55, 0), (.54, .56, .49), (-.03, .66, .55), (-.84, .40, .575)]
    if L == 3: pts = [(.76, .60, .20), (.45, .70, 0), (-.10, .92, 0), (-.95, .5, 0), (.54, .56, .50), (-.80, .45, .575)]
    t.convex([(x, s * y, z(h)) for x, y, h in pts for s in (1, -1)], lod=3, skip=lambda n, c: n.z < -.9)
    if L == 0: t.lathe([(0, .90), (.03, .90)], 20, (TX, 0, ROOF - .01), mat='dark')
    cupola(t, (-.57, 0, z(.565)), .365, .345, 5, sides=12, base=.375, drop=.35 if L < 2 else .02)
    # The gun in its rounded shield, let into the front plate, with the machine gun beside it
    g = v.part('gun', (.56, 0, 1.97), 'turret'); gz = 1.97
    if L < 2:
        n = 5 if L == 0 else 3; arc = [(.56 + math.cos(math.radians(a)) * .33, gz + math.sin(math.radians(a)) * .215) for a in ([-78, -40, 0, 40, 78] if L == 0 else [-70, 0, 70])]
        g.prism([(.56, gz - .20)] + arc + [(.56, gz + .20)], -.40, .40, 'y', lod=1, smooth=False, skip=f'{len(arc) + 1}')
    if v.mark:                                                   # the shield outside, a thick plate curved round the opening, with the machine gun in it
        g.prism([(.80, gz - .20), (.90, gz - .21), (.955, gz - .10), (.955, gz + .10), (.86, gz + .22), (.72, gz + .22)] if L < 2 else [(.78, gz - .2), (.94, gz - .15), (.90, gz + .2), (.72, gz + .2)], -.44, .40, 'y', lod=2)
        if L == 0:
            with g.at(frame((.957, 0, gz), (1, 0, 0))): g.row((-.36, -.08), (-.36, .08), 3); g.row((.40, -.08), (.40, .08), 3)
        if v.mark in ('E', 'F'):                                # the crew's things ride in a bin behind the turret
            t.convex([(-.88, s * .52, z(h)) for s in (1, -1) for h in (.10, .50)] + [(-1.42, s * .50, z(h)) for s in (1, -1) for h in (.12, .50)] + [(-1.52, s * .30, z(h)) for s in (1, -1) for h in (.12, .50)], lod=2)
    b = v.part('barrel', (.80, 0, gz), 'gun', recoil=.35)
    b.lathe([(.26, .115), (.50, .105), (.52, .078), (1.20, .074), (1.21, .062), (1.46, .058), (1.46, .040), (1.40, .036), (1.40, 0)] if L == 0 else [(.26, .11), (.50, .10), (.51, .075), (1.46, .062), (1.46, 0)] if L == 1 else [(.2, .10), (1.46, .062)] if L == 2 else [(.2, .10), (1.46, .07)], v.seg(10), (.56, 0, gz), 'x', ['steel'] * 5 + ['steel', 'gap', 'gap'] if L == 0 else 'steel', 3)
    if L < 2:
        g.tube([(.80, -.24, gz + .01), (1.16, -.24, gz + .01)], .030, 6, 'steel', 0); g.tube([(1.16, -.24, gz + .01), (1.25, -.24, gz + .01)], .013, 5, 'steel', 0)
        with g.at(T(.56 + .325, .22, gz + .02), R('Y', 90)): g.lathe([(0, .030), (.012, .028), (.012, 0)], 8, lod=-1)
    v.place('muzzle', (2.05, 0, gz), (1, 0, 0), 'barrel'); v.place('muzzle_mg', (1.28, -.24, gz + .01), (1, 0, 0), 'gun')
    if L > 1: return
    # Front plate: a vision flap each side of the shield
    a, b = Vector((.80, 0, z(.23))), Vector((.54, 0, z(.49)))
    with t.at(frame((a + b) / 2, normal((a, b)), (0, 0, 1))):
        for x in (-.485, .485):
            with t.at(T(x, 0, 0)): visor(t, .13, .16, .045, slit=True)
        t.rect(.83, .40, w=.02)
    # Sides: a flap in the front half, a door behind it with its own slit, a pistol port at the back
    for s in t.mirror():
        with t.at(plate((.62, .605, z(.10)), (-.03, .95, z(0)), (.42, .58, z(.51)), (.52, .56))): visor(t, .22, .13, .045)
        with t.at(plate((-.03, .95, z(0)), (-.60, .80, z(0)), (-.03, .66, z(.55)), (.50, .50))):
            hatch(t, .46, .46, .022, .05, 'left', port=False)
            with t.at(T(0, .07, .022)): visor(t, .17, .09, .03)
        with t.at(plate((-.60, .80, z(0)), (-.93, .44, z(0)), (-.55, .55, z(.57)), (.5, .5))): t.lathe([(0, .07), (.03, .062), (.035, 0)], v.seg(9), lod=0)
    # Roof: the ventilator and signal ports, joint of the front roof plate, lifting hooks
    with t.at(frame((.22, 0, z(.525)), (-.10, 0, 1), (1, 0, 0))):
        t.line([(-.60, -.12), (.60, -.12)], closed=False); t.row((-.52, .24), (.52, .24), 9, r=.010); t.row((-.60, -.2), (-.55, .2), 5, r=.010); t.row((.60, -.2), (.55, .2), 5, r=.010)
        with t.at(T(-.36, -.02, 0)): t.lathe([(0, .10), (.022, .095), (.022, 0)], v.seg(10), lod=0)
        with t.at(T(.30, -.30, 0)): t.lathe([(0, .06), (.015, .055), (.015, 0)], 10, lod=-1)
        with t.at(T(-.30, -.36, 0)): t.lathe([(0, .06), (.015, .055), (.015, 0)], 10, lod=-1)
    for x, y in ((.36, .60), (-.42, .64)):
        for s in (1, -1):
            with t.at(frame((x, s * y, z(.50)), (0, s * .9, .4))): t.lathe([(0, .025), (.05, .02), (.05, .035), (.065, .035), (.065, 0)], 6, lod=-1)
    with t.at(plate((-.93, .44, z(0)), (-1.00, 0, z(0)), (-.80, .36, z(.575)), (.5, .24))): t.cross(.25, z=.020, of=1939)
    n = outward((.62, .605, z(.10)), (-.03, .95, z(0)), (.42, .58, z(.51)))
    for a, s in (('d', 1), ('e', -1)): v.place(f'number_{a}_18_0', (.20, s * .790, z(.105)), (n.x, s * n.y, n.z), 'turret')                   # on the turret: some regiments only (memory)
    v.place('hatch_commander', (-.57, 0, z(.912)), (1, 0, 0), 'turret')


def build(v, extra=0):
    gear_4(v, 11 if extra or v.mark else 12); hull(v); turret(v); h = v.part('hull')
    if extra: stowage(h, T(-1.72, 0, ROOF), 1.9, .95, extra)


KINDS = {'Pz4D': (lambda v: build(v.of('D')), 'german1939', (1, 1, 1)), 'Pz4D.1': (lambda v: build(v.of('D'), 2), 'german1939', (4, 1, 1)), 'Pz4E': (lambda v: build(v.of('E')), 'german1940', (2, 5, 1)), 'Pz4F': (lambda v: build(v.of('F')), 'german1940', (3, 2, 4)),
    'Pz4': (build, 'german1939', (3.1, .7, 0)), 'Pz4.1': (lambda v: build(v, 1), 'german1939', (7.2, 4.1, .4)), 'Pz4.2': (lambda v: build(v, 2), 'german1939', (12.4, 1.8, .7))}
