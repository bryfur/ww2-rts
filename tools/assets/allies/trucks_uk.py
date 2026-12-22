"""British soft-skinned vehicles: Bedford OY 3-ton lorry, Bedford MW 15-cwt truck, Morris C8 'Quad' gun tractor.
Run: tools/assets/blender tools/assets/allies/trucks_uk.py [MW|Quad]

Bedford OY: length 6.22, width 2.18, height 3.09 with the cover          en.wikipedia (Bedford OY); wheelbase 3.99 from memory
Bedford MW: 4.37 x 1.98 x 2.29, wheelbase 2.51, track 1.60 and 1.50, body 1.96 long inside, tyres 9.00-16    rafweb.org (AP 2782A), en.wikipedia;
  as built to 1942: open seats behind two little screens (armyvehicles.dk); shape after photographs of three (en.wikipedia, dday-overlord.com)
Morris C8 Quad: 4.49 x 2.28 x 2.36                                       tanksinworldwar2.com; wheelbase 2.55 from memory
shape: photographs in en.wikipedia (an OY in peace-time colours, an MW of the KRRC in Africa, a Quad on a pontoon bridge); +-8 cm
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import wheels; from fit import *; from british import *; from wheeled import *; from trucks_fr import screen, seat; import mats, sheet


def flat_bonnet(m, x0, x1, w0, w1, zb, z0, z1):
    """the broad, square military bonnet of the W.D. Bedfords: the lamps inside its front, a bar before the radiator"""
    with m.core(2):
        for s in (1, -1): m.poly([(x0, s * w0, zb), (x1, s * w1, zb), (x1, s * w1, z1), (x0, s * w0, z0)], flip=s < 0)
        m.quad((x0, -w0, z0), (x0, w0, z0), (x1, w1, z1), (x1, -w1, z1)); m.quad((x0, -w0, zb), (x0, w0, zb), (x0, w0, z0), (x0, -w0, z0))
    with m.last(): m.hexa([(x0, -w0, zb), (x0, w0, zb), (x1, w1, zb), (x1, -w1, zb)], [(x0, -w0, z0), (x0, w0, z0), (x1, w1, z1), (x1, -w1, z1)], False)
    with m.frame((x0, 0, (zb + z0) / 2), (0, 1, 0), (1, 0, 0)):
        h = (z0 - zb) / 2; m.box(-w0 * .56, w0 * .56, -h * .86, h * .80, 0, .02, False, .008)
        with m.of('steel'): m.poly([(-w0 * .53, -h * .80, .024), (w0 * .53, -h * .80, .024), (w0 * .53, h * .74, .024), (-w0 * .53, h * .74, .024)])
        with m.drawn(), m.of('dark'):
            for i in range(9): z = -h * .72 + h * 1.40 * i / 8; m.poly([(-w0 * .53, z, .028), (w0 * .53, z, .028), (w0 * .53, z + .012, .028), (-w0 * .53, z + .012, .028)])
    for s in (1, -1):
        with m.at((x0 + .02, s * w0 * .78, zb + (z0 - zb) * .60)): m.lamp(.10, .02)
    with m.fine():
        for z in (.35, .72): m.tube([(x0 - .02, -w0 * .60, zb + (z0 - zb) * z), (x0 + .08, -w0 * .56, zb + (z0 - zb) * z), (x0 + .08, w0 * .56, zb + (z0 - zb) * z), (x0 - .02, w0 * .60, zb + (z0 - zb) * z)], .016, 4)
    m.quad((x0 + .0, -.005, z0 + .004), (x0 + .0, .005, z0 + .004), (x1, .005, z1 + .004), (x1, -.005, z1 + .004))
    with m.drawn(), m.of('dark'):
        for s in (1, -1):
            for i in range(4):                                          # four long slits, one above the other
                h = zb + (z0 - zb) * (.42 + .13 * i); P = lambda t: (x0 + (x1 - x0) * t, s * (w0 + (w1 - w0) * t + .005)); (xa, ya), (xb, yb) = P(.38), P(.84)
                m.poly([(xa, ya, h), (xb, yb, h), (xb, yb, h + .022), (xa, ya, h + .022)], flip=s < 0)


def oy(M, up=True):
    m = M.part('hull'); R = .47; XF, XR = 2.10, -1.89
    chassis(m, -2.95, 2.75, .74, [(XF, R), (XR, R)], 1.5)
    flat_bonnet(m, 2.72, 1.62, .66, .72, .80, 1.34, 1.46)
    cab(m, 1.62, .62, .90, .80, 1.50, 2.12, lean=.14); bed(m, -3.10, .50, 1.09, 1.12, .55, 3, posts=4); tilt(m, -3.10, .50, 1.06, 1.67, 3.08, hoops=5, back=False) if up else open_bed(m, -3.10, .50, 1.09, 1.12, .55)
    with m.both():
        arch(m, XF, R + .03, R + .12, .66, 1.08, 8, 150, 7, .06, [(XF - .78, .62)]); m.box(.60, XF - .84, .80, 1.05, .54, .58); m.box(XR - .66, XR - .63, .60, 1.06, .52, 1.0)
    m.box(2.92, 3.0, -.95, .95, .58, .72); m.box(2.70, 2.94, .36, .44, .60, .70); m.box(2.70, 2.94, -.44, -.36, .60, .70)
    if up: crates(m, -1.0, 0, 1.12, [(0, .3, .8, .6, .5, 0), (-1.2, -.2, .7, .6, .5, 4), (-1.6, .5, .6, .5, .4, 0)])
    m.box(-.35, .45, .62, .98, .58, .92); m.box(-.35, .45, -.98, -.62, .58, .92)
    with m.at((-2.75, 0, .74)): hook(m, 1.2)
    with m.frame((3.003, .55, .65), (0, 1, 0), (1, 0, 0)), m.of('white'), m.drawn(): m.poly([(x, y, .004) for x, y in ((-.25, -.05), (.25, -.05), (.25, .05), (-.25, .05))])
    pipe(m, [(.5, -.36, .56), (-2.5, -.38, .56)], .035, 6); rope(m, [(-2.9, -1.12, 1.2), (-2.6, -1.13, .98), (-2.3, -1.12, 1.2)], .014, mat='canvas')
    wheels(M, lambda q: tyre(q, R, .19, .58, 16, disc='dish'), [(1, XF, R)], .84); wheels(M, lambda q: tyre(q, R, .18, .58, 16, dual=True, disc='deep'), [(2, XR, R)], .80)
    M.place('hitch', (-2.85, 0, .74), turn=math.pi); M.place('seat_driver', (1.05, -.4, 1.15)); M.place('smoke', (2.1, 0, 1.5)); M.place('exhaust', (-2.5, -.38, .56), turn=math.pi)


def mw(M, up=True):
    m = M.part('hull'); R = .445; XF, XR = 1.42, -1.09
    chassis(m, -1.95, 2.02, .72, [(XF, R), (XR, R)], 1.45)
    flat_bonnet(m, 2.02, 1.02, .66, .74, .78, 1.28, 1.36)
    with m.core(2):                                                      # open front seats between low sides, then the body
        for s in (1, -1): m.box(.02, 1.02, *sorted((s * .76, s * .72)), .70, 1.02); m.box(1.0, 1.04, *sorted((s * .74, s * .0)), .70, 1.34)
        m.box(.0, 1.02, -.74, .74, .66, .70)
    with m.last(): m.box(-.02, 1.02, -.75, .75, .64, 1.02, False)
    bed(m, -2.13, -.02, .96, .98, .44, 3, posts=3)
    for y in (.38, -.38): seat(m, .40, y, .92)
    with m.at((.80, -.38, 1.26), ry=-60), m.of('black'), m.fine(): m.lathe([(.17, -.01), (.185, .0), (.17, .012), (.155, .0), (.17, -.01)], 12, caps=False); m.tube([(0, 0, 0), (0, 0, -.35)], .015, 4)
    for y in (.36, -.36):                                                # two little folding screens
        with m.of('glass'): m.poly([(1.0, y - .22, 1.40), (1.0, y + .22, 1.40), (.97, y + .22, 1.64), (.97, y - .22, 1.64)]); m.poly([(.998, y + .22, 1.40), (.998, y - .22, 1.40), (.968, y - .22, 1.64), (.968, y + .22, 1.64)])
    with m.both():
        arch(m, XF, R + .03, R + .12, .64, .99, 6, 150, 7, .06, [(XF - .76, .62)]); m.box(XR - .64, XR - .61, .56, .97, .50, .88)
        m.box(-.42, .40, .74, .98, .56, .84)
    m.box(2.12, 2.19, -.90, .90, .56, .68); m.box(1.98, 2.14, .34, .42, .58, .66); m.box(1.98, 2.14, -.42, -.34, .58, .66)
    tilt(m, -2.13, -.02, .94, 1.42, 2.27, hoops=3, back=False) if up else open_bed(m, -2.13, -.02, .96, .98, .44)
    if up: crates(m, -1.0, 0, .98, [(0, .3, .7, .5, .4, 0), (-.5, -.3, .6, .5, .3, 3)])
    with m.at((-1.98, 0, .72)): hook(m, 1.1)
    tarp(m, 1.52, .0, .9, .09, 'y', z=1.31)
    pipe(m, [(.6, -.40, .52), (-1.9, -.42, .54)], .03, 6)
    wheels(M, lambda q: tyre(q, R, .22, .54, 16, disc='dish', bolts=8), [(1, XF, R)], .80); wheels(M, lambda q: tyre(q, R, .22, .54, 16, disc='dish', bolts=8), [(2, XR, R)], .75)
    M.place('hitch', (-2.08, 0, .72), turn=math.pi); M.place('seat_driver', (.40, -.38, 1.04)); M.place('seat_2', (.40, .38, 1.04)); M.place('smoke', (1.5, 0, 1.4)); M.place('exhaust', (-1.9, -.42, .54), turn=math.pi)


def quad(M):
    """the beetle-backed tractor of the 25-pounder"""
    m = M.part('hull'); R = .52; XF, XR = 1.25, -1.30
    chassis(m, -1.95, 1.95, .80, [(XF, R + .02), (XR, R + .02)], 1.5, far=False)
    S = [(1.98, (.40, .84), (.46, 1.20), (.38, 1.32)), (1.06, (.62, .84), (.74, 1.24), (.60, 1.42)), (.86, (.92, .80), (.98, 1.42), (.94, 1.46)), (.62, (.92, .80), (.98, 1.44), (.80, 2.16)), (-.55, (.92, .80), (.98, 1.44), (.80, 2.20)), (-2.05, (.88, .84), (.94, 1.36), (.82, 1.52))]

    def O(pts):
        n = V()
        for i in range(len(pts)): n += V(pts[i]).cross(V(pts[(i + 1) % len(pts)]))
        c = sum((V(p) for p in pts), V()) / len(pts); m.poly(pts, flip=n.dot(c - V((c.x * .85, 0, 1.2))) < 0)
    with m.core():
        for (x0, *a), (x1, *b) in zip(S, S[1:]):
            for s in (1, -1):
                for k in (0, 1): O([(x0, s * a[k][0], a[k][1]), (x0, s * a[k + 1][0], a[k + 1][1]), (x1, s * b[k + 1][0], b[k + 1][1]), (x1, s * b[k][0], b[k][1])])
            O([(x0, a[2][0], a[2][1]), (x0, -a[2][0], a[2][1]), (x1, -b[2][0], b[2][1]), (x1, b[2][0], b[2][1])])
        for (x, *a), d in ((S[0], 1), (S[-1], -1)): m.poly([(x, y, z) for y, z in a] + [(x, -y, z) for y, z in a[::-1]], flip=d < 0)
        m.quad((1.02, .92, .80), (1.02, -.92, .80), (-.55, -.92, .80), (-.55, .92, .80)); m.quad((-.55, .92, .80), (-.55, -.92, .80), (-2.05, -.88, .84), (-2.05, .88, .84))
    m.mark('body')
    with m.frame((1.985, 0, 1.05), (0, 1, 0), (1, 0, 0)):
        with m.of('steel'): m.poly([(-.30, -.17, .004), (.30, -.17, .004), (.30, .20, .004), (-.30, .20, .004)])
        with m.drawn(), m.of('dark'):
            for i in range(11): y = -.28 + .056 * i; m.poly([(y, -.17, .008), (y + .014, -.17, .008), (y + .014, .20, .008), (y, .20, .008)])
    with m.of('glass'):
        for a, b in ((-.72, -.04), (.04, .72)): m.poly([(.838, a, 1.56), (.838, b, 1.56), (.677, b * .92, 2.06), (.677, a * .92, 2.06)])
        for s in (1, -1):
            for x0, x1 in ((.50, .0), (-.10, -.62)): p = [(x0, .972, 1.52), (x0, .838, 2.06), (x1, .838, 2.08), (x1, .972, 1.52)]; m.poly([(x, s * y, z) for x, y, z in p], flip=s > 0)
            p = [(-.76, .966, 1.50), (-.76, .845, 1.96), (-1.55, .872, 1.62), (-1.55, .952, 1.45)]; m.poly([(x, s * y, z) for x, y, z in p], flip=s > 0)
    with m.at((-.08, 0, 2.192), ry=.0):                                  # roof hatch rolled back, canvas
        with m.of('canvas'): m.box(-.42, .55, -.62, .62, -.01, .03, False, .02)
        tarp(m, -.42, 0, 1.2, .07, 'y', z=.02)
    with m.frame((-1.30, 0, 1.86), (-1.5, 0, -.68), (-.68, 0, 1.5)): m.panel(-.55, .55, -.62, -.05, .015); m.panel(-.55, .55, .05, .62, .015); m.handle(.2, .3); m.handle(.2, -.3)
    with m.both():
        with m.frame((.24, .955, 1.12), (1, 0, 0), (0, 1, -.08)): m.panel(-.32, .32, -.30, .30, .015); m.handle(-.24, -.18); m.hinge(.32, -.15, .09, .015, 90); m.hinge(.32, .15, .09, .015, 90)
        with m.frame((-.45, .955, 1.12), (1, 0, 0), (0, 1, -.08)): m.panel(-.28, .28, -.30, .30, .015); m.handle(-.2, -.18)
        arch(m, XF, R + .03, R + .13, .62, 1.08, 5, 150, 7, .06, [(XF - .80, .70)]); arch(m, XR, R + .03, R + .12, .84, 1.08, 20, 165, 7, .06, None)
        m.box(-.60, .44, .84, 1.04, .58, .64)
    headlamp(m, 2.0, .60, 1.02, .10, (1.86, .50, .92)); headlamp(m, 2.0, -.60, 1.02, .10, (1.86, -.50, .92))
    m.box(2.10, 2.18, -.80, .80, .62, .76); m.box(1.92, 2.12, .32, .40, .64, .74); m.box(1.92, 2.12, -.40, -.32, .64, .74)
    with m.frame((2.183, .50, .69), (0, 1, 0), (1, 0, 0)), m.of('white'), m.drawn(): m.poly([(x, y, .004) for x, y in ((-.22, -.05), (.22, -.05), (.22, .05), (-.22, .05))])
    with m.at((-2.05, 0, .76)): hook(m, 1.3)
    m.box(-2.12, -2.05, -.60, .60, .66, .82); tarp(m, -1.86, 0, 1.3, .09, 'y', z=1.60)
    rope(m, [(-2.08, .55, 1.2), (-2.1, .1, 1.0), (-2.08, -.5, 1.2)], .016)
    pipe(m, [(.6, -.40, .56), (-1.9, -.46, .58)], .035, 6)
    m.mark('fittings')
    wheels(M, lambda q: tyre(q, R, .27, .50, 18, disc='deep'), [(1, XF, R), (2, XR, R)], .86)
    M.place('hitch', (-2.2, 0, .76), turn=math.pi); M.place('seat_driver', (.35, -.4, 1.15)); M.place('smoke', (1.5, 0, 1.4)); M.place('exhaust', (-1.9, -.46, .58), turn=math.pi)


def make(kind='BedfordOY'):
    name, _, opened = kind.partition('.'); kind = {'MW': 'BedfordMW', 'Quad': 'MorrisC8', 'BedfordMW': 'BedfordMW'}.get(name, 'BedfordOY')      # .1: the canvas down
    M = Model(kind + ('.1' if opened else ''), mats.common({'paint': paint({'BedfordOY': 131.0, 'BedfordMW': 137.0, 'MorrisC8': 139.0}[kind], 1.5, mud_top=.85)}))
    {'BedfordOY': oy, 'BedfordMW': mw, 'MorrisC8': quad}[kind](M, *([False] if opened else []))
    M.most = {('hull', 1): 1600, ('hull', 2): 440}
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 5.6)
