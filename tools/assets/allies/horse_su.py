"""What horses draw in the Red Army of 1936 to 1941: the wagon for a pair and the field kitchen. Built with the parts of the horse carts in tools/assets/guns. The limber is guns/limbers.py soviet.
Run: tools/assets/blender tools/assets/allies/horse_su.py wagon|wagon_1|wagon_2|kitchen [--look]

Wagon: a plain long box of boards that lean out a little, painted green, no canvas on bows but a tarpaulin over the load; wheels 0.94 m in front, 1.10 m behind.
Kitchen: a fore cart with chests and a hind cart with one large boiler of some 200 litres in a round jacket and a small one for water beside the chimney, on four wooden wheels.
Both from what I remember of photographs; no measured source: guesses within some 10 cm. The harness stands where the others have it."""
import sys, os; HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, '..', 'guns')); sys.path.append(HERE)
from kit import *
from pieces import *
from wagons import running_gear, tub, bench, stuffs, load, heap
from limbers import lid, chimney
from horse_fr import run
import mats

COAT = mats.SOVIET


def wagon(name='WagonSoviet', cargo='tarp'):
    g = Model(name, stuffs(COAT)); h = g.part('hull')
    running_gear(g, h, 1.05, -1.05, .47, .55, .75, lambda w, r: wood_wheel(w, r, .058, 'woodpaint', 12, .08, .29, four=True), bed=.76, half=.40)
    tub(h, -1.80, 1.48, .78, 1.20, .46, .64, 'woodpaint', boards=2, posts=5, lean=.10)
    for s in (-1, 1): h.box(-1.86, 1.54, s * .665 - .03, s * .665 + .03, 1.20, 1.245, 'woodpaint')
    if cargo == 'tarp': heap(h, -1.80, .98, .64, 1.18, .42, 'canvas', 15, .05, 3)
    elif cargo == 'boxes': load(h, -1.74, .92, .54, .82, 31, ('wood', 'wood', 'canvas', 'oldwood'), 2)
    else: heap(h, -1.86, 1.00, .78, 1.16, .74, 'straw', 19, .08, 2)
    h.box(1.08, 1.40, -.60, .60, 1.235, 1.27, 'oldwoody'); h.box(1.50, 1.74, -.42, .42, .80, .825, 'oldwoody')     # a board across for the driver
    h.box(1.06, 1.38, -.30, .30, 1.27, 1.33, 'canvas', .025)                                                     # a folded sack on it
    h.tube((-1.2, .74, 1.06), (.5, .74, 1.06), .017, 'wood', n=5); h.box(.44, .72, .73, .75, .98, 1.15, 'steel'); h.lathe([(0, .11), (.26, .14)], 9, 'steel', at(-.10, -.58, .48, ry=-90))
    g.place('seat_1', (1.22, .24, 1.33)); g.place('seat_2', (1.22, -.26, 1.33))
    return g.build('vehicle')


def kitchen():
    g = Model('KitchenSoviet', stuffs(COAT)); g.materials['stove'] = lambda: mats.mat.steel((.19, .185, .18), 'stove', .62, .25, .25); h = g.part('hull')
    running_gear(g, h, 1.05, -1.05, .52, .62, .78, lambda w, r: wood_wheel(w, r, .06, 'woodpaint', 12, .085, .28, four=True), bed=.74, half=.40, brake=False)
    X = -1.08
    h.lathe([(0, .40), (.06, .49), (.56, .52), (.60, .55), (.65, .55), (.66, .50)], 18, 'paint', at(X, 0, .72, ry=-90)); lid(h, X, 0, 1.38, .46)
    for z in (.92, 1.18): h.ring((X, 0, z), (0, 0, 1), .505, .012, 'paint2', 18, 4)
    h.box(X - .46, X + .44, -.34, .34, .48, .76, 'stove', .02); h.box(X - .485, X - .46, -.20, .20, .54, .72, 'stove'); h.box(X - .50, X - .485, -.05, .05, .62, .65, 'steel')
    h.lathe([(0, .17), (.04, .19), (.46, .19), (.50, .14), (.52, 0)], 12, 'paint2', at(-.36, .26, .84, ry=-90)); h.lathe([(0, .02), (.07, .02)], 6, 'brass', at(-.36, .45, .92, rz=90))      # hot water
    chimney(h, -.34, -.20, .92, 2.30, .078, False); h.beam((X + .40, -.12, .98), (-.34, -.20, 1.0), .14, .14, 'stove')
    for s in (-1, 1): h.box(-1.86, -.12, s * .44 - .03, s * .44 + .03, .72, .78, 'paint', .008); h.box(X - .28, X + .28, s * .54, s * .68, .80, .84, 'paint2')      # shelves on which the cook sets his pails
    h.box(-2.10, -1.72, -.44, .44, .56, .585, 'oldwoody'); [h.beam((-1.74, s * .38, .74), (-2.10, s * .38, .56), .03, .04, 'steel') for s in (-1, 1)]
    for s in (0, 1): h.lathe([(0, .11), (.24, .14)], 9, 'steel', at(X - .13 + .28 * s, -.61, .84, ry=-90))
    h.box(.50, 1.38, -.52, .52, .82, 1.22, 'paint', .02); h.box(.49, 1.39, -.53, .53, 1.22, 1.25, 'paint2', .008)
    for q in (-.3, .3): h.box(.488, .50, q - .03, q + .03, 1.08, 1.22, 'steel')
    bench(h, 1.20, 1.28, .50, back=False); h.box(1.40, 1.68, -.46, .46, .84, .865, 'oldwoody')
    h.lathe([(0, .10), (.05, .17), (.62, .18), (.74, .09)], 8, 'canvas', at(.70, -.34, 1.40, rz=88))
    g.place('seat_1', (1.20, .24, 1.32)); g.place('seat_2', (1.20, -.24, 1.32)); g.place('smoke', (-.34, -.20, 2.30), (0, 0, 1)); g.place('crew_1', (-2.28, .15, 0)); g.place('crew_2', (-1.05, -1.35, 0), (0, 1, 0))
    return g.build('vehicle')


ALL = dict(wagon=wagon, wagon_1=lambda: wagon('WagonSoviet.1', 'boxes'), wagon_2=lambda: wagon('WagonSoviet.2', 'hay'), kitchen=kitchen)
if __name__ == '__main__':
    for n in [a for a in sys.argv if a in ALL] or ALL: run(ALL[n])
