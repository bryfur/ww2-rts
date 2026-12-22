"""Somua S35, cavalry tank. Run: tools/assets/blender tools/assets/allies/s35.py

length 5.30-5.38, width 2.10-2.12, height 2.62                      onwar.com, en.wikipedia (SOMUA S35)
cast hull 36 mm in front, sides at 22 degrees; turret APX 1 CE       onwar.com
places of everything: measured on the four-view drawing by D. P. Dyer shown at onwar.com, compared with photographs of
the tank at Saumur (landmarkscout.com); paint and roundel after that tank
guessed: links drawn at 0.105 m (the real ones are shorter), small fittings, stowage, when the roundel came (it is there in spring 1940)
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from french import *; import mats, sheet

WHEELS = [1.78 - .417 * i for i in range(9)]


def hull(M):
    m = M.part('hull'); w = .64
    low = [(-2.30, .45), (2.12, .42), (2.40, .60), (2.47, .82), (2.43, 1.02), (-2.46, 1.02), (-2.50, .76)]
    with m.core(): m.shell(low, w, skip=(4,))
    A = [(2.44, .50, 1.02), (2.36, .66, 1.02), (1.50, .99, 1.02), (-.45, .99, 1.02), (-1.90, .99, 1.02), (-2.34, .94, 1.02), (-2.46, .72, 1.02)]
    B = [(2.14, .48, 1.38), (2.05, .62, 1.40), (1.42, .935, 1.42), (-.45, .935, 1.42), (-1.86, .935, 1.30), (-2.18, .86, 1.28), (-2.28, .68, 1.27)]
    C = [(1.96, .46, 1.66), (1.88, .58, 1.68), (1.36, .83, 1.68), (-.45, .83, 1.66), (-1.84, .83, 1.42), (-2.02, .76, 1.40), (-2.08, .62, 1.39)]
    D = [(1.88, .42, 1.74), (1.82, .50, 1.745), (1.30, .72, 1.75), (-.45, .72, 1.735), (-1.82, .74, 1.49), (-1.92, .68, 1.47), (-1.96, .55, 1.46)]
    casting(m, [A, B, C, D])
    # the flange where the castings are bolted together
    line = [(2.47, .52), (2.40, .69), (1.52, 1.02), (-1.92, 1.02), (-2.38, .97), (-2.50, .74)]
    m.loft([plan(line, .995), plan(line, 1.035)], (False, True), False)
    with m.both():
        for i in range(9): x = 1.4 - .42 * i; m.hexa([(x - .035, .985, 1.03), (x + .035, .985, 1.03), (x + .035, 1.03, 1.03), (x - .035, 1.03, 1.03)], [(x - .012, .955, 1.13), (x + .012, .955, 1.13), (x + .012, .975, 1.13), (x - .012, .975, 1.13)], False)
    for y in (.52, .17, -.17, -.52): m.hexa([(2.40, y - .03, 1.03), (2.47, y - .03, 1.03), (2.47, y + .03, 1.03), (2.40, y + .03, 1.03)], [(2.37, y - .012, 1.12), (2.39, y - .012, 1.12), (2.39, y + .012, 1.12), (2.37, y + .012, 1.12)], False)
    m.mark('body')
    nf = V((.26, 0, .16)).normalized()
    with m.frame((2.045, .36, 1.53), (0, 1, 0), (.28, 0, .18)):        # the driver's flap; y of the frame runs up
        m.box(-.18, .16, -.13, .15, -.02, .035, False, .015)
        with m.of('dark'), m.drawn(): m.box(-.12, .10, -.01, .015, .035, .039)
        m.hinge(-.12, .16, .08); m.hinge(.10, .16, .08)
    with m.frame((2.045, -.35, 1.53), (0, 1, 0), (.28, 0, .18)): m.grille(-.16, .16, -.12, .13, 4, 0, .03, across=False, tilt=.7)
    with m.frame((2.045, 0, 1.52), (0, 1, 0), (.28, 0, .18)): m.disc(.05, .03, 8)
    with m.frame((2.27, 0, 1.22), (0, 1, 0), (.36, 0, .30)):           # the maker's plate
        with m.of('steel'), m.drawn(): m.panel(-.17, .17, -.05, .05, .012)
    with m.both():                                                     # louvres in the slanting corners
        with m.frame((1.74, .755, 1.55), (.62, -.34, 0), (.30, .55, .28)): m.box(-.12, .12, -.11, .11, -.03, .03, False, .015)
    sn = (0, 1, .25)
    with m.frame((0, .945, 1.36), (1, 0, 0), sn):                      # left side: door, two hatches; y of the frame runs down
        m.panel(.52, 1.16, -.29, .30, .022, .012); m.handle(1.05, .05, rz=90)
        for y in (-.2, .2): m.hinge(.52, y, .10, .016, 90)
        m.panel(-.58, .02, -.18, .22, .02, .01); m.handle(-.10, .05, rz=90); m.panel(-1.80, -.86, -.02, .25, .02, .01); m.handle(-1.3, .1)
    with m.frame((0, -.945, 1.36), (-1, 0, 0), (0, -1, .25)):
        m.panel(-.02, .58, -.18, .22, .02, .01); m.handle(.10, .05, rz=90); m.panel(.86, 1.80, -.02, .25, .02, .01); m.handle(1.3, .1); m.panel(-1.1, -.5, -.2, .2, .02, .01)
    m.mark('sides')
    # engine deck: slats over the whole of it, the two exhaust pipes along the middle
    with m.frame((-.45, 0, 1.735), (-1.37, 0, -.245), (-.245, 0, 1.37)):
        for s in (1, -1):
            for a, b in ((.05, .68), (.70, 1.34)):
                y0, y1 = sorted((s * .13, s * .71)); m.grille(a, b, y0, y1, 9, 0, .035, tilt=.7)
            m.box(.0, 1.38, *sorted((s * .71, s * .76)), 0, .045, False, .01); m.box(.0, 1.38, *sorted((s * .10, s * .13)), 0, .045, False, .01)
        for a in (.0, .665, 1.34): m.box(a, a + .045, -.74, .74, 0, .04, False, .008)
        with m.of('rust'), m.core(2):
            for y in (.055, -.055): m.tube([(.12, y, .02), (.22, y, .08), (1.55, y, .08), (1.95, y * 1.4, .06)], [.045, .06, .06, .055], 7)
        for y in (.085, -.085): pipe(m, [(1.94, y, .06), (2.12, y * 1.3, .055)], [.055, .10], 7)
        with m.fine():
            for a in (.5, 1.2): m.box(a, a + .03, -.13, .13, .02, .15, False, .01)
    m.mark('deck')
    guard = [(2.68, .82), (2.64, .93), (2.52, 1.0), (2.36, 1.012), (-2.36, 1.012), (-2.52, .97), (-2.66, .84)]
    with m.both(): fender(m, guard, .63, 1.05)
    with m.at((2.33, -.86, 1.02)):                                     # the big lamp in its housing, right
        m.prism([(.10, 0), (.10, .24), (-.18, .20), (-.28, .0)], -.14, .14)
        with m.at((.09, 0, .12)): m.lamp(.105, .05)
    headlamp(m, 2.30, .74, 1.15, .07, (2.28, .74, 1.02)); headlamp(m, 2.05, .93, 1.13, .055, (2.02, .93, 1.02))
    for y in (.50, -.50): shackle(m, y, .72, 2.46); shackle(m, y, .72, -2.48, -1)
    with m.at((-2.50, 0, .90)): m.box(-.06, .0, -.16, .16, -.10, .10, False); m.tube([(-.05, 0, 0), (-.24, 0, 0), (-.28, 0, .07), (-.34, 0, .02), (-.30, 0, -.07)], .035, 5)
    with m.frame((-2.30, -.42, 1.27), (0, 1, 0), (-.40, 0, .22)): m.panel(-.17, .17, -.11, .11, .05, .02)
    m.mark('fittings')
    # armoured skirts over the bogies
    with m.both():
        sk = [(-1.68, .30), (1.95, .30), (2.18, .42), (2.28, .60), (2.18, .765), (-1.68, .765)]
        with m.core(2): m.prism(sk, .82, 1.04, (False, True))
        m.rivets((-1.6, 1.04, .34), (1.95, 1.04, .34), (0, 1, 0), .14); 
        with m.frame((0, 1.04, .55), (1, 0, 0), (0, 1, 0)):
            for x in (1.32, .72, .18, -.30, -.82, -1.32): m.box(x - .012, x + .012, -.21, .22, 0, .012, False)
            m.panel(-1.52, -1.24, -.10, .10, .02, .01)
        for x in (.50, -1.10):
            with m.at((x, 0, .80)): m.lathe([(.11, .74), (.11, .98), (.07, 1.0), (.05, 1.03), (0, 1.03)], 9, 'y', caps=False)
        with m.of('steel'): m.box(.05, .35, 1.04, 1.12, .58, .70)
    m.mark('skirts')
    rope(m, [(1.2, -.90, 1.72 - .2), (.2, -.95, 1.44), (-.8, -.95, 1.42)])
    tarp(m, -1.93, .38, .55, .075, 'y', z=1.465)
    with m.at((.55, .845, 1.735), rx=0): m.crowbar(0, -.02, 1.2)


def turret(M):
    cx, zb = .67, 1.755
    t = M.part('turret', (cx, 0, zb), 'hull')
    low = [(.86, .27), (.70, .42), (.20, .73), (-.46, .755), (-.80, .16), (-.84, .06)]; high = [(.38, .20), (.33, .28), (.08, .49), (-.40, .49), (-.62, .12), (-.65, .05)]
    with t.at((cx, 0, 0)):
        t.lathe([(.66, 1.72), (.66, 1.80)], 20, caps=False)
        cast_turret(t, low, high, zb, 2.44, .06)
        face_block(t, .15, .835, zb + .04, 2.32, 2.44, -.315, .32)
        with t.at((-.02, .16, 2.43)): cupola(t, .285, .27)
        with t.at((.20, -.27, 2.43)): t.disc(.05, .03, 8)
        for s in (1, -1):
            side_sight(t, -.12, s * .60, 2.18, (1, 0, 0), (0, s * .66, .25), .13)
            with t.frame((.42, s * .44, 2.18), (.5, -s * .32, 0), (.32, s * .5, .32)): eye(t, .03)
        with t.frame((-.575, -.375, 2.12), (.34, -.60, 0), (-.60, -.34, .22)):  # the door the commander sits on, right rear
            opening(t, [(-.17, -.21), (.17, -.21), (.17, .19), (-.17, .19)]); lid(t, [(-.20, -.24), (.20, -.24), (.20, .22), (-.20, .22)], -.25, 108, .02, axis='x', more=lambda h: h.handle(.12, 0, rz=90)); t.hinge(-.14, -.26, .1); t.hinge(.14, -.26, .1)
        with t.frame((-.567, .375, 2.12), (.34, .60, 0), (-.60, .34, .22)): cocarde(t, .15)
    tx, tz = cx + .78, 2.0
    g = M.part('gun', (tx, 0, tz), 'turret')
    with g.at((tx, 0, tz)): shields(g, -.16, .17, w=.27)
    b = M.part('barrel', (tx, -.16, tz), 'gun', recoil=.25)
    with b.at((tx, -.16, tz)): gun47(b)
    M.place('muzzle', (tx + 1.13, -.16, tz), 'gun'); M.place('muzzle_mg', (tx + .5, .17, tz), 'gun'); M.place('hatch_commander', (cx - .72, -.42, 1.95), 'turret')


def make():
    M = Model('S35', mats.common({'paint': two_tone(2.0, .95, a=(.315, .365, .345), b=(.56, .53, .43), mud_top=.6)}))
    hull(M)
    path = belt([(-2.10, .52, .36), (-1.10, .80, .105), (.50, .80, .105), (2.20, .54, .36), (1.78, .165, .135), (-1.60, .165, .135)])
    tracks(M, path, .86, .34, .105, thick=.035, horn=.06)
    wheels(M, lambda m: road_wheel(m, .13, .20, .03, dish=.02, hub=.4, hub_out=.02, n=9), [(i + 1, x, .165) for i, x in enumerate(WHEELS)], .86)
    wheels(M, lambda m: idler_or_sprocket(m, .355, .22, .06, .10, .03, 6, 16, spoke=(.13, .10)), [(10, 2.20, .54)], .86)
    wheels(M, lambda m: (idler_or_sprocket(m, .345, .22, .06, .15, .04, 6, 16, tooth=16, tooth_out=.04, plate=True), holes(m, .22, .045, 5, .115)), [(11, -2.10, .52)], .86)
    turret(M)
    M.place('exhaust', (-2.55, .1, 1.45), turn=math.pi); M.place('hitch', (-2.75, 0, .9), turn=math.pi); M.place('smoke', (-1.2, 0, 1.7))
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 5.4)
