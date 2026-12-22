"""Guns of the smaller armies of 1939. Figures from the English Wikipedia (read December 2026), shapes after photographs on Commons, unless said otherwise.
  37 mm Skoda KPUV vz. 37: barrel 1.77 m (47.8 calibres), -8 to +26, traverse 50.   47 mm Boehler, in Italy the 47/32: barrel 1.68 m over all, 277 kg in action, -15 to +56, traverse 62.
  47 mm FRC model 1931: from a drawing of the works and two pictures; barrel some 1.6 m (remembered).   65/17: barrel 1.1 m (17.7 calibres), 560 kg, -10 to +20, traverse 8.
  37 mm TRP 1916: barrel 0.74 m, 108 kg, -8 to +17, traverse 35.
Not one picture was found of the Dutch 120 mm howitzer and the 57 mm "6 veld": the first is drawn like its relatives by Krupp and Bofors, the second like any small gun on wheels of 1900. Guesses, both."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from wagons import stuffs
from field import shield, small_gun, schneider
from at2 import light
from aa import bofors40
import mats, check


def skoda37(name='Skoda37', coat=mats.CZECH):
    """A shield like a T with round shoulders and a keyhole for the barrel; iron-tyred wheels with spokes; the brake lies above the barrel."""
    R, Z = .46, .82
    g, h = light(name, stuffs(*coat) if isinstance(coat[1], list) else stuffs(coat), R, .60, Z, lambda w: wood_wheel(w, R, .055, 'woodpaint', 12, .075, .24, spoke=.040), 1.28, 1.77, [(-.18, .050), (-.14, .060), (.36, .058), (.40, .042), (1.08, .030), (1.10, .042), (1.26, .042), (1.28, .036)], .0186, 2.05,
                 (-.10, .15, R + .02), 25, (-.42, .30, .060, -.13, -.045), leg_shape='tube', leg_size=(.08, .09), arc=(-8, 26), breech=(.28, .07), spade=(.15, .22))
    shield(h, [(.34, .30, .33), (.62, .24, .39), (.98, .155, .47), (1.0, .15, .60), (1.06, .135, .67), (1.24, .09, .69), (1.33, .065, .62)], .085, 1.0, studs=(.3, .85))
    h.box(0, .006, -.035, .035, -.09, .09, 'bore', M=look((.13, .24, 1.12), (1.13, .24, 1.34))); h.lathe([(0, .13), (.012, .125)], 10, 'paint2', at(.205, 0, Z))
    e = next(p for p in g.parts if p.name == 'gun'); e.lathe([(-.34, .045), (.44, .045), (.46, .058), (.52, .055), (.54, .03)], 9, 'paint', at(0, 0, Z + .115))
    for s in (-1, 1): h.beam((.15, s * .30, .95), (-.16, s * .15, R + .10), .022, .022, 'paint')
    return g.build()


def bohler(name='Bohler47', rgb=mats.SWISS):
    """No shield: a thick sleeve with the brake, a slim barrel over it, broad-spoked wheels on rubber, two thin legs with flat feet."""
    R, Z = .37, .66
    g, h = light(name, stuffs(rgb), R, .50, Z, lambda w: cast_wheel(w, R, .085, spokes=7, tyre=.045, hub=.17, cap=.09, wide=.10, narrow=.06), 1.10, 1.68, [(-.24, .055), (-.20, .062), (.28, .060), (.32, .048), (1.05, .036), (1.06, .044), (1.10, .042)], .0235, 1.62,
                 (-.10, .13, R + .02), 27, (-.40, .66, .068, -.175, -.045), leg_shape='tube', leg_size=(.075, .08), arc=(-15, 56), breech=(.30, .075), spade=(.12, .26))
    e = next(p for p in g.parts if p.name == 'gun'); e.lathe([(-.30, .075), (.62, .075), (.64, .085), (.72, .080), (.74, .05)], 11, 'paint', at(0, 0, Z - .13))
    with h.levels(3): h.box(-.22, .20, -.20, .20, R - .06, Z + .05, 'paint', top=(.05, .05, .10, .10))
    for s in (-1, 1): h.box(-.10, .14, s * .20, s * .23, R - .02, R + .20, 'paint2', .01); h.beam((.16, s * .10, R), (.34, s * .12, .10), .04, .04, 'paint')
    return g.build()


def frc():
    """A stout barrel with a heavy muzzle, a high shield with round corners that narrows to a waist over small wheels, riveted legs."""
    R, Z = .30, .74
    g, h = light('Frc47', stuffs(mats.BELGIAN), R, .52, Z, lambda w: tyre_wheel(w, R, .10, rim=.78, holes=8, cap=.06), 1.05, 1.58, [(-.16, .072), (-.12, .080), (.30, .078), (.34, .062), (.82, .050), (.84, .064), (1.02, .068), (1.05, .060)], .0235, 1.95,
                 (-.10, .16, R + .10), 28, (-.45, .58, .075, -.18, -.055), leg_size=(.075, .12), arc=(-3, 20), breech=(.34, .095), spade=(.16, .24))
    shield(h, [(.40, .25, .24), (.66, .21, .28), (.74, .19, .52), (.80, .175, .57), (1.10, .09, .58), (1.18, .065, .52), (1.20, .06, .44)], .12, .98, bend=(.34, .25), studs=(.35, .8))
    h.box(0, .006, -.05, .05, -.035, .035, 'bore', M=look((.135, .26, .98), (1.135, .26, 1.26)))
    for s in (-1, 1): h.beam((0, s * .30, R), (0, s * .18, R + .14), .06, .07, 'paint'); h.box(-.16, .02, s * .34, s * .46, .86, 1.0, 'paint2', .01)
    return g.build()


def gun65():
    """65/17, once a mountain gun, in 1939 the infantry's: wooden wheels, a trail like a ladder, mostly without its shield."""
    R = .38
    return small_gun('Gun65', stuffs(mats.ITALIAN), R, .46, .68, .62, 1.15, [(-.30, .078), (-.10, .078), (.0, .070), (.50, .058), (.52, .068), (.60, .068), (.62, .060)], .0325, 1.95, None, None, lambda w: wood_wheel(w, R, .055, 'woodpaint', 10, .07, .26, spoke=.045), (-.42, .42, .075, -.21, -.085), (-10, 20), spade=(.16, .22))


