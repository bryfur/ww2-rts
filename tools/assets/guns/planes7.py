"""Italy's aircraft, by a-axis with a-guns' tools. Length and span from the tables of the English Wikipedia (read December 2026), forced on the shape at the end (air.exact).
CR.42 and BR.20: measured off the three-view drawings of MLWatts on Commons ("Fiat C.R.42 Falco 3-view.svg", "Fiat B.R.20 3-view.svg", CC0). SM.79: the side view "SM-79 RYAF.jpg" (public domain) and photographs ("Lebanese sm79 haifa1",
public domain; "SM79 193", CC BY-SA, only looked at); its plan is FROM MEMORY (the numbers of Wing and tailplane() in sm79(): replace them when a drawing turns up). G.50: photographs "Fiat G50.jpg" and "FIAT G.50 finlandese.jpg" (public domain), heights and chords by eye.
Colours: ochre with green and red-brown clouds, pale grey below, after the same pictures; how large the clouds are is ours. Marks: Italy's aircraft carried three fasces in a ring on the wings, the badge of the ruling party: it is left out, the
white disc with its black ring stays. Rudder: green, white and red until 1940, from the entry into the war in June 1940 the white cross of Savoy (NAME_1940); the arms in the middle of both are left out. The white band round the body came in the
winter of 1940 and belongs to the _1940 as well: a little early."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from air import *
import planes2, kit
from planes import spat, spotted
from planes2 import nacelle, glazed, exhausts, tailwheel, headrest
import check

WAR = [False]                                                   # the marks of June 1940 and after?


def coat(line, size=1.6, green=.36, brown=.24):
    c = paints((.585, .510, .345), (.600, .620, .610), line=line, size=size, wave=[((.285, .335, .215), green), ((.400, .265, .180), brown)])
    c['flaggreen'] = lambda: mats.mat.marking((.12, .36, .20), 'flaggreen', .15); return c


def cut(o, a, b):
    """The part of a convex outline between x = a and x = b."""
    for line, way in ((a, 1), (b, -1)):
        w = []
        for i in range(len(o)):
            q, r = o[i - 1], o[i]; gq, gr = (q[0] - line) * way, (r[0] - line) * way
            if gq * gr < 0: t = gq / (gq - gr); w.append((q[0] + (r[0] - q[0]) * t, q[1] + (r[1] - q[1]) * t))
            if gr >= 0: w.append(r)
        o = w
    return o


def italy(h, wings, hw, discs, rudder, cross, band=None, y=0, t=.05):
    """discs: (wing, side, x, y, radius); rudder: its outline (x, z), convex; cross: (x, z, half width, half height, breadth of the bars) of Savoy's cross on fin and rudder; band: (x0, x1, z) of the white one round the body."""
    for w, side, x, yy, r in discs:
        for s in (-1, 1): disc(h, on_wing(w, side), (x, s * yy), [(r, 'black'), (r * .86, 'white')])
    if sum(rudder[i - 1][0] * rudder[i][1] - rudder[i][0] * rudder[i - 1][1] for i in range(len(rudder))) < 0: rudder = rudder[::-1]
    a, b = min(q[0] for q in rudder), max(q[0] for q in rudder)
    for yy in ((y, -y) if y else (0,)):
        for s in (-1, 1):
            put, up = on_fin(yy, s, t)
            if not WAR[0]:
                for k, m in enumerate(('red', 'white', 'flaggreen')): o = cut(rudder, a + (b - a) * k / 3, a + (b - a) * (k + 1) / 3); len(o) > 2 and patch(h, o, put(1), m, up, 1)
            else:
                cx, cz, hx, hz, d = cross
                for p, q in ((d, hz), (hx, d)): patch(h, [(cx - p, cz - q), (cx + p, cz - q), (cx + p, cz + q), (cx - p, cz + q)], put(1), 'white', up, 2)
    if WAR[0] and band:
        x0, x1, secs = band; ss = sorted(secs); at_ = lambda x: next([a[k] + (b[k] - a[k]) * (x - a[0]) / (b[0] - a[0]) for k in range(1, 5)] + list(a[5:6]) for a, b in zip(ss, ss[1:]) if a[0] <= x <= b[0])
        with h.levels(0, 1, 2): loft(h, [(x, q[0], q[1] + .012, q[2] + .012, q[3] + .012, *q[4:]) for x in (x0, x1) for q in [at_(x)]], 'white', 16)


