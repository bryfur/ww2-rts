"""Guns and howitzers of France, Britain and Italy that had no model of their own, and the Brixia mortar.
Measures (English Wikipedia unless said otherwise):
  75 mm M 1919 Schneider: barrel 1.39 m (18.6 calibres), 660 kg in position, -10 to +40, box trail; by eye after "French Schneider 75mm Mountain Gun 20181020" and the gun of the Athens War Museum (Commons).
  QF 18-pounder: 83.8 mm, gun 2.46 m over all, 1282 kg, width 1.91 m, track 1.60 m, wheels 1.42 m, Mk II: one tube for a trail, -5 to +16; the shield, the bore's height and the wound springs after the plates of the handbook of 1913 and the gun in
  "18 pounder mark II QF field gun, British, 1915", all on Commons. Rubber tyres came between the wars; year and size of the wheels from memory.
  QF 4.5-inch howitzer: 114 mm, barrel 1.78 m with the breech, 1365 kg, width 1.92 m, box trail, -5 to +45; shield and cradle by eye after "4.5 inch howitzer, British, dated 1914" (Commons).
  75/27 Mod. 11 (Deport): split trail, barrel 2.13 m, 1076 kg, -15 to +65 (from memory); trough, shield and hood by eye after "75-mm-Cannone da 75-27 Front left view" and the gun of the Adamello museum (Commons).
  75/13 is Skoda's mountain gun of 1915, 100/17 Skoda's howitzer of 1914: the models of field.py in Italian paint.
  Breda 20/65 Mod. 35: barrel 1.30 m, 307 kg in position, -10 to +80, flat trays of 12 rounds (from memory); shapes by eye after "D50-2 Nr 282 (i)", "Flak30-sbaudia", "Cannone Mitragliera da 20mm mod.35" and "Australian Breda Model 35" (Commons).
  Brixia Mod. 35, 45 mm: barrel 0.26 m, 15.5 kg, two men (Wikipedia); frame, cushion and bombs by eye after "Mortaio Brixia Mod. 35", "D50-3 Nr 159 (i)" and "Brixia 45mm grenade" on Commons."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from wagons import stuffs
from field import shield, axle, box_trail, sight, wheels_of_hand, small_gun, geb15, skoda, PLACES
from at2 import light
from aa import ring_sight, ammo, trailer
from infantry import light_
import mats, check, field


def m1919():
    """France's mountain gun: low spoked wheels, a cradle as long as the barrel, a shield that bulges forward below like a mudguard and stands up behind it in two leaves with a gap for the gun."""
    R = .46; flat, field.shield = field.shield, lambda *a, **k: shield(*a, **dict(k, studs=()))      # its rivets are for flat plates
    try: return small_gun('Mountain75French', stuffs(mats.FRENCH), R, .50, .76, .80, 1.39, [(-.40, .088), (.02, .086), (.06, .070), (.74, .055), (.76, .065), (.79, .065), (.80, .058)], .0375, 2.05, [(.30, .47, .43), (.60, .49, .43), (.80, .41, .43), (.93, .24, .43), (.97, .20, .43), (1.34, .125, .40)], None,
                     lambda w: wood_wheel(w, R, .06, 'woodpaint', 12, .075, .26, felloe=.06, spoke=.042), (-.50, .76, .095, -.24, -.085), (-10, 40), spade=(.18, .20), join=1.34)
    finally: field.shield = flat


