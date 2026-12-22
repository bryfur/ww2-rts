"""Sailing craft, river craft with cargo, landing barges, buoys, lightship, and small warships that were still missing. smallcraft.py NAME [--look]; NAMES below.

BoatF     fleet escorts F1 to F10, 76.0 x 8.8 x 3.2 m; Bremse  gunnery training ship, 103.6 x 9.5 x 2.85 m: read off the side views at german-navy.de (4 and 7 pixels a metre, +-0.3 m)
BoatM15   minesweepers of 1915/16, many still in service in 1939, 58.4 x 7.3 x 2.3 m; Mazur  gunnery training ship, 62.3 x 6.3 x 2.6 m; Nieuchwytny  heavy river patrol boat, 41.1 x 5.2 x .4 m;
CutterKU  armoured river cutter KU 30, 16.5 x 2.9 x .4 m; Baltyk  the hulk of the old cruiser D'Entrecasteaux at Gdynia, 117 x 17.9 x 7.5 m      measures and layout from memory, +-10 per cent
Prahm     landing barge type A of 1940, rebuilt from a peniche, 38.5 x 5.05 m, with its ramp      measures from memory
Galeas, Smack, Tjalk, ThamesBarge, Caique: typical sailing craft of the Baltic and North Sea and the Aegean, sails set; BargeCoal, BargeTimber, BargeGrain: river barges with cargo in the hold; TankBarge; LogRaft: timber floated down the Vistula
Lightship; BuoyCan, BuoyCone, BuoyLight, BuoyMooring, BuoySpar; SeaMine: a moored mine that has come adrift              all of these: memory of photographs, typical and not one particular
No names, numbers or flags; tones ours."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from merchants import *
from merchants import _hold
from destroyers import POL, destroyer
from german_small import flotilla

TAN, CREAM = (.42, .20, .13), (.72, .67, .56)


def F1():
    def more(s):
        for y in (2.9, -2.9): s.boat(6.4, y, 5.0, 6.4 if y > 0 else 5.2, 1.7, .8)
        s.vents([(-11, 2.3), (-11, -2.3), (0, 2.5), (0, -2.5)], .9, .26); s.hatches([(-31, 0, 1.3, 1.1), (-34.6, 0, 1.2, 1.0), (30.6, 0, 1.1, 1.0)])
        for y in (2.4, -2.4): s.vents([(-33.0 - i * .8, y) for i in range(4)], .7, .24)
    return flotilla('BoatF', 76.0, 8.8, 3.2, [(-38, 3.5), (0, 3.7), (20, 4.0), (38, 4.8)], [(-35, 34, 2.4, 1.9, .16), (-34, 30, .9, 2.2, .16)], [(13, 20, 5.4, 1.6, .16)], [(-15.0, 13.6, 2.0, 4.6), (-15.2, -10.0, 1.7, 6.2)], (13.4, 20.4, 2.6, 6.2, 7.6, 9.4), [(8.7, 4.5, 10.8, 1.4, 1.05, None, .06), (-7.0, 4.5, 9.0, 1.4, 1.05, None, .03)],
        [(13.2, 4.2, 26.0, .18, .05, ((19.2, 4.2),), 12.2), (-15.2, 6.2, 15.2, .13, .04, ((12.0, 2.2),), None)], [(26.0, None, 0, .105, 4.4), (-24.0, None, 180, .105, 4.4)], (), [], (1.8, 2.2, 1.6), (.40, .16), [(-12.6, 6.3, 180, 0), (22.4, None, 60, 2.6), (22.4, None, -60, -2.6)], more)


def Bremse():
    G = dict(hull=(.50, .525, .535), upper=(.62, .645, .65))
    return destroyer('Bremse', 103.6, 9.5, 2.85, (3.0, 3.0, 5.1, 5.6), G, (20.4, 29.6, 2.9, (2.5, 4.2, 5.8)), [(17.0, 12.6, 1.45, 1.2, .0), (-10.2, 12.4, 1.45, 1.2, .0)], [(20.6, 25.4, 0), (-17.6, 14.0, 0)], [(33.8, .2, 0, 'h', 5.4), (1.6, 2.4, 0, 'h', 5.4), (-28.6, 2.4, 180, 'h', 5.4), (-35.4, .2, 180, 'h', 5.4)], [], houses=[(-31.0, 14.0, 2.6, 2.3), (-24.4, -16.6, 2.0, 5.4)],
        boats=[(-5.0, 3.5, 6.6), (7.4, 3.6, 7.4)], lights=[], flak=[(-14.0, 1.6, 2.4, .037, 100), (31.0, 2.6, .1, .037, 40)], brk=14.0, rake=(.4, 2.4, 5.0), stern=(.40, .16), cal=.127)


def M15():
    s = Ship('BoatM15', 58.4, 7.3, 2.3, [(-29.2, 2.0), (12, 2.0), (12, 3.8), (29.2, 4.6)], fore=(2.0, 1.6), aft=(2.4, 2.0), stern=(.45, .2), mid=(-.15, .10), rake=(.6, 1.8, 1.2), rows=[(-26, -10, 1.2, 1.7, .14), (13, 25, 2.9, 1.8, .14)])
    s.block(-13.0, 12.2, 1.7, None, 3.9, cut=.4); s.block(11.6, 16.4, 2.1, None, 6.0, bridge=True); s.windows(11.6, 16.4, 1.0, 5.0); s.platform(10.8, 16.4, 2.3, 5.9, .95)
    s.funnel(7.0, 3.8, 9.6, .85, .8, None, .03); s.funnel(.0, 3.8, 9.4, .85, .8, None, .03); s.mast(10.4, 3.8, 18.0, .15, .04, ((13.6, 3.6),), top=9.8); s.mast(-12.6, 3.8, 13.0, .12, .03, ((10.4, 2.2),))
    s.gun(20.6, None, 0, .105, 4.0, shield=True, r=1.3); s.gun(-15.8, None, 180, .105, 4.0, shield=True, r=1.3); s.gun(-9.0, 4.0, 180, .02, 1.7, shield=False, r=.45); winches(s.m, [(-21.4, 0)], 2.0)
    for y in (2.5, -2.5): s.boat(-5.4, y, 3.3, 5.6, 1.6, .75); crane(s.m, -27.4, y * .8, 2.0, 1.5, 2.6, 180)
    s.vents([(3.6, 1.1), (3.6, -1.1), (-3.4, 1.1), (-3.4, -1.1)], .9, .22, 3.8); s.hatches([(-18.6, 0, 1.0, .9), (-24.0, 0, 1.0, .9), (24.4, 0, .9, .8)]); s.deckwork(bow=.41); s.stays([((9.9, 0, 15.6), (27, 0, 4.7)), ((9.9, 0, 15.6), (-12.8, 0, 12.4))]); return s.done(screws=(1.5, -1.5))


def Mazur():
    def more(s): s.vents([(-9, 1.8), (-9, -1.8), (-2, 2.0), (-2, -2.0)], .8, .22)
    return flotilla('Mazur', 62.3, 6.3, 2.6, [(-31.1, 2.0), (13.0, 2.0), (13.0, 3.7), (31.1, 4.3)], [(-28, -8, 1.3, 1.7, .14), (14, 26, 2.9, 1.8, .14)], [(13, 19, 5.0, 1.6, .14)], [(-20.0, 13, 1.5, 3.2)], (13.4, 19.0, 2.0, 5.4, 7.0, 8.0), [(5.2, 3.1, 9.4, 1.9, 1.1, None, .05)], [(12.6, 3.6, 18.0, .14, .05, ((14.0, 3.4),), None), (-10.4, 3.2, 12.4, .11, .04, ((10.0, 2.0),), None)],
        [(22.8, None, 0, .075, 3.6), (-14.4, 3.3, 180, .075, 3.6), (-22.6, None, 180, .075, 3.6)], (), [], (.6, 1.8, 1.4), (.38, .16), [(-4.6, 3.3, 180, 0)], more)


RIVER = dict(hull=(.37, .41, .36), upper=(.42, .46, .40)); PT = lambda r: [(r * .92, r * .38), (r * .66, r * .75), (0, r), (-r * .66, r * .75), (-r * .92, r * .38)]


def Nieuchwytny():
    s = Ship('Nieuchwytny', 41.1, 5.2, .5, [(-20.5, 1.0), (0, .9), (20.5, 1.2)], colours=RIVER, fore=(2.4, 2.2), aft=(3.0, 2.8), stern=(.55, .45), mid=(-.25, .16), rake=(1.0, .8, .5), boot=(-.1, .08), low=.96, transom=True)
    s.block(-12.0, 6.4, 1.8, None, 2.5, cut=.4); s.block(2.6, 6.2, 1.2, 2.5, 4.2, cut=.4); s.windows(2.6, 6.2, .6, 3.5, .25); s.turret(10.2, 1.2, 1.05, 1.1, ((0,), 1.9, .037, .5), 0, (-150, 150), PT(1.1), up=(-5, 40), base=.2, recoil=.2); s.turret(-7.0, 2.6, .9, 1.0, ((0,), 1.9, .037, .4), 180, (-150, 150), PT(.95), up=(-5, 60), base=.1, recoil=.2)
    s.mast(1.4, 2.5, 8.6, .07, 0, ((7.0, 1.4),)); s.funnel(-3.0, 2.5, 3.9, .4, .4, None, 0); s.light(4.4, 4.2, r=.28); s.boat(-15.0, 0, 1.5, 3.4, 1.3, .5, davit=False); s.hatches([(15.0, 0, .8, .7), (-18.0, 0, .8, .7)]); s.deckwork(bow=.42, anchors=False); return s.done(screws=(.9, -.9))


def KU():
    s = Ship('CutterKU', 16.5, 2.9, .4, [(-8.2, .7), (0, .6), (8.2, .9)], colours=RIVER, fore=(2.2, 2.0), aft=(3.0, 2.8), stern=(.6, .5), mid=(-.25, .12), rake=(.8, .5, .3), boot=(-.08, .06), low=.95, transom=True)
    s.block(-4.6, 3.6, 1.05, None, 1.5, cut=.3); s.block(-1.0, 1.0, .75, 1.5, 2.2, cut=.25); s.turret(2.2, 1.6, .62, .7, ((0,), 1.3, .037, .3), 0, (-160, 160), PT(.66), up=(-5, 30), base=.05, recoil=.15); s.turret(-3.0, 1.6, .5, .6, ((0,), .7, .012, .25), 180, (-160, 160), PT(.54), up=(-5, 40), base=.05, recoil=.05)
    s.mast(-1.2, 1.5, 3.6, .03); s.hatches([(6.0, 0, .5, .5), (-6.4, 0, .6, .6)]); s.deckwork(bow=.42, anchors=False); return s.done()


def Baltyk():
    s = Ship('Baltyk', 117.0, 17.9, 7.5, [(-58.5, 6.0), (0, 6.0), (58.5, 6.6)], colours=POL, deck='deck', fore=(2.0, 1.6), aft=(2.2, 1.8), stern=(.25, .08), rake=(-3.0, 2.4, 4.0), big=True, low=1.0, rows=[(-52, 52, 4.2, 1.9, .18), (-48, 48, 2.0, 2.2, .18)], upper_rows=[(-40, 40, 7.6, 1.9, .2)])
    s.block(-40, 36, 6.6, 6.0, 8.6, cut=1.4); s.block(16, 32, 5.0, 8.6, 11.2, cut=1.0); s.block(20, 30, 4.0, 11.2, 13.6, bridge=True); s.windows(20, 30, 1.8, 12.6); s.block(-36, -16, 5.0, 8.6, 11.0, cut=1.0); s.platform(18, 31, 4.6, 13.5, 1.0)
    for x in (9.0, -4.0): s.funnel(x, 8.6, 20.6, 2.2, 1.9, None, 0)
    s.mast(22.0, 13.6, 30.0, .45, 0, ((24.0, 6.0),)); s.mast(-26.0, 11.0, 28.0, .4, 0, ((22.0, 5.0),))
    for x, y in ((12, 5.6), (0, 5.6), (-10, 5.6), (-20, 5.6)): s.boat(x, y, 9.4, 8.0, 2.2, 1.0); s.boat(x, -y, 9.4, 8.0, 2.2, 1.0)
    s.vents([(x, y) for x in (4, -9, -14) for y in (2.8, -2.8)], 1.6, .45, 8.6); s.hatches([(44, 0, 2, 1.6), (-46, 0, 2, 1.6), (-50, 2, 1.6, 1.2)]); s.deckwork(bow=.42); s.stays([((22, 0, 27), (52, 0, 6.6)), ((22, 0, 27), (-26, 0, 26))]); return s.done(screws=())


# ---- under sail
def sail(m, pts, mat='sail', belly=.0):
    """a sail between its corners, seen from both sides, with a little belly to port"""
    if (V(pts[1]) - V(pts[0])).cross(V(pts[2]) - V(pts[1])).y < 0: pts = pts[::-1]
    m.sails = getattr(m, 'sails', []) + [pts]; c = sum((V(p) for p in pts), V((0, 0, 0))) / len(pts); c = c + V((0, belly, 0)); n = len(pts)
    with m.of(mat), m.core(2):
        for i in range(n):
            a, b = pts[i], pts[(i + 1) % n]; m.poly([a, b, c]); m.poly([V(b) + V((0, -.03, 0)), V(a) + V((0, -.03, 0)), c + V((0, -.03, 0))])


def sailer(name, L, B, T, sheer, hull, sailcloth, rig, house=(), deck='deck', bowsprit=0, leeboards=False, hold=(), rake=(1.4, 1.2, 1.0), upper=WHITE, fore=(2.4, 1.8), aft=(2.4, 1.8), stern=(.5, .15), mid=(-.18, .14)):
    """rig: masts [(x, height, gaff: (boom length, gaff length, gaff height of the throat, peak) or None, topsail?, spritsail?)], jibs between bowsprit and first mast"""
    s = Ship(name, L, B, T, sheer, dict(hull=hull, upper=upper), deck, fore=fore, aft=aft, stern=stern, mid=mid, rake=rake, boot=(-.3, .15), rows=[], extra={'sail': sea.painted('sail', sailcloth, wear=.0, streak=.6)}); m = s.m; t = s.top
    bul(s, -L * .47, L * .44, .55, 10)
    for x0, x1, w, h in house: s.block(x0, x1, w, None, t((x0 + x1) / 2) + h, cut=.25)
    for x, l, w in hold: s.hatches([(x, 0, l, w)])
    for x, h, g, up in rig:
        z = t(x); mast(m, x, z, z + h, .07 + L * .0035, .06, n=6); s.poles.append((x, z, z + h, .18)); bl, gl, zt, zp = g; a = 9; ca, sa = math.cos(math.radians(a)), math.sin(math.radians(a)); P = lambda d, zz: (x - .15 - d * ca, d * sa, z + zz)
        with m.of('wood'): m.tube([P(0, 1.3), P(bl, 1.7)], .07, 5); m.tube([P(0, zt), P(gl, zp)], .06, 5)
        sail(m, [P(.1, 1.45), P(bl * .97, 1.85), P(gl * .97, zp - .1), P(.1, zt - .1)], belly=bl * .05)
        if up: sail(m, [P(.05, zt + .25), P(gl * .92, zp + .12), P(.05, h - .3)], belly=.1)
    x, h, *_ = rig[0]; z = t(x); tip = L / 2 + bowsprit
    if bowsprit:
        with m.of('wood'), m.core(1): m.tube([(L * .40, 0, t(L * .40) + .5), (tip, 0, t(L / 2) + .9)], .09, 5)
    for k, (f, u) in enumerate(((.98, .88), (.45, .70)) if bowsprit > 1.5 else ((.9, .8),)):
        e = L * .46 + (tip - L * .46) * f; q = (e, 0, t(L * .45) + .7); sail(m, [q, (x + .2, 0, z + h * u), (x + .5 + k * .6, -.7, z + 1.5)], belly=-.35)
    for sg in (1, -1):
        for d in (-1.0, .2): stay(m, (x, 0, z + h * .85), (x + d, sg * (s.width(x + d, z) - .1), z + .4), .02)
        if leeboards:
            with m.of('wood'), m.core(1), m.at((L * .02, sg * (B / 2 + .10), .2), ry=12): m.prism([(-.9, -1.8), (.2, -2.2), (1.2, -1.6), (.5, 1.2), (-.5, 1.2)], -.06, .06)
    s.deckwork(bow=.36, anchors=False); M = s.done(screws=())
    for level in (2, 3):
        with m.last(level), m.of('sail'):
            for p in m.sails: m.poly(p); m.poly([V(q) + V((0, -.05, 0)) for q in p[::-1]])
    return M


SAILS = dict(
    Galeas=dict(L=28.0, B=7.0, T=2.6, sheer=[(-14, 2.4), (0, 1.5), (14, 2.8)], hull=BLACK, sailcloth=CREAM, rig=[(4.6, 17.0, (9.6, 6.6, 9.6, 12.4), True), (-7.2, 13.6, (6.6, 4.4, 7.4, 9.6), True)], house=[(-11.6, -8.6, 1.6, 1.1)], bowsprit=4.4, hold=[(-1.6, 5.4, 2.6)]),
    Smack=dict(L=12.0, B=4.0, T=1.3, sheer=[(-6, 1.3), (0, .8), (6, 1.5)], hull=(.20, .16, .12), sailcloth=TAN, rig=[(1.6, 9.0, (6.4, 4.4, 5.0, 7.0), True)], house=[(3.2, 4.6, .8, .5)], bowsprit=2.6, hold=[(-1.2, 1.6, 1.2)], rake=(.6, .6, .5)),
    Tjalk=dict(L=22.0, B=5.0, T=1.4, sheer=[(-11, 1.6), (0, .7), (11, 1.9)], hull=BLACK, sailcloth=TAN, rig=[(3.4, 14.0, (9.0, 3.6, 9.4, 11.4), False)], house=[(-9.4, -6.6, 1.7, .9)], bowsprit=2.0, leeboards=True, hold=[(-1.6, 7.0, 3.0)], fore=(4.4, 3.0), aft=(4.4, 3.0), stern=(.5, .2), mid=(-.32, .30), rake=(.3, .5, .3)),
    ThamesBarge=dict(L=26.0, B=6.4, T=1.5, sheer=[(-13, 1.5), (0, 1.0), (13, 1.8)], hull=BLACK, sailcloth=TAN, rig=[(5.0, 15.0, (9.4, 9.0, 8.6, 14.4), True), (-10.4, 7.0, (3.2, 2.2, 4.0, 5.4), False)], house=[(-9.2, -6.4, 1.6, .7)], bowsprit=3.6, leeboards=True, hold=[(-1.6, 6.4, 3.4), (8.0, 2.2, 2.2)], fore=(4.0, 3.0), aft=(5.0, 3.6), stern=(.7, .4), mid=(-.34, .28), rake=(.2, .4, .3)),
    Caique=dict(L=15.0, B=4.6, T=1.6, sheer=[(-7.5, 1.9), (0, .9), (7.5, 2.0)], hull=(.74, .74, .70), sailcloth=CREAM, rig=[(1.8, 9.4, (6.6, 4.6, 5.4, 7.4), False)], house=[(-5.4, -3.2, 1.2, 1.4)], bowsprit=2.8, hold=[(-.8, 2.0, 1.6)], rake=(1.6, .8, 1.2)))


# ---- barges
def cargo_barge(name, what, L=62.0, B=8.2, T=1.9, hull=BLACK):
    def fill(s):
        m = s.m; w = B / 2 - .75; x0, x1 = -L * .32, L * .36; z = 1.1
        for a, b, c, d in ((x0, x1, w, w + .18), (x0, x1, -w - .18, -w), (x0 - .18, x0, -w - .18, w + .18), (x1, x1 + .18, -w - .18, w + .18)):
            with m.core(2 if b - a > 1 else 1): m.box(a, b, c, d, z - .1, z + .95, False)
        R = random.Random(name)
        if what == 'coal':
            for i in range(3): a = x0 + .4 + i * (x1 - x0) / 3; _heap(m, a, a + (x1 - x0) / 3 - .8, w - .1, z + .3, z + 1.9, 'black', R)
        elif what == 'grain':
            with m.of('canvas'), m.core(2):
                m.hexa([(x0, -w, z + .8), (x1, -w, z + .8), (x1, w, z + .8), (x0, w, z + .8)], [(x0 + .6, -.3, z + 1.8), (x1 - .6, -.3, z + 1.8), (x1 - .6, .3, z + 1.8), (x0 + .6, .3, z + 1.8)], False)
            with m.of('wood'), m.fine(): [m.box(q - .06, q + .06, -w, w, z + .85, z + .93, False) for q in [x0 + 2 + i * 2.6 for i in range(int((x1 - x0) / 2.6))]]
        else:
            for i in range(3):
                a = x0 + .5 + i * (x1 - x0) / 3; b = a + (x1 - x0) / 3 - 1.0
                for j in range(4):
                    y = -w + .5 + j * (2 * w - 1.0) / 3.2; h = R.uniform(1.5, 2.4)
                    with m.of('wood'), m.core(2 if j in (1, 2) else 1): m.box(a + R.uniform(0, .4), b - R.uniform(0, .5), y, y + (2 * w - 1) / 3.6, z, z + h, False, .04)
        s.note(x0, x1, w, z, z + 1.7, mat={'coal': 'black', 'grain': 'canvas', 'timber': 'wood'}[what], weight=3)
    return merchant(name, L, B, T, [(-L / 2, 1.8), (-L * .36, 1.1), (L * .36, 1.1), (L / 2, 1.9)], hull=hull, upper=(.70, .66, .56), houses=[(-L * .46, -L * .37, B * .34, None, 3.0, 'v')], masts=[(L * .40, 8.0)], boats=[(-L * .47, 0, 2.9, 3.6)], fore=(4.0, 3.0), aft=(4.0, 3.0), stern=(.30, .10), mid=(-.36, .36), rake=(1.4, 1.8, 1.4), rows=[], boot=(-.3, .15), big=False, bow=.45, extra=fill, transom=True)


def _heap(m, x0, x1, w, z0, z1, mat, R, n=6, k=4):
    P = [[(x0 + (x1 - x0) * i / n, -w + 2 * w * j / k, z0 if i in (0, n) or j in (0, k) else z0 + (z1 - z0) * (R.uniform(.55, 1.0) if j == k // 2 else R.uniform(.3, .65))) for j in range(k + 1)] for i in range(n + 1)]
    with m.of(mat), m.core(1):
        for i in range(n):
            for j in range(k): m.quad(P[i][j], P[i + 1][j], P[i + 1][j + 1], P[i][j + 1])


def TankBarge():
    def pipes(s):
        for y in (.6, -.6):
            with s.m.of('steel'), s.m.core(1): s.m.tube([(-20, y, 1.7), (24, y, 1.7)], .14, 5)
        for x in range(-18, 25, 7):
            for y in (2.0, -2.0):
                with s.m.at((x, y, 1.1)): s.m.cyl(.6, 0, .55, 8)
    return merchant('TankBarge', 67.0, 8.4, 2.1, [(-33.5, 1.8), (-24, 1.1), (24, 1.1), (33.5, 1.9)], hull=GREYH, upper=WHITE, houses=[(-30.4, -24.4, 2.9, None, 3.2, 'v'), (-26.0, -24.2, 1.4, 3.2, 5.0, 'b')], masts=[(20.0, 8.0)], boats=[(-31.6, 0, 3.0, 3.6)], fore=(4.4, 3.2), aft=(4.4, 3.2), stern=(.30, .10), mid=(-.38, .38), rake=(1.2, 1.8, 1.2), rows=[], boot=(-.3, .15), big=False, bow=.45, extra=pipes, transom=True)


def Prahm():
    def fill(s):
        m = s.m; w = 2.05; x0, x1 = -11.0, 14.6
        with m.of('dark'), m.core(1): m.quad((x0, -w, 1.38), (x1, -w, 1.38), (x1, w, 1.38), (x0, w, 1.38))
        for a, b, c, d in ((x0, x1, w, w + .15), (x0, x1, -w - .15, -w), (x0 - .15, x0, -w - .15, w + .15)):
            with m.core(2 if b - a > 1 else 1): m.box(a, b, c, d, 1.3, 2.2, False)
        with m.of('wood'), m.core(2): m.hexa([(14.2, -1.7, 1.5), (18.8, -1.7, 1.9), (18.8, 1.7, 1.9), (14.2, 1.7, 1.5)], [(14.2, -1.7, 1.66), (18.8, -1.7, 2.06), (18.8, 1.7, 2.06), (14.2, 1.7, 1.66)])
        with m.of('wood'), m.fine(): [m.box(x, x + .15, -1.7, 1.7, 1.66 + (x - 14.2) * .087, 1.74 + (x - 14.2) * .087, False) for x in (14.8, 15.8, 16.8, 17.8)]
        s.M.place('load', (2.0, 0, 1.4)); s.note(x0, x1, w, 1.3, 2.2)
        s.gun(-13.4, 3.4, 180, .0079, 1.0, shield=False, r=.35)
    return merchant('Prahm', 38.5, 5.05, 1.5, [(-19.2, 1.5), (0, 1.3), (19.2, 1.5)], hull=(.44, .46, .47), upper=(.50, .52, .52), houses=[(-17.4, -12.0, 1.9, None, 3.4, 'v')], masts=[(-11.6, 6.0)], fore=(6.0, 4.4), aft=(6.0, 4.4), stern=(.6, .4), mid=(-.42, .42), rake=(.4, .5, .4), rows=[], boot=(-.3, .12), big=False, bow=.47, extra=fill, transom=True, anchors=False)


def LogRaft():
    """floats of tree trunks behind one another, with a hut and sweeps"""
    s = Ship('LogRaft', 72.0, 7.4, .35, [(-36, .02), (36, .02)], dict(hull=WOOD, upper=WOOD), 'deck', transom=True, fore=(8, 8), aft=(8, 8), stern=(.98, .98), mid=(-.49, .49), rake=(.1, .1, .1), boot=(-.1, .01), rows=[]); m = s.m; R = random.Random(8); m.f, m.mat, m.smooth, m.plate, m.size, m.deep = [], [], [], [], [], []
    for i in range(6):
        x = -36 + i * 12.2
        for j in range(16):
            y = -3.5 + j * .46; a = x + R.uniform(0, .7); r = R.uniform(.17, .23)
            with m.of('wood' if j % 3 else 'log'), m.core(1): m.tube([(a, y, .02), (a + R.uniform(10.4, 11.2), y + R.uniform(-.05, .05), .02)], r, 6)
        with m.of('log'):
            for q in (1.4, 9.4): m.tube([(x + q, -3.7, .28), (x + q, 3.5, .28)], .08, 5)
    with m.of('wood'), m.core(2): m.hexa([(-4, -1.2, .3), (-.6, -1.2, .3), (-.6, 1.2, .3), (-4, 1.2, .3)], [(-4, -.1, 2.2), (-.6, -.1, 2.2), (-.6, .1, 2.2), (-4, .1, 2.2)], False)
    for x in (35, -35):
        with m.of('wood'), m.core(1): g = 1 if x > 0 else -1; m.tube([(x - 3 * g, .5, 1.6), (x + 5 * g, .2, .05)], .07, 5); m.tube([(x - .6 * g, .4, .2), (x - .6 * g, .4, 1.15)], .08, 5)
    for level in (2, 3):
        with m.last(level):
            for i in range(6):
                x = -36 + i * 12.2; m.material = 'wood' if i % 2 else 'log'; m.quad((x, -3.7, .22), (x + 11.4, -3.7, .22), (x + 11.4, 3.6, .22), (x, 3.6, .22))
            with m.of('wood'): m.box(-4, -.6, -.9, .9, .3, 1.8, False)
    M = s.M; M.materials['log'] = sea.painted('log', (.40, .30, .20), wear=0, streak=.5); M.places = []; M.place('wake', (-36, 0, 0), turn=math.pi); M.ship = s; quota(M, ()); M.FAR = {1: {'hull': 1500}, 2: {'hull': 100}, 3: {'hull': 60}}; return M


def Lightship():
    def lamp(s):
        m = s.m
        with m.at((-1.0, 0, 0)):
            with m.of('hull'), m.core(2): m.lathe([(.75, 3.0), (.55, 11.6)], 8, caps=False)
            m.lathe([(0, 11.35), (1.3, 11.4), (1.4, 11.6), (1.4, 12.4), (1.28, 12.4), (1.28, 11.75), (0, 11.75)], 10)
            with m.of('glass'), m.core(2): m.lathe([(1.0, 11.8), (1.0, 13.6)], 10, caps=False)
            with m.of('hull'), m.core(2): m.lathe([(1.2, 13.6), (.7, 14.4), (0, 14.7)], 10)
        s.poles.append((-1.0, 3, 14.6, .9))
    return merchant('Lightship', 45.0, 7.6, 3.6, [(-22.5, 3.4), (0, 2.6), (22.5, 4.2)], hull=(.55, .12, .09), upper=WHITE, houses=[(-14.0, 9.0, 2.5, None, 4.9, 'v'), (4.6, 8.6, 1.9, 4.9, 7.0, 'b')], funnels=[(-8.0, 4.9, 9.0, .7, .6, 0)], stack=BUFF, masts=[(15.6, 13.0), (-17.0, 12.0)], boats=[(-4.6, 2.3, 5.9, 5.0)], vents=[(-11.0, 1.3)], rake=(1.6, 1.4, 1.6), rows=[(-19, 19, 1.7, 2.0, .15)], boot=(-.4, .3), extra=lamp, bow=.42)


# ---- buoys
def buoy(name, colour, shape):
    M = Model(name, sea.common(colour, colour, extra={'white': sea.painted('white', (.80, .79, .75), wear=.5)})); m = M.part('hull')
    with m.of('hull'), m.core(2):
        if shape == 'can': m.lathe([(0, -1.6), (.7, -1.2), (1.05, -.2), (1.05, .35), (.80, .55), (.80, 2.4), (0, 2.4)], 10)
        elif shape == 'cone': m.lathe([(0, -1.6), (.7, -1.2), (1.05, -.2), (1.05, .35), (.95, .55), (.12, 2.7), (0, 2.75)], 10)
        elif shape == 'light':
            m.lathe([(0, -2.2), (.6, -1.9), (1.5, -.5), (1.5, .55), (.4, .8), (0, .8)], 12)
        elif shape == 'mooring': m.lathe([(0, -1.0), (1.4, -1.0), (1.6, -.8), (1.6, .75), (1.45, .95), (0, .95)], 14)
        elif shape == 'spar': m.lathe([(0, -2.6), (.32, -2.4), (.32, .4), (.14, 3.4), (0, 3.4)], 8)
        else: m.lathe([(0 if i in (0, 8) else .55 * math.sin(math.pi * i / 8), -.55 * math.cos(math.pi * i / 8) + .12) for i in range(9)], 12)
    if shape == 'light':
        with m.core(1): [m.tube([(1.0 * math.cos(a), 1.0 * math.sin(a), .6), (.35 * math.cos(a), .35 * math.sin(a), 3.6)], .06, 4) for a in (.8, 2.37, 3.94, 5.5)]; m.lathe([(.42, 3.6), (.42, 3.7), (0, 3.72)], 8)
        with m.of('glass'), m.core(2): m.lathe([(.24, 3.7), (.24, 4.2), (0, 4.4)], 8)
        with m.core(1): m.box(-.02, .02, -.55, .55, 1.6, 2.6, False); M.place('light', (0, 0, 4.0))
    if shape == 'mooring':
        with m.of('black'), m.core(1), m.at((0, 0, 1.15), rx=90): m.lathe([(.30, -.06), (.42, 0), (.30, .06), (.22, 0), (.30, -.06)], 10, caps=False)
    if shape == 'can':
        with m.of('white'), m.core(1): m.lathe([(.815, 1.4), (.815, 1.8)], 10, caps=False)
    if shape == 'spar':
        with m.of('wood'), m.core(1): [m.tube([(0, 0, 3.2), (.22 * math.cos(a), .22 * math.sin(a), 4.1)], .02, 3) for a in (0, 1.05, 2.1, 3.14, 4.2, 5.2)]
    if shape == 'mine':
        with m.of('steel'), m.core(1):
            for i in range(5): a = TAU * i / 5; d = V((math.cos(a) * .55, math.sin(a) * .55, .83)).normalized(); m.tube([tuple(d * .52 + V((0, 0, .12))), tuple(d * .74 + V((0, 0, .12)))], .045, 5)
    M.place('mooring', (0, 0, -1.0)); M.kind = 'ship'; M.FAR = {1: {'hull': 200}, 2: {'hull': 80}, 3: {'hull': 40}}; M.ground = False; return M


BUOYS = dict(BuoyCan=((.55, .11, .08), 'can'), BuoyCone=((.10, .10, .105), 'cone'), BuoyLight=((.52, .12, .09), 'light'), BuoyMooring=((.62, .60, .55), 'mooring'), BuoySpar=((.55, .12, .09), 'spar'), SeaMine=((.13, .13, .125), 'mine'))
NAMES = dict(BoatF=(F1, 76), Bremse=(Bremse, 103.6), BoatM15=(M15, 58.4), Mazur=(Mazur, 62.3), Nieuchwytny=(Nieuchwytny, 41.1), CutterKU=(KU, 16.5), Baltyk=(Baltyk, 117.0), TankBarge=(TankBarge, 67.0), Prahm=(Prahm, 38.5), LogRaft=(LogRaft, 72.0), Lightship=(Lightship, 45.0),
             **{n: ((lambda n=n: sailer(n, **SAILS[n])), SAILS[n]['L']) for n in SAILS}, **{n: ((lambda n=n, w=w: cargo_barge(n, w)), 62.0) for n, w in (('BargeCoal', 'coal'), ('BargeTimber', 'timber'), ('BargeGrain', 'grain'))}, **{n: ((lambda n=n: buoy(n, *BUOYS[n])), 6.0) for n in BUOYS})


def make(name='Galeas'): return NAMES[name][0]()


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True); n = [a for a in sheet.args() if a and a[0] != '-'][0]; done(make(n), NAMES[n][1], 2048 if NAMES[n][1] > 100 else 512 if n in BUOYS else 1024)
