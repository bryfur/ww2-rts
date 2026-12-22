"""What lies on the bed of a lorry, for every lorry of every army: the game puts one by chance at the place `load`, the middle of the bed's floor.
Run: tools/assets/blender tools/assets/allies/loads.py Load_Boxes [Load_Drums Load_Benches Load_Kit Load_Sacks Load_Tyres]

All fit the smallest bed there is (Bedford MW: 2.1 x 1.8 m): 1.96 long, 1.60 wide. Up to 0.95 m high.
Sizes: 200 l drum 0.58 across, 0.88 high; shell and ammunition boxes about 0.90 x 0.35 x 0.24; sack of 50 kg 0.75 x 0.45 x 0.22: from memory, usual sizes
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from fit import *; import mats, sheet, random

DRUM = (.34, .37, .29); PALE = (.47, .45, .33)


def chest(m, x, y, z, l=.90, w=.34, h=.24, rz=0.0, mat='wood', core=2):
    """a wooden ammunition box: battens at both ends, rope handles, the joint of its lid"""
    with m.at((x, y, z), rz=rz):
        with m.of(mat), m.core(core): m.box(-l / 2, l / 2, -w / 2, w / 2, .02, h, False)
        with m.of(mat), m.fine():
            for s in (1, -1): m.box(s * l * .34 - .035, s * l * .34 + .035, -w / 2 - .012, w / 2 + .012, 0, h + .012, False)
        with m.drawn(), m.of('dark'):
            for s in (1, -1): m.poly([(-l / 2, s * (w / 2 + .003), h * .74), (l / 2, s * (w / 2 + .003), h * .74), (l / 2, s * (w / 2 + .003), h * .77), (-l / 2, s * (w / 2 + .003), h * .77)], flip=s > 0)


def drum(m, x, y, z=0.0, lying=False, mat='paint'):
    def one(ax):
        with m.of(mat), m.core(2): m.lathe([(.27, 0), (.29, .02), (.29, .86), (.265, .88), (.255, .865), (0, .865)], 12, ax)
        with m.of(mat), m.drawn():
            for h in (.30, .575): m.lathe([(.291, h - .02), (.302, h - .008), (.302, h + .008), (.291, h + .02)], 12, ax, caps=False)
        with m.of('steel'), m.fine():
            with m.at((.17, .03, .865) if ax == 'z' else (.865, .03, .17)): m.lathe([(.035, 0), (.035, .02), (0, .02)], 6, ax)
    with m.at((x, y, z)): one('x' if lying else 'z')


def sack(m, x, y, z, rz=0.0, l=.74, w=.44, h=.22, mat='canvas', core=2):
    with m.at((x, y, z), rz=rz), m.of(mat), m.core(core):
        A = [(-l * .5, 0), (-l * .40, -w * .42), (0, -w * .5), (l * .40, -w * .42), (l * .5, 0), (l * .40, w * .42), (0, w * .5), (-l * .40, w * .42)]
        m.loft([[(p * .86, q * .82, 0) for p, q in A], [(p, q, h * .45) for p, q in A], [(p * .74, q * .66, h * .96) for p, q in A]], (False, True))


def rough(m, *b):
    """plain boxes for a far level: (x0, x1, y0, y1, z0, z1[, sides left out])"""
    for x0, x1, y0, y1, z0, z1, *no in b:
        no = no[0] if no else ''
        m.quad((x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1))
        if 'r' not in no: m.quad((x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1))
        if 'l' not in no: m.quad((x1, y1, z0), (x0, y1, z0), (x0, y1, z1), (x1, y1, z1))
        if 'f' not in no: m.quad((x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1))
        if 'b' not in no: m.quad((x0, y1, z0), (x0, y0, z0), (x0, y0, z1), (x0, y1, z1))


def tub(m, x, y, z0, z1, r, n=5):
    p = circle(r * (1.10 if n < 6 else 1.05), n, x, y); m.hexa([(a, b, z0) for a, b in p], [(a, b, z1) for a, b in p], False)


def boxes(m):
    R = random.Random(3)
    for k, y in enumerate((-.60, -.22, .17, .58)):
        for x in (-.48, .47): chest(m, x + R.uniform(-.02, .02), y, 0, rz=R.uniform(-2, 2))
    for x, y in ((.46, -.58), (.45, -.20), (.48, .19), (-.50, -.57), (-.47, .57)): chest(m, x + R.uniform(-.03, .03), y, .255, rz=R.uniform(-4, 4))
    for x, y, rz in ((.44, -.40, 3), (.50, .16, -6)): chest(m, x, y, .51, rz=rz)
    chest(m, -.45, 0, .255, .55, .42, .32, 8, 'paint')
    with m.at((-.40, -.57, .52)): m.crowbar(-.1, 0, .7)
    with m.last(2), m.of('wood'): rough(m, *[(-.94, .94, y - .17, y + .17, .02, .25) for y in (-.60, -.22, .17, .58)], (.0, .92, -.75, -.02, .25, .50), (.03, .94, .02, .36, .25, .50), (-.95, .0, -.75, -.40, .25, .50), (-.93, -.02, .40, .74, .25, .50, 'lr'), (-.02, .92, -.58, -.22, .50, .74), (.04, .95, -.02, .34, .50, .74))
    with m.last(), m.of('wood'): rough(m, (-.94, .94, -.77, .76, .02, .27)); m.hexa([(-.93, -.75, .27), (.94, -.75, .27), (.94, .45, .27), (-.93, .65, .27)], [(-.93, -.72, .49), (.94, -.60, .73), (.94, .32, .73), (-.93, .60, .49)], False)


def drums(m):
    for x, y in ((-.66, -.46), (-.04, -.48), (.60, -.44), (-.62, .30), (.02, .24), (.64, .30)): drum(m, x, y)
    with m.of('wood'), m.core(1): m.box(-.95, .95, .66, .78, 0, .05, False); m.box(-.95, .95, -.80, -.77, 0, .20, False)
    with m.at((-.30, -.12, .885)): 
        with m.of('steel'), m.fine(): m.lathe([(.02, 0), (.105, .20), (.09, .20), (0, .06)], 8, caps=False)        # a funnel
    for x in (-.30, .33):
        with m.at((x, .66, .05), rz=90), m.of('paint'), m.core(1): m.box(-.15, .15, -.07, .07, 0, .36, False, .015)
    rope(m, [(-.94, -.60, .60), (-.3, -.80, .55), (.3, -.80, .55), (.92, -.62, .60)], .014, mat='canvas')
    with m.last(2): [tub(m, x, y, 0, .87, .29) for x, y in ((-.66, -.46), (-.04, -.48), (.60, -.44), (-.62, .30), (.02, .24), (.64, .30))]; rough(m, (-.40, .42, .60, .74, 0, .40, 'r')); m.quad((-.95, .62, .05), (.95, .62, .05), (.95, .78, .05), (-.95, .78, .05))
    with m.last(): rough(m, (-.94, .92, -.77, .57, 0, .87), (-.38, .41, .57, .74, 0, .38, 'r'))


def benches(m):
    """two benches for the men, rolled blankets and packs between them; the lorry with fixed benches has places to sit, this one has not"""
    with m.of('wood'):
        for s in (1, -1):
            with m.core(2): m.box(-.97, .97, *sorted((s * .78, s * .48)), .38, .42)
            for x in (-.80, .0, .80): m.box(x - .025, x + .025, *sorted((s * .76, s * .52)), 0, .38, False)
    R = random.Random(5)
    for k, x in enumerate((-.70, -.28, .16, .62)):
        with m.at((x, R.uniform(-.12, .12), 0), rz=R.uniform(-20, 20)):
            with m.of('leather' if k % 2 else 'canvas'), m.core(1): m.hexa([(-.17, -.13, 0), (.17, -.13, 0), (.17, .13, 0), (-.17, .13, 0)], [(-.14, -.10, .30), (.14, -.10, .30), (.14, .10, .30), (-.14, .10, .30)], False)
            tarp(m, 0, 0, .40, .055, 'y', z=.29)
    tarp(m, -.45, .63, .75, .07, z=.42); tarp(m, .50, -.63, .70, .07, z=.42); chest(m, .84, -.03, 0, .42, .40, .30, 90, 'paint', 1)
    with m.last(2), m.of('wood'):
        rough(m, (-.97, .97, .48, .78, .37, .43), (-.97, .97, -.78, -.48, .37, .43), (.64, 1.04, -.20, .15, 0, .32), (-.86, -.54, -.22, .20, 0, .40), (-.44, -.12, -.20, .20, 0, .40), (.0, .32, -.20, .20, 0, .40), (-.82, -.08, .57, .70, .43, .56), (.15, .85, -.70, -.56, .43, .56))
        for x in (-.80, .0, .80):
            for s in (1, -1): a, b = sorted((s * .76, s * .52)); m.quad((x, a, 0), (x, b, 0), (x, b, .38), (x, a, .38)); m.quad((x, b, 0), (x, a, 0), (x, a, .38), (x, b, .38)) if x else None
    with m.last(), m.of('wood'): rough(m, (-.97, .97, .50, .78, .08, .50, 'r'), (-.97, .97, -.78, -.50, .08, .50, 'l'), (-.80, 1.0, -.20, .20, 0, .36, 'l'))


def kit(m):
    """what a gun's crew takes along: shell baskets, spades and picks, camouflage net, buckets, tent cloth"""
    for x, y, rz in ((.70, -.45, 0), (.70, .0, 2), (.70, .45, -2)):
        with m.at((x, y, 0), rz=rz), m.of('wood'), m.core(2): m.hexa([(-.22, -.20, 0), (.22, -.20, 0), (.22, .20, 0), (-.22, .20, 0)], [(-.25, -.22, .52), (.25, -.22, .52), (.25, .22, .52), (-.25, .22, .52)], False)       # baskets
        with m.at((x, y, .52), rz=rz):
            with m.of('leather'), m.core(1): m.box(-.03, .03, -.23, .23, -.02, .02, False)
    tarp(m, -.05, -.55, 1.35, .15); tarp(m, -.10, -.27, 1.0, .11)
    with m.at((-.30, .22, 0)), m.of('paint'), m.core(2):                                        # the net, a green heap
        A = circle(1.0, 10); m.loft([[(x * .55, y * .40, 0) for x, y in A], [(x * .58, y * .42, .16) for x, y in A], [(x * .30, y * .24, .33 + .04 * (i % 2)) for i, (x, y) in enumerate(A)]], (False, True))
    for y, z in ((.56, .04), (.54, .075)):
        with m.at((-.05, y, z), rz=4 if z > .05 else 0): m.shovel(.35, 0, 1.0, 180)
    with m.at((-.30, .58, .10)): m.crowbar(-.2, 0, 1.1); m.axe(.0, .02, .8)
    for x, y in ((-.82, .52), (-.80, .28)):
        with m.at((x, y, 0)), m.of('steel'): bucket(m, .13, .25)
    chest(m, -.72, -.10, 0, .60, .42, .30, 90, 'paint'); rope(m, [(.5, -.62, .55), (.72, -.2, .56), (.72, .3, .56), (.5, .6, .55)], .016, mat='canvas')
    with m.last(): m.box(.45, .95, -.67, .67, 0, .52, False); m.box(-.92, .45, -.72, .62, 0, .28, False)


