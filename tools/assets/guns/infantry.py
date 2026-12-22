"""What the infantry's own gun and machine-gun companies pull and carry.
7.5 cm leIG 18: barrel 0.884 m, 400 kg, -10 to +75 degrees (wikipedia); length 2.75, width 1.60, height 1.20 (remembered from handbooks, not looked up). Wooden wheels: the horse-drawn version.
15 cm sIG 33: barrel 1.65 m, length 4.42, width 2.06, 1800 kg, 0 to +73 (wikipedia).
MG 34: 1.219 m long, on Lafette 34. Browning wz. 30: 1.20 m, on tripod wz. 34. Maxim M1910 on Sokolov's wheels with shield: 1.107 m, wheels 0.4 m.
8 cm GrW 34: barrel 1.143 m, 62 kg; Stokes-Brandt wz. 31: 1.267 m. 5 cm leGrW 36: 0.465 m. 46 mm wz. 36: 0.648 m, always at 45 degrees. (Lengths remembered from handbooks.)
Seen: leIG 18 (CWM, New Orleans, Moscow), sIG 33 (Koblenz, Belgrade), Bundesarchiv 146-2006-0057, all on Commons. Wheel sizes, bore heights and shields are read off those pictures."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from wagons import browning, stuffs
import mats, check


def leig18():
    g = Model('InfGun75', stuffs(mats.GREY, [(mats.BROWN, .33, 1.0)]), crew=5)
    R, TR, Z = .45, .71, .76
    h = g.part('hull')
    h.tube((0, -.62, R), (0, .62, R), .035, 'steel', n=8); h.box(-.12, .14, -.22, .22, R - .05, R + .07, 'paint', .015)
    for s in (-1, 1): h.prism([(-.14, R + .05), (.10, R + .05), (.03, Z - .06), (-.08, Z - .06)], s * .125, s * .145, 'paint')
    # Shield: an upright lower plate with a flap, two plates that lean far back with waves cut into the edges
    top = lambda z: .43 - (z - .56) * .86
    h.sheet([(.43, -.60, .34), (.43, .60, .34), (.43, .60, .56), (.43, -.60, .56)], [(0, 1, 2, 3)], .006, 'paint')
    h.sheet([(.58, -.58, .10), (.58, .58, .10), (.43, .60, .335), (.43, -.60, .335)], [(0, 1, 2, 3)], .006, 'paint')
    for y in (-.42, .42): h.tube((.44, y - .05, .34), (.44, y + .05, .34), .012, 'steel', n=5)
    for s in (-1, 1):
        def panel(level, s=s):
            inner = [(.20, .56), (.22, .90), (.27, 1.17)]
            edge = [(.60, .56), (.60, .70), (.575, .78), (.60, .86), (.575, .94), (.595, 1.02), (.56, 1.12), (.50, 1.15), (.42, 1.19), (.34, 1.16)] if level < 2 else [(.60, .56), (.595, 1.02), (.50, 1.17)]
            v = [(top(z), s * y, z) for y, z in inner + edge[::-1]]
            n = len(v); q = list(range(n))
            b = [(x - .005, y, z - .004) for x, y, z in v]
            f = [q[::-1] if s > 0 else q, [n + i for i in (q if s > 0 else q[::-1])]]
            if level < 1: f += [((i + 1) % n, i, n + i, n + (i + 1) % n) if s < 0 else (i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)]
            return v + b, f
        h.item(panel, 'paint', None, False)
        h.rivets([(top(z) + .003, s * y, z) for z in (.60, .84) for y in (.27, .40, .53)], (.76, 0, .65), .012, 'paint')
        h.beam((top(.95) - .02, s * .30, .94), (-.10, s * .14, R + .10), .02, .02, 'steel')
    h.handwheel((-.22, .26, .66), (0, 1, 0), .095, 'steel', 3, 10); h.tube((-.22, .14, .66), (-.22, .26, .66), .014, 'steel', n=5)
    h.handwheel((-.26, -.24, .60), (0, -1, 0), .09, 'steel', 3, 10); h.tube((-.26, -.12, .60), (-.26, -.24, .60), .014, 'steel', n=5)
    h.tube((-.12, .20, .70), (-.12, .20, 1.02), .02, 'steel', n=6); h.box(-.17, -.07, .16, .24, 1.0, 1.10, 'steel', .01)

    e = g.part('gun', (-.06, 0, Z - .06), 'hull', arc=[-10, 75])
    e.box(-.36, .40, -.085, .085, Z - .17, Z - .055, 'paint', .015)                                              # cradle with the recoil gear
    e.box(-.34, .42, -.090, .090, Z - .055, Z + .075, 'paint', .02)                                              # the slipper that the barrel tips up in
    for q in (-.10, .06): e.lathe([(.40, .026), (.44, .026)], 6, 'steel', at(0, q + .02, Z - .11))
    c = lambda z: .30 - (z - .66) * .86
    def mid(level):                                             # the middle plate rises with the barrel
        o = [(.105, .66), (.20, .66), (.215, .80), (.20, .92), (.215, 1.04), (.17, 1.17), (.08, 1.19)] if level < 2 else [(.105, .66), (.21, .80), (.17, 1.18)]
        o = o + [(-y, z) for y, z in o[::-1]]
        inner = [(-.105, .66), (-.105, .86), (.105, .86), (.105, .66)]
        q = o + inner[1:3]
        v = [(c(z), y, z) for y, z in q] + [(c(z) - .005, y, z - .004) for y, z in q]
        n = len(q); f = list(range(n))
        return v, [f, [n + i for i in f[::-1]]]
    e.item(mid, 'paint', None, False)
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.35)
    barrel(b, 0, Z, [(-.30, .055), (.50, .055), (.505, .066), (.585, .066)], 'paint', .0375, 14)
    b.box(-.40, -.29, -.095, .095, Z - .07, Z + .085, 'steel', .015)
    g.place('muzzle', (.585, 0, Z), parent='barrel')
    wheels(g, lambda w: wood_wheel(w, R, .055, 'woodpaint', 12, .07, .24, felloe=.06, spoke=.040), TR, R)

    def trail(t):
        with t.levels(3): t.hexa([(-2.0, -.17, .08), (-.05, -.19, R - .05), (-.05, .19, R - .05), (-2.0, .17, .08)], [(-2.0, -.17, .17), (-.05, -.19, R + .07), (-.05, .19, R + .07), (-2.0, .17, .17)], 'paint')
        for s in (-1, 1):
            t.beam((-.05, s * .17, R + .01), (-1.95, s * .14, .13), .045, .11, 'paint', .04, .075)
            t.rivets([mix((-.3, s * .195, .43), (-1.85, s * .165, .135), k / 7) for k in range(8)], (0, s, 0), .011, 'paint')
        for x in (-1.15, -1.45, -1.75): t.beam((x, -.15, R - (R - .13) * -x / 1.95), (x, .15, R - (R - .13) * -x / 1.95), .05, .02, 'paint')
        t.beam((-1.15, -.14, .27), (-1.45, .14, .22), .03, .02, 'paint'); t.beam((-1.45, -.14, .22), (-1.75, .14, .16), .03, .02, 'paint')
        t.box(-.92, -.48, -.17, .17, .30, .47, 'paint2', .015)                                                   # ready ammunition, also the layer's seat
        t.box(-2.02, -1.88, -.18, .18, .07, .17, 'paint', .015)
        dished(t, -1.96, .10, .20, .20, back=.14, t=.010)
        t.sweep([(-1.82, -.14, .19), (-1.86, -.16, .34), (-1.86, .16, .34), (-1.82, .14, .19)], .012, 'steel', 5)     # handle to lift it by
        t.beam((-2.0, 0, .12), (-2.12, 0, .13), .06, .05, 'steel'); t.ring((-2.17, 0, .13), (0, 0, 1), .045, .017, 'steel', 10, 4)
        t.tube((-1.75, .20, .20), (-.35, .235, .44), .014, 'wood', n=5)
    one_trail(g, R, 2.1, trail, eye=(-2.17, 0, .13))
    crew(g, (-.62, .52), (-.62, -.50), (-1.20, -.48), (-1.75, .60), (-2.7, -.9, 0))
    return g.build()


def sig33():
    g = Model('InfGun150', mats.coats(mats.GREY, mats.BROWN, size=1.4, seed=3), crew=7)
    R, TR, Z = .56, .90, 1.02
    h = g.part('hull')
    h.tube((0, -.80, R), (0, .80, R), .055, 'steel', n=8); h.box(-.20, .20, -.42, .42, R - .09, R + .10, 'paint', .02)
    for s in (-1, 1):
        h.prism([(-.24, R + .08), (.18, R + .08), (.06, Z - .02), (-.10, Z - .02)], s * .215, s * .245, 'paint')
        h.tube((-.02, s * .19, Z - .05), (-.02, s * .28, Z - .05), .06, 'steel', n=10)
        L = lambda z: .52 - (z - .36) * .42                     # tall narrow plates, each side of the barrel
        h.sheet([(L(.36), s * .27, .36), (L(.36), s * .74, .36), (L(1.05), s * .80, 1.05), (L(1.56), s * .78, 1.56), (L(1.70), s * .66, 1.68), (L(1.70), s * .33, 1.70), (L(1.0), s * .27, 1.0)],
                [(0, 1, 2, 6), (6, 2, 3, 4, 5)] if s > 0 else [(6, 2, 1, 0), (5, 4, 3, 2, 6)], .010, 'paint')
        h.sheet([(.52, s * .27, .355), (.52, s * .74, .355), (.60, s * .70, .16), (.60, s * .30, .16)], [(3, 2, 1, 0) if s > 0 else (0, 1, 2, 3)], .008, 'paint')
        h.rivets([(L(z) + .003, s * y, z) for z in (.46, .80, 1.14, 1.46) for y in (.34, .68)], (.92, 0, .39), .016, 'paint')
        h.beam((L(1.42) - .02, s * .50, 1.42), (-.42, s * .24, R + .14), .035, .035, 'paint'); h.beam((L(.8) - .02, s * .5, .8), (0, s * .5, R + .05), .04, .04, 'paint')
        h.box(-.03, .03, -.05, .05, -.04, .04, 'steel', M=at(L(1.2) + .03, s * .62, 1.2, ry=-22))
        h.turned((-.34, s * .32, .78), (.26, s * .32, 1.22), [(0, .04), (.04, .06), (.75, .06), (.78, .035), (1, .03)], 'paint', 8)       # balancing springs
    h.sheet([(.53, -.27, .30), (.53, .27, .30), (.50, .27, .52), (.50, -.27, .52)], [(0, 1, 2, 3)], .008, 'paint')
    h.handwheel((-.46, .42, .88), (0, 1, 0), .13, 'steel'); h.tube((-.46, .22, .88), (-.46, .42, .88), .018, 'steel', n=5)
    h.handwheel((-.50, -.40, .82), (0, -1, 0), .13, 'steel'); h.tube((-.50, -.22, .82), (-.50, -.40, .82), .018, 'steel', n=5)
    h.box(-.30, -.16, .28, .40, 1.16, 1.30, 'steel', .015); h.tube((-.23, .34, 1.30), (-.23, .34, 1.52), .026, 'steel', n=6); h.box(-.28, -.18, .30, .38, 1.50, 1.60, 'steel', .012)

    e = g.part('gun', (-.02, 0, Z - .05), 'hull', arc=[0, 73])
    e.box(-.70, .98, -.14, .14, Z - .30, Z - .10, 'paint', .03)
    for q in (-.07, .07): e.lathe([(-.72, .06), (1.0, .06), (1.03, .045), (1.07, .045)], 8, 'paint', at(0, q, Z - .22))
    e.box(-.62, .30, -.19, .19, Z - .12, Z - .02, 'paint2', .015)
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.60)
    barrel(b, 0, Z, [(-.30, .13), (.10, .13), (.12, .112), (1.14, .102), (1.15, .118), (1.24, .118), (1.25, .11)], 'paint', .075, 16)
    b.box(-.42, -.29, -.19, .19, Z - .17, Z + .17, 'paint', .035); b.box(-.45, -.31, -.23, .10, Z - .10, Z + .10, 'steel', .012)
    b.lathe([(0, .10), (.004, .076)], 12, 'bore', at(-.421, 0, Z, rz=180)) ; b.box(-.38, 1.05, -.06, .06, Z - .135, Z - .10, 'paint2')
    g.place('muzzle', (1.25, 0, Z), parent='barrel')
    wheels(g, lambda w: cast_wheel(w, R, .13, spokes=8, tyre=.06, hub=.17, cap=.07, wide=.15, narrow=.09), TR, R)

    with h.levels(3): h.sheet([(.55, -.72, .25), (.55, .72, .25), (-.04, .78, 1.66), (-.04, -.78, 1.66)], [(0, 1, 2, 3)], .01, 'paint')
    def trail(t):
        with t.levels(3): t.hexa([(-3.0, -.24, .10), (-.1, -.33, R - .10), (-.1, .33, R - .10), (-3.0, .24, .10)], [(-3.0, -.24, .24), (-.1, -.33, R + .12), (-.1, .33, R + .12), (-3.0, .24, .24)], 'paint')
        z = lambda x: R + .02 + (x + .1) * (R - .14) / 2.85
        for s in (-1, 1):
            t.beam((-.06, s * .30, z(-.06)), (-1.2, s * .30, z(-1.2)), .06, .20, 'paint', .06, .20); t.beam((-1.18, s * .30, z(-1.18)), (-2.92, s * .20, z(-2.92) + .02), .06, .20, 'paint', .06, .13)
            t.rivets([(-.35 - k * .30, s * .33, z(-.35 - k * .30) + q) for k in range(3) for q in (-.07, .07)] + [mix((-1.35, s * .325, z(-1.35)), (-2.75, s * .245, z(-2.75)), k / 5) for k in range(6)], (0, s, 0), .015, 'paint')
            t.sweep([(-1.9, s * .29, z(-1.9)), (-1.92, s * .38, z(-1.92) + .02), (-2.2, s * .36, z(-2.2) + .02), (-2.22, s * .27, z(-2.2))], .014, 'steel', 5)
        for x in (-1.25, -1.75, -2.25, -2.75): t.box(x - .05, x + .05, -.27, .27, z(x) - .05, z(x) + .02, 'paint')
        t.box(-1.72, -1.28, -.26, .26, z(-1.5) - .03, z(-1.5) + .01, 'paint2')
        t.box(-3.02, -2.80, -.26, .26, .08, .24, 'paint', .02)
        dished(t, -2.92, .14, .32, .30, back=.16, t=.014)
        t.beam((-3.0, 0, .17), (-3.10, 0, .18), .08, .07, 'steel'); t.ring((-3.165, 0, .18), (0, 0, 1), .055, .022, 'steel', 12, 5)
        t.tube((-2.7, .34, .26), (-1.0, .38, .52), .018, 'wood', n=5); t.lathe([(0, .06), (.14, .06)], 8, 'wood', at(-2.86, .34, .235, ry=-9))
        t.tube((-2.75, -.28, .33), (-2.75, .28, .33), .014, 'steel', n=5)
    one_trail(g, R, 3.1, trail, eye=(-3.165, 0, .18), rise=.62)
    crew(g, (-.62, .72), (-.66, -.72), (-1.25, -.62), (-1.7, .72), (-2.4, -.80), (-3.4, .5, 0), (-2.6, 2.4, 0), clips=('Serve', 'Serve', 'Load'))
    return g.build()


def mg34():
    g = Model('GermanHmg', stuffs(mats.GREY), crew=4)
    Z = .56
    h = g.part('hull')
    # Lafette 34: a front leg, two rear legs, the long cradle frame with the springs, the elevating gear behind
    h.tube((.26, 0, .38), (.62, 0, .02), .017, 'paint', n=6); h.box(.58, .70, -.045, .045, 0, .02, 'paint', .004)
    with h.levels(0, 1, 2):
        for q in (.38, .50): h.beam((q - .03, 0, .36 - (q - .26) + .035), (q + .04, 0, .36 - (q - .26) - .035), .13, .045, 'leather')       # pads for the man who carries it
    for s in (-1, 1):
        h.tube((-.02, s * .05, .34), (-.42, s * .36, .02), .017, 'paint', n=6); h.box(-.47, -.37, s * .36 - .045, s * .36 + .045, 0, .02, 'paint', .004)
        h.tube((-.02, s * .05, .34), (.26, s * .03, .38), .013, 'paint', n=5)
        with h.levels(0, 1, 2): h.beam((-.42, s * .055, Z - .09), (.24, s * .045, Z - .10), .018, .03, 'paint')
    with h.levels(3): h.beam((-.42, 0, Z - .09), (.24, 0, Z - .10), .125, .03, 'paint')
    h.tube((-.42, -.08, .30), (-.42, .08, .30), .013, 'steel', n=5); h.sweep([(-.42, .055, Z - .09), (-.44, .06, .34), (-.36, .10, .24), (-.20, .16, .19)], .012, 'steel', 5)
    h.handwheel((-.36, .10, .40), (0, 1, 0), .045, 'steel', 2, 8, rod=.007)
    h.lathe([(0, .07), (.018, .07)], 10, 'paint', at(-.01, 0, .34, ry=-90)); h.box(-.36, -.24, -.10, -.03, Z - .22, Z - .12, 'leather', .01)
    for s in (-1, 1): h.beam((.0, s * .055, .35), (.20, s * .050, Z - .085), .016, .035, 'paint')                 # the cradle turns on these
    with h.levels(3): h.beam((.26, 0, .40), (.64, 0, .0), .09, .03, 'paint')
    e = g.part('gun', (.20, 0, Z), 'hull', arc=[-10, 16])
    for x in (-.30, .06): e.box(x, x + .05, -.050, .050, Z - .085, Z - .030, 'paint')
    with e.levels(3): e.beam((-.62, 0, Z - .01), (.70, 0, Z + .008), .06, .12, 'steel', .045, .045)
    e.box(-.34, .10, -.032, .032, Z - .035, Z + .045, 'steel', .008); e.box(-.28, -.02, -.040, .040, Z + .035, Z + .060, 'steel', .006)
    e.hexa([(-.62, -.018, Z - .065), (-.34, -.018, Z - .03), (-.34, .018, Z - .03), (-.62, .018, Z - .065)], [(-.62, -.022, Z + .045), (-.34, -.020, Z + .028), (-.34, .020, Z + .028), (-.62, .022, Z + .045)], 'wood', .006)
    e.beam((-.26, 0, Z - .03), (-.30, 0, Z - .13), .03, .035, 'wood')
    e.lathe([(.10, .024), (.62, .024), (.63, .016), (.66, .016), (.67, .024), (.70, .021)], 10, 'steel', at(0, 0, Z + .008))
    with e.levels(0):
        for k in range(9):
            for a in (45, 135, 225, 315): e.box(.14 + k * .052, .17 + k * .052, -.006, .006, .0225, .0245, 'bore', M=at(0, 0, Z + .008, rx=a))
    e.box(.55, .56, -.004, .004, Z + .03, Z + .07, 'steel'); e.box(.08, .10, -.012, .012, Z + .04, Z + .08, 'steel')
    e.box(-.20, -.08, .034, .13, Z - .05, Z + .05, 'paint', .008)                                                # belt box on the left
    e.tube((-.30, .085, Z + .02), (-.30, .085, Z + .17), .013, 'steel', n=6); e.box(-.35, -.26, .065, .105, Z + .15, Z + .20, 'steel', .006)      # sight
    g.place('muzzle', (.70, 0, Z + .008), parent='gun')
    h.box(-.16, .22, .30, .40, 0, .17, 'paint', .008, at(-.1, .22, 0, rz=12)); h.box(-.14, .20, .30, .39, 0, .17, 'paint', .008, at(-.2, .34, 0, rz=20))
    crew(g, (-.72, .05, 0), (-.35, .62, -80), (-1.5, -.75, 0), (-2.4, .9, 0), clips=('HmgFire', 'HmgFeed', 'Hug', 'Observe'))
    return g.build()


def ckm30():
    g = Model('PolishHmg', stuffs(mats.POLISH), crew=4); g.materials['wood'] = lambda: mats.mat.wood((.40, .35, .265), dust=.75, mud=.55)
    Z = .54
    h = g.part('hull')
    h.lathe([(0, .055), (.03, .06), (.05, .05), (.05, .035), (.14, .035)], 10, 'paint', at(0, 0, Z - .20, ry=-90))
    h.tube((.02, 0, Z - .17), (.52, 0, .02), .018, 'paint', n=6); h.box(.48, .58, -.05, .05, 0, .02, 'paint', .004)
    for s in (-1, 1): h.tube((-.02, s * .02, Z - .17), (-.44, s * .36, .02), .018, 'paint', n=6); h.box(-.50, -.40, s * .36 - .045, s * .36 + .045, 0, .02, 'paint', .004)
    h.tube((-.30, 0, .30), (-.30, 0, Z - .06), .012, 'steel', n=5); h.beam((-.02, 0, Z - .13), (-.32, 0, .30), .025, .03, 'paint'); h.handwheel((-.30, .03, Z - .13), (0, 1, 0), .045, 'steel', 2, 8, rod=.007)
    e = g.part('gun', (0, 0, Z), 'hull', arc=[-10, 20])
    with e.at(at(0, 0, Z)): browning(e)
    g.place('muzzle', (.83, 0, Z + .045), parent='gun')
    belt_chest(h, -.05, .29, 8, 'wood', .25, .10, .19); h.box(-.12, .12, .24, .34, 0, .19, 'wood', .006, at(-.16, .14, 0, rz=14))
    belt(h, [(-.05, .06, Z + .01), (-.05, .14, Z), (-.05, .21, Z - .08), (-.05, .27, .30), (-.05, .29, .18)])
    h.lathe([(0, .07), (.02, .085), (.20, .085), (.23, .04)], 8, 'paint2', at(.46, .24, 0, ry=-90)); h.sweep([(.10, .0, Z), (.22, .16, .30), (.40, .22, .22), (.46, .24, .22)], .011, 'rubber', 4)     # water can and hose
    crew(g, (-.72, .05, 0), (-.35, .62, -80), (-1.5, -.75, 0), (-2.4, .9, 0), clips=('HmgFire', 'HmgFeed', 'Hug', 'Observe'))
    return g.build()


def maxim():
    g = Model('SovietHmg', stuffs(mats.SOVIET, grease=(-.25, .46, .30)), crew=4)
    R, Z = .20, .46
    h = g.part('hull')
    h.tube((.02, -.22, R), (.02, .22, R), .018, 'steel', n=6)
    for s in (-1, 1): h.beam((.04, s * .10, R + .04), (-.62, s * .03, .06), .025, .03, 'paint')
    with h.levels(3): h.beam((.04, 0, R + .02), (-.80, 0, .04), .24, .05, 'paint', .08, .05)
    h.sweep([(-.62, .03, .06), (-.80, .03, .03), (-.80, -.03, .03), (-.62, -.03, .06)], .013, 'paint', 5)
    h.lathe([(0, .13), (.025, .13)], 14, 'paint', at(-.02, 0, R + .05, ry=-90)); h.box(-.12, .08, -.06, .06, R + .07, Z - .06, 'paint', .01)
    h.prism([(-.25, .22), (.25, .22), (.25, .55), (.19, .62), (.05, .62), (.05, .50), (-.05, .50), (-.05, .62), (-.19, .62), (-.25, .55)], .20, .206, 'paint', 'x')
    e = g.part('gun', (-.02, 0, Z), 'hull', arc=[-10, 25])
    e.box(-.38, .16, -.05, .05, Z - .09, Z + .05, 'steel', .008); e.box(-.36, .14, -.04, .04, Z + .05, Z + .065, 'steel')
    e.lathe([(.16, .052), (.62, .052), (.63, .040), (.66, .022), (.72, .022), (.73, .030)], 12, 'paint', at(0, 0, Z))
    for s in (-1, 1): e.beam((-.38, s * .035, Z + .02), (-.46, s * .035, Z - .02), .02, .02, 'steel'); e.tube((-.46, s * .035, Z - .06), (-.46, s * .035, Z + .03), .014, 'wood', n=5)
    e.lathe([(0, .028), (.03, .028)], 8, 'steel', at(.30, 0, Z + .05, ry=-90))
    g.place('muzzle', (.73, 0, Z), parent='gun')
    wheels(g, lambda w: wood_wheel(w, R, .035, 'wheel', 8, .035, .09, felloe=.03, spoke=.022, n=14), .25, R)
    belt_chest(h, -.09, -.40, 174); belt(h, [(-.09, -.05, Z + .005), (-.09, -.13, Z - .005), (-.09, -.24, Z - .07), (-.09, -.35, .30), (-.09, -.385, .19)])       # a Maxim is fed from the right: from memory for this one; of the MG 08, the same gun, modernfirearms.net says so
    crew(g, (-.80, .0, 0), (-.02, -.72, 80), (-1.5, .75, 0), (-2.4, -.9, 0), clips=('HmgFire', 'HmgFeed', 'Hug', 'Observe'))
    return g.build()


def light_(rgb):
    """For the smallest pieces, a quarter lighter and with worn edges: in the true shade nobody finds them on a field."""
    c = stuffs(tuple(v * 1.25 for v in rgb), wear=.75, dust=.10); c['steel'] = lambda: mats.mat.steel((.40, .41, .415), 'steel', .40, .08, .15, .3); return c


def tube_mortar(name, rgb, length, tilt=62, k=1.):
    """Stokes-Brandt pattern, 81 mm: base plate, smooth barrel, two legs with the traversing screw between them."""
    g = Model(name, light_(rgb), crew=4)
    h = g.part('hull'); h.frame = Matrix.Diagonal((k, k, k, 1)); length /= k                 # k: the 60 mm is the same thing, smaller
    f = V((-.22, 0, .06)); d = V((cos(radians(tilt)), 0, sin(radians(tilt))))
    T = at(-.24, 0, .035, ry=-6)
    h.box(-.20, .20, -.27, .27, -.03, .0, 'paint', .01, T)                                                      # base plate with its ribs and handle
    for y in (-.16, 0, .16): h.box(-.18, .18, y - .012, y + .012, 0, .035, 'paint', 0, T)
    h.box(-.012, .012, -.24, .24, 0, .035, 'paint', 0, T); h.lathe([(0, .055), (.05, .045)], 8, 'steel', T @ at(.02, 0, 0, ry=-90))
    h.sweep([T @ V(p) for p in ((-.20, -.09, 0), (-.29, -.09, .02), (-.29, .09, .02), (-.20, .09, 0))], .011, 'steel', 5)
    M = look(f, f + d)
    h.lathe([(0, .02), (.02, .04), (.05, .048), (length - .03, .046), (length, .046), (length, .0405), (length - .16, .0405)], 14, 'steel', M, caps=(1, 0)); h.lathe([(length - .12, .040), (length - .118, 0)], 10, 'bore', M, caps=(0, 0))
    c = f + d * length * .66
    h.lathe([(length * .66 - .05, .058), (length * .66 + .05, .058)], 12, 'paint', M); h.turned(c + d * .05 + V((.05, 0, -.03)), c - d * .20 + V((.05, 0, -.03)), [(0, .02), (1, .02)], 'paint', 6)       # clamp and spring
    top = c + V((.06, 0, -.05))
    h.tube(top + V((0, -.17, 0)), top + V((0, .17, 0)), .015, 'steel', n=6); h.handwheel(top + V((0, .20, 0)), (0, 1, 0), .045, 'steel', 2, 8, rod=.007)
    knee = V((top.x + .13, 0, top.z - .30))
    h.tube(top, knee, .024, 'paint', n=7); h.tube(knee + V((0, 0, .02)), top + V((.02, -.05, 0)), .010, 'steel', n=5)
    for s in (-1, 1): h.tube(knee, (knee.x + .20, s * .33, .02), .019, 'paint', n=6); h.box(knee.x + .15, knee.x + .25, s * .33 - .05, s * .33 + .05, 0, .018, 'paint', .004)
    h.tube((knee.x + .10, -.17, .33), (knee.x + .10, .17, .33), .006, 'steel', n=4)
    h.box(top.x - .02, top.x + .06, .06, .12, top.z + .02, top.z + .14, 'steel', .008)                         # sight
    e = f + d * length
    g.place('muzzle', e * k, d)
    # bombs in their case and a few laid ready
    K = at(-.55, .75, 0, rz=15)
    h.box(-.25, .25, -.17, .17, 0, .15, 'paint2', .008, K); h.box(-.25, .25, .17, .185, .15, .46, 'paint2', 0, K)
    for i in range(3): bomb(h, K @ at(0, -.10 + .10 * i, .19), .040)
    m = (f + d * length) * k; mortar_crew(g, m, (-.75, .85, -40), (-1.6, -.7, 10), load='LoadLow' if m.z < .85 else 'Load')
    return g.build()


def bomb(h, M, r, mat='paint2'):
    l = r * 7.6
    h.lathe([(-l * .5, r * .9), (-l * .38, r * .9), (-l * .37, r * .3), (-l * .24, r * .32), (0, r), (l * .22, r), (l * .42, r * .5), (l * .5, 0)], 8, mat, M)


def brandt60(name='Mortar60', rgb=mats.FRENCH):
    """60 mm Brandt mle 1935, one with every French infantry company: barrel 0.724 m, 19.7 kg, 45 to 85 degrees (English Wikipedia)."""
    return tube_mortar(name, rgb, .724, 60, .66)


def grw34(): return tube_mortar('Mortar', mats.GREY, 1.143)
def brandt(): return tube_mortar('MortarPolish', mats.POLISH, 1.267, 60)


def legrw36():
    g = Model('Mortar50', light_(mats.GREY), crew=2)
    h = g.part('hull')
    h.box(-.16, .18, -.13, .13, 0, .030, 'paint', .01); h.box(-.12, .10, -.09, .09, .03, .075, 'paint2', .01)
    f, d = V((-.07, 0, .10)), V((cos(radians(58)), 0, sin(radians(58))))
    M = look(f, f + d)
    h.lathe([(-.03, .03), (-.02, .040), (.10, .040), (.11, .030), (.455, .030), (.465, .034), (.465, .025), (.35, .025)], 12, 'steel', M, caps=(1, 0)); h.lathe([(.38, .0248), (.382, 0)], 8, 'bore', M, caps=(0, 0))
    h.beam((.10, 0, .05), f + d * .20 + V((.02, 0, -.02)), .035, .05, 'paint'); h.tube((.10, -.07, .11), (.10, .07, .11), .014, 'steel', n=6); h.handwheel((.10, .09, .11), (0, 1, 0), .03, 'steel', 2, 7, rod=.006)
    h.sweep([f + d * .12 + V((-.02, .03, 0)), f + d * .16 + V((-.10, .03, .04)), f + d * .24 + V((-.09, .03, .02))], .009, 'steel', 4); h.box(.0, .05, .05, .09, .20, .30, 'steel', .006)
    g.place('muzzle', f + d * .465, d)
    K = at(-.35, .52, 0, rz=20)
    h.box(-.20, .20, -.13, .13, 0, .11, 'paint2', .008, K)
    for i in range(3): bomb(h, K @ at(0, -.07 + .07 * i, .125), .025)
    mortar_crew(g, f + d * .465, load='LoadLow')
    return g.build()


def wz36():
    g = Model('Mortar46', light_(mats.POLISH), crew=2)
    h = g.part('hull')
    h.lathe([(0, .11), (.018, .11), (.03, .06)], 12, 'paint', at(-.20, 0, .0, ry=-90)); h.box(-.32, -.08, -.03, .03, .018, .035, 'paint')
    f, d = V((-.20, 0, .07)), V((.7071, 0, .7071))
    M = look(f, f + d)
    h.lathe([(-.03, .025), (0, .050), (.17, .050), (.19, .029), (.64, .027), (.648, .031), (.648, .023), (.55, .023)], 12, 'paint', M, caps=(1, 0)); h.lathe([(.58, .0228), (.582, 0)], 8, 'bore', M, caps=(0, 0))
    c = f + d * .40
    for s in (-1, 1): h.tube(c, (c.x + .10, s * .16, .01), .010, 'steel', n=5)
    h.tube(f + d * .10 + V((0, .05, 0)), f + d * .26 + V((0, .05, 0)), .012, 'steel', n=5); h.sweep([f + d * .05 + V((-.05, 0, .02)), f + d * .10 + V((-.12, 0, .06)), f + d * .22 + V((-.08, 0, .08))], .008, 'steel', 4)
    g.place('muzzle', f + d * .648, d)
    K = at(-.40, .50, 0, rz=20)
    h.box(-.18, .18, -.12, .12, 0, .11, 'canvas', .02, K)
    for i in range(3): bomb(h, K @ at(0, -.07 + .07 * i, .125), .023)
    mortar_crew(g, f + d * .648, load='LoadLow')
    return g.build()


ALL = dict(leig18=leig18, sig33=sig33, mg34=mg34, ckm30=ckm30, maxim=maxim, grw34=grw34, brandt=brandt, brandtsk=lambda: tube_mortar('MortarSlovak', mats.CZECH[0], 1.165), legrw36=legrw36, brandt60=brandt60, brandt60ro=lambda: brandt60('Mortar60Romanian', mats.ROMANIAN), wz36=wz36)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])
