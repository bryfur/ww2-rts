# The trees of Europe as our game needs them: for each kind some that stand free (field), some grown in a wood (wood) and some young; bushes,
# hedges, thickets for the edge of a wood, reeds; felled, snapped and shell-torn ones.
# Sizes: heights are those the map sets out for (Spruce 17 m, Pine 15.5, Broadleaf 13, Birch 13, Poplar 21, Olive 5.5, Bush 2.2), 15 % either way.
# Crown to stem: open-grown oak has a crown 24 to 27 times as wide as its stem (Coombes and others 2019, Forestry); in a wood half of that.
# The habit of each kind (bare lower stem of pine, hanging twigs of birch, whorls of spruce ...) after what anybody can see; every shape is grown by us.
# The first of each kind is photographed from above for the farthest level, the second likewise ('top1').
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tree import *

def pine_lumps(h, wide, seed=0, deep=.62, flat=.62):                    # an umbrella of a few clumps high on a bare stem
    return lambda r: [(0, 0, h - 1.7 * flat / .62, wide * .24, 1.5 * flat / .62)] + [(math.cos(a) * d, math.sin(a) * d, h - z, q, q * flat) for i in range(6) for a, d, z, q in ((i * 2.4 + r.uniform(-.5, .5) + seed, wide * r.uniform(.18, .36), 1.3 + i * deep + r.uniform(0, .5), wide * r.uniform(.13, .22)),)]
def low(*q): return lambda r: list(q)                                   # lumps set by hand
def shrub(seed, h, wide, n=5, count=(230, 80, 22), kind='thorn', top='top', card=.95): return Crown(seed, kind, h, .15, wide, .045, .35, N=260, card=card, limb=.022, n=n, egg=.42, part=.55, wild=1.0, up=.25, step=.38, dark=.56, skirt=.12, count=count, top=top)
def row(seed, long, h, thick, count, kind='thorn'):                     # a piece of hedge along x
    f = lambda r: [(x, r.uniform(-.12, .12) * thick, h * .5 * r.uniform(.9, 1.1), thick * .5 * r.uniform(.9, 1.15), h * .5 * r.uniform(.86, 1.08)) for x in np.linspace(-long / 2 + thick * .3, long / 2 - thick * .3, max(3, round(long / thick * 1.5)))]
    return Crown(seed, kind, h, .1, long, .06, .3, lum=f, N=420, card=.95, limb=.03, up=.2, step=.42, dark=.54, skirt=.05, count=count, top='top1')
