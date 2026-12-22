"""Field guns and howitzers of the older kind: spoked wheels, a trail in one piece, a flat shield. Most of Poland's, France's and Russia's guns in 1939, and Germany's reserve.
Barrel lengths (m) and where from (w: English wikipedia; r: remembered, not looked up):
  75 mm mle 1897, wz. 97: 2.69 (36 calibres), width 2.0 with hubs, height 1.4, -11 to +18 (w).   75 mm wz. 02/26: 2.286 (30 calibres) (r).   76 mm M1902/30: 40 calibres = 3.05, 1350 kg, -3 to +37 (w)
  7.5 cm FK 16 nA: 2.70 (36), 1524 kg, -9 to +44 (w).   7.5 cm Geb. K. 15 (Skoda): 1.15 (15.4), 613 kg, -10 to +50 (w).   76 mm M1927: 1.25 (16.4), 780 kg, length 3.5, width 1.7, height 1.3 (w)
  100 mm wz. 14/19 (Skoda): 2.4 (24), 1505 kg, -7.5 to +48 (w).   122 mm M1910/30: 1.56 (12.8), 1466 kg, height 1.84, -3 to +45 (w).   152 mm M1909/30: 2.16 (14), 2810 kg, length 5.84, width 1.89, height 1.92 (w)
  105 mm wz. 13 (Schneider): 2.987 (28.4), 2300 kg, length 6.3, -5 to +37 (w).   155 mm wz. 17 (Schneider): 2.332 (15), 3300 kg, length 5.78, track 1.52, 0 to +42 (w).   105 mm wz. 29: see at2.py
Shapes from Commons: the 75 in the museums of Verdun, Saumur and Washington (AWM), Schneider's 155 in Polish and Finnish hands. Wheel sizes: French 1.33 m, others guessed 1.33 or 1.22."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from wagons import stuffs
import mats, check


def shield(h, rows, slot, join, bend=None, t=.006, mat='paint', far=True, studs=(.3, .8)):
    """A shield of two halves that meet above the barrel. rows: (z, x, half width) from below; slot: half width of the gap for the barrel, up to height `join`;
    bend: (y, k): beyond y the plate goes back by k for every metre."""
    if rows[0][0] < join < rows[-1][0] and not any(abs(r[0] - join) < 1e-6 for r in rows):         # both halves need a row where they meet
        i = next(i for i, r in enumerate(rows) if r[0] > join); a, b = rows[i - 1], rows[i]; u = (join - a[0]) / (b[0] - a[0])
        rows = rows[:i] + [tuple(p + (q - p) * u for p, q in zip(a, b))] + rows[i:]
    def put(x, y, z): return (x - (max(0, y - bend[0]) * bend[1] if bend else 0), y, z)
    for s in (-1, 1):
        def half(rs, inner):
            v, n = [], 3 if bend else 2
            for z, x, w in rs:
                for y in [inner] + ([min(bend[0], w * .85)] if bend else []) + [w]: p = put(x, y, z); v.append((p[0], s * p[1], p[2]))
            f = [(n * i + k, n * i + k + 1, n * i + k + 1 + n, n * i + k + n) for i in range(len(rs) - 1) for k in range(n - 1)]
            h.sheet(v, f if s > 0 else [q[::-1] for q in f], t, mat)
        with h.levels(0, 1, 2) if far else h.levels(0, 1, 2, 3):
            low, high = [r for r in rows if r[0] <= join + 1e-6], [r for r in rows if r[0] >= join - 1e-6]
            if len(low) > 1: half(low, slot)
            if len(high) > 1: half(high, .001)
        a, b = rows[0], rows[-1]
        n = V((b[0] - a[0], 0, a[1] - b[1])).normalized()
        P = []
        for z, x, w in [r for r in rows[:-1] if r[0] < join - .02]:
            for q in studs:
                y = slot + (w - slot) * q; p = put(x, y, z + .05); k = (z + .05 - a[0]) / (b[0] - a[0]); P.append((a[1] + (b[1] - a[1]) * k + p[0] - x + .003, s * y, z + .05))
        h.rivets(P, n, .013, mat)
    if far:
        with h.levels(3): h.sheet([put(rows[0][1], rows[0][2], rows[0][0])[:1] + (-rows[0][2], rows[0][0]), put(rows[0][1], rows[0][2], rows[0][0])[:1] + (rows[0][2], rows[0][0]),
                                   (rows[-1][1], rows[-1][2], rows[-1][0]), (rows[-1][1], -rows[-1][2], rows[-1][0])], [(0, 1, 2, 3)], t, mat)


def box_trail(g, R, x0, L, w0, w1, d0, d1, z0=None, foot=.10, spade=(.22, .26), seats=True, mat='paint', rise=.62, extra=None, ribs=2, eye=True, open_=0):
    """A trail like a long narrow box: from x0 behind the axle to -L; w: half widths, d: depths before and behind. open_: length of an opening near the axle where the breech comes down."""
    z0 = R + .02 if z0 is None else z0
    mid = lambda x: z0 + (foot + d1 / 2 - z0) * (x0 - x) / (x0 + L)
    wid = lambda x: w0 + (w1 - w0) * (x0 - x) / (x0 + L)
    dep = lambda x: d0 + (d1 - d0) * (x0 - x) / (x0 + L)
    def draw(t):
        def piece(a, b, levels):
            with t.levels(*levels):
                t.hexa([(b, -wid(b), mid(b) - dep(b) / 2), (a, -wid(a), mid(a) - dep(a) / 2), (a, wid(a), mid(a) - dep(a) / 2), (b, wid(b), mid(b) - dep(b) / 2)],
                       [(b, -wid(b), mid(b) + dep(b) / 2), (a, -wid(a), mid(a) + dep(a) / 2), (a, wid(a), mid(a) + dep(a) / 2), (b, wid(b), mid(b) + dep(b) / 2)], mat, .012)
        if open_:
            for s in (-1, 1):
                with t.levels(0, 1, 2): t.beam((x0, s * (wid(x0) - .025), mid(x0)), (x0 - open_, s * (wid(x0 - open_) - .025), mid(x0 - open_)), .05, dep(x0), mat, .05, dep(x0 - open_))
            piece(x0 - open_ + .02, -L, (0, 1, 2)); piece(x0, -L, (3,))
        else: piece(x0, -L, (0, 1, 2, 3))
        for s in (-1, 1):
            t.rivets([(x, s * wid(x), mid(x) + q * dep(x) * .36) for k in range(8) for x in [x0 - .25 - (x0 + L - .5) * k / 7] for q in (-1, 1)], (0, s, 0), .012, mat)
            x = -L + .42
            t.sweep([(x + .16, s * wid(x), mid(x) + .02), (x + .15, s * (wid(x) + .09), mid(x) + .03), (x - .15, s * (wid(x) + .09), mid(x) + .02), (x - .16, s * wid(x), mid(x))], .012, 'steel', 5)      # handles
            if seats:
                y = s * (w0 + .24)
                seat(t, (x0 - .62, y, R + .10), .15, 'leather', (x0 - .40, s * wid(x0 - .4), mid(x0 - .4)))
        t.box(-L - .05, -L + .16, -w1 - .03, w1 + .03, foot - .01, foot + d1 + .02, mat, .015)
        if spade: dished(t, -L - .02, foot + .02, spade[0], spade[1], back=.14, t=.012)
        if eye: t.beam((-L - .03, 0, foot + d1 * .5), (-L - .15, 0, foot + d1 * .5), .08, .06, 'steel'); t.ring((-L - .22, 0, foot + d1 * .5), (0, 0, 1), .06, .022, 'steel', 12, 5)
        t.beam((-L + .16, 0, foot + d1 + .02), (-L + .02, 0, foot + d1 + .10), .05, .04, 'steel')                # socket for the handspike
        t.tube((-L + .9, w1 + .045, mid(-L + .9)), (x0 - .75, w0 + .04, mid(x0 - .75) + .02), .014, 'wood', n=5)
        if extra: extra(t, mid, wid)
    return one_trail(g, R, L, draw, eye=(-L - .22, 0, foot + d1 * .5), rise=rise)


def sight(h, x, y, z, top): h.box(x - .05, x + .05, y - .04, y + .04, z, z + .14, 'steel', .01); h.tube((x, y, z + .13), (x, y, top), .020, 'steel', n=6); h.box(x - .045, x + .045, y - .03, y + .03, top - .03, top + .06, 'steel', .008)
def wheels_of_hand(h, x, y, z, r=.10, both=True):
    h.handwheel((x, y, z), (0, 1, 0), r, 'steel', 4, 10); h.tube((x, y * .5, z), (x, y, z), .015, 'steel', n=5)
    if both: h.handwheel((x - .06, -y, z - .04), (0, -1, 0), r, 'steel', 4, 10); h.tube((x - .06, -y * .5, z - .04), (x - .06, -y, z - .04), .015, 'steel', n=5)
def axle(h, R, TR, r=.045): h.tube((0, -TR + .06, R), (0, TR - .06, R), r, 'steel', n=8)
PLACES = ((-.70, .60), (-.75, -.60), (-1.35, -.52), (-1.8, .52), (-2.5, -.70), (-3.1, .6, 0), (-2.6, 2.3, 0))


def m1897(name='Field75', rgb=mats.POLISH, tyres=False):
    """The French 75 of 1897: long slipper under the barrel, rollers behind the muzzle, a shield like a barn door."""
    g = Model(name, stuffs(rgb), crew=7)
    R, TR, Z = (.44, .74, .82) if tyres else (.667, .755, 1.00)
    h = g.part('hull')
    axle(h, R, TR); h.box(-.16, .12, -.20, .20, R - .08, R + .10, 'paint', .02)
    for s in (-1, 1): h.prism([(-.28, R + .06), (.14, R + .06), (.10, Z - .12), (.0, Z - .02), (-.14, Z - .02), (-.26, Z - .14)], s * .15, s * .175, 'paint'); h.tube((-.06, s * .13, Z - .10), (-.06, s * .20, Z - .10), .05, 'steel', n=8)
    x = lambda z: .30 - (z - Z + .55) * .10
    d = Z - 1.0
    shield(h, [(z + d, x(z + d), w) for z, w in ((.46, .58), (.90, .62), (1.24, .62), (1.43, .62))], .19, 1.24 + d, studs=(.25, .85))
    for s in (-1, 1):
        h.sheet([(x(.46 + d) + .10, s * .03, .20 + d * .5), (x(.46 + d) + .10, s * .56, .20 + d * .5), (x(.46 + d), s * .57, .455 + d), (x(.46 + d), s * .03, .455 + d)], [(0, 1, 2, 3) if s > 0 else (3, 2, 1, 0)], .006, 'paint')      # flap
        h.beam((x(1.1 + d) - .01, s * .45, 1.1 + d), (-.06, s * .30, R + .05), .025, .025, 'paint')
        if not tyres:                                           # the brake under the wheels, by which the gun was anchored
            h.beam((-.30, s * .20, R - .16), (-R - .03, s * (TR - .10), R - .14), .035, .045, 'paint'); h.box(-R - .075, -R + .012, s * (TR - .12), s * (TR + .05), R - .26, R - .02, 'steel', .01)
    h.tube((x(.46 + d) - .01, -.55, .46 + d), (x(.46 + d) - .01, .55, .46 + d), .013, 'steel', n=5)
    wheels_of_hand(h, -.42, .30, Z - .22, .09); sight(h, -.34, .24, Z + .02, Z + .34)
    e = g.part('gun', (-.06, 0, Z - .10), 'hull', arc=[-11, 18])
    e.prism([(-.13, Z - .06), (-.13, Z - .20), (-.07, Z - .29), (.07, Z - .29), (.13, Z - .20), (.13, Z - .06)], -.62, 1.10, 'paint', 'x'); e.box(-.60, 1.08, -.145, .145, Z - .085, Z - .06, 'steel')
    e.lathe([(1.10, .045), (1.13, .045)], 8, 'steel', at(0, 0, Z - .18))
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=1.10)
    barrel(b, 0, Z, [(-.60, .12), (-.58, .135), (-.10, .135), (-.04, .118), (.62, .105), (.66, .090), (1.86, .066), (1.90, .078), (2.06, .078), (2.08, .070)], 'paint', .0375, 14)
    b.lathe([(-.62, .11), (-.60, .13)], 12, 'steel', at(0, 0, Z)); b.beam((-.63, 0, Z + .02), (-.72, .10, Z + .10), .03, .035, 'steel'); b.box(-.45, 1.0, -.10, .10, Z - .10, Z - .05, 'paint2')
    for s in (-1, 1): b.prism([(1.84, Z - .02), (2.02, Z - .02), (2.03, Z - .13), (1.85, Z - .13)], s * .035, s * .115, 'paint')         # the hood of the muzzle rollers
    g.place('muzzle', (2.08, 0, Z), parent='barrel')
    if tyres: wheels(g, lambda w: tyre_wheel(w, R, .19, rim=.62, holes=6, cap=.07), TR, R)
    else: wheels(g, lambda w: wood_wheel(w, R, .07, 'woodpaint', 14, .095, .36, spoke=.052), TR, R)
    box_trail(g, R, -.05, 2.62, .20, .11, .20, .11, rise=.62)
    crew(g, *PLACES, clips=('ServeLow', 'ServeLow', 'LoadLow') if tyres else None)
    return g.build()


def putilov(name, rgb, muzzle, length, prof):
    """76 mm gun of 1902 and what Poland and Russia made of it later: recoil gear under the barrel, an upper and a lower shield."""
    g = Model(name, stuffs(rgb), crew=7)
    R, TR, Z = .667, .76, 1.03
    h = g.part('hull')
    axle(h, R, TR); h.box(-.18, .14, -.22, .22, R - .09, R + .10, 'paint', .02)
    for s in (-1, 1): h.prism([(-.34, R + .05), (.16, R + .05), (.08, Z - .06), (-.12, Z - .06), (-.32, Z - .22)], s * .16, s * .185, 'paint'); h.tube((-.02, s * .14, Z - .12), (-.02, s * .22, Z - .12), .05, 'steel', n=8)
    x = lambda z: .27 - (z - .5) * .22
    shield(h, [(z, x(z), w) for z, w in ((.50, .56), (.90, .61), (1.26, .61), (1.44, .60), (1.56, .50))], .17, 1.26, studs=(.3, .85))
    h.sheet([(.36, -.55, .24), (.36, .55, .24), (.27, .56, .495), (.27, -.56, .495)], [(0, 1, 2, 3)], .006, 'paint')
    for s in (-1, 1):
        h.beam((x(1.2) - .01, s * .44, 1.2), (-.10, s * .24, R + .06), .025, .025, 'paint'); h.tube((x(1.26), s * .20 - .06, 1.27), (x(1.26), s * .20 + .06, 1.27), .012, 'steel', n=5)
        h.beam((.0, s * (TR - .12), R + .03), (-.95, s * .12, .50), .035, .035, 'steel')                          # stays from the axle to the trail
        h.box(x(.7) + .005, x(.7) + .10, s * .30, s * .52, .62, .80, 'paint2', .01) if s < 0 else None
    h.box(0, .006, -.05, .05, -.05, .05, 'bore', M=look((x(1.16) + .004, .30, 1.16), (x(1.16) + 1.004, .30, 1.38)))
    wheels_of_hand(h, -.44, .30, Z - .26, .10); sight(h, -.34, .24, Z + .0, Z + .36)
    e = g.part('gun', (-.02, 0, Z - .12), 'hull', arc=[-5, 37])
    e.lathe([(-.70, .08), (-.68, .095), (1.06, .095), (1.08, .105), (1.14, .105), (1.15, .085), (1.18, .085), (1.19, .03)], 14, 'paint', at(0, 0, Z - .19)); e.box(-.62, 1.02, -.07, .07, Z - .13, Z - .07, 'paint', .01)      # the round recoil cylinder of the 1902
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.95)
    barrel(b, 0, Z, prof, 'paint', .038, 14)
    b.box(muzzle - length, muzzle - length + .30, -.125, .125, Z - .12, Z + .12, 'paint', .03); b.beam((muzzle - length + .05, -.12, Z + .03), (muzzle - length - .04, -.20, Z + .12), .03, .03, 'steel'); b.lathe([(-.004, .06), (0, .05)], 10, 'bore', at(muzzle - length, 0, Z, rz=180))
    b.box(-.50, .70, -.05, .05, Z - .11, Z - .06, 'paint2')
    g.place('muzzle', (muzzle, 0, Z), parent='barrel')
    wheels(g, lambda w: wood_wheel(w, R, .07, 'woodpaint', 14, .095, .36, spoke=.052), TR, R)
    box_trail(g, R, -.05, 2.75, .21, .12, .22, .12, rise=.62, open_=.55 if 'Putilov' in name or '76' in name else 0)
    crew(g, *PLACES)
    return g.build()


def wz0226(): return putilov('Field75Putilov', mats.POLISH, 1.72, 2.286, [(-.30, .105), (.50, .100), (.54, .082), (1.52, .058), (1.55, .070), (1.70, .070), (1.72, .062)])
def m0230(): return putilov('Field76', mats.SOVIET, 2.38, 3.048, [(-.40, .110), (.55, .105), (.60, .086), (2.18, .056), (2.21, .068), (2.36, .068), (2.38, .060)])


def fk16():
    """7.5 cm FK 16 nA: the gun of 1916 with a new barrel; shield with a round top, seats on the axle."""
    g = Model('German75', stuffs(mats.GREY, [(mats.BROWN, .33, 1.8)], seed=4), crew=7)
    R, TR, Z = .665, .765, 1.06
    h = g.part('hull')
    axle(h, R, TR, .05); h.box(-.18, .16, -.22, .22, R - .09, R + .10, 'paint', .02)
    for s in (-1, 1): h.prism([(-.36, R + .05), (.18, R + .05), (.08, Z - .04), (-.12, Z - .04), (-.34, Z - .22)], s * .165, s * .19, 'paint'); h.tube((-.02, s * .15, Z - .10), (-.02, s * .23, Z - .10), .055, 'steel', n=8)
    x = lambda z: .30 - (z - .52) * .16 - max(0, z - 1.22) * .55 - max(0, z - 1.40) * 1.3
    shield(h, [(z, x(z), w) for z, w in ((.52, .57), (1.0, .60), (1.24, .60), (1.40, .64), (1.52, .64), (1.60, .63))], .18, 1.24, studs=(.35, .85))
    h.sheet([(.40, -.55, .24), (.40, .55, .24), (.30, .56, .515), (.30, -.56, .515)], [(0, 1, 2, 3)], .006, 'paint')
    for s in (-1, 1): h.beam((x(1.2) - .01, s * .40, 1.2), (-.14, s * .24, R + .06), .028, .028, 'paint'); h.beam((.0, s * (TR - .13), R + .03), (-.85, s * .16, .52), .035, .035, 'steel')
    h.box(0, .006, -.05, .05, -.05, .05, 'bore', M=look((x(1.14) + .004, .28, 1.14), (x(1.14) + 1.004, .28, 1.30)))
    wheels_of_hand(h, -.46, .32, Z - .26, .11); sight(h, -.36, .25, Z + .02, Z + .38)
    e = g.part('gun', (-.02, 0, Z - .10), 'hull', arc=[-9, 44])
    e.lathe([(-.74, .09), (-.72, .115), (1.08, .115), (1.12, .125), (1.17, .125), (1.18, .10), (1.21, .04)], 14, 'paint', at(0, 0, Z - .20)); e.box(-.70, 1.04, -.09, .09, Z - .14, Z - .08, 'paint', .01)
    for s in (-1, 1): e.box(-.70, 1.04, s * .12, s * .14, Z - .12, Z - .09, 'steel')
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=1.0)
    barrel(b, 0, Z, [(-.42, .115), (.55, .110), (.60, .090), (1.86, .060), (1.89, .072), (2.04, .072), (2.06, .064)], 'paint', .0375, 14)
    b.box(-.64, -.36, -.13, .13, Z - .125, Z + .125, 'paint', .03); b.box(-.58, -.42, -.155, .135, Z - .06, Z + .06, 'steel', .008); b.box(-.52, .80, -.06, .06, Z - .12, Z - .07, 'paint2')
    g.place('muzzle', (2.06, 0, Z), parent='barrel')
    wheels(g, lambda w: wood_wheel(w, R, .075, 'woodpaint', 12, .10, .36, spoke=.056), TR, R)
    box_trail(g, R, -.05, 2.70, .22, .13, .22, .12, rise=.62, open_=.75)
    crew(g, *PLACES)
    return g.build()


def skoda(name='Howitzer100', coat=None):
    """100 mm howitzer wz. 14/19, Skoda's of 1914 with a longer barrel: the recoil gear lies on top of it."""
    g = Model(name, coat or stuffs(mats.POLISH), crew=7)
    R, TR, Z = .65, .765, 1.08
    h = g.part('hull')
    axle(h, R, TR, .055); h.box(-.20, .18, -.24, .24, R - .10, R + .12, 'paint', .02)
    for s in (-1, 1): h.prism([(-.44, R + .02), (.20, R + .02), (.12, Z - .02), (-.10, Z + .03), (-.40, Z - .20)], s * .20, s * .23, 'paint'); h.tube((-.02, s * .18, Z - .02), (-.02, s * .27, Z - .02), .06, 'steel', n=8)
    x = lambda z: .36 - (z - .50) * .24
    shield(h, [(z, x(z), w) for z, w in ((.50, .57), (.95, .61), (1.36, .61), (1.47, .60), (1.52, .54))], .23, 1.36, studs=(.35, .85))
    h.sheet([(.46, -.55, .24), (.46, .55, .24), (.36, .56, .495), (.36, -.56, .495)], [(0, 1, 2, 3)], .006, 'paint')
    for s in (-1, 1): h.beam((x(1.3) - .01, s * .46, 1.3), (-.16, s * .26, R + .06), .03, .03, 'paint'); h.beam((.0, s * (TR - .13), R + .03), (-.95, s * .20, .52), .04, .04, 'steel')
    h.box(0, .006, -.055, .055, -.05, .05, 'bore', M=look((x(1.22) + .004, .34, 1.22), (x(1.22) + 1.004, .34, 1.46)))
    wheels_of_hand(h, -.50, .34, Z - .28, .12); sight(h, -.38, .30, Z + .02, Z + .40)
    e = g.part('gun', (-.02, 0, Z), 'hull', arc=[-7, 48])
    e.box(-.62, .98, -.13, .13, Z - .24, Z - .10, 'paint', .025)
    e.box(-.60, .90, -.12, .12, Z + .10, Z + .26, 'paint', .035)
    for q in (-.055, .055): e.lathe([(.90, .046), (1.0, .046), (1.02, .03)], 8, 'steel', at(0, q, Z + .18))
    for a in (-.45, .15, .70): e.box(a, a + .07, -.16, .16, Z - .18, Z + .20, 'paint2', .02)
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.90)
    barrel(b, 0, Z, [(-.45, .13), (.95, .125), (1.0, .105), (1.60, .090), (1.62, .104), (1.73, .104), (1.75, .096)], 'paint', .05, 16)
    b.box(-.65, -.40, -.16, .16, Z - .15, Z + .15, 'paint', .035); b.box(-.60, -.46, -.19, .165, Z - .08, Z + .08, 'steel', .01); b.beam((-.55, -.17, Z + .06), (-.62, -.24, Z + .20), .03, .035, 'steel')
    g.place('muzzle', (1.75, 0, Z), parent='barrel')
    wheels(g, lambda w: wood_wheel(w, R, .08, 'woodpaint', 12, .10, .36, spoke=.060), TR, R)
    box_trail(g, R, -.05, 2.72, .25, .15, .24, .14, rise=.62, open_=.95, spade=(.27, .28))
    crew(g, *PLACES)
    return g.build()


