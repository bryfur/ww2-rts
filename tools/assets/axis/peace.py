"""The German army before the war. NAME_1936: the coat of three colours, until the summer of 1937, no crosses, no numbers, no wireless in the tanks of the line. NAME_1937: grey and brown, still without the crosses, which came with the war. NAME_1940: grey and brown still, the crosses of October 1939.
New: a six-wheeled army lorry of the early thirties (the kind of the Henschel 33 and Krupp L 3 H; 7.4 by 2.5 m from memory, a free composition), the open crew car of the kind of the Buessing-NAG G 31 (5.35 by 2.25 by 2.35 m,
wheelbase 2.715 + .95: de.wikipedia), the machine-gun car Kfz. 13 (4.20 by 1.70 m: en.wikipedia), the machine-gun wagon for two horses (If. 5; free), and the dummy tanks the army exercised with: sheets and cloth over a small car
(Hanomag 2/10, 2.78 by 1.18 m, wheelbase 1.92: de.wikipedia), or pushed by men on two bicycle wheels."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import colours, kit
from kit import *
from parts import *
from cars import *
from lorries import wheels, over, underside, loads, krupp, old
from carts import *
import crosses
import panzer1, panzer2, panzer3, panzer4, panzer_t, armoured_cars, halftracks, small_cars
up = (1, 0, 0)


def before(f, year):
    """The same vehicle without the crosses of the war; in 1936 also without wireless and numbers."""
    def b(v):
        keep = kit.Part.cross; kit.Part.cross = lambda *a, **k: None
        try: f(v)
        finally: kit.Part.cross = keep
        if year < 1937: v.parts.pop('antenna', None); v.places[:] = [p for p in v.places if not p[0].startswith('number_')]
    return b


def six_wheeler(v, load='tilt'):
    h = v.part('hull'); L = v.level; ax = 2.55; k = dict(axles=[(ax, .88, 0), (-1.05, .86, .26), (-2.15, .86, .26)], r=.48, bed=(-3.6, .70), frame=.86, nose=3.5); wheels(v, k['axles'], .48, .20, holes=6, rim=.64); underside(h, k)
    bonnet(h, [(1.75, 1.75, .55, .88, 1.52, 1.72), (3.05, 3.05, .40, .88, 1.46, 1.64)], louvres=20); h.box(3.05, 3.14, -.42, .42, .80, 1.70, 'paint', 3); grille(h, 3.142, 3.142, .35, .35, .88, 1.60, 11, bar='steel')
    cab(h, [(.78, 1.80, .92, .90), (.78, 1.80, .92, 1.62)], windows=False, corner=.06); from halftracks import windscreen
    windscreen(h, 1.78, 1.62, .86, .56, .06); h.box(.80, 1.40, -.80, .80, 1.62, 1.66, 'leather', 1)
    for s in (1, -1): h.tube([(.84, s * .84, 1.60), (.84, s * .84, 2.24)], .02, 3, 'steel', 1)
    h.convex([(x, s * w, z) for s in (1, -1) for x, w, z in ((.74, .90, 2.20), (1.80, .90, 2.16), (.76, .70, 2.32), (1.70, .70, 2.26))], 'tilt', 3); h.box(.74, .80, -.88, .88, 1.60, 2.22, 'tilt', 3)
    for s in h.mirror():
        mudguard(h, [(3.20, .74), (3.08, 1.02), (2.78, 1.13), (2.30, 1.12), (1.96, .90), (1.78, .60)], .46, 1.12, .03, keep=(0, 1, 3, 5) if L else None); h.box(.80, 1.80, .92, 1.12, .54, .59, 'boards', 1); h.box(-.35, .55, .76, 1.10, .62, .96, 'paint', 1)
    for s in (1, -1): headlamp(h, (3.18, s * .62, 1.26), .12, stalk=.10, lod=1); h.tube([(3.3, s * 1.1, .74), (3.3, s * 1.1, 1.36)], .010, 3, 'white', 0)
    bumper(h, 3.55, 1.10, .72, .12, bend=.02)
    with h.at(frame((3.552, 0, .72), (1, 0, 0))): number_plate(h)
    body(h, -3.62, .68, 1.22, 1.24, .62, 3, 6)
    with h.at(frame((-3.64, .75, 1.02), (-1, 0, 0))): number_plate(h, .36, .16)
    loads(v, h, load, (-3.62, .68, 1.21, 1.24, 1.86), 3.0, 5, 'canvas'); v.place('hitch', (-3.7, 0, .84), (-1, 0, 0)); v.place('exhaust', (-1.6, -.8, .5), (-1, -.3, 0)); v.place('seat_driver', (1.15, .42, 1.42)); v.place('seat_1', (1.15, -.42, 1.42))


def crew_car(v):
    """An open car on six wheels with three rows of seats and its spare wheels at the sides."""
    from halftracks import windscreen
    h = v.part('hull'); L = v.level; r = .43; fx = 1.80; wheels(v, [(fx, .77, 0), (fx - 2.715, .80, 0), (fx - 3.665, .80, 0)], r, .18, holes=6, rim=.62); chassis(h, -2.5, 2.5, .62, .36, .15); [axle(h, x, r, .74, ball=x < 0) for x in (fx, fx - 2.715, fx - 3.665)]
    bonnet(h, [(1.02, 1.02, .54, .74, 1.30, 1.48), (2.18, 2.18, .36, .74, 1.24, 1.40)], louvres=18); h.box(2.18, 2.26, -.38, .38, .68, 1.46, 'paint', 3); grille(h, 2.262, 2.262, .31, .31, .76, 1.38, 11, bar='steel'); small_cars.tub(h, [(-2.62, .86, .74, 1.38), (-2.4, .92, .70, 1.40), (.80, .92, .66, 1.40), (1.04, .74, .68, 1.46)], floor=.78)
    windscreen(h, 1.0, 1.46, .74, .56, .08); small_cars.folded_top(h, -2.25, 1.42, .86, .62); steering(h, (.72, .38, 1.52), .21, 40) if L < 2 else None
    for j, x in enumerate((.25, -.75, -1.75)):
        h.box(x - .22, x + .24, -.80, .80, .98, 1.12, 'leather', 1); h.box(x - .32, x - .22, -.82, .82, .98, 1.56, 'leather', 2)
        for i, y in enumerate((.42, -.42)): v.place('seat_driver' if j == 0 and i == 0 else f'seat_{j * 2 + i}', (x + .02, y, 1.12))
    for s in h.mirror():
        mudguard(h, [(2.34, .64), (2.22, .92), (1.94, 1.02), (1.55, 1.0), (1.28, .80), (1.12, .52)], .42, 1.02, .03, keep=(0, 1, 3, 5) if L else None); armoured_cars.guard(h, [(-.30, .56), (-.52, 1.0), (-2.30, 1.0), (-2.52, .56)][::-1], .60, 1.02); h.box(-.30, 1.14, .74, 1.02, .46, .51, 'boards', 1)
        h.lathe([(-.06, r * .5), (-.07, r * .93), (0, r), (.07, r * .93), (.06, r * .6), (.03, r * .3), (.05, 0)] if L == 0 else [(-.07, r), (.07, r), (.05, 0)], v.seg(16), (.86, .94, .92), 'y', ['rubber'] * 4 + ['paint'] * 2 if L == 0 else ['rubber', 'paint'], 2)
        for x0, x1 in ((-.02, .50), (-1.42, -.52)) if L == 0 else ():
            with h.at(frame(((x0 + x1) / 2, .921, 1.14), (0, 1, 0))): h.rect(x1 - x0, .46); h.box((x1 - x0) * .3, (x1 - x0) * .42, .1, .12, 0, .02, 'steel', -1, 'z-')
    for s in (1, -1): headlamp(h, (2.30, s * .52, 1.14), .11, stalk=.08, lod=1)
    bumper(h, 2.68, .92, .60, .10, bend=.02)
    with h.at(frame((2.682, 0, .60), (1, 0, 0))): number_plate(h, .42, .09)
    with h.at(frame((-2.625, .5, .98), (-1, 0, 0))): number_plate(h, .32, .15)
    v.place('hitch', (-2.7, 0, .62), (-1, 0, 0)); v.place('exhaust', (-1.0, -.8, .45), (-1, -.3, 0))


def kfz13(v, gun=True):
    """The open armoured car on a passenger car's frame; the soldiers called it the bathtub. One machine gun behind a small shield. `gun`=False: Kfz. 14 with a frame aerial."""
    h = v.part('hull'); L = v.level; r = .37; fx, rx = 1.28, -1.52; wheels(v, [(fx, .67, 0), (rx, .67, 0)], r, .17, holes=6, rim=.62); chassis(h, -1.95, 1.8, .52, .30, .12); [h.tube([(x, -.6, r), (x, .6, r)], .04, 5, 'dark', 0, caps=False) for x in (fx, rx)]
    ST = [(-2.05, [(.36, 1.00), (.42, .92), (.38, .52)]), (-1.55, [(.56, 1.36), (.66, 1.06), (.52, .50)]), (.35, [(.60, 1.36), (.74, 1.04), (.54, .48)]), (.66, [(.54, 1.12), (.66, 1.00), (.50, .48)]), (1.72, [(.34, 1.00), (.42, .86), (.34, .52)]), (1.90, [(.30, .86), (.34, .80), (.30, .54)])]
    if L >= 2: ST = [ST[i] for i in ((0, 1, 2, 3, 5) if L == 2 else (0, 1, 3, 5))]
    faceted(h, ST, open_=(1,) if L == 0 else ())
    with h.at(frame((0, 0, 1.36), (0, 0, 1), up)):
        rim = [(-.54, -1.55), (.54, -1.55), (.58, .35), (-.58, .35)]; halftracks.room(h, rim, .55) if L == 0 else h.poly([(x, y, .001) for x, y in rim], 'dark', 3 if L == 3 else 2)
    for s in h.mirror():
        armoured_cars.guard(h, [(1.76, .62), (1.62, .84), (1.0, .86), (.78, .50)], .42, .85, keep=(0, 1, 2, 3)); armoured_cars.guard(h, [(-1.02, .52), (-1.20, .84), (-1.82, .84), (-2.02, .56)][::-1], .50, .85); h.box(-1.0, .80, .56, .80, .40, .44, 'boards', 1)
        if L == 0:
            with on(h, (.35, .54, .48), (-1.55, .52, .50), (.35, .74, 1.04), (.45, .55)): hatch(h, .56, .44, .012, .03, 'left'); h.row((-.9, .24), (.9, .24), 15, r=.008)
            with on(h, (1.72, .42, .86), (.66, .66, 1.00), (1.72, .34, 1.00), (.5, .4)): h.line([(-.4, 0), (.4, 0)], closed=False)
            with on(h, (.35, .74, 1.04), (-1.55, .66, 1.06), (.35, .60, 1.36), (.70, .5)): h.cross(.26, z=.022)
        h.lathe([(-.06, .20), (-.07, .34), (0, r), (.07, .34), (.05, .15), (.05, 0)] if L == 0 else [(-.07, r), (.07, r), (.05, 0)], v.seg(14), (.62, .78, .74), 'y', ['rubber'] * 3 + ['paint'] * 2 if L == 0 else ['rubber', 'paint'], 1) if s > 0 else None
    for s in (1, -1): headlamp(h, (1.76, s * .56, .96), .09, stalk=.05, lod=1)
    if L == 0:
        with on(h, (1.72, -.34, 1.00), (1.72, .34, 1.00), (.66, -.54, 1.12), (.5, .5)): h.cross(.35)
        with on(h, (-2.05, .36, 1.00), (-2.05, -.36, 1.00), (-1.55, .56, 1.36), (.5, .5)): h.cross(.40)
    if L < 2:
        with on(h, (.66, -.54, 1.12), (.66, .54, 1.12), (.35, -.60, 1.36), (.5, .5)): visor(h, .62, .13, .02)
        steering(h, (.22, .28, 1.22), .17, 45); h.box(-.40, .0, .06, .50, .80, .94, 'leather', 0)
    if gun:
        t = v.part('turret', (-.62, 0, 1.36), 'hull'); g = v.part('gun', (-.62, 0, 1.62), 'turret'); h.tube([(-.62, 0, .8), (-.62, 0, 1.55)], .03, 5, 'steel', 1); t.poly([(-.36, -.34, 1.38), (-.36, .34, 1.38), (-.44, .30, 1.84), (-.44, -.30, 1.84)], 'paint', 2); t.poly([(-.372, -.34, 1.38), (-.372, .34, 1.38), (-.452, .30, 1.84), (-.452, -.30, 1.84)][::-1], 'paint', 2)
        g.box(-.98, -.52, -.03, .03, 1.60, 1.67, 'steel', 1); g.tube([(-.52, 0, 1.64), (.02, 0, 1.64)], .018, 5 if L == 0 else 3, 'steel', 2); v.place('muzzle', (.06, 0, 1.64), (1, 0, 0), 'gun'); v.place('hatch_commander', (-1.05, 0, 1.36))
    else: halftracks.frame_aerial(h, [(-1.9, .60), (-1.9, -.60), (.9, -.60), (.9, .60)], 2.0, [(-1.5, .56), (.3, .60)], 1.30) if L < 3 else None; v.place('hatch_commander', (-1.05, 0, 1.36))
    bumper(h, 2.05, .66, .50, .07); v.place('seat_driver', (-.2, .28, .94)); v.place('exhaust', (-2.05, -.4, .40), (-1, 0, 0)); v.place('hitch', (-2.1, 0, .5), (-1, 0, 0))
    with h.at(frame((2.052, 0, .50), (1, 0, 0))): number_plate(h, .34, .075)


