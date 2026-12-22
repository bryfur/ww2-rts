"""More of Italy's aircraft, by a-axis; coat and marks as in planes7.py (no fasces). Length and span: tables of the English Wikipedia (read December 2026), forced on the shape at the end; the span of the Ro.37 (11.08) is missing there and
FROM MEMORY.
  SM.81: photographs "Savoia-Marchetti SM.81.jpg" and "Savoia-Marchetti S.M.81.jpg" there; its plan is FROM MEMORY.
  Ro.37 bis: the coloured side view "Ro 37bis 105 Squadriglia.jpg"; its plan and the span of the lower wing FROM MEMORY.
  Z.501: "CANT Z501.jpg", "Cant Z.501 beached.jpg"; plan by eye after both.   Ba.65: "Breda Portugal.jpg", "Breda Ba.65 on ground.JPG"; plan by eye.
  Z.506: "Cant Z.506C.png" (from the side), "CANT Z.506 Airone.jpg" (from in front); plan FROM MEMORY.   Ca.133: "Caproni Ca 133.jpg", "Caproni Ca.148.jpg"; plan FROM MEMORY.
  MC.200: the three-view drawing "Macchi MC 200 Saetta.svg", measured.
All on Commons, only looked at. Whoever finds a drawing for what is FROM MEMORY: the places are the numbers of Wing and of tailplane()."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from air import *
from planes import spat
from planes2 import nacelle, glazed, exhausts, tailwheel, headrest
from planes4 import pontoon
import planes7
from planes7 import coat, war, peace, cut
import check


def marks(*a, **k): planes7.italy(*a, **k)                       # through the module, so that planes9.py can put another country's in their place


def sm81():
    """Savoia-Marchetti SM.81, the Pipistrello: three engines, thick low wings, a deep body like a hull, the cockpit high over the nose, great spats that never fold."""
    g = Model('SM81', coat(2.55, 2.6)); h = g.part('hull'); Z = 2.72
    secs = [(-11.4, Z + .30, .10, .34, .34), (-9.0, Z + .32, .42, .70, .72, 2.8), (-5.5, Z + .22, .78, 1.10, 1.14, 3.4), (-1.5, Z + .12, .98, 1.36, 1.30, 3.6), (2.4, Z + .10, 1.0, 1.40, 1.26, 3.6), (4.0, Z + .02, .92, 1.12, 1.10, 3), (5.0, Z - .02, .74, .76, .80, 2.4)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 6.05, 0, Z - .04, .74, 1.05, 'paint'); propeller(g, (6.12, 0, Z - .04), 1.55, spin=(.26, .15), name='screw_3', chord=.25)
    can = [(2.3, Z + 1.36, .60, .06, .1), (2.7, Z + 1.34, .74, .46, .1, 3), (3.5, Z + 1.18, .74, .52, .1, 3), (4.35, Z + .86, .62, .12, .1, 3)]; loft(h, can, 'canopy', 12, smooth=False); hoops(h, can, (2.7, 3.1, 3.5, 3.9), .024)
    h.lathe([(0, .52), (.24, .50), (.34, .36), (.36, 0)], 14, 'paint2', at(1.4, 0, Z + 1.44, ry=-90)); [h.tube((1.35, y, Z + 1.74), (.35, y, Z + 1.92), .022, 'steel', n=5) for y in (-.12, .12)]; h.beam((-.6, 0, Z + 1.45), (-.7, 0, Z + 2.25), .05, .03, 'wood')
    h.lathe([(0, .46), (.20, .44), (.32, .28), (.33, 0)], 12, 'paint2', at(-3.6, 0, Z - 1.02, ry=90)); h.tube((-3.8, 0, Z - 1.26), (-4.7, 0, Z - 1.40), .022, 'steel', n=5); loft(h, [(3.3, Z - 1.02, .20, .1, .06), (4.1, Z - .98, .44, .1, .24), (4.8, Z - .74, .30, .1, .14)], 'canopy', 10, smooth=False)
    for s in (-1, 1):
        for k in range(8): x = 1.6 - .95 * k; h.box(x - .13, x + .13, s * hw(x, Z + .52) * .995, s * (hw(x, Z + .52) + .012), Z + .40, Z + .66, 'canopy')
    w = Wing([(.90, 2.95, 5.20, Z - .62, .18), (3.2, 2.70, 4.75, Z - .50, .175), (7.0, 1.95, 3.75, Z - .22, .155), (10.2, 1.15, 2.65, Z + .02, .13), (11.5, .65, 1.85, Z + .11, .11), (12.0, .05, .75, Z + .14, .08)]); w.draw(h, 'paint')
    fn = [(-8.6, Z + 1.00), (-9.5, Z + 1.95), (-10.4, Z + 2.62), (-11.3, Z + 2.78), (-11.85, Z + 2.55), (-11.95, Z + 1.9), (-11.95, Z + .30), (-11.4, Z + .0), (-9.8, Z + .5)]; fin(h, fn, .16, 'paint'); tailplane(h, 4.0, -9.1, 2.4, 1.7, Z + .86, struts=-.80)
    marks(h, w, hw, [(w, 1, .35, 8.8, .90), (w, -1, .35, 8.8, .90)], [(-10.75, Z + .10), (-10.75, Z + 2.66), (-11.3, Z + 2.72), (-11.80, Z + 2.50), (-11.90, Z + 1.88), (-11.90, Z + .32), (-11.45, Z + .06)], (-10.85, Z + 1.65, .85, 1.0, .16), (-6.9, -6.0, secs), 0, .08)
    for s in (-1, 1):
        nacelle(g, h, s, s * 3.15, 4.25, Z - .34, .72, 1.05, 4.6, 1.55, spin=(.26, .15)); T = Matrix.Translation((2.35, s * 3.15, 0))
        h.beam((2.45, s * 3.15, .95), (2.35, s * 3.15, Z - .62), .15, .46, 'paint', .15, .58); h.beam((2.3, s * 3.05, .90), (1.7, s * .95, Z - .95), .13, .07, 'paint2'); h.beam((2.2, s * 3.15, .90), (.7, s * 3.15, Z - .75), .12, .07, 'paint2')
        with h.at(T): loft(h, [(-1.35, .72, .04, .06, .08), (-.70, .66, .20, .38, .34), (.05, .64, .29, .56, .40), (.60, .62, .24, .44, .34), (.92, .58, .06, .12, .14)], 'paint', 12)
        with h.levels(3): h.box(1.6, 3.1, s * 3.15 - .26, s * 3.15 + .26, .1, 1.15, 'paint')
        wheel_of(h, (2.42, s * 3.15, .56), .56, .26)
    tailwheel(h, -10.6, Z + .1, Z - .42, .24); stands(h, 2.4, 9); g.place('seat_1', (3.3, .32, Z + .7)); g.place('muzzle_mg', (.35, 0, Z + 1.92), (-1, 0, .2)); g.place('muzzle_mg_2', (-4.7, 0, Z - 1.40), (-1, 0, -.2)); g.place('bomb', (.2, 0, Z - 1.3))
    return exact(g, 18.30, 24.00).build('aircraft')


def ro37():
    """IMAM Ro.37 bis, the army's scout and maid of all work: a round engine, two wings on N-struts, windows in the sides for the man behind, wheels in tall spats."""
    g = Model('Ro37', coat(1.45, 1.8)); h = g.part('hull'); Z = 1.89
    secs = [(-5.35, Z + .28, .05, .14, .14), (-4.4, Z + .22, .20, .36, .36, 2.6), (-2.6, Z + .06, .42, .60, .58, 3), (-1.0, Z + .02, .54, .72, .68, 3.2), (.6, Z + .01, .58, .73, .70, 3), (1.3, Z, .66, .69, .69, 2.2), (1.62, Z, .62, .63, .63)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 2.37, 0, Z, .68, .80, 'paint'); windscreen(h, -.55, Z + .74, .22, .32); hood = [(-2.02, Z + .60, .30, .30, .1, 3), (-1.95, Z + .60, .38, .52, .1, 3), (-1.42, Z + .62, .40, .52, .1, 3), (-1.36, Z + .62, .36, .10, .1, 3)]; loft(h, hood, 'canopy', 10, smooth=False); hoops(h, hood, (-1.95, -1.68, -1.42), .02)
    h.lathe([(0, .38), (.07, .38)], 12, 'steel', at(-2.35, 0, Z + .62, ry=-90)); h.tube((-2.3, 0, Z + .80), (-3.15, 0, Z + .98), .022, 'steel', n=5)
    for s in (-1, 1):
        for x in (-1.58, -2.02): h.box(x - .19, x + .19, s * hw(x, Z + .15) * .995, s * (hw(x, Z + .15) + .012), Z - .02, Z + .42, 'canopy')
        h.sweep([(1.55, s * .42, Z - .58), (1.25, s * .55, Z - .74), (1.05, s * .56, Z - .92)], .07, 'soot', 6)
    up = Wing([(.0, 1.26, 1.92, Z + 1.20, .115), (4.2, 1.20, 1.88, Z + 1.30, .115), (5.1, .98, 1.40, Z + 1.32, .10), (5.55, .50, .55, Z + 1.33, .08)]); lo = Wing([(.15, .68, 1.62, Z - .60, .11), (3.6, .60, 1.58, Z - .46, .11), (4.45, .36, 1.15, Z - .42, .10), (4.9, -.08, .45, Z - .40, .08)]); up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, 3.4, (.52, -.45), (.92, .62, Z + .60), cross=False, wide=.12)
    fn = [(-4.45, Z + .62), (-4.85, Z + 1.32), (-5.15, Z + 1.45), (-5.50, Z + 1.42), (-5.76, Z + .85), (-5.70, Z + .15), (-5.35, Z - .06), (-4.7, Z + .2)]; fin(h, fn, .10, 'paint'); tailplane(h, 1.75, -4.25, 1.30, .90, Z + .50, struts=-.42)
    marks(h, None, hw, [(up, 1, .45, 4.3, .50), (lo, -1, -.05, 3.7, .46)], [(-5.14, Z - .02), (-5.14, Z + 1.42), (-5.48, Z + 1.38), (-5.72, Z + .84), (-5.67, Z + .17), (-5.36, Z + .0)], (-5.15, Z + .82, .42, .52, .10), (-3.25, -2.75, secs))
    for s in (-1, 1): h.beam((.90, s * .95, .85), (.95, s * .95, lo.top(.4, .95, -1) + .05), .12, .16, 'paint'); spat(h, .72, s * .98, (Z - .55, .55), .36, .18); h.beam((.6, s * .9, .75), (.75, s * .42, Z - .66), .08, .04, 'paint2')
    tailwheel(h, -4.75, Z - .02, Z - .40, .12); propeller(g, (2.42, 0, Z), 1.42, blades=3, spin=(.38, .17), chord=.24); stands(h, .75, 12); g.place('seat_1', (-.95, 0, Z + .1)); g.place('seat_2', (-2.3, 0, Z), (-1, 0, 0)); g.place('muzzle_mg', (-3.15, 0, Z + .98), (-1, 0, .3))
    return exact(g, 8.57, 11.08).build('aircraft')


