"""The battalions' mortars of France, Britain and Italy, all three children of Brandt's of 1927, told apart by paint, length and by how the bombs come: French wooden cases, British steel tubes three by three, Italian chests.
Brandt Mle 27/31, 81 mm: 56 kg, barrel 1.26 m, +45 to +85 degrees. British 3-inch Mk II, 81 mm in truth: barrel 1.19 m, whole 1.30, base plate 16.8 kg. (English Wikipedia.) Mortaio da 81/14 Mod. 35: barrel 1.15 m, 59 kg (from memory).
Base plate, clamp, springs and legs by eye after the pictures of the Polish wz. 31 looked at for infantry.py; the British plate and the tubes from memory, no picture to hand."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from infantry import light_
import mats, check


def shell(h, M, r=.0405, mat='paint2'):
    """A bomb of 3.3 kg: pear-shaped, a stem with six fins."""
    l = r * 7.8
    h.lathe([(-l * .5, r * .42), (-l * .20, r * .42), (-l * .12, r * .55), (l * .05, r), (l * .20, r), (l * .40, r * .55), (l * .42, r * .36), (l * .50, r * .22)], 9, mat, M)
    with h.levels(0, 1):
        for k in range(3): h.box(-l * .5, -l * .27, -r * .95, r * .95, -.0012, .0012, mat, 0, M @ at(0, 0, 0, rx=60 * k))


def chest(h, M, n, mat, l=.52, w=.36, t=.15, lid=True):
    """An open case, bombs lying side by side in it with their heads to the front."""
    h.box(-l / 2, l / 2, -w / 2, w / 2, 0, t, mat, .006, M); h.box(-l / 2 + .015, l / 2 - .015, -w / 2 + .015, w / 2 - .015, t - .004, t + .001, 'shade', 0, M)
    if lid: h.hexa([(-l / 2, w / 2, t - .01), (l / 2, w / 2, t - .01), (l / 2, w / 2 + .016, t - .01), (-l / 2, w / 2 + .016, t - .01)], [(-l / 2, w / 2 + .10, t + w * .85), (l / 2, w / 2 + .10, t + w * .85), (l / 2, w / 2 + .116, t + w * .85), (-l / 2, w / 2 + .116, t + w * .85)], mat, 0, M)
    for i in range(n): shell(h, M @ at(.01, -w / 2 + .055 + i * (w - .11) / max(1, n - 1), t + .012))
    for q in (-l * .32, l * .32): h.box(q - .014, q + .014, -w / 2 - .005, -w / 2, .006, t - .006, 'steel', 0, M)
    h.sweep([M @ V(p) for p in ((-l / 2, -.06, t - .05), (-l / 2 - .025, -.05, t - .07), (-l / 2 - .025, .05, t - .07), (-l / 2, .06, t - .05))], .008, 'canvas', 4)


def tubes(h, M, full=3, mat='paint2'):
    """British: three steel tubes in a frame with a carrying strap, a bomb in each."""
    for i in range(3):
        T = M @ at(0, -.095 + .095 * i, 0, ry=-90)
        h.lathe([(0, .044), (.36, .044), (.36, .048), (.385, .048)], 10, mat, T)
        if i < full: h.lathe([(.385, .040), (.41, .034), (.44, .014), (.455, .009)], 9, 'steel', T)
        else: h.lathe([(.384, .040), (.386, .040)], 9, 'shade', T)
    with h.levels(2, 3): h.box(-.045, .045, -.14, .14, 0, .40, mat, 0, M)
    for z in (.07, .29): h.box(-.050, .050, -.147, .147, z, z + .025, 'steel', .004, M)
    h.sweep([M @ V(p) for p in ((0, -.147, .30), (.05, -.12, .44), (.06, 0, .49), (.05, .12, .44), (0, .147, .30))], .008, 'canvas', 4)


def stokes(name, rgb, length, tilt, british=False, bombs='wood'):
    """Base plate, smooth barrel with a ball for a foot, two legs that carry it by a clamp with a pair of springs; the wheels: height below, side at the left, level at the leg."""
    g = Model(name, light_(rgb), crew=4); h = g.part('hull')
    f = V((-.22, 0, .075)); d = V((cos(radians(tilt)), 0, sin(radians(tilt)))); n = V((-d.z, 0, d.x)); M = look(f, f + d)       # n: back and up from the barrel
    T = at(-.24, 0, .035, ry=-7)
    if british:                                                 # a plain oblong plate, deep ribs under it, a socket in the middle, handles of rope
        h.box(-.18, .18, -.29, .29, -.012, .0, 'paint', .006, T)
        for y in (-.20, .20): h.box(-.17, .17, y - .010, y + .010, 0, .028, 'paint', 0, T)
        for x in (-.12, .12): h.box(x - .010, x + .010, -.28, .28, 0, .028, 'paint', 0, T)
    else:                                                       # Brandt's: the corners cut off, a web of ribs to the socket
        h.prism([(-.21, -.18), (-.12, -.29), (.13, -.29), (.20, -.21), (.20, .21), (.13, .29), (-.12, .29), (-.21, .18)], -.012, .0, 'paint', 'z', T)
        for a in (-52, 52, -128, 128): c, s = cos(radians(a)), sin(radians(a)); h.beam(T @ V((.04 * c, .04 * s, .020)), T @ V((.24 * c, .24 * s, .008)), .016, .034, 'paint', .014, .014)
        h.beam(T @ V((-.18, 0, .012)), T @ V((.17, 0, .012)), .016, .030, 'paint')
        h.sweep([T @ V(p) for p in ((-.20, -.09, 0), (-.29, -.08, .025), (-.29, .08, .025), (-.20, .09, 0))], .011, 'steel', 5)
    if british:
        for s in (-1, 1): h.sweep([T @ V(p) for p in ((-.08, s * .28, .01), (-.05, s * .35, .015), (.05, s * .35, .015), (.08, s * .28, .01))], .010, 'canvas', 4)
    h.lathe([(0, .062), (.03, .058), (.045, .040)], 10, 'steel', T @ at(.02, 0, 0, ry=-90))
    h.lathe([(-.012, .012), (-.006, .024), (.010, .030), (.028, .024), (.034, .048), (.075, .050), (.080, .0465), (length - .05, .0455), (length - .048, .049), (length, .049), (length, .0408), (length - .16, .0408)], 16, 'steel', M, caps=(1, 0)); h.lathe([(length - .12, .0385), (length - .118, 0)], 10, 'bore', M, caps=(0, 0))
    # Clamp round the barrel, the two springs under it, the cross piece with the screw for the side
    k = length * .68; c = f + d * k; h.lathe([(k - .030, .058), (k + .030, .058)], 14, 'paint', M); h.box(k - .022, k + .022, -.074, .074, -.012, .012, 'paint', .003, M)
    q = c - n * .075 - d * .015                                 # the yoke, in front of the barrel
    for s in (-1, 1): h.turned(c + V((0, s * .036, 0)) - n * .050 + d * .06, c + V((0, s * .036, 0)) - n * .050 - d * .13, [(0, .013), (.05, .019), (.95, .019), (1, .013)], 'paint', 8)
    h.beam(c - n * .055 + d * .055, c - n * .085 + d * .055, .10, .020, 'steel'); y = q - d * .11; h.beam(c - n * .055 - d * .12, y, .10, .022, 'steel')
    h.tube(y + V((0, -.135, 0)), y + V((0, .135, 0)), .013, 'steel', n=8); h.tube(y + V((0, -.085, 0)), y + V((0, .085, 0)), .022, 'paint', n=9); h.handwheel(y + V((0, .150, 0)), (0, 1, 0), .042, 'steel', 3, 10, rod=.006)
    knee = V((y.x + .085, 0, y.z - .26)); h.turned(knee - (y - knee).normalized() * .06, y, [(0, .026), (.60, .026), (.62, .015), (1, .015)], 'paint', 9)               # the screw for the height in its tube
    h.lathe([(0, .036), (.018, .036)], 10, 'steel', at(knee.x, 0, knee.z + .02, rz=180)); h.beam(knee + V((-.02, 0, .02)), knee + V((-.075, 0, .015)), .012, .012, 'steel'); h.tube(knee + V((-.075, 0, .015)), knee + V((-.110, 0, .015)), .009, 'wood', n=6)       # its crank
    feet = [V((knee.x + .16, s * (.30 if british else .33), .030)) for s in (-1, 1)]
    for s, p in zip((-1, 1), feet):
        o = knee + V((0, s * .030, -.015)); h.turned(o, p, [(0, .021), (.10, .024), (.13, .0185), (.90, .0185), (.92, .024), (1, .012)], 'paint', 7); h.tube(o - V((.0, 0, .0)) + V((-.020, 0, 0)), o + V((.020, 0, 0)), .028, 'paint', n=8)
        h.box(p.x - .045, p.x + .045, p.y - .040, p.y + .040, .0, .014, 'paint', .004); h.lathe([(0, .012), (.03, .012)], 6, 'steel', at(p.x, p.y, .012, ry=-90))
    a, b = [knee.lerp(p, .62) for p in feet]; m = (a + b) / 2 - V((0, 0, .055)); h.sweep([a, a.lerp(m, .6) - V((0, 0, .012)), m, b.lerp(m, .6) - V((0, 0, .012)), b], .0055, 'steel', 4)                               # chain between the legs
    l = feet[1].lerp(knee, .52); h.tube(l, y + V((.0, .075, -.01)), .0095, 'steel', n=6); h.lathe([(-.015, .020), (.015, .020)], 8, 'steel', look(l, y + V((0, .075, 0))))                                  # the rod that levels it
    z = y + V((-.03, .085, .02)); h.box(z.x - .012, z.x + .012, z.y - .010, z.y + .010, z.z, z.z + .10, 'steel', .003); h.box(z.x - .035, z.x + .025, z.y - .022, z.y + .022, z.z + .09, z.z + .15, 'steel', .008); h.tube(z + V((-.055, 0, .165)), z + V((.045, 0, .165)), .013, 'steel', n=7)      # the sight
    with h.levels(3): h.beam(f, f + d * length, .098, .098, 'steel'); h.beam(knee - V((0, 0, .05)), c - n * .05, .05, .05, 'paint')
    with h.levels(2): h.beam(knee - V((0, 0, .05)), y, .045, .045, 'paint'); h.beam(y, c - n * .055, .08, .03, 'paint')
    e = f + d * length; g.place('muzzle', e, d)
    if bombs == 'tubes':
        tubes(h, at(-.60, .62, 0, rz=20)); tubes(h, at(-.74, .40, 0, rz=-12), 1); tubes(h, at(-1.30, .42, 0, rz=8))
    else:
        mat = 'wood' if bombs == 'wood' else 'paint2'; chest(h, at(-.76, .52, 0, rz=196), 4, mat); chest(h, at(-1.42, .36, 0, rz=-8), 0, mat, lid=False); h.box(-.262, .262, -.182, .182, .148, .160, mat, .003, at(-1.42, .36, 0, rz=-8))
        for i, (x, w, r) in enumerate(((-.20, 1.02, 70), (-.09, 1.05, 82))): shell(h, at(x, w, .042, rz=r))
    mortar_crew(g, e, (-1.02, 1.02, -48), (-1.6, -.7, 10), load='LoadLow' if e.z < .85 else 'Load'); return g.build()


ALL = dict(french=lambda: stokes('MortarFrench', mats.FRENCH, 1.26, 63), british=lambda: stokes('MortarBritish', mats.BRITISH, 1.19, 60, True, 'tubes'), italian=lambda: stokes('MortarItalian', mats.ITALIAN, 1.15, 65, bombs='chest'))
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])