def qf18(name='Field18pdrTyres', tyres=True):
    """The British field gun of 1904: the recuperator lies ON the barrel, wound with rope; a single tube for a trail; a broad upright shield."""
    R, TR, Z = (.46, .80, .86) if tyres else (.71, .80, 1.05); g = Model(name, stuffs(mats.BRITISH), crew=6); g.materials['rope'] = lambda: mats.mat.rope((.55, .52, .40)); h = g.part('hull'); d = Z - 1.05
    axle(h, R, TR, .042); h.box(-.15, .13, -.17, .17, R - .07, R + .10, 'paint', .02)
    for s in (-1, 1): h.prism([(-.24, R + .05), (.14, R + .05), (.09, Z - .05), (-.09, Z - .05), (-.22, Z - .15)], s * .125, s * .148, 'paint'); h.tube((-.01, s * .11, Z - .09), (-.01, s * .18, Z - .09), .045, 'steel', n=8)
    x = lambda z: .31 - (z - .5) * .10
    shield(h, [(z + d, x(z), w) for z, w in ((.50, .64), (.80, .73), (1.36, .73), (1.44, .73), (1.50, .69), (1.53, .62))], .17, 1.36 + d, studs=(.30, .85))
    h.sheet([(.40, -.52, .20 + d * .3), (.40, .52, .20 + d * .3), (.31, .54, .515 + d), (.31, -.54, .515 + d)], [(0, 1, 2, 3)], .006, 'paint'); h.box(x(1.0) - .10, x(1.0) - .01, .40, .60, 1.06 + d, 1.26 + d, 'paint2', .01)
    for s in (-1, 1): h.beam((x(1.2) - .015, s * .50, 1.22 + d), (-.10, s * .22, R + .06), .025, .025, 'paint'); h.beam((.0, s * (TR - .14), R + .02), (-1.05, s * .08, R - .22 * (R / .71)), .030, .030, 'steel')
    h.box(0, .006, -.055, .055, -.05, .05, 'bore', M=look((x(1.2) + .004, .31, 1.20 + d), (x(1.2) + 1.004, .31, 1.30 + d))); h.box(x(.8) + .006, x(.8) + .09, -.62, -.40, .68 + d, .92 + d, 'paint2', .01)
    wheels_of_hand(h, -.42, .29, Z - .20, .10); sight(h, -.34, .23, Z + .0, Z + .33)
    e = g.part('gun', (-.01, 0, Z - .09), 'hull', arc=[-5, 16])
    for s in (-1, 1): e.box(-.80, 1.02, s * .072, s * .105, Z - .17, Z - .07, 'paint', .012)
    e.box(-.80, 1.02, -.09, .09, Z - .185, Z - .165, 'paint2')
    ribs = [(q, r) for k in range(18) for q, r in ((-.42 + .082 * k, .066), (-.395 + .082 * k, .071), (-.363 + .082 * k, .071))]
    e.lathe([(-.50, .050), (-.48, .070), (-.44, .070)] + ribs + [(1.07, .070), (1.12, .072), (1.16, .045)], 11, 'rope', at(0, 0, Z + .165))         # springs in their casing, wound with rope
    e.box(1.10, 1.22, -.085, .085, Z + .080, Z + .270, 'paint', .012)                                                     # the box over its front end
    for a in (-.44, .30, .94): e.lathe([(a, .080), (a + .045, .080)], 12, 'paint', at(0, 0, Z + .165)); e.box(a, a + .045, -.085, .085, Z - .10, Z + .16, 'paint', .015)
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=1.05); k = 1.70 - 2.44
    barrel(b, 0, Z, [(k + .05, .098), (.10, .094), (.14, .084), (1.52, .060), (1.56, .072), (1.69, .072), (1.70, .064)], 'paint', .042, 14)
    b.box(k, k + .26, -.115, .115, Z - .11, Z + .11, 'paint', .03); b.lathe([(-.03, .05), (0, .08)], 11, 'steel', at(k, 0, Z)); b.beam((k + .02, -.11, Z + .03), (k - .04, -.20, Z + .12), .028, .03, 'steel'); b.box(k + .04, k + .16, -.03, .03, Z + .10, Z + .20, 'paint', .01); g.place('muzzle', (1.70, 0, Z), parent='barrel')
    if tyres: wheels(g, lambda w: tyre_wheel(w, R, .20, rim=.58, holes=8, cap=.075), TR, R)
    else: wheels(g, lambda w: wood_wheel(w, R, .075, 'woodpaint', 12, .095, .28, spoke=.054), TR, R)
    L = 2.72; foot = .08; mid = lambda q: R + .02 + (foot + .05 - R - .02) * (-.10 - q) / (L - .10)
    def draw(t):
        t.turned((-.02, 0, mid(-.06)), (-L, 0, foot + .05), [(0, .085), (.04, .082), (.92, .064), (1, .064)], 'paint', 12)
        with t.levels(3): t.beam((0, 0, R), (-L, 0, foot + .04), .15, .15, 'paint')
        for q in (-.75, -1.45, -2.2): t.lathe([(-.03, .090), (.03, .090)], 12, 'paint', look((q, 0, mid(q)), (q - 1, 0, mid(q - 1))))
        for s in (-1, 1): seat(t, (-.80, s * .42, R + .06 if not tyres else R + .16), .15, 'leather', (-.72, s * .07, mid(-.72))); t.sweep([(-L + .62, s * .06, mid(-L + .6)), (-L + .60, s * .17, mid(-L + .6) + .02), (-L + .28, s * .17, mid(-L + .3) + .02), (-L + .26, s * .06, mid(-L + .3))], .012, 'steel', 5)
        t.box(-L - .06, -L + .16, -.10, .10, foot - .02, foot + .12, 'paint', .015); dished(t, -L - .02, foot + .02, .27, .27, back=.14, t=.012); t.beam((-L - .04, 0, foot + .06), (-L - .15, 0, foot + .06), .07, .05, 'steel'); t.ring((-L - .22, 0, foot + .06), (0, 0, 1), .06, .020, 'steel', 12, 5)
        t.beam((-L + .14, 0, foot + .11), (-L - .02, 0, foot + .24), .035, .035, 'wood')
    one_trail(g, R, L, draw, eye=(-L - .22, 0, foot + .06), rise=.60)
    crew(g, *PLACES[:6], clips=('ServeLow', 'ServeLow', 'LoadLow') if Z < .85 else None); return g.build()


