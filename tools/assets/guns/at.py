"""Anti-tank guns of 1939.
3.7 cm Pak 36: barrel 1.66 m (45 calibres), width 1.65, height 1.17, 327 kg in action, -5 to +25 degrees, traverse 60 (wikipedia, 3.7 cm Pak 36); length 3.40 (remembered). Seen: Fermont, Arkhangelskoye, Seville.
37 mm Bofors wz. 36: barrel 1.665 m (45 calibres), 370 kg, -10 to +25, traverse 50 (wikipedia, Bofors 37 mm anti-tank gun). Seen: the pictures of that category on Commons.
5 cm Pak 38 (from late 1940): barrel 3.187 m with its brake (60 calibres), length 4.75, width 1.85, height 1.05, 1000 kg, -8 to +27, traverse 65 (wikipedia; the 3.187 m remembered, the page gives 2.975 for the bore).
Guessed from photographs: wheels 0.74 m (Pak 36), 0.74 m (Bofors), 0.80 m (Pak 38), bore heights, thicknesses."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
import mats, check


def shell_boxes(h, spots, mat='wood'):
    for x, y, a in spots:
        M = at(x, y, 0, rz=a)
        h.box(-.28, .28, -.14, .14, 0, .20, mat, .008, M); h.box(-.285, .285, -.145, .145, .20, .225, mat, 0, M)
        for q in (-.2, .2): h.box(q - .015, q + .015, -.148, .148, -.0, .23, 'steel', 0, M)


def pak36():
    g = Model('Pak36', mats.coats(mats.GREY, mats.BROWN, size=1.0, seed=3), crew=5)
    R, TR, Z = .37, .70, .69
    h = g.part('hull')
    h.tube((.02, -.62, R), (.02, .62, R), .040, 'steel', n=8)
    h.box(-.14, .16, -.20, .20, R - .07, R + .08, 'paint', .02)
    for s in (-1, 1):
        h.box(-.10, .10, s * .50 - .04, s * .50 + .04, R - .09, R + .10, 'paint2', .015)                         # spring housings
        h.prism([(-.12, R + .06), (.12, R + .06), (.05, Z + .03), (-.05, Z + .03)], s * .115, s * .135, 'paint')  # cheeks
        h.tube((0, s * .10, Z), (0, s * .16, Z), .035, 'steel', n=8)
        h.box(-.18, .02, s * .13, s * .22, R - .02, R + .12, 'paint', .015)
    lean = lambda z: .40 - (z - .32) * .70
    for s in (-1, 1):                                           # one bent plate, its upper third folds down
        a = [(lean(z), 0, z) for z in (.32, .80, 1.10)]
        b = [(lean(.32), .36 * s, .32), (lean(.80), .43 * s, .80), (lean(1.12), .16 * s, 1.12)]
        c = [(lean(.36) - .03, .44 * s, .38), (lean(.80) - .05, .52 * s, .80), (lean(1.17), .38 * s, 1.17)]
        d = [(lean(.85) - .12, .58 * s, .84), (lean(1.13) - .10, .56 * s, 1.13)]
        v = a + b + c + d
        f = [(0, 3, 4, 1), (3, 6, 7, 4), (1, 4, 8, 5), (4, 7, 10, 8), (1, 5, 2), (7, 9, 10)]
        with h.levels(0, 1): h.sheet(v, f if s > 0 else [q[::-1] for q in f], .009, 'paint')
        with h.levels(2): h.sheet([a[0], b[0], d[0], d[1], a[2]], [(0, 1, 2), (0, 2, 3, 4)] if s > 0 else [(2, 1, 0), (4, 3, 2, 0)], .009, 'paint')
        h.rivets([(lean(z) + .003, y * s, z) for z in (.42, .60, .88) for y in (.12, .32)], (.82, 0, .57), .014, 'paint')
        for y in (.14, .34): h.box(-.012, .012, -.035, .035, -.03, .03, 'paint2', M=at(lean(.80) + .012, y * s, .80, ry=-35))      # hinges
        h.beam((lean(.95) - .02, .30 * s, .95), (-.30 + .1, .14 * s, R + .13), .02, .02, 'steel')
    with h.levels(3): h.sheet([(lean(.32), -.42, .32), (lean(.32), .42, .32), (lean(1.12), .55, 1.13), (lean(1.12), -.55, 1.13)], [(0, 1, 2, 3)], .01, 'paint')
    T = look((lean(.93) + .004, .22, .93), (lean(.93) + .004 + .82, .22, .93 + .57))
    h.box(0, .006, -.05, .05, -.055, .055, 'bore', M=T)                                                          # window of the sight
    h.box(0, .004, -.070, .070, -.105, .085, 'bore', M=look((lean(Z) + .003, 0, Z), (lean(Z) + .823, 0, Z + .57)))
    h.handwheel((-.24, .20, Z - .10), (0, 1, 0), .085, 'steel', 3, 10); h.handwheel((-.28, .24, Z + .04), (-1, .3, 0), .075, 'steel', 3, 10)
    h.tube((-.24, .13, Z - .10), (-.24, .20, Z - .10), .014, 'steel', n=5)
    h.box(-.20, -.10, .13, .20, Z + .10, Z + .24, 'steel', .01); h.tube((-.24, .165, Z + .22), (-.06, .165, Z + .22), .022, 'steel', n=7)
    h.beam((-.20, .10, Z + .06), (-.46, .30, Z + .0), .02, .05, 'paint2'); h.box(-.52, -.44, .22, .38, Z - .07, Z + .08, 'leather', .02)               # shoulder rest

    e = g.part('gun', (0, 0, Z), 'hull', arc=[-5, 25])
    M = at(0, 0, Z - .055)
    e.lathe([(-.42, .045), (-.40, .062), (.50, .062), (.53, .050), (.56, .050), (.57, .03)], 10, 'paint', M)
    e.box(-.42, .46, -.058, .058, Z - .07, Z - .01, 'paint', .01)
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.30)
    barrel(b, 0, Z, [(-.12, .045), (-.10, .054), (.26, .054), (.30, .044), (.62, .040), (1.14, .030), (1.15, .038), (1.22, .036)], 'paint', .0185, 12)
    b.box(-.445, -.11, -.062, .062, Z - .068, Z + .066, 'paint', .014); b.box(-.41, -.28, -.07, .068, Z - .03, Z + .08, 'steel', .008)
    b.beam((-.36, -.065, Z + .02), (-.42, -.11, Z + .12), .018, .02, 'steel')
    g.place('muzzle', (1.22, 0, Z), parent='barrel')
    wheels(g, lambda w: tyre_wheel(w, R, .135, rim=.68, holes=0, bolts=5, cap=.07), TR, R)

    L = 2.02
    def leg(t, s):
        t.lathe([(-L + .10, .036), (-1.2, .040), (-1.19, .047), (-1.12, .047), (-1.11, .042), (-.10, .046), (.04, .046)], 8, 'paint', None)
        t.box(-.12, .06, -.055, .055, -.06, .06, 'paint', .012)
        t.box(-L - .02, -L + .16, -.05, .05, -.055, .055, 'paint', .012)
        t.sweep([(-L + .35, 0, .035), (-L + .33, 0, .12), (-L + .62, 0, .12), (-L + .60, 0, .037)], .010, 'steel', 4)       # lifting handle
        if s > 0: t.beam((-L, 0, 0), (-L - .12, 0, 0), .05, .05, 'steel'); t.ring((-L - .17, 0, 0), (0, 0, 1), .045, .016, 'steel', 10, 4)
        else: t.tube((-1.75, -.055, .02), (-.35, -.058, .025), .012, 'wood', n=5)
        t.box(-.95, -.55, s * .05, s * .13, -.04, .05, 'paint2', .01)
    def spade(p, s):
        dished(p, -L + .02, .04, .16, .26, back=.13, t=.010)
        for y in (-.07, .07): p.beam((-L + .06, y, .04), (-L - .10, y, -.06), .02, .05, 'paint')
    split_trail(g, (-.10, .155, R + .05), L, 29, leg, spade, .09, pivot=(-L + .06, 0, .04), swing=-165, eye=(-L - .17, 0, 0))
    crew(g, (-.55, .42), (-.62, -.45), (-1.35, -.35), (-1.7, .35), (-2.6, -1.2, 0))
    return g.build()


def bofors():
    g = Model('Bofors37', mats.coats(mats.POLISH_SAND, [(mats.POLISH, .40, 1.3), (mats.POLISH_BROWN, .30, 1.3)], seed=2), crew=5)
    R, TR, Z = .36, .46, .66
    h = g.part('hull')
    h.tube((.0, -.40, R), (.0, .40, R), .038, 'steel', n=8)
    h.box(-.14, .14, -.15, .15, R - .06, R + .09, 'paint', .02)
    for s in (-1, 1):
        h.beam((0, s * .33, R), (-.20, s * .30, R + .10), .06, .05, 'paint2')                                     # swinging arms of the springs
        h.prism([(-.12, R + .07), (.10, R + .07), (.05, Z + .02), (-.06, Z + .02)], s * .095, s * .115, 'paint')
    # Shield: leaning top, a middle part that runs forward beside the barrel, a flap hanging to the ground
    prof = [(-.20, 1.03), (.05, .80), (.24, .70), (.47, .61), (.56, .55)]
    flap = [(.56, .545), (.60, .30), (.67, .09)]
    for s in (-1, 1):
        def strip(q, y0, y1, t=.007):
            v = [(x, s * y, z) for x, z in q for y in (y0, y1)]
            f = [(2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1) for i in range(len(q) - 1)]
            h.sheet(v, f if s > 0 else [c[::-1] for c in f], t, 'paint')
        with h.levels(0, 1): strip(prof[:2], .002, .50); strip(prof[1:], .060, .53); strip(flap, .075, .52)
        with h.levels(2): strip([prof[0], prof[1], prof[4]], .03, .53); strip([flap[0], flap[2]], .075, .52)
        with h.levels(3): strip([prof[0], prof[1]], 0, .53); strip([prof[1], flap[2]], .06, .53)
        h.rivets([(x, s * y, z + .006) for x, z in ((-.06, .91), (.16, .745), (.36, .655)) for y in (.14, .30, .44)], (.6, 0, .8), .012, 'paint')
        for y in (.16, .42): h.tube((.565, s * y - .04, .55), (.565, s * y + .04, .55), .014, 'steel', n=5)
        h.beam((-.02, s * .10, .62), (-.12, s * .20, .93), .022, .022, 'steel')
    T = look((-.09, .17, .93), (.59, .17, 1.67))
    h.box(0, .006, -.035, .035, -.075, .075, 'bore', M=T)
    h.handwheel((-.18, .22, .60), (0, 0, 1), .080, 'steel', 3, 10); h.tube((-.18, .22, .47), (-.18, .22, .60), .016, 'steel', n=5)
    h.handwheel((-.22, .20, .74), (-1, .4, 0), .070, 'steel', 3, 10); h.box(-.18, -.09, .12, .19, .74, .86, 'steel', .01); h.tube((-.22, .155, .85), (-.06, .155, .85), .02, 'steel', n=7)
    h.beam((-.16, .10, .70), (-.50, .22, .70), .02, .04, 'paint2'); h.lathe([(0, .09), (.015, .09)], 10, 'paint2', at(-.50, .22, .70, rz=-15))        # shoulder guard

    e = g.part('gun', (0, 0, Z), 'hull', arc=[-10, 25])
    e.lathe([(-.34, .040), (.36, .040), (.38, .030)], 8, 'paint', at(0, 0, Z - .075)); e.box(-.36, .34, -.05, .05, Z - .085, Z - .03, 'paint', .01)
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.28)
    barrel(b, 0, Z, [(-.18, .050), (-.16, .060), (.16, .060), (.20, .050), (.46, .046), (.48, .038), (1.12, .031), (1.125, .045), (1.24, .045), (1.25, .036)], 'paint', .0185, 12)
    b.box(-.42, -.17, -.065, .065, Z - .065, Z + .070, 'paint', .014); b.box(-.425, -.25, -.030, .030, Z - .02, Z + .072, 'bright')
    for k in range(6):
        a = tau * k / 6
        b.box(1.15, 1.22, -.008, .008, .044, .047, 'bore', M=at(0, 0, Z, rx=math.degrees(a)))                     # holes of the pepper-pot brake
    g.place('muzzle', (1.25, 0, Z), parent='barrel')
    wheels(g, lambda w: tyre_wheel(w, R, .12, rim=.76, holes=0, bolts=4, cap=.012, dish=.012), TR, R)

    L = 1.74
    def leg(t, s):
        t.lathe([(-L + .08, .030), (-.75, .036), (-.74, .048), (-.60, .048), (-.59, .042), (.03, .048)], 8, 'paint', None)
        t.box(-.12, .06, -.055, .055, -.06, .06, 'paint', .012); t.box(-L - .02, -L + .14, -.045, .045, -.05, .05, 'paint', .012)
        t.sheet([(-.42, -.02 + s * .13, .15), (-.42, -.02 - s * .13 + .04, .15), (-.92, -s * .13, .11), (-.92, s * .13, .11)], [(0, 1, 2, 3) if s < 0 else (3, 2, 1, 0)], .035, 'leather')     # knee pads
        t.beam((-.66, 0, .03), (-.66, 0, .12), .06, .05, 'steel')
        t.sweep([(-L + .34, 0, .028), (-L + .32, 0, .10), (-L + .56, 0, .10), (-L + .54, 0, .03)], .009, 'steel', 4)
        if s > 0: t.beam((-L, 0, 0), (-L - .10, 0, 0), .05, .05, 'steel'); t.ring((-L - .15, 0, 0), (0, 0, 1), .045, .016, 'steel', 10, 4)
        else: t.tube((-L + .35, -.045, .0), (-.30, -.06, .02), .011, 'wood', n=5)
    def spade(p, s):
        dished(p, -L + .02, .035, .15, .24, back=.12, t=.010)
        for y in (-.06, .06): p.beam((-L + .05, y, .035), (-L - .09, y, -.05), .02, .045, 'paint')
    split_trail(g, (-.10, .13, R + .04), L, 25, leg, spade, .09, pivot=(-L + .05, 0, .035), swing=-165, eye=(-L - .15, 0, 0))
    crew(g, (-.60, .46), (-.66, -.46), (-1.35, -.32), (-1.65, .32), (-2.4, -1.2, 0))
    return g.build()


def pak38():
    g = Model('Pak38', mats.coats(mats.GREY), crew=5)
    R, TR, Z = .40, .80, .76
    h = g.part('hull')
    h.tube((.0, -.72, R), (.0, .72, R), .045, 'steel', n=8); h.box(-.18, .18, -.24, .24, R - .07, R + .10, 'paint', .02)
    for s in (-1, 1):
        h.prism([(-.16, R + .08), (.14, R + .08), (.06, Z + .03), (-.08, Z + .03)], s * .13, s * .155, 'paint')
        # one shield, leaning back, its sides bent round the crew; a skirt between the wheels
        rows = ((.46, .30), (.80, .09), (1.05, -.06))
        def sh(d):
            cols = lambda z, x: [(x + d, s * .13, z), (x + d, s * .42, z), (x + d - .10, s * .58, z), (x + d - .28, s * .665, z - (.05 if z > 1 else 0))]
            v = [q for z, x in rows for q in cols(z, x)]
            f = [(4 * i + k, 4 * i + k + 1, 4 * i + k + 5, 4 * i + k + 4) for i in range(2) for k in range(3)]
            h.sheet(v, f if s > 0 else [q[::-1] for q in f], .006, 'paint')
        with h.levels(0, 1, 2): sh(0)
        with h.levels(0): sh(-.04)
        h.rivets([(.30 - (z - .46) * .61 + .003, s * y, z) for z in (.52, .70, .95) for y in (.17, .37)], (.85, 0, .52), .014, 'paint')
    with h.levels(3): h.sheet([(.32, -.68, .27), (.32, .68, .27), (-.10, .62, 1.04), (-.10, -.62, 1.04)], [(0, 1, 2, 3)], .01, 'paint')
    h.sheet([(-.02 + .32, -.68, .27), (.32, .68, .27), (.32, .66, .48), (.32, -.66, .48)], [(0, 1, 2, 3)], .008, 'paint')
    h.sheet([(-.055, -.13, 1.04), (-.055, .13, 1.04), (.02, .13, .91), (.02, -.13, .91)], [(3, 2, 1, 0)], .006, 'paint')
    h.box(0, .005, -.05, .05, -.05, .05, 'bore', M=look((.052, .25, .87), (.902, .25, 1.39)))
    h.handwheel((-.28, .26, .72), (0, 1, 0), .10, 'steel', 3, 10); h.handwheel((-.34, .30, .88), (-1, .3, 0), .085, 'steel', 3, 10); h.box(-.22, -.12, .16, .24, .88, 1.0, 'steel', .01)
    seat(h, (-.62, .30, .50), .13, 'leather', (-.20, .22, .42))
    e = g.part('gun', (0, 0, Z), 'hull', arc=[-8, 27])
    e.box(-.62, .92, -.085, .085, Z - .14, Z - .04, 'paint', .02); e.lathe([(-.60, .05), (.96, .05), (.99, .035)], 8, 'paint', at(0, 0, Z - .115))
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.45)
    barrel(b, 0, Z, [(-.22, .06), (-.20, .075), (.95, .075), (1.0, .060), (2.30, .046), (2.31, .050), (2.33, .062), (2.40, .088), (2.44, .088), (2.47, .060), (2.52, .060), (2.55, .088), (2.60, .088), (2.62, .06)], 'paint', .026, 14)
    b.box(-.567, -.20, -.10, .10, Z - .10, Z + .09, 'paint', .02); b.box(-.50, -.34, -.11, .11, Z - .05, Z + .11, 'steel', .01)
    g.place('muzzle', (2.62, 0, Z), parent='barrel')
    wheels(g, lambda w: cast_wheel(w, R, .115, spokes=8, tyre=.05, hub=.13, cap=.06, wide=.10, narrow=.055), TR, R)
    L = 2.10
    def leg(t, s):
        t.lathe([(-L + .08, .040), (-.20, .055), (.05, .055)], 8, 'paint', None); t.box(-L - .02, -L + .16, -.055, .055, -.06, .06, 'paint', .012); t.box(-.14, .07, -.065, .065, -.07, .07, 'paint', .012)
        t.sweep([(-L + .42, 0, .04), (-L + .40, 0, .13), (-L + .70, 0, .13), (-L + .68, 0, .045)], .011, 'steel', 4)
        if s > 0: t.beam((-L, 0, 0), (-L - .12, 0, 0), .05, .05, 'steel'); t.ring((-L - .17, 0, 0), (0, 0, 1), .05, .018, 'steel', 10, 4)
        t.box(-1.35, -.80, s * .055, s * .14, -.05, .05, 'paint2', .01)
    def spade(p, s):
        dished(p, -L + .02, .04, .20, .32, back=.15, t=.012)
        for y in (-.09, .09): p.beam((-L + .06, y, .04), (-L - .11, y, -.08), .025, .055, 'paint')
    split_trail(g, (-.13, .20, R + .05), L, 30, leg, spade, .10, pivot=(-L + .06, 0, .04), swing=-165, eye=(-L - .17, 0, 0))
    crew(g, (-.62, .40), (-.72, -.50), (-1.45, -.38), (-1.8, .38), (-2.6, -1.3, 0))
    return g.build()


ALL = dict(pak36=pak36, bofors=bofors, pak38=pak38)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])