def sacks(m):
    R = random.Random(11)
    for z, rows in ((0, ((-.60, -.52), (.18, -.53), (-.58, -.05), (.20, -.03), (-.60, .43), (.17, .45), (.74, -.40), (.76, .18))), (.20, ((-.50, -.40), (.10, -.42), (-.45, .08), (.18, .12), (-.52, .46))), (.40, ((-.25, -.20), (-.20, .22)))):
        for x, y in rows: sack(m, x, y, z, R.uniform(-8, 8) + (90 if x > .7 else 0), mat='canvas' if R.random() < .7 else 'sacking')
    with m.at((.66, .62, 0)): can(m, .30, .14, .38, 'paint')
    with m.last(2), m.of('canvas'): rough(m, (-.94, -.24, -.73, -.31, .02, .20), (-.18, .54, -.74, -.32, .02, .20), (-.94, .54, -.26, .16, .02, .20), (-.95, .52, .23, .66, .02, .20), (.56, .95, -.75, .54, .02, .21), (-.84, .45, -.60, -.20, .20, .40), (-.82, .53, -.13, .66, .20, .39), (-.60, .15, -.40, .42, .39, .60))
    with m.last(), m.of('canvas'): rough(m, (-.94, .94, -.73, .66, .02, .22)); m.hexa([(-.86, -.60, .22), (.52, -.60, .22), (.52, .64, .22), (-.86, .64, .22)], [(-.60, -.40, .58), (.18, -.40, .58), (.18, .42, .58), (-.60, .42, .58)], False)