def schneider(name, rgb, R, TR, Z, muzzle, length, prof, bore, L, top, breech, cradle, crew_=PLACES, spokes=12, wide=.09, slot=.24, arc=(0, 42)):
    """Schneider's heavy pieces: the barrel rides on a big sledge that holds the recoil gear and slides with it; a riveted trail."""
    g = Model(name, stuffs(rgb), crew=7)
    h = g.part('hull')
    axle(h, R, TR, .06); h.box(-.24, .20, -.30, .30, R - .12, R + .12, 'paint', .03)
    for s in (-1, 1): h.prism([(-.50, R), (.24, R), (.14, Z - .10), (-.08, Z - .02), (-.24, Z - .02), (-.48, Z - .26)], s * .25, s * .285, 'paint'); h.tube((-.12, s * .22, Z - .08), (-.12, s * .32, Z - .08), .07, 'steel', n=8)
    w0 = TR - .17                                               # the plate goes up between the wheels, then leans far back and spreads over them
    kn = min(1.12, Z + .02)
    x = lambda z: .44 - (z - .45) * .06 - max(0, z - kn) * .72
    shield(h, [(.45, x(.45), w0 - .02), (kn - .15, x(kn - .15), w0), (kn + .06, x(kn + .06), w0), (2 * R + .02, x(2 * R + .02), w0 + .02), (2 * R + .09, x(2 * R + .09), TR + .02), (top, x(top), TR + .02)], slot, 2 * R + .09, studs=(.35, .85))
    h.sheet([(.50, -w0 + .04, .22), (.50, w0 - .04, .22), (.44, w0 - .02, .445), (.44, -w0 + .02, .445)], [(0, 1, 2, 3)], .007, 'paint')
    for s in (-1, 1): h.beam((x(1.3) - .02, s * (w0 - .12), 1.3), (-.30, s * .32, R + .05), .035, .035, 'paint')
    h.box(0, .006, -.06, .06, -.06, .06, 'bore', M=look((x(1.24) + .006, slot + .12, 1.24), (x(1.24) + 1.006, slot + .12, 1.96)))
    wheels_of_hand(h, -.56, .42, Z - .28, .15); sight(h, -.44, .36, Z + .02, Z + .44)
    c0, c1, cw, cd = cradle
    e = g.part('gun', (-.12, 0, Z - .08), 'hull', arc=list(arc))
    for s in (-1, 1): e.box(c0 * .8, c1 * .8, s * (cw + .005), s * (cw + .04), Z - cd - .02, Z - .10, 'paint', .015); e.rivets([(c0 * .7 + (c1 - c0) * .72 * k / 5, s * (cw + .04), Z - .16) for k in range(6)], (0, s, 0), .014, 'paint')
    for s in (-1, 1): e.box(-1.30, c0 * .8, s * (cw - .01), s * (cw + .03), Z - cd - .02, Z - cd + .10, 'paint', .01)            # the slide goes on behind the breech
    e.box(-1.30, c0 * .8, -cw, cw, Z - cd - .03, Z - cd - .01, 'paint2')
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.90)
    b.box(c0, c1, -cw, cw, Z - cd, Z - bore * 1.2, 'paint', .035)
    for q in (-cw * .5, cw * .5): b.lathe([(c1 - .02, cw * .36), (c1 + .05, cw * .36), (c1 + .07, cw * .2)], 8, 'steel', at(0, q, Z - cd * .62))
    barrel(b, 0, Z, prof, 'paint', bore, 16)
    k = muzzle - length
    b.box(k, k + breech[0], -breech[1], breech[1], Z - breech[1], Z + breech[1], 'paint', .04); b.lathe([(-.05, breech[1] * .45), (0, breech[1] * .75)], 12, 'steel', at(k, 0, Z)); b.beam((k - .05, 0, Z + .02), (k - .10, breech[1] + .06, Z + .14), .035, .04, 'steel')
    g.place('muzzle', (muzzle, 0, Z), parent='barrel')
    wheels(g, lambda w: wood_wheel(w, R, wide, 'woodpaint', spokes, .12, .40, spoke=.066, felloe=.085), TR, R)
    def extra(t, mid, wid):
        for x in (-1.0, -1.4): t.box(x - .06, x + .06, -wid(x) + .02, wid(x) - .02, mid(x) - .13, mid(x) - .09, 'paint')
        t.box(-1.35, -.95, -wid(-1.1) - .16, -wid(-1.1), mid(-1.1) - .08, mid(-1.1) + .10, 'paint2', .012); t.box(-L + .6, -L + 1.2, -wid(-L + .9), wid(-L + .9), mid(-L + .9) + .06, mid(-L + .9) + .12, 'paint2', .01)
    box_trail(g, R, -.08, L, .29, .17, .28, .16, rise=.62, open_=min(2.2, L * .6), spade=(.34, .34), seats=False, extra=extra)
    crew(g, *crew_)
    return g.build()


