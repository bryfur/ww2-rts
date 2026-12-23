"""Aircraft of France and Britain at the beginning of 1936, by the names in data/oob/air_units_1936-01-01.tsv. Built with the shapes of tools/assets/guns/air.py and planes2.py.
Run: tools/assets/blender tools/assets/allies/planes36.py bloch200|potez25|ms225|hart|audax|demon|fury|gauntlet [--look]

Length and span are those of the English Wikipedia's tables (read December 2026) and are forced on the shape at the end (air.exact); outlines by eye after photographs on Commons; heights along the body and the chords of the wings
are guesses within some 10 cm. Britain: the aluminium dope of peace with bright roundels of red, white and blue. France: dark green, engines under bare metal; which squadron had which shade is ours.
"""
import sys, os; HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, '..', 'guns')); sys.path.append(HERE)
from air import *
from planes import bomb
import planes2
from planes2 import stripes, nacelle, exhausts, tailwheel, headrest, FR, RWB, RB
import check
from horse_fr import run

SILVER, SILVER2 = (.560, .572, .575), (.540, .552, .558)
def coat(*a, **k): c = paints(*a, **k); c['metal'] = c['bare']; return c                                  # metal: bare sheet that counts for the length
silver = lambda line=None: coat(SILVER, SILVER2, line=line, wear=.12)
FRNIGHT, FRGREEN, FRSILVER = (.235, .250, .190), (.300, .330, .225), (.600, .615, .610)


def rounds(h, wing, hw, x, y, up=None, low=None, bx=None, bz=0, side=None):
    """planes2.rounds; but on the body's side a roundel of six triangles a colour stands in at a little distance. With 56 a colour the big ones lost the white and the blue to the limit there, and a red disc was left."""
    planes2.rounds(h, wing, hw, x, y, up, low)
    for s in (-1, 1) if side else ():
        put, u = on_body(hw, s)
        with h.levels(0): disc_near(h, (put, u), (bx, bz), side)
        for k, (r, mat) in enumerate(side):
            v = [put(1.6 * (k + 1))(bx + r * cos(tau * (i + .5) / 8), bz + r * sin(tau * (i + .5) / 8)) for i in range(8)]; f = [(3, 4, 7, 0), (0, 1, 2, 3), (4, 5, 6, 7)]
            with h.levels(1): h.shell(v, f if u else [q[::-1] for q in f], mat, None, False)


def disc_near(p, where, c, rings, n=14):
    """air.disc for a body, close by only."""
    for k, (r, mat) in enumerate(rings): patch(p, [(c[0] + r * cos(tau * i / n), c[1] + r * sin(tau * i / n)) for i in range(n)], where[0](k + 1), mat, where[1], 2 if r < .5 else 3, (0,))


def always(h, draw):
    """Something the outline cannot do without: it is chosen first for the farthest level."""
    with h.levels(0, 1, 2): draw()
    with h.levels(3): draw()


def tailskid(h, x, z0, z): h.beam((x + .25, 0, z0), (x, 0, z), .05, .06, 'steel')
def body_bar(h, hw, x0, x1, z0, z1, mat, k=4):
    for s in (-1, 1): body_mark(h, hw, [(x0, z0), (x1, z0), (x1, z1), (x0, z1)], mat, k, s)


