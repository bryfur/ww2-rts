"""Six weapons of Skoda, Steyr, Oerlikon and Rheinmetall that Germany and Slovakia carried (made by a-axis with a-guns' tools).
Measures (en.wikipedia): 7.5 cm Gebirgsgeschuetz 36: barrel 1.45 m, 750 kg, split trail, -2 to +70, traverse 40, big muzzle brake, no shield; early guns had wooden spoked wheels, later ones light alloy discs. 10 cm leFH 30(t) =
houfnice vz. 30: box trail, -8 to +80, traverse 8, rubber-tyred wheels, a crewman's seat on the shield; its barrel 2.5 m remembered. 15 cm sFH 25(t) = hruba houfnice vz. 25: barrel 2.7 m, 3800 kg, box trail, wooden wheels, -5 to +70.
MG 08: 1.175 m, barrel .721 m. Schwarzlose vz. 7/24: 0.945 m. 20 mm Oerlikon vz. 36: barrel 1.4 m (remembered).
Shapes after photographs in the public domain on Wikimedia Commons, each measured against a length known:
  GebG 36: "Niemieckie dzialo artyleryjskie na pozycji w lasach Karelii (2-765)" (from the front, 1943: cradle, brake, cross-beam) and "Strzelcy gorscy SS w gorach Albanii (2-559)" (its wheel with twelve spokes on a mule, 1944).
  vz. 30: "Baterie 10cm houfnic vz. 30" (about 1935, from behind and far off: great spoked wheels with rubber, shield with a roof, seat frame in front, straight trail). What lies behind the shield is still remembered.
  sFH 25(t): "Bilderatlas, 15-cm-schwere Feldhaubitze 25 (t) ohne Rohr" (Heereswaffenamt 1943): cradle, the shield leaning far back with its roof, wheels, trail with its joint, folding spade.
  Schwarzlose: "D50-2 Nr 261 (i) ... Mitragliatrice Schwarzlose Mod 1912 (Bild)" (Heereswaffenamt 1943), the tripod of the older gun; the Czech 7/24 had the same or a near one.
  MG 08: "Maschinengewehr 08 1" and "D50-2 Nr 248 (p) (1944-02-01) Maschinengewehrschlitten 248 (p) (Bild)" (Heereswaffenamt 1944).
  Oerlikon: "Fort de Fermont and its museum - Oerlikon CA mle 39 AAA machine gun pic1" (CC0): the French gun of the same maker; that the Czech one stood on the same carriage is assumed, its folding feet are from memory."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from wagons import stuffs
from field import shield, axle, box_trail, sight, wheels_of_hand
from at2 import light
from aa import ring_sight, ammo
import mats, check
CZECH = ((.345, .375, .240), [((.565, .490, .335), .33, 1.0), ((.330, .245, .185), .30, 1.0)])          # as mats.CZECH of a-guns


def geb36():
    """Long thin legs, light wheels with twelve wooden spokes, the trunnions far back so that the breech clears the ground, a thick breech and a brake like a drum; a beam across the front on which the carriage turns."""
    R, Z = .40, .78
    g, h = light('Mountain75Gebg36', stuffs(mats.GREY, [(mats.BROWN, .33, 1.1)], seed=11), R, .52, Z, lambda w: wood_wheel(w, R, .06, 'woodpaint', 12, .06, .20, spoke=.036, felloe=.05), 1.13, 1.45,
                 [(-.10, .085), (.10, .080), (.14, .066), (.82, .055), (.84, .060), (.86, .088), (.90, .092), (.98, .092), (1.00, .070), (1.04, .070), (1.06, .092), (1.12, .090), (1.13, .06)], .0375, 2.35, (-.10, .16, R + .02), 22, (-.40, .74, .100, -.24, -.08), leg_size=(.085, .12), arc=(-2, 70), breech=(.30, .115), spade=(.20, .24))
    e = next(p for p in g.parts if p.name == 'gun')
    e.box(.70, .755, -.125, .125, Z - .27, Z - .06, 'paint2', .012); e.box(.30, .42, -.14, .14, Z - .20, Z + .02, 'paint', .015)                                             # the cradle's front plate, the collar that holds the barrel
    for s in (-1, 1): e.box(-.30, .66, s * .100, s * .118, Z - .14, Z - .10, 'steel'); h.lathe([(0, .034), (.05, .042), (.34, .042), (.36, .026), (.46, .022)], 9, 'paint', look((.02, s * .20, R - .02), (.20, s * .16, Z - .10)))      # slides; springs that balance the barrel
    with h.levels(0, 1): e.sweep([(-.30 + .34 * cos(a), .13, Z - .20 + .34 * sin(a)) for a in (-1.9, -1.4, -.9, -.4)], .018, 'steel', 4)
    h.sweep([(.17, -.44, R - .10), (.20, -.24, R - .04), (.21, 0, R - .06), (.20, .24, R - .04), (.17, .44, R - .10)], .034, 'paint', 6); h.lathe([(0, .055), (.05, .05), (.055, 0)], 10, 'paint2', at(.225, 0, R - .06)); h.box(-.06, .22, -.10, .10, R - .02, R + .12, 'paint', .02)
    return g.build()


def hooded(h, rows, w, slot, join, back, wide, t=.006):
    """The Skoda shield: it rises in front of the wheels, leans far back, and ends in a roof over the breech. rows as in field.shield; back: (x, z) of the roof's end, wide: its half width there."""
    z, x, _ = rows[-1]; shield(h, rows, slot, join, studs=(.35, .85)); xb, zb = back
    h.sheet([(x, -w, z), (x, w, z), (xb, wide, zb), (xb, -wide, zb)], [(0, 1, 2, 3)], t, 'paint')
    for s in (-1, 1):
        h.sheet([(x, s * w, z), (xb, s * wide, zb), (xb + .05, s * (wide + .02), zb - .16), (x + (rows[-2][1] - x) * .35, s * (w + .015), z - (z - rows[-2][0]) * .35)], [(0, 1, 2, 3)] if s > 0 else [(3, 2, 1, 0)], t, 'paint')
        h.tube((x - .02, s * (w - .10), z - .02), (x - .02, s * (w - .14), z - .62), .016, 'paint', n=5); h.tube((xb + .10, s * (wide - .10), zb - .01), (x - .20, s * .26, z - .72), .016, 'paint', n=5)