def dummy(v, pushed=False):
    """A tank of laths, sheet and canvas. On a car: its wheels show below the skirts. Pushed: two bicycle wheels, open behind, where the men walk."""
    h = v.part('hull'); L = v.level; r = .32
    if pushed: small_cars.spoked_wheel(v, 'wheel_l1', (0, .74, r), r, .05) if L < 3 else v.part('wheel_l1', (0, .74, r), radius=r).lathe([(-.02, 0), (-.02, r), (.02, r), (.02, 0)], 6, (0, .74, r), 'y', 'rubber', 3); v.copy('wheel_r1', 'wheel_l1', (0, -.74, r), True); h.tube([(0, -.74, r), (0, .74, r)], .015, 4, 'steel', 1, caps=False)
    else: wheels(v, [(.96, .52, 0), (-.96, .45, 0)], r, .11, sides=14, holes=0, rim=.70); [h.tube([(x, -.5, r), (x, .5, r)], .03, 4, 'dark', 1, caps=False) for x in (.96, -.96)]; h.box(-1.2, 1.2, -.30, .30, .34, .46, 'dark', 1)
    lo = .30; side = [(1.62, lo + .18), (1.75, .62), (1.55, .90), (.72, 1.02), (.60, 1.32), (-.75, 1.32), (-1.55, 1.12), (-1.62, .55), (-1.40, lo)]
    h.prism(side, -.60, .60, 'y', 'canvas' if pushed else 'paint', 3, skip='0' if L < 2 else '')
    for s in h.mirror():                                          # painted boards for the tracks
        q = [(1.50, lo - .02), (1.86, .52), (1.72, .84), (-1.60, .84), (-1.74, .56), (-1.42, lo - .02)]; h.prism(q, .60, .86, 'y', 'paint', 3)
        if L == 0:
            with h.at(frame((0, .861, .54), (0, 1, 0))): h.line([(-x, z - .54) for x, z in q], .05, 'dark', z=.003); [h.poly([(x + math.cos(a * .6283) * .16, -.05 + math.sin(a * .6283) * .16, .003) for a in range(10)], 'dark', -1) for x in (-1.2, -.6, 0, .6, 1.2)]; [h.poly([(x + math.cos(a * .6283) * .115, -.05 + math.sin(a * .6283) * .115, .005) for a in range(10)], 'paint', -1) for x in (-1.2, -.6, 0, .6, 1.2)]
            with h.at(frame((0, .601, 1.1), (0, 1, 0))): h.line([(-.6, .2), (-.6, -.2)], .012, closed=False); h.line([(.7, .2), (.7, -.2)], .012, closed=False)
    t = v.part('turret', (-.05, 0, 1.32), 'hull'); t.lathe([(1.32, .52), (1.72, .46), (1.74, 0)], v.seg(10), (-.05, 0, 0), mat='paint', lod=3, smooth=False); g = v.part('gun', (.36, 0, 1.54), 'turret', arc=[-5, 10]); g.tube([(.36, 0, 1.54), (1.05, 0, 1.54)], .035, v.seg(6), 'log', 3); g.box(.34, .44, -.18, .18, 1.42, 1.66, 'wood', 1)
    if L == 0:
        t.box(-.32, .10, -.20, .20, 1.735, 1.76, 'wood', 0)
        with h.at(frame((.66, 0, 1.17), (1, 0, .4))): h.poly([(-.20, -.05, .004), (.20, -.05, .004), (.20, .05, .004), (-.20, .05, .004)], 'gap', -1)
    v.place('muzzle', (1.06, 0, 1.54), (1, 0, 0), 'gun')
    if pushed: v.place('crew_1', (-.9, .3, 0)); v.place('crew_2', (-.9, -.3, 0))
    else: v.place('seat_driver', (-.1, .2, .70)); v.place('exhaust', (-1.6, -.3, .35), (-1, 0, 0))


