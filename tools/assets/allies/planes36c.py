"""Three more of 1936: the RAF's torpedo bomber and its army and auxiliary squadrons' maid of all work, and the flying boat of the Soviet fleets. Built with the shapes of tools/assets/guns/air.py and planes2.py.
Run: tools/assets/blender tools/assets/allies/planes36c.py vildebeest|wallace|mbr2 [--look]

Length and span are those of the English Wikipedia's tables (read December 2026) and are forced on the shape at the end (air.exact); outlines by eye after photographs on Commons (Vickers Vildebeest in flight, Vickers Vincent, Westland Wallace,
Westland Wallace II); the MBR-2 from what I remember of photographs. Heights along the body and the chords of the wings are guesses within some 15 cm."""
import sys, os; HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, '..', 'guns')); sys.path.append(HERE)
from air import *
from planes import bomb, spat
from planes2 import rounds, stripes, red_stars, exhausts_at, tailwheel, RWB, SOVGREEN, SOVBLUE
import check
from horse_fr import run
from planes36 import coat, silver, tailskid
from planes36b import bays, open_radial, ring_cockpit


def vildebeest():
    """Vickers Vildebeest III: length 11.18, span 14.94, height 4.47. Straight wings of equal size, a slab-sided body that hangs low with a torpedo under it, the pilot before the wings, two men behind."""
    g = Model('Vildebeest', silver()); h = g.part('hull'); Z = 2.12; e = 4
    secs = [(-6.6, Z + .34, .06, .16, .18, e), (-5.0, Z + .28, .22, .32, .34, e), (-2.4, Z + .12, .42, .56, .60, e), (.0, Z, .52, .72, .72, e), (1.9, Z, .54, .70, .68, e), (2.9, Z, .56, .58, .60, 2.6)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 3.55, 0, Z, .68, .68, 'metal'); windscreen(h, 1.45, Z + .68, .24, .32); ring_cockpit(h, -1.75, Z + .62, .42); h.lathe([(0, .30), (.02, .30)], 10, 'soot', at(-.45, 0, Z + .70, ry=-90))
    up = Wing([(.0, 1.10, 2.30, Z + 1.42, .11), (6.6, 1.05, 2.30, Z + 1.58, .11), (7.2, .90, 2.05, Z + 1.60, .10), (7.47, .60, 1.45, Z + 1.61, .08)]); lo = Wing([(.15, 1.00, 2.30, Z - .62, .11), (6.6, .95, 2.30, Z - .40, .11), (7.2, .80, 2.05, Z - .38, .10), (7.47, .50, 1.45, Z - .37, .08)])
    up.both(h, 'paint'); lo.both(h, 'paint'); bays(h, up, lo, (5.2,), (.55, -.70), .13); rounds(h, up, hw, .0, 6.2, RWB(.68)); rounds(h, lo, hw, -.10, 6.2, None, RWB(.62), -3.3, Z + .20, RWB(.34))
    for s in (-1, 1):
        for q in (.55, -.70): h.beam((q, s * .45, Z + .62), (q + .05, s * .75, up.top(q, .75, -1)), .10, .04, 'paint2')
        with h.levels(0, 1):
          for q in (.55, -.70): h.tube((q, s * .6, lo.top(q, .6)), (q + .1, s * 5.2, up.top(q, 5.2, -1)), .010, 'wire', n=3); h.tube((q, s * 5.2, lo.top(q, 5.2)), (q + .1, s * .8, up.top(q, .8, -1)), .010, 'wire', n=3)
        T = Matrix.Translation((1.85, s * 1.45, 0)); wheel_of(h, (1.85, s * 1.45, .50), .50, .22); hub = (1.85, s * 1.32, .52)
        loft(h, [(-.72, .50, .03, .05, .05), (-.40, .54, .13, .30, .20), (.05, .58, .18, .46, .24), (.45, .56, .14, .32, .22), (.66, .54, .04, .08, .08)], 'paint', 10, T)
        with h.levels(3): h.box(1.25, 2.4, s * 1.45 - .18, s * 1.45 + .18, .05, 1.0, 'paint')
        h.beam(hub, (2.35, s * .50, Z - .56), .13, .07, 'paint2'); h.beam(hub, (.85, s * .55, Z - .62), .10, .06, 'paint2'); h.beam(hub, (1.95, s * 1.75, lo.top(.95, 1.75, -1)), .10, .06, 'paint2')
    h.lathe([(-2.3, .05), (-1.9, .19), (-1.5, .225), (1.6, .225), (2.0, .19), (2.15, 0)], 12, 'steel', at(.35, 0, Z - 1.02))                                                              # the torpedo
    for x in (-.5, 1.2): h.box(x - .04, x + .04, -.24, .24, Z - .86, Z - .68, 'paint2')
    fin(h, [(-5.4, Z + .52), (-5.75, Z + 1.35), (-6.1, Z + 1.72), (-6.7, Z + 1.75), (-7.2, Z + 1.45), (-7.3, Z + .45), (-7.1, Z + .05), (-6.5, Z + .15)], .13, 'paint'); tailplane(h, 2.6, -5.1, 1.85, 1.4, Z + .50, struts=-.42); tailwheel(h, -6.2, Z + .2, Z - .52, .17)
    propeller(g, (3.62, 0, Z), 1.95, blades=2, spin=(.20, .12), chord=.30, mat='wood'); stands(h, 1.85, 11); g.place('seat_1', (.95, 0, Z + .1)); g.place('seat_2', (-1.6, 0, Z), (-1, 0, 0)); g.place('muzzle_mg', (-2.9, 0, Z + 1.0), (-1, 0, .3)); g.place('bomb', (.35, 0, Z - 1.1))
    return exact(g, 11.18, 14.94).build('aircraft')


