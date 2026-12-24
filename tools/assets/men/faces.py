"""Heads and hands out of the base mesh: a dozen faces, none after a real person, and the skin they are painted with.
FACES: how each is moulded (anatomy.py) and which of the three skins of a page he has."""
import numpy as np
from kit import V, unit, smooth, srgb
import anatomy
from skel import *
from page import *

F = lambda **k: k
# name: age 0..1, muscle, weight, the shapes of head and face, which skin
two = lambda name, much: {f'{name.format(s)}': much for s in 'lr'}
eyes = lambda what, much: {f'expression/units/caucasian/{what.format(s)}': much for s in ('left', 'right')}
FACES = [
    # broad jaw, short straight nose, small ears
    F(age=0.16, weight=0.36, skin=1, shapes={'head/head-square': 0.8, 'chin/chin-width-incr': 0.7, 'nose/nose-scale-vert-decr': 0.6, 'nose/nose-scale-horiz-incr': 0.5, **two('ears/{0}-ear-scale-decr', 0.6), 'mouth/mouth-scale-horiz-incr': 0.5, **eyes('eyebrows-{0}-down', 0.5)}),
    # gaunt, long hooked nose, hollow cheeks, narrow eyes
    F(age=0.42, weight=0.18, skin=1, shapes={'head/head-oval': 1.0, 'head/head-scale-horiz-decr': 0.4, 'nose/nose-hump-incr': 1.0, 'nose/nose-scale-vert-incr': 0.6, 'nose/nose-point-down': 0.6, **two('cheek/{0}-cheek-volume-decr', 1.0), **two('cheek/{0}-cheek-bones-incr', 0.7), **eyes('eye-{0}-slit', 0.5)}),
    # hardly twenty: round, snub nose, ears that stand out
    F(age=0.0, weight=0.52, skin=0, shapes={'head/head-round': 1.0, 'nose/nose-scale-vert-decr': 0.8, 'nose/nose-point-up': 0.9, 'nose/nose-curve-concave': 0.7, 'chin/chin-height-decr': 0.8, 'chin/chin-prominent-decr': 0.6, **two('ears/{0}-ear-wing-incr', 1.0), **two('ears/{0}-ear-scale-incr', 0.4)}),
    # past forty: square, heavy brow, broad nose, thick neck
    F(age=0.58, weight=0.55, skin=1, shapes={'head/head-square': 0.6, 'head/head-fat-incr': 0.4, 'nose/nose-volume-incr': 0.9, 'nose/nose-width3-incr': 0.8, 'forehead/forehead-nubian-incr': 0.7, 'neck/neck-scale-horiz-decr': 0.0, **eyes('eyebrows-{0}-down', 0.8), 'mouth/mouth-lowerlip-volume-decr': 0.5}),
    # narrow chin, high cheekbones, thin straight nose
    F(age=0.14, weight=0.24, skin=0, shapes={'head/head-invertedtriangular': 1.0, 'nose/nose-greek-incr': 0.8, 'nose/nose-scale-horiz-decr': 0.7, **two('cheek/{0}-cheek-bones-incr', 1.0), 'chin/chin-triangle': 0.8, 'mouth/mouth-scale-horiz-decr': 0.5}),
    # a farmer's: full cheeks, bulbous nose, receding chin
    F(age=0.34, weight=0.62, skin=1, shapes={'head/head-fat-incr': 0.8, 'head/head-triangular': 0.5, 'nose/nose-volume-incr': 1.0, 'nose/nose-point-width-incr': 0.8, 'chin/chin-prognathism-decr': 0.9, 'chin/chin-prominent-decr': 0.7, **two('cheek/{0}-cheek-volume-incr', 0.6)}),
    # long face, long chin with a cleft, wide mouth
    F(age=0.20, weight=0.32, skin=0, shapes={'head/head-rectangular': 1.0, 'chin/chin-height-incr': 0.8, 'chin/chin-cleft-incr': 1.0, 'mouth/mouth-scale-horiz-incr': 0.8, 'nose/nose-curve-convex': 0.6, 'forehead/forehead-scale-vert-incr': 0.2}),
    # nearly fifty, drawn, large ears, deep lines
    F(age=0.78, weight=0.28, skin=2, shapes={'head/head-oval': 0.7, 'nose/nose-scale-vert-incr': 0.9, 'nose/nose-base-down': 0.5, **two('cheek/{0}-cheek-volume-decr', 1.0), **two('ears/{0}-ear-scale-incr', 0.9), **two('ears/{0}-ear-lobe-incr', 0.8), 'mouth/mouth-angles-down': 0.7}),
    # broken nose, strong chin, lips pressed together
    F(age=0.28, weight=0.42, skin=1, shapes={'head/head-diamond': 0.8, 'nose/nose-width2-incr': 1.0, 'nose/nose-curve-concave': 0.5, 'nose/nose-trans-in': 0.6, 'chin/chin-prominent-incr': 1.0, 'chin/chin-jaw-drop-decr': 0.4, 'expression/units/caucasian/mouth-compression': 0.8, **eyes('eyebrows-{0}-inner-up', 0.3)}),
    # slight, soft, eyebrows raised, long neck
    F(age=0.04, weight=0.22, skin=0, shapes={'head/head-oval': 0.8, 'head/head-scale-horiz-decr': 0.7, 'nose/nose-scale-horiz-decr': 0.7, 'nose/nose-point-up': 0.4, 'chin/chin-width-decr': 0.9, 'neck/neck-scale-horiz-decr': 1.0, **eyes('eyebrows-{0}-up', 0.4), 'mouth/mouth-upperlip-volume-incr': 0.6}),
    # an old corporal: long, hump on the nose, heavy lids
    F(age=0.50, weight=0.46, skin=2, shapes={'head/head-rectangular': 0.9, 'nose/nose-hump-incr': 0.7, 'nose/nose-nostrils-width-incr': 0.8, 'chin/chin-height-incr': 0.5, 'chin/chin-bones-incr': 0.8, **eyes('eye-{0}-slit', 0.6), **two('ears/{0}-ear-scale-incr', 0.5)}),
    # broad cheekbones, flat short nose, pointed ears close to the head
    F(age=0.22, weight=0.44, skin=1, shapes={'head/head-round': 0.6, 'head/head-triangular': 0.4, **two('cheek/{0}-cheek-bones-incr', 0.9), 'nose/nose-scale-depth-decr': 0.7, 'nose/nose-width1-incr': 0.8, 'nose/nose-trans-up': 0.4, **two('ears/{0}-ear-wing-decr', 0.8), 'eyebrows/eyebrows-angle-down': 0.8, 'mouth/mouth-lowerlip-volume-incr': 0.6})]
