"""The Polish army, September 1939: tankettes TKS and TK-3, light tanks 7TP and Vickers Mk E, armoured cars wz. 34 and wz. 29, tractors C2P and C4P, lorry Polski Fiat 621 L.
Wheel places and outlines are measured on side views (tank-afv.com, truck-encyclopedia.com) scaled to the published length; what is said to be guessed is guessed."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from parts import *
from cars import *
from panzer_t import riveted
from lorries import wheels, underside, loads, over
from halftracks import windscreen, tow_hook, link_pad
up = (1, 0, 0)


# ---- Tankettes: TK-3 2.58 by 1.78 by 1.32 m (Wikipedia), TKS 2.56 by 1.76 by 1.33 m (pl.wikipedia, TKS); tracks 170 mm; four small wheels a side in a frame; machine gun wz. 25 7.92 mm.
def tankette(v, tks):
    L = v.level; h = v.part('hull'); Y = .72
    running_gear(v, Y, ([-.557, -.18, .25, .62], .150, lambda a, at: road_wheel(v, a, at, .115, .13, rubber=.22, dish=.012, hub=.36, sides=10, holes=0, bolts=0, hub_out=.008)),
        (1.0, .463, .205, lambda a, at: sprocket(v, a, at, .228, .13, 20, windows=0, hub=.36, sides=14, face=.012, tooth=.024)),
        (-1.10, .245, .200, lambda a, at: spoked_idler(v, a, at, .200, .10, 8, 14, .010)),
        ([(-.60, .455), (-.10, .515), (.42, .57)], .055, lambda a, at: roller(v, a, at, .055, .08, 7)), (.17, .045 * 1.6, .026))
    # Lower hull between the tracks, a flat nose; the frame that carries the wheels
    tub = [(-1.12, .42), (-.90, .26), (.80, .26), (1.10, .40), (1.18, .56), (.60, .82), (-.86, .80)]
    h.prism(tub if L < 3 else [tub[i] for i in (0, 2, 4, 5, 6)], -.56, .56, 'y', lod=3)
    for s in h.mirror():
        way_ = [(1.27, .50), (1.20, .64), (1.05, .735), (.82, .76), (-.84, .73), (-1.27, .58)]
        if L >= 1: way_ = [way_[i] for i in (0, 2, 4, 5)]
        if L == 0: h.prism(way_ + [(x, z - .012) for x, z in reversed(way_)], .56, .88)
        else: [h.poly([(b[0], .56, b[1]), (a[0], .56, a[1]), (a[0], .88, a[1]), (b[0], .88, b[1])], lod=3) for a, b in zip(way_, way_[1:])]
        if L < 2: h.box(-.80, .72, .79, .82, .205, .275, 'paint', 1)
        if L == 0:
            h.box(-1.08, -.78, .785, .81, .21, .25, 'paint', 0); h.box(.68, .80, .78, .82, .19, .40, 'paint', 0); h.prism([(-.42, .30), (.46, .30), (.16, .40), (-.12, .40)], .70, .76, 'y', 'steel', 0)
            for x in (.44, -.37): h.box(x - .10, x + .10, .78, .83, .26, .32, 'paint', 0)
    # The room for the two men, wide over the tracks below, leaning in above; engine cover behind
    f = .60 if tks else .53
    lo = [(f, .76, .74), (f, -.76, .74), (-.62, .76, .74), (-.62, -.76, .74), (f - .02, .72, 1.02), (f - .02, -.72, 1.02), (-.62, .72, 1.04), (-.62, -.72, 1.04)]
    h.convex(lo, lod=3, skip=lambda q, c: q.z < -.9)
    h.convex([(f - .04, s * .70, 1.015) for s in (1, -1)] + [(-.62, s * .70, 1.035) for s in (1, -1)] + [(.34, s * .54, 1.30) for s in (1, -1)] + [(-.42, s * .54, 1.31) for s in (1, -1)], lod=3, skip=lambda q, c: q.z < -.9)
    h.convex([(-.61, s * .66, .74) for s in (1, -1)] + [(-.61, s * .60, 1.03) for s in (1, -1)] + [(-.86, s * .60, .98) for s in (1, -1)] + [(-.94, s * .64, .72) for s in (1, -1)], lod=2, skip=lambda q, c: q.z < -.9 or q.x > .9)
    g = v.part('gun', (f - .02, -.30, .96), 'hull'); gz = .95; gx = f
    if tks:                                                      # the TKS has the gun in a ball; its driver looks out of a small bay
        if L < 2: g.lathe([(-.04, .15), (.02, .14), (.08, .09), (.09, 0)], v.seg(10), (gx - .02, -.30, gz), 'x', lod=1); h.box(f - .04, f + .12, .10, .52, .80, 1.05, lod=1, skip='z- x-', top=(f - .04, f + .04, .12, .50))
    else:
        h.box(f - .03, f + .17, -.52, -.08, .78, 1.06, lod=2, skip='x-', top=(f - .03, f + .12, -.50, -.10))
        gx += .14
    if L < 3: g.tube([(gx + .04, -.30, gz), (gx + .42, -.30, gz)], .026, 6 if L == 0 else 3, 'steel', 2, caps=L == 0); g.tube([(gx + .42, -.30, gz), (gx + .66, -.30, gz)], .013, 4, 'steel', 1); g.tube([(gx + .05, -.30, gz - .05), (gx + .40, -.30, gz - .05)], .014, 4, 'steel', 0)
    v.place('muzzle', (gx + .68, -.30, gz), (1, 0, 0), 'gun'); v.place('seat_driver', (.05, .30, 1.30)); v.place('hatch_commander', (-.02, -.28, 1.31)); v.place('hitch', (-1.2, 0, .45), (-1, 0, 0)); v.place('smoke', (-.75, 0, 1.0), (0, 0, 1)); v.place('exhaust', (-.75, -.5, 1.06), (-1, -.3, .3))
    if L > 1: return
    # Rivets on every plate
    for s in h.mirror():
        riveted(h, (f, .76, .745), (-.62, .76, .745), (f - .02, .72, 1.02), .075, .022, .009, (.36, .70), (-.62, .72, 1.04)); riveted(h, (f - .04, .70, 1.02), (-.62, .70, 1.035), (.34, .54, 1.30), .075, .022, .009, (.36, .70), (-.42, .54, 1.31))
        with on(h, (f - .04, .70, 1.02), (-.62, .70, 1.035), (.34, .54, 1.30), (.42, .55)): slit(h, .11)
        with on(h, (f, .76, .745), (-.62, .76, .745), (f - .02, .72, 1.02), (.80, .6)): h.slab(.10, .14, .012, 0, lod=-1)
    riveted(h, (f, -.76, .745), (f, .76, .745), (f - .02, -.72, 1.02), .08, .022, .009, d=(f - .02, .72, 1.02)); riveted(h, (f - .04, -.70, 1.02), (f - .04, .70, 1.02), (.34, -.54, 1.30), .08, .022, .009, (.33, .66), (.34, .54, 1.30))
    riveted(h, (-.62, .70, 1.035), (-.62, -.70, 1.035), (-.42, .54, 1.31), .08, .022, .009, d=(-.42, -.54, 1.31))
    with on(h, (f - .04, -.70, 1.02), (f - .04, .70, 1.02), (.34, -.54, 1.30), (.70, .45)): visor(h, .24, .08, .03)
    if not tks:
        with on(h, (f - .04, -.70, 1.02), (f - .04, .70, 1.02), (.34, -.54, 1.30), (.30, .45)): slit(h, .14)
    else:
        with h.at(frame((f + .085, .31, .93), (1, 0, .3))): slit(h, .20)
    # Roof: two lids; the gunner's periscope on the TKS
    with h.at(frame((-.04, 0, 1.306), (.0, 0, 1), up)):
        for x in (-.27, .27):
            with h.at(T(x, 0, 0)): h.rect(.48, .64)
        if tks: h.lathe([(0, .05), (.09, .045), (.09, 0)], 8, (.20, .26, .01), mat='steel', lod=0)
    for s, hg in ((-1, 'right'), (1, 'left')): box_lid(h, -.04, s * .27, .46, .62, 1.309, hg, t=.014)
    with on(h, (1.18, -.56, .56), (1.18, .56, .56), (.60, -.56, .82), (.5, .5)):
        hatch(h, .50, .34, .012, .02, 'up'); h.row((-.52, -.27), (.52, -.27), 13, r=.009); h.row((-.52, .25), (.52, .25), 13, r=.009)
        for s in (1, -1): h.tube([(s * .10 - .04, .05, .012), (s * .10 - .04, .05, .05), (s * .10 + .04, .05, .05), (s * .10 + .04, .05, .012)], .008, 4, 'paint', -1)
    riveted(h, (1.10, -.56, .40), (1.10, .56, .40), (1.18, -.56, .56), .08, .02, .009)
    for s in h.mirror():
        with h.at(frame((1.17, .46, .52), (1, 0, .1))): h.tube([(-.05, 0, 0), (-.05, 0, .09), (.05, 0, .09), (.05, 0, 0)], .016, 5, 'steel', 0)
    with h.at(frame((-.735, 0, 1.007), (-.19, 0, 1), up)): louvres(h, .74, .17, 4, t=.02)
    with on(h, (-.94, .64, .72), (-.94, -.64, .72), (-.86, .60, .98), (.5, .5)): louvres(h, .70, .16, 4, t=.015); h.row((-.58, .1), (.58, .1), 13, r=.009)
    muffler(h, (-.72, -.42, 1.12), (-.72, .10, 1.12), .070, 2, lod=1, n=8); h.tube([(-.72, -.42, 1.12), (-.70, -.60, 1.08), (-.66, -.62, .98)], .024, 5, 'rust', 0)
    headlamp(h, (1.02, .40, .92), .07, stalk=.08)
    with h.at(frame((.10, -.82, .755), (0, 0, 1), (0, -1, 0))): shovel(h); clamps(h, (-.3, .1))
    with h.at(frame((-.05, .82, .755), (0, 0, 1), (0, 1, 0))): chest(h, .34, .10, .10)
    with h.at(frame((.50, .82, .76), (0, 0, 1), (0, 1, 0))): bar(h, .6)


# ---- Vickers Mk E and its child 7TP: 4.56 (4.60) by 2.41 (2.40) by 2.16 (2.27) m, eight small double wheels a side in two trucks, tracks 258 (267) mm. 7TP: Wikipedia; the Vickers: pl.wikipedia, 4.56 the hull, 4.88 with mudguards and silencer; with two turrets 2.08 high.
# Widths of the upper hull and the turrets: from photographs.
def vickers(v, kind):
    L = v.level; h = v.part('hull'); Y = 1.02; tp = kind.startswith('7')
    road = [-1.457, -1.02, -.594, -.18, .20, .646, 1.044, 1.457]
    running_gear(v, Y, (road, .195, lambda a, at: road_wheel(v, a, at, .155, .22, gap=.07, rubber=.24, dish=.014, hub=.34, sides=10, holes=0, bolts=5, hub_out=.012)),
        (1.95, .75, .315, lambda a, at: sprocket(v, a, at, .345, .20, 22, windows=6, hub=.26, sides=16, face=.014, tooth=.03)),
        (-1.90, .46, .315, lambda a, at: disc_idler(v, a, at, .315, .18, windows=6, sides=15, dish=.02, hub=.24, win_r=.16, win_at=.62)),
        ([(-1.20, .70), (-.36, .77), (.455, .83), (1.276, .86)], .105, lambda a, at: roller(v, a, at, .105, .16, 8)), (.267, .09, .038))
    top = 1.50 if tp else 1.40; hw = .84
    tub = [(-2.15, .70), (-1.95, .38), (1.60, .38), (2.05, .62), (2.12, .86), (1.05, 1.12), (.98, 1.0), (-2.15, .95)]
    h.prism(tub if L < 2 else [tub[i] for i in (0, 1, 2, 4, 5, 7)], -.80, .80, 'y', lod=3)
    room = [(1.0, 1.08), (.70, top), (-.62, top), (-.62, .95)]
    if tp: h.prism(room, -hw, hw, 'y', lod=3)
    else: h.convex([(.84, s * .52, 1.05) for s in (1, -1)] + [(.70, s * .50, top) for s in (1, -1)] + [(.45, s * .98, 1.06) for s in (1, -1)] + [(.42, s * .96, top) for s in (1, -1)] + [(-.62, s * .98, z) for s in (1, -1) for z in (.98, top)], lod=3, skip=lambda q, c: q.z < -.9)
    e1 = top + .02 if tp else 1.42                               # the engine's box: higher on the diesel 7TP
    h.convex([(-.60, s * hw, .92) for s in (1, -1)] + [(-.60, s * (hw - .06), e1) for s in (1, -1)] + [(-1.98, s * (hw - .08), e1 - (.10 if tp else .02)) for s in (1, -1)] + [(-2.20, s * hw, .90) for s in (1, -1)], lod=3, skip=lambda q, c: q.z < -.9)
    fz = lambda x: 1.15 + (x - 1.6) * .062
    f = [(2.30, .93), (2.22, 1.08), (2.0, 1.16), (1.6, 1.15), (-1.95, .93), (-2.30, .74)]
    if L >= 1: f = [f[i] for i in (0, 2, 4, 5)]
    for s in h.mirror():
        if L == 0: h.prism(f + [(x, z - .012) for x, z in reversed(f)], .80, 1.20)
        else: [h.poly([(b[0], .80, b[1]), (a[0], .80, a[1]), (a[0], 1.20, a[1]), (b[0], 1.20, b[1])], lod=3) for a, b in zip(f, f[1:])]
        if L == 0:
            for c in (.83, -.81):                                # trucks: two rockers under a bent quarter-elliptic spring
                h.convex([(c + a, y, z) for y in (.84, .96) for a, z in ((-.12, .42), (.26, .50), (.30, .62), (.12, .74), (-.10, .72))], lod=0)
                for q in (-.42, .42): h.box(c + q - .20, c + q + .20, 1.12, 1.16, .15, .24, 'paint', 0)
                h.box(c - .44, c + .44, .90, .98, .30, .40, 'paint', 0)
    if L < 2:
        for s in h.mirror():
            if tp: riveted(h, (.98, hw, 1.08), (-.62, hw, 1.0), (.72, hw, top - .01), .09, .025, .010, rows=(.5,), d=(-.62, hw, top - .01))
            riveted(h, (-.60, hw, .97), (-2.10, hw, .92), (-.60, hw - .06, e1), .10, .025, .010, (.33, .66), (-1.98, hw - .08, e1 - .1))
            with on(h, (-.60, hw, .95), (-2.10, hw, .92), (-.60, hw - .06, e1), (.35, .6)): h.rect(.44, .22)
            with h.at(frame((2.13, .56, .74), (1, 0, 0))): tow_shackle(h)
        with on(h, (2.12, -.80, .86), (2.12, .80, .86), (1.05, -.80, 1.12), (.5, .5)):
            h.row((-.76, -.50), (.76, -.50), 17); h.row((-.76, .50), (.76, .50), 17); h.row((-.76, -.44), (-.76, .44), 10); h.row((.76, -.44), (.76, .44), 10)
            with h.at(T(-.05, -.05, 0)): hatch(h, .60, .46, .012, .02, 'up')
        riveted(h, (2.05, -.80, .62), (2.05, .80, .62), (2.12, -.80, .86), .09, .025, .010)
        # The driver's hood in the middle (right on the 7TP), with a slit
        x0 = -.28 if tp else 0.0
        with on(h, *(((1.0, -hw, 1.10), (1.0, hw, 1.10), (.70, -hw, top)) if tp else ((.84, -.52, 1.07), (.84, .52, 1.07), (.70, -.50, top))), (.5, .5)):
            with h.at(T(-x0, 0, 0)): h.slab(.52, .30, .02, .02, lod=0); visor(h, .26, .08, .035); h.row((-.24, .12), (.24, .12), 6)
            if tp: h.row((-.80, -.20), (.80, -.20), 16); h.row((-.80, .22), (.80, .22), 16)
        with on(h, (-1.98, hw - .08, e1 - .10 if tp else e1 - .02), (-1.98, -hw + .08, e1 - .10 if tp else e1 - .02), (-.60, hw - .06, e1), (.5, .5)):
            if tp:
                with h.at(T(0, .20, 0)): louvres(h, 1.16, .60, 7, t=.03)
                with h.at(T(0, -.40, 0)): hatch(h, 1.0, .34, .014, .03, 'up')
            else:
                with h.at(T(0, .22, 0)): hatch(h, 1.2, .56, .014, .03, 'left'); h.line([(0, -.28), (0, .28)], z=.016, closed=False)
                with h.at(T(0, -.36, 0)): louvres(h, 1.10, .36, 5, t=.03)
            h.row((-.72, .66), (.72, .66), 16)
        with on(h, (-2.20, hw, .90), (-2.20, -hw, .90), (-1.98, hw - .08, e1 - .1), (.5, .5)): louvres(h, 1.1, .28, 5, t=.02); h.row((-.78, -.2), (.78, -.2), 16)
        muffler(h, (-2.14, -.55, 1.38 if tp else 1.02), (-2.14, .55, 1.38 if tp else 1.02), .09, 3, lod=1, n=9)
        for s in (1, -1): headlamp(h, (1.90, s * .70, 1.24), .085, stalk=.12)
        y = 1.02
        with h.at(frame((.20, y, fz(.20)), (0, 0, 1), (0, 1, 0)), R('Y', 3.5)): shovel(h); clamps(h, (-.3, .1))
        with h.at(frame((-1.20, y, fz(-1.20)), (0, 0, 1), (0, 1, 0)), R('Y', 3.5)): chest(h, .46, .24, .20)
        with h.at(frame((.35, -y, fz(.35)), (0, 0, 1), (0, -1, 0)), R('Y', -3.5)): bar(h, 1.6); clamps(h, (-.5, .5), .03)
        with h.at(frame((-1.15, -y, fz(-1.15)), (0, 0, 1), (0, -1, 0)), R('Y', -3.5)): jack(h)
        with h.at(frame((1.30, -y, fz(1.30)), (0, 0, 1), (0, -1, 0)), R('Y', -3.5)): axe(h)
    v.place('exhaust', (-2.24, -.5, 1.1), (-1, 0, .2)); v.place('smoke', (-1.4, 0, 1.5), (0, 0, 1)); v.place('hitch', (-2.25, 0, .6), (-1, 0, 0)); v.place('seat_driver', (.80, 0, top))
    if kind == '7TP': turret_7tp(v, .02, .20, top + .01)
    elif kind == 'twin':
        for i, s in enumerate((1, -1)): turret_mg(v, 'turret' if i == 0 else 'turret_2', .22, s * .48, top + .01)
    else: turret_b(v, .20, -.22, top + .01)


def turret_7tp(v, TX, TY, Z):
    """The Swedish turret of the 7TP jw: a cone of plates with a flat shield box in front and a bustle for the wireless behind; 37 mm Bofors wz. 37 (barrel 1.67 m)."""
    t = v.part('turret', (TX, TY, Z), 'hull'); L = v.level
    plan = [(.62, .46), (.28, .66), (-.30, .66), (-.56, .52)]; rf = [(.52, .40, .56), (.10, .50, .67), (-.30, .50, .67), (-.50, .42, .67)]
    if L >= 2: plan, rf = [plan[0], plan[1], plan[3]], [rf[0], rf[1], rf[3]]
    P = lambda x, y, z: (TX + x, TY + y, Z + z)
    t.convex([P(x, s * y, .0) for x, y in plan for s in (1, -1)] + [P(x, s * y, z) for x, y, z in rf for s in (1, -1)], lod=3, skip=lambda n, c: n.z < -.9)
    t.convex([P(-.44, s * .46, z) for s in (1, -1) for z in (.13, .665)] + [P(-1.02, s * .40, z) for s in (1, -1) for z in (.13,)] + [P(-.98, s * .36, .66) for s in (1, -1)], lod=3)
    t.box(TX + .50, TX + .91, TY - .44, TY + .44, Z + .09, Z + .54, 'paint', 3, 'x-', top=(TX + .46, TX + .85, TY - .42, TY + .42))
    if L == 0: t.lathe([(-.02, .66), (.03, .66)], 20, (TX - .02, TY, Z), mat='dark')
    gz = Z + .385; gx = TX + .88; g = v.part('gun', (gx, TY + .05, gz), 'turret'); b = v.part('barrel', (gx + .1, TY + .05, gz), 'gun', recoil=.3)
    if L < 2: g.box(gx - .02, gx + .20, TY - .10, TY + .16, gz - .14, gz + .12, lod=1, skip='x-'); g.tube([(gx + .1, TY + .05, gz), (gx + .34, TY + .05, gz)], .060, v.seg(7), 'steel', 1); g.lathe([(0, .10), (.05, .09), (.08, .05), (.08, 0)], v.seg(9), (gx - .02, TY - .24, gz), 'x', lod=0); g.tube([(gx + .04, TY - .24, gz), (gx + .42, TY - .24, gz)], .034, 6, 'steel', 0)
    b.lathe([(.30, .040), (1.10, .030), (1.11, .040), (1.22, .040), (1.22, 0)] if L == 0 else [(0, .045), (1.22, .032), (1.22, 0)], v.seg(7), (gx, TY + .05, gz), 'x', 'steel', 3)
    v.place('muzzle', (gx + 1.24, TY + .05, gz), (1, 0, 0), 'barrel'); v.place('muzzle_mg', (gx + .44, TY - .24, gz), (1, 0, 0), 'gun'); v.place('hatch_commander', P(-.18, -.21, .68), (1, 0, 0), 'turret')
    if L > 1: return
    for s in (1, -1):
        with t.at(T(0, TY, 0), Matrix.Diagonal((1, s, 1, 1))):
            Q = lambda x, y, z: (TX + x, y, Z + z)
            for i in range(3): riveted(t, Q(plan[i][0], plan[i][1], 0), Q(plan[i + 1][0], plan[i + 1][1], 0), Q(rf[i][0], rf[i][1], rf[i][2]), .085, .025, .010, d=Q(rf[i + 1][0], rf[i + 1][1], rf[i + 1][2]))
            with on(t, Q(.28, .66, 0), Q(-.30, .66, 0), Q(.10, .50, .67), (.35, .62)): slit(t, .12)
            with on(t, Q(.91, .44, .09), Q(.50, .44, .09), Q(.85, .42, .54), (.5, .5)): t.row((-.16, -.19), (.16, -.19), 5); t.row((-.14, .19), (.14, .19), 5)
    with t.at(frame(P(-.18, 0, .671), (0, 0, 1), up)):
        t.row((-.38, -.72), (.38, -.72), 9)
    box_lid(t, TX - .18, TY + .22, .36, .50, Z + .672, 'left'); box_lid(t, TX - .18, TY - .21, .38, .50, Z + .672, 'right')
    t.lathe([(0, .07), (.12, .065), (.13, .05), (.16, .05), (.16, 0)], v.seg(8), P(.22, .22, .655), mat='paint', lod=0)                         # the Gundlach periscope
    with on(t, P(-1.02, .40, .13), P(-1.02, -.40, .13), P(-.98, .36, .66), (.5, .5)): riveted_box(t, .74, .48)
    antenna(v, 'antenna', P(-.80, .36, .60), 1.5, 'turret')


def riveted_box(p, w, h): p.row((-w / 2, -h / 2), (w / 2, -h / 2), 9); p.row((-w / 2, h / 2), (w / 2, h / 2), 9); p.row((-w / 2, -h / 2 + .06), (-w / 2, h / 2 - .06), 5); p.row((w / 2, -h / 2 + .06), (w / 2, h / 2 - .06), 5)


def turret_mg(v, name, TX, TY, Z):
    """One of the two round machine-gun turrets, 1.03 m across; the hood of the ammunition stands up on the Polish ones."""
    t = v.part(name, (TX, TY, Z), 'hull'); L = v.level; r = .47; n = v.seg(14)
    t.lathe([(0, r), (.56, r - .02), (.58, 0)] if L < 2 else [(0, r), (.57, r - .02), (.57, 0)], n, (TX, TY, Z), lod=3)
    gn = 'gun' + name[6:]; gx, gz = TX + r - .06, Z + .30; g = v.part(gn, (gx, TY, gz), name)
    if L < 2: t.box(TX + .20, TX + r + .07, TY - .20, TY + .20, Z + .06, Z + .52, 'paint', 1, 'x-'); t.box(TX + .02, TX + .34, TY - .12, TY + .12, Z + .56, Z + .72, 'paint', 1, 'z-', top=(TX - .02, TX + .24, TY - .12, TY + .12))
    g.tube([(gx + .08, TY, gz), (gx + .50, TY, gz)], .045, 6 if L == 0 else 3, 'steel', 3, caps=L < 2); g.tube([(gx + .50, TY, gz), (gx + .56, TY, gz)], .020, 5, 'steel', 0)
    v.place('muzzle' + name[6:], (gx + .58, TY, gz), (1, 0, 0), gn); v.place('hatch_commander' + name[6:], (TX - .1, TY, Z + .58), (1, 0, 0), name)
    if L: return
    for a in range(0, 360, 45):
        with t.at(T(TX, TY, Z), R('Z', a + 22.5), frame((r - .002, 0, .28), (1, 0, 0))): t.row((0, -.24), (0, .24), 7, r=.009)
    for a in (90, 180, 270):
        with t.at(T(TX, TY, Z), R('Z', a), frame((r - .01, 0, .38), (1, 0, 0))): slit(t, .10)
    box_lid(t, TX - .16, TY, .44, .42, Z + .582, 'left')


def turret_b(v, TX, TY, Z):
    """The single turret of the Vickers Mk E type B, round, with a 47 mm gun of low velocity in a flat shield and a bustle for the wireless."""
    t = v.part('turret', (TX, TY, Z), 'hull'); L = v.level; r = .66; n = v.seg(16)
    t.lathe([(0, r), (.66, r - .10), (.70, 0)] if L < 2 else [(0, r), (.68, r - .10), (.68, 0)], n, (TX, TY, Z), lod=3); t.box(TX - .98, TX - .40, TY - .34, TY + .34, Z + .16, Z + .54, 'paint', 2, 'x+')
    gx, gz = TX + r - .04, Z + .30; g = v.part('gun', (gx, TY, gz), 'turret'); b = v.part('barrel', (gx + .1, TY, gz), 'gun', recoil=.2)
    if L < 2: t.box(TX + .35, gx + .04, TY - .36, TY + .30, Z + .06, Z + .52, 'paint', 1, 'x-', top=(TX + .35, gx - .02, TY - .34, TY + .28)); g.tube([(gx + .02, TY, gz), (gx + .22, TY, gz)], .085, v.seg(8), 'paint', 1); g.tube([(gx + .02, TY - .22, gz), (gx + .34, TY - .22, gz)], .036, 6, 'steel', 1)
    b.lathe([(.20, .050), (.72, .042), (.72, 0)], v.seg(7), (gx, TY, gz), 'x', 'steel', 3); v.place('muzzle', (gx + .74, TY, gz), (1, 0, 0), 'barrel'); v.place('muzzle_mg', (gx + .36, TY - .22, gz), (1, 0, 0), 'gun'); v.place('hatch_commander', (TX - .1, TY, Z + .7), (1, 0, 0), 'turret')
    if L > 1: return
    for a in range(0, 360, 30):
        if 330 > a > 30:
            with t.at(T(TX, TY, Z), R('Z', a), frame((r - .052, 0, .28), (1, 0, .18))): t.row((0, -.24), (0, .22), 6, r=.009)
    for s in (90, 270):
        with t.at(T(TX, TY, Z), R('Z', s), frame((r - .055, 0, .36), (1, 0, .18))): slit(t, .12)
    box_lid(t, TX - .10, TY + .15, .29, .52, Z + .692, 'left'); box_lid(t, TX - .10, TY - .15, .29, .52, Z + .692, 'right')


# ---- Armoured cars -------------------------------------------------------------------------------------------------------------------
# wz. 34-II: 3.62 by 1.91 by 2.20 m, wheelbase 2.57 m, half of them with the 37 mm gun SA 18 (Wikipedia, Samochod pancerny wz. 34).
def wz34(v):
    h = v.part('hull'); L = v.level
    tyre(v, 'wheel_l1', (1.33, .66, .40), .40, .15, holes=0, rim=.62, sides=16, dish=.02, hub=.2); v.copy('wheel_r1', 'wheel_l1', (1.33, -.66, .40), True)
    for s, q in ((1, 'l'), (-1, 'r')): v.copy(f'wheel_{q}2', 'wheel_l1', (-1.21, s * .77, .40), s < 0)
    ST = [(-1.72, [(.46, .74), (.52, .70), (.46, .50)]), (-1.50, [(.42, 1.70), (.60, .80), (.46, .50)]), (-1.10, [(.52, 1.705), (.76, .85), (.60, .52)]), (-.22, [(.52, 1.705), (.76, .85), (.60, .50)]), (.0, [(.46, 1.33), (.66, .85), (.46, .46)]), (1.38, [(.32, 1.21), (.40, 1.08), (.36, .46)]), (1.43, [(.30, 1.17), (.36, 1.06), (.34, .52)])]
    if L >= 2: ST = [ST[i] for i in (0, 1, 3, 4, 6)]
    faceted(h, ST)
    for s in h.mirror():
        mudguard(h, [(1.88, .72), (1.72, .84), (1.42, .88), (1.08, .78), (.78, .40)], .40, .78, .03, keep=(0, 2, 3, 4)); mudguard(h, [(-.62, .40), (-.84, .76), (-1.14, .90), (-1.48, .80), (-1.76, .56)], .60, .95, .03, keep=(0, 1, 2, 3, 4) if L < 2 else (0, 2, 4))
    if L < 2:
        chassis(h, -1.65, 1.70, .48, .28, .10, lod=1); h.tube([(1.33, -.66, .40), (1.33, .66, .40)], .04, 5, 'dark', 0); axle(h, -1.21, .40, .70)
        for s in h.mirror():
            riveted(h, (-.22, .76, .86), (-1.10, .76, .86), (-.22, .52, 1.70), .10, .03, .010, rows=(.55,), d=(-1.10, .52, 1.70)); riveted(h, (1.36, .40, 1.08), (.02, .655, .86), (1.36, .33, 1.20), .10, .03, .009, d=(.02, .47, 1.32))
            with on(h, (-.22, .76, .86), (-1.10, .76, .86), (-.22, .52, 1.70), (.30, .82)): visor(h, .20, .10, .025)
            with on(h, (-.22, .76, .86), (-1.10, .76, .86), (-.22, .52, 1.70), (.76, .45)): h.line([(-.20, -.38), (.20, -.38), (.20, .36), (-.20, .36)])
            h.box(.30, .70, .60, .78, .62, .92, lod=1); [h.box(.98 + i * .11, 1.06 + i * .11, .44, .475, .80, .98, lod=-1) for i in range(3)]
        with on(h, (0, -.46, 1.33), (0, .46, 1.33), (-.22, -.52, 1.70), (.70, .5)): visor(h, .30, .14, .03)
        with on(h, (0, -.46, 1.33), (0, .46, 1.33), (-.22, -.52, 1.70), (.24, .5)): visor(h, .22, .12, .03)
        with on(h, (1.38, -.32, 1.21), (1.38, .32, 1.21), (0, -.46, 1.33), (.5, .5)): h.line([(0, -.66), (0, .66)], closed=False); h.row((-.30, -.62), (-.42, .62), 9, r=.009); h.row((.30, -.62), (.42, .62), 9, r=.009)
        with on(h, (1.43, -.34, .52), (1.43, .34, .52), (1.43, -.36, 1.06), (.5, .5)): louvres(h, .50, .38, 6, t=.02)
        with on(h, (-1.72, .52, .72), (-1.72, -.52, .72), (-1.50, .42, 1.70), (.5, .5)): hatch(h, .56, .76, .014, .03, 'right'); visor(h, .16, .08, .03)
        headlamp(h, (.10, .62, 1.56), .085, stalk=.05); headlamp(h, (.10, -.62, 1.56), .085, stalk=.05)
        with h.at(T(-1.72, 0, .52)): tow_hook(h)
        v.place('exhaust', (-1.7, -.5, .45), (-1, 0, 0)); v.place('smoke', (.8, 0, 1.3), (0, 0, 1)); v.place('hitch', (-1.8, 0, .52), (-1, 0, 0)); v.place('seat_driver', (-.45, .25, 1.70))
    turret_8(v, -.86, 1.715, .58, .42, .39, cup=(.20, .16), gun=(.62, .19), tail=False)


def turret_8(v, TX, Z, r0, r1, H, cup, gun, tail):
    """An eight-sided turret with a short 37 mm gun; cup: radius and height of the small cupola; tail: a machine gun looking back as well."""
    t = v.part('turret', (TX, 0, Z), 'hull'); L = v.level; n = 8 if L < 3 else 6; P = lambda x, y, z: (TX + x, y, Z + z)
    t.lathe([(0, r0), (H * .97, r1), (H, r1 * .96), (H, 0)] if L == 0 else [(0, r0), (H, r1), (H, 0)], n, (TX, 0, Z), smooth=False, lod=3, turn=.5)
    if L: t.lathe([(0, cup[0]), (cup[1], cup[0] * .72), (cup[1], 0)], n, P(-.02, 0, H), smooth=False, lod=2, turn=.5)
    ap = math.cos(math.pi / 8); gx, gz = TX + (r0 + (r1 - r0) * .45) * ap, Z + gun[1]; g = v.part('gun', (gx, .06, gz), 'turret'); b = v.part('barrel', (gx + .1, .06, gz), 'gun', recoil=.15)
    if L < 2: g.lathe([(-.05, .17), (.05, .15), (.09, .11), (.09, 0)], v.seg(10), (gx, .06, gz), 'x', lod=1); g.tube([(gx + .05, .06, gz - .075), (gx + .36, .06, gz - .075)], .034, 6, 'steel', 0)
    b.lathe([(0, .050), (.42, .044), (.42, 0)], v.seg(7), (gx, .06, gz), 'x', 'steel', 3); v.place('muzzle', (gx + .44, .06, gz), (1, 0, 0), 'barrel'); v.place('hatch_commander', P(-.02, 0, H + .01), (1, 0, 0), 'turret')
    if L == 0: lid(t, [(TX - .02 + math.cos(2 * math.pi * (i + .5) / 8) * (cup[0] + .05), math.sin(2 * math.pi * (i + .5) / 8) * (cup[0] + .05)) for i in range(8)], Z + H - .002, 'back', t=cup[1], grip=False)
    if L > 1: return
    lean = (H, 0, r0 - r1); mid = (r0 + r1) / 2 * ap
    for i in range(8):
        with t.at(T(TX, 0, Z), R('Z', 45 * i), frame((mid, 0, H * .5), lean)):
            w = (r0 + r1) / 2 * math.sin(math.pi / 8) * 1.8
            if i: t.row((-w / 2, -H * .42), (w / 2, -H * .42), 4, r=.009); t.row((-w / 2 * .85, H * .42), (w / 2 * .85, H * .42), 4, r=.009)
            if i in (1, 7, 3, 5): slit(t, .10)
            if i in (2, 6): t.slab(.26, .17, .012, .02, lod=0); t.rect(.27, .18)
    if tail: t.tube([P(-mid - .02, .0, gun[1]), P(-mid - .16, .0, gun[1])], .07, 8, 'paint', 0); t.tube([P(-mid - .1, 0, gun[1]), P(-mid - .60, 0, gun[1] + .01)], .020, 5, 'steel', 1); v.place('muzzle_mg', P(-mid - .62, 0, gun[1]), (-1, 0, 0), 'turret')


# wz. 29 'Ursus': 5.15 m, with the rear gun 5.49, by 1.85 by 2.48 m (Wikipedia, Samochod pancerny wz. 29); slab-sided, guns in front and behind; 7 were left in 1939, all with the Mazovian cavalry.
def wz29(v):
    v.stretch = (1.09, 1.0, 1.09)                               # measured with its rear gun as part of the length; so drawn out to the height and length of the books
    h = v.part('hull'); L = v.level
    tyre(v, 'wheel_l1', (1.87, .74, .43), .43, .16, holes=0, rim=.62, sides=16, dish=.03, hub=.24)
    for n, x, s in (('wheel_r1', 1.87, -1), ('wheel_l2', -1.40, 1), ('wheel_r2', -1.40, -1)): v.copy(n, 'wheel_l1', (x, s * .74, .43), s < 0)
    ST = [(-2.20, [(.58, .82), (.62, .80), (.60, .34)]), (-2.06, [(.58, 1.16), (.70, 1.02), (.66, .34)]), (-1.10, [(.60, 1.70), (.80, 1.02), (.66, .34)]), (.41, [(.60, 1.69), (.80, 1.02), (.66, .34)]), (.63, [(.54, 1.43), (.76, 1.0), (.64, .34)]), (2.03, [(.42, 1.37), (.52, 1.0), (.50, .34)]), (2.44, [(.40, .84), (.46, .80), (.44, .34)])]
    if L >= 3: ST = [ST[i] for i in (0, 2, 3, 4, 5, 6)]
    faceted(h, ST)
    for s in h.mirror():
        mudguard(h, [(2.42, .56)] + over(1.87, .58, 35, 160, 5, .46) + [(1.25, .42)], .44, .92, .03, keep=(0, 2, 3, 5, 6)); mudguard(h, [(-.80, .42)] + over(-1.40, .58, 20, 160, 5, .46) + [(-2.0, .42)], .60, .92, .03, keep=(0, 1, 3, 5, 6))
    if L < 2:
        for s in h.mirror():
            riveted(h, (.41, .80, 1.03), (-1.10, .80, 1.03), (.41, .60, 1.69), .10, .03, .010, rows=(.33, .66), d=(-1.10, .60, 1.70)); riveted(h, (2.03, .52, 1.0), (.63, .76, 1.0), (2.03, .42, 1.37), .10, .03, .010, d=(.63, .54, 1.43)); riveted(h, (.40, .663, .36), (-1.08, .663, .36), (.40, .80, 1.01), .11, .03, .010, rows=(.5,), d=(-1.08, .80, 1.01))
            with on(h, (.41, .80, 1.03), (-1.10, .80, 1.03), (.41, .60, 1.69), (.16, .62)): visor(h, .24, .13, .025)
            with on(h, (.41, .80, 1.03), (-1.10, .80, 1.03), (.41, .60, 1.69), (.84, .62)): visor(h, .24, .13, .025)
            with on(h, (.41, .80, 1.03), (-1.10, .80, 1.03), (.41, .60, 1.69), (.5, .45)): h.line([(-.28, -.34), (.28, -.34), (.28, .32), (-.28, .32)])
            with on(h, (2.03, .52, 1.0), (.63, .76, 1.0), (2.03, .42, 1.37), (.52, .5)): hatch(h, .80, .26, .012, .02, 'up', handle=False)
        with h.at(frame((.1, .79, .62), (0, 1, 0))): shovel(h)
        with on(h, (.63, -.54, 1.43), (.63, .54, 1.43), (.41, -.60, 1.69), (.70, .5)): visor(h, .30, .13, .03)
        with on(h, (.63, -.54, 1.43), (.63, .54, 1.43), (.41, -.60, 1.69), (.26, .5)): visor(h, .24, .12, .03)
        with on(h, (2.44, -.40, .84), (2.44, .40, .84), (2.03, -.42, 1.37), (.5, .5)): louvres(h, .60, .48, 7, t=.025); h.row((-.38, -.28), (.38, -.28), 8)
        with on(h, (2.03, -.42, 1.37), (2.03, .42, 1.37), (.63, -.54, 1.43), (.5, .5)): h.line([(0, -.68), (0, .68)], closed=False); h.row((-.39, -.64), (-.50, .64), 10); h.row((.39, -.64), (.50, .64), 10)
        with on(h, (-2.06, .58, 1.16), (-2.06, -.58, 1.16), (-1.10, .60, 1.70), (.5, .5)): h.row((-.56, -.50), (.56, -.50), 11); h.row((-.56, .50), (.56, .50), 11); hatch(h, .50, .44, .014, .03, 'left'); visor(h, .24, .08, .035)
        h.tube([(-2.05, -.25, .98), (-2.60, -.25, .98)], .020, 5, 'steel', 1)
        for s in (1, -1): headlamp(h, (2.40, s * .56, .92), .09, stalk=.06)
        h.tube([(2.44, -.35, .45), (2.60, -.35, .40), (2.60, .35, .40), (2.44, .35, .45)], .022, 5, 'steel', 0)
        v.place('exhaust', (-2.2, .4, .35), (-1, 0, 0)); v.place('smoke', (1.4, 0, 1.4), (0, 0, 1)); v.place('hitch', (-2.25, 0, .45), (-1, 0, 0)); v.place('seat_driver', (.1, .25, 1.70))
    turret_8(v, -.40, 1.705, .60, .50, .50, cup=(.17, .07), gun=(.66, .20), tail=True)


# ---- Tractors and lorry --------------------------------------------------------------------------------------------------------------
# C2P: 2.85 by 1.82 by 1.65 m, the running gear of the TKS with larger wheels behind (Wikipedia, C2P); pulls the 40 mm Bofors.
def c2p(v):
    L = v.level; h = v.part('hull'); Y = .72
    running_gear(v, Y, ([-.44, -.06, .38, .76], .150, lambda a, at: road_wheel(v, a, at, .115, .13, rubber=.22, dish=.012, hub=.36, sides=10, holes=0, bolts=0, hub_out=.008)),
        (1.12, .44, .205, lambda a, at: sprocket(v, a, at, .228, .13, 20, windows=0, hub=.36, sides=14, face=.012, tooth=.024)),
        (-1.03, .255, .210, lambda a, at: spoked_idler(v, a, at, .210, .10, 5, 14, .016)),
        ([(-.50, .47), (.0, .53), (.52, .57)], .055, lambda a, at: roller(v, a, at, .055, .08, 7)), (.17, .072, .026))
    tub_ = [(-1.24, .46), (-1.05, .26), (.92, .26), (1.24, .40), (1.38, .60), (1.30, .70), (.92, .82), (-1.24, .80)]
    h.prism(tub_ if L < 3 else [tub_[i] for i in (0, 2, 4, 6, 7)], -.56, .56, 'y', lod=3)
    for s in h.mirror():
        way_ = [(1.42, .52), (1.32, .66), (1.02, .74), (-.80, .70), (-1.42, .50)]
        if L == 0: h.prism(way_ + [(x, z - .012) for x, z in reversed(way_)], .56, .90); h.box(-.70, .90, .79, .82, .21, .28, 'paint', 0); h.prism([(-.30, .30), (.58, .30), (.28, .40), (0, .40)], .70, .76, 'y', 'steel', 0)
        else: [h.poly([(b[0], .56, b[1]), (a[0], .56, a[1]), (a[0], .90, a[1]), (b[0], .90, b[1])], lod=3) for a, b in zip([way_[i] for i in (0, 2, 3, 4)], [way_[i] for i in (2, 3, 4)])]
        h.prism([(.98, .70), (.90, .84), (-1.12, .82), (-1.12, .66)], .56, .84, 'y', lod=2, skip='lo')
    windscreen(h, .86, .82, .62, .62, .10)
    if L < 2:
        steering(h, (.70, .32, 1.31), .18, 35)
        for y in (.32, -.32): seat(h, .28, y, .98, .46, .42, .40, 'leather', 1)
        h.box(-.86, -.30, -.58, .58, .82, 1.02, 'paint', 1, 'z-'); h.box(-.84, -.34, -.54, .54, 1.02, 1.06, 'leather', 1); h.box(-.92, -.86, -.60, .60, .82, 1.36, 'paint', 1, 'z-'); h.tube([(-1.02, -.50, 1.0), (-1.02, .50, 1.0)], .10, v.seg(8), 'canvas', 1)
        headlamp(h, (1.02, .62, 1.12), .085, stalk=.16); headlamp(h, (1.02, -.62, 1.12), .085, stalk=.16); muffler(h, (-1.26, -.35, .98), (-1.26, .35, .98), .07, 2, lod=0)
        with on(h, (1.30, -.56, .70), (1.30, .56, .70), (.92, -.56, .82), (.5, .5)): hatch(h, .50, .26, .012, .02, 'up'); h.row((-.5, -.17), (.5, -.17), 11, r=.009)
        with h.at(T(-1.24, 0, .48)): tow_hook(h)
    else: h.box(-.90, .10, -.56, .56, .82, 1.32, 'leather', 3, 'z-', top=(-.92, .04, -.56, .56))
    for i, (x, y) in enumerate(((.28, .32), (.28, -.32), (-.58, .36), (-.58, 0), (-.58, -.36))): v.place('seat_driver' if i == 0 else f'seat_{i}', (x, y, 1.0 if i < 2 else 1.06))
    v.place('hitch', (-1.36, 0, .48), (-1, 0, 0)); v.place('exhaust', (-1.32, .35, .98), (-1, 0, .2))


# Polski Fiat 621 L: 5.78 by 2.07 by 2.62 m, wheelbase 3.65 m, 2.5 t (Wikipedia, Polski Fiat 621). Proportions from a side view (truck-encyclopedia.com).
# C4P: the same lorry as a half-track that pulls guns, 1936: 4.7 by 1.9 by 2.35 m (Wikipedia, C4P); a short bed; places of the running gear guessed.
def fiat(v, load='tilt', half=False):
    h = v.part('hull'); L = v.level; ax = 2.08; k = dict(axles=[(ax, .76, 0)] + ([] if half else [(-1.62, .78, .23)]), r=.43, bed=(-1.84 if half else -2.88, .02), nose=2.72)
    wheels(v, k['axles'], .43, .17, holes=0, rim=.62, hub=.24)
    chassis(h, k['bed'][0] + .1, 2.72, .74, .36); axle(h, ax, .43, .70, ball=False)
    if half:
        y = .80
        running_gear(v, y, ([-1.26, -.90, -.48, -.12], .20, lambda a, at: road_wheel(v, a, at, .165, .20, gap=.06, rubber=.2, dish=.012, hub=.32, sides=10, holes=0, bolts=5)),
            (.24, .50, .24, lambda a, at: sprocket(v, a, at, .27, .20, 18, windows=0, hub=.34, sides=14, face=.012, tooth=.026)), (-1.62, .46, .23, lambda a, at: disc_idler(v, a, at, .23, .18, windows=5, sides=13)),
            ([(-.70, .72)], .07, lambda a, at: roller(v, a, at, .07, .14, 7)), (.30, .10, .04), first=2)
        if L < 2:
            for s in h.mirror(): h.box(-1.4, .02, .52, .62, .24, .40, 'paint', 1)
    else: axle(h, -1.62, .43, .72)
    bonnet(h, [(1.02, 1.02, .50, .80, 1.40, 1.62), (1.8, 1.80, .40, .80, 1.36, 1.57), (2.36, 2.36, .33, .76, 1.34, 1.53)], louvres=16)
    h.box(2.36, 2.43, -.35, .35, .72, 1.56, 'paint', 1); grille(h, 2.432, 2.432, .29, .29, .80, 1.48, 13, bar='steel')
    cab(h, [(.10, 1.06, .80, .78), (.10, 1.06, .80, 1.62), (.10, 1.03, .77, 2.10), (.10, 1.10, .77, 2.16), (.20, .98, .55, 2.24)], corner=.06)
    for s in h.mirror(): mudguard(h, [(2.62, .66), (2.52, .90), (2.24, 1.02), (1.92, 1.0), (1.58, .78), (1.36, .54)], .42, .98, .05, keep=(0, 1, 3, 5) if L else None); h.box(.10, 1.38, .80, .98, .50, .55, 'paint', 1)
    for s in (1, -1): headlamp(h, (2.46, s * .56, 1.12), .10, stalk=.08)
    bumper(h, 2.86, .92, .62, .09)
    with h.at(frame((2.862, 0, .62), (1, 0, 0))): number_plate(h)
    body(h, k['bed'][0], .02, 1.05, 1.13, .58, 4, 3 if half else 4, mat='boards' if load != 'camo' else 'paint')
    if L < 2 and not half: h.box(-.62, -.02, .62, .96, .58, .92, 'paint', 1)
    with h.at(frame((k['bed'][0] - .02, .66, .92), (-1, 0, 0))): number_plate(h, .32, .15)
    loads(v, h, load, (k['bed'][0], .02, 1.02, 1.13, 1.71), 2.72, 4, 'canvas')
    v.place('hitch', (k['bed'][0] - .07, 0, .74), (-1, 0, 0)); v.place('exhaust', (-1.0, -.6, .5), (-1, -.3, 0)); v.place('seat_driver', (.55, .36, 1.32)); v.place('seat_1', (.55, -.36, 1.32))


def tank_loaded(v, extra):
    vickers(v, '7TP'); stowage(v.part('hull'), T(-1.35, .0, 1.50) @ R('Y', -4), 1.2, .9, extra)


KINDS = {
    'Tks': (lambda v: tankette(v, True), 'polish1939', (3.3, 1.2, .4)), 'Tk3': (lambda v: tankette(v, False), 'polish1939', (7.9, 4.2, .1)),
    'Tp7': (lambda v: vickers(v, '7TP'), 'polish1939', (1.5, 8.2, .7)), 'Tp7.1': (lambda v: tank_loaded(v, 5), 'polish1939', (11.2, 5.1, .3)), 'Tks.1': (lambda v: tankette(v, True), 'polish1939', (6.8, 9.9, .9)), 'VickersTwin': (lambda v: vickers(v, 'twin'), 'polish1939', (5.4, 2.9, .2)), 'Vickers47': (lambda v: vickers(v, 'single'), 'polish1939', (9.8, 6.6, .5)),
    'Wz34': (wz34, 'polish1939', (2.6, 7.4, .3)), 'Wz29': (wz29, 'polish1939', (8.1, .9, .6)),
    'C2P': (c2p, 'polish_green', (4.7, 3.3, .8)), 'C4P': (lambda v: fiat(v, 'open', True), 'polish_green', (6.3, 5.5, .2)),
    'PolishTruck': (lambda v: fiat(v, 'tilt'), 'polish_green', (1.2, 9.4, .4)), 'PolishTruck.1': (lambda v: fiat(v, 'open'), 'polish1939', (3.7, 2.1, .6)), 'PolishTruck.2': (lambda v: fiat(v, 'open'), 'polish_green', (9.2, 7.3, .9)),
}