def wz17(name='Howitzer155', rgb=mats.POLISH):
    return schneider(name, rgb, .665, .76, 1.12, 1.46, 2.33, [(-.60, .17), (-.10, .165), (.0, .150), (1.30, .118), (1.32, .132), (1.44, .132), (1.46, .122)], .0775, 4.05, 1.66, (.30, .22), (-.80, .98, .20, .34))
def wz13(name='Gun105Polish', rgb=mats.POLISH):
    return schneider(name, rgb, .665, .79, 1.08, 2.22, 2.99, [(-.50, .135), (.40, .130), (.46, .108), (2.04, .076), (2.07, .090), (2.20, .090), (2.22, .080)], .0525, 3.80, 1.55, (.28, .165), (-.70, 1.15, .155, .29), wide=.085, arc=(-5, 37))


def m1910(): return schneider('Howitzer122', mats.SOVIET, .61, .765, 1.00, .98, 1.56, [(-.45, .135), (.0, .130), (.05, .112), (.86, .094), (.88, .106), (.97, .106), (.98, .098)], .061, 3.0, 1.84, (.26, .17), (-.55, .82, .165, .28), wide=.08, arc=(-3, 43))
def m1909(): return schneider('Howitzer152', mats.SOVIET, .665, .80, 1.10, 1.36, 2.16, [(-.58, .165), (-.05, .16), (.0, .142), (1.20, .114), (1.22, .128), (1.34, .128), (1.36, .118)], .076, 4.20, 1.92, (.30, .21), (-.75, .95, .195, .33), arc=(0, 41))


