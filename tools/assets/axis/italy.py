"""Italy's lorries and staff cars: tools/assets/blender tools/assets/axis/italy.py ItalianTruck [look|check ...]; `wreck` before a name: burnt out. A script of its own, so that vehicle.py and all that hangs on it stays as it is.
ItalianTruck, .1: Lancia 3 Ro of 1938, the army's heavy lorry: 7.084 by 2.30 by 3.00 m (en.wikipedia); shape measured off a side view of the army's handbook, "Lancia 3 ro 05.JPG" (Commons, public domain): wheelbase 4.33 m, wheels 1.08 m.
ItalianTruck.2, .3: Fiat 626 NM of 1939, the cab over its engine: 6.21 by 2.18 by 2.675 m (en.wikipedia); shape off "Fiat 626 NM, Pritsche und Plane.jpg" (Commons, public domain): wheelbase 3.3 m, wheels .94 m. Fronts of both: FROM MEMORY (the grille's frame in lancia() and in fiat626(), and the cab's `rings`): replace them when a picture turns up.
Before 1938 the army had older ones (Lancia Ro, Fiat 18, SPA 25, OM Autocarretta); these stand in for them. ItalianCar: the army's Fiat 508 Balilla of 1932, a small open two-seater with its spare wheel on the mudguard: 3.14 by 1.40 by 1.53 m (en.wikipedia, Fiat 508); shape after "Fiat 508 Ballila Spider Militare 1932.jpg" there, a small picture.
ItalianCar.1: the open four-seater on the Fiat 508 C and 1100 of 1938 and after: 3.5 by 1.45 m, all of it FROM MEMORY (K1100): replace it when a drawing turns up. Colour: grey-green, by eye."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from parts import *
from cars import *
from lorries import wheels, underside, over, loads, flat_bonnet
from small_cars import car
import paint
paint.SCHEMES['italian'] = dict(c=((.330, .358, .312), (0, 0, 0), (0, 0, 0)), share=(0, 0), size=2, soft=.1)


def lancia(v, load='tilt'):
    h = v.part('hull'); L = v.level; ax = 2.58; k = dict(axles=[(ax, .92, 0), (-1.75, .88, .27)], r=.54, bed=(-3.5, 1.05), frame=.86, nose=3.42)
    wheels(v, k['axles'], .54, .22, holes=7, rim=.62); underside(h, k)
    flat_bonnet(h, [(2.10, .60, .90, 1.62, 1.86), (3.10, .42, .90, 1.60, 1.80)], 20)
    h.box(3.08, 3.20, -.46, .46, .86, 1.80, 'paint', 2, top=(3.08, 3.18, -.42, .42)); h.convex([(x, s * .42, 1.795) for x in (3.08, 3.18) for s in (1, -1)] + [(x, 0, 1.90) for x in (3.08, 3.18)], lod=1)
    with h.at(frame((3.201, 0, 1.33), (1, 0, 0))):
        h.poly([(-.36, -.42, .002), (.36, -.42, .002), (.35, .42, .002), (-.35, .42, .002)], 'gap', -1)
        for i in range(17): x = -.32 + .04 * i; h.box(x - .007, x + .007, -.41, .41, .002, .010, 'paint', -1, 'z-')
        h.box(-.02, .02, -.42, .42, .010, .02, 'paint', -1, 'z-'); h.rect(.76, .88, w=.03, mat='paint', z=.012)
    cab(h, [(1.14, 2.16, .96, .92), (1.14, 2.16, .96, 1.80), (1.14, 2.10, .94, 2.34), (1.12, 2.22, .94, 2.42), (1.18, 2.12, .82, 2.52), (1.32, 1.96, .55, 2.56)], corner=.08)
    for s in h.mirror():
        mudguard(h, [(3.24, .74), (3.20, 1.00), (3.00, 1.19), (2.60, 1.25), (2.22, 1.17), (1.98, .92), (1.80, .66)], .50, 1.14, .035, keep=(0, 2, 4, 6) if L else None)
        mudguard(h, over(-1.75, .57, 12, 168, 6, .56), .62, 1.15, .035, keep=(0, 2, 3, 5)); h.box(1.10, 1.95, .86, 1.12, .62, .66, 'dark', 1); h.box(.05, .80, .80, 1.10, .66, 1.02, 'paint', 1); h.box(-.75, -.05, .84, 1.08, .74, 1.02, 'boards', 1)
        h.box(2.08, 2.10, .98, 1.12, 1.92, 2.14, 'dark', 0)
    for s in (1, -1): headlamp(h, (3.26, s * .74, 1.12), .11, stalk=.10, lod=1); h.tube([(3.50, s * 1.08, .80), (3.50, s * 1.08, 1.45)], .011, 3, 'white', 0)
    bumper(h, 3.54, 1.12, .78, .12, bend=.02)
    with h.at(frame((3.542, .55, .78), (1, 0, 0))): number_plate(h, .30, .11)
    body(h, -3.54, 1.06, 1.13, 1.24, .60, 3, 6)
    if L < 2:
        h.lathe([(0, .50), (.05, .53), (.18, .53), (.20, .34), (.14, .30), (.14, 0)], v.seg(12), (-2.85, 0, .80), 'z', ['rubber'] * 3 + ['paint'] * 2, 0); h.tube([(-.70, -.92, .80), (-.05, -.92, .80)], .15, v.seg(8), 'paint', 1)
        for x in (-3.0, -.9, .6):
            for s in (1, -1): h.box(x - .04, x + .04, s * .46 - .05, s * .46 + .05, .92, 1.18, 'dark', 0, 'z+ z-')
        if load != 'open':
            for s in (1, -1): h.tube([(x, s * 1.165, 1.80 if i % 2 else 1.56) for i, x in enumerate([-3.45 + .375 * q for q in range(13)])], .008, 3, 'rope', -1, caps=False)          # the lacing of the sheet
    with h.at(frame((-3.56, .72, 1.02), (-1, 0, 0))): number_plate(h, .36, .16); h.box(.55, .65, -.04, .04, 0, .04, 'red', -1)
    loads(v, h, load, (-3.54, 1.06, 1.10, 1.24, 1.84), 2.98, 5, 'canvas')
    v.place('hitch', (-3.62, 0, .82), (-1, 0, 0)); v.place('exhaust', (-1.2, -.7, .6), (-1, -.3, 0)); v.place('seat_driver', (1.52, -.42, 1.55)); v.place('seat_1', (1.52, .42, 1.55))          # Italy's heavy lorries were steered from the right


def fiat626(v, load='tilt'):
    h = v.part('hull'); L = v.level; ax = 1.83; k = dict(axles=[(ax, .84, 0), (-1.46, .80, .24)], r=.47, bed=(-3.05, .90), frame=.78, nose=2.95)
    wheels(v, k['axles'], .47, .20, holes=6, rim=.62); underside(h, k)
    cab(h, [(.95, 2.95, .98, .74), (.95, 3.02, 1.04, 1.10), (.95, 3.00, 1.03, 1.68), (.98, 2.70, .95, 2.28), (1.02, 2.46, .84, 2.44), (1.20, 2.20, .55, 2.51)], corner=.34, sill=2)
    with h.at(frame((3.065, 0, 1.22), (1, 0, 0))):
        o = [(-.40, -.36, .004), (.40, -.36, .004), (.34, .34, .004), (-.34, .34, .004)]; h.poly(o, 'gap', -1); h.box(-.42, .42, -.38, .36, -.06, .003, 'paint', 1); h.line([q[:2] for q in o], .026, 'chrome', z=.016)
        for i in range(15): x = -.35 + .05 * i; h.box(x - .008, x + .008, -.34, .32, .004, .014, 'paint', -1, 'z-')
    for s in h.mirror():
        mudguard(h, [(2.62, .60), (2.52, .92), (2.24, 1.10), (1.82, 1.15), (1.42, 1.06), (1.14, .82), (.98, .50)], .60, 1.10, .06, keep=(0, 2, 4, 6) if L else None); mudguard(h, over(-1.46, .52, 10, 170, 6, .49), .58, 1.08, .035, keep=(0, 2, 3, 5))
        h.box(.05, .75, .74, 1.02, .56, .92, 'paint', 1); h.box(1.16, 1.66, .98, 1.08, .52, .56, 'dark', 1); h.box(2.66, 2.68, 1.02, 1.18, 1.86, 2.10, 'dark', 0); h.box(-2.95, -2.35, .72, 1.02, .80, 1.02, 'boards', 1)
    for s in (1, -1): headlamp(h, (3.08, s * .74, 1.02), .10, stalk=.06, lod=1); h.tube([(3.12, s * 1.0, .66), (3.12, s * 1.0, 1.25)], .010, 3, 'white', 0)
    bumper(h, 3.13, 1.02, .66, .13, bend=.14)
    with h.at(frame((3.14, 0, .68), (1, 0, 0))): number_plate(h, .30, .11)
    body(h, -3.08, .88, 1.07, 1.10, .66, 4, 5)
    if L < 2:
        for x in (-2.6, -.9, .5):
            for s in (1, -1): h.box(x - .04, x + .04, s * .42 - .05, s * .42 + .05, .82, 1.02, 'dark', 0, 'z+ z-')
        h.tube([(-.55, -.86, .72), (.0, -.86, .72)], .16, v.seg(8), 'paint', 1)
    with h.at(frame((-3.10, .70, .90), (-1, 0, 0))): number_plate(h, .34, .15); h.box(.52, .62, -.04, .04, 0, .04, 'red', -1)
    loads(v, h, load, (-3.08, .88, 1.04, 1.10, 1.76), 2.66, 5, 'canvas')
    v.place('hitch', (-3.15, 0, .74), (-1, 0, 0)); v.place('exhaust', (-1.0, -.6, .5), (-1, -.3, 0)); v.place('seat_driver', (2.05, -.45, 1.42)); v.place('seat_1', (2.05, .45, 1.42))


K508 = dict(fx=1.06, rx=-1.19, y=.58, r=.325, w=.12, z0=.42, hw=.64, bonnet=[(.34, .32, .40, .60, 1.00, 1.16), (.90, .88, .29, .60, .98, 1.13), (1.34, 1.29, .22, .52, .95, 1.10)], grille=(1.345, 1.30, .19, .18, .56, 1.03), bar='chrome',
    wing=[(.66, .56), (.46, .40)], lamp=(1.26, .38, .86), nose=1.50, tub=[(-1.56, .47, .50, .90), (-1.30, .56, .46, 1.05), (-.10, .63, .42, 1.09), (.34, .56, .44, 1.12), (.38, .42, .46, 1.12)], screen=.36, screenw=.52,
    seats=[(-.30, -.28, .42), (-.30, .28, .42)], top=(-.98, 1.10, .52, .42), doors=[(-.46, .20)], spare=[(.50, .69, .80, 'y')], louvres=14, holes=0)
K1100 = dict(fx=1.20, rx=-1.16, y=.62, r=.345, w=.14, z0=.42, hw=.68, bonnet=[(.52, .50, .42, .58, 1.00, 1.14), (1.05, 1.02, .32, .58, .97, 1.09), (1.56, 1.46, .20, .50, .90, 1.02)], grille=(1.565, 1.475, .17, .13, .50, .97), bar='chrome',
    wing=[(.82, .56), (.62, .40)], lamp=(1.44, .42, .82), nose=1.80, tub=[(-1.66, .44, .50, .90), (-1.40, .62, .46, 1.04), (.20, .67, .42, 1.06), (.52, .58, .44, 1.08), (.56, .44, .46, 1.08)], screen=.42, screenw=.56,
    seats=[(.02, -.31, .44), (.02, .31, .44), (-.84, .30, .48), (-.84, -.30, .48)], top=(-1.20, 1.09, .58, .48), doors=[(-.36, .32), (-1.12, -.46)], spare=[(-1.70, 0, .78, '-x')], louvres=16)
KINDS = {'ItalianTruck': (lancia, 'italian', (3, 1, 9)), 'ItalianTruck.1': (lambda v: lancia(v, 'open'), 'italian', (3, 2, 9)), 'ItalianTruck.2': (fiat626, 'italian', (3, 3, 9)), 'ItalianTruck.3': (lambda v: fiat626(v, 'open'), 'italian', (3, 4, 9)),
    'ItalianCar': (lambda v: car(v, K508), 'italian', (3, 5, 9)), 'ItalianCar.1': (lambda v: car(v, K1100), 'italian', (3, 6, 9))}
if __name__ == '__main__':
    args = sys.argv[sys.argv.index('--') + 1:]
    for n in [a for a in args if a in KINDS]:
        b, scheme, seed, *kind = KINDS[n]
        if 'wreck' in args: from wreck import wreck; make(n.split('.')[0] + '_wreck' + n[len(n.split('.')[0]):], wreck(b, n), scheme, seed, *kind, size=256)
        else: make(n, b, scheme, seed, *kind)
