"""French soft-skinned vehicles: Laffly S 15 T tractor (6 x 6), Citroën 23 lorry, Citroën-Kégresse P 17 half-track, the light tractor of guns and the staff car of the field.
Run: tools/assets/blender tools/assets/allies/trucks_fr.py [Citroen23|P17]

Laffly S 15: length 4.64, width 1.85, height 2.15 with the hood; two little wheels under the bow      en.wikipedia (Laffly S15),
  shape after photographs of the S 15 R and V 15 T at Saumur (landmarkscout.com)
Citroën 23: 5.08 x 1.96, wheelbase 3.38 (1935 to 1940)                   en.wikipedia (Citroën U23); shape after its photograph of a
  U 23 with the old grille; height of the canvas and the drop-side body are guesses of +-10 cm
P 17: 4.38 x 1.69 x 2.09                                                 truck-encyclopedia.com; places measured on the five-view drawing
  shown there, +-3 cm
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from wheeled import *; from french import GREEN, BROWN, OCHRE, tricolour; import mats, sheet

FRENCH = (.36, .385, .275)          # the plain dark green most lorries kept


def screen(m, x, w, z0, z1, lean=.06):
    """an open car's windscreen in its frame"""
    for a, b in (((x, -w, z0), (x - lean, -w, z1)), ((x, w, z0), (x - lean, w, z1)), ((x - lean, -w, z1), (x - lean, w, z1)), ((x, 0, z0), (x - lean, 0, z1))):
        with m.fine(): m.tube([a, b], .016, 4)
    with m.of('glass'), m.core(2):
        for s in (1, -1): y0, y1 = sorted((s * .02, s * (w - .02))); m.poly([(x + .002, y0, z0 + .02), (x + .002, y1, z0 + .02), (x - lean + .002, y1, z1 - .02), (x - lean + .002, y0, z1 - .02)]); m.poly([(x - .002, y1, z0 + .02), (x - .002, y0, z0 + .02), (x - lean - .002, y0, z1 - .02), (x - lean - .002, y1, z1 - .02)])


def seat(m, x, y, z, w=.42, back=.42, mat='leather'):
    with m.of(mat): m.box(x - .22, x + .22, y - w / 2, y + w / 2, z, z + .12, False, .02); m.hexa([(x - .30, y - w / 2, z), (x - .20, y - w / 2, z), (x - .20, y + w / 2, z), (x - .30, y + w / 2, z)], [(x - .40, y - w / 2, z + back), (x - .32, y - w / 2, z + back), (x - .32, y + w / 2, z + back), (x - .40, y + w / 2, z + back)], False)


def hood_down(m, x, w, z):
    """a folded canvas hood on its irons"""
    with m.at((x, 0, z)), m.of('canvas'), m.core(2): m.lathe([(.05, -w), (.10, -w + .05), (.115, -.2), (.105, .2), (.10, w - .05), (.05, w)], 7, 'y')


