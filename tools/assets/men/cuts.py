"""How the armies' and civil clothes are cut: what is painted on the pieces of a pattern (tailor.py). Coordinates are metres on the man: x to his left from the middle, z up
from the ground; on a sleeve z runs from 0 at the shoulder to -0.55 at the wrist.

UPPER[name](breast, back, sleeves, w)   blouse, coat, shirt: what lies above the belt
LOWER[name](before, behind, w)          and what hangs below it
Every painter gets the bare cloth with its folds and adds seams, pockets, buttons, wear and dirt. w: the wardrobe, for its colours."""
import math
import numpy as np
from kit import V, smooth, srgb, TAU
from page import *

UPPER, LOWER = {}, {}
DUST = V(0.185, 0.150, 0.105)
BRONZE, DULL, HORN, BLACK = '#6e6a50', '#7d8078', '#4a4036', '#2a2a2a'


def upper(name):
    return lambda f: UPPER.__setitem__(name, f) or f


def lower(name):
    return lambda f: LOWER.__setitem__(name, f) or f


# ---- Pieces of tailoring ----
def pocket(s, x, z0, z1, wide, high=1.5, flap=0.055, scallop=0.0, pleat=False, button=DULL, bulge=0.0, sewn=True, over=0.008, lean=0.0):
    """A patch pocket; its flap (metres deep, 0: none), the point of the flap's edge, a pleat down the middle."""
    d = s.box(x, z0, z1, wide, 0.010, lean=lean)
    s.shape(d, high, 0.0018, 0.40, bulge=bulge)
    if sewn:
        w = wide / 2 - 0.004
        s.stitch(x - w, z0 + 0.005, x - w, z1 - 0.01), s.stitch(x + w, z0 + 0.005, x + w, z1 - 0.01), s.stitch(x - w, z0 + 0.004, x + w, z0 + 0.004)
    if pleat:
        s.shape(np.maximum(np.abs(s.x - x) - 0.016, d), 1.0, 0.0018, 0.28)
    if flap:
        s.shape(s.box(x, z1 - flap, z1 + 0.010, wide + over, 0.006, scallop, lean=lean), high + 0.8, 0.0018, 0.50)
        if button:
            s.button(x, z1 - flap + 0.010 + scallop * 0.1, 0.0092, button)


def buttons(s, zs, x=0.0, rgb=DULL, r=0.0095):
    for z in zs:
        s.button(x, z, r, rgb)


def closing(s, x=-0.014, z0=0.6, z1=1.47, lap=1.1):
    """One side laid over the other."""
    s.seam(x, z0, x, z1, 0.6, 0.0025, lap), s.stitch(x + 0.005, z0, x + 0.005, z1)


def usual_back(s, sweat=0.20, seam=True):
    if seam:
        s.seam(0, 0.98, 0, 1.52, 0.5, 0.0022, 0.4)
    s.lay(np.clip(0.05 + 0.18 * s.noise(0.12, 31), 0, 0.2), DUST)
    s.rgb *= (1 - sweat * np.exp(-(s.x / 0.08) ** 2 - ((s.z - 1.28) / 0.12) ** 2))[..., None]


def usual_sleeves(sleeves, cuff=-0.435, turned=1.1, elbows=1.0, button=None):
    for i, t in enumerate(sleeves):
        if cuff:
            t.seam(-0.3, cuff, 0.3, cuff, 0.6, 0.0022)
            t.height += turned * smooth(cuff + 0.002, cuff - 0.001, t.z)
        t.lay(np.exp(-((t.z + 0.30) / 0.06) ** 2) * np.clip(0.30 + 0.5 * t.noise(0.03, 32), 0, 0.6) * (i in (0, 2)) * elbows, DUST * 0.9)
        t.rgb *= (1 - 0.28 * smooth(-0.50, -0.56, t.z))[..., None]
        if button and i in (1, 3):
            buttons(t, (-0.525, -0.500), 0.0, button, 0.007)


