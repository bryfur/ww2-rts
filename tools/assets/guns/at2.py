"""Anti-tank guns, light guns and mortars of the countries that have no model in the game yet, and Poland's new 105.
  25 mm Hotchkiss mle 1934: barrel 1.80 m (72 calibres), 480 kg, -5 to +21, traverse 60 (wikipedia); length 3.71, height 1.10, width 1.05 (remembered).   47 mm SA mle 1937: 2.49 m (53 calibres), 1070 kg, length 4.10, width 1.60, height 1.10, -13 to +16.5 (wikipedia).
  45 mm M1937 (53-K): 2.07 m (46 calibres), 560 kg, -8 to +25 (wikipedia).   2-pounder: 2.08 m (52 calibres), 800 kg, width 1.505, height 1.401, -13 to +15 (wikipedia).
  25-pounder: 2.47 m, 1633 kg, 4.6 m from muzzle to eye, 2.13 wide at the hubs, trunnions 1.16 high, -5 to +45 (wikipedia).   105 mm wz. 29 (Schneider): 3.24 m, split trail, 2880 kg (remembered).
  120 mm mortar M1938: tube 1.86 m, 170 kg in action, round base plate 1.0 m (remembered).
Seen on Commons: the 25 mm in Finnish and Norwegian hands and at Fermont, the 120 mm mortar in Warsaw and Togliatti. the 45 mm at Bialystok. 47 mm, 2-pounder and 25-pounder are drawn from memory; wheel sizes and shields of those are guesses."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from wagons import stuffs
from field import shield, sight, axle
from infantry import bomb
import mats, check


def light(name, coat, R, TR, Z, wheel, muzzle, length, prof, bore, L, hinge, splay, cradle, leg_shape='box', leg_size=(.09, .10), arc=(-5, 21), spade=(.16, .22), breech=(.30, .06), clips=None, toe=0):
    """What all light split-trail guns share."""
    g = Model(name, coat, crew=5)
    h = g.part('hull')
    h.tube((0, -TR + .06, R), (0, TR - .06, R), .038, 'steel', n=8); h.box(-.14, .14, -.18, .18, R - .06, R + .09, 'paint', .02)
    for s in (-1, 1): h.prism([(-.14, R + .06), (.12, R + .06), (.05, Z + .02), (-.07, Z + .02)], s * .11, s * .13, 'paint'); h.tube((-.01, s * .09, Z), (-.01, s * .16, Z), .035, 'steel', n=8)
    h.handwheel((-.24, .21, Z - .08), (0, 1, 0), .085, 'steel', 3, 10); h.handwheel((-.30, .25, Z + .06), (-1, .3, 0), .075, 'steel', 3, 10); h.box(-.20, -.10, .13, .20, Z + .06, Z + .20, 'steel', .01); h.tube((-.25, .165, Z + .18), (-.05, .165, Z + .18), .022, 'steel', n=7)
    e = g.part('gun', (0, 0, Z), 'hull', arc=list(arc))
    c0, c1, cw, z0, z1 = cradle
    e.box(c0, c1, -cw, cw, Z + z0, Z + z1, 'paint', .015); e.lathe([(c1 - .02, cw * .8), (c1 + .04, cw * .8), (c1 + .06, cw * .5)], 8, 'paint', at(0, 0, Z + (z0 + z1) / 2))
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.30)
    barrel(b, 0, Z, prof, 'paint', bore, 12); k = muzzle - length
    b.box(k, k + breech[0], -breech[1], breech[1], Z - breech[1] * 1.1, Z + breech[1] * 1.1, 'paint', .014); b.box(k + .04, k + .16, -breech[1] - .012, breech[1], Z - .035, Z + breech[1] * 1.2, 'steel', .006)
    g.place('muzzle', (muzzle, 0, Z), parent='barrel')
    wheels(g, wheel, TR, R, toe)
    w, d = leg_size
    def leg(t, s):
        if leg_shape == 'box':
            t.prism([(.05, d * .6), (.05, -d * .6), (-L * .5, -d * .6), (-L, -d * .35), (-L, d * .35), (-L * .5, d * .6)], -w / 2, w / 2, 'paint'); t.rivets([(-.2 - q * (L - .4) / 5, s * w / 2, 0) for q in range(6)], (0, s, 0), .010, 'paint')
        else: t.lathe([(-L + .06, d * .38), (-.12, d * .5), (.04, d * .5)], 8, 'paint')
        t.box(-L - .03, -L + .14, -w * .6, w * .6, -d * .5, d * .5, 'paint', .012)
        t.sweep([(-L + .36, 0, d * .4), (-L + .34, 0, d * .4 + .08), (-L + .60, 0, d * .4 + .08), (-L + .58, 0, d * .42)], .010, 'steel', 4)
        if s > 0: t.beam((-L, 0, 0), (-L - .12, 0, 0), .05, .05, 'steel'); t.ring((-L - .17, 0, 0), (0, 0, 1), .045, .016, 'steel', 10, 4)
        else: t.tube((-L + .4, -w * .62, .0), (-.4, -w * .62, .01), .012, 'wood', n=5)
        t.box(-L * .5 - .22, -L * .5 + .16, s * w * .5, s * (w * .5 + .08), -.05, .05, 'paint2', .01)
    def blade(p, s):
        dished(p, -L + .01, .03, spade[0], spade[1], back=.12, t=.010)
        for y in (-.06, .06): p.beam((-L + .05, y, .035), (-L - .09, y, -.05), .02, .045, 'paint')
    split_trail(g, hinge, L, splay, leg, blade, .09, pivot=(-L + .05, 0, .035), swing=-165, eye=(-L - .17, 0, 0))
    crew(g, (-.58, .42), (-.64, -.45), (-1.35, -.35), (-1.7, .35), (-2.5, -1.2, 0), clips=clips)
    return g, h


def hotchkiss():
    R, Z = .39, .78
    g, h = light('AntiTank25', stuffs(mats.FRENCH), R, .46, Z, lambda w: tyre_wheel(w, R, .11, rim=.68, holes=8, cap=.03), 1.62, 1.92, [(-.10, .040), (-.06, .046), (.30, .046), (.34, .030), (1.18, .020), (1.20, .032), (1.26, .032), (1.28, .024), (1.60, .046), (1.62, .046)], .0125, 1.95, (-.08, .15, R + .06), 28, (-.35, .36, .045, -.12, -.035), breech=(.26, .05))
    # its shield bends over the crew like a hood, with a small wing at each side of the barrel
    for s in (-1, 1):
        p = [(.22, s * .06, .50), (.22, s * .34, .50), (.20, s * .06, .92), (.20, s * .42, .92), (.02, s * .001, 1.10), (.02, s * .44, 1.10), (-.34, s * .001, 1.14), (-.34, s * .46, 1.12), (-.30, s * .50, .86), (.08, s * .47, .80)]
        f = [(0, 1, 3, 2), (2, 3, 5, 4), (4, 5, 7, 6), (5, 9, 8, 7), (3, 9, 5)]
        h.sheet(p, f if s > 0 else [q[::-1] for q in f], .006, 'paint')
        if s < 0: h.sheet([(.26, s * .46, .62), (.24, s * .56, .62), (.20, s * .56, 1.0), (.22, s * .47, 1.02)], [(0, 1, 2, 3) if s > 0 else (3, 2, 1, 0)], .006, 'paint')
        h.rivets([(.215, s * y, z) for z in (.60, .84) for y in (.14, .30)], (1, 0, 0), .012, 'paint')
    with h.levels(3): h.sheet([(.22, -.36, .50), (.22, .36, .50), (.06, .46, 1.10), (.06, -.46, 1.10), (-.34, .48, 1.12), (-.34, -.48, 1.12)], [(0, 1, 2, 3), (3, 2, 4, 5)], .01, 'paint')
    h.box(.202, .208, .10, .20, .94, 1.02, 'bore')
    h.sweep([(-.52, -.08, Z + .02), (-.60, -.10, Z + .10), (-.60, .10, Z + .10), (-.52, .08, Z + .02)], .010, 'steel', 5)
    return g.build()


def sa37():
    """47 mm SA mle 1937, after seven pictures of the two at Borden: big cast wheels with twelve holes, a shield from wheel to wheel, closed but for the barrel, its top edge in two waves, a bib below."""
    R, Z = .49, .74
    g, h = light('AntiTank47', stuffs(mats.FRENCH), R, .69, Z, lambda w: tyre_wheel(w, R, .13, rim=.80, holes=12, cap=.05), 1.90, 2.49, [(-.16, .055), (-.12, .064), (.50, .064), (.55, .050), (1.74, .036), (1.76, .048), (1.88, .048), (1.90, .042)], .0235, 2.30, (-.10, .18, R + .04), 34, (-.45, .85, .065, -.15, -.045), leg_size=(.10, .13), breech=(.32, .08), spade=(.20, .26))
    shield(h, [(.36, .33, .53), (.64, .29, .57), (.86, .24, .57), (.98, .21, .56)], .085, .84, bend=(.44, .30), studs=(.25, .55, .9))
    for s in (-1, 1): h.prism([(s * .001, .975), (s * .02, .985), (s * .14, 1.045), (s * .28, 1.08), (s * .42, 1.055), (s * .53, .985), (s * .555, .975)], .192, .200, 'paint', 'x')      # the two waves
    h.sheet([(.40, -.30, .13), (.40, .30, .13), (.385, .47, .20), (.365, .53, .355), (.365, -.53, .355), (.385, -.47, .20)], [(0, 1, 2, 3, 4, 5)], .006, 'paint')
    h.lathe([(0, .13), (.012, .125)], 12, 'paint2', at(.265, 0, Z)); h.box(0, .010, -.07, .07, -.02, .02, 'paint2', M=look((.222, .32, .92), (1.222, .32, 1.10))); h.box(0, .012, -.045, .045, -.02, .02, 'bore', M=look((.224, -.20, .93), (1.224, -.20, 1.12)))
    for y, z in ((-.36, .62), (.36, .62)): h.box(.292, .312, y - .10, y + .10, z - .05, z + .05, 'paint2', .008)
    return g.build()


def m1937():
    R, Z = .39, .72
    g, h = light('At45', stuffs(mats.SOVIET, grease=(-.30, .74, .42)), R, .62, Z, lambda w: tyre_wheel(w, R, .13, rim=.70, holes=0, bolts=6, cap=.05), 1.55, 2.07, [(-.14, .050), (-.10, .060), (.40, .060), (.44, .046), (1.53, .032), (1.55, .036)], .0225, 2.15, (-.10, .16, R + .05), 30, (-.42, .62, .055, -.13, -.04), leg_shape='tube', leg_size=(.11, .11), breech=(.30, .07), arc=(-8, 25))
    shield(h, [(.36, .32, .44), (.66, .22, .53), (.84, .15, .56), (1.12, .03, .54)], .085, .84, bend=(.38, .40), studs=(.35, .8))
    for s in (-1, 1): h.sheet([(.035, s * .14, 1.10), (.035 - .064, s * .54, 1.10), (.0 - .064, s * .50, 1.21), (.0, s * .20, 1.20)], [(0, 1, 2, 3) if s > 0 else (3, 2, 1, 0)], .006, 'paint')       # the top edge dips in the middle
    h.sheet([(.36, -.42, .14), (.36, .42, .14), (.305, .43, .355), (.305, -.43, .355)], [(0, 1, 2, 3)], .006, 'paint')
    h.box(0, .006, -.045, .045, -.05, .05, 'bore', M=look((.125, .22, .92), (1.125, .22, 1.35)))
    return g.build()


def two_pounder():
    """Fires from a three-legged platform, its wheels taken off and set aside; can turn right round."""
    g = Model('AntiTank2pdr', stuffs(mats.BRITISH), crew=5)
    R, Z = .40, .92
    h = g.part('hull', stow=[0, 0, .20, 0, 0, 0])
    h.lathe([(0, .30), (.06, .30), (.10, .24), (.18, .24)], 14, 'paint', at(0, 0, .16, ry=-90))
    for a, n, l in ((180, 'l', 1.35), (55, 'r', 1.25), (-55, 'f', 1.25)):
        d = V((cos(radians(a)), sin(radians(a)), 0)); o = d * .22 + V((0, 0, .24))
        t = g.part('trail_' + n, o, 'hull', stow=[0, 0, 0] + ([0, 0, 0] if n == 'l' else [0, 0, -50 if a > 0 else 50]))
        t.beam(o, d * l + V((0, 0, .08)), .12, .12, 'paint', .08, .08, ch=.01); t.box(-.16, .20, -.17, .17, 0, .03, 'paint', .01, at(d.x * l, d.y * l, 0, rz=a)); t.box(-.14, .18, -.02, .02, .03, .09, 'paint', 0, at(d.x * l, d.y * l, 0, rz=a))
        if n == 'l': t.ring(d * (l + .16) + V((0, 0, .08)), (0, 0, 1), .05, .018, 'steel', 10, 4); g.place('hitch', d * (l + .16) + V((0, 0, .08)), d, 'trail_l')
    t = g.part('turret', (0, 0, .34), 'hull')
    t.box(-.30, .28, -.26, .26, .34, .40, 'paint', .015)
    for s in (-1, 1): t.prism([(-.18, .40), (.16, .40), (.06, Z + .03), (-.08, Z + .03)], s * .13, s * .16, 'paint')
    shield(t, [(.44, .40, .56), (.70, .40, .64), (1.06, .38, .66), (1.10, .37, .65), (1.36, .20, .62), (1.42, .15, .55)], .075, 1.06, bend=(.48, .55), studs=(.25, .6, .9))
    t.lathe([(0, .125), (.014, .12)], 12, 'paint2', at(.405, 0, Z)); t.box(.385, .415, -.60, .60, 1.055, 1.075, 'paint2'); t.box(.40, .50, -.50, -.26, .52, .72, 'paint2', .02)         # the collar round the barrel, the hinge of the upper half, a box in front
    t.box(0, .006, -.05, .05, -.05, .05, 'bore', M=look((.305, .26, 1.20), (1.305, .26, 1.85)))
    seat(t, (-.62, .34, .52), .15, 'leather', (-.28, .24, .38)); t.handwheel((-.24, .32, .70), (0, 1, 0), .10, 'steel', 3, 10); t.handwheel((-.32, .30, .86), (-1, .2, 0), .10, 'steel', 3, 10); t.box(-.20, -.10, .16, .23, .90, 1.02, 'steel', .01); t.tube((-.28, .195, 1.0), (.0, .195, 1.0), .024, 'steel', n=7)
    t.box(-.24, .18, -.64, -.28, .46, .86, 'paint2', .015); t.box(-.25, .19, -.65, -.27, .84, .87, 'paint2')                                                       # rounds on the gun
    e = g.part('gun', (0, 0, Z), 'turret', arc=[-13, 15])
    e.box(-.40, .58, -.07, .07, Z - .16, Z - .045, 'paint', .015)
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.45)
    barrel(b, 0, Z, [(-.14, .050), (-.10, .058), (.30, .058), (.34, .045), (1.50, .031), (1.52, .038), (1.58, .038)], 'paint', .020, 12); b.box(-.50, -.12, -.075, .075, Z - .08, Z + .08, 'paint', .015); b.box(-.44, -.30, -.085, .08, Z - .04, Z + .09, 'steel', .006)
    g.place('muzzle', (1.58, 0, Z), parent='barrel')
    from aa import trailer, ammo
    def draw(p):
        p.tube((0, -.58, R), (0, .58, R), .035, 'steel', n=7)
        for s in (-1, 1): p.beam((0, s * .45, R), (-.1, s * .45, R + .10), .05, .05, 'paint')
    trailer(g, (-2.3, 1.5, 25), (.10, 0, 0), R, .66, .14, draw, lambda w: tyre_wheel(w, R, .14, rim=.62, holes=0, bolts=5, cap=.05))
    ammo(h, ((-1.5, -.75, 20), (-1.7, -.45, 35)))
    crew(g, (-.72, .36), (-.55, -.60), (-1.25, -.40), (-1.9, .3), (-2.4, -.9, 0), clips=('Serve', 'Load'))
    return g.build('big')


def pounder25():
    """25-pounder Mk 2: humped box trail, big shield, and the round platform on which it is swung about by hand."""
    g = Model('Gun25pdr', stuffs(mats.BRITISH), crew=7)
    R, TR, Z = .61, .84, 1.17
    h = g.part('hull')
    axle(h, R, TR, .06); h.box(-.22, .18, -.28, .28, R - .10, R + .12, 'paint', .03)
    for s in (-1, 1): h.prism([(-.34, R + .08), (.22, R + .08), (.12, Z - .08), (.04, Z + .04), (-.10, Z + .04), (-.28, Z - .16)], s * .22, s * .25, 'paint'); h.tube((-.02, s * .20, Z - .02), (-.02, s * .30, Z - .02), .065, 'steel', n=8)
    shield(h, [(.52, .37, .50), (.72, .33, .62), (1.0, .28, .66), (1.36, .22, .66), (1.64, .16, .66), (1.66, .155, .64)], .20, 1.40, studs=(.3, .6, .9)); h.box(.30, .36, -.60, .60, .985, 1.015, 'paint2')
    h.tube((.40, .52, .75), (.24, .52, 1.55), .016, 'wood', n=5); h.box(.385, .40, .44, .60, .60, .80, 'steel', .005); h.sweep([(.36, -.46, 1.10), (.42, -.40, .80), (.40, -.46, .62), (.42, -.53, .82), (.33, -.48, 1.12)], .028, 'rope', 5)        # spade and drag rope on the front
    h.box(0, .006, -.07, .07, -.06, .06, 'bore', M=look((.262, .40, 1.24), (1.262, .40, 1.40)))
    for s in (-1, 1): h.beam((.20, s * .48, 1.35), (-.20, s * .28, R + .12), .03, .03, 'paint')
    h.handwheel((-.46, .38, .98), (0, 1, 0), .14, 'steel'); h.tube((-.46, .22, .98), (-.46, .38, .98), .018, 'steel', n=5); h.handwheel((-.52, .34, 1.14), (-1, .2, 0), .11, 'steel'); sight(h, -.36, .32, 1.16, 1.56)
    e = g.part('gun', (-.02, 0, Z - .02), 'hull', arc=[-5, 40])
    e.box(-.95, 1.22, -.14, .14, Z - .30, Z - .11, 'paint', .03); e.lathe([(1.20, .10), (1.28, .10), (1.31, .07)], 10, 'paint', at(0, 0, Z - .20)); e.box(-1.05, -.60, -.13, .13, Z - .34, Z - .30, 'paint2')
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.90)
    barrel(b, 0, Z, [(-.42, .115), (.46, .110), (.50, .095), (1.66, .066), (1.70, .070), (1.72, .085), (1.80, .085), (1.82, .070)], 'paint', .044, 16); b.box(-.65, -.38, -.15, .15, Z - .15, Z + .15, 'paint', .03); b.box(-.60, -.44, -.13, .13, Z - .02, Z + .19, 'steel', .01); b.lathe([(-.004, .07), (0, .055)], 10, 'bore', at(-.65, 0, Z, rz=180))
    g.place('muzzle', (1.82, 0, Z), parent='barrel')
    def wheel(w): tyre_wheel(w, R, .23, rim=.56, holes=6, cap=.10)
    wheels(g, wheel, TR, R)
    def trail(t):
        t.frame = Matrix.Diagonal((.93, 1, 1, 1))              # 4.6 m from muzzle to eye
        o = [(.0, R + .08), (.0, R - .12), (-.9, .42), (-1.6, .40), (-2.45, .10), (-2.75, .08), (-2.75, .20), (-2.45, .28), (-1.75, .62), (-1.15, .78), (-.5, .74)]
        for s in (-1, 1): t.prism(o, s * .24, s * .28, 'paint'); t.rivets([(x, s * .28, z) for x, z in ((-.5, .62), (-.9, .68), (-1.3, .64), (-1.7, .52), (-2.1, .36), (-1.0, .48), (-1.5, .46))], (0, s, 0), .014, 'paint')
        t.box(-1.70, -1.15, -.24, .24, .58, .61, 'paint2'); t.box(-2.75, -1.9, -.24, .24, .13, .17, 'paint2'); t.box(-2.80, -2.62, -.26, .26, .07, .24, 'paint', .015)
        dished(t, -2.72, .12, .30, .26, back=.14, t=.012); t.sweep([(-2.5, -.20, .28), (-2.52, -.20, .46), (-2.52, .20, .46), (-2.5, .20, .28)], .015, 'steel', 5)
        t.beam((-2.78, 0, .15), (-2.92, 0, .16), .08, .06, 'steel'); t.ring((-2.98, 0, .16), (0, 0, 1), .06, .022, 'steel', 12, 5)
    one_trail(g, R, 2.8, trail, eye=(-2.77, 0, .16), rise=.62)
    f = g.part('trail_platform', (0, 0, .03), 'hull', stow=[-1.55, 0, .42, 0, 0, 0])
    f.ring((0, 0, .040), (0, 0, 1), 1.02, .15, 'paint2', 24, wide=.05)
    for k in range(6): f.beam((0, 0, .045), (.94 * cos(k * pi / 3), .94 * sin(k * pi / 3), .035), .09, .03, 'paint2')
    from aa import ammo, shells
    ammo(h, ((-1.3, -1.35, 10), (-1.7, -1.45, 5)), size=(.62, .34, .30)); shells(h, -1.0, 1.35, 4, .045, .42, 15)
    crew(g, (-.80, .55), (-.78, -.58), (-1.5, -.60), (-1.9, .62), (-2.7, -.75), (-3.2, .7, 0), (-2.6, 2.3, 0), clips=('ServeHigh', 'LoadHigh'))
    return g.build('big')


def wz29():
    """105 mm wz. 29, long Schneider on a split trail; steel wheels with solid tyres for the motorised batteries."""
    g = Model('Gun105wz29', stuffs(mats.POLISH_SAND, [(mats.POLISH, .40, 2.0), (mats.POLISH_BROWN, .30, 2.0)]), crew=7)
    R, TR, Z = .66, .86, 1.18
    h = g.part('hull')
    axle(h, R, TR, .06); h.box(-.30, .20, -.34, .34, R - .11, R + .14, 'paint', .03)
    for s in (-1, 1): h.prism([(-.44, R + .10), (.20, R + .10), (.12, Z - .08), (.02, Z + .05), (-.12, Z + .05), (-.36, Z - .20)], s * .21, s * .245, 'paint'); h.tube((-.05, s * .19, Z - .02), (-.05, s * .29, Z - .02), .07, 'steel', n=8); h.box(-.36, -.10, s * .30, s * .48, R - .10, R + .16, 'paint', .02)
    shield(h, [(.50, .42, .62), (1.05, .36, .66), (1.36, .28, .67), (1.62, .10, .64)], .23, 1.36, studs=(.35, .85))
    h.sheet([(.48, -.58, .26), (.48, .58, .26), (.425, .60, .495), (.425, -.60, .495)], [(0, 1, 2, 3)], .007, 'paint')
    for s in (-1, 1): h.beam((.24, s * .50, 1.35), (-.20, s * .30, R + .12), .03, .03, 'paint')
    h.handwheel((-.54, .40, Z - .24), (0, 1, 0), .14, 'steel'); h.tube((-.54, .20, Z - .24), (-.54, .40, Z - .24), .018, 'steel', n=5); h.handwheel((-.58, -.40, Z - .26), (0, -1, 0), .14, 'steel'); sight(h, -.40, .33, Z, Z + .42)
    e = g.part('gun', (-.05, 0, Z - .02), 'hull', arc=[0, 43])
    e.box(-1.10, 1.30, -.145, .145, Z - .31, Z - .12, 'paint', .03); e.lathe([(1.28, .10), (1.36, .10), (1.40, .06)], 10, 'paint', at(0, 0, Z - .21))
    for s in (-1, 1): e.box(-1.08, 1.26, s * .145, s * .17, Z - .16, Z - .12, 'steel')
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.95)
    barrel(b, 0, Z, [(-.55, .14), (.60, .135), (.65, .110), (2.24, .078), (2.27, .092), (2.42, .092), (2.44, .082)], 'paint', .0525, 16); b.box(-.80, -.50, -.17, .17, Z - .17, Z + .17, 'paint', .035); b.lathe([(-.05, .08), (0, .13)], 12, 'steel', at(-.80, 0, Z))
    g.place('muzzle', (2.44, 0, Z), parent='barrel')
    wheels(g, lambda w: tyre_wheel(w, R, .16, rim=.78, holes=8, cap=.09), TR, R)
    L = 3.15
    def leg(t, s):
        with t.levels(3): t.beam((.05, 0, 0), (-L - .1, 0, -.02), .18, .26, 'paint', .32, .16)
        t.prism([(.08, .13), (.08, -.13), (-1.3, -.13), (-L, -.07), (-L, .075), (-1.3, .13)], -.07, .07, 'paint'); t.rivets([(-.25 - q * .36, s * .07, z) for q in range(8) for z in (.09 - q * .004, -.09 + q * .004)], (0, s, 0), .015, 'paint')
        t.box(-1.2, -.7, s * .07, s * .19, -.06, .10, 'paint2', .012); t.box(-L - .04, -L + .22, -.10, .10, -.085, .09, 'paint', .018)
        t.sweep([(-L + .75, s * .07, .03), (-L + .74, s * .15, .04), (-L + .45, s * .15, .03), (-L + .44, s * .07, .02)], .014, 'steel', 5)
        if s > 0: t.beam((-L, 0, 0), (-L - .18, 0, 0), .08, .07, 'steel'); t.ring((-L - .25, 0, 0), (0, 0, 1), .062, .024, 'steel', 12, 5)
        else: t.tube((-L + .6, -.04, .11), (-.7, -.05, .15), .018, 'wood', n=5)
    def blade(p, s):
        dished(p, -L, .06, .28, .36, back=.17, t=.014)
        for y in (-.12, .12): p.beam((-L + .07, y, .05), (-L - .13, y, -.10), .03, .065, 'paint')
    split_trail(g, (-.22, .38, R + .03), L, 27, leg, blade, .10, pivot=(-L + .07, 0, .05), swing=-170, eye=(-L - .25, 0, 0))
    crew(g, (-.90, .68), (-.85, -.70), (-1.6, -.35), (-1.9, .42), (-2.8, -.5), (-3.3, .4), (-3.0, 2.8, 0))
    return g.build()


def f22():
    """76 mm divisional gun 1936 (F-22). Wikipedia: 1620 kg, 7.12 m long on the road, 1.93 m wide, 1.71 m high, barrel 3.89 m, -5 to 75 degrees; the shapes after pictures at Hameenlinna, Helsinki and
    Petersburg: a shield open in the middle, behind it a plate that rises with the gun, two spring cylinders low in front, the hand wheels on both sides. Wheel size and bore height read off the pictures."""
    R, Z = .54, 1.04
    g, h = light('Gun76F22', stuffs(mats.SOVIET, grease=(-.45, 1.0, .60)), R, .86, Z, lambda w: tyre_wheel(w, R, .18, rim=.70, holes=8, cap=.07, bolts=6), 2.92, 3.89, [(-.70, .110), (.28, .105), (.32, .088), (2.70, .056), (2.72, .066), (2.90, .066), (2.92, .058)], .038, 3.80,
                 (-.16, .30, R + .02), 30, (-.62, 1.28, .115, -.27, -.09), leg_size=(.10, .19), arc=(-5, 75), spade=(.30, .28), breech=(.42, .125), clips=('ServeHigh', 'ServeHigh', 'Load'))
    shield(h, [(.44, .42, .57), (1.02, .28, .60), (1.18, .22, .80), (1.66, .05, .84), (1.71, .03, .80)], .15, 1.71, bend=(.50, .16), studs=(.35, .8))
    for s in (-1, 1):
        h.tube((.10, s * .13, R + .14), (.60, s * .13, R - .06), .055, 'paint', n=8); h.tube((.58, s * .13, R - .052), (.68, s * .13, R - .092), .045, 'steel', n=8)
        h.beam((.10, s * .42, 1.45), (-.22, s * .22, R + .10), .03, .03, 'paint'); h.handwheel((-.52, s * .40, Z - .12), (-.2, s, 0), .15, 'steel', 4, 12, rod=.010); h.tube((-.50, s * .38, Z - .12), (-.30, s * .15, Z - .06), .018, 'steel', n=6)
    h.box(-.24, -.10, .30, .42, Z + .06, Z + .22, 'steel', .01); h.tube((-.16, .36, Z + .22), (-.16, .36, Z + .48), .020, 'steel', n=6); h.box(-.21, -.12, .32, .40, Z + .46, Z + .56, 'steel', .008)
    h.box(-.06, -.03, -.46, -.26, 1.28, 1.52, 'paint2', .01)
    g.places = [q for q in g.places if not q[0].startswith('crew')]; crew(g, (-.62, .62), (-.62, -.62), (-1.35, -.35), (-1.7, .35), (-2.5, -1.2, 0), clips=('ServeHigh', 'ServeHigh', 'Load'))
    e = next(p for p in g.parts if p.name == 'gun')
    e.sheet([(.10, -.23, Z + .13), (.10, .23, Z + .13), (.02, .23, 1.66), (.0, .13, 1.80), (.0, -.13, 1.80), (.02, -.23, 1.66)], [(0, 1, 2, 3, 4, 5)], .006, 'paint')
    return g.build()


def c105():
    """Canon de 105 court mle 1935 B (Bourges). Wikipedia: 1627 kg, barrel 16.7 calibres, -6 to 50 degrees, split trail, pressed steel wheels; shapes after the drawing in a German handbook and the gun at Draguignan:
    a short thick barrel on a long trough, a shield with a broad folding top. All other sizes are judged by eye. The wheels toe in with the open legs and cover the crew's shins."""
    R, Z = .55, .98
    g, h = light('Canon105C', stuffs(mats.FRENCH), R, .76, Z, lambda w: tyre_wheel(w, R, .12, rim=.80, holes=8, cap=.08, bolts=8), 1.12, 1.86, [(-.50, .125), (.18, .120), (.22, .100), (.98, .086), (1.0, .096), (1.10, .096), (1.12, .086)], .0525, 2.80,
                 (-.12, .30, R + .02), 30, (-1.05, .92, .115, -.29, -.10), leg_size=(.09, .13), arc=(-6, 50), spade=(.22, .36), breech=(.30, .135), clips=('Serve', '', 'Load'), toe=9)
    shield(h, [(.50, .36, .42), (.98, .25, .46), (1.10, .22, .64), (1.24, .17, .68), (1.42, .09, .69), (1.55, -.02, .67)], .17, 1.24, bend=(.36, .35), studs=(.35, .8))
    h.sheet([(.36, -.40, .22), (.36, .40, .22), (.36, .40, .49), (.36, -.40, .49)], [(0, 1, 2, 3)], .006, 'paint')
    for s in (-1, 1): h.beam((.10, s * .38, 1.32), (-.20, s * .20, R + .10), .028, .028, 'paint')
    h.box(0, .006, -.05, .05, -.05, .05, 'bore', M=look((.155, .28, 1.24), (1.155, .28, 1.60)))
    wheel = [(-.36, .30, Z - .10), (0, 1, 0)]; h.handwheel(*wheel, .13, 'steel', 4, 12)
    return g.build()


