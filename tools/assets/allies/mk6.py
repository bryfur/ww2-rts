"""Light Tank Mk VI B. Run: tools/assets/blender tools/assets/allies/mk6.py

length 3.95-4.01, width 2.06-2.08, height 2.22-2.26; track 0.241             onwar.com (Light Tank Mk. VIB), en.wikipedia
places of everything: measured on the four-view drawing shown at onwar.com
guessed: small fittings, stowage, the paint's pattern
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from british import *; import mats, sheet

WHEELS = [.99, .30, -.42, -1.12]


def hull(M):
    m = M.part('hull'); w = .705
    low = [(-1.42, .36), (1.52, .36), (1.82, .52), (1.82, .88), (1.40, 1.0), (-1.90, .88), (-1.95, .80)]
    with m.core(): m.shell(low, w, {1: .09, 2: .09, 6: .10})
    m.rivets((-1.3, w, .84), (1.7, w, .84), (0, 1, 0), .11); m.rivets((-1.3, -w, .84), (1.7, -w, .84), (0, -1, 0), .11)
    with m.core():
        with m.both():
            with m.of(rivet=0): m.poly([(.84, .75, .92), (-1.24, .75, .82), (-1.90, .75, .86), (-1.93, .75, .92), (-1.24, .75, 1.395), (.84, .75, 1.395)])
            m.rivets((.80, .752, 1.36), (-1.20, .752, 1.36), (0, 1, 0), .11, .04); m.rivets((-1.22, .752, .88), (-1.22, .752, 1.36), (0, 1, 0), .11, .04)
        m.quad((-1.24, -.75, 1.395), (.84, -.75, 1.395), (.84, .75, 1.395), (-1.24, .75, 1.395))
        with m.of(rivet=.11): m.quad((-1.24, -.75, 1.395), (-1.24, .75, 1.395), (-1.93, .75, .92), (-1.93, -.75, .92))
        m.quad((-1.93, -.75, .92), (-1.93, .75, .92), (-1.90, .75, .86), (-1.90, -.75, .86))
        with m.of(rivet=.11): m.quad((.84, -.75, 1.0), (.84, .75, 1.0), (.84, .75, 1.395), (.84, -.75, 1.395))
        # right: the engine under its sloping cover; left: the glacis before the driver
        m.poly([(1.80, -.72, .89), (1.80, -.02, .89), (.84, -.02, 1.30), (.84, -.72, 1.30)]); m.poly([(1.80, -.02, .89), (.84, -.02, 1.0), (.84, -.02, 1.30)]); m.poly([(1.80, -.72, .89), (.84, -.72, 1.0), (.84, -.72, 1.30)], flip=True)
        m.poly([(1.82, .02, .89), (1.82, .72, .89), (.84, .72, 1.12), (.84, .02, 1.12)]); m.poly([(1.82, .72, .89), (1.40, .72, .98), (.84, .72, 1.0), (.84, .72, 1.12)])
    m.mark('body')
    n = (.41, 0, .96); 
    with m.frame((1.32, -.37, 1.095), (-.96, 0, .41), (.41, 0, .96)):    # engine door with its two raised lids; x up, y to the right
        m.panel(-.42, .08, -.33, .33, .015); m.box(.12, .46, -.33, .30, 0, .07, False, .02); m.handle(-.2, 0); m.box(-.46, -.42, -.05, .05, 0, .03, False); 
    with m.frame((1.30, .37, 1.012), (-.98, 0, .23), (.23, 0, .98)):
        for i, x in enumerate((-.28, -.05, .20)): m.box(x, x + .09, -.33, .33, 0, .03, False, .012)
        for y in (-.24, .24): m.panel(-.44, -.36, y - .05, y + .05, .02)
    with m.at((.55, .37, 1.395)), m.core(2): m.hexa([(.30, -.36, 0), (.30, .36, 0), (-.27, .36, 0), (-.27, -.36, 0)], [(.14, -.24, .07), (.14, .24, .07), (-.12, .24, .07), (-.12, -.24, .07)], False)
    with m.frame((.845, .37, 1.27), (0, 1, 0), (1, 0, 0)):               # driver's visor
        m.box(-.15, .15, -.06, .09, 0, .05, False, .01)
        with m.of('dark'), m.drawn(): m.box(-.10, .10, -.045, -.02, .05, .054)
    for s in (1, -1):
        with m.at((.73, s * .84, 1.27)): m.box(-.12, .12, -.07, .07, -.06, .06)
        with m.at((.855, s * .84, 1.27)): m.lamp(.045, .02)
    with m.fine():
        m.tube([(1.68, .40 * -1, .95), (1.70, -.36, 1.45), (1.71, -.33, 1.66)], .008, 3); m.box(1.70, 1.715, -.42, -.24, 1.58, 1.70)      # the driver's mirror on its stalk
    for y in (.55, -.55): shackle(m, y, .72, 1.82)
    m.mark('front')
    with m.frame((-1.58, 0, 1.165), (-.69, 0, -.475), (-.475, 0, .69)):  # stern locker and flap
        with m.core(2): m.box(-.24, .22, -.66, .10, 0, .16, False, .02)
        m.panel(-.30, .28, .20, .66, .015); m.handle(0, .43)
    with m.at((-1.92, 0, .90)): m.lathe([(.05, -.74), (.05, .74)], 7, 'y')
    line = [(1.99, .74), (1.96, .84), (1.80, .955), (1.40, 1.015), (.2, .945), (-1.46, .815), (-1.60, .62)]
    with m.both(): fender(m, line, .70, 1.035, lip=.03)
    with m.at((-.55, -.89, 1.02), ry=2):
        with m.at((-.35, 0, .02)), m.of('rust'): m.lathe([(.06, -.44), (.10, -.40), (.10, .40), (.06, .44)], 9, 'x')
    pipe(m, [(-1.32, -.89, 1.01), (-1.55, -.89, 1.0)], .035, 6); pipe(m, [(.25, -.80, 1.05), (-.02, -.88, 1.04), (-.15, -.89, 1.04)], .04, 6, False)
    with m.at((.32, .87, .965), ry=3.5): box(m, .30, .62, -.11, .11, .16, 1); m.axe(-.30, .02, .7)
    with m.at((-.95, .87, .87), ry=3.5): m.shovel(.1, 0, .85)
    tarp(m, -1.28, .30, .75, .08, 'y', z=1.33)
    with m.at((.95, -.88, 1.02)): m.lathe([(.045, -.12), (.05, .10), (0, .10)], 7, 'x')
    rope(m, [(1.6, .3, .95), (1.45, .55, .985), (1.1, .60, 1.06), (.95, .4, 1.10)], .013)
    with m.frame((1.824, -.60, .76), (0, 1, 0), (1, 0, 0)), m.of('white'), m.drawn(): m.poly([(-.06, -.05, .004), (.06, -.05, .004), (0, .06, .004)])
    m.mark('fittings')
    with m.both():
        with m.at((1.57, 0, .60)): m.cyl(.14, .70, .76, 8, 'y')
        with m.at((-.09, 0, .67)): m.cyl(.04, .70, .80, 6, 'y')
        for a, b in ((.99, .30), (-.42, -1.12)):                          # one bogie: two arms from a pivot, a coil spring lying between them
            p = (a + b) / 2 - .03
            with m.at((p, 0, .37)): m.lathe([(.065, .70), (.065, .99), (.04, 1.0), (0, 1.0)], 8, 'y', caps=False)
            m.prism([(a - .06, .25), (a + .06, .27), (a + .03, .34), (p + .05, .41), (p + .04, .31)], .955, .985, (False, True)); m.prism([(b - .05, .24), (b + .06, .27), (p + .02, .55), (p - .06, .58)], .955, .985, (False, True)); m.prism([(p - .05, .20), (p + .03, .20), (p + .04, .36), (p - .04, .36)], .955, .985, (False, True))
            A, B = V((a - .02, .97, .38)), V((p - .02, .97, .55)); k = 6
            with m.of('steel'): m.tube([A.lerp(B, i / (2 * k)) for i in range(2 * k + 1)], [.035 if i % 2 else .024 for i in range(2 * k + 1)], 5)
    m.mark('gear')


def turret(M):
    cx, zb = -.44, 1.40; zr = 2.0
    t = M.part('turret', (cx, 0, zb), 'hull')
    low = [(.60, .30), (.48, .48), (.22, .64), (-.02, .70), (-.45, .665), (-.80, .59)]; high = [(.33, .30), (.30, .48), (.18, .60), (-.02, .665), (-.45, .635), (-.80, .565)]
    with t.at((cx, 0, 0)):
        t.lathe([(.68, 1.385), (.68, 1.44)], 18, caps=False)
        with t.core(): t.loft([plan(low, zb + .03), plan(high, zr - .012), plan(high, zr, .97)], (True, True))
        for s in (1, -1):
            t.rivets((-.02, s * .702, 1.48), (-.76, s * .598, 1.48), (0, s, .06), .10, .04); t.rivets((-.02, s * .672, 1.95), (-.76, s * .573, 1.95), (0, s, .06), .10, .04); t.rivets((-.23, s * .690, 1.48), (-.23, s * .656, 1.95), (0, s, .06), .10, .04)
        with t.at((.36, -.02, 1.76)), t.core(2): t.lathe([(0, -.32), (.17, -.315), (.19, -.29), (.19, .29), (.17, .315), (0, .32)], 9, 'y', a0=math.radians(10), a1=math.radians(175))
        with t.at((-.07, -.29, zr)):                                      # the round cupola, right, its lids open
            with t.core(2): t.lathe([(.32, -.01), (.30, .02), (.30, .26)], 14, caps=False)
            t.lathe([(.30, .26), (.24, .262)], 14, caps=False)
            o = circle(.27, 14, a0=TAU / 28, a1=TAU + TAU / 28); opening(t, o, .262)
            with t.at((0, 0, .262)): lid(t, [p for p in o if p[0] > -.01], .28, 100, .02); lid(t, [p for p in o if p[0] < .01], -.28, -100, .02)
            for a in (0, 90, 180, 270):
                with t.at((0, 0, 0), rz=a), t.frame((.30, 0, .15), (0, 1, 0), (1, 0, 0)):
                    t.box(-.10, .10, -.05, .05, -.012, .02, False, .006)
                    with t.of('glass'), t.drawn(): t.box(-.08, .08, -.03, .03, .02, .024)
        with t.at((-.07, .34, zr)): t.lathe([(.28, -.01), (.27, .03), (.20, .05), (0, .055)], 14); t.handle(.1, 0, .12)
        for s in (1, -1):
            with t.at((.24, s * .78, 1.80)): discharger(t)
        with t.at((.38, .24 * -1, 1.93)): t.lamp(.085, .08); t.tube([(-.03, 0, -.08), (-.08, 0, -.2)], .012, 4)
        with t.at((-.86, .30, zr - .02)): t.lathe([(.05, 0), (.05, .06), (.085, .08), (.085, .16), (.03, .22), (0, .22)], 8)
        with t.of('steel'), t.fine(): t.tube([(-.86, .30, zr + .2), (-.86, .30, zr + 1.3)], .005, 3)
        with t.at((-.35, -.66, 1.50)): t.box(-.16, .16, -.06, .02, -.02, .04)
    tx, tz = cx + .36, 1.755
    g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, -.015, tz)):
        g.box(.165, .215, -.21, .21, -.09, .09, True, 0)
        with g.at((.21, -.095, 0)): water_mg(g, .36, .065)
        with g.at((.21, .095, 0)): water_mg(g, .32, .058)
        g.far_tube((.10, 0, 0), (.62, 0, 0), .08, .06)
    M.place('muzzle', (tx + .63, -.11, tz), 'gun'); M.place('muzzle_mg', (tx + .60, .08, tz), 'gun'); M.place('hatch_commander', (cx - .07, -.29, zr + .26), 'turret')


def make(kind='Mk6'):
    kind, _, rich = kind.partition('.'); M = Model(kind + _ + rich, mats.common({'paint': paint(91.0, 1.2, mud_top=.55)}))
    hull(M)
    path = belt([(-1.12, .29, .24), (-.09, .67, .14), (1.57, .60, .27)] + [(x, .275, .24) for x in WHEELS[:3]])
    tracks(M, path, .845, .235, .090, thick=.03, horn=.045)
    def road(q):
        with q.of('rubber'): q.lathe([(.235, -.06), (.24, -.045), (.24, .045), (.235, .06), (.185, .06)], 15, 'y', caps=False)
        ring(q, .165, .187, -.02, .055, 14); spokes(q, .04, .17, .01, .04, 8, .05, .04, back=True); q.lathe([(.05, -.05), (.05, .07), (0, .07)], 8, 'y', caps=False)
    wheels(M, road, [(i + 1, x, .28) for i, x in enumerate(WHEELS)], .845)
    wheels(M, lambda q: road_wheel(q, .135, .18, .04, dish=.02, hub=.4, hub_out=.02, n=11), [(5, -.09, .67)], .845)
    wheels(M, lambda q: (idler_or_sprocket(q, .26, .17, .05, .08, .03, 6, 15, tooth=15, tooth_out=.035, plate=True), holes(q, .165, .016, 10, .087)), [(6, 1.57, .60)], .845)
    turret(M)
    M.place('exhaust', (-1.55, -.89, 1.0), turn=math.pi); M.place('hitch', (-1.95, 0, .85), turn=math.pi); M.place('smoke', (1.2, -.35, 1.2))
    if rich: import stow; stow.more(M, kind)
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 4.0)