def hem(s, z, much=0.34):
    s.seam(-0.6, z + 0.017, 0.6, z + 0.017, 0.5, 0.0022), s.stitch(-0.6, z + 0.018, 0.6, z + 0.018)
    s.lay(smooth(z + 0.13, z - 0.01, s.z + 0.05 * s.noise(0.05, 33)) * much, DUST)


def dusty(s, much=0.18):
    s.lay(np.clip(0.05 + much * s.noise(0.12, 31), 0, 0.2), DUST)


def slit(s, z1=1.03, x=0.0):
    s.seam(x, 0.3, x, z1, 1.2, 0.003, 1.2)


def shirt_front(s, tie='#3b3530', shirt='#c9c4b4', deep=1.20, wide=0.070, lapel=0.045, top=1.47):
    """Worn open at the breast: shirt, tie, lapels."""
    v = wide * np.clip((s.z - deep) / (top - deep), 0, 1)
    open_ = np.abs(s.x) - v
    s.lay(smooth(0.0012, -0.0012, open_), srgb(shirt) * 0.92)
    s.rgb *= (1 - 0.5 * np.exp(-((open_ + 0.002) / 0.006) ** 2) * (s.z > deep))[..., None]
    s.height += 1.8 * smooth(-0.001, 0.0015, open_) * (s.z > deep)
    if tie:
        t = np.abs(s.x) - (0.013 + 0.09 * np.clip(top - 0.02 - s.z, 0, 0.16))
        s.shape(np.maximum(np.maximum(t, open_ + 0.002), s.z - (top - 0.004)), 1.2, 0.0014, 0.35, srgb(tie), 1.0)
    if lapel:
        out = lapel * np.clip((s.z - deep) / 0.19, 0, 1) * (1 - 0.35 * smooth(1.40, 1.46, s.z))
        d = np.where(s.z > deep, np.maximum(open_ - out, -open_), 1.0)
        s.shape(d, 1.5, 0.0016, 0.45)
        for g in (-1, 1):                       # the notch
            s.seam(g * (wide * 0.78), 1.408, g * (wide * 0.78 + lapel), 1.398, 1.0, 0.0022)


# ---- Uniforms ----
@upper('german_upper')
def _(s, back, sleeves, w):                     # the blouse of 1936: pleated pockets with scalloped flaps, five buttons
    closing(s)
    for g in (-1, 1):
        pocket(s, g * 0.105, 1.165, 1.315, 0.128, scallop=0.016, flap=0.053, pleat=True)
    buttons(s, (1.090, 1.176, 1.262, 1.348, 1.434))
    dusty(s), usual_back(back), usual_sleeves(sleeves)


@lower('german_skirt')
def _(s, tail, w):
    closing(s), s.button(0.0, 0.985)
    for g in (-1, 1):
        pocket(s, g * 0.172, 0.775, 0.950, 0.180, 2.0, 0.065, 0.018, bulge=2.0, over=0.010)
    slit(tail), hem(s, 0.735), hem(tail, 0.735)


@upper('polish_upper')
def _(s, back, sleeves, w):                     # wz. 36: a row of six matt buttons, four pockets with pointed flaps
    closing(s)
    for g in (-1, 1):
        pocket(s, g * 0.105, 1.170, 1.315, 0.125, scallop=0.012, pleat=True, button=BRONZE)
    buttons(s, np.linspace(1.085, 1.440, 6), rgb=BRONZE)
    dusty(s), usual_back(back), usual_sleeves(sleeves, -0.45, 0.8)


@lower('polish_skirt')
def _(s, tail, w):
    closing(s), s.button(0.0, 0.985, rgb=BRONZE)
    for g in (-1, 1):
        pocket(s, g * 0.170, 0.775, 0.955, 0.172, 2.0, 0.065, 0.012, button=BRONZE, bulge=2.0)
    slit(tail), hem(s, 0.735), hem(tail, 0.735)