def how45(name='Howitzer114Tyres', tyres=True, long=False):
    """The field howitzer beside it: a short thick barrel over a long cradle, a trail like a narrow box, open in front so that the breech can come down.
    long: the 18/25-pounder, the new barrel (87.6 mm, 2.35 m: 28 calibres, Wikipedia; without its later brake) on the box-trailed carriage of the last 18-pounders, with their tyres; its cradle by eye."""
    R, TR, Z = (.46, .80, .82) if tyres else (.71, .80, 1.00); g = Model(name, stuffs(mats.BRITISH), crew=6); h = g.part('hull'); d = Z - 1.0
    axle(h, R, TR, .045); h.box(-.16, .13, -.20, .20, R - .08, R + .10, 'paint', .02)
    for s in (-1, 1): h.prism([(-.36, R + .02), (.16, R + .02), (.10, Z - .04), (-.10, Z - .0), (-.34, Z - .16)], s * .165, s * .19, 'paint'); h.tube((-.02, s * .14, Z - .05), (-.02, s * .23, Z - .05), .055, 'steel', n=8)
    x = lambda z: .30 - (z - .5) * .10 - max(0, z - 1.16) * .50                  # upright to above the barrel, then leaning back
    shield(h, [(z + d, x(z), w) for z, w in ((.50, .58), (.86, .68), (1.16, .68), (1.32, .66), (1.50, .56), (1.54, .50))], .20, 1.32 + d, studs=())
    h.sheet([(.39, -.52, .20 + d * .3), (.39, .52, .20 + d * .3), (.30, .54, .495 + d), (.30, -.54, .495 + d)], [(0, 1, 2, 3)], .006, 'paint')
    for s in (-1, 1): h.beam((x(1.14) - .015, s * .50, 1.14 + d), (-.14, s * .26, R + .06), .026, .026, 'paint'); h.beam((x(1.14) + .02, s * .40, 1.12 + d), (.26, s * .24, R - .05), .030, .030, 'paint'); h.tube((x(1.16) + .01, s * .30, 1.165 + d), (x(1.16) + .01, s * .60, 1.165 + d), .013, 'steel', n=5)
    h.box(0, .006, -.055, .055, -.05, .05, 'bore', M=look((x(1.2) + .004, .33, 1.18 + d), (x(1.2) + 1.004, .33, 1.32 + d)))
    wheels_of_hand(h, -.46, .32, Z - .20, .11); sight(h, -.36, .27, Z + .02, Z + .37)
    e = g.part('gun', (-.02, 0, Z - .05), 'hull', arc=[-5, 37 if long else 45]); u = .24 if long else 0; e.box(-.60, .98 + u, -.125, .125, Z - .31 + u * .3, Z - .10, 'paint', .035); e.box(.955 + u, .985 + u, -.140, .140, Z - .32 + u * .3, Z - .085, 'paint', .02); e.lathe([(.96 + u, .075), (1.03 + u, .075), (1.06 + u, .045)], 10, 'steel', at(0, 0, Z - .20))
    if not long: e.lathe([(-.55, .06), (.86, .06), (.90, .035)], 10, 'paint', at(0, 0, Z - .31))
    for a in (-.42, .12, .62): e.box(a, a + .055, -.128, .128, Z - .24, Z - .02, 'paint2', .015)
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.95); mu = 1.62 if long else .92; k = mu - (2.47 if long else 1.78)
    barrel(b, 0, Z, [(k + .05, .110), (.16, .108), (.20, .092), (1.46, .064), (1.49, .076), (1.60, .076), (1.62, .068)] if long else [(k + .05, .120), (.02, .118), (.06, .100), (.78, .084), (.80, .096), (.90, .096), (.92, .088)], 'paint', .0438 if long else .057, 16)
    b.box(k, k + .28, -.140, .140, Z - .14, Z + .13, 'paint', .035); b.box(k + .06, k + .19, -.165, .150, Z - .07, Z + .07, 'steel', .01); b.beam((k + .10, -.15, Z + .06), (k + .02, -.22, Z + .18), .03, .033, 'steel'); b.box(k + .10, .56, -.045, .045, Z - .15, Z - .08, 'paint2'); g.place('muzzle', (mu, 0, Z), parent='barrel')
    if tyres: wheels(g, lambda w: tyre_wheel(w, R, .20, rim=.58, holes=8, cap=.075), TR, R)
    else: wheels(g, lambda w: wood_wheel(w, R, .075, 'woodpaint', 12, .095, .28, spoke=.054), TR, R)
    box_trail(g, R, -.05, 2.66, .23, .12, .22, .13, rise=.60, open_=1.05, spade=(.27, .27)); crew(g, *PLACES[:6], clips=('ServeLow', 'ServeLow', 'LoadLow') if Z < .85 else None); return g.build()


