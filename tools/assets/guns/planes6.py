"""The German air force of 1 January 1936 and the two years after it (data/oob/air_units_1936-01-01.tsv, air_raising_1936_1939.tsv), by a-axis with a-guns' tools: Do 23 (and the Do 11 it grew out of), He 45, He 70, Ar 65, He 50, the
Dornier Wal, Ju 86. Length and span from the tables of the English Wikipedia (read December 2026), forced on the shape at the end (air.exact); the Ju 86's are those of the Ju 86 D and E, 17.57 by 22.50, remembered (the table there is the
later Ju 86 R's), the military Wal's those of the table. Shapes after pictures on Commons: He 45 "Heinkel he 45 san diego air and space museum", He 50 "He 50 46168922" and "Heinkel He 50", Ar 65 "Arado Ar65", He 70 "Heinkel He 70" and the
drawing in L'Aerophile, April 1933 (all public domain); Do 23 "Dornier Do 23 on ground" and Ju 86 "Junkers Ju-86 K.svg" (CC BY-SA, only looked at: the drawing shows round engines, as in the Ju 86 E and G). The Wal from memory; its nose and the
nacelle after "Dornier Do J N25 Roald Amundsen". Colours: pale grey-green all over (RLM 63) as the He 51 and He 60 wore it, the Ju 86 in the patches of 1937 (61, 62, 63). No insignia of the regime on tails; a tail stays plain."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from air import *
from planes import spat, german_marks, windscreen, spotted, LIGHTBLUE
from planes2 import nacelle, glazed, exhausts, tailwheel, headrest
import check

RLM63 = (.585, .610, .555)
grey = lambda size=3: paints(RLM63, RLM63, size=size)


def crosses(h, hw, x, z, r):
    for s in (-1, 1): cross_(h, lambda o, m, k, s=s: body_mark(h, hw, o, m, k, s), (x, z), r, **body_form())


def chin(h, x0, x1, z, w, d):
    """A water cooler under the nose: a bag that opens to the front."""
    l = x1 - x0; loft(h, [(x0, z, w * .5, .1, d * .12), (x0 + l * .35, z, w, .1, d * .85, 3), (x1 - .04, z + .04, w * .95, .1, d, 3)], 'paint', 10); h.box(x1 - .035, x1 - .03, -w * .84, w * .84, z - d * .72, z - .04, 'soot')


def ar65():
    """Arado Ar 65 F, the first fighter: two wings on N-struts, a long nose over a water-cooled engine, wheels bare on a split axle, the small round fin."""
    g = Model('Ar65', grey(2.6)); h = g.part('hull'); Z = 1.80
    secs = [(-4.95, Z + .22, .05, .12, .16), (-3.6, Z + .16, .22, .32, .38), (-1.8, Z + .06, .38, .48, .54), (-.4, Z, .44, .54, .60), (1.1, Z - .02, .43, .48, .60), (2.3, Z - .04, .37, .38, .56, 2.6), (2.95, Z - .05, .32, .32, .46, 2.6), (3.0, Z - .06, .20, .20, .30)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    headrest(h, -1.35, Z + .44, .20, .24, 1.8); windscreen(h, -.50, Z + .52, .20, .27); exhausts(h, [1.1 + .24 * k for k in range(6)], .40, Z + .18); chin(h, .55, 1.55, Z - .56, .30, .34)
    up = Wing([(.0, 1.35, 1.65, Z + .98, .11), (3.9, 1.20, 1.60, Z + 1.08, .11), (5.05, .92, 1.15, Z + 1.11, .10), (5.6, .45, .45, Z + 1.12, .08)]); lo = Wing([(.12, .40, 1.40, Z - .54, .11), (3.5, .34, 1.38, Z - .42, .11), (4.55, .08, .98, Z - .38, .10), (5.0, -.28, .38, Z - .37, .08)]); up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, 3.35, (.45, -.55), (.80, .60, Z + .44))
    for s in (-1, 1):
        balken(h, up, .40, s * 4.2, .44); balken(h, lo, -.32, s * 3.7, .42, -1)
        for x0, x1 in ((1.35, 1.05), (.45, .95)): h.beam((x1, s * .88, .42), (x0, s * .34, Z - .52), .09, .045, 'paint2')
        h.tube((1.0, s * .90, .42), (1.0, 0, .62), .035, 'paint2', n=6); wheel_of(h, (1.0, s * 1.00, .40), .40, .15)
    crosses(h, hw, -2.8, Z + .10, .28)
    fin(h, [(-4.0, Z + .34), (-4.45, Z + .90), (-4.85, Z + 1.12), (-5.25, Z + 1.02), (-5.5, Z + .65), (-5.5, Z + .05), (-5.25, Z - .15), (-4.4, Z + .1)], .09, 'paint'); tailplane(h, 1.70, -4.0, 1.20, .82, Z + .28, struts=-.36); h.beam((-4.6, 0, Z - .1), (-4.85, 0, Z - .52), .05, .06, 'steel')
    propeller(g, (3.08, 0, Z - .05), 1.55, blades=2, spin=None, chord=.25, mat='wood'); stands(h, 1.0, 12); g.place('muzzle_mg', (1.8, .2, Z + .40)); g.place('seat_1', (-1.0, 0, Z))
    return exact(g, 8.40, 11.20).build('aircraft')


def he45():
    """Heinkel He 45 C, the long-range scout of 1936: two broad wings, a deep water cooler under the nose, two men close behind each other under the wing's rear edge."""
    g = Model('He45', grey()); h = g.part('hull'); Z = 1.95
    secs = [(-6.2, Z + .22, .05, .14, .18, 2.6), (-4.4, Z + .16, .24, .36, .42, 3), (-2.0, Z + .06, .44, .52, .58, 3), (.2, Z, .50, .58, .64, 3), (1.7, Z, .46, .54, .64, 2.8), (2.9, Z - .02, .40, .44, .60, 2.6), (3.45, Z - .04, .34, .34, .50, 2.6), (3.52, Z - .05, .20, .20, .30)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    for x in (-.55, -1.70): windscreen(h, x, Z + .54, .21, .26)
    h.lathe([(0, .42), (.07, .42)], 12, 'steel', at(-2.15, 0, Z + .54, ry=-90)); h.tube((-2.25, 0, Z + .72), (-3.05, 0, Z + .98), .022, 'steel', n=5); exhausts(h, [1.55 + .26 * k for k in range(6)], .42, Z + .18); chin(h, 1.2, 3.1, Z - .54, .36, .46)
    up = Wing([(.0, 1.55, 1.95, Z + 1.22, .11), (4.2, 1.35, 1.95, Z + 1.32, .11), (5.25, 1.05, 1.45, Z + 1.35, .10), (5.75, .55, .60, Z + 1.36, .08)]); lo = Wing([(.15, .35, 1.75, Z - .60, .11), (3.7, .25, 1.75, Z - .44, .11), (4.6, -.02, 1.25, Z - .40, .10), (5.05, -.45, .50, Z - .38, .08)]); up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, 3.6, (.35, -.85), (.95, .68, Z + .48), cross=False)
    for s in (-1, 1):
        balken(h, up, .40, s * 4.45, .52); balken(h, lo, -.55, s * 3.9, .48, -1)
        for x0, x1 in ((1.75, 1.35), (.35, 1.25)): h.beam((x1, s * .95, .48), (x0, s * .40, Z - .56), .10, .05, 'paint2')
        h.beam((1.32, s * 1.02, .50), (1.25, s * 1.0, lo.top(.3, 1.0, -1) + .25), .12, .10, 'paint2'); h.tube((1.3, s * .98, .46), (1.3, 0, .72), .035, 'paint2', n=6); wheel_of(h, (1.3, s * 1.10, .46), .46, .17)
    crosses(h, hw, -3.3, Z + .12, .32)
    fin(h, [(-4.9, Z + .38), (-5.45, Z + 1.10), (-5.95, Z + 1.36), (-6.5, Z + 1.25), (-6.85, Z + .80), (-6.85, Z + .02), (-6.55, Z - .16), (-5.4, Z + .1)], .10, 'paint'); tailplane(h, 2.05, -4.9, 1.5, 1.05, Z + .32, struts=-.42); h.beam((-5.6, 0, Z - .1), (-5.9, 0, Z - .56), .06, .07, 'steel')
    propeller(g, (3.60, 0, Z - .04), 1.65, blades=2, spin=None, chord=.26, mat='wood'); stands(h, 1.3, 12); g.place('seat_1', (-.95, 0, Z)); g.place('seat_2', (-2.1, 0, Z), (-1, 0, 0)); g.place('muzzle_mg', (-3.05, 0, Z + .98), (-1, 0, .3))
    return exact(g, 10.60, 11.50).build('aircraft')


