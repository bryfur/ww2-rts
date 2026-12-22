"""Aircraft of the Fleet Air Arm as they fly, made with the aircraft kit of ../guns (air.py). naval_air.py swordfish | skua [--look]

swordfish  Fairey Swordfish I, length 10.87, span 13.87 m, a torpedo under the body        skua  Blackburn Skua II, length 10.85, span 14.08 m
lengths and spans: remembered (en.wikipedia's tables were not read again); outlines, heights along the body and chords of the wings: memory of photographs, +-10 to 15 cm
colours: the two greys above and the light grey below of 1940, tones ours; plain British roundels, no numbers. The aircraft parked on a deck are in deckload.py
"""
import sys, os; H = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(H, '..', 'guns')); sys.path.append(os.path.join(H, '..'))
from planes2 import *

SEAGREY, SLATE, SKYGREY = (.285, .300, .310), (.270, .300, .265), (.560, .580, .590)
def fleet(line, size=3.0): return paints(SEAGREY, SKYGREY, line=line, size=size, wave=[(SLATE, .50)])


def swordfish():
    g = Model('Swordfish', fleet(1.75)); h = g.part('hull'); Z = 2.05
    secs = [(-6.3, Z + .30, .06, .16, .18), (-4.6, Z + .24, .24, .34, .38, 2.6), (-2.6, Z + .12, .42, .50, .56, 3), (-.6, Z + .04, .50, .58, .66, 3), (1.0, Z, .52, .58, .62, 2.8), (1.7, Z, .52, .54, .56), (2.25, Z, .46, .46, .48)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 2.75, 0, Z, .66, .62, 'paint2'); h.beam((1.3, -.50, Z - .30), (.4, -.62, Z - .42), .12, .12, 'soot')
    windscreen(h, .10, Z + .56, .24, .30); windscreen(h, -1.35, Z + .54, .22, .20); headrest(h, -.95, Z + .50, .20, .20, .5); h.lathe([(0, .40), (.07, .40)], 12, 'steel', at(-2.75, 0, Z + .52, ry=-90)); h.tube((-2.9, 0, Z + .66), (-3.6, 0, Z + .86), .02, 'steel', n=5)
    for x in (-.35, -1.75, -2.7): h.box(x - .30, x + .22, -.27, .27, Z + .555, Z + .575, 'soot')
    up = Wing([(.0, 1.25, 1.85, Z + 1.42, .11), (5.0, .98, 1.85, Z + 1.55, .11), (6.3, .74, 1.45, Z + 1.58, .10), (6.93, .25, .55, Z + 1.60, .08)]); lo = Wing([(.45, .95, 1.80, Z - .62, .11), (4.8, .70, 1.80, Z - .44, .11), (6.0, .46, 1.40, Z - .39, .10), (6.6, .00, .55, Z - .37, .08)])
    up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, 4.55, (.55, -.45), (.75, .80, Z + .45)); biplane(h, up, lo, 2.0, (.65, -.40), (.75, .80, Z + .45), cross=False)
    rounds(h, up, hw, .0, 5.0, RB(.60), None, -3.7, Z + .20, RWB(.38)); rounds(h, lo, hw, -.15, 4.9, None, RWB(.50))
    for s in (-1, 1): leg(h, 1.05, s * 1.35, .42, .17, (1.0, .48, Z - .60), (-.05, .48, Z - .60)); h.beam((1.0, s * 1.25, .60), (.75, s * 1.95, Z - .58), .08, .05, 'paint2')
    for x0, x1, r in ((-2.65, -2.35, .10), (-2.35, 1.75, .225), (1.75, 1.95, .16)):                                                    # the 18 inch torpedo
        h.lathe([(0, r * (.35 if x0 < -2.5 else 1)), (x1 - x0, r if x0 < 1 else .05)], 12, 'steel', at(x0, 0, Z - 1.02), caps=(1, 1))
    h.box(-2.75, -2.40, -.20, .20, Z - 1.04, Z - 1.00, 'steel'); h.box(-2.75, -2.40, -.02, .02, Z - 1.22, Z - .82, 'steel'); [h.beam((x, 0, Z - .84), (x, 0, Z - .60), .10, .05, 'paint2') for x in (.4, -.6)]
    fin(h, [(-4.8, Z + .52), (-5.3, Z + 1.30), (-5.7, Z + 1.62), (-6.4, Z + 1.66), (-7.0, Z + 1.25), (-7.05, Z + .15), (-6.6, Z - .05), (-5.4, Z + .30)], .11, 'paint'); tailplane(h, 2.15, -5.0, 1.75, 1.30, Z + .42, struts=-.45); tailwheel(h, -5.7, Z, Z - .62, .15)
    propeller(g, (2.86, 0, Z), 1.68, blades=3, spin=(.16, .12), chord=.24); stands(h, 1.05, 14); g.place('seat_1', (-.4, 0, Z)); g.place('seat_2', (-1.8, 0, Z)); g.place('muzzle_mg', (-3.4, 0, Z + .86), (-1, 0, .3)); g.place('bomb', (0, 0, Z - 1.1))
    return exact(g, 10.87, 13.87).build('aircraft')


