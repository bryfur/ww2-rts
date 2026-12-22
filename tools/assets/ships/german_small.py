"""Small warships of the German navy. german_small.py NAME [--look]; NAMES below.

BoatM35   minesweeper of 1935: 68.1 x 8.7 x 2.65 m, two 10.5 cm; heights and lengths read off the side view at german-navy.de (page "Minensuchboote 1935"; 11 pixels a metre, +-0.1 m)
BoatS fast attack boats of 1934 (S14 on, near enough for S7 to S38): 34.62 x 5.26 x 1.42 m; same site, page "Schnellboote 1934" (22 pixels a metre, +-0.05 m)
BoatR motor minesweeper: 41.0 x 5.8 x 1.7 m; same site, page "R-Boote" (the drawing shows a later state: guns forward and on the bridge left out, 1939 had two 2 cm)
BoatT23   torpedo boats of 1923 (Moewe): 87.7 x 8.25 x 3.65 m; same site (8.5 pixels a metre)      BoatT24  those of 1924 (Wolf): 92.6 x 8.65 x 3.52 m; same site (3 pixels a metre, +-0.4 m)
BoatT35   torpedo boats of 1935 (T1 to T21): 84.3 x 8.62 x 2.83 m; same site (3.5 pixels a metre, +-0.4 m)
breadths of houses, places athwart, all under the water: guessed. Tones ours. No ensign: the one of the time is not shown.
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from yard import *


def BoatM35():
    s = Ship('BoatM35', 68.1, 8.7, 2.65, [(-34.05, 2.45), (-12, 2.3), (10.8, 2.4), (10.8, 3.85), (19, 3.95), (27, 4.35), (34.05, 4.85)], fore=(1.9, 1.55), aft=(2.4, 2.0), stern=(.55, .25), mid=(-.16, .12), rake=(.9, 2.2, .9),
             rows=[(-28, -11, 1.35, 1.6, .15), (12, 28, 1.25, 1.6, .15), (11, 29, 3.3, 2.0, .15)], upper_rows=[(-15, 10.6, 3.4, 1.9, .16), (11, 16.5, 5.3, 1.6, .16)])
    s.block(-15.4, 10.8, 2.7, None, 3.9); s.m.mark('house')
    # bridge
    s.block(10.2, 17.8, 2.5, None, 5.7, bridge=True); s.block(11.8, 17.9, 2.9, 5.7, 7.5, bridge=True); s.windows(13, 17.9, 1.4, 6.7); s.platform(12.4, 18.1, 3.0, 7.4, 1.7); s.block(13.4, 15.2, .9, 7.6, 9.3, cut=.3)
    s.platform(10.0, 11.9, 2.2, 7.4, 1.1, legs=[(10.3, 1.7, 3.9)]); s.range(14.6, 9.3, 2.2, .45); s.m.mark('bridge')
    s.funnel(5.8, 3.85, 9.8, 1.5, 1.0, (6.6, .12)); s.mast(11.4, 3.9, 20.3, .2, yards=((16.7, 4.2), (13.5, 2.4)), top=11.1); s.mast(11.0, 20.2, 24.5, .06); s.light(12.4, 11.35, r=.45); s.mast(-8.5, 3.9, 12.2, .13, yards=((9.8, 2.4),)); s.m.mark('funnel')
    # boats under their gantry, rafts
    for y in (1.75, -1.75):
        s.boat(-1.6, y, 4.15, 8.6 if y > 0 else 6.5, 2.0, 1.0, davit=False); s.boat(7.4 + .4, y * 1.35, 4.0, 3.2, 1.2, .6, davit=False)
        for x in (-6.0, 3.6): pipe(s.m, [(x, y * 1.45, 2.4), (x, y * 1.45, 7.7)], .12, 4)
        pipe(s.m, [(-6.2, y * 1.45, 7.6), (3.8, y * 1.45, 7.6)], .11, 4)
    for x in (-6.0, 3.6): pipe(s.m, [(x, -2.5, 7.6), (x, 2.5, 7.6)], .11, 4)
    s.block(-11.6, -9.0, 1.2, 3.9, 5.3, cut=.3); s.platform(-15.4, -12.2, 2.1, 3.9, .9)
    s.platform(-21.3, -15.6, 2.2, 2.6, .8)
    s.gun(21.5, bearing=0, cal=.105, L=4.4, r=1.5, arc=(-135, 135)); s.gun(-18.8, 2.9, 180, .105, 4.4, r=1.5, arc=(-140, 140)); s.gun(-13.8, 4.2, 180, .037, 2.4, shield=False, r=.6); s.gun(16.0, 5.7, 60, .02, 1.6, 3.2, False, r=.4); s.gun(16.0, 5.7, -60, .02, 1.6, -3.2, False, r=.4)
    # sweeping gear: winch, davits at the stern, paravanes, depth charges
    winches(s.m, [(-26.3, 0)], 2.4); s.hatches([(-22.6, .0, 1.2, 1.2), (-24.2, 0, 1.0, 1.0), (26.4, 0, 1.2, 1.0)]); s.vents([(-28.5, 1.4), (-28.5, -1.4), (-10.6, 2.9), (9.6, 1.9), (9.6, -1.9)], .9, .25)
    for y in (2.0, -2.0):
        crane(s.m, -32.4, y, 2.4, 1.6, 2.6, 180); s.m.mark('sweep')
        for x in (-29.6, -31.0):
            with s.m.at((x, y * 1.1, 2.75)), s.m.of('steel'): s.m.lathe([(0, -1.0), (.28, -.6), (.28, .6), (0, 1.1)], 6, 'x')
    s.deckwork(bow=.375); s.stays([((11.4, 0, 16.6), (31, 0, 4.7)), ((11.2, 0, 16.6), (-8.5, 0, 12)), ((11.3, 0, 15), (7.5, 3.0, 3.9)), ((11.3, 0, 15), (7.5, -3.0, 3.9))])
    return s.done(screws=(1.5, -1.5))


LIGHT = dict(hull=(.70, .715, .71), upper=(.72, .735, .73))


def BoatS():
    s = Ship('BoatS', 34.62, 5.26, 1.42, [(-17.3, 1.9), (-5, 1.92), (6, 2.05), (13, 2.35), (17.3, 2.65)], colours=LIGHT, fore=(2.2, 1.6), aft=(2.6, 2.6), stern=(.80, .74), mid=(-.2, .06), rake=(.45, 1.4, .3), boot=(-.25, .18), low=.90, rows=[(5.5, 13, 1.65, 1.5, .09)], transom=True)
    s.block(-12.8, -6.6, 1.15, None, 2.32, cut=.2); s.block(-5.8, 3.2, 1.35, None, 2.36, cut=.2); s.block(3.2, 7.1, 1.55, None, 2.95, cut=.3); s.block(7.1, 13.0, .92, None, 3.0, cut=.5)
    s.block(3.3, 5.9, 1.1, 2.9, 3.85, cut=.3); s.windows(3.3, 5.9, 1.05, 3.4, .28)
    with s.m.of('glass'):
        for y, f in ((1.12, 1), (-1.12, -1)):
            for x in (3.6, 4.5, 5.1): p = [(x, y, 3.4), (x + .5, y, 3.4), (x + .5, y, 3.7), (x, y, 3.7)]; s.m.poly(p[::-1] if f > 0 else p)
    s.platform(5.9, 7.2, 1.15, 2.95, .6, cut=.2); s.m.mark('house')
    for y in (1.75, -1.75):                                              # the tubes let into the fore deck, spare torpedoes behind them
        with s.m.at((9.9, y * .78, 2.42), rz=-3.5 if y > 0 else 3.5), s.m.core(1): s.m.lathe([(0, -3.6), (.34, -3.5), (.36, -1.0), (.33, 2.9), (.24, 2.95), (0, 2.9)], 8, 'x', caps=False)
        with s.m.at((1.0, y, 2.25)), s.m.of('steel'), s.m.core(1): s.m.lathe([(0, -3.5), (.20, -2.6), (.26, -2.0), (.26, 2.6), (.14, 3.3), (0, 3.5)], 7, 'x', caps=False)
        s.vents([(-1.0, y * .55), (-4.0, y * .45)], .75, .2, 2.3); s.vents([(-6.0, y * .3)], 1.0, .16, 2.3); s.boat(-3.0, y * .0 + .0, 2.75, 3.0, 1.3, .35, davit=False, cover='canvas') if y > 0 else None
        with s.m.of('black'): pipe(s.m, [(-14.8, y, 1.9), (-14.8, y, 2.6)], .25, 6, 'black'); pipe(s.m, [(-15.9, y, 1.9), (-15.9, y, 2.6)], .25, 6, 'black')
    s.platform(-10.5, -7.8, 1.35, 2.55, .85, cut=.5, legs=[(-10, .9, 2.3), (-8.2, .9, 2.3)]); s.gun(-9.2, 2.8, 180, .02, 1.9, shield=False, r=.4)
    s.mast(2.75, 2.4, 8.5, .09, yards=((6.7, 1.6), (7.5, .8))); s.mast(2.65, 8.4, 9.5, .03); s.light(3.8, 3.9, r=.27); s.deckwork(bow=.42, anchors=False); s.m.mark('gear')
    s.M.place('smoke', (-17.0, 0, .5)); return s.done(screws=(0, 1.0, -1.0))


def BoatR():
    s = Ship('BoatR', 41.0, 5.8, 1.7, [(-20.5, 1.75), (-5, 1.85), (5, 2.15), (13, 2.5), (20.5, 2.9)], colours=LIGHT, fore=(2.1, 1.6), aft=(2.6, 2.4), stern=(.62, .5), mid=(-.2, .08), rake=(1.0, 1.6, 1.3), boot=(-.3, .2), low=.92, rows=[(6, 14, 1.75, 1.9, .11), (-12, -6, 1.2, 2.2, .11)], transom=True)
    s.block(-1.8, 1.4, 1.3, None, 2.75, cut=.3); s.block(1.4, 7.6, 1.45, None, 4.15, bridge=True, lean=.05); s.windows(3, 7.5, 1.0, 3.4, .35); s.block(1.4, 3.2, .8, 4.1, 4.9, cut=.2, mat='black'); s.block(9.6, 10.4, .5, None, 3.8, cut=.2); s.platform(3.4, 7.2, 1.4, 4.1, .5)
    s.boat(0, 0, 3.0, 3.6, 1.6, .55, davit=False); s.gun(13.2, cal=.02, L=1.9, shield=False, r=.45); s.gun(-9.0, None, 180, .02, 1.9, shield=False, r=.45); s.mast(4.6, 4.2, 9.6, .07, yards=((7.6, 1.8),)); s.mast(-11.6, 1.8, 5.2, .07)
    winches(s.m, [(-13.6, 0)], 1.8); s.hatches([(-6.6, 0, 1.0, 1.0), (-7.0, 1.6, .8, .7), (15.6, 0, .8, .8)]); s.vents([(-4.0, 1.4), (-4.0, -1.4), (-11, 1.3), (-11, -1.3)], .7, .17)
    for y in (1.35, -1.35):
        crane(s.m, -17.0, y, 1.75, 1.3, 2.4, 180)
        with s.m.at((-15.4, y, 2.0)), s.m.of('steel'): s.m.lathe([(0, -.9), (.24, -.5), (.24, .5), (0, 1.0)], 6, 'x')
        for x in (-18.4, -19.2):
            with s.m.at((x, y * .8, 1.75)), s.m.of('black'): s.m.cyl(.22, 0, .7, 6)
    s.deckwork(bow=.41, anchors=False); s.M.place('smoke', (-19.8, 0, .6)); return s.done(screws=(1.2, -1.2))


def flotilla(name, L, B, T, sheer, rows, up, house, bridge, funnels, masts, guns, tubes, after, rake, stern, flak=(), extra=None):
    """a torpedo boat: forecastle, bridge on its end, funnels, tubes and guns on the centre line"""
    s = Ship(name, L, B, T, sheer, fore=(2.0, 1.5), aft=(2.5, 2.1), stern=stern, mid=(-.14, .08), rake=rake, rows=rows, upper_rows=up)
    for x0, x1, w, z in house: s.block(x0, x1, w, None, z, cut=.4)
    x0, x1, w, z0, z1, z2 = bridge
    s.block(x0, x1, w * .85, None, z0, bridge=True); s.block(x0 + .6, x1, w, z0, z1, bridge=True); s.windows(x0, x1, w * .45, z1 - .95); s.platform(x0 - 1.2, x1 + .1, w * 1.1, z1 - .05, z2 - z1); s.range((x0 + x1) / 2 - .5, z2 - .3, 2.8, .55); s.m.mark('bridge')
    for f in funnels: s.funnel(*f)
    for x, z0, z1, r, k, y, top in masts: s.mast(x, z0, z1, r, k, y, top=top)
    for x, z, b, cal, l in guns: s.gun(x, z, b, cal, l, r=1.35, arc=(-140, 140))
    for x in tubes: s.platform(x - 1.0, x + 1.0, .9, s.top(x) + .1, .1, round_=True); s.tubes(x, 3, 7.2, s.top(x) + .5)
    for x, z, b, y in flak: s.gun(x, z, b, .02 if y else .037, 1.9 if y else 2.4, y, False, r=.45)
    for x0, x1, w, z, wall in after: s.platform(x0, x1, w, z, wall, legs=[(x0 + .8, w * .6, s.top(x0)), (x1 - .8, w * .6, s.top(x1))])
    (extra or (lambda q: None))(s); s.deckwork(bow=.36, breakwater=L * .33); a, b = masts[0], masts[1]
    s.stays([((a[0] - a[4] * 13, 0, a[1] + 13), (L * .45, 0, s.top(L * .45))), ((a[0] - a[4] * 13, 0, a[1] + 13), (b[0], 0, b[2] - 1)), ((b[0], 0, b[2] - 1), (-L * .44, 0, s.top(-L * .44)))]); return s.done(screws=(1.9, -1.9))


def BoatT23():
    def more(s):
        for y in (2.9, -2.9): s.boat(12.8, y, 4.75, 6.6 if y > 0 else 5.2, 1.7, .8); s.boat(-4.1, y, 3.0, 3.2, 1.3, .6, davit=False)
        for x in (3.0,): s.block(x - 1, x + .9, .9, None, 5.4, cut=.2); s.light(x, 5.4, r=.5)
        s.vents([(-9.5, 2.4), (-9.5, -2.4), (6, 2.8), (6, -2.8), (-22, 2.2), (-22, -2.2)], .9, .28); s.hatches([(-34, 0, 1.4, 1.1), (-38, 0, 1.2, 1.1), (36, 0, 1.2, 1.0)])
        for y in (2.0, -2.0):                                            # mine rails, depth charges
            with s.m.of('black'), s.m.fine(): s.m.box(-41, -30, y - .06, y + .06, 2.6, 2.72)
    return flotilla('BoatT23', 87.7, 8.25, 3.65, [(-43.85, 2.6), (-10, 2.6), (15.5, 2.6), (15.5, 4.1), (28, 4.35), (43.85, 4.75)], [(-41, -19, 2.1, 1.6, .16), (17, 38, 3.6, 1.9, .16), (21, 38, 1.9, 1.7, .16)], [(-26, -22, 4.0, 1.2, .16), (18, 22, 5.3, 1.6, .16)],
        [(-26.8, -17.2, 1.7, 3.75), (-26.4, -22.6, 1.6, 4.6), (-16.6, 15.6, 1.9, 3.15), (13, 17.5, 2.9, 4.1)], (17.2, 22.8, 2.6, 6.2, 7.9, 8.9), [(14.6, 3.1, 12.0, 1.85, 1.15, (6.4, .15), .06), (-.6, 3.1, 10.2, 1.35, 1.0, (6.1, .15), .05)],
        [(17.0, 4.2, 23.6, .18, .05, ((18.5, 4.6),), 10.2), (-3.3, 3.2, 15.4, .13, .05, ((11.5, 2.2),), 7.3)], [(26.5, None, 0, .105, 4.4), (-20.3, 3.75, 180, .105, 4.4), (-28.0, None, 180, .105, 4.4)], (7.5, -12.0), [(-8.2, -4.0, 1.5, 4.8, .9)], (1.6, 2.2, 1.6), (.38, .16), [(24, None, 50, 2.6), (24, None, -50, -2.6)], more)


def BoatT24():
    def more(s):
        for y in (2.9, -2.9): s.boat(10.5, y, 4.6, 6.8 if y > 0 else 5.4, 1.7, .8)
        s.block(-2.0, .2, 1.0, None, 5.3, cut=.2); s.light(-.9, 5.4, r=.5); s.platform(-19.5, -17.0, 1.2, 4.6, .8, legs=[(-18.2, .8, 3.2)]); s.vents([(-13, 2.4), (-13, -2.4), (5, 2.8), (5, -2.8), (-25, 2.3), (-25, -2.3)], .9, .28); s.hatches([(-38, 0, 1.4, 1.1), (-42, 0, 1.2, 1.1), (38, 0, 1.2, 1.0)])
        for y in (2.0, -2.0):
            with s.m.of('black'), s.m.fine(): s.m.box(-44, -34, y - .06, y + .06, 2.4, 2.52)
    return flotilla('BoatT24', 92.6, 8.65, 3.52, [(-46.3, 2.5), (-10, 2.45), (15.8, 2.45), (15.8, 4.2), (30, 4.3), (46.3, 4.5)], [(-44, -23, 1.9, 1.9, .16), (18, 42, 3.4, 1.9, .16), (21, 34, 1.6, 2.4, .16)], [(-30, -26, 3.8, 1.2, .16), (18, 22, 5.3, 1.6, .16)],
        [(-30.4, -18.6, 1.7, 3.3), (-30.0, -25.8, 1.6, 4.5), (-18, 15.8, 1.9, 2.95), (8.5, 16, 2.9, 3.9)], (15.2, 21.6, 2.6, 6.2, 7.8, 8.8), [(11.0, 2.9, 11.0, 2.0, 1.2, (6.4, .15), .04), (-4.8, 2.9, 9.9, 1.35, 1.0, (6.1, .15), .03)],
        [(14.8, 4.2, 24.3, .18, .06, ((18.4, 4.6),), 10.8), (-6.6, 3, 15.0, .13, .04, ((11.5, 2.2),), 7.9)], [(27.2, None, 0, .105, 4.4), (-23.0, 3.3, 180, .105, 4.4), (-33.3, None, 180, .105, 4.4)], (4.0, -14.8), [(-11.8, -7.6, 1.5, 4.8, .9)], (1.4, 2.2, 1.5), (.38, .16), [(23.2, None, 40, 2.4), (23.2, None, -40, -2.4)], more)


def BoatT35():
    def more(s):
        for y in (2.9, -2.9): s.boat(8.0, y, 3.9, 6.0 if y > 0 else 5.0, 1.7, .8); s.boat(12.5, y * .5, 5.9, 3.0, 1.2, .5, davit=False)
        s.vents([(-15, 2.4), (-15, -2.4), (3.5, 2.6), (3.5, -2.6)], .9, .28); s.hatches([(-34, 0, 1.4, 1.1), (-37, 0, 1.2, 1.1), (32, 0, 1.2, 1.0)])
        for y in (2.0, -2.0):
            with s.m.of('black'), s.m.fine(): s.m.box(-40, -30, y - .06, y + .06, 2.65, 2.77)
    return flotilla('BoatT35', 84.3, 8.62, 2.83, [(-42.15, 2.65), (-20, 2.65), (3, 2.7), (22.8, 3.1), (22.8, 3.75), (32, 4.0), (42.15, 4.35)], [(-40, -21, 1.9, 1.3, .15), (18, 34, 2.8, 1.9, .15), (19, 30, 1.2, 1.7, .15)], [(14, 23, 4.8, 1.2, .16)],
        [(-24.6, -20.0, 1.7, 4.4), (-11.2, -6.4, 1.6, 4.4), (-20, 6.0, 1.8, 3.2), (6, 12, 2.3, 3.9)], (14.6, 23.0, 2.6, 6.5, 7.4, 8.4), [(7.4, 3.4, 9.6, 1.9, 1.2, (8.4, .15), .0)],
        [(14.7, 6.6, 19.6, .18, .02, ((16.3, 4.4),), 9.9), (-7.0, 4.4, 16.6, .13, .03, ((13.0, 2.2),), None)], [(-28.2, None, 180, .105, 4.4)], (-1.5, -16.4), [(-12.6, -7.4, 1.6, 4.8, .8), (-24.6, -20.0, 1.7, 4.8, .8)], (1.3, 2.0, 1.2), (.42, .2), [(-22.4, 5.1, 180, 0), (17.5, 8.5, 0, 0), (20.5, 6.4, 40, 2.4), (20.5, 6.4, -40, -2.4)], more)


NAMES = dict(BoatM35=(BoatM35, 68.1), BoatS=(BoatS, 34.62), BoatR=(BoatR, 41.0), BoatT23=(BoatT23, 87.7), BoatT24=(BoatT24, 92.6), BoatT35=(BoatT35, 84.3))


def make(name='BoatM35'): return NAMES[name][0]()


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True); n = [a for a in sheet.args() if a and a[0] != '-'][0]; done(make(n), NAMES[n][1], 1024)
