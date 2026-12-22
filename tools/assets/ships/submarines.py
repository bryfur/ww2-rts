"""Submarines on the surface. submarines.py NAME [--look]; NAMES below.

BoatUII    type II B/C      42.7 x 4.08 x 3.9 m    side view at german-navy.de (page "U-Boot Typ II", 9.5 pixels a metre, +-0.15 m)
BoatUVII   type VII B/C     66.6 x 6.2 x 4.7 m     same site, "Typ VII C" (6 pixels a metre, +-0.2 m); the tower as built, one 2 cm on the platform behind it
BoatUIX    type IX A/B      76.5 x 6.5 x 4.7 m     measures from memory; layout: the VII stretched, broad flat deck, memory
Orzel  Orzel and Sep    84.0 x 6.7 x 4.2 m     Wilk (Wilk, Rys, Zbik) 78.5 x 5.9 x 4.2 m    measures from memory, checked with en.wikipedia (first two); layout from memory of photographs, +-1.5 m
SBoatRN British S       63.6 x 7.3 x 3.2 m     TBoatRN British T  84.3 x 8.1 x 4.5 m    Shchuka 57.0 x 6.2 x 3.8 m    Malyutka 44.5 x 3.3 x 2.9 m    Stalinets 77.8 x 6.4 x 4.1 m
Redoutable French 1500 t  92.3 x 8.1 x 4.4 m   Adua  Italian 600 t  60.2 x 6.5 x 4.7 m        all: measures from memory, layout from memory of photographs
Breadths of deck casings, tanks above the water and everything below it: guessed. Tones ours. No marks, no numbers.
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from yard import *

GERMAN = dict(hull=(.52, .55, .55), upper=(.55, .58, .58), low=(.20, .215, .22), deck=(.20, .19, .175)); POLISH = dict(hull=(.42, .47, .46), upper=(.44, .49, .48), low=(.13, .15, .15), deck=(.24, .22, .20)); RN = dict(hull=(.36, .40, .42), upper=(.38, .42, .44), low=(.11, .12, .13), deck=(.20, .20, .20))
RED = dict(hull=(.33, .38, .38), upper=(.36, .41, .40), low=(.11, .13, .13), deck=(.22, .20, .18)); FR = dict(hull=(.45, .47, .48), upper=(.47, .49, .50), low=(.15, .16, .16), deck=(.26, .25, .24)); IT = dict(hull=(.50, .54, .53), upper=(.53, .57, .56), low=(.16, .17, .17), deck=(.25, .24, .23))


class Sub(Ship):
    """top: [(x, height of the casing)]; casing: half breadth of the deck, as parts of the beam; tank: height of the side tanks where they are highest and how far they run (parts of the length)"""
    def __init__(s, name, L, B, T, top, colours, casing=.42, tank=(.9, -.22, .20), rake=(.9, 2.0, 1.2), bow=2.0, slots=()):
        s.c, s.tank = casing, tank; s.slots = slots
        super().__init__(name, L, B, T, top, colours, 'deck', fore=(bow, 1.3), aft=(1.7, 1.4), stern=(.12, .10), mid=(-.12, .12), rake=rake, transom=True, extra={'bottom': sea.bottom('bottom', colours['low'])}, rows=slots)

    def stations(s, ks, steps, deck, decks, boot):
        h, m, L, B = s.h, s.m, s.L, s.B; q0 = B / 2 * s.c; tz, ta, tb = s.tank; R = []
        h.deck[:] = [(x, min(y * .97, q0 * (1.0 + (.12 if x > L * .3 else 0)))) for x, y in h.deck]
        for k in ks:
            x = -L / 2 + L * k; u = x / L; z1 = s.top(x); w = at(h.water, x) if k < 1 else 0.0; c = min(at(h.deck, x), w + .3) if k < 1 else .06
            t = max(0.0, min(1, (u - ta + .16) / .16)) * max(0.0, min(1, (tb + .16 - u) / .16)); b = c + (w - c) * (t if w > c else 1); hz = .12 + (tz - .12) * t                # the tank stands out of the casing's side amidships
            pts = [(0, -s.T), (w * .55, -s.T * .86), (w * .93, -s.T * .5), (w, -.3), (max(b, c), .12), (c + (max(b, c) - c) * .72, max(.13, hz * .72)), (c, max(.16, hz)), (c, z1)]
            R.append([(h.end(x, z, k), y if k not in (0, 1) or z > .1 else 0.0, z) for y, z in pts])
        for a, b in zip(R, R[1:]):
            for sd in (1, -1):
                for i, q in enumerate(('bottom', 'bottom', 'bottom', 'bottom', 'hull', 'hull', 'hull')):
                    p = [(a[i][0], sd * a[i][1], a[i][2]), (b[i][0], sd * b[i][1], b[i][2]), (b[i + 1][0], sd * b[i + 1][1], b[i + 1][2]), (a[i + 1][0], sd * a[i + 1][1], a[i + 1][2])]
                    with m.of(q), m.core(2): ids = m.add(p); m.face(ids[::-1] if sd > 0 else ids, i < 6)
            with m.of('deck'), m.core(2): m.quad((a[-1][0], -a[-1][1], a[-1][2]), (b[-1][0], -b[-1][1], b[-1][2]), (b[-1][0], b[-1][1], b[-1][2]), (a[-1][0], a[-1][1], a[-1][2]))
        for r, f in ((R[0], False), (R[-1], True)):
            with m.of('hull'): p = [q for q in r if q[1] > .02 and q[2] > .1]; len(p) > 1 and m.poly((p + [(x, -y, z) for x, y, z in p[::-1]])[::-1], flip=f)
        s.at_ = [(-L / 2 + L * k, 0) for k in ks]

    def tower(s, x0, x1, w, z, wall=.55, scopes=(), step=None, plan=None):
        """the conning tower: a rounded block with an open bridge, periscopes, a platform behind it"""
        z0 = s.top((x0 + x1) / 2); half = plan or oval(x0, x1, w, 7); block(s.m, half, z0 - .1, z, 0, 'paint', 'plate'); bulwark(s.m, half, z, wall, t=.08, core=2); s.note(x0, x1, w, z0, z + wall)
        for x, h in scopes: pipe(s.m, [(x, 0, z), (x, 0, h)], .13, 6, 'steel'); s.poles.append((x, z, h, .16))
        if step: a, b, zz = step; s.block(a, x0 + .5, w * .9, None, zz, cut=.3); s.rail([(x0, w * .9, zz), (a + .3, w * .9, zz), (a, 0, zz), (a + .3, -w * .9, zz), (x0, -w * .9, zz)], .95)
        with s.m.of('dark'), s.m.fine(): s.m.box((x0 + x1) / 2 - .4, (x0 + x1) / 2 + .4, -.35, .35, z, z + .12)

    def rail(s, pts, h=.95, r=.035):
        with s.m.of('paint'), s.m.fine():
            for dz in (h, h * .5): s.m.tube([(x, y, z + dz) for x, y, z in pts], r, 3, False)
            for x, y, z in pts: s.m.tube([(x, y, z), (x, y, z + h)], r, 3, False)

    def gear(s, tower, wires=True, planes=True, rails=(-.30, .36), extra=()):
        """bollards, hatches, planes, jumping wires from the bow over the tower to the stern"""
        L, m = s.L, s.m; xt, zt = tower
        for q in (.40, .22, -.24, -.36):
            for sg in (1, -1):
                with m.at((q * L, sg * at(s.h.deck, q * L) * .75, s.top(q * L)), scale=(.45, .45, .45)): bollards(m, [(0, 0)], 0)
        for q in (.27, -.16, -.31):
            with m.at((q * L, 0, s.top(q * L))): m.cyl(.36, 0, .16, 8)
        with m.of('hull'):
            for sg in (1, -1):
                x = L * .40
                with m.fine(): m.box(x - .8, x + .8, sg * (s.width(x, 0) + .1) - .7, sg * (s.width(x, 0) + .1) + .7, -s.T * .42, -s.T * .42 + .15)
        if wires:
            for sg in (.25, -.25): stay(m, (L * .485, sg * .2, s.top(L * .48) + .1), (xt, sg * 2, zt), .035); stay(m, (xt, sg * 2, zt), (-L * .46, sg * .2, s.top(-L * .46) + .1), .035)
        with m.at((L * .47, 0, s.top(L * .47))), m.of('black'), m.fine(): m.box(-.9, .5, -.05, .05, 0, .55)
        s.M.place('smoke', (-L * .30, 0, .9)); s.M.place('ensign', (tower[0] - 2, 0, zt + .8), turn=math.pi)


def BoatUII():
    s = Sub('BoatUII', 42.7, 4.08, 3.9, [(-21.3, .45), (-19, .8), (-13, 1.25), (-5, 1.45), (13, 1.45), (18, 1.75), (20.8, 1.95), (21.35, 1.7)], GERMAN, casing=.44, tank=(.55, -.2, .22), rake=(1.0, 1.4, .8))
    s.tower(.8, 4.7, .85, 3.95, .55, ((2.9, 8.7), (3.7, 9.5)), (-1.0, 0, 2.7)); s.gear((2.2, 5.2)); s.block(-6.2, -5.1, .4, None, 1.85, cut=.2); return s.done(screws=(.8, -.8))


def BoatUVII():
    s = Sub('BoatUVII', 66.6, 6.2, 4.7, [(-33.3, .25), (-31, .75), (-25, 1.1), (-16, 1.7), (-5, 1.95), (9, 2.1), (20, 2.45), (30, 2.8), (33.3, 2.75)], GERMAN, casing=.36, tank=(1.1, -.16, .14), rake=(1.2, 2.0, .9))
    s.tower(-.2, 3.7, 1.0, 4.4, .75, ((1.1, 9.8), (3.3, 9.0)), (-3.4, 0, 3.9)); s.gun(-1.8, 3.9, 180, .02, 1.7, shield=False, r=.4); s.gun(7.0, None, 0, .088, 3.4, shield=False, r=.75, arc=(-150, 150), up=(-4, 30)); s.gear((.8, 5.4)); return s.done(screws=(1.1, -1.1))


def BoatUIX():
    s = Sub('BoatUIX', 76.5, 6.5, 4.7, [(-38.2, .5), (-34, 1.2), (-26, 1.7), (-6, 1.95), (12, 2.1), (26, 2.5), (36, 2.95), (38.2, 2.85)], GERMAN, casing=.50, tank=(1.1, -.20, .18), rake=(1.3, 2.1, .9))
    s.tower(.6, 5.0, 1.1, 4.5, .75, ((2.1, 9.9), (4.3, 9.1)), (-3.0, 0, 3.9)); s.gun(-1.4, 3.9, 180, .02, 1.7, shield=False, r=.4); s.gun(9.2, None, 0, .105, 4.2, shield=False, r=.8, up=(-4, 30)); s.gun(-9.5, None, 180, .037, 2.4, shield=False, r=.5); s.gear((1.8, 5.5)); return s.done(screws=(1.2, -1.2))


def Orzel():
    s = Sub('Orzel', 84.0, 6.7, 4.2, [(-42, .5), (-37, 1.2), (-28, 1.7), (-10, 2.0), (12, 2.2), (28, 2.7), (39, 3.3), (42, 3.4)], POLISH, casing=.52, tank=(1.0, -.2, .2), rake=(1.9, 2.4, 1.0))
    s.block(-7.5, 9.5, 1.15, None, 3.2, cut='round'); s.tower(-3.6, 5.6, 1.15, 5.2, .7, ((.4, 10.0), (2.0, 9.4)), None); s.gun(11.5, None, 0, .105, 4.3, shield=True, r=1.2, up=(-5, 45)); s.gun(-5.9, 3.2, 180, .04, 2.3, shield=False, twin=True, r=.6); s.gear((1.2, 6.4)); s.block(-3.6, -1.8, .6, 5.2, 5.9, cut=.2); return s.done(screws=(1.4, -1.4))


def Wilk():
    s = Sub('Wilk', 78.5, 5.9, 4.2, [(-39.2, .5), (-35, 1.1), (-24, 1.6), (-8, 1.8), (10, 2.0), (26, 2.6), (36, 3.3), (39.2, 3.5)], POLISH, casing=.44, tank=(1.2, -.2, .2), rake=(1.6, 2.2, 1.0))
    s.block(-6.0, 9.0, 1.05, None, 2.9, cut='round'); s.tower(-3.0, 4.4, 1.05, 4.7, .75, ((-.6, 9.4), (1.0, 8.8)), None); s.gun(7.2, 2.9, 0, .10, 4.0, shield=False, r=.9, up=(-5, 40)); s.gun(-4.6, 2.9, 180, .0132, 1.4, shield=False, twin=True, r=.45); s.gear((.4, 5.6))
    with s.m.of('black'), s.m.fine(): s.m.tube([(37.5, 0, 3.3), (39.6, 0, 4.3), (36.0, 0, 4.0)], .07, 4)             # net cutter
    return s.done(screws=(1.3, -1.3))


def SBoatRN():
    s = Sub('SBoatRN', 63.6, 7.3, 3.2, [(-31.8, .5), (-28, 1.1), (-20, 1.5), (-6, 1.7), (10, 1.8), (20, 2.3), (29, 3.1), (31.8, 3.2)], RN, casing=.36, tank=(1.0, -.2, .2), rake=(1.3, 1.8, 1.0))
    s.block(-3.0, 9.0, 1.0, None, 3.0, cut='round'); s.tower(-1.0, 5.2, 1.0, 4.6, .8, ((1.0, 9.0), (2.4, 9.4)), None); s.gun(7.4, 3.0, 0, .076, 3.2, shield=False, r=.8, up=(-5, 45)); s.gear((2.0, 5.6)); return s.done(screws=(1.4, -1.4))


def TBoatRN():
    s = Sub('TBoatRN', 84.3, 8.1, 4.5, [(-42.1, .6), (-37, 1.3), (-26, 1.7), (-8, 2.0), (14, 2.2), (28, 2.8), (35, 3.9), (42.1, 4.3)], RN, casing=.36, tank=(1.2, -.2, .2), rake=(1.8, 2.2, 1.2))
    s.block(-8.0, 13.0, 1.15, None, 3.4, cut='round'); s.tower(-1.5, 6.5, 1.15, 5.4, .85, ((1.4, 10.4), (3.0, 10.9)), None); s.gun(10.0, 3.4, 0, .102, 4.0, shield=True, r=1.1, up=(-5, 30)); s.gear((2.4, 6.6))
    for y in (.95, -.95):                                                # the outer tubes beside the tower
        with s.m.at((-5.4, y, 2.7)), s.m.core(1): s.m.lathe([(0, -3), (.33, -2.8), (.33, 2.8), (0, 3)], 7, 'x')
    return s.done(screws=(1.5, -1.5))


def Shchuka():
    s = Sub('Shchuka', 57.0, 6.2, 3.8, [(-28.5, .5), (-25, 1.1), (-16, 1.5), (0, 1.7), (12, 1.9), (22, 2.6), (28.5, 3.0)], RED, casing=.36, tank=(1.1, -.2, .2), rake=(1.2, 1.8, 1.0))
    s.block(-4.5, 8.0, 1.1, None, 3.0, cut=.6); s.tower(-1.2, 4.0, 1.05, 4.7, .75, ((.4, 9.6), (1.8, 9.2)), None); s.gun(6.4, 3.0, 0, .045, 2.1, shield=False, r=.6); s.gun(-3.1, 3.0, 180, .045, 2.1, shield=False, r=.6); s.gear((1.0, 5.6)); return s.done(screws=(1.2, -1.2))


def Malyutka():
    s = Sub('Malyutka', 44.5, 3.3, 2.9, [(-22.2, .4), (-19, .8), (-10, 1.1), (6, 1.3), (16, 1.6), (22.2, 1.9)], RED, casing=.56, tank=(.5, -.2, .2), rake=(1.0, 1.4, .8))
    s.block(-1.2, 5.6, .8, None, 2.2, cut='round'); s.tower(-.4, 3.2, .8, 3.7, .6, ((1.0, 7.6),), None); s.gun(4.6, 2.2, 0, .045, 2.1, shield=False, r=.5); s.gear((1.0, 4.4)); return s.done()


def Stalinets():
    s = Sub('Stalinets', 77.8, 6.4, 4.1, [(-38.9, .5), (-34, 1.2), (-24, 1.7), (-6, 1.9), (12, 2.1), (26, 2.6), (38.9, 3.2)], RED, casing=.48, tank=(1.0, -.2, .2), rake=(1.5, 2.0, 1.0))
    s.tower(-.6, 6.4, 1.15, 4.9, .75, ((2.0, 10.0), (3.6, 9.6)), (-3.4, 0, 3.3)); s.gun(9.6, None, 0, .10, 4.4, shield=True, r=1.0, up=(-5, 45)); s.gun(-1.9, 3.3, 180, .045, 2.1, shield=False, r=.6); s.gear((2.4, 5.8)); return s.done(screws=(1.3, -1.3))


def Redoutable():
    s = Sub('Redoutable', 92.3, 8.1, 4.4, [(-46.1, .6), (-40, 1.4), (-28, 1.9), (-8, 2.2), (16, 2.4), (32, 3.0), (43, 3.9), (46.1, 4.0)], FR, casing=.46, tank=(1.2, -.2, .2), rake=(1.8, 2.4, 1.2))
    s.block(-9.5, 9.0, 1.35, None, 3.6, cut='round'); s.tower(-3.4, 5.2, 1.3, 5.6, .85, ((-.2, 11.0), (1.6, 10.4)), None); s.gun(12.4, None, 0, .10, 4.4, shield=False, r=1.0, up=(-5, 40)); s.gun(-6.4, 3.6, 180, .0132, 1.4, shield=False, twin=True, r=.5)
    s.tubes(-22.0, 2, 6.8, z=1.5, moves=False); s.gear((1.0, 6.8)); return s.done(screws=(1.6, -1.6))


def Adua():
    s = Sub('Adua', 60.2, 6.5, 4.7, [(-30.1, .5), (-26, 1.1), (-18, 1.5), (-4, 1.7), (12, 1.9), (22, 2.5), (30.1, 3.1)], IT, casing=.40, tank=(1.2, -.2, .2), rake=(1.4, 1.9, 1.0))
    s.tower(-3.8, 6.0, 1.3, 4.9, .8, ((.2, 9.8), (1.8, 9.4)), None, plan=[(6.0, .5), (5.0, 1.15), (2.0, 1.35), (-1.5, 1.3), (-3.8, .7)]); s.gun(9.0, None, 0, .10, 4.2, shield=False, r=.9, up=(-5, 35)); s.gear((1.0, 6.0)); return s.done(screws=(1.3, -1.3))


NAMES = {f.__name__: (f, l) for f, l in ((BoatUII, 42.7), (BoatUVII, 66.6), (BoatUIX, 76.5), (Orzel, 84.0), (Wilk, 78.5), (SBoatRN, 63.6), (TBoatRN, 84.3), (Shchuka, 57.0), (Malyutka, 44.5), (Stalinets, 77.8), (Redoutable, 92.3), (Adua, 60.2))}


def make(name='BoatUVII'): return NAMES[name][0]()


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True); n = [a for a in sheet.args() if a and a[0] != '-'][0]; done(make(n), NAMES[n][1], 1024)
