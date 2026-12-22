"""Six weapons of Skoda, Steyr, Oerlikon and Rheinmetall that Germany and Slovakia carried (made by a-axis with a-guns' tools).
  7.5 cm Gebirgsgeschuetz 36: barrel 1.45 m, 750 kg, split trail, -2 to +70, traverse 40, big muzzle brake, no shield, light alloy disc wheels with rubber (en.wikipedia).
  10 cm leFH 30(t) = houfnice vz. 30: barrel 2.5 m (25 calibres, remembered), box trail, -8 to +80, traverse 8, rubber-tyred wheels, a crewman's seat on the shield (en.wikipedia).
  15 cm sFH 25(t) = hruba houfnice vz. 25: barrel 2.7 m (18 calibres), 3800 kg, box trail, wooden wheels, -5 to +70, traverse 7 (en.wikipedia).
  MG 08: 1.175 m, barrel .721 m, on its sledge (en.wikipedia). Schwarzlose vz. 7/24: 0.945 m, water-cooled, on a low tripod. 20 mm Oerlikon vz. 36: barrel 1.4 m, on a cross-shaped mount (both remembered).
Every shape is from memory of photographs; no picture was at hand."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from wagons import stuffs
from field import shield, small_gun, schneider, axle, box_trail, sight, wheels_of_hand
from at2 import light
from aa import ring_sight, ammo
import mats, check
CZECH = ((.345, .375, .240), [((.565, .490, .335), .33, 1.0), ((.330, .245, .185), .30, 1.0)])          # as mats.CZECH of a-guns


def geb36():
    """Long thin legs, small solid wheels, the trunnions far back so that the breech clears the ground, a thick breech and a brake like a drum."""
    R, Z = .40, .78
    g, h = light('Mountain75Gebg36', stuffs(mats.GREY, [(mats.BROWN, .33, 1.1)], seed=11), R, .52, Z, lambda w: tyre_wheel(w, R, .09, rim=.84, holes=8, cap=.05), 1.13, 1.45,
                 [(-.10, .085), (.10, .080), (.14, .064), (.84, .052), (.86, .060), (.88, .082), (1.02, .084), (1.04, .066), (1.08, .082), (1.12, .080), (1.13, .06)], .0375, 2.35, (-.10, .16, R + .02), 22, (-.40, .80, .090, -.22, -.07), leg_size=(.085, .12), arc=(-2, 70), breech=(.30, .115), spade=(.20, .24))
    e = next(p for p in g.parts if p.name == 'gun')
    for s in (-1, 1): e.box(-.30, .42, s * .092, s * .108, Z - .16, Z - .12, 'steel'); h.beam((.10, s * .16, R + .02), (.34, s * .13, Z - .16), .035, .045, 'paint')
    e.lathe([(.40, .050), (.92, .048), (.94, .03)], 10, 'paint', at(0, 0, Z - .15))
    return g.build()


def houfnice30():
    """A modern gun on an old carriage: rubber tyres and a long barrel over a closed box trail; the shield has sloping shoulders and carries a seat on the right."""
    R, TR, Z = .56, .78, 1.10; g = Model('Howitzer100Skoda30', stuffs(mats.GREY, [(mats.BROWN, .33, 1.6)], seed=4), crew=7); h = g.part('hull')
    axle(h, R, TR, .05); h.box(-.20, .20, -.26, .26, R - .10, R + .14, 'paint', .025)
    for s in (-1, 1):
        h.prism([(-.52, R + .04), (.18, R + .04), (.10, Z - .02), (-.08, Z + .04), (-.36, Z - .10), (-.50, Z - .30)], s * .19, s * .225, 'paint'); h.tube((-.10, s * .17, Z - .02), (-.10, s * .27, Z - .02), .06, 'steel', n=8)
        h.turned((.24, s * .29, R + .04), (.02, s * .27, Z + .14), [(0, .03), (.05, .055), (.90, .055), (1, .035)], 'paint', 9)                             # the springs that balance the barrel
    x = lambda z: .34 - (z - .48) * .30
    shield(h, [(z, x(z), w) for z, w in ((.48, .56), (1.0, .60), (1.18, .66), (1.42, .62), (1.58, .42))], .20, 1.42, bend=(.36, .22), studs=(.35, .85))
    h.sheet([(.44, -.54, .22), (.44, .54, .22), (.34, .56, .475), (.34, -.56, .475)], [(0, 1, 2, 3)], .006, 'paint')
    for s in (-1, 1): h.beam((x(1.3) - .02, s * .44, 1.3), (-.20, s * .24, R + .08), .03, .03, 'paint')
    h.box(0, .006, -.06, .06, -.05, .05, 'bore', M=look((x(1.24) + .004, .32, 1.24), (x(1.24) + 1.0, .32, 1.54))); seat(h, (.56, -.42, .92), .15, 'leather', (x(.86), -.42, .84))
    wheels_of_hand(h, -.54, .32, Z - .26, .12); sight(h, -.42, .29, Z + .02, Z + .40)
    e = g.part('gun', (-.10, 0, Z - .02), 'hull', arc=[-8, 80])
    e.box(-.95, 1.18, -.12, .12, Z - .27, Z - .11, 'paint', .025); e.lathe([(1.16, .085), (1.24, .085), (1.26, .05)], 10, 'paint', at(0, 0, Z - .19)); e.lathe([(-.45, .075), (.92, .075), (.95, .09), (1.02, .085), (1.04, .05)], 11, 'paint', at(0, 0, Z + .19))
    for a in (-.25, .55): e.box(a, a + .07, -.13, .13, Z - .14, Z + .24, 'paint2', .02)
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.95); barrel(b, 0, Z, [(-.50, .125), (.50, .120), (.55, .100), (1.72, .076), (1.74, .090), (1.86, .090), (1.88, .080)], 'paint', .05, 16)
    b.box(-.68, -.42, -.16, .16, Z - .15, Z + .16, 'paint', .035); b.box(-.62, -.48, -.19, .17, Z - .08, Z + .08, 'steel', .01); b.beam((-.56, -.18, Z + .05), (-.64, -.25, Z + .19), .03, .035, 'steel'); g.place('muzzle', (1.88, 0, Z), parent='barrel')
    wheels(g, lambda w: tyre_wheel(w, R, .16, rim=.66, holes=8, cap=.06), TR, R)
    box_trail(g, R, -.06, 2.95, .25, .15, .25, .14, rise=.62, open_=1.25, spade=(.28, .30)); crew(g, (-.80, .62), (-.85, -.62), (-1.5, .5), (-1.7, -.5), (-2.6, .7), (-3.0, -.6), (-2.6, 2.4, 0)); return g.build()


def sfh25():
    """Short, thick and heavy, all of 1914 in its shape: great wooden wheels, a barrel under a sledge of recoil gear, a trail like a chest."""
    return schneider('Howitzer150Skoda25', mats.GREY, .68, .84, 1.20, 1.86, 2.70, [(-.62, .185), (.0, .180), (.10, .162), (1.62, .130), (1.64, .146), (1.82, .146), (1.86, .132)], .0745, 4.30, 1.86, (.32, .235), (-.85, 1.30, .205, .37), wide=.13, arc=(-5, 70))


def water_gun(e, l, jacket, x0, z, r=.052, grips=True, mat='paint'):
    """Receiver and water jacket of a heavy machine gun, along x from the pin."""
    e.box(x0, x0 + l - jacket - .06, -.050, .050, z - .09, z + .055, 'steel', .008); a = x0 + l - jacket - .06
    e.lathe([(a, r * .92), (a + .02, r), (a + jacket - .02, r), (a + jacket, r * .8), (a + jacket + .01, .020), (a + jacket + .06, .024)], 12, mat, at(0, 0, z)); e.lathe([(0, .018), (.025, .018)], 7, 'steel', at(a + .10, 0, z + r - .005, ry=-90))
    for s in (-1, 1) if grips else (): e.beam((x0, s * .035, z + .02), (x0 - .07, s * .035, z - .02), .02, .02, 'steel'); e.tube((x0 - .07, s * .035, z - .07), (x0 - .07, s * .035, z + .03), .014, 'wood', n=5)
    e.beam((a + jacket - .05, 0, z + r), (a + jacket - .05, 0, z + r + .04), .006, .015, 'steel'); e.box(x0 + .04, x0 + .06, -.02, .02, z + .055, z + .13, 'steel')
    return a + jacket + .06


def belt_box(h, y, turn=6, mat='paint2'): h.box(-.15, .15, y, y + .12, 0, .20, mat, .006, at(-.06, 0, 0, rz=turn)); h.sweep([(-.04, .05, .44), (-.05, y * .72, .40), (-.07, y + .04, .28), (-.07, y + .06, .20)], .014, 'canvas', 4)
def schwarzlose():
    """Stout and short, a fat jacket with a cone against the flash, on three low bent legs; the gunner sits or lies behind it."""
    g = Model('SlovakHmg', stuffs(CZECH[0]), crew=4); Z = .42; h = g.part('hull')
    h.lathe([(0, .060), (.035, .062), (.05, .045), (.12, .040)], 10, 'paint', at(0, 0, Z - .24, ry=-90)); h.box(-.05, .05, -.055, .055, Z - .13, Z - .08, 'paint', .008)
    for s in (-1, 1): h.sweep([(.02, s * .04, Z - .20), (.22, s * .24, Z - .22), (.36, s * .34, .02)], .018, 'paint', 6); h.box(.31, .41, s * .34 - .04, s * .34 + .04, 0, .018, 'paint', .004)
    h.sweep([(-.03, 0, Z - .20), (-.40, 0, Z - .22), (-.66, 0, .03)], .022, 'paint', 6); h.box(-.76, -.60, -.06, .06, 0, .02, 'paint', .004); h.tube((-.20, .02, Z - .20), (-.26, .02, Z - .08), .012, 'steel', n=5); h.handwheel((-.24, .05, Z - .13), (0, 1, 0), .045, 'steel', 2, 8, rod=.007)
    e = g.part('gun', (0, 0, Z), 'hull', arc=[-12, 22]); m = water_gun(e, .86, .50, -.30, Z, .056, mat='steel'); e.lathe([(m - .02, .022), (m + .10, .042), (m + .10, .036), (m + .02, .012)], 10, 'steel', at(0, 0, Z)); e.beam((-.22, -.05, Z - .02), (-.24, -.10, Z + .05), .018, .02, 'steel')
    g.place('muzzle', (m + .10, 0, Z), parent='gun'); belt_box(h, .28, 8, 'wood'); h.lathe([(0, .07), (.02, .085), (.20, .085), (.23, .04)], 8, 'paint2', at(.42, -.30, 0, ry=-90)); h.sweep([(.14, .0, Z - .03), (.26, -.16, .26), (.40, -.28, .22)], .011, 'rubber', 4)
    crew(g, (-.80, .0), (-.30, .66, -80), (-1.5, -.75, 0), (-2.4, .9, 0)); return g.build()


def mg08():
    """The old heavy gun of the Landwehr on its sledge: two long runners in front that also carry it, two short legs behind, the gun high on a cross-piece."""
    g = Model('GermanHmg08', stuffs(mats.GREY), crew=4); Z = .50; h = g.part('hull')
    for s in (-1, 1):
        h.sweep([(.62, s * .27, .025), (.18, s * .25, .10), (-.50, s * .22, .27), (-.86, s * .21, .33)], .020, 'paint', 6); h.box(.54, .70, s * .27 - .05, s * .27 + .05, 0, .022, 'paint', .005)      # the runners, their handles behind
        h.tube((-.36, s * .23, .24), (-.62, s * .30, .02), .018, 'paint', n=6); h.box(-.67, -.57, s * .30 - .05, s * .30 + .05, 0, .02, 'paint', .004); h.beam((.02, s * .22, .15), (-.02, s * .07, Z - .11), .03, .035, 'paint'); h.beam((-.34, s * .21, .235), (-.10, s * .07, Z - .12), .025, .03, 'paint')
    for x, z in ((.16, .11), (-.30, .22), (-.62, .29)): h.tube((x, -.24, z), (x, .24, z), .014, 'paint', n=5)
    h.box(-.12, .08, -.075, .075, Z - .14, Z - .10, 'paint', .008); h.beam((-.30, 0, .24), (-.26, 0, Z - .09), .03, .03, 'steel'); h.handwheel((-.28, .05, Z - .16), (0, 1, 0), .05, 'steel', 3, 9, rod=.007); h.beam((-.62, -.10, .30), (-.62, .10, .30), .16, .02, 'leather')
    e = g.part('gun', (-.02, 0, Z), 'hull', arc=[-15, 20]); m = water_gun(e, 1.04, .61, -.40, Z, .054, mat='steel'); e.lathe([(m, .024), (m + .04, .036), (m + .05, .036), (m + .05, .014)], 9, 'steel', at(0, 0, Z)); e.beam((-.12, -.05, Z), (-.18, -.11, Z + .03), .02, .03, 'steel'); e.box(-.30, -.20, .052, .09, Z + .02, Z + .14, 'steel', .006)
    g.place('muzzle', (m + .05, 0, Z), parent='gun'); belt_box(h, .36); h.lathe([(0, .07), (.02, .085), (.20, .085), (.23, .04)], 8, 'paint2', at(.52, -.44, 0, ry=-90)); h.sweep([(.20, .0, Z - .04), (.32, -.22, .30), (.48, -.42, .22)], .011, 'rubber', 4)
    crew(g, (-.95, .0), (-.30, .72, -80), (-1.6, -.75, 0), (-2.4, .9, 0)); return g.build()


def oerlikon():
    """A long slim barrel with its spring round it, a drum on top, on a pivot over a cross of four legs; two wheels stand aside."""
    g = Model('Flak20Oerlikon', stuffs(*CZECH), crew=4); Z = 1.02; h = g.part('hull', stow=[0, 0, .16, 0, 0, 0])
    for a in (45, 135, 225, 315):
        c, s = cos(radians(a)), sin(radians(a)); h.beam((c * .12, s * .12, .24), (c * 1.05, s * 1.05, .10), .08, .09, 'paint', .06, .06); h.lathe([(0, .10), (.02, .10), (.04, .05), (.11, .03)], 10, 'steel', at(c * 1.05, s * 1.05, 0, ry=-90))
    h.lathe([(0, .20), (.10, .20), (.14, .13), (.34, .10), (.36, .13), (.40, .13)], 14, 'paint', at(0, 0, .18, ry=-90))
    t = g.part('turret', (0, 0, .58), 'hull'); t.lathe([(0, .13), (.05, .13)], 12, 'paint2', at(0, 0, .56, ry=-90))
    for s in (-1, 1): t.prism([(-.14, .60), (.12, .60), (.06, Z + .04), (-.07, Z + .04)], s * .10, s * .125, 'paint')
    t.sweep([(-.10, .0, .60), (-.55, .0, .50), (-.80, .0, .56)], .030, 'paint', 6); seat(t, (-.82, 0, .60), .16, 'leather', (-.70, 0, .52)); t.handwheel((-.24, .20, .84), (0, 1, 0), .10, 'steel', 3, 10); t.handwheel((-.30, -.16, .78), (-1, 0, .2), .09, 'steel', 3, 10); t.tube((-.24, .12, .84), (-.24, .20, .84), .014, 'steel', n=5)
    e = g.part('gun', (0, 0, Z), 'turret', arc=[-10, 85]); e.box(-.62, .34, -.060, .060, Z - .06, Z + .06, 'steel', .012); e.box(-.45, .25, -.075, .075, Z - .10, Z - .06, 'paint', .01); e.lathe([(-.09, .165), (.09, .165)], 16, 'paint2', at(-.10, 0, Z + .20)); e.lathe([(-.095, .06), (.105, .06)], 9, 'steel', at(-.10, 0, Z + .20))
    for s in (-1, 1): e.sweep([(-.62, s * .04, Z), (-.78, s * .10, Z + .02), (-.90, s * .13, Z - .06)], .014, 'steel', 5)
    ring_sight(e, .16, -.12, Z + .24, .08); e.beam((.16, -.05, Z + .02), (.16, -.12, Z + .10), .02, .02, 'steel')
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.10); b.lathe([(.32, .050), (.36, .055), (.92, .055), (.95, .032), (1.55, .022), (1.57, .032), (1.66, .038), (1.66, .010), (1.58, .010)], 11, 'steel', at(0, 0, Z), caps=(1, 0)); g.place('muzzle', (1.66, 0, Z), parent='barrel')
    ammo(h, [(-1.25, -.95, 20), (-1.05, 1.10, -25)]); crew(g, (-.82, 0, 0, .60, 'seat'), (-.30, .80), (-1.35, -.55), (-1.7, .7), clips=('', 'Load')); return g.build('big')


ALL = dict(geb36=geb36, houfnice30=houfnice30, sfh25=sfh25, schwarzlose=schwarzlose, mg08=mg08, oerlikon=oerlikon)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])