def cr42():
    """Fiat CR.42, the last of the biplanes: a round engine, a wide upper wing on a W of struts over a narrow lower one, legs in fat spats."""
    g = Model('CR42', coat(1.20)); h = g.part('hull'); Z = 1.80
    secs = [(-5.66, Z + .20, .04, .07, .09), (-3.85, Z + .15, .30, .40, .40), (-2.0, Z + .06, .48, .60, .62), (-.6, Z + .01, .57, .69, .68), (.6, Z, .61, .68, .68), (1.12, Z, .63, .66, .66)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 2.02, 0, Z, .67, .95, 'paint'); headrest(h, -1.50, Z + .55, .20, .32, 1.1); windscreen(h, -.55, Z + .66, .20, .30)
    with h.levels(0, 1): [h.beam((1.15, s * .30, Z - .62), (.75, s * .36, Z - .76), .13, .10, 'soot') for s in (-1, 1)]; h.lathe([(-.5, .06), (-.4, .15), (.25, .16), (.32, .10)], 9, 'paint2', at(.75, 0, Z - .70))
    up = Wing([(.0, .92, 1.60, Z + 1.15, .11), (3.6, .92, 1.58, Z + 1.16, .11), (4.45, .72, 1.22, Z + 1.17, .10), (4.85, .28, .48, Z + 1.17, .08)]); lo = Wing([(.15, .55, 1.40, Z - .36, .11), (2.5, .50, 1.36, Z - .33, .11), (3.0, .32, 1.02, Z - .32, .10), (3.25, -.02, .40, Z - .32, .08)]); up.both(h, 'paint'); lo.both(h, 'paint')
    for s in (-1, 1):
        for x in (.42, -.35):                                   # the W: from the upper wing down to the lower, up again, and to the body
            a, b, c = (x + .22, s * 3.15, up.top(x + .22, 3.15, -1)), (x, s * 2.02, lo.top(x, 2.02)), (x + .25, s * 1.06, up.top(x + .25, 1.06, -1)); h.beam(a, b, .10, .035, 'paint2'); h.beam(b, c, .10, .035, 'paint2'); h.beam(c, (x + .15, s * .52, Z + .35), .08, .03, 'paint2')
        with h.levels(3): h.beam((.05, s * 2.02, Z - .33), (.25, s * 3.15, Z + 1.14), .55, .16, 'paint2')
        h.beam((.65, s * .30, Z + .60), (.70, s * .42, up.top(.7, .42, -1)), .07, .03, 'paint2'); spat(h, .88, s * .96, (Z - .42, .72), .34, .17)
    fn = [(-3.90, Z + .52), (-4.30, Z + 1.25), (-4.65, Z + 1.66), (-4.90, Z + 1.70), (-5.27, Z + 1.36), (-5.48, Z + .75), (-5.55, Z + .28), (-5.0, Z + .02), (-4.4, Z + .2)]; fin(h, fn, .10, 'paint')
    italy(h, None, hw, [(up, 1, .15, 3.75, .42), (up, -1, .15, 3.75, .42)], [(-4.92, Z + .22), (-4.92, Z + 1.66), (-5.24, Z + 1.34), (-5.45, Z + .75), (-5.52, Z + .30)], (-4.92, Z + .98, .42, .58, .10), (-2.75, -2.25, secs))
    tailplane(h, 1.70, -4.02, 1.30, .90, Z + .24, struts=-.20); tailwheel(h, -5.0, Z - .05, Z - .34, .12)
    propeller(g, (2.08, 0, Z), 1.43, spin=(.46, .22), chord=.24, hub='paint2'); stands(h, .88, 13); g.place('muzzle_mg', (1.2, .2, Z + .62)); g.place('seat_1', (-1.0, 0, Z + .1))
    return exact(g, 8.25, 9.70).build('aircraft')


