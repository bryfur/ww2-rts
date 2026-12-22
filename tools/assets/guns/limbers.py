"""What goes with a horse battery and a company's train: limbers, ammunition caissons, field kitchens, the ambulance.
The game puts the first pair of a gun's team 2.3 m before the limber's axle, the next 2.7 m on, and the gun's trail eye 0.7 m behind the axle (place `tow`).
Seen: limber of the 105 H 37 (Hameenlinna) and of the 122 mm M1910/30 (Togliatti), field kitchens in the Bundesarchiv (101I-725-0194-29, 101I-755-0164-12, 121-0464) and the
kitchen with wooden wheels in "Kuchnia polowa.jpg", all on Wikimedia Commons. Measures are read off those pictures: guesses within some 5 cm."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
from wagons import swingletrees, running_gear, tub, tilt, bench, stuffs, SIDE, TRACE, HIGH
import mats, check


def shafts(g, h, r, wood, horses=2.3):
    """Pole and swingletrees of a two-wheeled limber."""
    tip, xs = V((horses + .92, 0, .95)), horses - TRACE - .01
    a = V((-.10, 0, r + .02))
    h.beam(a, tip, .09, .10, wood, .055, .055)
    h.ring(tip - V((.02, 0, 0)), (1, 0, 0), .035, .012, 'steel', 8, 4)
    swingletrees(g, h, xs, HIGH - .03, wood)
    with h.levels(3): h.beam((xs - .08, -.78, HIGH - .04), (xs - .08, .78, HIGH - .04), .22, .06, wood)
    zb = a.z + (tip.z - a.z) * (xs - .17 - a.x) / (tip.x - a.x)
    if HIGH - .10 - zb > .02: h.box(xs - .20, xs - .14, -.05, .05, zb, HIGH - .06, wood)
    for s in (-1, 1):
        h.beam((-.02, s * .52, r + .06), (xs - .17, s * .55, HIGH - .05), .05, .06, wood)                       # futchels out to the bar
        for k in range(3): g.place(f'horse_{2 * k + (1 if s > 0 else 2)}', (horses + 2.7 * k, s * SIDE, 0))
    g.place('pole', tip)


def seat_on_top(h, x0, x1, y, z, iron='steel', cushion='leather', back=True):
    h.box(x0, x1, -y, y, z, z + .05, cushion, .015)
    if not back: return
    for s in (-1, 1):
        h.sweep([(x1 - .04, s * (y + .03), z), (x1 - .06, s * (y + .05), z + .22), (x0 + .02, s * (y + .05), z + .26), (x0 - .04, s * (y + .03), z + .06)], .013, iron, 5)
        h.beam((x0 + .01, s * y * .92, z), (x0 - .03, s * y * .92, z + .34), .025, .02, iron)
    h.beam((x0 - .03, -y - .04, z + .30), (x0 - .03, y + .04, z + .30), .02, .09, 'oldwoody')


def axle(h, r, track, wood):
    h.box(-.05, .05, -track + .10, track - .10, r - .055, r + .055, wood)
    for s in (-1, 1): h.tube((0, s * (track - .12), r), (0, s * (track + .15), r), .03, 'steel', n=6)


def limber(name, rgb, wheel, r, track, wood, chest):
    g = Model(name, stuffs(rgb))
    h = g.part('hull')
    axle(h, r, track, wood)
    shafts(g, h, r, wood)
    for s in (-1, 1): h.box(-.50, .50, s * .36 - .035, s * .36 + .035, r + .05, r + .11, wood)                   # frame under the chest
    h.beam((-.62, 0, r + .02), (.05, 0, r + .02), .12, .08, 'steel'); h.box(-.70, -.60, -.06, .06, r - .10, r + .04, 'steel', .015); h.beam((-.68, 0, r - .06), (-.74, 0, r + .06), .035, .035, 'steel')
    x0, x1, z0, z1, y = chest
    h.box(x0, x1, -y, y, z0, z1, 'paint', .02)
    h.box(x0 - .015, x1 + .015, -y - .015, y + .015, z1, z1 + .035, 'paint', .01)                               # lid
    for q in (-1, 0, 1): h.box(x0 - .012, x0, q * y * .62 - .02, q * y * .62 + .02, z1 - .10, z1 + .01, 'steel')
    h.box(x0 - .012, x0 - .004, -y + .04, y - .04, (z0 + z1) / 2 - .01, (z0 + z1) / 2 + .01, 'paint2')
    for s in (-1, 1): h.sweep([(x0 + .12, s * (y + .005), z1 - .12), (x0 + .14, s * (y + .05), z1 - .13), (x1 - .14, s * (y + .05), z1 - .13), (x1 - .12, s * (y + .005), z1 - .12)], .010, 'steel', 4)
    h.rivets([(x0 + .001, s * y * k, q) for s in (-1, 1) for k in (.3, .9) for q in (z0 + .06, z1 - .16)], (-1, 0, 0), .012, 'paint')
    seat_on_top(h, x0 + .10, x1 - .08, y - .05, z1 + .035)
    h.box(x1 + .02, x1 + .30, -.52, .52, r + .10, r + .125, 'oldwoody')                                           # footboard
    h.hexa([(x1 + .30, -.52, r + .125), (x1 + .325, -.52, r + .125), (x1 + .325, .52, r + .125), (x1 + .30, .52, r + .125)], [(x1 + .40, -.52, r + .33), (x1 + .425, -.52, r + .33), (x1 + .425, .52, r + .33), (x1 + .40, .52, r + .33)], 'oldwoody')
    w = g.part('wheel_l1', (0, track, r), 'hull'); wheel(w, r); g.copy(w, 'wheel_r1', (0, -track, r), 180)
    g.place('tow', (-.70, 0, r - .04), (-1, 0, 0))
    for i, q in enumerate((.36, 0, -.36)): g.place(f'seat_{i + 1}', ((x0 + x1) / 2 + .04, q, z1 + .085))
    return g.build()


def cast(w, r): return cast_wheel(w, r, .085, cap=.09)
def wooden(w, r): return wood_wheel(w, r, .06, 'woodpaint', 12, .09, .30)
def german(): return limber('Limber', mats.GREY, cast, .65, .80, 'paint', (-.44, .36, .74, 1.24, .58))
def polish(): return limber('LimberPolish', mats.POLISH, wooden, .665, .76, 'woodpaint', (-.40, .34, .76, 1.18, .55))
def soviet(): return limber('LimberSoviet', mats.SOVIET, wooden, .665, .76, 'woodpaint', (-.40, .32, .76, 1.14, .56))


def caisson(name, rgb, wheel, r, track, wood):
    """Ammunition wagon behind a limber: a chest on two wheels whose doors open to the rear, with a short beam forward to the limber's hook."""
    g = Model(name, stuffs(rgb))
    h = g.part('hull')
    axle(h, r, track, wood)
    h.beam((-.45, 0, r + .06), (1.45, 0, r - .02), .11, .11, wood, .08, .09); h.ring((1.52, 0, r - .03), (0, 0, 1), .06, .022, 'steel', 10, 5)
    for s in (-1, 1): h.beam((.10, s * .42, r + .06), (.85, s * .05, r + .02), .05, .07, wood)
    x0, x1, z0, z1, y = -.52, .34, r + .10, 1.42, .57
    h.box(x0, x1, -y, y, z0, z1, 'paint', .02); h.box(x0 - .015, x1 + .015, -y - .015, y + .015, z1, z1 + .03, 'paint', .01)
    for s in (-1, 1):
        h.box(x0 - .02, x0, s * .02, s * (y - .02), z0 + .03, z1 - .04, 'paint2', .008); h.box(x0 - .03, x0 - .02, s * .10, s * .20, 1.05, 1.10, 'steel')
        h.sweep([(x0 + .10, s * (y - .02), z1 + .03), (x0 + .12, s * (y - .02), z1 + .20), (x1 - .10, s * (y - .02), z1 + .20), (x1 - .08, s * (y - .02), z1 + .03)], .012, 'steel', 5)
    seat_on_top(h, x0 + .12, x1 - .08, y - .06, z1 + .03, back=False)
    h.beam((-.50, 0, r + .02), (-.62, 0, .08), .045, .045, wood)                                                 # prop, let down when it stands alone
    h.lathe([(0, .11), (.24, .14)], 8, 'steel', at(.10, -.30, r - .34, ry=-90))
    w = g.part('wheel_l1', (0, track, r), 'hull'); wheel(w, r); g.copy(w, 'wheel_r1', (0, -track, r), 180)
    g.place('hitch', (1.52, 0, r - .03)); g.place('tow', (-.62, 0, r), (-1, 0, 0))
    return g.build()