def skua():
    g = Model('Skua', fleet(1.70)); h = g.part('hull'); Z = 1.95
    secs = [(-6.0, Z + .34, .05, .12, .14), (-4.4, Z + .26, .22, .30, .34), (-2.2, Z + .12, .44, .46, .54), (-.2, Z + .02, .55, .54, .64), (1.6, Z, .58, .58, .62), (2.3, Z, .58, .58, .60)]; loft(h, secs, 'paint', 16); hw = half_width(secs); radial(h, 3.45, 0, Z, .62, 1.15, 'paint')
    can = [(-3.1, Z + .44, .20, .05, .1), (-2.6, Z + .46, .36, .42, .1, 2.6), (-.9, Z + .50, .38, .58, .1, 3), (.7, Z + .50, .36, .60, .1, 3), (1.25, Z + .48, .28, .12, .1)]; loft(h, can, 'canopy', 12, smooth=False); hoops(h, can, (-2.6, -2.0, -1.4, -.8, -.2, .3, .7), .018)
    w = Wing([(.0, 1.70, 2.85, Z - .42, .16), (1.3, 1.65, 2.75, Z - .38, .15), (4.8, 1.10, 2.05, Z - .02, .13), (6.4, .70, 1.45, Z + .12, .11), (7.04, .10, .50, Z + .22, .08)]); w.draw(h, 'paint'); rounds(h, w, hw, -.15, 5.4, RB(.62), RWB(.52), -3.3, Z + .20, RWB(.38))
    for s in (-1, 1): gear(g, s * 1.55, (1.15, Z - .30), (.10, -1.25), .38, .18, back=0, out=86, fork=.0)
    fin(h, [(-4.1, Z + .52), (-4.7, Z + 1.35), (-5.0, Z + 1.62), (-5.6, Z + 1.60), (-6.0, Z + 1.20), (-6.05, Z + .10), (-5.6, Z - .02), (-4.6, Z + .3)], .12, 'paint'); tailplane(h, 2.35, -4.9, 1.70, 1.05, Z + .46); tailwheel(h, -4.9, Z, Z - .50, .14); h.beam((-3.6, 0, Z - .24), (-5.5, 0, Z + .02), .06, .05, 'steel')
    bomb(h, (.35, 0, Z - .82), .19, 1.7); propeller(g, (3.56, 0, Z), 1.72, blades=3, spin=(.24, .14), chord=.25); stands(h, 1.15, 12); g.place('seat_1', (.3, 0, Z)); g.place('seat_2', (-2.0, 0, Z), (-1, 0, 0)); g.place('muzzle_mg', (-2.9, 0, Z + .8), (-1, 0, .3)); g.place('bomb', (.3, 0, Z - 1.0))
    return exact(g, 10.85, 14.08).build('aircraft')


ALL = dict(swordfish=swordfish, skua=skua)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL:
        if '--look' in sys.argv: check.run(ALL[f], kind='aircraft'); continue
        from common import scene, finish
        scene.clean(); m = ALL[f](); finish([m.collection], 'ships', name=m.name, kind='aircraft', size=1024)
