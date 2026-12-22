"""What horses draw in the French army of 1936 to 1940: the limber of the 75, the company's wagon, the rolling kitchen. Built with the parts of the horse carts in tools/assets/guns (kit.py, wagons.py, limbers.py).
Run: tools/assets/blender tools/assets/allies/horse_fr.py limber|wagon|wagon_1|kitchen [--look]

Limber of the 75 mm Mle 1897: wheels 1.34 m, track 1.52 m like the gun's (guns/field.py); the steel chest opens to the rear with two doors, three men ride on it. Chest: read off photographs, +-6 cm
Wagon: the four-wheeled fourgon of the train, box and canvas, small wheels in front (1.00 m) and large ones behind (1.40 m). Measures from photographs beside horses, +-8 cm
Kitchen: the cuisine roulante on four wooden wheels, two round boilers one behind the other, the chimney in front of them; +-8 cm
The harness stands where the others have it (guns/wagons.py): the first pair 3.0 m before a wagon, 2.3 m before the limber's axle."""
import sys, os; HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, '..', 'guns'))
from kit import *
from pieces import *
from wagons import running_gear, tub, tilt, bench, stuffs, load
from limbers import shafts, axle, seat_on_top, lid, chimney, wooden
import mats, check

COAT = mats.FRENCH


def limber():
    g = Model('LimberFrench', stuffs(COAT)); h = g.part('hull'); r, track, wood = .67, .76, 'paint'
    axle(h, r, track, wood); shafts(g, h, r, 'woodpaint')
    for s in (-1, 1): h.beam((-.52, s * .40, r + .08), (.52, s * .40, r + .08), .06, .08, wood)
    h.beam((-.62, 0, r + .02), (.05, 0, r + .02), .11, .08, 'steel'); h.box(-.70, -.60, -.05, .05, r - .10, r + .04, 'steel', .015); h.beam((-.68, 0, r - .06), (-.74, 0, r + .06), .035, .035, 'steel')
    x0, x1, z0, z1, y = -.46, .30, r + .06, 1.34, .54                                                            # higher and shorter than the German one
    h.box(x0, x1, -y, y, z0, z1, 'paint', .02); h.box(x0 - .012, x1 + .012, -y - .012, y + .012, z1, z1 + .03, 'paint', .01)
    for s in (-1, 1):                                                                                           # the doors behind, with their long hinges and the bar that shuts them
        h.box(x0 - .018, x0, s * .015, s * (y - .02), z0 + .03, z1 - .03, 'paint2', .008)
        for z in (z0 + .12, z1 - .12): h.box(x0 - .028, x0 - .018, s * .22, s * (y - .02), z - .018, z + .018, 'steel')
        h.sweep([(x0 + .08, s * (y + .005), z1 - .06), (x0 + .08, s * (y + .06), z1 - .02), (x0 + .08, s * (y + .06), z1 + .20), (x1 - .06, s * (y + .06), z1 + .20), (x1 - .06, s * (y + .06), z1 - .02), (x1 - .06, s * (y + .005), z1 - .06)], .012, 'steel', 5)
        h.rivets([(x, s * (y + .001), z) for x in (x0 + .05, x1 - .05) for z in (z0 + .06, (z0 + z1) / 2, z1 - .06)], (0, s, 0), .012, 'paint')
    h.box(x0 - .04, x0 - .02, -.035, .035, z0 + .06, z1 - .06, 'steel'); seat_on_top(h, x0 + .08, x1 - .06, y - .05, z1 + .03, back=False)
    h.lathe([(0, .085), (y * 1.7, .085)], 8, 'canvas', at(x0 - .10, y * .85, z1 - .02, rz=-90))                  # a rolled cover behind the seat
    h.box(x1 + .02, x1 + .32, -.54, .54, r + .10, r + .125, 'oldwoody')                                          # footboard
    h.hexa([(x1 + .32, -.54, r + .125), (x1 + .345, -.54, r + .125), (x1 + .345, .54, r + .125), (x1 + .32, .54, r + .125)], [(x1 + .42, -.54, r + .34), (x1 + .445, -.54, r + .34), (x1 + .445, .54, r + .34), (x1 + .42, .54, r + .34)], 'oldwoody')
    w = g.part('wheel_l1', (0, track, r), 'hull'); wooden(w, r); g.copy(w, 'wheel_r1', (0, -track, r), 180)
    g.place('tow', (-.70, 0, r - .04), (-1, 0, 0))
    for i, q in enumerate((.36, 0, -.36)): g.place(f'seat_{i + 1}', ((x0 + x1) / 2 + .02, q, z1 + .08))
    return g.build()