def laffly(M):
    m = M.part('hull'); R = .46; XF, X1, X2 = 1.28, -.62, -1.52
    chassis(m, -2.05, 1.95, .68, [(XF, R + .04), (X1, R + .04), (X2, R + .04)], 1.3)
    bonnet(m, 1.70, .62, .36, .50, .74, 1.34, 1.42, louvres=11, round_=.06)
    with m.core(2):                                                      # scuttle and the open body
        a = m.add([(.62, y, z) for y, z in ((.50, .74), (.50, 1.33), (.38, 1.42), (-.38, 1.42), (-.50, 1.33), (-.50, .74))]); b = m.add([(.36, y, z) for y, z in ((.74, .70), (.74, 1.38), (.60, 1.50), (-.60, 1.50), (-.74, 1.38), (-.74, .70))])
        for i in range(5): m.face([b[i], b[i + 1], a[i + 1], a[i]])
        for s in (1, -1):
            o = [(.36, .70), (-2.18, .70), (-2.18, 1.28), (-.50, 1.28), (-.42, 1.02), (.18, 1.02), (.24, 1.38), (.36, 1.38)]
            m.poly([(x, s * .76, z) for x, z in o], flip=s < 0); m.poly([(x, s * .735, z) for x, z in o], flip=s > 0)
            for (x0, z0), (x1, z1) in zip(o[2:], o[3:] + o[:1]): m.poly([(x0, s * .76, z0), (x0, s * .735, z0), (x1, s * .735, z1), (x1, s * .76, z1)], flip=s < 0)
        m.box(-2.20, .36, -.75, .75, .66, .72); m.box(-2.20, -2.16, -.75, .75, .72, 1.28)
        m.box(-1.02, -.98, -.735, .735, .72, 1.28, False)
    with m.last(): m.box(-2.20, .36, -.76, .76, .70, 1.28, False); m.box(.20, .40, -.70, .70, 1.28, 1.48, False); m.box(.38, .41, -.70, .70, 1.48, 1.98, False)
    with m.of('dark'), m.at((.358, 0, 0)): m.poly([(0, -.74, .70), (0, -.74, 1.38), (0, -.60, 1.50), (0, .60, 1.50), (0, .74, 1.38), (0, .74, .70)])
    m.mark('body')
    screen(m, .42, .70, 1.49, 1.98)
    for y in (.38, -.38): seat(m, -.12, y, .86); seat(m, -.72, y, .90)
    with m.at((.10, .38, 1.28), ry=-55), m.of('black'), m.fine(): m.lathe([(.17, -.01), (.185, .0), (.17, .012), (.155, .0), (.17, -.01)], 12, caps=False); m.tube([(0, 0, 0), (0, 0, -.35)], .015, 4)
    with m.at((-1.36, 0, .72)): m.box(-.30, .30, -.72, .72, 0, .54, False)
    with m.at((-1.36, 0, 1.26)):
        for y in (.36, -.36): m.panel(-.27, .27, y - .33, y + .33, .015); m.handle(0, y)
    crates(m, -1.94, 0, .72, [(0, .36, .34, .60, .42, 0), (0, -.34, .34, .58, .34, 2)]); tarp(m, -1.90, 0, 1.3, .09, 'y', z=1.16)
    hood_down(m, -1.02, .74, 1.36)
    with m.both():
        with m.core(2): m.box(XF - .52, XF + .30, .42, .92, .975, .995); m.box(X2 - .62, X1 + .52, .74, .93, .94, .96)
        m.hexa([(XF - .72, .50, .85), (XF - .72, .92, .85), (XF - .70, .92, .85), (XF - .70, .50, .85)][::-1], [(XF - .53, .50, .995), (XF - .53, .92, .995), (XF - .50, .92, .98), (XF - .50, .50, .98)][::-1])
        with m.at((1.86, 0, .42)):                                      # little wheels that keep the bow out of ditches
            m.cyl(.03, .20, .60, 6, 'y')
    headlamp(m, 1.66, .56, 1.10, .11, (1.56, .44, 1.0)); headlamp(m, 1.66, -.56, 1.10, .11, (1.56, -.44, 1.0))
    m.box(1.93, 2.0, -.42, .42, .60, .76)
    with m.frame((2.005, 0, .68), (0, 0, 1), (1, 0, 0)), m.of('white'), m.drawn(): m.poly([(x, y, .004) for x, y in ((-.05, -.24), (.05, -.24), (.05, .24), (-.05, .24))])
    with m.at((-2.12, 0, .66)): hook(m, 1.2)
    rope(m, [(-2.22, .4, .95), (-2.24, .0, .84), (-2.22, -.4, .95)], .015, mat='canvas')
    m.mark('fittings')
    wheels(M, lambda q: tyre(q, R, .20, .52, 16, disc='deep'), [(1, XF, R), (2, X1, R), (3, X2, R)], .80)
    wheels(M, lambda q: tyre(q, .19, .11, .5, 12, bolts=0, tread=False), [(4, 1.86, .42)], .52, 'spare')
    M.place('hitch', (-2.25, 0, .68), turn=math.pi); M.place('seat_driver', (-.10, .38, .98)); M.place('seat_2', (-.10, -.38, .98)); M.place('seat_3', (-.70, .38, 1.02)); M.place('seat_4', (-.70, -.38, 1.02)); M.place('smoke', (1.2, 0, 1.45)); M.place('exhaust', (-2.1, -.5, .55), turn=math.pi)