def tyres(m):
    """a workshop's load: spare wheels, a drum, a chest of tools, a jack"""
    def one(x, y, z, r=.42, w=.17):
        with m.at((x, y, z)):
            with m.of('rubber'), m.core(2): m.lathe([(r * .60, .02), (r * .93, 0), (r, w * .22), (r, w * .78), (r * .93, w), (r * .60, w * .92), (r * .60, w * .58)], 14, caps=False)
            m.disc(r * .60, w * .60, 12)
            with m.of('dark'), m.drawn(): m.poly([(p, q, w * .605) for p, q in circle(r * .14, 6)])
    one(-.50, -.36, 0); one(-.48, -.34, .175); one(-.52, .42, 0, .38); drum(m, .22, -.46); chest(m, .72, -.20, 0, .80, .42, .34, 90, 'paint'); chest(m, .30, .52, 0, .95, .34, .24, 3)
    chest(m, .32, .50, .255, .70, .34, .24, -5)
    with m.at((.70, .45, 0)), m.of('steel'): m.cyl(.07, 0, .30, 8); m.box(-.12, .12, -.12, .12, 0, .04, False)
    tarp(m, .10, .10, .8, .08); rope(m, [(-.8, -.4, .37), (-.5, -.1, .38), (-.2, -.4, .37), (-.5, -.65, .38), (-.8, -.42, .38)], .016, mat='canvas')
    with m.last(2):
        with m.of('rubber'): tub(m, -.50, -.35, 0, .345, .42, 8); tub(m, -.52, .42, 0, .17, .38, 7)
        tub(m, .22, -.46, 0, .87, .29, 6); rough(m, (.51, .93, -.60, .20, .02, .35), (-.18, .78, .34, .69, .02, .25), (-.03, .67, .33, .67, .25, .50))
    with m.last():
        with m.of('rubber'): rough(m, (-.90, .0, -.76, .06, 0, .34, 'f'), (-.88, .80, .06, .76, .02, .30, 'r'))
        rough(m, (-.06, .92, -.72, .06, 0, .62, 'l'))


KINDS = {'Load_Boxes': boxes, 'Load_Drums': drums, 'Load_Benches': benches, 'Load_Kit': kit, 'Load_Sacks': sacks, 'Load_Tyres': tyres}


def make(kind='Load_Boxes'):
    M = Model(kind, mats.common({'paint': mats.paint(DRUM, wear=.7, dust=.35, mud_top=.0), 'sacking': mats.plain('sacking', PALE, .97, vary=.5, dust=.3)})); M.kind = 'small'
    M.FAR = {1: {'hull': 380}, 2: {'hull': 92}, 3: {'hull': 22}}
    KINDS[kind](M.part('hull'))
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 2.2)
