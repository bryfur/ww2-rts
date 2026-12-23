"""Light tanks Mk II and Mk V, the Mk VI's forerunners, with which the British battalions of 1936 trained. Run: tools/assets/blender tools/assets/allies/light_mk.py MkII|MkV

Mk II: length 3.58, width 1.91, height 2.01                                   tanks-encyclopedia.com by way of a search result
Mk V:  length 3.91 (12 ft 10 in), width 2.06, height 2.21                      en.wikipedia (Light tanks of the United Kingdom); the hull is that of our Mk VI, which followed it
shape and places by eye after photographs on Commons: the Imperial War Museum's of a Mk II (KID 226), a Mk III (KID 333) and a Mk IV (KID 329), two of the Mk IIA at Bovington, one of a Mk V of the 9th Lancers; +-6 cm.
Plain dark green, as before the bands of 1939; the tone is ours. No regiment's badge.
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from british import *; import mats, sheet, mk6

GREEN = (.225, .275, .185)
Y, W2 = .80, [.92, .32, -.30, -.90]


def bogies(m, pairs, dy=0.0):
    """Horstmann's: two arms from a pivot, a coil spring lying between them (after mk6.hull); inside m.both()"""
    with m.at((0, dy, 0)):
        for a, b in pairs:
            p = (a + b) / 2 - .03
            with m.at((p, 0, .37)): m.lathe([(.065, .70), (.065, .99), (.04, 1.0), (0, 1.0)], 8, 'y', caps=False)
            m.prism([(a - .06, .25), (a + .06, .27), (a + .03, .34), (p + .05, .41), (p + .04, .31)], .955, .985, (False, True)); m.prism([(b - .05, .24), (b + .06, .27), (p + .02, .55), (p - .06, .58)], .955, .985, (False, True)); m.prism([(p - .05, .20), (p + .03, .20), (p + .04, .36), (p - .04, .36)], .955, .985, (False, True))
            A, B = V((a - .02, .97, .38)), V((p - .02, .97, .55)); k = 6
            with m.of('steel'): m.tube([A.lerp(B, i / (2 * k)) for i in range(2 * k + 1)], [.035 if i % 2 else .024 for i in range(2 * k + 1)], 5)


def road(q):
    with q.of('rubber'): q.lathe([(.235, -.06), (.24, -.045), (.24, .045), (.235, .06), (.185, .06)], 15, 'y', caps=False)
    ring(q, .165, .187, -.02, .055, 14); spokes(q, .04, .17, .01, .04, 6, .05, .04, back=True); q.lathe([(.05, -.05), (.05, .07), (0, .07)], 8, 'y', caps=False)


def nozzle(g, y, r=.062, length=.50):
    """a Vickers in its armoured jacket with the flared mouth"""
    with g.at((0, y, 0)):
        with g.core(2): g.lathe([(r, 0), (r, length * .72), (r * 1.25, length * .80), (r * 1.25, length)], 10, 'x', caps=False)
        g.lathe([(r * 1.25, length), (r * .85, length + .004), (r * .8, length - .12)], 10, 'x', caps=False)
        with g.of('dark'), g.fine(): g.lathe([(r * .8, length - .12), (0, length - .119)], 8, 'x', caps=False)


