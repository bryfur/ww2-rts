"""L 3/35, Italian two-man tankette with twin 8 mm guns. Run: tools/assets/blender tools/assets/allies/l3.py

length 3.17, width 1.40, height 1.30; two Fiat 38 of 8 mm in one mount on the left, the driver on the right       en.wikipedia
no drawing was at hand: the shape is taken from one photograph of a tank in a museum (en.wikipedia), scaled by these three measures;
+-6 cm, the stern (engine cover, radiator, silencers) and the places of the wheels are a guess from memory
paint: grey-green, plain; the tone is ours
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; import mats, sheet

GREEN = (.405, .43, .345)
WHEELS = [.70, .43, .16, -.20, -.47, -.74]
Y = .595


def hull(M):
    m = M.part('hull'); w = .47
    side = [(-1.32, .34), (1.12, .30), (1.40, .40), (1.46, .55), (1.43, .68), (1.34, .73), (.46, .87), (-.92, .87), (-1.38, .80), (-1.44, .55)]
    with m.core(): m.shell(side, w, {5: .09})
    # the fighting room stands out over the tracks; its cheeks run into the slope of the nose
    A = [(.62, .20, .84), (.62, .47, .84), (.18, .655, .79), (-.72, .655, .79), (-.86, .50, .79), (-.86, .2, .79)]
    B = [(.40, .20, .955), (.38, .47, .955), (.16, .655, .955), (-.72, .655, .955), (-.86, .50, .955), (-.86, .2, .955)]
    C = [(.235, .20, 1.235), (.225, .37, 1.235), (.08, .485, 1.235), (-.60, .485, 1.235), (-.70, .38, 1.235), (-.70, .2, 1.235)]
    casting(m, [A, B, C], smooth=False)
    for s in (1, -1):
        m.rivets((.12, s * .655, .93), (-.68, s * .655, .93), (0, s, 0), .09, .035); m.rivets((.12, s * .655, .81), (-.68, s * .655, .81), (0, s, 0), .09, .035)
        m.rivets((.05, s * .50, 1.205), (-.58, s * .50, 1.205), (0, s, .6), .09, .035); m.rivets((-.68, s * .645, .98), (-.60, s * .50, 1.2), (0, s, .6), .08, .035); m.rivets((.13, s * .645, .98), (.07, s * .50, 1.2), (0, s, .6), .08, .035)
    m.mark('body')
    with m.frame((.40, -.19, .955), (0, 1, 0), (.28, 0, .165)):          # the driver's plate on the right: long flap with its slit
        m.box(-.20, .18, .10, .235, 0, .028, False, .008); m.hinge(-.12, .245, .09, .012); m.hinge(.10, .245, .09, .012)
        with m.of('dark'), m.drawn(): m.box(-.10, .07, .155, .172, .028, .032)
        for y in (.03, .29): m.rivets((-.22, y, 0), (.60, y, 0), (0, 0, 1), .08, .035)
    with m.core(2): m.hexa([(.26, .02, .90), (.60, .04, .855), (.60, .42, .855), (.26, .44, .90)], [(.18, .06, 1.215), (.40, .08, 1.20), (.40, .38, 1.20), (.18, .40, 1.215)], False)   # the mount's box, left
    with m.frame((.50, .23, 1.02), (0, 1, 0), (.345, 0, .20)): m.disc(.13, .03, 14); m.dome(.10, .07, 12, 3, .02)
    with m.at((.56, .23, 1.05)):
        for y in (.052, -.052):
            with m.at((0, y, 0)):
                m.lathe([(.038, 0), (.038, .24), (.024, .25), (.024, .28)], 8, 'x', caps=False)
                with m.of('dark'), m.fine(): m.lathe([(.024, .275), (0, .276)], 6, 'x', caps=False)
        m.box(.02, .08, -.09, .09, -.045, .045)
    for y in (.50, -.46): headlamp(m, .30, y, 1.10, .075, (.16, y * .93, 1.06))
    with m.frame((1.34, 0, .73), (-.88, 0, .14), (.14, 0, .88)):         # over the brakes: one wide lid; x runs up the slope
        with m.of(rivet=.09): m.panel(.10, .52, -.40, .40, .016)
        for y in (-.2, .2): m.hinge(.52, y, .1, .012, 90); m.handle(.20, y, rz=90)
        with m.at((.66, -.18, 0)): m.disc(.05, .02, 9)
    with m.frame((1.452, 0, .56), (0, 1, 0), (1, 0, .05)): hook(m, .9); m.rivets((-.42, .10, 0), (.42, .10, 0), (0, 0, 1), .09, .035)
    for y in (.33, -.33): shackle(m, y, .56, 1.44)
    m.mark('front')
    with m.at((0, 0, 1.235)):                                            # roof: two lids, the gunner's open to the rear
        o = [(.06, .04), (.06, .42), (-.42, .42), (-.42, .04)]; opening(m, o, .006)
        with m.at((-.42, 0, .0)): lid(m, [(x + .42, y) for x, y in o], 0, -105, .022, None)
        m.panel(-.42, .06, -.42, -.04, .025); m.handle(-.05, -.23, .12, .045, 90); m.hinge(-.43, -.12, .09, .015, 90); m.hinge(-.43, -.34, .09, .015, 90)
        with m.at((.13, -.22, 0)): m.cyl(.035, 0, .05, 8)
        with m.at((.13, .20, 0)): m.cyl(.035, 0, .05, 8)
    m.mark('roof')
    # the engine behind: a sloping cover with louvres, the radiator across the stern, a silencer on either side
    with m.core(2): m.hexa([(-1.40, -.42, .80), (-.84, -.42, .86), (-.84, .42, .86), (-1.40, .42, .80)], [(-1.34, -.38, .96), (-.80, -.38, 1.09), (-.80, .38, 1.09), (-1.34, .38, .96)], False)
    with m.frame((-1.07, 0, 1.026), (-1, 0, -.24), (-.24, 0, 1)):
        for s in (1, -1):
            m.box(-.22, .22, *sorted((s * .03, s * .33)), 0, .018, False, .008)
            with m.at((0, 0, .018)): m.grille(-.18, .18, *sorted((s * .06, s * .30)), 7, 0, .016)
        m.handle(0, 0, .12, .04, 90)
    with m.at((-1.38, 0, .90)): m.cyl(.045, .0, .10, 8)
    for s in (1, -1):
        with m.at((0, s * .58, .90)), m.of('rust'): m.lathe([(.04, -1.42), (.07, -1.39), (.07, -.98), (.04, -.95), (.035, -.88), (0, -.88)], 9, 'x')
        pipe(m, [(-1.40, s * .58, .90), (-1.52, s * .58, .88)], .03, 6)
        for x in (-1.30, -1.06): m.box(x - .015, x + .015, *sorted((s * .44, s * .60)), .80, .845)
    tarp(m, -1.36, .0, .62, .06, 'y', z=.93)
    with m.frame((-1.445, 0, .60), (0, -1, 0), (-1, 0, 0)): hook(m, .9)
    rope(m, [(-1.45, .36, .70), (-1.47, .15, .64), (-1.47, -.15, .64), (-1.45, -.36, .70)], .011)
    m.mark('stern')
    with m.both(): fender(m, [(1.58, .70), (1.52, .765), (1.38, .80), (1.10, .80), (.60, .765), (.20, .745)], .475, .695, lip=.03)
    with m.at((.75, -.585, .775), ry=-3): m.shovel(-.42, 0, .9)
    # outside the track: the girder with its wooden rail, two rockers of three wheels, the arm of the tensioner
    with m.both():
        with m.core(2): m.box(-1.04, .86, .475, .66, .455, .545)
        with m.of('wood'): m.box(-.98, .92, .55, .64, .545, .575)
        for q in (WHEELS[:3], WHEELS[3:]):
            c = q[1]
            m.prism([(q[2] - .05, .15), (q[0] + .05, .15), (q[0] + .05, .21), (c + .07, .36), (c - .07, .36), (q[2] - .05, .21)], .668, .69, (False, True))
            with m.at((c, 0, .33)): m.cyl(.045, .66, .705, 8, 'y')
            m.prism([(c - .06, .30), (c + .06, .30), (c + .10, .47), (c - .10, .47)], .60, .668, (False, True))
        m.prism([(-1.32, .33), (-1.28, .30), (-.94, .40), (-.94, .50), (-1.08, .50)], .665, .69, (False, True))
        with m.at((1.24, 0, .47)): m.cyl(.13, .47, .50, 10, 'y')
    m.mark('suspension')


def make():
    M = Model('L3', mats.common({'paint': mats.paint(GREEN, wear=.4, dust=.6, mud_top=.45)}))
    hull(M)
    path = belt([(-1.30, .37, .185), (-.95, .515, .062), (.86, .52, .062), (1.27, .47, .255)] + [(x, .165, .125) for x in WHEELS])
    tracks(M, path, Y, .19, .085, thick=.028, horn=.035)
    wheels(M, lambda q: road_wheel(q, .125, .13, .025, dish=.015, hub=.36, hub_out=.015, n=10), [(i + 1, x, .16) for i, x in enumerate(WHEELS)], Y)
    wheels(M, lambda q: (idler_or_sprocket(q, .245, .14, .04, .07, .035, 6, 16, tooth=18, tooth_out=.035, plate=True), holes(q, .15, .02, 6, .072)), [(7, 1.27, .47)], Y)
    wheels(M, lambda q: idler_or_sprocket(q, .18, .14, .035, .06, .03, 5, 14, spoke=(.07, .06)), [(8, -1.30, .37)], Y)
    M.place('muzzle', (.84, .23, 1.05)); M.place('muzzle_mg', (.84, .23, 1.05)); M.place('hatch_commander', (-.18, .23, 1.245)); M.place('hatch_2', (-.18, -.23, 1.26))
    M.place('exhaust', (-1.52, .58, .88), turn=math.pi); M.place('exhaust_2', (-1.52, -.58, .88), turn=math.pi); M.place('hitch', (-1.48, 0, .60), turn=math.pi); M.place('smoke', (-1.1, 0, 1.05))
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(), 3.2)
