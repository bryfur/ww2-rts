"""People without uniform, as armies.py has the soldiers: two pages, men and women, for all lands."""
import math
import numpy as np
from kit import V, smooth, srgb, TAU
import cuts, dress
from page import *
from wardrobe import Wardrobe


class Folk(Wardrobe):
    """The main table is made up of what most of them have."""
    STUFFS = {**Wardrobe.STUFFS, 'kerchief': (448, 256), 'straw': (256, 160), 'tin': (64, 64), 'messtin': (64, 64), 'roll': (256, 192), 'spadecase': (64, 64), 'bayonet': (32, 64), 'hide': (64, 64), 'puttee': (64, 64), 'helmet': (384, 192), 'belt': (512, 48), 'hair': (384, 256)}

    def __init__(self, some, skins):
        t = lambda h: srgb(h) / 0.8
        main = dict(coat=t('#5a5449'), collar=(t('#5a5449'), 'cloth'), legs=t('#504d48'), boots=('low', t('#3a2f27'), None), belt=None, leather=t('#4a3a2c'), canvas=t('#a09880'), tin=t('#6a6a62'), felt=t('#5a4c3c'), hat=('cap', t('#4c4a44')))
        super().__init__(some, main, own_skins=skins)

    def own(self):
        s = self.page.sheet('kerchief', 0.70, 0.40, rgb=V(0.3, 0.3, 0.3), rough=WOOL, seed=480)      # printed: small sprigs, two lines along its edge, which is below
        s.wear(0.06), s.weave(0.04, False)
        a, b = s.x / 0.034, s.z / 0.030
        x, y = (a + 0.5 * (np.floor(b) % 2)) % 1 - 0.5, b % 1 - 0.5
        r, w = np.hypot(x, y), np.arctan2(y, x)
        k = smooth(0.30, 0.24, r / (0.86 + 0.14 * np.cos(5 * w))) * smooth(0.05, 0.09, r) * (s.z > 0.07)
        k = np.maximum(k, np.maximum(np.exp(-((s.z - 0.022) / 0.003) ** 2), np.exp(-((s.z - 0.044) / 0.005) ** 2)))
        s.rgb *= (0.94 + 0.50 * k)[..., None]
        s = self.page.sheet('straw', 0.50, 0.30, rgb=V(0.3, 0.3, 0.3), rough=CANVAS, seed=481)        # plaited in rounds
        n = np.abs(np.sin(s.z * TAU / 0.012)) ** 0.5
        s.height += 1.2 * n + 0.5 * np.sin((s.x + (np.floor(s.z / 0.006) % 2) * 0.004) * TAU / 0.008)
        s.rgb *= (0.72 + 0.28 * n + 0.10 * s.noise(0.01, 3))[..., None]

    def helmet_colour(self):
        return srgb('#4c4a44')


PAGES, ARMIES = {}, {}
folk = [n for n in dress.LOOKS if all(hasattr(f, 'who') for f in dress.LOOKS[n])]
for page, she, skins in (('CivilMen', False, ('fair', 'weathered', 'old', 'child')), ('CivilWomen', True, ('woman', 'country', 'grandmother', 'child'))):
    PAGES[page] = [n for n in folk if ('skirt' in dress.LOOKS[n][0].who) == she]
    ARMIES[page] = lambda some=PAGES[page], skins=skins: Folk(some, skins)