def hull2(M):
    m = M.part('hull'); w = .66
    with m.core(): m.shell([(-1.52, .46), (1.34, .36), (1.62, .50), (1.64, .80), (-1.58, .93), (-1.62, .80)], w, {1: .09, 2: .09, 5: .10})
    m.rivets((-1.4, w, .84), (1.5, w, .78), (0, 1, 0), .11); m.rivets((-1.4, -w, .84), (1.5, -w, .78), (0, -1, 0), .11)
    m.mark('belly')
    # the fighting chamber: an upright band, then slopes all round
    A = [(.76, .42, .82), (.46, .84, .86), (-1.24, .84, .92), (-1.46, .50, .92)]; B = [(.60, .41, 1.02), (.36, .83, 1.10), (-1.22, .83, 1.10), (-1.42, .50, 1.08)]; C = [(.20, .36, 1.365), (.08, .53, 1.365), (-1.00, .55, 1.365), (-1.16, .38, 1.34)]
    with m.of(rivet=.09): casting(m, [A, B, C], smooth=False)
    with m.both():
        n = V((0, .27, .30)); m.rivets((.30, .835, 1.075), (-1.18, .835, 1.075), (0, 1, 0), .09, .035); m.rivets((.26, .815, 1.125), (-1.16, .815, 1.125), (0, .27, .30), .09, .035); m.rivets((.05, .56, 1.345), (-.98, .575, 1.345), (0, .27, .30), .09, .035)
        m.rivets((.56, .46, 1.05), (.20, .40, 1.34), (.6, .3, .6), .08, .035)
        with m.frame((-.45, .69, 1.235), (1, 0, 0), (0, .27, .29)): m.panel(-.26, .26, -.12, .12, .015); m.handle(0, .03)
    with m.both(): m.poly([(1.62, .652, .79), (1.62, .652, .90), (1.42, .652, .93), (-1.40, .652, .93), (-1.40, .652, .88), (.7, .652, .82)]); m.poly([(1.62, .652, .79), (1.62, .652, .90), (1.42, .652, .93), (-1.40, .652, .93), (-1.40, .652, .88), (.7, .652, .82)], flip=True)
    m.mark('chamber')
    with m.frame((.40, .0, 1.195), (0, 1, 0), (.345, 0, .40)):              # the driver's plate with its flap; y runs up
        m.panel(-.26, .26, -.17, .17, .02); m.box(-.14, .14, -.02, .08, .02, .06, False, .012); m.hinge(-.16, .18, .1); m.hinge(.16, .18, .1)
        with m.of('dark'), m.drawn(): m.box(-.10, .10, .02, .045, .06, .064)
    with m.frame((1.12, 0, .823), (-1, 0, .040), (.040, 0, 1)):             # the flat bow: covers of the gears
        m.panel(-.40, .22, -.52, -.03, .016); m.panel(-.40, .22, .03, .52, .016)
        for y in (-.4, -.15, .15, .4): m.hinge(-.40, y, .08, .012, 90)
        m.handle(.0, -.28); m.handle(.0, .28); m.box(-.10, .10, -.36, -.18, .016, .04, False, .01)
    for y in (.52, -.52): shackle(m, y, .64, 1.63)
    with m.frame((-1.60, 0, .865), (0, -1, 0), (-1, 0, .3)): m.panel(-.5, .5, -.05, .05, .02)
    m.mark('front')
    line = [(1.80, .58), (1.78, .74), (1.66, .86), (1.42, .925), (-1.30, .925), (-1.58, .85), (-1.74, .66)]
    with m.both(): fender(m, line, .64, .955, lip=.03)
    for y in (.80, -.80): headlamp(m, 1.36, y, 1.10, .085, (1.32, y, .93))
    with m.at((-.55, -.90, 1.04)), m.of('rust'): m.lathe([(.04, -.62), (.078, -.56), (.078, .50), (.04, .58)], 10, 'x')
    pipe(m, [(.02, -.90, 1.04), (.16, -.86, 1.02), (.26, -.80, .99)], .032, 6, False); pipe(m, [(-1.15, -.90, 1.04), (-1.52, -.88, 1.02)], .030, 6)
    with m.at((-.95, .895, .93)): box(m, -.34, .30, -.055, .055, .12, 1)
    with m.at((.80, .80, .93)): m.shovel(0, .05, .8); m.axe(.02, -.08, .65)
    with m.at((.85, -.80, .93)): m.crowbar(0, 0, .9)
    tarp(m, -1.30, .0, .85, .07, 'y', z=1.23)
    rope(m, [(1.5, .3, .83), (1.15, .5, .86), (.85, .45, .86), (.72, .2, .87)], .013)
    m.mark('fittings')
    with m.both():
        with m.at((1.38, 0, .58)): m.cyl(.13, .64, .71, 8, 'y')
        for x in (.45, -.55):
            with m.at((x, 0, .72)): m.cyl(.035, .64, .76, 6, 'y')
        with m.at((-1.40, 0, .46)): m.cyl(.05, .64, .76, 6, 'y')
        bogies(m, ((W2[0], W2[1]), (W2[2], W2[3])), -.045)
    m.mark('gear')