@upper('soviet_upper')
def _(s, back, sleeves, w):                     # the shirt-tunic of 1935, to pull over the head: a placket half way down, breast pockets, gathered cuffs
    s.shape(s.box(0.0, 1.225, 1.49, 0.040, 0.004), 1.2, 0.0016, 0.35)
    s.stitch(-0.016, 1.23, -0.016, 1.47), s.stitch(0.016, 1.23, 0.016, 1.47)
    for g in (-1, 1):
        pocket(s, g * 0.105, 1.180, 1.320, 0.120, 1.3, 0.050, 0.010, button=BRONZE)
    buttons(s, (1.275, 1.355, 1.435), rgb=BRONZE, r=0.0080)
    dusty(s, 0.24), usual_back(back, 0.32, False)
    for g in (-1, 1):
        back.seam(g * 0.25, 1.44, 0.0, 1.415, 0.4)
    usual_sleeves(sleeves, -0.50, -0.4)
    for t in sleeves:                           # gathers at the cuff
        t.height += 0.9 * np.cos(t.x * TAU / 0.021 + 2 * t.noise(0.05, 8)) * smooth(-0.40, -0.49, t.z) * (t.z > -0.50)


@lower('soviet_skirt')
def _(s, tail, w):
    hem(s, 0.735, 0.28), hem(tail, 0.735, 0.28)


@upper('coat_upper')
def _(s, back, sleeves, w):                     # a greatcoat with two rows of buttons
    s.seam(0.085, 0.98, 0.070, 1.47, 0.8, 0.003, 1.6)
    for x in (-0.058, 0.062):
        buttons(s, (1.10, 1.21, 1.32, 1.42), x, BRONZE, 0.0110)
    dusty(s), usual_back(back, 0.0), usual_sleeves(sleeves, -0.40, 1.8, 0.6)
    back.shape(np.abs(back.z - 1.02) - 0.020, 1.4, 0.002, 0.4)


@upper('capote_upper')
def _(s, back, sleeves, w):                     # the French greatcoat of 1938, with one row
    closing(s, -0.030, lap=1.5)
    buttons(s, np.linspace(1.09, 1.43, 5), 0.0, BRONZE, 0.0110)
    dusty(s), usual_back(back, 0.0), usual_sleeves(sleeves, -0.42, 1.6, 0.6)


@lower('coat_skirt')
def _(s, tail, w):                              # the long skirt of a coat, slit behind, pockets with slanting flaps
    s.seam(-0.030, 0.3, -0.030, 1.03, 0.8, 0.003, 1.6)
    buttons(s, (0.97, 0.84), 0.0, BRONZE, 0.0110)
    for g in (-1, 1):
        s.shape(s.box(g * 0.185, 0.865, 0.935, 0.175, 0.006, 0.0), 2.4, 0.002, 0.5)
    slit(tail, 0.90)
    for t in (s, tail):
        t.lay(smooth(0.66, 0.36, t.z + 0.10 * t.noise(0.07, 33)) * 0.50, DUST * 0.8, 0.93)


@upper('battle_upper')
def _(s, back, sleeves, w):                     # British battledress: buttons hidden, two pleated pockets, a waistband
    closing(s, -0.022, lap=1.6)
    for g in (-1, 1):
        pocket(s, g * 0.112, 1.135, 1.310, 0.140, 1.8, 0.055, 0.0, True, None, bulge=2.5)
    for t in (s, back):
        t.shape(np.abs(t.z - 1.040) - 0.027, 1.6, 0.002, 0.45)
    s.shape(s.box(0.045, 1.020, 1.060, 0.045, 0.003), 1.6, 0.0012, 0.45, srgb('#86806a'), 1.0, PAINT)
    dusty(s), usual_back(back), usual_sleeves(sleeves, -0.49, 0.9)


@upper('tank_upper')
def _(s, back, sleeves, w):                     # the short black jacket of the armour, crossed over
    s.seam(0.075, 0.98, 0.085, 1.31, 1.0, 0.003, 1.8), s.seam(0.085, 1.31, -0.012, 1.45, 1.0, 0.003, 1.8)
    for g in (-1, 1):
        s.shape(np.maximum(np.abs(s.x - g * (0.045 + 0.35 * np.clip(s.z - 1.30, 0, 0.12))) - 0.030, np.abs(s.z - 1.385) - 0.055), 1.4, 0.0018, 0.45)
    buttons(s, (1.10, 1.19, 1.28), 0.068, BLACK, 0.008)
    dusty(s, 0.10), usual_back(back, 0.1), usual_sleeves(sleeves, 0, 0, 0.4)


