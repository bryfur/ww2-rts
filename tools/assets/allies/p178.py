"""Panhard 178 (AMD 35), armoured car. Run: tools/assets/blender tools/assets/allies/p178.py

length 4.79 with the gun, width 2.01, height 2.31                    en.wikipedia (Panhard 178)
riveted plates; turret APX 3 with the 25 mm SA 35                    the same
no drawing was at hand: shape after photographs of the car at Saumur (landmarkscout.com) and of a captured one on rails (Bundesarchiv
101I-639-4252-20A); wheelbase 3.12 and tyres of 1.0 m are from memory; heights and places are scaled by the measures above, +-8 cm
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from fit import *; from french import *; from wheeled import *; import mats, sheet

XF, XR, R = 1.46, -1.62, .495


def hull(M):
    m = M.part('hull'); w = .52
    # lower body between the wheels, wide in the middle
    low = [(-2.12, .62), (-1.95, .48), (1.75, .46), (2.12, .66), (2.18, .98), (.98, 1.38), (-1.0, 1.42), (-2.22, 1.10)]
    with m.core(): m.shell(low, w, {2: .08, 3: .075, 7: .08})
    # bonnet: narrow at the bow, wide at the driver's plate
    with m.core():
        with m.of(rivet=.075): m.quad((2.185, -.52, .985), (2.185, .52, .985), (1.02, .66, 1.385), (1.02, -.66, 1.385))
        with m.both():
            m.poly([(2.185, .52, .985), (2.18, .52, .85), (1.0, .66, 1.0), (1.02, .66, 1.385)])
            # sides of the fighting compartment
            with m.of(rivet=.08):
                m.quad((.72, .80, .60), (-.78, .80, .60), (-.78, .83, 1.36), (.72, .83, 1.36))
                m.quad((.72, .83, 1.36), (-.78, .83, 1.36), (-.72, .72, 1.63), (.62, .72, 1.63))
            m.quad((1.02, .66, 1.36), (.72, .83, 1.36), (.62, .72, 1.63), (.80, .55, 1.63)); m.quad((1.0, .60, .60), (.72, .80, .60), (.72, .83, 1.36), (1.02, .66, 1.36))
            m.quad((-.78, .83, 1.36), (-1.0, .62, 1.36), (-.92, .56, 1.60), (-.72, .72, 1.63)); m.quad((-.78, .80, .60), (-1.0, .52, .60), (-1.0, .62, 1.36), (-.78, .83, 1.36))
        with m.of(rivet=.075): m.quad((1.02, -.66, 1.36), (1.02, .66, 1.36), (.80, .55, 1.63), (.80, -.55, 1.63))
        m.poly([(.80, -.55, 1.63), (.80, .55, 1.63), (.62, .72, 1.63), (-.72, .72, 1.63), (-.92, .56, 1.60), (-.92, -.56, 1.60), (-.72, -.72, 1.63), (.62, -.72, 1.63)])
        # engine room, sloping to the rear
        m.quad((-.92, -.56, 1.60), (-.92, .56, 1.60), (-2.20, .54, 1.30), (-2.20, -.54, 1.30))
        with m.of(rivet=.075): m.quad((-2.20, -.54, 1.30), (-2.20, .54, 1.30), (-2.26, .54, .86), (-2.26, -.54, .86))
        with m.both(), m.of(rivet=.08): m.quad((-.92, .56, 1.60), (-1.0, .62, .95), (-2.26, .54, .86), (-2.20, .54, 1.30))
        m.quad((-2.26, .54, .86), (-2.12, .54, .62), (-2.12, -.54, .62), (-2.26, -.54, .86))
        with m.both(): m.poly([(.72, .80, .60), (1.0, .60, .60), (1.0, 0, .60), (-1.0, 0, .60), (-1.0, .52, .60), (-.78, .80, .60)], flip=False)
    m.mark('body')
    # bow plate, driver's flap
    with m.frame((2.165, 0, .84), (0, 1, 0), (1, 0, .10)):             # y runs up
        with m.of('white'), m.drawn(): m.poly([(x, y, .012) for x, y in ((-.30, -.03), (.06, -.03), (.06, .07), (-.30, .07))])
        for y in (-.36, .36): m.box(y - .05, y + .05, -.24, -.14, 0, .05, False); 
    for y in (.36, -.36): shackle(m, y, .60, 2.12)
    with m.frame((.91, .0, 1.495), (0, 1, 0), (.27, 0, .22)):
        m.box(-.30, .34, -.12, .13, 0, .045, False, .015); m.box(-.16, .20, -.02, .05, .04, .075, False, .015)
        with m.of('dark'), m.drawn(): m.box(-.10, .14, .005, .022, .075, .079)
        for x in (-.18, .22): m.hinge(x, .15, .10, .016)
    with m.frame((1.60, 0, 1.186), (-1.165, 0, .40), (.40, 0, 1.165)):   # on the bonnet; x up it, y to the right
        with m.at((-.05, .02, 0)): cocarde(m, .15)
        with m.of(rivet=.07): m.panel(.20, .56, -.42, .42, .014)
        for y in (-.44, .44): m.handle(-.35, y, .10, rz=90)
    with m.both():
        with m.frame((.10, .825, 1.02), (1, 0, 0), (0, 1, -.03)):       # doors: left one opens forward, right one backward; y runs down
            with m.of(rivet=.075): m.panel(-.32, .36, -.33, .40, .02)
            m.handle(-.24, 0, rz=90)
            for y in (-.22, .28): m.hinge(.36, y, .12, .018, 90)
            m.box(-.06, .14, -.20, -.13, .015, .045, False, .01)
        with m.frame((.87, .745, 1.50), (.30, -.17, 0), (.35, .55, .35)): m.box(-.09, .09, -.06, .06, 0, .035, False, .012)
        # mudguards: faceted, wide over the front wheels
        front = [(2.30, .74), (2.18, .93), (1.90, 1.06), (1.10, 1.075), (.82, .92), (.74, .66)]
        for (x0, z0), (x1, z1) in zip(front, front[1:]):
            with m.core(): m.quad((x1, .50, z1 + (.0 if x1 < 1 else .03)), (x0, .50, z0 + .03), (x0, .97, z0), (x1, .97, z1)); m.quad((x1, .97, z1), (x0, .97, z0), (x0, 1.005, z0 - .10), (x1, 1.005, z1 - .10))
            m.quad((x0, .50, z0 + .015), (x1, .50, z1 + .0), (x1, .96, z1 - .015), (x0, .96, z0 - .015))
        with m.core(2): m.poly([(2.18, .50, .98), (2.30, .50, .78), (2.30, .97, .747), (2.18, .97, .938)])
        rear = [(-.98, .72), (-1.06, .95), (-1.26, 1.085), (-2.00, 1.085), (-2.22, .92), (-2.30, .70)]
        for (x0, z0), (x1, z1) in zip(rear, rear[1:]):
            with m.core(): m.quad((x1, .50, z1), (x0, .50, z0), (x0, .97, z0), (x1, .97, z1)); m.quad((x1, .97, z1), (x0, .97, z0), (x0, 1.0, z0 - .08), (x1, 1.0, z1 - .08))
            m.quad((x0, .50, z0 - .012), (x1, .50, z1 - .012), (x1, .96, z1 - .012), (x0, .96, z0 - .012))
        with m.at((-.12, .90, .60)): m.box(-.64, .84, -.09, .07, 0, .10)   # the long box under the door
        for x in (XF, XR): 
            with m.at((x, 0, R)): m.cyl(.055, .45, .82, 7, 'y'); m.cyl(.14, .66, .78, 9, 'y')
    headlamp(m, 2.02, .78, 1.20, .095, (1.98, .78, 1.06)); headlamp(m, 2.02, -.78, 1.20, .095, (1.98, -.78, 1.06))
    m.mark('guards')
    with m.frame((-1.55, 0, 1.452), (-1.28, 0, -.30), (-.30, 0, 1.28)):  # engine covers; x to the rear, y to the right
        for s in (1, -1): m.box(-.50, .30, *sorted((s * .04, s * .48)), -.01, .02, False, .01)
        with m.at((0, 0, .02)): m.grille(-.44, -.06, .10, .42, 7, 0, .02); m.grille(-.44, -.06, -.42, -.10, 7, 0, .02)
        for y in (.26, -.26): m.handle(.14, y); m.hinge(.30, y, .10, .014, 90)
        m.box(.40, .60, -.46, .46, -.01, .05, False, .02)
    with m.frame((-2.24, 0, 1.08), (0, -1, 0), (-1, 0, .1)): m.grille(-.34, .34, -.12, .12, 6, 0, .025, across=False); m.box(-.05, .05, -.40, -.28, 0, .10, False)
    pipe(m, [(-1.95, -.62, .60), (-2.20, -.70, .58), (-2.38, -.70, .57)], .04, 7)
    with m.at((-1.62, .74, 1.088)): box(m, -.32, .32, -.17, .17, .17, 2)
    with m.at((-1.62, -.74, 1.088)): box(m, -.32, .06, -.17, .17, .20, 2)
    with m.at((-1.44, -.74, 1.088), rz=90): can(m, .32, .14, .30); 
    with m.at((-1.28, -.74, 1.088), rz=90): can(m, .32, .14, .30)
    tarp(m, -2.06, 0, .92, .085, 'y', z=1.345)
    rope(m, [(1.9, -.72, 1.10), (1.4, -.90, 1.10), (1.12, -.74, 1.10), (1.4, -.62, 1.10), (1.85, -.66, 1.10)], .014)
    m.mark('rear')


def turret(M, cx=-.05, zb=1.65, zr=2.245, gun47_=False):
    """APX 3 with the 25 mm gun, or the very similar APX 2 of the AMC 35 with the 47"""
    t = M.part('turret', (cx, 0, zb), 'hull')
    low = [(.74, .36), (.40, .66), (-.40, .66), (-.86, .34)]; up = [(.50, .27), (.24, .46), (-.30, .46), (-.60, .24)]
    with t.at((cx, 0, 0)):
        t.lathe([(.64, zb - .04), (.64, zb + .02)], 18, caps=False)
        with t.core():
            i, j = t.add(plan(low, zb)), t.add(plan(up, zr))
            for k in range(8):
                with t.of(rivet=.075): t.face([i[k], i[(k + 1) % 8], j[(k + 1) % 8], j[k]])
            for a, b, c, d in ((0, 1, 6, 7), (1, 2, 5, 6), (2, 3, 4, 5)): t.face([j[a], j[b], j[c], j[d]])
        with t.core(2): t.prism([(.30, zb + .04), (.80, zb + .04), (.78, zb + .34), (.55, zr - .10), (.30, zr - .06)], -.30, .30)       # the front, bulging for the guns
        with t.at((0, 0, zr)):
            with t.of(rivet=.07): t.panel(-.42, .02, .04, .40, .02)
            t.handle(-.2, .22)
            for x in (-.32, -.08): t.hinge(x, .41, .1, .014)
            opening(t, circle(.18, 12, -.16, -.20))                     # the commander's lid stands open
            lid(t, circle(.19, 12, -.16, -.20), -.35, -78, .025)
            with t.at((.20, .24, 0)): periscope(t, .09, .06)
            with t.at((.20, -.24, 0)): periscope(t, .09, .06)
        for s in (1, -1):
            nr = (0, s * .59, .20)
            with t.frame((.0, s * .565, zb + .29), (1, 0, 0), nr):
                t.box(-.12, .12, -.04, .04, 0, .035, False, .012)
                with t.of('dark'), t.drawn(): t.box(-.08, .08, -.008, .010, .035, .039)
            with t.frame((.45, s * .465, zb + .30), (.33, -s * .30, 0), (.29, s * .33, .20)): t.disc(.045, .03, 8)
            with t.frame((-.52, s * .44, zb + .30), (-.44, -s * .30, 0), (-.30, s * .45, .22)): t.panel(-.12, .12, -.14, .14, .015); t.handle(0, 0, .10)
    tx, tz = cx + .62, zb + .28; gy = .13
    g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, 0, tz)):
        shields(g, -gy, gy, r=.235, w=.24, a0=-20, a1=150)
    b = M.part('barrel', (tx, -gy, tz), 'gun', recoil=.2)
    with b.at((tx, -gy, tz)):
        if gun47_: gun47(b)
        else: barrel(b, [(.28, .055), (.55, .050), (.56, .034), (1.30, .024), (1.31, .038), (1.42, .038)], .0125, 9)
    M.place('muzzle', (tx + (1.13 if gun47_ else 1.42), -gy, tz), 'gun'); M.place('muzzle_mg', (tx + .5, gy, tz), 'gun'); M.place('hatch_commander', (cx - .16, -.20, zr + .03), 'turret')


def make():
    M = Model('P178', mats.common({'paint': three_tone(15.0, .95, mud_top=.7)}))
    hull(M)
    wheels_(M)
    turret(M)
    M.place('exhaust', (-2.38, -.70, .57), turn=math.pi); M.place('hitch', (-2.3, 0, .7), turn=math.pi); M.place('smoke', (-1.6, 0, 1.5))
    return M


def wheels_(M):
    from gear import wheels
    wheels(M, lambda m: tyre(m, R, .23, .56, 18), [(1, XF, R), (2, XR, R)], .855)


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 4.8)
