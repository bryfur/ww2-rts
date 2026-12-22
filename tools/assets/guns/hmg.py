"""The heavy machine guns of France, Britain and Italy, each on its tripod with its box of rounds. Where the measurements come from stands with each."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from wagons import stuffs
import mats, check


def strip(h, y0, y1, x, z, full=True, step=.0145, tray='brass'):
    """A stiff metal strip of cartridges lying across the gun, bullets forward: the Hotchkiss's of 24 rounds, the Breda's trays of 20. y0..y1: the part with rounds (or the empty one)."""
    h.box(x - .046, x + .012, min(y0, y1), max(y0, y1), z - .004, z, tray if full else 'steel')
    if not full: return
    n = max(1, int(abs(y1 - y0) / step)); d = (y1 - y0) / n
    with h.levels(0):
        for i in range(n): h.lathe([(-.050, .0068), (.008, .0064), (.014, .0045), (.030, .0040), (.040, .0008)], 5, 'brass', at(x, y0 + d * (i + .5), z + .006))
    with h.levels(1): h.box(x - .050, x + .034, min(y0, y1), max(y0, y1), z, z + .012, 'brass')


def strip_chest(h, x, y, a, mat='paint2', l=.40, w=.20, t=.17, full=4):
    """An open box with strips standing in it, the lid folded back, a leather strap for a handle."""
    M = at(x, y, 0, rz=a); h.box(-l / 2, l / 2, -w / 2, w / 2, 0, t, mat, .006, M); h.box(-l / 2 + .012, l / 2 - .012, -w / 2 + .012, w / 2 - .012, t - .004, t + .001, 'shade', 0, M)
    h.hexa([(-l / 2, w / 2, t - .01), (l / 2, w / 2, t - .01), (l / 2, w / 2 + .014, t - .01), (-l / 2, w / 2 + .014, t - .01)], [(-l / 2, w / 2 + .07, t + w * .90), (l / 2, w / 2 + .07, t + w * .90), (l / 2, w / 2 + .084, t + w * .90), (-l / 2, w / 2 + .084, t + w * .90)], mat, 0, M)
    for i in range(full):
        y1 = -w / 2 + .035 + i * (w - .07) / max(1, full - 1)
        h.box(-l / 2 + .02, l / 2 - .02, y1 - .008, y1 + .008, t - .02, t + .012, 'brass', 0, M)
    h.sweep([M @ V(p) for p in ((-l / 2, -.05, t - .05), (-l / 2 - .02, -.045, t - .075), (-l / 2 - .02, .045, t - .075), (-l / 2, .05, t - .05))], .007, 'leather', 4)
    for q in (-l * .3, l * .3): h.box(q - .010, q + .010, -w / 2 - .005, -w / 2, .01, t - .01, 'steel', 0, M)


def hotchkiss(name='FrenchHmg', rgb=mats.FRENCH):
    """Hotchkiss Mle 1914 on the tripod Mle 1916, 8 mm: gun 1.27 m, barrel 0.77 m, 23.6 kg, 50 kg with its tripod (English Wikipedia; the parts measured on the plates of the German handbook D 50/2, No. 257 (f), 336 pixels a metre).
    The sign of it: five thick rings of brass or steel round the breech end of the barrel. Rounds in stiff strips of 24, in from the left, out on the right. Drawn with its legs spread, the bore 0.56 m up; it could stand 0.2 m higher."""
    g = Model(name, stuffs(rgb), crew=4); Z = .56; h = g.part('hull'); K = V((.02, 0, Z - .285))
    # The tripod: a long leg to the rear with a saddle for the gunner, two forward, all from one knuckle; above it the plate that carries the gun
    h.tube(K + V((0, -.070, 0)), K + V((0, .070, 0)), .034, 'paint', n=10); h.turned(K, (-.80, 0, .055), [(0, .028), (.30, .028), (.32, .033), (.36, .033), (.38, .022), (1, .022)], 'paint', 8)
    h.hexa([(-.94, -.02, 0), (-.76, -.05, 0), (-.76, .05, 0), (-.94, .02, 0)], [(-.90, -.015, .025), (-.76, -.035, .085), (-.76, .035, .085), (-.90, .015, .025)], 'paint', .004)
    h.lathe([(0, .080), (.016, .088), (.022, .070)], 12, 'leather', at(-.665, 0, .135, ry=-90)); h.tube((-.665, 0, .08), (-.665, 0, .14), .014, 'steel', n=5)
    for s in (-1, 1): h.turned(K + V((0, s * .055, 0)), (.30, s * .33, .035), [(0, .024), (.55, .024), (.57, .018), (1, .018)], 'paint', 7); h.hexa([(.24, s * .33 - .045, 0), (.38, s * .33 - .035, 0), (.38, s * .33 + .035, 0), (.24, s * .33 + .045, 0)], [(.27, s * .33 - .02, .045), (.33, s * .33 - .02, .045), (.33, s * .33 + .02, .045), (.27, s * .33 + .02, .045)], 'paint', .004)
    for s in (-1, 1): h.prism([(-.03, Z - .29), (.06, Z - .29), (.045, Z - .13), (.030, Z - .045), (-.030, Z - .045), (-.045, Z - .13), (-.20, Z - .165), (-.235, Z - .21), (-.215, Z - .265), (-.10, Z - .255)], s * .036, s * .045, 'paint')     # two cheeks
    h.box(-.20, .03, -.036, .036, Z - .262, Z - .235, 'paint'); h.tube((0, -.055, Z - .055), (0, .055, Z - .055), .022, 'steel', n=8)
    h.lathe([(0, .055), (.012, .055)], 12, 'steel', look((-.165, .045, Z - .215), (-.165, 1, Z - .215))); h.handwheel((-.165, .075, Z - .215), (0, 1, 0), .050, 'steel', 3, 10, rod=.008)
    h.lathe([(-.09, .016), (.05, .016), (.06, .026), (.09, .026)], 8, 'steel', at(-.255, 0, Z - .185, ry=-90)); h.beam((-.10, -.060, Z - .20), (.07, -.060, Z - .17), .012, .022, 'steel')           # the elevating screw, a clamp
    e = g.part('gun', (0, 0, Z), 'hull', arc=[-12, 20])
    e.box(-.51, .025, -.026, .026, Z - .105, Z + .018, 'steel', .006); e.box(-.36, -.07, -.031, .031, Z - .080, Z - .030, 'steel', .004); e.box(-.10, .025, -.034, .034, Z - .050, Z + .030, 'steel', .008)
    for q in range(5): e.lathe([(0, .030), (.004, .047), (.018, .047), (.022, .030)], 14, 'steel', at(.030 + q * .031, 0, Z), caps=(0, 0))
    e.lathe([(.02, .029), (.19, .029), (.20, .022), (.335, .021), (.336, .031), (.385, .031), (.386, .017), (.65, .0145), (.675, .0145), (.676, .019), (.715, .019)], 12, 'steel', at(0, 0, Z))
    e.lathe([(.02, .016), (.32, .016), (.33, .021), (.43, .021), (.44, .015), (.47, .015), (.475, .021), (.50, .018)], 9, 'steel', at(0, 0, Z - .058)); e.box(.34, .38, -.013, .013, Z - .06, Z, 'steel')                     # gas cylinder under it
    e.beam((-.375, 0, Z - .10), (-.405, 0, Z - .195), .034, .030, 'wood', .034, .038, ch=.006); e.sweep([(-.345, 0, Z - .105), (-.335, 0, Z - .145), (-.375, 0, Z - .150)], .0045, 'steel', 4)
    e.sweep([(-.505, 0, Z + .008), (-.535, 0, Z + .006), (-.552, 0, Z - .020), (-.555, 0, Z - .055), (-.543, 0, Z - .085), (-.505, 0, Z - .095)], .0115, 'steel', 6)                                       # the ring he holds it by
    e.box(-.27, -.22, -.012, .012, Z + .018, Z + .040, 'steel'); e.box(-.245, -.240, -.014, .014, Z + .036, Z + .085, 'steel'); e.box(.640, .652, -.004, .004, Z + .015, Z + .048, 'steel')
    e.tube((-.18, -.028, Z - .055), (-.18, -.075, Z - .055), .009, 'steel', n=5); e.box(-.095, -.005, .030, .050, Z - .030, Z + .012, 'steel', .003)
    strip(e, .045, .300, -.045, Z - .012); strip(e, -.034, -.120, -.045, Z - .012, False)
    with e.levels(3): e.beam((-.55, 0, Z - .035), (.05, 0, Z - .035), .065, .13, 'steel'); e.beam((.05, 0, Z - .012), (.715, 0, Z), .075, .085, 'steel', .035, .035)
    with h.levels(3):
        h.beam((-.92, 0, .02), K, .055, .05, 'paint'); h.beam((-.02, 0, Z - .28), (-.02, 0, Z - .06), .09, .17, 'paint', .06, .06)
        for s in (-1, 1): h.beam(K, (.33, s * .35, .015), .045, .04, 'paint')
    g.place('muzzle', (.715, 0, Z), parent='gun')
    strip_chest(h, -.10, .42, 6); M = at(-.62, .78, 0, rz=-14); h.box(-.20, .20, -.10, .10, 0, .175, 'paint2', .008, M); h.box(-.205, .205, -.105, .105, .135, .142, 'steel', 0, M); h.sweep([M @ V(p) for p in ((-.07, 0, .175), (-.055, 0, .20), (.055, 0, .20), (.07, 0, .175))], .007, 'leather', 4)
    for s, a in ((-.02, 12), (.10, -20)): h.box(-.17, .17, -.024, .024, 0, .006, 'steel', 0, at(.05 + s, -.45 + s, .0, rz=a))                                                                             # empty strips on the ground
    crew(g, (-.98, .0, 0), (-.30, .72, -80), (-1.7, -.75, 0), (-2.6, .9, 0), clips=('HmgFire', 'HmgFeed', 'Hug', 'Observe'))
    return g.build()


def vickers():
    """Vickers .303 inch Mk I on the tripod Mk IV: 1.12 m long, barrel 0.71 m, 13.6 kg without water, tripod 18 to 23 kg, belts of 250 (English Wikipedia; the parts by eye off the Imperial War Museum's pictures on Commons).
    A ribbed water jacket, two handles, a belt of cloth in from the right and out on the left (Wikipedia); a hose from the jacket's front end to a petrol tin in which the steam turns to water again."""
    g = Model('BritishHmg', stuffs(mats.BRITISH), crew=4); Z = .52; h = g.part('hull'); K = V((0, 0, Z - .235))
    # Tripod: a drum on a post (the crosshead turns in it), a pair of toothed discs for each leg, the long leg to the rear
    h.lathe([(0, .030), (.02, .042), (.11, .042), (.13, .036)], 12, 'paint', at(0, 0, Z - .295, ry=-90)); h.lathe([(0, .055), (.018, .055)], 14, 'paint', at(0, 0, Z - .165, ry=-90))
    for s in (-1, 1):
        d = V((.36, s * .34, .03)) - K; o = K + V((.030, s * .040, -.01)); a = V((-d.y, d.x, 0)).normalized()
        h.tube(o - a * .032, o + a * .032, .036, 'steel', n=10); h.turned(o, (.36, s * .34, .035), [(0, .022), (.12, .026), (.14, .019), (1, .017)], 'paint', 7); h.lathe([(0, .046), (.014, .046), (.030, .020)], 9, 'paint', at(.36, s * .34, 0, ry=-90))
    h.tube(K + V((-.045, -.034, -.01)), K + V((-.045, .034, -.01)), .036, 'steel', n=10); h.turned(K + V((-.045, 0, -.01)), (-.78, 0, .035), [(0, .022), (.10, .026), (.12, .019), (1, .017)], 'paint', 7); h.lathe([(0, .046), (.014, .046), (.030, .020)], 9, 'paint', at(-.78, 0, 0, ry=-90))
    for s in (-1, 1): h.prism([(-.045, Z - .150), (.045, Z - .150), (.030, Z - .045), (-.030, Z - .045)], s * .046, s * .056, 'paint'); h.beam((-.03, s * .032, Z - .150), (-.27, s * .026, Z - .185), .012, .034, 'paint')
    h.tube((0, -.066, Z - .060), (0, .066, Z - .060), .013, 'steel', n=8); h.tube((-.27, -.045, Z - .185), (-.27, .045, Z - .185), .018, 'steel', n=8)
    h.tube((-.27, 0, Z - .245), (-.27, 0, Z - .08), .013, 'steel', n=7); h.lathe([(0, .068), (.018, .068)], 16, 'steel', at(-.27, 0, Z - .250, ry=-90)); h.lathe([(-.002, .050), (.020, .050)], 12, 'shade', at(-.27, 0, Z - .250, ry=-90))        # elevating wheel, lying
    e = g.part('gun', (0, 0, Z), 'hull', arc=[-12, 20])
    e.box(-.38, .055, -.034, .034, Z - .080, Z + .042, 'steel', .005); e.box(-.36, -.03, -.030, .030, Z + .042, Z + .052, 'steel', .003); e.box(-.085, .035, -.052, .052, Z + .000, Z + .046, 'steel', .006); e.box(-.38, .05, -.038, .038, Z - .030, Z - .018, 'steel')
    n = 20; R = .051                                            # the ribs of the jacket
    with e.levels(0): e.prism([((R if i % 2 else R - .0065) * cos(i * pi / n), Z + (R if i % 2 else R - .0065) * sin(i * pi / n)) for i in range(2 * n)], .105, .555, 'paint', 'x')
    with e.levels(1, 2): e.lathe([(.105, R - .002), (.555, R - .002)], 10, 'paint', at(0, 0, Z))
    e.lathe([(.055, .046), (.060, .052), (.108, .052)], 14, 'paint', at(0, 0, Z)); e.lathe([(.550, .052), (.615, .052), (.622, .046), (.626, .024), (.650, .022)], 14, 'paint', at(0, 0, Z)); e.lathe([(.650, .022), (.660, .036), (.725, .036), (.745, .028), (.746, .012)], 12, 'steel', at(0, 0, Z))
    e.lathe([(0, .016), (.022, .016)], 8, 'steel', at(.150, 0, Z + .048, ry=-90)); e.tube((.590, 0, Z - .045), (.590, .02, Z - .085), .010, 'steel', n=6); e.box(.584, .592, -.004, .004, Z + .05, Z + .078, 'steel'); e.box(.572, .604, -.012, .012, Z + .048, Z + .056, 'steel')
    for s in (-1, 1): e.beam((-.38, s * .026, Z + .030), (-.450, s * .042, Z + .030), .012, .018, 'steel'); e.beam((-.38, s * .026, Z - .065), (-.450, s * .042, Z - .065), .012, .018, 'steel'); e.turned((-.450, s * .042, Z - .078), (-.450, s * .042, Z + .045), [(0, .013), (.3, .0165), (.7, .0165), (1, .013)], 'wood', 7)
    e.box(-.400, -.385, -.030, .030, Z - .045, Z + .015, 'steel'); e.box(-.405, -.398, -.010, .010, Z - .04, Z + .01, 'steel')
    e.beam((-.18, -.044, Z - .012), (-.25, -.050, Z + .055), .014, .022, 'steel'); e.lathe([(0, .012), (.03, .012)], 6, 'wood', look((-.25, -.050, Z + .055), (-.25, -1, Z + .055)))                       # crank handle on the right
    e.box(-.315, -.305, -.016, .016, Z + .050, Z + .145, 'steel'); e.box(-.320, -.300, -.020, .020, Z + .095, Z + .110, 'steel')                                                                              # the sight leaf, up
    with e.levels(3): e.box(-.45, .055, -.040, .040, Z - .08, Z + .05, 'steel'); e.beam((.055, 0, Z), (.74, 0, Z), .10, .10, 'paint', .085, .085)
    with h.levels(3):
        h.beam((-.80, 0, .02), K, .05, .05, 'paint')
        for s in (-1, 1): h.beam(K, (.38, s * .36, .015), .05, .04, 'paint')
    with h.levels(2, 3): h.beam((0, 0, Z - .29), (0, 0, Z - .06), .09, .10, 'paint')
    g.place('muzzle', (.746, 0, Z), parent='gun')
    belt_chest(h, -.03, -.40, 174, l=.27, w=.13, t=.20); belt(h, [(-.03, -.055, Z + .020), (-.03, -.13, Z + .012), (-.03, -.24, Z - .06), (-.03, -.35, .31), (-.03, -.385, .185)], w=.050)
    h.sheet([(-.03 + q * .024, y, z) for y, z in ((.053, Z + .018), (.085, Z + .005), (.105, Z - .06), (.115, Z - .20), (.125, .10), (.15, .02), (.21, .012), (.24, .03), (.19, .036), (.16, .05), (.22, .055)) for q in (-1, 1)], [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(10)], .004, 'beltcloth')           # the empty belt falls in folds
    M = at(.66, .40, 0, rz=24)                                  # two-gallon petrol tin
    h.box(-.115, .115, -.080, .080, 0, .270, 'paint2', .012, M); h.lathe([(0, .022), (.03, .022)], 8, 'brass', M @ at(-.065, 0, .27, ry=-90)); h.sweep([M @ V(p) for p in ((.0, 0, .27), (.01, 0, .305), (.07, 0, .305), (.08, 0, .27))], .007, 'paint2', 4)
    h.prism([(-.08, .05), (.08, .05), (.08, .22), (-.08, .22)], -.084, -.080, 'paint2', M=M)
    h.sweep([(.590, .02, Z - .085), (.598, .045, .33), (.592, .095, .20), (.565, .160, .085), (.525, .225, .035), (.490, .285, .055), (.490, .325, .14), (.515, .350, .25), (.555, .364, .315), (.590, .370, .32), (.600, .373, .285)], .011, 'rubber', 5)
    crew(g, (-.80, .0, 0), (.02, -.74, 80), (-1.5, .75, 0), (-2.4, -.9, 0), clips=('HmgFire', 'HmgFeed', 'Hug', 'Observe'))
    return g.build()


def breda37():
    """Breda Mod. 37, 8 mm: 1.27 m long, 19.4 kg, tripod 18.8 kg, trays of 20 from the left (English Wikipedia); the parts of the gun measured on the plate of the German handbook D 50/2, No. 259 (i), 380 pixels a metre, the tripod by eye off
    the guns in Athens and Batey ha-Osef (Commons). A square box of a receiver, a thick bare barrel with a sleeve at the muzzle; the spent cases go back into the tray, which comes out on the right."""
    g = Model('ItalianHmg', stuffs(mats.ITALIAN), crew=4); Z = .54; h = g.part('hull'); K = V((.02, 0, Z - .215))
    h.lathe([(0, .030), (.02, .044), (.055, .044), (.060, .095), (.078, .095), (.080, .060)], 14, 'paint', at(0, 0, Z - .245, ry=-90)); h.box(-.17, .13, -.048, .048, Z - .165, Z - .135, 'paint', .006)            # traversing plate, the bed on it
    h.prism([(-.17, Z - .14), (-.02, Z - .14), (-.02, Z - .115), (-.15, Z - .115)], .072, .084, 'paint'); h.sweep([(-.155, -.13, Z - .175), (-.185, -.07, Z - .175), (-.195, 0, Z - .175), (-.185, .07, Z - .175), (-.155, .13, Z - .175)], .010, 'steel', 5)      # the arc its aim swings along
    for s in (-1, 1): h.prism([(.045, Z - .14), (.125, Z - .14), (.110, Z - .055), (.075, Z - .055)], s * .040, s * .050, 'paint')
    h.tube((.092, -.060, Z - .070), (.092, .060, Z - .070), .012, 'steel', n=8); h.tube((-.135, 0, Z - .20), (-.135, 0, Z - .07), .015, 'steel', n=8); h.lathe([(0, .042), (.022, .042)], 12, 'steel', at(-.135, 0, Z - .205, ry=-90)); h.tube((-.09, .05, Z - .15), (-.09, .115, Z - .15), .011, 'steel', n=6)
    R = V((-.66, 0, .075))
    h.tube(K + V((-.02, -.055, -.01)), K + V((-.02, .055, -.01)), .030, 'paint', n=10); h.turned(K + V((-.02, 0, -.01)), R, [(0, .021), (.45, .021), (.46, .027), (.52, .027), (.53, .019), (1, .019)], 'paint', 8)
    h.hexa([(-.80, -.050, .0), (-.64, -.035, .0), (-.64, .035, .0), (-.80, .050, .0)], [(-.73, -.030, .10), (-.64, -.028, .115), (-.64, .028, .115), (-.73, .030, .10)], 'paint', .008)                                     # the shoe of the rear leg
    for s in (-1, 1):
        o, f = K + V((.03, s * .050, -.01)), V((.24, s * .34, .035))
        h.turned(o, f, [(0, .027), (.10, .027), (.12, .019), (.70, .019), (.71, .025), (.78, .025), (.79, .016), (1, .016)], 'paint', 7); h.lathe([(0, .044), (.014, .044), (.034, .020)], 10, 'paint', at(f.x, f.y, 0, ry=-90)); h.turned(o + (f - o) * .74, K.lerp(R, .70) + V((0, s * .018, 0)), [(0, .007), (1, .007)], 'steel', 5)
    e = g.part('gun', (.092, 0, Z), 'hull', arc=[-10, 20])
    e.box(-.400, .115, -.038, .038, Z - .066, Z + .030, 'steel', .005); e.box(-.330, .105, -.028, .028, Z + .030, Z + .042, 'steel', .004); e.box(-.06, .06, -.052, .052, Z - .022, Z + .036, 'steel', .005); e.box(-.36, -.08, -.043, .043, Z - .040, Z - .018, 'steel')     # receiver, cover, feedway
    e.beam((-.10, 0, Z - .095), (.10, 0, Z - .085), .060, .040, 'steel')
    e.lathe([(.115, .026), (.145, .026), (.146, .0185), (.385, .0175), (.386, .026), (.430, .026), (.431, .0165), (.760, .0145), (.762, .0195), (.830, .0195)], 12, 'steel', at(0, 0, Z)); e.lathe([(.115, .013), (.330, .013), (.331, .019), (.440, .019), (.441, .012), (.455, .012)], 9, 'steel', at(0, 0, Z - .042))
    e.box(.592, .612, -.012, .012, Z + .010, Z + .028, 'steel'); e.box(.598, .606, -.005, .005, Z + .025, Z + .062, 'steel'); e.box(-.345, -.325, -.018, .018, Z + .040, Z + .060, 'steel'); e.box(-.340, -.334, -.015, .015, Z + .055, Z + .098, 'steel')
    for s in (-1, 1):
        for z in (.022, -.060): e.beam((-.400, s * .024, Z + z), (-.448, s * .040, Z + z), .014, .012, 'steel')
        e.turned((-.448, s * .040, Z - .074), (-.448, s * .040, Z + .036), [(0, .011), (.25, .0145), (.75, .0145), (1, .011)], 'wood', 7)
    e.box(-.418, -.402, -.014, .014, Z - .035, Z + .005, 'steel'); e.beam((-.20, -.043, Z - .010), (-.20, -.085, Z - .010), .016, .016, 'steel')
    strip(e, .052, .285, .010, Z - .006, step=.0152, tray='steel'); strip(e, -.052, -.115, .010, Z - .006, step=.0152, tray='steel')
    with e.levels(3): e.box(-.45, .115, -.042, .042, Z - .07, Z + .035, 'steel'); e.beam((.115, 0, Z - .012), (.83, 0, Z), .060, .085, 'steel', .038, .038)
    with h.levels(2, 3): h.beam((-.01, 0, Z - .25), (0, 0, Z - .06), .10, .14, 'paint', .08, .14)
    with h.levels(3):
        h.beam((-.80, 0, .03), K, .055, .05, 'paint')
        for s in (-1, 1): h.beam(K, (.26, s * .36, .015), .045, .04, 'paint')
    g.place('muzzle', (.830, 0, Z), parent='gun')
    strip_chest(h, .02, .44, 5, 'wood', l=.36, w=.19, t=.16, full=5); M = at(-.52, .76, 0, rz=-20); h.box(-.18, .18, -.095, .095, 0, .16, 'wood', .006, M); h.box(-.184, .184, -.099, .099, .118, .128, 'steel', 0, M)
    for q in (-.12, .12): h.box(q - .010, q + .010, -.099, .099, 0, .164, 'steel', 0, M)
    for x, y, a in ((.06, -.40, 14), (.16, -.46, -24)): h.box(-.15, .15, -.035, .035, 0, .010, 'steel', 0, at(x, y, 0, rz=a))                                                                             # trays that have been through
    crew(g, (-.86, .0, 0), (-.22, .72, -80), (-1.6, -.75, 0), (-2.5, .9, 0), clips=('HmgFire', 'HmgFeed', 'Hug', 'Observe'))
    return g.build()


def fiat(name='ItalianHmgFiat', water=False):
    """Fiat Mod. 14/35, 8 mm: 1.265 m long, barrel 0.65 m (English Wikipedia, after the infantry inspectorate); the parts measured on the plate of the German handbook D 50/2, No. 255 (i), 384 pixels a metre; tripod after "FIAT M1935 machine gun at Athens War Museum"
    and "Fiat Revelli 14-35" (Commons). A thin barrel with a cone at its mouth out of a slotted jacket, a belt from the box at the left. water: the Mod. 14 it was made from, 1.18 m without its cone, measured on No. 200 (i), 394 pixels a metre; a thick water jacket right to the mouth and, at the left, a cage of fifty rounds, for the belt came with the 14/35."""
    g = Model(name, stuffs(mats.ITALIAN), crew=4); Z = .54; h = g.part('hull'); K = V((.0, 0, Z - .225))
    h.box(-.050, .050, -.055, .055, Z - .275, Z - .135, 'paint', .012); h.lathe([(0, .060), (.018, .060)], 12, 'paint', at(0, 0, Z - .150, ry=-90))                        # the block all legs hang from
    for s in (-1, 1):
        h.prism([(-.045, Z - .135), (.045, Z - .135), (.035, Z - .055), (-.035, Z - .055)], s * .046, s * .056, 'paint'); o, f = K + V((.025, s * .060, -.01)), V((.30, s * .33, .035)); h.tube(o - V((.03, 0, 0)), o + V((.03, 0, 0)), .030, 'steel', n=9)
        h.turned(o, f, [(0, .026), (.08, .026), (.10, .0225), (1, .0215)], 'paint', 8); h.lathe([(0, .046), (.012, .048), (.030, .022)], 10, 'paint', at(f.x, f.y, 0, ry=-90))
    r = V((-.72, 0, .035)); o = K + V((-.05, 0, -.01)); h.tube(o - V((0, .055, 0)), o + V((0, .055, 0)), .030, 'steel', n=9); h.turned(o, r, [(0, .026), (.08, .026), (.10, .0225), (1, .0215)], 'paint', 8); h.lathe([(0, .046), (.012, .048), (.030, .022)], 10, 'paint', at(r.x, 0, 0, ry=-90))
    h.sweep([(-.05, .035, Z - .27), (-.13, .035, Z - .25), (-.18, .035, Z - .19), (-.19, .035, Z - .11)], .010, 'steel', 5); h.tube((-.17, -.05, Z - .165), (-.17, .10, Z - .165), .012, 'steel', n=7); h.lathe([(0, .030), (.03, .030)], 9, 'steel', look((-.17, .09, Z - .165), (-.17, 1, Z - .165)))      # arc and wheel for the height
    h.beam((.0, .055, Z - .20), (.05, .125, Z - .17), .014, .018, 'steel'); h.tube((0, -.062, Z - .068), (0, .062, Z - .068), .012, 'steel', n=8)
    e = g.part('gun', (0, 0, Z), 'hull', arc=[-10, 20])
    e.box(-.235, .065, -.032, .032, Z - .095, Z + .032, 'steel', .005); e.box(-.200, .040, -.024, .024, Z + .032, Z + .044, 'steel', .004); e.box(-.415, -.235, -.026, .026, Z - .100, Z - .022, 'steel', .004); e.beam((-.235, 0, Z + .005), (-.330, 0, Z - .012), .020, .022, 'steel')
    for s in (-1, 1): e.turned((-.455, s * .036, Z - .104), (-.455, s * .036, Z + .018), [(0, .011), (.25, .0145), (.75, .0145), (1, .011)], 'wood', 7); e.beam((-.415, s * .020, Z - .085), (-.455, s * .036, Z - .085), .014, .012, 'steel'); e.beam((-.415, s * .020, Z - .030), (-.455, s * .036, Z - .005), .014, .012, 'steel')
    e.box(-.440, -.415, -.012, .012, Z - .075, Z - .035, 'steel'); e.box(-.245, -.225, -.016, .016, Z + .036, Z + .115, 'steel', .003)
    if water:
        e.lathe([(.060, .020), (.120, .020)], 9, 'steel', at(0, 0, Z)); e.lathe([(.112, .046), (.120, .052), (.715, .052), (.720, .046)], 16, 'paint', at(0, 0, Z)); e.lathe([(.716, .016), (.735, .016), (.820, .030), (.820, .024), (.740, .009)], 10, 'steel', at(0, 0, Z), caps=(1, 0)); m = .820
        for a in (.135, .690): e.lathe([(a, .055), (a + .018, .055)], 16, 'steel', at(0, 0, Z))
        e.lathe([(0, .012), (.028, .012)], 8, 'steel', at(.144, 0, Z + .050, ry=-90))
        for q in (.135, .165): e.tube((q, 0, Z - .048), (q, 0, Z - .088), .010, 'steel', n=6)                      # taps of the water, behind
        for y in (.040, .230): e.box(-.055, .055, y, y + .006, Z - .100, Z + .045, 'steel', .002)                  # the cage: ten rows of five
        for q in (-.050, .044): e.box(q, q + .006, .040, .236, Z - .100, Z - .092, 'steel'); e.box(q, q + .006, .040, .236, Z + .037, Z + .045, 'steel')
        with e.levels(0):
            for i in range(9):
                for j in range(5): e.lathe([(-.040, .0060), (.008, .0056), (.013, .0040), (.038, .0008)], 5, 'brass', at(0, .056 + .0205 * i, Z - .080 + .026 * j))
        with e.levels(1, 2): e.box(-.040, .030, .048, .228, Z - .088, Z + .032, 'brass')
    else:
        e.lathe([(.065, .032), (.085, .032), (.086, .0285), (.445, .0285), (.465, .024), (.466, .0135)], 14, 'paint', at(0, 0, Z)); e.lathe([(.460, .0135), (.680, .0125), (.684, .017), (.700, .017), (.790, .027), (.790, .021), (.705, .009)], 11, 'steel', at(0, 0, Z), caps=(1, 0)); m = .790
        with e.levels(0, 1):
            for x in (.130, .215, .300, .375):
                for a in (90, 210, 330): e.box(x, x + .052, -.0055, .0055, .0268, .0292, 'bore', M=at(0, 0, Z, rx=a - 90))                    # the slots of the jacket
        e.sweep([(.165, 0, Z + .028), (.170, 0, Z + .060), (.255, 0, Z + .066), (.262, 0, Z + .028)], .006, 'steel', 5)                       # carrying handle
        e.box(-.045, .062, .030, .095, Z - .110, Z - .020, 'steel', .005); e.box(-.030, .050, .094, .097, Z - .095, Z - .035, 'bore'); belt(e, [(.008, .070, Z - .060), (.008, .110, Z - .058), (.008, .165, Z - .085), (.008, .205, Z - .16), (.008, .225, .25)], w=.040)
    e.box(.700 if water else .440, .712 if water else .456, -.004, .004, Z + (.050 if water else .026), Z + (.080 if water else .062), 'steel')
    with e.levels(3): e.beam((-.45, 0, Z - .05), (.065, 0, Z - .03), .07, .12, 'steel'); e.beam((.065, 0, Z), (m, 0, Z), .10 if water else .062, .10 if water else .062, 'paint', .035, .035)
    with h.levels(2, 3): h.box(-.05, .05, -.055, .055, Z - .28, Z - .06, 'paint')
    with h.levels(3):
        h.beam((-.74, 0, .02), K, .05, .045, 'paint')
        for s in (-1, 1): h.beam(K, (.32, s * .35, .015), .045, .04, 'paint')
    g.place('muzzle', (m, 0, Z), parent='gun')
    if water:                                                   # its can and hose stand on the right
        h.lathe([(0, .07), (.02, .085), (.20, .085), (.23, .04)], 9, 'paint2', at(.50, -.34, 0, ry=-90)); h.sweep([(.165, 0, Z - .085), (.20, -.05, .36), (.28, -.13, .18), (.38, -.24, .08), (.45, -.31, .16), (.50, -.33, .22)], .010, 'rubber', 5)
        M = at(-.10, .46, 0, rz=6); h.box(-.20, .20, -.12, .12, 0, .19, 'wood', .006, M); h.box(-.18, .18, -.10, .10, .186, .192, 'shade', 0, M)
        for q in (-.135, -.045, .045, .135):
            for y in (-.052, .052): h.box(q - .036, q + .036, y - .040, y + .040, .12, .200, 'steel', .003, M); h.box(q - .028, q + .028, y - .034, y + .034, .199, .203, 'brass', 0, M)
    else: belt_chest(h, .008, .275, 4, l=.24, w=.15, t=.25)
    M = at(-.60, .80, 0, rz=-16); h.box(-.18, .18, -.10, .10, 0, .17, 'wood', .006, M); h.box(-.184, .184, -.104, .104, .125, .135, 'steel', 0, M)
    crew(g, (-.90, .0, 0), (-.24, .72, -80), (-1.6, -.75, 0), (-2.5, .9, 0), clips=('HmgFire', 'HmgFeed', 'Hug', 'Observe')); return g.build()


ALL = dict(hotchkiss=hotchkiss, vickers=vickers, breda37=breda37, fiat35=fiat, fiat14=lambda: fiat('ItalianHmgFiat14', True),
           spain=lambda: hotchkiss('SpanishHmg', (.335, .350, .295)))         # the same gun for 7 mm Mauser, made at Oviedo; the shade is by eye
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])
