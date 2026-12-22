"""French soft-skinned vehicles: Laffly S 15 T tractor (6 x 6), Citroën 23 lorry, Citroën-Kégresse P 19 half-track of the dragoons.
Run: tools/assets/blender tools/assets/allies/trucks_fr.py [Citroen23|P19]

Laffly S 15: length 4.64, width 1.85, height 2.15 with the hood; two little wheels under the bow      en.wikipedia (Laffly S15),
  shape after photographs of the S 15 R and V 15 T at Saumur (landmarkscout.com)
Citroën 23: 5.40 x 2.00 x 2.30, wheelbase 3.40, 1.5 to 2 t; P 19: 4.95 x 1.80 x 2.20                       both from memory: guesses of +-10 cm,
  to be checked against a source before anybody relies on them
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from wheeled import *; from french import GREEN, BROWN, OCHRE, tricolour; import mats, sheet

FRENCH = (.36, .385, .275)          # the plain dark green most lorries kept


def screen(m, x, w, z0, z1, lean=.06):
    """an open car's windscreen in its frame"""
    for a, b in (((x, -w, z0), (x - lean, -w, z1)), ((x, w, z0), (x - lean, w, z1)), ((x - lean, -w, z1), (x - lean, w, z1)), ((x, 0, z0), (x - lean, 0, z1))):
        with m.fine(): m.tube([a, b], .016, 4)
    with m.of('glass'):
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
    with m.of('dark'), m.at((.35, 0, 0)): m.poly([(0, -.70, .74), (0, -.70, 1.36), (0, -.58, 1.48), (0, .58, 1.48), (0, .70, 1.36), (0, .70, .74)])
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


def citroen(M):
    m = M.part('hull'); R = .43; XF, XR = 1.86, -1.54
    chassis(m, -2.55, 2.45, .66, [(XF, R), (XR, R)], 1.4)
    bonnet(m, 2.22, 1.26, .31, .52, .66, 1.30, 1.38, louvres=9, round_=.10)
    cab(m, 1.26, .30, .70, .72, 1.40, 1.98); bed(m, -2.70, .20, .99, 1.02, .46, 3)
    with m.both():
        yo = .94; arch(m, XF, R + .03, R + .10, .58, yo, 4, 150, 7, .06, [(XF - .66, .56)]); m.box(.28, XF - .72, .68, yo, .48, .52)
        m.box(XR - .62, XR - .59, .56, .94, .50, .92)
    headlamp(m, 2.28, .46, 1.04, .10); headlamp(m, 2.28, -.46, 1.04, .10)
    with m.core(1): m.tube([(2.44, -.82, .58), (2.58, -.5, .58), (2.58, .5, .58), (2.44, .82, .58)], .035, 5)
    m.box(2.40, 2.56, .30, .36, .56, .62); m.box(2.40, 2.56, -.36, -.30, .56, .62)
    tilt(m, -2.70, .20, .97, 1.48, 2.42, back=False)
    crates(m, -1.0, 0, 1.02, [(0, .3, .8, .6, .5, 0), (-.9, -.2, .7, .6, .45, 4)])
    with m.at((-2.35, 0, .66)): hook(m, 1.1)
    m.box(.35, .95, .58, .88, .56, .80); m.box(.35, .95, -.88, -.58, .56, .80)
    pipe(m, [(.4, -.30, .52), (-2.2, -.34, .52)], .03, 6)
    wheels(M, lambda q: tyre(q, R, .165, .58, 16, disc='dish'), [(1, XF, R)], .72); wheels(M, lambda q: tyre(q, R, .165, .58, 16, dual=True, disc='deep'), [(2, XR, R)], .70)
    M.place('hitch', (-2.45, 0, .66), turn=math.pi); M.place('seat_driver', (.75, .34, 1.05)); M.place('smoke', (1.7, 0, 1.4)); M.place('exhaust', (-2.2, -.34, .52), turn=math.pi)