def wagon(name='WagonFrench', cargo='tilt'):
    g = Model(name, stuffs(COAT)); h = g.part('hull')
    running_gear(g, h, 1.12, -.92, .50, .70, .78, lambda w, r: wood_wheel(w, r, .06, 'woodpaint', 12 if r < .6 else 14, .08, .28, four=True), bed=.98, half=.44)
    x0, x1, z0, z1, y = -1.72, 1.10, 1.00, 1.56, .60
    tub(h, x0, x1, z0, z1, y, y + .02, 'woodpaint', boards=3, posts=5, lean=.02)
    for s in (-1, 1): h.box(x0, x1 + .05, s * (y + .02) - .02, s * (y + .02) + .05, z1, z1 + .05, 'woodpaint')   # the rail on which the bows stand
    if cargo == 'tilt': tilt(h, x0 - .06, 1.02, y + .03, z1 + .04, 2.36, bows=5, square=3.2, skirt=.12)
    else: load(h, x0 + .08, x1 - .10, y - .06, z0 + .05, 23, ('wood', 'canvas', 'wood', 'oldwood'), 2)
    bench(h, 1.30, 1.42, .56)
    h.box(1.44, 1.78, -.52, .52, 1.00, 1.025, 'oldwoody')
    h.hexa([(1.78, -.52, 1.025), (1.805, -.52, 1.025), (1.805, .52, 1.025), (1.78, .52, 1.025)], [(1.90, -.52, 1.28), (1.925, -.52, 1.28), (1.925, .52, 1.28), (1.90, .52, 1.28)], 'oldwoody')
    for s in (-1, 1): h.beam((1.05, s * .40, .98), (1.80, s * .40, 1.0), .05, .05, 'woodpaint'); h.beam((x0, s * .42, .98), (x0 - .36, s * .42, .98), .04, .04, 'steel')
    h.box(x0 - .38, x0 - .05, -.50, .50, 1.0, 1.02, 'oldwoody'); h.box(x0 - .34, x0 - .08, -.46, .10, 1.02, 1.24, 'straw', .05)       # fodder on the rack behind
    h.lathe([(0, .11), (.26, .14)], 9, 'steel', at(-.05, -.60, .62, ry=-90)); h.tube((-1.2, y + .08, 1.30), (.45, y + .08, 1.30), .017, 'wood', n=5); h.box(.40, .70, y + .07, y + .09, 1.21, 1.39, 'steel')
    h.lathe([(0, .05), (.03, .075), (.16, .075), (.20, .04), (.24, .03)], 8, 'steel', at(1.36, -.76, 1.20, ry=-90)); h.beam((1.36, -.62, 1.36), (1.36, -.76, 1.44), .015, .015, 'steel')
    g.place('seat_1', (1.30, .28, 1.455)); g.place('seat_2', (1.30, -.28, 1.455))
    return g.build('vehicle')


def kitchen():
    g = Model('KitchenFrench', stuffs(COAT)); g.materials['stove'] = lambda: mats.mat.steel((.19, .185, .18), 'stove', .62, .25, .25); h = g.part('hull')
    running_gear(g, h, 1.05, -1.05, .50, .64, .78, lambda w, r: wood_wheel(w, r, .06, 'woodpaint', 12, .085, .28, four=True), bed=.76, half=.40, brake=False)
    for x, r in ((-1.42, .37), (-.62, .33)):                                                                    # two boilers standing in their jackets
        h.lathe([(0, r * .92), (.05, r), (.60, r), (.62, r * 1.05), (.66, r * 1.05), (.67, r * .96)], 16, 'paint', at(x, 0, .74, ry=-90)); lid(h, x, 0, 1.41, r * .92)
        for s in (-1, 1): h.lathe([(0, .02), (.06, .02)], 6, 'brass', at(x, s * r, .86, rz=90 * s))
    h.box(-1.86, -.22, -.36, .36, .56, .80, 'stove', .015); h.box(-1.02, -.98, -.30, .30, .80, 1.20, 'paint2')     # the hearth under both
    h.box(-1.88, -1.86, -.24, .24, .60, .78, 'stove'); h.box(-1.895, -1.88, -.05, .05, .68, .71, 'steel')
    chimney(h, -.12, 0, 1.05, 2.46, .085, True); h.box(-.24, .02, -.14, .14, .80, 1.06, 'stove', .02)
    for s in (-1, 1): h.box(-1.80, -.30, s * .42 - .03, s * .42 + .03, .74, .80, 'paint', .008); h.box(-1.20, -.86, s * .40, s * .56, .82, 1.12, 'paint2', .012)      # side boxes for coal
    h.box(-2.24, -1.90, -.46, .46, .60, .625, 'oldwoody'); [h.beam((-1.80, s * .40, .76), (-2.24, s * .40, .60), .03, .04, 'steel') for s in (-1, 1)]
    h.tube((-1.9, -.60, 1.18), (-.7, -.60, 1.18), .016, 'wood', n=5); h.lathe([(0, .07), (.02, .10), (.07, .10)], 8, 'steel', at(-1.92, -.60, 1.18))
    h.box(.58, 1.34, -.55, .55, .82, 1.26, 'paint', .02); h.box(.57, 1.35, -.56, .56, 1.26, 1.29, 'paint2', .008)
    for q in (-.3, .3): h.box(1.34, 1.352, q - .03, q + .03, 1.13, 1.27, 'steel')
    bench(h, 1.14, 1.32, .52, mat='leather'); h.box(1.36, 1.68, -.48, .48, .86, .885, 'oldwoody')
    h.lathe([(0, .16), (.04, .19), (.42, .19), (.46, .15)], 10, 'steel', at(.40, .24, .84, ry=-90)); h.lathe([(0, .16), (.04, .19), (.42, .19), (.46, .15)], 10, 'steel', at(.40, -.24, .84, ry=-90)); h.box(.20, .60, -.48, .48, .80, .84, 'oldwood')      # milk cans for wine and coffee
    g.place('seat_1', (1.14, .26, 1.36)); g.place('seat_2', (1.14, -.26, 1.36)); g.place('smoke', (-.12, 0, 2.46), (0, 0, 1)); g.place('crew_1', (-2.40, .15, 0)); g.place('crew_2', (-1.0, -1.35, 0), (0, 1, 0))
    return g.build('vehicle')


ALL = dict(limber=limber, wagon=wagon, wagon_1=lambda: wagon('WagonFrench.1', 'boxes'), kitchen=kitchen)
def run(f, kind='gun', **k):
    """as guns/check.py does it, but what comes out belongs to the allies"""
    if '--look' in sys.argv: return check.run(f, kind=kind, **k)
    from common import scene, finish
    scene.clean(); m = f(); finish([m.collection], 'allies', name=m.name, kind=kind, size=k.get('size', 1024))


if __name__ == '__main__':
    for n in [a for a in sys.argv if a in ALL] or ALL: run(ALL[n])