def caisson_german(): return caisson('Caisson', mats.GREY, cast, .65, .80, 'paint')
def caisson_polish(): return caisson('CaissonPolish', mats.POLISH, wooden, .665, .76, 'woodpaint')


def lid(h, x, y, z, r, mat='paint2'):
    """A round boiler lid with its rim, a clamp across it and wing nuts."""
    h.lathe([(0, r), (.035, r), (.045, r * .93), (.085, r * .55), (.095, 0)], 14, mat, at(x, y, z, ry=-90))
    h.sweep([(x - r * 1.05, y, z + .02), (x - r * .8, y, z + .10), (x, y, z + .13), (x + r * .8, y, z + .10), (x + r * 1.05, y, z + .02)], .014, 'steel', 4)
    for k in range(4):
        a = pi / 4 + k * pi / 2
        h.box(-.018, .018, -.03, .03, 0, .05, 'steel', M=at(x + cos(a) * r * 1.02, y + sin(a) * r * 1.02, z, rz=math.degrees(a)))


def chimney(h, x, y, z, top, r=.085, hat=False):
    k = (top - z) * .52                                         # the joint where it folds
    h.lathe([(0, r * 1.25), (.05, r * 1.25), (.06, r), (k, r), (k + .01, r * 1.12), (k + .05, r * 1.12), (k + .06, r), (top - z, r), (top - z, r * .8), (top - z - .12, r * .8)], 10, 'stove', at(x, y, z, ry=-90))
    if hat:
        h.lathe([(0, r * 2.1), (.09, .012), (.10, 0)], 10, 'stove', at(x, y, top + .10, ry=-90))
        for q in range(3): h.beam((x + r * cos(q * 2.1), y + r * sin(q * 2.1), top - .02), (x + r * 1.7 * cos(q * 2.1), y + r * 1.7 * sin(q * 2.1), top + .11), .012, .006, 'steel')