def hart(name='Hart', L=8.94):
    """Hawker Hart, light bomber of 1930; the Audax worked for the army (long exhaust pipes, a hook to pick up messages), the Demon was a fighter with two seats. Length 8.94 (Audax and Demon 9.02), span 11.35, height 3.17."""
    g = Model(name, silver()); h = g.part('hull'); Z = 1.76
    secs = [(-5.2, Z + .24, .05, .12, .14), (-3.8, Z + .18, .22, .30, .34), (-1.8, Z + .08, .40, .46, .50), (.0, Z, .46, .50, .56), (1.2, Z, .43, .46, .55)]; loft(h, secs, 'paint', 16, caps=(1, 0)); hw = half_width(secs + [(3.2, Z, .20, .20, .26)])
    loft(h, [(1.2, Z, .43, .46, .55), (1.9, Z, .39, .42, .51), (2.6, Z, .30, .32, .42), (3.2, Z, .20, .20, .26)], 'metal', 16, caps=(0, 1))       # the engine under polished panels
    for x in (-.35, -1.55): windscreen(h, x, Z + .50, .20, .25)
    tilt_ = .10 if name == 'Demon' else 0                                                                       # the Demon's gun ring leans forward so that its gunner sees over the pilot
    h.lathe([(0, .40), (.08, .40)], 12, 'steel', at(-2.05, 0, Z + .48 + tilt_, ry=-90 - 60 * tilt_)); h.tube((-2.1, 0, Z + .66 + tilt_), (-2.9, 0, Z + .95 + tilt_), .022, 'steel', n=5)
    if name == 'Audax':
        for s in (-1, 1): h.sweep([(2.45, s * .33, Z + .20), (2.2, s * .44, Z + .16), (.4, s * .53, Z + .10), (-1.0, s * .50, Z + .08)], .045, 'soot', 6)
        h.beam((1.0, 0, Z - .55), (-.6, 0, Z - 1.05), .035, .035, 'steel')
    else: exhausts(h, [1.4 + .20 * k for k in range(6)], .37, Z + .22)
    h.box(.55, 1.15, -.28, .28, Z - .88, Z - .45, 'paint2', .06); h.box(1.151, 1.155, -.24, .24, Z - .85, Z - .52, 'soot')                      # radiator between the legs
    up = Wing([(.0, 1.35, 1.85, Z + 1.20, .10), (1.2, 1.35, 1.85, Z + 1.20, .10), (4.4, .95, 1.80, Z + 1.32, .10), (5.35, .62, 1.30, Z + 1.36, .10), (5.68, .25, .55, Z + 1.37, .08)])
    lo = Wing([(.12, .55, 1.50, Z - .52, .10), (3.6, .42, 1.45, Z - .38, .10), (4.5, .15, 1.00, Z - .34, .10), (4.78, -.15, .42, Z - .33, .08)]); up.both(h, 'paint'); lo.both(h, 'paint')
    biplane(h, up, lo, 3.7, (.15, -.50), (.95, .65, Z + .42)); rounds(h, up, hw, .02, 4.55, RWB(.52)); rounds(h, lo, hw, -.25, 3.9, None, RWB(.46), -2.9, Z + .14, RWB(.30))
    for s in (-1, 1):
        leg(h, 1.10, s * .95, .38, .15, (1.30, .36, Z - .48), (.10, .36, Z - .50))
        if name == 'Hart':
            for y in (1.9, 2.5): bomb(h, (.05, s * y, Z - .72), .11, 1.1)
    h.tube((1.10, -.9, .38), (1.10, .9, .38), .04, 'paint2', n=6)
    if name == 'Demon': body_bar(h, hw, -3.95, -3.32, Z + .10, Z + .27, 'star')
    fin(h, [(-4.0, Z + .40), (-4.5, Z + 1.10), (-4.85, Z + 1.28), (-5.35, Z + 1.20), (-5.65, Z + .80), (-5.65, Z + .1), (-5.4, Z - .08), (-4.5, Z + .2)], .10, 'paint'); tailplane(h, 1.85, -4.0, 1.35, 1.00, Z + .32, struts=-.36); tailskid(h, -4.95, Z, Z - .52)
    propeller(g, (3.25, 0, Z), 1.60, blades=2, spin=(.42, .20), chord=.25, mat='wood', hub='metal'); stands(h, 1.1, 12)
    g.place('seat_1', (-.8, 0, Z)); g.place('seat_2', (-2.0, 0, Z), (-1, 0, 0)); g.place('muzzle_mg', (-2.8, 0, Z + .90), (-1, 0, .3)); g.place('bomb', (.05, 2.2, Z - .6))
    return exact(g, L, 11.35).build('aircraft')