def he50():
    """Heinkel He 50 A, the first dive bomber: bare cylinders, a fat body, two bays of struts and wires, stout legs braced to the wing, one great bomb below."""
    g = Model('He50', grey()); h = g.part('hull'); Z = 1.98
    secs = [(-6.0, Z + .24, .05, .14, .18), (-4.2, Z + .18, .26, .38, .44), (-2.0, Z + .08, .46, .56, .62), (.2, Z, .54, .62, .68), (1.6, Z, .52, .56, .62), (2.15, Z, .46, .46, .48)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    for k in range(9): a = tau * k / 9 + .2; h.beam((2.42, cos(a) * .26, Z + sin(a) * .26), (2.42, cos(a) * .66, Z + sin(a) * .66), .17, .14, 'engine'); h.beam((2.36, cos(a) * .52, Z + sin(a) * .52), (1.98, cos(a) * .52, Z + sin(a) * .52), .05, .05, 'soot')
    h.lathe([(2.1, .46), (2.46, .28), (2.58, .14), (2.60, 0)], 12, 'steel', at(0, 0, Z), caps=(0, 0)); windscreen(h, -.50, Z + .60, .22, .28); windscreen(h, -1.75, Z + .58, .20, .20); headrest(h, -2.2, Z + .48, .20, .22, 1.6)
    up = Wing([(.0, 1.65, 1.85, Z + 1.14, .11), (4.0, 1.35, 1.80, Z + 1.28, .11), (5.0, 1.02, 1.35, Z + 1.32, .10), (5.5, .55, .55, Z + 1.33, .08)]); lo = Wing([(.15, .60, 1.75, Z - .56, .11), (3.9, .35, 1.70, Z - .36, .11), (4.75, .06, 1.25, Z - .32, .10), (5.2, -.40, .50, Z - .30, .08)]); up.both(h, 'paint'); lo.both(h, 'paint')
    biplane(h, up, lo, 3.9, (.45, -.70), (1.05, .70, Z + .52), inner=1.75)
    for s in (-1, 1):
        balken(h, up, .50, s * 4.3, .50); balken(h, lo, -.35, s * 4.1, .48, -1)
        for x0, x1 in ((1.75, 1.45), (.25, 1.30)): h.beam((x1, s * .95, .50), (x0, s * .44, Z - .56), .10, .05, 'paint2')
        h.beam((1.42, s * 1.02, .52), (1.30, s * 1.12, Z - .30), .13, .12, 'paint'); wheel_of(h, (1.4, s * 1.14, .46), .46, .17)
    crosses(h, hw, -3.2, Z + .14, .32); h.lathe([(-1.10, .02), (-.85, .16), (-.1, .23), (.5, .21), (.85, .05), (.88, 0)], 12, 'paint2', at(.15, 0, Z - .92)); [h.beam((-.75, 0, Z - .92), (-.95, cos(a) * .26, Z - .92 + sin(a) * .26), .02, .16, 'paint2', up=(1, 0, 0)) for a in (.8, 2.35, 3.95, 5.5)]
    fin(h, [(-4.7, Z + .40), (-5.15, Z + 1.05), (-5.6, Z + 1.32), (-6.1, Z + 1.22), (-6.4, Z + .80), (-6.4, Z + .05), (-6.1, Z - .15), (-5.1, Z + .12)], .10, 'paint'); tailplane(h, 1.95, -4.7, 1.4, 1.0, Z + .36, struts=-.42); h.beam((-5.3, 0, Z - .1), (-5.6, 0, Z - .56), .06, .07, 'steel')
    propeller(g, (2.66, 0, Z), 1.55, blades=3, spin=None, chord=.23); stands(h, 1.35, 12); g.place('seat_1', (-.95, 0, Z)); g.place('muzzle_mg', (1.7, .2, Z + .52)); g.place('bomb', (.15, 0, Z - .92))
    return exact(g, 9.60, 11.00).build('aircraft')


def he70():
    """Heinkel He 70 F, the fast scout: a drawn-out body without a step, oval wings that dip and rise again, one engine in a pointed nose; a gunner in an open place behind the glass."""
    g = Model('He70', paints((.375, .420, .315), LIGHTBLUE, line=1.35, size=3.0, wave=[((.330, .265, .235), .36), ((.560, .585, .535), .34)])); h = g.part('hull'); Z = 1.85
    secs = [(-7.6, Z + .42, .05, .10, .12), (-6.0, Z + .36, .18, .28, .30), (-4.0, Z + .24, .32, .42, .46), (-2.0, Z + .10, .46, .56, .60), (.2, Z + .02, .53, .68, .72), (1.8, Z, .52, .66, .68), (3.0, Z - .02, .45, .52, .54), (3.75, Z - .04, .30, .32, .34)]; loft(h, secs, 'paint', 18); hw = half_width(secs)
    can = [(-1.35, Z + .58, .14, .06, .1), (-.6, Z + .60, .30, .26, .1), (.6, Z + .62, .32, .32, .1, 2.6), (1.15, Z + .60, .30, .28, .1, 2.6), (1.75, Z + .54, .20, .05, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (-.4, .2, .65, 1.15), .018); h.lathe([(0, .38), (.06, .38)], 12, 'steel', at(-1.7, 0, Z + .60, ry=-90)); h.tube((-1.8, 0, Z + .72), (-2.6, 0, Z + .92), .022, 'steel', n=5)
    w = Wing([(.45, 1.30, 3.25, Z - .40, .16), (1.7, 1.22, 3.10, Z - .56, .155), (3.4, 1.02, 2.70, Z - .42, .14), (5.0, .68, 2.05, Z - .20, .12), (6.3, .22, 1.35, Z + .0, .10), (7.05, -.18, .75, Z + .11, .09), (7.4, -.55, .20, Z + .16, .08)]); w.draw(h, 'paint'); spotted(h, w, -.10, 5.0, .52); crosses(h, hw, -3.6, Z + .22, .30)
    exhausts(h, [1.75 + .24 * k for k in range(6)], .46, Z + .20); chin(h, .85, 1.75, Z - .66, .26, .30)
    for s in (-1, 1):
        for x in (-.55, -1.05, -2.2): h.box(x - .17, x + .17, s * hw(x, Z + .28) * .995, s * (hw(x, Z + .28) + .012), Z + .16, Z + .42, 'canopy')
        gear(g, s * 1.35, (.15, Z - .68), (.10, -.76), .42, .18, out=82, slide=.0)
    fin(h, [(-5.9, Z + .58), (-6.35, Z + 1.35), (-6.75, Z + 1.65), (-7.25, Z + 1.62), (-7.6, Z + 1.2), (-7.65, Z + .50), (-6.6, Z + .42)], .11, 'paint'); tailplane(h, 2.05, -6.0, 1.65, .95, Z + .50); tailwheel(h, -6.7, Z + .2, Z - .22, .13)
    propeller(g, (3.80, 0, Z - .04), 1.60, blades=2, spin=(.62, .30), chord=.26, hub='paint'); stands(h, .30, 10); g.place('seat_1', (.7, 0, Z)); g.place('seat_2', (-1.7, 0, Z), (-1, 0, 0)); g.place('muzzle_mg', (-2.6, 0, Z + .92), (-1, 0, .3))
    return exact(g, 11.70, 14.80).build('aircraft')


def do23(name='Do23', spats=True):
    """Dornier Do 23 G, the bomber of 1935 and 1936: a deep narrow body with flat sides, thick shoulder wings with cut, oval ends, two water-cooled engines on top of their front edge, great trousers; open gunners in the nose and on the back."""
    g = Model(name, grey(4)); h = g.part('hull'); Z = 2.45
    secs = [(-10.6, Z + .50, .06, .24, .34, 3), (-8.0, Z + .36, .34, .50, .64, 4), (-4.5, Z + .16, .60, .74, .92, 5), (-1.0, Z + .04, .72, .86, 1.04, 5), (3.6, Z, .72, .86, 1.04, 5), (5.4, Z - .02, .68, .72, .98, 4), (6.6, Z - .06, .50, .50, .78, 3), (7.1, Z - .10, .22, .22, .36)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    for x, zz in ((5.95, .66), (-4.4, .88)): h.lathe([(0, .46), (.14, .46)], 12, 'steel', at(x, 0, Z + zz, ry=-90)); h.tube((x, 0, Z + zz + .25), (x + (.9 if x > 0 else -.9), 0, Z + zz + .42), .024, 'steel', n=5)
    can = [(2.9, Z + .84, .40, .06, .1), (3.3, Z + .84, .52, .42, .1, 3), (3.9, Z + .82, .52, .40, .1, 3), (4.5, Z + .76, .40, .06, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (3.3, 3.6, 3.9), .022)
    loft(h, [(5.6, Z - .60, .30, .1, .10), (6.1, Z - .56, .44, .2, .36), (6.8, Z - .40, .34, .2, .26), (7.08, Z - .30, .12, .1, .10)], 'canopy', 10, smooth=False); h.box(-3.6, -2.8, -.30, .30, Z - 1.10, Z - .95, 'soot')
    w = Wing([(.60, 2.55, 5.25, Z + .52, .17), (3.6, 2.50, 5.15, Z + .60, .165), (7.0, 2.00, 4.55, Z + .74, .15), (9.8, 1.35, 3.55, Z + .86, .13), (11.6, .65, 2.40, Z + .94, .11), (12.5, -.10, 1.10, Z + .98, .09), (12.8, -.60, .30, Z + 1.0, .08)]); w.draw(h, 'paint'); spotted(h, w, .10, 9.3, .92); crosses(h, hw, -6.0, Z + .24, .44)
    for s in (-1, 1):
        y = s * 2.95; N = Z + .98
        with h.at(Matrix.Translation((0, y, 0))):
            loft(h, [(-1.2, N, .10, .16, .10), (.2, N + .06, .34, .40, .30), (2.2, N + .04, .42, .44, .50, 2.6), (3.7, N + .02, .40, .40, .50, 2.6), (4.35, N, .27, .27, .34)], 'paint', 14); loft(h, [(2.2, N - .46, .18, .1, .08), (2.8, N - .46, .38, .1, .44, 3), (3.75, N - .40, .36, .1, .42, 3)], 'paint', 10); h.box(3.755, 3.76, -.30, .30, N - .74, N - .42, 'soot')
            for k in range(6): h.beam((2.4 + .24 * k, .40, N + .20), (2.3 + .24 * k, .50, N + .19), .07, .06, 'soot'); h.beam((2.4 + .24 * k, -.40, N + .20), (2.3 + .24 * k, -.50, N + .19), .07, .06, 'soot')
        pod(h, 4.35, y, N, .46, 2.4, 5.2); propeller(g, (4.42, y, N), 1.65, blades=4, spin=(.34, .24), name=f'screw_{1 if s > 0 else 2}', chord=.24, mat='wood', hub='paint', phase=20 if s > 0 else 60)
        h.beam((1.7, s * 2.75, 1.0), (1.4, s * 2.75, w.top(1.4, 2.75, -1)), .16, .50, 'paint', .16, .62) if spats else h.beam((1.7, s * 2.7, .6), (1.5, s * 2.75, w.top(1.4, 2.75, -1)), .16, .24, 'paint2')
        h.beam((1.5, s * 2.7, .85), (1.2, s * .66, Z - .70), .15, .08, 'paint2'); h.beam((1.2, s * 2.7, .85), (-.6, s * .66, Z - .70), .10, .06, 'paint2')
        if spats:
            with h.at(Matrix.Translation((1.75, s * 2.75, 0))): loft(h, [(-1.15, .80, .04, .06, .08), (-.55, .72, .20, .40, .36), (.10, .70, .28, .56, .40), (.62, .66, .22, .42, .34), (.88, .62, .06, .12, .14)], 'paint', 12)
        wheel_of(h, (1.80, s * 2.75, .56), .56, .26)
    fin(h, [(-8.6, Z + .80), (-9.2, Z + 2.05), (-9.8, Z + 2.55), (-10.6, Z + 2.55), (-11.2, Z + 2.0), (-11.35, Z + .7), (-11.1, Z + .15), (-9.6, Z + .5)], .16, 'paint'); tailplane(h, 3.6, -8.8, 2.3, 1.7, Z + .78, struts=-.60)
    h.beam((-9.6, 0, Z), (-9.9, 0, Z - .55), .08, .08, 'paint2'); wheel_of(h, (-9.95, 0, Z - .62), .24, .14); stands(h, 1.9, 8)
    g.place('seat_1', (3.6, .25, Z + .2)); g.place('muzzle_mg', (6.8, 0, Z + 1.05)); g.place('muzzle_mg_2', (-5.3, 0, Z + 1.28), (-1, 0, .3)); g.place('bomb', (0, 0, Z - 1.0))
    return exact(g, 18.80, 25.60).build('aircraft')


def ju86():
    """Junkers Ju 86 E and G, the bomber of 1937: a round tapering body, wings that narrow to the tip with a second small wing hung behind them, round engines, twin fins, a turret for the bomb-aimer in the nose and a pot let down below."""
    g = Model('Ju86', paints((.375, .420, .315), LIGHTBLUE, line=1.95, size=3.8, wave=[((.330, .265, .235), .36), ((.560, .585, .535), .34)])); h = g.part('hull'); Z = 2.30
    secs = [(-10.4, Z + .62, .10, .16, .18), (-8.6, Z + .52, .30, .38, .40), (-5.2, Z + .28, .50, .62, .68), (-2.0, Z + .10, .64, .80, .86), (1.8, Z, .66, .88, .92), (4.4, Z - .04, .62, .72, .86), (5.6, Z - .10, .50, .50, .68)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    glazed(h, [(5.58, Z - .10, .49, .49, .67), (6.0, Z - .14, .46, .44, .58), (6.5, Z - .10, .38, .40, .34), (6.85, Z - .08, .16, .18, .16)], (5.65, 6.0, 6.45), 12); h.tube((6.8, 0, Z - .05), (7.4, 0, Z - .02), .022, 'steel', n=5)
    can = [(2.6, Z + .78, .36, .06, .1), (3.2, Z + .76, .50, .42, .1, 2.8), (4.2, Z + .66, .48, .42, .1, 2.8), (5.1, Z + .48, .34, .06, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (3.0, 3.5, 4.0, 4.4), .022)
    top = [(-3.3, Z + .84, .18, .06, .1), (-2.6, Z + .86, .36, .30, .1), (-2.1, Z + .86, .36, .30, .1), (-1.6, Z + .86, .24, .06, .1)]; loft(h, top, 'canopy', 10, smooth=False); hoops(h, top, (-2.6, -2.1), .018); h.tube((-2.8, 0, Z + 1.05), (-3.7, 0, Z + 1.25), .022, 'steel', n=5)
    h.lathe([(0, .42), (.70, .40), (.85, .24), (.86, 0)], 12, 'paint2', at(-2.2, 0, Z - .78, ry=90)); h.tube((-2.5, 0, Z - 1.40), (-3.4, 0, Z - 1.52), .022, 'steel', n=5); h.beam((.6, 0, Z + .85), (.5, 0, Z + 1.45), .05, .03, 'wood')
    w = Wing([(.55, 1.95, 4.55, Z - .56, .17), (2.9, 1.70, 4.05, Z - .38, .16), (7.0, .98, 2.75, Z + .02, .14), (10.2, .42, 1.75, Z + .34, .12), (11.1, .10, 1.20, Z + .43, .10), (11.25, -.10, .80, Z + .45, .08)]); w.draw(h, 'paint'); spotted(h, w, .0, 8.0, .74); crosses(h, hw, -5.4, Z + .30, .40)
    for s in (-1, 1):
        Wing([(.7, -2.75, .72, Z - .70, .14), (6.5, -1.78, .52, Z - .10, .14), (10.9, -1.18, .36, Z + .34, .14)]).draw(h, 'paint', (s,)); y = s * 2.95; nacelle(g, h, s, y, 3.45, Z - .28, .64, 1.10, 4.0, 1.62, spin=(.20, .13)); gear(g, y, (1.55, Z - .55), (.08, -1.20), .50, .26, out=84, slide=.0)
        F = Matrix.Translation((0, s * 3.30, 0)); fin(h, [(-9.3, Z + .30), (-9.55, Z + 1.85), (-9.9, Z + 2.05), (-10.6, Z + 2.02), (-10.9, Z + 1.7), (-10.95, Z + .55), (-10.5, Z + .18)], .11, 'paint', F)
    tailplane(h, 3.35, -8.9, 1.80, 1.55, Z + .98); h.beam((-9.3, 0, Z + .3), (-9.5, 0, Z - .12), .07, .07, 'paint2'); wheel_of(h, (-9.55, 0, Z - .18), .22, .13); stands(h, 1.6, 9)
    g.place('seat_1', (3.9, .25, Z + .1)); g.place('muzzle_mg', (7.4, 0, Z - .02)); g.place('muzzle_mg_2', (-3.7, 0, Z + 1.25), (-1, 0, .3)); g.place('bomb', (0, 0, Z - 1.0))
    return exact(g, 17.57, 22.50).build('aircraft')


def wal():
    """The Dornier Wal of the coastal squadrons: a broad boat with stumps at its sides, over it on struts a wing like a board, and on that two engines back to back; open places in the bow and behind."""
    g = Model('DoWal', grey(4)); h = g.part('hull'); Z = 1.35
    secs = [(-9.4, Z + .62, .10, .24, .30, 2.6), (-6.8, Z + .42, .40, .44, .62, 3), (-3.4, Z + .16, .74, .62, 1.05, 3), (-1.4, Z + .08, .92, .70, 1.20, 3), (-1.3, Z + .08, .95, .70, 1.38, 3), (2.4, Z + .06, .98, .72, 1.38, 3), (5.0, Z + .14, .88, .62, 1.22, 2.8), (6.8, Z + .26, .58, .44, .85, 2.6), (7.8, Z + .36, .16, .16, .30)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    for x in (6.2, -4.2): h.lathe([(0, .46), (.14, .46)], 12, 'steel', at(x, 0, Z + (.66 if x > 0 else .82), ry=-90)); h.tube((x, 0, Z + .95), (x + (.9 if x > 0 else -.9), 0, Z + 1.12), .024, 'steel', n=5)
    windscreen(h, 4.3, Z + .74, .46, .32); h.box(3.3, 4.1, -.42, .42, Z + .74, Z + .80, 'soot')
    for s in (-1, 1): T = Matrix.Translation((0, s * 1.75, 0)); loft(h, [(-2.4, Z - .42, .30, .08, .08), (-1.6, Z - .48, 1.05, .24, .26), (1.5, Z - .48, 1.10, .26, .30), (2.5, Z - .42, .50, .12, .12)], 'paint', 12, T)
    W = Z + 2.05; w = Wing([(.0, 1.95, 4.30, W, .13), (5.0, 1.95, 4.30, W + .02, .13), (9.6, 1.95, 4.30, W + .05, .12), (10.8, 1.75, 3.90, W + .06, .11), (11.0, 1.45, 3.20, W + .06, .09)]); w.draw(h, 'paint'); german_marks(.0, 8.6, .90, -5.6, Z + .30, .40)(h, w, hw)
    N = W + .55; loft(h, [(-2.75, N, .30, .30, .40), (-1.9, N + .02, .44, .46, .56, 2.6), (.0, N + .04, .46, .52, .60, 2.6), (1.9, N + .02, .44, .46, .56, 2.6), (2.75, N, .30, .30, .40)], 'paint', 12); [h.box(q * 2.76, q * 2.80, -.27, .27, N - .38, N - .06, 'soot') for q in (-1, 1)]; exhausts(h, [.8 + .24 * k for k in range(6)], .46, N + .14); exhausts(h, [-1.9 + .24 * k for k in range(6)], .46, N + .14)
    propeller(g, (2.85, 0, N), 1.65, blades=4, spin=(.32, .22), name='screw_1', chord=.23, mat='wood', hub='paint', phase=20); propeller(g, (-2.82, 0, N), 1.60, blades=4, spin=(.10, .20), name='screw_2', chord=.23, mat='wood', hub='paint', phase=60)
    for s in (-1, 1):
        for x0, x1 in ((1.2, 1.35), (-1.0, -1.35)): h.beam((x0, s * 2.45, Z - .34), (x1, s * 4.2, W - .12), .17, .07, 'paint2'); h.beam((x0 * .8, s * .66, Z + .55), (x1 * .8, s * .55, W - .12), .12, .06, 'paint2')
    fin(h, [(-7.0, Z + .84), (-7.9, Z + 1.95), (-8.6, Z + 2.55), (-9.5, Z + 2.55), (-10.1, Z + 1.9), (-10.2, Z + .75), (-9.7, Z + .45), (-8.0, Z + .7)], .15, 'paint'); tailplane(h, 3.2, -7.4, 2.2, 1.7, Z + 1.25, struts=-.55)
    g.place('seat_1', (3.7, .3, Z + .3)); g.place('muzzle_mg', (7.1, 0, Z + 1.12)); g.place('muzzle_mg_2', (-5.1, 0, Z + 1.12), (-1, 0, .2)); g.place('bomb', (.6, 3.4, W - .4))
    return exact(g, 17.25, 22.00).build('aircraft')


ALL = dict(do23=do23, do11=lambda: do23('Do11', False), he45=he45, he50=he50, he70=he70, ar65=ar65, ju86=ju86, wal=wal)
for k in ('he45', 'ju86'): ALL[k + '_wide'] = late(ALL[k])
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f], kind='aircraft')