@upper('quilt_upper')
def _(s, back, sleeves, w):                     # the padded jacket, quilted from top to bottom
    closing(s, -0.02)
    buttons(s, np.linspace(1.10, 1.42, 4), rgb=BRONZE)
    for t in (s, back, *sleeves):
        k = np.abs(np.sin(t.x / 0.045 * math.pi))
        t.height += 5.0 * k ** 0.5
        t.rgb *= (0.75 + 0.25 * k ** 0.4)[..., None]
        dusty(t, 0.24)


@lower('quilt_skirt')
def _(s, tail, w):
    for t in (s, tail):
        k = np.abs(np.sin(t.x / 0.045 * math.pi))
        t.height += 5.0 * k ** 0.5
        t.rgb *= (0.75 + 0.25 * k ** 0.4)[..., None]
        hem(t, 0.735, 0.5)


@upper('mono_upper')
def _(s, back, sleeves, w):                     # an overall: buttoned from top to bottom, two breast pockets
    closing(s, -0.018, lap=0.9)
    for g in (-1, 1):
        pocket(s, g * 0.110, 1.190, 1.310, 0.115, 1.0, 0.0, 0, False, None)
    buttons(s, np.linspace(1.07, 1.44, 6), rgb='#5a564c', r=0.0080)
    for t in (s, back):
        t.seam(-0.6, 1.045, 0.6, 1.045, 1.6, 0.004)
    grease(s), grease(back), usual_back(back, 0.15), usual_sleeves(sleeves, -0.50, 0.7)


def grease(s, much=0.6):
    s.lay(np.clip(s.noise(0.045, 41) * 1.7 - 0.55, 0, 1) * much, V(0.028, 0.023, 0.018), 0.75)


@upper('sailor_upper')
def _(s, back, sleeves, w):                     # a blouse to pull over the head, the broad collar with its pale lines over shoulders and back
    navy, pale = srgb('#2c3340'), srgb('#b9b8b0')
    vee = 0.075 * np.clip((s.z - 1.29) / 0.17, 0, 1)
    a = np.abs(s.x)
    s.lay((a < vee) & (s.z > 1.29), srgb('#c4c1b6'))
    d = np.where(s.z > 1.28, np.maximum(a - vee - 0.055 * np.clip((s.z - 1.27) / 0.10, 0, 1), vee - a), 1.0)
    s.shape(d, 1.4, 0.0016, 0.4, navy)
    b = np.maximum(1.285 - back.z, np.abs(back.x) - 0.185)
    back.shape(b, 1.4, 0.0016, 0.4, navy)
    for t, k in ((s, d), (back, b)):
        for e in (0.010, 0.017):
            t.lay(np.exp(-((k + e) / 0.0018) ** 2) * 0.9, pale)
    s.shape(np.hypot(s.x / 0.020, (s.z - 1.275) / 0.026) * 0.02 - 0.02, 3.0, 0.002, 0.4, srgb('#23252a'))
    usual_sleeves(sleeves, -0.50, 0.6, 0.2)


# ---- Open collars ----
@upper('italian_upper')
def _(s, back, sleeves, w):                     # open, shirt and tie of the same grey green, three buttons
    closing(s, -0.020, z1=1.20)
    for g in (-1, 1):
        pocket(s, g * 0.112, 1.150, 1.275, 0.112, scallop=0.010, pleat=True, button=BRONZE)
    shirt_front(s, '#4e5448', '#747a69')
    buttons(s, (1.065, 1.130, 1.195), 0.004, BRONZE)
    dusty(s), usual_back(back), usual_sleeves(sleeves, -0.44, 0.9)


@upper('blackshirt_upper')
def _(s, back, sleeves, w):                     # the same tunic over a black shirt
    closing(s, -0.020, z1=1.20)
    for g in (-1, 1):
        pocket(s, g * 0.112, 1.150, 1.275, 0.112, scallop=0.010, pleat=True, button=BRONZE)
    shirt_front(s, '#1c1b1b', '#292828')
    buttons(s, (1.065, 1.130, 1.195), 0.004, BRONZE)
    dusty(s), usual_back(back), usual_sleeves(sleeves, -0.44, 0.9)


