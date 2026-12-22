"""Spain's aircraft, by a-axis: the Breguet 19 and the Nieuport-Delage NiD 52 of the Republic's air force in 1936, on which both sides began; and Italian types in the marks of Franco's side (NAME_National), as a-guns' CR.32 has them:
black discs with a white cross on the wings, a white rudder with a black one.
Length and span: tables of the English Wikipedia (read December 2026). Shapes after pictures on Commons, only looked at: Breguet 19 "Breguet 19 A2.JPG", "Samolot Breguet 19 B2 NAC 1-W-1555-2.jpg", "Jesus del gran poder.jpg" (the record
machine, for the single strut and the tail); NiD 52 "Nieuport-Delage NiD 52.jpg" (from the side). FROM MEMORY: the plans of both, the span of their lower wings (Breguet 11.2 m, Nieuport 7.9 m).
The Republic's marks from 1931 on: discs and rudder in red, yellow and murrey, on the rudder in level bars. Colour: aluminium paint, as most of the Breguets wore; the Nieuports pale green-grey: by eye."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from air import *
from planes2 import exhausts, headrest
import planes7, planes8, kit
from planes7 import cut
import check


def silver(rgb=(.600, .615, .610), size=3):
    c = paints(rgb, rgb, size=size); c['murrey'] = lambda: mats.mat.marking((.30, .13, .26), 'murrey', .15); return c


def level(o, a, b): return [(x, z) for z, x in cut([(q[1], q[0]) for q in o], a, b)]


def republic(h, hw, discs, rudder, t=.05, body=None):
    for w, side, x, y, r in discs:
        for s in (-1, 1): disc(h, on_wing(w, side), (x, s * y), [(r, 'red'), (r * .70, 'yellow'), (r * .40, 'murrey')])
    a, b = min(q[1] for q in rudder), max(q[1] for q in rudder)
    for s in (-1, 1):
        put, up = on_fin(0, s, t)
        for k, m in enumerate(('murrey', 'yellow', 'red')):
            o = level(rudder, a + (b - a) * k / 3, a + (b - a) * (k + 1) / 3)
            if sum(o[i - 1][0] * o[i][1] - o[i][0] * o[i - 1][1] for i in range(len(o))) < 0: o = o[::-1]
            patch(h, o, put(1), m, up, 1)
        if body: disc(h, on_body(hw, s), body[:2], [(body[2], 'red'), (body[2] * .70, 'yellow'), (body[2] * .40, 'murrey')])


def split_axle(h, x, y, r, w, tops):
    """The old undercarriage: two V-shaped legs and an axle between big thin wheels."""
    for s in (-1, 1):
        for q in tops: h.beam((x, s * (y - .10), r), (q[0], s * q[1], q[2]), .09, .045, 'paint2')
        wheel_of(h, (x, s * y, r), r, w); h.lathe([(0, r * .72), (.012, r * .70), (.03, .06)], 14, 'paint2', look((x, s * (y + w * .36), r), (x, s * 9, r)))
    h.tube((x, -y, r), (x, y, r), .035, 'steel', n=6)


def breguet19():
    """Breguet 19 B2: a round metal body under one great wing, a smaller wing below on a single strut at each side, two men behind each other, a water-cooled engine with a blunt nose."""
    g = Model('Breguet19', silver()); h = g.part('hull'); Z = 1.75
    secs = [(-5.9, Z + .12, .05, .10, .12), (-4.4, Z + .10, .24, .30, .34), (-2.4, Z + .04, .44, .52, .54), (-.4, Z, .55, .62, .62), (1.3, Z, .56, .62, .64), (2.5, Z - .02, .48, .52, .56), (3.15, Z - .04, .34, .36, .40), (3.35, Z - .05, .18, .20, .22)]; loft(h, secs, 'paint', 18); hw = half_width(secs)
    windscreen(h, -.55, Z + .58, .20, .27); windscreen(h, -1.60, Z + .54, .19, .20); h.lathe([(0, .42), (.07, .42)], 12, 'steel', at(-2.05, 0, Z + .52, ry=-90)); [h.tube((-2.1, y, Z + .70), (-2.95, y, Z + .95), .02, 'steel', n=5) for y in (-.07, .07)]
    exhausts(h, [1.5 + .24 * k for k in range(6)], .50, Z + .30); loft(h, [(1.0, Z - .62, .14, .1, .05), (1.5, Z - .62, .30, .1, .34, 3), (2.1, Z - .56, .28, .1, .32, 3)], 'paint', 10); h.box(2.105, 2.11, -.24, .24, Z - .84, Z - .62, 'soot')
    up = Wing([(.0, 1.35, 2.35, Z + 1.02, .115), (4.6, 1.20, 2.25, Z + 1.10, .11), (6.6, .88, 1.70, Z + 1.14, .10), (7.4, .30, .65, Z + 1.16, .08)]); lo = Wing([(.15, .75, 1.45, Z - .56, .11), (3.9, .68, 1.38, Z - .42, .11), (5.1, .45, 1.02, Z - .38, .10), (5.6, .05, .40, Z - .37, .08)]); up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, 3.7, (.30, -.30), (1.05, .58, Z + .52), single=True)
    fin(h, [(-4.5, Z + .34), (-4.95, Z + .98), (-5.40, Z + 1.24), (-5.90, Z + 1.15), (-6.25, Z + .70), (-6.25, Z + .02), (-5.95, Z - .18), (-5.0, Z + .05)], .10, 'paint'); tailplane(h, 2.05, -4.55, 1.45, 1.05, Z + .26, struts=-.36); h.beam((-5.2, 0, Z - .1), (-5.55, 0, Z - .58), .06, .07, 'steel')
    republic(h, hw, [(up, 1, .20, 5.7, .58), (lo, -1, .10, 4.5, .46)], [(-5.42, Z + .0), (-5.42, Z + 1.18), (-5.87, Z + 1.10), (-6.20, Z + .68), (-6.20, Z + .06), (-5.93, Z - .12)], .05, (-3.2, Z + .06, .30))
    split_axle(h, 1.05, .98, .42, .13, ((1.45, .38, Z - .56), (.35, .38, Z - .58))); propeller(g, (3.42, 0, Z - .05), 1.55, blades=2, spin=(.20, .16), chord=.26, mat='wood', hub='paint'); stands(h, 1.05, 12)
    g.place('seat_1', (-.95, 0, Z)); g.place('seat_2', (-2.05, 0, Z), (-1, 0, 0)); g.place('muzzle_mg', (-2.95, 0, Z + .95), (-1, 0, .3)); g.place('bomb', (.2, 0, Z - .9))
    return exact(g, 9.61, 14.83).build('aircraft')


def nid52():
    """Nieuport-Delage NiD 52, Spain's fighter of 1936: a slim egg-shaped body that ends in a point behind the rudder, a broad upper wing, a very small lower one, between them struts like a V."""
    g = Model('NiD52', silver((.500, .550, .480))); h = g.part('hull'); Z = 1.62
    secs = [(-5.0, Z + .02, .04, .05, .05), (-3.6, Z + .06, .16, .22, .24), (-2.0, Z + .06, .32, .42, .46), (-.4, Z + .02, .44, .58, .60), (.9, Z - .02, .45, .54, .62), (1.9, Z - .04, .36, .40, .50), (2.45, Z - .06, .24, .24, .30)]; loft(h, secs, 'paint', 18); hw = half_width(secs)
    windscreen(h, -.50, Z + .54, .18, .26); headrest(h, -1.20, Z + .44, .18, .20, 1.4)
    for s in (-1, 1): h.beam((2.0, s * .22, Z + .34), (.6, s * .26, Z + .56), .16, .14, 'paint')                       # the covers over the two rows of cylinders
    exhausts(h, [.8 + .22 * k for k in range(6)], .38, Z + .26); loft(h, [(.35, Z - .58, .12, .1, .05), (.8, Z - .58, .26, .1, .30, 3), (1.3, Z - .54, .24, .1, .28, 3)], 'paint', 10); h.box(1.305, 1.31, -.20, .20, Z - .78, Z - .56, 'soot')
    up = Wing([(.0, 1.10, 1.95, Z + .92, .115), (4.0, 1.02, 1.88, Z + 1.00, .11), (5.4, .72, 1.35, Z + 1.04, .10), (6.0, .20, .50, Z + 1.05, .08)]); lo = Wing([(.12, .55, .95, Z - .60, .11), (2.9, .50, .90, Z - .54, .11), (3.6, .32, .62, Z - .52, .10), (3.95, .08, .28, Z - .52, .08)]); up.both(h, 'paint'); lo.both(h, 'paint')
    for s in (-1, 1):
        b = (.10, s * 2.45, lo.top(.1, 2.45)); [h.beam(b, (x, s * 2.75, up.top(x, 2.75, -1)), .13, .04, 'paint2') for x in (.65, -.45)]; [h.beam((x, s * .28, Z + .50), (x + .1, s * .55, up.top(x, .55, -1)), .08, .03, 'paint2') for x in (.70, -.05)]
        with h.levels(3): h.beam(b, (.1, s * 2.75, Z + .98), .50, .15, 'paint2')
        h.tube((.45, s * .40, Z - .56), (.5, s * 2.7, up.top(.5, 2.7, -1)), .008, 'wire', n=3); h.tube((.3, s * 2.4, Z - .52), (.5, s * .5, up.top(.5, .5, -1)), .008, 'wire', n=3)
    fin(h, [(-3.3, Z + .26), (-3.85, Z + .74), (-4.25, Z + .88), (-4.60, Z + .72), (-4.72, Z + .40), (-4.68, Z + .02), (-4.0, Z + .05)], .08, 'paint'); tailplane(h, 1.60, -3.55, 1.20, .80, Z + .08); h.beam((-4.1, 0, Z - .08), (-4.4, 0, Z - .48), .05, .06, 'steel')
    republic(h, hw, [(up, 1, .15, 4.6, .50), (up, -1, .15, 4.6, .50)], [(-4.20, Z + .10), (-4.20, Z + .84), (-4.56, Z + .69), (-4.68, Z + .39), (-4.65, Z + .08)], .04, (-2.5, Z + .06, .22))
    split_axle(h, .78, .86, .36, .12, ((1.05, .30, Z - .56), (.35, .32, Z - .58))); propeller(g, (2.50, 0, Z - .06), 1.40, blades=2, spin=(.42, .24), chord=.24, mat='wood', hub='paint'); stands(h, .78, 12)
    g.place('seat_1', (-.92, 0, Z)); g.place('muzzle_mg', (1.7, .2, Z + .42)); return exact(g, 7.64, 12.00).build('aircraft')