def kitchen(name='Kitchen', rgb=mats.GREY, polish=False):
    """The large field kitchen of a company: rear cart with a 200 litre stew boiler, a coffee boiler and the chimney; fore cart with stores and the cook's seat."""
    g = Model(name, stuffs(rgb))
    g.materials['stove'] = lambda: mats.mat.steel((.19, .185, .18), 'stove', .62, .25, .25)
    h = g.part('hull')
    running_gear(g, h, 1.05, -1.05, .52, .62, .80, lambda w, r: wood_wheel(w, r, .06, 'woodpaint', 12, .085, .28, four=True), bed=.74, half=.40, brake=False)
    x0, x1, z0, z1, y = -1.68, -.42, .70, 1.38, .52
    if polish:                                                  # rounded ends
        h.prism([(x0 + .12, -y), (x1 - .22, -y), (x1 - .04, -y + .16), (x1, 0), (x1 - .04, y - .16), (x1 - .22, y), (x0 + .12, y), (x0, y - .14), (x0, -y + .14)], z0, z1, 'paint', 'z')
        lid(h, x0 + .38, 0, z1, .33); lid(h, x1 - .28, .24, z1, .19); lid(h, x1 - .28, -.24, z1, .17)
        chimney(h, x1 + .10, 0, 1.10, 2.32, .08, True)
    else:
        h.box(x0, x1, -y, y, z0, z1, 'paint', .02)
        h.box(x0 - .01, x1 + .01, -y - .01, y + .01, z1 - .05, z1 - .01, 'paint2')
        lid(h, x0 + .40, 0, z1, .33); h.box(x1 - .46, x1 - .04, -.46, .46, z1, z1 + .07, 'paint2', .015)         # roasting pan under a flat lid
        for s in (-1, 1): h.box(x1 - .28, x1 - .22, s * .30 - .05, s * .30 + .05, z1 + .07, z1 + .10, 'steel')
        chimney(h, x1 - .02, -.20, z1 - .05, 2.42, .088)
        h.box(x0 + .20, x1 - .15, y + .01, y + .13, 1.02, 1.30, 'paint2', .012)
    h.box(x0 - .02, x0, -.40, .40, .78, 1.06, 'stove', .008); h.box(x0 - .035, x0 - .02, -.06, .06, .90, .93, 'steel')                 # fire door, behind
    h.box(x0 + .10, x1 - .10, -.42, .42, .50, .70, 'stove')                                                      # grate and ash pan
    h.box(x0 - .36, x0 - .04, -.45, .45, .60, .625, 'oldwoody')
    for s in (-1, 1): h.beam((x0 + .1, s * .40, .66), (x0 - .36, s * .40, .60), .03, .04, 'steel')               # step for the cook
    h.tube((x0 + .05, -y - .03, 1.22), (x1 + .1, -y - .03, 1.22), .016, 'wood', n=5); h.lathe([(0, .07), (.02, .10), (.07, .10)], 8, 'steel', at(x0 + .02, -y - .03, 1.22))      # ladle
    h.box(.62, 1.30, -.54, .54, .80, 1.24, 'paint', .02); h.box(.61, 1.31, -.55, .55, 1.24, 1.27, 'paint2', .008)                      # fore cart: chests, the seat, sacks and kindling
    for q in (-.3, .3): h.box(1.30, 1.312, q - .03, q + .03, 1.12, 1.26, 'steel')
    bench(h, 1.12, 1.30, .50, mat='leather')
    h.box(.30, .60, -.50, .50, .80, .84, 'oldwood'); h.box(1.32, 1.62, -.46, .46, .84, .865, 'oldwoody')
    for k in range(5): h.tube((.36 + .05 * (k % 3), -.42, .88 + .045 * (k // 3)), (.38 + .05 * (k % 3), .40, .89 + .045 * (k // 3)), .022, 'oldwood', n=5)
    g.place('seat_1', (1.12, .25, 1.34)); g.place('seat_2', (1.12, -.25, 1.34)); g.place('smoke', (x1 + .1, 0, 2.32) if polish else (x1 - .02, -.20, 2.42), (0, 0, 1))
    g.place('crew_1', (x0 - .55, .15, 0)); g.place('crew_2', (-1.0, -1.35, 0), (0, 1, 0))
    return g.build('vehicle')


def kitchen_polish(): return kitchen('KitchenPolish', mats.POLISH, True)


def ambulance():
    """Horse ambulance: a sprung wagon with a high canvas roof for stretchers, red crosses on white; German."""
    g = Model('Ambulance', stuffs(mats.GREY))
    g.materials['cover'] = lambda: mats.mat.cloth((.60, .585, .50), 'cover', folds=.8)
    h = g.part('hull')
    running_gear(g, h, 1.02, -1.05, .50, .58, .78, lambda w, r: wood_wheel(w, r, .065, 'woodpaint', 12, .08, .30, four=True), bed=.84)
    tub(h, -1.72, 1.36, .86, 1.24, .56, .62, 'woodpaint', boards=2, posts=4)
    tilt(h, -1.74, 1.00, .64, 1.26, 2.24, 'cover', bows=4, square=4.2)
    for s in (-1, 1):
        q = .685
        h.box(-.70, -.10, s * q, s * (q + .012), 1.42, 2.0, 'white')
        h.box(-.48, -.32, s * (q + .012), s * (q + .018), 1.48, 1.94, 'red'); h.box(-.63, -.17, s * (q + .012), s * (q + .018), 1.63, 1.79, 'red')
    h.box(-.70, -.10, -.30, .30, 2.262, 2.268, 'white'); h.box(-.48, -.32, -.23, .23, 2.268, 2.273, 'red'); h.box(-.63, -.17, -.08, .08, 2.268, 2.273, 'red')
    bench(h, 1.20, 1.28, .54)
    h.box(1.38, 1.62, -.46, .46, .86, .885, 'oldwoody')
    h.box(-2.02, -1.80, -.40, .40, .60, .625, 'oldwoody')
    for s in (-1, 1): h.beam((-1.70, s * .36, .86), (-2.02, s * .36, .60), .03, .03, 'steel')
    g.place('seat_1', (1.20, .26, 1.315)); g.place('seat_2', (1.20, -.26, 1.315))
    return g.build('vehicle')


ALL = dict(german=german, polish=polish, soviet=soviet, caisson=caisson_german, caisson_polish=caisson_polish, kitchen=kitchen, kitchen_polish=kitchen_polish, ambulance=ambulance)
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])
