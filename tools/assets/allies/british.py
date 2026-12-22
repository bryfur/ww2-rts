"""What the British vehicles share: paint of 1939-40, the 2-pounder, the riveted cruiser turret, smoke dischargers, kit.

Paint: khaki green no. 3 with broad bands of dark green no. 4 over it, the scheme of the Army in France and at home in 1939-40
(Military Training Pamphlet no. 20 of 1939; from memory, the tones are ours)
"""
from kit import *; from fit import *; import mats

KHAKI, DARK = (.435, .415, .275), (.27, .31, .225)


def paint(seed=0.0, size=1.5, **k): return mats.camo([KHAKI, DARK], seed=seed, size=size, share=[.42], wear=.35, dust=.5, stretch=(1, 1, 2.0), wobble=.3, **k)


def pounder(b, x0=.10):
    """2-pounder: a thick collar, then a long thin barrel, 1.42 m from the trunnion"""
    barrel(b, [(x0, .075), (.36, .072), (.37, .052), (.60, .048), (.62, .036), (1.36, .028), (1.365, .038), (1.42, .038)], .020, 9)


def water_mg(m, length=.42, r=.045):
    """the water jacket of a Vickers, looking along x"""
    m.lathe([(r * .8, 0), (r, .02), (r, length - .02), (r * .8, length)], 8, 'x', caps=False); m.lathe([(r * .8, length), (.018, length + .004), (.018, length + .06), (0, length + .06)], 7, 'x', caps=False)


def discharger(m):
    """a pair of four-inch smoke dischargers, looking along x"""
    for y in (.06, -.06):
        with m.at((0, y, 0), ry=-20): m.lathe([(.035, -.18), (.035, -.02), (.055, 0), (.055, .22), (.045, .22)], 8, 'x'); 
        with m.at((0, y, 0), ry=-20), m.of('dark'), m.fine(): m.poly([(.221, .046 * math.cos(a), .046 * math.sin(a)) for a in (TAU * i / 7 for i in range(7))])