def c7527():
    """Deport's gun, the first with two legs to its trail: the great recuperator keeps its low angle under the axle's beam while the barrel climbs over it; long thin legs, nailed to the ground with driven spades."""
    R, Z = .65, 1.02
    g, h = light('Field75Italian', stuffs(mats.ITALIAN), R, .74, Z, lambda w: wood_wheel(w, R, .07, 'woodpaint', 12, .09, .34, spoke=.052), 1.42, 2.13, [(-.50, .098), (.02, .094), (.06, .080), (1.28, .056), (1.30, .068), (1.41, .068), (1.42, .060)], .0375, 2.55, (-.10, .20, R - .04), 24, (-.55, .70, .070, -.165, -.08), leg_size=(.085, .12), arc=(-15, 65), breech=(.28, .115), spade=(.14, .30))
    x = lambda z: .30 - (z - .5) * .06 - max(0, z - 1.18) * .55                 # two plates, upright, then rolled back at the top; between them, over the barrel, a hood
    shield(h, [(z, x(z), w) for z, w in ((.52, .54), (.90, .60), (1.18, .60), (1.36, .60), (1.50, .57), (1.56, .50))], .155, 1.56, studs=())
    h.hexa([(-.05, -.175, 1.20), (.29, -.175, 1.20), (.29, .175, 1.20), (-.05, .175, 1.20)], [(-.12, -.165, 1.60), (.17, -.150, 1.62), (.17, .150, 1.62), (-.12, .165, 1.60)], 'paint', .02); h.box(.21, .235, -.17, .17, 1.17, 1.21, 'steel')
    for s in (-1, 1): h.beam((x(1.1) - .015, s * .44, 1.1), (-.08, s * .16, R + .07), .025, .025, 'paint')
    h.box(-.60, 1.24, -.115, .115, R + .015, R + .195, 'paint', .035); h.box(1.215, 1.250, -.130, .130, R + .0, R + .21, 'paint2', .02); h.lathe([(0, .045), (.05, .045), (.06, .02)], 9, 'steel', at(1.25, 0, R + .105))             # the trough with the recuperator, almost as long as the gun, fixed to the carriage
    for s in (-1, 1): h.sweep([(1.10, s * .100, R + .20), (.60, s * .15, R + .25), (.34, s * .22, R + .16)], .013, 'steel', 5)
    h.box(0, .006, -.045, .045, -.05, .05, 'bore', M=look((x(1.10) + .004, .34, 1.10), (x(1.10) + 1.004, .34, 1.16)))
    return g.build()