def g50():
    """Fiat G.50 of the first series as it flew from 1938 on: low wings, a round engine, the pilot high in an open place on a humped back."""
    g = Model('G50', coat(1.45, 1.3)); h = g.part('hull'); Z = 1.72
    secs = [(-5.45, Z + .18, .04, .10, .12), (-4.2, Z + .16, .18, .30, .32), (-2.6, Z + .14, .36, .56, .52), (-1.35, Z + .10, .46, .82, .62), (-.55, Z + .06, .51, .80, .64), (.4, Z + .02, .56, .70, .66), (1.1, Z, .62, .66, .66)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 2.0, 0, Z, .67, .98, 'paint'); windscreen(h, -.32, Z + .80, .24, .34); headrest(h, -1.20, Z + .74, .22, .30, 1.7)
    with h.levels(0, 1): [h.beam((1.0, s * .42, Z - .42), (.55, s * .52, Z - .50), .12, .10, 'soot') for s in (-1, 1)]; h.tube((1.3, .22, Z + .66), (1.3, -.22, Z + .66), .012, 'steel', n=4); h.beam((-1.0, 0, Z + 1.1), (-1.25, 0, Z + 1.75), .04, .02, 'wood')
    w = Wing([(.35, 1.00, 2.30, Z - .46, .15), (1.6, .95, 2.15, Z - .40, .145), (4.0, .60, 1.45, Z - .18, .12), (5.0, .35, .98, Z - .09, .10), (5.45, -.05, .40, Z - .05, .08)]); w.draw(h, 'paint')
    fn = [(-4.0, Z + .42), (-4.45, Z + 1.10), (-4.80, Z + 1.36), (-5.15, Z + 1.34), (-5.45, Z + .95), (-5.52, Z + .30), (-5.25, Z - .05), (-4.6, Z + .1)]; fin(h, fn, .10, 'paint'); tailplane(h, 1.75, -4.05, 1.15, .75, Z + .32); tailwheel(h, -4.8, Z - .02, Z - .36, .13)
    italy(h, w, hw, [(w, 1, -.15, 3.9, .42), (w, -1, -.15, 3.9, .42)], [(-4.88, Z + .06), (-4.88, Z + 1.30), (-5.13, Z + 1.30), (-5.42, Z + .93), (-5.48, Z + .32), (-5.24, Z + .0)], (-4.92, Z + .72, .42, .52, .10), (-2.95, -2.45, secs))
    for s in (-1, 1): gear(g, s * 1.05, (.72, Z - .46), (.12, -.92), .34, .17, out=-84)
    propeller(g, (2.06, 0, Z), 1.45, spin=(.42, .21), chord=.24, hub='paint2'); stands(h, .85, 12); g.place('muzzle_mg', (1.4, .2, Z + .68)); g.place('seat_1', (-.8, 0, Z + .1))
    return exact(g, 8.01, 10.99).build('aircraft')


