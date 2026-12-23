"""The two trench mortars of 1916 that the German infantry's 13th companies still drew behind horses in 1936, until the infantry guns came.
Measures (English Wikipedia, "7.58 cm Minenwerfer" and "17 cm mittlerer Minenwerfer"):
  7.58 cm leichter Minenwerfer n.A.: barrel 0.41 m, shell 4.6 kg, a round platform on which it turns all round, wheels put on for the road. 17 cm mittlerer Minenwerfer n.A.: barrel 0.765 m, 483 kg, +45 to +90; for firing the wheels came off.
Read off photographs on Commons:
  light: "111-SC-19295" and "111-SC-30168" (US National Archives, 1918: the captured ones at Langres and Mehun). No scale in them; taken from the thickness of the barrel (guessed 0.105 m): wheels 0.70 m with ten spokes, platform 0.90 m across.
  medium: "111-SC-33707" from behind, "111-SC-33729" beside three soldiers (a man of 1.78 m with his cap gives 212 pixels a metre: wheels 1.02 m with ten spokes, the muzzle 1.55 m up on its wheels, the pole ends 2.2 m behind the axle),
  "Bundesarchiv Bild 102-10891" (the Reichswehr on the march, 1930, the piece backwards behind its limber), "17cmMinenwerferAWM-1-Brightened" and "17cmMinenwerferHill60".
Guessed: that three recoil cylinders lie round each barrel (never more than three are to be seen), that the wheels come off with their axle in one piece and stand aside, the tracks (1.0 and 1.2 m), the number of men, the shades; the coat of three colours is that of a-axis."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from wagons import stuffs
from aa import trailer
import mats, check
COAT = ((.335, .378, .305), [((.530, .460, .325), .36, 1.1), ((.368, .290, .235), .30, 1.1)])          # tools/assets/axis/colours.py by way of early_guns.py, in smaller patches


def mine(h, M, r, l, mat='paint2', n=10):
    """A shell, driving bands and pointed head, x to its point."""
    h.lathe([(0, r * .97), (l * .07, r * 1.03), (l * .11, r), (l * .68, r), (l * .86, r * .62), (l * .90, r * .40), (l, r * .14)], n, mat, M)


def cylinders(h, M, dist, r, a, b, turns, cap='steel'):
    """Recoil cylinders along the barrel."""
    for q in turns: h.lathe([(a - r * .5, r * .55), (a, r * .85), (a + .01, r), (b - .02, r), (b, r * .80), (b + r * .35, r * .50)], 8, 'paint', M @ at(0, dist * cos(radians(q)), dist * sin(radians(q))))


def light():
    g = Model('Minenwerfer76', stuffs(*COAT), crew=5); L = .16; h = g.part('hull', stow=[0, 0, L, 0, 0, 0]); D = .45
    # The platform: a shallow drum with a flange, three rope hooks and handles on its rim; on it the ring that turns
    h.lathe([(0, D - .035), (.012, D - .02), (.085, D), (.120, D), (.128, D - .015), (.128, D - .05)], 24, 'paint', at(0, 0, 0, ry=-90)); h.lathe([(.110, .385), (.140, .385), (.150, .365), (.150, .30)], 20, 'paint2', at(0, 0, 0, ry=-90))
    for a in (25, 90, 155, 205, 270, 335):
        c, s = cos(radians(a)), sin(radians(a)); T = at(c * D, s * D, .070, rz=a); h.sweep([T @ V(p) for p in ((-.01, -.055, .02), (.028, -.048, .0), (.028, .048, .0), (-.01, .055, .02))], .008, 'steel', 4)
    e = 62; d = V((cos(radians(e)), 0, sin(radians(e)))); n = V((-d.z, 0, d.x)); f = V((-.085, 0, .335)); M = look(f, f + d)
    # The frame: two rails from the shaft behind up to the collars of the barrel
    P = V((-.235, 0, .205)); h.tube(P - V((0, .165, 0)), P + V((0, .165, 0)), .019, 'steel', n=9)
    for s in (-1, 1):
        h.prism([(-.32, .145), (-.15, .145), (-.20, .235), (-.27, .235)], s * .135, s * .155, 'paint'); top = f + d * .30 + V((0, s * .105, 0)) + n * .005; h.beam(P + V((0, s * .105, 0)), top, .022, .075, 'paint', .022, .050); h.rivets([(P.lerp(f + d * .30, q) + V((0, s * .117, 0))) for q in (.25, .65)], (0, s, 0), .008, 'paint')
    h.box(-.33, -.12, -.17, .17, .140, .152, 'paint', .004)
    h.lathe([(-.105, .040), (-.095, .062), (.0, .066), (.02, .060), (.03, .0525), (.40, .0525), (.41, .050), (.41, .0385), (.26, .0385)], 16, 'steel', M, caps=(1, 0)); h.lathe([(.29, .0378), (.292, 0)], 10, 'bore', M, caps=(0, 0))
    cylinders(h, M, .098, .036, -.02, .345, (0, 90, 180))
    for a in (.045, .265):                                      # collars that hold all four together
        h.lathe([(a, .068), (a + .030, .068)], 16, 'paint', M); h.box(a, a + .030, -.132, .132, -.020, .020, 'paint', .006, M); h.box(a, a + .030, -.022, .022, .04, .134, 'paint', .006, M)
        for q in (0, 90, 180): h.lathe([(a, .041), (a + .030, .041)], 9, 'paint', M @ at(0, .098 * cos(radians(q)), .098 * sin(radians(q))))
    # In front the screw for the height under its leather sleeve
    b = V((.205, 0, .150)); t = f + d * .17 - n * .075; h.lathe([(0, .062), (.02, .066), (.11, .046), (.13, .040)], 10, 'paint', look(b, t)); h.lathe([(.12, .036), (.15, .044), (.18, .036), (.21, .043), (.24, .035), ((t - b).length - .02, .030)], 10, 'leather', look(b, t)); h.tube(t - V((0, .06, 0)), t + V((0, .06, 0)), .014, 'steel', n=7)
    h.handwheel((.205, .150, .235), (0, 1, 0), .062, 'steel', 3, 10); h.tube((.205, .04, .225), (.205, .150, .235), .012, 'steel', n=6); h.handwheel((-.02, .215, .245), (0, 1, 0), .055, 'steel', 3, 9); h.tube((-.02, .10, .20), (-.02, .215, .245), .012, 'steel', n=6); h.box(-.06, .02, .10, .16, .15, .235, 'paint2', .010)
    S = f + d * .10 + V((0, .165, 0)); h.box(S.x - .035, S.x + .035, .125, .195, S.z - .02, S.z + .07, 'paint2', .008); h.tube(S + V((-.04, .02, .09)), S + V((.05, .02, .09)), .015, 'steel', n=7); h.tube(S + V((0, .01, .06)), S + V((0, .02, .09)), .012, 'steel', n=6)          # level and sight
    h.sweep([M @ V(p) for p in ((.27, 0, .135), (.25, 0, .165), (.33, 0, .175), (.345, 0, .135))], .007, 'steel', 5)
    with h.levels(2, 3): h.lathe([(0, D - .02), (.13, D - .02)], 9, 'paint', at(0, 0, 0, ry=-90)); h.beam(f - d * .08, f + d * .39, .255, .15, 'paint', .235, .13)
    with h.levels(3): h.beam(P, f + d * .1, .20, .10, 'paint'); h.beam(b, t, .08, .08, 'leather')
    g.place('muzzle', f + d * .41, d)
    R, TR = .35, .50
    def axle(p):
        p.tube((0, -TR + .03, R), (0, TR - .03, R), .024, 'steel', n=8)
        for s in (-1, 1): p.box(-.05, .05, s * .36, s * .42, R - .05, R + .045, 'paint', .008); p.sweep([(0, s * .38, R - .03), (-.25, s * .22, R - .02), (-.60, s * .035, R + .02)], .017, 'paint', 6)
        p.turned((-.45, 0, R + .01), (-1.55, 0, R + .10), [(0, .026), (.80, .024), (1, .022)], 'wood', 7); p.box(-1.60, -1.53, -.022, .022, R + .075, R + .125, 'steel', .005); p.ring((-1.65, 0, R + .10), (0, 0, 1), .040, .012, 'steel', 10, 4)
        p.tube((-1.30, 0, R + .06), (-1.33, 0, .0), .014, 'wood', n=6)
    trailer(g, (-1.75, -1.35, -24), (0, 0, 0), R, TR, .07, axle, lambda w: wood_wheel(w, R, .060, 'woodpaint', 10, .060, .20, spoke=.036, felloe=.052), (-1.65, 0, R + .10))
    K = at(-.62, .72, 0, rz=10); h2 = g.part('trail_ammo', (0, 0, 0), 'hull', stow=[0, 0, -4, 0, 0, 0])
    h2.box(-.21, .21, -.12, .12, 0, .10, 'wood', .008, K); h2.box(-.19, .19, -.10, .10, .096, .101, 'shade', 0, K)
    for i in range(4):
        for j in range(2): mine(h2, K @ at(-.135 + .09 * i, -.05 + .10 * j, .03, ry=-90), .0365, .33, n=7)
    for x, y, a in ((-.95, .50, 30), (-.98, .60, 18)): mine(h2, at(x, y, .038, rz=a), .0365, .33, n=7)
    mortar_crew(g, f + d * .41, (-1.05, .98, -40), (-1.3, -.55, 10), (-2.1, .35, 0), load='LoadLow'); return g.build()


def medium():
    g = Model('Minenwerfer170', stuffs(*COAT), crew=6); L = .16; h = g.part('hull', stow=[0, 0, L, 0, 0, 0]); H = .33
    # The bed: a riveted box, sloped behind and shod with a blade; across its front a beam with eyes for ropes, along its sides the carrying poles
    h.prism([(.40, 0), (.40, H), (-.98, H), (-1.17, H - .10), (-1.17, .03), (-1.13, 0)], -.37, .37, 'paint'); h.box(.40, .47, -.52, .52, .12, .27, 'paint', .012); h.box(-1.185, -1.165, -.46, .46, -.02, .30, 'paint', .004)
    for y in (-.46, .46): h.lathe([(0, .036), (.055, .036)], 7, 'paint', look((.465, y, .195), (1.5, y, .195)), caps=(1, 0)); h.lathe([(.055, .024), (.056, 0)], 6, 'bore', look((.466, y, .195), (1.5, y, .195)), caps=(0, 0))
    for s in (-1, 1):
        boltline(h, (.34, s * .37, H - .035), (-.94, s * .37, H - .035), 10, (0, s, 0), .011)
        h.turned((.43, s * .455, H + .01), (-1.05, s * .455, H + .01), [(0, .032), (1, .032)], 'steel', 7); h.box(-.10, -.02, s * .37, s * .47, H - .06, H + .03, 'paint', .006); h.box(-.86, -.78, s * .37, s * .47, H - .06, H + .03, 'paint', .006)
        h.sweep([(-1.10, s * .33, H - .03), (-1.22, s * .33, H + .03), (-1.26, s * .33, H - .06), (-1.19, s * .33, H - .11)], .014, 'steel', 5)
    boltline(h, (-1.187, -.42, .05), (-1.187, .42, .05), 6, (-1, 0, 0), .012)
    # The turning plate and the two cheeks, straight in front, a long curve behind, a flange riveted on their edge
    h.lathe([(0, .335), (.022, .335), (.030, .30)], 16, 'paint2', at(-.10, 0, H, ry=-90)); T = V((-.10, 0, .98))
    side = [(.17, H + .03), (.15, H + .10), (-.03, .90), (-.045, 1.03), (-.155, 1.03), (-.175, .90), (-.24, .74), (-.36, .56), (-.52, .44), (-.66, H + .07), (-.66, H + .03)]
    for s in (-1, 1):
        h.prism(side, s * .195, s * .215, 'paint'); w = side[1:-1]
        h.sheet([V((x, s * y, z)) for x, z in w for y in (.180, .245)], [((2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) if s > 0 else (2 * i + 2, 2 * i + 3, 2 * i + 1, 2 * i)) for i in range(len(w) - 1)], .012, 'paint'); h.box(-.66, .17, s * .185, s * .275, H + .022, H + .038, 'paint', .003)
        h.beam((-.06, s * .222, .88), (-.05, s * .222, H + .04), .018, .05, 'paint'); h.lathe([(0, .075), (.030, .075), (.045, .055)], 10, 'steel', look(T + V((0, s * .20, 0)), T + V((0, s * 2, 0))))
    e = 60; d = V((cos(radians(e)), 0, sin(radians(e)))); n = V((-d.z, 0, d.x)); f = T - d * .34; M = look(f, f + d)
    h.lathe([(-.055, .070), (-.045, .105), (.0, .118), (.05, .122), (.09, .115), (.10, .108), (.765, .106), (.765, .0855), (.45, .0855)], 14, 'steel', M, caps=(1, 0)); h.lathe([(.52, .0845), (.522, 0)], 9, 'bore', M, caps=(0, 0))
    cylinders(h, M, .165, .056, .03, .61, (90, 210, 330))
    for a in (.15, .46):                                        # the cradle's two bands
        h.lathe([(a, .128), (a + .055, .128)], 12, 'paint', M)
        for q in (90, 210, 330): B = M @ at(0, .165 * cos(radians(q)), .165 * sin(radians(q))); h.lathe([(a, .064), (a + .055, .064)], 9, 'paint', B); h.box(a, a + .055, -.05, .05, -.05, .0, 'paint', .006, M @ at(0, 0, 0, rx=q - 90) @ at(0, 0, .165))
    h.box(.20, .46, -.185, .185, -.045, .045, 'paint', .02, M)
    # Sight and arc at the left, wheels for height and side
    c = T + V((0, .285, 0)); h.sweep([c + V((.135 * cos(radians(q)), 0, .135 * sin(radians(q)))) for q in range(-20, 201, 44)], 0.016, 'steel', 4); h.tube(T + V((0, .24, 0)), c, .030, 'steel', n=8); h.box(c.x - .03, c.x + .03, c.y - .03, c.y + .05, c.z - .03, c.z + .10, 'paint2', .008); h.tube(c + V((-.10, .03, .12)), c + V((.09, .03, .12)), .022, 'steel', n=8)
    h.handwheel((-.30, .355, .70), (0, 1, 0), .095, 'steel', 3, 8); h.tube((-.30, .20, .70), (-.30, .355, .70), .016, 'steel', n=6); h.box(-.36, -.24, .215, .27, .63, .77, 'paint2', .012)
    h.handwheel((-.86, .10, H + .20), (-1, 0, .25), .090, 'steel', 3, 8); h.beam((-.80, .10, H), (-.84, .10, H + .19), .05, .04, 'paint'); h.lathe([(0, .050), (.035, .046), (.040, .020)], 11, 'steel', at(-.80, -.12, H, ry=-90)); h.lathe([(0, .046), (.06, .040), (.061, .028)], 11, 'steel', at(-1.02, -.20, H - .04, ry=-90)); h.lathe([(0, .046), (.06, .040), (.061, .028)], 11, 'steel', at(-1.02, .20, H - .04, ry=-90))
    with h.levels(2, 3): h.beam(f - d * .03, f + d * .75, .36, .33, 'steel', .28, .26)
    with h.levels(3): h.box(-1.17, .42, -.38, .38, .0, H, 'paint'); h.hexa([(-.62, -.22, H), (.16, -.22, H), (.16, .22, H), (-.62, .22, H)], [(-.18, -.22, 1.0), (-.03, -.22, 1.0), (-.03, .22, 1.0), (-.18, .22, 1.0)], 'paint')
    g.place('muzzle', f + d * .765, d)
    R, TR = .51, .60
    def axle(p):
        p.tube((0, -TR + .04, R), (0, TR - .04, R), .034, 'steel', n=9)
        for s in (-1, 1): p.box(-.07, .07, s * .39, s * .47, R - .08, R + .06, 'paint', .010); p.sweep([(0, s * .43, R - .03), (-.62, s * .42, R - .04), (-1.18, s * .30, R - .03), (-1.30, s * .05, R - .04)], .024, 'paint', 6)
        p.turned((-1.22, 0, R - .03), (-2.20, 0, R - .06), [(0, .036), (.015, .050), (.25, .046), (.28, .036), (1, .032)], 'steel', 8); p.box(-2.27, -2.17, -.030, .030, R - .09, R - .03, 'steel', .006); p.ring((-2.33, 0, R - .06), (0, 0, 1), .052, .016, 'steel', 10, 4)
        p.sweep([(-1.45, 0, R - .05), (-1.62, 0, R - .22), (-1.80, 0, .10), (-1.86, 0, .0)], .016, 'steel', 6)
    trailer(g, (-2.4, -1.75, -20), (0, 0, 0), R, TR, .09, axle, lambda w: wood_wheel(w, R, .085, 'woodpaint', 10, .085, .28, spoke=.052, felloe=.075), (-2.33, 0, R - .06))
    h2 = g.part('trail_ammo', (0, 0, 0), 'hull', stow=[0, 0, -4, 0, 0, 0])
    for x, y in ((-.95, .95), (-1.18, .84), (-1.12, 1.10)): mine(h2, at(x, y, 0, ry=-90), .0845, .66, n=9)
    M2 = at(-1.62, .62, .088, rz=64); mine(h2, M2, .0845, .66, n=9); h2.box(-.02, .30, -.05, .05, -.088, -.070, 'wood', 0, M2)
    mortar_crew(g, f + d * .765, (-1.55, 1.38, -40), (-1.65, -.62, 10), (-2.3, .35, 0), (-2.9, 1.2, 0), load='LoadHigh', lay='Serve'); return g.build()


ALL = dict(light=light, medium=medium)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])