def citroen(M, up=True):
    """the tall leaning grille with its two chevrons, round mudguards, a small round cab, a drop-side body with canvas"""
    m = M.part('hull'); R = .43; XF, XR = 1.88, -1.50
    chassis(m, -2.42, 2.34, .66, [(XF, R), (XR, R)], 1.4)
    full = lambda h: h + [(-y, z) for y, z in h[-2::-1]]
    a = full([(.12, .58), (.24, .72), (.295, .98), (.275, 1.20), (.17, 1.31), (0, 1.345)]); b = full([(.50, .66), (.58, .84), (.61, 1.06), (.58, 1.29), (.36, 1.43), (0, 1.465)])
    lean = lambda z: 2.40 - (z - .58) * .25                             # the grille leans back
    with m.core(2):
        A = m.add([(lean(z), y, z) for y, z in a]); B = m.add([(1.10, y, z) for y, z in b])
        for i in range(len(a) - 1): m.face([B[i], B[i + 1], A[i + 1], A[i]], True)
        m.face(A)
    with m.of('steel'): m.poly([(lean(.95 + (z - .95) * .93) + .006, y * .88, .95 + (z - .95) * .93) for y, z in a])
    with m.drawn(), m.of('dark'):
        for i in range(-6, 7):
            y = i * .038; z0, z1 = .64 + abs(y) * .75, 1.28 - abs(y) * .35; m.poly([(lean(z0) + .012, y - .009, z0), (lean(z0) + .012, y + .009, z0), (lean(z1) + .012, y + .009, z1), (lean(z1) + .012, y - .009, z1)])
    with m.drawn(), m.of('paint'):
        for z in (.86, 1.00):                                           # the two chevrons
            for s in (1, -1): p = [(0, z + .16), (s * .24, z - .04), (s * .24, z - .08), (0, z + .11)]; m.poly([(lean(q) + .018, y, q) for y, q in p], flip=s > 0)
    with m.drawn():
        for s in (1, -1):
            for i in range(15):
                x = 2.0 - .045 * i; t = (2.24 - x) / 1.14; y = s * (.287 + (.60 - .287) * t + .004)
                with m.of('dark'): m.poly([(x, y, 1.02 + .05 * t), (x - .016, y, 1.02 + .05 * t), (x - .016, y, 1.18 + .06 * t), (x, y, 1.18 + .06 * t)], flip=s < 0)
    with m.last(): m.hexa([(2.36, -.27, .62), (2.36, .27, .62), (1.10, .58, .62), (1.10, -.58, .62)], [(2.22, -.22, 1.31), (2.22, .22, 1.31), (1.10, .46, 1.44), (1.10, -.46, 1.44)], False)
    m.mark('bonnet')
    cab(m, 1.12, .20, .74, .70, 1.44, 1.94, lean=.12, screen=1); m.poly([(1.12, y, z) for y, z in ((-.74, .70), (.74, .70), (.74, 1.16), (-.74, 1.16))])
    bed(m, -2.54, .10, .97, 1.02, .46, 3); tilt(m, -2.54, .10, .95, 1.48, 2.36, back=False) if up else open_bed(m, -2.54, .10, .97, 1.02, .46)
    with m.both():
        arch(m, XF, R + .02, R + .11, .36, .93, 12, 148, 8, .11, [(XF - .60, .56), (XF - .78, .50)]); m.box(.24, XF - .78, .62, .92, .47, .50)
        with m.of('wood'), m.fine(): m.box(.28, XF - .84, .66, .90, .50, .512)
        m.box(XR - .62, XR - .59, .56, .92, .50, .92)
    headlamp(m, 2.20, .47, 1.04, .12, (2.10, .36, .92)); headlamp(m, 2.20, -.47, 1.04, .12, (2.10, -.36, .92))
    m.box(2.50, 2.54, -.88, .88, .50, .61)
    for y in (.36, -.36): m.box(2.32, 2.50, y - .03, y + .03, .52, .60)
    with m.frame((2.542, .58, .555), (0, 1, 0), (1, 0, 0)), m.of('white'), m.drawn(): m.poly([(x, y, .004) for x, y in ((-.22, -.05), (.22, -.05), (.22, .05), (-.22, .05))])
    if up: crates(m, -1.0, 0, 1.02, [(0, .3, .8, .6, .5, 0), (-.9, -.2, .7, .6, .45, 4)])
    with m.at((-2.35, 0, .66)): hook(m, 1.1)
    for s in (1, -1): m.box(-.62, -.05, *sorted((s * .58, s * .90)), .56, .84)
    pipe(m, [(.4, -.30, .52), (-2.2, -.34, .52)], .03, 6)
    m.mark('body')
    wheels(M, lambda q: tyre(q, R, .165, .60, 16, disc='dish'), [(1, XF, R)], .70); wheels(M, lambda q: tyre(q, R, .165, .60, 16, dual=True, disc='deep'), [(2, XR, R)], .68)
    M.place('hitch', (-2.45, 0, .66), turn=math.pi); M.place('seat_driver', (.60, .34, 1.05)); M.place('smoke', (1.7, 0, 1.4)); M.place('exhaust', (-2.2, -.34, .52), turn=math.pi)