def turret2(M):
    cx, zb, zr = -.38, 1.43, 1.96; t = M.part('turret', (cx, 0, zb), 'hull')
    low = [(.52, .30), (.42, .46), (-.76, .54), (-.80, .48)]; high = [(.33, .26), (.28, .34), (-.48, .36), (-.51, .32)]
    side = lambda x, k: (x, (.46 + (.42 - x) * .068) * (1 - k) + (.34 + (.28 - x) * .026) * k, zb + (zr - zb) * k)
    with t.at((cx, 0, 0)):
        t.lathe([(.44, 1.35), (.44, 1.45)], 16, caps=False)
        with t.core(), t.of(rivet=.08): t.loft([plan(low, zb), plan(high, zr - .01), plan(high, zr, .97)], (True, True), False)
        for s in (1, -1):
            q = lambda x, k: (side(x, k)[0], s * side(x, k)[1], side(x, k)[2])
            t.rivets(q(.34, .07), q(-.70, .07), (0, s, .3), .09, .035); t.rivets(q(.24, .93), q(-.46, .93), (0, s, .3), .09, .035)
            with t.frame(q(-.14, .80), (1, 0, 0), (0, s, .3)): t.box(-.28, .28, -.045, .045, 0, .055, False, .012)       # the pistol port's ledge
            with t.frame(q(.05, .45), (1, 0, 0), (0, s, .3)): t.disc(.055, .03, 8); t.disc(.028, .05, 7)
        with t.frame((-.665, 0, 1.70), (0, -1, 0), (-1, 0, .55)): t.panel(-.28, .28, -.17, .17, .015); t.handle(0, 0, .14)
        with t.frame((.45, .20, 1.78), (0, 1, 0), (1, 0, .36)):             # the gunner's window
            t.box(-.07, .07, -.05, .05, 0, .03, False, .008)
            with t.of('dark'), t.drawn(): t.box(-.05, .05, -.012, .012, .03, .034)
        with t.at((-.12, 0, zr)):                                           # the hatch: two leaves
            o = [(-.22, -.25), (.24, -.25), (.24, .25), (-.22, .25)]; opening(t, o, .004)
            lid(t, [(-.22, .0), (.24, .0), (.24, .26), (-.22, .26)], .26, -115, .02, axis='x'); lid(t, [(-.22, -.26), (.24, -.26), (.24, .0), (-.22, .0)], -.26, 115, .02, axis='x')
        for x, y in ((.24, .14), (.20, -.20)):
            with t.at((x, y, zr)): t.lathe([(.025, 0), (.022, .09), (.03, .10), (.026, .15), (0, .155)], 7)
    tx, tz = cx + .43, 1.70; g = M.part('gun', (tx, -.08, tz), 'turret')
    with g.at((tx, -.08, tz)):
        with g.core(2): g.lathe([(.15, -.02), (.15, .07), (.12, .11), (.06, .13)], 12, 'x', caps=False)
        with g.at((.08, 0, 0), ry=-2): nozzle(g, 0, .062, .50)
        g.box(.10, .36, -.07, .07, -.15, -.055, True, .01); g.far_tube((.10, 0, 0), (.58, 0, 0), .08, .07)
    M.place('muzzle', (tx + .60, -.08, tz), 'gun'); M.place('muzzle_mg', (tx + .60, -.08, tz), 'gun'); M.place('hatch_commander', (cx - .12, 0, zr), 'turret')