def br20():
    """Fiat BR.20, the twin-engined bomber of 1936: a high slab-sided body with a glazed chin, wings straight in front and swept behind, twin fins standing on the tailplane."""
    g = Model('BR20', coat(2.15, 2.4)); h = g.part('hull'); Z = 2.62
    secs = [(-10.95, Z + .34, .05, .10, .14), (-8.6, Z + .34, .36, .56, .58, 2.6), (-6.0, Z + .20, .62, .86, .90, 3), (-3.2, Z + .04, .80, 1.05, 1.12, 3.4), (1.8, Z, .82, 1.10, 1.12, 3.6), (3.4, Z - .08, .78, .92, 1.02, 3), (4.6, Z - .14, .62, .62, .80, 2.6), (5.0, Z - .16, .48, .50, .66, 2.3)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    glazed(h, [(4.98, Z - .16, .48, .50, .66), (5.3, Z - .14, .38, .42, .50), (5.52, Z - .10, .24, .28, .30), (5.62, Z - .08, .08, .10, .10)], (5.05, 5.3, 5.5), 12, 6); loft(h, [(3.3, Z - 1.06, .30, .10, .10), (3.9, Z - .98, .52, .10, .14), (4.7, Z - .80, .40, .10, .14), (5.0, Z - .70, .20, .1, .1)], 'canopy', 10, smooth=False); h.tube((5.5, 0, Z - .06), (6.0, 0, Z - .10), .02, 'steel', n=5)
    can = [(1.75, Z + .98, .44, .06, .1), (2.2, Z + .96, .60, .34, .1, 3), (3.0, Z + .80, .60, .40, .1, 3), (3.75, Z + .52, .50, .08, .1, 3)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (2.1, 2.5, 2.9, 3.3), .022)
    h.lathe([(0, .50), (.22, .50), (.44, .38), (.56, .14), (.57, 0)], 12, 'canopy', at(-3.7, 0, Z + 1.05, ry=-90)); h.tube((-3.9, 0, Z + 1.35), (-4.95, 0, Z + 1.42), .024, 'steel', n=5); h.box(-3.2, -2.2, -.40, .40, Z - 1.30, Z - 1.05, 'paint', .05); h.beam((2.0, 0, Z + 1.05), (1.9, 0, Z + 1.75), .05, .03, 'wood')
    for s in (-1, 1):
        for x in (1.0, -1.0, -1.9): h.box(x - .17, x + .17, s * hw(x, Z + .45) * .995, s * (hw(x, Z + .45) + .012), Z + .32, Z + .64, 'canopy')
    w = Wing([(.70, 1.95, 4.95, Z - .40, .16), (2.6, 2.00, 4.35, Z - .30, .155), (6.0, 1.95, 3.35, Z - .02, .14), (9.3, 1.78, 2.45, Z + .26, .11), (10.3, 1.45, 1.75, Z + .34, .10), (10.7, .85, .70, Z + .37, .08)]); w.draw(h, 'paint')
    rud = lambda: [(-9.25, Z + .30), (-9.25, Z + 2.52), (-9.75, Z + 2.35), (-10.08, Z + 1.70), (-10.10, Z + .55), (-9.9, Z + .30)]
    italy(h, w, hw, [(w, 1, .55, 7.9, .75), (w, -1, .55, 7.9, .75)], rud(), (-9.35, Z + 1.45, .62, .95, .14), (-5.6, -4.8, secs), 1.85, .06)
    for s in (-1, 1):
        nacelle(g, h, s, s * 2.62, 3.05, Z - .32, .70, 1.10, 4.55, 1.70, spin=(.24, .15)); gear(g, s * 2.62, (1.3, Z - .55), (.10, -1.48), .55, .30, back=87, fork=.24)
        fin(h, [(-8.25, Z + .30), (-8.45, Z + 1.30), (-8.85, Z + 2.25), (-9.2, Z + 2.58), (-9.75, Z + 2.38), (-10.1, Z + 1.70), (-10.13, Z + .50), (-9.9, Z + .24)], .12, 'paint', Matrix.Translation((0, s * 1.85, 0))); h.beam((-9.0, s * .30, Z + .85), (-9.0, s * 1.82, Z + 1.30), .10, .04, 'paint2')
    tailplane(h, 3.57, -8.1, 2.40, 1.50, Z + .38); h.beam((-9.2, 0, Z), (-9.45, 0, Z - .22), .08, .08, 'paint2'); wheel_of(h, (-9.5, 0, Z - .28), .23, .14); stands(h, 1.4, 11)
    g.place('seat_1', (2.6, .3, Z + .2)); g.place('muzzle_mg', (6.0, 0, Z - .10)); g.place('muzzle_mg_2', (-4.95, 0, Z + 1.42), (-1, 0, .3)); g.place('bomb', (.4, 0, Z - 1.2))
    return exact(g, 16.68, 21.56).build('aircraft')


def sm79():
    """Savoia-Marchetti SM.79, the Sparviero: three engines, low wings, the hump behind the cockpit in which a gunner sits, a gondola below for the bomb-aimer, a tall curved fin."""
    g = Model('SM79', coat(2.25, 2.4)); h = g.part('hull'); Z = 2.42
    secs = [(-10.35, Z + .36, .08, .42, .40), (-7.8, Z + .50, .34, .74, .74, 2.6), (-5.2, Z + .33, .62, 1.08, 1.10, 3), (-2.4, Z + .28, .85, 1.28, 1.36, 3.2), (.2, Z + .12, .93, 1.24, 1.22, 3.2), (2.3, Z + .04, .86, 1.02, 1.00, 2.8), (3.85, Z, .72, .82, .84, 2.2)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 5.05, 0, Z, .74, 1.18, 'paint'); propeller(g, (5.12, 0, Z), 1.60, spin=(.44, .20), name='screw_3', chord=.26, hub='paint2')
    hump = [(-4.6, Z + 1.20, .28, .06, .1), (-2.4, Z + 1.30, .50, .34, .1), (-.6, Z + 1.22, .62, .74, .1, 2.6), (.75, Z + 1.18, .62, .76, .1, 2.8)]; loft(h, hump, 'paint', 12)
    can = [(.72, Z + 1.18, .63, .77, .1, 2.8), (1.35, Z + 1.10, .64, .72, .1, 2.8), (2.25, Z + .98, .56, .12, .1, 2.8)]; loft(h, can, 'canopy', 12, smooth=False); hoops(h, can, (.78, 1.35, 1.8), .024); h.beam((1.35, 0, Z + 1.82), (2.25, 0, Z + 1.10), .04, .03, 'paint')
    h.lathe([(0, .30), (.05, .30)], 10, 'soot', at(-1.55, 0, Z + 1.70, ry=-84)); h.tube((-1.6, 0, Z + 1.72), (-2.6, 0, Z + 1.92), .024, 'steel', n=5); h.tube((-.2, 0, Z + 1.95), (.75, 0, Z + 2.06), .022, 'steel', n=5)
    loft(h, [(-4.4, Z - .98, .10, .2, .06), (-3.6, Z - 1.02, .36, .2, .42), (-1.8, Z - 1.06, .38, .2, .46), (-.9, Z - 1.04, .16, .2, .10)], 'paint', 10); h.box(-4.0, -3.5, -.30, .30, Z - 1.38, Z - 1.10, 'canopy', .03); h.tube((-4.0, 0, Z - 1.3), (-4.8, 0, Z - 1.42), .022, 'steel', n=5)
    for s in (-1, 1):
        for x, zz in ((-.3, 1.52), (.35, 1.52)): h.box(x - .20, x + .20, s * .585, s * .625, Z + zz - .13, Z + zz + .17, 'canopy')
        for x in (-3.6, -4.2): h.box(x - .22, x + .22, s * hw(x, Z + .55) * .995, s * (hw(x, Z + .55) + .012), Z + .40, Z + .72, 'canopy')
    w = Wing([(.80, 2.15, 4.35, Z - .68, .17), (2.9, 2.00, 4.00, Z - .56, .165), (6.2, 1.45, 3.05, Z - .30, .14), (8.8, .85, 2.15, Z - .08, .12), (9.7, .45, 1.45, Z + .0, .10), (10.1, -.05, .60, Z + .03, .08)]); w.draw(h, 'paint')
    fn = [(-7.5, Z + 1.15), (-8.2, Z + 1.95), (-8.95, Z + 2.62), (-9.55, Z + 2.86), (-10.25, Z + 2.72), (-10.50, Z + 2.30), (-10.52, Z + .30), (-9.9, Z + .02), (-8.8, Z + .6)]; fin(h, fn, .15, 'paint'); tailplane(h, 3.70, -7.7, 2.35, 1.55, Z + 1.10, struts=-.85)
    italy(h, w, hw, [(w, 1, .15, 7.4, .78), (w, -1, .15, 7.4, .78)], [(-9.62, Z + .10), (-9.62, Z + 2.80), (-10.22, Z + 2.68), (-10.45, Z + 2.28), (-10.47, Z + .34), (-9.95, Z + .08)], (-9.65, Z + 1.72, .75, .98, .15), (-5.9, -5.1, secs), 0, .075)
    for s in (-1, 1): nacelle(g, h, s, s * 2.95, 3.65, Z - .38, .74, 1.18, 4.9, 1.60, spin=(.40, .19)); gear(g, s * 2.95, (1.7, Z - .70), (.12, -1.10), .58, .34, back=98, fork=.26)
    tailwheel(h, -9.6, Z + .2, Z - .20, .22); stands(h, 1.8, 9); g.place('seat_1', (1.3, .3, Z + .6)); g.place('muzzle_mg', (.75, 0, Z + 2.06)); g.place('muzzle_mg_2', (-2.6, 0, Z + 1.92), (-1, 0, .3)); g.place('bomb', (0, 0, Z - 1.2))
    return exact(g, 16.20, 20.20).build('aircraft')


def cr32():
    """a-guns' CR.32 with Italy's own marks instead of those of Franco's side."""
    old = planes2.disc, planes2.patch, planes2.exact, planes2.paints; Z = 1.55
    def tail(g, l, s):
        h = next(p for p in g.parts if p.name == 'hull'); italy(h, None, None, [], [(-4.42, Z + .05), (-4.42, Z + 1.02), (-4.68, Z + .98), (-4.90, Z + .66), (-4.90, Z + .05)], (-4.42, Z + .58, .34, .40, .09)); return old[2](g, l, s)
    def put(h, where, c, rings, n=14):
        if hasattr(where[0], 'wing'): old[0](h, where, c, [(rings[0][0], 'black'), (rings[0][0] * .86, 'white')], n)
    planes2.disc, planes2.patch, planes2.exact, planes2.paints = put, lambda *a, **k: None, tail, lambda *a, **k: coat(k.get('line'), k.get('size', 1.6), .30, .22)
    try: kit.SUFFIX[0] = 'Italian' + kit.SUFFIX[0]; return planes2.cr32()
    finally: planes2.disc, planes2.patch, planes2.exact, planes2.paints = old


def war(make):
    def go():
        WAR[0], kit.SUFFIX[0] = True, '_1940'
        try: return make()
        finally: WAR[0], kit.SUFFIX[0] = False, ''
    return go
def peace(make):
    def go():
        try: return make()
        finally: kit.SUFFIX[0] = ''
    return go


ALL = {k: peace(f) for k, f in dict(sm79=sm79, cr42=cr42, g50=g50, br20=br20, cr32it=cr32).items()} | {k + '_1940': war(f) for k, f in dict(sm79=sm79, cr42=cr42, g50=g50, br20=br20, cr32it=cr32).items()}
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f], kind='aircraft')
