"""Heavy German guns.
15 cm sFH 18: barrel 4.440 m (29.5 calibres), width 2.225, height 1.707, length 7.849 on the march (barrel drawn back), 5512 kg, 0 to 45 degrees, traverse 60 (wikipedia).
10 cm s. K 18: the same carriage, barrel 5.460 m (52 calibres), 5642 kg.   21 cm Moerser 18: barrel 6.510 m (31 calibres), 16700 kg, box trail, 0 to 70.
(Both wikipedia; the mortar's elevation there -6 to +70, the gun's 0 to +48.) Seen: sFH 18 at Mareth, Borden, Hameenlinna, Sevastopol; K 18 at Sofia and Fermont; Moerser at Aberdeen, Fort Sill, Bundesarchiv 101I-113-0031-30A.
Where the barrel lies over the axle is measured in "Musee mil marith 01": muzzle 2.7 m before it. Wheels 1.24 m (guess), of the Moerser 1.50 m (guess)."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
import mats, check


def disc_wheel(p, r, w, holes=8, rim=.80):
    """Pressed steel wheel with round holes near the rim and a solid tyre of two bands."""
    return tyre_wheel(p, r, w, 'paint2', rim=rim, holes=holes, bolts=0, cap=.09, dish=.02)


def hole_ring(p, r, w, n, at_, size):
    """Dark round holes: flat spots just before the disc, on both sides."""
    c, h = p.origin, w / 2
    v, f = [], []
    for k in range(n):
        a = tau * (k + .5) / n
        for y, q in ((h * .42, 1), (-h * .4 - .006, -1)):
            m = len(v)
            v += [c + V((cos(a) * at_ + cos(tau * j / 8) * size, y, sin(a) * at_ + sin(tau * j / 8) * size)) for j in range(8)]
            f.append(list(range(m, m + 8))[::-q])
    with p.levels(0, 1): p.shell(v, f, 'bore', None, False)


def eighteen(name, length, profile, bore, muzzle):
    """The carriage shared by the 15 cm howitzer and the 10 cm gun. profile runs from the breech ring forward."""
    g = Model(name, mats.coats(mats.GREY, mats.BROWN, size=2.4, seed=5), crew=7)
    R, TR, Z, TX = .62, .96, 1.27, -.30
    BACK = muzzle - length
    h = g.part('hull')
    h.tube((0, -.86, R), (0, .86, R), .065, 'steel', n=8); h.box(-.26, .20, -.40, .40, R - .13, R + .14, 'paint', .03)
    h.box(-.50, -.05, -.36, .36, R - .10, R + .22, 'paint', .03)                                                # lower carriage
    for s in (-1, 1):
        h.beam((.05, s * .30, R), (.62, s * .34, R - .06), .06, .08, 'paint2'); h.tube((-.40, s * .46, R - .16), (-.40, s * .46, R + .24), .06, 'steel', n=8)
        h.box(-.55, -.24, s * .36, s * .58, R - .12, R + .20, 'paint', .025)
        h.prism([(-.62, R + .20), (.12, R + .20), (.08, R + .45), (-.12, Z + .02), (-.22, Z + .09), (-.40, Z + .09), (-.52, Z - .02), (-.66, R + .45)], s * .235, s * .275, 'paint')      # cheeks
        h.tube((TX, s * .20, Z - .02), (TX, s * .32, Z - .02), .075, 'steel', n=10)
        # the leaning cylinders that balance the barrel
        h.turned((.52, s * .33, R + .02), (.02, s * .30, Z + .20), [(0, .045), (.04, .095), (.10, .105), (.86, .105), (.90, .085), (1, .06)], 'paint', 12)
        h.beam((.40, s * .33, R - .02), (.0, s * .33, R + .10), .07, .10, 'paint')
    h.tube((.62, -.80, R - .06), (.62, .80, R - .06), .024, 'paint', n=6)
    for s in (-1, 1): h.tube((.62, s * .78, R - .06), (.02, s * .80, R), .02, 'paint', n=5)
    # laying gear: left the sight and traverse, right the elevation
    h.box(-.66, -.42, .28, .44, .98, 1.26, 'paint2', .02); h.handwheel((-.62, .52, 1.00), (0, 1, 0), .16, 'steel'); h.handwheel((-.72, .40, 1.18), (-1, .2, 0), .13, 'steel')
    h.box(-.56, -.38, .32, .46, 1.40, 1.56, 'steel', .015); h.tube((-.47, .39, 1.26), (-.47, .39, 1.42), .03, 'steel', n=6); h.tube((-.47, .39, 1.55), (-.47, .39, 1.70), .024, 'steel', n=6)
    h.handwheel((-.60, -.50, 1.02), (0, -1, 0), .17, 'steel'); h.box(-.66, -.46, -.42, -.28, .94, 1.16, 'paint2', .02)
    h.box(-1.02, -.70, .30, .56, .62, .645, 'paint2')                                                             # platform for the layer

    e = g.part('gun', (TX, 0, Z - .02), 'hull', arc=[0, 45])
    e.box(-2.05, 1.30, -.17, .17, Z - .36, Z - .20, 'paint', .02)                                                # long cradle: the breech runs back on it
    for s in (-1, 1): e.box(-2.05, 1.30, s * .17, s * .205, Z - .22, Z - .175, 'steel'); e.rivets([(-1.95 + .30 * k, s * .172, Z - .30) for k in range(10)], (0, s, 0), .016, 'paint')
    with e.levels(3): e.prism([(-2.05, Z - .36), (1.45, Z - .42), (1.05, Z + .38), (-.95, Z + .38)], -.15, .15, 'paint')      # cradle and both cylinders as one lump
    e.lathe([(-1.0, .08), (1.34, .08), (1.36, .11), (1.50, .115), (1.58, .09), (1.62, .04)], 10, 'paint', at(0, 0, Z - .32))
    e.lathe([(-.98, .10), (-.94, .13), (.05, .13), (.07, .115), (.98, .115), (1.02, .125), (1.08, .115), (1.12, .07)], 12, 'paint', at(0, 0, Z + .30))
    e.box(-.80, -.30, -.15, .15, Z + .10, Z + .28, 'paint', .03); e.box(-.05, .12, -.16, .16, Z + .08, Z + .28, 'paint', .03)
    for s in (-1, 1): e.prism([(-.62, Z - .22), (.05, Z - .22), (.0, Z + .10), (-.52, Z + .10)], s * .175, s * .20, 'paint')
    e.prism([(-.75, Z - .34), (.12, Z - .34), (.0, Z - .52), (-.32, Z - .62), (-.60, Z - .54)], -.04, .04, 'paint2')

    b = g.part('barrel', (0, 0, Z), 'gun', recoil=1.10, stow=[-.95, 0, 0, 0, 0, 0])
    barrel(b, 0, Z, profile, 'paint', bore, 18)
    with b.levels(3): b.beam((BACK, 0, Z), (muzzle, 0, Z), .36, .36, 'paint', bore * 3.2, bore * 3.2)
    b.box(BACK, BACK + .62, -.24, .24, Z - .22, Z + .23, 'paint', .05); b.box(BACK + .10, BACK + .42, -.29, .25, Z - .13, Z + .13, 'steel', .015)
    b.lathe([(-.004, bore * 1.5), (0, bore * 1.2)], 12, 'bore', at(BACK, 0, Z, rz=180)); b.box(BACK + .62, .6, -.12, .12, Z - .19, Z - .12, 'paint2')
    b.beam((BACK + .25, -.28, Z + .10), (BACK + .05, -.36, Z + .30), .035, .04, 'steel')
    g.place('muzzle', (muzzle, 0, Z), parent='barrel')
    def wheel(w):
        disc_wheel(w, R, .19, 0, .82); hole_ring(w, R, .19, 8, R * .60, .052)
    wheels(g, wheel, TR, R)

    L = 4.15
    def leg(t, s):
        with t.levels(3): t.beam((.1, 0, 0), (-L - .15, 0, -.03), .21, .34, 'paint', .40, .18)
        t.prism([(.10, .17), (.10, -.17), (-1.6, -.17), (-L + .25, -.095), (-L, -.08), (-L, .09), (-L + .30, .11), (-1.6, .17)], -.085, .085, 'paint')
        t.box(-2.6, -.10, -.105, .105, .17, .184, 'paint'); t.box(-2.4, -.10, -.105, .105, -.184, -.17, 'paint')
        t.rivets([(-.25 - q * .42, s * .085, z) for q in range(9) for z in (.12 - max(0, q - 3) * .008, -.12 + max(0, q - 3) * .009)], (0, s, 0), .018, 'paint')
        # a broad spade for soft ground, carried on the outside of the leg
        with t.at(at(-2.05, s * .088, .02)): t.sheet([(-.28, 0, .20), (.28, 0, .20), (.28, s * .15, .06), (-.28, s * .15, .06), (.28, s * .15, -.12), (-.28, s * .15, -.12), (.28, 0, -.24), (-.28, 0, -.24)], [q if s > 0 else q[::-1] for q in [(0, 1, 2, 3)[::-1], (3, 2, 4, 5)[::-1], (5, 4, 6, 7)[::-1]]], .012, 'paint')
        t.box(-1.30, -.75, s * .085, s * .24, -.08, .12, 'paint2', .015)
        t.sweep([(-3.2, s * .09, .04), (-3.22, s * .19, .05), (-3.55, s * .19, .04), (-3.57, s * .09, .03)], .016, 'steel', 5); t.sweep([(-3.0, 0, .13), (-3.02, 0, .26), (-3.30, 0, .26), (-3.32, 0, .12)], .015, 'steel', 5)
        t.box(-L - .06, -L + .28, -.13, .13, -.10, .11, 'paint', .02)
        if s > 0: t.beam((-L, 0, .0), (-L - .20, 0, 0), .10, .09, 'steel'); t.ring((-L - .29, 0, 0), (0, 0, 1), .075, .028, 'steel', 12, 6)
        else: t.tube((-3.6, -.05, .13), (-1.0, -.06, .20), .022, 'wood', n=5); t.lathe([(0, .068), (.20, .068)], 8, 'wood', at(-3.8, -.05, .125, ry=-1.5))
    def spade(p, s):
        dished(p, -L + .0, .08, .34, .44, back=.20, t=.016)
        for y in (-.15, .15): p.beam((-L + .08, y, .07), (-L - .16, y, -.14), .035, .08, 'paint')
        p.tube((-L + .08, -.19, .07), (-L + .08, .19, .07), .026, 'steel', n=6)
    split_trail(g, (-.42, .45, R + .04), L, 29, leg, spade, .11, pivot=(-L + .08, 0, .07), swing=-170, eye=(-L - .29, 0, 0), level=-1)
    crew(g, (-1.15, .78), (-1.05, -.80), (-2.3, .35), (-2.6, -.40), (-3.4, .7), (-3.8, -.6), (-3.2, 3.2, 0))
    return g.build()


def sfh18():
    return eighteen('Howitzer150', 4.44, [(-1.10, .16), (-1.08, .185), (-.10, .185), (-.04, .165), (.95, .160), (1.0, .150), (2.55, .115), (2.62, .128), (2.73, .128), (2.75, .118)], .075, 2.75)


def k18():
    return eighteen('Gun105', 5.46, [(-1.10, .15), (-1.08, .175), (.10, .175), (.16, .150), (1.25, .145), (1.30, .128), (3.50, .080), (3.55, .094), (3.75, .094), (3.77, .084)], .0525, 3.77)


def mrs18():
    g = Model('Mortar210', mats.coats(mats.GREY, mats.BROWN, size=2.8, seed=9), crew=7)
    R, TR, Z, TX = .75, 1.18, 1.86, -1.25
    MU, BACK = 3.40, -3.11
    h = g.part('hull')
    h.tube((0, -1.05, R), (0, 1.05, R), .08, 'steel', n=8); h.box(-.40, .42, -.62, .62, R - .20, R + .16, 'paint', .04)
    # the box trail with walkways, a turntable plate under it, spade gear at the end
    for s in (-1, 1):
        h.prism([(.35, R + .18), (.35, R - .18), (-1.2, .42), (-4.7, .30), (-6.0, .22), (-6.0, .52), (-4.8, .80), (-3.2, 1.06), (-1.2, 1.22), (-.2, 1.10)], s * .46, s * .52, 'paint')
        h.rivets([mix((-.8, s * .52, 1.10), (-4.6, s * .52, .74), k / 9) for k in range(10)] + [mix((-.8, s * .52, .50), (-4.6, s * .52, .38), k / 9) for k in range(10)], (0, s, 0), .022, 'paint')
        h.box(-3.9, -1.1, s * .54, s * .98, .50, .525, 'paint2')                                                 # step for the crew
        for x in (-3.7, -2.5, -1.3): h.beam((x, s * .52, .40), (x, s * .95, .50), .05, .05, 'paint')
        # mudguards
        arc = [(R + .10 + .02) * V((cos(a), 0, sin(a))) + V((0, 0, R)) for a in [radians(q) for q in (12, 45, 78, 111, 144)]]
        h.sheet([p + V((0, s * y, 0)) for p in arc for y in (TR - .17, TR + .19)], [(2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1) if s < 0 else (2 * i + 1, 2 * i + 3, 2 * i + 2, 2 * i) for i in range(4)], .012, 'paint')
        h.beam((.1, s * .62, R + .1), (.0, s * TR, R + .1 + R), .04, .04, 'paint')
        h.sweep([(.45, s * .55, R), (.80, s * .62, R - .05), (1.0, s * .95, R + .10), (.72, s * TR, R + .62)], .026, 'paint', 5)
        # recoil springs of the spade
        h.lathe([(0, .07), (.9, .07)], 8, 'steel', at(-5.75, s * .30, .74, ry=-6)); h.turned((-6.05, s * .30, .40), (-5.0, s * .30, .86), [(0, .05), (1, .05)], 'paint', 6)
    h.box(-4.8, -.6, -.46, .46, .50, .56, 'paint2'); h.box(-6.05, -5.5, -.52, .52, .20, .50, 'paint', .03)
    h.lathe([(0, .85), (.10, .85), (.16, .55), (.34, .50)], 18, 'paint2', at(-1.6, 0, .02, ry=-90))              # turntable under the balance point
    dished(h, -6.0, .34, .62, .60, back=.25, t=.02); h.beam((-6.05, 0, .42), (-6.35, 0, .42), .14, .12, 'steel'); h.ring((-6.46, 0, .42), (0, 0, 1), .09, .034, 'steel', 12, 6)
    h.box(.42, .95, -.75, .75, R - .12, R + .02, 'paint', .02); h.tube((.95, -.95, R - .05), (.95, .95, R - .05), .03, 'steel', n=6)
    # upper carriage: a sledge that slides back on the trail with the shot
    u = g.part('turret', (-1.45, 0, 1.06), 'hull', arc=[-8, 8])
    u.box(-4.1, -.15, -.40, .40, 1.02, 1.20, 'paint', .03); u.box(-3.95, -2.4, -.34, .34, 1.20, 1.205, 'bore')
    for s in (-1, 1):
        u.prism([(-2.2, 1.18), (-.35, 1.18), (-.55, 1.45), (-1.05, Z + .10), (-1.40, Z + .10), (-1.9, 1.52)], s * .36, s * .42, 'paint')
        u.tube((TX, s * .30, Z - .04), (TX, s * .48, Z - .04), .10, 'steel', n=10)
        u.turned((-.15, s * .52, 1.05), (-.95, s * .50, 2.05), [(0, .07), (.03, .13), (.90, .13), (.94, .10), (1, .07)], 'paint', 12)
    u.handwheel((-1.75, .60, 1.56), (0, 1, 0), .22, 'steel'); u.handwheel((-2.15, .60, 1.52), (0, 1, 0), .17, 'steel'); u.handwheel((-1.75, -.60, 1.56), (0, -1, 0), .22, 'steel')
    for s in (-1, 1): u.box(-2.3, -1.6, s * .42, s * .56, 1.25, 1.64, 'paint2', .02)
    u.box(-1.95, -1.75, .46, .62, 1.75, 1.95, 'steel', .015); u.tube((-1.85, .54, 1.5), (-1.85, .54, 2.15), .03, 'steel', n=6)

    e = g.part('gun', (TX, 0, Z - .04), 'turret', arc=[0, 70])
    e.box(-2.9, 1.35, -.24, .24, Z - .50, Z - .28, 'paint', .03); e.lathe([(-1.2, .11), (1.38, .11), (1.44, .13), (1.62, .13), (1.68, .07)], 10, 'paint', at(0, 0, Z - .44))
    for s in (-1, 1): e.prism([(-1.9, Z - .30), (-.5, Z - .30), (-.65, Z + .16), (-1.75, Z + .16)], s * .27, s * .31, 'paint')
    e.lathe([(-2.35, .12), (-2.30, .17), (-1.20, .17), (-1.16, .15), (-.10, .15), (-.05, .165), (.08, .15), (.12, .08)], 14, 'paint', at(0, 0, Z + .43))
    e.box(-2.1, -1.5, -.18, .18, Z + .18, Z + .40, 'paint', .03); e.box(-.85, -.65, -.22, .22, Z + .16, Z + .42, 'paint', .03)
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.80, stow=[-1.6, 0, 0, 0, 0, 0])
    barrel(b, 0, Z, [(-2.5, .22), (-2.45, .26), (-.55, .26), (-.45, .225), (.85, .215), (.92, .195), (3.20, .155), (3.24, .172), (3.38, .172), (3.40, .16)], 'paint', .1055, 20)
    b.box(BACK, BACK + .85, -.36, .36, Z - .34, Z + .34, 'paint', .07); b.box(BACK + .15, BACK + .60, -.42, .36, Z - .19, Z + .19, 'steel', .02); b.lathe([(-.004, .16), (0, .13)], 14, 'bore', at(BACK, 0, Z, rz=180))
    g.place('muzzle', (MU, 0, Z), parent='barrel')
    def wheel(w): disc_wheel(w, R, .24, 0, .82); hole_ring(w, R, .24, 8, R * .60, .065)
    wheels(g, wheel, TR, R)
    g.place('hitch', (-6.46, 0, .42), (-1, 0, 0), 'hull')
    crew(g, (-1.75, .98, -90, .525), (-1.75, -.98, 90, .525), (-3.35, .78, -73, .525), (-3.35, -.78, 73, .525), (-4.8, 1.1), (-5.2, -1.1), (-4.4, 3.0, 0), clips=('ServeHigh', 'ServeHigh', 'LoadHigh', 'LoadHigh'))
    return g.build('big')


ALL = dict(sfh18=sfh18, k18=k18, mrs18=mrs18)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])