def fury():
    """Hawker Fury I, the fastest fighter of the RAF until 1937: length 8.15, span 9.14, height 3.10. The body of the Hart made smaller, one seat, the upper wing straight, the lower one shorter."""
    g = Model('Fury', silver()); h = g.part('hull'); Z = 1.68
    secs = [(-4.75, Z + .22, .05, .10, .13), (-3.5, Z + .17, .19, .26, .30), (-1.7, Z + .08, .36, .44, .46), (-.2, Z, .42, .48, .52), (.95, Z, .40, .44, .52)]; loft(h, secs, 'paint', 16, caps=(1, 0)); hw = half_width(secs + [(3.0, Z, .20, .20, .25)])
    loft(h, [(.95, Z, .40, .44, .52), (1.7, Z, .36, .40, .49), (2.45, Z, .28, .30, .40), (3.0, Z, .19, .19, .25)], 'metal', 16, caps=(0, 1))
    headrest(h, -1.10, Z + .40, .17, .20, 1.7); windscreen(h, -.35, Z + .46, .18, .26); exhausts(h, [1.2 + .20 * k for k in range(6)], .34, Z + .20)
    loft(h, [(-.35, Z - .50, .12, .08, .06), (.1, Z - .50, .25, .08, .32, 3), (.75, Z - .48, .25, .08, .34, 3)], 'paint2', 10); h.box(.751, .755, -.22, .22, Z - .78, Z - .52, 'soot')
    up = Wing([(.0, 1.05, 1.55, Z + .98, .10), (3.6, 1.00, 1.55, Z + 1.02, .10), (4.25, .78, 1.15, Z + 1.03, .10), (4.57, .35, .45, Z + 1.04, .08)]); lo = Wing([(.12, .35, 1.25, Z - .48, .10), (3.0, .28, 1.22, Z - .36, .10), (3.65, .05, .85, Z - .33, .10), (3.95, -.22, .34, Z - .32, .08)])
    up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, 2.85, (.05, -.45), (.80, .55, Z + .40)); rounds(h, up, hw, .18, 3.75, RWB(.48)); rounds(h, lo, hw, -.35, 3.15, None, RWB(.42), -2.45, Z + .12, RWB(.27))
    body_bar(h, hw, -3.45, -2.78, Z + .08, Z + .24, 'star'); body_bar(h, hw, -2.12, -1.05, Z + .02, Z + .18, 'star')      # red bars of No. 1 Squadron, as remembered
    for s in (-1, 1): leg(h, 1.00, s * .85, .35, .14, (1.15, .32, Z - .45), (.0, .32, Z - .46))
    h.tube((1.0, -.80, .35), (1.0, .80, .35), .04, 'paint2', n=6)
    fin(h, [(-3.65, Z + .36), (-4.1, Z + 1.0), (-4.45, Z + 1.18), (-4.9, Z + 1.10), (-5.15, Z + .72), (-5.15, Z + .08), (-4.9, Z - .08), (-4.1, Z + .15)], .09, 'paint'); tailplane(h, 1.55, -3.65, 1.20, .88, Z + .30, struts=-.33); tailskid(h, -4.45, Z, Z - .48)
    propeller(g, (3.05, 0, Z), 1.55, blades=2, spin=(.40, .19), chord=.24, mat='wood', hub='metal'); stands(h, 1.0, 12); g.place('muzzle_mg', (1.6, .2, Z + .42)); g.place('seat_1', (-.75, 0, Z))
    return exact(g, 8.15, 9.14).build('aircraft')