def breda20(name='Flak20Breda', rgb=mats.ITALIAN):
    """Italy's light gun against aircraft and tanks: three long flat legs on the ground, two great round cheeks with the gun between them, a hooped arm behind for the sight, a seat of pierced sheet on a long stalk, flat trays pushed in from the left.
    In position its two wheels stand aside; on the road the legs lie together to the rear."""
    g = Model(name, stuffs(rgb), crew=4); Z = .88; h = g.part('hull', stow=[0, 0, .12, 0, 0, 0])
    h.lathe([(0, .13), (.03, .25), (.10, .26), (.13, .22), (.15, .17)], 18, 'paint', at(0, 0, .10, ry=-90))
    for i, a in enumerate((50, -50, 180)):
        f = g.part(f'trail_{"lrc"[i]}', (0, 0, .17), 'hull', stow=[0, 0, 0, 0, 0, (122, -122, 0)[i]]); T = at(0, 0, 0, rz=a)
        f.hexa([T @ V(q) for q in ((.16, -.065, .10), (1.36, -.045, .035), (1.36, .045, .035), (.16, .065, .10))], [T @ V(q) for q in ((.16, -.065, .215), (1.36, -.045, .085), (1.36, .045, .085), (.16, .065, .215))], 'paint', .012)
        f.hexa([T @ V(q) for q in ((1.30, -.070, 0), (1.52, -.050, 0), (1.52, .050, 0), (1.30, .070, 0))], [T @ V(q) for q in ((1.30, -.050, .050), (1.54, -.035, .060), (1.54, .035, .060), (1.30, .050, .050))], 'paint', .008); f.lathe([(0, .030), (.09, .030), (.10, .042), (.125, .042)], 8, 'steel', T @ at(1.22, 0, .075, ry=-90))
        for q in (-1, 1): f.beam(T @ V((.55, q * .062, .165)), T @ V((.85, q * .055, .140)), .012, .030, 'steel')
    t = g.part('turret', (0, 0, .25), 'hull'); t.lathe([(0, .22), (.04, .22), (.06, .16)], 16, 'paint2', at(0, 0, .25, ry=-90))
    for s in (-1, 1):                                           # the cheeks: round, open behind
        t.prism([(-.22, .29), (.16, .29), (.30, .40), (.36, .56), (.33, .73), (.21, .87), (.06, .95), (-.06, .95), (-.13, .86), (-.16, .70), (-.26, .56), (-.28, .40)], s * .125, s * .150, 'paint'); t.lathe([(0, .055), (.022, .055), (.030, .035)], 12, 'steel', look((0, s * .150, Z), (0, s * 1, Z)))
        for x, z, r in ((.17, .50, .055), (-.09, .46, .045), (.10, .70, .040)): t.lathe([(0, r), (.004, r)], 10, 'bore', look((x, s * .150, z), (x, s * 1, z)))
        t.beam((.33, s * .137, .55), (.345, s * .137, .62), .06, .010, 'paint2')
    t.box(-.20, .18, -.125, .125, .29, .33, 'paint', .01); t.beam((-.22, .0, .33), (-.98, .0, .40), .07, .05, 'paint', .05, .04); t.tube((-.98, 0, .39), (-1.00, 0, .53), .026, 'paint', n=7)
    t.hexa([(-1.16, -.17, .535), (-.86, -.19, .520), (-.86, .19, .520), (-1.16, .17, .535)], [(-1.17, -.17, .555), (-.85, -.19, .535), (-.85, .19, .535), (-1.17, .17, .555)], 'paint2', .006); t.hexa([(-1.17, -.15, .56), (-1.15, -.15, .56), (-1.15, .15, .56), (-1.17, .15, .56)], [(-1.25, -.13, .80), (-1.23, -.13, .80), (-1.23, .13, .80), (-1.25, .13, .80)], 'paint2', .004)      # seat and back
    with t.levels(0):
        for x in (-1.08, -1.00, -.92):
            for y in (-.10, 0, .10): t.lathe([(.0, .020), (.004, .020)], 7, 'bore', at(x, y, .5515 - (x + 1.08) * .062, ry=-90))
    t.sweep([(-.20, .16, .55), (-.32, .20, .60), (-.42, .20, .66)], .020, 'paint', 6); t.handwheel((-.44, .20, .70), (-.25, 0, 1), .105, 'steel', 3, 12); t.sweep([(-.20, -.15, .50), (-.36, -.18, .55), (-.40, -.22, .60)], .018, 'paint', 6); t.handwheel((-.42, -.25, .60), (-.2, -1, 0), .085, 'steel', 3, 10)
    t.sweep([(-.12, -.155, .80), (-.30, -.17, .92), (-.52, -.15, 1.10), (-.60, -.12, 1.15)], .026, 'paint', 7)                                # the lower arm of the sight, from the cheek
    for s in (-1, 1): t.beam((-.70, s * .05, .37), (-.70, s * .22, .34), .11, .014, 'steel')
    e = g.part('gun', (0, 0, Z), 'turret', arc=[-10, 80]); e.box(-.52, .22, -.050, .050, Z - .055, Z + .060, 'steel', .010); e.box(-.10, .08, -.066, .066, Z - .02, Z + .075, 'steel', .006); e.box(-.42, .42, -.062, .062, Z - .125, Z - .055, 'paint', .012)
    e.lathe([(.20, .048), (.36, .046), (.38, .038)], 11, 'steel', at(0, 0, Z)); e.lathe([(.36, .020), (.86, .020), (.87, .030), (.95, .030)], 8, 'steel', at(0, 0, Z - .062))
    e.sweep([(.40, 0, Z - .10), (.47, 0, Z - .17), (.45, 0, Z - .32), (.34, 0, Z - .45), (.18, 0, Z - .50)], .026, 'paint', 6)                # the horn under the barrel: the toothed arc runs in it
    e.box(-.075, .055, .066, .42, Z + .012, Z + .018, 'steel')                                                  # the tray with its twelve
    with e.levels(0, 1):
        for i in range(10): e.lathe([(-.070, .0125), (.035, .0115), (.045, .009), (.075, .008), (.085, .002)], 6, 'brass', at(-.005, .095 + i * .033, Z + .031))
    with e.levels(2): e.box(-.07, .06, .08, .41, Z + .018, Z + .040, 'brass')
    e.sweep([(.16, -.050, Z + .05), (.10, -.10, Z + .24), (-.02, -.12, Z + .33), (-.30, -.12, Z + .36), (-.52, -.11, Z + .31), (-.58, -.10, Z + .27)], .021, 'paint', 7); e.box(-.66, -.54, -.145, -.055, Z + .17, Z + .28, 'steel', .012); e.tube((-.70, -.10, Z + .245), (-.50, -.10, Z + .245), .022, 'steel', n=8); ring_sight(e, .16, -.10, Z + .26, .06)
    b = g.part('barrel', (0, 0, Z), 'gun', recoil=.08); b.lathe([(.36, .034), (.80, .030), (.82, .024), (1.36, .019), (1.37, .030), (1.56, .032), (1.56, .024), (1.42, .012)], 11, 'steel', at(0, 0, Z), caps=(1, 0)); b.box(1.28, 1.32, -.008, .008, Z + .015, Z + .065, 'steel'); g.place('muzzle', (1.56, 0, Z), parent='barrel')
    R, TR = .36, .52
    def draw(p):
        p.tube((0, -TR + .05, R), (0, TR - .05, R), .030, 'paint', n=8); p.box(-.16, .16, -.20, .20, R - .10, R - .04, 'paint', .012)
        for s in (-1, 1): p.beam((-.10, s * .16, R - .07), (-1.62, s * .03, .40), .05, .06, 'paint', .04, .05)
        p.box(-1.70, -1.56, -.06, .06, .36, .44, 'paint2', .01); p.ring((-1.76, 0, .40), (0, 0, 1), .05, .016, 'steel', 10, 4)
    def disc(w):
        o = V(w.origin); M = look(o, o + V((0, 1, 0))); w.lathe([(-.050, R * .72), (-.062, R - .04), (-.040, R), (.040, R), (.062, R - .04), (.050, R * .72)], 20, 'rubber', M, caps=(0, 0)); w.lathe([(-.03, 0), (-.03, R * .74), (.045, R * .74), (.040, R * .66), (.0, R * .60), (.025, R * .24), (.07, R * .22), (.07, 0)], 16, 'paint', M)
        with w.levels(3): w.lathe([(-.05, R), (.05, R)], 7, 'rubber', M)
        with w.levels(0, 1):
            for q in range(6): a = tau * (q + .5) / 6; w.lathe([(.014, .030), (.019, .030)], 7, 'bore', M @ Matrix.Translation((0, cos(a) * R * .42, sin(a) * R * .42)))
    trailer(g, (-2.7, 1.9, 14), (0, 0, 0), R, TR, .12, draw, disc, (-1.76, 0, .40))
    ammo(h, [(-.55, 1.30, 12), (-1.15, 1.22, -20)], 'wood', (.46, .24, .20)); crew(g, (-1.00, 0, 0, .55, 'seat'), (.16, .60, -100), (-1.75, -.80), (-2.1, .8), clips=('', 'Load')); return g.build('big')


