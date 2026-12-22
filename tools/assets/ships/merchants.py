"""Merchant ships, fishing boats, river craft and naval auxiliaries, put together from the same few parts: raised ends, houses, funnel, masts with derricks, hatches, boats. merchants.py NAME [--look]; SPEC below.

Uckermark (and Altmark, Dithmarschen)  178.25 x 22.0 x 9.3 m, Grille 135.1 x 13.5 x 3.8 m: read off the side views at german-navy.de (4 to 5.5 pixels a metre, +-0.3 m)
all others are types, not one ship: Tramp 128 m (three islands, 5000 gross tons), Coaster 58 m, Collier 88 m, Tanker 150 m, OreShip 134 m, Liner 200 m, Passenger 130 m (Baltic and coastal steamer), Ferry 113 m (train ferry of the Baltic),
Trawler 48 m, VBoot (the same with guns, as an escort), FishingBoat 16 m, Tug 30 m, RhineBarge 80 m, DanubeBarge 62 m, PaddleTug 65 m, Lighter 30 m
their measures and layouts: memory of photographs of such ships, typical and not exact. Funnels in plain colours, no names, no company marks, no flags
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from capital import *

BLACK = (.115, .115, .12); GREYH = (.36, .38, .39); WHITE = (.80, .79, .75); BUFF = (.66, .52, .33); BROWN = (.42, .27, .17); GREEN = (.17, .25, .21); RED = (.45, .13, .10); WOOD = (.52, .43, .31)


def merchant(name, L, B, T, sheer, hull=BLACK, upper=WHITE, stack=BLACK, band=None, houses=(), funnels=(), masts=(), hatches=(), boats=(), vents=(), posts=(), bridge=None, guns=(), deck='plate', fore=(2.6, 1.9), aft=(2.6, 1.9), stern=(.50, .12), mid=(-.24, .20), rake=(1.2, 1.6, 3.4), low=1.0, boot=(-.9, .5), rows=None, up=None, cranes=(), lights=(), extra=None, screws=(0,), bow=.42, big=None, anchors=True, staff=True, transom=False):
    """houses: (x0, x1, half breadth, z0 or None, z1, how) as in capital.py; funnels: (x, z0, z1, half length, half breadth, rake); masts: (x, top, booms: [(length, along)]); hatches: (x, length, breadth); posts: pairs of kingposts (x, y, top, boom length)"""
    big = L > 95 if big is None else big; h = max(z for _, z in sheer)
    s = Ship(name, L, B, T, sheer, dict(hull=hull, upper=upper), deck, fore=fore, aft=aft, stern=stern, mid=mid, rake=rake, big=big, low=low, boot=boot, transom=transom, rows=rows if rows is not None else [(-L * .44, -L * .30, h * .72, 1.8, .17), (L * .34, L * .44, h * .72, 1.8, .17)], upper_rows=up or [(-L / 2, L / 2, h + 1.5, 1.8, .2)],
             extra={'stack': sea.painted('stack', stack, wear=.4), 'band': sea.painted('band', band or stack, wear=.3)}); m, top = s.m, s.top
    for x0, x1, w, z0, z1, *how in houses:
        q = how[0] if how else ''; mat = 'wood' if 'o' in q else 'hull' if 'h' in q else 'paint'
        s.block(x0, x1, w, z0, z1, cut='round' if 'r' in q else min(.8, w * .3), bridge='b' in q, roof='deck' if 'd' in q else 'plate', mat=mat)
        if 'v' in q:                                                          # a row of windows along the sides
            for sg in (1, -1):
                with m.of('glass'), m.fine():
                    n = max(1, int((x1 - x0 - 2) / 2.6))
                    for i in range(n): x = x0 + 1.6 + i * (x1 - x0 - 2.4) / n; p = [(x, sg * (w + .03), z1 - 1.5), (x + 1.2, sg * (w + .03), z1 - 1.5), (x + 1.2, sg * (w + .03), z1 - .8), (x, sg * (w + .03), z1 - .8)]; m.poly(p, flip=sg > 0)
        if 'b' in q: s.windows(x0, x1, w * .45, z1 - 1.15, .65)
        if 'w' in q: s.platform(x0 + .2, x1 + .1, w * 1.03, z1 - .1, .95, cut=.8)
    m.mark('houses'); thin = .03 * min(1.0, .35 + L / 90)
    for i, (x, z0, z1, a, b, k) in enumerate(funnels):
        with m.of('stack'): s.funnel(x, z0, z1, a, b, None, k)
        if band:
            e = lambda z: [(x - k * (z - (z0 or 0)) + (a + .05) * math.cos(TAU * j / 14), (b + .05) * math.sin(TAU * j / 14), z) for j in range(14)]; zb = z1 - 1.0 - (z1 - (z0 or top(x))) * .28
            with m.of('band'), m.core(1): m.loft([e(zb), e(zb + (z1 - (z0 or top(x))) * .16)], (False, False))
    boom = lambda x, y, z, l, along, rise=.14: m.tube([(x, y, z), (x + along * l, y * 1.4, z + l * rise)], min(.13, l * .016) + l * .004, 4)
    for x, z1, *booms in masts:
        z0 = top(x); r = .14 + L * .0016; s.mast(x, z0, z1, r, 0, ((z0 + (z1 - z0) * .8, 2.6),) if z1 - z0 > 8 else ())
        if booms:
            with m.core(1): c = min(1.0, L / 58); m.box(x - 1.1 * c, x + 1.1 * c, -1.5 * c, 1.5 * c, z0, z0 + 2.1 * c, False, .05)
            for l, along in booms[0]:
                for y in (1.0, -1.0) if L > 30 else (0,):
                    with m.core(1): boom(x + along * .5, y, z0 + 2.2 * c, l, along)
                    stay(m, (x, 0, z0 + (z1 - z0) * .72), (x + along * (l * .98 + .5), y * 1.4, z0 + 2.2 * c + l * .137), thin)
        for sg in (1, -1):
            for q in (-1.4, 1.4): stay(m, (x, 0, z0 + (z1 - z0) * .78), (x + q, sg * (s.width(x, z0) - .3), z0), thin)
    for x, y, z1, l in posts:
        for sg in (1, -1):
            z0 = top(x); s.m.tube([(x, sg * y, z0), (x, sg * y, z1)], [.34, .26], 7)
            if l: boom(x, sg * y, z0 + 2.0, abs(l), 1 if l > 0 else -1)
        s.poles.append((x, top(x), z1, .5))
        if y > 2: m.tube([(x, -y, z1 - .6), (x, y, z1 - .6)], .13, 4)
    m.mark('masts')
    for x, l, w in hatches:
        z = top(x)
        with m.at((x, 0, z)):
            with m.of('paint' if hull != upper else 'hull'), m.core(1): m.box(-l / 2, l / 2, -w / 2, w / 2, 0, 1.0, False)
            with m.of('canvas'), m.core(1): m.box(-l / 2 + .1, l / 2 - .1, -w / 2 + .1, w / 2 - .1, 1.0, 1.22, False, .12)
            with m.of('wood'), m.fine():
                for i in range(max(2, int(l / 2.2))): q = -l / 2 + (i + .5) * l / max(2, int(l / 2.2)); m.box(q - .08, q + .08, -w / 2, w / 2, 1.22, 1.30, False)
        s.note(x - l / 2, x + l / 2, w / 2, z, z + 1.2, mat='canvas', weight=.7)
        for sg in (1, -1):
            for q in (-1, 1):
                with m.at((x + q * (l / 2 + 1.6), sg * w * .32, z)), m.fine(): c = min(1.0, L / 58); m.box(-.5 * c, .5 * c, -.6 * c, .6 * c, 0, c, False, .1 * c)
    for x, y, z, l in boats:
        for sg in ((1, -1) if y else (1,)): s.boat(x, sg * y, z, l, l * .28, l * .13)
    s.vents([(x, y * sg) for x, y in vents for sg in ((1, -1) if y else (1,))], 1.6 if L > 60 else .8, .38 if L > 60 else .2)
    for x, y, z, hh, reach, yaw in cranes:
        for sg in ((1, -1) if y else (1,)): crane(m, x, sg * y, z, hh, reach, yaw if sg > 0 else 360 - yaw)
    for x, y, z, r in lights: s.light(x, z, y, r)
    for x, y, z, b, cal, l, sh in guns:
        for sg in ((1, -1) if y else (1,)): s.gun(x, z, sg * b if y else b, cal, l, sg * y, shield=sh, r=1.3 if cal > .06 else .6)
    if extra: extra(s)
    if staff: s.deckwork(bow=bow, anchors=anchors)
    else: s.M.place('ensign', (-L * .49, 0, top(-L * .49) + 3.0), turn=math.pi)
    return s.done(screws=screws)


def bul(s, x0, x1, h=1.1, n=6):
    """a bulwark along both sides of the deck"""
    m = s.m
    with m.of('hull'), m.core(1):
        for i in range(n):
            a, b = x0 + (x1 - x0) * i / n, x0 + (x1 - x0) * (i + 1) / n; za, zb = s.top(a, True), s.top(b, False)
            for sg in (1, -1):
                ya, yb = s.width(a, za), s.width(b, zb); p = [(a, sg * ya, za), (b, sg * yb, zb), (b, sg * yb, zb + h), (a, sg * ya, za + h)]; q = [(x, y - sg * .12, z) for x, y, z in p]
                m.poly(p, flip=sg > 0); m.poly(q, flip=sg < 0); m.poly([p[3], p[2], q[2], q[3]], flip=sg > 0)


def catwalk(x0, x1, z):
    def f(s):
        m = s.m; m.box(x0, x1, -.7, .7, z, z + .15)
        for i in range(int((x1 - x0) / 6) + 1): x = x0 + i * 6; [m.tube([(x, y, s.top(x)), (x, y, z)], .09, 3, False) for y in (.6, -.6)]
        with m.of('steel'):
            for y in (2.2, 3.0, -2.2, -3.0):
                with m.core(1): m.tube([(x0, y, s.top(x0) + .5), (x1, y, s.top(x1) + .5)], .2, 5, False)
        for i in range(int((x1 - x0) / 9)):
            for y in (5.0, -5.0):
                with m.at((x0 + 4 + i * 9, y, s.top(x0 + 4 + i * 9))), m.fine(): m.cyl(.8, 0, .7, 8)
    return f


def gallows(s):
    m = s.m
    for x in (9.5, -12.0):
        for sg in (1, -1):
            y = s.width(x, s.top(x)) - .5; z = s.top(x)
            with m.of('black'), m.core(1): m.tube([(x - 1.1, sg * y, z), (x - .7, sg * (y + .2), z + 3.0), (x + .7, sg * (y + .2), z + 3.0), (x + 1.1, sg * y, z)], .14, 5)
    winches(m, [(6.6, 0)], s.top(6.6)); bul(s, -23.0, 11.6); s.boat(-10.6, 0, s.top(-10.6) + 3.6, 5.6, 1.8, .75, davit=False)


def paddles(s):
    m = s.m
    for sg in (1, -1):
        with m.at((-1.0, sg * 5.7, 0)), m.of('paint'), m.core(2): m.prism([(5.0 * math.cos(math.pi * i / 8), 1.0 + 3.9 * math.sin(math.pi * i / 8)) for i in range(9)], -1.7, 1.7)
        s.note(-5.6, 3.6, 1.7, .6, 4.4, sg * 5.7, weight=2)


def liner(s):
    for i in range(9):
        for sg in (1, -1): s.boat(-46 + i * 11.2, sg * 10.6, 20.0, 9.0, 2.6, 1.2)


W = 'w'
SPEC = dict(
    Uckermark=dict(L=178.25, B=22.0, T=9.3, sheer=[(-89, 7.2), (-78, 7.2), (-76, 7.0), (-31, 6.8), (-31, 3.0), (20, 3.2), (54, 4.4), (54, 6.8), (89, 9.6)], hull=BLACK, upper=WHITE, stack=GREYH, houses=[(-77, -43, 7.0, None, 9.8, 'v'), (-72, -32, 5.4, 9.8, 11.4, W), (16, 29.6, 7.2, None, 9.4, 'v'), (18, 29.4, 6.4, 9.4, 12.6, 'v'), (22.6, 29.4, 6.0, 12.6, 16.4, 'b'), (17.6, 29.0, 6.4, 16.3, 16.6, W)],
        funnels=[(-49.8, 10, 18.2, 3.6, 2.4, 0)], masts=[(-30.0, 33.0), (56.6, 34.0, [(17, -1), (18, 1)])], posts=[(-15.4, 3.2, 14.0, 0), (43.0, 3.2, 14.6, 0)], boats=[(-49.0, 7.4, 11.4, 11.0), (-35.4, 7.2, 10.6, 6.6)], cranes=[(12.4, 5.4, 3.6, 7.4, 9.0, 150)], vents=[(-52.6, 4.6), (-41.6, 4.6), (-34.0, 4.6)], extra=catwalk(-30.6, 53.6, 5.6), screws=(4.0, -4.0), rake=(1.6, 2.4, 3.0),
        guns=[(-73.0, 0, 10.0, 180, .15, 6.0, True), (74.0, 0, 9.0, 0, .15, 6.0, True)]),
    Grille=dict(L=135.1, B=13.5, T=3.8, sheer=[(-67.5, 5.2), (-42, 4.0), (0, 4.2), (13, 4.4), (13, 6.4), (36, 6.8), (67.5, 8.0)], hull=(.66, .68, .68), upper=WHITE, stack=(.60, .62, .62), houses=[(-43, -21, 4.4, None, 7.4, 'v'), (-27.6, -23.0, 2.4, 7.4, 10.4, 'r'), (-21, 13, 4.6, None, 6.4), (-4.4, 6.6, 3.8, 6.4, 9.0, 'v'), (13, 36.6, 4.8, None, 9.6, 'v'), (14, 28.8, 4.0, 9.6, 12.4, 'bw')],
        funnels=[(8.6, 8.0, 17.0, 3.0, 2.0, .06)], masts=[(30.0, 34.0), (-22.6, 33.0)], boats=[(-11.8, 4.6, 7.0, 11.0), (9.6, 5.0, 7.0, 6.4)], fore=(1.6, 1.3), aft=(2.0, 1.5), stern=(.22, .05), mid=(-.10, .06), rake=(7.0, 4.0, 9.0), guns=[(39.6, 0, None, 0, .127, 5.0, True), (-31.0, 0, 7.5, 180, .127, 5.0, True), (-45.6, 0, None, 180, .127, 5.0, True)], screws=(3.0, -3.0), rows=[(-58, 50, 2.6, 2.0, .18), (13, 40, 5.2, 2.0, .18)]),
    Tramp=dict(L=128.0, B=16.8, T=7.4, sheer=[(-64, 8.6), (-54, 8.0), (-54, 5.4), (-17, 5.0), (-17, 7.6), (18, 7.6), (18, 5.0), (52, 6.0), (52, 8.8), (64, 9.8)], stack=BLACK, band=(.70, .66, .55), houses=[(-15, 0, 6.2, None, 10.2, 'v'), (-13, -2, 4.4, 10.2, 12.4), (6, 16, 6.8, None, 10.2, 'v'), (7, 15.4, 6.0, 10.2, 12.8, 'v'), (9, 15.2, 5.6, 12.8, 15.4, 'bw'), (-62, -56, 3.4, None, 10.8)],
        funnels=[(-6.0, 12.0, 21.0, 1.9, 1.7, 0)], masts=[(38.0, 27.0, [(13, 1), (13, -1)]), (-38.0, 27.0, [(13, 1), (13, -1)])], hatches=[(46.4, 8, 5.6), (28.4, 11, 6.4), (3.0, 4.4, 5.0), (-26.4, 11, 6.4), (-46.8, 8.4, 5.8)], boats=[(-7.0, 6.6, 11.6, 7.6)], vents=[(-11.6, 3.4), (-2.6, 3.4), (22.4, 3.8), (-21.4, 3.8), (34, 4.6), (-34, 4.6)], posts=[(19.4, 5.4, 14.0, 9), (-19.0, 5.4, 14.0, -9)], extra=lambda s: (bul(s, -53.8, -17.2, 1.2, 5), bul(s, 18.2, 51.8, 1.2, 5))),
    Coaster=dict(L=58.0, B=9.2, T=3.6, sheer=[(-29, 4.4), (-11, 4.0), (-11, 2.4), (22, 2.8), (22, 5.0), (29, 5.8)], hull=GREYH, stack=BUFF, houses=[(-26, -12, 3.2, None, 6.2, 'v'), (-17.6, -12.2, 3.0, 6.2, 8.6, 'bw')], funnels=[(-20.4, 6.0, 11.4, 1.1, .95, .04)], masts=[(5.0, 17.0, [(11, 1), (11, -1)]), (-24.6, 12.0)], hatches=[(13.4, 12, 4.8), (-3.8, 11, 4.8)], boats=[(-22.6, 2.9, 7.0, 4.8)], vents=[(-18.6, 1.8)], extra=lambda s: bul(s, -10.8, 21.8, 1.0, 5), rows=[(-26, -13, 2.8, 1.8, .15)]),
    Collier=dict(L=88.0, B=13.0, T=5.6, sheer=[(-44, 7.2), (-18, 6.4), (-18, 4.0), (6, 4.0), (6, 6.4), (14, 6.4), (14, 4.2), (36, 4.8), (36, 7.0), (44, 7.8)], stack=BLACK, band=RED, houses=[(-41, -20, 4.6, None, 9.0, 'v'), (-34, -23, 3.4, 9.0, 11.0), (6.6, 13.4, 4.8, None, 9.2, 'v'), (7.4, 13.0, 4.4, 9.2, 11.8, 'bw')], funnels=[(-28.0, 11.0, 18.0, 1.5, 1.35, 0)], masts=[(25.0, 23.0, [(9, 1), (9, -1)]), (-6.0, 23.0, [(9, 1), (9, -1)])],
        hatches=[(30.6, 7, 6.6), (19.4, 7, 6.6), (-.4, 8, 6.6), (-12.0, 8, 6.6)], boats=[(-29.0, 4.8, 10.4, 6.6)], vents=[(-24.0, 2.6), (-32.4, 2.6)], extra=lambda s: (bul(s, -17.8, 5.8, 1.1, 4), bul(s, 14.2, 35.8, 1.1, 4)), rows=[(-42, -20, 4.8, 1.8, .16)]),
    Tanker=dict(L=150.0, B=19.4, T=8.6, sheer=[(-75, 8.0), (-38, 7.2), (-38, 4.4), (4, 4.4), (4, 7.0), (18, 7.0), (18, 4.6), (58, 5.4), (58, 8.4), (75, 9.6)], hull=BLACK, stack=BUFF, houses=[(-71, -40, 6.4, None, 9.8, 'v'), (-64, -44, 5.0, 9.8, 12.2, W), (5, 17, 7.6, None, 9.6, 'v'), (7, 16.6, 6.8, 9.6, 12.2, 'v'), (9.4, 16.4, 6.2, 12.2, 14.8, 'bw')], funnels=[(-54.0, 12.0, 20.6, 2.5, 2.0, .03)], masts=[(36.0, 27.0, [(9, -1)]), (-19.0, 27.0, [(9, 1)])],
        boats=[(-54.0, 6.4, 12.8, 7.6), (9.6, 7.8, 10.6, 7.0)], vents=[(-46.6, 3.6), (-60.6, 3.6)], extra=lambda s: (catwalk(-37.6, 3.6, 7.0)(s), catwalk(18.4, 57.6, 7.2)(s)), rows=[(-72, -40, 5.6, 1.9, .17), (60, 70, 6.6, 1.9, .17)]),
    OreShip=dict(L=134.0, B=17.8, T=7.6, sheer=[(-67, 8.6), (-42, 7.8), (-42, 5.4), (26, 5.6), (26, 8.0), (36, 8.0), (36, 6.0), (56, 6.4), (56, 9.0), (67, 10.0)], hull=(.30, .20, .17), stack=BLACK, band=(.60, .55, .30), houses=[(-64, -44, 5.8, None, 10.6, 'v'), (-58, -46, 4.6, 10.6, 13.0), (27, 35.4, 6.6, None, 11.0, 'v'), (28, 35.2, 6.0, 11.0, 13.8, 'bw')], funnels=[(-52.0, 13.0, 21.6, 2.0, 1.8, 0)], masts=[(46.0, 27.0, [(8, 1), (8, -1)]), (8.0, 25.0, [(12, 1), (12, -1)]), (-22.0, 25.0, [(12, 1), (12, -1)])],
        hatches=[(51.4, 6, 8.0), (40.6, 6, 8.0), (18.6, 9, 9.0), (-1.4, 11, 9.0), (-13.4, 9, 9.0), (-32.0, 11, 9.0)], boats=[(-52.0, 6.0, 13.0, 7.4)], vents=[(-48.4, 3.4), (-56.6, 3.4)], extra=lambda s: bul(s, -41.8, 25.8, 1.2, 7)),
    Liner=dict(L=200.0, B=24.4, T=8.8, sheer=[(-100, 10.6), (-60, 10.0), (60, 10.4), (60, 13.0), (100, 15.4)], hull=BLACK, stack=BUFF, houses=[(-74, 62, 11.6, None, 13.2, 'v'), (-68, 54, 11.6, 13.2, 16.0, 'v'), (-60, 50, 10.4, 16.0, 18.8, 'v'), (-52, 46, 8.6, 18.8, 21.4, 'v'), (38, 47, 9.0, 21.4, 24.0, 'bw'), (-44, 30, 5.0, 21.4, 22.6)], funnels=[(16.0, 22.4, 36.6, 4.4, 3.2, .06), (-20.0, 22.4, 36.6, 4.4, 3.2, .06)], masts=[(74.0, 46.0, [(12, 1), (12, -1)]), (-66.0, 44.0, [(11, -1)])],
        hatches=[(82.6, 6, 5.4), (66.0, 7, 6.0), (-80.6, 7, 6.0), (-90.0, 5, 4.6)], vents=[(28.0, 3.6), (-4.0, 3.6), (4.0, 3.6), (-32.0, 3.6), (-40.0, 3.6)], extra=liner, fore=(1.8, 1.4), aft=(2.4, 1.8), mid=(-.18, .12), rake=(3.6, 3.0, 5.0), stern=(.42, .08), rows=[(-94, 92, 5.0, 2.2, .22), (-92, 90, 7.6, 2.2, .22), (62, 88, 10.4, 2.2, .22)], screws=(3.6, -3.6)),
    Passenger=dict(L=130.0, B=15.5, T=5.2, sheer=[(-65, 6.6), (30, 6.4), (30, 8.8), (65, 10.0)], hull=WHITE, stack=BUFF, houses=[(-46, 31, 7.0, None, 9.0, 'v'), (-42, 28, 6.4, 9.0, 11.6, 'v'), (14, 26, 6.0, 11.6, 14.2, 'bw'), (-30, 12, 4.6, 11.6, 12.8)], funnels=[(4.0, 12.6, 21.6, 2.6, 2.0, .05), (-14.0, 12.6, 21.6, 2.6, 2.0, .05)], masts=[(38.0, 30.0, [(8, 1)]), (-48.0, 28.0)], hatches=[(46.0, 6, 4.6)], boats=[(-26.0, 6.4, 13.0, 8.0), (-15.0, 6.4, 13.0, 8.0), (-4.0, 6.4, 13.0, 8.0), (7.0, 6.4, 13.0, 8.0)],
        vents=[(10.4, 2.6), (-6.0, 2.6), (-20.6, 2.6)], fore=(1.8, 1.4), mid=(-.18, .12), rake=(2.0, 2.4, 3.6), rows=[(-60, 56, 4.4, 2.0, .2), (32, 56, 7.4, 2.0, .2)], screws=(2.6, -2.6)),
    Ferry=dict(L=113.0, B=16.2, T=4.9, transom=True, sheer=[(-56.5, 4.2), (-40, 4.2), (-40, 9.0), (34, 9.0), (34, 8.0), (56.5, 9.2)], hull=BLACK, stack=BUFF, houses=[(-34, 28, 6.4, None, 11.6, 'v'), (16, 27, 6.8, 11.6, 14.2, 'bw'), (-28, 12, 4.4, 11.6, 12.6)], funnels=[(6.0, 12.4, 21.4, 2.2, 1.8, .03), (-14.0, 12.4, 21.4, 2.2, 1.8, .03)], masts=[(30.4, 28.0), (-34.6, 27.0)], boats=[(-24.0, 6.2, 12.6, 7.4), (-4.0, 6.2, 12.6, 7.4)], vents=[(11.0, 2.8), (-8.0, 2.8), (-20, 2.8)],
        stern=(.92, .6), aft=(4.0, 2.4), rake=(1.0, 2.0, 1.0), rows=[(-38, 48, 5.6, 2.0, .2)], extra=lambda s: [s.m.tube([(-56, y, 4.32), (-40, y, 4.32)], .08, 3) for y in (-5.2, -3.8, -.7, .7, 3.8, 5.2)], screws=(3.0, -3.0)),
    Trawler=dict(L=48.0, B=8.0, T=4.0, sheer=[(-24, 3.4), (-6, 2.2), (12, 2.8), (12, 4.6), (24, 6.2)], hull=BLACK, upper=(.55, .40, .26), stack=BLACK, band=WHITE, houses=[(-17, 1.4, 2.0, None, 4.8, 'v'), (-1.8, 2.0, 2.0, 4.8, 7.4, 'b')], funnels=[(-5.0, 4.6, 10.6, 1.05, .95, .05)], masts=[(13.0, 17.0, [(7, -1)]), (-14.6, 14.0)], hatches=[(8.6, 2.4, 2.4)], vents=[(-8.6, 1.4)], extra=gallows, bow=.40, rake=(1.0, 1.4, 2.6), rows=[], boot=(-.6, .4), aft=(2.2, 1.7)),
    VBoot=dict(L=48.0, B=8.0, T=4.0, sheer=[(-24, 3.4), (-6, 2.2), (12, 2.8), (12, 4.6), (24, 6.2)], hull=(.50, .525, .535), upper=(.60, .625, .63), stack=(.55, .575, .58), houses=[(-17, 1.4, 2.0, None, 4.8, 'v'), (-1.8, 2.0, 2.0, 4.8, 7.4, 'b'), (-1.6, 2.0, 2.1, 7.3, 7.6, W)], funnels=[(-5.0, 4.6, 10.6, 1.05, .95, .05)], masts=[(9.6, 17.0), (-14.6, 14.0)], vents=[(-8.6, 1.4)], guns=[(16.4, 0, None, 0, .088, 3.8, True), (-10.6, 0, 4.9, 180, .037, 2.2, False), (0, 0, 7.6, 0, .02, 1.6, False)], bow=.42, rake=(1.0, 1.4, 2.6), rows=[], boot=(-.6, .4), aft=(2.2, 1.7),
        extra=lambda s: (bul(s, -23.0, 11.6), s.boat(-13.0, 0, 5.4, 5.0, 1.7, .7, davit=False), [s.vents([(-19.4 - i * .8, y)], .5, .22) for i in range(3) for y in (1.8, -1.8)])),
    FishingBoat=dict(L=16.0, B=4.8, T=1.7, sheer=[(-8, 1.5), (-1, 1.0), (4, 1.3), (8, 2.1)], hull=GREEN, upper=WHITE, deck='deck', houses=[(-5.4, -3.0, 1.0, None, 3.2, 'b')], masts=[(1.4, 8.6, [(4.2, -1)]), (-6.0, 6.0)], hatches=[(-.6, 1.6, 1.4)], extra=lambda s: (bul(s, -7.6, 7.2, .55, 12), pipe(s.m, [(-5.7, 0, 2.6), (-5.7, 0, 4.4)], .09, 5, 'black')), rake=(.5, .8, .9), rows=[], boot=(-.25, .12), stern=(.55, .15), staff=True, bow=.36, anchors=False, fore=(2.2, 1.7), aft=(2.0, 1.6)),
    Tug=dict(L=30.0, B=7.4, T=3.0, sheer=[(-15, 1.9), (-4, 1.5), (6, 2.0), (15, 3.4)], hull=BLACK, upper=(.62, .56, .44), stack=BLACK, band=RED, houses=[(-6.6, 6.4, 1.9, None, 3.9, 'v'), (2.4, 6.0, 1.7, 3.9, 6.3, 'b')], funnels=[(-.6, 3.8, 9.0, 1.0, .95, .03)], masts=[(6.8, 12.0)], extra=lambda s: (bul(s, -14.0, 13.6, .9, 7), winches(s.m, [(-8.4, 0)], 1.7), s.boat(-4.6, 0, 4.5, 3.6, 1.3, .5, davit=False), s.m.tube([(-9.0, -2.8, 1.8), (-9.0, -2.2, 3.4), (-9.0, 2.2, 3.4), (-9.0, 2.8, 1.8)], .12, 5)), rake=(.5, 1.2, 1.6), rows=[], boot=(-.5, .3), stern=(.7, .2), aft=(3.0, 1.8), anchors=False, bow=.36),
    RhineBarge=dict(L=80.0, B=9.4, T=2.3, transom=True, sheer=[(-40, 1.9), (-28, 1.1), (30, 1.1), (40, 2.0)], hull=BLACK, upper=WHITE, houses=[(-35.4, -29.4, 3.2, None, 3.2, 'v'), (-30.6, -28.6, 1.5, 3.2, 5.0, 'b'), (31.6, 34.6, 2.4, None, 2.7)], masts=[(22.0, 11.0), (-20.0, 9.0)], hatches=[(-21.0, 11, 7.0), (-8.6, 11, 7.0), (3.8, 11, 7.0), (16.4, 11, 7.0), (27.2, 6, 6.6)], boats=[(-36.6, 0, 3.2, 4.0)], fore=(5.0, 3.6), aft=(5.0, 3.4), stern=(.35, .12), mid=(-.38, .38), rake=(1.0, 1.6, 1.0), rows=[], boot=(-.35, .2), big=False, bow=.44),
    DanubeBarge=dict(L=62.0, B=8.2, T=1.8, transom=True, sheer=[(-31, 1.8), (-22, 1.2), (22, 1.2), (31, 1.9)], hull=BROWN, upper=(.70, .66, .56), houses=[(-27.4, -22.8, 2.8, None, 3.1, 'v'), (22.8, 26.0, 2.2, None, 2.8)], masts=[(14.0, 9.0)], hatches=[(-15.4, 11, 6.0), (-2.6, 12, 6.0), (10.6, 12, 6.0)], boats=[(-28.6, 0, 3.0, 3.6)], fore=(4.0, 3.0), aft=(4.0, 3.0), stern=(.30, .10), mid=(-.36, .36), rake=(1.6, 1.8, 1.4), rows=[], boot=(-.3, .15), bow=.44),
    PaddleTug=dict(L=65.0, B=8.0, T=1.3, sheer=[(-32.5, 1.9), (-10, 1.3), (12, 1.4), (32.5, 2.4)], hull=BLACK, upper=(.72, .68, .58), stack=BLACK, band=WHITE, houses=[(-14.4, 12.0, 3.2, None, 3.5, 'v'), (6.6, 10.0, 2.4, 3.5, 5.9, 'b'), (-28.0, -21.0, 2.2, None, 2.9, 'v')], masts=[(20.0, 9.0)], fore=(2.6, 2.0), aft=(2.6, 2.0), stern=(.3, .1), rake=(.6, 1.2, 1.4), rows=[], boot=(-.3, .2), bow=.42, screws=(), anchors=False,
        extra=lambda s: (paddles(s), [_stack(s, 3.4, y) for y in (1.5, -1.5)], [_stack(s, -6.4, y) for y in (1.5, -1.5)], s.boat(-17.4, 0, 2.2, 4.6, 1.5, .55, davit=False))),
    Lighter=dict(L=30.0, B=7.0, T=1.8, transom=True, sheer=[(-15, 1.0), (15, 1.1)], hull=BROWN, upper=BROWN, deck='deck', fore=(5.0, 3.4), aft=(5.0, 3.4), stern=(.6, .4), mid=(-.36, .36), rake=(1.0, 1.4, 1.0), rows=[], boot=(-.25, .15), bow=.40, anchors=False, houses=[(-13.4, -11.4, 1.2, None, 2.6)],
        extra=lambda s: [s.m.box(a, b, c, d, .95, 1.75, False) for a, b, c, d in ((-9.6, 10.4, 2.55, 2.75), (-9.6, 10.4, -2.75, -2.55), (-9.6, -9.4, -2.75, 2.75), (10.2, 10.4, -2.75, 2.75))] + [_hold(s, -9.4, 10.2, 2.55)], staff=False),
)


def _stack(s, x, y):
    with s.m.at((0, y, 0)), s.m.of('stack'): funnel(s.m, x, 3.4, 10.0, .85, .8, n=10)
    s.note(x - .8, x + .8, .8, 3.4, 10.0, y, 'stack', 3); s.M.place('smoke' if not any(n == 'smoke' for n, *_ in s.M.places) else f"smoke_{1 + sum(n.startswith('smoke') for n, *_ in s.M.places)}", (x, y, 10.2))


def _hold(s, x0, x1, w):
    """what lies in the open hold: coal"""
    m = s.m; R = random.Random(3); n, k = 8, 3; P = [[(x0 + (x1 - x0) * i / n, -w + 2 * w * j / k, 1.2 if i in (0, n) or j in (0, k) else 1.5 + R.random() * .8) for j in range(k + 1)] for i in range(n + 1)]
    with m.of('black'), m.core(1):
        for i in range(n):
            for j in range(k): m.quad(P[i][j], P[i + 1][j], P[i + 1][j + 1], P[i][j + 1])


def make(name='Tramp'): return merchant(name, **SPEC[name])


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True); n = [a for a in sheet.args() if a and a[0] != '-'][0]; done(make(n), SPEC[n]['L'], 2048 if SPEC[n]['L'] > 100 else 1024)