def mg_wagon(v):
    """The machine-gun wagon of the infantry, If. 5: a two-wheeled limber with a bench and behind it a two-wheeled carriage with twin machine guns against aircraft; a pair of horses."""
    h = v.part('hull'); L = v.level; xf, xr, r, w = 1.05, -1.05, .50, 'paint'
    for n, x in ((1, xf), (2, xr)): wood_wheel(v, f'wheel_l{n}', (x, .70, r), r, .06, mat=w) if n == 1 else v.copy(f'wheel_l{n}', 'wheel_l1', (x, .70, r)); v.copy(f'wheel_r{n}', 'wheel_l1', (x, -.70, r), True); h.box(x - .05, x + .05, -.66, .66, r - .05, r + .05, w, 2); mud = over(x, r + .07, 20, 160, 5, r); [mudguard(h, mud, *sorted((s * .60, s * .84)), .02, lod=1) for s in (1, -1)]
    team(v, h, xf + .1, r + .02, wood=w); h.box(xf - .48, xf + .42, -.52, .52, .60, 1.0, w, 3); h.box(xf - .48, xf - .42, -.52, .52, 1.0, 1.38, w, 1); h.box(xf - .40, xf + .36, -.50, .50, 1.0, 1.06, 'leather', 1); h.tube([(xf - .45, 0, .56), (xr + .4, 0, .56)], .05, v.seg(5), w, 2)
    h.box(xr - .55, xr + .50, -.52, .52, .58, .94, w, 3); h.box(xr - .55, xr - .15, -.50, .50, .94, 1.0, 'leather', 1); h.box(xr - .60, xr - .55, -.52, .52, .94, 1.30, w, 1)
    t = v.part('turret', (xr + .22, 0, .94), 'hull'); t.tube([(xr + .22, 0, .94), (xr + .22, 0, 1.52)], .05, v.seg(6), 'steel', 2); g = v.part('gun', (xr + .22, 0, 1.55), 'turret', arc=[-5, 75])
    for s in (1, -1): g.box(xr - .24, xr + .34, s * .13 - .03, s * .13 + .03, 1.54, 1.61, 'steel', 2); g.tube([(xr + .34, s * .13, 1.58), (xr + .96, s * .13, 1.58)], .018, 5 if L == 0 else 3, 'steel', 1); g.lathe([(-.05, 0), (-.05, .09), (.05, .09), (.05, 0)], 9, (xr + .05, s * .23, 1.60), 'y', 'steel', 0)
    g.box(xr + .1, xr + .3, -.12, .12, 1.52, 1.56, 'steel', 1); v.place('muzzle', (xr + 1.0, .13, 1.58), (1, 0, 0), 'gun'); v.place('muzzle_mg', (xr + 1.0, -.13, 1.58), (1, 0, 0), 'gun')
    v.place('seat_driver', (xf - .02, .24, 1.06)); v.place('seat_1', (xf - .02, -.24, 1.06)); v.place('seat_2', (xr - .34, .0, 1.0))


