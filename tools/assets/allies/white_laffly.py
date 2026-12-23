"""White-Laffly (Laffly 50 AM), the armoured body of the White cars of 1918 on a new chassis of 1932, the usual armoured car of the French cavalry in 1936. Run: tools/assets/blender tools/assets/allies/white_laffly.py

length 5.4, width 2.3, height 2.48; wheelbase 3.90, track 1.76 before and 1.81 behind; twin tyres behind       fr.wikipedia (Laffly 50 AM)
shape and places by eye after photographs on Commons: a troop of the 11th Chasseurs about 1938, a Laffly in Algiers or Tunis in 1943, the White cars at Metz in December 1918; +-8 cm, behind the turret guessed (no picture of the stern)
The turret looks both ways: the 37 mm gun at one end, the 8 mm Hotchkiss at the other. Plain dark green; the squadron's card sign and the number are left out.
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from fit import *; from gear import wheels; from wheeled import *; from french import GREEN, cocarde; import mats, sheet

R, XF, XR = .475, 1.93, -1.97


def hull(M):
    m = M.part('hull')
    with m.core(2): m.box(-2.45, 2.30, -.40, .40, .56, .74)
    with m.core(): m.box(-1.95, 1.10, -.80, .80, .60, .72)
    # the bonnet widens to the driver, over him a sloping plate with the wide windows
    with m.of(rivet=.10): casting(m, [[(2.32, .46, .66), (1.00, .64, .70)], [(2.32, .45, 1.32), (1.00, .63, 1.46)], [(2.24, .36, 1.41), (.94, .56, 1.54)]], bottom=True, smooth=False)
    with m.of(rivet=.10): casting(m, [[(1.02, .64, .70), (-.25, .935, .70)], [(1.02, .64, 1.47), (-.25, .935, 1.47)], [(.80, .60, 1.80), (-.25, .925, 1.82)]], bottom=True, smooth=False)
    with m.at((-.48, 0, 0)):
        with m.core(): m.lathe([(.96, .70), (.96, 1.83)], 20, smooth=True)
        m.lathe([(.985, 1.77), (.985, 1.83), (.96, 1.835)], 20, caps=False)
        for z in (.80, 1.72):
            for i in range(10):
                for s in (1, -1): a, b = (math.radians(55 + 8.5 * k) for k in (i, i + 1)); m.rivets((.963 * math.cos(a), s * .963 * math.sin(a), z), (.963 * math.cos(b), s * .963 * math.sin(b), z), (math.cos(a), s * math.sin(a), 0), .08, .035)
    with m.of(rivet=.10): casting(m, [[(-1.10, .86, .72), (-2.56, .74, .74)], [(-1.10, .85, 1.30), (-2.52, .72, 1.26)]], bottom=True, smooth=False)
    m.mark('body')
    with m.frame((2.325, 0, .99), (0, 1, 0), (1, 0, 0)):                    # the shutters before the radiator; y runs up
        with m.core(2): m.box(-.44, .44, -.33, .36, 0, .05, False, .01)
        with m.at((0, 0, .05)): m.grille(-.36, .36, -.27, .30, 6, 0, .045, False)
    with m.both():
        with m.frame((1.62, .545, 1.02), (-1.32, .18, 0), (.18, 1.32, 0)): m.grille(-.30, .24, -.20, .20, 7, .004, .025); m.panel(-.42, -.34, -.24, .24, .012); m.panel(.30, .40, -.24, .24, .012)
        with m.frame((1.58, .24, 1.478), (-1.30, 0, .13), (.13, 0, 1.30)): m.panel(-.52, .50, -.20, .18, .016); m.handle(.0, .10); m.hinge(-.3, -.2, .12); m.hinge(.3, -.2, .12)
        with m.frame((.50, .764, 1.14), (-1.27, .295, 0), (.295, 1.27, 0)): m.panel(-.30, .34, -.36, .30, .02); m.hinge(.34, -.2, .12, .014, 90); m.hinge(.34, .18, .12, .014, 90); m.handle(-.2, 0, .12, rz=90)
        with m.frame((.44, .742, 1.64), (-1.05, .32, 0), (.32, 1.05, .2)): m.box(-.13, .13, -.06, .06, 0, .03, False, .01)
    with m.frame((.915, 0, 1.635), (0, 1, 0), (.33, 0, .22)):               # the windows: open slots with their flaps turned up
        with m.of('dark'): m.poly([(-.50, -.115, .006), (.50, -.115, .006), (.50, .095, .006), (-.50, .095, .006)])
        m.box(-.025, .025, -.12, .10, 0, .02, False)
        for y in (-.26, .26): m.box(y - .235, y + .235, .085, .11, .0, .16, True, .004)
        m.box(-.54, .54, -.145, -.115, 0, .025, False)
    m.mark('front')
    with m.frame((-1.86, 0, 1.280), (1, 0, .028), (-.028, 0, 1)):                                           # lids and lockers on the tail
        m.panel(-.52, .20, -.60, -.04, .02); m.panel(-.52, .20, .04, .60, .02); m.handle(-.3, -.3); m.handle(-.3, .3)
    with m.both():
        with m.at((-1.42, .98, 1.02)): box(m, -.26, .16, -.13, .13, .28, 1)
    with m.frame((-2.545, 0, 1.0), (0, -1, 0), (-1, 0, .04)): m.panel(-.42, .42, -.20, .20, .02); m.hinge(-.3, .2, .12); m.hinge(.3, .2, .12); m.handle(0, -.08)
    with m.both():
        arch(m, XF, R + .02, R + .11, .70, 1.10, 8, 132, 8, .06, [(XF - .50, .72)]); arch(m, XR, R + .02, R + .12, .72, 1.15, 12, 168, 8, .06, None)
        with m.core(2): m.box(-1.36, 1.40, .74, 1.08, .58, .62)
        for x, y in ((XF, .78), (XR, .60)):
            with m.at((x, 0, R)): m.cyl(.055, .20, y, 7, 'y')
        with m.fine(): m.tube([(1.95, .50, .80), (1.98, .80, 1.05)], .016, 4)
    with m.core(2): m.box(2.62, 2.70, -.98, .98, .60, .74, True, .01)
    with m.fine():
        for y in (.34, -.34): m.box(2.28, 2.64, y - .03, y + .03, .60, .68)
    for y in (.60, -.60): headlamp(m, 2.32, y, 1.24, .115, (2.22, y * .72, 1.06))
    with m.at((.45, 1.0, .63)): tarp(m, 0, 0, .95, .13); 
    with m.at((-.35, .95, .63)): can(m, .32, .14, .42)
    with m.at((.55, -1.0, .63)): box(m, -.36, .36, -.12, .12, .24, 2)
    with m.at((-.30, -1.02, .63)): m.crowbar(.0, 0, 1.0); m.shovel(.1, -.05, .9)
    pipe(m, [(.6, -.60, .50), (-1.3, -.62, .48), (-2.60, -.66, .50)], .032, 6)
    m.mark('fittings')


def turret(M):
    cx, zb = -.48, 1.845; zr = 2.44; t = M.part('turret', (cx, 0, zb), 'hull')
    low = [(.86, .36), (.60, .80), (-.60, .80), (-.86, .36)]; high = [(.50, .28), (.38, .56), (-.38, .56), (-.50, .28)]
    with t.at((cx, 0, 0)):
        t.lathe([(.78, 1.81), (.78, 1.86)], 18, caps=False)
        with t.core(), t.of(rivet=.09): t.loft([plan(low, zb), plan(low, zb + .16), plan(high, zr - .01), plan(high, zr, .97)], (True, True), False)
        for k, (p, q) in enumerate(zip(low, low[1:])):
            for s in (1, -1): n = V((p[0] + q[0], (p[1] + q[1]) * (1.6 if k == 1 else .8), 0)); t.rivets((p[0], s * p[1], zb + .13), (q[0], s * q[1], zb + .13), (n.x, s * n.y, 0), .09, .035)
        for s in (1, -1):
            with t.frame((0, s * .69, zb + .37), (1, 0, 0), (0, .43, .24) if s > 0 else (0, -.43, .24)): t.panel(-.26, .26, -.15, .15, .018); t.box(-.16, .16, -.03, .05, .018, .045, False, .01); t.hinge(-.18, .16 * s, .1); t.hinge(.18, .16 * s, .1)
            for x in (.62, -.62):
                with t.frame((x, s * .50, zb + .33), (-.44 * (1 if x > 0 else -1), .24 * s, 0) if s * x > 0 else (.44 * (1 if x > 0 else -1), -.24 * s, 0), (.30 * (1 if x > 0 else -1), .30 * s, .26)): t.box(-.10, .10, -.035, .035, 0, .03, False, .01)
        with t.at((0, 0, zr)):
            o = [(-.34, -.36), (.34, -.36), (.34, .36), (-.34, .36)]; opening(t, [(x * .94, y * .94) for x, y in o], .004)
            lid(t, [(-.34, .0), (.34, .0), (.34, .37), (-.34, .37)], .38, -105, .02, axis='x'); lid(t, [(-.34, -.37), (.34, -.37), (.34, .0), (-.34, .0)], -.38, 105, .02, axis='x')
        with t.frame((-.70, 0, zb + .34), (0, -1, 0), (-1, 0, .85)):
            with t.core(2): t.lathe([(.14, -.03), (.14, .04), (.09, .08), (0, .085)], 10)
        with t.at((-.74, 0, zb + .34), rz=180), t.of('steel'):                # the Hotchkiss at the other end
            t.lathe([(.024, .02), (.024, .46), (.034, .47), (.034, .52)], 7, 'x'); t.lathe([(.05, .04), (.05, .16)], 8, 'x')
    tx, tz = cx + .66, zb + .33; g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, 0, tz)), g.core(2):
        with g.at((0, 0, 0), ry=-10): g.lathe([(.19, -.02), (.19, .06), (.13, .13), (.055, .15)], 12, 'x', caps=False)
    b = M.part('barrel', (tx, 0, tz), 'gun', recoil=.18)
    with b.at((tx, 0, tz)): barrel(b, [(.08, .052), (.36, .050), (.37, .036), (.74, .030), (.745, .036), (.78, .036)], .0185, 9)
    M.place('muzzle', (tx + .78, 0, tz), 'gun'); M.place('muzzle_mg', (tx + .78, 0, tz), 'gun'); M.place('hatch_commander', (cx, 0, zr), 'turret')


def make():
    M = Model('WhiteLaffly', mats.common({'paint': mats.paint(tuple(.86 * c for c in GREEN), wear=.4, dust=.5, mud_top=.7)})); hull(M)
    wheels(M, lambda q: tyre(q, R, .20, .56, 18, disc='flat', bolts=8), [(1, XF, R)], .88); wheels(M, lambda q: tyre(q, R, .19, .56, 18, dual=True, disc='deep', bolts=8), [(2, XR, R)], .90)
    turret(M); M.place('exhaust', (-2.60, -.66, .50), turn=math.pi); M.place('hitch', (-2.5, 0, .66), turn=math.pi); M.place('smoke', (1.6, 0, 1.45)); return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 5.4)