def small_gun(name, coat, R, TR, Z, muzzle, length, prof, bore, L, rows, bend, wheel, cradle, arc, seats=False, join=None, spade=(.18, .20), ears=None):
    """Regimental and mountain guns: the same bones, shorter."""
    g = Model(name, coat, crew=7)
    h = g.part('hull')
    axle(h, R, TR, .038); h.box(-.14, .12, -.18, .18, R - .06, R + .09, 'paint', .02)
    for s in (-1, 1): h.prism([(-.28, R + .04), (.14, R + .04), (.07, Z - .03), (-.10, Z - .03), (-.26, Z - .16)], s * .14, s * .16, 'paint'); h.tube((-.02, s * .12, Z - .08), (-.02, s * .19, Z - .08), .045, 'steel', n=8)
    if rows: shield(h, rows, .16, join or rows[-2][0], bend=bend, studs=(.35, .85)); x1, z1 = rows[0][1], rows[0][0]
    if rows: h.sheet([(x1 + .10, -rows[0][2] + .03, .16), (x1 + .10, rows[0][2] - .03, .16), (x1, rows[0][2] - .01, z1 - .005), (x1, -rows[0][2] + .01, z1 - .005)], [(0, 1, 2, 3)], .006, 'paint')
    for s in (-1, 1) if ears else ():                           # the upper edge dips between two corners
        z, x, w = rows[-1]; h.sheet([(x, s * ears[0], z), (x, s * w, z), (x - .05, s * (w - .02), ears[1]), (x - .05, s * (ears[0] + .10), ears[1])], [(0, 1, 2, 3) if s > 0 else (3, 2, 1, 0)], .006, 'paint')
    for s in (-1, 1) if rows else (): h.beam((rows[-2][1] - .015, s * .36, rows[-2][0] - .1), (-.12, s * .20, R + .06), .024, .024, 'paint')
    wheels_of_hand(h, -.36, .27, Z - .22, .09); sight(h, -.28, .21, Z - .02, Z + .30)
    e = g.part('gun', (-.02, 0, Z - .08), 'hull', arc=list(arc))
    c0, c1, cw, z0, z1 = cradle
    e.box(c0, c1, -cw, cw, Z + z0, Z + z1, 'paint', .02); e.lathe([(c1 - .02, cw * .7), (c1 + .05, cw * .7), (c1 + .07, cw * .4)], 8, 'steel', at(0, 0, Z + (z0 + z1) / 2))
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.55)
    barrel(b, 0, Z, prof, 'paint', bore, 14); k = muzzle - length
    b.box(k, k + .26, -.115, .115, Z - .115, Z + .115, 'paint', .025); b.box(k + .04, k + .18, -.14, .12, Z - .06, Z + .06, 'steel', .008); b.lathe([(-.004, bore * 1.5), (0, bore * 1.25)], 10, 'bore', at(k, 0, Z, rz=180))
    g.place('muzzle', (muzzle, 0, Z), parent='barrel')
    wheels(g, wheel, TR, R)
    box_trail(g, R, -.05, L, .17, .10, .17, .10, rise=.60, open_=.5, spade=spade, seats=seats)
    crew(g, (-.62, .52), (-.66, -.52), (-1.2, -.45), (-1.55, .45), (-2.2, -.6), (-2.7, .5, 0), (-2.3, 2.0, 0))
    return g.build()