# After the twelve: two from the Maghreb, two from West Africa, four from East Asia; five women, two old women, three children
people = lambda who, n: dict(FACES[n], people=who)
FACES += [people({'caucasian': 0.75, 'african': 0.25}, 1), people({'caucasian': 0.7, 'african': 0.3}, 8), people({'african': 1.0}, 0), people({'african': 1.0}, 6),
          people({'asian': 1.0}, 4), people({'asian': 1.0}, 11), people({'asian': 1.0}, 0), people({'asian': 1.0}, 7)]
she = lambda age, weight, skin, **more: dict(sex='female', age=age, weight=weight, skin=skin, shapes=more)
FACES += [she(0.05, 0.40, 0, **{'head/head-oval': 0.6}), she(0.18, 0.45, 0, **{'head/head-round': 0.7, 'nose/nose-scale-vert-decr': 0.4}), she(0.35, 0.50, 1, **{'head/head-square': 0.5, 'cheek/l-cheek-bones-incr': 0.6, 'cheek/r-cheek-bones-incr': 0.6}),
          she(0.42, 0.55, 1, **{'head/head-fat-incr': 0.5, 'nose/nose-volume-incr': 0.6}), she(0.10, 0.32, 0, **{'head/head-invertedtriangular': 0.7, 'nose/nose-greek-incr': 0.5}),
          she(0.85, 0.50, 2, **{'head/head-round': 0.5, 'nose/nose-point-down': 0.6}), she(0.95, 0.32, 2, **{'head/head-oval': 0.8, 'nose/nose-hump-incr': 0.6})]
FACES += [dict(age=-1, weight=0.45, skin=3, shapes={}), dict(sex='female', age=-1, weight=0.42, skin=3, shapes={}), dict(age=-1, weight=0.40, skin=3, shapes={'head/head-oval': 0.8, 'ears/l-ear-wing-incr': 0.8, 'ears/r-ear-wing-incr': 0.8})]
EUROPE, MAGHREB, AFRICA, ASIA, WOMEN, GRANDMOTHERS, CHILDREN = range(12), (12, 13), (14, 15), (16, 17, 18, 19), range(20, 25), (25, 26), (27, 28, 29)