def houfnice30():
    """A modern gun on an old carriage: great spoked wheels with rubber tyres, a long barrel over a straight box trail, the roofed shield of its house with a seat on its front."""
    R, TR, Z = .62, .78, 1.12; g = Model('Howitzer100Skoda30', stuffs(mats.GREY, [(mats.BROWN, .33, 1.6)], seed=4), crew=7); h = g.part('hull')
    axle(h, R, TR, .05); h.box(-.20, .20, -.26, .26, R - .10, R + .14, 'paint', .025)
    for s in (-1, 1):
        h.prism([(-.52, R + .04), (.18, R + .04), (.10, Z - .02), (-.08, Z + .04), (-.36, Z - .10), (-.50, Z - .30)], s * .19, s * .225, 'paint'); h.tube((-.10, s * .17, Z - .02), (-.10, s * .27, Z - .02), .06, 'steel', n=8)
        h.turned((.24, s * .29, R + .04), (.02, s * .27, Z + .10), [(0, .03), (.05, .055), (.90, .055), (1, .035)], 'paint', 9)                             # the springs that balance the barrel
    hooded(h, [(.42, .58, .54), (.80, .52, .58), (1.30, .16, .62), (1.66, -.12, .62)], .62, .20, 1.40, (-.88, 1.60), .56)
    h.sheet([(.60, -.50, .22), (.60, .50, .22), (.58, .54, .415), (.58, -.54, .415)], [(0, 1, 2, 3)], .006, 'paint')
    h.box(0, .006, -.06, .06, -.05, .05, 'bore', M=look((.250, .34, 1.20), (1.2, .34, 1.94)))
    for y in (-.56, -.24): h.sweep([(.50, y, .84), (.86, y, .86), (.88, y, 1.02), (.80, y, 1.10)], .013, 'steel', 5)
    h.tube((.80, -.56, 1.10), (.80, -.24, 1.10), .013, 'steel', n=5); h.box(.56, .86, -.54, -.26, .86, .89, 'leather', .01)                                      # the seat before the shield, with its rail
    wheels_of_hand(h, -.54, .32, Z - .26, .12); sight(h, -.42, .29, Z + .02, Z + .36)
    e = g.part('gun', (-.10, 0, Z - .02), 'hull', arc=[-8, 80])
    e.box(-.95, 1.18, -.12, .12, Z - .27, Z - .11, 'paint', .025); e.lathe([(1.16, .085), (1.24, .085), (1.26, .05)], 10, 'paint', at(0, 0, Z - .19)); e.lathe([(-.45, .075), (.92, .075), (.95, .09), (1.02, .085), (1.04, .05)], 11, 'paint', at(0, 0, Z + .19))
    for a in (-.25, .55): e.box(a, a + .07, -.13, .13, Z - .14, Z + .24, 'paint2', .02)
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.95); barrel(b, 0, Z, [(-.50, .125), (.50, .120), (.55, .100), (1.72, .076), (1.74, .090), (1.86, .090), (1.88, .080)], 'paint', .05, 16)
    b.box(-.68, -.42, -.16, .16, Z - .15, Z + .16, 'paint', .035); b.box(-.62, -.48, -.19, .17, Z - .08, Z + .08, 'steel', .01); b.beam((-.56, -.18, Z + .05), (-.64, -.25, Z + .19), .03, .035, 'steel'); g.place('muzzle', (1.88, 0, Z), parent='barrel')
    wheels(g, lambda w: wood_wheel(w, R, .12, 'paint', 12, .10, .26, tyre='rubber', spoke=.050, felloe=.095), TR, R)
    box_trail(g, R, -.06, 2.95, .25, .17, .25, .17, rise=.62, open_=1.25, spade=(.28, .30)); crew(g, (-1.02, .66), (-1.05, -.66), (-1.7, .55), (-1.9, -.55), (-2.8, .7), (-3.2, -.6), (-2.6, 2.4, 0)); return g.build()


