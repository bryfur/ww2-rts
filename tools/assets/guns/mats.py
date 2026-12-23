"""The coats and stuffs of guns and carts; the asset lead's common.mat makes the nodes. Colours as on the screen."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from common import mat

# Germany, September 1939: dark grey, on a third of the surface dark brown (order of 1938, until July 1940). Shades: those of the
# vehicles (tools/assets/axis/paint.py), so that a gun and its tractor match.
GREY, BROWN = (.325, .335, .340), (.345, .295, .255)                       # darker than the tanks' (.375, .392, .400): theirs loses to dirt and rows of small things, a shield is one bright plate; the engine adds the dirt
POLISH_SAND, POLISH, POLISH_BROWN, SOVIET, FRENCH, BRITISH = (.625, .575, .440), (.375, .400, .265), (.345, .270, .210), (.31, .36, .22), (.36, .39, .29), (.40, .39, .27)
# the smaller armies: shades by eye after colour photographs of pieces in museums and a description or two, no colour charts
ITALIAN, BELGIAN, DUTCH, ROMANIAN, SWISS, YUGOSLAV, GREEK, NORWEGIAN = (.355, .385, .325), (.405, .395, .285), (.325, .355, .295), (.370, .370, .250), (.350, .375, .330), (.345, .375, .275), (.385, .380, .275), (.340, .370, .310)
CZECH = ((.345, .375, .240), [((.565, .490, .335), .33, 1.0), ((.330, .245, .185), .30, 1.0)])                 # green, ochre and brown in patches

def summer(rgb, name='paint', wear=.55, dust=.55, mud=.8, grease=(-.40, 1.0, .55), rough=.68):
    """One colour after a summer in the open, as a-allies' Soviet tanks wear it (allies/mats.py field()): bleached in large patches, dust run down the plates, bare steel on the edges, dirt from the ground up.
    grease: (x, height, how far) of the breech, round which hands and oil have made everything dark."""
    if not hasattr(mat, 'Nodes') or type(mat.Nodes).__name__ == 'function': return rgb                      # the preview without Blender
    n = mat.Nodes(name); c = n.tone(rgb, n.add(.86, n.mul(n.noise(1.1, 5), .30)))
    c = n.mix(c, (.47, .47, .33), n.mul(n.step(n.noise(1.5, 3, .55, n.at((1, 1, 1), (21, 4, 9))), .46, .66), .45))
    c = n.mix(c, tuple(v * .58 for v in rgb), n.mul(n.step(n.noise(2.6, 3, .55, n.at((1, 1, 1), (3, 33, 12))), .55, .72), .42))
    side = n.sub(1.0, n.step(n.math('ABSOLUTE', n.nz), .4, .8))
    c = n.mix(c, mat.DUST, n.mul(n.mul(side, n.step(n.noise(9, 3, .6, n.at((1, 1, .08))), .52, .70)), .40))
    if grease:
        gx, gz, r = grease; far = n.math('SQRT', n.add(n.add(n.math('POWER', n.sub(n.x, gx), 2.0), n.math('POWER', n.y, 2.0)), n.math('POWER', n.sub(n.z, gz), 2.0)))
        oil = n.mul(n.step(far, r, r * .25), n.step(n.noise(7, 4), .36, .62)); c = n.mix(c, (.105, .10, .075), n.mul(oil, .62)); rough = n.sub(rough, n.mul(oil, .22))
    worn = n.math('MULTIPLY', n.mul(n.edge(.02), n.step(n.noise(14, 4), .62 - .25 * wear, .72 - .15 * wear)), min(1.0, wear * 1.6), clamp=True)
    c, d = mat._dusty(n, n.mix(c, (.40, .39, .36), worn), dust, mud)
    return n.finish(c, n.add(rough, n.mul(d, .2)), n.mul(worn, n.sub(1.0, d)), n.mul(n.sub(1.0, d), n.sub(1.0, worn)))


def coats(rgb, spots=None, share=.33, seed=0, size=2.0, wear=.30, dust=.12, mud=.45, grease=(-.40, 1.0, .55)):
    dark = tuple(v * .84 for v in rgb)
    if rgb == SOVIET and not spots:                             # one colour all over: only what has happened to it since makes it look like a gun
        c = coats(tuple(v + 1e-6 for v in rgb), wear=wear, dust=.45, mud=.8)
        c.update(paint=lambda: summer(rgb, 'paint', grease=grease), paint2=lambda: summer(dark, 'paint2', grease=grease), wheel=lambda: summer(rgb, 'wheel', .4, .9, .9, None),
                 steel=lambda: mat.steel((.27, .275, .285), 'steel', .42, .18, .45, .8), wood=lambda: mat.wood((.44, .36, .25), dust=.6, mud=.7))
        return c
    return dict(
        paint=lambda: mat.paint(rgb, 'paint', wear, dust, mud=mud, patches=spots if isinstance(spots, list) else [(spots, share, size)] if spots else None, seed=seed),
        paint2=lambda: mat.paint(dark, 'paint2', wear, dust, mud=mud),
        wheel=lambda: mat.paint(rgb, 'wheel', wear * .7, dust * .8, mud=mud),                                   # one colour: patches on a rim look like rust
        steel=lambda: mat.steel((.27, .275, .285), 'steel', .42, .12, .25, mud),
        bright=lambda: mat.steel((.66, .665, .67), 'bright', .30, .05, .10),
        bore=lambda: mat.steel((.05, .05, .055), 'bore', .8, 0, 0),
        rubber=lambda: mat.rubber(), beltcloth=lambda: mat.cloth((.56, .52, .42), 'beltcloth'),
        wood=lambda: mat.wood((.48, .385, .275)), oldwood=lambda: mat.wood((.43, .38, .31), 'oldwood'), oldwoody=lambda: mat.wood((.43, .38, .31), 'oldwoody', 'y'),
        woody=lambda: mat.wood((.48, .385, .275), 'woody', 'y'), woodz=lambda: mat.wood((.48, .385, .275), 'woodz', 'z'),
        leather=lambda: mat.leather((.27, .19, .13)),
        canvas=lambda: mat.canvas((.50, .49, .40)), shade=lambda: mat.cloth((.17, .16, .13), 'shade', dirt=.1), rope=lambda: mat.rope(),
        brass=lambda: mat.steel((.68, .55, .30), 'brass', .38, 0, .15),
        white=lambda: mat.marking(), red=lambda: mat.marking((.58, .16, .12), 'red'),
        glass=lambda: mat.glass(), straw=lambda: mat.cloth((.66, .57, .36), 'straw', folds=1.6))


def garnish(name='net', colours=((.36, .39, .22), (.40, .33, .22)), width=.028):
    """Strips of cloth wandering through a net, with the sky between them: the lines where a slow noise has its middle value. The mesh itself is too fine to be seen."""
    if not hasattr(mat, 'Nodes') or type(mat.Nodes).__name__ == 'function': return colours[0]            # the preview without Blender
    n = mat.Nodes(name)
    c = n.mix(colours[0], colours[1], n.step(n.noise(.9, 1, .4, n.at((1, 1, 1), (31, 7, 3))), .50, .56))
    c = n.tone(c, n.add(.78, n.mul(n.noise(11, 2), .44)))
    def line(scale, move, w): return n.math('LESS_THAN', n.math('ABSOLUTE', n.sub(n.noise(scale, .6, .5, n.at((1, 1, .6), move)), .5)), w)
    a = n.most(line(1.9, (0, 0, 0), width), line(2.3, (13.1, 4.7, 2.2), width))
    return n.finish(c, .9, 0.0, .6, a)