def m1927():
    R = .60
    return small_gun('Regimental76', stuffs(mats.SOVIET), R, .74, .98, .78, 1.25, [(-.22, .085), (.10, .082), (.14, .068), (.74, .054), (.78, .056)], .038, 2.35, [(.42, .30, .55), (.80, .27, .60), (1.06, .24, .60), (1.18, .20, .60)], None,
                     lambda w: cast_wheel(w, R, .085, spokes=12, tyre=.04, hub=.13, cap=.08, wide=.07, narrow=.05), (-.50, .52, .09, -.25, -.08), (-6, 25), ears=(.28, 1.30))
def geb15(name='Mountain75', coat=None):
    R = .46
    return small_gun(name, coat or stuffs(mats.GREY, [(mats.BROWN, .33, 1.1)], seed=8), R, .50, .74, .68, 1.155, [(-.20, .082), (.12, .080), (.16, .066), (.62, .054), (.64, .062), (.68, .060)], .0375, 2.0, [(.34, .32, .42), (.66, .26, .52), (.95, .16, .54), (1.14, .04, .46)], (.26, .40),
                     lambda w: wood_wheel(w, R, .055, 'woodpaint', 10, .075, .26, felloe=.06, spoke=.045), (-.45, .50, .095, -.23, -.08), (-10, 50), spade=(.16, .18))


ALL = dict(geb15sk=lambda: geb15('Mountain75Slovak', stuffs(*mats.CZECH)), skodask=lambda: skoda('Howitzer100Slovak', stuffs(*mats.CZECH)), skodade=lambda: skoda('Howitzer100German', stuffs(mats.GREY)), g1897=lambda: m1897('Field75German', mats.GREY, True), m1910=m1910, m1909=m1909, m1927=m1927, geb15=geb15, m1897=m1897, f1897=lambda: m1897('Canon75', mats.FRENCH), t1897=lambda: m1897('Canon75Tyres', mats.FRENCH, True), wz0226=wz0226, m0230=m0230, fk16=fk16, skoda=skoda, wz17=wz17, wz13=wz13,
           c155=lambda: wz17('Howitzer155French', mats.FRENCH), c105=lambda: wz13('Canon105', mats.FRENCH))
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])