@upper('officer_upper')
def _(s, back, sleeves, w):                     # the open tunic of the west's officers
    closing(s, -0.020, z1=1.20)
    for g in (-1, 1):
        pocket(s, g * 0.112, 1.150, 1.290, 0.118, scallop=0.012, pleat=True, button='#8a7747')
    shirt_front(s, '#5d5138', '#998d6b')
    buttons(s, (1.065, 1.130, 1.195), 0.004, '#8a7747', 0.0100)
    dusty(s, 0.08), usual_back(back, 0.08), usual_sleeves(sleeves, -0.45, 0.9, 0.3)


@upper('suit_upper')
def _(s, back, sleeves, w):
    closing(s, -0.020, z1=1.20)
    shirt_front(s)
    s.shape(s.box(0.110, 1.300, 1.318, 0.095, 0.002, lean=0.0), 1.2, 0.0012, 0.45)
    buttons(s, (1.065, 1.130, 1.195), 0.004, HORN)
    dusty(s, 0.10), usual_back(back, 0.05), usual_sleeves(sleeves, 0, 0, 0.3, HORN)


@lower('suit_skirt')
def _(s, tail, w):
    s.seam(-0.020, 0.7, -0.020, 1.03, 0.6, 0.0025, 1.0)
    for g in (-1, 1):
        s.shape(s.box(g * 0.165, 0.905, 0.955, 0.155, 0.005), 1.6, 0.0018, 0.45)
    slit(tail, 0.93), hem(s, 0.735, 0.22), hem(tail, 0.735, 0.22)


@upper('vest_upper')
def _(s, back, sleeves, w):                     # a waistcoat over the shirt, no tie
    shirt_front(s, None, '#c4baa1', 1.27, 0.080, 0.0)
    closing(s, -0.014, z1=1.27)
    for g in (-1, 1):
        s.shape(s.box(g * 0.105, 1.115, 1.130, 0.095, 0.002), 1.0, 0.0012, 0.45)
    buttons(s, np.linspace(1.045, 1.245, 5), 0.0, HORN, 0.0075)
    dusty(s, 0.12), usual_back(back, 0.1), usual_sleeves(sleeves, -0.50, 0.7, 0.4)


@upper('blouse_upper')
def _(s, back, sleeves, w):                     # a shirt, or a country woman's blouse
    s.shape(s.box(0.0, 1.0, 1.49, 0.034, 0.003), 0.9, 0.0014, 0.30)
    buttons(s, (1.16, 1.25, 1.34, 1.43), rgb='#8a8478', r=0.0060)
    dusty(s, 0.10), usual_back(back, 0.16, False), usual_sleeves(sleeves, -0.50, 0.7, 0.3)


def print_(s, scale=0.024, seed=3):
    """Small sprigs, a little lighter than the cloth."""
    a, b = s.x / scale, s.z / (scale * 0.9)
    k = np.hypot((a + 0.5 * (np.floor(b) % 2)) % 1 - 0.5, b % 1 - 0.5)
    s.rgb *= (0.92 + 0.42 * smooth(0.22, 0.12, k))[..., None]


@upper('dress_upper')
def _(s, back, sleeves, w):                     # printed cotton
    for t in (s, back, *sleeves):
        print_(t)
    buttons(s, (1.13, 1.21, 1.29, 1.37, 1.45), rgb='#8a8478', r=0.0065)
    s.seam(0, 1.0, 0, 1.48, 0.5)
    usual_back(back, 0.1, False), usual_sleeves(sleeves, -0.50, 0.6, 0.1)


@lower('long_skirt')
def _(s, tail, w):                              # wool, gathered at the waist
    for t in (s, tail):
        hem(t, 0.36, 0.45)


@lower('dress_skirt')
def _(s, tail, w):
    for t in (s, tail):
        print_(t)
        hem(t, 0.36, 0.15)