def wallace():
    """Westland Wallace of the auxiliary squadrons; the older Wapiti looked much the same: length 10.41, span 14.15, height 3.51. Two bays of struts, a straight engine-turned nose, open seats; the later ones had covers over the wheels."""
    g = Model('Wallace', silver()); h = g.part('hull'); Z = 1.85; e = 3
    secs = [(-5.9, Z + .30, .05, .14, .16, e), (-4.4, Z + .22, .20, .30, .32, e), (-2.0, Z + .08, .38, .50, .52, e), (.2, Z, .46, .56, .60, e), (1.6, Z, .47, .52, .56, 2.6), (2.35, Z, .50, .50, .52)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 3.0, 0, Z, .64, .62, 'metal'); windscreen(h, .10, Z + .54, .20, .28); ring_cockpit(h, -1.65, Z + .52, .42)
    h.sweep([(2.3, -.50, Z - .38), (1.4, -.58, Z - .42), (-.6, -.56, Z - .40)], .065, 'soot', 6)
    up = Wing([(.0, 1.35, 1.80, Z + 1.22, .11), (6.0, 1.30, 1.80, Z + 1.42, .11), (6.75, 1.10, 1.45, Z + 1.45, .10), (7.07, .75, .75, Z + 1.46, .08)]); lo = Wing([(.15, .80, 1.80, Z - .58, .11), (6.0, .75, 1.80, Z - .36, .11), (6.75, .55, 1.45, Z - .33, .10), (7.07, .20, .75, Z - .32, .08)])
    up.both(h, 'paint'); lo.both(h, 'paint'); bays(h, up, lo, (2.75, 5.55), (.35, -.60), .12); rounds(h, up, hw, .45, 6.0, RWB(.56)); rounds(h, lo, hw, -.10, 6.0, None, RWB(.52), -2.9, Z + .14, RWB(.30))
    for s in (-1, 1):
        for q in (.75, -.20): h.beam((q, s * .38, Z + .46), (q + .12, s * .62, up.top(q, .62, -1)), .09, .035, 'paint2')
        h.tube((.3, s * .5, lo.top(.3, .5)), (.8, s * 2.75, up.top(.8, 2.75, -1)), .010, 'wire', n=3)
        leg(h, 1.45, s * .95, .42, .16, (1.75, .36, Z - .50), (.35, .38, Z - .54))
        bomb(h, (.0, s * 1.5, Z - .80), .12, 1.1); bomb(h, (.0, s * 2.1, Z - .76), .12, 1.1)
    h.tube((1.45, -.90, .42), (1.45, .90, .42), .045, 'paint2', n=6)
    fin(h, [(-4.75, Z + .44), (-5.1, Z + 1.10), (-5.5, Z + 1.36), (-6.1, Z + 1.36), (-6.55, Z + 1.05), (-6.6, Z + .15), (-6.35, Z - .08), (-5.5, Z + .2)], .11, 'paint'); tailplane(h, 2.15, -4.6, 1.55, 1.2, Z + .40, struts=-.40); tailskid(h, -5.6, Z + .1, Z - .52)
    propeller(g, (3.08, 0, Z), 1.75, blades=2, spin=(.18, .11), chord=.28, mat='wood'); stands(h, 1.45, 12); g.place('seat_1', (-.35, 0, Z)); g.place('seat_2', (-1.55, 0, Z), (-1, 0, 0)); g.place('muzzle_mg', (-2.8, 0, Z + .9), (-1, 0, .3)); g.place('bomb', (.0, 1.8, Z - .75))
    return exact(g, 10.41, 14.15).build('aircraft')