KINDS = {}
def years(name, module, only=None):
    f, _, seed, *kind = module.KINDS[name]; base, dot, n = name.partition('.')
    for year, scheme in ((1936, 'german1936'), (1937, 'german1939')):
        if only and year != only: continue
        KINDS[f'{base}_{year}{dot}{n}'] = (before(f, year), scheme, seed, *kind)
for n, m, o in (('Pz1', panzer1, 0), ('Pz1.1', panzer1, 0), ('PzCommand', panzer1, 0), ('PzCommand.1', panzer3, 1937), ('Pz2', panzer2, 1937), ('Pz3', panzer3, 1937), ('Pz3.1', panzer3, 1937), ('Pz4', panzer4, 1937), ('Pz35', panzer_t, 1937), ('Pz38', panzer_t, 1937),
                ('Car222', armoured_cars, 1937), ('Car222.1', armoured_cars, 0), ('Car231', armoured_cars, 0), ('Car231.1', armoured_cars, 1937), ('SdKfz251', halftracks, 1937), ('HalfTrack', halftracks, 1936), ('SdKfz7', halftracks, 1936)): years(n, m, only=o or None)
for n, m in (('Pz1', panzer1), ('Pz1.1', panzer1), ('PzCommand', panzer1), ('PzCommand.1', panzer3), ('Pz2', panzer2), ('Pz4', panzer4), ('Pz35', panzer_t), ('Car222', armoured_cars), ('Car222.1', armoured_cars), ('Car231', armoured_cars), ('Car231.1', armoured_cars)):       # and after Poland: open crosses filled with black; the brown stays, since it was dropped only on 31 July 1940
    f, _, seed, *kind = m.KINDS[n]; base, dot, k = n.partition('.'); KINDS[f'{base}_1940{dot}{k}'] = (lambda v, f=f: f(v.of('')), 'german1939', seed, *kind)
