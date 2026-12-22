"""Panzerkampfwagen III: Ausf. F (as E), G with the 5 cm gun, H with 30 mm plates bolted on, new sprocket, tracks 400 mm and a bin, J with a 50 mm front, all 5.41 by 2.95 by 2.44 m
(F: 5.38 by 2.91; historyofwar.org); and as in 1939 Ausf. E and Ausf. D (Sd.Kfz. 141), and the large command tank on the Ausf. D (Sd.Kfz. 267/268) with its frame aerial; Poland, September 1939."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
import crosses
from parts import *
up = (1, 0, 0)

# Ausf. E: 5.38 by 2.91 by 2.44 m, six road wheels of 520 mm, three rollers, tracks 360 mm. Ausf. D: 5.92 by 2.82 by 2.41 m, eight small wheels in pairs, tracks 360 mm.
# 3.7 cm KwK 36 L/46.5 (barrel 1.72 m), three MG 34. (Lengths, widths, heights: historyofwar.org, D 2.42 m high; wheels, tracks and guns from memory.) Places: measured on side views (tank-afv.com) scaled to these lengths.
E_ = dict(road=[-1.41, -.86, -.285, .285, .844, 1.414], r=.26, z=.305, drive=(2.12, .69, .345), idler=(-1.98, .69, .325), tops=[(-.97, .97), (.07, .97), (1.13, .97)], top_r=.155, nose=2.52, tail=-2.44, front=1.54, fender=1.225, flap=(-2.69, 2.69), half=1.455, deck_end=-2.18)
D_ = dict(road=[-1.52, -1.09, -.62, -.18, .24, .66, 1.12, 1.55], r=.20, z=.245, drive=(2.30, .64, .345), idler=(-2.24, .64, .32), tops=[(-1.39, .90), (.08, .90), (1.41, .90)], top_r=.13, nose=2.72, tail=-2.62, front=1.62, fender=1.19, flap=(-2.96, 2.96), half=1.41, deck_end=-2.40)
ROOF = 1.49


def build(v, k, command=False):
    L = v.level; h = v.part('hull'); M = v.mark; Y = k['half'] - .20; F = k['fender']; r = k['r']; big = k is E_
    running_gear(v, Y, (k['road'], k['z'], lambda a, at: road_wheel(v, a, at, r, .24, gap=.08, rubber=.18, dish=.022, hub=.28, sides=12, holes=8 if big else 6, hole_at=.58, hole_r=.085)),
        (*k['drive'], lambda a, at: sprocket(v, a, at, .375, .28, 21, windows=8 if M not in ('H', 'J') else 6, hub=.34 if M not in ('H', 'J') else .30, sides=14, face=.02, tooth=.035)),
        (*k['idler'], (lambda a, at: spoked_idler(v, a, at, k['idler'][2], .24, 8, 14, .024)) if M in ('H', 'J') else lambda a, at: disc_idler(v, a, at, k['idler'][2], .24, windows=8, sides=14, dish=.03, win_r=.14, win_at=.64)),
        (k['tops'], k['top_r'], lambda a, at: roller(v, a, at, k['top_r'], .20, 9)), (.40 if M in ('H', 'J') else .36, .120, .045))
    n, t, f = k['nose'], k['tail'], k['front']
    tub = [(t + .25, .385), (n - .72, .385), (n - .10, .68), (n, 1.02), (n - .16, 1.12), (f, 1.30), (f, F), (t, F), (t - .02, .72)]
    if L >= 2: tub = [tub[i] for i in (0, 1, 3, 5, 7)]
    h.prism(tub, -.90, .90, 'y', lod=3)
    # The fighting compartment: straight front plate, sides over the tracks; then the engine's, a little narrower and falling
    w = 1.10; e = -1.02
    h.convex([(x, s * (w - (.02 if x > 0 else 0)), z) for s in (1, -1) for x, z in ((f + .02, F - .02), (f, ROOF), (e, F - .02), (e, ROOF))], lod=3, skip=lambda q, c: q.z < -.9)
    h.convex([(e + .01, s * w, ROOF) for s in (1, -1)] + [(e + .01, s * w, F) for s in (1, -1)] + [(k['deck_end'], s * (w - .06), 1.33) for s in (1, -1)] + [(t + .02, s * (w - .08), 1.10) for s in (1, -1)] + [(-1.75, s * w, ROOF - .02) for s in (1, -1)], lod=3, skip=lambda q, c: q.z < -.9)
    a, b = k['flap']; way_ = [(a, F - .22), (t - .02, F), (n - .28, F), (n - .02, F - .03), (b, F - .20)]
    if L >= 1: way_ = [way_[i] for i in (0, 1, 2, 4)]
    for s in h.mirror():
        if L == 0: h.prism(way_ + [(x, z - .016) for x, z in reversed(way_)], .90, k['half'])
        else: [h.poly([(p[0], .90, p[1]), (q[0], .90, q[1]), (q[0], k['half'], q[1]), (p[0], k['half'], p[1])], lod=3) for p, q in zip(way_, way_[1:])]
        for x in (t + .05, -.9, .5, 1.3, n - .3): h.box(x - .012, x + .012, 1.11, k['half'] - .005, F, F + .016, lod=-1)
        if L < 2: h.lathe([(0, .29), (.08, .26), (.08, 0)], v.seg(12), (k['drive'][0], .90, k['drive'][1]), 'y', lod=0)
        if L == 0:
            if big:
                for x in k['road']: h.convex([(x + q, y, z) for y in (.92, 1.02) for q, z in ((-.05, .36), (.05, .30), (.30, .52), (.24, .62))], lod=0)
                for x in (1.75, -1.7): h.tube([(x, .96, .55), (x + .02, .96, .95)], .05, 6, 'paint', 0)
            else:
                for i in range(4): c = (k['road'][2 * i] + k['road'][2 * i + 1]) / 2; h.box(c - .26, c + .26, .91, 1.04, .34, .42, 'paint', 0, 'z-', top=(c - .10, c + .10, .91, 1.04)); h.box(c - .06, c + .06, .91, 1.0, .42, .72, 'paint', 0)
    if L > 1:
        return turret(v, command)
    if M == 'H':                                                 # 30 mm more, bolted on
        h.box(f + .005, f + .045, -.24, .24, F + .02, ROOF - .02, lod=0, skip='x- z-'); h.box(f + .005, f + .045, .86, 1.06, F + .02, ROOF - .02, lod=0, skip='x- z-')
        with on(h, (n - .10, -.9, .68), (n - .10, .9, .68), (n, -.9, 1.02), (.5, .5)): h.slab(1.0, .30, .03, 0, lod=1); h.row((-.46, .12, .03), (.46, .12, .03), 8, r=.014); h.row((-.46, -.12, .03), (.46, -.12, .03), 8, r=.014)
    # Front plate: the driver's sliding flap on the left, the wireless operator's ball on the right, the cross between
    with h.at(frame((f + .012, 0, (F + ROOF) / 2 + .01), (1, 0, .05))):
        with h.at(T(.55, 0, 0)): h.box(-.26, .26, .035, .075, 0, .055, lod=0, skip='z-'); h.box(-.26, .26, -.075, -.035, 0, .055, lod=0, skip='z-'); h.box(-.23, .23, -.035, .035, 0, .010, 'gap', -1); ring(h, 2, .06, .012, 'gap', z=.01)
        with h.at(T(-.55, 0, 0)): h.lathe([(0, .125), (.03, .12), (.06, .085), (.09, .05), (.09, 0)], v.seg(12), lod=0); h.tube([(0, 0, .06), (0, 0, .38)], .016, 5, 'steel', 0)
        h.cross(.24) if M not in ('G', 'H', 'J') else None; h.row((-1.04, .115), (1.04, .115), 22, r=.009); h.row((-1.04, -.115), (1.04, -.115), 22, r=.009)
    for s in h.mirror():
        with h.at(frame((1.20, w + .002, (F + ROOF) / 2 + .01), (0, 1, 0))): visor(h, .24, .11, .035)
        with h.at(frame((-.30, w + .002, (F + ROOF) / 2 + .01), (0, 1, 0))): h.cross(.24)
        with h.at(frame((-1.45, w - .012, (F + ROOF) / 2), (0, 1, .02))): louvres(h, .62, .16, 3, t=.02)
    # Glacis: doors to the brakes and the gear cover; nose with tow lugs
    with on(h, (n - .16, -.90, 1.12), (n - .16, .90, 1.12), (f, -.90, 1.30), (.5, .5)):
        for x in (-.58, .58):
            with h.at(T(x, 0, 0)): hatch(h, .56, .46, .014, .05, 'up'); h.line([(0, -.2), (0, .2)], z=.016, closed=False)
        h.rect(.44, .60); h.row((-.19, .27), (.19, .27), 5, r=.009); h.row((-.19, -.27), (.19, -.27), 5, r=.009)
    with on(h, (n - .10, -.9, .68), (n - .10, .9, .68), (n, -.9, 1.02), (.5, .6)):
        for x in (-.60, .60):
            with h.at(T(x, 0, 0)): tow_shackle(h)
        h.row((-.86, .12), (.86, .12), 17, r=.010); h.row((-.86, -.16), (.86, -.16), 17, r=.010)
    for s in (1, -1): headlamp(h, (n - .10, s * 1.16, F + .10), .080, stalk=.03)
    # Roof of the fighting room and the engine deck: two doors before the slope, two behind with armoured air scoops
    for s in (1, -1):
        with h.at(frame((f - .28, s * .64, ROOF), (0, 0, 1), up)): hatch(h, .46, .34, .016, .03, 'left' if s > 0 else 'right'); h.line([(-.2, 0), (.2, 0)], z=.018, closed=False)
    with h.at(frame((-1.36, 0, ROOF - .004), (0, 0, 1), up)):
        for x in (-.52, .52):
            with h.at(T(x, 0, 0)): hatch(h, .74, .50, .014, .03, 'right' if x > 0 else 'left')
        h.row((-1.04, .32), (1.04, .32), 20, r=.009)
    with on(h, (k['deck_end'], w - .06, 1.33), (k['deck_end'], -w + .06, 1.33), (-1.75, w, ROOF - .02), (.5, .5)):
        for x in (-.52, .52):
            with h.at(T(x, 0, 0)): hatch(h, .66, .34, .014, .03, 'right' if x > 0 else 'left'); h.convex([(sx * .25, sy * .10, 0) for sx in (1, -1) for sy in (1, -1)] + [(sx * .20, sy * .06, .06) for sx in (1, -1) for sy in (1, -1)], lod=0, skip=lambda q, c: q.z < -.9)
    with on(h, (t + .02, w - .08, 1.10), (t + .02, -w + .08, 1.10), (k['deck_end'], w - .06, 1.33), (.5, .5)): h.box(-.95, .95, -.05, .06, 0, .004, 'gap', -1); h.row((-1.0, .10), (1.0, .10), 18, r=.009)
    muffler(h, (t - .14, -.62, .96), (t - .14, .62, .96), .11, 3, lod=1, n=9); h.tube([(t - .14, .30, 1.06), (t - .18, .30, 1.18), (t - .26, .30, 1.20)], .03, 5, 'rust', 0)
    with h.at(frame((t - .012, 0, .62), (-1, 0, 0))):
        for x in (-.55, .55):
            with h.at(T(x, 0, 0)): tow_shackle(h)
    with h.at(frame((t - .002, .62, 1.12), (-1, 0, .1))): h.cross(.20, of=1940)
    # Fenders
    y1 = (1.10 + k['half']) / 2
    with h.at(frame((.55, y1, F), (0, 0, 1), (0, 1, 0))): shovel(h); clamps(h, (-.3, .1))
    with h.at(frame((1.55, y1, F), (0, 0, 1), (0, 1, 0))): extinguisher(h)
    with h.at(frame((-.55, y1, F), (0, 0, 1), (0, 1, 0))): block(h, .30, .17, .11)
    with h.at(frame((-1.55, y1, F), (0, 0, 1), (0, 1, 0))): chest(h, .60, .20, .16)
    with h.at(frame((1.35, -y1, F), (0, 0, 1), (0, -1, 0))): jack(h)
    with h.at(frame((.35, -y1, F), (0, 0, 1), (0, -1, 0))): bar(h, 1.2); clamps(h, (-.4, .4), .03)
    with h.at(frame((-1.35, -y1, F), (0, 0, 1), (0, -1, 0))): axe(h); clamps(h, (-.2, .2))
    cable(h, [(k['deck_end'] + .02, -.9, 1.35), (-1.80, -1.0, ROOF), (-1.1, -1.03, ROOF + .015)], .013)
    if command: frame_aerial(h)
    else: antenna(v, 'antenna', (.70, -1.16, ROOF - .10), 1.9)
    # Places for the game's numbers (digits.py): height in cm, style 1 = the small black plate of 1939. That every tank had it on both sides and behind is an assumption
    for a, s in (('a', 1), ('b', -1)): v.place(f'number_{a}_12_1', (-.72, s * (w + .003), (F + ROOF) / 2 + .01), (0, s, 0))
    v.place('number_c_14_1', (t + .01, -.10, 1.15), (-1, 0, .1))
    v.place('exhaust', (t - .28, .30, 1.2), (-1, 0, .3)); v.place('smoke', (-1.5, 0, ROOF), (0, 0, 1)); v.place('hitch', (t - .1, 0, .62), (-1, 0, 0)); v.place('seat_driver', (f - .28, .64, ROOF)); v.place('seat_1', (f - .28, -.64, ROOF))
    turret(v, command)


def frame_aerial(p, x0=-2.25, x1=-.98, hw=.92, z=1.98):
    """The bedstead over the engine deck: a tube all round, two lengthwise, on posts."""
    c = .22; r = .022
    p.tube([(x1, hw - c, z), (x1 - c * .3, hw - c * .3, z), (x1 - c, hw, z), (x0 + c, hw, z), (x0 + c * .3, hw - c * .3, z), (x0, hw - c, z), (x0, -hw + c, z), (x0 + c * .3, -hw + c * .3, z), (x0 + c, -hw, z), (x1 - c, -hw, z), (x1 - c * .3, -hw + c * .3, z), (x1, -hw + c, z)], r, 4 if p.v.level == 0 else 3, 'paint', 1, closed=True)
    for y in (-.32, .32): p.tube([(x0, y, z), (x1, y, z)], r * .8, 4 if p.v.level == 0 else 3, 'paint', 1, caps=False)
    for x in (x0 + .25, x1 - .15):
        for s in (1, -1): p.tube([(x, s * hw, z), (x, s * hw, 1.40)], r, 4, 'paint', 0, caps=False)


def outward(a, b, c): a, b, c = Vector(a), Vector(b), Vector(c); return (b - a).cross(c - a).normalized()


TX = .04
def turret(v, command):
    M = v.mark
    t = v.part('turret', (TX, 0, ROOF + .012), 'hull'); L = v.level; z = lambda a: ROOF + .012 + a
    base = [(.60, .60), (.10, .86), (-.50, .74), (-.82, .42), (-.90, 0)]; roof = [(.62, .46, .46), (.15, .58, .53), (-.40, .54, .555), (-.66, .34, .56), (-.74, 0, .56)]; nose = [(.90, .52, .20)]
    if L >= 2: base, roof = [base[0], base[1], base[3]], [roof[0], roof[1], (-.70, .30, .56)]
    if L == 3: base, roof, nose = [(.60, .62), (0, .84), (-.85, .44)], [(.60, .46, .46), (-.66, .40, .56)], [(.86, .54, .20)]
    t.convex([(TX + x, s * y, z(0)) for x, y in base for s in (1, -1)] + [(TX + x, s * y, z(q)) for x, y, q in roof + nose for s in (1, -1)], lod=3, skip=lambda q, c: q.z < -.9)
    if L == 0: t.lathe([(-.02, .78), (.02, .78)], 20, (TX, 0, z(-.005)), mat='dark')
    cupola(t, (TX - .46, 0, z(.55)), .345, .355, 8, turn=.5, sides=14, base=.36, drop=.32 if L < 2 else .02)
    # The gun: a rounded shield as wide as the front, gun in the middle, two machine guns to its right (the command tank has a wooden dummy and one machine gun)
    gx, gz = TX + .74, 1.80; g = v.part('gun', (gx, 0, gz), 'turret')
    if L < 2:
        arc = [(gx + math.cos(math.radians(a)) * .24, gz + math.sin(math.radians(a)) * .17) for a in ((-75, -38, 0, 38, 75) if L == 0 else (-70, 0, 70))]
        g.prism([(gx - .02, gz - .165)] + arc + [(gx - .02, gz + .165)], -.42, .42, 'y', lod=1, skip=str(len(arc) + 1))
    five = M in ('G', 'H', 'J')                                  # 5 cm KwK 38 L/42 in a rounded shield outside, one machine gun; from H on a bin behind
    if five:
        g.prism([(gx, gz - .19), (gx + .16, gz - .20), (gx + .27, gz - .10), (gx + .27, gz + .10), (gx + .12, gz + .21), (gx - .05, gz + .21)] if L < 2 else [(gx, gz - .19), (gx + .25, gz - .15), (gx + .22, gz + .18), (gx - .05, gz + .2)], -.44, .44, 'y', lod=2)
        if M != 'G': t.convex([(TX - .72, s * .52, z(h)) for s in (1, -1) for h in (.12, .50)] + [(TX - 1.22, s * .54, z(h)) for s in (1, -1) for h in (.18, .50)] + [(TX - 1.34, s * .34, z(h)) for s in (1, -1) for h in (.18, .50)], lod=2)
    b = v.part('barrel', (gx + .2, 0, gz), 'gun', recoil=.25)
    prof = [(.20, .090), (.46, .085), (.48, .058), (.78, .050), (.80, .038), (1.42, .028), (1.42, .02), (1.40, 0)] if L == 0 else [(.20, .085), (.46, .08), (.48, .05), (1.42, .032), (1.42, 0)] if L == 1 else [(.12, .08), (1.42, .035)]
    if five: prof = [(.24, .105), (.62, .100), (.64, .070), (1.00, .064), (1.02, .052), (1.72, .042), (1.72, .028), (1.70, 0)] if L == 0 else [(.24, .10), (.62, .095), (.64, .06), (1.72, .045), (1.72, 0)] if L == 1 else [(.12, .09), (1.72, .045)]
    b.lathe(prof, v.seg(9), (gx, 0, gz), 'x', 'steel', 3)
    if L < 2:
        for y in ((-.24,) if command or five else (-.20, -.31)): g.tube([(gx + .2, y, gz), (gx + .48, y, gz)], .020, 5 if L == 0 else 3, 'steel', 1); g.tube([(gx + .48, y, gz), (gx + .58, y, gz)], .012, 4, 'steel', 0)
        g.lathe([(0, .03), (.015, .028), (.015, 0)], 8, (gx + .23, .24, gz + .02), 'x', lod=-1)
    v.place('muzzle', (gx + (1.74 if five else 1.44), 0, gz), (1, 0, 0), 'barrel'); v.place('muzzle_mg', (gx + .60, -.24, gz), (1, 0, 0), 'gun')
    if L > 1: return
    for s in t.mirror():
        with on(t, (TX + .60, .60, z(0)), (TX + .10, .86, z(0)), (TX + .62, .46, z(.46)), (.42, .60)): visor(t, .24, .12, .045)
        with on(t, (TX + .10, .86, z(0)), (TX - .50, .74, z(0)), (TX + .15, .58, z(.53)), (.50, .52)):
            for x, hg in ((-.13, 'left'), (.13, 'right')):       # the side door has two leaves
                with t.at(T(x, 0, 0)): hatch(t, .25, .42, .02, .03, hg, handle=False); (visor(t, .15, .08, .03) if x < 0 else slit(t, .10))
        with on(t, (TX - .50, .74, z(0)), (TX - .82, .42, z(0)), (TX - .40, .54, z(.555)), (.5, .5)): t.lathe([(0, .065), (.03, .058), (.035, 0)], v.seg(9), lod=0)
    with on(t, (TX + .90, -.52, z(.20)), (TX + .90, .52, z(.20)), (TX + .62, -.46, z(.46)), (.5, .5)): t.rect(.86, .34, w=.02)
    with on(t, (TX + .62, -.46, z(.46)), (TX + .62, .46, z(.46)), (TX + .15, -.58, z(.53)), (.5, .5)):
        t.lathe([(0, .09), (.022, .085), (.022, 0)], v.seg(9), (.26, .08, 0), lod=0); t.lathe([(0, .055), (.015, .05), (.015, 0)], 10, (-.28, .10, 0), lod=-1); t.row((-.40, -.18), (.40, -.18), 8, r=.009)
    with on(t, (TX - .82, .42, z(0)), (TX - .90, 0, z(0)), (TX - .66, .34, z(.56)), (.5, .24)): t.cross(.24, z=.016, of=1939)
    n = outward((TX + .60, .60, z(0)), (TX + .10, .86, z(0)), (TX + .62, .46, z(.46)))
    for a, s in (('d', 1), ('e', -1)): v.place(f'number_{a}_18_0', (TX + .345, s * .688, z(.115)), (n.x, s * n.y, n.z), 'turret')            # on the turret: some regiments only (memory)
    v.place('hatch_commander', (TX - .46, 0, z(.905)), (1, 0, 0), 'turret')


KINDS = {'Pz3G': (lambda v: build(v.of('G'), E_), 'german1940', (5, 1, 3)), 'Pz3H': (lambda v: build(v.of('H'), E_), 'german1940', (2, 8, 3)), 'Pz3J': (lambda v: build(v.of('J'), E_), 'german1940', (7, 7, 1)), 'Pz3F': (lambda v: build(v.of('F'), E_), 'german1939', (1, 4, 6)),
    'Pz3': (lambda v: build(v, E_), 'german1939', (6.1, 7.7, .3)), 'Pz3.1': (lambda v: build(v, D_), 'german1939', (2.4, 9.5, .1)), 'PzCommand.1': (lambda v: build(v, D_, True), 'german1939', (8.3, 1.9, .6))}
