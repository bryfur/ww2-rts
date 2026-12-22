"""Italy's gun tractors and the motorcycle: tools/assets/blender tools/assets/axis/italy2.py Pavesi [look|check ...]; `wreck` before a name: burnt out.
Pavesi: the P4-100 of 1930, which drew the heavy guns: two halves joined in the middle that turn against each other, four tall wheels with folding cleats. 4.1 by 2.05 by 1.45 m without its sheet (it.wikipedia, Pavesi P4); shape measured off the
side views "Pavesi mod 30.JPG" and "Pavesi mod 26.JPG" there: wheels 1.38 m, axles 2.68 m apart (that gives 1.75 m to the top of the body, more than the table's height: the picture is followed). Its front and the inside: FROM MEMORY.
TL37: the Fiat-SPA light tractor of 1937: 4.13 by 1.83 by 2.18 m (it.wikipedia); shape off the handbook's side view "Fiat-Spa tl37.jpg" and "Captured TL37.jpg": wheels 1.08 m, axles 2.68 m apart.
Guzzi: the 500 cc singles of the army, GT 17 to Alce: 2.22 by .79 by 1.065 m (it.wikipedia, Moto Guzzi Alce); shape off "Moto guzzi alce monoposto.JPG": one level cylinder, a big round cover over the flywheel, two silencers one above the other.
All pictures only looked at. Colour: grey-green, by eye."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from parts import *
from cars import *
from lorries import wheels, over
from small_cars import spoked_wheel
import paint
paint.SCHEMES['italian'] = dict(c=((.330, .358, .312), (0, 0, 0), (0, 0, 0)), share=(0, 0), size=2, soft=.1)


def cleated(v, name, at, r, w, out=1):
    """A tall steel wheel on solid rubber, its cleats folded in between the spokes."""
    p = v.part(name, at, radius=r); L = v.level; n = v.seg(26) if L < 3 else 6
    with p.at(T(*at)):
        if L >= 2: p.lathe([(-w / 2, 0), (-w / 2, r), (w / 2, r), (w / 2, 0)], n, axis='y', mat=['paint', 'rubber', 'paint'], lod=3); return
        p.lathe([(-w / 2, r - .08), (-w / 2, r), (w / 2, r), (w / 2, r - .08), (-w / 2, r - .08)], n, axis='y', mat=['rubber', 'rubber', 'paint', 'dark'], lod=1); p.lathe([(-w * .2, r - .07), (-w * .2, r - .17), (w * .30, r - .17), (w * .30, r - .07)], n, axis='y', mat='steel', lod=1); p.lathe([(-w * .35, 0), (-w * .35, .15), (w * .6, .12), (w * .75, .08), (w * .75, 0)], v.seg(12), axis='y', mat='paint', lod=1)
        for a in range(10):
            q = a * math.pi / 5; c, s = math.cos(q), math.sin(q); p.tube([(c * .12, w * .12, s * .12), (c * (r - .15), w * .12, s * (r - .15))], .022, 4 if L == 0 else 3, 'paint', 1, caps=False)
            if L == 0:
                q += .31; c, s = math.cos(q), math.sin(q); t = Vector((-s, 0, c)); m = Vector((c, 0, s)); e = m * (r - .21)
                p.convex([e + t * a_ + m * b_ + Vector((0, y, 0)) for y in (-w * .1, w * .28) for a_, b_ in ((-.12, .03), (.12, .03), (.05, -.13), (-.03, -.15))], 'steel', 0)


def pavesi(v, sheet=False):
    h = v.part('hull'); L = v.level; r = .69; f, b, y = 1.34, -1.34, .88
    for i, (x, s) in enumerate(((f, 1), (b, 1), (f, -1), (b, -1))): n = f"wheel_{'l' if s > 0 else 'r'}{i % 2 + 1}"; cleated(v, n, (x, y, r), r, .22) if i == 0 else v.copy(n, 'wheel_l1', (x, s * y, r), s < 0)
    # the front half: engine, tank across the dash, two seats before a high back plate
    h.box(.20, 2.0, -.44, .44, .62, .92, 'paint', 2); h.tube([(f, -.78, r), (f, .78, r)], .09, v.seg(8), 'dark', 2, caps=False)
    bonnet(h, [(1.10, 1.10, .56, .90, 1.38, 1.56), (1.94, 1.94, .52, .90, 1.36, 1.52)], louvres=14); h.box(1.92, 2.03, -.50, .50, .82, 1.60, 'paint', 3, top=(1.92, 2.01, -.46, .46)); grille(h, 2.032, 2.025, .40, .40, .88, 1.50, 13, bar='steel')
    h.lathe([(-.50, 0), (-.50, .13), (.50, .13), (.50, 0)], v.seg(12), (1.36, 0, 1.66), 'y', 'paint', 2); h.box(.95, 1.12, -.58, .58, 1.05, 1.58, 'paint', 2, top=(1.05, 1.12, -.54, .54))
    h.box(.14, .30, -.66, .66, .72, 1.73, 'paint', 3, top=(.12, .26, -.62, .62))
    for s in h.mirror():
        h.convex([(x, yy, z) for yy in (.52, .56) for x, z in ((.28, .74), (.28, 1.62), (.60, 1.40), (1.00, 1.12), (1.12, .92), (1.12, .74))], 'paint', 2); mudguard(h, [(1.98, 1.24), (1.80, 1.40), (1.40, 1.50), (.98, 1.44), (.62, 1.20)], .56, 1.0, .03, keep=(0, 1, 2, 4) if L else None)
    if L < 2: steering(h, (1.02, -.28, 1.86), .21, 45); [seat(h, .50, q, 1.10, .46, .44, .42, 'leather') for q in (.28, -.28)]
    # the joint, and the rear half: a box for the crew and its tools, with the long strip over the wheels
    h.lathe([(-.26, 0), (-.26, .10), (.24, .13), (.24, 0)], v.seg(10), (.02, 0, .74), 'x', 'dark', 2); h.box(-.12, .10, -.20, .20, .58, .66, 'dark', 1)
    h.box(-2.02, -.12, -.44, .44, .62, .92, 'paint', 2); h.tube([(b, -.78, r), (b, .78, r)], .09, v.seg(8), 'dark', 2, caps=False)
    h.convex([(x, s * yy, z) for s in (1, -1) for x, yy, z in ((-.08, .64, .86), (-.08, .64, 1.70), (-1.72, .64, 1.70), (-2.03, .62, 1.52), (-2.00, .60, .92))], 'paint', 3)
    if L < 2:
        with h.at(frame((-.92, 0, 1.702), (0, 0, 1), (1, 0, 0))): h.poly([(-.56, -.74, .002), (.56, -.74, .002), (.56, .74, .002), (-.56, .74, .002)], 'dark', 1); h.rect(1.12, 1.48, w=.03, mat='paint', z=.01)
        h.convex([(x, s * .50, z) for s in (1, -1) for x, z in ((-.25, 1.70), (-.32, 1.82), (-1.42, 1.80), (-1.55, 1.70))], 'canvas', 1); [h.tube([(x, -.51, 1.80), (x, .51, 1.80)], .014, 3, 'leather', 0) for x in (-.55, -.95, -1.32)]          # the crew's sheet, rolled up over their benches
    for s in h.mirror():
        mudguard(h, [(-.10, 1.02), (-.42, 1.28), (-.90, 1.52), (-1.40, 1.58), (-1.80, 1.46), (-2.05, 1.26)], .62, 1.0, .03, keep=(0, 2, 3, 5) if L else None)

    for s in (1, -1): headlamp(h, (2.05, s * .60, 1.22), .09, stalk=.05, lod=1); h.tube([(-2.02, s * .30, 1.55), (-2.12, s * .30, 1.62), (-2.02, s * .30, 1.70)], .016, 4, 'steel', 0)
    h.box(-2.30, -1.98, -.10, .10, .86, .94, 'dark', 1); h.box(2.02, 2.10, -.42, .42, .72, .82, 'dark', 1)
    with h.at(frame((2.035, 0, .84), (1, 0, 0))): number_plate(h, .30, .10)
    v.place('hitch', (-2.32, 0, .90), (-1, 0, 0)); v.place('exhaust', (1.5, .5, 1.75), (0, 0, 1)); v.place('seat_driver', (.50, -.28, 1.18)); v.place('seat_1', (.50, .28, 1.18)); [v.place(f'seat_{i + 2}', (x, q, 1.35)) for i, (x, q) in enumerate(((-.62, .36), (-.62, -.36), (-1.30, .36), (-1.30, -.36)))]


def tl37(v):
    h = v.part('hull'); L = v.level; f, b, y, r = 1.33, -1.35, .78, .54; wheels(v, [(f, y, 0), (b, y, 0)], r, .23, holes=8, rim=.62)
    h.box(-1.95, 1.95, -.40, .40, .56, .74, 'dark', 2); [h.tube([(x, -.70, r), (x, .70, r)], .07, v.seg(8), 'dark', 1, caps=False) for x in (f, b)]
    bonnet(h, [(1.02, 1.00, .50, .74, 1.22, 1.42), (1.92, 1.88, .40, .74, 1.16, 1.34)], louvres=14); h.box(1.90, 1.99, -.40, .40, .66, 1.38, 'paint', 3, top=(1.88, 1.96, -.38, .38)); grille(h, 1.992, 1.968, .32, .32, .72, 1.30, 11, bar='paint')
    h.box(.98, 1.08, -.66, .66, .74, 1.44, 'paint', 2); windscreen_(h, 1.0, 1.44, .62, .64)
    h.box(-.62, 1.0, -.62, .62, .56, .64, 'paint', 2); h.box(.10, .36, -.66, .66, .62, 1.50, 'paint', 3, top=(.08, .26, -.64, .64))                    # floor; the back of the front seats
    h.box(-2.04, -.72, -.70, .70, .74, 1.55, 'paint', 3, top=(-2.02, -.86, -.68, .68)); h.box(-.76, -.62, -.66, .66, .62, 1.30, 'paint', 2)
    for s in h.mirror():
        mudguard(h, [(2.04, .74)] + over(f, .68, 24, 156, 6, .50) + [(.66, .54)], .50, .90, .05, keep=(0, 2, 4, 7)); mudguard(h, [(-.66, .54)] + over(b, .68, 24, 156, 6, .50) + [(-2.05, .80)], .66, .90, .05, keep=(0, 2, 4, 7)); h.box(-.62, .62, .62, .84, .40, .62, 'paint', 2)
        if L == 0:
            with on(h, (-.80, .705, .9), (-1.96, .705, .9), (-.86, .69, 1.45), (.55, .75)): h.rect(.62, .30)
    if L < 2:
        steering(h, (.92, -.32, 1.52), .20, 40); [seat(h, .46, q, .90, .46, .44, .50, 'leather') for q in (.32, -.32)]; [seat(h, -.44, q, .88, .44, .40, .44, 'leather') for q in (.33, -.33)]
        h.tube([(-1.98, -.62, 1.56), (-1.98, -.62, 1.72), (-.95, -.62, 1.72), (-.95, .62, 1.72), (-1.98, .62, 1.72), (-1.98, .62, 1.56)], .014, 4, 'steel', 1); h.convex([(x, yy, z) for yy in (-.45, .42) for x, z in ((-1.85, 1.55), (-1.05, 1.55), (-1.15, 1.80), (-1.75, 1.78))], 'canvas', 1)
    for s in (1, -1): headlamp(h, (2.02, s * .54, 1.02), .095, stalk=.06, lod=1)
    h.box(2.02, 2.07, -.55, .55, .60, .68, 'paint', 1)
    with h.at(frame((2.072, 0, .64), (1, 0, 0))): number_plate(h, .30, .10)
    with h.at(frame((-2.045, .45, 1.0), (-1, 0, 0))): number_plate(h, .30, .15)
    v.place('hitch', (-2.12, 0, .70), (-1, 0, 0)); v.place('exhaust', (-1.0, -.6, .5), (-1, -.3, 0)); v.place('seat_driver', (.48, -.32, .98)); v.place('seat_1', (.48, .32, .98)); v.place('seat_2', (-.42, .33, .96)); v.place('seat_3', (-.42, -.33, .96))


def windscreen_(h, x, z, hw, t):
    from halftracks import windscreen
    windscreen(h, x, z, hw, t, .10)


def guzzi(v):
    h = v.part('hull'); L = v.level; f, r, w = .73, .325, .09; spoked_wheel(v, 'wheel_l1', (f, 0, r), r, w); v.copy('wheel_l2', 'wheel_l1', (-f, 0, r))
    if L >= 2:
        h.convex([(x, s * y, z) for s in (1, -1) for x, y, z in ((.40, .07, .84), (.0, .10, .84), (-.10, .10, .62), (-.30, .10, .26), (.36, .07, .28), (.40, .05, .6))], lod=3, skip=lambda q, c: q.z < -.7); h.tube([(.40, -.38, 1.0), (.40, .38, 1.0)], .028, 3, 'steel', 3, caps=False); h.convex([(-.02, 0, .76), (-.36, .13, .78), (-.36, -.13, .78), (-.3, 0, .68)], 'leather', 3)
        for x, s0, s1 in ((f, 150, 40), (-f, 170, 10)): mudguard(h, over(x, r + .05, s0, s1, 4, r)[::-1], -.07, .07, .0, lod=2)
        for s in (1, -1): h.tube([(f, s * .07, r), (f - .28, s * .06, .98)], .022, 3, 'paint', 2, caps=False)
        h.tube([(-.10, -.16, .34), (-1.05, -.16, .42)], .05, 3, 'steel', 2, caps=False); h.box(.50, .62, -.09, .09, .82, 1.0, 'paint', 2)
    else:
        for x in (f, -f): mudguard(h, over(x, r + .05, 160 if x > 0 else 180, 30 if x > 0 else -5, 7, r)[::-1], -.07, .07, .02, keep=(0, 2, 4, 6), lod=1)
        for s in (1, -1):
            h.tube([(f, s * .07, r), (f - .10, s * .075, .56), (f - .28, s * .05, .98)], .018, 5, 'paint', 1, caps=False); h.tube([(f - .30, s * .36, .99), (f - .34, s * .42, .985)], .018, 5 if L == 0 else 3, 'rubber', 1)
            h.tube([(.40, s * .05, .60), (.30, s * .07, .24), (-.28, s * .07, .24), (-f, s * .06, r)], .016, 4, 'paint', 1, caps=False); h.tube([(-.10, s * .07, .62), (-f, s * .07, r)], .014, 4, 'paint', 1, caps=False); h.tube([(-.55, s * .10, .70), (-1.05, s * .10, .74), (-1.08, s * .10, .40)], .010, 3, 'steel', 0); h.box(.04, .22, *sorted((s * .14, s * .28)), .23, .25, 'rubber', 1)
        h.tube([(f - .34, .36, .99), (f - .26, .20, 1.03), (f - .24, 0, 1.02), (f - .26, -.20, 1.03), (f - .34, -.36, .99)], .012, 4, 'steel', 1); h.tube([(f - .16, 0, .60), (f - .20, 0, .92)], .035, 6, 'steel', 0)
        h.lathe([(-.13, 0), (-.11, .06), (0, .095), (.04, .095), (.045, 0)], v.seg(10), (f - .08, 0, .92), 'x', ['paint', 'paint', 'paint', 'lamp'], 1)
        h.convex([(x, s * y, z) for s in (1, -1) for x, y, z in ((.38, .06, .80), (.36, .10, .72), (.24, .13, .64), (-.10, .10, .62), (-.12, .08, .78), (.08, .11, .86), (.30, .08, .87))], lod=1); h.tube([(.16, 0, .86), (.16, 0, .89)], .03, 6, 'steel', 0)
        h.convex([(-.22 + a, s * b, z) for s in (1, -1) for a, b, z in ((.20, .03, .77), (-.12, .14, .80), (-.18, .10, .78), (.02, .11, .785), (-.13, .10, .72), (.14, .02, .73))], 'leather', 1); [h.tube([(-.34, s * .08, .58), (-.34, s * .08, .73)], .022, 5, 'steel', 0) for s in (1, -1)]
        # the engine: its cylinder lies level and points forward, behind it the gearbox, on the left the round cover
        h.box(-.24, .14, -.08, .08, .26, .50, 'steel', 1); h.lathe([(.10, .07), (.14, .075), (.34, .07), (.40, .06), (.41, 0)], v.seg(8), (0, 0, .42), 'x', 'steel', 1); [h.lathe([(.14 + .03 * i, .072), (.144 + .03 * i, .095), (.152 + .03 * i, .095), (.156 + .03 * i, .072)], 12, (0, 0, .42), 'x', 'steel', -1) for i in range(7)]
        h.lathe([(.08, 0), (.08, .155), (.13, .165), (.15, .13), (.155, 0)], v.seg(14), (-.02, 0, .38), 'y', 'steel', 1); h.lathe([(-.13, 0), (-.13, .09), (-.08, .10)], v.seg(10), (-.02, 0, .38), 'y', 'steel', 0); h.box(.30, .42, -.10, .10, .28, .52, 'paint', 1); h.lathe([(-.06, 0), (-.06, .055), (.06, .055), (.06, 0)], v.seg(8), (.02, .06, .55), 'y', 'steel', 0)
        h.tube([(.38, -.06, .36), (.30, -.13, .26), (-.20, -.15, .27), (-.50, -.16, .36)], .020, 5 if L == 0 else 3, 'steel', 1); [h.tube([(-.50, -.16, z), (-.96, -.16, z + .03)], .034, 7 if L == 0 else 3, 'steel', 1) for z in (.37, .45)]
        h.box(-1.02, -.62, -.12, .12, .735, .75, 'steel', 0); h.tube([(-.62, -.12, .76), (-1.02, -.12, .76), (-1.02, .12, .76), (-.62, .12, .76)], .010, 3, 'steel', 0)
        with h.at(frame((f - .02, .001, .735), (0, 1, 0))): h.box(-.12, .12, -.03, .03, -.004, .004, 'white', 1)
        with h.at(frame((-1.115, 0, .46), (-1, 0, .2))): h.box(-.08, .08, -.10, .10, 0, .008, 'white', 1); h.box(-.03, .03, .12, .17, 0, .03, 'red', 0)
    v.place('seat_driver', (-.20, 0, .80)); v.place('seat_1', (-.80, 0, .80)); v.place('exhaust', (-1.0, -.16, .45), (-1, 0, 0))


KINDS = {'Pavesi': (pavesi, 'italian', (3, 1, 8)), 'TL37': (tl37, 'italian', (3, 2, 8)), 'Guzzi': (guzzi, 'italian', (3, 3, 8), 'small')}
if __name__ == '__main__':
    args = sys.argv[sys.argv.index('--') + 1:]
    for n in [a for a in args if a in KINDS]:
        b, scheme, seed, *kind = KINDS[n]
        if 'wreck' in args: from wreck import wreck; make(n + '_wreck', wreck(b, n), scheme, seed, *kind, size=256)
        else: make(n, b, scheme, seed, *kind)