KINDS['Car222_1936'] = KINDS.pop('Car222_1936.1')                                  # a name begins without a number
KINDS |= {'GermanTruck_1936': (six_wheeler, 'german1936', (3, 1, 6)), 'GermanTruck_1936.1': (lambda v: six_wheeler(v, 'open'), 'german1936', (6, 1, 6)), 'GermanTruck_1936.2': (lambda v: krupp(v, 'open'), 'german1936', (1, 4, 6)), 'GermanTruck_1936.3': (lambda v: old(v, 'tilt'), 'german1936', (2, 5, 6)),
    'SixWheeler': (six_wheeler, 'field', (3, 1, 7)), 'CrewCar': (crew_car, 'german1939', (3, 2, 7)), 'CrewCar_1936': (crew_car, 'german1936', (3, 2, 6)), 'Kfz13': (kfz13, 'german1939', (3, 3, 7)), 'Kfz13.1': (lambda v: kfz13(v, False), 'german1939', (3, 4, 7)), 'Kfz13_1936': (before(kfz13, 1936), 'german1936', (3, 3, 6)), 'Kfz13_1937': (before(kfz13, 1937), 'german1939', (3, 3, 7)), 'Kfz13_1940': (lambda v: kfz13(v.of('')), 'german1939', (3, 3, 8)),
    'Lt35': (before(panzer_t.t35, 1937), 'czech', (4, 1, 7)), 'R2': (before(panzer_t.t35, 1937), 'romanian', (4, 2, 7)), 'SwissLth': (before(panzer_t.t38, 1937), 'swiss', (4, 3, 7)),          # the same tanks in the coats of others; their badges are left out
    'SlovakTruck': (six_wheeler, 'czech', (5, 1, 7)), 'SlovakTruck.1': (lambda v: old(v, 'open'), 'czech', (5, 2, 7)),          # after the Czech army's Praga RV with its six wheels, and older ones: free
    'DummyTank': (dummy, 'german1936', (3, 5, 6)), 'DummyTank.1': (lambda v: dummy(v, True), 'german1936', (3, 6, 6)), 'WagonMg': (mg_wagon, 'german1939', (3, 7, 7)), 'WagonMg_1936': (mg_wagon, 'german1936', (3, 7, 6))}
