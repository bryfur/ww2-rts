"""10.5 cm leFH 18, the light howitzer of every German division: as it stood in September 1939, without muzzle brake, on cast metal wheels.
Sources: barrel 2.941 m (28 calibres), width 1.977, height 1.880, length 6.10 on the march, 1985 kg, elevation -5 to +42, traverse 56 degrees (wikipedia, 10.5 cm leFH 18);
shapes from photographs in the Bundesarchiv (101I-031-2415-16) and in the museums of Dukla, Hameenlinna and Saumur (Wikimedia Commons).
Guessed from the photographs: wheel 1.30 m across, height of the bore 1.24 m, splay of the trail legs 27 degrees, all thicknesses."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
import mats, check

R, TRACK, BORE, MUZZLE, BACK = .65, 1.66, 1.24, 2.42, -.52      # MUZZLE - BACK = 2.94
LEG, SPLAY = 3.30, 27


def make():
    g = Model('Howitzer105', mats.coats(mats.GREY, mats.BROWN, size=1.6, seed=2), crew=7)
    h = g.part('hull')
    # axle, lower carriage and the pivot under it
    h.tube((0, -.80, R), (0, .80, R), .055, 'steel', n=8)
    h.box(-.16, .16, -.52, .52, R - .09, R + .09, 'paint', .03)
    h.box(-.36, .30, -.22, .22, R - .17, R + .04, 'paint', .03)
    for s in (-1, 1):
        h.hexa([(-.30, s * .20 - .09, R - .15), (-.08, s * .20 - .09, R - .15), (-.08, s * .20 + .09, R - .15), (-.30, s * .20 + .09, R - .15)],
               [(-.30, s * .27 - .10, R + .13), (-.06, s * .27 - .10, R + .13), (-.06, s * .27 + .10, R + .13), (-.30, s * .27 + .10, R + .13)], 'paint', .02)
        h.tube((-.20, s * .30, R - .17), (-.20, s * .30, R + .17), .045, 'steel', n=8)                          # pin of the trail
        # cheeks of the upper carriage, up to the trunnions
        h.prism([(-.34, R + .04), (.26, R + .04), (.20, R + .30), (.07, BORE - .02), (.02, BORE + .05), (-.08, BORE + .05), (-.14, BORE - .04), (-.36, R + .22)], s * .185, s * .215, 'paint')
        h.tube((-.03, s * .17, BORE - .03), (-.03, s * .26, BORE - .03), .055, 'steel', n=10)                   # trunnion
        # equilibrator: a leaning cylinder with a spring, in front of the shield
        h.turned((.42, s * .37, R + .10), (.17, s * .37, BORE + .30), [(0, .045), (.05, .06), (.9, .06), (.93, .045), (1, .035)], 'paint', 10)
        h.beam((.40, s * .37, R + .12), (.10, s * .27, R + .03), .05, .05, 'paint')
        h.box(-.02, .10, s * .52, s * .60, R - .30, R + .16, 'paint2', .015)                                    # brake
    # Shield: two leaning halves, bent back at the outside, a hood over the slot for the barrel
    def lean(z): return .44 - (z - .70) * .60                   # x of its plane at a height
    for s in (-1, 1):
        z = [.72, 1.02, 1.34, 1.60, 1.80]
        a = [(lean(q), .165 * s, q) for q in z]
        b = [(lean(q), .50 * s, q) for q in z[:4]] + [(lean(1.79), .47 * s, 1.79)]
        c = [(lean(.72) - .04, .60 * s, .72), (lean(1.02) - .06, .67 * s, 1.02), (lean(1.34) - .10, .745 * s, 1.36), (lean(1.60) - .13, .745 * s, 1.60), (lean(1.70) - .10, .66 * s, 1.72)]
        v = a + b + c
        f = [(i, 5 + i, 6 + i, 1 + i) for i in range(4)] + [(5 + i, 10 + i, 11 + i, 6 + i) for i in range(4)]
        with h.levels(0, 1): h.sheet(v, f if s > 0 else [q[::-1] for q in f], .014, 'paint')
        with h.levels(2):
            w = [a[0], a[4], c[4], c[2], c[0]]
            h.sheet(w, [(0, 4, 3, 2, 1)] if s > 0 else [(0, 1, 2, 3, 4)], .014, 'paint')
        # stiffeners and what hangs on it
        h.beam((lean(.80) - .03, .34 * s, .80), (lean(1.70) - .03, .34 * s, 1.70), .05, .03, 'paint', up=(1, 0, 0))
        h.beam((lean(1.10) - .01, .20 * s, 1.10), (-.30, .20 * s, .98), .035, .035, 'paint')
        h.rivets([(lean(q) + .002, y * s, q) for q in (.80, 1.10, 1.44, 1.70) for y in (.215, .45)], (.86, 0, .5), .016, 'paint')
        h.box(-.02, .02, -.05, .05, -.02, .02, 'steel', M=at(lean(1.5) + .02, .60 * s, 1.5, ry=-30))
        # lower flap, hanging from the axle
    h.sheet([(.44, -.60, .70), (.44, .60, .70), (.46, .58, .50), (.46, -.58, .50), (.62, .54, .30), (.62, -.54, .30)], [(3, 2, 1, 0), (5, 4, 2, 3)], .012, 'paint')
    for y in (-.4, 0, .4): h.tube((.47, y - .06, .50), (.47, y + .06, .50), .018, 'steel', n=5)
    h.sheet([(lean(1.60) + .01, -.165, 1.60), (lean(1.60) + .01, .165, 1.60), (lean(1.80) + .01, .165, 1.80), (lean(1.80) + .01, -.165, 1.80), (lean(1.88) + .01, .09, 1.88), (lean(1.88) + .01, -.09, 1.88)],
            [(0, 1, 2, 3), (3, 2, 4, 5)], .014, 'paint')
    with h.levels(3): h.sheet([(lean(.72), -.60, .72), (lean(.72), .60, .72), (lean(1.82) - .06, .70, 1.80), (lean(1.82) - .06, -.70, 1.80)], [(0, 1, 2, 3)], .014, 'paint')
    # Laying: seat and wheels on the left, elevation on the right; the sight looks through the shield
    h.handwheel((-.42, .40, .98), (-.6, .8, 0), .135, 'steel')
    h.sweep([(-.40, .37, .98), (-.30, .28, .92), (-.22, .20, .88)], .022, 'paint', 6)
    h.handwheel((-.30, -.40, 1.02), (0, -1, 0), .150, 'steel')
    h.tube((-.30, -.20, 1.02), (-.30, -.40, 1.02), .022, 'paint', n=6)
    h.box(-.30, -.16, .24, .36, 1.18, 1.36, 'paint2', .02); h.tube((-.23, .30, 1.36), (-.23, .30, 1.58), .028, 'steel', n=8)
    h.box(-.28, -.16, .26, .34, 1.56, 1.66, 'steel', .015); h.box(lean(1.62) + .004, lean(1.62) + .008, .24, .36, 1.52, 1.62, 'bore', M=at())

    # What rises and falls: the cradle with the recoil cylinder in it, the return cylinder on top
    e = g.part('gun', (-.03, 0, BORE - .03), 'hull', arc=[-5, 42])
    z = BORE - .20
    e.box(-1.22, 1.38, -.13, .13, z - .07, z + .05, 'paint', .015)
    for s in (-1, 1):
        e.box(-1.22, 1.38, s * .13, s * .165, z + .03, z + .065, 'paint2')                                      # rails the barrel slides on
        e.box(-1.10, -.52, s * .165, s * .185, z - .06, z + .20, 'paint', .01) if s > 0 else None               # guard that keeps the gunner from the recoil
    e.lathe([(-1.10, .055), (-1.08, .075), (1.52, .075), (1.55, .06), (1.60, .06), (1.63, .045)], 10, 'paint', at(0, 0, z - .06))
    e.lathe([(1.30, .088), (1.38, .088)], 10, 'steel', at(0, 0, z - .06))
    e.lathe([(-.34, .05), (-.30, .062), (1.58, .062), (1.60, .075), (1.66, .075), (1.68, .05)], 10, 'paint', at(0, 0, BORE + .215))
    e.box(-.30, .42, -.10, .10, BORE + .06, BORE + .19, 'paint', .03)
    for s in (-1, 1): e.sweep([(1.42, s * .02, BORE + .29), (1.42, s * .13, BORE + .20), (1.42, s * .165, BORE), (1.42, s * .15, z - .02)], .020, 'paint', 5)
    e.prism([(-.25, z - .05), (.35, z - .05), (.30, z - .20), (.05, z - .32), (-.12, z - .30)], -.05, .05, 'paint')  # toothed arc
    e.beam((-1.05, .20, z + .20), (-1.05, .34, z + .20), .04, .03, 'steel'); e.beam((-1.05, .34, z + .20), (-.85, .38, z + .02), .03, .03, 'steel')

    b = g.part('barrel', (0, 0, BORE), 'gun', recoil=1.05)
    barrel(b, 0, BORE, [(-.14, .10), (-.12, .125), (.62, .125), (.66, .112), (1.36, .105), (1.40, .094), (2.22, .080), (2.28, .092), (MUZZLE - .015, .092), (MUZZLE, .084)], 'paint', .0525, 16)
    b.box(BACK, -.12, -.165, .165, BORE - .16, BORE + .145, 'paint', .03)
    b.box(BACK + .07, BACK + .27, -.20, .17, BORE - .085, BORE + .085, 'steel', .012)                           # sliding block, to the right
    b.lathe([(-.004, .075), (.0, .058)], 12, 'bore', at(BACK, 0, BORE, rz=180))
    b.beam((BACK + .16, -.19, BORE + .08), (BACK + .04, -.24, BORE + .25), .03, .035, 'steel'); b.tube((BACK + .04, -.29, BORE + .25), (BACK + .04, -.20, BORE + .25), .018, 'steel', n=6)
    for s in (-1, 1): b.box(BACK + .05, .60, s * .10, s * .155, z + .055, z + .10, 'paint2')
    g.place('muzzle', (MUZZLE, 0, BORE), parent='barrel')

    # Wheels
    w = g.part('wheel_l1', (0, TRACK / 2, R), 'hull')
    cast_wheel(w, R, .095, cap=.10)
    g.copy(w, 'wheel_r1', (0, -TRACK / 2, R), 180)

    # Trail legs: riveted boxes, on the ground when firing, closed and level on the road
    hinge, down = .30, math.degrees(math.asin((R - .10) / LEG))
    for s, n in ((1, 'l'), (-1, 'r')):
        o = V((-.20, s * hinge, R))
        fired = Matrix.Rotation(radians(-s * SPLAY), 3, 'Z') @ Matrix.Rotation(radians(-down), 3, 'Y')
        road = Matrix.Rotation(radians(s * 3.1), 3, 'Z') @ Matrix.Rotation(radians(-1), 3, 'Y')
        t = g.part('trail_' + n, o, 'hull', stow=stow(fired, road))
        t.frame = Matrix.Translation(o) @ fired.to_4x4()
        T = Matrix.Translation(o) @ fired.to_4x4()
        # along -x of its own frame; the inner side is -s
        with t.levels(3): t.beam((.06, 0, 0), (-LEG - .1, 0, 0), .16, .26, 'paint', .42, .15)
        t.prism([(.06, .13), (.06, -.13), (-.60, -.135), (-LEG + .15, -.075), (-LEG, -.055), (-LEG, .075), (-LEG + .20, .095), (-.70, .135)], -.065, .065, 'paint')
        t.box(-LEG + .14, -.10, -.08, .08, .135, .147, 'paint', M=at(0, 0, 0) @ Matrix.Rotation(radians(-.9), 4, 'Y'))   # upper flange
        t.rivets([(-.30 - q * .36, s * .065, zz) for q in range(8) for zz in (.09 - q * .007, -.095 + q * .006)], (0, s, 0), .015, 'paint')
        t.box(-1.02, -.42, s * .065, s * .19, -.05, .10, 'paint2', .015)                                        # box of tools on the outside
        t.sweep([(-2.1, s * .07, .04), (-2.12, s * .14, .05), (-2.42, s * .14, .04), (-2.44, s * .07, .03)], .013, 'steel', 5)
        t.sweep([(-2.75, -s * .07, .04), (-2.77, -s * .13, .05), (-3.02, -s * .13, .04), (-3.04, -s * .07, .03)], .013, 'steel', 5)
        if s < 0: t.tube((-2.7, -.04, .165), (-.85, -.04, .175), .018, 'wood', n=5), t.lathe([(0, .045), (.16, .045)], 7, 'wood', T.inverted() @ T @ at(-2.86, -.04, .163))      # rammer and sponge
        else:
            for y in (-.03, .03): t.tube((-2.5, y, .165), (-1.2, y, .17), .014, 'red' if y > 0 else 'white', n=5)     # aiming posts
        # float plate and end fitting
        t.box(-LEG - .03, -LEG + .22, -.10, .10, -.085, .085, 'paint', .02)
        if s > 0:                                               # the towing eye is on the left leg
            t.beam((-LEG, 0, 0), (-LEG - .17, 0, -.01), .08, .07, 'steel'); t.ring((-LEG - .25, 0, -.01), (0, 0, 1), .062, .024, 'steel', 12, 6)
        # spade: a dished plate on two arms, in the ground when firing, swung up onto the leg for the road
        c = V((-LEG + .06, 0, .06))
        O = T @ c
        ang = (road @ Matrix.Rotation(radians(168), 3, 'Y') @ road.inverted())
        p = g.part('spade_' + n, O, 'trail_' + n, stow=stow(Matrix.Identity(3), fired @ Matrix.Rotation(radians(-172), 3, 'Y') @ fired.inverted()))
        p.frame = T
        W = .30
        v = [(-LEG - .02, y * W, .07) for y in (-1, 1)] + [(-LEG - .16, y * W, -.02) for y in (-1, 1)] + [(-LEG - .20, y * W, -.17) for y in (-1, 1)] + [(-LEG - .16, y * W * .92, -.34) for y in (-1, 1)]
        p.sheet(v, [(1, 0, 2, 3), (3, 2, 4, 5), (5, 4, 6, 7)], .014, 'paint')
        for y in (-.12, .12): p.beam((-LEG + .06, y, .06), (-LEG - .185, y, -.12), .03, .07, 'paint')
        p.tube((-LEG + .06, -.15, .06), (-LEG + .06, .15, .06), .022, 'steel', n=6)
    E = g.parts[[p.name for p in g.parts].index('trail_l')]
    g.place('hitch', E.frame @ V((-LEG - .25, 0, -.01)), E.frame.to_3x3() @ V((-1, 0, 0)), 'trail_l')
    # Where the crew stands (its simplification of the drill book: layer, elevation, loader, rammer, two carriers, the leader)
    for i, (x, y, dx, dy) in enumerate([(-.80, .62, 1, -.1), (-.62, -.62, 1, .1), (-1.35, -.30, 1, .2), (-1.75, .40, 1, -.2), (-2.6, -.35, 1, 0), (-3.3, .35, 1, -.1), (-3.0, 2.6, 1, -.3)]):
        clip = ('ServeHigh', 'ServeHigh', 'LoadHigh', 'Serve.1', 'Serve.1', 'StandEasy', 'Observe')[i]; x, y, a = within(g, x, y, math.atan2(dy, dx), clip); g.place(f'crew_{i + 1}', (x, y, 0), (cos(a), sin(a), 0), clip=clip)
    return g.build()

check.run(make)
