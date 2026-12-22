"""The German army's guns before the grey, by a-axis on a-guns' models: NAME_1936 is the same piece in the coat of three colours (earth yellow, green, brown in feathered patches) that ended with the order of 12 July 1937; shades as in
tools/assets/axis/colours.py, so that a gun matches its tractor. And the 10.5 cm leFH 16 that most batteries still had until the leFH 18 came (1935 to 1938): a howitzer 22 calibres long on the carriage of the 7.7 cm FK 16, which
served both (known), so it is made of a-guns' FK 16 nA with another barrel and cradle; its measures (2.31 m, 1525 kg, -10 to +40, wheels of 1.33 m) are remembered."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
from pieces import *
import kit, mats, check
_run, check.run = check.run, lambda *a, **k: None               # lefh18.py makes its gun as soon as it is read
import lefh18
check.run = _run
import at as tak, heavy, infantry, aa, field

COAT = ((.335, .378, .305), [((.530, .460, .325), .36, 2.2), ((.368, .290, .235), .30, 2.2)])


def three(make, size=2.0):
    """The same gun in three colours; its name ends in _1936."""
    def go():
        old = mats.coats
        def coats(rgb, spots=None, share=.33, seed=0, **k):
            if rgb is not mats.GREY: return old(rgb, spots, share, seed, **k)
            k['size'] = size; return old(COAT[0], [(c, s, size) for c, s, _ in COAT[1]], share, seed + 20, **k)
        mats.coats, kit.SUFFIX[0] = coats, '_1936'
        try: return make()
        finally: mats.coats, kit.SUFFIX[0] = old, ''
    return go


def lefh16(name='Howitzer105Old'):
    """10.5 cm leFH 16: the carriage of the FK 16 with a short thick barrel over a deep cradle."""
    build = Model.build; Model.build = lambda s, kind='gun', levels=(1, 2, 3): s
    try: g = field.fk16()
    finally: Model.build = build
    g.name = name + kit.SUFFIX[0]; Z = 1.06; e, b = (next(p for p in g.parts if p.name == n) for n in ('gun', 'barrel')); e.items.clear(); b.items.clear(); e.props['arc'] = [-10, 40]
    e.lathe([(-.78, .10), (-.76, .135), (1.00, .135), (1.04, .148), (1.09, .148), (1.10, .11), (1.13, .04)], 14, 'paint', at(0, 0, Z - .22)); e.box(-.74, .98, -.10, .10, Z - .15, Z - .09, 'paint', .01)
    for s in (-1, 1): e.box(-.74, .98, s * .135, s * .155, Z - .13, Z - .09, 'steel')
    barrel(b, 0, Z, [(-.44, .145), (.42, .140), (.48, .115), (1.30, .092), (1.33, .106), (1.50, .106), (1.52, .094)], 'paint', .0525, 14)
    b.box(-.79, -.40, -.155, .155, Z - .15, Z + .15, 'paint', .035); b.box(-.72, -.50, -.185, .16, Z - .07, Z + .07, 'steel', .008); b.box(-.52, .70, -.07, .07, Z - .14, Z - .08, 'paint2')
    g.places = [(n, V((1.52, 0, Z)) if n == 'muzzle' else q, d, p) for n, q, d, p in g.places]
    return g.build()


ALL = dict(lefh16=lefh16, lefh16_1936=three(lefh16), pak36=three(tak.pak36, 1.4), lefh18=three(lefh18.make), leig18=three(infantry.leig18, 1.5), sig33=three(infantry.sig33), sfh18=three(heavy.sfh18, 2.4), k18=three(heavy.k18, 2.4), fk16=three(field.fk16),
           flak30=three(aa.flak30, 1.5), flak18=three(aa.flak18))
if __name__ == '__main__':
    for f in [a for a in sys.argv if a in ALL] or ALL: check.run(ALL[f])