def z501():
    """CANT Z.501, the Gabbiano: a narrow boat whose stern sweeps up into the fin, far over it on struts one long oval wing with one engine in the middle and a gunner behind that."""
    g = Model('Z501', coat(2.1, 2.4)); h = g.part('hull'); Z = 1.42
    secs = [(-7.4, Z + 1.30, .08, .30, .24, 2.4), (-6.2, Z + .98, .26, .40, .36, 2.6), (-4.2, Z + .52, .50, .50, .62, 3), (-1.7, Z + .20, .74, .62, 1.05, 3), (-.55, Z + .12, .82, .66, 1.18, 3), (-.45, Z + .12, .84, .66, 1.50, 3), (1.8, Z + .10, .86, .66, 1.50, 3), (4.2, Z + .18, .72, .62, 1.30, 2.8), (5.6, Z + .34, .48, .50, .86, 2.6), (6.3, Z + .42, .20, .26, .36)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    h.lathe([(0, .40), (.12, .40)], 12, 'steel', at(5.0, 0, Z + .86, ry=-90)); h.tube((5.0, 0, Z + 1.05), (5.9, 0, Z + 1.18), .022, 'steel', n=5); loft(h, [(4.9, Z + .30, .50, .22, .30), (5.7, Z + .36, .40, .20, .28), (6.2, Z + .42, .22, .12, .16)], 'canopy', 10, smooth=False)
    can = [(1.4, Z + .72, .40, .06, .1), (1.9, Z + .72, .60, .34, .1, 3), (2.9, Z + .72, .60, .34, .1, 3), (3.5, Z + .66, .46, .06, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (1.9, 2.4, 2.9), .022); h.lathe([(0, .44), (.16, .44), (.30, .30), (.31, 0)], 12, 'canopy', at(-2.4, 0, Z + .78, ry=-90)); h.tube((-2.5, 0, Z + 1.0), (-3.4, 0, Z + 1.12), .022, 'steel', n=5)
    W = Z + 2.75; w = Wing([(.0, 1.95, 3.55, W, .15), (3.4, 1.88, 3.45, W + .03, .145), (6.8, 1.50, 2.85, W + .08, .13), (9.4, .92, 2.00, W + .13, .11), (10.7, .40, 1.15, W + .15, .10), (11.2, -.05, .40, W + .16, .08)]); w.draw(h, 'paint')
    N = W + .28; loft(h, [(-3.0, N + .02, .12, .20, .14), (-1.7, N + .06, .42, .42, .42), (.8, N + .04, .50, .50, .52, 2.4), (2.3, N, .52, .52, .54)], 'paint', 12); radial(h, 3.2, 0, N, .66, .95, 'paint2'); pod(h, 3.2, 0, N, .60, 2.2, 5.0); exhausts(h, [1.1 + .22 * k for k in range(6)], .50, N + .12); propeller(g, (3.28, 0, N), 1.65, spin=(.30, .17), chord=.25)
    h.lathe([(0, .40), (.10, .40)], 12, 'steel', at(-1.1, 0, N + .44, ry=-90)); h.tube((-1.2, 0, N + .60), (-2.1, 0, N + .74), .022, 'steel', n=5)
    for s in (-1, 1):
        for x in (1.0, -.9): h.beam((x, s * .55, Z + .62), (x + .2, s * .42, W - .12), .16, .08, 'paint2'); h.beam((x * .9, s * .80, Z + .15), (x + .1, s * 5.0, W - .05), .15, .06, 'paint2')
        h.beam((1.9, s * .5, Z + .7), (2.4, s * .35, N - .35), .13, .07, 'paint2'); h.beam((.05, s * 2.2, Z + .72), (.05, s * 2.3, W - .10), .10, .05, 'paint2')
        T = Matrix.Translation((0, s * 2.15, 0)); loft(h, [(-2.5, Z - .02, .08, .08, .08), (-1.3, Z - .10, .30, .22, .28), (.6, Z - .10, .36, .26, .36), (1.8, Z + .02, .20, .14, .18), (2.2, Z + .08, .05, .05, .06)], 'paint', 12, T)
        for x in (.7, -.9): h.beam((x, s * 2.05, Z + .10), (x, s * .84, Z + .42), .10, .05, 'paint2')
    fn = [(-5.6, Z + 1.38), (-6.6, Z + 2.30), (-7.1, Z + 2.90), (-7.55, Z + 3.05), (-7.95, Z + 2.75), (-8.05, Z + 1.75), (-7.95, Z + 1.05), (-7.4, Z + .95)]; fin(h, fn, .14, 'paint'); tailplane(h, 2.75, -6.35, 1.75, 1.20, Z + 2.02, struts=-.65)
    marks(h, w, hw, [(w, 1, .20, 8.6, .74), (w, -1, .20, 8.6, .74)], [(-7.28, Z + 1.05), (-7.28, Z + 2.94), (-7.55, Z + 3.0), (-7.90, Z + 2.72), (-8.00, Z + 1.75), (-7.91, Z + 1.10)], (-7.40, Z + 2.02, .55, .82, .13), (-4.6, -3.9, secs), 0, .07)
    g.place('seat_1', (2.6, .3, Z + .3)); g.place('muzzle_mg', (5.9, 0, Z + 1.18)); g.place('muzzle_mg_2', (-2.1, 0, N + .74), (-1, 0, .2)); g.place('bomb', (.3, 3.6, W - .5))
    return exact(g, 14.30, 22.50).build('aircraft')


def ba65():
    """Breda Ba.65 with a gunner, for attacks on troops: a big round engine, a long glass roof, a turret behind it, thick low wings; the wheels fold back into fairings and stay half outside."""
    g = Model('Ba65', coat(1.55, 1.8)); h = g.part('hull'); Z = 1.95
    secs = [(-6.0, Z + .24, .05, .12, .14), (-4.6, Z + .20, .22, .36, .38), (-2.4, Z + .12, .44, .62, .62), (-.4, Z + .04, .56, .72, .72), (1.2, Z, .62, .72, .72), (2.0, Z, .68, .70, .70)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 3.0, 0, Z, .76, 1.05, 'paint'); can = [(-1.35, Z + .64, .26, .10, .1), (-1.1, Z + .64, .34, .40, .1, 2.8), (.55, Z + .68, .34, .40, .1, 2.8), (1.1, Z + .66, .26, .06, .1)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (-1.05, -.6, -.1, .4), .018)
    h.lathe([(0, .40), (.20, .40), (.42, .28), (.52, .10), (.53, 0)], 12, 'canopy', at(-2.05, 0, Z + .58, ry=-90)); h.tube((-2.2, 0, Z + .85), (-3.0, 0, Z + .98), .022, 'steel', n=5); h.beam((-.2, 0, Z + 1.05), (-.35, 0, Z + 1.6), .04, .02, 'wood')
    w = Wing([(.40, 1.45, 2.75, Z - .50, .16), (1.9, 1.38, 2.60, Z - .46, .155), (4.2, .92, 1.85, Z - .20, .13), (5.4, .55, 1.25, Z - .06, .11), (6.0, .02, .40, Z + .01, .08)]); w.draw(h, 'paint')
    fn = [(-4.5, Z + .46), (-5.0, Z + 1.20), (-5.35, Z + 1.50), (-5.75, Z + 1.46), (-6.1, Z + 1.0), (-6.18, Z + .25), (-5.9, Z - .08), (-5.0, Z + .1)]; fin(h, fn, .11, 'paint'); tailplane(h, 2.0, -4.6, 1.35, .90, Z + .34, struts=-.36); tailwheel(h, -5.2, Z - .05, Z - .42, .15)
    marks(h, w, hw, [(w, 1, .10, 4.35, .48), (w, -1, .10, 4.35, .48)], [(-5.45, Z + .02), (-5.45, Z + 1.44), (-5.73, Z + 1.42), (-6.06, Z + .98), (-6.13, Z + .27), (-5.89, Z - .03)], (-5.50, Z + .78, .46, .56, .11), (-3.45, -2.9, secs), 0, .06)
    for s in (-1, 1): gear(g, s * 1.45, (1.15, Z - .55), (.10, -1.02), .40, .20, back=88, fork=.16); loft(h, [(-1.05, Z - .60, .06, .06, .06), (-.3, Z - .62, .24, .20, .26), (.8, Z - .60, .26, .20, .28), (1.5, Z - .52, .10, .10, .12)], 'paint', 10, Matrix.Translation((0, s * 1.45, 0))); h.tube((1.1, s * 2.6, Z - .36), (1.6, s * 2.6, Z - .36), .022, 'steel', n=5)
    propeller(g, (3.07, 0, Z), 1.55, spin=(.26, .15), chord=.26); stands(h, 1.25, 12); g.place('seat_1', (.1, 0, Z + .1)); g.place('muzzle_mg', (1.6, 2.6, Z - .36)); g.place('muzzle_mg_2', (-3.0, 0, Z + .98), (-1, 0, .3)); g.place('bomb', (0, 0, Z - .8))
    return exact(g, 9.30, 12.00).build('aircraft')


def z506():
    """CANT Z.506 B, the Airone: three engines and two floats as long as the body, wings that sit in the middle of it, a long gondola below, one round fin."""
    g = Model('Z506', coat(4.3, 2.6)); h = g.part('hull'); Z = 4.15
    secs = [(-11.6, Z + .42, .08, .30, .34), (-9.4, Z + .32, .38, .60, .66, 2.8), (-5.6, Z + .14, .66, .90, 1.00, 3.2), (-1.5, Z + .06, .82, 1.02, 1.10, 3.4), (2.6, Z + .04, .84, 1.06, 1.02, 3.2), (4.4, Z, .76, .86, .86, 2.4), (5.1, Z, .68, .70, .70)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 6.10, 0, Z, .74, 1.05, 'paint'); propeller(g, (6.17, 0, Z), 1.62, spin=(.32, .17), name='screw_3', chord=.26)
    can = [(-.4, Z + 1.00, .40, .06, .1), (.4, Z + 1.02, .58, .36, .1, 3), (2.2, Z + 1.00, .60, .44, .1, 3), (3.3, Z + .84, .48, .08, .1, 3)]; loft(h, can, 'canopy', 12, smooth=False); hoops(h, can, (.4, 1.0, 1.6, 2.2, 2.7), .022)
    h.lathe([(0, .46), (.20, .46), (.40, .32), (.48, .12), (.49, 0)], 12, 'canopy', at(-3.2, 0, Z + .98, ry=-90)); h.tube((-3.4, 0, Z + 1.24), (-4.4, 0, Z + 1.36), .022, 'steel', n=5)
    loft(h, [(-5.4, Z - .88, .18, .2, .10), (-4.6, Z - .92, .46, .3, .52, 3), (1.6, Z - .92, .50, .3, .74, 3), (2.6, Z - .90, .40, .3, .46, 2.6), (3.0, Z - .86, .16, .2, .16)], 'paint', 12); h.box(-5.0, -4.6, -.30, .30, Z - 1.36, Z - 1.10, 'canopy', .04); h.tube((-4.9, 0, Z - 1.25), (-5.8, 0, Z - 1.36), .022, 'steel', n=5)
    w = Wing([(.75, 1.80, 4.95, Z - .10, .16), (3.2, 1.62, 4.45, Z + .06, .155), (7.6, .98, 3.25, Z + .36, .14), (11.2, .35, 2.10, Z + .60, .12), (12.6, -.10, 1.25, Z + .69, .10), (13.2, -.55, .45, Z + .72, .08)]); w.draw(h, 'paint')
    fn = [(-9.0, Z + .84), (-9.4, Z + 1.90), (-10.1, Z + 2.70), (-10.9, Z + 3.00), (-11.7, Z + 2.75), (-12.2, Z + 2.00), (-12.25, Z + .80), (-11.8, Z + .20), (-10.0, Z + .5)]; fin(h, fn, .16, 'paint'); tailplane(h, 3.6, -9.6, 2.25, 1.60, Z + 1.35, struts=-.95)
    marks(h, w, hw, [(w, 1, -.42, 9.3, .80), (w, -1, -.42, 9.3, .80)], [(-10.95, Z + .30), (-10.95, Z + 2.92), (-11.65, Z + 2.70), (-12.15, Z + 1.98), (-12.20, Z + .82), (-11.8, Z + .28)], (-10.95, Z + 1.75, .85, 1.0, .16), (-7.6, -6.7, secs), 0, .08)
    for s in (-1, 1):
        nacelle(g, h, s, s * 3.35, 3.55, Z + .06, .72, 1.05, 4.8, 1.62, spin=(.32, .17)); pontoon(h, s * 3.05, -6.0, 8.0, 1.45, .62)
        for x0, x1 in ((2.4, 1.6), (-.2, -.6)): h.beam((x0, s * 3.05, 1.25), (x1, s * 3.3, Z - .25), .30, .10, 'paint2'); h.beam((x0, s * 2.95, 1.30), (x1, s * .72, Z - .85), .16, .07, 'paint2')
        h.beam((2.2, s * 3.05, 1.30), (-.5, s * 3.25, Z - .25), .16, .06, 'paint2')
    g.place('seat_1', (2.4, .3, Z + .4)); g.place('muzzle_mg', (-4.4, 0, Z + 1.36), (-1, 0, .3)); g.place('muzzle_mg_2', (-5.8, 0, Z - 1.36), (-1, 0, -.2)); g.place('bomb', (-.5, 0, Z - 1.5))
    return exact(g, 19.24, 26.50).build('aircraft')


def ca133():
    """Caproni Ca.133 of the colonies: a square box under a high wing on slanting struts, one engine in the nose and one on struts under each wing, wheels in spats."""
    g = Model('Ca133', coat(2.1, 2.6)); h = g.part('hull'); Z = 2.35
    secs = [(-9.2, Z + .30, .10, .24, .30, 3), (-6.4, Z + .16, .48, .56, .70, 4), (-2.6, Z + .02, .86, .90, 1.02, 5), (2.2, Z, .92, .96, 1.06, 5), (3.8, Z - .06, .82, .80, .94, 4), (4.5, Z - .08, .62, .62, .66, 2.6)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 5.45, 0, Z - .08, .66, .95, 'paint'); propeller(g, (5.52, 0, Z - .08), 1.42, blades=2, spin=(.18, .12), name='screw_3', chord=.25, mat='bare')
    can = [(1.9, Z + .84, .60, .10, .1, 3), (2.4, Z + .84, .78, .36, .1, 4), (3.3, Z + .72, .76, .38, .1, 4), (3.95, Z + .54, .62, .08, .1, 3)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (2.4, 2.85, 3.3), .024)
    W = Z + 1.12; w = Wing([(.0, 2.05, 3.70, W, .15), (3.0, 2.00, 3.65, W + .06, .15), (7.6, 1.55, 3.00, W + .22, .13), (9.7, 1.05, 2.20, W + .30, .11), (10.6, .40, 1.00, W + .33, .08)]); w.draw(h, 'paint')
    h.lathe([(0, .46), (.12, .46)], 12, 'steel', at(-2.4, 0, Z + .92, ry=-90)); h.tube((-2.5, 0, Z + 1.1), (-3.4, 0, Z + 1.26), .022, 'steel', n=5)
    for s in (-1, 1):
        for k in range(5): x = 1.2 - .95 * k; h.box(x - .22, x + .22, s * hw(x, Z + .3) * .995, s * (hw(x, Z + .3) + .012), Z + .16, Z + .54, 'canopy')
        for x in (.9, -.7): h.beam((x, s * .90, Z - .75), (x + .15, s * 5.2, w.top(x, 5.2, -1)), .16, .07, 'paint2')
        y = s * 2.85; N = Z - .10; nacelle(g, h, s, y, 2.75, N, .64, .92, 3.4, 1.42, blades=2, spin=(.18, .12))
        for x in (1.4, .2): h.beam((x, y, N + .4), (x - .1, y + s * .2, w.top(x, 2.9, -1)), .12, .06, 'paint2'); h.beam((x, y, N - .3), (x, s * .92, Z - .60), .12, .06, 'paint2')
        h.beam((1.35, y, .95), (1.25, y, N - .35), .14, .30, 'paint', .14, .40)
        with h.at(Matrix.Translation((1.3, y, 0))): loft(h, [(-1.15, .62, .04, .06, .08), (-.55, .58, .18, .34, .30), (.10, .56, .26, .48, .34), (.60, .54, .20, .36, .30), (.84, .50, .05, .10, .12)], 'paint', 12)
        with h.levels(3): h.box(.6, 2.0, y - .24, y + .24, .1, 1.0, 'paint')
        wheel_of(h, (1.36, y, .50), .50, .24)
    fn = [(-7.6, Z + .60), (-8.2, Z + 1.55), (-8.75, Z + 2.00), (-9.4, Z + 2.00), (-9.9, Z + 1.5), (-9.95, Z + .30), (-9.5, Z - .02), (-8.2, Z + .3)]; fin(h, fn, .14, 'paint'); tailplane(h, 3.2, -7.7, 2.0, 1.45, Z + .56, struts=-.50); tailwheel(h, -8.7, Z, Z - .55, .20)
    marks(h, w, hw, [(w, 1, .15, 8.0, .78), (w, -1, .15, 8.0, .78)], [(-8.95, Z + .10), (-8.95, Z + 1.95), (-9.38, Z + 1.95), (-9.84, Z + 1.47), (-9.90, Z + .32), (-9.5, Z + .06)], (-9.0, Z + 1.10, .65, .75, .14), (-5.6, -4.8, secs), 0, .07)
    stands(h, 1.35, 9); g.place('seat_1', (2.9, .3, Z + .3)); g.place('muzzle_mg', (-3.4, 0, Z + 1.26), (-1, 0, .3)); g.place('exit', (-3.0, .9, Z - .4), (0, 1, 0)); g.place('bomb', (0, 0, Z - 1.1))
    return exact(g, 15.36, 21.24).build('aircraft')


def mc200():
    """Macchi C.200, the Saetta: a round cowling with bumps over the valves, the pilot high on a hump, low wings with round tips."""
    g = Model('MC200', coat(1.50, 1.3)); h = g.part('hull'); Z = 1.75
    secs = [(-5.75, Z + .22, .04, .05, .06), (-3.96, Z + .23, .22, .40, .39), (-2.3, Z + .15, .38, .60, .60), (-1.4, Z + .12, .46, .74, .64), (-.5, Z + .10, .50, .74, .62), (.5, Z + .04, .53, .64, .60), (1.12, Z, .57, .57, .60)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 2.16, 0, Z, .60, 1.06, 'paint')
    for k in range(14): a = tau * (k + .5) / 14; h.lathe([(0, .01), (.10, .06), (.55, .06), (.68, .01)], 5, 'paint', at(1.35, cos(a) * .585, Z + sin(a) * .585))
    windscreen(h, -.52, Z + .82, .23, .40); headrest(h, -1.42, Z + .78, .22, .40, 1.3); h.box(1.0, 1.25, -.16, .16, Z - .74, Z - .54, 'paint2', .03)
    w = Wing([(.35, .82, 1.95, Z - .38, .15), (.9, .78, 1.88, Z - .37, .15), (3.4, .68, 1.50, Z - .06, .13), (4.75, .58, 1.18, Z + .10, .11), (5.15, .38, .80, Z + .15, .09), (5.30, .05, .25, Z + .17, .08)]); w.draw(h, 'paint')
    fn = [(-4.0, Z + .60), (-4.35, Z + 1.05), (-4.62, Z + 1.52), (-4.85, Z + 1.66), (-5.08, Z + 1.60), (-5.24, Z + 1.10), (-5.32, Z + .36), (-5.1, Z + .1), (-4.4, Z + .3)]; fin(h, fn, .10, 'paint'); tailplane(h, 1.51, -3.92, 1.10, .70, Z + .23); tailwheel(h, -4.95, Z + .1, Z - .18, .15)
    marks(h, w, hw, [(w, 1, -.02, 3.85, .42), (w, -1, -.02, 3.85, .42)], [(-4.80, Z + .28), (-4.80, Z + 1.60), (-5.06, Z + 1.55), (-5.20, Z + 1.08), (-5.27, Z + .38), (-5.1, Z + .16)], (-4.72, Z + .98, .42, .55, .10), (-2.9, -2.4, secs))
    for s in (-1, 1): gear(g, s * 1.15, (.62, Z - .40), (.12, -1.02), .33, .17, out=-84)
    propeller(g, (2.23, 0, Z), 1.50, spin=(.22, .13), chord=.24); stands(h, .75, 12); g.place('muzzle_mg', (1.2, .2, Z + .55)); g.place('seat_1', (-.95, 0, Z + .1))
    return exact(g, 8.25, 10.58).build('aircraft')


MAKE = dict(sm81=sm81, ro37=ro37, z501=z501, ba65=ba65, z506=z506, ca133=ca133, mc200=mc200)
ALL = {k: peace(f) for k, f in MAKE.items()} | {k + '_1940': war(f) for k, f in MAKE.items()}
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f], kind='aircraft')
