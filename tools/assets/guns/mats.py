"""The coats and stuffs of guns and carts; the asset lead's common.mat makes the nodes. Colours as on the screen."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
if not os.path.isdir(sys.path[0] + '/common'): sys.path.insert(0, '/home/bryan/devel/git/ww2-trees/assets/tools/assets')      # until the lead's first commit
from common import mat

# Germany, September 1939: dark grey, on a third of the surface dark brown (order of 1938, until July 1940). Shades: ours, agreed with src/units/models.cpp.
GREY, BROWN = (.33, .35, .37), (.35, .29, .25)
POLISH, POLISH_BROWN, SOVIET, FRENCH, BRITISH = (.38, .38, .24), (.34, .25, .17), (.31, .36, .22), (.36, .39, .29), (.40, .39, .27)

def coats(rgb, spots=None, share=.33, seed=0, size=1.1, wear=.45, dust=.45):
    dark = tuple(v * .84 for v in rgb)
    return dict(
        paint=lambda: mat.paint(rgb, 'paint', wear, dust, patches=[(spots, share, size)] if spots else None, seed=seed),
        paint2=lambda: mat.paint(dark, 'paint2', wear, dust),
        steel=lambda: mat.steel((.27, .275, .285), 'steel', .42, .12, .25),
        bright=lambda: mat.steel((.55, .55, .55), 'bright', .32, .05, .15),
        bore=lambda: mat.steel((.05, .05, .055), 'bore', .8, 0, 0),
        rubber=lambda: mat.rubber(),
        wood=lambda: mat.wood((.46, .33, .21)), oldwood=lambda: mat.wood((.42, .36, .29), 'oldwood'),
        woody=lambda: mat.wood((.46, .33, .21), 'woody', 'y'), woodz=lambda: mat.wood((.46, .33, .21), 'woodz', 'z'),
        leather=lambda: mat.leather((.27, .19, .13)),
        canvas=lambda: mat.canvas(), rope=lambda: mat.rope(),
        brass=lambda: mat.steel((.68, .55, .30), 'brass', .38, 0, .15),
        white=lambda: mat.marking(), red=lambda: mat.marking((.58, .16, .12), 'red'),
        glass=lambda: mat.glass(), straw=lambda: mat.cloth((.66, .57, .36), 'straw', folds=1.6))