def trp37():
    """The French trench gun of 1916: two long legs behind, a short one in front, a tiny barrel with a cone against the flash, two small plates as a shield. Its wheels are left behind when it fights."""
    g = Model('InfGun37', stuffs(mats.YUGOSLAV), crew=3); h = g.part('hull'); Z = .56
    for s in (-1, 1): h.beam((-.02, s * .07, .40), (-1.35, s * .36, .05), .045, .06, 'paint', .035, .05); dished(h, -1.38, .05, .10, .12, back=.06, t=.008); h.box(-1.42, -1.28, s * .36 - .06, s * .36 + .06, .0, .06, 'paint', .008)
    h.beam((-.70, -.21, .23), (-.70, .21, .23), .03, .03, 'steel'); h.beam((.04, 0, .40), (.40, 0, .03), .05, .05, 'paint'); h.box(.34, .48, -.08, .08, 0, .03, 'paint', .006); h.lathe([(0, .10), (.05, .10), (.07, .06), (.10, .055)], 12, 'steel', at(0, 0, .36, ry=-90))
    for s in (-1, 1): h.prism([(-.10, .42), (.10, .42), (.04, Z + .02), (-.05, Z + .02)], s * .065, s * .085, 'paint'); h.sheet([(.16, s * .07, .34), (.12, s * .36, .34), (.09, s * .36, .80), (.13, s * .07, .80)], [(0, 1, 2, 3) if s > 0 else (3, 2, 1, 0)], .006, 'paint')
    h.beam((-.55, .14, .30), (-.80, .30, .42), .02, .02, 'steel'); seat(h, (-.86, .33, .43), .12, 'leather', None); h.handwheel((-.18, .16, .50), (0, 1, 0), .055, 'steel', 3, 9); h.tube((-.20, .11, Z + .10), (.02, .11, Z + .10), .017, 'steel', n=6); h.beam((-.10, .09, Z), (-.10, .11, Z + .09), .02, .02, 'steel')
    e = g.part('gun', (0, 0, Z), 'hull', arc=[-8, 17]); e.lathe([(-.26, .040), (.30, .040), (.32, .03)], 9, 'paint', at(0, 0, Z - .055)); e.beam((-.28, .03, Z - .02), (-.40, .03, Z - .12), .03, .03, 'wood')
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.16); b.lathe([(-.20, .036), (.05, .034), (.08, .025), (.54, .021), (.55, .024), (.78, .060), (.78, .055), (.56, .018)], 11, 'steel', at(0, 0, Z), caps=(1, 0)); b.box(-.30, -.18, -.042, .042, Z - .045, Z + .045, 'steel', .008)
    g.place('muzzle', (.78, 0, Z), parent='barrel')
    K = at(-.55, -.62, 0, rz=-15); h.box(-.18, .18, -.11, .11, 0, .16, 'paint2', .008, K); h.box(-.18, .18, -.12, -.105, .16, .36, 'paint2', 0, K)
    crew(g, (-.86, .33, 0, .43, 'seat'), (-.62, -.50, 40), (-1.5, -.9, 20), clips=('', 'LoadLow', 'Kneel')); return g.build()


def h120(name='Howitzer120', rgb=mats.DUTCH):
    """12 cm howitzer of 14 calibres as Krupp and Bofors sold it before 1914."""
    return schneider(name, rgb, .62, .765, 1.00, .92, 1.70, [(-.50, .135), (-.05, .130), (.0, .114), (.80, .095), (.82, .107), (.91, .107), (.92, .098)], .060, 3.0, 1.70, (.26, .17), (-.55, .78, .165, .28), wide=.08, arc=(-3, 40))


def veld57():
    """The Dutch 57 mm "6 veld"."""
    R = .50
    return small_gun('InfGun57', stuffs(mats.DUTCH), R, .58, .82, .92, 1.42, [(-.36, .070), (-.08, .070), (.0, .060), (.78, .046), (.80, .056), (.90, .056), (.92, .050)], .0285, 2.05, [(.36, .28, .44), (.80, .20, .50), (1.16, .13, .50), (1.24, .11, .46)], None, lambda w: wood_wheel(w, R, .055, 'woodpaint', 12, .075, .28, spoke=.045), (-.40, .45, .07, -.17, -.07), (-6, 18), spade=(.16, .20))


ALL = dict(skoda37=skoda37, skoda37yu=lambda: skoda37('Skoda37Yugoslav', mats.YUGOSLAV), bohler=bohler, bohler_it=lambda: bohler('Bohler47Italian', mats.ITALIAN), bohler_nl=lambda: bohler('Bohler47Dutch', mats.DUTCH), bohler_ro=lambda: bohler('Bohler47Romanian', mats.ROMANIAN),
           frc=frc, gun65=gun65, trp37=trp37, h120=h120, veld57=veld57, flak61k=lambda: bofors40('Flak37Soviet', (mats.SOVIET, None)))
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])