def mbr2():
    """Beriev MBR-2 (M-17), the flying boat of the Soviet fleets from 1934: length 13.50, span 19.00, height 5.00. A boat with a step, a cantilever wing on its shoulders, the engine high on struts behind it pushing; small floats under the wings. It rests on its keel."""
    grey = (.430, .470, .480); g = Model('MBR2', coat(grey, (.560, .610, .620), line=.95, size=4)); h = g.part('hull'); Z = 1.15
    secs = [(-7.0, Z + 1.35, .12, .14, .22, 3), (-5.4, Z + 1.05, .28, .30, .52, 3), (-3.0, Z + .58, .52, .48, .78, 2.6), (-.6, Z + .20, .74, .72, .95, 2.4), (1.6, Z + .10, .82, .84, .95, 2.4), (3.6, Z + .12, .80, .82, .92, 2.4), (5.2, Z + .28, .62, .62, .74, 2.4), (6.1, Z + .48, .34, .36, .40, 2.2), (6.45, Z + .56, .10, .12, .14)]; loft(h, secs, 'paint', 18); hw = half_width(secs)
    with h.levels(0, 1): h.beam((-.9, 0, Z - .72), (5.0, 0, Z - .60), .06, .20, 'paint2')                       # keel, and the step behind it
    ring_cockpit(h, 5.0, Z + .84, .42, back=False); ring_cockpit(h, -3.1, Z + .98, .44)
    for s in (-1, 1): windscreen(h, 3.45, Z + .90, .40, .32)
    w = Wing([(.0, 2.05, 3.60, Z + .72, .17), (2.4, 2.00, 3.50, Z + .76, .17), (6.6, 1.35, 2.45, Z + 1.10, .14), (8.8, .85, 1.60, Z + 1.28, .11), (9.5, .30, .60, Z + 1.33, .08)]); w.draw(h, 'paint'); red_stars(h, w, hw, .05, 7.2, .62, -4.4, Z + .85, .26, both=True)
    E = Z + 2.62                                                                                                 # the engine: radiator in front, screw behind
    loft(h, [(-2.05, E, .24, .24, .26), (-1.5, E, .36, .38, .40, 3), (.3, E, .42, .46, .48, 3), (1.05, E, .44, .50, .50, 3)], 'paint', 12); h.box(1.05, 1.08, -.38, .38, E - .44, E + .44, 'soot'); exhausts_at(h, 0, [-1.2 + .26 * j for j in range(6)], .42, E + .18)
    pod(h, 1.05, 0, E, .44, 2.2, 3.0)
    for s in (-1, 1):
        for x0, x1 in ((.9, .7), (-1.1, -1.2)): h.beam((x0, s * .95, w.top(x0, .95) - .04), (x1, s * .32, E - .40), .13, .06, 'paint2')
        h.beam((.9, s * .95, w.top(.9, .95) - .04), (-1.2, s * .32, E - .40), .09, .04, 'paint2')
        with h.levels(3): h.beam((-.1, s * .9, Z + .95), (-.1, s * .32, E - .3), 1.3, .12, 'paint2')
        T = Matrix.Translation((.9, s * 6.2, 0)); loft(h, [(-1.7, Z + .22, .04, .06, .08), (-.9, Z + .14, .20, .20, .26, 2.4), (.4, Z + .12, .26, .24, .32, 2.4), (1.1, Z + .20, .08, .10, .14)], 'paint', 10, T)      # floats
        for x in (.55, -.35): h.beam((x, s * 6.2, Z + .34), (x, s * 6.2, w.top(x, 6.2, -1)), .09, .04, 'paint2')
        h.beam((-5.6, s * .24, Z + 1.10), (-5.9, s * 1.5, Z + 2.02), .08, .035, 'paint2')
    fin(h, [(-5.0, Z + 1.30), (-5.9, Z + 2.55), (-6.35, Z + 2.85), (-7.1, Z + 2.85), (-7.55, Z + 2.5), (-7.6, Z + 1.25), (-7.2, Z + 1.05), (-5.8, Z + 1.2)], .14, 'paint'); tailplane(h, 2.9, -5.7, 1.75, 1.3, Z + 2.05)
    for s in (-1, 1): star(h, on_fin(0, s, .07), (-6.9, Z + 2.35), .26, turn=90)
    propeller(g, (-2.10, 0, E), 1.45, blades=4, spin=(.10, .12), chord=.24, mat='wood'); g.place('seat_1', (2.9, .3, Z + .4)); g.place('muzzle_mg', (6.2, 0, Z + 1.25)); g.place('muzzle_mg_2', (-4.3, 0, Z + 1.4), (-1, 0, .2)); g.place('bomb', (0, 1.6, Z + .4))
    return exact(g, 13.50, 19.00).build('aircraft')


ALL = dict(vildebeest=vildebeest, wallace=wallace, mbr2=mbr2)
if __name__ == '__main__':
    for n in [a for a in sys.argv if a in ALL] or ALL: run(ALL[n], kind='aircraft')
