"""Ambulances of France, Britain and the Red Army: a closed box on the lorry of the army. Plain white panels on the sides, the doors and the roof; the red cross itself is left out on purpose, its use is protected by law
(as on axis/ambulances.py).
Run: tools/assets/blender tools/assets/allies/ambulances.py French|British|Soviet [--look]

The lorries are those of trucks_fr.py (Citroën 23), trucks_uk.py (Bedford OY) and trucks_su.py (GAZ-AA); the boxes are free compositions after what I remember of photographs: no single type, heights +-10 cm.
The British army's Austin K2 had such a box on a chassis of nearly the Bedford's size."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from wheeled import *; from fit import *
import mats, sheet, trucks_fr, trucks_uk, trucks_su, british


def van(m, x0, x1, w, z0, z1, windows=1, n=4):
    """a closed body from the stern x0 to x1: a rounded roof, small high windows, two doors behind"""
    zs = z1 - .26; half = [(w, z0), (w, zs)] + [(w - .22 + .22 * math.cos(math.pi / 2 * i / n), zs + .20 * math.sin(math.pi / 2 * i / n)) for i in range(1, n)] + [(w * .55, z1 - .03), (0, z1)]
    ring = half + [(-y, z) for y, z in half[-2::-1]]
    with m.core(): m.loft([[(x, y, z) for y, z in ring] for x in (x0, x1)], (True, True)); m.poly([(x0, w, z0), (x1, w, z0), (x1, -w, z0), (x0, -w, z0)])
    zm = (z0 + zs) / 2; l = x1 - x0; c = (x0 + x1) / 2
    with m.drawn():
        for s in (1, -1):
            with m.frame((c, s * w, zm), (-s, 0, 0), (0, s, 0)):
                with m.of('white'): m.poly([(-.46, -.46, .006), (.46, -.46, .006), (.46, .46, .006), (-.46, .46, .006)])
                for k in ((-1, 1) if windows > 1 else (-1,)):
                    x = k * l * .34 * s
                    with m.of('dark'): m.poly([(x - .27, .14, .006), (x + .27, .14, .006), (x + .27, .48, .006), (x - .27, .48, .006)])
                    with m.of('glass'): m.poly([(x - .23, .18, .009), (x + .23, .18, .009), (x + .23, .44, .009), (x - .23, .44, .009)])
                with m.of('dark'): m.poly([(-l / 2 + .02, -.60, .006), (l / 2 - .02, -.60, .006), (l / 2 - .02, -.585, .006), (-l / 2 + .02, -.585, .006)])
        with m.frame((x0, 0, zm), (0, -1, 0), (-1, 0, 0)):
            with m.of('dark'): m.poly([(-.008, z0 - zm + .05, .006), (.008, z0 - zm + .05, .006), (.008, zs - zm, .006), (-.008, zs - zm, .006)])
            for s in (1, -1):
                with m.of('white'): m.poly([(s * w * .5 - .26, -.42, .006), (s * w * .5 + .26, -.42, .006), (s * w * .5 + .26, .10, .006), (s * w * .5 - .26, .10, .006)])
                with m.of('glass'): m.poly([(s * w * .5 - .20, .20, .006), (s * w * .5 + .20, .20, .006), (s * w * .5 + .20, .46, .006), (s * w * .5 - .20, .46, .006)])
        with m.of('white'): m.poly([(c - .42, -w * .54, z1 + .004 - .022), (c + .42, -w * .54, z1 - .018), (c + .42, 0, z1 + .008), (c - .42, 0, z1 + .008)]); m.poly([(c - .42, 0, z1 + .008), (c + .42, 0, z1 + .008), (c + .42, w * .54, z1 - .018), (c - .42, w * .54, z1 - .018)])
    with m.fine():
        for s in (1, -1): m.tube([(x0 - .02, s * .08, zm - .10), (x0 - .05, s * .08, zm - .10), (x0 - .05, s * .08, zm + .06)], .010, 4)
        for x in (x0 + .6, x1 - .6):
            with m.at((x, 0, z1 - .01)): m.lathe([(.10, 0), (.10, .05), (.15, .08), (.15, .10), (0, .12)], 10)      # ventilators
    with m.of('wood'): m.box(x0 - .30, x0 - .04, -.55, .55, z0 - .42, z0 - .38)
    with m.fine(): [m.tube([(x0 - .02, y, z0), (x0 - .20, y, z0 - .38)], .014, 4) for y in (-.45, .45)]


def make(kind='French'):
    if kind == 'Soviet':
        M = trucks_su.make('SovietTruck.1'); van(M.parts['hull'], -2.74, .24, 1.06, 1.00, 2.52)
    elif kind == 'British':
        M = Model('x', mats.common({'paint': british.paint(137.0, 1.5, mud_top=.85)})); trucks_uk.oy(M, False); van(M.parts['hull'], -3.13, .53, 1.12, 1.09, 2.78, 2)
        M.most = {('hull', 1): 1600, ('hull', 2): 440}
    else:
        M = Model('x', mats.common({'paint': mats.paint(trucks_fr.FRENCH, wear=.35, dust=.6, mud_top=.8)})); trucks_fr.citroen(M, False); van(M.parts['hull'], -2.57, .13, 1.00, .99, 2.44)
        M.most = {('hull', 1): 1500, ('hull', 2): 420, ('hull', 3): 74}
    M.name = 'Ambulance' + kind; M.places = [p for p in M.places if p[0] != 'load']                             # the game puts no crates into it
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    k = [a for a in sheet.args() if a in ('French', 'British', 'Soviet')]; sheet.done(make(k[0] if k else 'French'), 5.6)