O, B = dict(limb=.07, card=1.5), dict(droop=1.0, up=.5, limb=.028, sway=1.3, card=1.35)
P, W = dict(droop=.05, limb=.03, face=.5, card=1.25), dict(limb=.05, card=1.35)
TREES = {
 # broad leaves
 'Oak_field_1': lambda: Crown(11, 'oak', 14.5, 2.6, 13.5, .33, 2.6, n=9, flat=.95, egg=.42, N=900, count=(900, 250, 50), wild=.5, **O),
 'Oak_wood_1': lambda: Crown(12, 'oak', 14.8, 5.6, 8.0, .20, 6.2, n=7, egg=.5, N=720, top='top1', count=(700, 190, 42), wild=.6, **W),
 'Oak_field_2': lambda: Crown(13, 'oak', 12.6, 2.2, 12.8, .31, 2.2, n=8, flat=.85, egg=.40, N=850, lean=(.5, .2), count=(860, 240, 48), wild=.9, **O),
 'Oak_field_3': lambda: Crown(18, 'oak', 14.0, 3.0, 11.0, .36, 3.4, n=7, flat=1.05, egg=.46, N=800, count=(760, 220, 46), wild=1.4, **O),       # old, has lost limbs
 'Oak_wood_2': lambda: Crown(15, 'oak', 13.6, 6.4, 6.6, .16, 7.0, n=6, flat=1.1, egg=.5, N=600, top='top1', lean=(.4, -.3), count=(560, 160, 38), wild=1.0, **W),
 'Oak_wood_3': lambda: Crown(16, 'oak', 15.6, 5.0, 9.2, .23, 5.6, n=8, egg=.48, N=780, top='top1', count=(800, 210, 44), wild=.8, **W),
 'Oak_young_1': lambda: Crown(14, 'oak', 8.0, 1.6, 4.8, .10, 1.8, n=6, egg=.45, N=380, card=1.15, limb=.03, count=(420, 130, 30), wild=.8),
 'Oak_young_2': lambda: Crown(17, 'oak', 6.0, .8, 4.0, .07, 1.0, n=5, egg=.42, N=300, card=1.05, limb=.025, count=(320, 100, 26), wild=1.2),
 'Beech_field_1': lambda: Crown(111, 'beech', 15.0, 1.9, 12.0, .33, 2.4, n=10, flat=1.1, egg=.45, N=900, count=(900, 250, 50), wild=.4, up=.3, **O),
 'Beech_wood_1': lambda: Crown(112, 'beech', 16.0, 7.6, 8.4, .20, 9.0, n=7, flat=.95, egg=.5, N=700, top='top1', count=(720, 190, 42), wild=.6, up=.4, **W),
 'Beech_wood_2': lambda: Crown(113, 'beech', 14.6, 6.4, 7.0, .17, 7.6, n=6, flat=1.05, egg=.5, N=600, top='top1', count=(600, 170, 38), wild=.9, up=.4, **W),
 'Beech_young_1': lambda: Crown(114, 'beech', 7.4, .8, 4.2, .07, 1.2, n=6, flat=1.2, egg=.42, N=360, card=1.1, limb=.025, count=(400, 120, 28), wild=.7),
 'Lime_field_1': lambda: Crown(121, 'lime', 15.0, 2.4, 9.6, .28, 3.0, n=11, flat=1.25, egg=.42, N=860, count=(860, 240, 48), wild=.4, up=.4, **O),
 'Lime_avenue_1': lambda: Crown(122, 'lime', 13.6, 3.2, 7.4, .20, 3.6, n=9, flat=1.3, egg=.44, N=660, top='top1', count=(680, 190, 42), wild=.4, up=.5, **W),
 'Lime_avenue_2': lambda: Crown(123, 'lime', 12.4, 3.0, 6.8, .19, 3.4, n=8, flat=1.2, egg=.42, N=600, top='top1', count=(600, 170, 40), wild=.9, up=.5, lean=(.3, .1), **W),
 'Alder_wood_1': lambda: Crown(131, 'alder', 13.0, 3.6, 5.6, .13, 5.0, n=8, flat=1.2, egg=.42, N=560, count=(560, 160, 36), wild=.7, up=.3, **W),
 'Alder_wood_2': lambda: Crown(132, 'alder', 11.0, 2.6, 5.2, .11, 3.6, n=7, flat=1.2, egg=.40, N=480, top='top1', count=(470, 140, 34), wild=1.1, up=.3, lean=(.6, .2), **W),
 'Birch_field_1': lambda: Crown(21, 'birch', 14.0, 2.6, 6.4, .14, 7.0, n=9, flat=1.15, egg=.42, N=620, count=(620, 180, 38), wild=.6, **B),
 'Birch_wood_1': lambda: Crown(22, 'birch', 14.4, 5.2, 4.8, .11, 8.0, n=7, flat=1.3, egg=.45, N=430, top='top1', count=(450, 140, 30), wild=.6, **B),
 'Birch_field_2': lambda: Crown(23, 'birch', 12.0, 1.9, 6.6, .12, 5.0, n=8, flat=1.15, egg=.40, N=560, lean=(.7, 0), count=(540, 160, 36), wild=1.1, **B),
 'Birch_wood_2': lambda: Crown(24, 'birch', 12.8, 4.4, 4.2, .09, 7.0, n=6, flat=1.4, egg=.45, N=380, top='top1', lean=(.5, .4), count=(380, 120, 28), wild=1.0, **B),
 'Birch_young_1': lambda: Crown(25, 'birch', 7.0, 1.0, 2.9, .045, 3.0, n=5, flat=1.4, egg=.42, N=260, top='top1', count=(260, 80, 22), wild=.8, droop=.8, up=.6, limb=.02, sway=1.5, card=1.05),
 'Poplar_1': lambda: Column(141, 'poplar', 21.0, 1.6, 3.6, .30, card=1.45, limb=.05, count=(780, 230, 48), clump=True, droop=-.7, face=.1),
 'Poplar_2': lambda: Column(142, 'poplar', 18.0, 2.4, 3.0, .26, fat=.5, card=1.35, limb=.05, top='top1', count=(600, 180, 42), clump=True, droop=-.7, face=.1),
 'Willow_1': lambda: Crown(151, 'willow', 13.0, 2.2, 11.5, .34, 2.6, n=9, flat=1.0, egg=.42, N=800, count=(800, 230, 48), wild=.9, droop=1.1, sway=1.3, limb=.07, card=1.5),
 'Willow_pollard_1': lambda: Crown(152, 'willow', 6.0, 2.0, 5.4, .30, 2.3, n=8, egg=.40, N=420, count=(420, 130, 30), wild=.4, up=.8, droop=-.3, sway=1.3, limb=.028, card=1.15, top='top1'),
 'Willow_pollard_2': lambda: Crown(153, 'willow', 5.0, 1.8, 4.6, .34, 2.0, n=7, egg=.40, N=340, count=(330, 110, 28), wild=1.0, up=.8, droop=-.3, sway=1.3, limb=.028, card=1.1, top='top1', lean=(.3, .1)),
 'Willow_bush_1': lambda: shrub(154, 2.8, 4.4, 6, (300, 100, 26), 'willow', 'top1', 1.05),
 'Apple_1': lambda: Crown(161, 'apple', 5.4, 1.5, 5.4, .13, 1.5, n=7, flat=.85, egg=.45, N=420, count=(420, 130, 30), wild=.7, limb=.028, card=1.05),
 'Apple_2': lambda: Crown(162, 'apple', 4.4, 1.3, 4.8, .12, 1.2, n=6, flat=.8, egg=.45, N=360, count=(340, 110, 28), wild=1.2, limb=.028, card=1.0, lean=(.35, .1), top='top1'),
 'Cherry_1': lambda: Crown(163, 'apple', 6.8, 1.8, 4.6, .13, 2.0, n=7, flat=1.1, egg=.45, N=420, count=(400, 120, 28), wild=.6, up=.35, limb=.028, card=1.05, top='top1'),
 # needles
 'Pine_wood_1': lambda: Crown(31, 'pine', 16.0, 10.0, 5.6, .16, 11.5, lum=pine_lumps(16, 5.6), N=420, up=.15, count=(400, 110, 28), **P),
 'Pine_field_1': lambda: Crown(32, 'pine', 13.0, 4.6, 8.6, .21, 6.0, lum=pine_lumps(13, 8.6, 2), N=520, up=.2, count=(600, 180, 38), top='top1', **{**P, 'card': 1.35}),
 'Pine_wood_2': lambda: Crown(33, 'pine', 17.2, 11.5, 5.0, .15, 13.0, lum=pine_lumps(17.2, 5.0, 1), N=380, up=.15, lean=(.4, .2), count=(350, 100, 26), **P),
 'Pine_wood_3': lambda: Crown(34, 'pine', 14.6, 8.2, 5.4, .14, 9.6, lum=pine_lumps(14.6, 5.4, 4, .85, .7), N=420, up=.2, count=(410, 120, 28), **P),
 'Pine_field_2': lambda: Crown(35, 'pine', 10.5, 2.8, 8.0, .19, 3.6, lum=pine_lumps(10.5, 8.0, 5, 1.0), N=520, up=.15, lean=(.9, .3), count=(560, 170, 36), top='top1', **{**P, 'card': 1.35}),
 'Pine_young_1': lambda: Crown(36, 'pine', 6.4, .7, 3.4, .07, 4.5, n=8, flat=1.2, egg=.36, N=340, up=.3, count=(360, 110, 28), wild=.5, droop=-.1, limb=.025, card=1.0, face=.4),
 'Pine_young_2': lambda: Crown(37, 'pine', 3.6, .2, 2.4, .045, 2.6, n=6, flat=1.2, egg=.34, N=220, up=.3, count=(200, 70, 20), wild=.6, droop=-.1, limb=.02, card=.85, face=.4, step=.4),
 'Umbrella_pine_1': lambda: Crown(38, 'pine', 14.0, 9.6, 11.0, .27, 10.0, lum=pine_lumps(14, 11.0, 0, .25, .40), N=620, up=.3, count=(610, 190, 40), top='top1', **{**P, 'card': 1.4}),
 'Umbrella_pine_2': lambda: Crown(39, 'pine', 11.0, 7.2, 9.4, .24, 7.4, lum=pine_lumps(11, 9.4, 3, .25, .42), N=560, up=.3, count=(540, 160, 36), top='top1', lean=(.6, .2), **{**P, 'card': 1.4}),
 'Spruce_wood_1': lambda: Spire(41, 'spruce', 17.5, 3.0, 5.6, .17, card=1.15, count=(860, 240, 52), limb=.04),
 'Spruce_field_1': lambda: Spire(42, 'spruce', 16.0, .6, 7.0, .19, card=1.25, count=(980, 270, 54), limb=.04, top='top1'),
 'Spruce_wood_2': lambda: Spire(43, 'spruce', 15.2, 4.4, 4.6, .14, sag=.5, card=1.1, count=(560, 170, 44), limb=.04),
 'Spruce_young_1': lambda: Spire(44, 'spruce', 5.6, .2, 3.0, .07, gap=.5, card=.85, count=(300, 100, 28), limb=.02, top='top1'),
 'Spruce_young_2': lambda: Spire(45, 'spruce', 3.2, .1, 2.0, .045, gap=.42, boughs=5, card=.7, count=(170, 60, 20), limb=.02, top='top1'),
 'Fir_wood_1': lambda: Spire(51, 'fir', 18.0, 4.6, 6.0, .20, sag=.12, card=1.2, count=(720, 210, 50), limb=.03),
 'Fir_wood_2': lambda: Spire(52, 'fir', 15.6, 2.4, 5.4, .16, sag=.05, card=1.15, count=(660, 200, 48), limb=.03, top='top1'),
 'Larch_1': lambda: Spire(61, 'larch', 17.0, 4.0, 6.0, .17, sag=.25, gap=.95, boughs=5, card=1.25, count=(560, 170, 44), limb=.03),
 'Larch_2': lambda: Spire(62, 'larch', 14.0, 2.0, 5.6, .14, sag=.3, gap=1.0, boughs=5, card=1.2, count=(500, 160, 42), limb=.03, top='top1'),
 'Cypress_1': lambda: Column(71, 'cypress', 13.0, .5, 2.2, .16, fat=.3, card=.95, limb=.05, count=(600, 180, 42), droop=-.7, face=.1),
 'Cypress_2': lambda: Column(72, 'cypress', 10.0, .4, 1.9, .13, fat=.36, card=.9, limb=.05, count=(460, 140, 36), droop=-.7, face=.1, top='top1'),
 'Olive_1': lambda: Crown(81, 'olive', 5.4, 1.5, 5.6, .22, 1.4, n=7, flat=.85, egg=.45, N=420, count=(420, 130, 30), wild=.8, limb=.03, card=1.0),
 'Olive_2': lambda: Crown(82, 'olive', 4.6, 1.2, 4.6, .24, 1.1, n=6, flat=.85, egg=.45, N=340, count=(330, 110, 28), wild=1.2, limb=.03, card=.95, lean=(.4, .1), top='top1'),
 # more forms: forked, crowded to one side, spreading, broken by age; they keep their outline at a kilometre
 'Oak_field_4': lambda: Crown(211, 'oak', 13.6, 2.4, 13.5, .38, 2.8, lum=ragged(13.6, 3.0, 13.5, 10), N=820, count=(630, 230, 50), **O),
 'Oak_field_5': lambda: Crown(212, 'oak', 11.2, 2.2, 15.0, .36, 2.4, lum=umbrella(11.2, 3.0, 15.0, 11), N=880, count=(790, 240, 52), **O),
 'Oak_wood_4': lambda: Crown(213, 'oak', 15.4, 5.0, 8.6, .22, 5.0, lum=forked(15.4, 5.6, 9.0), N=720, count=(700, 200, 48), top='top1', **W),
 'Oak_wood_5': lambda: Crown(214, 'oak', 14.2, 5.6, 8.4, .20, 5.8, lum=onesided(14.2, 5.6, 8.4), N=640, count=(600, 180, 44), top='top1', **W),
 'Beech_wood_3': lambda: Crown(215, 'beech', 16.4, 6.4, 9.6, .23, 6.6, lum=forked(16.4, 6.8, 9.8), N=740, count=(720, 200, 48), top='top1', up=.4, **W),
 'Beech_field_2': lambda: Crown(216, 'beech', 13.8, 2.0, 13.4, .36, 2.2, lum=onesided(13.8, 2.4, 13.4, 9, 1.0, .14), N=860, count=(840, 240, 52), up=.25, **O),
 'Lime_field_2': lambda: Crown(217, 'lime', 14.2, 2.4, 10.4, .32, 2.6, lum=forked(14.2, 2.8, 10.8, 7), N=840, count=(820, 230, 50), up=.35, **O),
 'Birch_wood_3': lambda: Crown(218, 'birch', 14.6, 4.6, 5.6, .12, 5.4, lum=forked(14.6, 5.2, 6.0, 5, .5, 1.3), N=460, count=(460, 150, 40), top='top1', **B),
 'Birch_field_3': lambda: Crown(219, 'birch', 12.6, 2.2, 7.2, .15, 3.0, lum=forked(12.6, 2.4, 7.6, 6, .5, 1.2), N=600, count=(580, 180, 42), **B),
 'Alder_wood_3': lambda: Crown(220, 'alder', 11.6, 2.4, 6.6, .13, 2.2, lum=forked(11.6, 2.8, 7.0, 5), N=520, count=(500, 160, 42), top='top1', up=.3, **W),
 'Pine_wood_4': lambda: Crown(221, 'pine', 16.6, 8.6, 6.2, .18, 9.0, lum=forked(16.6, 9.6, 6.6, 4, .5, .8), N=440, up=.2, count=(420, 130, 40), **P),
 'Pine_wood_5': lambda: Crown(222, 'pine', 15.4, 9.0, 6.0, .16, 10.4, lum=onesided(15.4, 9.6, 6.2, 6, .7, .34), N=380, up=.15, lean=(.6, .1), count=(360, 110, 34), **P),
 'Pine_wood_6': lambda: Crown(223, 'pine', 16.8, 7.0, 6.4, .19, 12.0, lum=ragged(16.8, 7.4, 7.0, 7), N=400, up=.15, count=(360, 120, 36), **P),
 'Pine_field_3': lambda: Crown(224, 'pine', 11.8, 4.2, 10.4, .26, 5.0, lum=umbrella(11.8, 5.4, 10.4, 9, .30), N=560, up=.2, lean=(.7, -.4), count=(560, 180, 44), top='top1', **{**P, 'card': 1.35}),
 'Spruce_wood_3': lambda: Spire(225, 'spruce', 13.2, 3.4, 6.2, .19, sag=.55, gap=.95, card=1.25, count=(560, 180, 48), limb=.04),
 # the forest floor and the edge of the field: cheap, to be scattered
 'Fern_1': lambda: litter(301, [('reed', 'top', 1, 1)], 2.6, 2.2, 1.05, 24, 10), 'Fern_2': lambda: litter(302, [('reed', 'top', 1, 1)], 3.6, 2.6, .85, 28, 11), 'Fern_3': lambda: litter(303, [('reed', 'top', .7, 1), ('reed', 'top1', .3, .8)], 3.0, 3.0, 1.0, 28, 11),
 'Bramble_1': lambda: litter(311, [('reed', 'top1', 1, .85)], 2.6, 2.0, 1.2, 40, 15, .9, True), 'Bramble_2': lambda: litter(312, [('reed', 'top1', .9, .7), ('reed', 'dead', .1, .9)], 3.8, 2.6, 1.1, 48, 18, .9, True),
 'Edge_grass_1': lambda: litter(321, [('reed', 'dead', 1, 1.1)], 3.2, 2.0, .75, 26, 11, .35), 'Edge_grass_2': lambda: litter(322, [('reed', 'dead', .75, 1.2), ('reed', 'top1', .25, .8)], 4.4, 2.2, .85, 28, 12, .4), 'Edge_grass_3': lambda: litter(323, [('reed', 'dead', .8, .9), ('reed', 'top', .2, 1)], 2.4, 2.4, .7, 22, 9, .4),
 'Deadwood_1': lambda: deadwood(331, 'pine', 5.6, .13, 2), 'Deadwood_2': lambda: deadwood(332, 'oak', 4.2, .17, 2), 'Deadwood_3': lambda: deadwood(333, 'birch', 6.2, .09, 1),
 # low growth
 'Bush_1': lambda: shrub(91, 2.3, 3.4), 'Hedge_1': lambda: row(95, 5.0, 1.7, 1.2, (330, 110, 28)),
 'Bush_2': lambda: shrub(92, 1.7, 2.6, 4, (160, 60, 18)), 'Bush_3': lambda: shrub(93, 3.2, 3.8, 6, (300, 100, 26)),
 'Hedge_2': lambda: row(96, 5.0, 2.1, 1.5, (380, 120, 30)), 'Hedge_Norman_1': lambda: row(97, 5.0, 3.6, 2.6, (640, 180, 42)), 'Hedge_Norman_2': lambda: row(98, 5.0, 4.4, 2.9, (720, 200, 46)),
 'Thicket_1': lambda: join((Crown(101, 'alder', 4.2, .3, 3.0, .05, .8, n=5, flat=1.1, N=240, card=1.0, limb=.025, count=(200, 60, 14), wild=1).levels(), -1.6, .4, 0, 1), (Crown(102, 'birch', 5.4, .8, 2.4, .04, 2, n=5, flat=1.4, N=220, count=(180, 60, 14), wild=1, card=1.0, droop=.6, up=.5, limb=.02, top='top1').levels(), 1.2, -.7, 1, 1), (shrub(103, 2.0, 3.2, 4, (170, 60, 14), 'apple').levels(), .6, 1.2, 2, 1)),
 'Thicket_2': lambda: join((Crown(104, 'oak', 5.0, .5, 3.4, .06, .9, n=5, N=260, card=1.05, limb=.025, count=(230, 70, 15), wild=1.2).levels(), .8, .6, 0, 1), (shrub(105, 2.6, 3.4, 5, (200, 70, 16), 'alder').levels(), -1.7, -.4, 1, 1), (shrub(106, 1.6, 2.6, 4, (120, 40, 10), 'apple').levels(), 1.9, -1.4, 2, 1)),
 'Reed_1': lambda: patch(171, 'reed', 5.0, 4.0, 2.3, 110), 'Reed_2': lambda: patch(172, 'reed', 4.0, 3.0, 1.8, 70),
 # after the axe, the storm and the shells
 'Oak_torn_1': lambda: Crown(181, 'oak', 14.5, 3.0, 12.0, .30, 3.6, n=8, N=560, torn=(6.5, .45), count=(60, 0, 0), limb=.05, card=1.3),
 'Oak_torn_2': lambda: Crown(182, 'oak', 14.0, 4.0, 9.0, .24, 6.0, n=7, N=460, torn=(4.2, .35), count=(26, 0, 0), limb=.05, card=1.3),
 'Birch_torn_1': lambda: Crown(183, 'birch', 14.0, 4.0, 5.0, .12, 8.0, n=7, N=360, torn=(7.2, .4), count=(24, 0, 0), limb=.03, card=1.2),
 'Pine_torn_1': lambda: Crown(184, 'pine', 16.0, 6.0, 5.6, .17, 12.0, n=6, N=300, torn=(8.5, .4), count=(24, 0, 0), limb=.03, card=1.2),
 'Pine_torn_2': lambda: Crown(185, 'pine', 16.0, 8.0, 5.0, .17, 12.0, n=6, N=260, torn=(3.4, .4), count=(8, 0, 0), limb=.03, card=1.2),
 'Oak_felled_1': lambda: felled(191, 'oak', 9.0, .26, 5), 'Pine_felled_1': lambda: felled(192, 'pine', 12.0, .17, 0), 'Pine_felled_2': lambda: felled(193, 'pine', 10.0, .19, 10),
}
TREES |= {f'{k.split(chr(95))[0]}_thrown_1': (lambda f=TREES[k]: thrown(f())) for k in ('Oak_wood_1', 'Beech_wood_1', 'Lime_field_1', 'Birch_wood_1', 'Alder_wood_1', 'Pine_wood_1', 'Spruce_wood_1', 'Fir_wood_1', 'Poplar_1', 'Willow_1', 'Apple_1')}      # blown over, for the physics agent
def make(f): c = f(); return c.levels() if isinstance(c, Crown) else c
def build(only=None): return {n: model(n, make(f), 'trees', 'trees') for n, f in TREES.items() if not only or n in only}
STEM = {'Umbrella': 'pine', 'Bush': 'thorn', 'Hedge': 'thorn', 'Cherry': 'apple', 'Thicket': '', 'Fern': '', 'Bramble': '', 'Edge': '', 'Deadwood': ''}
def of(kind): return [n for n in TREES if STEM.get(n.split('_')[0], n.split('_')[0].lower()) == kind and not any(q in n for q in ('torn', 'felled', 'thrown'))]
if __name__ == '__main__': start(); export('trees', build().values(), 'tree', 'trees')