def sfh25():
    """Short, thick and heavy: great wooden wheels, the barrel on a long trough, a shield that leans far back and ends in a roof, a deep riveted trail with a joint and a spade that folds."""
    R, TR, Z, L = .68, .84, 1.22, 4.20; g = Model('Howitzer150Skoda25', stuffs(mats.GREY, [(mats.BROWN, .33, 1.8)], seed=8), crew=7); h = g.part('hull')
    axle(h, R, TR, .06); h.box(-.26, .24, -.32, .32, R - .14, R + .14, 'paint', .03)
    for s in (-1, 1): h.prism([(-.62, R - .02), (.26, R), (.18, Z - .12), (-.06, Z - .02), (-.26, Z - .02), (-.58, Z - .24)], s * .26, s * .30, 'paint'); h.tube((-.12, s * .22, Z - .08), (-.12, s * .34, Z - .08), .07, 'steel', n=9); h.lathe([(0, .16), (.03, .16), (.04, .10)], 14, 'steel', look((-.52, s * .30, R + .16), (-.52, s * 1, R + .16)))
    hooded(h, [(.60, .74, .62), (.72, .73, .64), (1.02, .60, .64), (1.62, -.02, .64), (2.06, -.44, .64)], .64, .25, 1.62, (-1.10, 1.98), .60, .007)
    wheels_of_hand(h, -.72, .43, Z - .22, .17); sight(h, -.52, .37, Z + .02, Z + .46)
    e = g.part('gun', (-.12, 0, Z - .08), 'hull', arc=[-5, 70]); cw, cd = .235, .36
    e.box(-1.05, 1.30, -cw, cw, Z - cd - .03, Z - cd + .01, 'paint2')
    for s in (-1, 1): e.box(-1.05, 1.30, s * cw, s * (cw + .035), Z - cd - .03, Z - .12, 'paint', .012); e.box(-1.05, 1.30, s * (cw - .02), s * (cw + .055), Z - .13, Z - .09, 'paint2'); e.rivets([(-.9 + .42 * k, s * (cw + .035), Z - .22) for k in range(6)], (0, s, 0), .014, 'paint')          # the open trough of the cradle
    e.box(1.28, 1.34, -cw - .03, cw + .03, Z - cd - .03, Z - .14, 'paint', .012)
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.90); b.box(-.85, 1.18, -cw + .012, cw - .012, Z - cd + .02, Z - .08, 'paint', .03); barrel(b, 0, Z, [(-.62, .185), (.0, .180), (.10, .162), (1.62, .130), (1.64, .146), (1.82, .146), (1.86, .132)], 'paint', .0745, 16)
    k = 1.86 - 2.70; b.box(k, k + .32, -.235, .235, Z - .235, Z + .235, 'paint', .04); b.lathe([(-.05, .105), (0, .175)], 12, 'steel', at(k, 0, Z)); b.beam((k - .05, 0, Z + .02), (k - .10, .295, Z + .14), .035, .04, 'steel'); g.place('muzzle', (1.86, 0, Z), parent='barrel')
    wheels(g, lambda w: wood_wheel(w, R, .13, 'woodpaint', 12, .12, .42, spoke=.066, felloe=.085), TR, R)
    def extra(t, mid, wid):
        for s in (-1, 1):
            t.box(-2.62, -2.46, s * (wid(-2.5) - .01), s * (wid(-2.5) + .025), mid(-2.5) - .21, mid(-2.5) + .21, 'paint2', .01); t.tube((-1.15, s * (wid(-1.1) + .03), mid(-1.1) - .10), (-1.85, s * (wid(-1.8) + .03), mid(-1.8) - .10), .014, 'steel', n=5)     # the joint; a lever along the side
            t.prism([(-L + .52, mid(-L + .5) + .12), (-L + .40, .50), (-L + .02, .56), (-L - .10, .50), (-L - .10, .36), (-L + .02, .42), (-L + .30, .40)], s * .20, s * .24, 'paint')           # arms of the spade, folded up
        t.box(-L - .12, -L - .06, -.28, .28, .10, .54, 'paint', .015); t.tube((-1.5, .0, mid(-1.5) + .19), (-2.45, .0, mid(-2.4) + .19), .035, 'paint', n=7)
    box_trail(g, R, -.10, L, .30, .20, .38, .26, rise=.62, open_=1.7, spade=None, seats=False, extra=extra)
    crew(g, (-1.02, .72), (-1.05, -.74), (-2.0, .62), (-2.2, -.62), (-3.0, .75), (-3.4, -.7), (-2.8, 2.6, 0)); return g.build()


