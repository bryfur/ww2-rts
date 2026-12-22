"""What the French vehicles share: paint, cast APX turrets, the cupola, marks.

Paint: green, brown and ochre in large patches with hard edges, laid on by brush or gun after no fixed pattern; seen on the tanks at
Saumur (photographs at landmarkscout.com) and in photographs of 1940. The tones are ours, a little lighter than the museum's.
"""
from kit import *; from fit import *; import mats

GREEN, BROWN, OCHRE, GREY = (.335, .375, .245), (.435, .315, .215), (.625, .525, .345), (.47, .50, .47)


def three_tone(seed=0.0, size=1.0, **k): return mats.camo([GREEN, BROWN, OCHRE], seed=seed, size=size, share=[.40, .28], wear=.35, dust=.45, **k)
def two_tone(seed=0.0, size=1.0, line=(.10, .09, .08), a=GREEN, b=OCHRE, **k): return mats.camo([a, b], seed=seed, size=size, share=[.45], outline=line, wear=.35, dust=.45, **k)


def cocarde(m, r=.12):
    """the roundel, on the plate's frame"""
    m.ring_mark(0, r, 'red', 18, .005); m.ring_mark(0, r * .68, 'white', 18, .007); m.ring_mark(0, r * .35, 'blue', 14, .009)


@baked
def tricolour(m, w=.36, h=.20):
    """x up the plate, y to the right of the tank: blue on the right of the tank, as seen from in front on the left"""
    for i, c in enumerate(('blue', 'white', 'red')):
        with m.of(c): m.poly([(-h / 2, w / 2 - w * i / 3 - w / 3, .006), (h / 2, w / 2 - w * i / 3 - w / 3, .006), (h / 2, w / 2 - w * i / 3, .006), (-h / 2, w / 2 - w * i / 3, .006)])


def cast_turret(t, low, high, z0, z1, lip=.05, slope=.0, edge=.955):
    """a cast turret with flat sides: half outlines (front to rear, equally many) at the foot and at the roof, edges a little rounded"""
    a, b = plan(low, z0, .985), plan(low, z0 + lip); c = plan(between(low, high, .94), z0 + (z1 - z0) * .94)
    d = [(x, y, z - slope * max(0, x)) for x, y, z in plan(high, z1, edge)]
    with t.core(): t.loft([a, b, c, d], (True, True))


def cupola(t, r=.27, h=.24):
    """the APX dome: a collar, the dome, slits all round"""
    t.lathe([(r * 1.12, -.01), (r * 1.08, .04), (r, .05), (r * .97, h * .55), (r * .80, h * .85), (r * .45, h), (0, h + .01)], 14)
    for a in (0, 72, 144, 216, 288):
        with t.at((math.cos(math.radians(a)) * r * .97, math.sin(math.radians(a)) * r * .97, h * .42), rz=a):
            t.box(-.02, .035, -.07, .07, -.03, .04, True, .006)
            with t.of('dark'), t.drawn(): t.quad((.037, -.045, 0), (.037, .045, 0), (.035, .045, .015), (.035, -.045, .015))