def brixia():
    """Italy's 45 mm toy of a mortar, made like a watch: a small breech-loader on a folding frame; the gunner lies or sits behind it against the cushion on the rear leg and works a lever for every bomb."""
    g = Model('Mortar45Italian', light_(mats.ITALIAN), crew=2); h = g.part('hull'); Z = .30; o = V((0, 0, Z)); d = V((cos(radians(42)), 0, sin(radians(42)))); M = look(o, o + d)
    g.materials['red'] = lambda: mats.mat.paint((.50, .13, .10), 'red', .2, .3, .5); g.materials['black'] = lambda: mats.mat.paint((.085, .085, .085), 'black', .2, .3, .5)
    H = V((-.52, 0, .055))                                      # the hinge behind, to which all the struts run
    for s in (-1, 1):
        k = V((.02, s * .075, Z - .06)); f = V((.20, s * .25, .03))
        h.turned(k, f, [(0, .020), (.12, .020), (.15, .014), (.88, .014), (1, .010)], 'paint', 7); h.hexa([(f.x - .05, f.y - .030, 0), (f.x + .06, f.y - .008, 0), (f.x + .06, f.y + .008, 0), (f.x - .05, f.y + .030, 0)], [(f.x - .03, f.y - .012, .035), (f.x + .03, f.y - .006, .025), (f.x + .03, f.y + .006, .025), (f.x - .03, f.y + .012, .035)], 'paint', .003)        # the spades of the front legs
        h.sweep([k, (-.24, s * .085, .155), H + V((0, s * .050, 0))], .013, 'paint', 6); h.sweep([(-.02, s * .072, Z + .035), (-.20, s * .070, Z - .02), (-.40, s * .055, .135), H + V((.02, s * .040, .02))], .011, 'paint', 6); h.turned(k.lerp(f, .70), H.lerp(k, .45) + V((0, s * .02, -.02)), [(0, .006), (1, .006)], 'steel', 5)
        h.prism([(-.075, Z - .085), (.075, Z - .085), (.050, Z + .035), (-.050, Z + .035)], s * .056, s * .068, 'paint')
    h.box(-.075, .075, -.068, .068, Z - .100, Z - .078, 'paint', .006); h.tube(H - V((0, .085, 0)), H + V((0, .085, 0)), .017, 'paint', n=8); h.box(-.56, -.48, -.06, .06, .0, .03, 'paint', .006); h.tube((0, -.078, Z), (0, .078, Z), .020, 'steel', n=9)
    pad = [(-.54, -.075), (-.57, -.135), (-.86, -.165), (-.95, -.120), (-.985, 0), (-.95, .120), (-.86, .165), (-.57, .135), (-.54, .075), (-.60, .055), (-.60, -.055)]
    h.prism(pad, .055, .105, 'canvas', 'z'); h.prism([(x + .012 if x < -.8 else x - .008, y * .95) for x, y in pad], .040, .055, 'paint', 'z')                                                                                            # the cushion on its plate: he lies with his chest on it
    h.sweep([(.0, .080, Z - .10), (-.07, .080, Z - .06), (-.10, .080, Z + .01), (-.07, .080, Z + .08)], .009, 'steel', 5); h.handwheel((-.09, .115, Z - .04), (0, 1, 0), .042, 'steel', 3, 9, rod=.006)
    h.box(-.17, .03, -.045, .045, -.046, .046, 'steel', .010, M); h.lathe([(.02, .044), (.12, .044), (.125, .036), (.21, .036), (.215, .031), (.310, .030), (.312, .034), (.330, .034), (.330, .0228), (.20, .0228)], 14, 'steel', M, caps=(1, 0)); h.lathe([(.22, .0220), (.222, 0)], 9, 'bore', M, caps=(0, 0))
    h.box(-.13, -.03, -.020, .020, .046, .125, 'steel', .005, M); h.sweep([M @ V(p) for p in ((.02, -.055, .02), (.02, -.095, .05), (-.10, -.105, .11), (-.21, -.105, .13))], .011, 'steel', 6); h.tube(M @ V((-.20, -.105, .13)), M @ V((-.30, -.105, .145)), .016, 'wood', n=7)          # clip of ten primers; the lever at the right, pulled for every bomb
    h.box(.03, .06, .046, .072, .02, .09, 'steel', .005, M); h.tube(M @ V((-.02, .060, .095)), M @ V((.09, .060, .095)), .011, 'steel', n=7)                                                               # sight
    with h.levels(2, 3): h.box(-.96, -.56, -.15, .15, .04, .10, 'canvas')
    with h.levels(3):
        for s in (-1, 1): h.beam((.22, s * .26, .01), (0, 0, Z - .05), .03, .03, 'paint')
        h.beam((-.56, 0, .06), (0, 0, Z - .04), .13, .06, 'paint', .13, .08); h.beam(o - d * .16, o + d * .33, .08, .08, 'steel')
    g.place('muzzle', o + d * .33, d); K = at(-.42, .52, 0, rz=16); h.box(-.18, .18, -.12, .12, 0, .13, 'paint2', .008, K); h.box(-.168, .168, -.108, .108, .126, .131, 'shade', 0, K)
    for i in range(4):
        for j in range(2):
            B = K @ at(-.085 + .17 * j, -.075 + .05 * i, .147); h.lathe([(.0, .021), (.030, .021), (.050, .014), (.056, .009)], 8, 'black', B)
            with h.levels(0, 1):
                for q in (0, 90): h.box(-.050, .002, -.019, .019, -.0015, .0015, 'red', 0, B @ at(0, 0, 0, rx=45 + q))
    mortar_crew(g, o + d * .33, load='LoadLow'); return g.build()


ALL = dict(m1919=m1919, qf18t=qf18, qf18=lambda: qf18('Field18pdr', False), how45t=how45, how45=lambda: how45('Howitzer114', False), qf1825=lambda: how45('Field1825pdr', long=True), c7527=c7527, it7513=lambda: geb15('Mountain75Italian', stuffs(mats.ITALIAN)), it10017=lambda: skoda('Howitzer100Italian', stuffs(mats.ITALIAN)), breda20=breda20, brixia=brixia)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])