def water_gun(e, l, jacket, x0, z, r=.052, grips=True, mat='paint'):
    """Receiver and water jacket of a heavy machine gun, along x from the pin."""
    e.box(x0, x0 + l - jacket - .06, -.050, .050, z - .09, z + .055, 'steel', .008); a = x0 + l - jacket - .06
    e.lathe([(a, r * .92), (a + .02, r), (a + jacket - .02, r), (a + jacket, r * .8), (a + jacket + .01, .020), (a + jacket + .06, .024)], 12, mat, at(0, 0, z)); e.lathe([(0, .018), (.025, .018)], 7, 'steel', at(a + .10, 0, z + r - .005, ry=-90))
    for s in (-1, 1) if grips else (): e.beam((x0, s * .035, z + .02), (x0 - .07, s * .035, z - .02), .02, .02, 'steel'); e.tube((x0 - .07, s * .035, z - .07), (x0 - .07, s * .035, z + .03), .014, 'wood', n=5)
    e.beam((a + jacket - .05, 0, z + r), (a + jacket - .05, 0, z + r + .04), .006, .015, 'steel'); e.box(x0 + .04, x0 + .06, -.02, .02, z + .055, z + .13, 'steel')
    return a + jacket + .06


# Both are fed from the right: "from the right side only" says modernfirearms.net of the MG 08, "a belt guide at the lower right side of the feed", the belt coming up from below, the American Rifleman of the Schwarzlose.
def schwarzlose():
    """Stout and short, a fat jacket with a cone against the flash; the tripod: two straight legs under a great knuckle, one long leg behind with a toothed arc from it up to the gun."""
    g = Model('SlovakHmg', stuffs(CZECH[0]), crew=4); Z = .44; h = g.part('hull'); K = V((-.02, 0, Z - .15))
    h.tube(K + V((0, -.075, 0)), K + V((0, .075, 0)), .040, 'paint', n=10); h.beam((-.02, 0, Z - .16), (.02, 0, Z - .055), .055, .060, 'paint'); h.box(-.03, .07, -.050, .050, Z - .085, Z - .055, 'paint', .006)
    for s in (-1, 1): h.tube(K + V((.0, s * .06, 0)), (.13, s * .27, .03), .021, 'paint', n=8); h.lathe([(0, .042), (.02, .042), (.035, .024)], 9, 'paint', at(.13, s * .27, 0, ry=-90)); h.tube((.09, s * .21, .10), (-.40, s * .02, .13), .008, 'steel', n=4)
    h.turned(K, (-.66, 0, .055), [(0, .026), (.55, .026), (.57, .031), (1, .026)], 'paint', 8); h.box(-.80, -.62, -.045, .045, .0, .025, 'paint', .006); h.beam((-.66, 0, .05), (-.74, 0, .02), .05, .03, 'paint')
    h.box(-.33, -.24, -.045, .045, .165, .235, 'paint', .012); h.sweep([(-.285, .0, .21), (-.35, .0, .27), (-.385, .0, .34), (-.39, .0, Z - .06)], .013, 'steel', 5); h.handwheel((-.28, .06, .20), (0, 1, 0), .035, 'steel', 2, 8, rod=.007)
    e = g.part('gun', (0, 0, Z), 'hull', arc=[-12, 22]); m = water_gun(e, .87, .43, -.44, Z, .056, mat='steel'); e.lathe([(m - .02, .020), (m + .09, .036), (m + .09, .030), (m + .02, .012)], 10, 'steel', at(0, 0, Z)); e.box(-.40, .0, -.056, -.046, Z - .02, Z + .02, 'paint2'); e.lathe([(0, .024), (.05, .024)], 8, 'steel', look((-.42, -.05, Z), (-.42, -1, Z)))
    e.box(-.20, -.02, -.050, .050, Z - .12, Z - .085, 'steel', .006); e.lathe([(0, .022), (.028, .022)], 8, 'steel', at(-.14, 0, Z + .055, ry=-90))
    g.place('muzzle', (m + .09, 0, Z), parent='gun'); belt_chest(h, -.12, -.40, 172, 'wood'); belt(h, [(-.12, -.050, Z - .015), (-.12, -.11, Z - .055), (-.12, -.20, Z - .10), (-.12, -.32, .29), (-.12, -.385, .19)]); h.lathe([(0, .07), (.02, .085), (.20, .085), (.23, .04)], 8, 'paint2', at(.42, -.30, 0, ry=-90)); h.sweep([(.34, .0, Z - .05), (.36, -.16, .26), (.42, -.28, .22)], .011, 'rubber', 4)
    crew(g, (-.92, .0, 0), (-.05, -.74, 80), (-1.7, .75, 0), (-2.6, -.9, 0), clips=('HmgFire', 'HmgFeed', 'Hug', 'Observe')); return g.build()