def gauntlet():
    """Gloster Gauntlet, the last British fighter with an open cockpit: length 8.05, span 9.99, height 3.12; two pairs of struts on each side."""
    g = Model('Gauntlet', silver()); h = g.part('hull'); Z = 1.68
    secs = [(-4.9, Z + .24, .05, .10, .14), (-3.7, Z + .18, .20, .32, .34), (-1.9, Z + .08, .38, .52, .52), (-.4, Z, .48, .56, .60), (1.0, Z, .54, .54, .56), (1.4, Z, .54, .54, .55)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    radial(h, 2.15, 0, Z, .60, .75, 'metal'); headrest(h, -1.30, Z + .48, .21, .26, 2.2); windscreen(h, -.45, Z + .54, .20, .28)
    up = Wing([(.0, 1.25, 1.70, Z + 1.10, .11), (4.1, 1.20, 1.68, Z + 1.20, .11), (4.72, .98, 1.20, Z + 1.22, .10), (4.99, .60, .45, Z + 1.23, .08)]); lo = Wing([(.12, .75, 1.60, Z - .52, .11), (4.0, .68, 1.58, Z - .38, .11), (4.62, .45, 1.12, Z - .35, .10), (4.88, .10, .42, Z - .34, .08)])
    up.both(h, 'paint'); lo.both(h, 'paint'); biplane(h, up, lo, 3.75, (.35, -.50), (.80, .70, Z + .45), cross=False, inner=1.95); rounds(h, up, hw, .40, 4.20, RWB(.52)); rounds(h, lo, hw, -.10, 4.10, None, RWB(.48), -2.65, Z + .14, RWB(.28))
    for i in range(6):                                                                                           # the blue and white squares of No. 19 Squadron, the first to have it
        for j in (0, 1): body_bar(h, hw, -2.18 + .19 * i, -1.99 + .19 * i, Z + .02 + .13 * j, Z + .15 + .13 * j, 'blue' if (i + j) % 2 else 'white')
    for s in (-1, 1): leg(h, .95, s * .90, .37, .15, (1.05, .34, Z - .50), (-.05, .36, Z - .52)); h.beam((.95, s * .82, .37), (.62, s * .30, Z - .56), .06, .035, 'paint2')
    fin(h, [(-3.8, Z + .42), (-4.25, Z + 1.0), (-4.6, Z + 1.22), (-5.05, Z + 1.18), (-5.35, Z + .82), (-5.35, Z + .1), (-5.1, Z - .10), (-4.3, Z + .1)], .10, 'paint'); tailplane(h, 1.60, -3.80, 1.30, .92, Z + .30, struts=-.38); tailwheel(h, -4.55, Z, Z - .52, .12)
    propeller(g, (2.22, 0, Z), 1.62, blades=2, spin=(.20, .11), chord=.26, mat='wood'); stands(h, .95, 13); g.place('muzzle_mg', (1.4, .4, Z)); g.place('seat_1', (-.8, 0, Z))
    return exact(g, 8.05, 9.99).build('aircraft')


def ms225():
    """Morane-Saulnier MS.225, a parasol of 1932: length 7.25, span 10.56, height 3.26. One slightly swept wing on two pairs of struts that stand on the body and the legs. Dark green with a forebody of bare metal, after a photograph of 1932 (L'Aerophile, on Commons)."""
    g = Model('MS225', coat(FRGREEN, tuple(v * 1.08 for v in FRGREEN))); h = g.part('hull'); Z = 1.62
    secs = [(-4.4, Z + .20, .05, .10, .12), (-3.2, Z + .15, .20, .28, .30), (-1.6, Z + .06, .40, .48, .50), (.10, Z, .505, .54, .56), (1.36, Z, .55, .55, .56)]; loft(h, secs[:4], 'paint', 16, caps=(1, 0)); loft(h, secs[3:], 'metal', 16, caps=(0, 1)); hw = half_width(secs)      # the forebody of bare metal
    radial(h, 1.85, 0, Z, .60, .55, 'metal', open_=True); headrest(h, -1.05, Z + .46, .20, .22, 1.8); windscreen(h, -.40, Z + .50, .19, .27)
    w = Wing([(.0, 1.00, 1.75, Z + .98, .13), (1.0, .98, 1.85, Z + .98, .13), (3.8, .62, 1.80, Z + 1.02, .13), (4.8, .30, 1.35, Z + 1.04, .11), (5.28, -.12, .55, Z + 1.05, .08)]); w.draw(h, 'paint'); rounds(h, w, hw, -.15, 4.15, FR(.56), FR(.56))
    for s in (-1, 1):
        with h.levels(3): h.beam((.35, s * .45, Z - .45), (.15, s * 2.6, Z + .95), .55, .12, 'paint2')
        for q, y in ((0, 2.55), (1, 2.60)): h.beam((.72 - .75 * q, s * .42, Z - .46), (.62 - .95 * q, s * y, w.top(.62 - .95 * q, y, -1)), .13, .045, 'paint2')        # the long pair
        h.beam((.45, s * 1.35, Z + .16), (.40, s * 1.05, w.top(.40, 1.05, -1)), .06, .03, 'paint2'); h.beam((.70, s * .32, Z + .44), (.55, s * .42, w.top(.55, .42, -1)), .07, .03, 'paint2'); h.beam((-.05, s * .32, Z + .46), (-.25, s * .42, w.top(-.25, .42, -1)), .07, .03, 'paint2')
        leg(h, 1.02, s * 1.0, .37, .14, (.95, .42, Z - .42), (.05, .42, Z - .45)); h.beam((1.0, s * .92, .40), (.80, s * 1.30, Z + .06), .07, .05, 'paint2')
        loft(h, [(-.42, .40, .02, .03, .03), (-.20, .42, .10, .20, .12), (.10, .44, .12, .33, .14), (.32, .43, .09, .20, .12), (.42, .42, .03, .05, .05)], 'paint', 10, Matrix.Translation((1.02, s * 1.0, 0)))      # covers over the wheels
    fin(h, [(-3.35, Z + .40), (-3.8, Z + .98), (-4.15, Z + 1.14), (-4.6, Z + 1.05), (-4.85, Z + .68), (-4.85, Z + .08), (-4.6, Z - .08), (-3.7, Z + .1)], .09, 'paint'); stripes(h, (-4.82, -4.62, -4.42, -4.22), Z + .15, Z + 1.0); tailplane(h, 1.65, -3.35, 1.25, .90, Z + .28, struts=-.34); tailskid(h, -4.2, Z, Z - .50)
    propeller(g, (1.92, 0, Z), 1.45, blades=2, spin=(.30, .16), chord=.25, hub='metal'); stands(h, .95, 13); g.place('muzzle_mg', (1.2, .25, Z + .40)); g.place('seat_1', (-.75, 0, Z))
    return exact(g, 7.25, 10.56).build('aircraft')


def potez25():
    """Potez 25 TOE, the maid of all work of the French army and the colonies: length 9.14, span 14.14, lower wing about 10; height 3.67. The radiator stands upright in the nose before the Lorraine engine, under a hood of bare metal; wing tips cut
    aslant, struts leaning outwards, a low round tail. Shape after two photographs from French Somaliland (IBCC Digital Archive, collection document 45411)."""
    g = Model('Potez25', coat(FRGREEN, FRSILVER, line=None)); h = g.part('hull'); Z = 1.92; e = 3.2
    secs = [(-5.6, Z + .22, .05, .14, .16, e), (-4.0, Z + .16, .24, .34, .34, e), (-2.0, Z + .08, .42, .50, .52, e), (-.2, Z + .02, .48, .58, .62, e), (1.15, Z, .47, .52, .60, e)]; loft(h, secs, 'paint', 16, caps=(1, 0)); hw = half_width(secs)
    loft(h, [(1.15, Z, .47, .50, .60, e), (1.9, Z - .03, .43, .40, .56, e), (2.55, Z - .08, .36, .32, .46, e), (2.80, Z - .10, .24, .22, .30, e)], 'metal', 14, caps=(0, 1))              # crankcase
    hood = [(.55, Z + .50, .24, .14, .20, 4), (1.10, Z + .48, .33, .38, .30, 4), (2.35, Z + .44, .33, .42, .34, 4), (2.42, Z + .44, .31, .40, .32, 4)]; loft(h, hood, 'metal', 12)
    h.box(2.405, 2.43, -.27, .27, Z + .16, Z + .80, 'soot')
    with h.levels(0): [h.box(2.42, 2.45, -.27, .27, Z + .17 + .075 * k, Z + .195 + .075 * k, 'steel') for k in range(9)]                                                         # the shutters of the radiator
    for s in (-1, 1):
        with h.levels(0, 1): [h.beam((1.30 + .17 * k + .05 * (k // 3), s * .32, Z + .66), (1.26 + .17 * k + .05 * (k // 3), s * .42, Z + .70), .07, .07, 'soot') for k in range(6)]
        h.box(1.30, 2.15, s * .40, s * .47, Z + .12, Z + .19, 'soot')
    for x in (-.15, -1.45): windscreen(h, x, Z + .58, .21, .25)
    h.lathe([(0, .43), (.08, .43)], 12, 'steel', at(-1.98, 0, Z + .56, ry=-90)); h.tube((-2.1, 0, Z + .74), (-2.9, 0, Z + 1.02), .024, 'steel', n=5); h.tube((-2.1, .09, Z + .74), (-2.9, .09, Z + 1.02), .024, 'steel', n=5)
    up = Wing([(.0, 1.45, 2.05, Z + 1.28, .11), (6.0, 1.40, 2.05, Z + 1.40, .11), (7.07, .20, .85, Z + 1.42, .08)]); lo = Wing([(.12, .55, 1.50, Z - .56, .11), (4.2, .45, 1.45, Z - .42, .11), (5.12, -.45, .55, Z - .39, .08)])
    up.both(h, 'paint'); lo.both(h, 'paint'); rounds(h, up, hw, .35, 5.35, FR(.62)); rounds(h, lo, hw, -.30, 3.95, FR(.46))
    for s in (-1, 1):
        with h.levels(3): h.beam((-.20, s * 3.2, Z - .42), (.45, s * 4.7, Z + 1.32), .55, .15, 'paint2')
        for q in (0, 1): h.beam((.15 - .75 * q, s * 3.2, Z - .42), (1.00 - .95 * q, s * 4.75, Z + 1.32), .13, .045, 'paint2')
        for q in (0, 1): h.beam((1.0 - .95 * q, s * .32, Z + .46), (1.05 - .95 * q, s * .85, Z + 1.22), .08, .035, 'paint2')
        h.tube((.9, s * .35, Z - .5), (1.0, s * 4.7, Z + 1.30), .008, 'wire', n=3); h.tube((-.1, s * 3.2, Z - .40), (.9, s * .8, Z + 1.22), .008, 'wire', n=3)
        leg(h, 1.10, s * 1.05, .45, .18, (1.40, .36, Z - .56), (.45, .38, Z - .60)); h.beam((1.10, s * .95, .47), (1.05, 0, Z - 1.18), .06, .05, 'paint2'); h.beam((1.05, 0, Z - 1.18), (1.05, s * .22, Z - .58), .05, .04, 'paint2')
    fin(h, [(-4.15, Z + .42), (-4.45, Z + .82), (-4.85, Z + 1.04), (-5.35, Z + 1.10), (-5.80, Z + .96), (-6.0, Z + .62), (-6.0, Z - .14), (-5.75, Z - .30), (-5.45, Z - .24), (-5.3, Z + .1)], .10, 'paint'); stripes(h, (-5.98, -5.76, -5.54, -5.32), Z - .10, Z + .92); tailplane(h, 2.1, -4.0, 1.55, 1.20, Z + .34, struts=-.42); tailskid(h, -5.25, Z, Z - .52)
    propeller(g, (2.90, 0, Z - .06), 1.52, blades=2, spin=None, chord=.28, mat='wood'); stands(h, 1.1, 12); g.place('seat_1', (-.55, 0, Z)); g.place('seat_2', (-1.95, 0, Z), (-1, 0, 0)); g.place('muzzle_mg', (-2.9, 0, Z + 1.02), (-1, 0, .3)); g.place('bomb', (-.1, 2.2, Z - .65))
    return exact(g, 9.14, 14.14).build('aircraft')


def bloch200():
    """Bloch MB.200 BN4, the night bomber of 1934 that looked old when it was new: length 16.00, span 22.45, height 3.90. A crate with a thick wing on its shoulders, an upright nose with a glass drum on it, a box with windows below,
    wheels in large drops on tubes. Shape after two photographs of Dassault Aviation (dassault-aviation.com, MB 200)."""
    g = Model('Bloch200', coat(FRNIGHT, tuple(v * .92 for v in FRNIGHT))); h = g.part('hull'); Z = 2.10; e = 7
    secs = [(-8.7, Z + .50, .08, .24, .26, e), (-6.6, Z + .38, .34, .50, .62, e), (-3.2, Z + .14, .62, .80, .92, e), (.4, Z, .70, .94, .98, e), (3.6, Z, .70, .94, .98, e), (4.5, Z - .03, .70, .66, .95, e), (5.9, Z - .05, .62, .58, .86, e)]; loft(h, secs, 'paint', 16); hw = half_width(secs)
    N = 5.88                                                                                                     # the nose: half a drum, the glass drum of the gunner on it
    h.lathe([(0, .56), (.10, .62), (1.44, .62), (1.50, .57)], 14, 'paint', at(N, 0, Z - .92, ry=-90)); h.lathe([(0, .53), (.52, .53), (.70, .44), (.78, .22), (.79, 0)], 12, 'canopy', at(N, 0, Z + .56, ry=-90))
    with h.levels(0):
        for k in range(8): a = tau * (k + .5) / 8; h.sweep([(N + q * cos(a), q * sin(a), Z + .56 + z) for q, z in ((.54, 0), (.54, .52), (.45, .71), (.23, .79))], .020, 'paint', 4)
        for z in (.02, .27, .52): h.ring((N, 0, Z + .56 + z), (0, 0, 1), .535, .018, 'paint', 12, 4)
    h.tube((N + .3, 0, Z + .86), (N + 1.25, 0, Z + .90), .024, 'steel', n=5)
    for s in (-1, 1):
        for x, w_ in ((5.25, .20), (4.72, .20), (4.05, .24), (-.55, .20), (-1.5, .16)): h.box(x - w_, x + w_, s * .690, s * .712, Z + .02, Z + .36, 'canopy')
        h.box(N + .18, N + .40, s * .44, s * .60, Z - .55, Z - .25, 'canopy')
    can = [(2.55, Z + .93, .40, .05, .1, 4), (2.9, Z + .93, .56, .40, .1, 4), (4.0, Z + .88, .56, .40, .1, 4), (4.55, Z + .74, .44, .08, .1, 4)]; loft(h, can, 'canopy', 10, smooth=False); hoops(h, can, (2.9, 3.45, 4.0), .022); rails(h, can, 4, .018)
    turret(h, -2.7, Z + .90, .46, .44)
    h.prism([(-3.05, Z - .80), (-1.05, Z - .95), (-1.35, Z - 1.52), (-2.60, Z - 1.52)], -.44, .44, 'paint'); h.tube((-2.7, 0, Z - 1.25), (-3.6, 0, Z - 1.35), .024, 'steel', n=5)
    for s in (-1, 1): h.box(-2.45, -1.55, s * .435, s * .452, Z - 1.42, Z - 1.10, 'canopy')
    w = Wing([(.0, 2.75, 4.30, Z + .74, .19), (3.4, 2.50, 3.95, Z + .84, .18), (8.0, 1.55, 2.75, Z + 1.00, .15), (10.4, .95, 1.90, Z + 1.08, .12), (11.22, .20, .80, Z + 1.11, .09)]); w.draw(h, 'paint'); rounds(h, w, hw, .05, 9.0, FR(.72), FR(.72), -4.3, Z + .20, FR(.42))
    for s in (-1, 1):
        nacelle(g, h, s, s * 2.95, 4.15, Z + .62, .70, .85, 4.2, 1.65, spin=(.22, .14), depth=1.1); T = Matrix.Translation((1.95, s * 2.55, 0)); H = (1.95, s * 2.55, .72)
        loft(h, [(-1.45, .74, .04, .06, .06), (-.75, .74, .16, .26, .28), (-.05, .74, .23, .46, .50), (.42, .74, .20, .40, .44), (.66, .74, .05, .10, .12)], 'paint', 12, T); wheel_of(h, (1.98, s * 2.55, .56), .56, .30)
        h.beam(H, (2.15, s * 2.90, Z + .30), .17, .09, 'paint2'); h.beam(H, (.75, s * 2.80, Z + .55), .13, .07, 'paint2'); h.beam(H, (2.4, s * .60, Z - .90), .13, .07, 'paint2'); h.beam(H, (1.0, s * .60, Z - .92), .11, .06, 'paint2')
        with h.levels(3): h.box(.75, 2.5, s * 2.30, s * 2.80, .10, 1.2, 'paint'); h.beam(H, (2.15, s * 2.90, Z + .40), .40, .20, 'paint2')
        h.beam((-7.0, s * .28, Z + .15), (-7.4, s * 1.9, Z + .74), .09, .035, 'paint2')
    fin(h, [(-6.5, Z + .80), (-8.35, Z + 2.45), (-9.05, Z + 2.50), (-9.45, Z + 2.20), (-9.45, Z + .30), (-9.0, Z + .15), (-7.2, Z + .5)], .16, 'paint'); stripes(h, (-9.42, -9.16, -8.90, -8.64), Z + .45, Z + 2.30, t=.085); tailplane(h, 3.3, -6.9, 2.1, 1.55, Z + .78); tailwheel(h, -8.2, Z + .1, Z - .62, .22)
    stands(h, 1.95, 8); g.place('seat_1', (3.5, .28, Z + .3)); g.place('muzzle_mg', (N + 1.25, 0, Z + .9)); g.place('muzzle_mg_2', (-3.8, 0, Z + 1.15), (-1, 0, .2)); g.place('bomb', (.6, 0, Z - 1.05))
    return exact(g, 16.00, 22.45).build('aircraft')


ALL = dict(bloch200=bloch200, potez25=potez25, ms225=ms225, hart=hart, audax=lambda: hart('Audax', 9.02), demon=lambda: hart('Demon', 9.02), fury=fury, gauntlet=gauntlet)
if __name__ == '__main__':
    for n in [a for a in sys.argv if a in ALL] or ALL: run(ALL[n], kind='aircraft')