def cruiser_turret(M, dx=0.0, dz=0.0, cupola='flat', open_=True):
    """the riveted turret of the cruisers A9, A10 and A13. Measured on the A9: dx, dz shift it. Its ring is at x 0.17, y 0.05"""
    cx, cy, zb = .17 + dx, .04, 1.685 + dz
    t = M.part('turret', (cx, cy, zb), 'hull'); Z = lambda z: z + dz
    with t.at((cx, cy, 0)):
        X = lambda x: x - .17
        t.lathe([(.70, Z(1.655)), (.70, Z(1.70))], 20, caps=False)
        with t.core():
            f, m1, m2, r = (X(.785), .60, Z(2.33)), (X(.18), .575, Z(2.425)), (X(-.50), .575, Z(2.455)), (X(-.88), .57, Z(2.455))
            L = V((X(.90), .86, Z(1.69))); s0 = V((X(-.50), .86, Z(1.69))); s1 = V((X(-.50), .80, Z(1.85))); s2 = V((X(-.88), .78, Z(1.85)))
            for s in (1, -1):
                q = lambda p: (p[0], p[1] * s, p[2])
                with t.of(rivet=0): t.poly([q(L), q(s0), q(s1), q(s2), q(r), q(m2), q(m1), q(f)], flip=s < 0)
            t.quad((L.x, -.86, L.z), (L.x, .86, L.z), (f[0], .60, f[2]), (f[0], -.60, f[2]))
            for a, b in ((f, m1), (m1, m2), (m2, r)): t.quad((a[0], -a[1], a[2]), (a[0], a[1], a[2]), (b[0], b[1], b[2]), (b[0], -b[1], b[2]))
            t.quad((r[0], r[1], r[2]), (s2.x, s2.y, s2.z), (s2.x, -s2.y, s2.z), (r[0], -r[1], r[2])); t.quad((s2.x, s2.y, s2.z), (s1.x, s1.y, s1.z), (s1.x, -s1.y, s1.z), (s2.x, -s2.y, s2.z)); t.quad((s1.x, s1.y, s1.z), (s0.x, s0.y, s0.z), (s0.x, -s0.y, s0.z), (s1.x, -s1.y, s1.z))
        for s in (1, -1):                                               # rows of rivets along the edges
            n = (0, s, .37);
            for p, q in (((X(.86), .855, 1.73), (X(-.46), .855, 1.73)), ((X(.76), .625, 2.29), (X(-.84), .595, 2.41)), ((X(-.84), .755, 1.90), (X(-.84), .60, 2.40)), ((X(.83), .845, 1.75), (X(.745), .635, 2.28))):
                t.rivets((p[0], p[1] * s, Z(p[2])), (q[0], q[1] * s, Z(q[2])), n, .10, .04)
            with t.frame((X(-.30), s * .705, Z(2.12)), (1, 0, 0), n): t.box(-.10, .10, -.02, .02, 0, .02, False, .006); t.handle(.0, .16 * s, .20, .06)
        # the wide internal mantlet, bulging a little
        with t.at((X(.60), -.02, Z(2.09))), t.core(2): t.lathe([(0, -.45), (.26, -.445), (.285, -.42), (.285, .42), (.26, .445), (0, .45)], 9, 'y', a0=math.radians(20), a1=math.radians(155))
        with t.frame((X(.83), .62, Z(2.08)), (0, 1, 0), (1, 0, .2)): t.box(-.07, .07, -.10, .10, 0, .025, False, .008)
        z = Z(2.455)
        with t.at((X(-.27), -.39, z)):                                  # two flaps of the loader, right
            for x in (-.145, .145): t.panel(x - .135, x + .135, -.17, .17, .022, .012); t.handle(x, -.0, .12)
        if cupola == 'flat':
            with t.at((X(-.20), .24, z)):
                with t.core(2): t.hexa([(.38, -.38, 0), (.38, .38, 0), (-.38, .38, 0), (-.38, -.38, 0)], [(.36, -.36, .03), (.36, .36, .03), (-.36, .36, .03), (-.36, -.36, .03)], False)
                opening(t, [(.32, -.31), (.32, .31), (-.32, .31), (-.32, -.31)], .036)
                with t.at((0, 0, .034)):
                  for s in (1, -1): lid(t, [(.34, -.33), (.34, .33), (.02, .33), (.02, -.33)] if s > 0 else [(-.02, -.33), (-.02, .33), (-.34, .33), (-.34, -.33)], .345 * s, 100 if s > 0 else -100, .02)
        else:
            with t.at((X(-.32), .20, z - .005)):                        # the eight-sided cupola of the A13
                o = [(.36 * math.cos(TAU * (i + .5) / 8), .36 * math.sin(TAU * (i + .5) / 8)) for i in range(8)]
                with t.core(2): t.hexa([(x, y, 0) for x, y in o], [(x * .97, y * .97, .23) for x, y in o], False, False); t.poly([(x * .97, y * .97, .23) for x, y in o])
                for i in (0, 2, 4, 6):
                    a = TAU * i / 8
                    with t.frame((.332 * math.cos(a), .332 * math.sin(a), .13), (-math.sin(a), math.cos(a), 0), (math.cos(a), math.sin(a), .04)):
                        t.box(-.09, .09, -.035, .035, 0, .02, False, .006)
                        with t.of('glass'), t.drawn(): t.box(-.07, .07, -.02, .02, .02, .024)
                h = [(.30 * math.cos(TAU * (i + .5) / 8), .30 * math.sin(TAU * (i + .5) / 8)) for i in range(8)]
                if open_:
                    opening(t, h, .236)
                    with t.at((0, 0, .235)): lid(t, [(.003, -.277)] + h[6:] + h[:2] + [(.003, .277)], .28, 105, .02); lid(t, [(-.003, .277)] + h[2:6] + [(-.003, -.277)], -.28, -105, .02)
                else: t.disc(.2, .02)
        for x, y in ((X(.62), .52), (X(-.74), .50), (X(.62), -.52), (X(-.74), -.50)):
            with t.at((x, y, z - .02 if x < 0 else Z(2.35))): eye(t, .03)
        with t.at((X(-1.0), .0, Z(2.40))):                              # aerial on its bracket
            t.box(-.12, .12, -.10, .10, -.02, .0); t.lathe([(.07, 0), (.06, .05), (.045, .06), (.06, .12), (.03, .16), (0, .17)], 8)
            with t.fine(): t.tube([(-.10, .08, -.01), (.115, .08, -.45)], .01, 3); t.tube([(-.10, -.08, -.01), (.115, -.08, -.45)], .01, 3)
            with t.of('steel'), t.fine(): t.tube([(0, 0, .16), (0, 0, 1.5)], .005, 3)
        with t.frame((X(-.05), -.80, Z(1.95)), (1, 0, 0), (0, -1, .37)):
            with t.at((.12, 0, .06)): discharger(t)
    tx, tz = .60 + dx, 2.065 + dz
    g = M.part('gun', (tx, cy, tz), 'turret')
    with g.at((tx, cy, tz)):
        g.lathe([(.30, -.24), (.30, .14)], 6, 'y', a0=math.radians(58), a1=math.radians(118), caps=False)
        for y, f in ((-.24, 0), (.14, 1)): g.poly([(x, y, zz) for x, zz in circle(.30, 6, a0=math.radians(-28), a1=math.radians(32))], flip=bool(f))
        with g.at((.27, -.34, .10)): g.box(0, .06, -.08, .08, -.08, .08); g.lathe([(.055, .05), (.05, .22), (.02, .23), (0, .23)], 8, 'x')
        g.box(.28, .46, -.17, -.01, -.075, .08)
    b = M.part('barrel', (tx, cy - .09, tz), 'gun', recoil=.25)
    with b.at((tx, cy - .09, tz)): pounder(b, .30)
    M.place('muzzle', (tx + 1.42, cy - .09, tz), 'gun'); M.place('muzzle_mg', (tx + .5, cy - .34, tz + .1), 'gun'); M.place('hatch_commander', (X(-.20) + cx if cupola == 'flat' else X(-.32) + cx, cy + .22, z + (.03 if cupola == 'flat' else .23)), 'turret')