# How skin is painted: its colour, how much blood shows, two days' beard and its colour, how deep the folds are, hair, the white in it
K = lambda **k: dict(dict(red=0.8, beard=0.6, shade=V(0.50, 0.52, 0.57), old=0.7, hair=V(0.050, 0.030, 0.018), white=0.0, ring=0.7), **k)
SKINS = dict(
    fair=K(tone=V(0.400, 0.272, 0.200), beard=0.30, shade=V(0.72, 0.74, 0.80), old=0.35, hair=V(0.095, 0.058, 0.032), ring=0.45, red=0.9),
    weathered=K(tone=V(0.325, 0.212, 0.150), beard=0.75, shade=V(0.42, 0.44, 0.50), old=0.8, hair=V(0.030, 0.019, 0.013), ring=0.8, red=1.0),
    old=K(tone=V(0.345, 0.235, 0.172), beard=0.62, shade=V(0.62, 0.66, 0.72), old=1.25, hair=V(0.070, 0.060, 0.052), white=1.0, ring=1.0),
    olive=K(tone=V(0.330, 0.212, 0.138), beard=0.55, shade=V(0.45, 0.45, 0.48), old=0.4, hair=V(0.020, 0.014, 0.011), red=0.5, ring=0.7),
    southern=K(tone=V(0.270, 0.168, 0.106), beard=0.85, shade=V(0.32, 0.32, 0.35), old=0.9, hair=V(0.018, 0.013, 0.010), red=0.5, ring=0.9),
    maghreb=K(tone=V(0.225, 0.134, 0.082), beard=0.75, shade=V(0.34, 0.33, 0.34), old=0.8, hair=V(0.014, 0.010, 0.008), red=0.35, ring=0.9),
    african=K(tone=V(0.072, 0.040, 0.027), beard=0.30, shade=V(0.55, 0.55, 0.55), old=0.6, hair=V(0.008, 0.006, 0.005), red=0.15, ring=0.4),
    asian=K(tone=V(0.340, 0.222, 0.142), beard=0.18, shade=V(0.55, 0.55, 0.57), old=0.4, hair=V(0.012, 0.010, 0.009), red=0.35, ring=0.6),
    asian_old=K(tone=V(0.290, 0.186, 0.118), beard=0.25, shade=V(0.55, 0.55, 0.57), old=1.1, hair=V(0.014, 0.012, 0.011), red=0.35, white=0.35, ring=0.9),
    woman=K(tone=V(0.410, 0.280, 0.210), beard=0.0, old=0.12, hair=V(0.085, 0.052, 0.030), red=0.9, ring=0.25, brow=0.6, lips=1.0),
    country=K(tone=V(0.350, 0.226, 0.160), beard=0.0, old=0.75, hair=V(0.060, 0.040, 0.027), red=1.1, ring=0.6, brow=0.7, lips=0.5),
    grandmother=K(tone=V(0.360, 0.248, 0.184), beard=0.0, old=1.5, hair=V(0.085, 0.080, 0.076), red=0.7, white=1.0, ring=1.0, brow=0.4, lips=0.2),
    child=K(tone=V(0.430, 0.295, 0.222), beard=0.0, old=0.0, hair=V(0.120, 0.075, 0.040), red=1.1, ring=0.2, brow=0.5, lips=0.6))

# u and v of the base mesh's own chart that head and one hand fill
HEAD_AT, HAND_AT = (0.640, 0.995, 0.145, 0.822), (0.358, 0.558, 0.008, 0.200)
_men = {}


def man(face):
    if face not in _men:
        k = FACES[face % len(FACES)]
        _men[face] = anatomy.Man(k.get('sex', 'male'), k.get('people'), age=k['age'], weight=k['weight'], shapes={n: 0.60 * v for n, v in k['shapes'].items()})
    return _men[face]


def quads():
    """The faces of the head (with the neck to under the collar), of the left and the right hand, by their middles in the usual man."""
    m = man(0)
    on = m.faces('body')
    f, uv = anatomy.FACES[on], anatomy.UV[anatomy.FUV[on]]
    c, u = m.p[f].mean(1), uv.mean(1)
    head = (u[:, 0] > 0.64) & (u[:, 1] > 0.145) & (u[:, 1] < 0.822)
    neck = (c[:, 2] > 1.452) & (np.abs(c[:, 1]) < 0.085) & ~head & (u[:, 0] < 0.6) & (u[:, 1] > 0.7)
    ear = (u[:, 0] < 0.16) & (u[:, 1] > 0.5) & (u[:, 1] < 0.65)
    d = ARM_DIR * V(1, 1, 1)
    hand = [((c - WRIST * V(1, g, 1)) @ (ARM_DIR * V(1, g, 1)) > -0.035) & (c[:, 1] * g > 0.3) for g in (1, -1)]
    return f, uv, head, neck, ear, hand