def p19(M):
    """bonnet, open body for the section on benches, rubber tracks on a rocking bogie"""
    m = M.part('hull'); R = .40; XF = 1.62
    chassis(m, -2.20, 2.05, .66, [(XF, R)], 1.3)
    bonnet(m, 1.98, .98, .29, .48, .68, 1.24, 1.34, louvres=9, round_=.09)
    with m.core(2):
        a = m.add([(.98, y, z) for y, z in ((.48, .68), (.48, 1.24), (.38, 1.34), (-.38, 1.34), (-.48, 1.24), (-.48, .68))]); b = m.add([(.72, y, z) for y, z in ((.74, .70), (.74, 1.32), (.60, 1.42), (-.60, 1.42), (-.74, 1.32), (-.74, .70))])
        for i in range(5): m.face([b[i], b[i + 1], a[i + 1], a[i]])
        for s in (1, -1):
            o = [(.72, .72), (-2.40, .72), (-2.40, 1.34), (-.35, 1.34), (-.28, 1.05), (.50, 1.05), (.58, 1.32), (.72, 1.32)]
            m.poly([(x, s * .82, z) for x, z in o], flip=s < 0); m.poly([(x, s * .795, z) for x, z in o], flip=s > 0)
            for (x0, z0), (x1, z1) in zip(o[2:], o[3:] + o[:1]): m.poly([(x0, s * .82, z0), (x0, s * .795, z0), (x1, s * .795, z1), (x1, s * .82, z1)], flip=s < 0)
        m.box(-2.42, .72, -.81, .81, .70, .76); m.box(-2.42, -2.38, -.81, .81, .76, 1.34)
    with m.of('dark'), m.at((.71, 0, 0)): m.poly([(0, -.70, .76), (0, -.70, 1.30), (0, -.58, 1.40), (0, .58, 1.40), (0, .70, 1.30), (0, .70, .76)])
    m.mark('body'); screen(m, .78, .70, 1.41, 1.86)
    for y in (.38, -.38): seat(m, .20, y, .90)
    with m.at((.46, .38, 1.26), ry=-55), m.of('black'), m.fine(): m.lathe([(.17, -.01), (.185, .0), (.17, .012), (.155, .0), (.17, -.01)], 12, caps=False); m.tube([(0, 0, 0), (0, 0, -.35)], .015, 4)
    with m.of('wood'):
        for s in (1, -1): m.box(-2.30, -.45, *sorted((s * .78, s * .42)), 1.10, 1.15)
    hood_down(m, -2.36, .80, 1.44)
    with m.at((-.38, 0, .76)): m.box(-.03, .03, -.79, .79, 0, .50, False)
    crates(m, -1.3, 0, .76, [(0, 0, .6, .36, .28, 3)]); 
    for s in (1, -1): tarp(m, -1.35, s * .90, 1.5, .08, z=1.18)
    with m.both(): arch(m, XF, R + .02, R + .10, .54, .92, 4, 150, 7, .06, [(XF - .64, .52), (XF - .92, .50)]); m.quad((-2.15, .82, .80), (-.05, .82, .80), (-.05, .92, .74), (-2.15, .92, .74))
    headlamp(m, 2.02, .44, .98, .10); headlamp(m, 2.02, -.44, .98, .10)
    with m.at((2.28, 0, .52)), m.of('steel'): m.lathe([(.14, -.42), (.17, -.38), (.17, .38), (.14, .42)], 10, 'y')      # drum that climbs out of ditches
    for y in (.44, -.44): m.box(2.0, 2.30, y - .03, y + .03, .48, .64)
    with m.at((-2.46, 0, .74)): hook(m, 1.1)
    with m.both():
        m.prism([(-1.95, .34), (-.42, .34), (-.60, .50), (-1.10, .62), (-1.30, .62), (-1.80, .50)], .60, .66, (False, True))
    m.mark('fittings')
    W = [-.62, -.92, -1.38, -1.68]
    path = belt([(-2.02, .36, .20), (-1.2, .64, .06), (-.28, .46, .29)] + [(x, .15, .12) for x in W])
    tracks(M, path, .74, .22, .085, thick=.03)
    wheels(M, lambda q: tyre(q, R, .16, .58, 16, disc='dish'), [(1, XF, R)], .70)
    wheels(M, lambda q: road_wheel(q, .115, .18, .025, dish=.012, hub=.4, hub_out=.015, n=9), [(i + 2, x, .15) for i, x in enumerate(W)], .74)
    wheels(M, lambda q: idler_or_sprocket(q, .275, .16, .05, .10, .04, 6, 16, plate=True), [(6, -.28, .46)], .74); wheels(M, lambda q: idler_or_sprocket(q, .185, .16, .04, .06, .03, 5, 12, plate=True), [(7, -2.02, .36)], .74)
    M.place('hitch', (-2.55, 0, .74), turn=math.pi); M.place('seat_driver', (.22, .38, 1.02)); M.place('seat_2', (.22, -.38, 1.02)); M.place('smoke', (1.4, 0, 1.35)); M.place('exhaust', (-2.2, -.4, .5), turn=math.pi); n = 3
    for s in (1, -1):
        for i in range(4): M.place(f'seat_{n}', (-.68 - .46 * i, s * .60, 1.15), turn=-s * math.pi / 2); n += 1


def make(kind='LafflyS15'):
    kind = kind if kind in ('Citroen23', 'P19') else 'LafflyS15'
    M = Model(kind, mats.common({'paint': mats.camo([FRENCH, BROWN], seed=51.0, size=1.1, share=[.38], wear=.35, dust=.55, mud_top=.8) if kind != 'Citroen23' else mats.paint(FRENCH, wear=.35, dust=.6, mud_top=.8)}))
    {'LafflyS15': laffly, 'Citroen23': citroen, 'P19': p19}[kind](M)
    M.most = {('hull', 1): 1500, ('hull', 2): 420}
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 5.0)