def mg08():
    """The old heavy gun of the Landwehr on its sledge: two toothed cheeks carry the gun, two legs reach forward from them, the sledge itself slopes back to the ground and ends in two bent handles."""
    g = Model('GermanHmg08', stuffs(mats.GREY), crew=4); Z = .62; h = g.part('hull')
    for s in (-1, 1):
        M = look((.02, s * .085, .44), (.02, s * 1.085, .44)); h.lathe([(0, .165), (.014, .165)], 18, 'paint', M); h.lathe([(-.006, .172), (.020, .172), (.020, .150), (-.006, .150)], 18, 'steel', M, closed=True)
        for q in range(9): a = -.4 + q * .28; h.box(.02 + .158 * cos(a) - .006, .02 + .158 * cos(a) + .006, s * .100, s * .104, .44 + .158 * sin(a) - .010, .44 + .158 * sin(a) + .010, 'bore')
        h.beam((.0, s * .115, .455), (.60, s * .27, .045), .030, .050, 'paint', .026, .038); h.beam((.52, s * .25, .02), (.72, s * .29, .035), .10, .014, 'paint', .05, .014); h.tube((.0, s * .09, .455), (.0, s * .15, .455), .032, 'steel', n=8)      # legs with their shoes
        h.beam((.04, s * .100, .30), (-.62, s * .150, .115), .026, .060, 'paint', .026, .045); h.sweep([(-.60, s * .150, .115), (-.76, s * .160, .115), (-.90, s * .175, .085), (-1.04, s * .185, .02)], .020, 'paint', 6); h.box(-1.10, -1.00, s * .185 - .05, s * .185 + .05, .0, .018, 'paint', .004)
        h.beam((-.06, s * .080, .52), (-.02, s * .070, Z - .05), .022, .07, 'paint'); h.box(-.72, -.56, s * .150 - .055, s * .150 + .055, .150, .185, 'leather', .012)                            # the fork that takes the gun, pads for the elbows
    for x, z in ((-.22, .225), (-.44, .165), (-.62, .115)): h.tube((x, -.14, z), (x, .14, z), .014, 'paint', n=5)
    h.box(-.50, -.26, -.055, .055, .19, .28, 'paint2', .012); h.beam((-.36, 0, .27), (-.33, 0, Z - .10), .028, .028, 'steel'); h.handwheel((-.40, .075, .24), (0, 1, 0), .05, 'steel', 3, 9, rod=.007); h.sweep([(-.05, 0, .52), (-.20, 0, .515), (-.33, 0, Z - .10)], .014, 'steel', 5)
    e = g.part('gun', (-.02, 0, Z), 'hull', arc=[-15, 20]); m = water_gun(e, 1.11, .61, -.42, Z, .054, mat='steel'); e.lathe([(m - .02, .020), (m + .04, .022), (m + .05, .014), (m + .10, .032), (m + .105, .032), (m + .105, .010)], 9, 'steel', at(0, 0, Z)); e.lathe([(0, .055), (.006, .055)], 12, 'steel', at(m + .02, 0, Z))
    e.box(-.36, -.05, -.058, -.050, Z - .05, Z - .02, 'paint2'); e.beam((-.30, -.05, Z + .01), (-.14, -.075, Z + .01), .02, .03, 'steel'); e.box(-.36, -.31, .052, .085, Z + .06, Z + .22, 'steel', .008); e.lathe([(-.05, .022), (.05, .022)], 8, 'steel', at(-.335, .068, Z + .235)); e.lathe([(-.05, .018), (.02, .018)], 8, 'steel', at(-.37, .068, Z + .08))     # the telescope
    g.place('muzzle', (m + .105, 0, Z), parent='gun'); belt_chest(h, -.08, -.44, 174); belt(h, [(-.08, -.052, Z + .012), (-.08, -.15, Z + .012), (-.08, -.25, Z - .05), (-.08, -.36, .40), (-.08, -.42, .19)]); h.lathe([(0, .07), (.02, .085), (.20, .085), (.23, .04)], 8, 'paint2', at(.52, -.52, 0, ry=-90)); h.sweep([(.52, .0, Z - .05), (.50, -.16, .30), (.40, -.34, .06), (.48, -.48, .20)], .011, 'rubber', 4)
    crew(g, (-.94, .0, 0), (-.01, -.78, 80), (-1.9, .75, 0), (-2.8, -.9, 0), clips=('HmgFire', 'HmgFeed', 'Hug', 'Observe')); return g.build()


