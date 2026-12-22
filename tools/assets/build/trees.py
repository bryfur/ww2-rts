# The trees of Europe as our game needs them: for each kind some that stand free (field), some grown in a wood (wood) and some young.
# Sizes: heights are those the map sets out for (Spruce 17 m, Pine 15.5, Broadleaf 13, Birch 13, Poplar 21, Bush 2.2), 15 % either way.
# Crown to stem: open-grown oak has a crown 24 to 27 times as wide as its stem (Coombes and others 2019, Forestry); in a wood half of that.
# The first of each kind is photographed from above for the farthest level, the second likewise ('top1').
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tree import *

def pine_lumps(h, wide, seed=0):                                        # an umbrella of a few clumps high on a bare stem
    def f(r): return [(0, 0, h - 1.7, wide * .24, 1.5)] + [(math.cos(a) * d, math.sin(a) * d, h - z, q, q * .62) for i in range(6) for a, d, z, q in ((i * 2.4 + r.uniform(-.4, .4) + seed, wide * r.uniform(.20, .34), 1.4 + i * .62 + r.uniform(0, .4), wide * r.uniform(.15, .21)),)]
    return f
TREES = {
 'Oak_field_1': lambda: Crown(11, 'oak', 14.5, 2.6, 13.5, .33, 2.6, n=9, flat=.95, egg=.42, N=900, card=1.5, limb=.07, count=(900, 250, 50)),
 'Oak_wood_1': lambda: Crown(12, 'oak', 14.8, 5.6, 8.0, .20, 6.2, n=7, flat=1.0, egg=.5, N=720, card=1.35, limb=.05, top='top1', count=(700, 190, 42)),
 'Oak_field_2': lambda: Crown(13, 'oak', 13.0, 2.2, 12.6, .31, 2.2, n=8, flat=.9, egg=.40, N=850, card=1.5, limb=.07, lean=(.5, .2), count=(880, 240, 48)),
 'Oak_young_1': lambda: Crown(14, 'oak', 8.0, 1.6, 4.8, .10, 1.8, n=6, egg=.45, N=380, card=1.15, limb=.03, count=(420, 130, 30)),
 'Birch_field_1': lambda: Crown(21, 'birch', 14.0, 2.6, 6.4, .14, 7.0, n=9, flat=1.15, egg=.42, N=620, card=1.35, droop=1.0, up=.5, limb=.028, count=(620, 190, 38), sway=1.3),
 'Birch_wood_1': lambda: Crown(22, 'birch', 14.4, 5.2, 4.8, .11, 8.0, n=7, flat=1.3, egg=.45, N=430, card=1.3, droop=.8, up=.5, limb=.028, top='top1', count=(460, 150, 30), sway=1.3),
 'Pine_wood_1': lambda: Crown(31, 'pine', 16.0, 10.0, 5.6, .16, 11.5, lum=pine_lumps(16, 5.6), N=420, card=1.25, droop=.05, up=.15, limb=.03, count=(400, 110, 28), face=.5),
 'Pine_field_1': lambda: Crown(32, 'pine', 13.0, 4.6, 8.6, .21, 6.0, lum=pine_lumps(13, 8.6, 2), N=520, card=1.35, droop=.05, up=.2, limb=.035, count=(600, 180, 38), face=.5, top='top1'),
 'Spruce_wood_1': lambda: Spire(41, 'spruce', 17.5, 3.0, 5.6, .17, card=1.15, count=(760, 230, 50), limb=.03),
 'Spruce_field_1': lambda: Spire(42, 'spruce', 16.0, .6, 7.0, .19, card=1.25, count=(740, 230, 52), limb=.03, top='top1'),
}
def build(only=None): return {n: model(n, f().levels(), 'trees', 'trees') for n, f in TREES.items() if not only or n in only}
def of(kind): return [n for n, f in TREES.items() if n.split('_')[0].lower() == kind]
if __name__ == '__main__': start(); export('trees', build().values(), 'tree', 'trees')
