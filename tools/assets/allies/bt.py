"""BT-7 (model of 1937) and BT-5, fast tanks. Run: tools/assets/blender tools/assets/allies/bt.py [BT5]

BT-7: length 5.66, width 2.29, height 2.42; BT-5: 5.50 (5.58), 2.23, 2.20-2.25; tracks 0.26 with 73 links     onwar.com
places of everything: measured on the four-view drawings by G. Bradford shown there
guessed: small fittings, stowage; the BT-5 is drawn without the rail aerial (only commanders had it)
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from soviet import *; import mats, sheet

SPEC = {
    'Bt7': dict(wheels=[1.63, .47, -.77, -1.68], r=.41, zw=.46, idler=(2.50, .73, .26), sprocket=(-2.42, .67, .31), yt=1.01, w=.83, zd=1.60, zf=1.32, xs=1.15, L=5.66),
    'Bt5': dict(wheels=[1.60, .54, -.65, -1.52], r=.395, zw=.46, idler=(2.37, .70, .25), sprocket=(-2.32, .60, .30), yt=.98, w=.81, zd=1.52, zf=1.30, xs=1.08, L=5.5)}


def hull(M, kind, s):
    m = M.part('hull'); w, zd, xs = s['w'], s['zd'], s['xs']; new = kind == 'Bt7'; zb = .42 if new else .39
    tail = -2.62 if new else -2.30
    with m.core():
        with m.both():
            # sides, then the plates that run together at the pointed bow
            if new:
                m.poly([(xs, w, zb), (tail + .1, w, zb), (tail, w, .80), (-2.70, w, 1.10), (-2.66, w, 1.38), (-2.36, w, zd), (xs, w, zd)])
                N = [(2.42, .34, .50), (2.50, .22, .85), (1.82, .50, 1.33), (1.68, .57, 1.60), (xs, w, zd), (xs, w, zb)]
                m.poly([N[0], N[5], N[2]]); m.poly([N[0], N[2], N[1]]); m.poly([N[5], N[4], N[2]]); m.poly([N[2], N[4], N[3]])
            else:
                m.poly([(xs, w, zb), (tail, w, zb), (tail, w, 1.18), (-1.95, w, 1.30), (-1.95, w, zd), (xs, w, zd)])
                N = [(2.42, .13, .52), (2.42, .15, .78), (xs, w, zd), (xs, w, zb)]; m.poly([N[0], N[3], N[2]]); m.poly([N[0], N[2], N[1]])
        if new:
            m.quad((2.42, -.34, .50), (2.42, .34, .50), (2.50, .22, .85), (2.50, -.22, .85))
            m.quad((2.50, -.22, .85), (2.50, .22, .85), (1.82, .50, 1.33), (1.82, -.50, 1.33)); m.quad((1.82, -.50, 1.33), (1.82, .50, 1.33), (1.68, .57, 1.60), (1.68, -.57, 1.60))
            m.poly([(1.68, -.57, zd), (1.68, .57, zd), (xs, w, zd), (-2.36, w, zd), (-2.36, -w, zd), (xs, -w, zd)])
            with m.of(rivet=.10): m.quad((-2.36, -w, zd), (-2.36, w, zd), (-2.66, w, 1.38), (-2.66, -w, 1.38))
            m.quad((-2.66, -w, 1.38), (-2.66, w, 1.38), (-2.70, w, 1.10), (-2.70, -w, 1.10)); m.quad((-2.70, -w, 1.10), (-2.70, w, 1.10), (tail, w, .80), (tail, -w, .80)); m.quad((tail, -w, .80), (tail, w, .80), (tail + .1, w, zb), (tail + .1, -w, zb))
            m.poly([(2.42, -.34, .50), (xs, -w, zb), (tail + .1, -w, zb), (tail + .1, w, zb), (xs, w, zb), (2.42, .34, .50)])
        else:
            m.quad((2.42, -.13, .52), (2.42, .13, .52), (2.42, .15, .78), (2.42, -.15, .78)); m.quad((2.42, -.15, .78), (2.42, .15, .78), (xs, w, zd), (xs, -w, zd))
            m.quad((-1.95, -w, zd), (xs, -w, zd), (xs, w, zd), (-1.95, w, zd)); m.quad((-1.95, -w, zd), (-1.95, w, zd), (-1.95, w, 1.30), (-1.95, -w, 1.30)); m.quad((-1.95, -w, 1.30), (-1.95, w, 1.30), (tail, w, 1.18), (tail, -w, 1.18))
            with m.of(rivet=.10): m.quad((tail, -w, 1.18), (tail, w, 1.18), (tail, w, zb), (tail, -w, zb))
            m.poly([(2.42, -.13, .52), (xs, -w, zb), (tail, -w, zb), (tail, w, zb), (xs, w, zb), (2.42, .13, .52)])
            m.hexa([(1.72, -.255, 1.17), (1.72, .255, 1.17), (1.0, .255, 1.17), (1.0, -.255, 1.17)], [(1.60, -.25, 1.545), (1.60, .25, 1.545), (1.0, .25, 1.545), (1.0, -.25, 1.545)], False)
    for q in (1, -1):
        for x in ((1.05, -.18, -1.42, -1.62) if new else (1.02, .40, -.45, -1.60)): m.rivets((x, q * w, zb + .05), (x, q * w, zd - .03), (0, q, 0), .11, .05)
        m.rivets((xs, q * w, zd - .03), (-1.9, q * w, zd - .03), (0, q, 0), .13, .05)
        if not new: d = V((xs - 2.42, q * (w - .15), zd - .78)); m.rivets(V((2.40, q * .13, .80)), V((xs, q * (w - .04), zd + .004)), V((.42, 0, .75)), .10, .05)
    m.mark('body')
    # driver's flaps
    fx = (1.75, 1.47) if new else (1.662, 1.36)
    with m.frame((fx[0], 0, fx[1]), (0, 1, 0), (.27, 0, .14) if new else (.375, 0, .12)):       # y runs up
        m.panel(-.25, .25, -.13, .14 if new else .17, .025, .008)
        with m.of('dark'), m.drawn(): m.box(-.06, .06, .0, .025, .025, .029)
        for x in (-.18, .18): m.hinge(x, .16 if new else .19, .10, .02)
    a = V((1.82, 0, 1.33)) if new else V((1.75, 0, 1.153)); d = V((.68, 0, -.48)) if new else V((.67, 0, -.375))
    with m.frame(a, d, (-d.z, 0, d.x)): m.panel(.03, .36, -.25, .25, .02, .008); m.hinge(.37, .16, .10, .02, 90); m.hinge(.37, -.16, .10, .02, 90)
    for y in (.60, -.60): headlamp(m, 2.02 if new else 1.96, y * (1 if new else .80), 1.20 if new else 1.17, .11, (1.92, y * .62, .98))
    with m.both(): m.tube([(2.44, .22, .66), (2.46, .86, .70)], .085 if new else .075, 8)       # the idlers' axle beam
    for y in (.26, -.26):
        with m.frame((2.20, y * 1.25, .93), (.68, 0, -.48), (.48, 0, .68)): hook(m, .9)
    m.mark('front')
    zf, yo = s['zf'], s['yt'] + .135
    with m.both():
        # the front mudguards are pressed in one curve, wide and drooping inwards
        g = [(2.80, 1.04), (2.62, 1.16), (2.35, 1.215), (1.9, 1.25), (xs + .1, zf)] if new else [(2.78, 1.00), (2.60, 1.13), (2.36, 1.19), (1.8, 1.235), (xs, zf)]
        yi = [.70, .56, .54, .62, w]
        for i in range(4):
            (x0, z0), (x1, z1) = g[i], g[i + 1]; dr = .10
            with m.core(): m.quad((x1, yi[i + 1], z1 - (dr if i < 3 else 0)), (x0, yi[i], z0 - dr), (x0, yo - (.10 if i == 0 else 0), z0), (x1, yo, z1))
            e = dr if i < 3 else 0; m.quad((x1, yi[i + 1], z1 - e - .035), (x0, yi[i], z0 - dr - .035), (x0, yi[i], z0 - dr), (x1, yi[i + 1], z1 - e))
            o0 = yo - (.10 if i == 0 else 0); m.poly([(x0, o0, z0 - .035), (x1, yo, z1 - .035), (x1, yo, z1), (x0, o0, z0)])
            if i == 0: m.poly([(x0, yi[0], z0 - dr - .035), (x0, o0, z0 - .035), (x0, o0, z0), (x0, yi[0], z0 - dr)])
            m.quad((x0, yi[i], z0 - dr - .035), (x1, yi[i + 1], z1 - (dr if i < 3 else 0) - .035), (x1, yo, z1 - .035), (x0, yo - (.10 if i == 0 else 0), z0 - .035))
        fender(m, [(xs + .1 if new else xs, zf), (-2.25, zf - .02), (-2.52 if new else -2.45, 1.16), (-2.74, .92 if new else .85)], w - .01, yo, lip=.035)
        if new:                                                       # shelves full of boxes and track links along the sides
            with m.at((0, (w + yo) / 2, zf)): box(m, -.02, 1.12, -.125, .125, .16, 3); box(m, -1.46, -.06, -.125, .125, .16, 3)
        else:
            with m.at((0, yo - .02, zf)), m.fine(): m.tube([(1.0, 0, .06), (-2.05, 0, .06)], .012, 4)
    if not new:
        with m.at((0, .97, zf)): box(m, -.55, .30, -.10, .09, .14, 2); m.shovel(-1.3, 0, 1.0); m.crowbar(.7, .0, .7)
        with m.at((0, -.97, zf)): box(m, -1.95, -1.35, -.10, .09, .15, 2); tarp(m, -.7, 0, 1.0, .08); m.axe(.5, -.02, .7)
    else:
        with m.at((0, .99, zf + .16)): m.crowbar(.4, .06, 1.1); m.axe(-.8, .02, .7)
        with m.at((0, -.99, zf + .16)): m.shovel(.5, 0, .95); tarp(m, -.85, 0, .9, .075)
    m.mark('mudguards')
    with m.at((0, 0, zd)):                                            # engine deck
        if new:
            m.box(-1.30, -.55, -.36, .36, -.002, .05, False, .02)
            with m.at((-.90, 0, .048)): m.dome(.30, .05, 12, 2); m.handle(0, 0)
            for q in (1, -1): m.panel(-1.38, -.05, *sorted((q * .47, q * .82)), .02); m.box(-.95, -.10, *sorted((q * .70, q * .82)), .015, .07, False, .01)
            with m.core(2): m.hexa([(-2.08, -.62, 0), (-1.50, -.62, 0), (-1.50, .62, 0), (-2.08, .62, 0)], [(-2.02, -.60, .15), (-1.56, -.60, .17), (-1.56, .60, .17), (-2.02, .60, .15)], False)
            with m.drawn(), m.of('dark'):
                for i in range(6):
                    for j in range(3): m.poly([(-1.99 + .145 * j, -.56 + .19 * i, .158 + .007 * j), (-1.86 + .145 * j, -.56 + .19 * i, .164 + .007 * j), (-1.86 + .145 * j, -.39 + .19 * i, .164 + .007 * j), (-1.99 + .145 * j, -.39 + .19 * i, .158 + .007 * j)])
            for y in (.36, -.36): pipe(m, [(-2.02, y, .09), (-2.62, y, .09)], .05, 8)
            for y in (.68, -.68):
                with m.at((-1.70, y, .08)): m.lathe([(.05, -.16), (.05, .0), (.075, .02), (.045, .08), (.07, .12), (.07, .20), (0, .20)], 7, 'x')
            with m.at((-2.22, 0, .015)): m.panel(-.10, .08, -.70, .70, .02)
        else:
            m.panel(-1.18, -.46, -.31, .31, .03, .012)
            with m.at((-.70, 0, .03)): m.disc(.12, .02, 12)
            for q in (1, -1): m.panel(-1.25, .15, *sorted((q * .37, q * .66)), .02); m.hinge(-1.27, q * .2, .1, .015, 90)
            with m.core(2):                                           # the domed mesh over the hot air outlet
                p = [(-1.94, 0), (-1.90, .10), (-1.80, .16), (-1.50, .165), (-1.40, .10), (-1.34, 0)]; m.prism(p, -.62, .62)
            with m.drawn(), m.of('dark'):
                for i in range(3):
                    y0 = -.60 + .41 * i; m.poly([(-1.79, y0, .164), (-1.51, y0, .169), (-1.51, y0 + .37, .169), (-1.79, y0 + .37, .164)]); m.poly([(-1.495, y0, .163), (-1.41, y0, .106), (-1.41, y0 + .37, .106), (-1.495, y0 + .37, .163)])
            with m.at((-2.20, 0, -.24)), m.of('rust'): m.lathe([(.14, -.63), (.18, -.60), (.18, .60), (.14, .63)], 12, 'y')
            for y in (-.42, -.14, .14, .42): m.box(-2.36, -2.04, y - .03, y + .03, -.10, -.05)
            for y in (.70, -.70):
                with m.at((-1.80, y, 0)): m.box(-.11, .10, -.10, .10, 0, .07, False, .01); m.cyl(.045, .07, .13, 7)
    rope(m, [(tail - .03 if not new else -2.66, .55, .72), (tail - .09 if not new else -2.72, .2, .60), (tail - .09 if not new else -2.72, -.2, .60), (tail - .03 if not new else -2.66, -.55, .72)], .015)
    with m.both():
        with m.at((s['sprocket'][0], 0, s['sprocket'][1])): m.cyl(.23, w - .01, w + .09, 10, 'y')
        for x in s['wheels']: m.prism([(x - .05, .42), (x + .05, .42), (x + .40, .50), (x + .38, .60)], w, w + .05)
    for y in (.45, -.45): shackle(m, y, .74, tail if not new else -2.63, -1)
    m.mark('deck')


def make(kind='Bt7'):
    kind, _, rich = kind.partition('.'); kind = {'BT5': 'Bt5', 'BT7': 'Bt7'}.get(kind, kind); s = SPEC[kind]
    M = Model(kind + _ + rich, mats.common({'paint': paint(mud_top=.8)}))
    hull(M, kind, s)
    ix, iz, ir = s['idler']; sx, sz, sr = s['sprocket']; W = s['wheels']; r, zw = s['r'], s['zw']
    path = belt([(sx, sz, sr)] + [(x, zw, r + .01) for x in W[::-1]] + [(ix, iz, ir)] + [(x, zw, r) for x in W])
    tracks(M, path, s['yt'], .26, .163, thick=.04, horn=.10)
    wheels(M, lambda m: (road_wheel(m, r, .20, .065, dish=.04, hub=.24, hub_out=.02, n=18, back=True), holes(m, r * .52, .02, 8, .064), holes(m, r * .16, .012, 6, .122)), [(i + 1, x, zw) for i, x in enumerate(W)], s['yt'])
    wheels(M, lambda m: idler_or_sprocket(m, ir, .18, .05, .08, .03, 5, 14, spoke=(.09, .05)), [(5, ix, iz)], s['yt'])
    wheels(M, lambda m: (idler_or_sprocket(m, sr, .20, .05, .10, .03, 6, 14, plate=True), holes(m, sr * .62, .055, 6, .10)), [(6, sx, sz)], s['yt'])
    if kind == 'Bt7':
        low = [(.70, .38), (.655, .54), (.50, .68), (.27, .775), (-.05, .80), (-.44, .775), (-.80, .66), (-1.05, .50), (-1.18, .33), (-1.22, .12)]
        up = [(.56, .33), (.52, .46), (.40, .575), (.20, .65), (-.06, .675), (-.42, .655), (-.74, .56), (-.96, .43), (-1.08, .28), (-1.11, .10)]
        t, gz = cone_turret(M, .62, 0, 1.625, 2.225, low, up, (.50, .30, .47), hatch=(-.10, .23), open_='l', ring_r=.74)
        gun45(M, .62 + .52, 0, gz, .306)
    else:
        t, gz = cyl_turret(M, .57, 0, 1.53, 2.14, .645, .98, .34, 1.69, open_='l')
        gun45(M, .57 + .46, 0, gz, .30)
    M.place('exhaust', (-2.62, .36, 1.69) if kind == 'Bt7' else (-2.3, .5, 1.25), turn=math.pi); M.place('hitch', (-2.7 if kind == 'Bt7' else -2.35, 0, .75), turn=math.pi); M.place('smoke', (-1.6, 0, 1.7))
    if rich: import stow; stow.more(M, kind)
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 5.6)