def m1938():
    g = Model('Mortar120', stuffs(mats.SOVIET, grease=(.25, 1.2, .50)), crew=5)
    h = g.part('hull')
    f, d = V((-.45, 0, .10)), V((cos(radians(62)), 0, sin(radians(62))))
    T = at(-.50, 0, .03, ry=-14)
    h.lathe([(-.03, .50), (.0, .52), (.03, .50), (.05, .36), (.02, .12), (.02, 0)], 16, 'paint', T @ at(0, 0, 0, ry=-90))
    for k in range(6): h.beam(T @ V((.10 * cos(k * pi / 3), .10 * sin(k * pi / 3), .05)), T @ V((.44 * cos(k * pi / 3), .44 * sin(k * pi / 3), .05)), .03, .05, 'paint')
    M = look(f, f + d); l = 1.86
    h.lathe([(0, .03), (.03, .06), (.12, .072), (.40, .072), (.42, .067), (l - .06, .066), (l - .05, .072), (l, .072), (l, .060), (l - .3, .060)], 16, 'paint', M, caps=(1, 0)); h.lathe([(l - .22, .0595), (l - .218, 0)], 12, 'bore', M, caps=(0, 0))
    c = f + d * 1.16
    h.lathe([(1.10, .085), (1.22, .085)], 14, 'steel', M); h.turned(c + V((.05, .0, -.08)), c - d * .42 + V((.05, 0, -.08)), [(0, .032), (1, .032)], 'paint', 8)
    top = c + V((.12, 0, -.10)); h.tube(top + V((0, -.20, 0)), top + V((0, .22, 0)), .020, 'steel', n=6); h.handwheel(top + V((0, .25, 0)), (0, 1, 0), .055, 'steel', 2, 8)
    k = V((top.x + .10, 0, top.z - .22)); h.tube(top, k, .035, 'paint', n=8)
    for s in (-1, 1): h.tube(k, (k.x + .38, s * .50, .03), .024, 'paint', n=6); h.lathe([(0, .07), (.02, .07)], 8, 'paint', at(k.x + .38, s * .50, 0, ry=-90))
    h.tube((k.x + .18, -.24, .46), (k.x + .18, .24, .46), .007, 'steel', n=4); h.tube(k, (k.x, 0, .30), .018, 'steel', n=6); h.box(top.x - .02, top.x + .06, .08, .15, top.z + .03, top.z + .18, 'steel', .008)
    g.place('muzzle', f + d * l, d)
    K = at(-.9, .95, 0, rz=18)
    h.box(-.36, .36, -.24, .24, 0, .20, 'wood', .01, K); h.box(-.36, .36, .24, .26, .20, .62, 'wood', 0, K)
    for i in range(3): bomb(h, K @ at(0, -.14 + .14 * i, .25), .058)
    mortar_crew(g, f + d * l, (-1.1, 1.1, -30), (-1.9, -.7, 0), (-2.4, .5, 0), load='LoadUp', lay='Serve')
    return g.build()


ALL = dict(f22=f22, c105=c105, hotchkiss=hotchkiss, sa37=sa37, m1937=m1937, two_pounder=two_pounder, pounder25=pounder25, wz29=wz29, m1938=m1938)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])