def franco(h, wings, hw, discs, rudder, cross, band=None, y=0, t=.05):
    """The marks of Franco's side in the places of Italy's."""
    for w, side, x, yy, r in discs:
        for s in (-1, 1):
            where = on_wing(w, side); disc(h, where, (x, s * yy), [(r, 'black')]); put, u = where
            for a in (45, 135): c, q = cos(radians(a)), sin(radians(a)); patch(h, [(x + i * c * r * .92 - j * q * r * .11, s * yy + i * q * r * .92 + j * c * r * .11) for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1))], put(2), 'white', u, 2)
    if sum(rudder[i - 1][0] * rudder[i][1] - rudder[i][0] * rudder[i - 1][1] for i in range(len(rudder))) < 0: rudder = rudder[::-1]
    x0, x1, z0, z1 = min(q[0] for q in rudder), max(q[0] for q in rudder), min(q[1] for q in rudder), max(q[1] for q in rudder); m, d, w = (x0 + x1) / 2, (x1 - x0) * .40, (x1 - x0) * .10; zm = z0 + (z1 - z0) * .48; e = min((z1 - z0) * .32, d * 1.6)
    for yy in ((y, -y) if y else (0,)):
        for s in (-1, 1):
            put, up = on_fin(yy, s, t); patch(h, rudder, put(1), 'white', up, 1)
            for k in (-1, 1): a, b = (m - d, zm - k * e), (m + d, zm + k * e); n = math.hypot(2 * d, 2 * e); ux, uz = -2 * k * e / n * w, 2 * d / n * w; patch(h, [(a[0] - ux, a[1] - uz), (b[0] - ux, b[1] - uz), (b[0] + ux, b[1] + uz), (a[0] + ux, a[1] + uz)], put(2), 'black', up, 1)
    if hw and band:
        x = (band[0] + band[1]) / 2; z = next(a[1] + (b[1] - a[1]) * (x - a[0]) / (b[0] - a[0]) for a, b in zip(sorted(band[2]), sorted(band[2])[1:]) if a[0] <= x <= b[0]); [disc(h, on_body(hw, s), (x, z), [(min(.5, hw(x, z) * .75), 'black')]) for s in (-1, 1)]


def national(make):
    def go():
        old = planes7.italy; planes7.italy, kit.SUFFIX[0] = franco, '_National'
        try: return make()
        finally: planes7.italy, kit.SUFFIX[0] = old, ''
    return go


ALL = dict(breguet19=breguet19, nid52=nid52) | {k + '_national': national(f) for k, f in dict(sm81=planes8.sm81, sm79=planes7.sm79, br20=planes7.br20, g50=planes7.g50, z501=planes8.z501, z506=planes8.z506, ro37=planes8.ro37).items()}
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f], kind='aircraft')