def oerlikon():
    """A long slim barrel out of a ribbed collar, a drum on top, a yoke of open struts on a bowl; two tall wheels with holes in their discs stay on, folding feet bear it in position."""
    g = Model('Flak20Oerlikon', stuffs(*CZECH), crew=4); Z = 1.04; R, TR = .43, .66; h = g.part('hull')
    f = g.part('legs', (0, 0, .30), 'hull', stow=[0, 0, .16, 0, 0, 0])
    for a in (35, 145, 215, 325):
        c, s = cos(radians(a)), sin(radians(a)); f.beam((c * .10, s * .10, .30), (c * .98, s * .98, .12), .07, .08, 'paint', .05, .05); f.lathe([(0, .10), (.02, .10), (.04, .05), (.13, .03)], 10, 'steel', at(c * .98, s * .98, 0, ry=-90))
    h.tube((-.10, -TR + .05, R), (-.10, TR - .05, R), .040, 'paint', n=8); h.box(-.24, .10, -.20, .20, .30, .42, 'paint', .03); h.lathe([(0, .15), (.05, .24), (.12, .25), (.15, .20), (.16, .15)], 16, 'paint', at(0, 0, .40, ry=-90))
    for s in (-1, 1): h.sweep([(.05, s * .20, .36), (-.10, s * .42, .40), (-.10, s * .56, R)], .022, 'paint', 5)
    h.beam((-.20, 0, .36), (-1.05, 0, .30), .06, .07, 'paint'); h.ring((-1.12, 0, .30), (0, 0, 1), .05, .016, 'steel', 10, 4)                                       # the bar by which it is towed
    o = V((-.10, TR, R)); w = g.part('wheel_l1', o, 'hull')
    M = look(o, o + V((0, 1, 0))); w.lathe([(-.045, R * .80), (-.055, R - .03), (-.035, R), (.035, R), (.055, R - .03), (.045, R * .80)], 22, 'rubber', M, caps=(0, 0)); w.lathe([(-.03, 0), (-.03, R * .81), (.045, R * .81), (.040, R * .74), (.0, R * .70), (.020, R * .22), (.06, R * .20), (.06, 0)], 18, 'paint', M)
    with w.levels(0, 1):
        for q in range(4): a = tau * (q + .5) / 4; w.lathe([(.016, .066), (.020, .066)], 9, 'bore', M @ Matrix.Translation((0, cos(a) * R * .47, sin(a) * R * .47)))
    g.copy(w, 'wheel_r1', (-.10, -TR, R), 180)
    t = g.part('turret', (0, 0, .56), 'hull'); t.lathe([(0, .19), (.05, .19), (.08, .13)], 14, 'paint2', at(0, 0, .56, ry=-90))
    for s in (-1, 1):
        for a, b in (((.13, .60), (.02, Z)), ((-.17, .60), (-.03, Z)), ((-.10, .78), (.09, .78))): t.beam((a[0], s * .13, a[1]), (b[0], s * .115, b[1]), .025, .05, 'paint', up=(0, 1, 0))
        t.lathe([(0, .05), (.03, .05)], 10, 'steel', look((0, s * .10, Z), (0, s * 1, Z)))
    t.handwheel((-.26, .24, .80), (-.3, 0, 1), .11, 'steel', 4, 12); t.tube((-.10, .12, .70), (-.26, .24, .80), .016, 'steel', n=5); t.handwheel((-.30, -.20, .82), (-1, 0, .2), .09, 'steel', 3, 10); t.sweep([(-.12, .0, .60), (-.50, .0, .50), (-.80, .0, .56)], .028, 'paint', 6); seat(t, (-.82, 0, .60), .16, 'leather', (-.70, 0, .52))
    e = g.part('gun', (0, 0, Z), 'turret', arc=[-10, 85]); e.box(-.62, .22, -.055, .055, Z - .05, Z + .06, 'steel', .012); e.box(-.50, .30, -.070, .070, Z - .11, Z - .05, 'paint', .012); e.lathe([(.20, .062), (.24, .070)] + [(q, r) for k in range(5) for q, r in ((.26 + .05 * k, .070), (.265 + .05 * k, .060), (.29 + .05 * k, .060), (.295 + .05 * k, .070))] + [(.52, .070), (.55, .045)], 12, 'steel', at(0, 0, Z))
    e.lathe([(-.09, .165), (.09, .165)], 16, 'paint2', at(-.10, 0, Z + .20)); e.lathe([(-.095, .06), (.105, .06)], 9, 'steel', at(-.10, 0, Z + .20))
    for s in (-1, 1): e.sweep([(-.62, s * .04, Z), (-.78, s * .10, Z + .02), (-.90, s * .13, Z - .06)], .014, 'steel', 5)
    for x in (.12, -.34): e.beam((x, -.085, Z - .02), (x + .06, -.13, Z + .42), .022, .035, 'paint')                                                                          # the parallel arms of the sight
    e.tube((-.30, -.13, Z + .42), (.22, -.13, Z + .42), .018, 'paint', n=6); ring_sight(e, .22, -.13, Z + .50, .07); e.beam((.0, -.08, Z - .02), (.0, -.05, Z + .02), .06, .05, 'paint')
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.10); b.lathe([(.50, .034), (1.00, .030), (1.54, .024), (1.55, .036), (1.57, .040), (1.67, .040), (1.67, .012), (1.58, .012)], 11, 'steel', at(0, 0, Z), caps=(1, 0)); b.beam((1.61, 0, Z + .03), (1.61, 0, Z + .075), .008, .03, 'steel', up=(1, 0, 0)); g.place('muzzle', (1.67, 0, Z), parent='barrel')
    ammo(h, [(-1.35, -1.05, 20), (-1.25, 1.10, -25)]); crew(g, (-.82, 0, 0, .60, 'seat'), (-.40, .98), (-1.45, -.55), (-1.8, .7), clips=('', 'Load')); return g.build('big')


ALL = dict(geb36=geb36, houfnice30=houfnice30, sfh25=sfh25, schwarzlose=schwarzlose, mg08=mg08, oerlikon=oerlikon)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])