def paint(sheet, P, N, skin):
    """A face of the usual man; P, N: place and normal of the skin under each texel, before his own features. skin: one of SKINS."""
    x, y, z = P[..., 0], np.abs(P[..., 1]), P[..., 2]
    side = np.sign(P[..., 1])
    g = lambda d, s: np.exp(-(d / s) ** 2)
    a = SKINS[skin]
    tone, lips, brows = a['tone'], a.get('lips', 0.3), a.get('brow', 1.0)
    c = np.ones((*x.shape, 3)) * tone
    red = V(1.04, 0.88, 0.86)
    pale = V(1.06, 1.05, 1.04)
    to = lambda k, m: c * (1 + np.clip(k, 0, 1)[..., None] * (np.asarray(m) - 1))
    face = smooth(0.02, 0.06, x)
    c = to(g(y - 0.048, 0.020) * g(z - 1.630, 0.020) * face * 0.9 * a['red'], red)       # cheeks
    c = to(g(y, 0.013) * g(z - 1.629, 0.011) * face * 0.9 * a['red'], red)               # the nose
    c = to(smooth(0.066, 0.076, y) * g(x - 0.005, 0.04) * 0.9 * a['red'], red)                                # ears
    c = to(g(z - 1.712, 0.016) * face * 0.5, pale)
    c = to(np.hypot((y - 0.031) / 0.020, (z - 1.660) / 0.011) < 1, [0.93, 0.84, 0.86])
    c = to(np.exp(-((y - 0.030) / 0.017) ** 2 - ((z - 1.656) / 0.008) ** 2) * a['ring'] * face, [0.78, 0.70, 0.76])       # rings under the eyes
    c = to(np.exp(-((y - 0.018) / 0.008) ** 2 - ((z - 1.672) / 0.012) ** 2) * 0.5 * face, [0.80, 0.70, 0.70])
    # Beard: two days old, blue under fair skin, thicker about the mouth and chin
    low = 1.632 - 0.10 * np.clip(y - 0.050, 0, 1) + 0.55 * np.clip(0.058 - x, 0, 0.08)
    beard = smooth(0.006, -0.010, z - low) * smooth(1.520, 1.552, z) * smooth(-0.012, 0.012, x)
    lip = np.exp(-((z - 1.5905 + 0.10 * np.clip(y - 0.008, 0, 1) * np.sign(z - 1.5905)) / 0.0093) ** 4) * smooth(0.0275, 0.019, y) * smooth(0.09, 0.10, x)
    beard = beard * (1 - lip) * (1 - 0.55 * g(y - 0.045, 0.012) * g(z - 1.618, 0.012))
    r = np.random.default_rng(sheet.seed + 50)
    hairs = blur(r.normal(0, 1, x.shape), 1) * 2.4
    much = a['beard']
    grain = np.clip(0.62 + 0.55 * hairs, 0, 1.3)
    c = c * (1 - (beard * much * grain)[..., None] * (1 - a['shade']))
    # Lips
    c = c * (1 - lip[..., None]) + tone * V(0.88 + 0.06 * lips, 0.78 - 0.20 * lips, 0.76 - 0.16 * lips) * lip[..., None]
    c *= (1 - 0.62 * np.exp(-((z - 1.5913 - 0.0008 * np.cos(y * 160)) / 0.0012) ** 2) * smooth(0.030, 0.026, y) * smooth(0.09, 0.10, x))[..., None]
    c *= (1 - 0.30 * g(z - 1.5775, 0.003) * smooth(0.020, 0.010, y) * smooth(0.09, 0.10, x))[..., None]
    # Freckles, pores and blotches
    c *= (1 + 0.055 * sheet.noise(0.012, 11) + 0.05 * sheet.noise(0.05, 12))[..., None]
    c = to(np.clip(sheet.noise(0.03, 13) * 0.8, 0, 1) * 0.5, [1.07, 0.88, 0.86])
    c *= (1 + 0.035 * hairs)[..., None]
    # Folds
    old = a['old']
    h = np.zeros_like(x)
    nl = np.abs(y - (0.019 + 0.42 * np.clip(1.626 - z, 0, 0.05)))             # from the nose to the corners of the mouth
    h -= 0.9 * old * np.exp(-(nl / 0.0026) ** 2) * smooth(1.590, 1.600, z) * smooth(1.634, 1.624, z) * face
    for k, zz in enumerate((1.722, 1.712, 1.7025)):
        h -= 0.45 * old * np.exp(-((z - zz - 0.003 * np.cos(y * 70 + k)) / 0.0011) ** 2) * smooth(0.045, 0.030, y) * face
    for k in range(3):                                                      # crow's feet
        h -= 0.4 * old * np.exp(-((z - 1.668 + (k - 1) * 0.35 * (y - 0.046)) / 0.0009) ** 2) * smooth(0.047, 0.050, y) * smooth(0.066, 0.058, y) * face
    h -= 0.7 * old * np.exp(-((y - 0.0055 - 0.10 * (1.690 - z)) / 0.0012) ** 2) * g(z - 1.688, 0.006) * face
    sheet.height += h + 0.10 * hairs * (0.4 + beard) + 0.12 * sheet.noise(0.004, 14, 2)
    c *= (1 + 0.45 * np.clip(h, -1, 0))[..., None]
    # Brows: hairs that lie outwards
    hair = a['hair']
    strand = sheet.noise(0.006, 15, 3, (0.35, 2.2))
    mid = 1.6905 + 0.0055 * np.exp(-((y - 0.036) / 0.018) ** 2) - 0.10 * np.clip(y - 0.042, 0, 1)
    brow = np.exp(-((z - mid) / (0.0042 - 0.035 * np.clip(y - 0.030, 0, 0.03))) ** 2) * smooth(0.009, 0.015, y) * smooth(0.058, 0.047, y) * face
    k = np.clip(brow * (0.85 + 0.9 * strand), 0, 1) * brows
    c = c * (1 - 0.88 * k[..., None]) + hair * 0.88 * k[..., None]
    sheet.height += 0.5 * k
    # The rim of the lids, dark with lashes
    eye = np.hypot((y - 0.0305) / 0.0150, (z - 1.6685) / 0.0062)
    k = np.exp(-((eye - 1.0) / 0.16) ** 2) * (0.55 + 0.45 * smooth(1.666, 1.672, z)) * face
    c *= (1 - 0.72 * np.clip(k, 0, 1))[..., None]
    # Hair: cropped at the sides and behind, longer above
    line = np.where(x > 0.0, 1.722 + 0.05 * np.clip(0.05 - x, 0, 1) - 0.9 * np.clip(0.052 - x, 0, 0.055) * smooth(0.055, 0.066, y), 1.650 - 0.055 * smooth(-0.02, -0.06, x))
    line = np.where((x > -0.022) & (x < 0.026) & (y > 0.055), np.maximum(line, 1.655), line)
    ear = np.exp(-(np.hypot((x - 0.004) / 0.024, (z - 1.652) / 0.034)) ** 4) * smooth(0.066, 0.072, y)
    k = smooth(-0.006, 0.006, z - line + 0.004 * sheet.noise(0.012, 16)) * (1 - ear)
    crop = np.clip(0.55 + 0.45 * smooth(1.655, 1.715, z), 0, 1)
    k = np.clip(k * crop * (1 + 0.35 * hairs * (1 - crop) + 0.25 * strand), 0, 1)
    grey = V(0.16, 0.15, 0.14)
    top = hair * (0.75 + 0.7 * smooth(-0.6, 0.6, strand))[..., None]
    if a['white']:
        top = top * (1 - 0.5 * a['white']) + 0.5 * a['white'] * grey * (0.7 + 0.5 * smooth(-0.3, 0.5, hairs))[..., None]
    c = c * (1 - k[..., None]) + top * k[..., None]
    sheet.height += 0.8 * k * (0.5 + strand)
    sheet.rgb = c
    sheet.rough[:] = SKIN
    sheet.rough = np.where(k > 0.6, CANVAS, sheet.rough)
    # The dirt of a week: at the neck, in the folds
    sheet.lay((0.07 + smooth(1.56, 1.47, z) * 0.22) * (0.4 + 0.6 * min(1, a['beard'] * 3)) + 0.16 * (0.3 + 0.7 * min(1, a['beard'] * 3)) * np.clip(sheet.noise(0.04, 17), 0, 1), np.minimum(tone * 0.5, V(0.10, 0.075, 0.05)))
    sheet.hollow = 0.8


def paint_hand(sheet, P, N, along, tone):
    """along: metres from the wrist to the fingertips."""
    c = np.ones((*along.shape, 3)) * tone
    k = sheet.noise(0.03, 3)
    c *= (1 + 0.10 * k + 0.05 * sheet.noise(0.006, 4))[..., None]
    c = c * (1 + smooth(0.07, 0.10, along)[..., None] * (V(1.02, 0.90, 0.87) - 1))
    sheet.rgb, sheet.rough[:] = c, SKIN
    sheet.height += 0.25 * sheet.noise(0.005, 5, 3)
    sheet.lay(np.clip(0.18 + 0.5 * sheet.noise(0.02, 6), 0, 0.5), V(0.09, 0.065, 0.045))