def p17(M):
    """bonnet, open front seats, a boxed body with a canvas hood behind, rubber tracks on Kégresse's rocking bogie"""
    m = M.part('hull'); R = .42; XF = 1.60
    chassis(m, -2.0, 1.86, .60, [(XF, R)], 1.3)
    bonnet(m, 1.86, .80, .31, .48, .72, 1.17, 1.28, louvres=14, round_=.10)
    with m.core(2):                                                      # the front body widens from the scuttle to the box behind the seats
        P = [(.80, .48, 1.28), (.54, .56, 1.32), (.26, .67, 1.26), (-.20, .80, 1.26), (-.34, .84, 1.26)]
        for (x0, w0, z0), (x1, w1, z1) in zip(P, P[1:]):
            for s in (1, -1): m.poly([(x0, s * w0, .62), (x1, s * w1, .62), (x1, s * w1, z1), (x0, s * w0, z0)], flip=s < 0); m.poly([(x0, s * (w0 - .025), .66), (x1, s * (w1 - .025), .66), (x1, s * (w1 - .025), z1), (x0, s * (w0 - .025), z0)], flip=s > 0) if x0 < .7 else None; m.poly([(x0, s * w0, z0), (x1, s * w1, z1), (x1, s * (w1 - .03), z1), (x0, s * (w0 - .03), z0)], flip=s < 0) if x0 < .7 else None
        m.poly([(.80, -.48, .62), (.80, .48, .62), (.80, .48, 1.28), (.80, -.48, 1.28)])
        m.quad((.80, -.48, 1.28), (.80, .48, 1.28), (.54, .56, 1.32), (.54, -.56, 1.32)); m.quad((.54, -.54, .66), (.54, .54, .66), (-.34, .82, .66), (-.34, -.82, .66))
        m.box(-2.02, -.34, -.86, .86, .87, 1.46)
    with m.last(): m.box(-2.02, -.34, -.87, .87, .86, 1.46, False); m.hexa([(-.34, -.82, .45), (.80, -.50, .45), (.80, .50, .45), (-.34, .82, .45)], [(-.34, -.82, 1.28), (.80, -.48, 1.30), (.80, .48, 1.30), (-.34, .82, 1.28)], False)
    with m.of('dark'), m.at((.535, 0, 0)): m.poly([(0, .54, .70), (0, -.54, .70), (0, -.54, 1.31), (0, .54, 1.31)])
    m.box(-2.03, -.33, -.875, .875, .86, .93)
    for s in (1, -1):
        for x in (-.92, -1.46): m.box(x - .02, x + .02, *sorted((s * .86, s * .872)), .93, 1.46)
        with m.frame((-1.36, s * .861, 1.23), (1, 0, 0), (0, s, 0)): m.disc(.06, .012, 10); m.handle(0, 0, .09, .03)
        with m.frame((-.80, s * .861, 1.2), (1, 0, 0), (0, s, 0)): m.handle(0, 0, .10, .035, 90)
        with m.frame((.10, s * .735, 1.0), (1, 0, -.0), (.28, s, 0)): m.panel(-.22, .20, -.26, .24, .012)
    m.mark('body')
    tilt(m, -2.02, -.36, .86, 1.45, 2.04, hoops=4, arch_h=.16)
    with m.of('glass'):                                                  # two little windows behind
        for y in (.36, -.36): m.poly([(-2.026, y + .24, 1.66), (-2.026, y - .24, 1.66), (-2.026, y - .24, 1.82), (-2.026, y + .24, 1.82)])
    screen(m, .54, .50, 1.32, 1.78, .0)
    for y in (.36, -.36): seat(m, -.02, y, .88, .44, .55)
    with m.at((.32, .27, 1.38), ry=-52), m.of('black'), m.fine(): m.lathe([(.17, -.01), (.185, .0), (.17, .012), (.155, .0), (.17, -.01)], 12, caps=False); m.tube([(0, 0, 0), (0, 0, -.35)], .015, 4)
    m.mark('hood')
    with m.both():
        arch(m, XF, R + .01, R + .15, .52, .87, 10, 140, 7, .05, [(.98, .52), (.84, .40), (.60, .385)]); m.box(.02, .62, .50, .86, .365, .385)
        line = [(.04, .39), (-.02, .60), (-.14, .78), (-.36, .865)]
        for (x0, z0), (x1, z1) in zip(line, line[1:]): m.quad((x1, .50, z1), (x0, .50, z0), (x0, .87, z0), (x1, .87, z1)); m.quad((x0, .50, z0 - .01), (x1, .50, z1 - .01), (x1, .87, z1 - .01), (x0, .87, z0 - .01))
        line = [(-2.02, .865), (-2.10, .74), (-2.16, .42)]
        for (x0, z0), (x1, z1) in zip(line, line[1:]): m.quad((x1, .52, z1), (x0, .52, z0), (x0, .87, z0), (x1, .87, z1)); m.quad((x0 + .004, .52, z0), (x1 + .004, .52, z1), (x1 + .004, .87, z1), (x0 + .004, .87, z0))
    headlamp(m, 1.90, .46, .94, .115, (1.80, .40, .84)); headlamp(m, 1.90, -.46, .94, .115, (1.80, -.40, .84))
    with m.at((2.08, 0, .48)), m.of('steel'), m.core(2): m.lathe([(.17, -.33), (.20, -.31), (.20, .31), (.17, .33)], 12, 'y')      # drum that climbs out of ditches
    for y in (.36, -.36): m.box(1.80, 2.12, y - .02, y + .02, .46, .58)
    with m.at((.42, .765, .88)):                                         # spare wheel on the left
        m.box(-.05, .05, -.20, -.05, -.05, .05); tyre(m, R, .14, .62, 14, disc='dish', tread=False)
    with m.at((-2.06, 0, .60)): hook(m, 1.1)
    m.box(-2.05, -1.95, -.42, .42, .50, .665)
    with m.both():
        m.prism([(-1.92, .33), (-1.05, .36), (-.60, .47), (-.60, .54), (-1.05, .53), (-1.92, .43)], .835, .855, (False, True))
        for x in (-.875, -1.325): m.prism([(x - .19, .15), (x + .19, .15), (x + .19, .21), (x + .05, .27), (x - .05, .27), (x - .19, .21)], .84, .86, (False, True))
        m.prism([(-.90, .24), (-1.30, .24), (-1.16, .44), (-1.06, .44)], .82, .845, (False, True))
    m.mark('fittings')
    W = [-.73, -1.02, -1.18, -1.47]
    path = belt([(-1.79, .385, .27), (-1.12, .60, .07), (-.37, .43, .31)] + [(x, .165, .125) for x in W])
    tracks(M, path, .69, .27, .085, thick=.035)
    wheels(M, lambda q: tyre(q, R, .15, .62, 16, disc='dish'), [(1, XF, R)], .72)
    wheels(M, lambda q: road_wheel(q, .10, .24, .025, dish=.012, hub=.4, hub_out=.015, n=9), [(i + 2, x, .16) for i, x in enumerate(W)], .69)
    wheels(M, lambda q: idler_or_sprocket(q, .295, .20, .035, .075, .04, 8, 16, spoke=(.045, .035)), [(6, -.37, .43)], .69); wheels(M, lambda q: idler_or_sprocket(q, .255, .20, .03, .05, .03, 5, 14, plate=True), [(7, -1.79, .385)], .69)
    M.place('hitch', (-2.14, 0, .60), turn=math.pi); M.place('seat_driver', (0, .36, 1.0)); M.place('seat_2', (0, -.36, 1.0)); M.place('smoke', (1.3, 0, 1.28)); M.place('exhaust', (-2.05, -.4, .5), turn=math.pi)


def make(kind='LafflyS15'):
    kind, _, opened = kind.partition('.'); kind = kind if kind in ('Citroen23', 'P17') else 'LafflyS15'      # Citroen23.1: the canvas down
    M = Model(kind + ('.1' if opened else ''), mats.common({'paint': mats.camo([FRENCH, BROWN], seed=51.0, size=1.1, share=[.38], wear=.35, dust=.55, mud_top=.8) if kind != 'Citroen23' else mats.paint(FRENCH, wear=.35, dust=.6, mud_top=.8)}))
    {'LafflyS15': laffly, 'Citroen23': citroen, 'P17': p17}[kind](M, *([False] if opened else []))
    M.most = {('hull', 1): 1500, ('hull', 2): 420 if kind != 'P17' else 330, ('hull', 3): 74}
    if kind == 'LafflyS15': M.most.update({('hull', 2): 400, ('wheel', 3): 4})
    if kind == 'P17': M.free = ('wheel_l1',)
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 5.0)
