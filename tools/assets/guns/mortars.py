"""The battalions' mortars of France, Britain and Italy, all three children of Brandt's of 1927, told apart by paint, length and by how the bombs come: French wooden cases, British steel tubes three by three, in stacks, Italian chests.
Brandt Mle 27/31, 81 mm: 56 kg, barrel 1.26 m, +45 to +85 degrees. British 3-inch Mk II, 81 mm in truth: barrel 1.19 m, whole 1.30, base plate 16.8 kg. (English Wikipedia.) Mortaio da 81/14 Mod. 35: barrel 1.15 m, 59 kg (from memory).
Base plate, clamp, springs, legs and the yellow bombs by eye after pictures on Commons (the gun of Hackenberg, "Brandt Mle 27(31)", "Senegalese Tirailleurs with mortars"); the British plate and stacks after "H5454", "H25882" and "8th Royal Scots" (Imperial War Museums, on Commons); the Italian gun drawn like the French."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from infantry import light_
import mats, check


def shell(h, M, r=.0405, mat='paint2', body=None):
    """A bomb of 3.3 kg: pear-shaped, a stem with six fins."""
    l = r * 7.8
    h.lathe([(-l * .5, r * .42), (-l * .20, r * .42), (-l * .12, r * .55), (l * .05, r), (l * .20, r), (l * .40, r * .55), (l * .42, r * .36), (l * .50, r * .22)], 9, body or mat, M)
    with h.levels(0, 1):
        for k in range(3): h.box(-l * .5, -l * .27, -r * .95, r * .95, -.0012, .0012, mat, 0, M @ at(0, 0, 0, rx=60 * k))


def chest(h, M, n, mat, body=None, l=.52, w=.36, t=.15, lid=True):
    """An open case, bombs lying side by side in it with their heads to the front."""
    h.box(-l / 2, l / 2, -w / 2, w / 2, 0, t, mat, .006, M); h.box(-l / 2 + .015, l / 2 - .015, -w / 2 + .015, w / 2 - .015, t - .004, t + .001, 'shade', 0, M)
    if lid: h.hexa([(-l / 2, w / 2, t - .01), (l / 2, w / 2, t - .01), (l / 2, w / 2 + .016, t - .01), (-l / 2, w / 2 + .016, t - .01)], [(-l / 2, w / 2 + .10, t + w * .85), (l / 2, w / 2 + .10, t + w * .85), (l / 2, w / 2 + .116, t + w * .85), (-l / 2, w / 2 + .116, t + w * .85)], mat, 0, M)
    for i in range(n): shell(h, M @ at(.01, -w / 2 + .055 + i * (w - .11) / max(1, n - 1), t + .012), body=body)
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
    g = Model(name, light_(rgb), crew=4); g.materials['bomb'] = lambda: mats.mat.paint((.60, .47, .17), 'bomb', .25, .35, .5); h = g.part('hull')
    f = V((-.22, 0, .075)); d = V((cos(radians(tilt)), 0, sin(radians(tilt)))); n = V((-d.z, 0, d.x)); M = look(f, f + d)       # n: back and up from the barrel
    T = at(-.24, 0, .035, ry=-7)
    if british:                                                 # a small oblong plate, ribs crossing on it from corner to corner, turned-up edges, handles of rope
        h.box(-.165, .165, -.25, .25, -.012, .0, 'paint', .006, T)
        for y, q in ((-.244, 1), (.244, 1)): h.box(-.165, .165, y - .006, y + .006, 0, .022, 'paint', 0, T)
        for x in (-.159, .159): h.box(x - .006, x + .006, -.25, .25, 0, .022, 'paint', 0, T)
        for x, y in ((-1, -1), (-1, 1), (1, -1), (1, 1)): h.beam(T @ V((x * .02, y * .04, .016)), T @ V((x * .150, y * .236, .010)), .014, .034, 'paint', .014, .022)
        h.box(-.060, .070, -.060, .060, .0, .030, 'paint', .010, T)
    else:                                                       # Brandt's, pressed out of one sheet: round corners, a raised rim, two shallow ribs to the socket, handles behind
        def plate(x, y, c): return [(-x + c, -y), (x - c, -y), (x, -y + c), (x, y - c), (x - c, y), (-x + c, y), (-x, y - c), (-x, -y + c)]
        h.prism(plate(.20, .29, .05), -.012, .004, 'paint', 'z', T); O, I = plate(.20, .29, .05), plate(.178, .268, .042)
        with h.levels(0, 1): h.sheet([T @ V((x, y, .020)) for x, y in O] + [T @ V((x, y, .020)) for x, y in I], [(i, (i + 1) % 8, 8 + (i + 1) % 8, 8 + i) for i in range(8)], .016, 'paint')
        for y in (-.10, .10): h.box(-.16, .16, y - .014, y + .014, .0, .014, 'paint', .004, T)
        h.box(-.06, .09, -.065, .065, .0, .026, 'paint', .010, T)
        for s in (-1, 1): h.sweep([T @ V(p) for p in ((-.19, s * .20, .01), (-.245, s * .19, .018), (-.245, s * .09, .018), (-.19, s * .08, .01))], .009, 'steel', 5)
    if british:
        for s in (-1, 1): h.sweep([T @ V(p) for p in ((-.08, s * .245, .01), (-.05, s * .315, .015), (.05, s * .315, .015), (.08, s * .245, .01))], .010, 'canvas', 4)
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
        h.lathe([(0, .056), (.008, .058), (.020, .030), (.036, .016)], 10, 'paint', at(p.x, p.y, 0, ry=-90))
    a, b = [knee.lerp(p, .62) for p in feet]; m = (a + b) / 2 - V((0, 0, .055)); h.sweep([a, a.lerp(m, .6) - V((0, 0, .012)), m, b.lerp(m, .6) - V((0, 0, .012)), b], .0055, 'steel', 4)                               # chain between the legs
    l = feet[1].lerp(knee, .52); h.tube(l, y + V((.0, .075, -.01)), .0095, 'steel', n=6); h.lathe([(-.015, .020), (.015, .020)], 8, 'steel', look(l, y + V((0, .075, 0))))                                  # the rod that levels it
    z = y + V((-.03, .085, .02)); h.box(z.x - .012, z.x + .012, z.y - .010, z.y + .010, z.z, z.z + .10, 'steel', .003); h.box(z.x - .035, z.x + .025, z.y - .022, z.y + .022, z.z + .09, z.z + .15, 'steel', .008); h.tube(z + V((-.055, 0, .165)), z + V((.045, 0, .165)), .013, 'steel', n=7)      # the sight
    with h.levels(3): h.beam(f, f + d * length, .098, .098, 'steel'); h.beam(knee - V((0, 0, .05)), c - n * .05, .05, .05, 'paint')
    with h.levels(2): h.beam(knee - V((0, 0, .05)), y, .045, .045, 'paint'); h.beam(y, c - n * .055, .08, .03, 'paint')
    e = f + d * length; g.place('muzzle', e, d)
    if bombs == 'tubes':
        P = lambda x, y, z, a: at(x, y, z, rz=a) @ at(0, 0, 0, ry=90)
        for x, y, z, a, n in ((-1.00, .50, .050, 4, 3), (-1.01, .49, .150, -3, 3), (-1.42, .28, .050, 62, 3)): tubes(h, P(x, y, z, a), n)                                            # they lie in stacks, bombs to the front
        tubes(h, at(-.56, .70, 0, rz=20), 1)
    else:
        mat = 'wood' if bombs == 'wood' else 'paint2'; body = 'bomb' if bombs == 'wood' else None; chest(h, at(-.76, .52, 0, rz=196), 4, mat, body); chest(h, at(-1.42, .36, 0, rz=-8), 0, mat, lid=False); h.box(-.262, .262, -.182, .182, .148, .160, mat, .003, at(-1.42, .36, 0, rz=-8))
        for i, (x, w, r) in enumerate(((-.20, 1.02, 70), (-.09, 1.05, 82))): shell(h, at(x, w, .042, rz=r), body=body)
    mortar_crew(g, e, (-1.02, 1.02, -48), (-1.6, -.7, 10), load='LoadLow' if e.z < .85 else 'Load'); return g.build()


def rm38():
    """The Soviet company mortar of 1938, 50 mm: 0.78 m over all, 12.1 kg (English Wikipedia). A smooth tube with a thin neck on a dished round plate, two legs with round feet, a cylinder of springs beside the tube; a flat case holds seven bombs, as "50mm Company Mortar M1938 (RM-38)"
    and "D50-3 Nr 205-1 (r)" on Commons show it. By eye after these."""
    g = Model('Mortar50Soviet', light_(mats.SOVIET), crew=2); h = g.part('hull')
    f = V((-.18, 0, .055)); d = V((cos(radians(58)), 0, sin(radians(58)))); n = V((-d.z, 0, d.x)); M = look(f, f + d); T = at(-.185, 0, .03, ry=-10)
    h.lathe([(-.010, .100), (.004, .112), (.012, .112), (.006, .095), (.012, .040), (.026, .034)], 16, 'paint', T @ at(0, 0, 0, ry=-90)); h.box(-.012, .012, -.085, .085, .004, .018, 'paint', 0, T); h.box(-.085, .085, -.012, .012, .004, .018, 'paint', 0, T)
    h.lathe([(-.020, .010), (-.010, .020), (.010, .020), (.025, .014), (.060, .014), (.066, .024), (.125, .026), (.130, .0305), (.735, .0305), (.735, .0256), (.62, .0256)], 14, 'steel', M, caps=(1, 0)); h.lathe([(.66, .0240), (.662, 0)], 9, 'bore', M, caps=(0, 0))
    for a in (.36, .53): h.lathe([(a, .038), (a + .030, .038)], 14, 'paint', M)
    c = f + d * .545; y = c - n * .065 - d * .02; h.turned(c - n * .052 + d * .02, c - n * .052 - d * .19, [(0, .012), (.06, .020), (.94, .020), (1, .012)], 'paint', 9); h.beam(c - n * .02, y, .040, .030, 'paint')
    h.tube(y + V((0, -.090, 0)), y + V((0, .090, 0)), .012, 'steel', n=8); h.lathe([(0, .028), (.030, .028)], 10, 'steel', look(y + V((0, .088, 0)), y + V((0, 1, 0)))); h.sweep([y + V((.0, -.05, 0)), y + V((.02, -.06, .02)), y + V((.02, -.10, .035))], .009, 'paint', 5); h.box(y.x - .02, y.x + .05, -.150, -.095, y.z + .02, y.z + .055, 'steel', .008)        # sight on its arm
    k = V((y.x + .055, 0, y.z - .17)); h.turned(k - (y - k).normalized() * .07, y, [(0, .016), (.62, .016), (.64, .010), (1, .010)], 'paint', 8); h.box(k.x - .022, k.x + .022, -.034, .034, k.z - .016, k.z + .018, 'paint', .006)
    for s in (-1, 1): p = V((k.x + .14, s * .22, .015)); h.turned(k + V((0, s * .025, 0)), p, [(0, .012), (.55, .012), (.57, .009), (1, .009)], 'paint', 7); h.lathe([(0, .034), (.006, .034), (.016, .012)], 10, 'paint', at(p.x, p.y, 0, ry=-90))
    with h.levels(2): h.beam(k, c - n * .03, .040, .035, 'paint')
    with h.levels(3): h.beam(f, f + d * .735, .062, .062, 'steel'); h.beam(k, c - n * .03, .035, .035, 'paint')
    g.place('muzzle', f + d * .735, d)
    K = at(-.80, .06, 0, rz=24)                                 # the case lies open, seven bombs side by side
    for q, z in ((0, .045), (.36, .030)): h.box(-.15, .15, q - .17, q + .17, .0, z, 'paint2', .014, K); h.box(-.135, .135, q - .155, q + .155, z - .003, z + .001, 'shade', 0, K)
    for i in range(6): bomb50(h, K @ at(.0, -.125 + .05 * i, .056, rz=180 * (i % 2)))
    bomb50(h, K @ at(.02, .36, .040, rz=90)); h.box(-.16, .16, .172, .186, .015, .030, 'steel', 0, K)
    mortar_crew(g, f + d * .735, load='LoadLow'); return g.build()


def bomb50(h, M, r=.0245, mat='steel'):
    h.lathe([(-r * 3.1, r * .40), (-r * 1.2, r * .40), (-r * .8, r * .55), (r * .3, r), (r * 1.1, r), (r * 2.3, r * .55), (r * 2.9, r * .28)], 8, mat, M)
    with h.levels(0, 1):
        for q in range(2): h.box(-r * 3.1, -r * 1.9, -r * .9, r * .9, -.001, .001, mat, 0, M @ at(0, 0, 0, rx=45 + 90 * q))


def two_inch():
    """The British platoon's 2-inch mortar, 51 mm: 0.53 m over all, with the great base plate of the first pattern some 10.7 kg (paradata.org.uk). No legs: one man lies or kneels behind and holds it by the canvas sleeve, his other hand at the trigger below; the bombs come in small triple tubes.
    By eye after "H11122", "2-inch mortar team of the 2nd Battalion, East Lancashire Regiment" (Imperial War Museums, on Commons); the great plate and its sight, which no picture showed, from memory."""
    g = Model('Mortar50British', light_(mats.BRITISH), crew=2); h = g.part('hull')
    f = V((-.12, 0, .070)); d = V((cos(radians(52)), 0, sin(radians(52)))); n = V((-d.z, 0, d.x)); M = look(f, f + d); T = at(-.13, 0, .025, ry=-5)
    h.box(-.115, .115, -.170, .170, -.010, .0, 'paint', .006, T)
    for s in (-1, 1): h.box(-.115, .115, s * .165 - .005, s * .165 + .005, 0, .016, 'paint', 0, T); h.prism([(-.060, 0), (.060, 0), (.022, .072), (-.022, .072)], s * .036 - .004, s * .036 + .004, 'paint', M=T)        # the yoke the breech swings in
    for y in (-.10, .10): h.box(-.105, .105, y - .008, y + .008, 0, .014, 'paint', 0, T)
    h.tube(f + V((0, -.050, 0)), f + V((0, .050, 0)), .012, 'steel', n=8); h.lathe([(-.028, .020), (-.022, .030), (.075, .030), (.085, .0335), (.110, .0335), (.112, .0292), (.478, .0292), (.480, .0320), (.500, .0320), (.500, .0258), (.40, .0258)], 14, 'steel', M, caps=(1, 0)); h.lathe([(.43, .0242), (.432, 0)], 9, 'bore', M, caps=(0, 0))
    h.lathe([(.175, .0325), (.180, .0345), (.330, .0345), (.335, .0325)], 12, 'canvas', M); h.sweep([M @ V(p) for p in ((.18, 0, .034), (.16, 0, .075), (.25, 0, .095), (.33, 0, .034))], .006, 'canvas', 4)
    h.sweep([M @ V(p) for p in ((.02, .030, 0), (.02, .055, .010), (.045, .070, .025))], .007, 'steel', 5); h.tube(M @ V((.045, .070, .010)), M @ V((.045, .070, .050)), .010, 'steel', n=6)                                   # trigger lever
    h.box(.120, .155, -.068, -.030, -.012, .028, 'steel', .005, M); h.tube(M @ V((.105, -.050, .036)), M @ V((.175, -.050, .036)), .010, 'steel', n=7)
    with h.levels(3): h.beam(f - d * .03, f + d * .50, .060, .060, 'steel')
    g.place('muzzle', f + d * .50, d)
    F = h.frame
    for x, y, z, a in ((-.92, .20, .031, 14), (-.93, .19, .093, 8), (-.86, -.06, .031, -20)): h.frame = at(x, y, z, rz=a) @ at(0, 0, 0, ry=90) @ Matrix.Diagonal((.62, .62, .62, 1)); tubes(h, Matrix.Identity(4))
    h.frame = F; bomb50(h, at(-.42, .20, .026, rz=60)); bomb50(h, at(-.36, .23, .026, rz=78)); mortar_crew(g, f + d * .50, load='LoadLow'); return g.build()


ALL = dict(french=lambda: stokes('MortarFrench', mats.FRENCH, 1.26, 63), british=lambda: stokes('MortarBritish', mats.BRITISH, 1.19, 60, True, 'tubes'), italian=lambda: stokes('MortarItalian', mats.ITALIAN, 1.15, 65, bombs='chest'), rm38=rm38, two_inch=two_inch)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])
