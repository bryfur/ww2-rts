"""The coats and stuffs of guns and carts; the asset lead's common.mat makes the nodes. Colours as on the screen."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from common import mat

# Germany, September 1939: dark grey, on a third of the surface dark brown (order of 1938, until July 1940). Shades: those of the
# vehicles (tools/assets/axis/paint.py), so that a gun and its tractor match.
GREY, BROWN = (.325, .335, .340), (.345, .295, .255)                       # darker than the tanks' (.375, .392, .400): theirs loses to dirt and rows of small things, a shield is one bright plate; the engine adds the dirt
POLISH_SAND, POLISH, POLISH_BROWN, SOVIET, FRENCH, BRITISH = (.625, .575, .440), (.375, .400, .265), (.345, .270, .210), (.31, .36, .22), (.36, .39, .29), (.40, .39, .27)

def coats(rgb, spots=None, share=.33, seed=0, size=2.0, wear=.30, dust=.12, mud=.45):
    dark = tuple(v * .84 for v in rgb)
    return dict(
        paint=lambda: mat.paint(rgb, 'paint', wear, dust, mud=mud, patches=spots if isinstance(spots, list) else [(spots, share, size)] if spots else None, seed=seed),
        paint2=lambda: mat.paint(dark, 'paint2', wear, dust, mud=mud),
        wheel=lambda: mat.paint(rgb, 'wheel', wear * .7, dust * .8, mud=mud),                                   # one colour: patches on a rim look like rust
        steel=lambda: mat.steel((.27, .275, .285), 'steel', .42, .12, .25, mud),
        bright=lambda: mat.steel((.55, .55, .55), 'bright', .32, .05, .15),
        bore=lambda: mat.steel((.05, .05, .055), 'bore', .8, 0, 0),
        rubber=lambda: mat.rubber(),
        wood=lambda: mat.wood((.48, .385, .275)), oldwood=lambda: mat.wood((.43, .38, .31), 'oldwood'), oldwoody=lambda: mat.wood((.43, .38, .31), 'oldwoody', 'y'),
        woody=lambda: mat.wood((.48, .385, .275), 'woody', 'y'), woodz=lambda: mat.wood((.48, .385, .275), 'woodz', 'z'),
        leather=lambda: mat.leather((.27, .19, .13)),
        canvas=lambda: mat.canvas((.50, .49, .40)), shade=lambda: mat.cloth((.17, .16, .13), 'shade', dirt=.1), rope=lambda: mat.rope(),
        brass=lambda: mat.steel((.68, .55, .30), 'brass', .38, 0, .15),
        white=lambda: mat.marking(), red=lambda: mat.marking((.58, .16, .12), 'red'),
        glass=lambda: mat.glass(), straw=lambda: mat.cloth((.66, .57, .36), 'straw', folds=1.6))
