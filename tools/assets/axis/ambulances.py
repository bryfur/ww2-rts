"""Ambulances: a closed box on the lorry of the army, with plain white panels on the sides, the doors and the roof. The red cross itself is left out on purpose: its use is protected by law."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from parts import *
from cars import *


def van(h, x0, x1, hw, z0, zt, windows=2):
    """A closed body of sheet metal over a lorry's bed: rounded roof, small high windows, two doors at the back, a white panel each side and on the roof."""
    L = h.v.level; zs = zt - .30; n = {0: 4, 1: 2}.get(L, 1)
    half = [(hw, z0), (hw, zs)] + [(hw - .24 + .24 * math.cos(math.pi / 2 * i / (n + 1)), zs + (zt - .06 - zs) * math.sin(math.pi / 2 * i / (n + 1))) for i in range(1, n + 1)] + [(hw * .55, zt - .02), (0, zt)]
    full = half + [(-y, z) for y, z in reversed(half[:-1])]
    h.loft([[(x, y, z) for y, z in full] for x in (x0, x1)], 'paint', 3, 'both', True)
    if L: return
    zm = (z0 + zs) / 2; l = x1 - x0
    for s in h.mirror():
        with h.at(frame((x0 + l / 2, hw + .001, zm), (0, 1, 0))):
            h.poly([(-.50, -.46, .004), (.50, -.46, .004), (.50, .54, .004), (-.50, .54, .004)], 'white', -1)
            for i in range(windows): x = (-1, 1)[i] * l * .33; h.poly([(x - .26, .32, .004), (x + .26, .32, .004), (x + .26, .62, .004), (x - .26, .62, .004)], 'glass', -1); h.rect(.55, .33, x, .47, w=.018, z=.006)
            h.line([(-l / 2 + .02, -.62), (l / 2 - .02, -.62)], .012, closed=False)
            for x in (-l * .47, -l * .16, l * .16, l * .47): h.line([(x, -.60), (x, zs - zm)], .006, closed=False)
    with h.at(frame((x0 - .001, 0, zm), (-1, 0, 0))):
        h.line([(0, z0 - zm + .05), (0, zs - zm + .12)], .012, closed=False); h.rect(hw * 1.72, zs - z0 - .02, 0, .02)
        for s in (1, -1):
            h.poly([(s * .46 - .22, .34, .004), (s * .46 + .22, .34, .004), (s * .46 + .22, .62, .004), (s * .46 - .22, .62, .004)], 'glass', -1); h.rect(.46, .30, s * .46, .48, w=.016, z=.006)
            h.poly([(s * .46 - .30, -.42, .004), (s * .46 + .30, -.42, .004), (s * .46 + .30, .20, .004), (s * .46 - .30, .20, .004)], 'white', -1); h.box(s * .10 - .03, s * .10 + .03, -.02, .02, 0, .04, 'steel', -1, 'z-')
    h.box(x0 - .25, x0, -.55, .55, z0 - .34, z0 - .30, 'dark', 0); [h.box(x0 - .20, x0 - .15, y - .02, y + .02, z0 - .32, z0, 'dark', 0) for y in (-.45, .45)]
    with h.at(frame((x0 + l / 2, 0, zt + .001), (0, 0, 1), (1, 0, 0))): h.poly([(-.42, -.70, .002), (.42, -.70, .002), (.42, .70, .002), (-.42, .70, .002)], 'white', -1)
    for x in (x0 + .7, x1 - .7): h.lathe([(0, .11), (.05, .11), (.08, .15), (.10, .15), (.11, 0)], 10, (x, 0, zt - .01), lod=0)


def german(v):
    from lorries import blitz
    blitz(v, 'none'); van(v.part('hull'), -3.03, .0, 1.15, .98, 2.72)
def polish(v):
    from polish import fiat
    fiat(v, 'none'); van(v.part('hull'), -2.91, .0, 1.07, 1.06, 2.70)


KINDS = {'Ambulance': (german, 'field', (4.4, 2.6, .1)), 'AmbulancePolish': (polish, 'polish_green', (7.1, 3.8, .5))}
