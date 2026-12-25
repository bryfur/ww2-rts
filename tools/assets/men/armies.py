"""The armies and peoples as one sees them from near by: which men share a page, and what each army has for itself.

PAGES: name of a page -> names of its men in dress.LOOKS. ARMIES: name -> a function that makes its Wardrobe. men.py --near NAME."""
import numpy as np
from kit import V, smooth, srgb, TAU
import dress
from page import *
from wardrobe import Wardrobe, old

tone = srgb


class Germans(Wardrobe):
    def tabs(self, s):                          # the bars of the collar, dull grey, without any badge
        for g in (-1, 1):
            for zz in (0.074, 0.089):
                d = np.maximum(np.abs(s.x - g * 0.178) - 0.022, np.abs(s.z - zz) - 0.0042)
                s.shape(d, 0.7, 0.0010, 0.25, tone('#8a8c80'), 0.9)

    def strap(self, s, d):
        s.shape(np.abs(d + 0.0016) - 0.0014, 0.9, 0.0006, 0.2, tone('#a5a596'), 0.85)

    def rolled(self, s):
        """The army's shelter cloth of 1931: hard-edged splinters of brown and green on tan, with streaks of rain."""
        r = np.random.default_rng(77)
        brown, green = tone('#5b4634'), tone('#4c5a43')
        s.rgb[:] = tone('#8c8464') * 0.92
        for k in range(26):
            c, n = r.uniform([s.x0, s.z0], [s.x0 + s.wide, s.z0 + s.high]), r.integers(4, 6)
            a = np.sort(r.uniform(0, TAU, n))
            q = c + np.stack([np.cos(a), np.sin(a)], 1) * r.uniform(0.02, 0.055, (n, 1))
            d = np.full(s.x.shape, -1e9)
            for i in range(n):
                e = q[(i + 1) % n] - q[i]
                d = np.maximum(d, ((s.x - q[i, 0]) * e[1] - (s.z - q[i, 1]) * e[0]) / (np.hypot(*e) + 1e-9))
            s.lay(d < 0, brown if k % 2 else green)
        for _ in range(160):
            x, z = r.uniform(s.x0, s.x0 + s.wide), r.uniform(s.z0, s.z0 + s.high)
            s.lay(s.line(x, z, x + 0.004, z - 0.02)[0] < 0.0006, green * 0.8)


class Patches(Wardrobe):
    """A collar with a darker pointed patch at each end."""
    PATCH = '#3d4038'

    def tabs(self, s):
        for g in (-1, 1):
            x = (0.215 - np.abs(s.x)) if g else 0
            on = np.sign(s.x) == g
            d = np.maximum(np.maximum(-x, x - 0.052 - 0.3 * (0.022 - np.abs(s.z - 0.078))), np.abs(s.z - 0.078) - 0.021)
            s.shape(np.where(on, d, 1.0), 0.7, 0.0010, 0.25, tone(self.PATCH), 0.9)


class Frenchmen(Patches):
    PATCH = '#5a5548'


class Russians(Patches):
    PATCH = '#5a2f28'                           # the infantry's crimson, faded


NATIONS = {
    'German': (('German',), dress.GERMAN, Germans, 'north'),
    'Polish': (('Polish', 'Uhlan'), dress.POLISH, Patches, 'north'),
    'Soviet': (('Soviet',), dress.SOVIET, Russians, 'north'),
    'French': (('French',), dress.FRENCH, Frenchmen, 'north'),
    'British': (('British',), dress.BRITISH, Wardrobe, 'north'),
    'Italian': (('Italian',), dress.ITALIAN, Wardrobe, 'south'),
    'Central': (('Slovak', 'Czech', 'Romanian', 'Hungarian', 'Austrian'), dress.SLOVAK, Patches, 'north'),
    'Spanish': (('National', 'Republic', 'Requete', 'Militia', 'Moroccan', 'AssaultGuard', 'CivilGuard', 'Spanish'), None, Wardrobe, 'south')}
PAGES, ARMIES = {}, {}
for nation, (names, main, kind, region) in NATIONS.items():
    mine = [n for n in dress.LOOKS if n.startswith(names) and all(hasattr(f, 'how') for f in dress.LOOKS[n])]
    needs = {n: {Wardrobe.garment(f.how['d']['upper'], f.how['d']['skirt'], f.how['d'].get('cut', {}).get('hem', 0.735)) for f in dress.LOOKS[n]} | {f.how['d']['boots'][0] == 'low' for f in dress.LOOKS[n]} for n in mine}
    usual = needs.get({'Polish': 'PolishRifle', 'Central': 'SlovakRifle', 'Spanish': 'NationalBare'}.get(nation, nation + 'Rifle'))
    field = [n for n in mine if needs[n] <= usual]
    for page, some in ((nation, field), (nation + 'Rear', [n for n in mine if n not in field])):
        if some:
            PAGES[page] = some
            extra = [s for k, s in ((3, 'maghreb'), (4, 'african')) if any(f.how['skin'] == k for n in some for f in dress.LOOKS[n])]
            ARMIES[page] = lambda some=some, main=main, kind=kind, region=region, extra=extra: kind(some, main or dress.LOOKS[some[0]][0].how['d'], region, extra)


import folk                                     # noqa: E402  people without uniform
PAGES.update(folk.PAGES), ARMIES.update(folk.ARMIES)