def turret5(M):
    """the three-man tank's: six-sided and short, a round cupola at the back, the 12.7 mm and the 7.7 mm Vickers side by side"""
    cx, zb, zr = -.40, 1.42, 1.95; t = M.part('turret', (cx, 0, zb), 'hull')
    low = [(.60, .32), (.34, .60), (-.10, .70), (-.52, .60), (-.70, .36)]; high = [(.30, .28), (.18, .44), (-.10, .52), (-.40, .45), (-.52, .27)]
    with t.at((cx, 0, 0)):
        t.lathe([(.66, 1.385), (.66, 1.44)], 18, caps=False)
        with t.core(), t.of(rivet=.08): t.loft([plan(low, zb), plan(high, zr - .01), plan(high, zr, .97)], (True, True), False)
        with t.at((.40, -.02, 1.75)), t.core(2): t.box(-.24, .06, -.30, .30, -.16, .15, True, .0); t.lathe([(0, -.31), (.16, -.305), (.18, -.28), (.18, .28), (.16, .305), (0, .31)], 9, 'y', a0=math.radians(10), a1=math.radians(175))
        with t.at((-.14, -.10, zr)):
            with t.core(2): t.lathe([(.33, -.01), (.32, .02), (.30, .24)], 14, caps=False)
            t.lathe([(.30, .24), (.25, .242)], 14, caps=False); o = circle(.27, 14, a0=TAU / 28, a1=TAU + TAU / 28); opening(t, o, .242)
            with t.at((0, 0, .242)): lid(t, [p for p in o if p[0] > -.01], .28, 100, .02); lid(t, [p for p in o if p[0] < .01], -.28, -100, .02)
            for a in (0, 90, 180, 270):
                with t.at((0, 0, 0), rz=a), t.frame((.312, 0, .13), (0, 1, 0), (1, 0, .1)):
                    t.box(-.10, .10, -.05, .05, -.012, .02, False, .006)
                    with t.of('glass'), t.drawn(): t.box(-.08, .08, -.03, .03, .02, .024)
        for s in (1, -1):
            with t.frame((-.30, s * .565, 1.66), (1, 0, 0), (-.18 , s, .40)): t.box(-.09, .09, -.03, .03, 0, .03, False, .008)
            with t.at((.26, s * .63, 1.72)): discharger(t)
        with t.at((-.62, .28, 1.80)): t.lathe([(.04, 0), (.04, .14), (.02, .20), (0, .20)], 7)
        with t.of('steel'), t.fine(): t.tube([(-.62, .28, 1.98), (-.62, .28, 3.0)], .005, 3)
    tx, tz = cx + .40, 1.75; g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, -.015, tz)):
        g.box(.155, .205, -.21, .21, -.09, .09, True, 0); nozzle_at = .19
        with g.at((nozzle_at, 0, 0)): nozzle(g, -.10, .066, .52); nozzle(g, .10, .052, .42)
        g.far_tube((.10, 0, 0), (.68, 0, 0), .085, .065)
    M.place('muzzle', (tx + .72, -.115, tz), 'gun'); M.place('muzzle_mg', (tx + .62, .085, tz), 'gun'); M.place('hatch_commander', (cx - .14, -.10, zr + .24), 'turret')


def make(kind='MkII'):
    five = kind.upper() == 'MKV'; M = Model('LightMkV' if five else 'LightMkII', mats.common({'paint': mats.paint(GREEN, wear=.35, dust=.45, mud_top=.55)}))
    sprocket = lambda q: (idler_or_sprocket(q, .26, .17, .05, .08, .03, 6, 15, tooth=15, tooth_out=.035, plate=True), holes(q, .165, .016, 10, .087))
    if five:
        X = mk6.WHEELS; mk6.hull(M); path = belt([(X[3], .29, .24), (-.09, .67, .14), (1.57, .60, .27)] + [(x, .275, .24) for x in X[:3]]); tracks(M, path, .845, .235, .090, thick=.03, horn=.045)
        wheels(M, road, [(i + 1, x, .28) for i, x in enumerate(X)], .845); wheels(M, lambda q: road_wheel(q, .135, .18, .04, dish=.02, hub=.4, hub_out=.02, n=11), [(5, -.09, .67)], .845); wheels(M, sprocket, [(6, 1.57, .60)], .845); turret5(M)
        M.place('exhaust', (-1.55, -.89, 1.0), turn=math.pi); M.place('hitch', (-1.95, 0, .85), turn=math.pi); M.place('smoke', (1.2, -.35, 1.2)); return M
    hull2(M); path = belt([(-1.40, .46, .22), (-.55, .715, .115), (.45, .715, .115), (1.38, .58, .27)] + [(x, .275, .24) for x in W2])
    tracks(M, path, Y, .235, .090, thick=.03, horn=.045)
    wheels(M, road, [(i + 1, x, .28) for i, x in enumerate(W2)], Y); wheels(M, lambda q: road_wheel(q, .11, .14, .03, dish=.02, hub=.4, hub_out=.02, n=10), [(5, .45, .715), (6, -.55, .715)], Y); wheels(M, sprocket, [(7, 1.38, .58)], Y)
    wheels(M, lambda q: idler_or_sprocket(q, .21, .13, .045, .06, .03, 6, 13), [(8, -1.40, .46)], Y); turret2(M)
    M.place('exhaust', (-1.52, -.88, 1.02), turn=math.pi); M.place('hitch', (-1.62, 0, .7), turn=math.pi); M.place('smoke', (.9, -.3, 1.0)); return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 4.0)
